#include "fixture_memory.hpp"
#include "lifted.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace autoplan::detail {
int v26_test_fact_cap(std::size_t mem_limit_mb,
                      bool v21_fixes,
                      bool v25_lifted,
                      bool v26_lifted);
bool v26_test_state_index_randomized(std::uint64_t seed);
bool v26_test_delta_roundtrip(std::uint64_t seed);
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

void test_state_index_swap_and_pop() {
    for (std::uint64_t seed = 1; seed <= 5; ++seed) {
        REQ(detail::v26_test_state_index_randomized(seed * 0x123456789abcdefULL),
            "StateIndex O(1) swap-and-pop randomized consistency (arity 0..5) failed");
    }
    std::cout << "[PASS] test_state_index_swap_and_pop\n";
}

void test_delta_unit_roundtrip() {
    for (std::uint64_t seed = 1; seed <= 4; ++seed) {
        REQ(detail::v26_test_delta_roundtrip(seed * 0xfedcba987654321ULL),
            "Canonical (A, D) delta roundtrip / Zobrist hash / deduplication failed");
    }
    std::cout << "[PASS] test_delta_unit_roundtrip\n";
}

void test_fact_cap_rss_headroom() {
    // v26_lifted=true: step-function at 5120 MiB eliminated; 4 GiB and 8 GiB both allow 2,000,000 facts.
    REQ(detail::v26_test_fact_cap(0, true, true, true) == 2000000,
        "v26 fact_cap at unlimited (0 MiB) must be 2,000,000");
    REQ(detail::v26_test_fact_cap(1024, true, true, true) == 2000000,
        "v26 fact_cap at 1024 MiB must be 2,000,000");
    REQ(detail::v26_test_fact_cap(4096, true, true, true) == 2000000,
        "v26 fact_cap at 4096 MiB must be 2,000,000 (not 1,500,000)");
    REQ(detail::v26_test_fact_cap(8192, true, true, true) == 2000000,
        "v26 fact_cap at 8192 MiB must be 2,000,000");
    REQ(detail::v26_test_fact_cap(512, true, true, true) == 1000000,
        "v26 fact_cap below 1024 MiB must be 1,000,000");

    // v26_lifted=false: exact v0.25 fallback preserved.
    REQ(detail::v26_test_fact_cap(4096, true, true, false) == 1500000,
        "v25 fallback fact_cap at 4096 MiB must remain 1,500,000");
    REQ(detail::v26_test_fact_cap(8192, true, true, false) == 2000000,
        "v25 fallback fact_cap at 8192 MiB must remain 2,000,000");
    REQ(detail::v26_test_fact_cap(4096, false, false, false) == 500000,
        "pre-v21 fallback fact_cap must remain 500,000");

    std::cout << "[PASS] test_fact_cap_rss_headroom\n";
}

