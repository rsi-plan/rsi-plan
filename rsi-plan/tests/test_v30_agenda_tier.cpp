#include "fixture_memory.hpp"
#include "resource_guard.hpp"
#include "search.hpp"

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace autoplan::v30_agenda_detail {

struct V30PassSnapshot {
    int max_exp_d0 = 0;
    int max_exp_d1 = 0;
    int max_exp_d2 = 0;
    int max_subgoals = 0;
    int c_passes_d0 = 0;
    int c_passes_deep = 0;
    double max_goal_sec = 0.0;
    double eval_cap = 0.0;
    bool preserve_nearest = true;
};

V30PassSnapshot inspect_pass_budget(int pass_num) noexcept;

struct V30BudgetSnapshot {
    bool progress_unlocked = false;
    bool stall_triggered = false;
    double stall_cap = 0.0;
    double dyn_cap = 0.0;
    double total_cap = 0.0;
    double hard_dl_span = 0.0;
    std::size_t consumptive_op_cap = 0;
};

V30BudgetSnapshot inspect_budget(std::size_t num_ops, double initial_left,
                                 int mono_achieved, int init_sat_goals,
                                 int best_sat_goals, int total_goals,
                                 double now_sec, double last_sat_improve_sec,
                                 double since_progress_sec, int failed_goals_since_progress,
                                 bool use_v30_agenda) noexcept;

bool inspect_tier_a_direct_escalate(bool allow_early_defer_pass,
                                    bool any_goal_early_deferred_this_pass,
                                    int pass_start_mono_achieved,
                                    int mono_achieved,
                                    double fallback_time_used) noexcept;

} // namespace autoplan::v30_agenda_detail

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
// Test 1: Two-tier deterministic pass schedule, sustained monotonic progress
//         unlock, dual-condition stall guard, and raised consumptive op cap.
// -----------------------------------------------------------------------------
void test_v30_two_tier_budgets_and_caps() {
    const auto tier_a = v30_agenda_detail::inspect_pass_budget(0);
    const auto tier_b = v30_agenda_detail::inspect_pass_budget(1);
    const auto tier_b2 = v30_agenda_detail::inspect_pass_budget(2);

    check(tier_a.max_exp_d0 == 4000 && tier_a.max_exp_d1 == 250 && tier_a.max_exp_d2 == 120 &&
              tier_a.max_subgoals == 32 && tier_a.c_passes_d0 == 2 && tier_a.c_passes_deep == 1 &&
              near_eq(tier_a.max_goal_sec, 3.0) && near_eq(tier_a.eval_cap, 3.0) &&
              tier_a.preserve_nearest,
          "Tier A deterministic budget mismatch");

    check(tier_b.max_exp_d0 == 4000 && tier_b.max_exp_d1 == 800 && tier_b.max_exp_d2 == 400 &&
              tier_b.max_subgoals == 32 && tier_b.c_passes_d0 == 5 && tier_b.c_passes_deep == 5 &&
              near_eq(tier_b.max_goal_sec, 4.0) && near_eq(tier_b.eval_cap, 4.0) &&
              !tier_b.preserve_nearest,
          "Tier B escalated budget mismatch");

    check(tier_b2.max_exp_d1 == tier_b.max_exp_d1 && tier_b2.max_exp_d2 == tier_b.max_exp_d2 &&
              tier_b2.c_passes_deep == tier_b.c_passes_deep &&
              tier_b2.preserve_nearest == tier_b.preserve_nearest,
          "Pass >= 1 must remain at Tier B");

    // Sustained monotonic checkpoint progress unlock (< 25% top-level goals, >= 16 checkpoints,
    // recent progress within stall_cap): unlocks 54.0s at 60s under v0.30, stays 36.0s under v0.29.
    const auto b_sust_on = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/16, /*init_sat=*/0, /*best_sat=*/1, /*total_goals=*/16,
        /*now=*/37.5, /*last_improve=*/35.0, /*since_progress=*/2.5, /*failed_goals=*/1, true);
    check(b_sust_on.progress_unlocked && near_eq(b_sust_on.dyn_cap, 54.0) &&
              near_eq(b_sust_on.total_cap, 54.0) && near_eq(b_sust_on.hard_dl_span, 54.0),
          "v30 sustained checkpoint progress (>=16, active) must unlock 54.0s ceiling at 60s");

    const auto b_sust_off = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/16, /*init_sat=*/0, /*best_sat=*/1, /*total_goals=*/16,
        /*now=*/37.5, /*last_improve=*/35.0, /*since_progress=*/2.5, /*failed_goals=*/1, false);
    check(!b_sust_off.progress_unlocked && near_eq(b_sust_off.dyn_cap, 36.0) &&
              near_eq(b_sust_off.hard_dl_span, 42.0),
          "use_v30_agenda=false must preserve v0.29 36s/42s ceiling when < 25% goals solved");

    // Below 16 checkpoints without 25% top-level goals must NOT unlock 54s.
    const auto b_below_16 = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/15, 0, 1, 16, 37.5, 35.0, 2.5, 1, true);
    check(!b_below_16.progress_unlocked && near_eq(b_below_16.dyn_cap, 36.0),
          "mono_achieved=15 (<16) with <25% goals must not unlock 54s ceiling");

    // Stale checkpoint progress (> 8.0s since last improve) must NOT stay unlocked.
    const auto b_stale = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/24, 0, 1, 16, 44.0, 35.5, 8.5, 4, true);
    check(!b_stale.progress_unlocked && b_stale.stall_triggered &&
              near_eq(b_stale.dyn_cap, 36.0),
          "stale checkpoint progress (>8s since improve) must lock back to 36s and stall");

    // 1800s ceiling preserved.
    const auto b_1800 = v30_agenda_detail::inspect_budget(
        140000, 1800.0, 20, 0, 1, 16, 37.5, 35.0, 2.5, 1, true);
    check(near_eq(b_1800.dyn_cap, 220.0) && near_eq(b_1800.hard_dl_span, 260.0),
          "1800s ceilings must remain 220s / 260s");

    // Dual-condition stall guard: requires BOTH since_progress >= 8.0s AND failed_goals >= 4
    // for an actively progressing agenda (mono_achieved > 0).
    const auto b_slow2_on = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/10, 0, 2, 16, 20.0, 11.0, 9.0, /*failed_goals=*/2, true);
    check(!b_slow2_on.stall_triggered,
          "v30 dual-condition guard must NOT stall after only 2 slow failed goals");

    const auto b_slow3_on = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/10, 0, 2, 16, 20.0, 11.0, 9.0, /*failed_goals=*/3, true);
    check(!b_slow3_on.stall_triggered,
          "v30 dual-condition guard must NOT stall after only 3 slow failed goals");

    const auto b_slow4_on = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/10, 0, 2, 16, 20.0, 11.0, 9.0, /*failed_goals=*/4, true);
    check(b_slow4_on.stall_triggered,
          "v30 dual-condition guard MUST stall when since_progress >= 8s AND failed_goals >= 4");

    const auto b_fast4_on = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/10, 0, 2, 16, 15.0, 11.0, 4.0, /*failed_goals=*/4, true);
    check(!b_fast4_on.stall_triggered,
          "v30 dual-condition guard must NOT stall when failed_goals >= 4 but since_progress < 8s");

    const auto b_slow2_off = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/10, 0, 2, 16, 20.0, 11.0, 9.0, /*failed_goals=*/2, false);
    check(b_slow2_off.stall_triggered,
          "use_v30_agenda=false must preserve v0.29 single-condition 8s stall");

    // Zero-progress tasks must still stall immediately at 3.0s even with < 4 failed goals.
    const auto b_zero_prog = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/0, 0, 0, 16, 3.5, -1.0, 3.1, /*failed_goals=*/1, true);
    check(b_zero_prog.stall_triggered && near_eq(b_zero_prog.stall_cap, 3.0) &&
              b_zero_prog.total_cap <= 3.2 + 1e-9,
          "zero-progress task must still abort tightly within 3.0-3.2s");

    // Pyramid-DAG monotonic checkpoint progress unlock when best_sat_goals == 0:
    //   - Active intermediate checkpoints (mono_achieved >= 16, mono_since_progress <= stall_cap)
    //     MUST unlock 54.0s even when best_sat_goals == 0 and last_sat_improve_sec < 0 (or stale).
    //   - Stalled pyramid-DAG (mono_since_progress > stall_cap) MUST lock back to 36.0s.
    const auto b_pyr_no_sat = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/100, /*init_sat=*/0, /*best_sat=*/0, /*total_goals=*/78,
        /*now=*/36.5, /*last_improve=*/-1.0, /*since_progress=*/2.0, /*failed_goals=*/1, true);
    check(b_pyr_no_sat.progress_unlocked && near_eq(b_pyr_no_sat.dyn_cap, 54.0) &&
              near_eq(b_pyr_no_sat.total_cap, 54.0) && near_eq(b_pyr_no_sat.hard_dl_span, 54.0),
          "best_sat==0 with mono_achieved>=16 and since_progress<=stall_cap must unlock 54.0s");

    const auto b_pyr_stale_top = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/100, /*init_sat=*/0, /*best_sat=*/0, /*total_goals=*/78,
        /*now=*/36.5, /*last_improve=*/10.0, /*since_progress=*/3.5, /*failed_goals=*/1, true);
    check(b_pyr_stale_top.progress_unlocked && near_eq(b_pyr_stale_top.dyn_cap, 54.0) &&
              near_eq(b_pyr_stale_top.total_cap, 54.0) &&
              near_eq(b_pyr_stale_top.hard_dl_span, 54.0),
          "best_sat==0 with stale last_sat_improve_sec but active since_progress<=8s must unlock");

    const auto b_pyr_stalled = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/100, /*init_sat=*/0, /*best_sat=*/0, /*total_goals=*/78,
        /*now=*/36.5, /*last_improve=*/-1.0, /*since_progress=*/8.5, /*failed_goals=*/4, true);
    check(!b_pyr_stalled.progress_unlocked && b_pyr_stalled.stall_triggered &&
              near_eq(b_pyr_stalled.dyn_cap, 36.0) && near_eq(b_pyr_stalled.hard_dl_span, 42.0),
          "best_sat==0 with since_progress>stall_cap must lock back to 36s and stall");

    const auto b_pyr_stalled_with_ts = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/100, /*init_sat=*/0, /*best_sat=*/0, /*total_goals=*/78,
        /*now=*/36.5, /*last_improve=*/27.0, /*since_progress=*/8.5, /*failed_goals=*/4, true);
    check(!b_pyr_stalled_with_ts.progress_unlocked &&
              near_eq(b_pyr_stalled_with_ts.dyn_cap, 36.0),
          "best_sat==0 with both since_progress>8s and now-last_improve>8s must lock to 36s");

    const auto b_pyr_below16 = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/15, /*init_sat=*/0, /*best_sat=*/0, /*total_goals=*/78,
        /*now=*/36.5, /*last_improve=*/-1.0, /*since_progress=*/1.0, /*failed_goals=*/0, true);
    check(!b_pyr_below16.progress_unlocked && near_eq(b_pyr_below16.dyn_cap, 36.0),
          "best_sat==0 with mono_achieved<16 must NOT unlock 54s ceiling");

    const auto b_pyr_off = v30_agenda_detail::inspect_budget(
        140000, 60.0, /*mono_achieved=*/100, /*init_sat=*/0, /*best_sat=*/0, /*total_goals=*/78,
        /*now=*/36.5, /*last_improve=*/-1.0, /*since_progress=*/2.0, /*failed_goals=*/1, false);
    check(!b_pyr_off.progress_unlocked && near_eq(b_pyr_off.dyn_cap, 36.0) &&
              near_eq(b_pyr_off.hard_dl_span, 42.0),
          "use_v30_agenda=false must NOT unlock 54s when best_sat==0");

    // Tier A -> Tier B direct escalation latency guard:
    //   - Zero intermediate progress in an entire sweep -> escalate directly to Tier B.
    //   - >= 12.0s spent in Tier A with zero top-level goals -> escalate directly to Tier B.
    //   - Fast sweep (< 12.0s) with active intermediate progress and early-deferred goals ->
    //     stay in Tier A for non-early-defer sweep to preserve fast trajectory.
    check(v30_agenda_detail::inspect_tier_a_direct_escalate(
              /*allow_early_defer=*/true, /*any_early_deferred=*/true,
              /*pass_start_mono=*/12, /*mono_achieved=*/12, /*fallback_time_used=*/2.5),
          "zero intermediate progress in Tier A pass must escalate directly to Tier B");
    check(v30_agenda_detail::inspect_tier_a_direct_escalate(
              /*allow_early_defer=*/true, /*any_early_deferred=*/true,
              /*pass_start_mono=*/12, /*mono_achieved=*/48, /*fallback_time_used=*/12.0),
          "Tier A pass >= 12.0s with zero top-level goals must escalate directly to Tier B");
    check(!v30_agenda_detail::inspect_tier_a_direct_escalate(
              /*allow_early_defer=*/true, /*any_early_deferred=*/true,
              /*pass_start_mono=*/12, /*mono_achieved=*/48, /*fallback_time_used=*/5.0),
          "fast Tier A pass (<12s) with intermediate progress must run non-early-defer Tier A pass");
    check(v30_agenda_detail::inspect_tier_a_direct_escalate(
              /*allow_early_defer=*/false, /*any_early_deferred=*/false,
              /*pass_start_mono=*/12, /*mono_achieved=*/48, /*fallback_time_used=*/5.0),
          "second Tier A pass (allow_early_defer=false) with zero goals must escalate to Tier B");
    check(v30_agenda_detail::inspect_tier_a_direct_escalate(
              /*allow_early_defer=*/true, /*any_early_deferred=*/false,
              /*pass_start_mono=*/12, /*mono_achieved=*/48, /*fallback_time_used=*/5.0),
          "Tier A pass with no early-deferred goals and zero top goals must escalate to Tier B");

    // Consumptive clear-graph operator cap: 3M under v0.30, 1M under v0.29.
    check(b_sust_on.consumptive_op_cap == 3000000ULL,
          "v30 consumptive clear-graph op cap must be 3,000,000");
    check(b_sust_off.consumptive_op_cap == 1000000ULL,
          "v29 consumptive clear-graph op cap must remain 1,000,000");

    std::cout << "PASS: test_v30_two_tier_budgets_and_caps\n";
}

