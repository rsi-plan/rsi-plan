#include "bfws.hpp"
#include "fdr.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "landmarks.hpp"
#include "parser.hpp"
#include "por_oneshot.hpp"
#include "red_black.hpp"
#include "resource_guard.hpp"
#include "restart.hpp"
#include "search.hpp"
#include "successor_generator.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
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

std::size_t parse_r_evals_from_trace(const std::string& trace_text) {
    const std::string key = "r_evals=";
    const std::size_t pos = trace_text.rfind(key);
    if (pos == std::string::npos) return 0ULL;
    const char* p = trace_text.c_str() + pos + key.size();
    return static_cast<std::size_t>(std::strtoull(p, nullptr, 10));
}

// -----------------------------------------------------------------------------
// Test 1: Red-Black capacity-release tracking (positive + adversarial)
// -----------------------------------------------------------------------------
void test_rb_capacity_release() {
    ResourceGuard guard(15.0);

    // 1a. Positive test (condition a): zero-cost capacity-reclaim pool (30 items + ds=3 black
    //     capacity counter, where occupied(?i) variables are painted RED while cap-at is BLACK
    //     and non-goal). Executing heavy-work requires cap=c2 (two free capacity slots).
    //     - With BOTH i28 and i29 occupied: rb_v26 repairs cap c0->c1->c2 using two DISTINCT
    //       reclaim ops (i28 and i29) with 0 conflicts (h=3).
    //     - With ONLY i29 occupied: v25 falsely double-reclaims i29 (h=3, 0 conflicts), while
    //       v26 blocks free double-reclaim, exercises rb_release_undo_ rollback, and incurs a
    //       conflict (h_v26 > h_v25).
    const std::string pool_domain = R"(
        (define (domain cap-pool)
          (:requirements :strips :typing :action-costs)
          (:types item cap)
          (:predicates
            (cap-at ?c - cap)
            (cap-dec ?hi ?lo - cap)
            (cap-inc ?lo ?hi - cap)
            (is-full ?c - cap)
            (is-empty ?c - cap)
            (occupied ?i - item)
            (done ?i - item))
          (:functions (total-cost) - number)
          (:action acquire
            :parameters (?i - item ?hi ?lo - cap)
            :precondition (and (cap-at ?hi) (cap-dec ?hi ?lo))
            :effect (and (not (cap-at ?hi)) (cap-at ?lo)
                         (occupied ?i)
                         (increase (total-cost) 1)))
          (:action heavy-work
            :parameters (?i - item ?cf ?ce - cap)
            :precondition (and (cap-at ?cf) (is-full ?cf) (is-empty ?ce))
            :effect (and (not (cap-at ?cf)) (cap-at ?ce)
                         (done ?i)
                         (increase (total-cost) 2)))
          (:action reclaim
            :parameters (?i - item ?lo ?hi - cap)
            :precondition (and (cap-at ?lo) (cap-inc ?lo ?hi) (occupied ?i))
            :effect (and (not (cap-at ?lo)) (cap-at ?hi)
                         (not (occupied ?i))
                         (increase (total-cost) 0))))
    )";
    std::ostringstream pool_prob_ss;
    pool_prob_ss << "(define (problem cap-pool-p1) (:domain cap-pool)\n  (:objects ";
    for (int i = 0; i < 30; ++i) pool_prob_ss << "i" << i << " ";
    pool_prob_ss << "- item c0 c1 c2 - cap)\n  (:init (= (total-cost) 0) (cap-at c0) "
                 << "(is-empty c0) (is-full c2) "
                 << "(cap-dec c2 c1) (cap-dec c1 c0) (cap-inc c0 c1) (cap-inc c1 c2) "
                 << "(occupied i28) (occupied i29))\n"
                 << "  (:goal (done i27))\n"
                 << "  (:metric minimize (total-cost)))\n";
    {
        Task task = build_task(pool_domain, pool_prob_ss.str(), guard);
        H2Result h2 = run_h2_pruning(task, guard, 0.5);
        const H2Result* h2_ptr = h2.computed ? &h2 : nullptr;
        FDREncoder fdr(task, guard, h2_ptr);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr, h2_ptr);

        RedBlackEngine rb_v26(task, fdr, sg, nullptr, lm, guard, nullptr,
                              true, nullptr, nullptr, true, true, true, nullptr,
                              /*enable_v26_heur=*/true, /*enable_v26_budget=*/true);
        RedBlackEngine rb_v25(task, fdr, sg, nullptr, lm, guard, nullptr,
                              true, nullptr, nullptr, true, true, true, nullptr,
                              /*enable_v26_heur=*/false, /*enable_v26_budget=*/true);

        check(rb_v26.is_active(), "cap-pool rb_v26 active");
        check(rb_v25.is_active(), "cap-pool rb_v25 active");

        // With BOTH i28 and i29 occupied, rb_v26 reclaims two DISTINCT items + heavy-work (h=3).
        std::vector<std::uint64_t> pk_two(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk_two.data());
        std::vector<int> plan_two, pref_two;
        const double h_two = rb_v26.evaluate(task.initial_state, pk_two.data(), plan_two, pref_two);
        check(std::fabs(h_two - 3.0) < 1e-9, "cap-pool v26 solves 2-occupied state with h=3");
        check(plan_two.size() == 3ULL, "cap-pool v26 3-step plan");
        check(std::string(task.op_name(plan_two[0])).substr(0, 11) !=
                  std::string(task.op_name(plan_two[1])).substr(0, 11),
              "cap-pool v26 reclaims two distinct items rather than double-reclaiming one");

        // On a depleted state (cap=c0, ONLY i29 occupied): v25 falsely double-reclaims i29 (h=3),
        // while v26 blocks double-reclaim, rolls back cleanly, and incurs a conflict (h_v26 > h_v25).
        WorkingState ws_one = task.initial_state;
        for (int f = 0; f < task.num_base_facts; ++f) {
            if (task.fact_names[static_cast<std::size_t>(f)].find("occupied i28") != std::string::npos) {
                ws_one.clear(f);
            }
        }
        std::vector<std::uint64_t> pk_one(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_one, pk_one.data());
        std::vector<int> p26_one, pref26_one, p25_one, pref25_one;
        const double h26_one = rb_v26.evaluate(ws_one, pk_one.data(), p26_one, pref26_one);
        const double h25_one = rb_v25.evaluate(ws_one, pk_one.data(), p25_one, pref25_one);
        check(h26_one > h25_one, "cap-pool v26 detects missing second capacity slot (h_v26 > h_v25)");

        // Verify full RB-GBFS solves cleanly and passes concrete verification.
        SearchResult res;
        RedBlackOptions ro;
        ro.use_landmarks = true;
        ro.use_lookahead = true;
        ro.use_v26_por_mem = true;
        ro.use_v26_heur = true;
        ro.deadline_sec = guard.elapsed_sec() + 5.0;
        check(rb_v26.run(task.initial_state, ro, res), "cap-pool solved by rb-gbfs (v26)");
        check(res.status == SearchStatus::Solved, "cap-pool status solved");
        check(verify_grounded_plan(task, res), "cap-pool plan verified");
    }

    // 1b. Positive test (condition b): unit-cost shared multi-item pool (>= 2 distinct non-goal
    //     release facts sharing the same (bi, b_src -> b_dst) transition).
    const std::string shared_pool_domain = R"(
        (define (domain shared-pool)
          (:requirements :strips :typing)
          (:types item cap)
          (:predicates
            (cap-at ?c - cap)
            (cap-dec ?hi ?lo - cap)
            (cap-inc ?lo ?hi - cap)
            (is-full ?c - cap)
            (is-empty ?c - cap)
            (held ?i - item)
            (done ?i - item))
          (:action load-item
            :parameters (?i - item ?hi ?lo - cap)
            :precondition (and (cap-at ?hi) (cap-dec ?hi ?lo))
            :effect (and (not (cap-at ?hi)) (cap-at ?lo) (held ?i)))
          (:action heavy-load
            :parameters (?i - item ?cf ?ce - cap)
            :precondition (and (cap-at ?cf) (is-full ?cf) (is-empty ?ce))
            :effect (and (not (cap-at ?cf)) (cap-at ?ce) (done ?i)))
          (:action release-item
            :parameters (?i - item ?lo ?hi - cap)
            :precondition (and (cap-at ?lo) (cap-inc ?lo ?hi) (held ?i))
            :effect (and (not (cap-at ?lo)) (cap-at ?hi) (not (held ?i)))))
    )";
    std::ostringstream shared_prob_ss;
    shared_prob_ss << "(define (problem shared-pool-p1) (:domain shared-pool)\n  (:objects ";
    for (int i = 0; i < 30; ++i) shared_prob_ss << "a" << i << " ";
    shared_prob_ss << "- item c0 c1 c2 - cap)\n  (:init (cap-at c0) (is-empty c0) (is-full c2) "
                   << "(cap-dec c2 c1) (cap-dec c1 c0) (cap-inc c0 c1) (cap-inc c1 c2) "
                   << "(held a28) (held a29))\n"
                   << "  (:goal (done a27)))\n";
    {
        Task task = build_task(shared_pool_domain, shared_prob_ss.str(), guard);
        H2Result h2 = run_h2_pruning(task, guard, 0.5);
        const H2Result* h2_ptr = h2.computed ? &h2 : nullptr;
        FDREncoder fdr(task, guard, h2_ptr);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr, h2_ptr);

        RedBlackEngine rb_v26(task, fdr, sg, nullptr, lm, guard, nullptr,
                              true, nullptr, nullptr, true, true, true, nullptr,
                              /*enable_v26_heur=*/true, /*enable_v26_budget=*/true);
        RedBlackEngine rb_v25(task, fdr, sg, nullptr, lm, guard, nullptr,
                              true, nullptr, nullptr, true, true, true, nullptr,
                              /*enable_v26_heur=*/false, /*enable_v26_budget=*/true);
        check(rb_v26.is_active(), "shared-pool rb_v26 active");

        WorkingState ws_one = task.initial_state;
        for (int f = 0; f < task.num_base_facts; ++f) {
            if (task.fact_names[static_cast<std::size_t>(f)].find("held a28") != std::string::npos) {
                ws_one.clear(f);
            }
        }
        std::vector<std::uint64_t> pk_one(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_one, pk_one.data());
        std::vector<int> p26, pr26, p25, pr25;
        const double h26 = rb_v26.evaluate(ws_one, pk_one.data(), p26, pr26);
        const double h25 = rb_v25.evaluate(ws_one, pk_one.data(), p25, pr25);
        check(h26 > h25, "shared-pool condition (b) activates cap-release (h_v26 > h_v25)");

        SearchResult res;
        RedBlackOptions ro;
        ro.use_v26_por_mem = true;
        ro.use_v26_heur = true;
        ro.deadline_sec = guard.elapsed_sec() + 5.0;
        check(rb_v26.run(task.initial_state, ro, res), "shared-pool solved by rb-gbfs");
        check(res.status == SearchStatus::Solved, "shared-pool status solved");
        check(verify_grounded_plan(task, res), "shared-pool plan verified");
    }

    // 1c. Adversarial test: reversible single-container counter chain (unit cost, single
    //     binary red fact per (bi, b_src, b_dst)). Must NOT falsely trigger cap-release and
    //     must solve cleanly without degrading h^RB.
    const std::string rev_chain_domain = R"(
        (define (domain rev-container)
          (:requirements :strips :typing)
          (:types lvl)
          (:predicates
            (level ?l - lvl)
            (up ?a ?b - lvl)
            (down ?a ?b - lvl)
            (primed)
            (sealed))
          (:action fill
            :parameters (?a ?b - lvl)
            :precondition (and (level ?a) (up ?a ?b))
            :effect (and (not (level ?a)) (level ?b) (primed)))
          (:action drain
            :parameters (?a ?b - lvl)
            :precondition (and (level ?a) (down ?a ?b) (primed))
            :effect (and (not (level ?a)) (level ?b) (not (primed))))
          (:action reprime
            :parameters (?l - lvl)
            :precondition (level ?l)
            :effect (primed))
          (:action seal
            :parameters (?l - lvl)
            :precondition (and (level ?l) (primed))
            :effect (sealed)))
    )";
    const std::string rev_chain_problem = R"(
        (define (problem rev-container-p1) (:domain rev-container)
          (:objects l0 l1 l2 - lvl)
          (:init
            (level l2)
            (up l0 l1) (up l1 l2)
            (down l2 l1) (down l1 l0)
            (primed))
          (:goal (and (level l0) (sealed))))
    )";
    {
        Task task = build_task(rev_chain_domain, rev_chain_problem, guard);
        H2Result h2 = run_h2_pruning(task, guard, 0.5);
        const H2Result* h2_ptr = h2.computed ? &h2 : nullptr;
        FDREncoder fdr(task, guard, h2_ptr);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr, h2_ptr);

        RedBlackEngine rb_v26(task, fdr, sg, nullptr, lm, guard, nullptr,
                              true, nullptr, nullptr, true, true, true, nullptr,
                              /*enable_v26_heur=*/true, /*enable_v26_budget=*/true);
        RedBlackEngine rb_v25(task, fdr, sg, nullptr, lm, guard, nullptr,
                              true, nullptr, nullptr, true, true, true, nullptr,
                              /*enable_v26_heur=*/false, /*enable_v26_budget=*/true);
        check(rb_v26.is_active(), "rev-container rb_v26 active");

        std::vector<std::uint64_t> pk0(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk0.data());
        std::vector<int> p26, pref26, p25, pref25;
        const double h26 = rb_v26.evaluate(task.initial_state, pk0.data(), p26, pref26);
        const double h25 = rb_v25.evaluate(task.initial_state, pk0.data(), p25, pref25);
        check(std::fabs(h26 - h25) < 1e-9,
              "rev-container v26 must NOT falsely activate cap-release on single-container chain");

        SearchResult res;
        RedBlackOptions ro;
        ro.use_v26_por_mem = true;
        ro.use_v26_heur = true;
        ro.deadline_sec = guard.elapsed_sec() + 5.0;
        check(rb_v26.run(task.initial_state, ro, res), "rev-container solved by rb-gbfs");
        check(res.status == SearchStatus::Solved, "rev-container status solved");
        check(verify_grounded_plan(task, res), "rev-container plan verified");
    }

    // 1d. Soundness test for RB tiered lazy-edge memory shedding:
    //     Use a very tight max_bytes on a high-branching (>64 ops) solvable task to exercise
    //     soft_mem_shed without ever producing a false Unsolvable.
    {
        std::ostringstream dom;
        dom << "(define (domain wide-branch)\n"
            << "  (:requirements :strips :typing)\n"
            << "  (:types slot tok)\n"
            << "  (:predicates (at ?t - tok ?s - slot) (linked ?a ?b - slot) (marked ?s - slot) (done))\n"
            << "  (:action move\n"
            << "    :parameters (?t - tok ?a ?b - slot)\n"
            << "    :precondition (and (at ?t ?a) (linked ?a ?b))\n"
            << "    :effect (and (not (at ?t ?a)) (at ?t ?b)))\n"
            << "  (:action mark\n"
            << "    :parameters (?s - slot)\n"
            << "    :precondition ()\n"
            << "    :effect (marked ?s))\n"
            << "  (:action finish\n"
            << "    :parameters (?t - tok ?s - slot)\n"
            << "    :precondition (and (at ?t ?s) (marked ?s))\n"
            << "    :effect (done)))\n";
        std::ostringstream prob;
        prob << "(define (problem wide-branch-p1) (:domain wide-branch)\n"
             << "  (:objects t1 - tok ";
        for (int i = 0; i < 80; ++i) prob << "s" << i << " ";
        prob << "- slot)\n  (:init (at t1 s0) (linked s0 s1) (linked s1 s2) (linked s2 s3))\n"
             << "  (:goal (and (at t1 s3) (done))))\n";

        Task task = build_task(dom.str(), prob.str(), guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        RedBlackEngine rb(task, fdr, sg, nullptr, lm, guard, nullptr,
                          true, nullptr, nullptr, true, true, true, nullptr, true, true);
        if (rb.is_active()) {
            SearchResult res;
            RedBlackOptions ro;
            ro.use_v26_por_mem = true;
            ro.use_v26_heur = true;
            ro.max_bytes = 2048ULL; // Force soft_mem_shed immediately
            ro.deadline_sec = guard.elapsed_sec() + 2.0;
            const bool done = rb.run(task.initial_state, ro, res);
            check(res.status != SearchStatus::Unsolvable,
                  "RB memory shedding must NEVER emit false Unsolvable on solvable task");
            if (done) {
                check(res.status == SearchStatus::Solved, "wide-branch solved if done");
                check(verify_grounded_plan(task, res), "wide-branch plan verified");
            }
        }
    }
    std::cout << "PASS: test_rb_capacity_release\n";
}

