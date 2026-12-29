#include "bfws.hpp"
#include "decoupled.hpp"
#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "landmarks.hpp"
#include "nogoods.hpp"
#include "parser.hpp"
#include "potential_deadends.hpp"
#include "red_black.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "successor_generator.hpp"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace autoplan::v29_detail {
bool test_v29_probe_mem_cap_rss_primary();
bool test_v29_1b_gating_selftest(const Task& task, ResourceGuard& guard);
bool test_v29_defer_unwind_monotonic_selftest();
} // namespace autoplan::v29_detail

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

// -----------------------------------------------------------------------------
// Test 1: Split-Lock Transparent Novelty in 1-BFWS (4B.1)
//         Models AutoPlan's internal split-action lock predicates (__ap_tx_idle__,
//         __ap_tx_p1_0). Step 1 enters the lock with NO new domain atom after the
//         first hop, so non-transparent 1-BFWS prunes step 1 on hop 2+, whereas
//         v0.29 transparent 1-BFWS passes through w=1 while locked, suppresses
//         the synthetic __ap_tx_idle__ goal penalty while locked, and diffs the
//         unlocked completion against the idle ancestor to solve cleanly.
// -----------------------------------------------------------------------------
void test_split_lock_transparent_novelty() {
    const std::string dom = R"(
        (define (domain syn-split-lock-v29)
          (:requirements :strips :typing)
          (:types cell)
          (:predicates
            (at ?c - cell)
            (adj ?a ?b - cell)
            (__ap_tx_idle__)
            (__ap_tx_p1_0)
            (__ap_tx_src_0 ?c - cell))
          (:action move_p1
            :parameters (?a - cell)
            :precondition (and (__ap_tx_idle__) (at ?a))
            :effect (and (not (__ap_tx_idle__)) (__ap_tx_p1_0) (__ap_tx_src_0 ?a)))
          (:action move_p2
            :parameters (?a ?b - cell)
            :precondition (and (__ap_tx_p1_0) (__ap_tx_src_0 ?a) (at ?a) (adj ?a ?b))
            :effect (and (not (__ap_tx_p1_0)) (not (__ap_tx_src_0 ?a)) (__ap_tx_idle__)
                         (not (at ?a)) (at ?b))))
    )";
    const std::string prob = R"(
        (define (problem syn-split-lock-v29-p1) (:domain syn-split-lock-v29)
          (:objects c0 c1 c2 c3 c4 c5 - cell)
          (:init (__ap_tx_idle__) (at c0)
                 (adj c0 c1) (adj c1 c2) (adj c2 c3) (adj c3 c4) (adj c4 c5))
          (:goal (and (__ap_tx_idle__) (at c5))))
    )";

    ResourceGuard guard(15.0, fixture_memory_mb(2048));
    Task task = build_task(dom, prob, guard);
    FDREncoder fdr(task, guard);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);
    BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

    // Without v0.29 split-lock transparency, test a 3-step shared-lock task
    // (idle -> p1 -> p2 -> idle, matching AutoPlan's multi-stage split actions)
    // with a delete-relaxation bridge shortcut so R = {(bridge-open), (at c3)}
    // stays constant along c0 -> w1 -> w2 -> w3 -> c3.
    // On hop 2 (w1 -> p1 -> p2): p1 -> p2 stays in the SAME partition (g+1, r)
    // and only flips the internal lock predicate __ap_tx_p2_0 (already seen in
    // nov1 on hop 1), so legacy non-transparent 1-BFWS prunes p2 and exhausts!
    // v0.29 split-lock transparency passes through w=1 while locked, suppresses
    // the synthetic __ap_tx_idle__ goal penalty, and diffs the unlocked
    // completion against the idle ancestor to solve cleanly!
    const std::string dom_shared_lock = R"(
        (define (domain syn-split-shared-v29)
          (:requirements :strips :typing)
          (:types cell)
          (:predicates
            (at ?c - cell)
            (adj ?a ?b - cell)
            (start-cell ?c - cell)
            (end-cell ?c - cell)
            (power)
            (bridge-open)
            (lamp)
            (__ap_tx_idle__)
            (__ap_tx_p1_0)
            (__ap_tx_p2_0))
          (:action open_bridge
            :parameters (?s - cell)
            :precondition (and (__ap_tx_idle__) (start-cell ?s) (at ?s) (power))
            :effect (and (bridge-open) (not (power))))
          (:action cross_bridge
            :parameters (?s ?t - cell)
            :precondition (and (__ap_tx_idle__) (start-cell ?s) (end-cell ?t)
                               (at ?s) (power) (bridge-open))
            :effect (and (not (at ?s)) (at ?t)))
          (:action toggle_lamp
            :parameters ()
            :precondition (__ap_tx_idle__)
            :effect (lamp))
          (:action move_p1
            :parameters ()
            :precondition (__ap_tx_idle__)
            :effect (and (not (__ap_tx_idle__)) (__ap_tx_p1_0)))
          (:action move_abort
            :parameters ()
            :precondition (__ap_tx_p1_0)
            :effect (and (not (__ap_tx_p1_0)) (__ap_tx_idle__)))
          (:action move_p2
            :parameters ()
            :precondition (__ap_tx_p1_0)
            :effect (and (not (__ap_tx_p1_0)) (__ap_tx_p2_0)))
          (:action move_commit
            :parameters (?a ?b - cell)
            :precondition (and (__ap_tx_p2_0) (at ?a) (adj ?a ?b))
            :effect (and (not (__ap_tx_p2_0)) (__ap_tx_idle__)
                         (not (at ?a)) (at ?b))))
    )";
    const std::string prob_shared_lock = R"(
        (define (problem syn-split-shared-v29-p1) (:domain syn-split-shared-v29)
          (:objects c0 w1 w2 w3 c3 - cell)
          (:init (__ap_tx_idle__) (at c0) (start-cell c0) (end-cell c3) (power)
                 (adj c0 w1) (adj w1 w2) (adj w2 w3) (adj w3 c3))
          (:goal (and (__ap_tx_idle__) (at c3))))
    )";

    // First verify parameterized split-lock solves cleanly with use_v29_bfws = true.
    {
        BfwsOptions o;
        o.max_width = 1;
        o.prune_above_width = true;
        o.use_landmarks = false;
        o.use_v22_bfws = true;
        o.use_v28_plateau = true;
        o.use_v29_bfws = true;
        o.deadline_sec = guard.elapsed_sec() + 5.0;
        SearchResult r;
        check(eng.run(task.initial_state, o, r) && r.status == SearchStatus::Solved,
              "v29 1-BFWS solves parameterized split-lock chain");
        check(verify_grounded_plan(task, r), "v29 parameterized split-lock plan valid");
    }

    // Now test shared-lock chain: non-transparent 1-BFWS prunes hop 2 (exhausts without solving),
    // while v0.29 transparent 1-BFWS solves cleanly!
    {
        Task t2 = build_task(dom_shared_lock, prob_shared_lock, guard);
        FDREncoder fdr2(t2, guard);
        SuccessorGenerator sg2(t2, fdr2);
        LandmarkGraph lm2(t2, guard, &fdr2);
        BfwsEngine eng2(t2, fdr2, sg2, nullptr, lm2, guard);

        BfwsOptions o_off;
        o_off.max_width = 1;
        o_off.prune_above_width = true;
        o_off.use_landmarks = false;
        o_off.use_v22_bfws = true;
        o_off.use_v28_plateau = true;
        o_off.use_v29_bfws = false;
        o_off.deadline_sec = guard.elapsed_sec() + 5.0;
        SearchResult r_off;
        bool exh_off = false;
        int bg_off = -99;
        int blm_off = -99;
        const bool solved_off = eng2.run(t2.initial_state, o_off, r_off, &bg_off, &blm_off, &exh_off);
        check(!solved_off && exh_off,
              "legacy non-transparent 1-BFWS prunes shared split-lock on hop 2");
        check(blm_off == -1, "BFWS with use_landmarks=false must report out_best_lm == -1");

        BfwsOptions o_on = o_off;
        o_on.use_v29_bfws = true;
        SearchResult r_on;
        check(eng2.run(t2.initial_state, o_on, r_on) && r_on.status == SearchStatus::Solved,
              "v29 split-lock transparent 1-BFWS solves shared split-lock chain");
        check(verify_grounded_plan(t2, r_on), "v29 shared split-lock plan valid");
    }

    std::cout << "PASS: test_split_lock_transparent_novelty\n";
}

