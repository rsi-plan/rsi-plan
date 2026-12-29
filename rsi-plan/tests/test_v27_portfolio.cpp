#include "bfws.hpp"
#include "grounder.hpp"
#include "lifted.hpp"
#include "orbit_symmetry.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "restart.hpp"
#include "search.hpp"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace autoplan::v27_detail {
bool test_v27_run_single_phase(const Task& task,
                               ResourceGuard& guard,
                               SearchPhase phase,
                               SearchResult& out_res,
                               ProbeOptions probes = {},
                               int round = 2,
                               std::uint64_t round_seed = 0x1234ULL);
bool test_v27_edge_recycling_and_shedding_selftest();
bool test_v27_novelty_saturation_selftest();
bool test_v27_sampled_novelty_saturation_selftest();
bool test_v27_q_res_throttle_selftest();
} // namespace autoplan::v27_detail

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
// Test 1: Refcounted lazy-edge recycling across multiple queues +
//         TypeBasedOpenList reservoir eviction + bulk clear + tail shedding
// -----------------------------------------------------------------------------
void test_refcounted_edge_recycling_and_shedding() {
    check(v27_detail::test_v27_edge_recycling_and_shedding_selftest(),
          "refcounted lazy-edge recycling, tombstone skip, reservoir eviction, and tail shedding");
    std::cout << "PASS: test_refcounted_edge_recycling_and_shedding\n";
}

// -----------------------------------------------------------------------------
// Test 2: Novelty Bloom saturation auto-reset (40% threshold + uint16 wrap)
// -----------------------------------------------------------------------------
void test_novelty_bloom_saturation_reset() {
    check(v27_detail::test_v27_novelty_saturation_selftest(),
          "novelty Bloom 40% saturation auto-reset and epoch wraparound");
    std::cout << "PASS: test_novelty_bloom_saturation_reset\n";
}

// -----------------------------------------------------------------------------
// Test 3: RestartPolicy behavior for WeightedG, StochasticRestart, LmFreeDiverse
// -----------------------------------------------------------------------------
void test_restart_policy_new_phases() {
    auto near_eq = [](double a, double b) noexcept { return std::fabs(a - b) < 1e-12; };

    for (SearchPhase ph : {SearchPhase::LmFreeDiverse, SearchPhase::WeightedG,
                           SearchPhase::StochasticRestart}) {
        check(near_eq(RestartPolicy::compute_probe_patience(ph, 24.0), 5.0),
              "new phase probe patience matches Diversified (5.0s)");

        RestartPolicy p_en(ph, 10.0, 60.0, true);
        RestartPolicy p_div(SearchPhase::Diversified, 10.0, 60.0, true);
        check(p_en.enabled() && p_div.enabled(), "new phase RestartPolicy enabled");
        check(near_eq(p_en.patience(), p_div.patience()),
              "new phase RestartPolicy patience matches Diversified");

        RestartPolicy p_dis(ph, 10.0, 60.0, false);
        check(!p_dis.enabled(), "new phase RestartPolicy disabled when allow_restarts=false");

        RestartPolicy p_ret(ph, 10.0, 60.0, false, 25.0, 0.0, 6.0, 4.0);
        check(p_ret.enabled(), "new phase RestartPolicy enabled whenever return_by > 0");
        const Progress trial{1, 2};
        const Progress paused{4, 8};
        check(p_ret.extend(25.0, false, trial, paused), "new phase leading trial extends cleanly");
        check(near_eq(p_ret.return_by(), 29.0), "new phase extend obeys max_extend_sec");
        check(!p_ret.extend(26.0, false, trial, paused), "new phase refuses second extension");
    }
    std::cout << "PASS: test_restart_policy_new_phases\n";
}

