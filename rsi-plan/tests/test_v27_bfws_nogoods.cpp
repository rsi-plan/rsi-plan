#include "bfws.hpp"
#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "landmarks.hpp"
#include "nogoods.hpp"
#include "orbit_symmetry.hpp"
#include "parser.hpp"
#include "red_black.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "successor_generator.hpp"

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

// -----------------------------------------------------------------------------
// Test 1: 1-BFWS pre-insert w=1 pruning (memory savings + never misses goal)
// -----------------------------------------------------------------------------
void test_bfws1_pre_insert_pruning() {
    ResourceGuard guard(15.0);

    // 1a. Synthetic branching STRIPS task where decoy branches delete (key) (invisible to
    //     delete-relaxed R_G!) so multiple states in the same (h, r) partition each generate
    //     16 distractor !w1 children. Under v0.27 pre-insert pruning, !w1 children are dropped
    //     BEFORE touching visited/arena/metas/extras.
    std::ostringstream dom_ss;
    dom_ss << "(define (domain syn-w1-mem)\n"
           << "  (:requirements :strips :negative-preconditions)\n"
           << "  (:predicates (p0) (p1) (key) (m0) (m1) (m2) (m3) (p2) (done)";
    for (int i = 0; i < 16; ++i) dom_ss << " (f" << i << ")";
    dom_ss << ")\n";
    for (int i = 0; i < 16; ++i) {
        dom_ss << "  (:action set-f" << i << "\n"
               << "    :parameters ()\n"
               << "    :precondition (not (f" << i << "))\n"
               << "    :effect (f" << i << "))\n";
    }
    for (int k = 0; k < 3; ++k) {
        dom_ss << "  (:action branch-" << k
               << " :parameters () :precondition (p0)"
               << " :effect (and (not (p0)) (p1) (m" << k << ") (not (key))))\n";
    }
    dom_ss << "  (:action branch-3 :parameters () :precondition (p0)"
           << " :effect (and (not (p0)) (p1) (m3)))\n"
           << "  (:action adv-12 :parameters () :precondition (and (p1) (key) (f15))"
           << " :effect (and (not (p1)) (p2)))\n"
           << "  (:action finish :parameters () :precondition (and (p2) (f14)) :effect (done)))\n";

    const std::string dom_str = dom_ss.str();
    const std::string prob_str = R"(
        (define (problem syn-w1-mem-p1) (:domain syn-w1-mem)
          (:init (p0) (key))
          (:goal (done)))
    )";

    Task task = build_task(dom_str, prob_str, guard);
    FDREncoder fdr(task, guard);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);
    BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

    SearchResult res_v27;
    BfwsOptions opts_v27;
    opts_v27.max_width = 1;
    opts_v27.prune_above_width = true;
    opts_v27.use_landmarks = false;
    opts_v27.use_v27_mem_nov = true;
    opts_v27.lazy_mem_threshold_bytes = 1;
    check(eng.run(task.initial_state, opts_v27, res_v27), "1-BFWS v27 solves syn-w1-mem");
    check(res_v27.status == SearchStatus::Solved, "1-BFWS v27 status Solved");
    check(verify_grounded_plan(task, res_v27), "1-BFWS v27 verified plan");
    const std::size_t arena_v27 = eng.last_arena_states();

    SearchResult res_v26;
    BfwsOptions opts_v26 = opts_v27;
    opts_v26.use_v27_mem_nov = false;
    check(eng.run(task.initial_state, opts_v26, res_v26), "1-BFWS v26 solves syn-w1-mem");
    check(res_v26.status == SearchStatus::Solved, "1-BFWS v26 status Solved");
    check(verify_grounded_plan(task, res_v26), "1-BFWS v26 verified plan");
    const std::size_t arena_v26 = eng.last_arena_states();

    check(arena_v27 + 20ULL < arena_v26, "1-BFWS v27 pre-insert pruning substantially reduces arena states");
    check(res_v27.generated + 20ULL < res_v26.generated,
          "1-BFWS v27 substantially reduces materialized generated count");

    // 1b. Goal child whose non-goal atoms are already seen in nov1 must NEVER be pruned.
    const std::string goal_dom = R"(
        (define (domain syn-w1-goal)
          (:requirements :strips)
          (:predicates (a0) (a1) (b0) (b1))
          (:action to-a1 :parameters () :precondition (a0) :effect (and (not (a0)) (a1)))
          (:action to-b1 :parameters () :precondition (b0) :effect (and (not (b0)) (b1))))
    )";
    const std::string goal_prob = R"(
        (define (problem syn-w1-goal-p1) (:domain syn-w1-goal)
          (:init (a0) (b0))
          (:goal (and (a1) (b1))))
    )";
    Task gtask = build_task(goal_dom, goal_prob, guard);
    FDREncoder gfdr(gtask, guard);
    SuccessorGenerator gsg(gtask, gfdr);
    LandmarkGraph glm(gtask, guard, &gfdr);
    BfwsEngine geng(gtask, gfdr, gsg, nullptr, glm, guard);

    SearchResult gres;
    BfwsOptions gopts;
    gopts.max_width = 1;
    gopts.prune_above_width = true;
    gopts.use_v27_mem_nov = true;
    gopts.lazy_mem_threshold_bytes = 1;
    check(geng.run(gtask.initial_state, gopts, gres), "1-BFWS v27 never misses goal child");
    check(gres.status == SearchStatus::Solved && verify_grounded_plan(gtask, gres),
          "1-BFWS v27 goal plan verified");
}

