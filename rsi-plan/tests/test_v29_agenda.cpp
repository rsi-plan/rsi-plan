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

namespace autoplan::v29_agenda_detail {

struct V29PassSnapshot {
    int max_exp_d0 = 0;
    int max_exp_d1 = 0;
    int max_exp_d2 = 0;
    int max_subgoals = 0;
    int early_defer_stagnant = 0;
    double max_goal_sec = 0.0;
};

V29PassSnapshot inspect_pass_budget(int pass_num) noexcept;

struct V29BudgetSnapshot {
    double stall_cap = 0.0;
    double dyn_cap = 0.0;
    double total_cap = 0.0;
    double hard_dl_span = 0.0;
};

V29BudgetSnapshot inspect_budget(std::size_t num_ops, double initial_left,
                                 int mono_achieved, int best_sat_goals, int total_goals,
                                 bool use_v29_agenda) noexcept;

} // namespace autoplan::v29_agenda_detail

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
// Test 1: Deterministic progressive pass budgets & progress-gated 60s ceiling
// -----------------------------------------------------------------------------
void test_v29_progressive_pass_and_budget_ceiling() {
    const auto p0 = v29_agenda_detail::inspect_pass_budget(0);
    const auto p1 = v29_agenda_detail::inspect_pass_budget(1);
    const auto p2 = v29_agenda_detail::inspect_pass_budget(2);
    const auto p3 = v29_agenda_detail::inspect_pass_budget(3);

    check(p0.max_exp_d0 == 200 && p0.max_exp_d1 == 100 && p0.max_exp_d2 == 50 &&
              p0.max_subgoals == 6 && p0.early_defer_stagnant == 60 &&
              near_eq(p0.max_goal_sec, 6.0),
          "Pass 0 deterministic expansion budget mismatch");
    check(p1.max_exp_d0 == 1000 && p1.max_exp_d1 == 300 && p1.max_exp_d2 == 150 &&
              p1.max_subgoals == 16 && p1.early_defer_stagnant == 160 &&
              near_eq(p1.max_goal_sec, 6.0),
          "Pass 1 deterministic expansion budget mismatch");
    check(p2.max_exp_d0 == 4000 && p2.max_exp_d1 == 800 && p2.max_exp_d2 == 400 &&
              p2.max_subgoals == 32 && p2.early_defer_stagnant == 600 &&
              near_eq(p2.max_goal_sec, 6.0),
          "Pass 2 deterministic expansion budget mismatch");
    check(p3.max_exp_d0 == p2.max_exp_d0 && p3.max_subgoals == p2.max_subgoals,
          "Pass 3+ must match Pass 2 deep budget");

    // Progress-gated 60s ceiling (>= 25% goals satisfied + active progress).
    const auto b60_prog = v29_agenda_detail::inspect_budget(80000, 60.0, 4, 10, 40, true);
    check(near_eq(b60_prog.dyn_cap, 54.0) && near_eq(b60_prog.hard_dl_span, 54.0) &&
              near_eq(b60_prog.total_cap, 54.0),
          "60s v29 progress-unlocked ceiling must reach min(54.0, 0.90*left) = 54.0s");

    const auto b595_prog = v29_agenda_detail::inspect_budget(80000, 59.5, 4, 10, 40, true);
    check(near_eq(b595_prog.dyn_cap, 0.90 * 59.5) && near_eq(b595_prog.hard_dl_span, 0.90 * 59.5),
          "59.5s v29 progress-unlocked ceiling must be 0.90 * 59.5");

    const auto b1800_prog = v29_agenda_detail::inspect_budget(80000, 1800.0, 4, 10, 40, true);
    check(near_eq(b1800_prog.dyn_cap, 220.0) && near_eq(b1800_prog.hard_dl_span, 260.0),
          "1800s v29 ceiling must preserve 220s / 260s");

    // Below 25% goals satisfied stays at tight v28 ceiling; stalled tasks stay <= 3.0s.
    const auto b60_low = v29_agenda_detail::inspect_budget(80000, 60.0, 2, 9, 40, true);
    check(near_eq(b60_low.dyn_cap, 36.0) && near_eq(b60_low.hard_dl_span, 42.0),
          "<25% satisfied must keep tight v28 36s/42s ceiling");

    const auto b60_stall = v29_agenda_detail::inspect_budget(80000, 60.0, 0, 0, 40, true);
    check(near_eq(b60_stall.stall_cap, 3.0) && b60_stall.total_cap <= 3.2 + 1e-9,
          "stalled tasks must still abort tightly within 3.0s");

    // Toggle-off parity when use_v29_agenda == false.
    const auto b60_off = v29_agenda_detail::inspect_budget(80000, 60.0, 4, 20, 40, false);
    check(near_eq(b60_off.dyn_cap, 36.0) && near_eq(b60_off.hard_dl_span, 42.0),
          "use_v29_agenda=false must match v28 36s/42s ceiling");

    // Monotonic non-decreasing across horizons 10..1800s.
    double prev_dyn = -1.0;
    double prev_hdl = -1.0;
    for (double left : {10.0, 30.0, 50.0, 60.0, 120.0, 240.0, 600.0, 1800.0}) {
        const auto s = v29_agenda_detail::inspect_budget(80000, left, 4, 10, 40, true);
        check(s.dyn_cap >= prev_dyn - 1e-9 && s.hard_dl_span >= prev_hdl - 1e-9,
              "v29 progress-unlocked caps must be monotonically non-decreasing");
        prev_dyn = s.dyn_cap;
        prev_hdl = s.hard_dl_span;
    }

    std::cout << "PASS: test_v29_progressive_pass_and_budget_ceiling\n";
}

