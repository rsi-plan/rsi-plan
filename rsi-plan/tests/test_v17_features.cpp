#include "fixture_memory.hpp"
#include "decoupled.hpp"
#include "fdr.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "heuristic.hpp"
#include "landmarks.hpp"
#include "lifted.hpp"
#include "nogoods.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "task.hpp"

#include <cmath>
#include <cstdlib>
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

// 1. Audit Bug 1: Negated recursive derived predicate must never cause false DEAD_END / Unsolvable.
void test_recursive_neg_derived_soundness() {
    // Cyclic graph a <-> b; reach(x) is positively recursive via edge(x,y) & reach(y).
    // Initially edge(a,b), edge(b,a), src(a) hold, so reach(a) and reach(b) both hold.
    // Removing src(a) makes reach(a) and reach(b) BOTH false (since recursive cycle is not self-supporting!).
    // Goal requires (not (reach b)) and (done).
    const std::string dom = R"(
        (define (domain rec-neg-derived)
          (:requirements :strips :derived-predicates :negative-preconditions)
          (:predicates (edge ?x ?y) (src ?x) (done) (reach ?x))
          (:derived (reach ?x) (src ?x))
          (:derived (reach ?x) (exists (?y) (and (edge ?y ?x) (reach ?y))))
          (:action cut-src
            :parameters (?x)
            :precondition (src ?x)
            :effect (not (src ?x)))
          (:action finish
            :parameters (?x)
            :precondition (not (reach ?x))
            :effect (done)))
    )";
    const std::string prob = R"(
        (define (problem rec-neg-p1) (:domain rec-neg-derived)
          (:objects a b)
          (:init (src a) (edge a b) (edge b a))
          (:goal (and (done) (not (reach b)))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);

    WorkingState ws0 = task.initial_state;
    task.evaluate_axioms(ws0);
    Heuristic h(task);
    std::vector<int> prefs;
    std::vector<int> rp_ops;
    const double h0 = h.evaluate(ws0, guard, prefs, &rp_ops);
    REQ(std::isfinite(h0), "recursive negated derived predicate must not trigger false DEAD_END");

    ProbeOptions probes;
    probes.agenda = false;
    SearchResult res = run_gbfs(task, guard, true, true, probes);
    REQ(res.status == SearchStatus::Solved, "recursive negated derived task must be solved");
    REQ(verify_grounded_plan(task, res), "recursive negated derived plan must verify");
    std::cout << "[PASS] test_recursive_neg_derived_soundness\n";
}

// 2. Audit Bug 2: Decoupled search must not treat delete-without-precondition as safe leaf/monotone op.
void test_decoupled_delete_without_precondition_soundness() {
    // Center variable: robot location (at r l1 / l2).
    // Leaf-like variable: flag (dirty) and (clean) plus (key) that can be unconditionally deleted
    // even when not in preconditions!
    const std::string dom = R"(
        (define (domain dec-unprecond-del)
          (:requirements :strips :negative-preconditions)
          (:predicates (at ?l) (adj ?a ?b) (p1) (p2) (shield) (goal-ok))
          (:action move
            :parameters (?a ?b)
            :precondition (and (at ?a) (adj ?a ?b))
            :effect (and (not (at ?a)) (at ?b)))
          (:action reset-and-set
            :parameters ()
            :precondition (at l1)
            :effect (and (p1) (not (shield))))
          (:action set-p2
            :parameters ()
            :precondition (and (at l2) (p1))
            :effect (p2))
          (:action win
            :parameters ()
            :precondition (and (at l2) (p2) (not (shield)))
            :effect (goal-ok)))
    )";
    const std::string prob = R"(
        (define (problem dec-unprecond-p1) (:domain dec-unprecond-del)
          (:objects l1 l2)
          (:init (at l1) (adj l1 l2) (adj l2 l1) (shield))
          (:goal (goal-ok)))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);

    ProbeOptions probes;
    probes.agenda = false;
    probes.decoupled_only = true;
    SearchResult dres = run_gbfs(task, guard, false, false, probes);
    REQ(dres.status != SearchStatus::Unsolvable,
        "decoupled search must never claim false Unsolvable with unpreconditioned delete");
    if (dres.status == SearchStatus::Solved) {
        REQ(verify_grounded_plan(task, dres), "decoupled plan must verify");
    }

    // Full search must solve and verify.
    ProbeOptions full_probes;
    full_probes.agenda = false;
    SearchResult res = run_gbfs(task, guard, true, true, full_probes);
    REQ(res.status == SearchStatus::Solved, "task with unpreconditioned delete must be solved");
    REQ(verify_grounded_plan(task, res), "plan must verify");
    std::cout << "[PASS] test_decoupled_delete_without_precondition_soundness\n";
}