// -----------------------------------------------------------------------------
// Helper: Build a synthetic deep-subgoal monotonic DAG task with 12 monotonic
// goals (domain-independent obfuscated fact/op names).
//   - Goals 0..10 are easy 2-step monotonic goals (drained in Tier A).
//   - Goal 11 sits behind `num_layers` chained monotonic subgoals m[0..L-1].
//     Each m[k] has:
//       (a) a deceptive neg_pre-blocked decoy branch entering a `trap_len`-state
//           chain of distinct width-1-novel volatile facts whose states all have
//           relaxed h_ff(m[k]) = 1 (so both q_nov and q_reg expand all trap_len
//           states before backing out);
//       (b) a clean 4-step detour with h_ff(m[k]) = 4 that achieves m[k].
//   When trap_len = 340 and num_layers = 14:
//     - Each subgoal m[k] requires ~346 expansions (> Tier A d1=250, < Tier B d1=800).
//     - Solving all 14 layers in one depth-0 GBFS requires ~4800 > d0=4000 expansions.
//   Therefore:
//     - v0.29 (stuck at d1=250) FAILS;
//     - v0.30 escalates Tier A -> Tier B (d1=800, c_passes=5, use_nearest=false)
//       and SOLVES cleanly with exact 60s == 1800s trajectory parity!
// -----------------------------------------------------------------------------
Task build_deep_subgoal_escalation_task(int num_layers, int trap_len) {
    Task t;
    constexpr int kEasyGoals = 11;
    // Fact layout:
    //   0: token_free (volatile shared token, initially true)
    //   1: seed_init (static initial true)
    //   2: trap_active (volatile flag set inside any decoy trap)
    //   3..3+trap_len-1: tf[0..trap_len-1] (distinct width-1-novel decoy states)
    //   next kEasyGoals: easy_buf[0..10]
    //   next kEasyGoals: easy_goal[0..10] (monotonic goals 0..10)
    //   for each layer k in 0..num_layers-1:
    //     in_trap[k], blocker[k], detour[k][0..2], mono_m[k] (6 facts per layer)
    //   final: hard_step0, hard_step1, hard_goal (goal 11)
    int next_f = 0;
    const int f_tok = next_f++;
    const int f_seed = next_f++;
    const int f_trap_active = next_f++;
    const int f_tf_base = next_f;
    next_f += trap_len;
    const int f_easy_buf_base = next_f;
    next_f += kEasyGoals;
    const int f_easy_goal_base = next_f;
    next_f += kEasyGoals;
    const int f_layer_base = next_f;
    next_f += num_layers * 6;
    const int f_hard_s0 = next_f++;
    const int f_hard_s1 = next_f++;
    const int f_hard_goal = next_f++;

    t.num_facts = t.num_base_facts = next_f;
    t.initial_state = State(t.num_facts);
    t.initial_state.set(f_tok);
    t.initial_state.set(f_seed);
    t.fact_names.reserve(static_cast<std::size_t>(t.num_facts));
    for (int i = 0; i < t.num_facts; ++i) {
        t.fact_names.push_back("(p" + std::to_string(i) + ")");
    }

    // List goals: hard_goal FIRST (worst order!), then easy_goals[0..10].
    // All goals have 1-precondition `commit` ops -> difficulty == 1 so `nearest == true`.
    t.goal_pos.push_back(f_hard_goal);
    for (int i = 0; i < kEasyGoals; ++i) {
        t.goal_pos.push_back(f_easy_goal_base + i);
    }

    // Shared volatile decoy chain transitions while inside any trap (each step adds a fresh
    // fact tf[i+1] so width-1 novelty q_nov must also explore the decoy plateau).
    for (int i = 0; i + 1 < trap_len; ++i) {
        add_op(t, "adv_tf_" + std::to_string(i), {f_trap_active, f_tf_base + i}, {},
               {f_tf_base + i + 1}, {f_tf_base + i});
    }

    // 11 easy monotonic goals (compute -> commit -> release token).
    for (int i = 0; i < kEasyGoals; ++i) {
        const int buf = f_easy_buf_base + i;
        const int g = f_easy_goal_base + i;
        add_op(t, "prep_e_" + std::to_string(i), {f_tok, f_seed}, {buf}, {buf}, {f_tok});
        add_op(t, "commit_e_" + std::to_string(i), {buf}, {}, {g}, {});
        add_op(t, "rel_e_" + std::to_string(i), {buf}, {}, {f_tok}, {buf}, 0.0);
    }

    // Chained deep monotonic subgoals m[0] -> m[1] -> ... -> m[num_layers-1].
    for (int k = 0; k < num_layers; ++k) {
        const int base = f_layer_base + k * 6;
        const int f_in_trap = base + 0;
        const int f_blocker = base + 1;
        const int f_d0 = base + 2;
        const int f_d1 = base + 3;
        const int f_d2 = base + 4;
        const int f_m = base + 5;
        const int prev_req = (k == 0) ? f_seed : (f_layer_base + (k - 1) * 6 + 5);

        // Deceptive 2-step delete-relaxed path (h_ff = 2 from outside, h_ff = 1 inside trap),
        // permanently blocked in concrete execution by `f_blocker` in neg_pre, with a
        // reversible exit from the trap entry state tf[0] so greedy advance never dead-ends.
        add_op(t, "enter_decoy_" + std::to_string(k), {f_tok, prev_req}, {f_trap_active},
               {f_in_trap, f_blocker, f_trap_active, f_tf_base}, {f_tok});
        add_op(t, "exit_decoy_" + std::to_string(k),
               {f_in_trap, f_blocker, f_tf_base}, {}, {f_tok},
               {f_in_trap, f_blocker, f_trap_active, f_tf_base});
        add_op(t, "mirage_m_" + std::to_string(k), {f_in_trap}, {f_blocker}, {f_m}, {});

        // True 4-step clean detour achieving monotonic m[k] (h_ff = 4 > decoy's h_ff = 2),
        // restoring f_tok at completion so layer k+1 can run cleanly.
        add_op(t, "detour0_" + std::to_string(k), {f_tok, prev_req}, {f_trap_active}, {f_d0},
               {f_tok});
        add_op(t, "detour1_" + std::to_string(k), {f_d0}, {}, {f_d1}, {f_d0});
        add_op(t, "detour2_" + std::to_string(k), {f_d1}, {}, {f_d2}, {f_d1});
        add_op(t, "finish_m_" + std::to_string(k), {f_d2}, {}, {f_m, f_tok}, {f_d2});
    }

    // Final goal 11 depends on top monotonic subgoal m[num_layers - 1] via 3 steps.
    const int last_m = f_layer_base + (num_layers - 1) * 6 + 5;
    add_op(t, "hard_s0", {f_tok, last_m}, {}, {f_hard_s0}, {f_tok});
    add_op(t, "hard_s1", {f_hard_s0}, {}, {f_hard_s1, f_tok}, {f_hard_s0});
    add_op(t, "commit_hard", {f_hard_s1}, {}, {f_hard_goal}, {});

    return t;
}

