#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "nogoods.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "task.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <unordered_map>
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

std::string obj_list(const char* pref, int count) {
    std::string s;
    for (int i = 0; i < count; ++i) {
        s.append(pref);
        s.append(std::to_string(i));
        s.push_back(' ');
    }
    return s;
}

bool op_name_starts_with(const Task& task, std::size_t oi, std::string_view prefix) {
    const std::string_view nm = task.op_name(static_cast<int>(oi));
    return nm.size() >= prefix.size() && nm.substr(0, prefix.size()) == prefix;
}

std::size_t count_ops_with_prefix(const Task& task, std::string_view prefix) {
    std::size_t cnt = 0;
    for (std::size_t i = 0; i < task.operators.size(); ++i) {
        if (op_name_starts_with(task, i, prefix)) ++cnt;
    }
    return cnt;
}

void push_op(Task& task,
             const std::string& name,
             std::vector<int> pos_pre,
             std::vector<int> neg_pre,
             std::vector<int> add_eff,
             std::vector<int> del_eff,
             std::vector<CondEffect> ces = {},
             double cost = 1.0) {
    GroundOperator op;
    op.name_offset = static_cast<std::uint32_t>(task.op_name_pool.size());
    op.name_len = static_cast<std::uint32_t>(name.size());
    task.op_name_pool.insert(task.op_name_pool.end(), name.begin(), name.end());
    op.cost = cost;
    op.pos_pre = std::move(pos_pre);
    op.neg_pre = std::move(neg_pre);
    op.add_effects = std::move(add_eff);
    op.del_effects = std::move(del_eff);
    op.cond_effects = std::move(ces);
    task.operators.push_back(std::move(op));
}

bool simulate_plan_on_task(const Task& task, const std::vector<std::string>& plan) {
    std::unordered_map<std::string, std::vector<int>> by_name;
    by_name.reserve(task.operators.size() * 2ULL + 16ULL);
    for (int i = 0; i < static_cast<int>(task.operators.size()); ++i) {
        by_name[std::string(task.op_name(i))].push_back(i);
    }
    WorkingState ws = task.initial_state;
    if (task.has_axioms()) task.evaluate_axioms(ws);
    std::vector<int> scratch_fired;
    for (const auto& step : plan) {
        auto it = by_name.find(step);
        if (it == by_name.end()) return false;
        int chosen = -1;
        for (int oid : it->second) {
            if (task.is_applicable(task.operators[static_cast<std::size_t>(oid)], ws)) {
                chosen = oid;
                break;
            }
        }
        if (chosen < 0) return false;
        WorkingState nxt;
        task.apply(task.operators[static_cast<std::size_t>(chosen)], ws, nxt, scratch_fired);
        if (task.has_axioms()) task.evaluate_axioms(nxt);
        ws = std::move(nxt);
    }
    return task.is_goal(ws);
}

// ============================================================================
// 1. Bisimilar Write-Once Conduit Fact Collapse (Positive + Soundness Guards)
// ============================================================================
void test_bisimilar_conduit_collapse() {
    // 1a. Positive win + toggle-off comparison: 8 symmetric write-once conduits collapse to 1.
    {
        const std::string dom_str = R"(
            (define (domain conduit-pos-v30)
              (:requirements :strips :typing)
              (:types slot)
              (:predicates
                (ready)
                (mid)
                (done)
                (conduit ?s - slot))
              (:action produce
                :parameters (?s - slot)
                :precondition (ready)
                :effect (and (not (ready)) (mid) (conduit ?s)))
              (:action consume
                :parameters (?s - slot)
                :precondition (and (mid) (conduit ?s))
                :effect (done)))
        )";
        const std::string prob_str = R"(
            (define (problem p-conduit-pos)
              (:domain conduit-pos-v30)
              (:objects s0 s1 s2 s3 s4 s5 s6 s7 - slot)
              (:init (ready))
              (:goal (done)))
        )";
        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));

        Task t_off = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                 nullptr, true, true, true, /*v30_ground=*/false);
        Task t_on = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                nullptr, true, true, true, /*v30_ground=*/true);

        REQ(count_ops_with_prefix(t_off, "produce") == 8ULL,
            "v30_ground=false must keep all 8 produce ops");
        REQ(count_ops_with_prefix(t_off, "consume") == 8ULL,
            "v30_ground=false must keep all 8 consume ops");
        REQ(count_ops_with_prefix(t_on, "produce") == 1ULL,
            "v30_ground=true must collapse 8 bisimilar produce ops to 1");
        REQ(count_ops_with_prefix(t_on, "consume") == 1ULL,
            "v30_ground=true must collapse 8 bisimilar consume ops to 1");
        REQ(t_on.num_base_facts < t_off.num_base_facts,
            "v30_ground=true must compact collapsed conduit facts");

        // Surviving representative plan must be valid on BOTH reduced and original tasks.
        std::string p_op;
        std::string c_op;
        for (int i = 0; i < static_cast<int>(t_on.operators.size()); ++i) {
            const std::string_view nm = t_on.op_name(i);
            if (nm.rfind("produce", 0) == 0) p_op = std::string(nm);
            if (nm.rfind("consume", 0) == 0) c_op = std::string(nm);
        }
        REQ(simulate_plan_on_task(t_on, {p_op, c_op}),
            "Collapsed conduit plan must reach goal on reduced task");
        REQ(simulate_plan_on_task(t_off, {p_op, c_op}),
            "Collapsed conduit plan must remain valid on original uncollapsed task");
    }

    // 1b. Soundness negative test: differing CE on one slot must prevent collapsing that slot.
    {
        const std::string dom_str = R"(
            (define (domain conduit-ce-diff-v30)
              (:requirements :strips :typing :conditional-effects)
              (:types slot)
              (:predicates
                (ready)
                (mid)
                (trigger)
                (bonus)
                (done)
                (special ?s - slot)
                (conduit ?s - slot))
              (:action produce
                :parameters (?s - slot)
                :precondition (ready)
                :effect (and (not (ready)) (mid) (conduit ?s)
                             (when (and (special ?s) (trigger)) (bonus))))
              (:action consume
                :parameters (?s - slot)
                :precondition (and (mid) (conduit ?s) (bonus))
                :effect (done)))
        )";
        const std::string prob_str = R"(
            (define (problem p-conduit-ce)
              (:domain conduit-ce-diff-v30)
              (:objects s0 s1 s2 s3 - slot)
              (:init (ready) (trigger) (special s3))
              (:goal (done)))
        )";
        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));

        Task t_on = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                nullptr, true, true, true, /*v30_ground=*/true);
        // s0, s1, s2 share the same no-CE signature and collapse to 1; s3 has a distinct CE and MUST survive!
        REQ(count_ops_with_prefix(t_on, "produce") == 2ULL,
            "Distinct-CE conduit slot s3 must not be collapsed into s0..s2");
        REQ(simulate_plan_on_task(t_on, {"produce s3", "consume s3"}),
            "Plan using distinct-CE conduit slot s3 must remain solvable");
    }

    // 1c. Soundness negative test: deleted conduit fact is NOT write-once and must NOT collapse.
    {
        const std::string dom_str = R"(
            (define (domain conduit-del-v30)
              (:requirements :strips :typing)
              (:types slot)
              (:predicates
                (ready)
                (done)
                (tok ?s - slot))
              (:action make-tok
                :parameters (?s - slot)
                :precondition (ready)
                :effect (tok ?s))
              (:action use-tok
                :parameters (?s - slot)
                :precondition (tok ?s)
                :effect (and (not (tok ?s)) (done))))
        )";
        const std::string prob_str = R"(
            (define (problem p-conduit-del)
              (:domain conduit-del-v30)
              (:objects s0 s1 s2 s3 - slot)
              (:init (ready))
              (:goal (done)))
        )";
        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));

        Task t_on = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                nullptr, true, true, true, /*v30_ground=*/true);
        REQ(count_ops_with_prefix(t_on, "make-tok") == 4ULL,
            "Deleted conduit facts must NOT be collapsed");
        REQ(count_ops_with_prefix(t_on, "use-tok") == 4ULL,
            "Consumers deleting conduit facts must NOT be collapsed");
    }

    // 1d. Soundness negative test: differing action costs must prevent collapsing.
    {
        const std::string dom_str = R"(
            (define (domain conduit-cost-v30)
              (:requirements :strips :typing :action-costs)
              (:types slot)
              (:predicates
                (ready)
                (done)
                (conduit ?s - slot))
              (:functions (total-cost) - number (slot-cost ?s - slot) - number)
              (:action produce
                :parameters (?s - slot)
                :precondition (ready)
                :effect (and (not (ready)) (conduit ?s) (increase (total-cost) (slot-cost ?s))))
              (:action consume
                :parameters (?s - slot)
                :precondition (conduit ?s)
                :effect (and (done) (increase (total-cost) 1))))
        )";
        const std::string prob_str = R"(
            (define (problem p-conduit-cost)
              (:domain conduit-cost-v30)
              (:objects s0 s1 s2 - slot)
              (:init (ready)
                     (= (total-cost) 0)
                     (= (slot-cost s0) 10)
                     (= (slot-cost s1) 1)
                     (= (slot-cost s2) 10))
              (:goal (done))
              (:metric minimize (total-cost)))
        )";
        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));

        Task t_on = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                nullptr, true, true, true, /*v30_ground=*/true);
        // s0 and s2 (both cost 10) collapse to 1; cheap s1 (cost 1) must be preserved!
        REQ(count_ops_with_prefix(t_on, "produce") == 2ULL,
            "Conduit slot with distinct cost must not be collapsed");
        REQ(simulate_plan_on_task(t_on, {"produce s1", "consume s1"}),
            "Cheap conduit slot s1 must remain available for optimal cost");
    }
}