// -----------------------------------------------------------------------------
// Test 2: Preserved use_nearest across deferrals + fixed act_idx + 60s vs 1800s
//         exact deterministic trajectory parity
// -----------------------------------------------------------------------------
void test_preserved_nearest_and_deterministic_trajectory() {
    // Construct a monotonic-goal layered DAG (14 goals, difficulty == 1 so nearest == true):
    // - Goal 0 (listed FIRST in goal_pos, reversed PDDL order!) is a deep goal requiring a
    //   1-slot volatile resource `slot_free`, a trap branch that causes an early deferral on
    //   Pass 0, AND monotonic prerequisite `done_13` from the top of a 12-layer DAG.
    // - Goals 1..12 are listed in REVERSE DAG order (layer 12 down to layer 1) so arbitrary PDDL
    //   order tries the deepest layer first, whereas preserved `use_nearest` drains layer 1 -> 12
    //   cleanly even AFTER an early deferral!
    // - Goal 13 is an initially-stalling trap goal (1-step trap that triggers deferral) which
    //   becomes easy once layer 12 unlocks a clean bypass.
    Task t;
    constexpr int kLayers = 12;
    // Facts:
    //   0: slot_free (volatile shared token)
    //   1: seed_ready (initial true)
    //   2..13: layer_cached[0..11] (volatile)
    //   14..25: layer_saved[0..11] (monotonic goals, difficulty == 1!)
    //   26: trap_a, 27: trap_b, 28: trap_blocker (neg_pre blocker)
    //   29: hard_cached, 30: hard_saved (monotonic goal 0)
    //   31: final_cached, 32: final_saved (monotonic goal 13)
    //   33..48: trap_chain[0..15] (deep distracting relaxed-plan trap for hard_saved before layer 11)
    t.num_facts = t.num_base_facts = 50;
    t.initial_state = State(t.num_facts);
    t.initial_state.set(0); // slot_free
    t.initial_state.set(1); // seed_ready
    for (int i = 0; i < t.num_facts; ++i) {
        t.fact_names.push_back("(mf" + std::to_string(i) + ")");
    }

    // List goals in worst (reversed) order: hard_saved FIRST, then layer 11 down to layer 0,
    // then final_saved. All goals have a 1-precondition `save` operator -> difficulty == 1!
    t.goal_pos.push_back(30); // hard_saved
    for (int k = kLayers - 1; k >= 0; --k) {
        t.goal_pos.push_back(14 + k); // layer_saved[k]
    }
    t.goal_pos.push_back(32); // final_saved

    // Layer 0..11: compute into volatile cache (consuming slot_free), save (1 pre -> monotonic),
    // release cache (restoring slot_free).
    for (int k = 0; k < kLayers; ++k) {
        const int cached = 2 + k;
        const int saved = 14 + k;
        const int prev_req = (k == 0) ? 1 : (14 + k - 1);
        add_op(t, "compute_L" + std::to_string(k), {0, prev_req}, {cached}, {cached}, {0});
        add_op(t, "save_L" + std::to_string(k), {cached}, {}, {saved}, {});
        add_op(t, "release_L" + std::to_string(k), {cached}, {}, {0}, {cached}, 0.0);
    }

    // Distracting shallow-looking trap for hard_saved (fact 30) that hits a neg_pre blocker,
    // forcing hard_saved to defer on Pass 0 until layer 11 (fact 25) is saved!
    add_op(t, "trap_start", {0, 1}, {}, {26}, {0});
    add_op(t, "trap_mid", {26}, {}, {27, 28}, {26});
    add_op(t, "trap_dead", {27}, {28}, {29}, {}); // blocked by 28
    add_op(t, "trap_back", {27, 28}, {}, {0}, {27, 28}, 10.0);

    // Real unlock of hard_saved (30) and final_saved (32) once layer 11 (fact 25) is saved:
    add_op(t, "compute_hard", {0, 25}, {29}, {29}, {0});
    add_op(t, "save_hard", {29}, {}, {30}, {});
    add_op(t, "release_hard", {29}, {}, {0}, {29}, 0.0);
    add_op(t, "compute_final", {0, 30}, {31}, {31}, {0});
    add_op(t, "save_final", {31}, {}, {32}, {});
    add_op(t, "release_final", {31}, {}, {0}, {31}, 0.0);

    // Run at BOTH 60s and 1800s and verify identical deterministic trajectory & verified plan!
    ResourceGuard g60(60.0, fixture_memory_mb(512));
    SearchResult r60;
    const bool ok60 = try_agenda(t, g60, r60, true, true, true, true, true, true);
    check(ok60 && r60.status == SearchStatus::Solved,
          "v29 agenda must solve reversed-order monotonic DAG with deferred goal at 60s");
    check(verify_grounded_plan(t, r60), "60s plan must pass concrete verify_grounded_plan");

    ResourceGuard g1800(1800.0, fixture_memory_mb(512));
    SearchResult r1800;
    const bool ok1800 = try_agenda(t, g1800, r1800, true, true, true, true, true, true);
    check(ok1800 && r1800.status == SearchStatus::Solved,
          "v29 agenda must solve reversed-order monotonic DAG at 1800s");
    check(verify_grounded_plan(t, r1800), "1800s plan must pass concrete verify_grounded_plan");

    check(r60.plan == r1800.plan,
          "60s and 1800s runs must produce the EXACT SAME deterministic plan trajectory");
    check(near_eq(r60.plan_cost, r1800.plan_cost), "60s and 1800s plan costs must match");

    std::cout << "PASS: test_preserved_nearest_and_deterministic_trajectory\n";
}