// -----------------------------------------------------------------------------
// Test 2: Single-goal / zero-landmark BFWS partitioning & plateau R_G refresh
// -----------------------------------------------------------------------------
void test_single_goal_bfws() {
    ResourceGuard guard(15.0);

    // Build a 1-goal task with 5 parallel disjoint paths of length 12 (exceeding max disjunctive
    // landmark arity 4 so NO intermediate fact or disjunction is a landmark: lm_count <= 2)
    // plus side distractors so BFWS explores depth >= 8 before reaching the goal.
    std::ostringstream dom;
    dom << "(define (domain single-goal-paths)\n"
        << "  (:requirements :strips :typing)\n"
        << "  (:types node)\n"
        << "  (:predicates (at ?n - node) (edge ?a ?b - node) (goal-node ?n - node) (reached))\n"
        << "  (:action step\n"
        << "    :parameters (?a ?b - node)\n"
        << "    :precondition (and (at ?a) (edge ?a ?b))\n"
        << "    :effect (and (not (at ?a)) (at ?b)))\n"
        << "  (:action claim\n"
        << "    :parameters (?n - node)\n"
        << "    :precondition (and (at ?n) (goal-node ?n))\n"
        << "    :effect (reached)))\n";

    std::ostringstream prob;
    prob << "(define (problem single-goal-p1) (:domain single-goal-paths)\n"
         << "  (:objects start goal ";
    for (int k = 0; k < 5; ++k) {
        for (int i = 1; i <= 60; ++i) prob << "p" << k << "_" << i << " ";
    }
    prob << "- node)\n  (:init (at start) (goal-node goal)\n";
    for (int k = 0; k < 5; ++k) {
        prob << "    (edge start p" << k << "_1)\n";
        for (int i = 1; i < 60; ++i) {
            prob << "    (edge p" << k << "_" << i << " p" << k << "_" << (i + 1) << ")\n";
        }
        prob << "    (edge p" << k << "_60 goal)\n";
    }
    prob << "  )\n  (:goal (reached)))\n";

    Task task = build_task(dom.str(), prob.str(), guard);
    FDREncoder fdr(task, guard);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);
    check(lm.num_landmarks() <= 2, "single-goal parallel paths have <= 2 landmarks");

    BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

    // 2a. Verify plateau R_G refresh triggers (r_evals > 1) when use_hff_partition = false,
    //     use_landmarks = false, and use_v26_heur = true.
    {
        SearchResult res;
        BfwsOptions o;
        o.max_width = 1;
        o.prune_above_width = true;
        o.use_landmarks = false;
        o.use_hff_partition = false;
        o.use_v24_chains = false; // Keep individual depths so depth >= 8 triggers plateau refresh
        o.use_v26_heur = true;
        o.deadline_sec = guard.elapsed_sec() + 5.0;
        o.trace = true;
        o.phase_name = "1-bfws-rg-refresh";

        std::ostringstream captured;
        std::streambuf* old_err = std::cerr.rdbuf(captured.rdbuf());
        const bool solved = eng.run(task.initial_state, o, res);
        std::cerr.rdbuf(old_err);

        check(solved && res.status == SearchStatus::Solved,
              "single-goal 1-bfws with R_G refresh solved");
        check(verify_grounded_plan(task, res), "single-goal R_G refresh plan verified");
        const std::size_t r_evals = parse_r_evals_from_trace(captured.str());
        check(r_evals > 1ULL, "single-goal R_G plateau refresh must fire (r_evals > 1)");
    }

    // 2b. Verify 1-BFWS with h_FF partitioning solves cleanly on single-goal zero-LM task.
    {
        SearchResult res;
        BfwsOptions o;
        o.max_width = 1;
        o.prune_above_width = true;
        o.use_landmarks = false;
        o.use_hff_partition = true;
        o.use_v26_heur = true;
        o.deadline_sec = guard.elapsed_sec() + 5.0;
        o.phase_name = "1-bfws-hff";

        check(eng.run(task.initial_state, o, res), "single-goal 1-bfws(h_FF) solved");
        check(res.status == SearchStatus::Solved, "single-goal 1-bfws(h_FF) status solved");
        check(verify_grounded_plan(task, res), "single-goal 1-bfws(h_FF) plan verified");
    }

    // 2c. End-to-end run_gbfs with v26_heur_deadends solves single-goal zero-LM task cleanly.
    {
        ProbeOptions probes;
        probes.agenda = false;
        probes.v26_heur_deadends = true;
        probes.v26_budget_inv = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        check(res.status == SearchStatus::Solved, "single-goal run_gbfs solved");
        check(verify_grounded_plan(task, res), "single-goal run_gbfs plan verified");
    }
    std::cout << "PASS: test_single_goal_bfws\n";
}

