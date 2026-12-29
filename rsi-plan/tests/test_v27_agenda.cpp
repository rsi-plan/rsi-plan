#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "search.hpp"

#include <algorithm>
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

std::vector<std::pair<int, int>> detect_monotonic_checkpoints(const Task& task);

} // namespace autoplan::v27_agenda_detail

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

int find_fact(const Task& task, const std::string& exact_name) {
    for (int f = 0; f < task.num_facts; ++f) {
        if (task.fact_names[static_cast<std::size_t>(f)] == exact_name) {
            return f;
        }
    }
    return -1;
}

bool has_pair(const std::vector<std::pair<int, int>>& pairs, int f, int m) {
    for (const auto& [pf, pm] : pairs) {
        if (pf == f && pm == m) return true;
    }
    return false;
}

bool has_source_fact(const std::vector<std::pair<int, int>>& pairs, int f) {
    for (const auto& [pf, pm] : pairs) {
        (void)pm;
        if (pf == f) return true;
    }
    return false;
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
// Test 1: Syntactic monotonic save/load checkpoint pair detection & counter filter
// -----------------------------------------------------------------------------
void test_checkpoint_detection_and_counter_filtering() {
    // 1a. Evict-and-save encoding sharing a capacity counter fact:
    //     o_save(i): {held(i), cap1} -> {stored(i), cap0} (dels held(i), cap1)
    //     o_load(i): {stored(i), cap0} -> {held(i), cap1} (dels cap0)
    //     Must detect (held(i), stored(i)) for every i and filter out shared cap1.
    {
        Task t;
        constexpr int kItems = 6;
        // Facts: 0..5 = held(i), 6..11 = stored(i), 12..17 = done(i), 18 = cap0, 19 = cap1
        t.num_facts = t.num_base_facts = 20;
        t.initial_state = State(t.num_facts);
        t.initial_state.set(18);
        for (int i = 0; i < t.num_facts; ++i) {
            t.fact_names.push_back("(p" + std::to_string(i) + ")");
        }
        for (int i = 0; i < kItems; ++i) {
            const int held_i = i;
            const int stored_i = kItems + i;
            const int done_i = 2 * kItems + i;
            t.goal_pos.push_back(done_i);
            add_op(t, "make_" + std::to_string(i), {18}, {}, {held_i, 19}, {18});
            add_op(t, "save_evict_" + std::to_string(i), {held_i, 19}, {}, {stored_i, 18},
                   {held_i, 19});
            add_op(t, "load_" + std::to_string(i), {stored_i, 18}, {held_i}, {held_i, 19}, {18});
            add_op(t, "finish_" + std::to_string(i), {held_i}, {}, {done_i}, {});
        }
        const auto pairs = v27_agenda_detail::detect_monotonic_checkpoints(t);
        for (int i = 0; i < kItems; ++i) {
            check(has_pair(pairs, i, kItems + i),
                  "evict-and-save must detect (held(i), stored(i))");
        }
        check(!has_source_fact(pairs, 18), "cap0 must not be paired as checkpoint source");
        check(!has_source_fact(pairs, 19), "shared cap1 must be filtered out as counter");
    }

    // 1b. Multi-register volatile buffer: two slots r0, r1 both save/load into same monotonic m.
    {
        Task t;
        // 0..3 = r0(i), 4..7 = r1(i), 8..11 = stored(i), 12..15 = goal(i), 16 = free_r0, 17 = free_r1
        t.num_facts = t.num_base_facts = 18;
        t.initial_state = State(t.num_facts);
        t.initial_state.set(16);
        t.initial_state.set(17);
        for (int i = 0; i < t.num_facts; ++i) {
            t.fact_names.push_back("(q" + std::to_string(i) + ")");
        }
        for (int i = 0; i < 4; ++i) {
            t.goal_pos.push_back(12 + i);
            add_op(t, "comp_r0_" + std::to_string(i), {16}, {}, {i}, {16});
            add_op(t, "comp_r1_" + std::to_string(i), {17}, {}, {4 + i}, {17});
            add_op(t, "clear_r0_" + std::to_string(i), {i}, {}, {16}, {i});
            add_op(t, "clear_r1_" + std::to_string(i), {4 + i}, {}, {17}, {4 + i});
            add_op(t, "save_r0_" + std::to_string(i), {i}, {}, {8 + i}, {});
            add_op(t, "save_r1_" + std::to_string(i), {4 + i}, {}, {8 + i}, {});
            add_op(t, "load_r0_" + std::to_string(i), {8 + i, 16}, {}, {i}, {16});
            add_op(t, "load_r1_" + std::to_string(i), {8 + i, 17}, {}, {4 + i}, {17});
            add_op(t, "goal_" + std::to_string(i), {i, 4 + i}, {}, {12 + i}, {});
        }
        const auto pairs = v27_agenda_detail::detect_monotonic_checkpoints(t);
        for (int i = 0; i < 4; ++i) {
            check(has_pair(pairs, i, 8 + i), "multi-register r0 checkpoint detected");
            check(has_pair(pairs, 4 + i, 8 + i), "multi-register r1 checkpoint detected");
        }
        check(!has_source_fact(pairs, 16) && !has_source_fact(pairs, 17),
              "register free flags must not be falsely paired");
    }

    // 1c. Non-monotonic goal task: detector returns empty (zero work on non-monotonic tasks).
    {
        Task t;
        t.num_facts = t.num_base_facts = 6;
        t.initial_state = State(t.num_facts);
        for (int i = 0; i < t.num_facts; ++i) {
            t.fact_names.push_back("(nm" + std::to_string(i) + ")");
        }
        t.goal_pos = {2, 3, 4, 5};
        add_op(t, "make0", {}, {}, {0}, {});
        add_op(t, "save0", {0}, {}, {1}, {});
        add_op(t, "load0", {1}, {}, {0}, {});
        add_op(t, "clobber_goal", {0}, {}, {2}, {3}); // Deletes goal fact 3 -> non-monotonic!
        const auto pairs = v27_agenda_detail::detect_monotonic_checkpoints(t);
        check(pairs.empty(), "non-monotonic goal task must skip checkpoint detection");
    }

    std::cout << "PASS: test_checkpoint_detection_and_counter_filtering\n";
}

// -----------------------------------------------------------------------------
// Test 2: Capacity-1 volatile compute buffer save/evict/overwrite/load/combine
// -----------------------------------------------------------------------------
void test_capacity1_volatile_buffer_save_load_chaining() {
    // Pure domain-independent STRIPS task:
    // - Computing any intermediate item requires the exclusive compute buffer (lvl c0 -> c1 -> c2 -> c1),
    //   so at most ONE intermediate can be computed before clearing back to c0.
    // - `save-cp` persists volatile (held ?x) into monotonic (stored ?x) (never deleted).
    // - `evict-item` clears (held ?x) and decrements capacity back toward c0.
    // - `load-cp` restores (held ?x) from monotonic (stored ?x) using only 1 capacity slot (c1 -> c2),
    //   allowing (held ?a) and (held ?b) to coexist so `combine-goal` can achieve monotonic (done ?g).
    // - Crucially, NO (stored ?x) fact appears in (:goal ...) or in the delete-relaxed plan for (done ?g)!
    const std::string dom_str = R"(
        (define (domain synth-vol-buf)
          (:requirements :strips :typing :negative-preconditions)
          (:types item goal lvl)
          (:predicates
            (lvl-at ?l - lvl)
            (is-zero ?l - lvl)
            (is-one ?l - lvl)
            (is-two ?l - lvl)
            (inc ?a ?b - lvl)
            (stage-a ?x - item)
            (stage-b ?x - item)
            (held ?x - item)
            (stored ?x - item)
            (needs ?g - goal ?x ?y - item)
            (done ?g - goal))
          (:action comp-step1
            :parameters (?x - item ?l0 ?l1 - lvl)
            :precondition (and (lvl-at ?l0) (is-zero ?l0) (is-one ?l1) (not (held ?x)))
            :effect (and (not (lvl-at ?l0)) (lvl-at ?l1) (stage-a ?x)))
          (:action comp-step2
            :parameters (?x - item ?l1 ?l2 - lvl)
            :precondition (and (stage-a ?x) (lvl-at ?l1) (is-one ?l1) (is-two ?l2))
            :effect (and (not (stage-a ?x)) (stage-b ?x) (not (lvl-at ?l1)) (lvl-at ?l2)))
          (:action comp-finish
            :parameters (?x - item ?l2 ?l1 - lvl)
            :precondition (and (stage-b ?x) (lvl-at ?l2) (is-two ?l2) (is-one ?l1))
            :effect (and (not (stage-b ?x)) (held ?x) (not (lvl-at ?l2)) (lvl-at ?l1)))
          (:action save-cp
            :parameters (?x - item)
            :precondition (held ?x)
            :effect (stored ?x))
          (:action evict-item
            :parameters (?x - item ?lhi ?llo - lvl)
            :precondition (and (held ?x) (lvl-at ?lhi) (inc ?llo ?lhi))
            :effect (and (not (held ?x)) (not (lvl-at ?lhi)) (lvl-at ?llo)))
          (:action load-cp
            :parameters (?x - item ?llo ?lhi - lvl)
            :precondition (and (stored ?x) (not (held ?x)) (lvl-at ?llo) (inc ?llo ?lhi))
            :effect (and (held ?x) (not (lvl-at ?llo)) (lvl-at ?lhi)))
          (:action combine-goal
            :parameters (?g - goal ?x ?y - item)
            :precondition (and (needs ?g ?x ?y) (held ?x) (held ?y))
            :effect (done ?g)))
    )";

    auto build_prob = [](int num_goals, bool solvable) -> std::string {
        std::ostringstream ss;
        ss << "(define (problem synth-vol-buf-p1) (:domain synth-vol-buf)\n  (:objects ";
        for (int i = 0; i < 2 * num_goals; ++i) ss << "x" << i << " ";
        ss << "- item\n            ";
        for (int g = 0; g < num_goals; ++g) ss << "g" << g << " ";
        ss << "- goal\n            c0 c1 c2 - lvl)\n  (:init\n"
           << "    (lvl-at c0) (is-zero c0) (is-one c1) (is-two c2)\n"
           << "    (inc c0 c1)\n";
        if (solvable) {
            ss << "    (inc c1 c2)\n";
        }
        for (int g = 0; g < num_goals; ++g) {
            ss << "    (needs g" << g << " x" << (2 * g) << " x" << (2 * g + 1) << ")\n";
        }
        ss << "  )\n  (:goal (and";
        for (int g = 0; g < num_goals; ++g) {
            ss << " (done g" << g << ")";
        }
        ss << ")))\n";
        return ss.str();
    };

    // 2a. Solvable 12-goal instance: must detect (held x_i, stored x_i), save, evict, load, solve!
    {
        ResourceGuard guard(15.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, build_prob(12, /*solvable=*/true), guard);

        const auto pairs = v27_agenda_detail::detect_monotonic_checkpoints(task);
        for (int i = 0; i < 24; ++i) {
            const int fh = find_fact(task, "(held x" + std::to_string(i) + ")");
            const int fm = find_fact(task, "(stored x" + std::to_string(i) + ")");
            check(fh >= 0 && fm >= 0, "held/stored facts must exist in grounded task");
            check(has_pair(pairs, fh, fm),
                  "v27 detector must identify (held x_i, stored x_i) checkpoint pair");
        }
        const int f_c0 = find_fact(task, "(lvl-at c0)");
        const int f_c1 = find_fact(task, "(lvl-at c1)");
        const int f_c2 = find_fact(task, "(lvl-at c2)");
        check(!has_source_fact(pairs, f_c0) && !has_source_fact(pairs, f_c1) &&
                  !has_source_fact(pairs, f_c2),
              "capacity level facts must not be paired as checkpoint sources");

        SearchResult res;
        const bool ok = try_agenda(task, guard, res, /*use_v23_goal_order=*/true,
                                   /*use_v24_agenda=*/true, /*use_v26_budget=*/true,
                                   /*use_v27_agenda=*/true);
        check(ok && res.status == SearchStatus::Solved,
              "try_agenda(use_v27_agenda=true) must solve capacity-1 save/load task");
        check(verify_grounded_plan(task, res),
              "capacity-1 save/load plan must pass concrete verify_grounded_plan");

        bool used_save = false;
        bool used_evict = false;
        bool used_load = false;
        for (const auto& step : res.plan) {
            if (step.find("save-cp") == 0ULL) used_save = true;
            if (step.find("evict-item") == 0ULL) used_evict = true;
            if (step.find("load-cp") == 0ULL) used_load = true;
        }
        check(used_save && used_evict && used_load,
              "concrete verified plan must perform save-cp, evict-item, and load-cp");
    }

    // 2b. Unsolvable variant (no c1->c2 load transition => cannot hold both inputs simultaneously):
    //     try_agenda must NEVER declare Solved or corrupt initial_state.
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, build_prob(12, /*solvable=*/false), guard);
        const State orig_init = task.initial_state;
        SearchResult res;
        const bool ok = try_agenda(task, guard, res, true, true, true, /*use_v27_agenda=*/true);
        check(!ok && res.status != SearchStatus::Solved && res.plan.empty(),
              "try_agenda must not falsely solve unsolvable save/load task");
        check(res.status != SearchStatus::Unsolvable,
              "try_agenda must never emit Unsolvable");
        check(task.initial_state == orig_init, "unsolvable failure must preserve initial_state");
    }

    std::cout << "PASS: test_capacity1_volatile_buffer_save_load_chaining\n";
}

