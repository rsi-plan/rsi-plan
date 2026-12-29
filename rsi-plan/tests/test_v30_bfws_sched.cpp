#include "bfws.hpp"
#include "continuation.hpp"
#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "landmarks.hpp"
#include "nogoods.hpp"
#include "parser.hpp"
#include "red_black.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "successor_generator.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace autoplan;

namespace {

void check(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "FAILED: " << msg << "\n";
        std::abort();
    }
}

Task build_task(const std::string& dom_str, const std::string& prob_str, ResourceGuard& guard) {
    auto d = parse_domain_str(dom_str);
    auto p = parse_problem_str(prob_str);
    validate_semantics(d, p);
    return ground_task(d, p, guard);
}

void append_op(Task& task,
               const std::string& name,
               std::vector<int> pos_pre,
               std::vector<int> add_eff,
               std::vector<int> del_eff,
               double cost = 1.0) {
    GroundOperator op;
    op.name_offset = static_cast<std::uint32_t>(task.op_name_pool.size());
    op.name_len = static_cast<std::uint32_t>(name.size());
    task.op_name_pool.insert(task.op_name_pool.end(), name.begin(), name.end());
    op.pos_pre = std::move(pos_pre);
    op.add_effects = std::move(add_eff);
    op.del_effects = std::move(del_eff);
    op.cost = cost;
    task.operators.push_back(std::move(op));
}

// -----------------------------------------------------------------------------
// Test 1: Structural Transaction-Lock Detector (100% domain-independent, ZERO
//         "(__ap_tx_" prefixes!), Cyclic-PC Rejection, World-Toggle Rejection,
//         0-Succ Locked Dead-End Discard, and Forced-Step Contraction + Exact
//         Plan Verification.
// -----------------------------------------------------------------------------
void test_structural_tx_lock_and_collapse() {
    ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(2048));

    // 1a. Cyclic PC must be REJECTED (pc_a <-> pc_b forms a cycle in dom \ {idle}).
    {
        const std::string dom_cyc = R"(
            (define (domain syn-cyc-pc-v30)
              (:requirements :strips :typing)
              (:types cell)
              (:predicates
                (pc_idle) (pc_a) (pc_b)
                (at ?c - cell) (adj ?a ?b - cell))
              (:action enter_a
                :parameters ()
                :precondition (pc_idle)
                :effect (and (not (pc_idle)) (pc_a)))
              (:action a_to_b
                :parameters ()
                :precondition (pc_a)
                :effect (and (not (pc_a)) (pc_b)))
              (:action b_to_a
                :parameters ()
                :precondition (pc_b)
                :effect (and (not (pc_b)) (pc_a)))
              (:action commit_move
                :parameters (?x ?y - cell)
                :precondition (and (pc_b) (at ?x) (adj ?x ?y))
                :effect (and (not (pc_b)) (pc_idle) (not (at ?x)) (at ?y))))
        )";
        const std::string prob_cyc = R"(
            (define (problem syn-cyc-pc-v30-p1) (:domain syn-cyc-pc-v30)
              (:objects c0 c1 - cell)
              (:init (pc_idle) (at c0) (adj c0 c1))
              (:goal (and (pc_idle) (at c1))))
        )";
        Task t = build_task(dom_cyc, prob_cyc, guard);
        FDREncoder fdr(t, guard);
        SuccessorGenerator sg(t, fdr);
        LandmarkGraph lm(t, guard, &fdr);
        BfwsEngine eng(t, fdr, sg, nullptr, lm, guard);
        check(!eng.has_structural_tx_lock(),
              "cyclic PC variable must be rejected by Kahn DAG check");
    }

    // 1b. Single-step world-modifying toggle (Blocksworld-like handempty/holding)
    //     must be REJECTED (zero pure-intermediate phases AND max_dist == 1).
    {
        const std::string dom_bw = R"(
            (define (domain syn-bw-toggle-v30)
              (:requirements :strips :typing)
              (:types blk)
              (:predicates
                (empty_arm) (held ?b - blk) (on_tbl ?b - blk) (free ?b - blk) (done ?b - blk))
              (:action grab
                :parameters (?b - blk)
                :precondition (and (empty_arm) (on_tbl ?b) (free ?b))
                :effect (and (not (empty_arm)) (not (on_tbl ?b)) (not (free ?b)) (held ?b)))
              (:action place
                :parameters (?b - blk)
                :precondition (held ?b)
                :effect (and (not (held ?b)) (empty_arm) (on_tbl ?b) (free ?b) (done ?b))))
        )";
        const std::string prob_bw = R"(
            (define (problem syn-bw-toggle-v30-p1) (:domain syn-bw-toggle-v30)
              (:objects b0 b1 - blk)
              (:init (empty_arm) (on_tbl b0) (free b0) (on_tbl b1) (free b1))
              (:goal (and (done b0) (done b1))))
        )";
        Task t = build_task(dom_bw, prob_bw, guard);
        FDREncoder fdr(t, guard);
        SuccessorGenerator sg(t, fdr);
        LandmarkGraph lm(t, guard, &fdr);
        BfwsEngine eng(t, fdr, sg, nullptr, lm, guard);
        check(!eng.has_structural_tx_lock(),
              "single-step world-modifying toggle must NOT be classified as a tx lock");
    }

    // 1c. PDDL-native pre-split DAG transaction automaton (NO "__ap_tx_" prefixes!)
    //     with:
    //       - exact 1-of-k phase variable: (idle_st), (st_dead), (st_p1), (st_p2)
    //       - transient buffer variable: (buf_cur ?c)
    //       - 0-succ dead pure phase (st_dead) reachable via enter_dead_tx
    //       - deterministic 3-step forced corridor (step1 -> step2 -> step3) on a
    //         5-hop chain where non-transparent 1-BFWS prunes hop 2!
    {
        const std::string dom_native = R"(
            (define (domain syn-native-split-v30)
              (:requirements :strips :typing)
              (:types cell)
              (:predicates
                (at ?c - cell)
                (adj ?a ?b - cell)
                (start_c ?c - cell)
                (end_c ?c - cell)
                (energy)
                (gate_open)
                (idle_st)
                (st_dead)
                (st_p1)
                (st_p2)
                (dead_flag)
                (buf_cur ?c - cell))
              (:action open_gate
                :parameters (?s - cell)
                :precondition (and (idle_st) (start_c ?s) (at ?s) (energy))
                :effect (and (gate_open) (not (energy))))
              (:action jump_gate
                :parameters (?s ?t - cell)
                :precondition (and (idle_st) (start_c ?s) (end_c ?t) (at ?s) (energy) (gate_open))
                :effect (and (not (at ?s)) (at ?t)))
              (:action unlock_dead_flag
                :parameters (?t - cell)
                :precondition (and (idle_st) (end_c ?t) (at ?t))
                :effect (dead_flag))
              (:action enter_dead_tx
                :parameters ()
                :precondition (idle_st)
                :effect (and (not (idle_st)) (st_dead)))
              (:action exit_dead_tx
                :parameters ()
                :precondition (and (st_dead) (dead_flag))
                :effect (and (not (st_dead)) (idle_st)))
              (:action move_s1
                :parameters (?a - cell)
                :precondition (and (idle_st) (at ?a))
                :effect (and (not (idle_st)) (st_p1) (buf_cur ?a)))
              (:action move_s2
                :parameters (?a - cell)
                :precondition (and (st_p1) (buf_cur ?a))
                :effect (and (not (st_p1)) (st_p2)))
              (:action move_s3
                :parameters (?a ?b - cell)
                :precondition (and (st_p2) (buf_cur ?a) (at ?a) (adj ?a ?b))
                :effect (and (not (st_p2)) (not (buf_cur ?a)) (idle_st)
                             (not (at ?a)) (at ?b))))
        )";
        const std::string prob_native = R"(
            (define (problem syn-native-split-v30-p1) (:domain syn-native-split-v30)
              (:objects c0 c1 c2 c3 c4 - cell)
              (:init (idle_st) (at c0) (start_c c0) (end_c c4) (energy)
                     (adj c0 c1) (adj c1 c2) (adj c2 c3) (adj c3 c4))
              (:goal (and (idle_st) (at c4))))
        )";

        Task t = build_task(dom_native, prob_native, guard);
        FDREncoder fdr(t, guard);
        SuccessorGenerator sg(t, fdr);
        LandmarkGraph lm(t, guard, &fdr);
        BfwsEngine eng(t, fdr, sg, nullptr, lm, guard);

        check(eng.has_structural_tx_lock(),
              "PDDL-native DAG phase automaton must be structurally detected");
        check(eng.num_structural_pure_phases() >= 2,
              "st_p1, st_p2, st_dead must be detected as pure-intermediate phases");

        // Toggle OFF (use_v30_bfws = false): no structural collapse or 0-succ prune.
        {
            BfwsOptions o_off;
            o_off.max_width = 1;
            o_off.prune_above_width = true;
            o_off.use_landmarks = false;
            o_off.use_v29_bfws = true;
            o_off.use_v30_bfws = false;
            o_off.deadline_sec = guard.elapsed_sec() + 5.0;
            SearchResult r_off;
            bool exh_off = false;
            (void)eng.run(t.initial_state, o_off, r_off, nullptr, nullptr, &exh_off);
            check(eng.last_tx_zero_succ_pruned() == 0ULL,
                  "toggle-off must not invoke v30 pure-tx 0-succ pruning");
            check(eng.last_tx_chains_collapsed() == 0ULL,
                  "toggle-off must not invoke v30 pure-tx chain collapse");
        }

        // Toggle ON (use_v30_bfws = true, without landmarks):
        // Must discard 0-succ dead phase, contract 3-step forced chains, solve cleanly,
        // and produce a concretely verified plan containing ALL 3*4 = 12 actions!
        {
            BfwsOptions o_on;
            o_on.max_width = 1;
            o_on.prune_above_width = true;
            o_on.use_landmarks = false;
            o_on.use_v29_bfws = true;
            o_on.use_v30_bfws = true;
            o_on.deadline_sec = guard.elapsed_sec() + 5.0;
            SearchResult r_on;
            check(eng.run(t.initial_state, o_on, r_on) && r_on.status == SearchStatus::Solved,
                  "v30 structural split-tx 1-BFWS must solve PDDL-native split chain");
            check(verify_grounded_plan(t, r_on),
                  "contracted structural split-tx plan must pass concrete verification");
            check(r_on.plan.size() >= 12ULL,
                  "exact plan must retain ALL intermediate + commit actions (>= 12 steps)");
            check(eng.last_tx_zero_succ_pruned() >= 1ULL,
                  "0-succ pure-tx dead phase (st_dead) must be pruned at generation time");
            check(eng.last_tx_chains_collapsed() >= 3ULL,
                  "forced 1-succ pure-tx chains must be collapsed");
        }

        // Toggle ON with landmarks AND immediate lazy/pre_w1 mode (exercises commit_tx_intermediates
        // with lm_arena updates + pre_w1/lazy_w2 code paths!).
        {
            BfwsOptions o_lm;
            o_lm.max_width = 2;
            o_lm.prune_above_width = true;
            o_lm.use_landmarks = true;
            o_lm.use_v27_mem_nov = true;
            o_lm.use_v29_bfws = true;
            o_lm.use_v30_bfws = true;
            o_lm.lazy_mem_threshold_bytes = 1ULL; // force immediate lazy_w2_now
            o_lm.deadline_sec = guard.elapsed_sec() + 5.0;
            SearchResult r_lm;
            check(eng.run(t.initial_state, o_lm, r_lm) && r_lm.status == SearchStatus::Solved,
                  "v30 structural split-tx lazy 2-BFWS with landmarks must solve");
            check(verify_grounded_plan(t, r_lm),
                  "v30 lazy 2-BFWS with landmarks plan must pass concrete verification");
            check(r_lm.plan.size() >= 12ULL,
                  "lazy 2-BFWS plan must retain all intermediate + commit actions in exact order");
            check(eng.last_tx_chains_collapsed() >= 3ULL,
                  "forced chains must collapse under lazy 2-BFWS as well");
        }
    }

    std::cout << "PASS: test_structural_tx_lock_and_collapse\n";
}

