#include "decoupled.hpp"
#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "heuristic.hpp"
#include "landmarks.hpp"
#include "lifted.hpp"
#include "nogoods.hpp"
#include "parser.hpp"
#include "potential_deadends.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "task.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

using namespace autoplan;

namespace {

void require(bool cond, const char* msg, int line) {
    if (!cond) {
        std::cerr << "FAIL at line " << line << ": " << msg << "\n";
        std::exit(1);
    }
}
#define REQ(cond, msg) require((cond), (msg), __LINE__)

Task parse_and_ground(const std::string& dom_str,
                      const std::string& prob_str,
                      ResourceGuard& guard,
                      bool v21_grounder = true) {
    auto dom = parse_domain_str(dom_str);
    auto prob = parse_problem_str(prob_str);
    return ground_task(dom, prob, guard, v21_grounder);
}

// 1. Pillar A: Derived-predicate forward natural orderings, instantaneous _gn, cyclic SCC
//    minimal-derivation-tree contrapositive, and deferred collect_preferred_ops parity.
void test_v21_axiom_landmarks_and_cyclic_scc() {
    const std::string dom = R"(
        (define (domain cyclic-grid-ax)
          (:requirements :strips :typing :negative-preconditions :derived-predicates :conditional-effects)
          (:types node)
          (:predicates
            (closed ?x - node)
            (adj ?x - node ?y - node)
            (fault ?x - node)
            (unsafe ?x - node)
            (fed ?x - node)
            (source ?x - node))
          (:derived (unsafe ?x - node)
            (and (closed ?x) (fault ?x)))
          (:derived (unsafe ?x - node)
            (exists (?y - node) (and (adj ?x ?y) (closed ?x) (unsafe ?y))))
          (:derived (fed ?x - node)
            (and (closed ?x) (source ?x)))
          (:derived (fed ?x - node)
            (exists (?y - node) (and (adj ?x ?y) (closed ?x) (fed ?y))))
          (:action open-sw :parameters (?x - node)
            :precondition (and (closed ?x) (not (unsafe n1)))
            :effect (not (closed ?x)))
          (:action close-sw :parameters (?x - node)
            :precondition (and (not (closed ?x)) (not (unsafe n1)))
            :effect (closed ?x))
          (:action trip-breaker :parameters ()
            :precondition (unsafe n1)
            :effect (not (closed n1))))
    )";
    const std::string prob = R"(
        (define (problem p1)
          (:domain cyclic-grid-ax)
          (:objects n1 n2 n3 n4 - node)
          (:init
            (source n1)
            (adj n1 n2) (adj n2 n1)
            (adj n2 n3) (adj n3 n2)
            (adj n1 n4) (adj n4 n1)
            (fault n3)
            (closed n1) (closed n2) (closed n3))
          (:goal (and (not (unsafe n1)) (fed n4))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom, prob, guard);
    FDREncoder fdr(task, guard);
    LandmarkGraph lm_v20(task, guard, &fdr, nullptr, true, true, false);
    LandmarkGraph lm_v21(task, guard, &fdr, nullptr, true, true, true);

    REQ(lm_v21.is_active(), "v21 landmark graph should be active on cyclic axiom task");
    const int tot_v20 =
        lm_v20.num_gn_orderings() + lm_v20.num_natural_orderings() + lm_v20.num_reasonable_orderings();
    const int tot_v21 =
        lm_v21.num_gn_orderings() + lm_v21.num_natural_orderings() + lm_v21.num_reasonable_orderings();
    REQ(tot_v21 >= tot_v20,
        "v21 should preserve or increase total derived landmark orderings");
    REQ(lm_v21.num_gn_orderings() >= lm_v20.num_gn_orderings(),
        "v21 should preserve instantaneous _gn orderings on derived landmarks");

    WorkingState ws0 = task.initial_state;
    task.evaluate_axioms(ws0);
    std::vector<std::uint64_t> r_a(lm_v21.num_words(), 0ULL);
    std::vector<std::uint64_t> r_b(lm_v21.num_words(), 0ULL);
    std::vector<int> pref_a, pref_b;
    const int h_a = lm_v21.evaluate_root(ws0, r_a.data(), pref_a);
    const int h_b = lm_v21.evaluate_root_h(ws0, r_b.data());
    lm_v21.collect_preferred_ops(ws0, nullptr, pref_b);
    REQ(h_a == h_b, "evaluate_root and evaluate_root_h must agree");
    REQ(r_a == r_b, "reached bitsets must match");
    std::sort(pref_a.begin(), pref_a.end());
    std::sort(pref_b.begin(), pref_b.end());
    REQ(pref_a == pref_b, "deferred collect_preferred_ops must match evaluate_root");

    ProbeOptions po;
    po.v21_landmarks = true;
    auto res = run_gbfs(task, guard, true, true, po);
    REQ(res.status == SearchStatus::Solved, "cyclic axiom task must be solved");
    REQ(verify_grounded_plan(task, res), "plan must verify");
}

// 2. Pillar A: Supersede soundness regression (outgoing edges of disjunctive {a, b} must NOT
//    be rewired onto atomic `a` when `v` can be achieved via `b` before `a`).
void test_v21_supersede_soundness() {
    const std::string dom = R"(
        (define (domain sup-test)
          (:requirements :strips)
          (:predicates (s0) (a) (b) (v) (g))
          (:action mk-a :parameters () :precondition (s0) :effect (a))
          (:action mk-b :parameters () :precondition (s0) :effect (b))
          (:action via-a :parameters () :precondition (a) :effect (v))
          (:action via-b :parameters () :precondition (b) :effect (v))
          (:action finish :parameters () :precondition (and (a) (v)) :effect (g)))
    )";
    const std::string prob = R"(
        (define (problem p-sup)
          (:domain sup-test)
          (:init (s0))
          (:goal (g)))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom, prob, guard);
    FDREncoder fdr(task, guard);
    LandmarkGraph lm(task, guard, &fdr, nullptr, true, true, true);
    ProbeOptions po;
    auto res = run_gbfs(task, guard, true, true, po);
    REQ(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
        "supersede regression task must solve validly");
}