// -----------------------------------------------------------------------------
// Test 3: Multi-level volatile checkpoint DAG where v27 chains intermediate
//         checkpoints bottom-up even when NONE of them are top-level goals
// -----------------------------------------------------------------------------
void test_deep_checkpoint_dag_bottom_up_chaining() {
    // Pure STRIPS 3-level binary DAG over a bounded live buffer (capacity 3):
    // - Computing a derived node requires BOTH parents live + 1 free slot (capacity 3).
    // - Only the final 12 root nodes are goals; NONE of the intermediate checkpoints are goals!
    // - In the delete relaxation, ZERO monotonic facts appear in rp_q or rp_ops (except the goal
    //   itself), so v26 finds 0 subgoal candidates; v27 discovers (live(x), saved(x)) pairs and
    //   chains intermediate checkpoints bottom-up!
    Task t;
    constexpr int kNumGoals = 12;
    // Nodes:
    //   0, 1: base leaves (loadable from static base)
    //   2..15: intermediate chain nodes where node k depends on (k-1, k-2)
    //   16..27: 12 final goal nodes (each depends on node 15 and node (k - 16 + 2))
    constexpr int kNumNodes = 28;
    // Fact layout:
    //   0 .. 27: live(i)     (non-monotonic, capacity <= 3)
    //  28 .. 55: saved(i)    (monotonic checkpoint)
    //  56 .. 67: done(g)     (monotonic goals for g = 0..11)
    //  68 .. 71: used(0..3)  (capacity counter)
    const int kLiveBase = 0;
    const int kSavedBase = kNumNodes;
    const int kDoneBase = 2 * kNumNodes;
    const int kCapBase = 2 * kNumNodes + kNumGoals;
    t.num_facts = t.num_base_facts = kCapBase + 4;
    t.initial_state = State(t.num_facts);
    t.initial_state.set(kCapBase + 0); // used(0)
    for (int i = 0; i < t.num_facts; ++i) {
        t.fact_names.push_back("(f" + std::to_string(i) + ")");
    }
    for (int g = 0; g < kNumGoals; ++g) {
        t.goal_pos.push_back(kDoneBase + g);
    }

    // Load base leaves 0, 1 into live buffer (cost 1 slot).
    for (int b = 0; b < 2; ++b) {
        for (int c = 0; c < 3; ++c) {
            add_op(t, "load_base_" + std::to_string(b) + "_c" + std::to_string(c),
                   {kCapBase + c}, {kLiveBase + b}, {kLiveBase + b, kCapBase + c + 1},
                   {kCapBase + c});
        }
    }
    // Compute chain nodes 2..15 from (k-1, k-2), requiring 1 free slot (c -> c+1).
    for (int k = 2; k < 16; ++k) {
        for (int c = 0; c < 3; ++c) {
            add_op(t, "comp_" + std::to_string(k) + "_c" + std::to_string(c),
                   {kLiveBase + (k - 1), kLiveBase + (k - 2), kCapBase + c}, {kLiveBase + k},
                   {kLiveBase + k, kCapBase + c + 1}, {kCapBase + c});
        }
    }
    // Compute final nodes 16..27 from (15, 2 + g) -> live(16 + g), and direct goal achievement.
    for (int g = 0; g < kNumGoals; ++g) {
        const int node = 16 + g;
        const int p1 = 15;
        const int p2 = 2 + g;
        for (int c = 0; c < 3; ++c) {
            add_op(t, "comp_top_" + std::to_string(g) + "_c" + std::to_string(c),
                   {kLiveBase + p1, kLiveBase + p2, kCapBase + c}, {kLiveBase + node},
                   {kLiveBase + node, kCapBase + c + 1}, {kCapBase + c});
        }
        add_op(t, "publish_" + std::to_string(g), {kLiveBase + node}, {}, {kDoneBase + g}, {});
    }
    // Save, evict, and reload for all nodes 0..27.
    for (int k = 0; k < kNumNodes; ++k) {
        add_op(t, "save_" + std::to_string(k), {kLiveBase + k}, {}, {kSavedBase + k}, {});
        for (int c = 0; c < 3; ++c) {
            add_op(t, "evict_" + std::to_string(k) + "_c" + std::to_string(c + 1),
                   {kLiveBase + k, kCapBase + c + 1}, {}, {kCapBase + c},
                   {kLiveBase + k, kCapBase + c + 1});
            add_op(t, "reload_" + std::to_string(k) + "_c" + std::to_string(c),
                   {kSavedBase + k, kCapBase + c}, {kLiveBase + k},
                   {kLiveBase + k, kCapBase + c + 1}, {kCapBase + c});
        }
    }

    const auto pairs = v27_agenda_detail::detect_monotonic_checkpoints(t);
    for (int k = 0; k < kNumNodes; ++k) {
        check(has_pair(pairs, kLiveBase + k, kSavedBase + k),
              "DAG detector must find (live(k), saved(k))");
    }

    // With use_v27_agenda = true: bottom-up checkpoint chaining solves the entire 16-deep DAG!
    {
        ResourceGuard guard(15.0, fixture_memory_mb(512));
        SearchResult res_on;
        const bool ok_on = try_agenda(t, guard, res_on, true, true, true, /*use_v27_agenda=*/true);
        check(ok_on && res_on.status == SearchStatus::Solved,
              "v27 checkpoint chaining must solve deep non-goal-checkpoint DAG");
        check(verify_grounded_plan(t, res_on),
              "deep DAG v27 plan must pass concrete verify_grounded_plan");
        bool used_save = false, used_evict = false, used_reload = false;
        for (const auto& step : res_on.plan) {
            if (step.find("save_") == 0ULL) used_save = true;
            if (step.find("evict_") == 0ULL) used_evict = true;
            if (step.find("reload_") == 0ULL) used_reload = true;
        }
        check(used_save && used_evict && used_reload,
              "deep DAG v27 plan must execute save, evict, and reload transitions");
    }

    // With use_v27_agenda = false (toggle-off parity): without save/load checkpoint detection,
    // rp_q has 0 monotonic intermediate facts so v26 fails cleanly without publishing a partial plan.
    {
        ResourceGuard guard(15.0, fixture_memory_mb(512));
        const State orig = t.initial_state;
        SearchResult res_off;
        const bool ok_off = try_agenda(t, guard, res_off, true, true, true, /*use_v27_agenda=*/false);
        check(!ok_off && res_off.plan.empty() && res_off.plan_cost == 0.0,
              "v26 toggle-off must fail cleanly on deep non-goal-checkpoint DAG");
        check(t.initial_state == orig, "v26 toggle-off must preserve initial_state");
    }

    std::cout << "PASS: test_deep_checkpoint_dag_bottom_up_chaining\n";
}

