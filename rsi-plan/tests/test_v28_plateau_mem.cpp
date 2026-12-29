#include "bfws.hpp"
#include "decoupled.hpp"
#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "landmarks.hpp"
#include "parser.hpp"
#include "red_black.hpp"
#include "resource_guard.hpp"
#include "restart.hpp"
#include "search.hpp"
#include "successor_generator.hpp"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace autoplan::v28_dec_detail {
std::size_t last_dom_pruned(const DecoupledEngine& e) noexcept;
std::size_t last_peak_cur_bytes(const DecoupledEngine& e) noexcept;
int last_best_goals(const DecoupledEngine& e) noexcept;
int last_best_lm(const DecoupledEngine& e) noexcept;
bool last_beat_paused(const DecoupledEngine& e) noexcept;
bool last_hit_vsize_guard(const DecoupledEngine& e) noexcept;
bool last_used_paged_heap(const DecoupledEngine& e) noexcept;
} // namespace autoplan::v28_dec_detail

namespace autoplan::v28_detail {
bool test_v28_run_frontier_escape(const Task& task,
                                  ResourceGuard& guard,
                                  const std::vector<int>& seed_prefix,
                                  SearchResult& out_res,
                                  ProbeOptions probes = {},
                                  int round = 2,
                                  std::uint64_t round_seed = 0x5678ULL);
bool test_v28_exhausted_bfws_cache_selftest(const Task& task,
                                            ResourceGuard& guard,
                                            ProbeOptions probes = {});
bool test_v28_paged_shed_selftest();
} // namespace autoplan::v28_detail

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

int find_op_by_name(const Task& task, const std::string& name) {
    for (int i = 0; i < static_cast<int>(task.operators.size()); ++i) {
        const std::string_view on = task.op_name(i);
        if (on == name || on == ("(" + name + ")")) return i;
    }
    return -1;
}

