#include "fixture_memory.hpp"
#include "lifted.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace autoplan::detail {
int v27_test_fact_cap(std::size_t mem_limit_mb,
                      bool v21_fixes,
                      bool v25_lifted,
                      bool v26_lifted,
                      bool v27_lifted);
bool v27_test_plan_compaction(
    const DomainAST& domain,
    const ProblemAST& problem,
    ResourceGuard& guard,
    const std::vector<std::pair<std::string, std::vector<std::string>>>& raw_steps_str,
    SearchResult& out_before,
    SearchResult& out_after);
SearchResult v27_test_gbfs_mode(const DomainAST& domain,
                                const ProblemAST& problem,
                                ResourceGuard& guard,
                                const LiftedOptions& options,
                                double deadline_sec,
                                std::size_t max_expansions,
                                double stall_sec,
                                std::uint64_t round_seed,
                                int gbfs_mode,
                                bool* out_hit_mem_or_drain);
bool v27_test_agenda_watermark(const DomainAST& domain,
                               const ProblemAST& problem,
                               ResourceGuard& guard,
                               double budget_sec,
                               bool v27_lifted,
                               int goal_order_mode,
                               std::uint64_t round_seed,
                               SearchResult& out_res,
                               int& out_seed_unsat,
                               std::size_t& out_seed_len,
                               bool& out_seed_valid);
bool v27_test_agent_reach_sig_and_demand(const DomainAST& domain,
                                         const ProblemAST& problem,
                                         ResourceGuard& guard,
                                         int& out_num_art,
                                         int& out_checked_entries,
                                         bool& out_demand_parity);
} // namespace autoplan::detail

using namespace autoplan;

namespace {

void require(bool cond, const char* msg, int line) {
    if (!cond) {
        std::cerr << "FAIL at line " << line << ": " << msg << "\n";
        std::exit(1);
    }
}
#define REQ(cond, msg) require((cond), (msg), __LINE__)

void test_fact_cap_scaling_and_fallback() {
    // v27_lifted=true: linear scaling between 4 GiB (2M) and 8 GiB (5M), capped at 5M.
    REQ(detail::v27_test_fact_cap(0, true, true, true, true) == 2000000,
        "v27 fact_cap at unlimited (0 MiB) must be 2,000,000");
    REQ(detail::v27_test_fact_cap(512, true, true, true, true) == 1000000,
        "v27 fact_cap below 1 GiB must be 1,000,000");
    REQ(detail::v27_test_fact_cap(1024, true, true, true, true) == 2000000,
        "v27 fact_cap at 1 GiB must be 2,000,000");
    REQ(detail::v27_test_fact_cap(4096, true, true, true, true) == 2000000,
        "v27 fact_cap at 4 GiB must be 2,000,000");
    REQ(detail::v27_test_fact_cap(6144, true, true, true, true) == 3500000,
        "v27 fact_cap at 6 GiB must interpolate to 3,500,000");
    REQ(detail::v27_test_fact_cap(8192, true, true, true, true) == 5000000,
        "v27 fact_cap at 8 GiB must be 5,000,000");
    REQ(detail::v27_test_fact_cap(16384, true, true, true, true) == 5000000,
        "v27 fact_cap above 8 GiB must cap at 5,000,000");

    // v27_lifted=false: exact v0.26 / v0.25 fallback parity.
    REQ(detail::v27_test_fact_cap(8192, true, true, true, false) == 2000000,
        "v26 fallback fact_cap at 8 GiB must stay 2,000,000");
    REQ(detail::v27_test_fact_cap(4096, true, true, true, false) == 2000000,
        "v26 fallback fact_cap at 4 GiB must stay 2,000,000");
    REQ(detail::v27_test_fact_cap(4096, true, true, false, false) == 1500000,
        "v25 fallback fact_cap at 4 GiB must stay 1,500,000");

    std::cout << "[PASS] test_fact_cap_scaling_and_fallback\n";
}

void test_plan_compaction_cycle_redundant_and_conditional() {
    const std::string dom_str = R"(
        (define (domain synth-compact)
          (:requirements :strips :typing :action-costs :conditional-effects)
          (:types pos auxobj - object)
          (:predicates
            (cur ?p - pos)
            (edge ?a ?b - pos)
            (flag ?x - auxobj)
            (armed)
            (cond-ok)
            (goal-done))
          (:functions (total-cost))
          (:action op-move
            :parameters (?a ?b - pos)
            :precondition (and (cur ?a) (edge ?a ?b))
            :effect (and (not (cur ?a)) (cur ?b) (increase (total-cost) 3)))
          (:action op-set-flag
            :parameters (?x - auxobj)
            :precondition (and)
            :effect (and (flag ?x) (increase (total-cost) 5)))
          (:action op-arm
            :parameters ()
            :precondition (and)
            :effect (and (armed) (increase (total-cost) 2)))
          (:action op-trigger
            :parameters (?p - pos)
            :precondition (and (cur ?p))
            :effect (and (goal-done)
                         (when (armed) (cond-ok))
                         (increase (total-cost) 1))))
    )";

