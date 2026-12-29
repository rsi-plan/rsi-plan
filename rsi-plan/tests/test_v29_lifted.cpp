#include "fixture_memory.hpp"
#include "lifted.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace autoplan::detail {
bool v29_test_compile_inspect(const DomainAST& domain,
                              const ProblemAST& problem,
                              ResourceGuard& guard,
                              bool v29_lifted,
                              bool fast_post_ground,
                              int& out_derived_rels,
                              int& out_derived_tuples,
                              int& out_sym_classes,
                              int& out_dyn_sym_classes,
                              int& out_binary_locks,
                              int& out_active_edge_acts,
                              bool& out_high_diam_sg,
                              int& out_src_counter_sgs);
bool v29_test_dyn_sym_enum(const DomainAST& domain,
                           const ProblemAST& problem,
                           ResourceGuard& guard,
                           bool apply_first_step,
                           const std::string& step_act,
                           const std::vector<std::string>& step_args,
                           std::size_t& out_v28_count,
                           std::size_t& out_v29_count,
                           std::vector<std::string>& out_v29_actions);
bool v29_test_reasonable_goal_order(const DomainAST& domain,
                                    const ProblemAST& problem,
                                    ResourceGuard& guard,
                                    bool v29_lifted,
                                    const std::vector<std::pair<std::string, int>>& goal_diffs,
                                    bool& out_used_order,
                                    std::vector<std::string>& out_ordered_goals);
bool v29_test_demand_relax_locks(const DomainAST& domain,
                                 const ProblemAST& problem,
                                 ResourceGuard& guard,
                                 bool v29_lifted,
                                 bool& out_solved,
                                 int& out_h_add,
                                 std::vector<std::string>& out_rplan_ops);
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

struct V29Stats {
    int derived_rels = 0;
    int derived_tuples = 0;
    int sym_classes = 0;
    int dyn_sym_classes = 0;
    int binary_locks = 0;
    int active_edge_acts = 0;
    bool high_diam_sg = false;
    int src_counter_sgs = 0;
};

V29Stats inspect_v29(const DomainAST& dom, const ProblemAST& prob, bool v29, bool fast_pg = false) {
    V29Stats st;
    ResourceGuard g(10.0, fixture_memory_mb(1500));
    bool ok = detail::v29_test_compile_inspect(
        dom, prob, g, v29, fast_pg, st.derived_rels, st.derived_tuples, st.sym_classes,
        st.dyn_sym_classes, st.binary_locks, st.active_edge_acts, st.high_diam_sg,
        st.src_counter_sgs);
    REQ(ok, "compile_lifted_task must succeed in inspect_v29()");
    return st;
}