// -----------------------------------------------------------------------------
// Test 1: DecoupledEngine PagedMinHeap, dummy_metas/bucket accounting,
//         82% VSize / tight memory bound safety (no std::bad_alloc, no false Unsolvable)
// -----------------------------------------------------------------------------
void test_decoupled_paged_heap_and_mem_safety() {
    // Classic multi-leaf transport task: 1 truck (center) + 3 packages (leaves).
    const std::string dom = R"(
        (define (domain syn-dec-v28)
          (:requirements :strips :typing)
          (:types loc pkg)
          (:predicates
            (truck-at ?l - loc)
            (road ?a ?b - loc)
            (pkg-at ?p - pkg ?l - loc)
            (in-truck ?p - pkg))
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
        (define (problem syn-dec-v28-p1) (:domain syn-dec-v28)
          (:objects l0 l1 l2 l3 l4 - loc p0 p1 p2 - pkg)
          (:init
            (truck-at l0)
            (road l0 l1) (road l1 l0)
            (road l1 l2) (road l2 l1)
            (road l2 l3) (road l3 l2)
            (road l3 l4) (road l4 l3)
            (pkg-at p0 l1) (pkg-at p1 l2) (pkg-at p2 l3))
          (:goal (and (pkg-at p0 l4) (pkg-at p1 l0) (pkg-at p2 l4))))
    )";

    ResourceGuard guard(15.0, fixture_memory_mb(2048));
    Task task = build_task(dom, prob, guard);
    FDREncoder fdr(task, guard);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);

    DecoupledEngine dec(task, fdr, lm, guard, /*allow_multivar=*/true,
                        /*nogoods=*/nullptr, /*potentials=*/nullptr,
                        /*use_v22_decoupled=*/true, /*use_v23_decoupled=*/true,
                        /*use_v24_decoupled=*/true, /*enable_v25_dec=*/true,
                        /*ctor_budget_sec=*/0.5, /*enable_v26_dec=*/true,
                        /*enable_v27_dec=*/true, /*enable_v28_dec=*/true);
    check(dec.is_active(), "DecoupledEngine active on multi-leaf transport task");

    SearchResult res;
    DecoupledOptions opts;
    opts.use_landmarks = true;
    opts.use_v28_mem = true;
    opts.deadline_sec = guard.elapsed_sec() + 5.0;
    const bool solved = dec.run(task.initial_state, opts, res);
    check(solved && res.status == SearchStatus::Solved, "v28 DecoupledEngine solves transport task");
    check(verify_grounded_plan(task, res), "v28 DecoupledEngine plan passes verify_grounded_plan");
    check(v28_dec_detail::last_used_paged_heap(dec), "v28 DecoupledEngine uses PagedMinHeap");
    check(v28_dec_detail::last_peak_cur_bytes(dec) > 0ULL,
          "v28 DecoupledEngine accounts non-zero peak bytes");

    // Tight byte cap must return ResourceLimit cleanly with ZERO std::bad_alloc and ZERO false Unsolvable!
    std::ostringstream big_prob;
    big_prob << "(define (problem syn-dec-v28-tight) (:domain syn-dec-v28)\n"
             << "  (:objects";
    for (int i = 0; i < 10; ++i) big_prob << " l" << i;
    big_prob << " - loc";
    for (int i = 0; i < 6; ++i) big_prob << " p" << i;
    big_prob << " - pkg)\n  (:init (truck-at l0)\n";
    for (int i = 0; i < 9; ++i) {
        big_prob << "    (road l" << i << " l" << (i + 1) << ") (road l" << (i + 1) << " l" << i << ")\n";
    }
    for (int i = 0; i < 6; ++i) {
        big_prob << "    (pkg-at p" << i << " l" << (i + 1) << ")\n";
    }
    big_prob << "  )\n  (:goal (and";
    for (int i = 0; i < 6; ++i) {
        big_prob << " (pkg-at p" << i << " l" << (9 - (i % 3)) << ")";
    }
    big_prob << ")))\n";

    ResourceGuard tight_guard(15.0, fixture_memory_mb(2048));
    Task big_task = build_task(dom, big_prob.str(), tight_guard);
    FDREncoder big_fdr(big_task, tight_guard);
    SuccessorGenerator big_sg(big_task, big_fdr);
    LandmarkGraph big_lm(big_task, tight_guard, &big_fdr);
    DecoupledEngine big_dec(big_task, big_fdr, big_lm, tight_guard,
                            /*allow_multivar=*/true, /*nogoods=*/nullptr,
                            /*potentials=*/nullptr, /*use_v22_decoupled=*/true,
                            /*use_v23_decoupled=*/true, /*use_v24_decoupled=*/true,
                            /*enable_v25_dec=*/true, /*ctor_budget_sec=*/0.5,
                            /*enable_v26_dec=*/true, /*enable_v27_dec=*/true,
                            /*enable_v28_dec=*/true);
    check(big_dec.is_active(), "big DecoupledEngine active");
    SearchResult tight_res;
    DecoupledOptions tight_opts;
    tight_opts.use_landmarks = false;
    tight_opts.use_v28_mem = true;
    tight_opts.max_bytes = 256ULL; // Intentionally tiny byte cap to force immediate clean ResourceLimit!
    tight_opts.deadline_sec = tight_guard.elapsed_sec() + 5.0;
    const bool tight_ret = big_dec.run(big_task.initial_state, tight_opts, tight_res);
    check(!tight_ret && tight_res.status == SearchStatus::ResourceLimit,
          "tight max_bytes returns clean ResourceLimit (never Unsolvable, never bad_alloc)");

    std::cout << "PASS: test_decoupled_paged_heap_and_mem_safety\n";
}

// -----------------------------------------------------------------------------
// Test 2: BFWS 16 MiB nov2 at 4 GiB / unlimited + 1-BFWS 2,000-expansion floor
//         + last-run frontier diagnostics
// -----------------------------------------------------------------------------
void test_bfws_nov2_4gib_and_1bfws_floor() {
    const std::string dom = R"(
        (define (domain syn-bfws-v28)
          (:requirements :strips :typing)
          (:types cell)
          (:predicates (at ?c - cell) (adj ?a ?b - cell) (visited ?c - cell))
          (:action move
            :parameters (?a ?b - cell)
            :precondition (and (at ?a) (adj ?a ?b))
            :effect (and (not (at ?a)) (at ?b) (visited ?b))))
    )";
    const std::string prob = R"(
        (define (problem syn-bfws-v28-p1) (:domain syn-bfws-v28)
          (:objects c0 c1 c2 c3 c4 - cell)
          (:init (at c0) (visited c0)
                 (adj c0 c1) (adj c1 c2) (adj c2 c3) (adj c3 c4))
          (:goal (and (at c4) (visited c2) (visited c3))))
    )";