// ============================================================================
// 2. Structural Transaction-Lock Zero-World-Effect Commit Pruning
// ============================================================================
void test_tx_lock_zero_world_commit_pruning() {
    auto build_tx_domain_problem = [](bool add_cycle) -> std::pair<std::string, std::string> {
        std::string dom = R"(
            (define (domain tx-lock-v30)
              (:requirements :strips :typing)
              (:types item)
              (:predicates
                (idle)
                (p-pure)
                (p-pure2)
                (p-leak)
                (buf-a)
                (buf-b)
                (at ?x - item)
                (goal-flag ?x - item))
              (:action world-step
                :parameters (?x ?y - item)
                :precondition (and (idle) (at ?x))
                :effect (and (not (at ?x)) (at ?y)))
              (:action start-pure
                :parameters (?x - item)
                :precondition (idle)
                :effect (and (not (idle)) (p-pure) (buf-a)))
              (:action mid-pure
                :parameters (?x - item)
                :precondition (and (p-pure) (buf-a))
                :effect (and (not (p-pure)) (p-pure2)))
              (:action commit-noop
                :parameters (?x - item)
                :precondition (and (p-pure2) (buf-a))
                :effect (and (not (p-pure2)) (not (buf-a)) (idle)))
              (:action commit-world
                :parameters (?x - item)
                :precondition (and (p-pure2) (buf-a) (at ?x))
                :effect (and (not (p-pure2)) (not (buf-a)) (idle) (goal-flag ?x)))
              (:action start-leak
                :parameters (?x - item)
                :precondition (idle)
                :effect (and (not (idle)) (p-leak) (buf-b)))
              (:action commit-leak
                :parameters (?x - item)
                :precondition (and (p-leak) (buf-b))
                :effect (and (not (p-leak)) (idle)))
        )";
        if (add_cycle) {
            dom += R"(
              (:action cycle-back
                :parameters (?x - item)
                :precondition (and (p-pure2) (buf-a))
                :effect (and (not (p-pure2)) (p-pure)))
            )";
        }
        dom += ")\n";

        // 34 items -> world-step gives 34*34 = 1156 non-conduit ops >= 1000 threshold!
        std::string prob = "(define (problem p-tx-lock) (:domain tx-lock-v30)\n  (:objects ";
        prob += obj_list("i", 34);
        prob += "- item)\n  (:init (idle) (at i0))\n  (:goal (goal-flag i0)))\n";
        return {dom, prob};
    };

    // 2a. Acyclic DAG lock: no-op commits pruned, world-effect & leaked-buffer commits preserved.
    {
        auto [dom_str, prob_str] = build_tx_domain_problem(false);
        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));

        Task t_off = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                 nullptr, true, true, true, /*v30_ground=*/false);
        Task t_on = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                nullptr, true, true, true, /*v30_ground=*/true);

        REQ(t_off.operators.size() >= 1000ULL, "Fixture must exceed 1000-op gate");
        REQ(count_ops_with_prefix(t_off, "commit-noop") == 34ULL,
            "v30_ground=false must keep commit-noop operators");
        REQ(count_ops_with_prefix(t_on, "commit-noop") == 0ULL,
            "v30_ground=true must prune zero-world-effect commit-noop operators");
        REQ(count_ops_with_prefix(t_on, "commit-world") == 34ULL,
            "World-effect commit operators MUST be preserved");
        REQ(count_ops_with_prefix(t_on, "commit-leak") == 34ULL,
            "Leaked-buffer commit operators MUST be preserved");
        REQ(simulate_plan_on_task(t_on, {"start-pure i0", "mid-pure i0", "commit-world i0"}),
            "Goal plan via world-effect commit must remain valid");
    }

    // 2b. Cyclic non-idle PC: Kahn DAG check MUST reject and preserve all commits.
    {
        auto [dom_str, prob_str] = build_tx_domain_problem(true);
        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));

        Task t_cyc = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                 nullptr, true, true, true, /*v30_ground=*/true);
        REQ(count_ops_with_prefix(t_cyc, "commit-noop") == 34ULL,
            "Cyclic phase PC must be rejected by Kahn DAG verification");
    }

    // 2c. Parameterized-buffer tx-lock pruning WITH singleton-domain arity-1 tie-break decoy
    //     and a leaked parameterized buffer group.
    {
        const std::string dom_str = R"(
            (define (domain tx-param-buf-v30)
              (:requirements :strips :typing)
              (:types item arg uniq)
              (:predicates
                (idle)
                (p1)
                (p2)
                (p3)
                (p-leak)
                (decoy-buf ?u - uniq)
                (arg-buf ?a - arg)
                (arg-buf2 ?b - arg)
                (leak-buf ?a - arg)
                (at ?x - item)
                (goal-flag ?a - arg))
              (:action world-step
                :parameters (?x ?y - item)
                :precondition (and (idle) (at ?x))
                :effect (and (not (at ?x)) (at ?y)))
              (:action start-tx
                :parameters (?a - arg ?u - uniq)
                :precondition (idle)
                :effect (and (not (idle)) (p1) (decoy-buf ?u) (arg-buf ?a)))
              (:action step-tx
                :parameters (?a - arg ?u - uniq)
                :precondition (and (p1) (decoy-buf ?u) (arg-buf ?a))
                :effect (and (not (p1)) (not (decoy-buf ?u)) (p2)))
              (:action step-tx-set-decoy
                :parameters (?a ?b - arg ?u - uniq)
                :precondition (and (p2) (arg-buf ?a))
                :effect (and (not (p2)) (p3) (decoy-buf ?u) (arg-buf2 ?b)))
              (:action commit-noop
                :parameters (?a ?b - arg ?u - uniq)
                :precondition (and (p3) (decoy-buf ?u) (arg-buf ?a) (arg-buf2 ?b))
                :effect (and (not (p3)) (not (decoy-buf ?u)) (not (arg-buf ?a))
                             (not (arg-buf2 ?b)) (idle)))
              (:action commit-world
                :parameters (?a ?b - arg ?u - uniq)
                :precondition (and (p3) (decoy-buf ?u) (arg-buf ?a) (arg-buf2 ?b))
                :effect (and (not (p3)) (not (decoy-buf ?u)) (not (arg-buf ?a))
                             (not (arg-buf2 ?b)) (idle) (goal-flag ?a)))
              (:action start-leak
                :parameters (?a - arg)
                :precondition (idle)
                :effect (and (not (idle)) (p-leak) (leak-buf ?a)))
              (:action commit-leak-noop
                :parameters (?a - arg)
                :precondition (and (p-leak) (leak-buf ?a))
                :effect (and (not (p-leak)) (idle)))
              (:action commit-leak-clean
                :parameters (?a - arg)
                :precondition (and (p-leak) (leak-buf ?a))
                :effect (and (not (p-leak)) (not (leak-buf ?a)) (idle))))
        )";
        std::string prob_str = "(define (problem p-tx-param-buf) (:domain tx-param-buf-v30)\n  (:objects ";
        prob_str += obj_list("i", 34) + "- item\n            ";
        prob_str += obj_list("a", 12) + "- arg\n            u0 - uniq)\n";
        prob_str += "  (:init (idle) (at i0))\n  (:goal (goal-flag a0)))\n";

        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));

        Task t_off = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                 nullptr, true, true, true, /*v30_ground=*/false);
        Task t_on = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                nullptr, true, true, true, /*v30_ground=*/true);

        REQ(count_ops_with_prefix(t_off, "commit-noop") == 144ULL,
            "v30_ground=false must preserve all 144 parameterized commit-noop ops");
        REQ(count_ops_with_prefix(t_on, "commit-noop") == 0ULL,
            "v30_ground=true must prefer 0-ary phase lock over arity-1 singleton decoy and prune all 144 parameterized commit-noop ops");
        REQ(count_ops_with_prefix(t_on, "commit-world") == 144ULL,
            "All 144 world-effect commit ops must survive parameterized buffer pruning");
        REQ(count_ops_with_prefix(t_on, "commit-leak-noop") == 12ULL,
            "Leaked parameterized buffer group must preserve commit-leak-noop ops");
        REQ(count_ops_with_prefix(t_on, "commit-leak-clean") == 12ULL,
            "Leaked parameterized buffer group must disqualify group and preserve commit-leak-clean ops");
        REQ(simulate_plan_on_task(
                t_on, {"start-tx a0 u0", "step-tx a0 u0", "step-tx-set-decoy a0 a1 u0",
                       "commit-world a0 a1 u0"}),
            "Valid parameterized transaction plan must reach goal after pruning");
    }

    // 2d. Bounded DFS backtracking over same-arity (0-ary) best_cov ties:
    //     0-ary decoy has smaller del_pre_cnt than 0-ary phase lock so DFS tries decoy first,
    //     fails verify_lock_dag, backtracks to the real phase lock, and prunes commit-noop.
    {
        const std::string dom_str = R"(
            (define (domain tx-dfs-backtrack-v30)
              (:requirements :strips :typing)
              (:types item arg)
              (:predicates
                (idle)
                (p-real)
                (p-real2)
                (z-decoy)
                (arg-buf ?a - arg)
                (at ?x - item)
                (goal-flag ?a - arg))
              (:action world-step
                :parameters (?x ?y - item)
                :precondition (and (idle) (at ?x))
                :effect (and (not (at ?x)) (at ?y)))
              (:action start-tx
                :parameters (?a - arg)
                :precondition (idle)
                :effect (and (not (idle)) (p-real) (z-decoy) (arg-buf ?a)))
              (:action step-with-decoy
                :parameters (?a - arg)
                :precondition (and (p-real) (z-decoy) (arg-buf ?a))
                :effect (and (not (p-real)) (not (z-decoy)) (p-real2)))
              (:action step-without-decoy
                :parameters (?a ?b - arg)
                :precondition (and (p-real) (arg-buf ?a))
                :effect (and (not (p-real)) (p-real2)))
              (:action commit-noop
                :parameters (?a - arg)
                :precondition (and (p-real2) (arg-buf ?a))
                :effect (and (not (p-real2)) (not (arg-buf ?a)) (idle)))
              (:action commit-world
                :parameters (?a - arg)
                :precondition (and (p-real2) (arg-buf ?a))
                :effect (and (not (p-real2)) (not (arg-buf ?a)) (idle) (goal-flag ?a))))
        )";
        std::string prob_str = "(define (problem p-tx-dfs-bt) (:domain tx-dfs-backtrack-v30)\n  (:objects ";
        prob_str += obj_list("i", 34) + "- item\n            ";
        prob_str += obj_list("a", 8) + "- arg)\n";
        prob_str += "  (:init (idle) (at i0))\n  (:goal (goal-flag a0)))\n";

        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));

        // Note: z-decoy is NOT deleted by step-without-decoy, so z-decoy can leak via commit-noop!
        // Therefore commit-noop MUST NOT be pruned (z-decoy is a leaked buffer group!).
        // Check that when z-decoy IS also deleted on step-without-decoy, wait: if z-decoy is
        // deleted on step-without-decoy, then del_pre_cnt(z-decoy) == del_pre_cnt(p-real).
        // Instead verify BOTH:
        // (i) Here z-decoy leaks on step-without-decoy -> soundness: commit-noop MUST survive!
        Task t_leak = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                  nullptr, true, true, true, /*v30_ground=*/true);
        REQ(count_ops_with_prefix(t_leak, "commit-noop") == 8ULL,
            "Unconditionally leaked 0-ary buffer z-decoy must block commit-noop pruning");

        // (ii) Genuine DFS backtracking test: z-decoy and p-real are BOTH 0-ary and tie at
        //      best_cov=8 on start-tx, with del_pre_cnt(z-decoy)=16 < del_pre_cnt(p-real)=72.
        //      Tie-order tries z-decoy FIRST -> fails verify_lock_dag on step-alt -> DFS rolls
        //      back cleanly, tries p-real SECOND -> verify_lock_dag succeeds -> all 8 commit-noop
        //      ops are pruned while commit-world and finish-alt survive!
        const std::string dom_bt_str = R"(
            (define (domain tx-dfs-bt-clean-v30)
              (:requirements :strips :typing)
              (:types item arg)
              (:predicates
                (idle)
                (p-real)
                (p-real2)
                (p-alt)
                (z-decoy)
                (arg-buf ?a - arg)
                (at ?x - item)
                (goal-flag ?a - arg))
              (:action world-step
                :parameters (?x ?y - item)
                :precondition (and (idle) (at ?x))
                :effect (and (not (at ?x)) (at ?y)))
              (:action start-tx
                :parameters (?a - arg)
                :precondition (idle)
                :effect (and (not (idle)) (p-real) (z-decoy) (arg-buf ?a)))
              (:action step-with-decoy
                :parameters (?a - arg)
                :precondition (and (p-real) (z-decoy) (arg-buf ?a))
                :effect (and (not (p-real)) (not (z-decoy)) (p-real2)))
              (:action step-alt
                :parameters (?a ?b - arg)
                :precondition (and (p-real) (arg-buf ?a))
                :effect (and (not (p-real)) (p-alt)))
              (:action finish-alt
                :parameters (?a - arg)
                :precondition (and (p-alt) (z-decoy) (arg-buf ?a))
                :effect (and (not (p-alt)) (not (z-decoy)) (not (arg-buf ?a))
                             (idle) (goal-flag ?a)))
              (:action commit-noop
                :parameters (?a - arg)
                :precondition (and (p-real2) (arg-buf ?a))
                :effect (and (not (p-real2)) (not (arg-buf ?a)) (idle)))
              (:action commit-world
                :parameters (?a - arg)
                :precondition (and (p-real2) (arg-buf ?a))
                :effect (and (not (p-real2)) (not (arg-buf ?a)) (idle) (goal-flag ?a))))
        )";
        std::string prob_bt_str = "(define (problem p-tx-dfs-bt2) (:domain tx-dfs-bt-clean-v30)\n  (:objects ";
        prob_bt_str += obj_list("i", 34) + "- item\n            ";
        prob_bt_str += obj_list("a", 8) + "- arg)\n";
        prob_bt_str += "  (:init (idle) (at i0))\n  (:goal (goal-flag a0)))\n";

        auto dom_bt = parse_domain_str(dom_bt_str);
        auto prob_bt = parse_problem_str(prob_bt_str);
        Task t_bt = ground_task(dom_bt, prob_bt, guard, true, false, true, true, true, true,
                                nullptr, true, true, true, /*v30_ground=*/true);
        REQ(count_ops_with_prefix(t_bt, "commit-noop") == 0ULL,
            "Bounded DFS must backtrack from failed 0-ary decoy to p-real and prune all commit-noop ops");
        REQ(count_ops_with_prefix(t_bt, "commit-world") == 8ULL,
            "World-effect commit ops must survive DFS-discovered tx-lock pruning");
        REQ(count_ops_with_prefix(t_bt, "finish-alt") == 8ULL,
            "Alt-branch world-effect commit ops must survive");
        REQ(simulate_plan_on_task(t_bt, {"start-tx a0", "step-alt a0 a0", "finish-alt a0"}),
            "Alt-branch plan must remain valid after DFS tx-lock pruning");
    }
}