// -----------------------------------------------------------------------------
// Test 4: SearchPhase::LmFreeDiverse, WeightedG, StochasticRestart on STRIPS & ADL
// -----------------------------------------------------------------------------
void test_diverse_phases_strips_and_adl() {
    // 4a. STRIPS chain + distractor branches (multi-step, positive & negative effects)
    const std::string strips_domain = R"(
        (define (domain synth-chain)
          (:requirements :strips :typing)
          (:types node item)
          (:predicates
            (at ?n - node)
            (link ?a ?b - node)
            (has ?i - item)
            (item-at ?i - item ?n - node)
            (delivered ?i - item ?n - node)
            (target ?n - node))
          (:action step
            :parameters (?a ?b - node)
            :precondition (and (at ?a) (link ?a ?b))
            :effect (and (not (at ?a)) (at ?b)))
          (:action take
            :parameters (?i - item ?n - node)
            :precondition (and (at ?n) (item-at ?i ?n))
            :effect (and (not (item-at ?i ?n)) (has ?i)))
          (:action drop
            :parameters (?i - item ?n - node)
            :precondition (and (at ?n) (has ?i) (target ?n))
            :effect (and (not (has ?i)) (delivered ?i ?n))))
    )";
    const std::string strips_prob = R"(
        (define (problem synth-chain-p1) (:domain synth-chain)
          (:objects n0 n1 n2 n3 n4 n5 - node k0 k1 - item)
          (:init
            (at n0)
            (link n0 n1) (link n1 n0)
            (link n1 n2) (link n2 n1)
            (link n2 n3) (link n3 n2)
            (link n3 n4) (link n4 n3)
            (link n4 n5) (link n5 n4)
            (item-at k0 n2)
            (item-at k1 n4)
            (target n5))
          (:goal (and (delivered k0 n5) (delivered k1 n5))))
    )";

    // 4b. ADL task with conditional effects and negative preconditions
    const std::string adl_domain = R"(
        (define (domain synth-adl)
          (:requirements :strips :typing :conditional-effects :negative-preconditions)
          (:types cell flag)
          (:predicates
            (cur ?c - cell)
            (adj ?a ?b - cell)
            (gate ?c - cell)
            (locked ?f - flag)
            (mark ?f - flag)
            (trigger ?c - cell ?f - flag))
          (:action advance
            :parameters (?a ?b - cell)
            :precondition (and (cur ?a) (adj ?a ?b) (not (gate ?b)))
            :effect (and (not (cur ?a)) (cur ?b)
                         (forall (?f - flag)
                           (when (and (trigger ?b ?f) (not (locked ?f)))
                             (mark ?f)))))
          (:action unlock
            :parameters (?c - cell ?f - flag)
            :precondition (and (cur ?c) (locked ?f))
            :effect (not (locked ?f))))
    )";
    const std::string adl_prob = R"(
        (define (problem synth-adl-p1) (:domain synth-adl)
          (:objects c0 c1 c2 c3 c4 - cell f0 f1 - flag)
          (:init
            (cur c0)
            (adj c0 c1) (adj c1 c0)
            (adj c1 c2) (adj c2 c1)
            (adj c2 c3) (adj c3 c2)
            (adj c3 c4) (adj c4 c3)
            (locked f0)
            (trigger c2 f0)
            (trigger c4 f1))
          (:goal (and (mark f0) (mark f1) (cur c4))))
    )";

    ResourceGuard guard(20.0);
    Task strips_task = build_task(strips_domain, strips_prob, guard);
    Task adl_task = build_task(adl_domain, adl_prob, guard);

    for (int round : {2, 3, 4}) {
        for (SearchPhase ph : {SearchPhase::LmFreeDiverse, SearchPhase::WeightedG,
                               SearchPhase::StochasticRestart, SearchPhase::Default}) {
            ProbeOptions probes;
            probes.agenda = false;
            probes.v27_portfolio = true;
            probes.v27_mem_nov = true;
            const std::uint64_t seed = 0x9e3779b97f4a7c15ULL * static_cast<std::uint64_t>(round);

            {
                SearchResult res;
                check(v27_detail::test_v27_run_single_phase(strips_task, guard, ph, res, probes,
                                                            round, seed),
                      "STRIPS task solved by diverse SearchPhase");
                check(res.status == SearchStatus::Solved, "STRIPS status Solved");
                check(verify_grounded_plan(strips_task, res), "STRIPS plan concretely verified");
            }
            {
                SearchResult res;
                check(v27_detail::test_v27_run_single_phase(adl_task, guard, ph, res, probes,
                                                            round, seed),
                      "ADL task solved by diverse SearchPhase");
                check(res.status == SearchStatus::Solved, "ADL status Solved");
                check(verify_grounded_plan(adl_task, res), "ADL plan concretely verified");
            }
        }
    }
    std::cout << "PASS: test_diverse_phases_strips_and_adl\n";
}