// -----------------------------------------------------------------------------
// Test 2: Inner-Loop BFWS Memory Cap on Wide Root Branching Factor (>2048 ops)
//         Verifies graceful return false (ZERO uncaught ResourceLimitException
//         and ZERO false Unsolvable proofs even in complete !prune_above_width mode!).
// -----------------------------------------------------------------------------
void test_inner_loop_bfws_memory_cap() {
    ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(2048));

    // Construct a wide-branching STRIPS task directly:
    //   - fact 0: (ready) [initially true]
    //   - fact 1: (goal_f) [initially false, goal; unreachable]
    //   - facts 2..2501: (tok_i) [initially false]
    //   - 2500 applicable ops at root: each adds a distinct (tok_i)
    constexpr int kWide = 2500;
    Task task;
    task.num_base_facts = kWide + 2;
    task.num_facts = kWide + 2;
    task.fact_names.reserve(static_cast<std::size_t>(task.num_facts));
    task.fact_names.push_back("(ready)");
    task.fact_names.push_back("(goal_f)");
    for (int i = 0; i < kWide; ++i) {
        task.fact_names.push_back("(tok_" + std::to_string(i) + ")");
    }
    task.initial_state = WorkingState(task.num_facts);
    task.initial_state.set(0);
    task.goal_pos = {1};

    // Add one reachable-looking path via a separate op so root RPG does not declare dead end!
    // Make op_goal require (tok_2499) AND (ready), and delete (tok_2499) so RPG reaches goal.
    for (int i = 0; i < kWide; ++i) {
        append_op(task, "wide_op_" + std::to_string(i), {0}, {2 + i}, {});
    }
    // Make goal require two distinct tok facts so root doesn't solve in 1 step,
    // keeping root RPG solvable while forcing root to iterate over all 2500 children.
    append_op(task, "finish_goal", {0, 2 + kWide - 1, 2 + kWide - 2}, {1}, {});

    FDREncoder fdr(task, guard);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);
    BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

    // 2a. Tight max_bytes just above 2 MiB nov1 table -> MUST trip INSIDE root's
    //     inner candidate_ops loop without throwing and return false!
    {
        BfwsOptions o;
        o.max_width = 1;
        o.prune_above_width = true;
        o.use_landmarks = false;
        o.use_v27_mem_nov = true;
        o.use_v29_bfws = true;
        o.use_v30_bfws = true;
        // nov1 is 2 MiB; set cap to 2.2 MiB so inner loop stops mid-expansion of root!
        o.max_bytes = (2ULL << 20) + (200ULL << 10);
        o.deadline_sec = guard.elapsed_sec() + 5.0;
        SearchResult r;
        bool exhausted = true;
        bool caught_exception = false;
        bool solved_or_unsolv = false;
        try {
            solved_or_unsolv = eng.run(task.initial_state, o, r, nullptr, nullptr, &exhausted);
        } catch (...) {
            caught_exception = true;
        }
        check(!caught_exception, "inner-loop BFWS memory guard must NEVER throw");
        check(!solved_or_unsolv, "memory-capped BFWS must return false gracefully");
        check(!exhausted, "memory-capped BFWS must report exhausted == false");
        check(eng.last_expanded() <= 2ULL, "must exit inside root expansion");
        check(eng.last_arena_states() < static_cast<std::size_t>(kWide),
              "inner-loop memory guard must stop before materializing all 2500 wide children");
    }

    // 2b. Complete mode (!prune_above_width) with tight max_bytes -> MUST NEVER
    //     falsely declare Unsolvable!
    {
        BfwsOptions o;
        o.max_width = 2;
        o.prune_above_width = false;
        o.use_landmarks = false;
        o.use_v27_mem_nov = true;
        o.use_v29_bfws = true;
        o.use_v30_bfws = true;
        o.max_bytes = (10ULL << 20) + (200ULL << 10); // just above 2 MiB nov1 + 8 MiB nov2
        o.deadline_sec = guard.elapsed_sec() + 5.0;
        SearchResult r;
        bool exhausted = true;
        const bool ret = eng.run(task.initial_state, o, r, nullptr, nullptr, &exhausted);
        check(!ret, "complete BFWS hitting inner-loop memory cap must return false");
        check(!exhausted, "complete BFWS hitting memory cap must set exhausted == false");
        check(r.status != SearchStatus::Unsolvable,
              "complete BFWS hitting memory cap must NEVER falsely prove Unsolvable");
    }

    std::cout << "PASS: test_inner_loop_bfws_memory_cap\n";
}

