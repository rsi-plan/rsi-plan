#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "search.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace autoplan::v27_agenda_detail {

struct AgendaBudgetSnapshot {
    double depth0_goal_sec = 0.0;
    double stall_cap = 0.0;
    double dyn_cap = 0.0;
    double total_cap = 0.0;
    double hard_dl_span = 0.0;
    double v26_stall_grace = 0.0;
    std::size_t max_agenda_bytes = 0;
    std::size_t mono_op_cap = 0;
};

AgendaBudgetSnapshot inspect_budget(std::size_t num_ops, double initial_left,
                                    std::size_t memory_limit_mb, int mono_achieved,
                                    bool monotonic_enabled, bool use_v24_agenda,
                                    bool use_v26_budget, bool use_v27_agenda) noexcept;

} // namespace autoplan::v27_agenda_detail

namespace autoplan::v28_agenda_detail {

struct V28BudgetSnapshot {
    double depth0_goal_sec = 0.0;
    double stall_cap = 0.0;
    double dyn_cap = 0.0;
    double total_cap = 0.0;
    double hard_dl_span = 0.0;
    std::size_t max_agenda_bytes = 0;
    std::size_t rss_limit_bytes = 0;
    std::size_t mono_op_cap = 0;
};

V28BudgetSnapshot inspect_budget(std::size_t num_ops, double initial_left,
                                 std::size_t memory_limit_mb, int mono_achieved,
                                 bool use_v24_agenda, bool use_v26_budget,
                                 bool use_v27_agenda, bool use_v28_agenda) noexcept;

struct EvalFFComparison {
    bool dense_ok = false;
    bool stamped_ok = false;
    int dense_h_ff = -1;
    int stamped_h_ff = -1;
    int dense_h_add = -1;
    int stamped_h_add = -1;
    std::vector<int> dense_pref;
    std::vector<int> stamped_pref;
    std::vector<int> dense_rp_ops;
    std::vector<int> stamped_rp_ops;
};

EvalFFComparison compare_stamped_vs_dense_eval_ff(const Task& task,
                                                  const std::vector<std::pair<State, int>>& queries,
                                                  bool with_conflict_tables,
                                                  int max_conflict_passes);

} // namespace autoplan::v28_agenda_detail

using namespace autoplan;

namespace {

void check(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "FAILED: " << msg << "\n";
        std::abort();
    }
}

bool near_eq(double a, double b) noexcept {
    return std::fabs(a - b) < 1e-9;
}

Task parse_and_ground(const std::string& dom_str, const std::string& prob_str,
                      ResourceGuard& guard) {
    auto d = parse_domain_str(dom_str);
    auto p = parse_problem_str(prob_str);
    validate_semantics(d, p);
    return ground_task(d, p, guard);
}

int add_op(Task& task, const std::string& name, std::vector<int> pos_pre,
           std::vector<int> neg_pre, std::vector<int> adds, std::vector<int> dels,
           double cost = 1.0) {
    GroundOperator op;
    op.name_offset = static_cast<std::uint32_t>(task.op_name_pool.size());
    op.name_len = static_cast<std::uint32_t>(name.size());
    task.op_name_pool.insert(task.op_name_pool.end(), name.begin(), name.end());
    op.cost = cost;
    op.pos_pre = std::move(pos_pre);
    op.neg_pre = std::move(neg_pre);
    op.add_effects = std::move(adds);
    op.del_effects = std::move(dels);
    const int id = static_cast<int>(task.operators.size());
    task.operators.push_back(std::move(op));
    return id;
}