// -----------------------------------------------------------------------------
// Test 2: Tier A -> Tier B escalation solves deep-subgoal monotonic DAG where
//         v0.29 (d1=250) fails; exact 60s == 1800s deterministic trajectory!
// -----------------------------------------------------------------------------
void test_tier_a_to_tier_b_deep_subgoal_escalation() {
    // 14 layers x 340 distinct width-1-novel trap states:
    //   - Tier A (d1=250) cannot escape any layer's 340-state decoy trap, and d0=4000
    //     cannot brute-force 14 * 340 = 4760 states in a single depth-0 search.
    //   - Tier B (d1=800, c_passes=5, use_nearest=false) escapes each layer in ~346
    //     expansions and solves all 12 goals bottom-up!
    Task task = build_deep_subgoal_escalation_task(/*num_layers=*/14, /*trap_len=*/340);

    // Toggle-off (--no-v30-agenda-tier): preserves exact v0.29 behavior (fails on deep d1 > 250).
    {
        ResourceGuard g_off(10.0, fixture_memory_mb(512));
        SearchResult res_off;
        const bool ok_off =
            try_agenda(task, g_off, res_off, true, true, true, true, true, true,
                       /*use_v30_agenda=*/false);
        check(!ok_off && res_off.status != SearchStatus::Solved,
              "use_v30_agenda=false (v0.29 d1=250 clamp) must fail deep 380-state subgoal DAG");
        check(res_off.status != SearchStatus::Unsolvable,
              "try_agenda must never emit SearchStatus::Unsolvable");
    }

    // Tier A -> Tier B enabled at 60s.
    ResourceGuard g60(60.0, fixture_memory_mb(512));
    SearchResult r60;
    const bool ok60 =
        try_agenda(task, g60, r60, true, true, true, true, true, true,
                   /*use_v30_agenda=*/true);
    check(ok60 && r60.status == SearchStatus::Solved,
          "v30 Tier A -> Tier B escalation must solve deep 380-state subgoal DAG at 60s");
    check(verify_grounded_plan(task, r60),
          "v30 Tier B plan at 60s must pass concrete verify_grounded_plan");

    // Tier A -> Tier B enabled at 1800s: must match 60s plan bit-for-bit!
    ResourceGuard g1800(1800.0, fixture_memory_mb(512));
    SearchResult r1800;
    const bool ok1800 =
        try_agenda(task, g1800, r1800, true, true, true, true, true, true,
                   /*use_v30_agenda=*/true);
    check(ok1800 && r1800.status == SearchStatus::Solved,
          "v30 Tier A -> Tier B escalation must solve deep 380-state subgoal DAG at 1800s");
    check(verify_grounded_plan(task, r1800),
          "v30 Tier B plan at 1800s must pass concrete verify_grounded_plan");
    check(r60.plan == r1800.plan && near_eq(r60.plan_cost, r1800.plan_cost),
          "60s and 1800s runs must produce the EXACT SAME deterministic Tier A -> Tier B plan");

    std::cout << "PASS: test_tier_a_to_tier_b_deep_subgoal_escalation\n";
}