// -----------------------------------------------------------------------------
// Test 5: High-branching lazy-edge GBFS + soundness under memory pressure +
//         single-goal rich-landmark B1 skip + v27 toggle-off parity
// -----------------------------------------------------------------------------
void test_high_branching_soundness_and_toggles() {
    // 5a. High-branching (> 40 applicable actions per state -> forces lazy-edge mode in GBFS!)
    //     Solvable AND unsolvable instances verifying refcounted recycling + soundness.
    const std::string hb_domain = R"(
        (define (domain synth-branch)
          (:requirements :strips :typing)
          (:types slot step)
          (:predicates
            (at ?s - step)
            (next ?a ?b - step)
            (idle ?k - slot)
            (busy ?k - slot)
            (done ?s - step))
          (:action toggle-on
            :parameters (?k - slot)
            :precondition (idle ?k)
            :effect (and (not (idle ?k)) (busy ?k)))
          (:action toggle-off
            :parameters (?k - slot)
            :precondition (busy ?k)
            :effect (and (not (busy ?k)) (idle ?k)))
          (:action advance
            :parameters (?a ?b - step)
            :precondition (and (at ?a) (next ?a ?b))
            :effect (and (not (at ?a)) (at ?b) (done ?b))))
    )";
    std::ostringstream hb_prob;
    hb_prob << "(define (problem synth-branch-p1) (:domain synth-branch)\n  (:objects ";
    for (int i = 0; i < 48; ++i) hb_prob << "k" << i << " ";
    hb_prob << "- slot s0 s1 s2 s3 s4 s5 s6 s7 s8 s9 - step)\n  (:init (at s0)";
    for (int i = 0; i < 48; ++i) hb_prob << " (idle k" << i << ")";
    for (int i = 0; i < 9; ++i) hb_prob << " (next s" << i << " s" << (i + 1) << ")";
    hb_prob << ")\n  (:goal (and (at s9) (done s9) (busy k0) (busy k1))))\n";

    std::ostringstream hb_unsat;
    hb_unsat << "(define (problem synth-branch-unsat) (:domain synth-branch)\n  (:objects ";
    for (int i = 0; i < 40; ++i) hb_unsat << "k" << i << " ";
    hb_unsat << "- slot s0 s1 s2 - step)\n  (:init (at s0)";
    for (int i = 0; i < 40; ++i) hb_unsat << " (idle k" << i << ")";
    hb_unsat << " (next s0 s1))\n  (:goal (done s2)))\n";

    // 5b. Single-goal rich-landmark chain (1 goal, >= 10 landmarks -> exercises B1 skip -> B2-LM)
    const std::string lm1g_domain = R"(
        (define (domain synth-lm1g)
          (:requirements :strips :typing)
          (:types stage)
          (:predicates (reached ?s - stage) (edge ?a ?b - stage))
          (:action move
            :parameters (?a ?b - stage)
            :precondition (and (reached ?a) (edge ?a ?b))
            :effect (and (not (reached ?a)) (reached ?b))))
    )";
    std::ostringstream lm1g_prob;
    lm1g_prob << "(define (problem synth-lm1g-p1) (:domain synth-lm1g)\n  (:objects ";
    for (int i = 0; i <= 12; ++i) lm1g_prob << "st" << i << " ";
    lm1g_prob << "- stage)\n  (:init (reached st0)";
    for (int i = 0; i < 12; ++i) lm1g_prob << " (edge st" << i << " st" << (i + 1) << ")";
    lm1g_prob << ")\n  (:goal (reached st12)))\n";

    ResourceGuard guard(20.0);
    Task hb_task = build_task(hb_domain, hb_prob.str(), guard);
    Task unsat_task = build_task(hb_domain, hb_unsat.str(), guard);
    Task lm1g_task = build_task(lm1g_domain, lm1g_prob.str(), guard);

    // Test both toggle-ON (v27) and toggle-OFF (--no-v27-portfolio --no-v27-mem-nov) cleanly!
    for (bool v27_port : {true, false}) {
        for (bool v27_mem : {true, false}) {
            ProbeOptions probes;
            probes.agenda = false;
            probes.v27_portfolio = v27_port;
            probes.v27_mem_nov = v27_mem;

            {
                ResourceGuard g_sol(10.0);
                SearchResult res = run_gbfs(hb_task, g_sol, true, true, probes);
                check(res.status == SearchStatus::Solved,
                      "high-branching lazy-edge task solved under v27 toggle combo");
                check(verify_grounded_plan(hb_task, res),
                      "high-branching lazy-edge plan verified");
            }
            {
                ResourceGuard g_unsat(10.0);
                SearchResult res = run_gbfs(unsat_task, g_unsat, true, true, probes);
                check(res.status == SearchStatus::Unsolvable,
                      "unsolvable high-branching task soundly proved Unsolvable");
            }
            {
                ResourceGuard g_lm(10.0);
                SearchResult res = run_gbfs(lm1g_task, g_lm, true, true, probes);
                check(res.status == SearchStatus::Solved,
                      "single-goal rich-landmark task solved cleanly");
                check(verify_grounded_plan(lm1g_task, res),
                      "single-goal rich-landmark plan verified");
                check(res.plan.size() == 12ULL,
                      "single-goal rich-landmark optimal length 12");
            }
        }
    }

    // 5c. Tight memory guard soundness test: even under an aggressive memory cap, a solvable task
    //     must NEVER return SearchStatus::Unsolvable (only Solved or ResourceLimit).
    {
        ResourceGuard tight_guard(5.0, 256);
        ProbeOptions probes;
        probes.agenda = false;
        probes.v27_portfolio = true;
        probes.v27_mem_nov = true;
        try {
            SearchResult res = run_gbfs(hb_task, tight_guard, true, true, probes);
            check(res.status != SearchStatus::Unsolvable,
                  "solvable task under tight memory guard must NEVER return Unsolvable");
            if (res.status == SearchStatus::Solved) {
                check(verify_grounded_plan(hb_task, res),
                      "tight-memory solved plan must verify cleanly");
            }
        } catch (const ResourceLimitException&) {
            // ResourceLimitException is also a sound outcome under tight memory cap.
        }
    }

    std::cout << "PASS: test_high_branching_soundness_and_toggles\n";
}