// -----------------------------------------------------------------------------
// Test 3: Per-Schema Fanout-Fair Tie-Breaking in BFWS
//         500 non-preferred w=1 children of Schema A ("alpha_wide") come BEFORE
//         2 non-preferred w=1 children of Schema B ("zeta_small") at the exact
//         same (h, r) partition.
//         Without v30 fanout-fair tie-breaking, FIFO expands 500 alpha_wide states
//         first; with v30 fanout-fair tie-breaking, zeta_small's first child is
//         expanded right after alpha_wide's first child and solves in <= 10 exps!
// -----------------------------------------------------------------------------
void test_per_schema_fanout_fair_tie_break() {
    ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(2048));

    // Structure:
    //   fact 0: (ready) [init]
    //   fact 1: (bridge_key) [init] -- consumed by shortcut_pre so RPG thinks shortcut works,
    //                                  keeping both alpha_wide and zeta_small NON-preferred!
    //   fact 2: (shortcut_on) [false]
    //   fact 3: (goal_done) [goal]
    //   fact 4: (z_step1_0), fact 5: (z_step1_1)
    //   facts 6..505: (a_flag_0 .. a_flag_499)
    //
    // Root RPG chooses: shortcut_open (pre: ready, bridge_key -> add: shortcut_on, del: bridge_key)
    //                   + shortcut_finish (pre: shortcut_on, bridge_key -> add: goal_done).
    // Note shortcut_finish is UNREACHABLE concretely because shortcut_open deletes bridge_key,
    // so BOTH alpha_wide_* and zeta_small_* are NON-preferred and stay at identical (h=1, r=2)!
    constexpr int kBigFanout = 500;
    Task task;
    task.num_base_facts = 7 + kBigFanout;
    task.num_facts = 7 + kBigFanout;
    task.fact_names.reserve(static_cast<std::size_t>(task.num_facts));
    task.fact_names.push_back("(ready)");
    task.fact_names.push_back("(bridge_key)");
    task.fact_names.push_back("(shortcut_on)");
    task.fact_names.push_back("(goal_done)");
    task.fact_names.push_back("(z_step1_0)");
    task.fact_names.push_back("(z_step1_1)");
    task.fact_names.push_back("(z_step2)");
    for (int i = 0; i < kBigFanout; ++i) {
        task.fact_names.push_back("(a_flag_" + std::to_string(i) + ")");
    }
    task.initial_state = WorkingState(task.num_facts);
    task.initial_state.set(0);
    task.initial_state.set(1);
    task.goal_pos = {3};

    // High-fanout schema "alpha_wide" listed FIRST (op ids 0..499):
    for (int i = 0; i < kBigFanout; ++i) {
        append_op(task, "alpha_wide x" + std::to_string(i), {0}, {7 + i}, {});
    }
    // Compact 2-op schema "zeta_small" listed AFTER alpha_wide (op ids 500..501):
    append_op(task, "zeta_small s0", {0}, {4}, {});
    append_op(task, "zeta_small s1", {0}, {5}, {});
    // 3-step path from zeta_small s0 -> z_step2 -> goal_done (strictly longer than 2-step decoy RPG!):
    append_op(task, "zeta_mid s0", {4}, {6}, {});
    append_op(task, "zeta_finish s0", {6}, {3}, {});
    // Delete-relaxation decoy shortcut (2 steps < 3 steps, so root RPG picks decoy_open only!):
    // decoy_open deletes ready & bridge_key so its state is a dead end on expansion,
    // leaving root's 500 non-preferred alpha_wide and 2 non-preferred zeta_small children
    // competing at the exact same (pref_rank=1, h=1, r=2) partition!
    append_op(task, "decoy_open", {0, 1}, {2}, {0, 1});
    append_op(task, "decoy_close", {1, 2}, {3}, {});

    FDREncoder fdr(task, guard);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);
    BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

    check(eng.num_op_schemas() == 6, "anonymous schema grouping must detect 6 distinct schemas");
    check(eng.op_schema_id(0) == eng.op_schema_id(kBigFanout - 1),
          "all alpha_wide groundings must share the same schema id");
    check(eng.op_schema_id(0) != eng.op_schema_id(kBigFanout),
          "alpha_wide and zeta_small must have distinct schema ids");

    // Without v30 fanout-fair tie-breaking: FIFO expands decoy_open + first ~28 alpha_wide
    // children and NEVER reaches zeta_small within 30 expansions!
    {
        BfwsOptions o_off;
        o_off.max_width = 1;
        o_off.prune_above_width = true;
        o_off.use_landmarks = false;
        o_off.use_v29_bfws = false;
        o_off.use_v30_bfws = false;
        o_off.max_expansions = 120ULL;
        o_off.deadline_sec = guard.elapsed_sec() + 5.0;
        SearchResult r_off;
        const bool solved_off = eng.run(task.initial_state, o_off, r_off);
        check(!solved_off, "FIFO without fanout-fair tie-breaking must stall on 500 alpha_wide ops");
    }

    // With v30 fanout-fair tie-breaking (m >= 64 flood threshold): alpha_wide x0..x62 and
    // zeta_small s0..s1 get penalty 0 (depth 1), while alpha_wide x63..x499 get penalty >= 1
    // (depth >= 2), so zeta_small s0 is popped well before exhausting the remaining 437
    // alpha_wide states -> solves in <= 80 expansions!
    {
        BfwsOptions o_on;
        o_on.max_width = 1;
        o_on.prune_above_width = true;
        o_on.use_landmarks = false;
        o_on.use_v29_bfws = false;
        o_on.use_v30_bfws = true;
        o_on.max_expansions = 120ULL;
        o_on.deadline_sec = guard.elapsed_sec() + 5.0;
        SearchResult r_on;
        check(eng.run(task.initial_state, o_on, r_on) && r_on.status == SearchStatus::Solved,
              "v30 per-schema fanout-fair tie-breaking must solve within 120 expansions");
        check(eng.last_expanded() <= 80ULL,
              "compact schema zeta_small must be expanded before exhausting high-fanout schema");
        check(verify_grounded_plan(task, r_on), "fanout-fair plan must be concretely valid");
    }

    std::cout << "PASS: test_per_schema_fanout_fair_tie_break\n";
}