// 3. Pillar B: SAS+-compressed tiled h^2 parity & soundness across >64 facts.
void test_v21_h2_compressed_parity() {
    std::string objs;
    std::string init_adj;
    const int n_tiles = 40; // 2 robots * 40 tiles = 80+ facts (> 64-bit tile boundary)
    for (int i = 0; i < n_tiles; ++i) {
        objs += 't';
        objs += std::to_string(i);
        objs += ' ';
    }
    for (int i = 0; i + 1 < n_tiles; ++i) {
        init_adj += "(adj t" + std::to_string(i) + " t" + std::to_string(i + 1) + ") ";
    }
    const std::string dom = R"(
        (define (domain tile-h2)
          (:requirements :strips :typing :negative-preconditions)
          (:types robot tile)
          (:predicates (at ?r - robot ?t - tile) (adj ?a - tile ?b - tile) (painted ?t - tile) (clear ?t - tile))
          (:action move :parameters (?r - robot ?a ?b - tile)
            :precondition (and (at ?r ?a) (adj ?a ?b) (clear ?b))
            :effect (and (not (at ?r ?a)) (at ?r ?b) (clear ?a) (not (clear ?b))))
          (:action paint :parameters (?r - robot ?a ?b - tile)
            :precondition (and (at ?r ?a) (adj ?a ?b) (clear ?b))
            :effect (and (painted ?b) (not (clear ?b)))))
    )";
    std::string clear_init;
    for (int i = 1; i < n_tiles; ++i) {
        if (i != 20) clear_init += "(clear t" + std::to_string(i) + ") ";
    }
    const std::string prob =
        "(define (problem p-h2) (:domain tile-h2) "
        "(:objects r1 r2 - robot " + objs + " - tile) "
        "(:init (at r1 t0) (at r2 t20) " + init_adj + clear_init + ") "
        "(:goal (and (painted t5) (painted t25))))";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task t_v20 = parse_and_ground(dom, prob, guard);
    Task t_v21 = t_v20;
    H2Result r_v20 = run_h2_pruning(t_v20, guard, 2.0, true, true, false, false);
    H2Result r_v21 = run_h2_pruning(t_v21, guard, 2.0, true, true, false, true);

    REQ(r_v20.computed && r_v21.computed, "both v20 and v21 h2 must compute");
    REQ(!r_v20.proved_unsolvable && !r_v21.proved_unsolvable, "solvable task must not be proved unsolvable");
    REQ(t_v20.num_base_facts == t_v21.num_base_facts, "compressed h2 must preserve exact pruned fact count");
    REQ(t_v20.operators.size() == t_v21.operators.size(), "compressed h2 must preserve exact pruned op count");

    ProbeOptions po;
    po.v21_h2 = true;
    auto res = run_gbfs(t_v21, guard, true, true, po);
    REQ(res.status == SearchStatus::Solved && verify_grounded_plan(t_v21, res),
        "h2-pruned task must solve validly");
}