// -----------------------------------------------------------------------------
// Test 6: Eager 2-BFWS unpolluted q_w1 promotion (STRIPS + LM + OrbitSymmetry)
// -----------------------------------------------------------------------------
void test_bfws2_eager_qw1_promotion() {
    ResourceGuard guard(20.0);

    // 6a. Synthetic STRIPS task where state S* = (p1, x) is first generated along a
    //     non-novel (!w1) path into q_rest under initial (h, r), then re-reached via
    //     a lower-r path that marks (m) in R_G and drops it into S*, promoting S*
    //     from q_rest into q_w1 without parent cycles or plan corruption.
    const std::string promo_dom = R"(
        (define (domain synth-qw1-promo)
          (:requirements :strips :negative-preconditions)
          (:predicates (p0) (p1) (x) (tag) (m) (d0) (d1) (d2) (d3) (done))
          (:action to-p1
            :parameters ()
            :precondition (p0)
            :effect (and (not (p0)) (p1)))
          (:action mark-x-p0
            :parameters ()
            :precondition (and (p0) (not (x)))
            :effect (x))
          (:action mark-x-p1
            :parameters ()
            :precondition (and (p1) (not (x)))
            :effect (x))
          (:action mark-tag
            :parameters ()
            :precondition (and (p0) (not (tag)))
            :effect (tag))
          (:action mark-d0
            :parameters ()
            :precondition (and (p0) (not (d0)))
            :effect (d0))
          (:action mark-d1
            :parameters ()
            :precondition (and (p0) (not (d1)))
            :effect (d1))
          (:action mark-d2
            :parameters ()
            :precondition (and (p0) (not (d2)))
            :effect (d2))
          (:action mark-d3
            :parameters ()
            :precondition (and (p0) (not (d3)))
            :effect (d3))
          (:action gain-m
            :parameters ()
            :precondition (and (p0) (tag) (not (m)))
            :effect (m))
          (:action jump-to-sstar
            :parameters ()
            :precondition (and (p0) (tag) (m))
            :effect (and (not (p0)) (not (tag)) (not (m)) (p1) (x)))
          (:action decoy-finish
            :parameters ()
            :precondition (and (p1) (x) (m) (d0) (d1) (d2) (d3))
            :effect (done))
          (:action finish-sstar
            :parameters ()
            :precondition (and (p1) (x) (not (m)) (not (tag)))
            :effect (done)))
    )";
    const std::string promo_prob = R"(
        (define (problem synth-qw1-promo-p1) (:domain synth-qw1-promo)
          (:init (p0))
          (:goal (done)))
    )";

    Task task = build_task(promo_dom, promo_prob, guard);
    FDREncoder fdr(task, guard);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);
    BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

    for (bool use_v27 : {true, false}) {
        for (bool use_lm : {false, true}) {
            SearchResult res;
            BfwsOptions opts;
            opts.max_width = 2;
            opts.prune_above_width = true;
            opts.use_landmarks = use_lm;
            opts.use_v27_mem_nov = use_v27;
            opts.lazy_mem_threshold_bytes = 0; // eager 2-BFWS (70% max_bytes default)
            check(eng.run(task.initial_state, opts, res),
                  "eager 2-BFWS solves synth-qw1-promo");
            check(res.status == SearchStatus::Solved,
                  "eager 2-BFWS status Solved on synth-qw1-promo");
            check(verify_grounded_plan(task, res),
                  "eager 2-BFWS plan verified with zero parent cycles");
        }
    }

    // 6b. Eager 2-BFWS q_w1 promotion with OrbitSymmetry active: concrete state mismatch
    //     guard must preserve 100% concrete plan verification on symmetric states.
    const std::string sym_dom = R"(
        (define (domain synth-qw1-orbit)
          (:requirements :strips :typing)
          (:types tok loc)
          (:predicates
            (at ?t - tok ?l - loc)
            (link ?a ?b - loc)
            (flag ?t - tok)
            (all-ready))
          (:action step
            :parameters (?t - tok ?a ?b - loc)
            :precondition (and (at ?t ?a) (link ?a ?b))
            :effect (and (not (at ?t ?a)) (at ?t ?b)))
          (:action mark
            :parameters (?t - tok ?l - loc)
            :precondition (at ?t ?l)
            :effect (flag ?t))
          (:action finish
            :parameters (?t1 ?t2 - tok ?l - loc)
            :precondition (and (at ?t1 ?l) (at ?t2 ?l) (flag ?t1) (flag ?t2))
            :effect (all-ready)))
    )";
    const std::string sym_prob = R"(
        (define (problem synth-qw1-orbit-p1) (:domain synth-qw1-orbit)
          (:objects t0 t1 t2 t3 - tok l0 l1 l2 - loc)
          (:init
            (at t0 l0) (at t1 l0) (at t2 l0) (at t3 l0)
            (link l0 l1) (link l1 l0) (link l1 l2) (link l2 l1))
          (:goal (and (at t0 l2) (at t1 l2) (flag t0) (flag t1) (flag t2) (flag t3))))
    )";
    Task sym_task = build_task(sym_dom, sym_prob, guard);
    FDREncoder sym_fdr(sym_task, guard);
    SuccessorGenerator sym_sg(sym_task, sym_fdr);
    LandmarkGraph sym_lm(sym_task, guard, &sym_fdr);
    TaskSymmetry tsym(sym_task, guard);
    OrbitSymmetry osym(sym_task, sym_fdr, tsym, guard);
    check(osym.is_active(), "synth-qw1-orbit OrbitSymmetry active");

    BfwsEngine sym_eng(sym_task, sym_fdr, sym_sg, nullptr, sym_lm, guard);
    for (bool use_lm : {false, true}) {
        SearchResult res;
        BfwsOptions opts;
        opts.max_width = 2;
        opts.prune_above_width = true;
        opts.use_landmarks = use_lm;
        opts.orbit_sym = &osym;
        opts.use_v27_mem_nov = true;
        opts.lazy_mem_threshold_bytes = 0; // eager 2-BFWS with q_w1 promotion
        check(sym_eng.run(sym_task.initial_state, opts, res),
              "eager 2-BFWS with OrbitSymmetry solves synth-qw1-orbit");
        check(res.status == SearchStatus::Solved && verify_grounded_plan(sym_task, res),
              "eager 2-BFWS with OrbitSymmetry plan verified cleanly");
    }

    std::cout << "PASS: test_bfws2_eager_qw1_promotion\n";
}