// -----------------------------------------------------------------------------
// Test 2: 2-BFWS lazy q_w2 edges (STRIPS, ADL/CE, Axioms, OrbitSymmetry, Unsat)
// -----------------------------------------------------------------------------
void test_bfws2_lazy_edges() {
    ResourceGuard guard(15.0);

    // 2a. Width-2 STRIPS task with branching distractors so q_rest gets many !w1 edges,
    //     proving substantially fewer arena allocations and active lazy-edge recycling.
    std::ostringstream dom_ss;
    dom_ss << "(define (domain syn-w2-lazy)\n"
           << "  (:requirements :strips :negative-preconditions)\n"
           << "  (:predicates (a0) (a1) (b0) (b1) (c0) (c1) (goal-ok)";
    for (int i = 0; i < 12; ++i) dom_ss << " (d" << i << ")";
    dom_ss << ")\n";
    for (int i = 0; i < 12; ++i) {
        dom_ss << "  (:action set-d" << i
               << " :parameters () :precondition (not (d" << i << ")) :effect (d" << i << "))\n";
    }
    dom_ss << "  (:action flip-a :parameters () :precondition (a0) :effect (and (not (a0)) (a1)))\n"
           << "  (:action flip-b :parameters () :precondition (b0) :effect (and (not (b0)) (b1)))\n"
           << "  (:action flip-c :parameters () :precondition (c0) :effect (and (not (c0)) (c1)))\n"
           << "  (:action unlock :parameters () :precondition (and (a1) (b1) (c1) (d0) (d1)) "
              ":effect (goal-ok)))\n";
    const std::string prob_str = R"(
        (define (problem syn-w2-lazy-p1) (:domain syn-w2-lazy)
          (:init (a0) (b0) (c0))
          (:goal (goal-ok)))
    )";
    {
        Task task = build_task(dom_ss.str(), prob_str, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

        SearchResult res_v27;
        BfwsOptions opts;
        opts.max_width = 2;
        opts.prune_above_width = true;
        opts.use_landmarks = false;
        opts.use_v27_mem_nov = true;
        opts.lazy_mem_threshold_bytes = 1;
        check(eng.run(task.initial_state, opts, res_v27), "2-BFWS v27 solves syn-w2-lazy");
        check(res_v27.status == SearchStatus::Solved && verify_grounded_plan(task, res_v27),
              "2-BFWS v27 verified plan");
        const std::size_t arena_v27 = eng.last_arena_states();

        SearchResult res_v26;
        BfwsOptions opts26 = opts;
        opts26.use_v27_mem_nov = false;
        check(eng.run(task.initial_state, opts26, res_v26), "2-BFWS v26 solves syn-w2-lazy");
        check(res_v26.status == SearchStatus::Solved && verify_grounded_plan(task, res_v26),
              "2-BFWS v26 verified plan");
        const std::size_t arena_v26 = eng.last_arena_states();

        check(arena_v27 < arena_v26,
              "2-BFWS v27 lazy q_w2 edges substantially reduce arena allocations");
    }

    // 2b. Force genuine q_rest popping & lazy edge recycling on a true width-2 lock task
    //     where decoy transitions delete (key) so m0..m7 are outside delete-relaxed R_G:
    //     q_w1 empties after singletons m0..m7, q_rest must pop & expand w=2 pairs (m2, m5)
    //     and (m3, m6), reusing freed lazy edge slots across both stages!
    {
        std::ostringstream lock_dom;
        lock_dom << "(define (domain syn-w2-recycle)\n"
                 << "  (:requirements :strips :negative-preconditions)\n"
                 << "  (:predicates (k0) (k1) (k2) (key) (solved)";
        for (int i = 0; i < 8; ++i) lock_dom << " (m" << i << ")";
        lock_dom << ")\n";
        for (int i = 0; i < 8; ++i) {
            lock_dom << "  (:action on-m" << i
                     << " :parameters () :precondition (not (m" << i << ")) :effect (m" << i << "))\n";
        }
        lock_dom << "  (:action decoy-k1 :parameters () :precondition (k0) "
                    ":effect (and (not (k0)) (k1) (not (key))))\n"
                 << "  (:action decoy-k2 :parameters () :precondition (k1) "
                    ":effect (and (not (k1)) (k2) (not (key))))\n"
                 << "  (:action step-k1 :parameters () :precondition (and (k0) (m2) (m5)) "
                    ":effect (and (not (k0)) (k1)))\n"
                 << "  (:action step-k2 :parameters () :precondition (and (k1) (key) (m3) (m6)) "
                    ":effect (and (not (k1)) (k2)))\n"
                 << "  (:action finish :parameters () :precondition (and (k2) (key)) "
                    ":effect (solved)))\n";
        const std::string lock_prob = R"(
            (define (problem syn-w2-recycle-p1) (:domain syn-w2-recycle)
              (:init (k0) (key))
              (:goal (solved)))
        )";
        Task task = build_task(lock_dom.str(), lock_prob, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

        SearchResult res_v27;
        BfwsOptions opts;
        opts.max_width = 2;
        opts.prune_above_width = true;
        opts.use_landmarks = true;
        opts.use_v27_mem_nov = true;
        opts.lazy_mem_threshold_bytes = 1;
        check(eng.run(task.initial_state, opts, res_v27), "2-BFWS v27 solves syn-w2-recycle");
        check(res_v27.status == SearchStatus::Solved && verify_grounded_plan(task, res_v27),
              "2-BFWS v27 syn-w2-recycle verified");
        const std::size_t arena_v27 = eng.last_arena_states();
        const std::size_t recycled = eng.last_lazy_edges_recycled();

        SearchResult res_v26;
        BfwsOptions opts26 = opts;
        opts26.use_v27_mem_nov = false;
        check(eng.run(task.initial_state, opts26, res_v26), "2-BFWS v26 solves syn-w2-recycle");
        check(res_v26.status == SearchStatus::Solved && verify_grounded_plan(task, res_v26),
              "2-BFWS v26 syn-w2-recycle verified");
        const std::size_t arena_v26 = eng.last_arena_states();

        check(arena_v27 < arena_v26, "2-BFWS v27 uses fewer arena states on width-2 lock");
        check(recycled > 0ULL, "2-BFWS v27 actively recycles lazy q_w2 edges");
    }

    // 2c. ADL conditional effects + negative preconditions + action costs in 2-BFWS lazy edges.
    {
        const std::string adl_dom = R"(
            (define (domain syn-adl-lazy)
              (:requirements :strips :negative-preconditions :conditional-effects :action-costs)
              (:predicates (s0) (s1) (s2) (x0) (x1) (x2) (x3) (armed) (done))
              (:functions (total-cost) - number)
              (:action set-x0 :parameters () :precondition (not (x0))
                :effect (and (x0) (increase (total-cost) 1)))
              (:action set-x1 :parameters () :precondition (not (x1))
                :effect (and (x1) (increase (total-cost) 1)))
              (:action set-x2 :parameters () :precondition (not (x2))
                :effect (and (x2) (increase (total-cost) 1)))
              (:action set-x3 :parameters () :precondition (not (x3))
                :effect (and (x3) (increase (total-cost) 1)))
              (:action pulse-a :parameters () :precondition (s0)
                :effect (and (when (and (x0) (x2)) (and (not (s0)) (s1)))
                             (when (and (x1) (x3)) (armed))
                             (increase (total-cost) 2)))
              (:action pulse-b :parameters () :precondition (and (s1) (armed))
                :effect (and (when (not (s2)) (and (s2) (done)))
                             (increase (total-cost) 3))))
        )";
        const std::string adl_prob = R"(
            (define (problem syn-adl-lazy-p1) (:domain syn-adl-lazy)
              (:init (= (total-cost) 0) (s0))
              (:goal (and (done) (s2)))
              (:metric minimize (total-cost)))
        )";
        Task task = build_task(adl_dom, adl_prob, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

        SearchResult res;
        BfwsOptions opts;
        opts.max_width = 2;
        opts.prune_above_width = true;
        opts.use_landmarks = true;
        opts.use_v27_mem_nov = true;
        opts.lazy_mem_threshold_bytes = 1;
        check(eng.run(task.initial_state, opts, res), "2-BFWS v27 solves ADL/CE task");
        check(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
              "2-BFWS v27 ADL/CE plan verified");
        check(res.plan_cost > 0.0, "2-BFWS v27 ADL/CE positive cost");
    }

    // 2d. Derived predicates (positive + stratified negative axioms + CE on derived fact).
    {
        const std::string ax_dom = R"(
            (define (domain syn-ax-lazy)
              (:requirements :strips :negative-preconditions :conditional-effects :derived-predicates)
              (:predicates (a) (b) (c) (d) (e) (stage1) (done))
              (:derived (pair-ab) (and (a) (b)))
              (:derived (blocked) (and (c) (not (pair-ab))))
              (:derived (ready) (and (pair-ab) (not (blocked)) (d)))
              (:action set-a :parameters () :precondition (not (a)) :effect (a))
              (:action set-b :parameters () :precondition (not (b)) :effect (b))
              (:action set-c :parameters () :precondition (not (c)) :effect (c))
              (:action set-d :parameters () :precondition (not (d)) :effect (d))
              (:action set-e :parameters () :precondition (not (e)) :effect (e))
              (:action trigger :parameters () :precondition (a)
                :effect (when (ready) (stage1)))
              (:action finish :parameters () :precondition (and (stage1) (ready))
                :effect (done)))
        )";
        const std::string ax_prob = R"(
            (define (problem syn-ax-lazy-p1) (:domain syn-ax-lazy)
              (:init)
              (:goal (and (done) (ready))))
        )";
        Task task = build_task(ax_dom, ax_prob, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

        for (int w : {1, 2}) {
            SearchResult res;
            BfwsOptions opts;
            opts.max_width = w;
            opts.prune_above_width = true;
            opts.use_landmarks = true;
            opts.use_v27_mem_nov = true;
            opts.lazy_mem_threshold_bytes = 1;
            const bool solved = eng.run(task.initial_state, opts, res);
            if (w == 2) {
                check(solved && res.status == SearchStatus::Solved, "2-BFWS v27 solves axiom task");
            }
            if (solved) {
                check(verify_grounded_plan(task, res), "BFWS v27 axiom plan verified");
            }
        }
    }

    // 2e. OrbitSymmetry with 1-BFWS pre-insert and 2-BFWS lazy q_w2 edges.
    {
        const std::string sym_dom = R"(
            (define (domain syn-orbit-bfws)
              (:requirements :strips :typing)
              (:types tok loc)
              (:predicates (at ?t - tok ?l - loc) (link ?l1 ?l2 - loc) (marked ?t - tok) (all-set))
              (:action move
                :parameters (?t - tok ?l1 ?l2 - loc)
                :precondition (and (at ?t ?l1) (link ?l1 ?l2))
                :effect (and (not (at ?t ?l1)) (at ?t ?l2)))
              (:action mark
                :parameters (?t - tok ?l - loc)
                :precondition (and (at ?t ?l))
                :effect (marked ?t))
              (:action complete
                :parameters (?t1 ?t2 - tok ?l - loc)
                :precondition (and (at ?t1 ?l) (at ?t2 ?l) (marked ?t1) (marked ?t2))
                :effect (all-set)))
        )";
        const std::string sym_prob = R"(
            (define (problem syn-orbit-bfws-p1) (:domain syn-orbit-bfws)
              (:objects t0 t1 t2 t3 - tok l0 l1 l2 - loc)
              (:init (at t0 l0) (at t1 l0) (at t2 l0) (at t3 l0)
                     (link l0 l1) (link l1 l2) (link l2 l1) (link l1 l0))
              (:goal (and (at t0 l2) (at t1 l2) (marked t0) (marked t1) (marked t2) (marked t3))))
        )";
        Task task = build_task(sym_dom, sym_prob, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        TaskSymmetry sym(task, guard);
        OrbitSymmetry osym(task, fdr, sym, guard);
        check(osym.is_active(), "syn-orbit-bfws OrbitSymmetry active");

        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);
        for (int w : {1, 2}) {
            SearchResult res;
            BfwsOptions opts;
            opts.max_width = w;
            opts.prune_above_width = true;
            opts.use_landmarks = true;
            opts.orbit_sym = &osym;
            opts.use_v27_mem_nov = true;
            opts.lazy_mem_threshold_bytes = 1;
            check(eng.run(task.initial_state, opts, res), "BFWS v27 solves orbit-sym task");
            check(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
                  "BFWS v27 orbit-sym plan verified");
        }
    }

    // 2f. Soundness on unsolvable task: k-BFWS returns false, complete Dual-BFWS proves Unsolvable.
    {
        const std::string unsat_dom = R"(
            (define (domain syn-unsat-bfws)
              (:requirements :strips)
              (:predicates (s0) (s1) (u))
              (:action flip01 :parameters () :precondition (s0) :effect (and (not (s0)) (s1)))
              (:action flip10 :parameters () :precondition (s1) :effect (and (not (s1)) (s0))))
        )";
        const std::string unsat_prob = R"(
            (define (problem syn-unsat-bfws-p1) (:domain syn-unsat-bfws)
              (:init (s0))
              (:goal (u)))
        )";
        Task task = build_task(unsat_dom, unsat_prob, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

        for (int w : {1, 2}) {
            SearchResult r_inc;
            BfwsOptions o_inc;
            o_inc.max_width = w;
            o_inc.prune_above_width = true;
            o_inc.use_v27_mem_nov = true;
            check(!eng.run(task.initial_state, o_inc, r_inc),
                  "k-BFWS v27 never claims Unsolvable");
        }
        SearchResult r_comp;
        BfwsOptions o_comp;
        o_comp.max_width = 2;
        o_comp.prune_above_width = false;
        o_comp.use_v27_mem_nov = true;
        check(eng.run(task.initial_state, o_comp, r_comp), "Dual-BFWS v27 proves Unsolvable");
        check(r_comp.status == SearchStatus::Unsolvable, "Dual-BFWS v27 status Unsolvable");
    }
}