// 4. Pillar C: Soundness regression for lossy transfer gate & CE deadline bugs.
void test_v21_potential_soundness_fixes() {
    // 4a. Lossy transfer: consumes 2 from var A (a2->a0) and adds 1 to var B (b0->b1).
    //     Goal requires b1 after a1->a0? Make b0->b1 enable an action requiring b1!
    //     State starting at (a2, b0) is SOLVABLE via lossy-xfer (a2->a0, b0->b1) then finish(b1).
    const std::string dom_lossy = R"(
        (define (domain lossy-xfer)
          (:requirements :strips)
          (:predicates (a0) (a1) (a2) (b0) (b1) (b2) (done))
          (:action dec-a2 :parameters () :precondition (a2) :effect (and (not (a2)) (a1)))
          (:action dec-a1 :parameters () :precondition (a1) :effect (and (not (a1)) (a0)))
          (:action dec-b2 :parameters () :precondition (b2) :effect (and (not (b2)) (b1)))
          (:action dec-b1 :parameters () :precondition (b1) :effect (and (not (b1)) (b0)))
          (:action lossy-x :parameters ()
            :precondition (and (a2) (b0))
            :effect (and (not (a2)) (a0) (not (b0)) (b1)))
          (:action xfer-ba :parameters ()
            :precondition (and (b2) (a0))
            :effect (and (not (b2)) (b1) (not (a0)) (a1)))
          (:action finish :parameters ()
            :precondition (b1)
            :effect (done)))
    )";
    const std::string prob_lossy = R"(
        (define (problem p-lossy)
          (:domain lossy-xfer)
          (:init (a2) (b0))
          (:goal (done)))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task t_lossy = parse_and_ground(dom_lossy, prob_lossy, guard);
    FDREncoder fdr_lossy(t_lossy, guard);
    PotentialDeadEndDetector pot_lossy(t_lossy, fdr_lossy, guard);
    std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr_lossy.words_per_state()), 0ULL);
    fdr_lossy.pack(t_lossy.initial_state, pk.data());
    REQ(!pot_lossy.matches_static(pk.data()), "lossy transfer solvable init must NOT be static dead end");
    REQ(!pot_lossy.is_dead_end(pk.data()), "lossy transfer solvable init must NOT be dynamic dead end");

    // 4b. CE deadline soundness: operator has CE1 (achieves g when t1) AND CE2 (simultaneously drops t1->t0).
    //     At state t1, executing op achieves g while landing at t0; min_post_phi(g) must NOT falsely claim >= 1!
    const std::string dom_ce = R"(
        (define (domain ce-deadline)
          (:requirements :strips :conditional-effects)
          (:predicates (t0) (t1) (t2) (flag) (g))
          (:action tick2 :parameters () :precondition (t2) :effect (and (not (t2)) (t1)))
          (:action tick1 :parameters () :precondition (t1) :effect (and (not (t1)) (t0)))
          (:action dual-ce :parameters ()
            :precondition (flag)
            :effect (and (when (t1) (g))
                         (when (t1) (and (not (t1)) (t0))))))
    )";
    const std::string prob_ce = R"(
        (define (problem p-ce)
          (:domain ce-deadline)
          (:init (t1) (flag))
          (:goal (g)))
    )";
    Task t_ce = parse_and_ground(dom_ce, prob_ce, guard);
    FDREncoder fdr_ce(t_ce, guard);
    PotentialDeadEndDetector pot_ce(t_ce, fdr_ce, guard);
    std::vector<std::uint64_t> pk_ce(static_cast<std::size_t>(fdr_ce.words_per_state()), 0ULL);
    fdr_ce.pack(t_ce.initial_state, pk_ce.data());
    REQ(!pot_ce.matches_static(pk_ce.data()), "CE deadline solvable init must NOT be static dead end");
    REQ(!pot_ce.is_dead_end(pk_ce.data()), "CE deadline solvable init must NOT be dynamic dead end");
}