// ============================================================================
// 1. 5A & 5B: Lifted kMaxSparseInit Sparsity Check + fast_post_ground Skip
// ============================================================================
void test_lifted_sparse_derived_static_and_fast_pg() {
    const std::string dom_str = R"(
        (define (domain synth-sparse-init)
          (:requirements :strips :typing)
          (:types unit slot item - object)
          (:predicates
            (can-visit ?u - unit ?s - slot)
            (dense-rel ?u - unit ?s - slot)
            (unit-at ?u - unit ?s - slot)
            (dense-at ?u - unit ?s - slot)
            (item-at ?i - item ?s - slot)
            (carried ?i - item ?u - unit))
          (:action move-unit
            :parameters (?u - unit ?s1 ?s2 - slot)
            :precondition (and (unit-at ?u ?s1) (can-visit ?u ?s2))
            :effect (and (not (unit-at ?u ?s1)) (unit-at ?u ?s2)))
          (:action move-dense
            :parameters (?u - unit ?s1 ?s2 - slot)
            :precondition (and (dense-at ?u ?s1) (dense-rel ?u ?s2))
            :effect (and (not (dense-at ?u ?s1)) (dense-at ?u ?s2)))
          (:action pick
            :parameters (?i - item ?u - unit ?s - slot)
            :precondition (and (unit-at ?u ?s) (item-at ?i ?s))
            :effect (and (not (item-at ?i ?s)) (carried ?i ?u)))
          (:action drop
            :parameters (?i - item ?u - unit ?s - slot)
            :precondition (and (unit-at ?u ?s) (carried ?i ?u))
            :effect (and (not (carried ?i ?u)) (item-at ?i ?s))))
    )";

    // 10 units x 30 slots = 300 domain pairs.
    // unit-at has 10 init facts (> 4!) and can-visit has 30 sparse pairs (30*2 = 60 <= 300 -> ACCEPTED).
    // dense-at has 10 init facts (> 4!) and dense-rel has 200 pairs (200*2 = 400 > 300 -> REJECTED).
    std::ostringstream ps;
    ps << "(define (problem p-sparse) (:domain synth-sparse-init)\n  (:objects\n    ";
    for (int u = 0; u < 10; ++u) ps << "u" << u << " ";
    ps << "- unit\n    ";
    for (int s = 0; s < 30; ++s) ps << "s" << s << " ";
    ps << "- slot\n    i0 - item)\n  (:init\n";
    for (int u = 0; u < 10; ++u) {
        ps << "    (unit-at u" << u << " s" << (u * 3) << ")\n";
        ps << "    (dense-at u" << u << " s" << (u * 3) << ")\n";
        for (int k = 0; k < 3; ++k) {
            ps << "    (can-visit u" << u << " s" << (u * 3 + k) << ")\n";
        }
        for (int s = 0; s < 20; ++s) {
            ps << "    (dense-rel u" << u << " s" << s << ")\n";
        }
    }
    ps << "    (item-at i0 s0)\n  )\n  (:goal (item-at i0 s2)))\n";

    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(ps.str());
    validate_semantics(dom, prob);

    const auto st_v28 = inspect_v29(dom, prob, /*v29=*/false, /*fast_pg=*/false);
    const auto st_v29 = inspect_v29(dom, prob, /*v29=*/true, /*fast_pg=*/false);
    const auto st_fpg = inspect_v29(dom, prob, /*v29=*/true, /*fast_pg=*/true);

    REQ(st_v28.derived_rels == 0,
        "v28 (kMaxSparseInit=4) must skip unit-at when it has 10 init facts");
    REQ(st_v29.derived_rels == 1 && st_v29.derived_tuples == 30,
        "v29 must build derived_static_pairs for sparse unit-at (30 pairs) while skipping dense dense-at");
    REQ(st_fpg.derived_rels == 0 && st_fpg.sym_classes == 0 && st_fpg.binary_locks == 0,
        "fast_post_ground=true must skip heavy v28/v29 compile-time analyses");

    LiftedOptions opts;
    opts.v29_lifted = true;
    ResourceGuard g(10.0, fixture_memory_mb(1500));
    SearchResult res = run_lifted(dom, prob, g, opts);
    REQ(res.status == SearchStatus::Solved && !res.plan.empty(),
        "run_lifted with v29_lifted must solve sparse-init task");

    std::cout << "[PASS] test_lifted_sparse_derived_static_and_fast_pg\n";
}