// 3. Audit Bug 4: SearchResult default status is ResourceLimit; verify_grounded_plan detects bad plans.
void test_search_result_default_and_plan_verifier() {
    SearchResult empty_res;
    REQ(empty_res.status == SearchStatus::ResourceLimit,
        "default SearchResult status must be ResourceLimit, not Unsolvable");

    const std::string dom = R"(
        (define (domain tiny-verify)
          (:requirements :strips)
          (:predicates (a) (b) (c))
          (:action ab :parameters () :precondition (a) :effect (b))
          (:action bc :parameters () :precondition (b) :effect (c)))
    )";
    const std::string prob = R"(
        (define (problem tiny-verify-p1) (:domain tiny-verify)
          (:init (a))
          (:goal (c)))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);

    SearchResult good;
    good.status = SearchStatus::Solved;
    good.plan = {"ab", "bc"};
    REQ(verify_grounded_plan(task, good), "valid plan must pass verify_grounded_plan");

    SearchResult bad_order;
    bad_order.status = SearchStatus::Solved;
    bad_order.plan = {"bc", "ab"};
    REQ(!verify_grounded_plan(task, bad_order), "inapplicable step must fail verify_grounded_plan");

    SearchResult bad_incomplete;
    bad_incomplete.status = SearchStatus::Solved;
    bad_incomplete.plan = {"ab"};
    REQ(!verify_grounded_plan(task, bad_incomplete), "non-goal plan must fail verify_grounded_plan");

    SearchResult bad_unknown;
    bad_unknown.status = SearchStatus::Solved;
    bad_unknown.plan = {"ab", "nonexistent"};
    REQ(!verify_grounded_plan(task, bad_unknown), "unknown operator must fail verify_grounded_plan");
    std::cout << "[PASS] test_search_result_default_and_plan_verifier\n";
}