// -----------------------------------------------------------------------------
// Test 2: Adaptive 16 MiB nov2 at >= 2048 MiB / unlimited (4B.2)
//         and clean 2-BFWS operation under 4096 MiB, 0 MiB, and tight 160 MiB
// -----------------------------------------------------------------------------
void test_bfws_nov2_16mib_and_reset() {
    const std::string dom = R"(
        (define (domain syn-nov2-v29)
          (:requirements :strips :typing)
          (:types cell)
          (:predicates (at ?c - cell) (adj ?a ?b - cell) (visited ?c - cell))
          (:action move
            :parameters (?a ?b - cell)
            :precondition (and (at ?a) (adj ?a ?b))
            :effect (and (not (at ?a)) (at ?b) (visited ?b))))
    )";
    const std::string prob = R"(
        (define (problem syn-nov2-v29-p1) (:domain syn-nov2-v29)
          (:objects c0 c1 c2 c3 c4 c5 - cell)
          (:init (at c0) (visited c0)
                 (adj c0 c1) (adj c1 c2) (adj c2 c3) (adj c3 c4) (adj c4 c5))
          (:goal (and (at c5) (visited c2) (visited c4))))
    )";

#if !defined(__SANITIZE_ADDRESS__)
    // 2a. 4096 MiB with use_v29_bfws = true -> 16 MiB nov2 (1ULL << 21 words).
    {
        ResourceGuard guard4(15.0, 4096);
        Task task = build_task(dom, prob, guard4);
        FDREncoder fdr(task, guard4);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard4, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard4);

        BfwsOptions o;
        o.max_width = 2;
        o.prune_above_width = true;
        o.use_v27_mem_nov = true;
        o.use_v28_plateau = true;
        o.use_v29_bfws = true;
        SearchResult r;
        check(eng.run(task.initial_state, o, r) && r.status == SearchStatus::Solved,
              "v29 2-BFWS solves under 4096 MiB");
        check(verify_grounded_plan(task, r), "v29 2-BFWS plan valid");
        check(eng.last_nov2_words() >= (1ULL << 21),
              "v29 4096 MiB allocates >= 16 MiB nov2 (1<<21 words)");

        // Legacy flag off retains 8 MiB nov2 at 4096 MiB.
        o.use_v29_bfws = false;
        SearchResult r_off;
        check(eng.run(task.initial_state, o, r_off) && r_off.status == SearchStatus::Solved,
              "legacy 2-BFWS solves under 4096 MiB");
        check(eng.last_nov2_words() == (1ULL << 20),
              "legacy 4096 MiB retains 8 MiB nov2 (1<<20 words)");
    }

    // 2b. Tight 160 MiB stays safely at 8 MiB nov2 even with use_v29_bfws = true.
    {
        ResourceGuard guard160(15.0, 160);
        Task task = build_task(dom, prob, guard160);
        FDREncoder fdr(task, guard160);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard160, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard160);

        BfwsOptions o;
        o.max_width = 2;
        o.prune_above_width = true;
        o.use_v27_mem_nov = true;
        o.use_v28_plateau = true;
        o.use_v29_bfws = true;
        SearchResult r;
        check(eng.run(task.initial_state, o, r) && r.status == SearchStatus::Solved,
              "v29 2-BFWS solves under tight 160 MiB");
        check(eng.last_nov2_words() == (1ULL << 20),
              "v29 160 MiB safely keeps 8 MiB nov2 (1<<20 words)");
    }