// -----------------------------------------------------------------------------
// Test 1: Exact equivalence of lazy-stamped eval_single_goal_ff vs dense reset
// -----------------------------------------------------------------------------
void test_stamped_vs_dense_eval_ff_equivalence() {
    // 1a. Rich small task with 0-arity ops, neg_pre, >2 add effects, conflicts, and dead-ends.
    {
        Task t;
        // Facts: 0..23
        t.num_facts = t.num_base_facts = 24;
        t.initial_state = State(t.num_facts);
        t.initial_state.set(0); // base resource A
        t.initial_state.set(1); // base resource B (will be clobbered by shortcut op)
        t.initial_state.set(2); // neg_pre blocker initially true
        for (int i = 0; i < t.num_facts; ++i) {
            t.fact_names.push_back("(f" + std::to_string(i) + ")");
        }
        t.goal_pos = {10, 11, 12, 13};

        // 0-arity operator adding 3 facts (>2 inline adds fallback path).
        add_op(t, "zero_arity_seed", {}, {}, {3, 4, 5}, {});
        // Operator gated by neg_pre(2) and one clearing fact 2.
        add_op(t, "clear_blocker", {0}, {}, {6}, {2});
        add_op(t, "gated_step", {3, 4}, {2}, {7}, {});
        // Clobbering shortcut vs clean alternative (exercises conflict-avoidance passes).
        add_op(t, "clobber_make_8", {0, 1}, {}, {8}, {1});
        add_op(t, "clean_make_8", {5, 6}, {}, {8}, {}, 2.0);
        add_op(t, "make_9", {1, 7}, {}, {9}, {});
        add_op(t, "make_goal_10", {8, 9}, {}, {10, 11, 12}, {});
        add_op(t, "alt_goal_10", {0, 3, 5}, {}, {10}, {0});
        // Multi-hop chain to fact 13.
        add_op(t, "step_14", {4, 5}, {}, {14, 15}, {});
        add_op(t, "step_16", {14, 15, 7}, {}, {16}, {});
        add_op(t, "make_goal_13", {16, 8}, {}, {13}, {});
        // Unreachable fact 22 (needs fact 21 which has no producer).
        add_op(t, "unreach_22", {21}, {}, {22}, {});

        State s1 = t.initial_state;
        State s2 = t.initial_state;
        s2.clear(2);
        s2.set(6);
        State s3 = s2;
        s3.set(3);
        s3.set(4);
        s3.set(5);
        s3.set(8);

        const std::vector<std::pair<State, int>> queries = {
            {s1, 10}, {s1, 13}, {s1, 22}, {s2, 10}, {s2, 13},
            {s3, 10}, {s3, 13}, {s1, 7},  {s2, 9},  {s3, 22},
        };

        for (bool with_cf : {false, true}) {
            const int passes = with_cf ? 5 : 1;
            const auto cmp =
                v28_agenda_detail::compare_stamped_vs_dense_eval_ff(t, queries, with_cf, passes);
            check(cmp.dense_ok == cmp.stamped_ok, "eval_ff ok mismatch on rich small task");
            check(cmp.dense_h_ff == cmp.stamped_h_ff, "eval_ff h_ff mismatch on rich small task");
            check(cmp.dense_h_add == cmp.stamped_h_add,
                  "eval_ff h_add mismatch on rich small task");
            check(cmp.dense_pref == cmp.stamped_pref,
                  "eval_ff pref_ops mismatch on rich small task");
            check(cmp.dense_rp_ops == cmp.stamped_rp_ops,
                  "eval_ff rp_ops mismatch on rich small task");
        }
    }

    // 1b. Large operator table (>5000 ops) with many inactive ops + sequential stamped queries.
    {
        Task t;
        constexpr int kFacts = 220;
        t.num_facts = t.num_base_facts = kFacts;
        t.initial_state = State(kFacts);
        t.initial_state.set(0);
        t.initial_state.set(1);
        for (int i = 0; i < kFacts; ++i) {
            t.fact_names.push_back("(lf" + std::to_string(i) + ")");
        }
        t.goal_pos = {20, 40, 60, 80};

        // Active chain 0 -> 1 -> ... -> 80 with branching costs & tie breaks.
        for (int i = 1; i <= 80; ++i) {
            add_op(t, "chain_" + std::to_string(i), {i - 1}, {}, {i}, {});
            if (i >= 2) {
                add_op(t, "skip_" + std::to_string(i), {i - 2, i - 1}, {}, {i}, {}, 1.0);
            }
        }
        // Conflict path on fact 1 -> 90 -> 80.
        add_op(t, "clob_90", {0, 1}, {}, {90}, {1});
        add_op(t, "clob_91", {1, 10}, {}, {91}, {});
        add_op(t, "clob_goal_80", {90, 91}, {}, {80}, {});

        // 5000 background operators gated by unreachable/rare facts 100..219.
        for (int i = 0; i < 5000; ++i) {
            const int p1 = 100 + (i % 60);
            const int p2 = 160 + ((i / 60) % 55);
            const int eff = 100 + ((i * 7 + 3) % 115);
            add_op(t, "bg_" + std::to_string(i), {p1, p2}, {}, {eff}, {});
        }

        std::vector<std::pair<State, int>> queries;
        for (int step = 0; step < 12; ++step) {
            State st = t.initial_state;
            for (int f = 0; f <= step * 5; ++f) st.set(f);
            queries.emplace_back(st, 20);
            queries.emplace_back(st, 60);
            queries.emplace_back(st, 80);
            queries.emplace_back(st, 219); // unreachable
        }

        for (bool with_cf : {false, true}) {
            const int passes = with_cf ? 5 : 1;
            const auto cmp =
                v28_agenda_detail::compare_stamped_vs_dense_eval_ff(t, queries, with_cf, passes);
            check(cmp.dense_ok == cmp.stamped_ok, "eval_ff ok mismatch on >5000-op task");
            check(cmp.dense_h_ff == cmp.stamped_h_ff, "eval_ff h_ff mismatch on >5000-op task");
            check(cmp.dense_h_add == cmp.stamped_h_add, "eval_ff h_add mismatch on >5000-op task");
            check(cmp.dense_pref == cmp.stamped_pref,
                  "eval_ff pref_ops mismatch on >5000-op task");
            check(cmp.dense_rp_ops == cmp.stamped_rp_ops,
                  "eval_ff rp_ops mismatch on >5000-op task");
        }
    }

    std::cout << "PASS: test_stamped_vs_dense_eval_ff_equivalence\n";
}

