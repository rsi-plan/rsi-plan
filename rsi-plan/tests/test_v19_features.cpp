#include "bfws.hpp"
#include "continuation.hpp"
#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "landmarks.hpp"
#include "nogoods.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "successor_generator.hpp"
#include "task.hpp"

#include <algorithm>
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

// 1. Exact equivalence between fast_v19=false and fast_v19=true on STRIPS and CE tasks
//    with backward dead-end traps and conditional effects.
void test_h2_sparse_equivalence_strips_and_ce() {
    // 1a. STRIPS mini-floortile: painting a tile below traps the robot on the tile above if painted wrong.
    const std::string dom_strips = R"(
        (define (domain mini-ft)
          (:requirements :strips)
          (:predicates (at ?t) (clear ?t) (painted ?t) (up ?a ?b) (down ?a ?b))
          (:action move-up :parameters (?a ?b)
            :precondition (and (at ?a) (up ?b ?a) (clear ?b))
            :effect (and (at ?b) (clear ?a) (not (at ?a)) (not (clear ?b))))
          (:action move-down :parameters (?a ?b)
            :precondition (and (at ?a) (down ?b ?a) (clear ?b))
            :effect (and (at ?b) (clear ?a) (not (at ?a)) (not (clear ?b))))
          (:action paint-up :parameters (?a ?b)
            :precondition (and (at ?a) (up ?b ?a) (clear ?b))
            :effect (and (painted ?b) (not (clear ?b))))
          (:action paint-down :parameters (?a ?b)
            :precondition (and (at ?a) (down ?b ?a) (clear ?b))
            :effect (and (painted ?b) (not (clear ?b)))))
    )";
    const std::string prob_strips = R"(
        (define (problem mini-ft-p1) (:domain mini-ft)
          (:objects t0 t1 t2)
          (:init (at t0) (clear t1) (clear t2)
                 (up t1 t0) (up t2 t1) (down t0 t1) (down t1 t2))
          (:goal (and (painted t1) (painted t2))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    {
        auto d = parse_domain_str(dom_strips);
        auto p = parse_problem_str(prob_strips);
        validate_semantics(d, p);
        Task orig = ground_task(d, p, guard);

        Task t_old = orig;
        Task t_new = orig;
        H2Result r_old = run_h2_pruning(t_old, guard, 2.0, true, false);
        H2Result r_new = run_h2_pruning(t_new, guard, 2.0, true, true);
        REQ(r_old.computed && r_new.computed, "both h2 runs must compute");
        REQ(r_old.proved_unsolvable == r_new.proved_unsolvable, "unsolvable status must match");
        REQ(t_old.num_base_facts == t_new.num_base_facts, "surviving fact count must match");
        REQ(t_old.operators.size() == t_new.operators.size(), "surviving op count must match");
        REQ(r_old.dead_end_units == r_new.dead_end_units, "dead_end_units must match");
        REQ(r_old.dead_end_pairs == r_new.dead_end_pairs, "dead_end_pairs must match");
        REQ(r_old.mutex_groups == r_new.mutex_groups, "mutex_groups must match");
        REQ(!r_new.dead_end_pairs.empty() || t_new.operators.size() < orig.operators.size(),
            "mini-ft must prune dead ops or export dead-end pairs");

        SearchResult res = run_gbfs(orig, guard);
        REQ(res.status == SearchStatus::Solved, "mini-ft must be solved");
        REQ(verify_grounded_plan(orig, res), "mini-ft plan must verify");
    }

    // 1b. Conditional-effect task with both reachable and unreachable CEs.
    const std::string dom_ce = R"(
        (define (domain mini-ce-h2)
          (:requirements :strips :conditional-effects :negative-preconditions)
          (:predicates (a) (b) (c) (d) (trap) (goal-f))
          (:action step1 :parameters ()
            :precondition (a)
            :effect (and (b) (not (a))
                         (when (c) (d))
                         (when (not (c)) (goal-f))))
          (:action trigger-trap :parameters ()
            :precondition (a)
            :effect (and (trap) (not (a))))
          (:action dead-op :parameters ()
            :precondition (and (a) (b))
            :effect (c)))
    )";
    const std::string prob_ce = R"(
        (define (problem mini-ce-p1) (:domain mini-ce-h2)
          (:init (a))
          (:goal (goal-f)))
    )";
    {
        auto d = parse_domain_str(dom_ce);
        auto p = parse_problem_str(prob_ce);
        validate_semantics(d, p);
        Task orig = ground_task(d, p, guard);

        Task t_old = orig;
        Task t_new = orig;
        H2Result r_old = run_h2_pruning(t_old, guard, 2.0, true, false);
        H2Result r_new = run_h2_pruning(t_new, guard, 2.0, true, true);
        REQ(r_old.computed && r_new.computed, "CE h2 runs must compute");
        REQ(t_old.num_base_facts == t_new.num_base_facts, "CE fact count must match");
        REQ(t_old.operators.size() == t_new.operators.size(), "CE op count must match");
        REQ(r_old.dead_end_units == r_new.dead_end_units, "CE dead_end_units must match");
        REQ(r_old.dead_end_pairs == r_new.dead_end_pairs, "CE dead_end_pairs must match");
        REQ(r_old.mutex_groups == r_new.mutex_groups, "CE mutex_groups must match");

        SearchResult res = run_gbfs(orig, guard);
        REQ(res.status == SearchStatus::Solved, "mini-ce must be solved");
        REQ(verify_grounded_plan(orig, res), "mini-ce plan must verify");
    }
    std::cout << "[PASS] test_h2_sparse_equivalence_strips_and_ce\n";
}