// 5. Pillar C + D1: Tier-1 Carrier Weighted MST + EDF Multi-Goal Deadlines in both concrete & Decoupled.
void test_v21_carrier_mst_edf_and_decoupled() {
    // 1 truck on 4-node line l0-l1-l2-l3 with fuel f0..f4.
    // Packages p1 (l1 -> l0) and p2 (l3 -> l2) require truck visits {l0, l1, l2, l3} -> MST = 3.
    const std::string dom = R"(
        (define (domain fuel-fork)
          (:requirements :strips :typing)
          (:types loc pkg lvl)
          (:predicates
            (at-t ?l - loc) (at-p ?p - pkg ?l - loc) (in-t ?p - pkg)
            (fuel ?f - lvl) (next-f ?a - lvl ?b - lvl) (road ?a - loc ?b - loc))
          (:action drive :parameters (?a ?b - loc ?f1 ?f2 - lvl)
            :precondition (and (at-t ?a) (road ?a ?b) (fuel ?f1) (next-f ?f2 ?f1))
            :effect (and (not (at-t ?a)) (at-t ?b) (not (fuel ?f1)) (fuel ?f2)))
          (:action load :parameters (?p - pkg ?l - loc)
            :precondition (and (at-t ?l) (at-p ?p ?l))
            :effect (and (not (at-p ?p ?l)) (in-t ?p)))
          (:action unload :parameters (?p - pkg ?l - loc)
            :precondition (and (at-t ?l) (in-t ?p))
            :effect (and (not (in-t ?p)) (at-p ?p ?l))))
    )";
    // Unsolvable with fuel = 2 (MST over {l0, l1, l2, l3} is 3 > 2!)
    const std::string prob_unsolv = R"(
        (define (problem p-unsolv)
          (:domain fuel-fork)
          (:objects l0 l1 l2 l3 - loc p1 p2 - pkg f0 f1 f2 f3 f4 - lvl)
          (:init
            (road l0 l1) (road l1 l0) (road l1 l2) (road l2 l1) (road l2 l3) (road l3 l2)
            (next-f f0 f1) (next-f f1 f2) (next-f f2 f3) (next-f f3 f4)
            (at-t l0) (fuel f2) (at-p p1 l1) (at-p p2 l3))
          (:goal (and (at-p p1 l0) (at-p p2 l2))))
    )";
    // Solvable with fuel = 4 (l0->l1 load p1 -> l2 -> l3 load p2 -> l2 unload p2 -> l1 -> l0 unload p1 needs 6;
    // wait: l0->l1(1) load p1 -> l0(2) unload p1 -> l1(3)->l2(4)->l3(5) needs 6; give l1->l2->l3:
    // p1 at l1 -> goal l2, p2 at l2 -> goal l3 needs l0->l1->l2->l3 = 3 steps! So fuel f3 is solvable!)
    const std::string prob_solv = R"(
        (define (problem p-solv)
          (:domain fuel-fork)
          (:objects l0 l1 l2 l3 - loc p1 p2 - pkg f0 f1 f2 f3 f4 - lvl)
          (:init
            (road l0 l1) (road l1 l0) (road l1 l2) (road l2 l1) (road l2 l3) (road l3 l2)
            (next-f f0 f1) (next-f f1 f2) (next-f f2 f3) (next-f f3 f4)
            (at-t l0) (fuel f3) (at-p p1 l1) (at-p p2 l2))
          (:goal (and (at-p p1 l2) (at-p p2 l3))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task t_un = parse_and_ground(dom, prob_unsolv, guard);
    FDREncoder fdr_un(t_un, guard);
    PotentialDeadEndDetector pot_un(t_un, fdr_un, guard);
    REQ(pot_un.is_active(), "fuel-fork must discover conservation potential");
    std::vector<std::uint64_t> pk_un(static_cast<std::size_t>(fdr_un.words_per_state()), 0ULL);
    fdr_un.pack(t_un.initial_state, pk_un.data());
    REQ(pot_un.matches_static(pk_un.data()),
        "Tier-1 carrier MST must prove fuel=2 with required {l0,l1,l2,l3} statically dead");

    LandmarkGraph lm_un(t_un, guard, &fdr_un, nullptr, true, true, true);
    DecoupledEngine dec_un(t_un, fdr_un, lm_un, guard, true, nullptr, &pot_un);
    REQ(dec_un.is_active(), "fuel-fork should factor in DecoupledEngine");
    SearchResult dres_un;
    DecoupledOptions dopt;
    dopt.use_v21_decoupled = true;
    REQ(dec_un.run(t_un.initial_state, dopt, dres_un) && dres_un.status == SearchStatus::Unsolvable,
        "DecoupledEngine with static potentials must prove infeasible fuel-fork unsolvable");

    Task t_ok = parse_and_ground(dom, prob_solv, guard);
    FDREncoder fdr_ok(t_ok, guard);
    PotentialDeadEndDetector pot_ok(t_ok, fdr_ok, guard);
    std::vector<std::uint64_t> pk_ok(static_cast<std::size_t>(fdr_ok.words_per_state()), 0ULL);
    fdr_ok.pack(t_ok.initial_state, pk_ok.data());
    REQ(!pot_ok.matches_static(pk_ok.data()), "solvable fuel=3 must NOT be static dead");
    REQ(!pot_ok.is_dead_end(pk_ok.data()), "solvable fuel=3 must NOT be dynamic dead");

    LandmarkGraph lm_ok(t_ok, guard, &fdr_ok, nullptr, true, true, true);
    DecoupledEngine dec_ok(t_ok, fdr_ok, lm_ok, guard, true, nullptr, &pot_ok);
    SearchResult dres_ok;
    REQ(dec_ok.run(t_ok.initial_state, dopt, dres_ok) && dres_ok.status == SearchStatus::Solved &&
            verify_grounded_plan(t_ok, dres_ok),
        "DecoupledEngine with static potentials must solve feasible fuel-fork validly");
}

// 6. Pillar C: Bounded Value-Subset U-Trap (2-cell trapped island) & epoch ring parity.
void test_v21_subset_utraps() {
    // Robot can wiggle between c0 <-> c1 (neither is goal c3), blocked from c2 because gate is locked.
    // Once gate is locked, {c0, c1} is a 2-value subset u-trap!
    const std::string dom = R"(
        (define (domain island-trap)
          (:requirements :strips)
          (:predicates (at0) (at1) (at2) (at3) (open-gate) (locked-gate))
          (:action mv01 :parameters () :precondition (at0) :effect (and (not (at0)) (at1)))
          (:action mv10 :parameters () :precondition (at1) :effect (and (not (at1)) (at0)))
          (:action mv12 :parameters () :precondition (and (at1) (open-gate)) :effect (and (not (at1)) (at2)))
          (:action mv23 :parameters () :precondition (at2) :effect (and (not (at2)) (at3)))
          (:action lock :parameters () :precondition (open-gate) :effect (and (not (open-gate)) (locked-gate))))
    )";
    const std::string prob = R"(
        (define (problem p-island)
          (:domain island-trap)
          (:init (at0) (open-gate))
          (:goal (at3)))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom, prob, guard);
    FDREncoder fdr(task, guard);
    DeadEndNogoodDB ng(task, fdr, guard);
    ng.set_utraps_enabled(true);
    ng.set_subset_utraps_enabled(true);
    ng.seed_structural_dead_ends(nullptr);

    // Construct trapped state: (at0, locked-gate)
    WorkingState ws_trap(task.num_facts);
    WorkingState ws_trap1(task.num_facts);
    std::vector<int> fired;
    int op_lock = -1;
    int op_mv01 = -1;
    for (int i = 0; i < static_cast<int>(task.operators.size()); ++i) {
        if (task.op_name(i) == "lock") op_lock = i;
        if (task.op_name(i) == "mv01") op_mv01 = i;
    }
    REQ(op_lock >= 0 && op_mv01 >= 0, "ops must exist");
    task.apply(task.operators[static_cast<std::size_t>(op_lock)], task.initial_state, ws_trap, fired);
    std::vector<std::uint64_t> pk_init(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    std::vector<std::uint64_t> pk_trap0(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    std::vector<std::uint64_t> pk_trap1(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(task.initial_state, pk_init.data());
    fdr.pack(ws_trap, pk_trap0.data());
    task.apply(task.operators[static_cast<std::size_t>(op_mv01)], ws_trap, ws_trap1, fired);
    fdr.pack(ws_trap1, pk_trap1.data());

    const std::uint64_t ep0 = ng.clause_epoch();
    const bool learned = ng.try_learn_utrap(pk_trap0.data());
    REQ(learned, "subset u-trap must prove 2-cell wiggle island {at0, at1} with locked-gate dead");
    REQ(!ng.matches_any(pk_init.data()), "solvable init must NOT match learned subset u-trap");
    REQ(ng.matches_clauses_since(pk_trap0.data(), ep0), "epoch ring must match at0 trapped state");
    REQ(ng.matches_clauses_since(pk_trap1.data(), ep0), "subset u-trap must generalize to at1 too!");
    REQ(!ng.matches_clauses_since(pk_trap1.data(), ng.clause_epoch()), "same epoch must return false");
}

// 7. Pillar D2: Grounder multi-var static-guarded forall + deferred CE + Lifted high-arity (>12 params).
void test_v21_grounder_and_lifted() {
    // 7a. Multi-var static-guarded forall in Grounder
    const std::string dom_mv = R"(
        (define (domain mv-forall)
          (:requirements :strips :typing :conditional-effects :universal-preconditions)
          (:types cell)
          (:predicates (adj ?x ?y - cell) (tok ?x - cell) (marked ?x - cell) (unused-trig ?x - cell) (dead-eff ?x - cell))
          (:action spread :parameters ()
            :precondition (and)
            :effect (and
              (forall (?x ?y - cell)
                (when (and (adj ?x ?y) (tok ?x))
                  (marked ?y)))
              (forall (?x - cell)
                (when (unused-trig ?x)
                  (dead-eff ?x))))))
    )";
    const std::string prob_mv = R"(
        (define (problem p-mv)
          (:domain mv-forall)
          (:objects c0 c1 c2 c3 c4 c5 c6 c7 - cell)
          (:init (tok c0) (adj c0 c3) (adj c3 c7))
          (:goal (marked c3)))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task t_v20 = parse_and_ground(dom_mv, prob_mv, guard, false);
    Task t_v21 = parse_and_ground(dom_mv, prob_mv, guard, true);
    REQ(t_v21.operators.size() == 1, "spread op must be grounded");
    // Unreachable CE (unused-trig -> dead-eff) should not inflate cond_effects in v21
    REQ(t_v21.operators[0].cond_effects.size() <= t_v20.operators[0].cond_effects.size(),
        "deferred CE must not create more CEs than v20");
    auto res_mv = run_gbfs(t_v21, guard);
    REQ(res_mv.status == SearchStatus::Solved && verify_grounded_plan(t_v21, res_mv),
        "multi-var static-guarded forall task must solve validly");

    // 7b. Lifted high-arity (>12 params, e.g., 14 params) action schema in ForwardRelaxation
    const std::string dom_hi = R"(
        (define (domain hi-arity)
          (:requirements :strips :typing)
          (:types obj)
          (:predicates (p ?x - obj) (link ?a ?b - obj) (goal-done ?x - obj))
          (:action big-join
            :parameters (?a0 ?a1 ?a2 ?a3 ?a4 ?a5 ?a6 ?a7 ?a8 ?a9 ?a10 ?a11 ?a12 ?a13 - obj)
            :precondition (and (p ?a0)
                               (link ?a0 ?a1) (link ?a1 ?a2) (link ?a2 ?a3) (link ?a3 ?a4)
                               (link ?a4 ?a5) (link ?a5 ?a6) (link ?a6 ?a7) (link ?a7 ?a8)
                               (link ?a8 ?a9) (link ?a9 ?a10) (link ?a10 ?a11) (link ?a11 ?a12)
                               (link ?a12 ?a13))
            :effect (goal-done ?a13)))
    )";
    const std::string prob_hi = R"(
        (define (problem p-hi)
          (:domain hi-arity)
          (:objects o0 o1 o2 o3 o4 o5 o6 o7 o8 o9 o10 o11 o12 o13 - obj)
          (:init (p o0)
                 (link o0 o1) (link o1 o2) (link o2 o3) (link o3 o4)
                 (link o4 o5) (link o5 o6) (link o6 o7) (link o7 o8)
                 (link o8 o9) (link o9 o10) (link o10 o11) (link o11 o12)
                 (link o12 o13))
          (:goal (goal-done o13)))
    )";
    auto dom_ast = parse_domain_str(dom_hi);
    auto prob_ast = parse_problem_str(prob_hi);
    LiftedOptions lopts;
    lopts.v21_fixes = true;
    auto lres = run_lifted(dom_ast, prob_ast, guard, lopts);
    REQ(lres.status == SearchStatus::Solved && lres.plan.size() == 1,
        "lifted planner must solve 14-param schema validly");
}