#if !defined(__SANITIZE_ADDRESS__)
    // 2a. 4096 MiB keeps L3-friendly 8 MiB nov2 (1ULL << 20 words) even with use_v28_plateau=true;
    //     8192 MiB upgrades to 16 MiB nov2 (1ULL << 21 words).
    {
        ResourceGuard guard4(15.0, 4096);
        Task task = build_task(dom, prob, guard4);
        FDREncoder fdr(task, guard4);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard4, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard4);

        BfwsOptions o_on;
        o_on.max_width = 2;
        o_on.use_v27_mem_nov = true;
        o_on.use_v28_plateau = true;
        SearchResult r_on;
        check(eng.run(task.initial_state, o_on, r_on) && r_on.status == SearchStatus::Solved,
              "2-BFWS solves under 4096 MiB with use_v28_plateau=true");
        check(verify_grounded_plan(task, r_on), "2-BFWS plan valid");
        check(eng.last_nov2_words() == (1ULL << 20),
              "4096 MiB retains L3-friendly 8 MiB nov2 (1<<20 words)");

        ResourceGuard guard8(15.0, 8192);
        BfwsEngine eng8(task, fdr, sg, nullptr, lm, guard8);
        SearchResult r8;
        check(eng8.run(task.initial_state, o_on, r8) && r8.status == SearchStatus::Solved,
              "2-BFWS solves under 8192 MiB with use_v28_plateau=true");
        check(eng8.last_nov2_words() == (1ULL << 21),
              "8192 MiB upgrades to 16 MiB nov2 (1<<21 words)");
    }
#endif

    // 2b. Unlimited memory (0 MiB) keeps 8 MiB nov2.
    {
        ResourceGuard guard0(15.0, 0);
        Task task = build_task(dom, prob, guard0);
        FDREncoder fdr(task, guard0);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard0, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard0);

        BfwsOptions o;
        o.max_width = 2;
        o.use_v27_mem_nov = true;
        o.use_v28_plateau = true;
        SearchResult r;
        check(eng.run(task.initial_state, o, r) && r.status == SearchStatus::Solved,
              "2-BFWS solves with unlimited memory");
        check(eng.last_nov2_words() == (1ULL << 20),
              "unlimited memory keeps 8 MiB nov2 (1<<20 words)");
    }

#if !defined(__SANITIZE_ADDRESS__)
    // 2c. Tight memory (160 MiB) with use_v28_plateau=true -> stays 8 MiB nov2 (1<<20).
    {
        ResourceGuard guard160(15.0, 160);
        Task task = build_task(dom, prob, guard160);
        FDREncoder fdr(task, guard160);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard160, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard160);

        BfwsOptions o;
        o.max_width = 2;
        o.use_v27_mem_nov = true;
        o.use_v28_plateau = true;
        SearchResult r;
        check(eng.run(task.initial_state, o, r) && r.status == SearchStatus::Solved,
              "2-BFWS solves under 160 MiB");
        check(eng.last_nov2_words() == (1ULL << 20),
              "160 MiB keeps 8 MiB nov2 (1<<20 words) even with use_v28_plateau=true");
    }
#endif

    // 2d. 1-BFWS 2,000-expansion floor under use_v28_plateau=true + last_best_prefix diagnostics.
    {
        std::ostringstream d_ss;
        d_ss << "(define (domain syn-1bfws-floor)\n"
             << "  (:requirements :strips :negative-preconditions)\n"
             << "  (:predicates (g1) (g2)";
        for (int i = 0; i < 12; ++i) d_ss << " (b" << i << ")";
        d_ss << ")\n";
        d_ss << "  (:action achieve-g1 :parameters () :precondition (not (g1)) :effect (g1))\n";
        for (int i = 0; i < 12; ++i) {
            d_ss << "  (:action flip" << i << " :parameters () :precondition (and (g1) (not (b" << i
                 << "))) :effect (b" << i << "))\n";
        }
        d_ss << "  (:action achieve-g2 :parameters () :precondition (and (g1) (b0) (b1) (b2) (b3) "
                "(b4) (b5) (b6) (b7) (b8) (b9) (b10) (b11)) :effect (g2)))\n";
        const std::string p_str =
            "(define (problem syn-1bfws-floor-p1) (:domain syn-1bfws-floor) (:init) (:goal (and (g1) (g2))))";

        ResourceGuard guard(15.0, fixture_memory_mb(2048));
        Task task = build_task(d_ss.str(), p_str, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

        BfwsOptions o;
        o.max_width = 1;
        o.prune_above_width = true;
        o.use_landmarks = false;
        o.use_v28_plateau = true;
        o.deadline_sec = guard.elapsed_sec() + 0.0001;
        o.extend_deadline_sec = guard.elapsed_sec() + 3.0;
        o.progress_grace_sec = 0.00001;
        SearchResult r;
        const bool ok = eng.run(task.initial_state, o, r);
        check(ok && r.status == SearchStatus::Solved,
              "1-BFWS expansion floor allows solving past tiny grace deadline");
        check(verify_grounded_plan(task, r), "1-BFWS floor plan verified");
        check(eng.last_expanded() > 0ULL, "BfwsEngine records last_expanded");
    }

    std::cout << "PASS: test_bfws_nov2_4gib_and_1bfws_floor\n";
}