// -----------------------------------------------------------------------------
// Test 2: Lazy non-preferred expansion completeness under use_v28_agenda
// -----------------------------------------------------------------------------
void test_lazy_nonpref_expansion_completeness() {
    // Pure domain-independent monotonic-goal STRIPS task (12 goals so try_agenda runs):
    // - At the start of each goal g_k, preferred operators descend h_ff along a 3-step trap
    //   branch (token -> trap1 -> trap2 -> dead-end, deleting `token` which has no restorer!).
    //   The relaxed plan prefers the trap because `trap_finish` has lower arity/distance than the
    //   real path, and `trap_finish` only fails concretely due to a negative precondition `(not trap2)`.
    //   Wait: in concrete execution, the ONLY valid path takes the NON-preferred action `safe_init`
    //   from the root (or before taking the trap), which adds `safe_ready` and leads to `done(g_k)`!
    // - Under lazy non-preferred expansion, `q_pref` pops root, expands ONLY preferred `trap_1`
    //   (deferring root's non-preferred `safe_init`), descends `trap_1 -> trap_2` while `h_ff`
    //   drops, then hits the dead end; `q_reg` MUST still pop root and expand `safe_init`!
    auto build_trap_task = [](bool solvable) -> Task {
        Task t;
        constexpr int kGoals = 12;
        // Per goal k (stride 8 facts):
        //   0: pos0(k)      (initially true; reversible via reset from trap2)
        //   1: trap1(k)
        //   2: trap2(k)
        //   3: blocker(k)   (added by trap2, blocks trap_finish via neg_pre)
        //   4: safe1(k)
        //   5: safe2(k)
        //   6: safe3(k)
        //   7: done(k)      (monotonic goal)
        constexpr int kStride = 8;
        t.num_facts = t.num_base_facts = kGoals * kStride;
        t.initial_state = State(t.num_facts);
        for (int i = 0; i < t.num_facts; ++i) {
            t.fact_names.push_back("(tf" + std::to_string(i) + ")");
        }
        for (int k = 0; k < kGoals; ++k) {
            const int b = k * kStride;
            t.initial_state.set(b + 0); // pos0(k)
            t.goal_pos.push_back(b + 7);

            // Preferred 3-step trap: pos0 -> trap1 -> trap2(+blocker) -> trap_finish (neg_pre blocker).
            // At pos0: h_ff = 3 (trap1 is the ONLY preferred op).
            // After trap1: h_ff = 2 (strictly descends, triggering lazy deferral of pos0's non-pref!).
            // After trap2: blocker is true so trap_finish is inapplicable; reset returns to pos0 (already seen).
            add_op(t, "trap1_" + std::to_string(k), {b + 0}, {}, {b + 1}, {b + 0});
            add_op(t, "trap2_" + std::to_string(k), {b + 1}, {}, {b + 2, b + 3}, {b + 1});
            add_op(t, "trap_finish_" + std::to_string(k), {b + 2}, {b + 3}, {b + 7}, {});
            add_op(t, "trap_reset_" + std::to_string(k), {b + 2, b + 3}, {}, {b + 0},
                   {b + 2, b + 3}, 10.0);

            // Longer 4-step non-preferred safe path starting from pos0:
            // Must be discovered when q_reg expands the deferred non-preferred ops of pos0!
            if (solvable) {
                add_op(t, "safe1_" + std::to_string(k), {b + 0}, {}, {b + 4}, {}, 5.0);
                add_op(t, "safe2_" + std::to_string(k), {b + 4, b + 0}, {}, {b + 5}, {}, 5.0);
                add_op(t, "safe3_" + std::to_string(k), {b + 5, b + 4, b + 0}, {}, {b + 6}, {},
                       5.0);
                add_op(t, "safe_end_" + std::to_string(k), {b + 6, b + 5, b + 0}, {}, {b + 7}, {},
                       5.0);
            }
        }
        return t;
    };

    // 2a. Solvable variant: verify trap1_0 is preferred while safe1_0 is NOT preferred at root,
    //     then verify try_agenda solves all 12 goals via deferred q_reg expansion.
    {
        Task task = build_trap_task(/*solvable=*/true);
        const auto cmp = v28_agenda_detail::compare_stamped_vs_dense_eval_ff(
            task, {{task.initial_state, 7}}, /*with_conflict_tables=*/true,
            /*max_conflict_passes=*/5);
        check(cmp.stamped_ok && cmp.stamped_h_ff == 3,
              "root eval_ff must see 3-step preferred trap");
        check(cmp.stamped_pref.size() == 1ULL && task.op_name(cmp.stamped_pref[0]) == "trap1_0",
              "only trap1_0 must be preferred at root so safe1_0 is deferred");

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        SearchResult res;
        const bool ok = try_agenda(task, guard, res, /*use_v23_goal_order=*/true,
                                   /*use_v24_agenda=*/true, /*use_v26_budget=*/true,
                                   /*use_v27_agenda=*/true, /*use_v28_agenda=*/true);
        check(ok && res.status == SearchStatus::Solved,
              "lazy non-preferred expansion must solve trap task via deferred q_reg completeness");
        check(verify_grounded_plan(task, res),
              "trap task plan must pass concrete verify_grounded_plan");
    }

    // 2b. Unsolvable variant: must fail cleanly without emitting Unsolvable or corrupting state.
    {
        Task task = build_trap_task(/*solvable=*/false);
        const State orig_init = task.initial_state;
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        SearchResult res;
        const bool ok = try_agenda(task, guard, res, true, true, true, true, true);
        check(!ok && res.status != SearchStatus::Solved && res.plan.empty(),
              "unsolvable trap task must not report Solved");
        check(res.status != SearchStatus::Unsolvable,
              "try_agenda must never emit Unsolvable");
        check(task.initial_state == orig_init,
              "unsolvable trap task must preserve initial_state");
    }

    std::cout << "PASS: test_lazy_nonpref_expansion_completeness\n";
}