// ============================================================================
// 3. 15% Large-Dead-Op Backward Pruning Gate & Calibrated Sub-1M Split Gate
// ============================================================================
void test_v30_split_and_bwd_prune_gates() {
    // 3a. 15% large-dead-op backward pruning gate on unconditional task (>= 131072 ops, >= 65536 dead):
    //     20% dead (between 15% and 25%) => pruned under v30_ground=true, kept under v30_ground=false.
    {
        const std::string dom_str = R"(
            (define (domain bwd-gate-v30)
              (:requirements :strips :typing)
              (:types row col)
              (:predicates
                (ra ?r - row)
                (ca ?c - col)
                (live-col ?c - col)
                (dead-col ?c - col)
                (goal-hit)
                (junk)
                (junk2))
              (:action live-act
                :parameters (?r - row ?c - col)
                :precondition (and (ra ?r) (ca ?c) (live-col ?c))
                :effect (goal-hit))
              (:action dead-act
                :parameters (?r - row ?c - col)
                :precondition (and (ra ?r) (ca ?c) (dead-col ?c))
                :effect (junk))
              (:action junk-chain
                :parameters ()
                :precondition (junk)
                :effect (junk2)))
        )";
        // 600 rows * (480 live cols + 120 dead cols) = 288,000 live + 72,000 dead = 360,000 ops.
        // Dead fraction = 72,000 / 360,001 ~= 20.0% (>= 15%, < 25%) and >= 65,536 dead ops!
        std::string prob_str = "(define (problem p-bwd-gate) (:domain bwd-gate-v30)\n  (:objects ";
        prob_str += obj_list("r", 600);
        prob_str += "- row\n            ";
        prob_str += obj_list("c", 600);
        prob_str += "- col)\n  (:init ";
        for (int i = 0; i < 600; ++i) {
            prob_str += "(ra r" + std::to_string(i) + ") ";
            prob_str += "(ca c" + std::to_string(i) + ") ";
        }
        for (int i = 0; i < 480; ++i) {
            prob_str += "(live-col c" + std::to_string(i) + ") ";
        }
        for (int i = 480; i < 600; ++i) {
            prob_str += "(dead-col c" + std::to_string(i) + ") ";
        }
        prob_str += ")\n  (:goal (goal-hit)))\n";

        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(60.0), fixture_memory_mb(2048));

        Task t_off = ground_task(dom, prob, guard, true, /*v22_bwd_prune=*/true, true, true,
                                 true, true, nullptr, true, true, true, /*v30_ground=*/false);
        Task t_on = ground_task(dom, prob, guard, true, /*v22_bwd_prune=*/true, true, true,
                                true, true, nullptr, true, true, true, /*v30_ground=*/true);

        REQ(t_off.operators.size() >= 360000ULL,
            "v30_ground=false must NOT trigger 25% gate on 20% dead unconditional task");
        REQ(t_on.operators.size() == 288000ULL,
            "v30_ground=true 15% large-dead-op gate must prune the 72k dead operators");
    }

    // 3b. Sub-1M split acceptance gate:
    //     Accept >= 10x reduction into (30k, 100k] under v30_ground=true (rejected under v30_ground=false),
    //     while rejecting weak 1.16x splits leaving > 100k ops under BOTH.
    {
        const std::string dom_str = R"(
            (define (domain split-sub1m-v30)
              (:requirements :strips :typing)
              (:types hub lhs rhs pad)
              (:predicates
                (h-ok ?h - hub)
                (l-link ?h - hub ?a - lhs)
                (r-link ?h - hub ?b ?c - rhs)
                (l-on ?a - lhs)
                (r-on ?b - rhs)
                (r-done ?c - rhs)
                (pad-a ?p - pad)
                (pad-b ?p - pad)
                (goal-hit))
              (:action pad-step
                :parameters (?p - pad)
                :precondition (pad-a ?p)
                :effect (and (not (pad-a ?p)) (pad-b ?p)))
              (:action heavy-join
                :parameters (?h - hub ?a - lhs ?b ?c - rhs)
                :precondition (and (h-ok ?h) (l-link ?h ?a) (r-link ?h ?b ?c)
                                   (l-on ?a) (r-on ?b))
                :effect (and (not (l-on ?a)) (not (r-on ?b)) (r-done ?c) (goal-hit))))
        )";

        // Case 1: 10 hubs, 200 lhs per hub, 340 (b,c) pairs per hub => 10 * 200 * 340 = 680,000 heavy-join ops.
        // Plus 35,000 pad-step ops (35k base facts => orig_ops = 715,000, density = 715k / 35k ~ 20 < 120!).
        // After split: 35,000 + 2,000 + 3,400 = 40,400 ops (17.7x reduction, in (30k, 100k]!).
        {
            std::string p = "(define (problem p-split-accept) (:domain split-sub1m-v30)\n  (:objects ";
            p += obj_list("h", 10) + "- hub\n            ";
            p += obj_list("a", 200) + "- lhs\n            ";
            p += obj_list("r", 340) + "- rhs\n            ";
            p += obj_list("p", 35000) + "- pad)\n  (:init ";
            for (int h = 0; h < 10; ++h) p += "(h-ok h" + std::to_string(h) + ") ";
            for (int a = 0; a < 200; ++a) {
                p += "(l-on a" + std::to_string(a) + ") ";
                for (int h = 0; h < 10; ++h) {
                    p += "(l-link h" + std::to_string(h) + " a" + std::to_string(a) + ") ";
                }
            }
            for (int r = 0; r < 340; ++r) {
                p += "(r-on r" + std::to_string(r) + ") ";
                const int r2 = (r + 1) % 340;
                for (int h = 0; h < 10; ++h) {
                    p += "(r-link h" + std::to_string(h) + " r" + std::to_string(r) +
                         " r" + std::to_string(r2) + ") ";
                }
            }
            for (int i = 0; i < 35000; ++i) {
                p += "(pad-a p" + std::to_string(i) + ") ";
            }
            p += ")\n  (:goal (goal-hit)))\n";

            auto dom = parse_domain_str(dom_str);
            auto prob = parse_problem_str(p);
            ResourceGuard guard(fixture_time_sec(60.0), fixture_memory_mb(2048));

            SplitActionPlanMap smap_off;
            Task t_off = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                     &smap_off, true, true, true, /*v30_ground=*/false);
            SplitActionPlanMap smap_on;
            Task t_on = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                    &smap_on, true, true, true, /*v30_ground=*/true);

            REQ(!smap_off.active() && t_off.operators.size() > 700000ULL,
                "v30_ground=false must reject split landing at ~40k ops (> 30k cap)");
            REQ(smap_on.active() && t_on.operators.size() <= 100000ULL &&
                    t_on.operators.size() * 10ULL <= t_off.operators.size(),
                "v30_ground=true must accept >= 10x sub-1M split into <= 100k ops");
        }

        // Case 2: Weak ~1.16x split with 600,000 unsplit ops + 100,000 splittable ops -> stays unsplit!
        {
            const std::string dom2_str = R"(
                (define (domain split-reject-v30)
                  (:requirements :strips :typing)
                  (:types hub lhs rhs row col)
                  (:predicates
                    (h-ok ?h - hub)
                    (l-link ?h - hub ?a - lhs)
                    (r-link ?h - hub ?b ?c - rhs)
                    (l-on ?a - lhs)
                    (r-on ?b - rhs)
                    (r-done ?c - rhs)
                    (ra ?r - row)
                    (ca ?c - col)
                    (rc-hit ?r - row)
                    (goal-hit))
                  (:action unsplit-big
                    :parameters (?r - row ?c - col)
                    :precondition (and (ra ?r) (ca ?c))
                    :effect (and (not (ra ?r)) (not (ca ?c)) (rc-hit ?r)))
                  (:action heavy-join
                    :parameters (?h - hub ?a - lhs ?b ?c - rhs)
                    :precondition (and (h-ok ?h) (l-link ?h ?a) (r-link ?h ?b ?c)
                                       (l-on ?a) (r-on ?b))
                    :effect (and (not (l-on ?a)) (not (r-on ?b)) (r-done ?c) (goal-hit))))
            )";
            // 600 * 1000 = 600,000 unsplit ops (arity 2) + 10 * 100 * 100 = 100,000 splittable ops => ~1.16x max reduction!
            std::string p2 = "(define (problem p-split-reject) (:domain split-reject-v30)\n  (:objects ";
            p2 += obj_list("h", 10) + "- hub\n            ";
            p2 += obj_list("a", 100) + "- lhs\n            ";
            p2 += obj_list("r", 100) + "- rhs\n            ";
            p2 += obj_list("u", 600) + "- row\n            ";
            p2 += obj_list("v", 1000) + "- col)\n  (:init ";
            for (int h = 0; h < 10; ++h) p2 += "(h-ok h" + std::to_string(h) + ") ";
            for (int a = 0; a < 100; ++a) {
                p2 += "(l-on a" + std::to_string(a) + ") ";
                for (int h = 0; h < 10; ++h) {
                    p2 += "(l-link h" + std::to_string(h) + " a" + std::to_string(a) + ") ";
                }
            }
            for (int r = 0; r < 100; ++r) {
                p2 += "(r-on r" + std::to_string(r) + ") ";
                const int r2 = (r + 1) % 100;
                for (int h = 0; h < 10; ++h) {
                    p2 += "(r-link h" + std::to_string(h) + " r" + std::to_string(r) +
                          " r" + std::to_string(r2) + ") ";
                }
            }
            for (int u = 0; u < 600; ++u) p2 += "(ra u" + std::to_string(u) + ") ";
            for (int v = 0; v < 1000; ++v) p2 += "(ca v" + std::to_string(v) + ") ";
            p2 += ")\n  (:goal (goal-hit)))\n";

            auto dom = parse_domain_str(dom2_str);
            auto prob = parse_problem_str(p2);
            ResourceGuard guard(fixture_time_sec(60.0), fixture_memory_mb(2048));

            SplitActionPlanMap smap;
            Task t = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                 &smap, true, true, true, /*v30_ground=*/true);
            REQ(!smap.active() && t.operators.size() >= 700000ULL,
                "Weak ~1.16x split with > 100k ops must stay unsplit under v30_ground=true");
        }
    }
}