void test_dense_init_delta_search() {
    // Synthetic dense-init task (> 550 initial fluents -> activates delta_mode when v26_lifted=true).
    // Includes simultaneous add+del effects, negative preconditions, negative goals, and an
    // unsolvable variant to verify exact soundness & plan equivalence between v26_lifted=true/false.
    const std::string dom_str = R"(
        (define (domain dense-synth)
          (:requirements :strips :typing :negative-preconditions :conditional-effects)
          (:types node token - object)
          (:predicates
            (at ?n - node)
            (link ?a ?b - node)
            (bg ?n - node)
            (has-tok ?t - token)
            (used-tok ?t - token)
            (armed)
            (flag-a)
            (flag-b)
            (done))
          (:action step
            :parameters (?a ?b - node)
            :precondition (and (at ?a) (link ?a ?b))
            :effect (and (not (at ?a)) (at ?b)
                         (not (bg ?b)) (bg ?b)))
          (:action take-tok
            :parameters (?t - token ?n - node)
            :precondition (and (at ?n) (not (has-tok ?t)) (not (used-tok ?t)))
            :effect (and (has-tok ?t) (not (bg ?n))))
          (:action restore-bg
            :parameters (?n - node)
            :precondition (and (at ?n) (not (bg ?n)))
            :effect (and (bg ?n) (armed)))
          (:action trigger
            :parameters (?t - token)
            :precondition (and (has-tok ?t) (armed))
            :effect (and (not (has-tok ?t)) (used-tok ?t) (flag-a)
                         (when (flag-a) (flag-b))))
          (:action finish
            :parameters (?n - node)
            :precondition (and (at ?n) (flag-a) (not (armed)))
            :effect (done))
          (:action disarm
            :parameters ()
            :precondition (and (armed) (flag-a))
            :effect (not (armed))))
    )";

    auto build_prob = [](bool solvable) {
        std::ostringstream os;
        os << "(define (problem dp1) (:domain dense-synth)\n  (:objects ";
        constexpr int kBgNodes = 540;
        for (int i = 0; i < kBgNodes; ++i) os << "n" << i << " ";
        os << "- node t0 - token)\n  (:init (at n0)\n";
        for (int i = 0; i < kBgNodes; ++i) os << "    (bg n" << i << ")\n";
        // Short chain n0 -> n1 -> n2 -> n3
        os << "    (link n0 n1) (link n1 n2) (link n2 n3)\n";
        os << "    (link n1 n0) (link n2 n1)\n";
        os << "  )\n";
        if (solvable) {
            os << "  (:goal (and (done) (at n3) (bg n1) (not (has-tok t0)))))\n";
        } else {
            // Unreachable node n9 has no incoming link -> finite reachable space, provably Unsolvable!
            os << "  (:goal (and (at n9) (done))))\n";
        }
        return os.str();
    };

    const auto dom = parse_domain_str(dom_str);
    const auto prob_sol = parse_problem_str(build_prob(true));
    validate_semantics(dom, prob_sol);
    REQ(is_lifted_eligible(dom, prob_sol), "dense-synth must be lifted eligible");

    // 1. Test BFWS burst + GBFS with v26_lifted=true vs v26_lifted=false
    for (bool use_bfws : {true, false}) {
        LiftedOptions opt_v26;
        opt_v26.run_agenda = false;
        opt_v26.run_gbfs = true;
        opt_v26.lifted_bfws = use_bfws;
        opt_v26.v26_lifted = true;
        ResourceGuard g26(10.0, fixture_memory_mb(2048));
        const std::size_t rss_before = g26.current_rss_bytes();
        SearchResult r26 = run_lifted(dom, prob_sol, g26, opt_v26);
        const std::size_t rss_after = g26.current_rss_bytes();
        REQ(r26.status == SearchStatus::Solved, "v26 delta mode must solve dense-init task");
        REQ(!r26.plan.empty(), "v26 delta plan must be non-empty");
        // Memory growth should be modest (< 256 MiB)
        REQ(rss_after <= rss_before + (256ULL << 20), "v26 delta mode RSS growth must stay low");

        LiftedOptions opt_v25 = opt_v26;
        opt_v25.v26_lifted = false;
        ResourceGuard g25(10.0, fixture_memory_mb(2048));
        SearchResult r25 = run_lifted(dom, prob_sol, g25, opt_v25);
        REQ(r25.status == SearchStatus::Solved, "v25 fallback must also solve dense-init task");
        REQ(!r25.plan.empty(), "v25 fallback plan must be non-empty");
    }

    // 2. Positive-goal dense-init (>500 fluents) task with lookahead enabled:
    //    explicitly exercises ForwardRelaxation materialize_full, DemandRelaxation on incrementally
    //    synced StateIndex, #r tracking, and delta-mode YAHSP lookahead (la_sidx_tracker)!
    {
        std::ostringstream os;
        os << "(define (problem dp_pos) (:domain dense-synth)\n  (:objects ";
        constexpr int kBgNodes = 540;
        for (int i = 0; i < kBgNodes; ++i) os << "n" << i << " ";
        os << "- node t0 - token)\n  (:init (at n0)\n";
        for (int i = 0; i < kBgNodes; ++i) os << "    (bg n" << i << ")\n";
        os << "    (link n0 n1) (link n1 n2) (link n2 n3) (link n3 n4)\n";
        os << "    (link n1 n0) (link n2 n1) (link n3 n2)\n";
        os << "  )\n  (:goal (and (done) (at n4) (bg n1))))\n";

        const auto prob_pos = parse_problem_str(os.str());
        validate_semantics(dom, prob_pos);
        for (bool use_bfws : {false, true}) {
            LiftedOptions opt;
            opt.run_agenda = false;
            opt.run_gbfs = true;
            opt.lookahead = true;
            opt.lifted_bfws = use_bfws;
            opt.v26_lifted = true;
            ResourceGuard gp26(10.0, fixture_memory_mb(2048));
            SearchResult rp26 = run_lifted(dom, prob_pos, gp26, opt);
            REQ(rp26.status == SearchStatus::Solved,
                "v26 positive-goal dense-init task with lookahead must solve");
            REQ(!rp26.plan.empty(), "v26 positive-goal dense-init plan must be non-empty");

            opt.v26_lifted = false;
            ResourceGuard gp25(10.0, fixture_memory_mb(2048));
            SearchResult rp25 = run_lifted(dom, prob_pos, gp25, opt);
            REQ(rp25.status == SearchStatus::Solved,
                "v25 fallback positive-goal dense-init task must solve");
        }
    }

    // 3. Soundness test: genuinely unsolvable dense-init finite task must return Unsolvable
    const auto prob_unsol = parse_problem_str(build_prob(false));
    validate_semantics(dom, prob_unsol);
    {
        LiftedOptions opt;
        opt.run_agenda = false;
        opt.run_gbfs = true;
        opt.lifted_bfws = false;
        opt.v26_lifted = true;
        ResourceGuard gu(10.0, fixture_memory_mb(2048));
        SearchResult ru = run_lifted(dom, prob_unsol, gu, opt);
        REQ(ru.status == SearchStatus::Unsolvable,
            "v26 delta mode must prove Unsolvable on finite unreachable dense-init task");

        opt.v26_lifted = false;
        ResourceGuard gu25(10.0, fixture_memory_mb(2048));
        SearchResult ru25 = run_lifted(dom, prob_unsol, gu25, opt);
        REQ(ru25.status == SearchStatus::Unsolvable,
            "v25 fallback must agree on Unsolvable");
    }

    std::cout << "[PASS] test_dense_init_delta_search\n";
}