// -----------------------------------------------------------------------------
// Test 4: Budget invariants (ops > 30k cliff removal, stall_cap >= 2.5 * depth0,
//         250k op cap, 256 MiB / 10% memory gate) + toggle-off parity
// -----------------------------------------------------------------------------
void test_budget_invariants_ops_over_30k_and_toggle_off_parity() {
    // 4a. Deterministic formula verification across op counts, time limits, and memory limits.
    for (std::size_t ops : {5000ULL, 30000ULL, 35000ULL, 180000ULL, 250000ULL}) {
        for (int achieved : {0, 1, 5}) {
            const auto b_on = v27_agenda_detail::inspect_budget(
                ops, 1800.0, 8192ULL, achieved, /*monotonic_enabled=*/true,
                /*use_v24_agenda=*/true, /*use_v26_budget=*/true, /*use_v27_agenda=*/true);
            check(b_on.stall_cap >= 2.5 * b_on.depth0_goal_sec - 1e-9,
                  "v27 must maintain stall_cap >= 2.5 * depth0_goal_sec");
            check(near_eq(b_on.depth0_goal_sec, achieved > 0 ? 2.0 : 1.2),
                  "v27 depth0_goal_sec must have zero cliff across ops > 30k");
            check(near_eq(b_on.stall_cap, achieved > 0 ? 5.0 : 3.0),
                  "v27 stall_cap must have zero cliff across ops > 30k");
            check(near_eq(b_on.dyn_cap, 60.0), "v27 dyn_cap at 1800s must be 60.0s");
            check(near_eq(b_on.hard_dl_span, 65.0), "v27 hard_dl_span at 1800s must be 65.0s");
            check(b_on.mono_op_cap == 250000ULL, "v27 mono_op_cap must be 250,000");
            check(b_on.max_agenda_bytes == (256ULL << 20),
                  "v27 max_agenda_bytes at 8 GiB must be 256 MiB");
            if (achieved > 0) {
                check(near_eq(b_on.v26_stall_grace, b_on.stall_cap),
                      "v27 v26_stall_grace must match stall_cap when monotonic progress made");
            }
        }
    }

    // Verify medium (<= 120s) and large (> 120s) time windows and memory-limit scaling.
    {
        const auto b_short = v27_agenda_detail::inspect_budget(
            50000ULL, 60.0, 2048ULL, 1, true, true, true, /*use_v27_agenda=*/true);
        check(near_eq(b_short.dyn_cap, 16.0), "v27 dyn_cap at 60s must be min(16, 0.30*60)=16");
        check(near_eq(b_short.hard_dl_span, 20.0),
              "v27 hard_dl_span at 60s must be min(20, 0.38*60)=20");
        check(b_short.max_agenda_bytes == ((2048ULL << 20) / 10ULL),
              "v27 max_agenda_bytes at 2 GiB must be 10% of limit");

        const auto b_unlim = v27_agenda_detail::inspect_budget(
            50000ULL, 300.0, 0ULL, 1, true, true, true, /*use_v27_agenda=*/true);
        check(b_unlim.max_agenda_bytes == (256ULL << 20),
              "v27 max_agenda_bytes with memory_limit_mb=0 must be 256 MiB");
        check(near_eq(b_unlim.dyn_cap, 45.0), "v27 dyn_cap at 300s must be 0.15*300=45");
        check(near_eq(b_unlim.hard_dl_span, 60.0), "v27 hard_dl_span at 300s must be 0.20*300=60");

        // Non-monotonic task must keep v26 2.0s stall grace even with use_v27_agenda=true.
        const auto b_nm = v27_agenda_detail::inspect_budget(
            50000ULL, 1800.0, 8192ULL, 1, /*monotonic_enabled=*/false, true, true, true);
        check(near_eq(b_nm.v26_stall_grace, 2.0),
              "non-monotonic task must preserve 2.0s v26_stall_grace");
    }

    // Verify exact v0.26 toggle-off parity when use_v27_agenda = false.
    {
        const auto b_le30k = v27_agenda_detail::inspect_budget(
            20000ULL, 1800.0, 8192ULL, 1, true, true, true, /*use_v27_agenda=*/false);
        check(near_eq(b_le30k.depth0_goal_sec, 0.95), "v26 <=30k depth0_goal_sec=0.95");
        check(near_eq(b_le30k.stall_cap, 1.45), "v26 <=30k stall_cap=1.45");
        check(near_eq(b_le30k.dyn_cap, 12.0), "v26 dyn_cap=12.0");
        check(near_eq(b_le30k.hard_dl_span, 16.0), "v26 hard_dl_span=16.0");
        check(near_eq(b_le30k.v26_stall_grace, 2.0), "v26 stall_grace=2.0");
        check(b_le30k.max_agenda_bytes == (128ULL << 20), "v26 max_agenda_bytes=128 MiB");
        check(b_le30k.mono_op_cap == 150000ULL, "v26 mono_op_cap=150,000");

        const auto b_gt30k = v27_agenda_detail::inspect_budget(
            35000ULL, 1800.0, 8192ULL, 1, true, true, true, /*use_v27_agenda=*/false);
        check(near_eq(b_gt30k.depth0_goal_sec, 0.60), "v26 >30k cliff depth0_goal_sec=0.60");
        check(near_eq(b_gt30k.stall_cap, 0.80), "v26 >30k cliff stall_cap=0.80");

        const auto b_init = v27_agenda_detail::inspect_budget(
            5000ULL, 60.0, 8192ULL, 0, true, true, true, /*use_v27_agenda=*/false);
        check(near_eq(b_init.total_cap, 0.80), "v26 initial total_cap=0.80");
    }

    // 4b. End-to-end synthetic task with > 30,000 operators (32,100 ops) and monotonic goals
    //     including a save/evict/load checkpoint goal + deferred ordering.
    {
        Task t;
        // Facts:
        //   0, 1: held(a), held(b)
        //   2, 3: saved(a), saved(b)
        //   4..15: goals g0..g11 (monotonic)
        //   16, 17, 18: cap0, cap1, cap2
        //   19: s1_a, 20: s1_b
        //   21: dead_pre (never true -> pads operator count past 30k without polluting search)
        t.num_facts = t.num_base_facts = 22;
        t.initial_state = State(t.num_facts);
        t.initial_state.set(16); // cap0
        for (int i = 0; i < t.num_facts; ++i) {
            t.fact_names.push_back("(h" + std::to_string(i) + ")");
        }
        for (int g = 0; g < 12; ++g) {
            t.goal_pos.push_back(4 + g);
        }

        // Goal g0 (fact 4) requires both held(a) and held(b) via capacity-1 compute buffer.
        add_op(t, "start_a", {16}, {0}, {19, 17}, {16});
        add_op(t, "fin_a", {19, 17}, {}, {0, 17}, {19});
        add_op(t, "start_b", {16}, {1}, {20, 17}, {16});
        add_op(t, "fin_b", {20, 17}, {}, {1, 17}, {20});
        add_op(t, "save_a", {0}, {}, {2}, {});
        add_op(t, "save_b", {1}, {}, {3}, {});
        add_op(t, "evict_a_1", {0, 17}, {}, {16}, {0, 17});
        add_op(t, "evict_a_2", {0, 18}, {}, {17}, {0, 18});
        add_op(t, "evict_b_1", {1, 17}, {}, {16}, {1, 17});
        add_op(t, "evict_b_2", {1, 18}, {}, {17}, {1, 18});
        add_op(t, "load_a_0", {2, 16}, {0}, {0, 17}, {16});
        add_op(t, "load_a_1", {2, 17}, {0}, {0, 18}, {17});
        add_op(t, "load_b_0", {3, 16}, {1}, {1, 17}, {16});
        add_op(t, "load_b_1", {3, 17}, {1}, {1, 18}, {17});
        add_op(t, "combine_g0", {0, 1}, {}, {4}, {});
        // Goals g1..g11 (facts 5..15) depend on g0 being achieved first.
        for (int g = 1; g < 12; ++g) {
            add_op(t, "emit_g" + std::to_string(g), {4}, {}, {4 + g}, {});
        }
        // Pad with 32,000 domain-independent unreachable operators to exceed the 30,000-op cliff.
        t.operators.reserve(32050);
        t.op_name_pool.reserve(32050 * 12);
        for (int k = 0; k < 32000; ++k) {
            add_op(t, "pad_" + std::to_string(k), {21}, {}, {4 + (k % 12)}, {});
        }
        check(t.operators.size() > 30000ULL, "synthetic >30k operator task constructed");

        ResourceGuard guard(20.0, fixture_memory_mb(1024));
        SearchResult res;
        const bool ok = try_agenda(t, guard, res, true, true, true, /*use_v27_agenda=*/true);
        check(ok && res.status == SearchStatus::Solved,
              "v27 agenda must solve >30k-operator monotonic checkpoint task");
        check(verify_grounded_plan(t, res),
              ">30k-operator v27 plan must pass concrete verify_grounded_plan");
    }

    // 4c. End-to-end >150k (<= 250k) operator monotonic task verifying raised 250k eligibility.
    {
        Task t;
        // 0..11 = monotonic goals, 12 = blocker (never true), 13 = token (volatile, needs neg_pre bypass)
        t.num_facts = t.num_base_facts = 15;
        t.initial_state = State(t.num_facts);
        t.initial_state.set(13); // blocker initially true -> forces monotonic fallback!
        for (int i = 0; i < t.num_facts; ++i) {
            t.fact_names.push_back("(m" + std::to_string(i) + ")");
        }
        for (int g = 0; g < 12; ++g) {
            t.goal_pos.push_back(g);
            add_op(t, "achieve_" + std::to_string(g), {}, {13}, {g}, {});
        }
        add_op(t, "clear_blocker", {13}, {}, {14}, {13});
        t.operators.reserve(160100);
        t.op_name_pool.reserve(160100 * 10);
        for (int k = 0; k < 160000; ++k) {
            add_op(t, "p" + std::to_string(k), {12}, {}, {k % 12}, {});
        }
        check(t.operators.size() > 150000ULL && t.operators.size() <= 250000ULL,
              "task in (150k, 250k] operator eligibility band");

        // With use_v27_agenda = false (v26 cap = 150k): monotonic fallback is disabled, so neg_pre
        // blocker stalls greedy agenda and try_agenda cleanly returns false!
        {
            ResourceGuard guard(15.0, fixture_memory_mb(2048));
            SearchResult res_off;
            const bool ok_off = try_agenda(t, guard, res_off, true, true, true,
                                           /*use_v27_agenda=*/false);
            check(!ok_off && res_off.plan.empty(),
                  "v26 toggle-off must keep 150k monotonic fallback cap");
        }
        // With use_v27_agenda = true (v27 cap = 250k): monotonic fallback activates and solves!
        {
            ResourceGuard guard(15.0, fixture_memory_mb(2048));
            SearchResult res_on;
            const bool ok_on = try_agenda(t, guard, res_on, true, true, true,
                                          /*use_v27_agenda=*/true);
            check(ok_on && res_on.status == SearchStatus::Solved,
                  "v27 250k eligibility must solve 160k-operator monotonic task");
            check(verify_grounded_plan(t, res_on),
                  "160k-operator v27 plan must pass concrete verify_grounded_plan");
        }
    }

    std::cout << "PASS: test_budget_invariants_ops_over_30k_and_toggle_off_parity\n";
}