    const std::string prob_basic_str = R"(
        (define (problem p-basic) (:domain synth-compact)
          (:objects p0 p1 p2 - pos x0 x1 - auxobj)
          (:init (= (total-cost) 0)
                 (cur p0)
                 (edge p0 p1) (edge p1 p0)
                 (edge p1 p2) (edge p2 p1))
          (:goal (and (cur p2) (goal-done))))
    )";

    const std::string prob_cond_str = R"(
        (define (problem p-cond) (:domain synth-compact)
          (:objects p0 p1 - pos x0 - auxobj)
          (:init (= (total-cost) 0)
                 (cur p0)
                 (edge p0 p1))
          (:goal (and (cur p1) (goal-done) (cond-ok))))
    )";

    const auto dom = parse_domain_str(dom_str);
    const auto prob_basic = parse_problem_str(prob_basic_str);
    const auto prob_cond = parse_problem_str(prob_cond_str);
    validate_semantics(dom, prob_basic);
    validate_semantics(dom, prob_cond);

    // Case A: Pass 1 state-cycle elimination (p0 -> p1 -> p2 -> p1 -> p0 -> p1 -> p2 -> trigger)
    {
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        std::vector<std::pair<std::string, std::vector<std::string>>> steps = {
            {"op-move", {"p0", "p1"}},
            {"op-move", {"p1", "p2"}},
            {"op-move", {"p2", "p1"}},
            {"op-move", {"p1", "p0"}},
            {"op-move", {"p0", "p1"}},
            {"op-move", {"p1", "p2"}},
            {"op-trigger", {"p2"}},
        };
        SearchResult before, after;
        REQ(detail::v27_test_plan_compaction(dom, prob_basic, guard, steps, before, after),
            "Cycle compaction must preserve full lifted plan validity");
        REQ(before.plan.size() == 7 && std::abs(before.plan_cost - 19.0) < 1e-6,
            "Original cyclic plan must have 7 steps and cost 19");
        REQ(after.plan.size() == 3 && std::abs(after.plan_cost - 7.0) < 1e-6,
            "Compacted plan must eliminate full cycle to 3 steps and cost 7");
    }

    // Case B: Pass 2 non-cycle redundant-step pruning (irrelevant flag actions)
    {
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        std::vector<std::pair<std::string, std::vector<std::string>>> steps = {
            {"op-set-flag", {"x0"}},
            {"op-move", {"p0", "p1"}},
            {"op-set-flag", {"x1"}},
            {"op-move", {"p1", "p2"}},
            {"op-trigger", {"p2"}},
        };
        SearchResult before, after;
        REQ(detail::v27_test_plan_compaction(dom, prob_basic, guard, steps, before, after),
            "Redundant-step compaction must preserve full lifted plan validity");
        REQ(before.plan.size() == 5 && std::abs(before.plan_cost - 17.0) < 1e-6,
            "Original plan with redundant flags must have 5 steps and cost 17");
        REQ(after.plan.size() == 3 && std::abs(after.plan_cost - 7.0) < 1e-6,
            "Pass 2 must prune both irrelevant steps to 3 steps and cost 7");
    }

    // Case C: Minimal necessary plan must remain unchanged
    {
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        std::vector<std::pair<std::string, std::vector<std::string>>> steps = {
            {"op-move", {"p0", "p1"}},
            {"op-move", {"p1", "p2"}},
            {"op-trigger", {"p2"}},
        };
        SearchResult before, after;
        REQ(detail::v27_test_plan_compaction(dom, prob_basic, guard, steps, before, after),
            "Compaction on minimal plan must remain valid");
        REQ(after.plan.size() == 3 && std::abs(after.plan_cost - 7.0) < 1e-6,
            "Minimal plan must not be altered");
    }

    // Case D: Conditional effect dependency must NOT be pruned (op-arm is needed for cond-ok)
    {
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        std::vector<std::pair<std::string, std::vector<std::string>>> steps = {
            {"op-set-flag", {"x0"}},
            {"op-arm", {}},
            {"op-move", {"p0", "p1"}},
            {"op-trigger", {"p1"}},
        };
        SearchResult before, after;
        REQ(detail::v27_test_plan_compaction(dom, prob_cond, guard, steps, before, after),
            "Compaction with conditional effect dependency must preserve validity");
        REQ(after.plan.size() == 3 && std::abs(after.plan_cost - 6.0) < 1e-6,
            "Only irrelevant op-set-flag may be pruned; op-arm must be kept");
    }

    std::cout << "[PASS] test_plan_compaction_cycle_redundant_and_conditional\n";
}