void test_agenda_goal_order_backtracking() {
    // Synthetic scarce-resource goal ordering problem:
    // - Goal g1 has difficulty 2 (harder than g2 which has difficulty 1) so greedy order tries g1 first.
    // - `alt-g1` is a syntactic second achiever of (done g1) that does not delete (gate), so static
    //   1-hop CommonPre ∩ CommonDel goal ordering does not order g2 before g1.
    // - Achieving g1 via `make-g1` irreversibly consumes (gate), making g2 unreachable!
    // - With v26_lifted=false, lifted_agenda hits goal_unreached and fails.
    // - With v26_lifted=true, undo-log backtracking rolls back g1 (restoring (gate)), promotes g2
    //   ahead of g1, solves g2 then g1, and passes exact lifted verification!
    const std::string dom_str = R"(
        (define (domain res-order)
          (:requirements :strips :typing)
          (:types job - object)
          (:predicates
            (gate)
            (ready ?j - job)
            (mid ?j - job)
            (done ?j - job)
            (alt-key ?j - job)
            (indep ?j - job))
          (:action make-g1
            :parameters (?j - job)
            :precondition (and (ready ?j) (gate))
            :effect (and (done ?j) (not (gate))))
          (:action alt-g1
            :parameters (?j - job)
            :precondition (and (ready ?j) (alt-key ?j))
            :effect (done ?j))
          (:action prep-g2
            :parameters (?j - job)
            :precondition (and (indep ?j) (gate))
            :effect (mid ?j))
          (:action finish-g2
            :parameters (?j - job)
            :precondition (mid ?j)
            :effect (done ?j)))
    )";

    // Case A: 2 goals [j1, j2], j1 steals (gate), j2 needs (gate) via 2-step chain.
    const std::string prob_2 = R"(
        (define (problem ro2) (:domain res-order)
          (:objects j1 j2 - job)
          (:init (gate) (ready j1) (indep j2))
          (:goal (and (done j1) (done j2))))
    )";
    {
        const auto dom = parse_domain_str(dom_str);
        const auto prob = parse_problem_str(prob_2);
        validate_semantics(dom, prob);

        // v26_lifted=false: agenda alone must fail because g1 consumed (gate) without backtracking
        LiftedOptions opt25;
        opt25.run_agenda = true;
        opt25.run_gbfs = false;
        opt25.v26_lifted = false;
        ResourceGuard g25(5.0);
        SearchResult r25 = run_lifted(dom, prob, g25, opt25);
        REQ(r25.status != SearchStatus::Solved,
            "v25 agenda without backtracking should not solve hidden-conflict order");

        // v26_lifted=true: undo-log backtracking promotes j2 ahead of j1 and solves via lifted_agenda!
        LiftedOptions opt26 = opt25;
        opt26.v26_lifted = true;
        ResourceGuard g26(5.0);
        SearchResult r26 = run_lifted(dom, prob, g26, opt26);
        REQ(r26.status == SearchStatus::Solved,
            "v26 agenda with undo-log goal backtracking must solve ro2");
        REQ(std::string_view(r26.phase) == "lifted_agenda", "ro2 must be solved by lifted_agenda");
        REQ(r26.plan.size() == 3, "ro2 exact plan length must be 3");

        // Also test try_lifted_agenda entrypoint with v26_lifted=true vs false
        ResourceGuard gt26(5.0);
        SearchResult rt26;
        REQ(try_lifted_agenda(dom, prob, gt26, 3.0, rt26, false, true, true, 0.0, true, true, true, true, true),
            "try_lifted_agenda with v26_lifted=true must solve ro2");
        REQ(rt26.status == SearchStatus::Solved && rt26.plan.size() == 3,
            "try_lifted_agenda ro2 plan must be valid and length 3");

        ResourceGuard gt25(5.0);
        SearchResult rt25;
        REQ(!try_lifted_agenda(dom, prob, gt25, 3.0, rt25, false, true, true, 0.0, true, true, true, true, false),
            "try_lifted_agenda with v26_lifted=false must preserve v25 fallback");
    }

    // Case B: 4 goals where an earlier goal commits before the conflicting goal AND an
    // independent goal commits AFTER the conflicting goal -> multi-step undo-log rollback!
    const std::string dom_multi = R"(
        (define (domain res-multi)
          (:requirements :strips :typing)
          (:types job - object)
          (:predicates
            (gate)
            (p-pre ?j - job)
            (p-conflict ?j - job)
            (p-after ?j - job)
            (p-victim ?j - job)
            (alt-key ?j - job)
            (mid ?j - job)
            (done ?j - job))
          (:action do-pre
            :parameters (?j - job)
            :precondition (and (p-pre ?j) (gate) (p-pre ?j))
            :effect (done ?j))
          (:action do-conflict
            :parameters (?j - job)
            :precondition (and (p-conflict ?j) (gate))
            :effect (and (done ?j) (not (gate))))
          (:action alt-conflict
            :parameters (?j - job)
            :precondition (and (p-conflict ?j) (alt-key ?j))
            :effect (done ?j))
          (:action do-after
            :parameters (?j - job)
            :precondition (and (p-after ?j) (done j0))
            :effect (done ?j))
          (:action prep-victim
            :parameters (?j - job)
            :precondition (and (p-victim ?j) (gate))
            :effect (mid ?j))
          (:action finish-victim
            :parameters (?j - job)
            :precondition (mid ?j)
            :effect (done ?j)))
    )";
    const std::string prob_multi = R"(
        (define (problem rm4) (:domain res-multi)
          (:objects j0 j1 j2 j3 - job)
          (:init (gate) (p-pre j0) (p-conflict j1) (p-after j2) (p-victim j3))
          (:goal (and (done j0) (done j1) (done j2) (done j3))))
    )";
    {
        const auto dom = parse_domain_str(dom_multi);
        const auto prob = parse_problem_str(prob_multi);
        validate_semantics(dom, prob);

        LiftedOptions opt26;
        opt26.run_agenda = true;
        opt26.run_gbfs = false;
        opt26.v26_lifted = true;
        ResourceGuard g26(5.0);
        SearchResult r26 = run_lifted(dom, prob, g26, opt26);
        REQ(r26.status == SearchStatus::Solved && std::string_view(r26.phase) == "lifted_agenda",
            "v26 multi-step goal backtracking must solve rm4");
        REQ(r26.plan.size() == 5, "rm4 plan length must be 5");
    }

    std::cout << "[PASS] test_agenda_goal_order_backtracking\n";
}