#endif

    // 2c. Unlimited memory (0 MiB) with use_v29_bfws = true -> >= 16 MiB nov2 (1<<21 words).
    {
        ResourceGuard guard0(15.0, 0);
        Task task = build_task(dom, prob, guard0);
        FDREncoder fdr(task, guard0);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard0, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard0);

        BfwsOptions o;
        o.max_width = 2;
        o.prune_above_width = true;
        o.use_v27_mem_nov = true;
        o.use_v28_plateau = true;
        o.use_v29_bfws = true;
        SearchResult r;
        check(eng.run(task.initial_state, o, r) && r.status == SearchStatus::Solved,
              "v29 2-BFWS solves under unlimited memory");
        check(eng.last_nov2_words() >= (1ULL << 21),
              "v29 unlimited memory allocates >= 16 MiB nov2 (1<<21 words)");
    }

    std::cout << "PASS: test_bfws_nov2_16mib_and_reset\n";
}

// -----------------------------------------------------------------------------
// Test 3: Pure-Transfer Ordering + Potential Dead-End Detector (4B.3)
//         and Additive SAS+ DTG Distance Tie-Breaker (4B.5)
// -----------------------------------------------------------------------------
void test_bfws_pure_transfer_and_dtg() {
    // Multi-step DTG grid/chain with 2 independent agents + resource level transfer.
    const std::string dom = R"(
        (define (domain syn-dtg-transfer-v29)
          (:requirements :strips :typing)
          (:types cell tank level)
          (:predicates
            (at-a ?c - cell)
            (at-b ?c - cell)
            (adj ?x ?y - cell)
            (lvl ?t - tank ?l - level)
            (succ ?l1 ?l2 - level))
          (:action move-a
            :parameters (?x ?y - cell)
            :precondition (and (at-a ?x) (adj ?x ?y))
            :effect (and (not (at-a ?x)) (at-a ?y)))
          (:action move-b
            :parameters (?x ?y - cell)
            :precondition (and (at-b ?x) (adj ?x ?y))
            :effect (and (not (at-b ?x)) (at-b ?y)))
          (:action pour
            :parameters (?src ?dst - tank ?s1 ?s0 ?d0 ?d1 - level)
            :precondition (and (lvl ?src ?s1) (succ ?s0 ?s1)
                               (lvl ?dst ?d0) (succ ?d0 ?d1))
            :effect (and (not (lvl ?src ?s1)) (lvl ?src ?s0)
                         (not (lvl ?dst ?d0)) (lvl ?dst ?d1))))
    )";
    const std::string prob = R"(
        (define (problem syn-dtg-transfer-v29-p1) (:domain syn-dtg-transfer-v29)
          (:objects c0 c1 c2 c3 c4 c5 c6 - cell
                    t0 t1 t2 - tank
                    n0 n1 n2 n3 - level)
          (:init (at-a c0) (at-b c6)
                 (adj c0 c1) (adj c1 c0) (adj c1 c2) (adj c2 c1)
                 (adj c2 c3) (adj c3 c2) (adj c3 c4) (adj c4 c3)
                 (adj c4 c5) (adj c5 c4) (adj c5 c6) (adj c6 c5)
                 (succ n0 n1) (succ n1 n2) (succ n2 n3)
                 (lvl t0 n3) (lvl t1 n0) (lvl t2 n0))
          (:goal (and (at-a c6) (at-b c0) (lvl t2 n3))))
    )";

    ResourceGuard guard(15.0, fixture_memory_mb(2048));
    Task task = build_task(dom, prob, guard);
    FDREncoder fdr(task, guard);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);
    PotentialDeadEndDetector pot(task, fdr, guard, true, true, true, true, true, true, true, true, true);
    BfwsEngine eng(task, fdr, sg, nullptr, lm, guard, nullptr, true, true, &pot);

    // 1-BFWS and 2-BFWS with use_v29_bfws = true both solve cleanly with valid plans.
    {
        BfwsOptions o;
        o.max_width = 1;
        o.prune_above_width = true;
        o.use_landmarks = false;
        o.use_v22_bfws = true;
        o.use_v28_plateau = true;
        o.use_v29_bfws = true;
        o.deadline_sec = guard.elapsed_sec() + 5.0;
        SearchResult r;
        check(eng.run(task.initial_state, o, r) && r.status == SearchStatus::Solved,
              "v29 1-BFWS solves DTG + transfer task");
        check(verify_grounded_plan(task, r), "v29 1-BFWS DTG+transfer plan valid");
    }
    {
        BfwsOptions o;
        o.max_width = 2;
        o.prune_above_width = true;
        o.use_landmarks = true;
        o.use_v22_bfws = true;
        o.use_v28_plateau = true;
        o.use_v29_bfws = true;
        o.deadline_sec = guard.elapsed_sec() + 5.0;
        SearchResult r;
        check(eng.run(task.initial_state, o, r) && r.status == SearchStatus::Solved,
              "v29 2-BFWS solves DTG + transfer task");
        check(verify_grounded_plan(task, r), "v29 2-BFWS DTG+transfer plan valid");
    }

    std::cout << "PASS: test_bfws_pure_transfer_and_dtg\n";
}