// -----------------------------------------------------------------------------
// Helper: Build a domain-independent N x N sliding-token puzzle using obfuscated
// predicate/action/object names (proving ZERO hardcoded name reliance).
// -----------------------------------------------------------------------------
Task build_sliding_grid_task(int n, const std::vector<int>& init_board,
                             const std::vector<int>& goal_board,
                             ResourceGuard& guard) {
    // init_board[r*n + c] = token index 1..(n*n-1), or 0 for blank.
    const std::string dom = R"(
        (define (domain alpha-swap-grid)
          (:requirements :typing)
          (:types node item)
          (:predicates
            (occ ?x - item ?p - node)
            (adj ?p1 ?p2 - node)
            (vac ?p - node))
          (:action shift
            :parameters (?x - item ?u ?v - node)
            :precondition (and (adj ?u ?v) (occ ?x ?u) (vac ?v))
            :effect (and (occ ?x ?v) (vac ?u) (not (occ ?x ?u)) (not (vac ?v)))))
    )";
    std::ostringstream ss;
    ss << "(define (problem p-grid-" << n << ") (:domain alpha-swap-grid)\n  (:objects ";
    for (int i = 0; i < n * n; ++i) ss << "n" << i << " ";
    ss << "- node ";
    for (int t = 1; t < n * n; ++t) ss << "k" << t << " ";
    ss << "- item)\n  (:init\n";
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            const int u = r * n + c;
            if (r + 1 < n) {
                const int v = (r + 1) * n + c;
                ss << "    (adj n" << u << " n" << v << ") (adj n" << v << " n" << u << ")\n";
            }
            if (c + 1 < n) {
                const int v = r * n + (c + 1);
                ss << "    (adj n" << u << " n" << v << ") (adj n" << v << " n" << u << ")\n";
            }
            if (init_board[static_cast<std::size_t>(u)] == 0) {
                ss << "    (vac n" << u << ")\n";
            } else {
                ss << "    (occ k" << init_board[static_cast<std::size_t>(u)] << " n" << u << ")\n";
            }
        }
    }
    ss << "  )\n  (:goal (and\n";
    for (int i = 0; i < n * n; ++i) {
        if (goal_board[static_cast<std::size_t>(i)] > 0) {
            ss << "    (occ k" << goal_board[static_cast<std::size_t>(i)] << " n" << i << ")\n";
        }
    }
    ss << "  )))\n";
    return parse_and_ground(dom, ss.str(), guard);
}