// -----------------------------------------------------------------------------
// Test 3: Smooth progress-gated monotonic agenda budgets (no 120s cliff)
// -----------------------------------------------------------------------------
void test_smooth_progress_gated_budget_scaling() {
    // 3a. Monotonic continuity across 10s..1800s with zero cliff at 120s.
    const std::vector<double> horizons = {
        10.0, 30.0, 50.0, 60.0, 90.0, 119.0, 120.0, 121.0, 150.0, 180.0, 300.0, 600.0, 1200.0,
        1800.0,
    };
    double prev_dyn = -1.0;
    double prev_hdl = -1.0;
    for (double left : horizons) {
        const auto s_prog = v28_agenda_detail::inspect_budget(
            /*num_ops=*/80000, left, /*memory_limit_mb=*/4096, /*mono_achieved=*/3,
            /*use_v24_agenda=*/true, /*use_v26_budget=*/true, /*use_v27_agenda=*/true,
            /*use_v28_agenda=*/true);
        const auto s_stall = v28_agenda_detail::inspect_budget(
            /*num_ops=*/80000, left, /*memory_limit_mb=*/4096, /*mono_achieved=*/0,
            true, true, true, true);

        check(s_prog.dyn_cap >= prev_dyn - 1e-9, "v28 mono_dyn_cap must be non-decreasing");
        check(s_prog.hard_dl_span >= prev_hdl - 1e-9, "v28 hard_dl_span must be non-decreasing");
        prev_dyn = s_prog.dyn_cap;
        prev_hdl = s_prog.hard_dl_span;

        // Progress gating: when mono_achieved == 0, total_cap and stall_cap remain tight (<= 3.2s / 3.0s).
        check(near_eq(s_stall.stall_cap, 3.0),
              "stalled tasks (mono_achieved==0) must keep tight 3.0s stall_cap");
        check(s_stall.total_cap <= 3.2 + 1e-9 &&
                  std::min(s_stall.total_cap, s_stall.stall_cap) <= 3.0 + 1e-9,
              "stalled tasks must abort quickly (<= 3.0s effective budget)");

        // Memory guard invariants: <= 256 MiB agenda cap and <= 78% RSS cap.
        check(s_prog.max_agenda_bytes <= (256ULL << 20),
              "max_agenda_bytes must stay <= 256 MiB");
        check(s_prog.rss_limit_bytes == ((4096ULL << 20) / 100ULL) * 78ULL,
              "v28 RSS guard must be 78% of memory limit");
    }

    // 3b. No cliff across 119s -> 120s -> 121s.
    {
        const auto b119 =
            v28_agenda_detail::inspect_budget(80000, 119.0, 4096, 2, true, true, true, true);
        const auto b120 =
            v28_agenda_detail::inspect_budget(80000, 120.0, 4096, 2, true, true, true, true);
        const auto b121 =
            v28_agenda_detail::inspect_budget(80000, 121.0, 4096, 2, true, true, true, true);
        check(std::fabs(b121.dyn_cap - b119.dyn_cap) < 1.0,
              "dyn_cap must be smooth across 120s (no 120s cliff)");
        check(std::fabs(b121.hard_dl_span - b119.hard_dl_span) < 1.0,
              "hard_dl_span must be smooth across 120s (no 120s cliff)");
        check(b120.dyn_cap >= 36.0 - 1e-9 && b120.hard_dl_span >= 42.0 - 1e-9,
              "120s budget must preserve active progress allowance");
    }

    // 3c. Exact 60s and 1800s active-progress targets.
    {
        const auto b60 =
            v28_agenda_detail::inspect_budget(80000, 60.0, 4096, 4, true, true, true, true);
        check(near_eq(b60.dyn_cap, 36.0), "60s v28 dyn_cap must be 36.0s");
        check(near_eq(b60.total_cap, 36.0), "60s v28 active total_cap must be 36.0s");
        check(near_eq(b60.hard_dl_span, 42.0), "60s v28 hard_dl_span must be 42.0s");

        const auto b1800 =
            v28_agenda_detail::inspect_budget(80000, 1800.0, 4096, 4, true, true, true, true);
        check(near_eq(b1800.dyn_cap, 220.0), "1800s v28 dyn_cap must be 220.0s");
        check(near_eq(b1800.total_cap, 220.0), "1800s v28 active total_cap must be 220.0s");
        check(near_eq(b1800.hard_dl_span, 260.0), "1800s v28 hard_dl_span must be 260.0s");
    }

    // 3d. Exact v0.27 toggle-off parity when use_v28_agenda == false.
    for (double left : {60.0, 120.0, 1800.0}) {
        const auto off =
            v28_agenda_detail::inspect_budget(80000, left, 4096, 4, true, true, true, false);
        const auto v27 = v27_agenda_detail::inspect_budget(80000, left, 4096, 4, true, true, true,
                                                           true);
        check(near_eq(off.dyn_cap, v27.dyn_cap),
              "use_v28_agenda=false must match v27 dyn_cap");
        check(near_eq(off.total_cap, v27.total_cap),
              "use_v28_agenda=false must match v27 total_cap");
        check(near_eq(off.hard_dl_span, v27.hard_dl_span),
              "use_v28_agenda=false must match v27 hard_dl_span");
        check(off.max_agenda_bytes == v27.max_agenda_bytes,
              "use_v28_agenda=false must match v27 max_agenda_bytes");
    }

    std::cout << "PASS: test_smooth_progress_gated_budget_scaling\n";
}