// -----------------------------------------------------------------------------
// Test 3: Budget-invariance verification (60s vs 1800s)
// -----------------------------------------------------------------------------
void test_budget_invariance() {
    auto near_eq = [](double a, double b) noexcept { return std::fabs(a - b) < 1e-12; };

    for (double start : {0.0, 0.75, 2.5}) {
        for (double target : {10.5, 6.0, 5.0}) {
            const double cp60 = RestartPolicy::compute_initial_checkpoint(start, 60.0, target);
            const double cp1800 = RestartPolicy::compute_initial_checkpoint(start, 1800.0, target);
            check(near_eq(cp60, cp1800), "initial checkpoint must be identical at 60s vs 1800s");
            check(near_eq(cp60, start + target), "initial checkpoint equals start + target");

            const double pat60 =
                RestartPolicy::compute_initial_patience(start, 60.0, cp60 - start);
            const double pat1800 =
                RestartPolicy::compute_initial_patience(start, 1800.0, cp1800 - start);
            check(near_eq(pat60, pat1800), "initial patience must be identical at 60s vs 1800s");
            check(near_eq(pat60, 6.5), "initial patience equals 6.5s for rem >= 36.12s");

            RestartPolicy pol60(SearchPhase::Default, start, 60.0, true, 0.0, cp60, pat60);
            RestartPolicy pol1800(SearchPhase::Default, start, 1800.0, true, 0.0, cp1800, pat1800);
            check(near_eq(pol60.patience(), pol1800.patience()),
                  "RestartPolicy::patience identical at 60s vs 1800s");
            check(near_eq(pol60.initial_probe_at(), pol1800.initial_probe_at()),
                  "RestartPolicy::initial_probe_at identical at 60s vs 1800s");

            // Must NOT prematurely suspend at start + 5.5s when target == 10.5s,
            // and MUST suspend promptly at start + 6.5s if stalled without progress.
            if (target >= 10.0) {
                check(!pol60.should_restart(start + 5.5, false),
                      "60s policy must not suspend prematurely at +5.5s");
                check(!pol1800.should_restart(start + 5.5, false),
                      "1800s policy must not suspend prematurely at +5.5s");
                check(pol60.should_restart(start + 6.5, false),
                      "60s stalled policy suspends promptly at +6.5s");
                check(pol1800.should_restart(start + 6.5, false),
                      "1800s stalled policy suspends promptly at +6.5s");
            }
            // Must trigger identically right at the scheduled checkpoint.
            check(pol60.should_restart(cp60, false), "60s policy suspends at checkpoint");
            check(pol1800.should_restart(cp1800, false), "1800s policy suspends at checkpoint");
        }
    }

    // Round-1 probe patience invariance for classic phases (TypeLookahead / FactNovelty / Layered / Diversified).
    for (SearchPhase ph :
         {SearchPhase::TypeLookahead, SearchPhase::FactNovelty, SearchPhase::Layered, SearchPhase::Diversified}) {
        const double p60 = RestartPolicy::compute_probe_patience(ph, 24.0);
        const double p1800 = RestartPolicy::compute_probe_patience(ph, 1764.0);
        check(near_eq(p60, p1800), "probe patience must be identical at 60s vs 1800s");
        const double expected = (ph == SearchPhase::TypeLookahead) ? 7.0 : 5.0;
        check(near_eq(p60, expected), "probe patience equals expected fixed target");
    }

    // Budget-invariant extend() capping via max_extend_sec on leading probe trials.
    {
        RestartPolicy p60(SearchPhase::TypeLookahead, 30.0, 60.0, true, 38.5, 0.0, 7.0, 3.5);
        RestartPolicy p1800(SearchPhase::TypeLookahead, 30.0, 1800.0, true, 38.5, 0.0, 7.0, 3.5);
        const Progress trial{2, 4};
        const Progress paused{5, 10};
        check(p60.extend(38.5, false, trial, paused), "60s trial extends cleanly");
        check(p1800.extend(38.5, false, trial, paused), "1800s trial extends cleanly");
        check(near_eq(p60.return_by(), p1800.return_by()),
              "extended return_by identical at 60s vs 1800s");
        check(near_eq(p60.return_by(), 42.0), "extended return_by capped at +3.5s");
        check(near_eq(p60.patience(), p1800.patience()),
              "extended patience identical at 60s vs 1800s");

        // max_extend_sec == 0.0 (and near-zero positive) must strictly forbid extension.
        RestartPolicy z60(SearchPhase::FactNovelty, 30.0, 60.0, true, 38.5, 0.0, 4.5, 0.0);
        RestartPolicy z1800(SearchPhase::FactNovelty, 30.0, 1800.0, true, 38.5, 0.0, 4.5, 0.0);
        RestartPolicy z_eps(SearchPhase::FactNovelty, 30.0, 60.0, true, 38.5, 0.0, 4.5, 1e-12);
        check(!z60.extend(38.5, false, trial, paused),
              "max_extend_sec=0.0 must refuse extension at 60s");
        check(!z1800.extend(38.5, false, trial, paused),
              "max_extend_sec=0.0 must refuse extension at 1800s");
        check(!z_eps.extend(38.5, false, trial, paused),
              "near-zero positive max_extend_sec must refuse extension");
        check(near_eq(z60.return_by(), 38.5), "refused extension preserves return_by");
        check(near_eq(z1800.return_by(), 38.5), "refused extension preserves return_by at 1800s");
        check(near_eq(z60.patience(), 4.5), "refused extension preserves patience");

        // max_extend_sec == -1.0 (and default sentinel) extends uncapped by (deadline - now) / 2.
        RestartPolicy u60(SearchPhase::FactNovelty, 30.0, 60.0, true, 38.5, 0.0, 4.5, -1.0);
        RestartPolicy u1800(SearchPhase::FactNovelty, 30.0, 1800.0, true, 38.5, 0.0, 4.5, -1.0);
        RestartPolicy u_def(SearchPhase::FactNovelty, 30.0, 60.0, true, 38.5, 0.0, 4.5);
        check(u60.extend(38.5, false, trial, paused), "max_extend_sec=-1.0 extends uncapped at 60s");
        check(u1800.extend(38.5, false, trial, paused),
              "max_extend_sec=-1.0 extends uncapped at 1800s");
        check(u_def.extend(38.5, false, trial, paused),
              "default max_extend_sec extends uncapped");
        check(near_eq(u60.return_by(), 38.5 + (60.0 - 38.5) / 2.0),
              "uncapped 60s extension equals (deadline - now) / 2");
        check(near_eq(u1800.return_by(), 38.5 + (1800.0 - 38.5) / 2.0),
              "uncapped 1800s extension equals (deadline - now) / 2");
        check(near_eq(u_def.return_by(), u60.return_by()),
              "default sentinel matches explicit -1.0");
        check(!u60.extend(40.0, false, trial, paused),
              "second extend() must still be refused after uncapped extension");
    }

    // Short-budget graceful clamping (rem = 15s -> checkpoint = 5.25s, patience = 4.0s).
    {
        const double cp15 = RestartPolicy::compute_initial_checkpoint(0.0, 15.0, 10.5);
        const double pat15 = RestartPolicy::compute_initial_patience(0.0, 15.0, cp15);
        check(near_eq(cp15, 5.25), "short-budget checkpoint clamped to rem*0.35");
        check(near_eq(pat15, 4.0), "short-budget patience floored at 4.0s");
    }

    std::cout << "PASS: test_budget_invariance\n";
}