// ============================================================================
// 4. Core-Projected Non-CE Forward h^2 Pruning & Eligibility Gate
// ============================================================================
void test_projected_non_ce_fwd_h2() {
    // 4a. Verify is_eligible_for_v30_root_h2 boundary conditions.
    {
        Task t;
        t.num_base_facts = 100;
        t.num_facts = 100;
        t.initial_state = WorkingState(100);
        t.operators.resize(160000ULL);
        REQ(!is_eligible_for_v30_root_h2(t), "160k ops must not trigger v30 root h2");
        t.operators.resize(160001ULL);
        REQ(is_eligible_for_v30_root_h2(t), "160001 STRIPS ops with N<=25000 must be eligible");
        t.num_base_facts = 25001;
        REQ(!is_eligible_for_v30_root_h2(t), "STRIPS with N>25000 must not be eligible");
        t.operators[0].cond_effects.push_back(CondEffect{{}, {}, -1, {0}, {}});
        REQ(is_eligible_for_v30_root_h2(t), "CE task with N=25001<=32768 and 160001<=550k must be eligible");
        t.num_base_facts = 32769;
        REQ(!is_eligible_for_v30_root_h2(t), "CE task with N>32768 must not be eligible");
        t.num_base_facts = 200;
        t.operators.resize(550001ULL);
        REQ(!is_eligible_for_v30_root_h2(t), "CE task with >550k ops must not be eligible");
        t.operators[0].cond_effects.clear();
        REQ(is_eligible_for_v30_root_h2(t), "STRIPS task with 550001<=1.2M ops must be eligible");
        t.operators.resize(1200001ULL);
        REQ(!is_eligible_for_v30_root_h2(t), "STRIPS task with >1.2M ops must not be eligible");
    }

    // Helper building a CE task with 20 non-CE core facts S (exact-1 ring s0..s19) and
    // 50 CE-modified facts c0..c49 (N = 70, 2*|S| = 40 <= 70), padded past 160k ops so
    // standard h^2 bails out and v30 projected non-CE forward h^2 engages cleanly.
    auto build_proj_ce_task = [](bool mutex_goal_in_s, bool goal_uses_ce_only_facts) -> Task {
        constexpr int kS = 20;
        constexpr int kCE = 50;
        constexpr int kN = kS + kCE;
        Task task;
        task.num_base_facts = kN;
        task.num_facts = kN;
        task.fact_names.reserve(kN);
        for (int i = 0; i < kS; ++i) task.fact_names.push_back("(s s" + std::to_string(i) + ")");
        for (int i = 0; i < kCE; ++i) task.fact_names.push_back("(c c" + std::to_string(i) + ")");
        task.initial_state = WorkingState(kN);
        task.initial_state.set(0); // s0 true initially (exact-1 invariant on s0..s19)

        // Transitions along ring s_i -> s_{i+1} (plus CEs touching all c0..c49 so CE-modified facts are excluded from S!).
        for (int i = 0; i < kS; ++i) {
            const int nxt = (i + 1) % kS;
            std::vector<CondEffect> ces;
            if (i == 0) {
                // CE adds c0 (live CE-only fact) when s0 -> s1 fires; also touch c1..c48 on reachable/live CEs.
                CondEffect ce_live;
                ce_live.adds = {kS + 0, kS + 1};
                ces.push_back(ce_live);
                for (int j = 2; j < kCE - 1; ++j) {
                    CondEffect ce_t;
                    ce_t.pos_cond = {kS + 0};
                    ce_t.adds = {kS + j};
                    ce_t.dels = {};
                    ces.push_back(ce_t);
                }
            }
            push_op(task, "step_" + std::to_string(i), {i}, {}, {nxt}, {i}, std::move(ces));
        }

        // Dead operator requiring mutex pair {s0, s1} in S, with CE adding c49 (dead CE-fact).
        // Repeat 160,010 times to trigger ops > 160k root v30 projected h^2 path!
        CondEffect ce_dead;
        ce_dead.adds = {kS + kCE - 1}; // c49 ONLY added by this dead operator's CE!
        for (int k = 0; k < 160010; ++k) {
            push_op(task, "dead_mutex_op", {0, 1}, {}, {2}, {0}, {ce_dead});
        }

        if (mutex_goal_in_s) {
            task.goal_pos = {0, 1}; // Provably mutex in S!
        } else if (goal_uses_ce_only_facts) {
            task.goal_pos = {kS + 0, kS + 1}; // Both only added via CE!
        } else {
            task.goal_pos = {1, kS + 0};
        }
        return task;
    };

    // 4b. Positive win + CE-fact compaction + toggle-off check.
    {
        Task t_off = build_proj_ce_task(false, false);
        Task t_on = t_off;
        REQ(is_eligible_for_v30_root_h2(t_on), "CE fixture must be v30 root h2 eligible");

        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));
        H2Result r_off = run_h2_pruning(t_off, guard, 1.5, true, true, false, true, true,
                                        true, false, true, true, /*use_v30_h2=*/false);
        REQ(!r_off.computed, "use_v30_h2=false must bail out on >160k CE task");
        REQ(t_off.operators.size() == 160030ULL, "use_v30_h2=false must leave ops untouched");

        H2Result r_on = run_h2_pruning(t_on, guard, 2.0, true, true, false, true, true,
                                       true, false, true, true, /*use_v30_h2=*/true);
        REQ(r_on.computed && !r_on.proved_unsolvable,
            "use_v30_h2=true projected non-CE forward h^2 must compute and remain solvable");
        REQ(t_on.operators.size() == 20ULL,
            "Projected forward h^2 must prune all 160,010 dead mutex-precondition ops");
        REQ(t_on.num_base_facts == 69,
            "Full-task forward reachability must compact away unreachable CE-fact c49 (70 -> 69)");
        REQ(simulate_plan_on_task(t_on, {"step_0"}),
            "Compacted CE task must remain solvable with step_0");
    }

    // 4c. Sound unsolvability proof when S has a mutex goal pair.
    {
        Task t_unsat = build_proj_ce_task(true, false);
        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));
        H2Result r = run_h2_pruning(t_unsat, guard, 2.0, true, true, false, true, true,
                                    true, false, true, true, /*use_v30_h2=*/true);
        REQ(r.computed && r.proved_unsolvable,
            "Projected non-CE forward h^2 must soundly prove unsolvable when S has mutex goal");
    }

    // 4d. Soundness: CE-modified facts excluded from S are NOT falsely deemed unsolvable.
    {
        Task t_ce_goal = build_proj_ce_task(false, true);
        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));
        H2Result r = run_h2_pruning(t_ce_goal, guard, 2.0, true, true, false, true, true,
                                    true, false, true, true, /*use_v30_h2=*/true);
        REQ(r.computed && !r.proved_unsolvable,
            "CE-modified goal facts excluded from S must remain solvable");
        REQ(simulate_plan_on_task(t_ce_goal, {"step_0"}),
            "Plan achieving CE-modified goal facts must remain valid after compaction");
    }

    // 4e-4h. Projected non-CE forward h^2 with >4,500 unmodified constant facts alongside
    //        20 active non-CE facts and >160k ops (nurikabe-style constant bloat fix + Audit [M3]).
    {
        enum class ConstGoalMode { Solvable, ConstFalsePos, ConstTrueNeg };
        auto build_const_bloat_ce_task = [](ConstGoalMode gmode) -> Task {
            constexpr int kConstTrue = 2300;
            constexpr int kConstFalse = 2300;
            constexpr int kConst = kConstTrue + kConstFalse; // 4,600 > 4,500 constants!
            constexpr int kS = 20;                           // 20 active non-CE facts (NS == 20 <= 4096)
            constexpr int kCE = 50;                          // 50 CE-modified facts
            constexpr int kN = kConst + kS + kCE;
            const int s_base = kConst;
            const int ce_base = kConst + kS;
            const int f_const_true = 0;
            const int f_const_false = kConstTrue;

            Task task;
            task.num_base_facts = kN;
            task.num_facts = kN;
            task.fact_names.reserve(kN);
            for (int i = 0; i < kConst; ++i) {
                task.fact_names.push_back("(k k" + std::to_string(i) + ")");
            }
            for (int i = 0; i < kS; ++i) {
                task.fact_names.push_back("(s s" + std::to_string(i) + ")");
            }
            for (int i = 0; i < kCE; ++i) {
                task.fact_names.push_back("(e e" + std::to_string(i) + ")");
            }
            task.initial_state = WorkingState(kN);
            for (int i = 0; i < kConstTrue; ++i) {
                task.initial_state.set(i);
            }
            task.initial_state.set(s_base + 0); // s0 true initially (exact-1 ring on s0..s19)

            for (int i = 0; i < kS; ++i) {
                const int nxt = (i + 1) % kS;
                std::vector<CondEffect> ces;
                if (i == 0) {
                    // Live CE testing const-true positively and const-false negatively.
                    CondEffect ce_live;
                    ce_live.pos_cond = {f_const_true};
                    ce_live.neg_cond = {f_const_false};
                    ce_live.adds = {ce_base + 0, ce_base + 1};
                    ces.push_back(ce_live);
                    for (int j = 2; j < kCE - 2; ++j) {
                        CondEffect ce_t;
                        ce_t.pos_cond = {ce_base + 0};
                        ce_t.adds = {ce_base + j};
                        ces.push_back(ce_t);
                    }
                    // Dead CE requiring const-false positively -> only producer of e48!
                    CondEffect ce_dead_pos;
                    ce_dead_pos.pos_cond = {f_const_false};
                    ce_dead_pos.adds = {ce_base + kCE - 2};
                    ces.push_back(ce_dead_pos);
                    // Dead CE requiring const-true negatively -> only producer of e49!
                    CondEffect ce_dead_neg;
                    ce_dead_neg.neg_cond = {f_const_true};
                    ce_dead_neg.adds = {ce_base + kCE - 1};
                    ces.push_back(ce_dead_neg);
                }
                push_op(task, "step_" + std::to_string(i),
                        {s_base + i, f_const_true}, {f_const_false},
                        {s_base + nxt}, {s_base + i}, std::move(ces));
            }

            // Dead ops requiring false constant literals.
            push_op(task, "dead_const_pos_op", {s_base + 0, f_const_false}, {},
                    {s_base + 1}, {s_base + 0});
            push_op(task, "dead_const_neg_op", {s_base + 0}, {f_const_true},
                    {s_base + 1}, {s_base + 0});

            // 160,010 dead ops requiring mutex active non-CE pair {s0, s1}.
            for (int k = 0; k < 160010; ++k) {
                push_op(task, "dead_mutex_op", {s_base + 0, s_base + 1}, {},
                        {s_base + 2}, {s_base + 0});
            }

            if (gmode == ConstGoalMode::ConstFalsePos) {
                task.goal_pos = {s_base + 1, f_const_false};
            } else if (gmode == ConstGoalMode::ConstTrueNeg) {
                task.goal_pos = {s_base + 1};
                task.goal_neg = {f_const_true};
            } else {
                task.goal_pos = {s_base + 1, ce_base + 0, f_const_true};
                task.goal_neg = {f_const_false};
            }
            return task;
        };

        // 4e. >4,500 constant facts excluded from S -> NS == 20 <= 4096 passes!
        //     Prunes constant-false ops, constant-false CEs, and all 160,010 active-S mutex ops!
        {
            Task t_off = build_const_bloat_ce_task(ConstGoalMode::Solvable);
            Task t_on = t_off;
            REQ(is_eligible_for_v30_root_h2(t_on),
                "Const-bloated >160k CE task must be v30 root h2 eligible");

            ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));
            H2Result r_off = run_h2_pruning(t_off, guard, 1.5, true, true, false, true, true,
                                            true, false, true, true, /*use_v30_h2=*/false);
            REQ(!r_off.computed, "use_v30_h2=false must bail out on >160k const-bloated CE task");

            H2Result r_on = run_h2_pruning(t_on, guard, 2.5, true, true, false, true, true,
                                           true, false, true, true, /*use_v30_h2=*/true);
            REQ(r_on.computed && !r_on.proved_unsolvable,
                "Excluding >4,500 constant facts from S must allow projected non-CE forward h^2 (NS==20) to compute");
            REQ(t_on.operators.size() == 20ULL,
                "Must prune all 160,010 mutex ops plus constant-false op preconditions, leaving 20 step ops");
            REQ(count_ops_with_prefix(t_on, "dead_const_") == 0ULL,
                "Constant-false op preconditions must be pruned");
            REQ(count_ops_with_prefix(t_on, "dead_mutex_op") == 0ULL,
                "Active non-CE mutex pairs must prune all 160,010 dead mutex ops");

            // Dead CEs (producing e48 and e49) and all 2300 permanently-false constants must compact away!
            bool saw_e48 = false;
            bool saw_e49 = false;
            for (const auto& fn : t_on.fact_names) {
                if (fn == "(e e48)") saw_e48 = true;
                if (fn == "(e e49)") saw_e49 = true;
            }
            REQ(!saw_e48 && !saw_e49,
                "CEs with false constant pos/neg conditions must be pruned so e48 and e49 compact away");
            REQ(t_on.num_base_facts == 2300 + 20 + 48,
                "Compaction must drop all 2,300 const-false facts plus 2 dead-CE facts");
            REQ(simulate_plan_on_task(t_on, {"step_0"}),
                "Compacted const-bloated CE task must remain solvable with step_0");
        }

        // 4f. Constant-false positive goal must soundly prove unsolvable.
        {
            Task t_unsat_pos = build_const_bloat_ce_task(ConstGoalMode::ConstFalsePos);
            ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));
            H2Result r = run_h2_pruning(t_unsat_pos, guard, 2.5, true, true, false, true, true,
                                        true, false, true, true, /*use_v30_h2=*/true);
            REQ(r.computed && r.proved_unsolvable,
                "Constant-false positive goal must be soundly proved unsolvable");
        }

        // 4g. Constant-true negative goal must soundly prove unsolvable.
        {
            Task t_unsat_neg = build_const_bloat_ce_task(ConstGoalMode::ConstTrueNeg);
            ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));
            H2Result r = run_h2_pruning(t_unsat_neg, guard, 2.5, true, true, false, true, true,
                                        true, false, true, true, /*use_v30_h2=*/true);
            REQ(r.computed && r.proved_unsolvable,
                "Constant-true negative goal must be soundly proved unsolvable");
        }

        // 4h. Audit [M3]: >2,000,000 total CEs must cleanly bail out leaving task unmodified.
        {
            constexpr int kS = 20;
            constexpr int kCE = 30;
            constexpr int kN = kS + kCE;
            Task t_big_ce;
            t_big_ce.num_base_facts = kN;
            t_big_ce.num_facts = kN;
            t_big_ce.fact_names.reserve(kN);
            for (int i = 0; i < kS; ++i) t_big_ce.fact_names.push_back("(s s" + std::to_string(i) + ")");
            for (int i = 0; i < kCE; ++i) t_big_ce.fact_names.push_back("(c c" + std::to_string(i) + ")");
            t_big_ce.initial_state = WorkingState(kN);
            t_big_ce.initial_state.set(0);
            t_big_ce.goal_pos = {1};

            for (int i = 0; i < kS; ++i) {
                const int nxt = (i + 1) % kS;
                std::vector<CondEffect> ces;
                if (i == 0) {
                    for (int j = 0; j < kCE; ++j) {
                        CondEffect ce;
                        ce.adds = {kS + j};
                        ces.push_back(ce);
                    }
                }
                push_op(t_big_ce, "s_" + std::to_string(i), {i}, {}, {nxt}, {i}, std::move(ces));
            }
            // Add 290 ops each with 7,000 CEs => 2,030,000 total CEs (> 2,000,000 cap!) and
            // nce = 7000 > 6325 so run_h2_pruning dispatches to run_projected_non_ce_fwd_h2.
            std::vector<CondEffect> chunk_ces(7000);
            for (int j = 0; j < 7000; ++j) {
                chunk_ces[static_cast<std::size_t>(j)].adds = {kS + (j % kCE)};
            }
            for (int k = 0; k < 290; ++k) {
                push_op(t_big_ce, "big_ce_" + std::to_string(k), {0}, {}, {1}, {0}, chunk_ces);
            }
            const std::size_t orig_ops = t_big_ce.operators.size();
            const int orig_facts = t_big_ce.num_base_facts;

            ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));
            H2Result r = run_h2_pruning(t_big_ce, guard, 2.5, true, true, false, true, true,
                                        true, false, true, true, /*use_v30_h2=*/true);
            REQ(!r.computed && !r.proved_unsolvable,
                "Audit [M3]: >2M total CEs must bail out cleanly without computing");
            REQ(t_big_ce.operators.size() == orig_ops && t_big_ce.num_base_facts == orig_facts,
                "Audit [M3]: bailout must leave task completely unmodified");
        }
    }
}