// -----------------------------------------------------------------------------
// Test 3: SearchPhase::FrontierEscape prefix replay, exact plan reconstruction,
//         and 100% SOUNDNESS (NEVER returns false Unsolvable from dead-end seed!)
// -----------------------------------------------------------------------------
void test_frontier_escape_soundness_and_replay() {
    // Solvable task with:
    //  - good path: init -> (go-good) -> (step-g1) -> (step-g2) -> goal
    //  - dead-end trap (immediate h_ff == DEAD_END): init -> (enter-dead-immediate)
    //    (kept by grounder because (win-from-dead) mentions (in-dead) & (has-key), but
    //    (enter-dead-immediate) deletes (has-key) permanently!)
    //  - dead-end finite basin with FINITE h_ff (expands and exhausts open list!):
    //    init -> (enter-trap-basin) -> alternates between (flag-a) and (flag-b), never both;
    //    delete relaxation ignores deletes so h_ff thinks (win-from-basin) is reachable in 2 steps!
    const std::string dom = R"(
        (define (domain syn-frontier-sound)
          (:requirements :strips)
          (:predicates
            (at-start) (good-1) (good-2) (goal-done)
            (in-dead) (in-basin-a) (in-basin-b) (flag-a) (flag-b) (has-key))
          (:action go-good
            :parameters ()
            :precondition (and (at-start) (has-key))
            :effect (and (not (at-start)) (good-1)))
          (:action step-g1
            :parameters ()
            :precondition (and (good-1) (has-key))
            :effect (and (not (good-1)) (good-2)))
          (:action step-g2
            :parameters ()
            :precondition (and (good-2) (has-key))
            :effect (and (not (good-2)) (goal-done)))
          (:action enter-dead-immediate
            :parameters ()
            :precondition (at-start)
            :effect (and (not (at-start)) (not (has-key)) (in-dead)))
          (:action win-from-dead
            :parameters ()
            :precondition (and (in-dead) (has-key))
            :effect (goal-done))
          (:action enter-trap-basin
            :parameters ()
            :precondition (at-start)
            :effect (and (not (at-start)) (not (has-key)) (in-basin-a) (flag-a)))
          (:action trap-a-to-b
            :parameters ()
            :precondition (and (in-basin-a) (flag-a))
            :effect (and (not (in-basin-a)) (in-basin-b) (not (flag-a)) (flag-b)))
          (:action trap-b-to-a
            :parameters ()
            :precondition (and (in-basin-b) (flag-b))
            :effect (and (not (in-basin-b)) (in-basin-a) (not (flag-b)) (flag-a)))
          (:action win-from-basin
            :parameters ()
            :precondition (and (flag-a) (flag-b))
            :effect (goal-done)))
    )";
    const std::string prob = R"(
        (define (problem syn-frontier-sound-p1) (:domain syn-frontier-sound)
          (:init (at-start) (has-key))
          (:goal (goal-done)))
    )";

    ResourceGuard guard(15.0, fixture_memory_mb(2048));
    Task task = build_task(dom, prob, guard);
    const int op_good = find_op_by_name(task, "go-good");
    const int op_dead = find_op_by_name(task, "enter-dead-immediate");
    const int op_trap = find_op_by_name(task, "enter-trap-basin");
    check(op_good >= 0 && op_dead >= 0 && op_trap >= 0, "found all test operators");

    ProbeOptions probes;
    probes.v28_plateau_mem = true;

    // 3a. Seed from mid-way on the good path -> must solve with full verified plan including prefix!
    {
        SearchResult res;
        const bool ok = v28_detail::test_v28_run_frontier_escape(
            task, guard, {op_good}, res, probes, /*round=*/2, /*round_seed=*/0x101ULL);
        check(ok && res.status == SearchStatus::Solved,
              "FrontierEscape seeded on good frontier solves task");
        check(res.plan.size() == 3ULL && res.plan[0] == std::string(task.op_name(op_good)),
              "FrontierEscape prepends concrete seed prefix to reconstructed plan");
        check(verify_grounded_plan(task, res),
              "FrontierEscape full plan passes verify_grounded_plan");
        check(std::fabs(res.plan_cost - 3.0) < 1e-9,
              "FrontierEscape plan_cost includes prefix cost");
    }

    // 3b. Seed into immediate dead-end -> MUST NOT return Unsolvable!
    {
        SearchResult res;
        const bool ok = v28_detail::test_v28_run_frontier_escape(
            task, guard, {op_dead}, res, probes, /*round=*/2, /*round_seed=*/0x202ULL);
        check(!ok && res.status == SearchStatus::ResourceLimit,
              "FrontierEscape seeded in immediate dead-end returns ResourceLimit (NEVER Unsolvable)");
    }

    // 3c. Seed into finite dead-end cycle -> MUST NOT return Unsolvable!
    {
        SearchResult res;
        const bool ok = v28_detail::test_v28_run_frontier_escape(
            task, guard, {op_trap}, res, probes, /*round=*/2, /*round_seed=*/0x303ULL);
        check(!ok && res.status == SearchStatus::ResourceLimit,
              "FrontierEscape seeded in finite trap basin returns ResourceLimit (NEVER Unsolvable)");
    }

    std::cout << "PASS: test_frontier_escape_soundness_and_replay\n";
}