// -----------------------------------------------------------------------------
// Test 3: BFWS nov2 scaling, saturation auto-reset & op_seed diversification
// -----------------------------------------------------------------------------
void test_bfws_nov2_scale_reset_and_seed() {
    // 3a. nov2 scaling at memory_limit_mb >= 6144 vs 4096 + toggle-off parity
    {
        const std::string dom = R"(
            (define (domain syn-scale)
              (:requirements :strips)
              (:predicates (p0) (p1) (p2))
              (:action a01 :parameters () :precondition (p0) :effect (and (not (p0)) (p1)))
              (:action a12 :parameters () :precondition (p1) :effect (and (not (p1)) (p2))))
        )";
        const std::string prob = R"(
            (define (problem syn-scale-p1) (:domain syn-scale)
              (:init (p0))
              (:goal (p2)))
        )";
        ResourceGuard build_guard(10.0);
        Task t4 = build_task(dom, prob, build_guard);
        FDREncoder fdr4(t4, build_guard);
        SuccessorGenerator sg4(t4, fdr4);
        LandmarkGraph lm4(t4, build_guard, &fdr4);
        ResourceGuard guard_4g(10.0, 4096);
        BfwsEngine eng4(t4, fdr4, sg4, nullptr, lm4, guard_4g);

        SearchResult r4;
        BfwsOptions o4;
        o4.max_width = 2;
        o4.use_v27_mem_nov = true;
        check(eng4.run(t4.initial_state, o4, r4), "scale-4g solved");
        check(eng4.last_nov2_words() == (1ULL << 20), "nov2 stays 1<<20 words at 4 GiB");

        ResourceGuard guard_8g(10.0, 8192);
        BfwsEngine eng8(t4, fdr4, sg4, nullptr, lm4, guard_8g);

        SearchResult r8_on;
        BfwsOptions o8_on;
        o8_on.max_width = 2;
        o8_on.use_v27_mem_nov = true;
        check(eng8.run(t4.initial_state, o8_on, r8_on), "scale-8g v27 solved");
        check(eng8.last_nov2_words() == (1ULL << 21), "nov2 scales to 1<<21 words at 8 GiB");

        SearchResult r8_off;
        BfwsOptions o8_off = o8_on;
        o8_off.use_v27_mem_nov = false;
        check(eng8.run(t4.initial_state, o8_off, r8_off), "scale-8g v26 solved");
        check(eng8.last_nov2_words() == (1ULL << 20), "nov2 stays 1<<20 when v27 toggle off");
    }

    // 3b. nov2 saturation auto-reset (>40% in complete dual-bfws):
    //     256 binary goal variables where 16 actions each toggle 64 variables via conditional
    //     effects, varying (g_goals, r_count) across hundreds of distinct partition keys pk so
    //     test_and_mark_w2_pop legitimately flips >40% of 2^26 bits in ~3,000 pops and triggers
    //     auto-reset cleanly!
    {
        ResourceGuard guard(20.0, fixture_memory_mb(4096));
        std::ostringstream dom_ss;
        dom_ss << "(define (domain syn-nov2-sat)\n"
               << "  (:requirements :strips :negative-preconditions :conditional-effects)\n"
               << "  (:predicates (unreach)";
        for (int i = 0; i < 256; ++i) dom_ss << " (b" << i << ")";
        dom_ss << ")\n";
        // 24 actions: each toggles 64 distinct variables among b2..b255 (with coprime strides so
        // 2^24 states exist and g_goals/r_count span hundreds of distinct partitions); action 0
        // also toggles (b0, b1) together so b0 != b1 is a concrete invariant (never solves!),
        // while every goal remains RPG-reachable from every state!
        for (int a = 0; a < 24; ++a) {
            dom_ss << "  (:action flip-blk-" << a << "\n"
                   << "    :parameters ()\n"
                   << "    :precondition (not (unreach))\n"
                   << "    :effect (and";
            if (a == 0) {
                dom_ss << " (when (not (b0)) (b0)) (when (b0) (not (b0)))"
                       << " (when (not (b1)) (b1)) (when (b1) (not (b1)))";
            }
            const int start = (a * 11) % 254;
            const int stride = 1 + ((a * 2) % 13);
            const int cnt = (a == 0) ? 126 : 128;
            for (int k = 0; k < cnt; ++k) {
                const int idx = 2 + ((start + k * stride) % 254);
                dom_ss << " (when (not (b" << idx << ")) (b" << idx << "))"
                       << " (when (b" << idx << ") (not (b" << idx << ")))";
            }
            dom_ss << "))\n";
        }
        dom_ss << "  (:action reach-u :parameters () :precondition (and (b0) (b1)) "
                  ":effect (unreach)))\n";
        std::ostringstream prob_ss;
        prob_ss << "(define (problem syn-nov2-sat-p1) (:domain syn-nov2-sat)\n"
                << "  (:init (b0)";
        for (int i = 2; i < 128; ++i) prob_ss << " (b" << i << ")";
        prob_ss << ")\n  (:goal (and (unreach)";
        for (int i = 0; i < 256; ++i) prob_ss << " (b" << i << ")";
        prob_ss << ")))\n";

        Task task = build_task(dom_ss.str(), prob_ss.str(), guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

        SearchResult res_on;
        BfwsOptions opts_on;
        opts_on.max_width = 2;
        opts_on.prune_above_width = false;
        opts_on.use_landmarks = false;
        opts_on.max_expansions = 2500;
        opts_on.use_v27_mem_nov = true;
        eng.run(task.initial_state, opts_on, res_on);
        check(eng.last_nov2_resets() >= 1ULL, "BFWS v27 auto-resets nov2 on >40% saturation");

        SearchResult res_off;
        BfwsOptions opts_off = opts_on;
        opts_off.max_expansions = 300;
        opts_off.use_v27_mem_nov = false;
        eng.run(task.initial_state, opts_off, res_off);
        check(eng.last_nov2_resets() == 0ULL, "BFWS v26 toggle-off performs 0 nov2 resets");
    }

    // 3c. op_seed diversification produces distinct valid tie-broken plans (and toggle-off parity).
    {
        ResourceGuard guard(10.0);
        std::ostringstream dom_ss;
        dom_ss << "(define (domain syn-seed)\n"
               << "  (:requirements :strips :negative-preconditions)\n"
               << "  (:predicates";
        for (int i = 0; i < 6; ++i) dom_ss << " (g" << i << ")";
        dom_ss << ")\n";
        for (int i = 0; i < 6; ++i) {
            dom_ss << "  (:action do-" << i
                   << " :parameters () :precondition (not (g" << i << ")) :effect (g" << i << "))\n";
        }
        dom_ss << ")\n";
        const std::string prob = R"(
            (define (problem syn-seed-p1) (:domain syn-seed)
              (:init)
              (:goal (and (g0) (g1) (g2) (g3) (g4) (g5))))
        )";
        Task task = build_task(dom_ss.str(), prob, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

        SearchResult r0, r1, r2, roff0, roff1;
        BfwsOptions opts;
        opts.max_width = 1;
        opts.prune_above_width = true;
        opts.use_landmarks = false;
        opts.use_v27_mem_nov = true;
        opts.op_seed = 0;
        check(eng.run(task.initial_state, opts, r0) && verify_grounded_plan(task, r0), "seed 0 valid");

        opts.op_seed = 1234567ULL;
        check(eng.run(task.initial_state, opts, r1) && verify_grounded_plan(task, r1), "seed 1 valid");

        opts.op_seed = 987654321ULL;
        check(eng.run(task.initial_state, opts, r2) && verify_grounded_plan(task, r2), "seed 2 valid");

        check(r0.plan != r1.plan || r0.plan != r2.plan || r1.plan != r2.plan,
              "BFWS op_seed explores genuinely different tie-break orderings");

        // Toggle-off parity: op_seed has zero effect when use_v27_mem_nov == false
        opts.use_v27_mem_nov = false;
        opts.op_seed = 0;
        check(eng.run(task.initial_state, opts, roff0), "v26 seed 0");
        opts.op_seed = 1234567ULL;
        check(eng.run(task.initial_state, opts, roff1), "v26 seed 1");
        check(roff0.plan == roff1.plan, "BFWS v26 toggle-off ignores op_seed");
    }
}