// 2. Large-N (> 3200 and > 4096) zero-mask sparse h^2 runs cleanly, prunes dead ops, and verifies.
void test_h2_large_fact_scaling() {
    auto build_large_task = [](int num_facts) {
        Task t;
        t.num_base_facts = num_facts;
        t.num_facts = num_facts;
        t.fact_names.reserve(static_cast<std::size_t>(num_facts));
        for (int i = 0; i < num_facts; ++i) {
            t.fact_names.push_back("(f" + std::to_string(i) + ")");
        }
        t.initial_state = State(num_facts);
        t.initial_state.set(0);
        t.goal_pos = {2};

        auto add_op = [&](const std::string& name,
                          std::vector<int> pre,
                          std::vector<int> adds,
                          std::vector<int> dels) {
            GroundOperator op;
            op.name_offset = static_cast<std::uint32_t>(t.op_name_pool.size());
            op.name_len = static_cast<std::uint32_t>(name.size());
            t.op_name_pool.insert(t.op_name_pool.end(), name.begin(), name.end());
            op.pos_pre = std::move(pre);
            op.add_effects = std::move(adds);
            op.del_effects = std::move(dels);
            t.operators.push_back(std::move(op));
        };

        // Solvable chain: 0 -> 1 -> 2
        add_op("step01", {0}, {1}, {0});
        add_op("step12", {1}, {2}, {1});
        // Dead-end branch: 0 -> 3 (no outgoing ops to reach 2!)
        add_op("trap03", {0}, {3}, {0});
        // Unreachable mutex op: requires both 0 and 1
        add_op("impossible01", {0, 1}, {2}, {});
        // Distractor chain of mutex facts so mutex graph is non-trivial
        t.initial_state.set(4);
        for (int i = 4; i + 1 < std::min(num_facts, 200); ++i) {
            add_op("shift_" + std::to_string(i), {i}, {i + 1}, {i});
        }
        return t;
    };

    ResourceGuard guard(10.0, fixture_memory_mb(1024));
    {
        Task orig = build_large_task(3400);
        Task t_old = orig;
        H2Result r_old = run_h2_pruning(t_old, guard, 1.5, true, false);
        REQ(!r_old.computed, "fast_v19=false must skip N=3400 (>3200)");

        Task t_new = orig;
        H2Result r_new = run_h2_pruning(t_new, guard, 1.5, true, true);
        REQ(r_new.computed && !r_new.proved_unsolvable, "fast_v19=true must compute N=3400");
        REQ(t_new.operators.size() < orig.operators.size(),
            "fast_v19=true must prune dead/unreachable ops at N=3400");

        SearchResult res = run_gbfs(orig, guard);
        REQ(res.status == SearchStatus::Solved, "N=3400 task must be solved");
        REQ(verify_grounded_plan(orig, res), "N=3400 plan must verify");
    }
    {
        // N = 4200 exercises the >4096 greedy-clique bypass cleanly.
        Task orig = build_large_task(4200);
        Task t_new = orig;
        H2Result r_new = run_h2_pruning(t_new, guard, 2.0, true, true);
        REQ(r_new.computed && !r_new.proved_unsolvable, "fast_v19=true must compute N=4200");
        REQ(t_new.operators.size() < orig.operators.size(), "N=4200 must prune dead ops");
    }
    std::cout << "[PASS] test_h2_large_fact_scaling\n";
}