// 8. Pillar A (FDR): Helmert choose_groups() subtraction prevents overlapping h^2 mutex cliques
//    (like Blocksworld {handempty, holding(*)} overlapping with {holding(b), on(b,*), ...}) from
//    shattering FDR variables into binary singletons.
void test_v21_fdr_overlapping_h2_choose_groups() {
    const std::string dom = R"(
        (define (domain bw-fdr)
          (:requirements :strips)
          (:predicates (on ?x ?y) (ontable ?x) (clear ?x) (handempty) (holding ?x))
          (:action pick-up :parameters (?x)
            :precondition (and (clear ?x) (ontable ?x) (handempty))
            :effect (and (not (ontable ?x)) (not (clear ?x)) (not (handempty)) (holding ?x)))
          (:action put-down :parameters (?x)
            :precondition (holding ?x)
            :effect (and (not (holding ?x)) (clear ?x) (handempty) (ontable ?x)))
          (:action stack :parameters (?x ?y)
            :precondition (and (holding ?x) (clear ?y))
            :effect (and (not (holding ?x)) (not (clear ?y)) (clear ?x) (handempty) (on ?x ?y)))
          (:action unstack :parameters (?x ?y)
            :precondition (and (on ?x ?y) (clear ?x) (handempty))
            :effect (and (holding ?x) (clear ?y) (not (clear ?x)) (not (handempty)) (not (on ?x ?y)))))
    )";
    const std::string prob = R"(
        (define (problem p-bw5)
          (:domain bw-fdr)
          (:objects b1 b2 b3 b4 b5)
          (:init (handempty) (ontable b1) (ontable b2) (ontable b3) (ontable b4) (ontable b5)
                 (clear b1) (clear b2) (clear b3) (clear b4) (clear b5))
          (:goal (and (on b1 b2) (on b2 b3) (on b3 b4) (on b4 b5))))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom, prob, guard);
    H2Result h2 = run_h2_pruning(task, guard, 2.0, true, true, false, true);
    REQ(h2.computed && !h2.proved_unsolvable, "h2 must compute cleanly on bw5");

    FDREncoder fdr(task, guard, &h2);
    REQ(fdr.num_vars() > 0 && fdr.words_per_state() > 0, "FDR encoding with h2 cliques must be valid");
    // 5 blocks have 1 + 2*5 = 11 natural SAS+ variables (vs 36+ binary vars if shattered!).
    REQ(fdr.num_vars() <= 15, "choose_groups must keep overlapping h2 cliques compact (<= 15 vars)");
    std::vector<std::uint64_t> packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(task.initial_state, packed.data());
    WorkingState unpacked(task.num_facts);
    fdr.unpack(packed.data(), unpacked);
    for (int f = 0; f < task.num_base_facts; ++f) {
        REQ(unpacked.test(f) == task.initial_state.test(f), "FDR pack/unpack round-trip must match");
    }

    ProbeOptions po;
    auto res = run_gbfs(task, guard, true, true, po);
    REQ(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
        "bw5 with h2-assisted choose_groups FDR must solve validly");
}