void test_gbfs_modes_seeds_and_truncation_soundness() {
    const std::string dom_str = R"(
        (define (domain synth-modes)
          (:requirements :strips :typing :negative-preconditions :conditional-effects)
          (:types loc key - object)
          (:predicates
            (at ?l - loc)
            (adj ?a ?b - loc)
            (key-at ?k - key ?l - loc)
            (holding ?k - key)
            (unlocked ?l - loc)
            (needs ?l - loc ?k - key)
            (done))
          (:action op-go
            :parameters (?a ?b - loc)
            :precondition (and (at ?a) (adj ?a ?b) (unlocked ?b))
            :effect (and (not (at ?a)) (at ?b)))
          (:action op-take
            :parameters (?k - key ?l - loc)
            :precondition (and (at ?l) (key-at ?k ?l) (not (holding ?k)))
            :effect (and (holding ?k) (not (key-at ?k ?l))))
          (:action op-unlock
            :parameters (?a ?b - loc ?k - key)
            :precondition (and (at ?a) (adj ?a ?b) (needs ?b ?k) (holding ?k))
            :effect (unlocked ?b))
          (:action op-finish
            :parameters (?l - loc)
            :precondition (and (at ?l))
            :effect (when (unlocked ?l) (done))))
    )";

    auto make_prob = [](bool solvable) {
        std::ostringstream os;
        os << "(define (problem pm) (:domain synth-modes)\n"
           << "  (:objects l0 l1 l2 l3 l4 - loc k0 k1 - key)\n"
           << "  (:init (at l0) (unlocked l0) (unlocked l1)\n"
           << "         (adj l0 l1) (adj l1 l0) (adj l1 l2) (adj l2 l1)\n"
           << "         (adj l2 l3) (adj l3 l2)\n"
           << "         (key-at k0 l1) (needs l2 k0)\n"
           << "         (key-at k1 l2) (needs l3 k1)\n";
        if (solvable) {
            os << "         (adj l3 l4) (unlocked l4)\n";
        }
        os << "  )\n"
           << "  (:goal (and (at l4) (done))))\n";
        return os.str();
    };

    const auto dom = parse_domain_str(dom_str);
    const auto prob_sol = parse_problem_str(make_prob(true));
    const auto prob_uns = parse_problem_str(make_prob(false));
    validate_semantics(dom, prob_sol);
    validate_semantics(dom, prob_uns);

    const char* expected_phases[3] = {"lifted_gbfs", "lifted_wastar", "lifted_type"};
    for (int mode = 0; mode <= 2; ++mode) {
        for (std::uint64_t seed : {0ULL, 1ULL, 0x27c0ffeeULL}) {
            LiftedOptions opts;
            opts.run_agenda = false;
            opts.run_gbfs = true;
            opts.v27_lifted = true;
            ResourceGuard g(10.0, fixture_memory_mb(2048));
            bool hit_mem = false;
            SearchResult r = detail::v27_test_gbfs_mode(
                dom, prob_sol, g, opts, -1.0, 0ULL, 0.0, seed, mode, &hit_mem);
            REQ(r.status == SearchStatus::Solved,
                "All v27 gbfs_mode variants and seeds must solve solvable task");
            REQ(!r.plan.empty(), "Solved plan must be non-empty");
            REQ(r.phase != nullptr && std::string_view(r.phase) == expected_phases[mode],
                "Mode phase label must match gbfs_mode");
        }

        // Exact completeness on finite unsolvable task without cap
        {
            LiftedOptions opts;
            opts.run_agenda = false;
            opts.run_gbfs = true;
            opts.v27_lifted = true;
            ResourceGuard g(10.0, fixture_memory_mb(2048));
            SearchResult r = detail::v27_test_gbfs_mode(
                dom, prob_uns, g, opts, -1.0, 0ULL, 0.0, 12345ULL + static_cast<std::uint64_t>(mode),
                mode, nullptr);
            REQ(r.status == SearchStatus::Unsolvable,
                "Uncapped v27 gbfs_mode must prove finite unsolvable task Unsolvable");
        }

        // Soundness under expansion cap on unsolvable task: MUST return ResourceLimit!
        {
            LiftedOptions opts;
            opts.run_agenda = false;
            opts.run_gbfs = true;
            opts.v27_lifted = true;
            ResourceGuard g(10.0, fixture_memory_mb(2048));
            SearchResult r = detail::v27_test_gbfs_mode(
                dom, prob_uns, g, opts, -1.0, /*max_expansions=*/2ULL, 0.0, 777ULL, mode, nullptr);
            REQ(r.status == SearchStatus::ResourceLimit,
                "Expansion-capped search on unsolvable task must NEVER return Unsolvable");
        }
    }

    std::cout << "[PASS] test_gbfs_modes_seeds_and_truncation_soundness\n";
}