// -----------------------------------------------------------------------------
// Test 4: Synthetic zero-slack EDF 3-goal wave bundling (fails 1-by-1, solves jointly)
// -----------------------------------------------------------------------------
void test_edf_zero_slack_wave_bundling() {
    // Pure domain-independent PDDL domain with:
    // - Irreversible global monotonic clock (clk-at c0 -> c1 -> ... -> c14)
    // - Carrier with 3 LIFO slots (s1 front, s2 mid, s3 back; closer s1 s2, s1 s3, s2 s3)
    // - Two zero-slack 3-item waves:
    //     Wave 1 (deadline c4): items i1, i2, i3 all at loc1 -> destinations loc2, loc3, loc4.
    //       Carrier starts at loc0 -> 1 tick to loc1, 0 ticks to load s3->s2->s1, 3 ticks to
    //       deliver at loc2, loc3, loc4 = exact c4! Solving 1-by-1 requires >= 6 ticks (> c4)!
    //     Wave 2 (deadline c8): items i4, i5, i6 all at loc5 -> destinations loc6, loc7, loc8.
    //       1 tick to loc5, load s3->s2->s1, 3 ticks to deliver at loc6, loc7, loc8 = exact c8!
    // - Plus 6 post-wave items at loc8 delivered by c14 (>= 12 total goals so try_agenda fires).
    const std::string dom_str = R"(
        (define (domain synth-edf-wave)
          (:requirements :strips :typing :adl)
          (:types slot clk loc item mover)
          (:predicates
            (mover-at ?m - mover ?l - loc)
            (item-at ?i - item ?l - loc)
            (carried ?i - item ?m - mover ?s - slot)
            (slot-free ?s - slot ?m - mover)
            (closer ?s1 ?s2 - slot)
            (road ?a ?b - loc)
            (clk-at ?c - clk)
            (clk-next ?c1 ?c2 - clk)
            (clk-le ?c1 ?c2 - clk)
            (handed ?i - item ?l - loc ?c - clk))
          (:action pack
            :parameters (?i - item ?m - mover ?s - slot ?l - loc)
            :precondition (and (mover-at ?m ?l) (item-at ?i ?l) (slot-free ?s ?m)
                               (forall (?s2 - slot) (imply (closer ?s2 ?s) (slot-free ?s2 ?m))))
            :effect (and (not (item-at ?i ?l)) (not (slot-free ?s ?m)) (carried ?i ?m ?s)))
          (:action unpack
            :parameters (?i - item ?m - mover ?s - slot ?l - loc)
            :precondition (and (mover-at ?m ?l) (carried ?i ?m ?s)
                               (forall (?s2 - slot) (imply (closer ?s2 ?s) (slot-free ?s2 ?m))))
            :effect (and (not (carried ?i ?m ?s)) (slot-free ?s ?m) (item-at ?i ?l)))
          (:action move
            :parameters (?m - mover ?a ?b - loc ?c1 ?c2 - clk)
            :precondition (and (mover-at ?m ?a) (road ?a ?b) (clk-at ?c1) (clk-next ?c1 ?c2))
            :effect (and (not (mover-at ?m ?a)) (mover-at ?m ?b)
                         (not (clk-at ?c1)) (clk-at ?c2)))
          (:action handoff
            :parameters (?i - item ?l - loc ?c1 ?c2 - clk)
            :precondition (and (item-at ?i ?l) (clk-at ?c1) (clk-le ?c1 ?c2))
            :effect (and (not (item-at ?i ?l)) (handed ?i ?l ?c2))))
    )";

    auto build_wave_prob = [](int wave1_dl) -> std::string {
        std::ostringstream ss;
        ss << "(define (problem synth-edf-wave-p1) (:domain synth-edf-wave)\n"
           << "  (:objects m1 - mover s1 s2 s3 - slot\n"
           << "            ";
        for (int l = 0; l <= 9; ++l) ss << "loc" << l << " ";
        ss << "- loc\n            ";
        for (int i = 1; i <= 12; ++i) ss << "i" << i << " ";
        ss << "- item\n            ";
        for (int c = 0; c <= 14; ++c) ss << "c" << c << " ";
        ss << "- clk)\n  (:init\n"
           << "    (mover-at m1 loc0)\n"
           << "    (slot-free s1 m1) (slot-free s2 m1) (slot-free s3 m1)\n"
           << "    (closer s1 s2) (closer s1 s3) (closer s2 s3)\n"
           << "    (clk-at c0)\n";
        for (int c = 0; c < 14; ++c) {
            ss << "    (clk-next c" << c << " c" << (c + 1) << ")\n";
        }
        for (int a = 0; a <= 14; ++a) {
            for (int b = a; b <= 14; ++b) {
                ss << "    (clk-le c" << a << " c" << b << ")\n";
            }
        }
        // Complete directed graph over loc0..loc9 (excluding self-loops).
        for (int a = 0; a <= 9; ++a) {
            for (int b = 0; b <= 9; ++b) {
                if (a != b) ss << "    (road loc" << a << " loc" << b << ")\n";
            }
        }
        // Wave 1: i1, i2, i3 at loc1 -> loc2, loc3, loc4 by wave1_dl (c4 solvable, c3 impossible).
        ss << "    (item-at i1 loc1) (item-at i2 loc1) (item-at i3 loc1)\n";
        // Wave 2: i4, i5, i6 at loc5 -> loc6, loc7, loc8 by c8.
        ss << "    (item-at i4 loc5) (item-at i5 loc5) (item-at i6 loc5)\n";
        // Post-wave items i7..i12 already at loc9 -> handed at loc9 by c14 (1-tick after wave 2).
        for (int i = 7; i <= 12; ++i) {
            ss << "    (item-at i" << i << " loc9)\n";
        }
        ss << "  )\n  (:goal (and\n"
           << "    (handed i1 loc2 c" << wave1_dl << ")\n"
           << "    (handed i2 loc3 c" << wave1_dl << ")\n"
           << "    (handed i3 loc4 c" << wave1_dl << ")\n"
           << "    (handed i4 loc6 c8)\n"
           << "    (handed i5 loc7 c8)\n"
           << "    (handed i6 loc8 c8)\n";
        for (int i = 7; i <= 12; ++i) {
            ss << "    (handed i" << i << " loc9 c14)\n";
        }
        ss << "  )))\n";
        return ss.str();
    };

    // 4a. Zero-slack solvable task (wave1_dl = 4):
    //     - use_v28_agenda = false MUST FAIL (1-by-1 violates deadline c4).
    //     - use_v28_agenda = true  MUST SOLVE jointly and pass concrete verify_grounded_plan!
    {
        ResourceGuard guard(15.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, build_wave_prob(/*wave1_dl=*/4), guard);

        SearchResult res_off;
        const bool ok_off = try_agenda(task, guard, res_off, /*use_v23_goal_order=*/true,
                                       /*use_v24_agenda=*/true, /*use_v26_budget=*/true,
                                       /*use_v27_agenda=*/true, /*use_v28_agenda=*/false);
        check(!ok_off && res_off.status != SearchStatus::Solved,
              "1-by-1 agenda (use_v28_agenda=false) must fail zero-slack 3-goal EDF wave");

        SearchResult res_on;
        const bool ok_on = try_agenda(task, guard, res_on, true, true, true, true,
                                      /*use_v28_agenda=*/true);
        check(ok_on && res_on.status == SearchStatus::Solved,
              "v28 EDF wave bundling (use_v28_agenda=true) must solve zero-slack 3-goal waves");
        check(verify_grounded_plan(task, res_on),
              "EDF wave bundling plan must pass concrete verify_grounded_plan");
    }

    // 4b. Unsolvable tighter-deadline variant (wave1_dl = 3): impossible even jointly.
    //     Must fail cleanly without emitting Unsolvable or corrupting initial_state.
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, build_wave_prob(/*wave1_dl=*/3), guard);
        const State orig_init = task.initial_state;

        SearchResult res;
        const bool ok = try_agenda(task, guard, res, true, true, true, true,
                                   /*use_v28_agenda=*/true);
        check(!ok && res.status != SearchStatus::Solved && res.plan.empty(),
              "impossible EDF wave deadline must not report Solved");
        check(res.status != SearchStatus::Unsolvable,
              "try_agenda must never emit Unsolvable");
        check(task.initial_state == orig_init,
              "impossible EDF wave failure must preserve initial_state");
    }

    std::cout << "PASS: test_edf_zero_slack_wave_bundling\n";
}

} // namespace

int main() {
    test_stamped_vs_dense_eval_ff_equivalence();
    test_lazy_nonpref_expansion_completeness();
    test_smooth_progress_gated_budget_scaling();
    test_edf_zero_slack_wave_bundling();
    std::cout << "ALL v28 AGENDA TESTS PASSED\n";
    return 0;
}