// ============================================================================
// 2. 5C: Dynamic State-Indistinguishable Symmetry + 1-Step Empty-Anchor Seeding
// ============================================================================
void test_dynamic_symmetry_and_empty_anchor_seeding() {
    // Part A: Active identical vehicles & 2-param distinct action + state divergence after 1 step
    const std::string dom_str = R"(
        (define (domain synth-dyn-sym)
          (:requirements :strips :typing :equality)
          (:types veh loc - object)
          (:predicates
            (at ?v - veh ?l - loc)
            (adj ?a ?b - loc)
            (tagged-first ?v - veh)
            (tagged-second ?v - veh)
            (done))
          (:action drive
            :parameters (?v - veh ?a ?b - loc)
            :precondition (and (at ?v ?a) (adj ?a ?b))
            :effect (and (not (at ?v ?a)) (at ?v ?b)))
          (:action pair-mark
            :parameters (?v1 ?v2 - veh ?l - loc)
            :precondition (and (at ?v1 ?l) (at ?v2 ?l) (not (= ?v1 ?v2)))
            :effect (and (tagged-first ?v1) (tagged-second ?v2)))
          (:action finish
            :parameters (?v1 ?v2 - veh)
            :precondition (and (tagged-first ?v1) (tagged-second ?v2)
                               (at ?v1 l1) (at ?v2 l0) (not (= ?v1 ?v2)))
            :effect (done)))
    )";

    const std::string prob_str = R"(
        (define (problem p-dyn) (:domain synth-dyn-sym)
          (:objects v0 v1 v2 v3 v4 v5 - veh l0 l1 - loc)
          (:init
            (adj l0 l1) (adj l1 l0)
            (at v0 l0) (at v1 l0) (at v2 l0) (at v3 l0) (at v4 l0) (at v5 l0))
          (:goal (done)))
    )";

    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(prob_str);
    validate_semantics(dom, prob);

    const auto st = inspect_v29(dom, prob, true);
    REQ(st.sym_classes >= 1 && st.dyn_sym_classes >= 1,
        "Pure non-self-fluent active vehicle class must enable dynamic symmetry");

    // At init: all 6 vehicles are active at l0.
    // v28 gets 6 drive + 30 pair-mark = 36 groundings; v29 collapses to 1 drive + 1 pair-mark = 2!
    {
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        std::size_t c28 = 0, c29 = 0;
        std::vector<std::string> acts;
        REQ(detail::v29_test_dyn_sym_enum(dom, prob, g, false, "", {}, c28, c29, acts),
            "dyn sym enum at init must succeed");
        REQ(c28 == 36ULL && c29 == 2ULL,
            "Dynamic symmetry must collapse 6 identical active vehicles from 36 -> 2 actions at init");
        auto has = [&](const std::string& s) {
            return std::find(acts.begin(), acts.end(), s) != acts.end();
        };
        REQ(has("(drive v0 l0 l1)"), "Canonical (drive v0 l0 l1) must be kept");
        REQ(has("(pair-mark v0 v1 l0)"), "Canonical 2-param (pair-mark v0 v1 l0) must be kept");
    }

    // After (drive v0 l0 l1): v0 is at l1 while v1..v5 are at l0 -> v0 and v1 are now distinct!
    // Expect: (drive v0 l1 l0), (drive v1 l0 l1), (pair-mark v1 v2 l0) = 3 actions!
    {
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        std::size_t c28 = 0, c29 = 0;
        std::vector<std::string> acts;
        REQ(detail::v29_test_dyn_sym_enum(dom, prob, g, true, "drive", {"v0", "l0", "l1"},
                                          c28, c29, acts),
            "dyn sym enum after move must succeed");
        REQ(c29 == 3ULL && c29 < c28,
            "After v0 moves to l1, v0 and {v1..v5} must be distinguished -> exactly 3 canonical actions");
        auto has = [&](const std::string& s) {
            return std::find(acts.begin(), acts.end(), s) != acts.end();
        };
        REQ(has("(drive v0 l1 l0)"), "Moved vehicle v0 must have its own action");
        REQ(has("(drive v1 l0 l1)"), "Canonical remaining vehicle v1 must be kept");
        REQ(has("(pair-mark v1 v2 l0)"), "Canonical remaining pair (v1, v2) must be kept");
    }

    // End-to-end pure search (agenda disabled!) must solve asymmetric 2-param task cleanly!
    {
        LiftedOptions opts;
        opts.run_agenda = false;
        opts.run_gbfs = true;
        opts.lifted_bfws = true;
        opts.v29_lifted = true;
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Solved,
            "Pure lifted search with dynamic symmetry must solve 2-param asymmetric task");
    }

    // Part B: Self-fluent soundness guard — binary fluent between two peers in C MUST disable dynamic sym!
    const std::string self_dom_str = R"(
        (define (domain synth-self-flu)
          (:requirements :strips :typing)
          (:types tok - object)
          (:predicates (paired ?a ?b - tok) (done))
          (:action link
            :parameters (?a ?b - tok)
            :precondition (and)
            :effect (paired ?a ?b))
          (:action finish
            :parameters (?a ?b - tok)
            :precondition (paired ?a ?b)
            :effect (done)))
    )";
    const std::string self_prob_str = R"(
        (define (problem p-self) (:domain synth-self-flu)
          (:objects t0 t1 t2 t3 - tok)
          (:init)
          (:goal (done)))
    )";
    const auto sdom = parse_domain_str(self_dom_str);
    const auto sprob = parse_problem_str(self_prob_str);
    validate_semantics(sdom, sprob);
    const auto sst = inspect_v29(sdom, sprob, true);
    REQ(sst.sym_classes == 1 && sst.dyn_sym_classes == 0,
        "Binary fluent between peers in C must soundly disable dynamic symmetry for C");

    // Part C: Empty-Anchor 1-Step Seeding (all tents start UP, moving tent requires DOWN via put_down)
    const std::string tent_dom_str = R"(
        (define (domain synth-toggle)
          (:requirements :strips :typing)
          (:types agent gear place - object)
          (:predicates
            (at-ag ?a - agent ?p - place)
            (at-gear ?g - gear ?p - place)
            (folded ?g - gear)
            (pitched ?g - gear)
            (road ?a ?b - place)
            (camped ?a - agent ?p - place))
          (:action fold
            :parameters (?a - agent ?p - place ?g - gear)
            :precondition (and (at-ag ?a ?p) (at-gear ?g ?p) (pitched ?g))
            :effect (and (folded ?g) (not (pitched ?g))))
          (:action pitch
            :parameters (?a - agent ?p - place ?g - gear)
            :precondition (and (at-ag ?a ?p) (at-gear ?g ?p) (folded ?g))
            :effect (and (pitched ?g) (not (folded ?g))))
          (:action carry
            :parameters (?a - agent ?p1 ?p2 - place ?g - gear)
            :precondition (and (at-ag ?a ?p1) (at-gear ?g ?p1) (folded ?g) (road ?p1 ?p2))
            :effect (and (not (at-ag ?a ?p1)) (at-ag ?a ?p2)
                         (not (at-gear ?g ?p1)) (at-gear ?g ?p2)))
          (:action camp
            :parameters (?a - agent ?p - place ?g - gear)
            :precondition (and (at-ag ?a ?p) (at-gear ?g ?p) (pitched ?g))
            :effect (camped ?a ?p)))
    )";
    const std::string tent_prob_str = R"(
        (define (problem p-toggle) (:domain synth-toggle)
          (:objects a0 - agent g0 g1 g2 g3 g4 g5 g6 g7 - gear p0 p1 p2 p3 - place)
          (:init
            (road p0 p1) (road p1 p2) (road p2 p3)
            (at-ag a0 p0)
            (at-gear g0 p0) (pitched g0)
            (at-gear g1 p0) (pitched g1)
            (at-gear g2 p0) (pitched g2)
            (at-gear g3 p0) (pitched g3)
            (at-gear g4 p0) (pitched g4)
            (at-gear g5 p0) (pitched g5)
            (at-gear g6 p0) (pitched g6)
            (at-gear g7 p0) (pitched g7))
          (:goal (camped a0 p3)))
    )";
    const auto tdom = parse_domain_str(tent_dom_str);
    const auto tprob = parse_problem_str(tent_prob_str);
    validate_semantics(tdom, tprob);
    {
        LiftedOptions opts;
        opts.v29_lifted = true;
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        SearchResult res = run_lifted(tdom, tprob, g, opts);
        REQ(res.status == SearchStatus::Solved && !res.plan.empty(),
            "v29_lifted must solve empty-anchor toggle task cleanly");
    }

    std::cout << "[PASS] test_dynamic_symmetry_and_empty_anchor_seeding\n";
}