// -----------------------------------------------------------------------------
// Test 4: Exhausted-BFWS cross-round cache, champion tracking, saved frontiers,
//         PagedVector queue tail-shedding, and RestartPolicy FrontierEscape
// -----------------------------------------------------------------------------
void test_cache_champion_shedding_and_restart_policy() {
    check(v28_detail::test_v28_paged_shed_selftest(),
          "PagedVector<OpenEntry> tail shedding keeps exact best half with zero leaked refs");

    const std::string dom = R"(
        (define (domain syn-cache-v28)
          (:requirements :strips)
          (:predicates (a) (b) (c))
          (:action ab :parameters () :precondition (a) :effect (and (not (a)) (b)))
          (:action bc :parameters () :precondition (b) :effect (and (not (b)) (c))))
    )";
    const std::string prob = R"(
        (define (problem syn-cache-v28-p1) (:domain syn-cache-v28)
          (:init (a))
          (:goal (c)))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(1024));
    Task task = build_task(dom, prob, guard);
    check(v28_detail::test_v28_exhausted_bfws_cache_selftest(task, guard),
          "exhausted-BFWS cache, champion tracking, and 4-state saved frontier cap");

    // Verify RestartPolicy handles SearchPhase::FrontierEscape cleanly.
    const double pat = RestartPolicy::compute_probe_patience(SearchPhase::FrontierEscape, 24.0);
    check(std::fabs(pat - 5.0) < 1e-12, "FrontierEscape probe patience matches Diversified");
    RestartPolicy pol(SearchPhase::FrontierEscape, 10.0, 60.0, true);
    check(pol.enabled(), "FrontierEscape RestartPolicy enabled");

    std::cout << "PASS: test_cache_champion_shedding_and_restart_policy\n";
}