std::vector<int> scramble_board(int n, int steps, std::uint64_t seed) {
    std::vector<int> board(static_cast<std::size_t>(n * n));
    for (int i = 0; i < n * n - 1; ++i) board[static_cast<std::size_t>(i)] = i + 1;
    board[static_cast<std::size_t>(n * n - 1)] = 0;
    int br = n - 1;
    int bc = n - 1;
    int prev = -1;
    std::uint64_t rng = seed;
    auto next_rng = [&]() -> std::uint64_t {
        rng ^= rng << 13;
        rng ^= rng >> 7;
        rng ^= rng << 17;
        return rng;
    };
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
    for (int s = 0; s < steps; ++s) {
        int cands[4];
        int nc = 0;
        for (int d = 0; d < 4; ++d) {
            const int nr = br + dr[d];
            const int nc_col = bc + dc[d];
            if (nr < 0 || nr >= n || nc_col < 0 || nc_col >= n) continue;
            const int idx = nr * n + nc_col;
            if (idx == prev) continue;
            cands[nc++] = idx;
        }
        const int pick = cands[static_cast<int>(next_rng() % static_cast<std::uint64_t>(nc))];
        const int cur = br * n + bc;
        std::swap(board[static_cast<std::size_t>(cur)], board[static_cast<std::size_t>(pick)]);
        prev = cur;
        br = pick / n;
        bc = pick % n;
    }
    return board;
}