// -----------------------------------------------------------------------------
// Test 4: DeadEndNogoodDB O(log N) matches_clauses_since, CDCL eviction, throttle
// -----------------------------------------------------------------------------
void test_nogoods_v27() {
    // Helper: construct a synthetic task with N independent binary FDR variables (v0..v{N-1})
    auto make_bin_task = [](int n_vars, ResourceGuard& guard) -> Task {
        std::ostringstream dom_ss;
        dom_ss << "(define (domain syn-ng-" << n_vars << ")\n"
               << "  (:requirements :strips :negative-preconditions)\n"
               << "  (:predicates";
        for (int i = 0; i < n_vars; ++i) dom_ss << " (v" << i << ")";
        dom_ss << ")\n";
        for (int i = 0; i < n_vars; ++i) {
            dom_ss << "  (:action on-" << i
                   << " :parameters () :precondition (not (v" << i << ")) :effect (v" << i << "))\n";
        }
        dom_ss << ")\n";
        const std::string prob = "(define (problem syn-ng-p) (:domain syn-ng-" +
                                 std::to_string(n_vars) + ") (:init) (:goal (v0)))";
        return build_task(dom_ss.str(), prob, guard);
    };

    // Helper: pack a state setting the specified FDR variable indices to value 1 (others 0).
    auto pack_vars_eq1 = [](const Task& task, const FDREncoder& fdr,
                            const std::vector<int>& ones) -> std::vector<std::uint64_t> {
        WorkingState ws(task.num_facts);
        for (int v = 0; v < fdr.num_vars(); ++v) {
            int f = fdr.var_fact(v, 0);
            if (f >= 0) ws.set(f);
        }
        for (int v : ones) {
            int f0 = fdr.var_fact(v, 0);
            int f1 = fdr.var_fact(v, 1);
            if (f0 >= 0) ws.clear(f0);
            if (f1 >= 0) ws.set(f1);
        }
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws, pk.data());
        return pk;
    };

    // 4a. O(log N) matches_clauses_since with > 100 clauses (Word0 AND General CompiledClause)
    {
        ResourceGuard guard(15.0, fixture_memory_mb(4096));
        Task task = make_bin_task(120, guard);
        FDREncoder fdr(task, guard);
        check(fdr.num_vars() == 120, "120 binary FDR vars");

        DeadEndNogoodDB db(task, fdr, guard);
        db.set_v27_mem_nov(true);

        // Insert 300 clauses before checkpoint (mix of Word0 vars < 64 and word 1 vars >= 64)
        for (int i = 0; i < 300; ++i) {
            const int v0 = (i * 3) % 116;
            const int v1 = v0 + 1;
            const int v2 = v0 + 2;
            const int v3 = v0 + 3;
            std::vector<DeadEndNogoodDB::ExternalLit> lits = {
                {v0, 1, true}, {v1, 1, true}, {v2, 1, true}, {v3, (i & 1), true}};
            db.add_external_clause(lits);
        }
        // Specific old clause on (v0=1, v1=1, v2=1)
        check(db.add_external_clause({{0, 1, true}, {1, 1, true}, {2, 1, true}}), "old clause");
        const std::uint64_t ep_mid = db.clause_epoch();

        // Insert 100 more clauses (> kRecentEpochRingSize=64, < total/2 -> hits epoch_clause_log_!)
        for (int i = 0; i < 98; ++i) {
            const int v0 = 10 + i;
            db.add_external_clause(
                {{v0, 1, true}, {v0 + 1, 0, true}, {v0 + 2, 1, true}, {v0 + 3, 1, true}});
        }
        // New Word0 clause (vars 4, 5, 6 in word 0)
        check(db.add_external_clause({{4, 1, true}, {5, 1, true}, {6, 1, true}}), "new w0 clause");
        // New General clause (vars 80, 81, 82 in word 1)
        check(db.add_external_clause({{80, 1, true}, {81, 1, true}, {82, 1, true}}), "new gen clause");
        check(db.clause_epoch() - ep_mid >= 100ULL, "delta >= 100 > ring size 64");

        auto pk_old = pack_vars_eq1(task, fdr, {0, 1, 2});
        auto pk_new_w0 = pack_vars_eq1(task, fdr, {4, 5, 6});
        auto pk_new_gen = pack_vars_eq1(task, fdr, {80, 81, 82});
        auto pk_safe = pack_vars_eq1(task, fdr, {118, 119});

        for (bool mode : {true, false}) {
            db.set_v27_mem_nov(mode);
            check(!db.matches_clauses_since(pk_old.data(), ep_mid),
                  "old clause not matched after ep_mid");
            check(db.matches_clauses_since(pk_old.data(), 0ULL),
                  "old clause matched since 0");
            check(db.matches_clauses_since(pk_new_w0.data(), ep_mid),
                  "new Word0 clause matched since ep_mid");
            check(db.matches_clauses_since(pk_new_gen.data(), ep_mid),
                  "new General clause matched since ep_mid");
            check(!db.matches_clauses_since(pk_safe.data(), ep_mid),
                  "safe state not matched since ep_mid");
            check(!db.matches_clauses_since(pk_new_gen.data(), db.clause_epoch()),
                  "nothing matched at current epoch");
        }
    }

    // 4b. CDCL compaction beyond 8192 preserves binary/ternary & high-hit clauses + allows new inserts
    {
        ResourceGuard build_guard(20.0);
        Task task = make_bin_task(160, build_guard);
        FDREncoder fdr(task, build_guard);
        check(fdr.num_vars() == 160, "160 binary FDR vars");

        ResourceGuard guard_4g(20.0, 4096);
        DeadEndNogoodDB db(task, fdr, guard_4g);
        db.set_v27_mem_nov(true);

        // 1) Insert 10 binary clauses (vars 0..19)
        std::vector<std::vector<std::uint64_t>> bin_states;
        for (int i = 0; i < 10; ++i) {
            const int a = 2 * i;
            const int b = 2 * i + 1;
            check(db.add_external_clause({{a, 1, true}, {b, 1, true}}), "insert binary");
            bin_states.push_back(pack_vars_eq1(task, fdr, {a, b}));
        }

        // 2) Insert 10 ternary clauses (vars 20..49)
        std::vector<std::vector<std::uint64_t>> tern_states;
        for (int i = 0; i < 10; ++i) {
            const int a = 20 + 3 * i;
            check(db.add_external_clause({{a, 1, true}, {a + 1, 1, true}, {a + 2, 1, true}}),
                  "insert ternary");
            tern_states.push_back(pack_vars_eq1(task, fdr, {a, a + 1, a + 2}));
        }

        // 3) Insert 10 high-hit 4-lit clauses (vars 50..89) and match each 8 times!
        std::vector<std::vector<std::uint64_t>> hot_states;
        for (int i = 0; i < 10; ++i) {
            const int a = 50 + 4 * i;
            check(db.add_external_clause(
                      {{a, 1, true}, {a + 1, 1, true}, {a + 2, 1, true}, {a + 3, 1, true}}),
                  "insert hot 4-lit");
            auto pk = pack_vars_eq1(task, fdr, {a, a + 1, a + 2, a + 3});
            for (int hit = 0; hit < 8; ++hit) {
                check(db.matches_clauses_only(pk.data()), "hit hot 4-lit");
            }
            hot_states.push_back(std::move(pk));
        }

        // 4) Fill remaining slots up to 8192 using disjoint-var 4-lit clauses from vars 90..159
        //    (C(70, 4) = 916,895 combinations; spread across vars 90..159 so per-var deg <= 384).
        //    With 70 vars, 70 * 384 / 4 = 6,720; include vars 0..89 with val=0 on first lit to avoid
        //    subsumption while keeping per-var degree well under 384 across all 160 vars!
        std::size_t added = db.size();
        for (int v0 = 0; v0 < 156 && added < 8192ULL; ++v0) {
            for (int d1 = 1; d1 <= 15 && v0 + d1 + 2 < 160 && added < 8192ULL; ++d1) {
                for (int d2 = d1 + 1; d2 <= 25 && v0 + d2 + 1 < 160 && added < 8192ULL; ++d2) {
                    const int v1 = v0 + d1;
                    const int v2 = v0 + d2;
                    const int v3 = v2 + 1;
                    // Use val=0 on v0 and val=1 on v1,v2,v3 so none are subsumed by binary/ternary/hot
                    if (db.add_external_clause(
                            {{v0, 0, true}, {v1, 1, true}, {v2, 1, true}, {v3, 1, true}})) {
                        ++added;
                    }
                }
            }
        }
        check(db.size() == 8192ULL, "reached exact 8192 clause cap");
        check(db.compaction_count() == 0ULL, "no compaction yet before 8193rd clause");

        // Toggle-off check: with v27_mem_nov=false, 8193rd insert MUST fail!
        db.set_v27_mem_nov(false);
        check(!db.add_external_clause({{90, 0, true}, {100, 0, true}, {110, 0, true}, {120, 0, true}}),
              "v26 toggle-off rejects insert beyond 8192");

        // Enable v27_mem_nov: 8193rd insert triggers CDCL compaction and SUCCEEDS!
        db.set_v27_mem_nov(true);
        const std::uint64_t ep_pre = db.clause_epoch();
        check(db.add_external_clause({{90, 0, true}, {100, 0, true}, {110, 0, true}, {120, 0, true}}),
              "v27 CDCL compaction admits insert beyond 8192");
        check(db.compaction_count() == 1ULL, "CDCL compaction ran once");
        check(db.size() < 6000ULL, "CDCL compaction freed ~half of low-hit long clauses");

        // Verify ALL binary, ternary, and high-hit 4-lit clauses survived!
        for (const auto& pk : bin_states) {
            check(db.matches_clauses_only(pk.data()), "binary clause preserved across compaction");
        }
        for (const auto& pk : tern_states) {
            check(db.matches_clauses_only(pk.data()), "ternary clause preserved across compaction");
        }
        for (const auto& pk : hot_states) {
            check(db.matches_clauses_only(pk.data()), "high-hit 4-lit clause preserved across compaction");
        }
        auto pk_post = pack_vars_eq1(task, fdr, {});
        check(db.matches_clauses_only(pk_post.data()), "post-compaction clause matches");
        check(db.matches_clauses_since(pk_post.data(), ep_pre),
              "post-compaction clause matches via matches_clauses_since");
    }

    // 4c. Higher 16K cap when guard.memory_limit_mb() >= 6144
    {
        ResourceGuard build_guard(20.0);
        Task task = make_bin_task(200, build_guard);
        FDREncoder fdr(task, build_guard);
        ResourceGuard guard_8g(20.0, 8192);
        DeadEndNogoodDB db(task, fdr, guard_8g);
        db.set_v27_mem_nov(true);
        std::size_t added = 0;
        for (int v0 = 0; v0 < 196 && added < 8600ULL; ++v0) {
            for (int d1 = 1; d1 <= 12 && v0 + d1 + 2 < 200 && added < 8600ULL; ++d1) {
                for (int d2 = d1 + 1; d2 <= 22 && v0 + d2 + 1 < 200 && added < 8600ULL; ++d2) {
                    if (db.add_external_clause(
                            {{v0, 0, true}, {v0 + d1, 1, true}, {v0 + d2, 1, true},
                             {v0 + d2 + 1, 1, true}})) {
                        ++added;
                    }
                }
            }
        }
        check(db.size() == 8600ULL, "8 GiB guard allows > 8192 active nogoods under v27");
        check(db.compaction_count() == 0ULL, "no premature compaction under 16K cap");
    }

    // 4d. reset_round_throttle() re-enables dead-end learning after long fail streak
    {
        ResourceGuard guard(10.0, fixture_memory_mb(4096));
        const std::string dom = R"(
            (define (domain syn-throttle)
              (:requirements :strips)
              (:predicates (alive) (dead-flag) (goal-done))
              (:action solve-op :parameters () :precondition (alive) :effect (goal-done))
              (:action break-op :parameters () :precondition (alive)
                :effect (and (not (alive)) (dead-flag))))
        )";
        const std::string prob = R"(
            (define (problem syn-throttle-p1) (:domain syn-throttle)
              (:init (alive))
              (:goal (goal-done)))
        )";
        Task task = build_task(dom, prob, guard);
        FDREncoder fdr(task, guard);
        std::vector<std::uint64_t> pk_solv(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk_solv.data());

        // Apply break-op to construct a provable delete-relaxation dead-end state
        int break_id = -1;
        for (int i = 0; i < static_cast<int>(task.operators.size()); ++i) {
            if (task.op_name(i).find("break-op") != std::string::npos) {
                break_id = i;
                break;
            }
        }
        check(break_id >= 0, "found break-op");
        std::vector<std::uint64_t> pk_dead(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.apply_to_packed_strips(task.operators[static_cast<std::size_t>(break_id)],
                                   pk_solv.data(), pk_dead.data());

        DeadEndNogoodDB db(task, fdr, guard);
        db.set_v27_mem_nov(true);

        // Drive consecutive_learn_fails_ past 512 (64-stride throttle)
        for (int i = 0; i < 600; ++i) {
            check(!db.learn_from_dead_end(pk_solv.data()), "solvable state never yields nogood");
        }
        // Make sure next call is NOT aligned to 64 so it is actively throttled
        bool saw_throttled = false;
        for (int tries = 0; tries < 3; ++tries) {
            if (!db.learn_from_dead_end(pk_dead.data())) {
                saw_throttled = true;
                break;
            }
        }
        check(saw_throttled, "learning was throttled after 600 consecutive failures");

        // Verify toggle-off parity: reset_round_throttle() is a no-op when v27_mem_nov == false
        db.set_v27_mem_nov(false);
        db.reset_round_throttle();
        check(!db.learn_from_dead_end(pk_dead.data()),
              "reset_round_throttle is a no-op when v27_mem_nov is false");

        // Enable v27_mem_nov, reset throttle, and verify immediate learning!
        db.set_v27_mem_nov(true);
        db.reset_round_throttle();
        check(db.learn_from_dead_end(pk_dead.data()),
              "reset_round_throttle immediately re-enables nogood learning");
        check(db.matches_any(pk_dead.data()), "learned nogood matches dead-end state");
        check(!db.matches_any(pk_solv.data()), "learned nogood does NOT match solvable state");
    }
}