// 3. Positive-axiom DeadEndNogoodDB: learns sound clauses on pure positive axioms,
//    never prunes solvable states, and rejects negated-derived axioms.
void test_positive_axiom_nogoods_soundness_and_learning() {
    const std::string dom_pos = R"(
        (define (domain pos-ax-dead)
          (:requirements :strips :derived-predicates)
          (:predicates (idle ?s) (active ?s) (sent ?s) (token) (both-ready) (can-finish) (done))
          (:derived (both-ready) (and (sent s1) (sent s2)))
          (:derived (can-finish) (and (both-ready) (token)))
          (:action start-bad :parameters (?s)
            :precondition (and (idle ?s) (token))
            :effect (and (active ?s) (not (idle ?s)) (not (token))))
          (:action start-good :parameters (?s)
            :precondition (idle ?s)
            :effect (and (sent ?s) (not (idle ?s))))
          (:action finish :parameters ()
            :precondition (can-finish)
            :effect (done)))
    )";
    const std::string prob_pos = R"(
        (define (problem pos-ax-p1) (:domain pos-ax-dead)
          (:objects s1 s2)
          (:init (idle s1) (idle s2) (token))
          (:goal (and (done) (can-finish))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    {
        auto d = parse_domain_str(dom_pos);
        auto p = parse_problem_str(prob_pos);
        validate_semantics(d, p);
        Task task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);

        DeadEndNogoodDB db_off(task, fdr, guard, false);
        REQ(!db_off.is_eligible(), "allow_positive_axioms=false must reject axiom task");

        DeadEndNogoodDB db_on(task, fdr, guard, true);
        REQ(db_on.is_eligible(), "allow_positive_axioms=true must accept pure positive-axiom task");
        db_on.seed_structural_dead_ends(nullptr); // must stay safe no-op on axiom task
        REQ(db_on.size() == 0, "structural seeding must stay disabled on axiom task");

        // Construct the dead-end state after start-bad(s1): token is permanently lost!
        int op_bad = -1;
        int op_good1 = -1;
        int op_good2 = -1;
        for (int i = 0; i < static_cast<int>(task.operators.size()); ++i) {
            if (task.op_name(i) == "start-bad s1") op_bad = i;
            if (task.op_name(i) == "start-good s1") op_good1 = i;
            if (task.op_name(i) == "start-good s2") op_good2 = i;
        }
        REQ(op_bad >= 0 && op_good1 >= 0 && op_good2 >= 0, "expected operators must exist");

        WorkingState ws0 = task.initial_state;
        task.evaluate_axioms(ws0);
        WorkingState ws_dead(task.num_facts);
        std::vector<int> fired;
        task.apply(task.operators[static_cast<std::size_t>(op_bad)], ws0, ws_dead, fired);

        std::vector<std::uint64_t> p0(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        std::vector<std::uint64_t> p_dead(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws0, p0.data());
        fdr.pack(ws_dead, p_dead.data());

        REQ(db_on.learn_from_dead_end(p_dead.data()),
            "must learn sound nogood from positive-axiom dead end");
        REQ(db_on.size() == 1, "must store 1 learned clause");
        REQ(db_on.matches_any(p_dead.data()), "learned clause must match dead-end state");
        REQ(!db_on.matches_any(p0.data()), "learned clause must NEVER match solvable initial state");

        // Also check intermediate solvable state after start-good(s1) is NEVER matched.
        WorkingState ws_ok1(task.num_facts);
        task.apply(task.operators[static_cast<std::size_t>(op_good1)], ws0, ws_ok1, fired);
        std::vector<std::uint64_t> p_ok1(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_ok1, p_ok1.data());
        REQ(!db_on.matches_any(p_ok1.data()), "learned clause must NEVER match solvable state");

        // Verify end-to-end GBFS and BFWS solve & verify cleanly.
        ProbeOptions probes;
        probes.agenda = false;
        SearchResult res_gbfs = run_gbfs(task, guard, true, true, probes);
        REQ(res_gbfs.status == SearchStatus::Solved, "positive-axiom task must be solved by GBFS");
        REQ(verify_grounded_plan(task, res_gbfs), "GBFS plan must verify");

        probes.bfws_only = true;
        SearchResult res_bfws = run_gbfs(task, guard, true, true, probes);
        REQ(res_bfws.status == SearchStatus::Solved, "positive-axiom task must be solved by BFWS");
        REQ(verify_grounded_plan(task, res_bfws), "BFWS plan must verify");
    }

    // Negative derived condition MUST be rejected for soundness!
    const std::string dom_neg_der = R"(
        (define (domain neg-der-ax)
          (:requirements :strips :derived-predicates :negative-preconditions)
          (:predicates (a) (b) (d1) (d2) (done))
          (:derived (d1) (a))
          (:derived (d2) (not (d1)))
          (:action toggle :parameters ()
            :precondition (a)
            :effect (and (b) (not (a))))
          (:action finish :parameters ()
            :precondition (d2)
            :effect (done)))
    )";
    const std::string prob_neg_der = R"(
        (define (problem neg-der-p1) (:domain neg-der-ax)
          (:init (a))
          (:goal (done)))
    )";
    {
        auto d = parse_domain_str(dom_neg_der);
        auto p = parse_problem_str(prob_neg_der);
        validate_semantics(d, p);
        Task task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        DeadEndNogoodDB db(task, fdr, guard, true);
        REQ(!db.is_eligible(), "negated derived condition in axiom must be rejected");
    }
    std::cout << "[PASS] test_positive_axiom_nogoods_soundness_and_learning\n";
}