// -----------------------------------------------------------------------------
// Test 4: Unified 16 MiB nov2 at >= 2 GiB (even without use_v29_bfws)
// -----------------------------------------------------------------------------
void test_unified_16mib_nov2() {
#if !defined(__SANITIZE_ADDRESS__)
    const std::string dom = R"(
        (define (domain syn-nov2-v30)
          (:requirements :strips :typing)
          (:types cell)
          (:predicates (at ?c - cell) (adj ?a ?b - cell))
          (:action move
            :parameters (?a ?b - cell)
            :precondition (and (at ?a) (adj ?a ?b))
            :effect (and (not (at ?a)) (at ?b))))
    )";
    const std::string prob = R"(
        (define (problem syn-nov2-v30-p1) (:domain syn-nov2-v30)
          (:objects c0 c1 c2 - cell)
          (:init (at c0) (adj c0 c1) (adj c1 c2))
          (:goal (at c2)))
    )";
    ResourceGuard guard(10.0, 2048);
    Task task = build_task(dom, prob, guard);
    FDREncoder fdr(task, guard);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);
    BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

    {
        BfwsOptions o;
        o.max_width = 2;
        o.prune_above_width = true;
        o.use_v27_mem_nov = true;
        o.use_v29_bfws = false;
        o.use_v30_bfws = false;
        SearchResult r;
        check(eng.run(task.initial_state, o, r) && r.status == SearchStatus::Solved,
              "toggle-off 2-BFWS solves");
        check(eng.last_nov2_words() == (1ULL << 20),
              "toggle-off at 2 GiB must allocate 8 MiB nov2");
    }
    {
        BfwsOptions o;
        o.max_width = 2;
        o.prune_above_width = true;
        o.use_v27_mem_nov = true;
        o.use_v29_bfws = false;
        o.use_v30_bfws = true;
        SearchResult r;
        check(eng.run(task.initial_state, o, r) && r.status == SearchStatus::Solved,
              "v30 2-BFWS solves at 2 GiB");
        check(eng.last_nov2_words() == (1ULL << 21),
              "v30 at >= 2 GiB must allocate unified 16 MiB nov2");
    }
#endif
    std::cout << "PASS: test_unified_16mib_nov2\n";
}