// -----------------------------------------------------------------------------
// Test 4: Near-Goal Plateau Dead-End Probing + Tied-at-1 Win Extension (4B.4)
//         Constructs a 10-goal task with a deceptive destructive shortcut that
//         achieves 9 of 10 goals (g=1) while poisoning the 10th goal.
// -----------------------------------------------------------------------------
void test_bfws_near_goal_plateau_probe() {
    std::ostringstream dom, prob;
    dom << R"(
        (define (domain syn-neargoal-v29)
          (:requirements :strips :typing)
          (:types item)
          (:predicates
            (done ?i - item)
            (ready ?i - item)
            (safe-mode)
            (poisoned)
            (step1))
          (:action quick-do
            :parameters (?i - item)
            :precondition (ready ?i)
            :effect (and (done ?i) (not (safe-mode)) (poisoned)))
          (:action prepare-safe
            :parameters ()
            :precondition (safe-mode)
            :effect (step1))
          (:action safe-do
            :parameters (?i - item)
            :precondition (and (ready ?i) (step1) (safe-mode))
            :effect (done ?i))
          (:action finish-last
            :parameters (?i - item)
            :precondition (and (safe-mode) (step1))
            :effect (done ?i)))
    )";
    prob << "(define (problem syn-neargoal-v29-p1) (:domain syn-neargoal-v29)\n"
         << "  (:objects";
    for (int i = 0; i < 10; ++i) prob << " i" << i;
    prob << " - item)\n  (:init (safe-mode)";
    for (int i = 0; i < 9; ++i) prob << " (ready i" << i << ")";
    prob << ")\n  (:goal (and";
    for (int i = 0; i < 10; ++i) prob << " (done i" << i << ")";
    prob << ")))\n";

    ResourceGuard guard(15.0, fixture_memory_mb(2048));
    Task task = build_task(dom.str(), prob.str(), guard);
    FDREncoder fdr(task, guard);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);
    DeadEndNogoodDB nogoods(task, fdr, guard);
    nogoods.set_learning_enabled(true);
    BfwsEngine eng(task, fdr, sg, nullptr, lm, guard, &nogoods);

    BfwsOptions o;
    o.max_width = 2;
    o.prune_above_width = false;
    o.use_landmarks = true;
    o.use_v22_bfws = true;
    o.use_v28_plateau = true;
    o.use_v29_bfws = true;
    o.paused_goals = 1;
    o.deadline_sec = guard.elapsed_sec() + 3.0;
    o.extend_deadline_sec = guard.elapsed_sec() + 6.0;
    SearchResult r;
    check(eng.run(task.initial_state, o, r) && r.status == SearchStatus::Solved,
          "v29 dual-BFWS solves 10-goal deceptive near-goal dead-end task");
    check(verify_grounded_plan(task, r), "v29 near-goal dead-end plan valid");

    std::cout << "PASS: test_bfws_near_goal_plateau_probe\n";
}