void test_agenda_watermark_warmstart_and_deadend_soundness() {
    // Domain with:
    //  - Easy independent goals (g-easy ?i) achievable by op-mark
    //  - A seductive dead-end shortcut op-trap that achieves (g-trap-a) and (g-trap-b)
    //    immediately while permanently deleting (vital), making (g-final) unreachable!
    //  - A safe multi-step path op-prep -> op-safe-a -> op-safe-b -> op-final that achieves
    //    all goals without deleting (vital).
    const std::string dom_str = R"(
        (define (domain synth-deadend-seed)
          (:requirements :strips :typing)
          (:types item - object)
          (:predicates
            (g-easy ?x - item)
            (vital)
            (prepared)
            (step1)
            (g-trap-a)
            (g-trap-b)
            (g-final))
          (:action op-mark
            :parameters (?x - item)
            :precondition (and)
            :effect (g-easy ?x))
          (:action op-trap
            :parameters ()
            :precondition (and (vital))
            :effect (and (g-trap-a) (g-trap-b) (not (vital))))
          (:action op-prep
            :parameters ()
            :precondition (and (vital))
            :effect (prepared))
          (:action op-safe-step1
            :parameters ()
            :precondition (and (prepared) (vital))
            :effect (step1))
          (:action op-safe-ab
            :parameters ()
            :precondition (and (step1) (vital))
            :effect (and (g-trap-a) (g-trap-b)))
          (:action op-final
            :parameters ()
            :precondition (and (vital) (g-trap-a) (g-trap-b))
            :effect (g-final)))
    )";

    auto make_prob = [](bool solvable) {
        std::ostringstream os;
        os << "(define (problem p-de) (:domain synth-deadend-seed)\n"
           << "  (:objects i0 i1 i2 i3 i4 i5 - item)\n"
           << "  (:init ";
        if (solvable) os << "(vital)";
        os << ")\n"
           << "  (:goal (and (g-easy i0) (g-easy i1) (g-easy i2) (g-easy i3)"
           << " (g-easy i4) (g-easy i5) (g-trap-a) (g-trap-b) (g-final))))\n";
        return os.str();
    };

    const auto dom = parse_domain_str(dom_str);
    const auto prob_sol = parse_problem_str(make_prob(true));
    const auto prob_uns = parse_problem_str(make_prob(false));
    validate_semantics(dom, prob_sol);
    validate_semantics(dom, prob_uns);

    // 1. Solvable task: even if agenda explores op-trap or exports a dead-end partial seed,
    //    run_lifted with v27_lifted=true MUST NEVER falsely declare Unsolvable; it must Solve!
    {
        LiftedOptions opts;
        opts.run_agenda = true;
        opts.run_gbfs = true;
        opts.v27_lifted = true;
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob_sol, guard, opts);
        REQ(res.status == SearchStatus::Solved,
            "v27 run_lifted must solve task even when greedy prefix can hit a dead end");
        REQ(!res.plan.empty(), "Solved plan must be non-empty");
    }

    // 2. Truly unsolvable variant (no (vital) in init): must prove Unsolvable cleanly.
    {
        LiftedOptions opts;
        opts.run_agenda = true;
        opts.run_gbfs = true;
        opts.v27_lifted = true;
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob_uns, guard, opts);
        REQ(res.status == SearchStatus::Unsolvable,
            "Truly unsolvable task must return Unsolvable under v27_lifted");
    }

    // 3. Explicit watermark seed export test on a task where agenda achieves 6/7 goals
    //    and cannot achieve the 7th (because the 7th is unreachable from init).
    {
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        SearchResult ag_res;
        int seed_unsat = -1;
        std::size_t seed_len = 0;
        bool seed_valid = false;
        bool solved = detail::v27_test_agenda_watermark(
            dom, prob_uns, guard, 2.0, /*v27_lifted=*/true, /*goal_order_mode=*/0, 0ULL,
            ag_res, seed_unsat, seed_len, seed_valid);
        REQ(!solved, "Agenda cannot solve unsolvable task");
        REQ(seed_len >= 6, "Watermark seed must capture achieved prefix steps");
        REQ(seed_unsat == 3, "Watermark seed must report exact remaining unsat count (3)");
        REQ(seed_valid, "Materialized state from exported watermark prefix must match seed_unsat");
    }

    // 4. Watermark warm-start end-to-end rescue on a task with a negative-precondition tail
    //    (agenda handles positive goals up to a non-monotonic puzzle where warm-start finishes fast).
    {
        const std::string tail_dom_str = R"(
            (define (domain synth-warmstart)
              (:requirements :strips :typing :negative-preconditions)
              (:types slot - object)
              (:predicates
                (done ?s - slot)
                (gate-a)
                (gate-b)
                (clean)
                (tail-goal))
              (:action op-fill
                :parameters (?s - slot)
                :precondition (and)
                :effect (done ?s))
              (:action op-drop-a
                :parameters ()
                :precondition (and (gate-a))
                :effect (and (not (gate-a)) (clean)))
              (:action op-make-b
                :parameters ()
                :precondition (and (not (gate-a)) (clean))
                :effect (gate-b))
              (:action op-restore-a
                :parameters ()
                :precondition (and (gate-b))
                :effect (gate-a))
              (:action op-finish-tail
                :parameters ()
                :precondition (and (gate-a) (gate-b))
                :effect (tail-goal)))
        )";
        std::ostringstream ps;
        ps << "(define (problem p-ws) (:domain synth-warmstart)\n"
           << "  (:objects s0 s1 s2 s3 s4 s5 s6 s7 - slot)\n"
           << "  (:init (gate-a))\n"
           << "  (:goal (and ";
        for (int i = 0; i < 8; ++i) ps << "(done s" << i << ") ";
        ps << "(tail-goal))))\n";

        const auto tdom = parse_domain_str(tail_dom_str);
        const auto tprob = parse_problem_str(ps.str());
        validate_semantics(tdom, tprob);

        LiftedOptions opts;
        opts.run_agenda = true;
        opts.run_gbfs = true;
        opts.v27_lifted = true;
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        SearchResult r = run_lifted(tdom, tprob, g, opts);
        REQ(r.status == SearchStatus::Solved,
            "v27 run_lifted must solve positive-prefix + negative-precondition tail task");
        REQ(!r.plan.empty(), "Warm-start rescued plan must be non-empty");
    }

    std::cout << "[PASS] test_agenda_watermark_warmstart_and_deadend_soundness\n";
}

void test_diversified_goal_order_and_try_lifted_agenda() {
    // Chain of 10 ordered milestones where achieving goals in reverse order requires zero rework.
    const std::string dom_str = R"(
        (define (domain synth-chain-order)
          (:requirements :strips :typing)
          (:types node - object)
          (:predicates
            (at ?n - node)
            (next ?a ?b - node)
            (visited ?n - node))
          (:action op-advance
            :parameters (?a ?b - node)
            :precondition (and (at ?a) (next ?a ?b))
            :effect (and (not (at ?a)) (at ?b) (visited ?b))))
    )";

    std::ostringstream ps;
    ps << "(define (problem p-chain) (:domain synth-chain-order)\n"
       << "  (:objects ";
    for (int i = 0; i <= 10; ++i) ps << "n" << i << " ";
    ps << "- node)\n  (:init (at n0) (visited n0)\n";
    for (int i = 0; i < 10; ++i) ps << "    (next n" << i << " n" << (i + 1) << ")\n";
    ps << "  )\n  (:goal (and ";
    for (int i = 1; i <= 10; ++i) ps << "(visited n" << i << ") ";
    ps << "(at n10))))\n";

    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(ps.str());
    validate_semantics(dom, prob);

    // Test try_lifted_agenda with both v27_lifted=true and v27_lifted=false
    for (bool v27_flag : {true, false}) {
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        SearchResult res;
        bool ok = try_lifted_agenda(dom, prob, guard, 3.0, res, false,
                                    true, true, 1.5, true, true, true, true, true, v27_flag);
        REQ(ok && res.status == SearchStatus::Solved,
            "try_lifted_agenda must solve chain task for both v27_lifted=true and false");
        REQ(res.plan.size() == 10, "Chain plan must have exact length 10");
    }

    // Test all four goal_order_mode variants (0, 1, 2, 3)
    for (int mode = 0; mode <= 3; ++mode) {
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        SearchResult ag_res;
        int seed_unsat = -1;
        std::size_t seed_len = 0;
        bool seed_valid = false;
        bool ok = detail::v27_test_agenda_watermark(
            dom, prob, guard, 3.0, /*v27_lifted=*/true, mode,
            0x998877ULL + static_cast<std::uint64_t>(mode),
            ag_res, seed_unsat, seed_len, seed_valid);
        REQ(ok && ag_res.status == SearchStatus::Solved,
            "All diversified agenda goal_order_mode values (0..3) must solve chain task");
        REQ(ag_res.plan.size() == 10, "Diversified agenda plan must stay exact length 10");
    }

    std::cout << "[PASS] test_diversified_goal_order_and_try_lifted_agenda\n";
}