// ============================================================================
// 3. 5D: Binary-Lock-Aware DemandRelaxation + Leapfrog Agenda + Active-Edge Tier
// ============================================================================
void test_binary_lock_relaxation_and_leapfrog() {
    const std::string dom_str = R"(
        (define (domain synth-lock-grid)
          (:requirements :strips :typing :equality :negative-preconditions :conditional-effects)
          (:types mover node span - object)
          (:predicates
            (edge ?u ?v - node)
            (pos ?m - mover ?n - node)
            (in-span ?m - mover ?s - span)
            (span-conn ?s - span ?u ?v - node)
            (locked ?s - span)
            (open ?n - node)
            (reached ?m - mover ?n - node))
          (:action build-span
            :parameters (?u ?v - node ?s - span)
            :precondition (and (open ?v) (not (= ?u ?v)) (edge ?u ?v) (not (locked ?s)))
            :effect (and (span-conn ?s ?u ?v) (locked ?s)))
          (:action tear-span
            :parameters (?u ?v - node ?s - span)
            :precondition (and (span-conn ?s ?u ?v) (not (= ?u ?v)) (locked ?s))
            :effect (and (not (locked ?s)) (not (span-conn ?s ?u ?v))
                         (forall (?m - mover)
                           (when (in-span ?m ?s)
                             (and (not (in-span ?m ?s)) (pos ?m ?u))))))
          (:action enter-span
            :parameters (?u ?v - node ?m - mover ?s - span)
            :precondition (and (pos ?m ?u) (not (= ?u ?v)) (span-conn ?s ?u ?v) (locked ?s))
            :effect (and (open ?u) (in-span ?m ?s) (not (pos ?m ?u))))
          (:action exit-span
            :parameters (?u ?v - node ?m - mover ?s - span)
            :precondition (and (in-span ?m ?s) (open ?v) (not (= ?u ?v))
                               (span-conn ?s ?u ?v) (locked ?s))
            :effect (and (pos ?m ?v) (not (open ?v)) (not (in-span ?m ?s))))
          (:action complete
            :parameters (?n - node ?m - mover)
            :precondition (pos ?m ?n)
            :effect (and (open ?n) (reached ?m ?n) (not (pos ?m ?n)))))
    )";

    // Test A: 6-node chain (n0->n1->n2->n3->n4->n5) + extra grid edges (>=16 tuples) with 5 free spans!
    // v29 DemandRelaxation must NOT teleport via a single span wormhole!
    std::ostringstream ps_multi;
    ps_multi << "(define (problem p-lock-multi) (:domain synth-lock-grid)\n"
             << "  (:objects n0 n1 n2 n3 n4 n5 n6 n7 n8 n9 - node m0 - mover s0 s1 s2 s3 s4 - span)\n"
             << "  (:init\n";
    for (int i = 0; i < 9; ++i) {
        ps_multi << "    (edge n" << i << " n" << (i + 1) << ")\n";
        ps_multi << "    (edge n" << (i + 1) << " n" << i << ")\n";
    }
    for (int i = 1; i <= 9; ++i) ps_multi << "    (open n" << i << ")\n";
    ps_multi << "    (pos m0 n0)\n  )\n  (:goal (reached m0 n4)))\n";

    const auto dom = parse_domain_str(dom_str);
    const auto prob_multi = parse_problem_str(ps_multi.str());
    validate_semantics(dom, prob_multi);

    const auto st = inspect_v29(dom, prob_multi, true);
    REQ(st.binary_locks == 1, "Binary-lock builder/destructor/2-step traversal must be detected");
    REQ(st.active_edge_acts >= 1, "build-span must be classified as active-edge 2-tier schema");

    {
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        bool solved = false;
        int h_add = -1;
        std::vector<std::string> rplan;
        REQ(detail::v29_test_demand_relax_locks(dom, prob_multi, g, true, solved, h_add, rplan),
            "v29_test_demand_relax_locks must run cleanly");
        REQ(solved, "v29 lock-aware DemandRelaxation must solve 4-hop chain");
        // Verify ZERO wormhole: count distinct build-span actions & distinct span objects used!
        std::vector<std::string> used_spans;
        int build_cnt = 0;
        for (const auto& op : rplan) {
            if (op.rfind("(build-span ", 0) == 0) {
                ++build_cnt;
                const auto sp_pos = op.rfind(' ');
                std::string sp = op.substr(sp_pos + 1, op.size() - sp_pos - 2);
                used_spans.push_back(sp);
            }
        }
        REQ(build_cnt >= 4,
            "4-hop lock path must require >= 4 build-span ops in wormhole-free DemandRelaxation");
        std::sort(used_spans.begin(), used_spans.end());
        const auto uniq_spans = static_cast<int>(
            std::unique(used_spans.begin(), used_spans.end()) - used_spans.begin());
        REQ(uniq_spans == build_cnt,
            "Lock-aware DemandRelaxation must assign DISTINCT span objects to distinct edges");
    }

    // Test B: Leapfrog with ONLY 1 SINGLE span object s0 across a 4-hop path (n0 -> n4)!!
    // Must build s0, enter, exit, tear-span s0, build s0 on next hop, ..., reach n4!
    std::ostringstream ps_leap;
    ps_leap << "(define (problem p-lock-leap1) (:domain synth-lock-grid)\n"
            << "  (:objects n0 n1 n2 n3 n4 - node m0 - mover s0 - span)\n"
            << "  (:init\n"
            << "    (edge n0 n1) (edge n1 n2) (edge n2 n3) (edge n3 n4)\n"
            << "    (open n1) (open n2) (open n3) (open n4)\n"
            << "    (pos m0 n0)\n  )\n  (:goal (reached m0 n4)))\n";
    const auto prob_leap = parse_problem_str(ps_leap.str());
    validate_semantics(dom, prob_leap);
    {
        LiftedOptions opts;
        opts.run_agenda = true;
        opts.run_gbfs = false;
        opts.v29_lifted = true;
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        SearchResult res = run_lifted(dom, prob_leap, g, opts);
        REQ(res.status == SearchStatus::Solved && std::string_view(res.phase) == "lifted_agenda",
            "v29 lifted_agenda must solve single-span 4-hop leapfrog task cleanly");
        REQ(res.plan.size() >= 15ULL,
            "4-hop single-span leapfrog requires build/enter/exit + 3 tears + complete (>=16 steps)");
    }

    std::cout << "[PASS] test_binary_lock_relaxation_and_leapfrog\n";
}