// -----------------------------------------------------------------------------
// Test 5: RedBlackEngine v28 scaling/toggle + full run_gbfs soundness
//         on solvable and genuinely unsolvable tasks
// -----------------------------------------------------------------------------
void test_red_black_v28_and_gbfs_soundness() {
    const std::string dom = R"(
        (define (domain syn-rb-v28)
          (:requirements :strips :typing)
          (:types room box)
          (:predicates
            (robot-at ?r - room)
            (conn ?a ?b - room)
            (box-at ?x - box ?r - room)
            (holding ?x - box)
            (hand-empty))
          (:action move
            :parameters (?a ?b - room)
            :precondition (and (robot-at ?a) (conn ?a ?b))
            :effect (and (not (robot-at ?a)) (robot-at ?b)))
          (:action pick
            :parameters (?x - box ?r - room)
            :precondition (and (robot-at ?r) (box-at ?x ?r) (hand-empty))
            :effect (and (not (box-at ?x ?r)) (not (hand-empty)) (holding ?x)))
          (:action drop
            :parameters (?x - box ?r - room)
            :precondition (and (robot-at ?r) (holding ?x))
            :effect (and (not (holding ?x)) (hand-empty) (box-at ?x ?r))))
    )";
    const std::string prob_solvable = R"(
        (define (problem syn-rb-v28-sol) (:domain syn-rb-v28)
          (:objects r0 r1 r2 - room b0 b1 - box)
          (:init (robot-at r0) (hand-empty)
                 (conn r0 r1) (conn r1 r0) (conn r1 r2) (conn r2 r1)
                 (box-at b0 r0) (box-at b1 r1))
          (:goal (and (box-at b0 r2) (box-at b1 r2))))
    )";
    const std::string prob_unsolvable = R"(
        (define (problem syn-rb-v28-unsat) (:domain syn-rb-v28)
          (:objects r0 r1 r2 - room b0 - box)
          (:init (robot-at r0) (hand-empty)
                 (conn r0 r1) (conn r1 r0)
                 (box-at b0 r0))
          (:goal (box-at b0 r2)))
    )";

    // 5a. RedBlackEngine with enable_v28_rb=true solves cleanly.
    {
        ResourceGuard guard(15.0, fixture_memory_mb(2048));
        Task task = build_task(dom, prob_solvable, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        RedBlackEngine rb(task, fdr, sg, /*symmetry=*/nullptr, lm, guard,
                          /*nogoods=*/nullptr, /*enable_v18=*/true,
                          /*potentials=*/nullptr, /*acyclic_deadends=*/nullptr,
                          /*enable_v23_rb=*/true, /*enable_v24_rb=*/true,
                          /*enable_v25_rb=*/true, /*por=*/nullptr,
                          /*enable_v26_heur=*/true, /*enable_v26_budget=*/true,
                          /*enable_v28_rb=*/true);
        if (rb.is_active()) {
            RedBlackOptions opts;
            opts.use_v28_rb = true;
            opts.deadline_sec = guard.elapsed_sec() + 5.0;
            SearchResult res;
            check(rb.run(task.initial_state, opts, res) && res.status == SearchStatus::Solved,
                  "RedBlackEngine v28 solves box transport task");
            check(verify_grounded_plan(task, res), "RedBlackEngine v28 plan verified");
        }
    }

    // 5b. run_gbfs solves solvable task and proves unsolvable task with both v28_plateau_mem on/off.
    for (bool v28_on : {true, false}) {
        ResourceGuard guard_s(15.0, fixture_memory_mb(2048));
        Task task_s = build_task(dom, prob_solvable, guard_s);
        ProbeOptions p;
        p.v28_plateau_mem = v28_on;
        SearchResult res_s = run_gbfs(task_s, guard_s, /*allow_restarts=*/true,
                                      /*retain_frontier=*/true, p);
        check(res_s.status == SearchStatus::Solved, "run_gbfs solves solvable task");
        check(verify_grounded_plan(task_s, res_s), "run_gbfs plan verified");

        ResourceGuard guard_u(15.0, fixture_memory_mb(2048));
        Task task_u = build_task(dom, prob_unsolvable, guard_u);
        SearchResult res_u = run_gbfs(task_u, guard_u, /*allow_restarts=*/true,
                                      /*retain_frontier=*/true, p);
        check(res_u.status == SearchStatus::Unsolvable,
              "run_gbfs accurately proves small unsolvable task Unsolvable");
    }

    std::cout << "PASS: test_red_black_v28_and_gbfs_soundness\n";
}

} // namespace

int main() {
    test_decoupled_paged_heap_and_mem_safety();
    test_bfws_nov2_4gib_and_1bfws_floor();
    test_frontier_escape_soundness_and_replay();
    test_cache_champion_shedding_and_restart_policy();
    test_red_black_v28_and_gbfs_soundness();
    std::cout << "ALL v28_plateau_mem TESTS PASSED\n";
    return 0;
}