void test_dense_delta_toggle_parity_and_grounding_retry_flag() {
    // Dense-init (> 520 fluents) task exercising delta_mode, node_h_est, novelty bit tracking,
    // shrink_after_restore, compaction, and exact v27_lifted=false parity.
    const std::string dom_str = R"(
        (define (domain synth-dense-v27)
          (:requirements :strips :typing :negative-preconditions :conditional-effects)
          (:types cell token - object)
          (:predicates
            (at ?c - cell)
            (link ?a ?b - cell)
            (bg ?c - cell)
            (have ?t - token)
            (spent ?t - token)
            (ready)
            (done))
          (:action op-step
            :parameters (?a ?b - cell)
            :precondition (and (at ?a) (link ?a ?b))
            :effect (and (not (at ?a)) (at ?b)
                         (not (bg ?b)) (bg ?b)))
          (:action op-grab
            :parameters (?t - token ?c - cell)
            :precondition (and (at ?c) (not (have ?t)) (not (spent ?t)))
            :effect (and (have ?t) (not (bg ?c))))
          (:action op-restore
            :parameters (?c - cell)
            :precondition (and (at ?c) (not (bg ?c)))
            :effect (and (bg ?c) (ready)))
          (:action op-complete
            :parameters (?t - token ?c - cell)
            :precondition (and (at ?c) (have ?t) (ready))
            :effect (and (not (have ?t)) (spent ?t)
                         (when (bg ?c) (done)))))
    )";

    auto build_prob = [](bool solvable) {
        std::ostringstream os;
        os << "(define (problem pd27) (:domain synth-dense-v27)\n  (:objects ";
        constexpr int kCells = 540;
        for (int i = 0; i < kCells; ++i) os << "c" << i << " ";
        os << "- cell tok0 - token)\n  (:init (at c0)\n";
        for (int i = 0; i < kCells; ++i) os << "    (bg c" << i << ")\n";
        os << "    (link c0 c1) (link c1 c2) (link c2 c3)\n"
           << "    (link c1 c0) (link c2 c1)\n"
           << "  )\n";
        if (solvable) {
            os << "  (:goal (and (done) (at c3) (bg c1) (not (have tok0)))))\n";
        } else {
            os << "  (:goal (and (at c9) (done))))\n";
        }
        return os.str();
    };

    const auto dom = parse_domain_str(dom_str);
    const auto prob_sol = parse_problem_str(build_prob(true));
    const auto prob_uns = parse_problem_str(build_prob(false));
    validate_semantics(dom, prob_sol);
    validate_semantics(dom, prob_uns);

    for (bool use_bfws : {true, false}) {
        // v27_lifted = true + allow_grounding_retry flag initialized to true (must be reset to false!)
        bool retry_flag = true;
        LiftedOptions opt27;
        opt27.run_agenda = false;
        opt27.run_gbfs = true;
        opt27.lifted_bfws = use_bfws;
        opt27.v27_lifted = true;
        opt27.allow_grounding_retry = true;
        opt27.out_retry_grounding = &retry_flag;
        ResourceGuard g27(10.0, fixture_memory_mb(2048));
        SearchResult r27 = run_lifted(dom, prob_sol, g27, opt27);
        REQ(r27.status == SearchStatus::Solved, "v27 dense-init task must solve");
        REQ(!r27.plan.empty(), "v27 dense-init plan must be non-empty");
        REQ(!retry_flag, "Solved run_lifted must keep out_retry_grounding == false");

        // v27_lifted = false (v0.26 toggle-off parity)
        LiftedOptions opt26 = opt27;
        opt26.v27_lifted = false;
        opt26.allow_grounding_retry = false;
        opt26.out_retry_grounding = nullptr;
        ResourceGuard g26(10.0, fixture_memory_mb(2048));
        SearchResult r26 = run_lifted(dom, prob_sol, g26, opt26);
        REQ(r26.status == SearchStatus::Solved, "v26 fallback dense-init task must solve");
        REQ(!r26.plan.empty(), "v26 fallback plan must be non-empty");

        // Unsolvable parity
        bool retry_uns = true;
        opt27.out_retry_grounding = &retry_uns;
        ResourceGuard gu27(10.0, fixture_memory_mb(2048));
        SearchResult ru27 = run_lifted(dom, prob_uns, gu27, opt27);
        REQ(ru27.status == SearchStatus::Unsolvable, "v27 dense-init unsolvable must return Unsolvable");
        REQ(!retry_uns, "Unsolvable run_lifted must keep out_retry_grounding == false");

        ResourceGuard gu26(10.0, fixture_memory_mb(2048));
        SearchResult ru26 = run_lifted(dom, prob_uns, gu26, opt26);
        REQ(ru26.status == SearchStatus::Unsolvable, "v26 fallback dense-init unsolvable must return Unsolvable");
    }

    std::cout << "[PASS] test_dense_delta_toggle_parity_and_grounding_retry_flag\n";
}