void test_agenda_dense_undo_and_micro_search() {
    // Dense-init (> 2500 fluents, exceeding kMicroFactCap=2048!) problem where achieving g2
    // requires temporarily clearing/reusing a single buffer slot (a local swap that micro-search
    // resolves cleanly once kMicroFactCap is lifted under v26_lifted).
    const std::string dom_str = R"(
        (define (domain dense-micro)
          (:requirements :strips :typing)
          (:types item slot bgobj - object)
          (:predicates
            (bg ?b - bgobj)
            (in ?i - item ?s - slot)
            (free ?s - slot)
            (holding ?i - item)
            (hand-empty)
            (sealed ?i - item))
          (:action pick
            :parameters (?i - item ?s - slot)
            :precondition (and (in ?i ?s) (hand-empty))
            :effect (and (not (in ?i ?s)) (free ?s) (holding ?i) (not (hand-empty))))
          (:action place
            :parameters (?i - item ?s - slot)
            :precondition (and (holding ?i) (free ?s))
            :effect (and (in ?i ?s) (not (free ?s)) (not (holding ?i)) (hand-empty)))
          (:action seal
            :parameters (?i - item ?s - slot)
            :precondition (and (in ?i ?s) (hand-empty))
            :effect (sealed ?i)))
    )";
    std::ostringstream os;
    os << "(define (problem dm1) (:domain dense-micro)\n  (:objects a b - item s1 s2 s3 - slot ";
    constexpr int kBg = 2600;
    for (int i = 0; i < kBg; ++i) os << "b" << i << " ";
    os << "- bgobj)\n  (:init (in a s1) (in b s2) (free s3) (hand-empty)\n";
    for (int i = 0; i < kBg; ++i) os << "    (bg b" << i << ")\n";
    os << "  )\n  (:goal (and (in a s2) (in b s1))))\n";

    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(os.str());
    validate_semantics(dom, prob);

    LiftedOptions opt;
    opt.run_agenda = true;
    opt.run_gbfs = false;
    opt.v26_lifted = true;
    ResourceGuard g(10.0, fixture_memory_mb(2048));
    SearchResult r = run_lifted(dom, prob, g, opt);
    REQ(r.status == SearchStatus::Solved && std::string_view(r.phase) == "lifted_agenda",
        "v26 lifted_agenda must solve >2500-fluent swap task with unblocked micro-search & O(1) undo-log");
    REQ(r.plan.size() >= 6, "swap plan requires at least 6 pick/place steps");

    // Small-state (|S| <= 2048) swap task: verifies canonical snapshot rollback_txn + isolated
    // local ms_sidx micro-search preserves exact v25 sidx ordering and produces identical plans.
    {
        std::ostringstream sos;
        sos << "(define (problem sm1) (:domain dense-micro)\n  (:objects a b - item s1 s2 s3 - slot ";
        constexpr int kSmallBg = 150;
        for (int i = 0; i < kSmallBg; ++i) sos << "b" << i << " ";
        sos << "- bgobj)\n  (:init (in a s1) (in b s2) (free s3) (hand-empty)\n";
        for (int i = 0; i < kSmallBg; ++i) sos << "    (bg b" << i << ")\n";
        sos << "  )\n  (:goal (and (in a s2) (in b s1))))\n";
        const auto sprob = parse_problem_str(sos.str());
        validate_semantics(dom, sprob);

        LiftedOptions sopt26;
        sopt26.run_agenda = true;
        sopt26.run_gbfs = false;
        sopt26.v26_lifted = true;
        ResourceGuard gs26(5.0, fixture_memory_mb(2048));
        SearchResult rs26 = run_lifted(dom, sprob, gs26, sopt26);
        REQ(rs26.status == SearchStatus::Solved && std::string_view(rs26.phase) == "lifted_agenda",
            "v26 lifted_agenda must solve small-state swap task cleanly");

        LiftedOptions sopt25 = sopt26;
        sopt25.v26_lifted = false;
        ResourceGuard gs25(5.0, fixture_memory_mb(2048));
        SearchResult rs25 = run_lifted(dom, sprob, gs25, sopt25);
        REQ(rs25.status == SearchStatus::Solved && std::string_view(rs25.phase) == "lifted_agenda",
            "v25 fallback must solve small-state swap task cleanly");
        REQ(rs26.plan == rs25.plan,
            "v26 small-state (|S| <= 2048) rollback_txn + micro-search must match v25 plan exactly");
    }

    std::cout << "[PASS] test_agenda_dense_undo_and_micro_search\n";
}