// -----------------------------------------------------------------------------
// Test 3: Sustained monotonic checkpoint progress (20 intermediate monotonic
//         checkpoints required before ANY top-level goal unlocks) + Tier B
//         multi-sweep continuation (>32 monotonic subgoals across sweeps).
// -----------------------------------------------------------------------------
void test_sustained_checkpoint_progress_and_deep_chain() {
    // 12 top-level monotonic goals G_0..G_11, ALL gated on a 22-stage volatile-cache +
    // monotonic-checkpoint chain (cp_0 -> cp_1 -> ... -> cp_21 -> unlock -> G_0..G_11).
    // Requires achieving >= 22 intermediate monotonic checkpoints while best_sat_goals == 0!
    Task t;
    constexpr int kCheckpoints = 22;
    constexpr int kGoals = 12;
    int next_f = 0;
    const int f_slot = next_f++;
    const int f_seed = next_f++;
    const int f_vol_base = next_f;
    next_f += kCheckpoints;
    const int f_cp_base = next_f;
    next_f += kCheckpoints;
    const int f_g_base = next_f;
    next_f += kGoals;

    t.num_facts = t.num_base_facts = next_f;
    t.initial_state = State(t.num_facts);
    t.initial_state.set(f_slot);
    t.initial_state.set(f_seed);
    for (int i = 0; i < t.num_facts; ++i) {
        t.fact_names.push_back("(q" + std::to_string(i) + ")");
    }
    for (int i = 0; i < kGoals; ++i) {
        t.goal_pos.push_back(f_g_base + i);
    }

    // Each checkpoint stage k: compute volatile vol[k] (consuming f_slot), save volatile ->
    // monotonic cp[k] (save/load checkpoint pattern), load cp[k] -> vol[k], release vol[k] -> f_slot.
    for (int k = 0; k < kCheckpoints; ++k) {
        const int v = f_vol_base + k;
        const int cp = f_cp_base + k;
        const int req = (k == 0) ? f_seed : (f_vol_base + k - 1);
        if (k == 0) {
            add_op(t, "comp_0", {f_slot, req}, {v}, {v}, {f_slot});
        } else {
            // Requires previous stage volatile fact AND consumes slot -> forces saving/loading!
            add_op(t, "comp_" + std::to_string(k), {req}, {v}, {v}, {req});
        }
        add_op(t, "save_" + std::to_string(k), {v}, {}, {cp}, {});
        add_op(t, "evict_" + std::to_string(k), {v}, {}, {f_slot}, {v}, 0.0);
        add_op(t, "reload_" + std::to_string(k), {f_slot, cp}, {v}, {v}, {f_slot});
    }

    // Top-level goals 0..11 all unlock once final checkpoint cp[kCheckpoints - 1] is achieved!
    const int last_cp = f_cp_base + kCheckpoints - 1;
    for (int i = 0; i < kGoals; ++i) {
        add_op(t, "deliver_" + std::to_string(i), {last_cp}, {}, {f_g_base + i}, {});
    }

    ResourceGuard guard(60.0, fixture_memory_mb(512));
    SearchResult res;
    const bool ok =
        try_agenda(t, guard, res, true, true, true, true, true, true,
                   /*use_v30_agenda=*/true);
    check(ok && res.status == SearchStatus::Solved,
          "v30 must solve 22-checkpoint monotonic DAG before top-level goals unlock");
    check(verify_grounded_plan(t, res),
          "22-checkpoint plan must pass concrete verify_grounded_plan");

    std::cout << "PASS: test_sustained_checkpoint_progress_and_deep_chain\n";
}