void test_high_branching_truncation_and_memory_soundness() {
    // High-branching unsolvable domain: 65 objects with binary pair-mark action ->
    // 65 * 65 = 4,225 applicable groundings at root (> max_succ_per_schema = 2048),
    // so successor generation truncates cleanly. Include an unachievable-by-neg-pre
    // producer for (impossible) so static analysis does NOT mark trivially_unsolvable!
    const std::string dom_str = R"(
        (define (domain synth-branch-trunc)
          (:requirements :strips :typing :negative-preconditions)
          (:types elem - object)
          (:predicates
            (avail ?x - elem)
            (pair ?x ?y - elem)
            (impossible))
          (:action op-link
            :parameters (?x ?y - elem)
            :precondition (and (avail ?x) (avail ?y))
            :effect (pair ?x ?y))
          (:action op-unreachable-goal
            :parameters (?x - elem)
            :precondition (and (pair ?x ?x) (not (avail ?x)))
            :effect (impossible)))
    )";

    std::ostringstream ps;
    ps << "(define (problem p-trunc) (:domain synth-branch-trunc)\n  (:objects ";
    constexpr int kN = 65;
    for (int i = 0; i < kN; ++i) ps << "e" << i << " ";
    ps << "- elem)\n  (:init ";
    for (int i = 0; i < kN; ++i) ps << "(avail e" << i << ") ";
    ps << ")\n  (:goal (impossible)))\n";

    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(ps.str());
    validate_semantics(dom, prob);

    // 1. Direct GBFS mode with tight deadline on high-branching truncated task:
    //    must expand states, truncate successors, and return ResourceLimit (NEVER Unsolvable!).
    {
        LiftedOptions opts;
        opts.run_agenda = false;
        opts.run_gbfs = true;
        opts.v27_lifted = true;
        ResourceGuard guard(1.0, fixture_memory_mb(2048));
        bool hit_mem_or_drain = false;
        SearchResult r = detail::v27_test_gbfs_mode(
            dom, prob, guard, opts, guard.elapsed_sec() + 0.35, 16ULL, 0.0, 0ULL, 0,
            &hit_mem_or_drain);
        REQ(r.expanded >= 1ULL, "Truncated test must actually execute search expansions");
        REQ(r.status == SearchStatus::ResourceLimit,
            "Truncated high-branching unsolvable task must return ResourceLimit, NEVER Unsolvable");
    }

    // 2. Full run_lifted multi-round restart loop under short time limit:
    //    must cleanly run rounds, reclaim facts, and return ResourceLimit (NEVER Unsolvable!).
    {
        LiftedOptions opts;
        opts.run_agenda = false;
        opts.run_gbfs = true;
        opts.lifted_bfws = true;
        opts.v27_lifted = true;
        ResourceGuard guard(0.6, fixture_memory_mb(2048));
        SearchResult r = run_lifted(dom, prob, guard, opts);
        REQ(r.status == SearchStatus::ResourceLimit,
            "Multi-round v27 run_lifted on truncated unsolvable task must return ResourceLimit");
    }

    // 3. Non-ASan tight-memory pressure & shedding soundness check:
    //    when RSS/pool triggers high_mem/shed_heap_half/hard_mem_reached, must NEVER return Unsolvable.
    if (fixture_memory_mb(128) > 0) {
        LiftedOptions opts;
        opts.run_agenda = false;
        opts.run_gbfs = true;
        opts.lifted_bfws = false;
        opts.v27_lifted = true;
        ResourceGuard guard(1.5, 96ULL);
        bool hit_mem = false;
        SearchResult r = detail::v27_test_gbfs_mode(
            dom, prob, guard, opts, guard.elapsed_sec() + 0.8, 0ULL, 0.0, 0ULL, 0, &hit_mem);
        REQ(r.status == SearchStatus::ResourceLimit,
            "Tight-memory lifted search on unsolvable task must return ResourceLimit, NEVER Unsolvable");
    }

    std::cout << "[PASS] test_high_branching_truncation_and_memory_soundness\n";
}