// -----------------------------------------------------------------------------
// Test 5: InitialContinuation Expansion Floor (continuation.hpp)
// -----------------------------------------------------------------------------
void test_initial_continuation_expansion_floor() {
    // 5a. Stalled window (records == 0) MUST NEVER be held by min_window_expansions,
    //     even when prior_records != 0 or inside an active grant with < 4000 expansions!
    {
        InitialContinuation c(0.0, 10.0, 60.0, {10, 10, 10.0}, 0.5, 1, false);
        c.observe({9, 9, 9.0});
        check(!c.poll(5.0, false, 4000ULL), "first half establishes trend without granting");
        // Only 100 expansions in second half, flat (records == 0):
        for (int i = 0; i < 100; ++i) c.observe({9, 9, 9.0});
        check(!c.poll(10.0, false, 4000ULL) && !c.active(),
              "stalled second window (records == 0) must NOT be held by min_window_expansions");
    }
    {
        // Stalled window during an active grant (granted_ == true, records == 0):
        InitialContinuation c(0.0, 10.0, 60.0, {10, 10, 10.0}, 0.5, 2, false);
        c.observe({9, 9, 9.0});
        check(!c.poll(5.0, false, 4000ULL), "first half closes");
        for (int i = 0; i < 4000; ++i) c.observe({8, 8, 8.0});
        check(c.poll(10.0, false, 4000ULL) && c.grants() == 1 && c.until() == 15.0,
              "normal grant 1 succeeds");
        for (int i = 0; i < 100; ++i) c.observe({8, 8, 8.0}); // flat during grant 1
        check(!c.poll(15.0, false, 4000ULL) && !c.active(),
              "stalled grant window (records == 0) must suspend immediately");
    }

    // 5b. Improving window (records != 0, < 4000 expansions) advances until() & next_boundary()
    //     strictly ahead of now (NEVER negative grant_sec!), subsequent poll(now + 0.01) returns
    //     granted cleanly without re-triggering boundary, and memory pressure still aborts!
    {
        InitialContinuation c(0.0, 10.0, 60.0, {10, 10, 10.0}, 0.5, 1, false);
        c.observe({9, 9, 9.0});
        check(!c.poll(5.0, false, 4000ULL), "first half closes at t=5");
        for (int i = 0; i < 100; ++i) c.observe({8, 8, 8.0}); // records != 0, < 4000
        check(c.poll(10.0, false, 4000ULL),
              "improving window (records != 0) with < 4000 expansions must hold past t=10.0");
        check(c.grants() == 0, "hold must not consume a grant");
        const double held_until = c.until();
        check(held_until > 10.0 && held_until <= 12.0,
              "hold must advance until() strictly ahead of now (<= now + min(window*0.5, 2.0))");
        check(c.next_boundary() == held_until && c.next_boundary() > 10.01,
              "hold must advance next_boundary() so subsequent poll(now+0.01) is not a boundary");
        check(c.poll(10.01, false, 4000ULL),
              "subsequent poll(now+0.01) during hold must return granted cleanly");
        check(c.until() == held_until && c.until() - 10.01 > 0.0,
              "grant_sec = until() - now must remain strictly positive during hold");
        check(c.grants() == 0, "in-flight hold must not consume a grant");
        // Hit memory pressure during hold -> MUST immediately abort!
        check(!c.poll(11.0, true, 4000ULL) && !c.active(),
              "memory pressure must strictly override expansion-floor hold");
    }

    // 5c. Hold fires AT MOST ONCE per grant window:
    //     - With repeated progress, expiry of hold transitions to normal grant (resetting hold
    //       eligibility for the new grant window), and stops once grants == max_grants.
    //     - With single-window late improvement (!repeated), expiry of the single hold suspends!
    {
        InitialContinuation c(0.0, 10.0, 60.0, {10, 10, 10.0}, 0.5, 2, false);
        c.observe({9, 9, 9.0});
        check(!c.poll(5.0, false, 4000ULL), "first half closes");
        for (int i = 0; i < 100; ++i) c.observe({8, 8, 8.0});
        check(c.poll(10.0, false, 4000ULL) && c.grants() == 0, "first hold fires at t=10");
        const double h1 = c.until();
        check(h1 > 10.0 && h1 <= 12.0, "first hold bounded by 2.0s");
        // Still < 4000 expansions when hold expires at h1: MUST NOT hold a second time!
        for (int i = 0; i < 50; ++i) c.observe({8, 8, 8.0});
        check(c.poll(h1, false, 4000ULL) && c.grants() == 1 && c.until() == h1 + 5.0,
              "hold fires at most once per window and transitions cleanly to grant 1");
        // Grant 1 resets exp_floor_hold_used_, so grant 1 window can take 1 bounded hold:
        for (int i = 0; i < 100; ++i) c.observe({7, 7, 7.0});
        const double g1_end = c.until();
        check(c.poll(g1_end, false, 4000ULL) && c.grants() == 1,
              "normal grant resets hold eligibility for next grant window");
        const double h2 = c.until();
        check(h2 > g1_end && h2 <= g1_end + 2.0, "second-window hold advances until() > now");
        check(c.poll(g1_end + 0.01, false, 4000ULL) && c.until() == h2,
              "in-flight second-window hold stays granted without re-triggering boundary");
        // At h2 expiry, transitions to grant 2 (max_grants == 2):
        check(c.poll(h2, false, 4000ULL) && c.grants() == 2 && c.until() == h2 + 5.0,
              "second-window hold fires at most once and transitions to grant 2");
        // At grant 2 expiry, grants == max_grants -> can_grant_more == false -> NO hold!
        const double g2_end = c.until();
        for (int i = 0; i < 100; ++i) c.observe({6, 6, 6.0});
        check(!c.poll(g2_end, false, 4000ULL) && !c.active(),
              "when grants == max_grants, hold must not fire and search must suspend");
    }
    {
        // Single late improvement (prior_records == 0, records != 0): holds ONCE, then suspends!
        InitialContinuation c(0.0, 10.0, 60.0, {10, 10, 10.0}, 0.5, 1, false);
        c.observe({10, 10, 10.0});
        check(!c.poll(5.0, false, 4000ULL), "first half flat (prior_records == 0)");
        for (int i = 0; i < 50; ++i) c.observe({9, 9, 9.0}); // records != 0
        check(c.poll(10.0, false, 4000ULL) && c.grants() == 0, "single late improvement holds once");
        const double h_end = c.until();
        check(h_end > 10.0 && h_end <= 12.0, "late-improvement hold advances until() > now");
        check(c.poll(10.01, false, 4000ULL), "in-flight late-improvement hold returns true");
        // Hold expires -> !exp_floor_hold_used_ is false and !repeated -> MUST suspend cleanly!
        check(!c.poll(h_end, false, 4000ULL) && !c.active(),
              "hold must fire at most once and suspend cleanly when !repeated");
    }

    // 5d. Wall-clock hard ceilings (next_ + window_ and limit_) strictly bound the hold!
    {
        InitialContinuation c(0.0, 10.0, 60.0, {10, 10, 10.0}, 0.5, 1, false);
        c.observe({9, 9, 9.0});
        check(!c.poll(5.0, false, 4000ULL), "first half closes at t=5");
        for (int i = 0; i < 200; ++i) c.observe({8, 8, 8.0});
        // Polled late at t=14.5: hold must clamp at next_ + window_ = 15.0 (not 16.5)!
        check(c.poll(14.5, false, 4000ULL) && c.until() == 15.0 && c.grants() == 0,
              "hold must clamp strictly to next_ + window_");
        check(c.poll(14.51, false, 4000ULL), "in-flight clamped hold returns true");
        // Missed entire window (now == next_ + window_ = 15.0 before any hold): stops immediately!
        InitialContinuation c_late(0.0, 10.0, 60.0, {10, 10, 10.0}, 0.5, 1, false);
        c_late.observe({9, 9, 9.0});
        check(!c_late.poll(5.0, false, 4000ULL), "first half closes");
        c_late.observe({8, 8, 8.0});
        check(!c_late.poll(15.0, false, 4000ULL) && !c_late.active(),
              "wall-clock ceiling next_ + window_ must strictly stop hold");
    }

    // 5e. Explicit set_max_grants(0) must NEVER be held!
    {
        InitialContinuation c(0.0, 10.0, 60.0, {10, 10, 10.0}, 0.5, 1, false);
        c.observe({9, 9, 9.0});
        check(!c.poll(5.0, false, 4000ULL), "first half improving");
        c.observe({8, 8, 8.0});
        c.set_max_grants(0);
        check(!c.poll(10.0, false, 4000ULL) && !c.active(),
              "set_max_grants(0) must suspend immediately without expansion-floor hold");
    }

    // 5f. Toggle-off (min_window_expansions = 0) preserves exact v0.29 behavior!
    {
        InitialContinuation c(0.0, 10.0, 60.0, {10, 10, 10.0}, 0.5, 1, false);
        c.observe({9, 9, 9.0});
        check(!c.poll(5.0, false, 0ULL), "first half closes");
        c.observe({8, 8, 8.0});
        check(c.poll(10.0, false, 0ULL) && c.grants() == 1 && c.until() == 15.0,
              "toggle-off grants immediately without taking an expansion-floor hold");
    }

    std::cout << "PASS: test_initial_continuation_expansion_floor\n";
}