// -----------------------------------------------------------------------------
// Test 4: Easy/medium DAG preserves exact bit-for-bit Tier A parity between
//         use_v30_agenda=true and use_v30_agenda=false (v0.29).
// -----------------------------------------------------------------------------
void test_tier_a_exact_v29_parity_on_easy_dag() {
    // 4 layers x 16 trap states: easily solved inside Tier A (16 << 250),
    // so Tier B is NEVER entered and v0.30 matches v0.29 bit-for-bit!
    Task task = build_deep_subgoal_escalation_task(/*num_layers=*/4, /*trap_len=*/16);

    ResourceGuard g_v29(60.0, fixture_memory_mb(512));
    SearchResult r_v29;
    const bool ok_v29 =
        try_agenda(task, g_v29, r_v29, true, true, true, true, true, true,
                   /*use_v30_agenda=*/false);
    check(ok_v29 && r_v29.status == SearchStatus::Solved,
          "v0.29 must solve easy 16-state subgoal DAG");
    check(verify_grounded_plan(task, r_v29), "v0.29 easy DAG plan must verify");

    ResourceGuard g_v30(60.0, fixture_memory_mb(512));
    SearchResult r_v30;
    const bool ok_v30 =
        try_agenda(task, g_v30, r_v30, true, true, true, true, true, true,
                   /*use_v30_agenda=*/true);
    check(ok_v30 && r_v30.status == SearchStatus::Solved,
          "v0.30 Tier A must solve easy 16-state subgoal DAG");
    check(verify_grounded_plan(task, r_v30), "v0.30 easy DAG plan must verify");

    check(r_v30.plan == r_v29.plan && near_eq(r_v30.plan_cost, r_v29.plan_cost),
          "v0.30 Tier A must preserve exact bit-for-bit fast trajectory parity with v0.29");

    std::cout << "PASS: test_tier_a_exact_v29_parity_on_easy_dag\n";
}