// -----------------------------------------------------------------------------
// Test 7: Q_RES_PREF boost-streak throttling + resource task toggle parity
// -----------------------------------------------------------------------------
void test_q_res_boost_streak_throttling() {
    check(v27_detail::test_v27_q_res_throttle_selftest(),
          "Q_RES boost-streak throttling caps consecutive boosts and preserves stall/plateau counters");

    // End-to-end check on a synthetic consumable-resource chain under toggle ON & OFF.
    const std::string res_dom = R"(
        (define (domain synth-res-chain)
          (:requirements :strips :typing)
          (:types unit node)
          (:predicates
            (at ?n - node)
            (edge ?a ?b - node)
            (tok ?u - unit)
            (used ?u - unit)
            (done ?n - node))
          (:action step
            :parameters (?a ?b - node ?u - unit)
            :precondition (and (at ?a) (edge ?a ?b) (tok ?u))
            :effect (and (not (at ?a)) (at ?b) (not (tok ?u)) (used ?u) (done ?b))))
    )";
    std::ostringstream res_prob;
    res_prob << "(define (problem synth-res-chain-p1) (:domain synth-res-chain)\n"
             << "  (:objects u0 u1 u2 u3 u4 u5 - unit n0 n1 n2 n3 n4 - node)\n"
             << "  (:init (at n0) (tok u0) (tok u1) (tok u2) (tok u3) (tok u4) (tok u5)\n"
             << "         (edge n0 n1) (edge n1 n2) (edge n2 n3) (edge n3 n4))\n"
             << "  (:goal (and (at n4) (done n4))))\n";

    ResourceGuard guard(15.0);
    Task rtask = build_task(res_dom, res_prob.str(), guard);
    for (bool v27_port : {true, false}) {
        ResourceGuard g(10.0);
        ProbeOptions probes;
        probes.agenda = false;
        probes.v27_portfolio = v27_port;
        SearchResult res = run_gbfs(rtask, g, true, true, probes);
        check(res.status == SearchStatus::Solved && verify_grounded_plan(rtask, res),
              "resource-chain task solved and verified with Q_RES throttling toggle");
    }

    std::cout << "PASS: test_q_res_boost_streak_throttling\n";
}