// -----------------------------------------------------------------------------
// Test 5: Non-monotonic task safety & toggle-off parity
// -----------------------------------------------------------------------------
void test_non_monotonic_task_safety_and_parity() {
    // 5a. Solvable non-monotonic 12-goal task (operators delete previously achieved goals unless
    //     serialized properly): v27 and v26 must both solve validly with identical cost.
    {
        Task t;
        // 0..11 = goals, 12 = token
        t.num_facts = t.num_base_facts = 13;
        t.initial_state = State(t.num_facts);
        for (int i = 0; i < t.num_facts; ++i) {
            t.fact_names.push_back("(n" + std::to_string(i) + ")");
        }
        add_op(t, "replenish", {}, {}, {12}, {}, 1.0);
        for (int i = 0; i < 12; ++i) {
            t.goal_pos.push_back(i);
            std::vector<int> dels = {12};
            // Make goal 0 non-monotonic (deleted by a resetting action on fact 12).
            if (i == 11) {
                add_op(t, "reset_g0", {0}, {}, {12}, {0}, 1.0);
            }
            add_op(t, "deliver_" + std::to_string(i), {12}, {}, {i}, std::move(dels), 2.0);
        }
        check(v27_agenda_detail::detect_monotonic_checkpoints(t).empty(),
              "non-monotonic task must not trigger checkpoint detection");

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        SearchResult res_on, res_off;
        const bool ok_on = try_agenda(t, guard, res_on, true, true, true, /*use_v27_agenda=*/true);
        const bool ok_off = try_agenda(t, guard, res_off, true, true, true, /*use_v27_agenda=*/false);
        check(ok_on && ok_off, "both v27 and v26 must solve non-monotonic delivery task");
        check(verify_grounded_plan(t, res_on) && verify_grounded_plan(t, res_off),
              "both plans must pass concrete verification");
        check(near_eq(res_on.plan_cost, res_off.plan_cost),
              "v27 must preserve exact plan cost parity on non-monotonic tasks");
    }

    // 5b. Blocked non-monotonic >30k-op task: must abort cleanly without publishing partial prefix
    //     or corrupting initial_state.
    {
        Task t;
        t.num_facts = t.num_base_facts = 16;
        t.initial_state = State(t.num_facts);
        t.initial_state.set(13); // permanent blocker
        for (int i = 0; i < t.num_facts; ++i) {
            t.fact_names.push_back("(b" + std::to_string(i) + ")");
        }
        add_op(t, "tok", {}, {}, {12}, {});
        for (int i = 0; i < 12; ++i) {
            t.goal_pos.push_back(i);
            std::vector<int> neg_pre;
            if (i == 11) neg_pre.push_back(13);
            add_op(t, "go_" + std::to_string(i), {12}, std::move(neg_pre), {i}, {12});
        }
        add_op(t, "undo_g0", {0}, {}, {}, {0}); // makes task non-monotonic
        t.operators.reserve(31050);
        t.op_name_pool.reserve(31050 * 10);
        for (int k = 0; k < 31000; ++k) {
            std::string nm = "u";
            nm += std::to_string(k);
            add_op(t, nm, {15}, {}, {k % 12}, {});
        }
        const State orig = t.initial_state;
        ResourceGuard guard(10.0, fixture_memory_mb(1024));
        SearchResult res_on, res_off;
        const bool ok_on = try_agenda(t, guard, res_on, true, true, true, /*use_v27_agenda=*/true);
        const bool ok_off = try_agenda(t, guard, res_off, true, true, true, /*use_v27_agenda=*/false);
        check(!ok_on && !ok_off, "blocked non-monotonic task must fail cleanly");
        check(res_on.plan.empty() && res_on.plan_cost == 0.0 &&
                  res_on.status == SearchStatus::ResourceLimit,
              "failed v27 agenda must leave result clean and never emit Unsolvable");
        check(t.initial_state == orig, "failed v27 agenda must preserve initial_state");
    }

    std::cout << "PASS: test_non_monotonic_task_safety_and_parity\n";
}

} // namespace

int main() {
    test_checkpoint_detection_and_counter_filtering();
    test_capacity1_volatile_buffer_save_load_chaining();
    test_deep_checkpoint_dag_bottom_up_chaining();
    test_budget_invariants_ops_over_30k_and_toggle_off_parity();
    test_non_monotonic_task_safety_and_parity();
    std::cout << "All v0.27 agenda tests passed\n";
    return 0;
}