// -----------------------------------------------------------------------------
// Test 5: Soundness & fast exit on stalled/unsolvable tasks (no infinite loop
//         in Tier B, no false Unsolvable, no initial_state corruption).
// -----------------------------------------------------------------------------
void test_stalled_and_unsolvable_fast_exit() {
    // 5a. Zero-progress unsolvable monotonic task (12 goals all behind neg_pre dead-ends).
    {
        Task t;
        constexpr int kGoals = 12;
        // 0: seed, 1: blocker (always true), 2..13: trap_mid[0..11], 14..25: goals[0..11]
        t.num_facts = t.num_base_facts = 2 + 2 * kGoals;
        t.initial_state = State(t.num_facts);
        t.initial_state.set(0);
        t.initial_state.set(1);
        for (int i = 0; i < t.num_facts; ++i) t.fact_names.push_back("(u" + std::to_string(i) + ")");
        for (int i = 0; i < kGoals; ++i) {
            t.goal_pos.push_back(2 + kGoals + i);
            add_op(t, "u_step_" + std::to_string(i), {0}, {}, {2 + i}, {});
            add_op(t, "u_dead_" + std::to_string(i), {2 + i}, {1}, {2 + kGoals + i}, {});
        }
        const State orig_init = t.initial_state;

        const auto t0 = std::chrono::steady_clock::now();
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        SearchResult res;
        const bool ok =
            try_agenda(t, guard, res, true, true, true, true, true, true,
                       /*use_v30_agenda=*/true);
        const double elapsed =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

        check(!ok && res.status != SearchStatus::Solved && res.plan.empty(),
              "unsolvable monotonic task must fail cleanly");
        check(res.status != SearchStatus::Unsolvable,
              "try_agenda must NEVER emit SearchStatus::Unsolvable");
        check(t.initial_state == orig_init,
              "failed try_agenda must preserve task.initial_state");
        check(elapsed < 2.0,
              "zero-progress unsolvable task must exit fast with zero Tier B runaway");
    }

    // 5b. Partial-progress then unsolvable monotonic task: 6 solvable goals + 6 unsolvable
    //     goals (exercises Tier A partial progress -> Tier A zero-progress -> Tier B single
    //     zero-progress sweep -> clean fast termination!).
    {
        Task t;
        constexpr int kSolv = 6;
        constexpr int kUnsolv = 6;
        // 0: seed, 1: tok, 2: perm_block, 3..8: easy_buf, 9..14: easy_g,
        // 15..20: bad_mid, 21..26: bad_g
        t.num_facts = t.num_base_facts = 3 + 2 * kSolv + 2 * kUnsolv;
        t.initial_state = State(t.num_facts);
        t.initial_state.set(0);
        t.initial_state.set(1);
        t.initial_state.set(2);
        for (int i = 0; i < t.num_facts; ++i) t.fact_names.push_back("(v" + std::to_string(i) + ")");
        for (int i = 0; i < kSolv; ++i) {
            const int b = 3 + i;
            const int g = 3 + kSolv + i;
            t.goal_pos.push_back(g);
            add_op(t, "s_prep_" + std::to_string(i), {0, 1}, {b}, {b}, {1});
            add_op(t, "s_done_" + std::to_string(i), {b}, {}, {g}, {});
            add_op(t, "s_rel_" + std::to_string(i), {b}, {}, {1}, {b}, 0.0);
        }
        for (int i = 0; i < kUnsolv; ++i) {
            const int m = 3 + 2 * kSolv + i;
            const int g = 3 + 2 * kSolv + kUnsolv + i;
            t.goal_pos.push_back(g);
            add_op(t, "b_mid_" + std::to_string(i), {0, 1}, {m}, {m}, {1});
            add_op(t, "b_back_" + std::to_string(i), {m}, {}, {1}, {m});
            add_op(t, "b_dead_" + std::to_string(i), {m}, {2}, {g}, {});
        }
        const State orig_init = t.initial_state;

        const auto t0 = std::chrono::steady_clock::now();
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        SearchResult res;
        const bool ok =
            try_agenda(t, guard, res, true, true, true, true, true, true,
                       /*use_v30_agenda=*/true);
        const double elapsed =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

        check(!ok && res.status != SearchStatus::Solved && res.plan.empty(),
              "partially-solvable unsolvable monotonic task must fail cleanly");
        check(res.status != SearchStatus::Unsolvable,
              "try_agenda must NEVER emit SearchStatus::Unsolvable");
        check(t.initial_state == orig_init,
              "failed partial-progress try_agenda must preserve task.initial_state");
        check(elapsed < 2.0,
              "partial-progress unsolvable task must terminate cleanly after single Tier B sweep");
    }

    std::cout << "PASS: test_stalled_and_unsolvable_fast_exit\n";
}