// 4. Backward-h^2 dead-end literal pair extraction and DeadEndNogoodDB O(degree) pruning.
void test_h2_dead_end_pairs_and_nogood_seeding() {
    // Classic reversible/irreversible trap:
    // Initially (at a), (open b), (open c).
    // Goal: (visited c) and (at c).
    // Moving from a -> trap sets (in-trap) and clears (at a), while (at trap) & (not visited c) is
    // forward-reachable with other facts, OR even simpler: a 2-variable irreversible conflict:
    // Var1: color of x in {white, red, blue}, once painted red or blue cannot revert.
    // Var2: lock in {unlocked, locked}.
    // Goal: (blue x) and (unlocked).
    // Action paint-red: (white x) -> (red x) (not white x)
    // Action lock-it: (unlocked) -> (locked) (not unlocked)
    // Action unlock-only-if-white: (locked) (white x) -> (unlocked) (not locked)
    // Action paint-blue: (white x) (unlocked) -> (blue x) (not white x)
    // Action paint-blue-from-red-if-unlocked: NO, make (red x) & (locked) a dead-end PAIR even though
    // (red x) alone is backward-reachable (if we add repair-red requiring unlocked) AND (locked) alone
    // is backward-reachable (via unlock-only-if-white)!
    // YES!! Look at that:
    // - (red x) + (unlocked) CAN reach goal via repair-red -> white -> paint-blue!
    // - (white x) + (locked) CAN reach goal via unlock-if-white -> unlocked -> paint-blue!
    // - (red x) + (locked) is FORWARD-REACHABLE (paint-red then lock-it),
    //   each literal is individually backward-reachable, YET THE PAIR {(red x), (locked)}
    //   is BACKWARD-UNREACHABLE (provable h^2 dead-end pair)!!
    const std::string dom = R"(
        (define (domain h2-pair-trap)
          (:requirements :strips)
          (:predicates (white) (red) (blue) (unlocked) (locked))
          (:action paint-red
            :parameters ()
            :precondition (white)
            :effect (and (not (white)) (red)))
          (:action repair-red
            :parameters ()
            :precondition (and (red) (unlocked))
            :effect (and (not (red)) (white)))
          (:action lock-it
            :parameters ()
            :precondition (unlocked)
            :effect (and (not (unlocked)) (locked)))
          (:action unlock-if-white
            :parameters ()
            :precondition (and (locked) (white))
            :effect (and (not (locked)) (unlocked)))
          (:action paint-blue
            :parameters ()
            :precondition (and (white) (unlocked))
            :effect (and (not (white)) (blue))))
    )";
    const std::string prob = R"(
        (define (problem h2-pair-trap-p1) (:domain h2-pair-trap)
          (:init (white) (unlocked))
          (:goal (and (blue) (unlocked))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);

    Task pruned = task;
    H2Result h2 = run_h2_pruning(pruned, guard);
    REQ(h2.computed && !h2.proved_unsolvable, "h^2 pruning computes on h2-pair-trap");
    REQ(!h2.dead_end_pairs.empty(), "h^2 extracts backward-only dead-end pair {(red), (locked)}");

    FDREncoder fdr(pruned, guard, &h2);
    DeadEndNogoodDB db(pruned, fdr, guard);
    db.seed_h2_dead_end_pairs(h2);
    REQ(db.has_h2_pairs() && db.h2_pair_count() > 0, "DeadEndNogoodDB seeds h^2 dead-end pairs");

    // Verify the dead-end state {(red), (locked)} IS matched while initial {(white), (unlocked)} is NOT!
    std::vector<std::uint64_t> pk_init(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(pruned.initial_state, pk_init.data());
    REQ(!db.matches_any(pk_init.data()), "initial state must NOT match h^2 dead-end pairs");

    int f_red = -1, f_locked = -1;
    for (int f = 0; f < pruned.num_base_facts; ++f) {
        if (pruned.fact_names[static_cast<std::size_t>(f)] == "(red)") f_red = f;
        if (pruned.fact_names[static_cast<std::size_t>(f)] == "(locked)") f_locked = f;
    }
    REQ(f_red >= 0 && f_locked >= 0, "both (red) and (locked) survive h^2 pruning individually");
    WorkingState ws_dead(pruned.num_facts);
    ws_dead.set(f_red);
    ws_dead.set(f_locked);
    std::vector<std::uint64_t> pk_dead(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(ws_dead, pk_dead.data());
    REQ(db.matches_any(pk_dead.data()), "dead-end pair {(red), (locked)} must match matches_any");
    std::vector<int> changed = {fdr.fact_to_var(f_locked)};
    REQ(db.matches_changed(pk_dead.data(), changed),
        "dead-end pair {(red), (locked)} must match matches_changed on newly set var");

    // Full search solves cleanly and verifies.
    ProbeOptions probes;
    probes.agenda = false;
    SearchResult res = run_gbfs(task, guard, true, true, probes);
    REQ(res.status == SearchStatus::Solved, "h2-pair-trap must be solved");
    REQ(verify_grounded_plan(task, res), "h2-pair-trap plan must verify");
    std::cout << "[PASS] test_h2_dead_end_pairs_and_nogood_seeding (pairs=" << db.h2_pair_count() << ")\n";
}

// 5. YAHSP Relaxed-Plan Lookahead + Type-Based Queue + Progress-Reset Novelty.
void test_yahsp_lookahead_and_type_based_search() {
    // 12-step linear chain: YAHSP lookahead should solve directly from root in 1 expansion!
    const std::string dom = R"(
        (define (domain chain-la)
          (:requirements :strips)
          (:predicates (at ?x) (next ?x ?y))
          (:action step
            :parameters (?x ?y)
            :precondition (and (at ?x) (next ?x ?y))
            :effect (and (not (at ?x)) (at ?y))))
    )";
    const std::string prob = R"(
        (define (problem chain12) (:domain chain-la)
          (:objects n0 n1 n2 n3 n4 n5 n6 n7 n8 n9 n10 n11 n12)
          (:init (at n0)
                 (next n0 n1) (next n1 n2) (next n2 n3) (next n3 n4)
                 (next n4 n5) (next n5 n6) (next n6 n7) (next n7 n8)
                 (next n8 n9) (next n9 n10) (next n10 n11) (next n11 n12))
          (:goal (at n12)))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);

    Heuristic h(task);
    std::vector<int> prefs, rp_ops;
    const double h0 = h.evaluate(task.initial_state, guard, prefs, &rp_ops);
    REQ(std::isfinite(h0) && rp_ops.size() == 12, "Heuristic returns ordered 12-op relaxed plan");

    ProbeOptions probes;
    probes.agenda = false;
    probes.bfws = false;
    probes.red_black = false;
    probes.decoupled = false;
    probes.lookahead = true;
    probes.type_based = true;
    probes.nov_reset = true;
    SearchResult res = run_gbfs(task, guard, false, false, probes);
    REQ(res.status == SearchStatus::Solved, "chain12 solved with YAHSP lookahead");
    REQ(res.plan.size() == 12, "chain12 optimal length 12");
    REQ(res.expanded == 1, "YAHSP lookahead solves chain12 directly on root expansion");
    REQ(verify_grounded_plan(task, res), "chain12 plan verifies");

    // Verify disabling lookahead/type_based/nov_reset also works cleanly.
    ProbeOptions off = probes;
    off.lookahead = false;
    off.type_based = false;
    off.nov_reset = false;
    off.h2_nogoods = false;
    SearchResult res_off = run_gbfs(task, guard, false, false, off);
    REQ(res_off.status == SearchStatus::Solved && verify_grounded_plan(task, res_off),
        "chain12 solves cleanly with all v0.17 flags disabled");

    // Reversible small-branching graph (forces eager mode + lookahead + type_based):
    // ensures lookahead intermediate nodes never suffer parent_id cycles on eager reparenting.
    const std::string rev_dom = R"(
        (define (domain rev-grid)
          (:requirements :strips)
          (:predicates (at ?x) (adj ?x ?y) (k1) (k2) (done))
          (:action move
            :parameters (?x ?y)
            :precondition (and (at ?x) (adj ?x ?y))
            :effect (and (not (at ?x)) (at ?y)))
          (:action get-k1
            :parameters ()
            :precondition (at n3)
            :effect (k1))
          (:action get-k2
            :parameters ()
            :precondition (and (at n0) (k1))
            :effect (k2))
          (:action finish
            :parameters ()
            :precondition (and (at n4) (k1) (k2))
            :effect (done)))
    )";
    const std::string rev_prob = R"(
        (define (problem rev-grid-p1) (:domain rev-grid)
          (:objects n0 n1 n2 n3 n4)
          (:init (at n0)
                 (adj n0 n1) (adj n1 n0)
                 (adj n1 n2) (adj n2 n1)
                 (adj n2 n3) (adj n3 n2)
                 (adj n3 n4) (adj n4 n3))
          (:goal (done)))
    )";
    auto rd = parse_domain_str(rev_dom);
    auto rp = parse_problem_str(rev_prob);
    validate_semantics(rd, rp);
    Task rtask = ground_task(rd, rp, guard);
    SearchResult rres = run_gbfs(rtask, guard, false, false, probes);
    REQ(rres.status == SearchStatus::Solved && verify_grounded_plan(rtask, rres),
        "reversible eager+lookahead+type_based task solves without parent cycles");
    std::cout << "[PASS] test_yahsp_lookahead_and_type_based_search\n";
}