// -----------------------------------------------------------------------------
// Test 5: Red-Black v0.29 (4C.1 Lazy RB, 4C.2 Near-Goal Extension,
//         4C.3 kMaxBlackVars = 512 & CE gate)
// -----------------------------------------------------------------------------
void test_red_black_v29_512_black_and_lazy() {
    // 5a. Build a synthetic task with 280 coupled non-invertible 2-value pairs
    //     so > 256 variables are genuinely black (non-invertible + mutually
    //     coupled or deleting preconditions).
    //     Specifically: 270 independent 3-value irreversible switches where each
    //     switch i has states (s0 i) -> (s1 i) -> (s2 i) AND a reversible cycle
    //     broken by consuming a 1-shot fuel/key (or non-invertible precondition
    //     on another var): var_i has a precondition on var_{i-1} being at s0
    //     before var_{i-1} moves to s1 (creating a causal dependency chain where
    //     moving var_{i-1} deletes var_i's precondition -> black variable!).
    constexpr int kN = 280;
    std::ostringstream dom, prob;
    dom << R"(
        (define (domain syn-rb512-v29)
          (:requirements :strips :typing)
          (:types node)
          (:predicates
            (p0 ?x - node)
            (p1 ?x - node)
            (prev ?a ?b - node))
          (:action flip
            :parameters (?a ?b - node)
            :precondition (and (prev ?a ?b) (p0 ?a) (p0 ?b))
            :effect (and (not (p0 ?b)) (p1 ?b)))
          (:action flip-first
            :parameters (?a - node)
            :precondition (p0 ?a)
            :effect (and (not (p0 ?a)) (p1 ?a))))
    )";
    prob << "(define (problem syn-rb512-v29-p1) (:domain syn-rb512-v29)\n"
         << "  (:objects";
    for (int i = 0; i < kN; ++i) prob << " n" << i;
    prob << " - node)\n  (:init";
    for (int i = 0; i < kN; ++i) prob << " (p0 n" << i << ")";
    for (int i = 0; i + 1 < kN; ++i) prob << " (prev n" << i << " n" << (i + 1) << ")";
    prob << ")\n  (:goal (and";
    for (int i = 0; i < kN; ++i) prob << " (p1 n" << i << ")";
    prob << ")))\n";

    ResourceGuard guard(15.0, fixture_memory_mb(2048));
    Task task = build_task(dom.str(), prob.str(), guard);
    FDREncoder fdr(task, guard);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);

    // Legacy enable_v29_rb = false caps black variables at 256.
    RedBlackEngine rb_off(task, fdr, sg, nullptr, lm, guard, nullptr,
                          /*enable_v18=*/true, /*potentials=*/nullptr,
                          /*acyclic_deadends=*/nullptr,
                          /*enable_v23_rb=*/true, /*enable_v24_rb=*/true,
                          /*enable_v25_rb=*/true, /*por=*/nullptr,
                          /*enable_v26_heur=*/true, /*enable_v26_budget=*/true,
                          /*enable_v28_rb=*/true, /*enable_v29_rb=*/false);
    check(rb_off.is_active(), "legacy RedBlackEngine active on 280-var chain");
    check(rb_off.num_black_vars() <= 256,
          "legacy RedBlackEngine caps black vars at 256");

    // v0.29 enable_v29_rb = true allows up to 512 black variables!
    RedBlackEngine rb_on(task, fdr, sg, nullptr, lm, guard, nullptr,
                         /*enable_v18=*/true, /*potentials=*/nullptr,
                         /*acyclic_deadends=*/nullptr,
                         /*enable_v23_rb=*/true, /*enable_v24_rb=*/true,
                         /*enable_v25_rb=*/true, /*por=*/nullptr,
                         /*enable_v26_heur=*/true, /*enable_v26_budget=*/true,
                         /*enable_v28_rb=*/true, /*enable_v29_rb=*/true);
    check(rb_on.is_active(), "v29 RedBlackEngine active on 280-var chain");
    check(rb_on.num_black_vars() > 256 && rb_on.num_black_vars() <= 512,
          "v29 RedBlackEngine raises kMaxBlackVars to 512 (>256 black vars painted)");

    RedBlackOptions ro;
    ro.use_landmarks = true;
    ro.use_v28_rb = true;
    ro.use_v29_rb = true;
    ro.paused_goals = 1;
    ro.deadline_sec = guard.elapsed_sec() + 5.0;
    ro.extend_deadline_sec = guard.elapsed_sec() + 8.0;
    SearchResult res;
    check(rb_on.run(task.initial_state, ro, res) && res.status == SearchStatus::Solved,
          "v29 RedBlackEngine solves 280-var reverse-order black chain cleanly");
    check(verify_grounded_plan(task, res), "v29 RedBlackEngine 280-var plan valid");

    // 5b. Conditional-effect task with v29 RB stays sound.
    const std::string ce_dom = R"(
        (define (domain syn-rb-ce-v29)
          (:requirements :strips :conditional-effects)
          (:predicates (a) (b) (c) (done))
          (:action step1
            :parameters ()
            :precondition (a)
            :effect (and (not (a)) (b) (when (c) (done)))))
    )";
    const std::string ce_prob = R"(
        (define (problem syn-rb-ce-v29-p1) (:domain syn-rb-ce-v29)
          (:init (a) (c))
          (:goal (and (b) (done))))
    )";
    Task ce_task = build_task(ce_dom, ce_prob, guard);
    FDREncoder ce_fdr(ce_task, guard);
    SuccessorGenerator ce_sg(ce_task, ce_fdr);
    LandmarkGraph ce_lm(ce_task, guard, &ce_fdr);
    RedBlackEngine ce_rb(ce_task, ce_fdr, ce_sg, nullptr, ce_lm, guard, nullptr,
                         true, nullptr, nullptr, true, true, true, nullptr,
                         true, true, true, true);
    if (ce_rb.is_active()) {
        SearchResult ce_res;
        RedBlackOptions ce_ro;
        ce_ro.use_v29_rb = true;
        ce_ro.deadline_sec = guard.elapsed_sec() + 3.0;
        check(ce_rb.run(ce_task.initial_state, ce_ro, ce_res) &&
                  ce_res.status == SearchStatus::Solved,
              "v29 RedBlackEngine solves conditional-effect task soundly");
        check(verify_grounded_plan(ce_task, ce_res), "v29 RB CE plan valid");
    }

    std::cout << "PASS: test_red_black_v29_512_black_and_lazy\n";
}