// ============================================================================
// 4. 5E: High-Diameter SG, Bottleneck-Unit Preservation & Multi-Hop One-Shot Order
// ============================================================================
void test_bottleneck_preservation_and_oneshot_goal_order() {
    // Part A: High-diameter graph + bottleneck level-1 preservation
    const std::string dom_str = R"(
        (define (domain synth-fuel-graph)
          (:requirements :strips :typing)
          (:types unit loc lvl - object)
          (:predicates
            (at ?u - unit ?l - loc)
            (conn ?a ?b - loc)
            (has-lvl ?l - loc ?f - lvl)
            (dec ?lo ?hi - lvl))
          (:action move
            :parameters (?u - unit ?l1 ?l2 - loc ?f1 ?f2 - lvl)
            :precondition (and (at ?u ?l1) (conn ?l1 ?l2) (has-lvl ?l1 ?f1) (dec ?f2 ?f1))
            :effect (and (not (at ?u ?l1)) (at ?u ?l2)
                         (not (has-lvl ?l1 ?f1)) (has-lvl ?l1 ?f2))))
    )";
    // Chain l0..l12 (diameter >= 12!) plus shortcut l0 -> l_bot(lvl=1) -> l2 vs safe l0 -> l1(lvl=3) -> l1b(lvl=3) -> l2
    std::ostringstream ps;
    ps << "(define (problem p-fuel) (:domain synth-fuel-graph)\n"
       << "  (:objects u0 - unit l0 l1 l1b l2 l3 l4 l5 l6 l7 l8 l9 l10 l11 l12 l_bot - loc\n"
       << "            f0 f1 f2 f3 - lvl)\n"
       << "  (:init\n"
       << "    (dec f0 f1) (dec f1 f2) (dec f2 f3)\n"
       << "    (conn l0 l_bot) (conn l_bot l0) (conn l_bot l2) (conn l2 l_bot)\n"
       << "    (conn l0 l1) (conn l1 l0) (conn l1 l1b) (conn l1b l1) (conn l1b l2) (conn l2 l1b)\n";
    for (int i = 2; i < 12; ++i) {
        ps << "    (conn l" << i << " l" << (i + 1) << ") (conn l" << (i + 1) << " l" << i << ")\n";
    }
    ps << "    (has-lvl l0 f3) (has-lvl l_bot f1) (has-lvl l1 f3) (has-lvl l1b f3)\n";
    for (int i = 2; i <= 12; ++i) ps << "    (has-lvl l" << i << " f3)\n";
    ps << "    (at u0 l0)\n  )\n  (:goal (at u0 l2)))\n";

    const auto fdom = parse_domain_str(dom_str);
    const auto fprob = parse_problem_str(ps.str());
    validate_semantics(fdom, fprob);

    const auto fst = inspect_v29(fdom, fprob, true);
    REQ(fst.high_diam_sg, "12-hop static graph must trigger has_high_diam_static_graph (diam >= 10)");
    REQ(fst.src_counter_sgs == 1, "move consuming local vertex counter must set src_counter_pred");

    {
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        bool solved = false;
        int h_add = -1;
        std::vector<std::string> rplan;
        REQ(detail::v29_test_demand_relax_locks(fdom, fprob, g, true, solved, h_add, rplan),
            "bottleneck-preservation DemandRelaxation must run");
        REQ(solved, "must solve fuel graph");
        bool used_bottleneck = false;
        for (const auto& op : rplan) {
            if (op.find("l_bot") != std::string::npos) used_bottleneck = true;
        }
        REQ(!used_bottleneck,
            "v29 bottleneck-unit preservation must prefer safe lvl=3 detour over depleting lvl=1 l_bot");
    }

    // Part B: Multi-hop one-shot ready_pri tiering + -goal_diff tie-break
    const std::string os_dom_str = R"(
        (define (domain synth-oneshot-tier)
          (:requirements :strips :typing :conditional-effects)
          (:types worker site - object)
          (:predicates
            (avail ?w - worker)
            (active ?w - worker)
            (finished ?w - worker)
            (precludes ?w1 ?w2 - worker)
            (scanned ?s - site))
          (:action hire
            :parameters (?w - worker)
            :precondition (avail ?w)
            :effect (and (active ?w) (not (avail ?w))
                         (forall (?w2 - worker)
                           (when (precludes ?w ?w2) (not (avail ?w2))))))
          (:action scan
            :parameters (?w - worker ?s - site)
            :precondition (active ?w)
            :effect (scanned ?s))
          (:action retire
            :parameters (?w - worker)
            :precondition (active ?w)
            :effect (and (not (active ?w)) (finished ?w))))
    )";
    const std::string os_prob_str = R"(
        (define (problem p-ostier) (:domain synth-oneshot-tier)
          (:objects w0 w1 w2 - worker s_easy s_hard - site)
          (:init
            (avail w0) (avail w1) (avail w2)
            (precludes w0 w1))
          (:goal (and (finished w2) (finished w1) (finished w0)
                      (scanned s_easy) (scanned s_hard))))
    )";
    const auto odom = parse_domain_str(os_dom_str);
    const auto oprob = parse_problem_str(os_prob_str);
    validate_semantics(odom, oprob);

    {
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        bool used = false;
        std::vector<std::string> ord;
        const std::vector<std::pair<std::string, int>> diffs = {
            {"(scanned s_easy)", 3},
            {"(scanned s_hard)", 15},
            {"(finished w0)", 2},
            {"(finished w1)", 2},
            {"(finished w2)", 2},
        };
        REQ(detail::v29_test_reasonable_goal_order(odom, oprob, g, true, diffs, used, ord),
            "v29_test_reasonable_goal_order must succeed");
        REQ(used && ord.size() == 5ULL, "reasonable_goal_order must produce an ordering of all 5 goals");
        // Disjunctive (scanned s_hard) and (scanned s_easy) must BOTH come before ALL (finished w_i),
        // and s_hard (diff=15) must come BEFORE s_easy (diff=3)!
        REQ(ord[0] == "(scanned s_hard)",
            "Highest-difficulty disjunctive goal (scanned s_hard) must execute first");
        REQ(ord[1] == "(scanned s_easy)",
            "Second disjunctive goal (scanned s_easy) must execute before resource-draining goals");
        auto idx_of = [&](const std::string& s) {
            return static_cast<int>(std::find(ord.begin(), ord.end(), s) - ord.begin());
        };
        REQ(idx_of("(finished w1)") < idx_of("(finished w0)"),
            "precludes(w0, w1) ordering edge must still place w1 before w0");
    }

    std::cout << "[PASS] test_bottleneck_preservation_and_oneshot_goal_order\n";
}

} // namespace

int main() {
    test_lifted_sparse_derived_static_and_fast_pg();
    test_dynamic_symmetry_and_empty_anchor_seeding();
    test_binary_lock_relaxation_and_leapfrog();
    test_bottleneck_preservation_and_oneshot_goal_order();
    std::cout << "ALL v0.29 LIFTED PILLAR 5 TESTS PASSED!\n";
    return 0;
}