// -----------------------------------------------------------------------------
// Test 3: Guarded-graph boundary-peeling sliding solver on 3x3, 4x4, 6x6 +
//         unsolvable odd-parity graceful failure
// -----------------------------------------------------------------------------
void test_guarded_sliding_graph_peeling() {
    auto solved_board = [](int n) {
        std::vector<int> b(static_cast<std::size_t>(n * n));
        for (int i = 0; i < n * n - 1; ++i) b[static_cast<std::size_t>(i)] = i + 1;
        b[static_cast<std::size_t>(n * n - 1)] = 0;
        return b;
    };

    // 3a. 3x3 puzzle with hard paired top-row tail (tokens 2 & 3 swapped in row 0, even parity).
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        // Even permutation: swap (2,3) and swap (4,5) -> solvable, exercises strip-tail pairing!
        const std::vector<int> init3 = {1, 3, 2, 5, 4, 6, 7, 8, 0};
        const std::vector<int> goal3 = solved_board(3);
        Task task = build_sliding_grid_task(3, init3, goal3, guard);

        SearchResult res;
        const bool ok = try_agenda(task, guard, res, true, true, true, true, true, true);
        check(ok && res.status == SearchStatus::Solved,
              "v29 boundary-peeling must solve 3x3 sliding puzzle with swapped strip tail");
        check(verify_grounded_plan(task, res), "3x3 sliding plan must pass verify_grounded_plan");

        // Toggle-off: use_v29_agenda=false must skip v29 peeling solver on small 3x3.
        SearchResult res_off;
        const bool ok_off = try_agenda(task, guard, res_off, true, true, true, true, true, false);
        check(!ok_off, "use_v29_agenda=false must not invoke v29 sliding solver on 3x3");
    }

    // 3b. 4x4 scrambled puzzle (200 random moves).
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        const std::vector<int> init4 = scramble_board(4, 200, 0x9e3779b97f4a7c15ULL);
        const std::vector<int> goal4 = solved_board(4);
        Task task = build_sliding_grid_task(4, init4, goal4, guard);

        SearchResult res;
        const bool ok = try_agenda(task, guard, res, true, true, true, true, true, true);
        check(ok && res.status == SearchStatus::Solved,
              "v29 boundary-peeling must solve scrambled 4x4 sliding puzzle");
        check(verify_grounded_plan(task, res), "4x4 sliding plan must pass verify_grounded_plan");
    }

    // 3c. 6x6 scrambled puzzle (600 random moves).
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        const std::vector<int> init6 = scramble_board(6, 600, 0xbf58476d1ce4e5b9ULL);
        const std::vector<int> goal6 = solved_board(6);
        Task task = build_sliding_grid_task(6, init6, goal6, guard);

        SearchResult res;
        const bool ok = try_agenda(task, guard, res, true, true, true, true, true, true);
        check(ok && res.status == SearchStatus::Solved,
              "v29 boundary-peeling must solve scrambled 6x6 sliding puzzle");
        check(verify_grounded_plan(task, res), "6x6 sliding plan must pass verify_grounded_plan");
    }

    // 3d. Unsolvable odd-parity 3x3 puzzle (single transposition (1, 2)): must cleanly return false
    //     without emitting SearchStatus::Unsolvable or mutating initial_state.
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        const std::vector<int> odd3 = {2, 1, 3, 4, 5, 6, 7, 8, 0};
        const std::vector<int> goal3 = solved_board(3);
        Task task = build_sliding_grid_task(3, odd3, goal3, guard);
        const State orig_init = task.initial_state;

        SearchResult res;
        const bool ok = try_agenda(task, guard, res, true, true, true, true, true, true);
        check(!ok && res.status != SearchStatus::Solved && res.plan.empty(),
              "odd-parity 3x3 sliding puzzle must fail cleanly");
        check(res.status != SearchStatus::Unsolvable,
              "try_agenda must never emit SearchStatus::Unsolvable");
        check(task.initial_state == orig_init,
              "failed sliding peeling must preserve task.initial_state");
    }

    std::cout << "PASS: test_guarded_sliding_graph_peeling\n";
}