// 9. Pillar C: 1-hop causal forwarding for CarrierGoalInfo + EDF multi-goal deadline pruning.
void test_v21_carrier_one_hop_causal_and_edf() {
    // Truck moves l0-l1-l2-l3 spending 1 time tick per drive.
    // Packages p1, p2 start loaded in truck; unload(p, l) produces at-p(p, l) requiring at-t(l).
    // deliver(p, l, t) achieves delivered(p, l) requiring at-p(p, l) (1-hop from at-t!) and time-now(t).
    // Notice deliver does NOT directly mention at-t(l) in its preconditions!
    const std::string dom = R"(
        (define (domain trucks-1hop)
          (:requirements :strips :typing)
          (:types loc pkg time)
          (:predicates
            (at-t ?l - loc) (at-p ?p - pkg ?l - loc) (in-t ?p - pkg) (delivered ?p - pkg ?l - loc)
            (time-now ?t - time) (next-t ?a - time ?b - time) (le-t ?a - time ?b - time)
            (road ?a - loc ?b - loc))
          (:action drive :parameters (?a ?b - loc ?t1 ?t2 - time)
            :precondition (and (at-t ?a) (road ?a ?b) (time-now ?t1) (next-t ?t1 ?t2))
            :effect (and (not (at-t ?a)) (at-t ?b) (not (time-now ?t1)) (time-now ?t2)))
          (:action unload :parameters (?p - pkg ?l - loc)
            :precondition (and (at-t ?l) (in-t ?p))
            :effect (and (not (in-t ?p)) (at-p ?p ?l)))
          (:action deliver-by-t1 :parameters (?p - pkg ?l - loc ?t - time)
            :precondition (and (at-p ?p ?l) (time-now ?t) (le-t ?t t1))
            :effect (delivered ?p ?l)))
    )";
    // Unsolvable: truck at l0, time=t0, deadlines are both <= t1 (so max 1 drive total),
    // yet p1 needs l1 (dist 1) and p2 needs l2 (dist 2, total MST = 2 > 1!).
    const std::string prob_unsolv = R"(
        (define (problem p-tr-unsolv)
          (:domain trucks-1hop)
          (:objects l0 l1 l2 - loc p1 p2 - pkg t0 t1 t2 t3 - time)
          (:init
            (road l0 l1) (road l1 l0) (road l1 l2) (road l2 l1)
            (next-t t0 t1) (next-t t1 t2) (next-t t2 t3)
            (le-t t0 t1) (le-t t1 t1)
            (at-t l0) (time-now t0) (in-t p1) (in-t p2))
          (:goal (and (delivered p1 l1) (delivered p2 l2))))
    )";
    // Solvable: p1 delivered at l0 (dist 0) and p2 delivered at l1 (dist 1) by t1!
    const std::string prob_solv = R"(
        (define (problem p-tr-solv)
          (:domain trucks-1hop)
          (:objects l0 l1 l2 - loc p1 p2 - pkg t0 t1 t2 t3 - time)
          (:init
            (road l0 l1) (road l1 l0) (road l1 l2) (road l2 l1)
            (next-t t0 t1) (next-t t1 t2) (next-t t2 t3)
            (le-t t0 t1) (le-t t1 t1)
            (at-t l0) (time-now t0) (in-t p1) (in-t p2))
          (:goal (and (delivered p1 l0) (delivered p2 l1))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task t_un = parse_and_ground(dom, prob_unsolv, guard);
    FDREncoder fdr_un(t_un, guard);
    PotentialDeadEndDetector pot_un(t_un, fdr_un, guard);
    REQ(pot_un.is_active(), "trucks-1hop must discover time-now potential");
    std::vector<std::uint64_t> pk_un(static_cast<std::size_t>(fdr_un.words_per_state()), 0ULL);
    fdr_un.pack(t_un.initial_state, pk_un.data());
    REQ(pot_un.matches_static(pk_un.data()),
        "1-hop causal forwarding + EDF must statically prove trucks-1hop unsolvable");

    Task t_ok = parse_and_ground(dom, prob_solv, guard);
    FDREncoder fdr_ok(t_ok, guard);
    PotentialDeadEndDetector pot_ok(t_ok, fdr_ok, guard);
    std::vector<std::uint64_t> pk_ok(static_cast<std::size_t>(fdr_ok.words_per_state()), 0ULL);
    fdr_ok.pack(t_ok.initial_state, pk_ok.data());
    REQ(!pot_ok.matches_static(pk_ok.data()), "solvable trucks-1hop must NOT be statically dead");
    REQ(!pot_ok.is_dead_end(pk_ok.data()), "solvable trucks-1hop must NOT be dynamically dead");
    auto res_ok = run_gbfs(t_ok, guard);
    REQ(res_ok.status == SearchStatus::Solved && verify_grounded_plan(t_ok, res_ok),
        "solvable trucks-1hop must solve validly");
}

} // namespace

int main() {
    test_v21_axiom_landmarks_and_cyclic_scc();
    test_v21_supersede_soundness();
    test_v21_h2_compressed_parity();
    test_v21_potential_soundness_fixes();
    test_v21_carrier_mst_edf_and_decoupled();
    test_v21_subset_utraps();
    test_v21_grounder_and_lifted();
    test_v21_fdr_overlapping_h2_choose_groups();
    test_v21_carrier_one_hop_causal_and_edf();
    std::cout << "test_v21_features: ALL PASSED\n";
    return 0;
}