// -----------------------------------------------------------------------------
// Test 4: End-to-end run_gbfs with CommutativeOneShotPOR (12-slot task + unsolvable)
// -----------------------------------------------------------------------------
void test_commutative_oneshot_por_gbfs() {
    // 4a. Solvable 12-slot commutative one-shot choice task (12 independent slots,
    //     2 mutually exclusive actions per slot, exact cost 12).
    const std::string por_domain = R"(
        (define (domain choice-slots)
          (:requirements :strips :typing :action-costs)
          (:types slot)
          (:predicates
            (avail ?s - slot)
            (used-a ?s - slot)
            (used-b ?s - slot)
            (done-a ?s - slot)
            (done-b ?s - slot))
          (:functions (total-cost) - number)
          (:action pick-a
            :parameters (?s - slot)
            :precondition (avail ?s)
            :effect (and (not (avail ?s)) (used-a ?s) (done-a ?s)
                         (increase (total-cost) 1)))
          (:action pick-b
            :parameters (?s - slot)
            :precondition (avail ?s)
            :effect (and (not (avail ?s)) (used-b ?s) (done-b ?s)
                         (increase (total-cost) 1))))
    )";
    {
        ResourceGuard guard(15.0);
        std::ostringstream prob;
        prob << "(define (problem choice-12) (:domain choice-slots)\n  (:objects ";
        for (int i = 0; i < 12; ++i) prob << "s" << i << " ";
        prob << "- slot)\n  (:init (= (total-cost) 0)";
        for (int i = 0; i < 12; ++i) prob << " (avail s" << i << ")";
        prob << ")\n  (:goal (and";
        for (int i = 0; i < 12; ++i) {
            prob << ((i % 2 == 0) ? " (done-a s" : " (done-b s") << i << ")";
        }
        prob << "))\n  (:metric minimize (total-cost)))\n";

        Task task = build_task(por_domain, prob.str(), guard);
        ProbeOptions probes;
        probes.agenda = false;
        probes.v26_por_mem = true;
        probes.v26_budget_inv = true;
        probes.v26_heur_deadends = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        check(res.status == SearchStatus::Solved, "12-slot commutative POR task solved");
        check(verify_grounded_plan(task, res), "12-slot commutative POR plan verified");
        check(res.plan.size() == 12ULL, "12-slot commutative POR exact plan length 12");
        check(std::fabs(res.plan_cost - 12.0) < 1e-9, "12-slot commutative POR exact cost 12");
        check(res.expanded <= 64ULL, "12-slot commutative POR tiny expansion count");

        // Also test direct RB-GBFS and BFWS with POR wired.
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        CommutativeOneShotPOR por(task, fdr, guard, true);

        BfwsEngine bfws(task, fdr, sg, nullptr, lm, guard, nullptr,
                        true, true, nullptr, nullptr, true, true, true, nullptr, nullptr, true, &por);
        SearchResult bres;
        BfwsOptions bopt;
        bopt.max_width = 1;
        bopt.prune_above_width = true;
        bopt.deadline_sec = guard.elapsed_sec() + 5.0;
        check(bfws.run(task.initial_state, bopt, bres), "12-slot solved by BFWS+POR");
        check(bres.status == SearchStatus::Solved && verify_grounded_plan(task, bres),
              "12-slot BFWS+POR plan verified");

        RedBlackEngine rb(task, fdr, sg, nullptr, lm, guard, nullptr,
                          true, nullptr, nullptr, true, true, true, &por, true, true);
        if (rb.is_active()) {
            SearchResult rres;
            RedBlackOptions ropt;
            ropt.use_v26_por_mem = true;
            ropt.deadline_sec = guard.elapsed_sec() + 5.0;
            check(rb.run(task.initial_state, ropt, rres), "12-slot solved by RB+POR");
            check(rres.status == SearchStatus::Solved && verify_grounded_plan(task, rres),
                  "12-slot RB+POR plan verified");
        }
    }

    // 4b. Soundness check: unsolvable 3-slot choice task (requires both mutually exclusive
    //     outcomes on slot s0). Must prove Unsolvable cleanly.
    {
        ResourceGuard guard(10.0);
        const std::string unsat_prob = R"(
            (define (problem choice-unsat) (:domain choice-slots)
              (:objects s0 s1 s2 - slot)
              (:init (= (total-cost) 0) (avail s0) (avail s1) (avail s2))
              (:goal (and (done-a s0) (done-b s0) (done-a s1) (done-b s2)))
              (:metric minimize (total-cost)))
        )";
        Task task = build_task(por_domain, unsat_prob, guard);
        ProbeOptions probes;
        probes.agenda = false;
        probes.v26_por_mem = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        check(res.status == SearchStatus::Unsolvable,
              "unsolvable commutative choice task must return Unsolvable");
    }

    std::cout << "PASS: test_commutative_oneshot_por_gbfs\n";
}

} // namespace

int main() {
    test_rb_capacity_release();
    test_single_goal_bfws();
    test_budget_invariance();
    test_commutative_oneshot_por_gbfs();
    std::cout << "ALL test_v26_search TESTS PASSED!\n";
    return 0;
}