void test_agent_reach_sig_and_demand_stamp_parity() {
    // High-object synthetic multi-class reachability & multi-variable transfer domain:
    // - Multiple entities have distinct allowed site subsets (creating multiple reach_sig classes)
    //   and duplicate entities share identical subsets (exercising same-class and multi-class paths).
    // - Overlapping hub sites appear in >= 2 distinct reachable sets (exercising is_hub_obj & Tier-1).
    // - > 60 sites and > 16 entities ensure dom.size() > max_sols so solve_component_general enters
    //   the stamp-backed smart-domain-prioritization path and recurses across free variables.
    const std::string dom_str = R"(
        (define (domain synth-art-stamp)
          (:requirements :strips :typing)
          (:types ent site item - object)
          (:predicates
            (at-ent ?e - ent ?s - site)
            (at-item ?i - item ?s - site)
            (held ?i - item ?e - ent)
            (free-ent ?e - ent)
            (allowed ?e - ent ?s - site)
            (linked ?a ?b - site))
          (:action op-shift
            :parameters (?e - ent ?a ?b - site)
            :precondition (and (at-ent ?e ?a) (linked ?a ?b) (allowed ?e ?b))
            :effect (and (not (at-ent ?e ?a)) (at-ent ?e ?b)))
          (:action op-grab
            :parameters (?i - item ?e - ent ?s - site)
            :precondition (and (at-item ?i ?s) (at-ent ?e ?s) (free-ent ?e))
            :effect (and (not (at-item ?i ?s)) (not (free-ent ?e)) (held ?i ?e)))
          (:action op-drop
            :parameters (?i - item ?e - ent ?s - site)
            :precondition (and (held ?i ?e) (at-ent ?e ?s))
            :effect (and (not (held ?i ?e)) (free-ent ?e) (at-item ?i ?s))))
    )";

    std::ostringstream ps;
    ps << "(define (problem p-art-stamp) (:domain synth-art-stamp)\n  (:objects ";
    constexpr int kSites = 64;
    constexpr int kEnts = 18;
    constexpr int kItems = 6;
    for (int s = 0; s < kSites; ++s) ps << "s" << s << " ";
    ps << "- site ";
    for (int e = 0; e < kEnts; ++e) ps << "e" << e << " ";
    ps << "- ent ";
    for (int i = 0; i < kItems; ++i) ps << "it" << i << " ";
    ps << "- item)\n  (:init\n";

    // Chain edges along sites 0..63 (bidirectional)
    for (int s = 0; s + 1 < kSites; ++s) {
        ps << "    (linked s" << s << " s" << (s + 1) << ") "
           << "(linked s" << (s + 1) << " s" << s << ")\n";
    }
    // Three overlapping reachability zones (with hubs s15 and s31):
    //  - e0..e5  allowed on s0..s15  (identical class A)
    //  - e6..e11 allowed on s15..s31 (identical class B, shares hub s15 with A)
    //  - e12..e17 allowed on s31..s63 (identical class C, shares hub s31 with B)
    for (int e = 0; e < 6; ++e) {
        ps << "    (at-ent e" << e << " s0) (free-ent e" << e << ")\n";
        for (int s = 0; s <= 15; ++s) ps << "    (allowed e" << e << " s" << s << ")\n";
    }
    for (int e = 6; e < 12; ++e) {
        ps << "    (at-ent e" << e << " s15) (free-ent e" << e << ")\n";
        for (int s = 15; s <= 31; ++s) ps << "    (allowed e" << e << " s" << s << ")\n";
    }
    for (int e = 12; e < 18; ++e) {
        ps << "    (at-ent e" << e << " s31) (free-ent e" << e << ")\n";
        for (int s = 31; s < kSites; ++s) ps << "    (allowed e" << e << " s" << s << ")\n";
    }
    for (int i = 0; i < kItems; ++i) {
        ps << "    (at-item it" << i << " s" << (i % 3) << ")\n";
    }
    ps << "  )\n  (:goal (and (at-item it0 s20) (at-item it1 s35) (at-ent e0 s5))))\n";

    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(ps.str());
    validate_semantics(dom, prob);

    // 1. Direct verification of AgentReachTable::reach_sig against hash64_2 + bit-for-bit
    //    DemandRelaxation parity between v27_lifted=true (stamp arrays) and v27_lifted=false.
    {
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        int num_art = 0;
        int checked_entries = 0;
        bool demand_parity = false;
        REQ(detail::v27_test_agent_reach_sig_and_demand(
                dom, prob, guard, num_art, checked_entries, demand_parity),
            "reach_sig must match direct hash64_2 and DemandRelaxation must match bit-for-bit");
        REQ(num_art >= 1, "Synthetic multi-zone domain must construct >= 1 AgentReachTable");
        REQ(checked_entries >= (kSites + kEnts + kItems),
            "Every object entry in AgentReachTable::reach_sig must be verified");
        REQ(demand_parity, "Stamp-backed DemandRelaxation must match legacy hash-set implementation");
    }

    // 2. End-to-end solve parity on the high-object multi-zone task (both v27_lifted=true and false)
    for (bool v27_flag : {true, false}) {
        LiftedOptions opts;
        opts.run_agenda = true;
        opts.run_gbfs = true;
        opts.v27_lifted = v27_flag;
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob, guard, opts);
        REQ(res.status == SearchStatus::Solved,
            "High-object multi-zone task must solve with verified plan under v27_lifted=true/false");
        REQ(!res.plan.empty(), "Multi-zone plan must be non-empty");
    }

    std::cout << "[PASS] test_agent_reach_sig_and_demand_stamp_parity\n";
}