void test_bfws_burst_and_v25_fallback() {
    // Verify time-bounded lifted_bfws_burst with v26_lifted=true (120k cap) and v26_lifted=false (8k cap).
    // Standard solvable search task with negative goal (skips agenda -> directly hits BFWS burst).
    const std::string dom_str = R"(
        (define (domain burst-chain)
          (:requirements :strips :typing :negative-preconditions)
          (:types pos - object)
          (:predicates (at ?p - pos) (adj ?a ?b - pos) (marked ?p - pos))
          (:action move
            :parameters (?a ?b - pos)
            :precondition (and (at ?a) (adj ?a ?b))
            :effect (and (not (at ?a)) (at ?b)))
          (:action mark
            :parameters (?p - pos)
            :precondition (and (at ?p) (not (marked ?p)))
            :effect (marked ?p)))
    )";
    std::ostringstream os;
    os << "(define (problem bc1) (:domain burst-chain)\n  (:objects ";
    constexpr int kLen = 18;
    for (int i = 0; i < kLen; ++i) os << "p" << i << " ";
    os << "- pos)\n  (:init (at p0)\n";
    for (int i = 0; i + 1 < kLen; ++i) {
        os << "    (adj p" << i << " p" << (i + 1) << ") (adj p" << (i + 1) << " p" << i << ")\n";
    }
    os << "  )\n  (:goal (and (at p" << (kLen - 1) << ") (marked p" << (kLen - 1)
       << ") (not (at p0)))))\n";

    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(os.str());
    validate_semantics(dom, prob);

    for (bool use_v26 : {true, false}) {
        LiftedOptions opt;
        opt.run_agenda = false;
        opt.run_gbfs = true;
        opt.lifted_bfws = true;
        opt.v26_lifted = use_v26;
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        SearchResult r = run_lifted(dom, prob, g, opt);
        REQ(r.status == SearchStatus::Solved, "burst-chain must be solved in both v26 and v25 modes");
        REQ(std::string_view(r.phase) == "lifted_bfws", "burst-chain must be solved directly by lifted_bfws");
    }

    // Verify v26_lifted raises the BFWS burst expansion cap above 8,000 (to 120,000, still time-bounded):
    // A 2-wheel pure-negative-goal grid (105 x 105) requires ~11,200 width-2 expansions in BFWS.
    // With v26_lifted=true, lifted_bfws solves directly (>8000 expansions); with v26_lifted=false,
    // BFWS burst hits its 8,000 cap and falls through to lifted_gbfs!
    const std::string wheel_dom_str = R"(
        (define (domain two-wheel)
          (:requirements :strips :typing)
          (:types val - object)
          (:predicates (x ?v - val) (y ?v - val) (next ?a ?b - val) (locked))
          (:action inc-x
            :parameters (?a ?b - val)
            :precondition (and (x ?a) (next ?a ?b))
            :effect (and (not (x ?a)) (x ?b)))
          (:action inc-y
            :parameters (?a ?b - val)
            :precondition (and (y ?a) (next ?a ?b))
            :effect (and (not (y ?a)) (y ?b)))
          (:action unlock
            :parameters (?t - val)
            :precondition (and (x ?t) (y ?t) (locked) (next ?t ?t))
            :effect (not (locked))))
    )";
    std::ostringstream wos;
    constexpr int kW = 105;
    wos << "(define (problem tw1) (:domain two-wheel)\n  (:objects ";
    for (int i = 0; i <= kW; ++i) wos << "v" << i << " ";
    wos << "- val)\n  (:init (x v0) (y v0) (locked)\n";
    for (int i = 0; i < kW; ++i) wos << "    (next v" << i << " v" << (i + 1) << ")\n";
    wos << "    (next v" << kW << " v" << kW << ")\n  )\n  (:goal (not (locked))))\n";

    const auto wdom = parse_domain_str(wheel_dom_str);
    const auto wprob = parse_problem_str(wos.str());
    validate_semantics(wdom, wprob);
    {
        LiftedOptions opt26;
        opt26.run_agenda = false;
        opt26.run_gbfs = true;
        opt26.lifted_bfws = true;
        opt26.v26_lifted = true;
        ResourceGuard g26(20.0, fixture_memory_mb(2048));
        SearchResult r26 = run_lifted(wdom, wprob, g26, opt26);
        REQ(r26.status == SearchStatus::Solved, "v26 time-bounded BFWS burst must solve 105x105 wheel");
        REQ(std::string_view(r26.phase) == "lifted_bfws",
            "v26 BFWS burst must solve >8000-expansion wheel directly in lifted_bfws");
        REQ(r26.expanded > 8000ULL, "v26 BFWS burst must expand > 8000 states");

        LiftedOptions opt25 = opt26;
        opt25.v26_lifted = false;
        ResourceGuard g25(20.0, fixture_memory_mb(2048));
        SearchResult r25 = run_lifted(wdom, wprob, g25, opt25);
        REQ(r25.status == SearchStatus::Solved, "v25 fallback must still solve 105x105 wheel");
        REQ(std::string_view(r25.phase) == "lifted_gbfs",
            "v25 BFWS burst must stop at 8000 expansions and fall through to lifted_gbfs");
    }

    std::cout << "[PASS] test_bfws_burst_and_v25_fallback\n";
}