// -----------------------------------------------------------------------------
// Test 6: Search Scheduling, 1b Gating, Monotonic Progress, RSS-Primary Cap,
//         Q_RES Tight-Slack Gating, and Soundness on Unsolvable Tasks (4D)
// -----------------------------------------------------------------------------
void test_search_v29_scheduling_and_soundness() {
    check(v29_detail::test_v29_probe_mem_cap_rss_primary(),
          "compute_probe_mem_cap uses RSS-primary headroom with 86% VSize soft guard and 64% cap_hi");
    check(v29_detail::test_v29_defer_unwind_monotonic_selftest(),
          "defer_unwind=initial tracks true monotonic progress across basin-escape resync & suspend");

    // 6a. 1b gating selftest + end-to-end run_gbfs on a transport task.
    const std::string dom = R"(
        (define (domain syn-sched-v29)
          (:requirements :strips :typing)
          (:types loc pkg)
          (:predicates (truck-at ?l - loc) (road ?a ?b - loc)
                       (pkg-at ?p - pkg ?l - loc) (in-truck ?p - pkg))
          (:action drive
            :parameters (?a ?b - loc)
            :precondition (and (truck-at ?a) (road ?a ?b))
            :effect (and (not (truck-at ?a)) (truck-at ?b)))
          (:action load
            :parameters (?p - pkg ?l - loc)
            :precondition (and (truck-at ?l) (pkg-at ?p ?l))
            :effect (and (not (pkg-at ?p ?l)) (in-truck ?p)))
          (:action unload
            :parameters (?p - pkg ?l - loc)
            :precondition (and (truck-at ?l) (in-truck ?p))
            :effect (and (not (in-truck ?p)) (pkg-at ?p ?l))))
    )";
    const std::string prob = R"(
        (define (problem syn-sched-v29-p1) (:domain syn-sched-v29)
          (:objects l0 l1 l2 l3 - loc p0 p1 p2 - pkg)
          (:init (truck-at l0)
                 (road l0 l1) (road l1 l0) (road l1 l2) (road l2 l1) (road l2 l3) (road l3 l2)
                 (pkg-at p0 l1) (pkg-at p1 l2) (pkg-at p2 l3))
          (:goal (and (pkg-at p0 l3) (pkg-at p1 l0) (pkg-at p2 l1))))
    )";

    {
        ResourceGuard guard(15.0, fixture_memory_mb(2048));
        Task task = build_task(dom, prob, guard);
        check(v29_detail::test_v29_1b_gating_selftest(task, guard),
              "1b deep-horizon complete gating suppresses on BFWS lead / RB champion");

        ProbeOptions probes;
        probes.v29_search_sched = true;
        probes.v29_decoupled_rev = true;
        probes.v29_pot_cover = true;
        probes.v29_agenda_graph = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        check(res.status == SearchStatus::Solved, "run_gbfs v29 solves transport task");
        check(verify_grounded_plan(task, res), "run_gbfs v29 transport plan valid");
    }

    // 6b. Soundness on genuinely unsolvable task (must return Unsolvable, never Solved).
    const std::string unsat_dom = R"(
        (define (domain syn-unsat-v29)
          (:requirements :strips)
          (:predicates (a) (b) (c))
          (:action flip
            :parameters ()
            :precondition (a)
            :effect (and (not (a)) (b))))
    )";
    const std::string unsat_prob = R"(
        (define (problem syn-unsat-v29-p1) (:domain syn-unsat-v29)
          (:init (a))
          (:goal (and (a) (b) (c))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(1024));
        Task task = build_task(unsat_dom, unsat_prob, guard);
        ProbeOptions probes;
        probes.v29_search_sched = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        check(res.status == SearchStatus::Unsolvable,
              "run_gbfs v29 soundly proves unsolvable task Unsolvable");
    }

    // 6c. Loose-slack resource task (tests Q_RES tight-slack gating in run_gbfs).
    const std::string res_dom = R"(
        (define (domain syn-loose-slack-v29)
          (:requirements :strips :typing)
          (:types cell level)
          (:predicates (at ?c - cell) (adj ?a ?b - cell)
                       (fuel ?l - level) (dec ?hi ?lo - level))
          (:action drive
            :parameters (?a ?b - cell ?hi ?lo - level)
            :precondition (and (at ?a) (adj ?a ?b) (fuel ?hi) (dec ?hi ?lo))
            :effect (and (not (at ?a)) (at ?b) (not (fuel ?hi)) (fuel ?lo))))
    )";
    const std::string res_prob = R"(
        (define (problem syn-loose-slack-v29-p1) (:domain syn-loose-slack-v29)
          (:objects c0 c1 c2 c3 - cell f0 f1 f2 f3 f4 f5 f6 f7 f8 f9 f10 - level)
          (:init (at c0) (fuel f10)
                 (adj c0 c1) (adj c1 c2) (adj c2 c3)
                 (dec f10 f9) (dec f9 f8) (dec f8 f7) (dec f7 f6) (dec f6 f5)
                 (dec f5 f4) (dec f4 f3) (dec f3 f2) (dec f2 f1) (dec f1 f0))
          (:goal (at c3)))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(1024));
        Task task = build_task(res_dom, res_prob, guard);
        ProbeOptions probes;
        probes.agenda = false;
        probes.bfws = false;
        probes.red_black = false;
        probes.decoupled = false;
        probes.v29_search_sched = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        check(res.status == SearchStatus::Solved,
              "run_gbfs v29 solves loose-slack resource task cleanly");
        check(verify_grounded_plan(task, res), "run_gbfs v29 loose-slack plan valid");
    }

    std::cout << "PASS: test_search_v29_scheduling_and_soundness\n";
}

} // namespace

int main() {
    test_split_lock_transparent_novelty();
    test_bfws_nov2_16mib_and_reset();
    test_bfws_pure_transfer_and_dtg();
    test_bfws_near_goal_plateau_probe();
    test_red_black_v29_512_black_and_lazy();
    test_search_v29_scheduling_and_soundness();
    std::cout << "ALL v0.29 SEARCH/BFWS/RB TESTS PASSED\n";
    return 0;
}