// ============================================================================
// 5. Iterative Control-Pivoted Backward h^2 + Non-Truncating Control Oracle
// ============================================================================
void test_iter_ctrl_h2_and_non_truncating_nogoods() {
    // 5a. Direct unit test of DeadEndNogoodDB non-truncating control-forbidden oracle
    //     with > 300 forbidden atoms for a single control value (zero truncation past 256!).
    {
        constexpr int kC = 20;
        constexpr int kW = 350;
        constexpr int kN = kC + kW;
        Task task;
        task.num_base_facts = kN;
        task.num_facts = kN;
        task.fact_names.reserve(kN);
        for (int i = 0; i < kC; ++i) task.fact_names.push_back("(ctrl c" + std::to_string(i) + ")");
        for (int i = 0; i < kW; ++i) task.fact_names.push_back("(w w" + std::to_string(i) + ")");
        task.initial_state = WorkingState(kN);
        task.initial_state.set(0);
        task.goal_pos = {kC - 1};

        for (int i = 0; i < kC - 1; ++i) {
            push_op(task, "c_step_" + std::to_string(i), {i}, {}, {i + 1}, {i});
        }
        for (int i = 0; i < kW; ++i) {
            push_op(task, "set_w_" + std::to_string(i), {0}, {}, {kC + i}, {});
        }

        H2Result h2;
        h2.computed = true;
        std::vector<int> c_grp;
        for (int i = 0; i < kC; ++i) c_grp.push_back(i);
        h2.mutex_groups.push_back(c_grp);

        // Mark c18 as dead; for c1 forbid 320 world facts w0..w319 (> 256!), leaving w320..w349 allowed.
        h2.ctrl_dead_facts = {18};
        for (int i = 0; i < kC; ++i) {
            if (i == 18) continue;
            h2.ctrl_pivot_facts.push_back(i);
            std::vector<int> forb;
            if (i == 1) {
                for (int w = 0; w < 320; ++w) forb.push_back(kC + w);
            }
            h2.ctrl_forbidden_facts.push_back(std::move(forb));
        }

        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));
        FDREncoder fdr(task, guard, &h2);
        DeadEndNogoodDB db(task, fdr, guard);
        db.seed_h2_dead_end_pairs(h2);

        REQ(db.has_h2_pairs(), "Non-truncating ctrl oracle must activate has_h2_pairs()");
        REQ(db.has_nogoods(), "Non-truncating ctrl oracle must activate has_nogoods()");
        REQ(db.is_eligible(), "Non-truncating ctrl oracle must activate is_eligible()");

        const int ctrl_var = fdr.fact_to_var(0);
        for (int i = 0; i < kC; ++i) {
            REQ(fdr.fact_to_var(i) == ctrl_var, "All control facts must share one FDR variable");
        }

        std::vector<std::uint64_t> packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);

        // Every single forbidden atom w0..w319 (including indices 256..319!) must match!
        for (int w = 0; w < 320; ++w) {
            WorkingState ws(kN);
            ws.set(1);
            ws.set(kC + w);
            fdr.pack(ws, packed.data());
            const int wvar = fdr.fact_to_var(kC + w);
            REQ(db.matches_any(packed.data()),
                "matches_any must catch all 320 forbidden atoms with zero truncation");
            REQ(db.matches_changed(packed.data(), {ctrl_var}),
                "matches_changed(ctrl_var) must catch all 320 forbidden atoms");
            REQ(db.matches_changed(packed.data(), {wvar}),
                "matches_changed(wvar) must catch all 320 forbidden atoms");
        }

        // Allowed atoms w320..w349 with c1 must NOT match (zero false positives).
        for (int w = 320; w < kW; ++w) {
            WorkingState ws(kN);
            ws.set(1);
            ws.set(kC + w);
            fdr.pack(ws, packed.data());
            const int wvar = fdr.fact_to_var(kC + w);
            REQ(!db.matches_any(packed.data()),
                "Allowed atom with c1 must not trigger false positive");
            REQ(!db.matches_changed(packed.data(), {ctrl_var, wvar}),
                "matches_changed must not trigger false positive on allowed atom");
        }

        // Another control value c2 with w0..w319 must NOT match.
        for (int w = 0; w < 320; w += 37) {
            WorkingState ws(kN);
            ws.set(2);
            ws.set(kC + w);
            fdr.pack(ws, packed.data());
            REQ(!db.matches_any(packed.data()),
                "Other control value c2 must not trigger false positive");
        }

        // Dead control value c18 must match.
        {
            WorkingState ws(kN);
            ws.set(18);
            fdr.pack(ws, packed.data());
            REQ(db.matches_any(packed.data()), "Dead control value c18 must match matches_any");
            REQ(db.matches_changed(packed.data(), {ctrl_var}),
                "Dead control value c18 must match matches_changed(ctrl_var)");
        }
    }

    // 5b. Full end-to-end iterative run_ctrl_pivoted_bwd_h2 (>160k STRIPS ops)
    //     + fact compaction + non-truncating ctrl_forbidden_facts -> DeadEndNogoodDB!
    {
        constexpr int kC = 20;      // c0..c19: c0=init, c19=goal, c17=dead branch!
        constexpr int kW = 310;     // w0..w309 (> 256!): forbidden at c1, allowed at c2 (cleared on c2->c19)
        constexpr int kDeadF = 2;   // d0, d1: only produced on dead branch c17 (compacted away!)
        constexpr int kN = kC + kW + kDeadF;
        const int f_d0 = kC + kW;
        const int f_d1 = kC + kW + 1;

        Task task;
        task.num_base_facts = kN;
        task.num_facts = kN;
        task.fact_names.reserve(kN);
        for (int i = 0; i < kC; ++i) task.fact_names.push_back("(ctrl c" + std::to_string(i) + ")");
        for (int i = 0; i < kW; ++i) task.fact_names.push_back("(w w" + std::to_string(i) + ")");
        task.fact_names.push_back("(dead d0)");
        task.fact_names.push_back("(dead d1)");
        task.initial_state = WorkingState(kN);
        task.initial_state.set(0); // c0 initially true
        task.goal_pos = {19};      // c19
        for (int w = 0; w < kW; ++w) task.goal_neg.push_back(kC + w);

        // Live control path c0 -> c1 -> c19 (clean) and c0 -> c2 -> c19 (deletes w_k).
        push_op(task, "c0_to_c1_clean", {0}, {}, {1}, {0});
        push_op(task, "c1_to_c19", {1}, {}, {19}, {1});
        for (int w = 0; w < kW; ++w) {
            // Forward-reachable dead-end trigger at c1: c0 -> c1 adding w_k (cannot be cleared at c1!)
            push_op(task, "c0_to_c1_bad_" + std::to_string(w), {0}, {}, {1, kC + w}, {0});
            // Valid path via c2 so w_k survives compaction (F[c2][w_k] && R[c2][w_k] == true!)
            push_op(task, "c0_to_c2_set_" + std::to_string(w), {0}, {}, {2, kC + w}, {0});
            push_op(task, "c2_to_c19_clr_" + std::to_string(w), {2, kC + w}, {}, {19}, {2, kC + w});
        }
        // Make c3..c16 & c18 part of a clean live chain c2 -> c3 -> ... -> c16 -> c18 -> c19
        {
            const std::vector<int> chain = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 18, 19};
            for (std::size_t i = 0; i + 1 < chain.size(); ++i) {
                push_op(task, "chain_" + std::to_string(i), {chain[i]}, {}, {chain[i + 1]}, {chain[i]});
            }
        }
        // Dead branch c0 -> c17, then c17 produces d0 and d1:
        // c17 has NO path to c19 => c17, d0, d1 and all ops touching them must be pruned & compacted!
        push_op(task, "enter_dead_c17", {0}, {}, {17}, {0});
        push_op(task, "dead_c17_add_d0", {17}, {}, {f_d0}, {});
        push_op(task, "dead_c17_loop", {17, f_d0}, {}, {f_d1}, {});

        // Pad with > 160,000 dead ops on c17 (plus a few harmless ops on c0 -> c1) to cross 160k ops!
        for (int k = 0; k < 160000; ++k) {
            push_op(task, "dead_pad", {17}, {}, {f_d0}, {});
        }

        Task t_off = task;
        Task t_on = task;
        REQ(is_eligible_for_v30_root_h2(t_on), "160k+ STRIPS fixture must be v30 root h2 eligible");

        ResourceGuard guard(fixture_time_sec(30.0), fixture_memory_mb(2048));
        H2Result r_off = run_h2_pruning(t_off, guard, 3.0, true, true, false, true, true,
                                        true, false, true, true, /*use_v30_h2=*/false);
        REQ(r_off.computed && !r_off.proved_unsolvable,
            "v29 ctrl-pivoted h^2 should compute when use_v30_h2=false");
        REQ(t_off.num_base_facts == kN,
            "use_v30_h2=false must keep original fact count (no fact compaction)");
        REQ(r_off.ctrl_pivot_facts.empty(),
            "use_v30_h2=false must leave v30 ctrl_pivot_facts empty");

        H2Result r_on = run_h2_pruning(t_on, guard, 3.0, true, true, false, true, true,
                                       true, false, true, true, /*use_v30_h2=*/true);
        REQ(r_on.computed && !r_on.proved_unsolvable,
            "v30 iterative ctrl-pivoted h^2 must compute and remain solvable");
        REQ(t_on.num_base_facts == kN - 3,
            "v30 ctrl-pivoted h^2 must compact away dead c17, d0, d1 (3 facts)");
        REQ(t_on.operators.size() < 2000ULL,
            "v30 ctrl-pivoted h^2 must prune all 160,000 dead ops on c17 and dead c0->c1_bad ops");
        REQ(r_on.ctrl_pivot_facts.size() == static_cast<std::size_t>(kC - 1),
            "All 19 surviving control facts must be emitted in ctrl_pivot_facts");
        REQ(r_on.ctrl_forbidden_facts.size() == r_on.ctrl_pivot_facts.size(),
            "ctrl_forbidden_facts must align 1-to-1 with ctrl_pivot_facts");

        // Locate post-compaction fact ID for c1 and verify ALL 310 w_k are forbidden at c1!
        int new_c1 = -1;
        int new_c2 = -1;
        std::vector<int> new_w;
        for (int f = 0; f < t_on.num_base_facts; ++f) {
            if (t_on.fact_names[static_cast<std::size_t>(f)] == "(ctrl c1)") new_c1 = f;
            if (t_on.fact_names[static_cast<std::size_t>(f)] == "(ctrl c2)") new_c2 = f;
            if (t_on.fact_names[static_cast<std::size_t>(f)].rfind("(w w", 0) == 0) {
                new_w.push_back(f);
            }
        }
        REQ(new_c1 >= 0 && new_c2 >= 0 && new_w.size() == static_cast<std::size_t>(kW),
            "Surviving c1, c2, and all 310 w_k facts must map cleanly after compaction");

        int c1_pos = -1;
        for (std::size_t i = 0; i < r_on.ctrl_pivot_facts.size(); ++i) {
            if (r_on.ctrl_pivot_facts[i] == new_c1) {
                c1_pos = static_cast<int>(i);
                break;
            }
        }
        REQ(c1_pos >= 0, "Post-compaction c1 must be in ctrl_pivot_facts");
        // Note: on pass 0, c0_to_c1_bad_* was pruned because R[c1][w_k] == 0!
        // Then on iterative pass 1, since c0_to_c1_bad_* was pruned, F[c1][w_k] ALSO became 0!
        // Verify that iterative pass 1 pruned all c0_to_c1_bad_* ops AND preserved valid plans!
        REQ(count_ops_with_prefix(t_on, "c0_to_c1_bad_") == 0ULL,
            "Iterative pass must prune all c0_to_c1_bad_* dead operators");
        REQ(simulate_plan_on_task(t_on, {"c0_to_c1_clean", "c1_to_c19"}),
            "Clean plan c0 -> c1 -> c19 must remain valid");
        REQ(simulate_plan_on_task(t_on, {"c0_to_c2_set_0", "c2_to_c19_clr_0"}),
            "Plan c0 -> c2 -> c19 clearing w0 must remain valid");

        // Now also test BOTH:
        // (i) a 2-pass iterative F <-> R cascade (where pass 0 prunes c16->c1 carrying bad_flag,
        //     and pass 1 then discovers z is unreachable in F_1 and prunes use_z & compacts z!),
        // (ii) a live bridge c2 -> c1 so all 310 w_k stay in F[c1] \ R[c1] after all 4 passes
        //      and flow into DeadEndNogoodDB with ZERO truncation past 256!
        Task task2 = task;
        const int f_bad = task2.num_base_facts;
        const int f_z = f_bad + 1;
        task2.num_base_facts += 2;
        task2.num_facts = task2.num_base_facts;
        task2.fact_names.push_back("(bad b0)");
        task2.fact_names.push_back("(cascade z0)");
        task2.initial_state = WorkingState(task2.num_base_facts);
        task2.initial_state.set(0);
        task2.goal_neg.push_back(f_bad);
        // Clean c0 -> c2 and live bridge c2 -> c1 (so (c1, w_k) is reachable in F[c1] via surviving ops).
        push_op(task2, "c0_to_c2_clean", {0}, {}, {2}, {0});
        push_op(task2, "c2_to_c1_bridge", {2}, {}, {1}, {2});
        // 2-pass cascade: c0 -> c16 sets f_bad; c16 -> c1 prevails f_bad and adds f_z;
        // use_z: {c1, f_z} -> c19 looks live after pass 0 (F_0[c1][z]=1 && R_0[c1][z]=1),
        // then is pruned on pass 1 once c16->c1 is gone!
        push_op(task2, "enter_c16_bad", {0}, {}, {16, f_bad}, {0});
        push_op(task2, "c16_to_c1_add_z", {16, f_bad}, {}, {1, f_z}, {16});
        push_op(task2, "use_z_cascade", {1, f_z}, {}, {19}, {1, f_z});

        H2Result r2 = run_h2_pruning(task2, guard, 3.0, true, true, false, true, true,
                                     true, false, true, true, /*use_v30_h2=*/true);
        REQ(r2.computed && !r2.proved_unsolvable,
            "Bridge + cascade STRIPS task must compute and remain solvable");
        REQ(count_ops_with_prefix(task2, "use_z_cascade") == 0ULL,
            "Iterative pass 1 must prune 2-hop cascaded dead op use_z_cascade");

        int b_c1 = -1;
        int b_c2 = -1;
        bool saw_z = false;
        std::vector<int> b_w;
        for (int f = 0; f < task2.num_base_facts; ++f) {
            if (task2.fact_names[static_cast<std::size_t>(f)] == "(ctrl c1)") b_c1 = f;
            if (task2.fact_names[static_cast<std::size_t>(f)] == "(ctrl c2)") b_c2 = f;
            if (task2.fact_names[static_cast<std::size_t>(f)] == "(cascade z0)") saw_z = true;
            if (task2.fact_names[static_cast<std::size_t>(f)].rfind("(w w", 0) == 0) {
                b_w.push_back(f);
            }
        }
        REQ(!saw_z, "Iterative pass 1 must compact away 2-hop cascaded unreachable fact z0");
        REQ(b_c1 >= 0 && b_c2 >= 0 && b_w.size() == static_cast<std::size_t>(kW),
            "Bridge task must keep c1, c2, and all 310 w_k facts");

        int b_c1_pos = -1;
        for (std::size_t i = 0; i < r2.ctrl_pivot_facts.size(); ++i) {
            if (r2.ctrl_pivot_facts[i] == b_c1) {
                b_c1_pos = static_cast<int>(i);
                break;
            }
        }
        REQ(b_c1_pos >= 0 &&
                r2.ctrl_forbidden_facts[static_cast<std::size_t>(b_c1_pos)].size() ==
                    static_cast<std::size_t>(kW),
            "All 310 w_k (> 256!) must survive into ctrl_forbidden_facts[c1] with zero truncation");

        FDREncoder fdr2(task2, guard, &r2);
        DeadEndNogoodDB db2(task2, fdr2, guard);
        db2.seed_h2_dead_end_pairs(r2);
        REQ(db2.has_h2_pairs(), "End-to-end ctrl oracle must be active in DeadEndNogoodDB");

        std::vector<std::uint64_t> p2(static_cast<std::size_t>(fdr2.words_per_state()), 0ULL);
        const int cvar2 = fdr2.fact_to_var(b_c1);
        for (int wf : b_w) {
            WorkingState ws_bad(task2.num_base_facts);
            ws_bad.set(b_c1);
            ws_bad.set(wf);
            fdr2.pack(ws_bad, p2.data());
            REQ(db2.matches_any(p2.data()),
                "End-to-end DeadEndNogoodDB must match every single one of 310 forbidden (c1, w_k)");
            REQ(db2.matches_changed(p2.data(), {cvar2}),
                "End-to-end matches_changed(ctrl_var) must match every single (c1, w_k)");

            WorkingState ws_ok(task2.num_base_facts);
            ws_ok.set(b_c2);
            ws_ok.set(wf);
            fdr2.pack(ws_ok, p2.data());
            REQ(!db2.matches_any(p2.data()),
                "End-to-end DeadEndNogoodDB must NOT falsely prune solvable (c2, w_k)");
        }
        WorkingState ws_clean(task2.num_base_facts);
        ws_clean.set(b_c1);
        fdr2.pack(ws_clean, p2.data());
        REQ(!db2.matches_any(p2.data()),
            "Clean solvable state (c1) must NOT match dead-end oracle");
    }
}

} // namespace

int main() {
    test_bisimilar_conduit_collapse();
    test_tx_lock_zero_world_commit_pruning();
    test_v30_split_and_bwd_prune_gates();
    test_projected_non_ce_fwd_h2();
    test_iter_ctrl_h2_and_non_truncating_nogoods();
    std::cout << "test_v30_ground_h2: ALL PASSED\n";
    return 0;
}