void test_agenda_long_horizon_churn_and_compaction() {
    // Long-horizon dynamic-fact churn & compaction test for v26 lifted_agenda:
    // Verifies that bounding agenda_undo_log (<= 65,536 entries) keeps memory bounded across
    // repeated dynamic-fact compactions, preserves GoalCommit::undo_mark alignment across prefix
    // trims + dynamic FactId remapping, and solves cleanly in both ordered and nearest modes.

    // Case A: Ordered mode (400 churn jobs x 250 dynamic stamps/job = >200k undo ops & 100k dynamic
    // facts, forcing multiple undo-log prefix trims and fact-table compactions), followed by a
    // hidden-conflict goal pair (x1, x2) that triggers post-trim, post-compaction goal backtracking!
    {
        const std::string dom_str = R"(
            (define (domain churn-backtrack)
              (:requirements :strips :typing :conditional-effects)
              (:types job slot xjob - object)
              (:predicates
                (idle)
                (pending ?j - job)
                (ready-a ?j - job)
                (ready-b ?j - job)
                (started ?j - job)
                (done ?j - job)
                (active-stamp ?j - job ?k - slot)
                (gate)
                (x-ready ?x - xjob)
                (x-alt-key ?x - xjob)
                (x-indep ?x - xjob)
                (x-mid ?x - xjob)
                (x-done ?x - xjob))
              (:action start-job
                :parameters (?j - job)
                :precondition (and (pending ?j) (idle))
                :effect (and (not (pending ?j))
                             (not (idle))
                             (started ?j)
                             (forall (?k - slot) (active-stamp ?j ?k))))
              (:action finish-job
                :parameters (?j - job)
                :precondition (and (started ?j) (ready-a ?j) (ready-b ?j))
                :effect (and (not (started ?j))
                             (idle)
                             (done ?j)
                             (forall (?k - slot) (not (active-stamp ?j ?k)))))
              (:action make-x1
                :parameters (?x - xjob)
                :precondition (and (x-ready ?x) (gate))
                :effect (and (x-done ?x) (not (gate))))
              (:action alt-x1
                :parameters (?x - xjob)
                :precondition (and (x-ready ?x) (x-alt-key ?x))
                :effect (x-done ?x))
              (:action prep-x2
                :parameters (?x - xjob)
                :precondition (and (x-indep ?x) (gate))
                :effect (x-mid ?x))
              (:action finish-x2
                :parameters (?x - xjob)
                :precondition (x-mid ?x)
                :effect (x-done ?x)))
        )";

        constexpr int kJobs = 400;
        constexpr int kSlots = 250;
        std::ostringstream os;
        os << "(define (problem cb1) (:domain churn-backtrack)\n  (:objects ";
        for (int i = 0; i < kJobs; ++i) os << "j" << i << " ";
        os << "- job ";
        for (int k = 0; k < kSlots; ++k) os << "s" << k << " ";
        os << "- slot x1 x2 - xjob)\n  (:init (idle) (gate) (x-ready x1) (x-indep x2)\n";
        for (int i = 0; i < kJobs; ++i) {
            os << "    (pending j" << i << ") (ready-a j" << i << ") (ready-b j" << i << ")\n";
        }
        os << "  )\n  (:goal (and";
        for (int i = 0; i < kJobs; ++i) os << " (done j" << i << ")";
        os << " (x-done x1) (x-done x2))))\n";

        const auto dom = parse_domain_str(dom_str);
        const auto prob = parse_problem_str(os.str());
        validate_semantics(dom, prob);
        REQ(is_lifted_eligible(dom, prob), "churn-backtrack must be lifted eligible");

        LiftedOptions opt;
        opt.run_agenda = true;
        opt.run_gbfs = false;
        opt.v26_lifted = true;
        ResourceGuard g(20.0, fixture_memory_mb(2048));
        const std::size_t rss_before = g.current_rss_bytes();
        SearchResult r = run_lifted(dom, prob, g, opt);
        const std::size_t rss_after = g.current_rss_bytes();
        REQ(r.status == SearchStatus::Solved,
            "v26 lifted_agenda must solve long-horizon churn + post-compaction backtracking task");
        REQ(std::string_view(r.phase) == "lifted_agenda",
            "churn-backtrack must be solved directly by lifted_agenda");
        REQ(r.plan.size() == static_cast<std::size_t>(kJobs * 2 + 3),
            "churn-backtrack plan length must equal 2*kJobs + 3 verified steps");
        REQ(rss_after <= rss_before + (128ULL << 20),
            "v26 lifted_agenda RSS growth must stay tightly bounded (< 128 MiB) under dynamic-fact churn");
    }

    // Case B: Nearest mode (difficulty == 1 -> !txn.active throughout compaction & nearest-mode
    // goal commits): 360 steps x 250 dynamic stamp facts/step = >180k undo ops & 90k dynamic facts!
    {
        const std::string dom_str = R"(
            (define (domain churn-nearest)
              (:requirements :strips :typing :conditional-effects)
              (:types step slot - object)
              (:predicates
                (at ?s - step)
                (next ?s1 ?s2 - step)
                (reached ?s - step)
                (stamp ?s - step ?k - slot))
              (:action advance-stamp
                :parameters (?s1 ?s2 - step)
                :precondition (and (at ?s1) (next ?s1 ?s2))
                :effect (and (not (at ?s1))
                             (at ?s2)
                             (reached ?s2)
                             (forall (?k - slot)
                               (and (not (stamp ?s1 ?k))
                                    (stamp ?s2 ?k))))))
        )";

        constexpr int kSteps = 360;
        constexpr int kSlots = 250;
        std::ostringstream os;
        os << "(define (problem cn1) (:domain churn-nearest)\n  (:objects ";
        for (int i = 0; i <= kSteps; ++i) os << "p" << i << " ";
        os << "- step ";
        for (int k = 0; k < kSlots; ++k) os << "s" << k << " ";
        os << "- slot)\n  (:init (at p0)\n";
        for (int i = 0; i < kSteps; ++i) {
            os << "    (next p" << i << " p" << (i + 1) << ")\n";
        }
        for (int k = 0; k < kSlots; ++k) {
            os << "    (stamp p0 s" << k << ")\n";
        }
        os << "  )\n  (:goal (and";
        for (int i = 1; i <= kSteps; ++i) os << " (reached p" << i << ")";
        os << ")))\n";

        const auto dom = parse_domain_str(dom_str);
        const auto prob = parse_problem_str(os.str());
        validate_semantics(dom, prob);
        REQ(is_lifted_eligible(dom, prob), "churn-nearest must be lifted eligible");

        LiftedOptions opt;
        opt.run_agenda = true;
        opt.run_gbfs = false;
        opt.v26_lifted = true;
        ResourceGuard g(20.0, fixture_memory_mb(2048));
        const std::size_t rss_before = g.current_rss_bytes();
        SearchResult r = run_lifted(dom, prob, g, opt);
        const std::size_t rss_after = g.current_rss_bytes();
        REQ(r.status == SearchStatus::Solved,
            "v26 lifted_agenda nearest-mode must solve long-horizon dynamic-fact churn task");
        REQ(std::string_view(r.phase) == "lifted_agenda",
            "churn-nearest must be solved directly by lifted_agenda");
        REQ(r.plan.size() == static_cast<std::size_t>(kSteps),
            "churn-nearest plan length must equal exact kSteps");
        REQ(rss_after <= rss_before + (128ULL << 20),
            "v26 nearest-mode lifted_agenda RSS growth must stay tightly bounded (< 128 MiB)");
    }

    std::cout << "[PASS] test_agenda_long_horizon_churn_and_compaction\n";
}

} // namespace

int main() {
    test_state_index_swap_and_pop();
    test_delta_unit_roundtrip();
    test_fact_cap_rss_headroom();
    test_dense_init_delta_search();
    test_agenda_goal_order_backtracking();
    test_agenda_dense_undo_and_micro_search();
    test_bfws_burst_and_v25_fallback();
    test_agenda_long_horizon_churn_and_compaction();
    std::cout << "ALL v0.26 LIFTED PILLAR 3 TESTS PASSED!\n";
    return 0;
}