// -----------------------------------------------------------------------------
// Test 6: Tier B multi-pass conflict resolution (c_passes=5 vs Tier A c_passes=2/1)
//         combined with escalated subgoal expansions (d1=800, d2=400).
// -----------------------------------------------------------------------------
void test_tier_b_depth1_conflict_and_depth2_escalation() {
    // 12 monotonic goals: 11 easy goals + 1 hard goal G_11 behind 8 layers.
    // Each layer k achieves monotonic M_k via:
    //   - Three staggered self-conflicting relaxed-plan shortcuts (at distances 2, 3, 4,
    //     clobbering shared volatile resources res_0, res_1, res_2 respectively):
    //       Pass 0 picks shortcut 0 -> learns cf={res_0}
    //       Pass 1 picks shortcut 1 -> learns cf={res_0, res_1}  [Tier A depth=0 stops here!]
    //       Pass 2 picks shortcut 2 -> learns cf={res_0, res_1, res_2}
    //       Pass 3 rejects all 3 shortcuts -> exposes conflict-free Route 2 (S_k -> T_k -> M_k)!
    //   - Route 2 (conflict-free):
    //       chains through S_k (175-state trap) -> T_k (175-state trap) -> M_k.
    //       Solving S_k + T_k together in one depth-1 search takes ~350 > Tier A d1=250.
    //       Across 8 layers, solving directly at depth 0 takes > 8 * 350 = 2800 + overhead;
    //       with 12 layers -> > 4200 > d0=4000!
    // Thus v0.29 (c_passes=2/1, d1=250) fails, while v0.30 Tier B (c_passes=5, d1=800, d2=400)
    // resolves all 3 conflict passes, exposes S_k/T_k, and solves cleanly!
    Task t;
    constexpr int kEasyGoals = 11;
    constexpr int kLayers = 12;
    constexpr int kTrapLen = 175;
    int next_f = 0;
    const int f_tok = next_f++;
    const int f_seed = next_f++;
    const int f_res0 = next_f++;
    const int f_res1 = next_f++;
    const int f_res2 = next_f++;
    const int f_trap_act = next_f++;
    const int f_tf_base = next_f;
    next_f += kTrapLen;
    const int f_easy_buf = next_f;
    next_f += kEasyGoals;
    const int f_easy_goal = next_f;
    next_f += kEasyGoals;
    // Per layer: 22 facts:
    //   0:h0, 1:h1a, 2:h1b, 3:h2a, 4:h2b, 5:h2c (3 staggered conflicting shortcuts, len 2/3/4)
    //   6:s_trap, 7:s_blk, 8:s_d0, 9:s_d1, 10:s_d2, 11:f_S
    //   12:t_trap, 13:t_blk, 14:t_d0, 15:t_d1, 16:t_d2, 17:f_T
    //   18:m_mid, 19:f_M, 20:tok_s, 21:tok_t
    const int f_layer_base = next_f;
    next_f += kLayers * 22;
    const int f_g_s0 = next_f++;
    const int f_g_s1 = next_f++;
    const int f_hard_goal = next_f++;

    t.num_facts = t.num_base_facts = next_f;
    t.initial_state = State(t.num_facts);
    t.initial_state.set(f_tok);
    t.initial_state.set(f_seed);
    t.initial_state.set(f_res0);
    t.initial_state.set(f_res1);
    t.initial_state.set(f_res2);
    for (int k = 0; k < kLayers; ++k) {
        t.initial_state.set(f_layer_base + k * 22 + 20);
        t.initial_state.set(f_layer_base + k * 22 + 21);
    }
    for (int i = 0; i < t.num_facts; ++i) {
        t.fact_names.push_back("(c" + std::to_string(i) + ")");
    }

    t.goal_pos.push_back(f_hard_goal);
    for (int i = 0; i < kEasyGoals; ++i) {
        t.goal_pos.push_back(f_easy_goal + i);
    }

    for (int i = 0; i + 1 < kTrapLen; ++i) {
        add_op(t, "c_adv_" + std::to_string(i), {f_trap_act, f_tf_base + i}, {},
               {f_tf_base + i + 1}, {f_tf_base + i});
    }
    for (int i = 0; i < kEasyGoals; ++i) {
        add_op(t, "ce_p_" + std::to_string(i), {f_tok, f_seed}, {f_easy_buf + i},
               {f_easy_buf + i}, {f_tok});
        add_op(t, "ce_c_" + std::to_string(i), {f_easy_buf + i}, {}, {f_easy_goal + i}, {});
        add_op(t, "ce_r_" + std::to_string(i), {f_easy_buf + i}, {}, {f_tok},
               {f_easy_buf + i}, 0.0);
    }

    for (int k = 0; k < kLayers; ++k) {
        const int b = f_layer_base + k * 22;
        const int h0 = b + 0, h1a = b + 1, h1b = b + 2, h2a = b + 3, h2b = b + 4, h2c = b + 5;
        const int s_trap = b + 6, s_blk = b + 7, s_d0 = b + 8, s_d1 = b + 9, s_d2 = b + 10,
                  f_S = b + 11;
        const int t_trap = b + 12, t_blk = b + 13, t_d0 = b + 14, t_d1 = b + 15, t_d2 = b + 16,
                  f_T = b + 17;
        const int m_mid = b + 18, f_M = b + 19, f_tok_s = b + 20, f_tok_t = b + 21;
        const int prev_req = (k == 0) ? f_seed : (f_layer_base + (k - 1) * 22 + 19);

        // Shortcut 0 (dist 2): clobbers f_res0 while bad0 needs {h0, f_res0}.
        add_op(t, "sc0_a_" + std::to_string(k), {prev_req, f_res0}, {}, {h0}, {f_res0});
        add_op(t, "sc0_u_" + std::to_string(k), {h0}, {}, {f_res0}, {h0}, 5.0);
        add_op(t, "sc0_j_" + std::to_string(k), {h0, f_res0}, {}, {f_M}, {});

        // Shortcut 1 (dist 3): clobbers f_res1 while bad1 needs {h1b, f_res1}.
        add_op(t, "sc1_a_" + std::to_string(k), {prev_req, f_res1}, {}, {h1a}, {f_res1});
        add_op(t, "sc1_u_" + std::to_string(k), {h1a}, {}, {f_res1}, {h1a}, 5.0);
        add_op(t, "sc1_b_" + std::to_string(k), {h1a}, {}, {h1b}, {h1a});
        add_op(t, "sc1_ub_" + std::to_string(k), {h1b}, {}, {f_res1}, {h1b}, 5.0);
        add_op(t, "sc1_j_" + std::to_string(k), {h1b, f_res1}, {}, {f_M}, {});

        // Shortcut 2 (dist 4): clobbers f_res2 while bad2 needs {h2c, f_res2}.
        add_op(t, "sc2_a_" + std::to_string(k), {prev_req, f_res2}, {}, {h2a}, {f_res2});
        add_op(t, "sc2_u_" + std::to_string(k), {h2a}, {}, {f_res2}, {h2a}, 5.0);
        add_op(t, "sc2_b_" + std::to_string(k), {h2a}, {}, {h2b}, {h2a});
        add_op(t, "sc2_c_" + std::to_string(k), {h2b}, {}, {h2c}, {h2b});
        add_op(t, "sc2_uc_" + std::to_string(k), {h2c}, {}, {f_res2}, {h2c}, 5.0);
        add_op(t, "sc2_j_" + std::to_string(k), {h2c, f_res2}, {}, {f_M}, {});

        // Route 2a: monotonic subgoal f_S with 175-state decoy trap (dist 2 -> total route 6).
        add_op(t, "s_enter_" + std::to_string(k), {f_tok_s, prev_req}, {f_trap_act},
               {s_trap, s_blk, f_trap_act, f_tf_base}, {f_tok_s});
        add_op(t, "s_exit_" + std::to_string(k), {s_trap, s_blk, f_tf_base}, {}, {f_tok_s},
               {s_trap, s_blk, f_trap_act, f_tf_base});
        add_op(t, "s_mirage_" + std::to_string(k), {s_trap}, {s_blk}, {f_S}, {});
        add_op(t, "s_d0_" + std::to_string(k), {f_tok_s, prev_req}, {f_trap_act}, {s_d0}, {});
        add_op(t, "s_d1_" + std::to_string(k), {s_d0}, {}, {s_d1}, {s_d0});
        add_op(t, "s_d2_" + std::to_string(k), {s_d1}, {}, {s_d2}, {s_d1});
        add_op(t, "s_fin_" + std::to_string(k), {s_d2}, {}, {f_S}, {s_d2});

        // Route 2b: monotonic subgoal f_T (after f_S) with 175-state decoy trap.
        add_op(t, "t_enter_" + std::to_string(k), {f_tok_t, f_S}, {f_trap_act},
               {t_trap, t_blk, f_trap_act, f_tf_base}, {f_tok_t});
        add_op(t, "t_exit_" + std::to_string(k), {t_trap, t_blk, f_tf_base}, {}, {f_tok_t},
               {t_trap, t_blk, f_trap_act, f_tf_base});
        add_op(t, "t_mirage_" + std::to_string(k), {t_trap}, {t_blk}, {f_T}, {});
        add_op(t, "t_d0_" + std::to_string(k), {f_tok_t, f_S}, {f_trap_act}, {t_d0}, {});
        add_op(t, "t_d1_" + std::to_string(k), {t_d0}, {}, {t_d1}, {t_d0});
        add_op(t, "t_d2_" + std::to_string(k), {t_d1}, {}, {t_d2}, {t_d1});
        add_op(t, "t_fin_" + std::to_string(k), {t_d2}, {}, {f_T}, {t_d2});

        // Combine f_S + f_T -> f_M cleanly (dist 6 > shortcuts 2/3/4, exposed only at c_passes >= 4).
        add_op(t, "m_prep_" + std::to_string(k), {f_S, f_T}, {}, {m_mid}, {});
        add_op(t, "m_done_" + std::to_string(k), {m_mid}, {}, {f_M}, {m_mid});
    }

    const int last_m = f_layer_base + (kLayers - 1) * 22 + 19;
    add_op(t, "cg_s0", {f_tok, last_m}, {}, {f_g_s0}, {f_tok});
    add_op(t, "cg_s1", {f_g_s0}, {}, {f_g_s1, f_tok}, {f_g_s0});
    add_op(t, "cg_fin", {f_g_s1}, {}, {f_hard_goal}, {});

    // v0.29 (use_v30_agenda=false) fails (c_passes=2/1 + d1=250 cannot break through 3-tier conflict).
    {
        ResourceGuard g_off(10.0, fixture_memory_mb(512));
        SearchResult r_off;
        const bool ok_off =
            try_agenda(t, g_off, r_off, true, true, true, true, true, true,
                       /*use_v30_agenda=*/false);
        check(!ok_off && r_off.status != SearchStatus::Solved,
              "v0.29 (c_passes=2/1, d1=250) must fail 3-tier deep conflict subgoal DAG");
        check(r_off.status != SearchStatus::Unsolvable,
              "try_agenda must never emit SearchStatus::Unsolvable");
    }

    // v0.30 Tier B (c_passes=5, d1=800, d2=400, use_nearest=false) solves cleanly!
    ResourceGuard g60(60.0, fixture_memory_mb(512));
    SearchResult r60;
    const bool ok60 =
        try_agenda(t, g60, r60, true, true, true, true, true, true, /*use_v30_agenda=*/true);
    check(ok60 && r60.status == SearchStatus::Solved,
          "v0.30 Tier B must solve 3-tier deep conflict subgoal DAG at 60s");
    check(verify_grounded_plan(t, r60), "Tier B deep conflict plan must verify");

    ResourceGuard g1800(1800.0, fixture_memory_mb(512));
    SearchResult r1800;
    const bool ok1800 =
        try_agenda(t, g1800, r1800, true, true, true, true, true, true, /*use_v30_agenda=*/true);
    check(ok1800 && r1800.status == SearchStatus::Solved,
          "v0.30 Tier B must solve 3-tier deep conflict subgoal DAG at 1800s");
    check(r60.plan == r1800.plan && near_eq(r60.plan_cost, r1800.plan_cost),
          "60s and 1800s deep conflict plans must match bit-for-bit");

    std::cout << "PASS: test_tier_b_depth1_conflict_and_depth2_escalation\n";
}

} // namespace

int main() {
    test_v30_two_tier_budgets_and_caps();
    test_tier_a_to_tier_b_deep_subgoal_escalation();
    test_sustained_checkpoint_progress_and_deep_chain();
    test_tier_a_exact_v29_parity_on_easy_dag();
    test_stalled_and_unsolvable_fast_exit();
    test_tier_b_depth1_conflict_and_depth2_escalation();
    std::cout << "ALL v30 AGENDA TIER TESTS PASSED\n";
    return 0;
}