// 6. Lifted GBFS with DemandRelaxation fallback, Lifted YAHSP lookahead, and Lifted Type-Based queue.
void test_lifted_gbfs_lookahead_and_type_based() {
    const std::string dom = R"(
        (define (domain lifted-grid)
          (:requirements :strips)
          (:predicates (at ?r ?l) (adj ?a ?b) (has ?r ?k) (key-at ?k ?l) (locked ?l) (unlocked ?l))
          (:action move
            :parameters (?r ?a ?b)
            :precondition (and (at ?r ?a) (adj ?a ?b) (unlocked ?b))
            :effect (and (not (at ?r ?a)) (at ?r ?b)))
          (:action pickup
            :parameters (?r ?k ?l)
            :precondition (and (at ?r ?l) (key-at ?k ?l))
            :effect (and (not (key-at ?k ?l)) (has ?r ?k)))
          (:action unlock
            :parameters (?r ?k ?a ?b)
            :precondition (and (at ?r ?a) (adj ?a ?b) (has ?r ?k) (locked ?b))
            :effect (and (not (locked ?b)) (unlocked ?b))))
    )";
    const std::string prob = R"(
        (define (problem lifted-grid-p1) (:domain lifted-grid)
          (:objects r1 k1 l0 l1 l2 l3 l4)
          (:init (at r1 l0) (key-at k1 l1)
                 (unlocked l0) (unlocked l1) (unlocked l2) (locked l3) (unlocked l4)
                 (adj l0 l1) (adj l1 l2) (adj l2 l3) (adj l3 l4))
          (:goal (at r1 l4)))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    REQ(is_lifted_eligible(d, p), "lifted-grid is lifted eligible");

    LiftedOptions opts;
    opts.run_agenda = false;
    opts.run_gbfs = true;
    opts.type_based = true;
    opts.lookahead = true;
    SearchResult res = run_lifted(d, p, guard, opts);
    REQ(res.status == SearchStatus::Solved, "lifted_gbfs solves lifted-grid-p1");
    REQ(res.plan.size() == 6, "lifted-grid-p1 solved in 6 steps");
    std::cout << "[PASS] test_lifted_gbfs_lookahead_and_type_based\n";
}