// -----------------------------------------------------------------------------
// Test 8: Sampled popcount novelty saturation auto-reset (> 40% fill)
// -----------------------------------------------------------------------------
void test_sampled_popcount_novelty_saturation() {
    check(v27_detail::test_v27_sampled_novelty_saturation_selftest(),
          "sampled 64-word popcount and 256-slot epoch saturation detection above 40%");
    std::cout << "PASS: test_sampled_popcount_novelty_saturation\n";
}

// -----------------------------------------------------------------------------
// Test 9: try_agenda + try_lifted_agenda v0.27 parameters & skip_initial_phases
// -----------------------------------------------------------------------------
void test_agenda_and_lifted_agenda_v27_api() {
    const std::string api_dom = R"(
        (define (domain synth-api-task)
          (:requirements :strips :typing)
          (:types loc)
          (:predicates (at ?l - loc) (link ?a ?b - loc) (visited ?l - loc))
          (:action move
            :parameters (?a ?b - loc)
            :precondition (and (at ?a) (link ?a ?b))
            :effect (and (not (at ?a)) (at ?b) (visited ?b))))
    )";
    std::ostringstream api_prob_ss;
    api_prob_ss << "(define (problem synth-api-task-p1) (:domain synth-api-task)\n"
                << "  (:objects";
    for (int i = 0; i <= 12; ++i) api_prob_ss << " l" << i;
    api_prob_ss << " - loc)\n"
                << "  (:init (at l0) (visited l0)";
    for (int i = 0; i < 12; ++i) {
        api_prob_ss << " (link l" << i << " l" << (i + 1) << ")"
                    << " (link l" << (i + 1) << " l" << i << ")";
    }
    api_prob_ss << ")\n  (:goal (and";
    for (int i = 1; i <= 12; ++i) api_prob_ss << " (visited l" << i << ")";
    api_prob_ss << ")))\n";
    const std::string api_prob = api_prob_ss.str();

    auto domain = parse_domain_str(api_dom);
    auto problem = parse_problem_str(api_prob);
    validate_semantics(domain, problem);

    ResourceGuard guard(15.0);
    Task task = ground_task(domain, problem, guard);

    for (bool use_v27_ag : {true, false}) {
        SearchResult ag_res;
        check(try_agenda(task, guard, ag_res, true, true, true, use_v27_ag),
              "try_agenda with explicit use_v27_agenda solves synth-api-task");
        check(ag_res.status == SearchStatus::Solved && verify_grounded_plan(task, ag_res),
              "try_agenda plan concretely verified");
    }

    for (bool use_v27_lif : {true, false}) {
        SearchResult lif_res;
        const double hard_b = use_v27_lif ? 5.0 : 0.0;
        check(try_lifted_agenda(domain, problem, guard, 2.0, lif_res,
                                /*trace=*/false, true, true, 1.0, true, true,
                                true, true, true, use_v27_lif, hard_b),
              "try_lifted_agenda with explicit hard_budget_sec solves synth-api-task");
        check(lif_res.status == SearchStatus::Solved && verify_grounded_plan(task, lif_res),
              "try_lifted_agenda plan concretely verified");
    }

    // Verify LiftedOptions::skip_initial_phases compiles and runs cleanly.
    {
        LiftedOptions lopts;
        lopts.skip_initial_phases = true;
        lopts.v27_lifted = true;
        SearchResult lres = run_lifted(domain, problem, guard, lopts);
        check(lres.status == SearchStatus::Solved && verify_grounded_plan(task, lres),
              "run_lifted with skip_initial_phases=true solves and verifies");
    }

    std::cout << "PASS: test_agenda_and_lifted_agenda_v27_api\n";
}

} // namespace

int main() {
    test_refcounted_edge_recycling_and_shedding();
    test_novelty_bloom_saturation_reset();
    test_restart_policy_new_phases();
    test_diverse_phases_strips_and_adl();
    test_high_branching_soundness_and_toggles();
    test_bfws2_eager_qw1_promotion();
    test_q_res_boost_streak_throttling();
    test_sampled_popcount_novelty_saturation();
    test_agenda_and_lifted_agenda_v27_api();
    std::cout << "ALL test_v27_portfolio TESTS PASSED!\n";
    return 0;
}