void test_try_lifted_agenda_hard_budget_and_skip_initial_phases() {
    const std::string dom_str = R"(
        (define (domain synth-phase3-skip)
          (:requirements :strips :typing)
          (:types pos - object)
          (:predicates
            (at ?p - pos)
            (step ?a ?b - pos)
            (done ?p - pos))
          (:action op-go
            :parameters (?a ?b - pos)
            :precondition (and (at ?a) (step ?a ?b))
            :effect (and (not (at ?a)) (at ?b) (done ?b))))
    )";

    auto make_prob = [](bool solvable) {
        std::ostringstream ps;
        ps << "(define (problem p-skip) (:domain synth-phase3-skip)\n"
           << "  (:objects p0 p1 p2 p3 p4 p5 p6 - pos)\n"
           << "  (:init (at p0) (done p0)\n"
           << "    (step p0 p1) (step p1 p2) (step p2 p3) (step p3 p4) (step p4 p5)\n";
        if (solvable) ps << "    (step p5 p6)\n";
        ps << "  )\n  (:goal (and (done p3) (done p5) (at p6))))\n";
        return ps.str();
    };

    const auto dom = parse_domain_str(dom_str);
    const auto prob_sol = parse_problem_str(make_prob(true));
    const auto prob_uns = parse_problem_str(make_prob(false));
    validate_semantics(dom, prob_sol);
    validate_semantics(dom, prob_uns);

    // 1. try_lifted_agenda accepts hard_budget_sec > time_budget_sec cleanly (both v27=true & false)
    for (bool v27_flag : {true, false}) {
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        SearchResult res;
        const bool ok = try_lifted_agenda(
            dom, prob_sol, guard, /*time_budget_sec=*/0.5, res, false,
            true, true, /*stall_sec=*/1.0, true, true, true, true, true,
            v27_flag, /*hard_budget_sec=*/3.0);
        REQ(ok && res.status == SearchStatus::Solved,
            "try_lifted_agenda with hard_budget_sec > time_budget_sec must solve cleanly");
        REQ(res.plan.size() == 6ULL, "Plan length must be exact (6)");
    }

    // 2. Default run_lifted (skip_initial_phases=false) solves via Phase 1 ("lifted_agenda")
    {
        LiftedOptions opts;
        opts.run_agenda = true;
        opts.run_gbfs = true;
        opts.lifted_bfws = true;
        opts.v27_lifted = true;
        opts.skip_initial_phases = false;
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        SearchResult r = run_lifted(dom, prob_sol, guard, opts);
        REQ(r.status == SearchStatus::Solved, "Standard v27 run_lifted must solve");
        REQ(r.phase != nullptr && std::string_view(r.phase) == "lifted_agenda",
            "Without skip_initial_phases, chain task must solve in Phase 1 (lifted_agenda)");
    }

    // 3. skip_initial_phases=true with v27_lifted=true MUST skip Phase 1/1B/1C/2 and start
    //    Phase 3 at round_idx=2 (slot 2 -> gbfs_mode=2 -> "lifted_type")!
    {
        LiftedOptions opts;
        opts.run_agenda = true;
        opts.run_gbfs = true;
        opts.lifted_bfws = true;
        opts.v27_lifted = true;
        opts.skip_initial_phases = true;
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        SearchResult r = run_lifted(dom, prob_sol, guard, opts);
        REQ(r.status == SearchStatus::Solved,
            "skip_initial_phases=true must jump to Phase 3 and solve with verified plan");
        REQ(r.plan.size() == 6ULL, "Phase 3 verified plan must have exact length 6");
        REQ(r.phase != nullptr && std::string_view(r.phase) == "lifted_type",
            "skip_initial_phases=true must enter Phase 3 at round_idx=2 (lifted_type)");
    }

    // 4. Toggle-off parity: v27_lifted=false ignores v27 skip_initial_phases (exact v0.26 pipeline)
    {
        LiftedOptions opts;
        opts.run_agenda = true;
        opts.run_gbfs = true;
        opts.lifted_bfws = true;
        opts.v27_lifted = false;
        opts.skip_initial_phases = true;
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        SearchResult r = run_lifted(dom, prob_sol, guard, opts);
        REQ(r.status == SearchStatus::Solved, "v26 fallback must still solve");
        REQ(r.phase != nullptr && std::string_view(r.phase) == "lifted_agenda",
            "v27_lifted=false must preserve exact v0.26 Phase 1 behavior");
    }

    // 5. Soundness: skip_initial_phases=true on truly unsolvable finite task proves Unsolvable
    {
        LiftedOptions opts;
        opts.run_agenda = true;
        opts.run_gbfs = true;
        opts.lifted_bfws = true;
        opts.v27_lifted = true;
        opts.skip_initial_phases = true;
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        SearchResult r = run_lifted(dom, prob_uns, guard, opts);
        REQ(r.status == SearchStatus::Unsolvable,
            "skip_initial_phases=true on finite unsolvable task must return Unsolvable");
    }

    std::cout << "[PASS] test_try_lifted_agenda_hard_budget_and_skip_initial_phases\n";
}

void test_large_fluent_state_fwd_cap_and_supply_ordering() {
    // > 4,100 fluent facts in init state (exercising cur_facts.size() > 4096 ForwardRelaxation
    // 0.15s cap and supply_cap=0.40 path cleanly without memory/ASan issues).
    const std::string dom_str = R"(
        (define (domain synth-large-flu)
          (:requirements :strips :typing)
          (:types tok node - object)
          (:predicates
            (mark ?t - tok)
            (at ?n - node)
            (link ?a ?b - node)
            (reached ?n - node))
          (:action op-toggle
            :parameters (?t - tok)
            :precondition (and (mark ?t))
            :effect (not (mark ?t)))
          (:action op-move
            :parameters (?a ?b - node)
            :precondition (and (at ?a) (link ?a ?b))
            :effect (and (not (at ?a)) (at ?b) (reached ?b))))
    )";

    std::ostringstream ps;
    ps << "(define (problem p-large-flu) (:domain synth-large-flu)\n  (:objects ";
    constexpr int kToks = 4200;
    for (int i = 0; i < kToks; ++i) ps << "t" << i << " ";
    ps << "- tok n0 n1 n2 n3 n4 - node)\n  (:init (at n0) (reached n0)\n"
       << "    (link n0 n1) (link n1 n2) (link n2 n3) (link n3 n4)\n";
    for (int i = 0; i < kToks; ++i) ps << "    (mark t" << i << ")\n";
    ps << "  )\n  (:goal (and (reached n2) (reached n4) (at n4))))\n";

    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(ps.str());
    validate_semantics(dom, prob);

    for (bool v27_flag : {true, false}) {
        ResourceGuard guard(10.0, fixture_memory_mb(2048));
        SearchResult res;
        const bool ok = try_lifted_agenda(
            dom, prob, guard, 3.0, res, false,
            true, true, 1.5, true, true, true, true, true, v27_flag, 5.0);
        REQ(ok && res.status == SearchStatus::Solved,
            "Large-fluent-state (>4096 facts) agenda must solve cleanly under v27_lifted=true/false");
        REQ(res.plan.size() == 4ULL, "Large-fluent-state plan must have exact length 4");
    }

    std::cout << "[PASS] test_large_fluent_state_fwd_cap_and_supply_ordering\n";
}

} // namespace

int main() {
    test_fact_cap_scaling_and_fallback();
    test_plan_compaction_cycle_redundant_and_conditional();
    test_gbfs_modes_seeds_and_truncation_soundness();
    test_agenda_watermark_warmstart_and_deadend_soundness();
    test_diversified_goal_order_and_try_lifted_agenda();
    test_dense_delta_toggle_parity_and_grounding_retry_flag();
    test_high_branching_truncation_and_memory_soundness();
    test_agent_reach_sig_and_demand_stamp_parity();
    test_try_lifted_agenda_hard_budget_and_skip_initial_phases();
    test_large_fluent_state_fwd_cap_and_supply_ordering();
    std::cout << "ALL v0.27 LIFTED TESTS PASSED\n";
    return 0;
}