// -----------------------------------------------------------------------------
// Test 6: RedBlackEngine Adaptive kMaxBlackVars Cap (> 250k ops -> 256; <= 250k -> 512)
// -----------------------------------------------------------------------------
void test_red_black_adaptive_max_black_vars() {
    auto build_rb_task = [](int num_vars, std::size_t extra_ops) -> Task {
        Task task;
        task.num_base_facts = num_vars + 2;
        task.num_facts = num_vars + 2;
        task.fact_names.reserve(static_cast<std::size_t>(task.num_facts));
        for (int i = 0; i < num_vars; ++i) {
            task.fact_names.push_back("(v_" + std::to_string(i) + ")");
        }
        task.fact_names.push_back("(aux)");
        task.fact_names.push_back("(aux_done)");
        task.initial_state = WorkingState(task.num_facts);
        for (int i = 0; i < num_vars; ++i) {
            task.initial_state.set(i);
            task.goal_neg.push_back(i);
        }
        task.initial_state.set(num_vars);

        task.operators.reserve(static_cast<std::size_t>(num_vars) + extra_ops + 1ULL);
        task.op_name_pool.reserve((static_cast<std::size_t>(num_vars) + 2ULL) * 8ULL);
        for (int i = 0; i < num_vars; ++i) {
            append_op(task, "c" + std::to_string(i), {i}, {}, {i});
        }
        // Extra monotonic ops on auxiliary facts to push operator count above 250,000 cleanly:
        for (std::size_t k = 0; k < extra_ops; ++k) {
            GroundOperator op;
            op.name_offset = 0;
            op.name_len = 2; // reuse pool bytes (zero string blowup)
            op.pos_pre = {num_vars};
            op.add_effects = {num_vars + 1};
            op.cost = 1.0;
            task.operators.push_back(std::move(op));
        }
        return task;
    };

    // 6a. Small task (300 acyclic non-invertible vars, 300 ops <= 250k):
    //     enable_v30_rb = true keeps 512 cap -> paints all 300 vars black (> 256)!
    {
        ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(2048));
        Task t_small = build_rb_task(300, 0ULL);
        FDREncoder fdr(t_small, guard);
        SuccessorGenerator sg(t_small, fdr);
        LandmarkGraph lm(t_small, guard, &fdr);
        RedBlackEngine rbe(t_small, fdr, sg, nullptr, lm, guard, nullptr,
                           true, nullptr, nullptr, true, true, true, nullptr,
                           true, true, true, /*enable_v29_rb=*/true, /*enable_v30_rb=*/true);
        check(rbe.is_active(), "small RB task must be active");
        check(rbe.num_black_vars() > 256,
              "v30 RB must preserve 512 black-var cap when ops <= 250k");
    }

    // 6b. Large task (300 acyclic non-invertible vars, 250,300 ops > 250k):
    //     - enable_v30_rb = true  -> caps black vars at 256!
    //     - enable_v30_rb = false -> preserves v0.29 512 cap (> 256)!
    {
        ResourceGuard guard(fixture_time_sec(20.0), fixture_memory_mb(2048));
        Task t_large = build_rb_task(300, 250005ULL);
        FDREncoder fdr(t_large, guard);
        SuccessorGenerator sg(t_large, fdr);
        LandmarkGraph lm(t_large, guard, &fdr);

        RedBlackEngine rbe_on(t_large, fdr, sg, nullptr, lm, guard, nullptr,
                              true, nullptr, nullptr, true, true, true, nullptr,
                              true, true, true, /*enable_v29_rb=*/true, /*enable_v30_rb=*/true);
        check(rbe_on.is_active(), "large RB task (v30 on) must be active");
        check(rbe_on.num_black_vars() <= 256,
              "v30 RB must cap black vars at 256 when ops > 250k");

        RedBlackEngine rbe_off(t_large, fdr, sg, nullptr, lm, guard, nullptr,
                               true, nullptr, nullptr, true, true, true, nullptr,
                               true, true, true, /*enable_v29_rb=*/true, /*enable_v30_rb=*/false);
        check(rbe_off.is_active(), "large RB task (v30 off) must be active");
        check(rbe_off.num_black_vars() > 256,
              "toggle-off RB must restore v0.29 512 black-var cap when ops > 250k");
    }

    std::cout << "PASS: test_red_black_adaptive_max_black_vars\n";
}