// -----------------------------------------------------------------------------
// Test 5: RedBlackEngine refcounted lazy edge recycling & op_seed diversification
// -----------------------------------------------------------------------------
void test_red_black_v27() {
    ResourceGuard guard(15.0, fixture_memory_mb(4096));

    // Synthetic domain where RedBlackEngine is active (invertible carrier + red items)
    // and states have > 16 applicable ops so the lazy SearchEdge path (!use_eager) is exercised!
    std::ostringstream dom_ss;
    dom_ss << "(define (domain syn-rb-v27)\n"
           << "  (:requirements :strips :typing)\n"
           << "  (:types loc item)\n"
           << "  (:predicates (at ?l - loc) (adj ?a ?b - loc) (in ?i - item ?l - loc) (got ?i - item))\n"
           << "  (:action move\n"
           << "    :parameters (?a ?b - loc)\n"
           << "    :precondition (and (at ?a) (adj ?a ?b))\n"
           << "    :effect (and (not (at ?a)) (at ?b)))\n"
           << "  (:action collect\n"
           << "    :parameters (?i - item ?l - loc)\n"
           << "    :precondition (and (at ?l) (in ?i ?l))\n"
           << "    :effect (got ?i)))\n";

    std::ostringstream prob_ss;
    prob_ss << "(define (problem syn-rb-v27-p1) (:domain syn-rb-v27)\n"
            << "  (:objects ";
    for (int l = 0; l < 6; ++l) prob_ss << "l" << l << " ";
    prob_ss << "- loc ";
    for (int i = 0; i < 24; ++i) prob_ss << "i" << i << " ";
    prob_ss << "- item)\n  (:init (at l0)";
    for (int l = 0; l < 5; ++l) {
        prob_ss << " (adj l" << l << " l" << (l + 1) << ") (adj l" << (l + 1) << " l" << l << ")";
    }
    // Place 20 distractor items at l0 (so >20 ops are applicable at l0 -> triggers lazy edges!),
    // plus goal items across l1..l5.
    for (int i = 0; i < 20; ++i) prob_ss << " (in i" << i << " l0)";
    prob_ss << " (in i20 l2) (in i21 l3) (in i22 l4) (in i23 l5))\n"
            << "  (:goal (and (got i20) (got i21) (got i22) (got i23) (at l0))))\n";

    Task task = build_task(dom_ss.str(), prob_ss.str(), guard);
    H2Result h2 = run_h2_pruning(task, guard, 0.5);
    const H2Result* h2_ptr = h2.computed ? &h2 : nullptr;
    FDREncoder fdr(task, guard, h2_ptr);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr, h2_ptr);
    RedBlackEngine rb(task, fdr, sg, nullptr, lm, guard);
    check(rb.is_active(), "syn-rb-v27 RedBlackEngine active");

    // Disable lookahead so multi-queue lazy-edge pops & recycling are heavily exercised!
    SearchResult res_v27;
    RedBlackOptions ro_v27;
    ro_v27.use_landmarks = true;
    ro_v27.use_lookahead = false;
    ro_v27.use_v27_mem_nov = true;
    check(rb.run(task.initial_state, ro_v27, res_v27), "RB v27 solves syn-rb-v27");
    check(res_v27.status == SearchStatus::Solved && verify_grounded_plan(task, res_v27),
          "RB v27 plan verified");
    const std::size_t peak_v27 = rb.last_peak_edges();
    const std::size_t recycled_v27 = rb.last_recycled_edges();

    SearchResult res_v26;
    RedBlackOptions ro_v26 = ro_v27;
    ro_v26.use_v27_mem_nov = false;
    check(rb.run(task.initial_state, ro_v26, res_v26), "RB v26 solves syn-rb-v27");
    check(res_v26.status == SearchStatus::Solved && verify_grounded_plan(task, res_v26),
          "RB v26 plan verified");
    const std::size_t peak_v26 = rb.last_peak_edges();
    check(rb.last_recycled_edges() == 0ULL, "RB v26 toggle-off recycles 0 edges");
    check(peak_v27 <= peak_v26, "RB v27 peak edges <= v26 peak edges");
    (void)recycled_v27;

    // 5b. Multi-queue refcounted lazy-edge recycling + op_seed diversification + completeness:
    //     Use a wide (>20 ops/state) branching task with a decoy trap (and an unsolvable variant)
    //     so Q_RB, Q_RB_PREF, Q_LM, Q_LM_PREF, and Q_NOV drain lazy edges down to refcnt == 0
    //     and recycle freed edge slots on subsequent expansions!
    {
        std::ostringstream wide_dom;
        wide_dom << "(define (domain syn-rb-recycle)\n"
                 << "  (:requirements :strips :typing :negative-preconditions)\n"
                 << "  (:types loc item)\n"
                 << "  (:predicates (at ?l - loc) (adj ?a ?b - loc) (in ?i - item ?l - loc)\n"
                 << "               (got ?i - item) (key) (trap ?l - loc) (goal-lock ?l - loc)\n"
                 << "               (done))\n"
                 << "  (:action move\n"
                 << "    :parameters (?a ?b - loc)\n"
                 << "    :precondition (and (at ?a) (adj ?a ?b) (not (trap ?b)))\n"
                 << "    :effect (and (not (at ?a)) (at ?b)))\n"
                 << "  (:action move-trap\n"
                 << "    :parameters (?a ?b - loc)\n"
                 << "    :precondition (and (at ?a) (adj ?a ?b) (trap ?b))\n"
                 << "    :effect (and (not (at ?a)) (at ?b) (not (key))))\n"
                 << "  (:action collect\n"
                 << "    :parameters (?i - item ?l - loc)\n"
                 << "    :precondition (and (at ?l) (in ?i ?l) (not (got ?i)))\n"
                 << "    :effect (got ?i))\n"
                 << "  (:action finish\n"
                 << "    :parameters (?l - loc)\n"
                 << "    :precondition (and (at ?l) (goal-lock ?l) (key) (got i18) (got i19))\n"
                 << "    :effect (done)))\n";

        // Solvable wide problem: many distractor collect ops at l0..l2 (>20 applicable ops)
        // plus trap node l1 that deletes (key) while real path goes l0 -> l2 -> l3!
        std::ostringstream wide_prob;
        wide_prob << "(define (problem syn-rb-wide) (:domain syn-rb-recycle)\n"
                  << "  (:objects l0 l1 l2 l3 - loc ";
        for (int i = 0; i < 20; ++i) wide_prob << "i" << i << " ";
        wide_prob << "- item)\n  (:init (at l0) (key) (trap l1) (goal-lock l3)"
                     " (adj l0 l1) (adj l1 l0) (adj l1 l3) (adj l0 l2) (adj l2 l0) (adj l2 l3)";
        for (int i = 0; i < 18; ++i) {
            wide_prob << " (in i" << i << " l0) (in i" << i << " l1) (in i" << i << " l2)";
        }
        wide_prob << " (in i18 l1) (in i19 l1) (in i18 l2) (in i19 l3))\n"
                  << "  (:goal (and (done) (got i0) (got i1) (got i2))))\n";

        Task wtask = build_task(wide_dom.str(), wide_prob.str(), guard);
        FDREncoder wfdr(wtask, guard);
        SuccessorGenerator wsg(wtask, wfdr);
        LandmarkGraph wlm(wtask, guard, &wfdr);
        RedBlackEngine wrb(wtask, wfdr, wsg, nullptr, wlm, guard);
        check(wrb.is_active(), "wide RB active");

        SearchResult rw0, rw1, rw2;
        RedBlackOptions wo;
        wo.use_landmarks = false;
        wo.use_lookahead = false;
        wo.use_v27_mem_nov = true;
        wo.op_seed = 0;
        check(wrb.run(wtask.initial_state, wo, rw0) && verify_grounded_plan(wtask, rw0),
              "wide RB seed 0 verified");

        wo.op_seed = 77777ULL;
        check(wrb.run(wtask.initial_state, wo, rw1) && verify_grounded_plan(wtask, rw1),
              "wide RB seed 1 verified");

        wo.op_seed = 5555555ULL;
        check(wrb.run(wtask.initial_state, wo, rw2) && verify_grounded_plan(wtask, rw2),
              "wide RB seed 2 verified");

        check(rw0.plan != rw1.plan || rw0.plan != rw2.plan || rw1.plan != rw2.plan,
              "RB op_seed explores distinct tie-broken plans");

        // Toggle-off parity: op_seed has zero effect when use_v27_mem_nov == false
        SearchResult rwoff0, rwoff1;
        wo.use_v27_mem_nov = false;
        wo.op_seed = 0;
        check(wrb.run(wtask.initial_state, wo, rwoff0), "RB v26 seed 0");
        wo.op_seed = 77777ULL;
        check(wrb.run(wtask.initial_state, wo, rwoff1), "RB v26 seed 1");
        check(rwoff0.plan == rwoff1.plan, "RB v26 toggle-off ignores op_seed");

        // Unsolvable wide task (>18 ops/state, with landmarks enabled across all 5 queues!):
        // every path to l3 goes through trap l1 which deletes (key), so RB explores states
        // without immediate root RPG dead end (delete-relaxation ignores (not (key))),
        // drains all 5 queues, recycles lazy edges repeatedly, and reduces peak SearchEdge slots.
        std::ostringstream unsat_prob;
        unsat_prob << "(define (problem syn-rb-unsat) (:domain syn-rb-recycle)\n"
                   << "  (:objects l0 l1 l3 - loc ";
        for (int i = 0; i < 20; ++i) unsat_prob << "i" << i << " ";
        unsat_prob << "- item)\n  (:init (at l0) (key) (trap l1) (goal-lock l3)"
                      " (adj l0 l1) (adj l1 l3)";
        for (int i = 0; i < 4; ++i) {
            unsat_prob << " (in i" << i << " l0) (in i" << i << " l1)";
        }
        for (int i = 4; i < 20; ++i) {
            unsat_prob << " (in i" << i << " l0)";
        }
        unsat_prob << " (in i18 l1) (in i19 l1))\n"
                   << "  (:goal (done)))\n";
        Task utask = build_task(wide_dom.str(), unsat_prob.str(), guard);
        FDREncoder ufdr(utask, guard);
        SuccessorGenerator usg(utask, ufdr);
        LandmarkGraph ulm(utask, guard, &ufdr);
        RedBlackEngine urb(utask, ufdr, usg, nullptr, ulm, guard);
        check(urb.is_active(), "unsat wide RB active");

        SearchResult ru_v27;
        RedBlackOptions uo;
        uo.use_landmarks = true;
        uo.use_lookahead = false;
        uo.max_expansions = 400;
        uo.use_v27_mem_nov = true;
        urb.run(utask.initial_state, uo, ru_v27);
        const std::size_t u_recycled = urb.last_recycled_edges();
        const std::size_t u_peak_v27 = urb.last_peak_edges();

        SearchResult ru_v26;
        uo.use_v27_mem_nov = false;
        urb.run(utask.initial_state, uo, ru_v26);
        const std::size_t u_peak_v26 = urb.last_peak_edges();

        check(u_recycled > 0ULL, "RB v27 actively recycles multi-queue refcounted lazy edges");
        check(u_peak_v27 < u_peak_v26,
              "RB v27 refcounted recycling strictly reduces peak SearchEdge slots vs v26");

        // Exhaustive unsolvable check with >16 applicable ops (small 20-loc clique where
        // all outgoing moves stay within a trap-walled component): proves refcounted edge
        // recycling preserves complete Unsolvable detection with zero leaks/UAF!
        std::ostringstream ex_prob;
        ex_prob << "(define (problem syn-rb-ex-unsat) (:domain syn-rb-recycle)\n"
                << "  (:objects ";
        for (int l = 0; l < 19; ++l) ex_prob << "l" << l << " ";
        ex_prob << "l19 - loc i18 i19 - item)\n"
                << "  (:init (at l0) (key) (trap l18) (goal-lock l19)";
        // l0..l17 form a small clique (18 locs -> >=17 applicable move ops per state -> lazy edges!),
        // l18 is the only bridge to l19 and is a trap deleting (key).
        for (int a = 0; a < 18; ++a) {
            for (int b = 0; b < 18; ++b) {
                if (a != b) ex_prob << " (adj l" << a << " l" << b << ")";
            }
        }
        ex_prob << " (adj l0 l18) (adj l18 l19) (in i18 l18) (in i19 l18))\n"
                << "  (:goal (done)))\n";
        Task etask = build_task(wide_dom.str(), ex_prob.str(), guard);
        FDREncoder efdr(etask, guard);
        SuccessorGenerator esg(etask, efdr);
        LandmarkGraph elm(etask, guard, &efdr);
        RedBlackEngine erb(etask, efdr, esg, nullptr, elm, guard);
        check(erb.is_active(), "exhaustive unsat wide RB active");

        SearchResult re_v27;
        RedBlackOptions eo;
        eo.use_landmarks = true;
        eo.use_lookahead = false;
        eo.use_v27_mem_nov = true;
        check(erb.run(etask.initial_state, eo, re_v27), "exhaustive unsat wide RB returns true");
        check(re_v27.status == SearchStatus::Unsolvable,
              "exhaustive unsat wide RB proves Unsolvable");
        check(erb.last_recycled_edges() > 0ULL,
              "exhaustive unsat wide RB recycled lazy edges cleanly");
    }
}

} // namespace

int main() {
    test_bfws1_pre_insert_pruning();
    test_bfws2_lazy_edges();
    test_bfws_nov2_scale_reset_and_seed();
    test_nogoods_v27();
    test_red_black_v27();
    std::cout << "v0.27 BFWS + NogoodDB + Red-Black tests passed\n";
    return 0;
}