// 7. Audit Bug 3: Lifted last-schema truncation must return ResourceLimit, never false Unsolvable.
void test_lifted_last_schema_truncation_soundness() {
    // 2 schemas: first has 0 applicable actions; second has > 8192 applicable groundings of a no-op
    // plus an unreachable goal (so search would exhaust if all groundings were enumerated).
    // With 100 objects and 3-arity no-op action (p ?x) (p ?y) (p ?z), there are 1,000,000 groundings,
    // which hits max_succ_total / max_succ_per_schema on the ONLY/LAST schema!
    // Must return ResourceLimit, NOT Unsolvable!
    const std::string dom = R"(
        (define (domain lifted-trunc)
          (:requirements :strips)
          (:predicates (p ?x) (never-true) (g))
          (:action dummy-empty
            :parameters (?x)
            :precondition (never-true)
            :effect (g))
          (:action huge-noop
            :parameters (?x ?y ?z)
            :precondition (and (p ?x) (p ?y) (p ?z))
            :effect (p ?x)))
    )";
    std::string objs;
    std::string init_p;
    for (int i = 0; i < 40; ++i) {
        objs += " o" + std::to_string(i);
        init_p += " (p o" + std::to_string(i) + ")";
    }
    const std::string prob =
        "(define (problem lifted-trunc-p1) (:domain lifted-trunc)"
        " (:objects" + objs + ")"
        " (:init" + init_p + ")"
        " (:goal (g)))";

    // With v0.29 dynamic state-indistinguishable symmetry, all 40 symmetric objects collapse
    // cleanly without truncation and the unreachable goal is soundly proved Unsolvable.
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto d = parse_domain_str(dom);
        auto p = parse_problem_str(prob);
        validate_semantics(d, p);
        LiftedOptions opts;
        opts.run_agenda = false;
        opts.run_gbfs = true;
        opts.v29_lifted = false;
        SearchResult res = run_lifted(d, p, guard, opts);
        REQ(res.status == SearchStatus::ResourceLimit,
            "truncated lifted expansion (v29_lifted=false) must return ResourceLimit, never Unsolvable");
    }
    // Non-symmetric 40-object task (static chain breaks dynamic symmetry) genuinely truncates
    // under v29_lifted=true and MUST return ResourceLimit, never false Unsolvable.
    {
        const std::string dom_ns = R"(
            (define (domain lifted-trunc-ns)
              (:requirements :strips)
              (:predicates (p ?x) (nxt ?x ?y) (never-true) (g))
              (:action dummy-empty
                :parameters (?x)
                :precondition (never-true)
                :effect (g))
              (:action huge-noop
                :parameters (?x ?y ?z)
                :precondition (and (p ?x) (p ?y) (p ?z))
                :effect (p ?x)))
        )";
        std::string init_ns = init_p;
        for (int i = 0; i + 1 < 40; ++i) {
            init_ns += " (nxt o" + std::to_string(i) + " o" + std::to_string(i + 1) + ")";
        }
        const std::string prob_ns =
            "(define (problem lifted-trunc-ns-p1) (:domain lifted-trunc-ns)"
            " (:objects" + objs + ")"
            " (:init" + init_ns + ")"
            " (:goal (g)))";
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto d = parse_domain_str(dom_ns);
        auto p = parse_problem_str(prob_ns);
        validate_semantics(d, p);
        LiftedOptions opts;
        opts.run_agenda = false;
        opts.run_gbfs = true;
        opts.v29_lifted = true;
        SearchResult res = run_lifted(d, p, guard, opts);
        REQ(res.status == SearchStatus::ResourceLimit,
            "truncated non-symmetric lifted expansion (v29_lifted=true) must return ResourceLimit, never Unsolvable");
    }
    std::cout << "[PASS] test_lifted_last_schema_truncation_soundness\n";
}

} // namespace

int main() {
    test_recursive_neg_derived_soundness();
    test_decoupled_delete_without_precondition_soundness();
    test_search_result_default_and_plan_verifier();
    test_h2_dead_end_pairs_and_nogood_seeding();
    test_yahsp_lookahead_and_type_based_search();
    test_lifted_gbfs_lookahead_and_type_based();
    test_lifted_last_schema_truncation_soundness();
    std::cout << "ALL v0.17 FEATURE & SOUNDNESS TESTS PASSED\n";
    return 0;
}