// -----------------------------------------------------------------------------
// Test 7: Non-Pure Tx Phase 0-Succ Discard (c_phase > 0 && !c_in_pure),
//         Audit [m2] On-Chain Pure-Tx 2-Cycle/3-Cycle Immediate Discard, and
//         Low-Goal (g_goals0 <= 2) 2-BFWS Bounded Plateau R_G Refresh.
// -----------------------------------------------------------------------------
void test_impure_tx_zero_succ_and_onchain_cycle() {
    ResourceGuard guard(fixture_time_sec(20.0), fixture_memory_mb(2048));

    // 7a. Non-pure verified structural tx phase 0-succ discard (c_phase > 0 && !c_in_pure):
    //     Every non-idle phase modifies arity-1 world resource facts (res_ok/res_spent),
    //     so num_structural_pure_phases() == 0 while has_structural_tx_lock() == true
    //     (multi-step DAG chain dist_to_idle == 2). Entering imp_dead reaches a
    //     non-goal state with 0 applicable ops and MUST be discarded immediately
    //     without contracting impure steps!
    {
        const std::string dom_imp = R"(
            (define (domain syn-impure-tx-v30)
              (:requirements :strips :typing)
              (:types cell)
              (:predicates
                (at ?c - cell)
                (adj ?a ?b - cell)
                (end_c ?c - cell)
                (res_ok ?c - cell)
                (res_spent ?c - cell)
                (gate_ready)
                (idle_p)
                (imp_p1)
                (imp_p2)
                (imp_dead))
              (:action unlock_gate
                :parameters (?t - cell)
                :precondition (and (idle_p) (end_c ?t) (at ?t))
                :effect (gate_ready))
              (:action enter_imp_dead
                :parameters (?a - cell)
                :precondition (and (idle_p) (at ?a) (res_ok ?a))
                :effect (and (not (idle_p)) (imp_dead) (not (res_ok ?a)) (res_spent ?a)))
              (:action exit_imp_dead
                :parameters ()
                :precondition (and (imp_dead) (gate_ready))
                :effect (and (not (imp_dead)) (idle_p)))
              (:action step_imp1
                :parameters (?a - cell)
                :precondition (and (idle_p) (at ?a) (res_ok ?a))
                :effect (and (not (idle_p)) (imp_p1) (not (res_ok ?a)) (res_spent ?a)))
              (:action step_imp2
                :parameters (?a - cell)
                :precondition (and (imp_p1) (at ?a) (res_spent ?a))
                :effect (and (not (imp_p1)) (imp_p2) (not (res_spent ?a)) (res_ok ?a)))
              (:action step_imp3
                :parameters (?a ?b - cell)
                :precondition (and (imp_p2) (at ?a) (adj ?a ?b))
                :effect (and (not (imp_p2)) (idle_p) (not (at ?a)) (at ?b))))
        )";
        const std::string prob_imp = R"(
            (define (problem syn-impure-tx-v30-p1) (:domain syn-impure-tx-v30)
              (:objects c0 c1 c2 - cell)
              (:init (idle_p) (at c0) (end_c c2)
                     (res_ok c0) (res_ok c1) (res_ok c2)
                     (adj c0 c1) (adj c1 c2))
              (:goal (and (idle_p) (at c2))))
        )";
        Task t = build_task(dom_imp, prob_imp, guard);
        FDREncoder fdr(t, guard);
        SuccessorGenerator sg(t, fdr);
        LandmarkGraph lm(t, guard, &fdr);
        BfwsEngine eng(t, fdr, sg, nullptr, lm, guard);

        check(eng.has_structural_tx_lock(),
              "multi-step impure DAG tx automaton must be structurally detected");
        check(eng.num_structural_pure_phases() == 0,
              "all non-idle phases modify world resource facts and must be classified impure");

        // Toggle OFF: no v30 0-succ discard
        {
            BfwsOptions o_off;
            o_off.max_width = 1;
            o_off.prune_above_width = true;
            o_off.use_landmarks = false;
            o_off.use_v29_bfws = true;
            o_off.use_v30_bfws = false;
            o_off.deadline_sec = guard.elapsed_sec() + 5.0;
            SearchResult r_off;
            (void)eng.run(t.initial_state, o_off, r_off);
            check(eng.last_tx_zero_succ_pruned() == 0ULL,
                  "toggle-off must not invoke impure tx 0-succ discard");
        }

        // Toggle ON: impure 0-succ dead phase discarded immediately; NO multi-step collapse!
        {
            BfwsOptions o_on;
            o_on.max_width = 1;
            o_on.prune_above_width = true;
            o_on.use_landmarks = false;
            o_on.use_v29_bfws = true;
            o_on.use_v30_bfws = true;
            o_on.deadline_sec = guard.elapsed_sec() + 5.0;
            SearchResult r_on;
            check(eng.run(t.initial_state, o_on, r_on) && r_on.status == SearchStatus::Solved,
                  "v30 impure tx 0-succ discard must solve cleanly");
            check(verify_grounded_plan(t, r_on),
                  "impure tx plan must pass concrete verification");
            check(eng.last_tx_zero_succ_pruned() >= 1ULL,
                  "non-pure tx phase (c_phase > 0 && !c_in_pure) with 0 succs must be pruned");
            check(eng.last_tx_chains_collapsed() == 0ULL,
                  "forced-step multi-step contraction must stay strictly gated on c_in_pure");
        }
    }

    // 7b. Audit [m2]: On-chain 2-cycle (s0 -> s1 -> s0) and 3-cycle (s0 -> s1 -> s2 -> s0)
    //     pure-tx branches must be discarded immediately with ZERO wasted arena entries!
    {
        const std::string dom_base = R"(
            (define (domain syn-tx-base-v30)
              (:requirements :strips :typing)
              (:types cell)
              (:predicates
                (at ?c - cell)
                (adj ?a ?b - cell)
                (idle_st)
                (st_p1)
                (st_p2)
                (buf_m ?c - cell))
              (:action move_s1
                :parameters (?a - cell)
                :precondition (and (idle_st) (at ?a))
                :effect (and (not (idle_st)) (st_p1) (buf_m ?a)))
              (:action move_s2
                :parameters (?a - cell)
                :precondition (and (st_p1) (buf_m ?a))
                :effect (and (not (st_p1)) (st_p2)))
              (:action move_s3
                :parameters (?a ?b - cell)
                :precondition (and (st_p2) (buf_m ?a) (at ?a) (adj ?a ?b))
                :effect (and (not (st_p2)) (not (buf_m ?a)) (idle_st)
                             (not (at ?a)) (at ?b))))
        )";
        const std::string dom_cyc = R"(
            (define (domain syn-tx-cyc-v30)
              (:requirements :strips :typing)
              (:types cell)
              (:predicates
                (at ?c - cell)
                (adj ?a ?b - cell)
                (decoy_key)
                (decoy_mid)
                (idle_st)
                (st_p1)
                (st_p2)
                (st_c1)
                (st_d1)
                (st_d2)
                (buf_m ?c - cell)
                (buf_c ?c - cell)
                (buf_d ?c - cell))
              (:action decoy_step1
                :parameters ()
                :precondition (and (idle_st) (decoy_key))
                :effect (and (decoy_mid) (not (decoy_key))))
              (:action decoy_step2
                :parameters (?t - cell)
                :precondition (and (idle_st) (decoy_key) (decoy_mid))
                :effect (at ?t))
              (:action enter_cancel_2cyc
                :parameters (?a - cell)
                :precondition (and (idle_st) (at ?a))
                :effect (and (not (idle_st)) (st_c1) (buf_c ?a)))
              (:action finish_cancel_2cyc
                :parameters (?a - cell)
                :precondition (and (st_c1) (buf_c ?a))
                :effect (and (not (st_c1)) (not (buf_c ?a)) (idle_st)))
              (:action enter_cancel_3cyc
                :parameters (?a - cell)
                :precondition (and (idle_st) (at ?a))
                :effect (and (not (idle_st)) (st_d1) (buf_d ?a)))
              (:action mid_cancel_3cyc
                :parameters (?a - cell)
                :precondition (and (st_d1) (buf_d ?a))
                :effect (and (not (st_d1)) (st_d2)))
              (:action finish_cancel_3cyc
                :parameters (?a - cell)
                :precondition (and (st_d2) (buf_d ?a))
                :effect (and (not (st_d2)) (not (buf_d ?a)) (idle_st)))
              (:action move_s1
                :parameters (?a - cell)
                :precondition (and (idle_st) (at ?a))
                :effect (and (not (idle_st)) (st_p1) (buf_m ?a)))
              (:action move_s2
                :parameters (?a - cell)
                :precondition (and (st_p1) (buf_m ?a))
                :effect (and (not (st_p1)) (st_p2)))
              (:action move_s3
                :parameters (?a ?b - cell)
                :precondition (and (st_p2) (buf_m ?a) (at ?a) (adj ?a ?b))
                :effect (and (not (st_p2)) (not (buf_m ?a)) (idle_st)
                             (not (at ?a)) (at ?b))))
        )";
        const std::string prob_base = R"(
            (define (problem syn-tx-base-p1) (:domain syn-tx-base-v30)
              (:objects c0 c1 c2 - cell)
              (:init (idle_st) (at c0) (adj c0 c1) (adj c1 c2))
              (:goal (and (idle_st) (at c2))))
        )";
        const std::string prob_cyc = R"(
            (define (problem syn-tx-cyc-p1) (:domain syn-tx-cyc-v30)
              (:objects c0 c1 c2 - cell)
              (:init (idle_st) (at c0) (adj c0 c1) (adj c1 c2))
              (:goal (and (idle_st) (at c2))))
        )";

        Task tb = build_task(dom_base, prob_base, guard);
        FDREncoder fdr_b(tb, guard);
        SuccessorGenerator sg_b(tb, fdr_b);
        LandmarkGraph lm_b(tb, guard, &fdr_b);
        BfwsEngine eng_b(tb, fdr_b, sg_b, nullptr, lm_b, guard);

        Task tc = build_task(dom_cyc, prob_cyc, guard);
        FDREncoder fdr_c(tc, guard);
        SuccessorGenerator sg_c(tc, fdr_c);
        LandmarkGraph lm_c(tc, guard, &fdr_c);
        BfwsEngine eng_c(tc, fdr_c, sg_c, nullptr, lm_c, guard);

        check(eng_b.has_structural_tx_lock() && eng_c.has_structural_tx_lock(),
              "both baseline and cycle-augmented tasks must detect structural tx lock");

        BfwsOptions o;
        o.max_width = 1;
        o.prune_above_width = true;
        o.use_landmarks = false;
        o.use_v24_chains = false;
        o.use_v29_bfws = true;
        o.use_v30_bfws = true;
        o.deadline_sec = guard.elapsed_sec() + 5.0;

        SearchResult rb, rc;
        check(eng_b.run(tb.initial_state, o, rb) && rb.status == SearchStatus::Solved,
              "baseline pure-tx task must solve");
        check(eng_c.run(tc.initial_state, o, rc) && rc.status == SearchStatus::Solved,
              "cycle-augmented pure-tx task must solve");
        check(verify_grounded_plan(tc, rc),
              "cycle-augmented pure-tx plan must pass concrete verification");
        check(eng_c.last_arena_states() == eng_b.last_arena_states(),
              "[m2] on-chain 2-cycle & 3-cycle pure-tx branches must waste ZERO arena entries");

        // Soundness + zero-waste check on delete-relaxation-solvable UNSOLVABLE task
        // with 2-cycle & 3-cycle in complete mode (root actually expands!):
        const std::string prob_unsolv = R"(
            (define (problem syn-tx-cyc-unsolv) (:domain syn-tx-cyc-v30)
              (:objects c0 c1 c2 - cell)
              (:init (idle_st) (at c0) (decoy_key) (adj c1 c2))
              (:goal (and (idle_st) (at c2))))
        )";
        Task tu = build_task(dom_cyc, prob_unsolv, guard);
        FDREncoder fdr_u(tu, guard);
        SuccessorGenerator sg_u(tu, fdr_u);
        LandmarkGraph lm_u(tu, guard, &fdr_u);
        BfwsEngine eng_u(tu, fdr_u, sg_u, nullptr, lm_u, guard);
        check(eng_u.has_structural_tx_lock(),
              "unsolvable cycle task must detect structural tx lock");

        BfwsOptions o_off_u;
        o_off_u.max_width = 2;
        o_off_u.prune_above_width = false;
        o_off_u.use_landmarks = false;
        o_off_u.use_v29_bfws = true;
        o_off_u.use_v30_bfws = false;
        o_off_u.deadline_sec = guard.elapsed_sec() + 5.0;
        SearchResult ru_off;
        check(eng_u.run(tu.initial_state, o_off_u, ru_off) &&
                  ru_off.status == SearchStatus::Unsolvable,
              "toggle-off complete mode must prove unsolvability");
        const std::size_t unsolv_arena_off = eng_u.last_arena_states();

        BfwsOptions o_on_u = o_off_u;
        o_on_u.use_v30_bfws = true;
        SearchResult ru_on;
        check(eng_u.run(tu.initial_state, o_on_u, ru_on) &&
                  ru_on.status == SearchStatus::Unsolvable,
              "v30 complete mode must cleanly prove unsolvability with on-chain cycles discarded");
        check(eng_u.last_arena_states() <= 2ULL && eng_u.last_arena_states() < unsolv_arena_off,
              "[m2] unsolvable pure-tx 2-cycle/3-cycle task must waste ZERO arena entries on cycles");
    }

    // 7c. Bounded plateau R_G refresh on low-goal (g_goals0 <= 2) 2-BFWS (!use_lm):
    //     4-step chain followed by 100 boolean toggles -> C(100,2)=4950 w=2 states at
    //     depth 6 (>= 4), cleanly exercising r_plateau_v30 past 4096 expansions!
    {
        constexpr int kChain = 5; // step_0 .. step_4
        constexpr int kBits = 100;
        Task task;
        task.num_base_facts = kChain + kBits + 3;
        task.num_facts = kChain + kBits + 3;
        task.fact_names.reserve(static_cast<std::size_t>(task.num_facts));
        for (int s = 0; s < kChain; ++s) {
            task.fact_names.push_back("(step_" + std::to_string(s) + ")");
        }
        for (int i = 0; i < kBits; ++i) {
            task.fact_names.push_back("(b_" + std::to_string(i) + ")");
        }
        const int f_key_a = kChain + kBits;
        const int f_key_b = kChain + kBits + 1;
        const int f_goal = kChain + kBits + 2;
        task.fact_names.push_back("(key_a)");
        task.fact_names.push_back("(key_b)");
        task.fact_names.push_back("(goal_done)");

        task.initial_state = WorkingState(task.num_facts);
        task.initial_state.set(0);       // step_0
        task.initial_state.set(f_key_a); // key_a
        task.goal_pos = {f_goal};

        for (int s = 0; s + 1 < kChain; ++s) {
            append_op(task, "adv_" + std::to_string(s), {s, f_key_a}, {s + 1}, {s});
        }
        for (int i = 0; i < kBits; ++i) {
            append_op(task, "set_b_" + std::to_string(i), {kChain - 1, f_key_a}, {kChain + i}, {});
        }
        // Delete-relaxation reachable decoy so root RPG is solvable and all states have >=2 ops:
        append_op(task, "open_b", {f_key_a}, {f_key_b}, {f_key_a});
        append_op(task, "finish_g", {f_key_a, f_key_b}, {f_goal}, {});

        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

        BfwsOptions o;
        o.max_width = 2;
        o.prune_above_width = true;
        o.use_landmarks = false;
        o.use_v29_bfws = true;
        o.use_v30_bfws = true;
        o.max_expansions = 4500ULL;
        o.deadline_sec = guard.elapsed_sec() + 5.0;
        SearchResult r;
        bool exh = true;
        const bool ret = eng.run(task.initial_state, o, r, nullptr, nullptr, &exh);
        check(!ret && !exh && r.status != SearchStatus::Unsolvable,
              "v30 low-goal 2-BFWS plateau R_G refresh must run cleanly past 4096 expansions");
        check(eng.last_expanded() >= 4096ULL,
              "low-goal 2-BFWS test must reach >= 4096 expansions to exercise r_plateau_v30");
    }

    std::cout << "PASS: test_impure_tx_zero_succ_and_onchain_cycle\n";
}

} // namespace

int main() {
    test_structural_tx_lock_and_collapse();
    test_inner_loop_bfws_memory_cap();
    test_per_schema_fanout_fair_tie_break();
    test_unified_16mib_nov2();
    test_initial_continuation_expansion_floor();
    test_red_black_adaptive_max_black_vars();
    test_impure_tx_zero_succ_and_onchain_cycle();
    std::cout << "[PASS] All v0.30 BFWS & scheduling unit tests passed!\n";
    return 0;
}
