#include "fdr.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "landmarks.hpp"
#include "nogoods.hpp"
#include "parser.hpp"
#include "red_black.hpp"
#include "resource_guard.hpp"
#include "successor_generator.hpp"

#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

using namespace autoplan;

namespace {

void check(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "FAILED: " << msg << "\n";
        std::abort();
    }
}

void verify_plan(const Task& task, const std::vector<std::string>& plan, double expected_cost = -1.0) {
    WorkingState ws = task.initial_state;
    double cost = 0.0;
    for (const auto& step : plan) {
        int found = -1;
        for (int i = 0; i < static_cast<int>(task.operators.size()); ++i) {
            if (task.op_name(i) == step) {
                found = i;
                break;
            }
        }
        check(found >= 0, "plan operator exists");
        const auto& op = task.operators[static_cast<std::size_t>(found)];
        check(task.is_applicable(op, ws), "plan operator is applicable");
        WorkingState next(task.num_facts);
        std::vector<int> fired;
        task.apply(op, ws, next, fired);
        ws = std::move(next);
        cost += op.cost;
    }
    check(task.is_goal(ws), "plan reaches goal");
    if (expected_cost >= 0.0) {
        check(cost == expected_cost, "plan cost matches expected");
    }
}

} // namespace

int main() {
    ResourceGuard guard(10.0);

    // 1. 6-block Blocksworld: invertible black variables + concrete lookahead
    const std::string bw_domain = R"(
        (define (domain bw)
          (:requirements :strips)
          (:predicates (on ?x ?y) (ontable ?x) (clear ?x) (holding ?x) (handempty))
          (:action pick-up
            :parameters (?x)
            :precondition (and (clear ?x) (ontable ?x) (handempty))
            :effect (and (not (ontable ?x)) (not (clear ?x)) (not (handempty)) (holding ?x)))
          (:action put-down
            :parameters (?x)
            :precondition (holding ?x)
            :effect (and (not (holding ?x)) (clear ?x) (handempty) (ontable ?x)))
          (:action stack
            :parameters (?x ?y)
            :precondition (and (holding ?x) (clear ?y))
            :effect (and (not (holding ?x)) (not (clear ?y)) (clear ?x) (handempty) (on ?x ?y)))
          (:action unstack
            :parameters (?x ?y)
            :precondition (and (on ?x ?y) (clear ?x) (handempty))
            :effect (and (holding ?x) (clear ?y) (not (clear ?x)) (not (handempty)) (not (on ?x ?y)))))
    )";
    const std::string bw_problem = R"(
        (define (problem bw6) (:domain bw)
          (:objects a b c d e f)
          (:init (handempty) (ontable a) (on b a) (on c b) (clear c)
                 (ontable d) (on e d) (on f e) (clear f))
          (:goal (and (on a b) (on b c) (on c d) (on d e) (on e f))))
    )";
    {
        auto d = parse_domain_str(bw_domain);
        auto p = parse_problem_str(bw_problem);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        RedBlackEngine eng(task, fdr, sg, nullptr, lm, guard);

        check(eng.is_active(), "bw6 red-black engine active");
        check(eng.num_black_vars() > 0, "bw6 has black vars");

        SearchResult res;
        RedBlackOptions opts;
        opts.use_landmarks = true;
        opts.use_lookahead = true;
        check(eng.run(task.initial_state, opts, res), "bw6 solved by rb-gbfs");
        check(res.status == SearchStatus::Solved, "bw6 status solved");
        verify_plan(task, res.plan);
    }

    // 2. Fuel-constrained truck-package delivery (coupled non-invertible fuel + invertible truck)
    const std::string fuel_domain = R"(
        (define (domain fuel-delivery)
          (:requirements :strips :typing)
          (:types loc pkg fuel)
          (:predicates (at-t ?l - loc) (at-p ?p - pkg ?l - loc) (in ?p - pkg)
                       (road ?l1 ?l2 - loc) (has-fuel ?f - fuel) (next ?f1 ?f2 - fuel))
          (:action drive
            :parameters (?l1 ?l2 - loc ?f1 ?f2 - fuel)
            :precondition (and (at-t ?l1) (road ?l1 ?l2) (has-fuel ?f1) (next ?f2 ?f1))
            :effect (and (not (at-t ?l1)) (at-t ?l2) (not (has-fuel ?f1)) (has-fuel ?f2)))
          (:action load
            :parameters (?p - pkg ?l - loc)
            :precondition (and (at-t ?l) (at-p ?p ?l))
            :effect (and (not (at-p ?p ?l)) (in ?p)))
          (:action unload
            :parameters (?p - pkg ?l - loc)
            :precondition (and (at-t ?l) (in ?p))
            :effect (and (not (in ?p)) (at-p ?p ?l))))
    )";
    const std::string fuel_problem = R"(
        (define (problem fp1) (:domain fuel-delivery)
          (:objects l0 l1 l2 l3 l4 - loc p1 p2 - pkg f0 f1 f2 f3 f4 - fuel)
          (:init (at-t l0) (has-fuel f4)
                 (next f0 f1) (next f1 f2) (next f2 f3) (next f3 f4)
                 (road l0 l1) (road l1 l0) (road l1 l2) (road l2 l1)
                 (road l2 l3) (road l3 l2) (road l3 l4) (road l4 l3)
                 (at-p p1 l1) (at-p p2 l2))
          (:goal (and (at-p p1 l3) (at-p p2 l4))))
    )";
    {
        auto d = parse_domain_str(fuel_domain);
        auto p = parse_problem_str(fuel_problem);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        RedBlackEngine eng(task, fdr, sg, nullptr, lm, guard);

        check(eng.is_active(), "fuel-delivery red-black active");
        check(eng.num_non_inv_black_vars() >= 1, "fuel detected as non-invertible black var");

        SearchResult res;
        RedBlackOptions opts;
        check(eng.run(task.initial_state, opts, res), "fuel-delivery solved");
        check(res.status == SearchStatus::Solved, "fuel-delivery status solved");
        verify_plan(task, res.plan);
    }

    // 3. Non-invertible painted-tile trap (must avoid painting tile before crossing it!)
    const std::string trap_domain = R"(
        (define (domain tile-trap)
          (:requirements :strips :typing :negative-preconditions)
          (:types tile)
          (:predicates (at ?t - tile) (adj ?a ?b - tile) (clear ?t - tile) (painted ?t - tile))
          (:action move
            :parameters (?a ?b - tile)
            :precondition (and (at ?a) (adj ?a ?b) (clear ?b))
            :effect (and (not (at ?a)) (at ?b) (clear ?a) (not (clear ?b))))
          (:action paint
            :parameters (?a ?b - tile)
            :precondition (and (at ?a) (adj ?a ?b) (clear ?b) (not (painted ?b)))
            :effect (and (painted ?b) (not (clear ?b)))))
    )";
    const std::string trap_problem = R"(
        (define (problem tt1) (:domain tile-trap)
          (:objects t0 t1 t2 t3 - tile)
          (:init (at t0) (clear t1) (clear t2) (clear t3)
                 (adj t0 t1) (adj t1 t0) (adj t1 t2) (adj t2 t1) (adj t2 t3) (adj t3 t2))
          (:goal (and (painted t3) (painted t2) (painted t1))))
    )";
    {
        auto d = parse_domain_str(trap_domain);
        auto p = parse_problem_str(trap_problem);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        RedBlackEngine eng(task, fdr, sg, nullptr, lm, guard);

        check(eng.is_active(), "tile-trap red-black active");
        SearchResult res;
        RedBlackOptions opts;
        check(eng.run(task.initial_state, opts, res), "tile-trap solved");
        check(res.status == SearchStatus::Solved, "tile-trap status solved");
        verify_plan(task, res.plan);
    }

    // 4. Conditional effects + negative preconditions + action costs
    const std::string ce_domain = R"(
        (define (domain ce-rb)
          (:requirements :strips :negative-preconditions :conditional-effects :action-costs)
          (:predicates (a) (b) (c) (flag))
          (:functions (total-cost) - number)
          (:action step1
            :parameters ()
            :precondition (not (flag))
            :effect (and (a) (when (a) (b)) (increase (total-cost) 3)))
          (:action step2
            :parameters ()
            :precondition (a)
            :effect (and (flag) (not (a)) (when (a) (c)) (increase (total-cost) 4))))
    )";
    const std::string ce_problem = R"(
        (define (problem ce1) (:domain ce-rb)
          (:init (= (total-cost) 0))
          (:goal (and (c) (not (b)) (flag)))
          (:metric minimize (total-cost)))
    )";
    {
        auto d = parse_domain_str(ce_domain);
        auto p = parse_problem_str(ce_problem);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        RedBlackEngine eng(task, fdr, sg, nullptr, lm, guard);

        check(eng.is_active(), "ce-rb active");
        SearchResult res;
        RedBlackOptions opts;
        check(eng.run(task.initial_state, opts, res), "ce-rb solved");
        check(res.status == SearchStatus::Solved, "ce-rb status solved");
        verify_plan(task, res.plan, 7.0);
    }

    // 5. Unsolvable task must return Unsolvable cleanly (complete search)
    const std::string unsat_domain = R"(
        (define (domain unsat-rb)
          (:requirements :strips)
          (:predicates (p) (q) (r))
          (:action toggle-p
            :parameters ()
            :precondition (p)
            :effect (and (not (p)) (q)))
          (:action toggle-q
            :parameters ()
            :precondition (q)
            :effect (and (not (q)) (p))))
    )";
    const std::string unsat_problem = R"(
        (define (problem u1) (:domain unsat-rb)
          (:init (p))
          (:goal (and (p) (q))))
    )";
    {
        auto d = parse_domain_str(unsat_domain);
        auto p = parse_problem_str(unsat_problem);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        RedBlackEngine eng(task, fdr, sg, nullptr, lm, guard);

        check(eng.is_active(), "unsat-rb active");
        SearchResult res;
        RedBlackOptions opts;
        check(eng.run(task.initial_state, opts, res), "unsat-rb proved unsolvable");
        check(res.status == SearchStatus::Unsolvable, "unsat-rb status Unsolvable");
    }

    // 6. Sound DeadEndNogoodDB test: learns fuel=0 nogood on >64-value domain (AllowSmall)
    //    and verifies solvable states NEVER match the learned nogood!
    {
        std::ostringstream oss;
        oss << "(define (problem bigf) (:domain fuel-delivery)"
            << " (:objects l0 l1 l2 l3 l4 - loc p1 p2 - pkg ";
        for (int i = 0; i < 70; ++i) oss << "f" << i << " ";
        oss << "- fuel) (:init (at-t l0) (has-fuel f4) ";
        for (int i = 0; i < 69; ++i) oss << "(next f" << i << " f" << (i + 1) << ") ";
        oss << "(road l0 l1) (road l1 l0) (road l1 l2) (road l2 l1)"
            << " (road l2 l3) (road l3 l2) (road l3 l4) (road l4 l3)"
            << " (at-p p1 l1) (at-p p2 l2))"
            << " (:goal (and (at-p p1 l3) (at-p p2 l4))))";
        const std::string big_fuel_prob = oss.str();
        auto d = parse_domain_str(fuel_domain);
        auto p = parse_problem_str(big_fuel_prob);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        DeadEndNogoodDB ngdb(task, fdr, guard);
        check(ngdb.is_eligible(), "big-fuel nogood db eligible");

        // Construct a dead-end state with fuel=f0 and p1 still at l1 -> must learn a sound nogood!
        WorkingState dead_ws = task.initial_state;
        for (int f = 0; f < task.num_base_facts; ++f) {
            if (task.fact_names[static_cast<std::size_t>(f)] == "(has-fuel f4)") dead_ws.clear(f);
            if (task.fact_names[static_cast<std::size_t>(f)] == "(has-fuel f0)") dead_ws.set(f);
        }
        std::vector<std::uint64_t> dead_p(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        std::vector<std::uint64_t> init_p(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(dead_ws, dead_p.data());
        fdr.pack(task.initial_state, init_p.data());

        check(ngdb.learn_from_dead_end(dead_p.data()), "learned >64-domain nogood");
        check(ngdb.matches_any(dead_p.data()), "dead state matches learned nogood");
        check(!ngdb.matches_any(init_p.data()), "solvable init state must NOT match nogood");

        RedBlackEngine eng(task, fdr, sg, nullptr, lm, guard, &ngdb);
        SearchResult res;
        RedBlackOptions opts;
        check(eng.run(task.initial_state, opts, res), "big-fuel solved with nogood db");
        check(res.status == SearchStatus::Solved, "big-fuel status solved");
        verify_plan(task, res.plan);
    }

    // 7. CE-safe backward-h^2: extracts dead-end units & pairs on a CE task WITHOUT compacting
    //    forward-reachable dead-end facts or falsely pruning reachable CE transitions.
    {
        const std::string ce_h2_dom = R"(
            (define (domain ce-h2-trap)
              (:requirements :strips :conditional-effects :negative-preconditions)
              (:predicates (white) (red) (blue) (unlocked) (locked) (alarm) (done))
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
              (:action trigger-alarm-ce
                :parameters ()
                :precondition (white)
                :effect (when (locked) (alarm)))
              (:action finish-ce
                :parameters ()
                :precondition (and (white) (unlocked))
                :effect (and (not (white)) (blue) (when (unlocked) (done)))))
        )";
        const std::string ce_h2_prob = R"(
            (define (problem ce-h2-p1) (:domain ce-h2-trap)
              (:init (white) (unlocked))
              (:goal (and (blue) (unlocked) (done) (not (alarm)))))
        )";
        auto d = parse_domain_str(ce_h2_dom);
        auto p = parse_problem_str(ce_h2_prob);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);

        // First verify gating: allow_ce_backward = false skips backward-h^2 on CE task
        Task task_nobwd = task;
        H2Result h2_nobwd = run_h2_pruning(task_nobwd, guard, 0.35, false);
        check(h2_nobwd.computed && !h2_nobwd.proved_unsolvable, "ce-h2 nobwd computed");
        check(h2_nobwd.dead_end_pairs.empty() && h2_nobwd.dead_end_units.empty(),
              "ce-h2 nobwd exports no backward dead ends");

        // Now run CE-safe backward-h^2 (allow_ce_backward = true)
        Task pruned = task;
        H2Result h2 = run_h2_pruning(pruned, guard, 0.35, true);
        check(h2.computed && !h2.proved_unsolvable, "ce-h2 backward computed & solvable");
        check(!h2.dead_end_units.empty(), "ce-h2 exports dead_end_units (alarm)");
        check(!h2.dead_end_pairs.empty(), "ce-h2 exports dead_end_pairs {(red),(locked)}");

        int f_red = -1, f_locked = -1, f_white = -1, f_unlocked = -1, f_alarm = -1;
        for (int f = 0; f < pruned.num_base_facts; ++f) {
            const auto& fn = pruned.fact_names[static_cast<std::size_t>(f)];
            if (fn == "(red)") f_red = f;
            else if (fn == "(locked)") f_locked = f;
            else if (fn == "(white)") f_white = f;
            else if (fn == "(unlocked)") f_unlocked = f;
            else if (fn == "(alarm)") f_alarm = f;
        }
        // CRITICAL CE SOUNDNESS: forward-reachable dead-end fact (alarm) must NOT be compacted away!
        check(f_alarm >= 0, "ce-h2 preserves forward-reachable dead-end fact (alarm) when has_ce");
        check(f_red >= 0 && f_locked >= 0 && f_white >= 0 && f_unlocked >= 0,
              "ce-h2 preserves all reachable facts");

        FDREncoder fdr(pruned, guard, &h2);
        DeadEndNogoodDB ngdb(pruned, fdr, guard);
        ngdb.seed_h2_dead_end_pairs(h2);
        check(ngdb.has_h2_pairs() && ngdb.h2_pair_count() > 0, "ce-h2 pairs seeded into nogood DB");
        check(ngdb.size() >= 1, "ce-h2 unit dead end seeded into nogood DB");

        std::vector<std::uint64_t> pk_init(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(pruned.initial_state, pk_init.data());
        check(!ngdb.matches_any(pk_init.data()), "ce-h2 solvable init must NOT match nogoods");

        WorkingState ws_unit_dead(pruned.num_facts);
        ws_unit_dead.set(f_white);
        ws_unit_dead.set(f_unlocked);
        ws_unit_dead.set(f_alarm);
        std::vector<std::uint64_t> pk_unit(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_unit_dead, pk_unit.data());
        check(ngdb.matches_clauses_only(pk_unit.data()), "ce-h2 unit dead end (alarm) matched");

        WorkingState ws_pair_dead(pruned.num_facts);
        ws_pair_dead.set(f_red);
        ws_pair_dead.set(f_locked);
        std::vector<std::uint64_t> pk_pair(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_pair_dead, pk_pair.data());
        check(ngdb.matches_any(pk_pair.data()), "ce-h2 pair dead end {(red),(locked)} matched");

        // Reachable CE transition (finish-ce adding done) must survive and produce a verified plan!
        SuccessorGenerator sg(pruned, fdr);
        LandmarkGraph lm(pruned, guard, &fdr);
        RedBlackEngine eng(pruned, fdr, sg, nullptr, lm, guard, &ngdb, true);
        SearchResult res;
        RedBlackOptions opts;
        check(eng.run(pruned.initial_state, opts, res), "ce-h2 pruned task solved");
        check(res.status == SearchStatus::Solved, "ce-h2 status solved");
        verify_plan(task, res.plan);
    }

    // 8. DTG Sink Traps + MUS Nogood Minimization + Unified Resource Sufficiency (DagCounterPool)
    {
        // 8a. DTG sink trap prepass (works even when h2 == nullptr)
        const std::string sink_dom = R"(
            (define (domain dtg-sink)
              (:requirements :strips)
              (:constants init broken goal a0 a1)
              (:predicates (st ?x) (aux ?x))
              (:action succeed
                :parameters ()
                :precondition (st init)
                :effect (and (not (st init)) (st goal)))
              (:action break-it
                :parameters ()
                :precondition (st init)
                :effect (and (not (st init)) (st broken)))
              (:action flip-aux
                :parameters ()
                :precondition (aux a0)
                :effect (and (not (aux a0)) (aux a1))))
        )";
        const std::string sink_prob = R"(
            (define (problem dtg-sink-p1) (:domain dtg-sink)
              (:init (st init) (aux a0))
              (:goal (st goal)))
        )";
        auto d = parse_domain_str(sink_dom);
        auto p = parse_problem_str(sink_prob);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        DeadEndNogoodDB ngdb(task, fdr, guard);
        ngdb.seed_structural_dead_ends(nullptr);
        check(ngdb.sink_trap_count() >= 1, "DTG sink trap detected with h2 == nullptr");

        int f_broken = -1, f_aux0 = -1;
        for (int f = 0; f < task.num_base_facts; ++f) {
            if (task.fact_names[static_cast<std::size_t>(f)] == "(st broken)") f_broken = f;
            if (task.fact_names[static_cast<std::size_t>(f)] == "(aux a0)") f_aux0 = f;
        }
        check(f_broken >= 0 && f_aux0 >= 0, "dtg-sink facts present");

        std::vector<std::uint64_t> pk_init(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk_init.data());
        check(!ngdb.matches_any(pk_init.data()), "dtg-sink solvable init must NOT match");

        WorkingState ws_broken(task.num_facts);
        ws_broken.set(f_broken);
        ws_broken.set(f_aux0);
        std::vector<std::uint64_t> pk_broken(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_broken, pk_broken.data());
        check(ngdb.matches_clauses_only(pk_broken.data()), "dtg-sink broken state matched immediately");
        std::vector<int> chg = {fdr.fact_to_var(f_broken)};
        check(ngdb.matches_changed(pk_broken.data(), chg), "dtg-sink matched via matches_changed");
    }

    // 8b. MUS nogood minimization + DagCounterPool resource sufficiency on fuel-delivery
    {
        auto d = parse_domain_str(fuel_domain);
        auto p = parse_problem_str(fuel_problem);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        DeadEndNogoodDB ngdb(task, fdr, guard);
        ngdb.set_mus_enabled(true);
        ngdb.seed_structural_dead_ends(nullptr);
        check(ngdb.has_resource_pools(), "fuel-delivery detects DAG-DTG resource counter pool");

        int f_fuel4 = -1, f_fuel1 = -1, f_fuel0 = -1, f_t0 = -1, f_t3 = -1;
        int f_p1_l1 = -1, f_p1_l3 = -1, f_p2_l2 = -1, f_in_p2 = -1;
        for (int f = 0; f < task.num_base_facts; ++f) {
            const auto& fn = task.fact_names[static_cast<std::size_t>(f)];
            if (fn == "(has-fuel f4)") f_fuel4 = f;
            else if (fn == "(has-fuel f1)") f_fuel1 = f;
            else if (fn == "(has-fuel f0)") f_fuel0 = f;
            else if (fn == "(at-t l0)") f_t0 = f;
            else if (fn == "(at-t l3)") f_t3 = f;
            else if (fn == "(at-p p1 l1)") f_p1_l1 = f;
            else if (fn == "(at-p p1 l3)") f_p1_l3 = f;
            else if (fn == "(at-p p2 l2)") f_p2_l2 = f;
            else if (fn == "(in p2)") f_in_p2 = f;
        }
        check(f_fuel4 >= 0 && f_fuel1 >= 0 && f_fuel0 >= 0 && f_t0 >= 0 && f_t3 >= 0,
              "fuel-delivery facts found");

        std::vector<std::uint64_t> pk_init(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk_init.data());
        check(!ngdb.matches_any(pk_init.data()), "fuel init must NOT trigger resource pool");

        // Dead end: truck at l0 with only 1 fuel, yet needs both l3 and l4 -> budget 1 < 2!
        WorkingState ws_short = task.initial_state;
        ws_short.clear(f_fuel4);
        ws_short.set(f_fuel1);
        std::vector<std::uint64_t> pk_short(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_short, pk_short.data());
        check(ngdb.matches_any(pk_short.data()), "fuel=1 at l0 caught by DagCounterPool");
        std::vector<int> chg_fuel = {fdr.fact_to_var(f_fuel1)};
        check(ngdb.matches_changed(pk_short.data(), chg_fuel),
              "fuel=1 at l0 caught by matches_changed");

        // Tight solvable state: truck at l3, p1 already at l3, p2 in truck, fuel=1 -> needs only l4 (1 <= 1)
        WorkingState ws_tight = task.initial_state;
        ws_tight.clear(f_fuel4);
        ws_tight.set(f_fuel1);
        ws_tight.clear(f_t0);
        ws_tight.set(f_t3);
        ws_tight.clear(f_p1_l1);
        ws_tight.set(f_p1_l3);
        ws_tight.clear(f_p2_l2);
        ws_tight.set(f_in_p2);
        std::vector<std::uint64_t> pk_tight(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_tight, pk_tight.data());
        check(!ngdb.matches_any(pk_tight.data()), "tight solvable fuel=1 state must NOT be pruned");

        // MUS minimization on fuel=0 dead end
        WorkingState ws_zero = task.initial_state;
        ws_zero.clear(f_fuel4);
        ws_zero.set(f_fuel0);
        std::vector<std::uint64_t> pk_zero(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_zero, pk_zero.data());
        check(ngdb.learn_from_dead_end(pk_zero.data()), "MUS learns compact fuel=0 nogood");
        check(ngdb.matches_clauses_only(pk_zero.data()), "fuel=0 matches learned MUS clause");
        check(!ngdb.matches_clauses_only(pk_init.data()), "solvable init must NOT match MUS clause");
    }

    // 9. Conflict-Driven u-Trap Learning: 3-var mutex-closed deadlock invisible to BOTH RPG and binary h^2!
    {
        const std::string utrap_dom = R"(
            (define (domain three-way-deadlock)
              (:requirements :strips :negative-preconditions)
              (:predicates (a0) (a1) (a2) (b0) (b1) (b2) (c0) (c1) (c2))
              (:action a-enter-trap :parameters () :precondition (a0) :effect (and (not (a0)) (a1)))
              (:action b-enter-trap :parameters () :precondition (b0) :effect (and (not (b0)) (b1)))
              (:action c-enter-trap :parameters () :precondition (c0) :effect (and (not (c0)) (c1)))
              (:action a-win-direct :parameters () :precondition (a0) :effect (and (not (a0)) (a2)))
              (:action b-win-direct :parameters () :precondition (b0) :effect (and (not (b0)) (b2)))
              (:action c-win-direct :parameters () :precondition (c0) :effect (and (not (c0)) (c2)))
              (:action a-escape :parameters () :precondition (and (a1) (not (b1))) :effect (and (not (a1)) (a2)))
              (:action b-escape :parameters () :precondition (and (b1) (not (c1))) :effect (and (not (b1)) (b2)))
              (:action c-escape :parameters () :precondition (and (c1) (not (a1))) :effect (and (not (c1)) (c2))))
        )";
        const std::string utrap_prob = R"(
            (define (problem twd1) (:domain three-way-deadlock)
              (:init (a0) (b0) (c0))
              (:goal (and (a2) (b2) (c2))))
        )";
        auto d = parse_domain_str(utrap_dom);
        auto p = parse_problem_str(utrap_prob);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);

        Task pruned = task;
        H2Result h2 = run_h2_pruning(pruned, guard, 0.35, true);
        check(h2.computed && !h2.proved_unsolvable, "3-var deadlock task is solvable");

        FDREncoder fdr(pruned, guard, &h2);
        DeadEndNogoodDB ngdb(pruned, fdr, guard);
        ngdb.seed_h2_dead_end_pairs(h2);
        ngdb.seed_structural_dead_ends(&h2);

        int f_a1 = -1, f_b1 = -1, f_c1 = -1, f_c0 = -1;
        for (int f = 0; f < pruned.num_base_facts; ++f) {
            const auto& fn = pruned.fact_names[static_cast<std::size_t>(f)];
            if (fn == "(a1)") f_a1 = f;
            else if (fn == "(b1)") f_b1 = f;
            else if (fn == "(c1)") f_c1 = f;
            else if (fn == "(c0)") f_c0 = f;
        }
        check(f_a1 >= 0 && f_b1 >= 0 && f_c1 >= 0 && f_c0 >= 0, "3-var deadlock facts survive h^2");

        // Deadlock state: (a1, b1, c1) — invisible to binary h^2 and DTG sinks and plain FDR-RPG!
        WorkingState ws_dead3(pruned.num_facts);
        ws_dead3.set(f_a1);
        ws_dead3.set(f_b1);
        ws_dead3.set(f_c1);
        std::vector<std::uint64_t> pk_dead3(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_dead3, pk_dead3.data());
        check(!ngdb.matches_any(pk_dead3.data()),
              "3-var deadlock must be invisible to binary h^2 and DTG sinks prior to u-trap learning");

        // Solvable 2-of-3 state: (a1, b1, c0) -> c0 wins directly -> b1 escapes -> a1 escapes!
        WorkingState ws_solv2(pruned.num_facts);
        ws_solv2.set(f_a1);
        ws_solv2.set(f_b1);
        ws_solv2.set(f_c0);
        std::vector<std::uint64_t> pk_solv2(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_solv2, pk_solv2.data());

        // Trigger learn_from_dead_end -> plain RPG reaches goal -> auto-invokes try_learn_utrap!
        check(ngdb.learn_from_dead_end(pk_dead3.data()), "u-trap learned on 3-var deadlock");
        check(ngdb.utrap_count() >= 1, "utrap_count incremented");
        check(ngdb.matches_clauses_only(pk_dead3.data()), "3-var deadlock matches learned u-trap");
        check(!ngdb.matches_any(pk_solv2.data()),
              "solvable 2-of-3 state (a1,b1,c0) must NOT match learned u-trap");

        std::vector<std::uint64_t> pk_init(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(pruned.initial_state, pk_init.data());
        check(!ngdb.matches_any(pk_init.data()), "solvable init must NOT match learned u-trap");
    }

    // 10. Red-Black v18 Fixed-Point Dead-End Detection (Non-Invertible DTG + Carrier-Resource Dijkstra)
    //     & Atomic Rollback on Failed Repair
    {
        auto d = parse_domain_str(fuel_domain);
        auto p = parse_problem_str(fuel_problem);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        RedBlackEngine eng_v18(task, fdr, sg, nullptr, lm, guard, nullptr, true);
        RedBlackEngine eng_v17(task, fdr, sg, nullptr, lm, guard, nullptr, false);
        check(eng_v18.is_active(), "fuel rb v18 active");

        int f_fuel4 = -1, f_fuel2 = -1, f_fuel1 = -1, f_t0 = -1, f_t3 = -1;
        int f_p1_l1 = -1, f_p1_l3 = -1, f_p2_l2 = -1, f_in_p2 = -1;
        for (int f = 0; f < task.num_base_facts; ++f) {
            const auto& fn = task.fact_names[static_cast<std::size_t>(f)];
            if (fn == "(has-fuel f4)") f_fuel4 = f;
            else if (fn == "(has-fuel f2)") f_fuel2 = f;
            else if (fn == "(has-fuel f1)") f_fuel1 = f;
            else if (fn == "(at-t l0)") f_t0 = f;
            else if (fn == "(at-t l3)") f_t3 = f;
            else if (fn == "(at-p p1 l1)") f_p1_l1 = f;
            else if (fn == "(at-p p1 l3)") f_p1_l3 = f;
            else if (fn == "(at-p p2 l2)") f_p2_l2 = f;
            else if (fn == "(in p2)") f_in_p2 = f;
        }

        // State with truck at l0 and fuel=f2: plain delete-relaxation RPG STILL reaches goal,
        // yet (at-t, has-fuel) max-remaining-resource Dijkstra proves l3 & l4 unreachable -> DEAD_END!
        WorkingState ws_low = task.initial_state;
        ws_low.clear(f_fuel4);
        ws_low.set(f_fuel2);
        std::vector<std::uint64_t> pk_low(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        std::vector<std::uint64_t> pk_init(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_low, pk_low.data());
        fdr.pack(task.initial_state, pk_init.data());

        std::vector<int> rb_plan;
        std::vector<int> pref_ops;
        const double h_low_v17 = eng_v17.evaluate(ws_low, pk_low.data(), rb_plan, pref_ops);
        check(h_low_v17 < RedBlackEngine::DEAD_END * 0.5,
              "v17 plain RPG does not catch fuel=2 at l0 as dead end");
        const double h_low_v18 = eng_v18.evaluate(ws_low, pk_low.data(), rb_plan, pref_ops);
        check(h_low_v18 >= RedBlackEngine::DEAD_END * 0.5,
              "v18 fixed-point carrier-resource Dijkstra proves fuel=2 at l0 is DEAD_END");

        // Solvable states must NEVER be falsely pruned!
        const double h_init_v18 = eng_v18.evaluate(task.initial_state, pk_init.data(), rb_plan, pref_ops);
        check(h_init_v18 < RedBlackEngine::DEAD_END * 0.5 && h_init_v18 > 0.0,
              "v18 evaluates solvable fuel=4 init as finite");

        WorkingState ws_tight = task.initial_state;
        ws_tight.clear(f_fuel4);
        ws_tight.set(f_fuel1);
        ws_tight.clear(f_t0);
        ws_tight.set(f_t3);
        ws_tight.clear(f_p1_l1);
        ws_tight.set(f_p1_l3);
        ws_tight.clear(f_p2_l2);
        ws_tight.set(f_in_p2);
        std::vector<std::uint64_t> pk_tight(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_tight, pk_tight.data());
        const double h_tight_v18 = eng_v18.evaluate(ws_tight, pk_tight.data(), rb_plan, pref_ops);
        check(h_tight_v18 < RedBlackEngine::DEAD_END * 0.5,
              "v18 evaluates tight solvable fuel=1 state as finite");

        // Non-invertible single-var DTG dead-end test + repair rollback on failed branch
        const std::string ni_dom = R"(
            (define (domain ni-dtg-rb)
              (:requirements :strips)
              (:predicates (s0) (s1) (s2) (s-dead) (key) (no-key) (done))
              (:action advance-01 :parameters () :precondition (s0) :effect (and (not (s0)) (s1)))
              (:action advance-12 :parameters () :precondition (s1) :effect (and (not (s1)) (s2)))
              (:action fail-0d :parameters () :precondition (s0) :effect (and (not (s0)) (s-dead)))
              (:action recover-with-key
                :parameters ()
                :precondition (and (s-dead) (key))
                :effect (and (not (s-dead)) (s1)))
              (:action finish :parameters () :precondition (s2) :effect (done)))
        )";
        const std::string ni_prob = R"(
            (define (problem ni1) (:domain ni-dtg-rb)
              (:init (s0) (no-key))
              (:goal (done)))
        )";
        auto nd = parse_domain_str(ni_dom);
        auto np = parse_problem_str(ni_prob);
        validate_semantics(nd, np);
        auto ntask = ground_task(nd, np, guard);
        FDREncoder nfdr(ntask, guard);
        SuccessorGenerator nsg(ntask, nfdr);
        LandmarkGraph nlm(ntask, guard, &nfdr);
        RedBlackEngine neng(ntask, nfdr, nsg, nullptr, nlm, guard, nullptr, true);
        check(neng.is_active(), "ni-dtg-rb active");

        int f_s0 = -1, f_sdead = -1;
        for (int f = 0; f < ntask.num_base_facts; ++f) {
            if (ntask.fact_names[static_cast<std::size_t>(f)] == "(s0)") f_s0 = f;
            if (ntask.fact_names[static_cast<std::size_t>(f)] == "(s-dead)") f_sdead = f;
        }
        check(f_s0 >= 0 && f_sdead >= 0, "ni-dtg-rb facts found");
        WorkingState ws_ndead = ntask.initial_state;
        ws_ndead.clear(f_s0);
        ws_ndead.set(f_sdead);
        std::vector<std::uint64_t> pk_ndead(static_cast<std::size_t>(nfdr.words_per_state()), 0ULL);
        nfdr.pack(ws_ndead, pk_ndead.data());
        // (s-dead) has an edge to (s1) only via unreachable (key), so DTG BFS proves (s2) unreachable -> DEAD_END!
        const double h_ndead = neng.evaluate(ws_ndead, pk_ndead.data(), rb_plan, pref_ops);
        check(h_ndead >= RedBlackEngine::DEAD_END * 0.5,
              "v18 non-invertible DTG dead-end detection catches s-dead");

        SearchResult nres;
        RedBlackOptions nopts;
        check(neng.run(ntask.initial_state, nopts, nres), "ni-dtg-rb solved");
        check(nres.status == SearchStatus::Solved, "ni-dtg-rb status solved");
        verify_plan(ntask, nres.plan);
    }

    // 11. Binary NrPool supply-demand dead-end detection in DeadEndNogoodDB
    {
        const std::string nr_dom = R"(
            (define (domain nr-pool-test)
              (:requirements :strips :typing)
              (:types tool nut)
              (:predicates (usable ?t - tool) (loose ?n - nut) (tightened ?n - nut))
              (:action tighten
                :parameters (?t - tool ?n - nut)
                :precondition (and (usable ?t) (loose ?n))
                :effect (and (not (usable ?t)) (not (loose ?n)) (tightened ?n)))
              (:action waste-tool
                :parameters (?t - tool)
                :precondition (usable ?t)
                :effect (not (usable ?t))))
        )";
        const std::string nr_prob = R"(
            (define (problem nrp1) (:domain nr-pool-test)
              (:objects t1 t2 - tool n1 n2 - nut)
              (:init (usable t1) (usable t2) (loose n1) (loose n2))
              (:goal (and (tightened n1) (tightened n2))))
        )";
        auto d = parse_domain_str(nr_dom);
        auto p = parse_problem_str(nr_prob);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        DeadEndNogoodDB ngdb(task, fdr, guard);
        ngdb.seed_structural_dead_ends(nullptr);
        check(ngdb.has_resource_pools(), "nr-pool-test builds binary NrPool");

        std::vector<std::uint64_t> pk_init(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk_init.data());
        check(!ngdb.matches_any(pk_init.data()), "nr-pool solvable init (2 tools, 2 nuts) NOT pruned");

        // Waste t1 -> 1 tool left for 2 loose nuts -> supply 1 < demand 2 -> DEAD END!
        int f_t1 = -1;
        for (int f = 0; f < task.num_base_facts; ++f) {
            if (task.fact_names[static_cast<std::size_t>(f)] == "(usable t1)") f_t1 = f;
        }
        check(f_t1 >= 0, "usable t1 found");
        WorkingState ws_short = task.initial_state;
        ws_short.clear(f_t1);
        std::vector<std::uint64_t> pk_short(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_short, pk_short.data());
        check(ngdb.matches_any(pk_short.data()), "nr-pool catches 1 tool < 2 nuts via matches_any");
        std::vector<int> chg = {fdr.fact_to_var(f_t1)};
        check(ngdb.matches_changed(pk_short.data(), chg),
              "nr-pool catches 1 tool < 2 nuts via matches_changed");
    }

    std::cout << "test_red_black passed all checks!\n";
    return 0;
}