// -----------------------------------------------------------------------------
// Test 4: Consumptive guarded-graph deepest-first non-articulation ordering
//         (both depot-region bottleneck & specific-cell corridor encodings)
// -----------------------------------------------------------------------------
void test_consumptive_guarded_graph_ordering() {
    // 4a. Depot with single bottleneck entrance (2-swap mutual-exclusion agent move, obfuscated
    //     names): 12-cell 3x4 room with 1 entrance cell `c_2_1` connected to external `hub`,
    //     12 items in external bay -> all 12 items must be placed in room `rm0`.
    //     Dropping onto entrance `c_2_1` early disconnects the other 11 cells!
    {
        const std::string dom = R"(
            (define (domain synth-vault)
              (:requirements :typing)
              (:types bot item cell zone hub)
              (:predicates
                (open-c ?c - cell)
                (in-z ?c - cell ?z - zone)
                (stored ?i - item ?z - zone)
                (bot-idle ?b - bot)
                (holding ?b - bot ?i - item)
                (bot-at-c ?b - bot ?c - cell)
                (bot-at-h ?b - bot ?h - hub)
                (item-at-h ?i - item ?h - hub)
                (link-cc ?c1 ?c2 - cell)
                (link-ch ?c - cell ?h - hub))
              (:action grab
                :parameters (?b - bot ?i - item ?h - hub)
                :precondition (and (bot-at-h ?b ?h) (bot-idle ?b) (item-at-h ?i ?h))
                :effect (and (not (bot-idle ?b)) (not (item-at-h ?i ?h)) (holding ?b ?i)))
              (:action place-from-c
                :parameters (?b - bot ?i - item ?dst ?from - cell ?z - zone)
                :precondition (and (link-cc ?dst ?from) (bot-at-c ?b ?from) (holding ?b ?i)
                                   (open-c ?dst) (in-z ?dst ?z))
                :effect (and (not (holding ?b ?i)) (bot-idle ?b) (not (open-c ?dst))
                             (stored ?i ?z)))
              (:action place-from-h
                :parameters (?b - bot ?i - item ?dst - cell ?h - hub ?z - zone)
                :precondition (and (link-ch ?dst ?h) (bot-at-h ?b ?h) (holding ?b ?i)
                                   (open-c ?dst) (in-z ?dst ?z))
                :effect (and (not (holding ?b ?i)) (bot-idle ?b) (not (open-c ?dst))
                             (stored ?i ?z)))
              (:action step-cc
                :parameters (?b - bot ?u ?v - cell)
                :precondition (and (bot-at-c ?b ?u) (open-c ?v) (link-cc ?u ?v))
                :effect (and (not (bot-at-c ?b ?u)) (bot-at-c ?b ?v)
                             (not (open-c ?v)) (open-c ?u)))
              (:action leave-c
                :parameters (?b - bot ?u - cell ?h - hub)
                :precondition (and (bot-at-c ?b ?u) (link-ch ?u ?h))
                :effect (and (not (bot-at-c ?b ?u)) (bot-at-h ?b ?h) (open-c ?u)))
              (:action enter-c
                :parameters (?b - bot ?h - hub ?v - cell)
                :precondition (and (bot-at-h ?b ?h) (link-ch ?v ?h) (open-c ?v))
                :effect (and (not (bot-at-h ?b ?h)) (bot-at-c ?b ?v) (not (open-c ?v)))))
        )";
        std::ostringstream ss;
        ss << "(define (problem synth-vault-p1) (:domain synth-vault)\n"
           << "  (:objects b0 - bot h0 - hub z0 - zone\n            ";
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 4; ++c) ss << "c_" << r << "_" << c << " ";
        }
        ss << "- cell\n            ";
        for (int i = 0; i < 12; ++i) ss << "it" << i << " ";
        ss << "- item)\n  (:init\n    (bot-at-h b0 h0) (bot-idle b0)\n"
           << "    (link-ch c_2_1 h0)\n";
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 4; ++c) {
                ss << "    (open-c c_" << r << "_" << c << ") (in-z c_" << r << "_" << c
                   << " z0)\n";
                if (r + 1 < 3) {
                    ss << "    (link-cc c_" << r << "_" << c << " c_" << (r + 1) << "_" << c
                       << ") (link-cc c_" << (r + 1) << "_" << c << " c_" << r << "_" << c << ")\n";
                }
                if (c + 1 < 4) {
                    ss << "    (link-cc c_" << r << "_" << c << " c_" << r << "_" << (c + 1)
                       << ") (link-cc c_" << r << "_" << (c + 1) << " c_" << r << "_" << c << ")\n";
                }
            }
        }
        for (int i = 0; i < 12; ++i) ss << "    (item-at-h it" << i << " h0)\n";
        ss << "  )\n  (:goal (and\n";
        for (int i = 0; i < 12; ++i) ss << "    (stored it" << i << " z0)\n";
        ss << "  )))\n";

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom, ss.str(), guard);

        SearchResult res_off;
        const bool ok_off = try_agenda(task, guard, res_off, true, true, true, true, true, false);
        check(!ok_off,
              "without v29 non-articulation penalty, vault entrance blocks and agenda must fail");

        SearchResult res_on;
        const bool ok_on = try_agenda(task, guard, res_on, true, true, true, true, true, true);
        check(ok_on && res_on.status == SearchStatus::Solved,
              "v29 consumptive guarded-graph penalty must fill vault deepest-first and solve");
        check(verify_grounded_plan(task, res_on),
              "vault plan must pass concrete verify_grounded_plan");
    }

    // 4b. Specific-cell corridor placement (Mode 2: guard-tested non-blocking move) with goals
    //     listed in WORST order (entrance c0 first -> dead-end c11 last, 12 goals so agenda runs).
    //     Agent starts at c0 (connected to supply at c0), must pick up each item at c0, walk along
    //     passable cells c0 -> ... -> ck, and drop item k onto ck (consuming passable(ck)).
    //     Placing on c0 first immediately blocks walking back to c0 or into c1..c11!
    {
        const std::string dom = R"(
            (define (domain synth-corridor)
              (:requirements :typing)
              (:types cell pkg)
              (:predicates
                (agent-at ?c - cell)
                (passable ?c - cell)
                (supply ?c - cell)
                (pkg-ready ?p - pkg)
                (carrying ?p - pkg)
                (hands-free)
                (placed ?p - pkg ?c - cell)
                (edge ?u ?v - cell))
              (:action walk
                :parameters (?u ?v - cell)
                :precondition (and (agent-at ?u) (edge ?u ?v) (passable ?v))
                :effect (and (not (agent-at ?u)) (agent-at ?v)))
              (:action pickup
                :parameters (?p - pkg ?c - cell)
                :precondition (and (agent-at ?c) (supply ?c) (hands-free) (pkg-ready ?p))
                :effect (and (not (hands-free)) (not (pkg-ready ?p)) (carrying ?p)))
              (:action deposit
                :parameters (?p - pkg ?dst ?from - cell)
                :precondition (and (agent-at ?from) (edge ?from ?dst) (carrying ?p)
                                   (passable ?dst))
                :effect (and (not (carrying ?p)) (hands-free) (not (passable ?dst))
                             (placed ?p ?dst)))
              (:action deposit-self
                :parameters (?p - pkg ?c - cell)
                :precondition (and (agent-at ?c) (supply ?c) (carrying ?p) (passable ?c))
                :effect (and (not (carrying ?p)) (hands-free) (not (passable ?c))
                             (placed ?p ?c))))
        )";
        std::ostringstream ss;
        ss << "(define (problem synth-corridor-p1) (:domain synth-corridor)\n  (:objects ";
        for (int i = 0; i < 12; ++i) ss << "c" << i << " ";
        ss << "- cell ";
        for (int i = 0; i < 12; ++i) ss << "p" << i << " ";
        ss << "- pkg)\n  (:init\n    (agent-at c0) (supply c0) (hands-free)\n";
        for (int i = 0; i < 12; ++i) {
            ss << "    (passable c" << i << ") (pkg-ready p" << i << ")\n";
            if (i + 1 < 12) {
                ss << "    (edge c" << i << " c" << (i + 1) << ") (edge c" << (i + 1) << " c" << i
                   << ")\n";
            }
        }
        ss << "  )\n  (:goal (and\n";
        // Worst order: entrance c0 FIRST! Sealing c0 immediately blocks returning/passing c0.
        for (int i = 0; i < 12; ++i) ss << "    (placed p" << i << " c" << i << ")\n";
        ss << "  )))\n";

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom, ss.str(), guard);

        SearchResult res_off;
        const bool ok_off = try_agenda(task, guard, res_off, true, true, true, true, true, false);
        check(!ok_off,
              "without v29 deepest-first goal ordering, sealing corridor entrance c0 first fails");

        SearchResult res_on;
        const bool ok_on = try_agenda(task, guard, res_on, true, true, true, true, true, true);
        check(ok_on && res_on.status == SearchStatus::Solved,
              "v29 deepest-first goal ordering must seal corridor c11->c0 cleanly");
        check(verify_grounded_plan(task, res_on),
              "corridor plan must pass concrete verify_grounded_plan");
    }

    std::cout << "PASS: test_consumptive_guarded_graph_ordering\n";
}

} // namespace

int main() {
    test_v29_progressive_pass_and_budget_ceiling();
    test_preserved_nearest_and_deterministic_trajectory();
    test_guarded_sliding_graph_peeling();
    test_consumptive_guarded_graph_ordering();
    std::cout << "ALL v29 AGENDA TESTS PASSED\n";
    return 0;
}