// 4. Bounded InitialContinuation grants & custom reserve fraction.
void test_continuation_bounded_grants_and_reserve() {
    // start=0, checkpoint=10, deadline=60, reserve_frac=0.5 => reserve=25, limit=35, window=5.
    InitialContinuation c(0.0, 10.0, 60.0, {10, 10, 10.0}, 0.5, 2);
    REQ(c.active(), "bounded continuation must start active");
    REQ(std::abs(c.reserve() - 25.0) < 1e-9, "reserve must respect reserve_frac=0.5");

    // Halfway boundary at t=5: record progress
    c.observe({9, 9, 9.0});
    REQ(!c.poll(5.0, false), "first half establishes trend, does not grant yet");
    // Checkpoint at t=10: repeated progress -> grant #1 (until=15)
    c.observe({8, 8, 8.0});
    REQ(c.poll(10.0, false), "grant #1 must succeed");
    REQ(std::abs(c.until() - 15.0) < 1e-9, "grant #1 extends until 15");
    // t=15: repeated progress -> grant #2 (until=20)
    c.observe({7, 7, 7.0});
    REQ(c.poll(15.0, false), "grant #2 must succeed");
    REQ(std::abs(c.until() - 20.0) < 1e-9, "grant #2 extends until 20");
    // t=20: even with repeated progress, max_grants=2 must stop continuation!
    c.observe({6, 6, 6.0});
    REQ(!c.poll(20.0, false), "grant #3 must be denied when max_grants=2");
    REQ(!c.active(), "continuation must deactivate after hitting max_grants");
    std::cout << "[PASS] test_continuation_bounded_grants_and_reserve\n";
}

} // namespace

int main() {
    test_h2_sparse_equivalence_strips_and_ce();
    test_h2_large_fact_scaling();
    test_positive_axiom_nogoods_soundness_and_learning();
    test_continuation_bounded_grants_and_reserve();
    std::cout << "ALL v0.19 feature tests passed!\n";
    return 0;
}
