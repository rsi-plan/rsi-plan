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
#include <string_view>
#include <utility>
#include <vector>

namespace autoplan::detail {
bool v28_test_compile_inspect(const DomainAST& domain,
                              const ProblemAST& problem,
                              ResourceGuard& guard,
                              bool v28_lifted,
                              int& out_derived_rels,
                              int& out_derived_tuples,
                              int& out_sym_classes,
                              int& out_max_sym_sz,
                              int& out_cc_actions,
                              int& out_cc_supply_preds,
                              bool& out_irrev_guards,
                              int& out_oneshot_guards,
                              int& out_window_pres,
                              int& out_free_move_acts,
                              int& out_subtype_static_preds,
                              bool& out_trivially_unsolvable);
bool v28_test_sym_enum_counts(const DomainAST& domain,
                              const ProblemAST& problem,
                              ResourceGuard& guard,
                              std::size_t& out_no_sym,
                              std::size_t& out_with_sym,
                              std::vector<std::string>& out_with_sym_actions);
bool v28_test_reasonable_goal_order(const DomainAST& domain,
                                    const ProblemAST& problem,
                                    ResourceGuard& guard,
                                    bool v28_lifted,
                                    bool& out_used_order,
                                    std::vector<std::string>& out_ordered_goals);
bool v28_test_demand_relax(const DomainAST& domain,
                           const ProblemAST& problem,
                           ResourceGuard& guard,
                           bool v28_lifted,
                           bool any_target,
                           bool& out_solved,
                           int& out_num_ops,
                           int& out_reached_targets);
bool v28_test_irreversible_dead_end(const DomainAST& domain,
                                    const ProblemAST& problem,
                                    ResourceGuard& guard,
                                    const std::string& act_name,
                                    const std::vector<std::string>& arg_names,
                                    bool& out_is_dead_end);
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

struct CompileStats {
    int derived_rels = 0;
    int derived_tuples = 0;
    int sym_classes = 0;
    int max_sym_sz = 0;
    int cc_actions = 0;
    int cc_supply_preds = 0;
    bool irrev_guards = false;
    int oneshot_guards = 0;
    int window_pres = 0;
    int free_move_acts = 0;
    int subtype_static_preds = 0;
    bool trivially_unsolvable = false;
};

CompileStats inspect(const DomainAST& dom, const ProblemAST& prob, bool v28) {
    CompileStats s;
    ResourceGuard g(10.0, fixture_memory_mb(2048));
    bool ok = detail::v28_test_compile_inspect(
        dom, prob, g, v28, s.derived_rels, s.derived_tuples, s.sym_classes, s.max_sym_sz,
        s.cc_actions, s.cc_supply_preds, s.irrev_guards, s.oneshot_guards, s.window_pres,
        s.free_move_acts, s.subtype_static_preds, s.trivially_unsolvable);
    REQ(ok, "compile_lifted_task must succeed in inspect()");
    return s;
}

// ============================================================================
// 1. 1-Hop Derived Static Projection (DemandRelaxation & LiftedStaticGraph)
// ============================================================================
void test_derived_static_projection() {
    const std::string dom_str = R"(
        (define (domain synth-derived-static)
          (:requirements :strips :typing :negative-preconditions)
          (:types node edge agent - object)
          (:predicates
            (orth ?a ?b - node)
            (diag ?a ?b - node)
            (built ?e - edge ?a ?b - node)
            (used ?e - edge)
            (at ?ag - agent ?n - node)
            (arrived ?ag - agent ?n - node))
          (:action build-orth
            :parameters (?e - edge ?a ?b - node)
            :precondition (and (orth ?a ?b) (not (used ?e)))
            :effect (and (built ?e ?a ?b) (used ?e)))
          (:action build-diag
            :parameters (?e - edge ?a ?b - node)
            :precondition (and (diag ?a ?b) (not (used ?e)))
            :effect (and (built ?e ?a ?b) (used ?e)))
          (:action traverse
            :parameters (?ag - agent ?e - edge ?a ?b - node)
            :precondition (and (at ?ag ?a) (built ?e ?a ?b) (used ?e))
            :effect (and (not (at ?ag ?a)) (at ?ag ?b)))
          (:action finish
            :parameters (?ag - agent ?n - node)
            :precondition (at ?ag ?n)
            :effect (arrived ?ag ?n)))
    )";

    // Build an 8x8 grid (64 nodes, 12 identical unused edges)
    std::ostringstream ps;
    ps << "(define (problem p-grid8) (:domain synth-derived-static)\n  (:objects\n    ";
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c) ps << "n" << r << "_" << c << " ";
    ps << "- node\n    ";
    for (int i = 0; i < 12; ++i) ps << "e" << i << " ";
    ps << "- edge\n    ag0 - agent)\n  (:init\n";
    int orth_cnt = 0;
    int diag_cnt = 0;
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            if (r + 1 < 8) {
                ps << "    (orth n" << r << "_" << c << " n" << (r + 1) << "_" << c << ")\n";
                ++orth_cnt;
            }
            if (c + 1 < 8) {
                ps << "    (orth n" << r << "_" << c << " n" << r << "_" << (c + 1) << ")\n";
                ++orth_cnt;
            }
            if (r + 1 < 8 && c + 1 < 8) {
                ps << "    (diag n" << r << "_" << c << " n" << (r + 1) << "_" << (c + 1) << ")\n";
                ++diag_cnt;
            }
        }
    }
    ps << "    (at ag0 n0_0)\n  )\n  (:goal (arrived ag0 n7_7)))\n";

    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(ps.str());
    validate_semantics(dom, prob);

    const auto st_on = inspect(dom, prob, true);
    const auto st_off = inspect(dom, prob, false);
    REQ(st_off.derived_rels == 0, "v28_lifted=false must not build derived static pairs");
    REQ(st_on.derived_rels == 1, "built(?e, ?a, ?b) must yield 1 derived static pair on (1,2)");
    REQ(st_on.derived_tuples == orth_cnt + diag_cnt,
        "Derived static tuple count must equal exact |orth U diag|");
    REQ(st_on.sym_classes == 1 && st_on.max_sym_sz == 12,
        "12 unused edges e0..e11 must collapse into 1 symmetry class of size 12");

    // DemandRelaxation with v28_lifted=true must solve the 7-hop diagonal path across 64 nodes!
    {
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        bool solved = false;
        int nops = 0, reached = 0;
        REQ(detail::v28_test_demand_relax(dom, prob, g, true, false, solved, nops, reached),
            "v28_test_demand_relax must run cleanly");
        REQ(solved && nops > 0,
            "1-hop derived static projection must enable DemandRelaxation to solve grid8");
    }

    // End-to-end lifted solve must succeed with valid plan!
    {
        LiftedOptions opts;
        opts.v28_lifted = true;
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Solved, "run_lifted with v28_lifted must solve grid8");
        REQ(!res.plan.empty() && res.plan.size() <= 30ULL,
            "grid8 plan must be valid and compact");
    }

    std::cout << "[PASS] test_derived_static_projection\n";
}

// ============================================================================
// 2. Unused-Object Canonical Symmetry Breaking (Soundness & Multi-Param)
// ============================================================================
void test_unused_object_symmetry_soundness() {
    // Case A & B: 2-param same-class actions (with neq, without neq, and asymmetric effects)
    const std::string dom_str = R"(
        (define (domain synth-sym)
          (:requirements :strips :typing :equality)
          (:types tok - object)
          (:predicates
            (special ?t - tok)
            (first ?t - tok)
            (second ?t - tok)
            (paired ?a ?b - tok)
            (done))
          (:constants c_fixed - tok)
          (:action pair-diff
            :parameters (?a ?b - tok)
            :precondition (not (= ?a ?b))
            :effect (and (first ?a) (second ?b) (paired ?a ?b)))
          (:action pair-any
            :parameters (?a ?b - tok)
            :precondition (and)
            :effect (paired ?a ?b))
          (:action use-const
            :parameters (?t - tok)
            :precondition (and (= ?t c_fixed))
            :effect (first ?t))
          (:action finish-asym
            :parameters (?a ?b - tok)
            :precondition (and (first ?a) (second ?b) (not (= ?a ?b)))
            :effect (done)))
    )";

    const std::string prob_str = R"(
        (define (problem p-sym) (:domain synth-sym)
          (:objects t0 t1 t2 t3 t_spec t_goal - tok)
          (:init (special t_spec))
          (:goal (and (done) (paired t_goal t_goal))))
    )";

    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(prob_str);
    validate_semantics(dom, prob);

    const auto st = inspect(dom, prob, true);
    // t0, t1, t2, t3 are identical unused non-goal non-const tokens -> 1 class of size 4!
    // c_fixed (constant), t_spec (has unary static fact), t_goal (in goal) MUST be excluded!
    REQ(st.sym_classes == 1 && st.max_sym_sz == 4,
        "Only {t0,t1,t2,t3} may form a symmetry class; const/goal/static-distinct objs must be excluded");

    {
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        std::size_t n_no_sym = 0, n_with_sym = 0;
        std::vector<std::string> acts;
        REQ(detail::v28_test_sym_enum_counts(dom, prob, g, n_no_sym, n_with_sym, acts),
            "sym enum check must succeed");
        REQ(n_with_sym < n_no_sym, "Symmetry breaking must strictly reduce branching");
        // Verify pair-diff(t0, t1) is present, while pair-diff(t1, t0) and pair-diff(t0, t2) are pruned!
        auto has_act = [&](const std::string& s) {
            return std::find(acts.begin(), acts.end(), s) != acts.end();
        };
        REQ(has_act("(pair-diff t0 t1)"), "Canonical 2-param distinct grounding (pair-diff t0 t1) must be kept");
        REQ(!has_act("(pair-diff t1 t0)"), "Non-canonical (pair-diff t1 t0) must be pruned");
        REQ(!has_act("(pair-diff t0 t2)"), "Non-canonical (pair-diff t0 t2) must be pruned");
        REQ(has_act("(pair-any t0 t0)"), "Canonical equal grounding (pair-any t0 t0) must be kept");
        REQ(has_act("(pair-any t0 t1)"), "Canonical distinct grounding (pair-any t0 t1) must be kept");
        REQ(!has_act("(pair-any t1 t1)"), "Non-canonical (pair-any t1 t1) must be pruned");
        // Goal/const/special objects must NEVER be collapsed into t0..t3
        REQ(has_act("(pair-any t_goal t_goal)"), "Goal object grounding must never be pruned");
        REQ(has_act("(pair-any t_spec t_spec)"), "Static-distinct object grounding must never be pruned");
        REQ(has_act("(use-const c_fixed)"), "Constant object grounding must never be pruned");
    }

    // Full search (agenda disabled, pure BFWS/GBFS with symmetry breaking) must solve!
    {
        LiftedOptions opts;
        opts.run_agenda = false;
        opts.run_gbfs = true;
        opts.lifted_bfws = true;
        opts.v28_lifted = true;
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Solved,
            "Lifted search with unused-object symmetry breaking must solve 2-param asymmetric task");
    }

    // Case C: Action-cost numeric fluent exclusion — two tokens with different costs must NOT collapse!
    const std::string cost_dom_str = R"(
        (define (domain synth-sym-cost)
          (:requirements :strips :typing :action-costs)
          (:types tok - object)
          (:predicates (picked ?t - tok) (done))
          (:functions (use-cost ?t - tok) - number (total-cost) - number)
          (:action pick
            :parameters (?t - tok)
            :precondition (and)
            :effect (and (picked ?t) (done) (increase (total-cost) (use-cost ?t)))))
    )";
    const std::string cost_prob_str = R"(
        (define (problem p-cost) (:domain synth-sym-cost)
          (:objects t0 t1 t2 - tok)
          (:init (= (use-cost t0) 10) (= (use-cost t1) 10) (= (use-cost t2) 1) (= (total-cost) 0))
          (:goal (done))
          (:metric minimize (total-cost)))
    )";
    {
        const auto cdom = parse_domain_str(cost_dom_str);
        const auto cprob = parse_problem_str(cost_prob_str);
        validate_semantics(cdom, cprob);
        const auto cst = inspect(cdom, cprob, true);
        REQ(cst.sym_classes == 1 && cst.max_sym_sz == 2,
            "Tokens with different static numeric fluent costs must NOT be collapsed (only {t0,t1} collapse)");
    }

    // Case D: Unsolvable finite task with unused symmetry must still prove Unsolvable!
    const std::string uns_dom_str = R"(
        (define (domain synth-sym-uns)
          (:requirements :strips :typing :negative-preconditions)
          (:types tok - object)
          (:predicates (marked ?t - tok) (goal-f))
          (:action mark
            :parameters (?t - tok)
            :precondition (not (marked ?t))
            :effect (marked ?t)))
    )";
    const std::string uns_prob_str = R"(
        (define (problem p-uns) (:domain synth-sym-uns)
          (:objects t0 t1 t2 t3 - tok)
          (:init)
          (:goal (goal-f)))
    )";
    {
        const auto udom = parse_domain_str(uns_dom_str);
        const auto uprob = parse_problem_str(uns_prob_str);
        validate_semantics(udom, uprob);
        LiftedOptions opts;
        opts.run_agenda = false;
        opts.run_gbfs = true;
        opts.lifted_bfws = false;
        opts.v28_lifted = true;
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(udom, uprob, g, opts);
        REQ(res.status == SearchStatus::Unsolvable,
            "Finite unsolvable task with unused-object symmetry must exhaust canonical states cleanly");
    }

    std::cout << "[PASS] test_unused_object_symmetry_soundness\n";
}

// ============================================================================
// 3. Coupled Counter-Chain Batch Execution & Actionable Supply Priority
// ============================================================================
void test_counter_chain_batch_execution() {
    const std::string dom_str = R"(
        (define (domain synth-chain)
          (:requirements :strips :typing)
          (:types loc - object
                  depot market - loc
                  truck goods level - object)
          (:predicates
            (at ?t - truck ?p - loc)
            (conn ?a ?b - loc)
            (next ?l1 ?l2 - level)
            (on-sale ?g - goods ?m - market ?l - level)
            (ready ?g - goods ?m - market ?l - level)
            (loaded ?g - goods ?t - truck ?l - level)
            (stored ?g - goods ?l - level))
          (:action drive
            :parameters (?t - truck ?a ?b - loc)
            :precondition (and (at ?t ?a) (conn ?a ?b))
            :effect (and (not (at ?t ?a)) (at ?t ?b)))
          (:action buy
            :parameters (?t - truck ?g - goods ?m - market ?l1 ?l2 ?l3 ?l4 - level)
            :precondition (and (at ?t ?m) (on-sale ?g ?m ?l2) (ready ?g ?m ?l3)
                               (next ?l2 ?l1) (next ?l4 ?l3))
            :effect (and (not (on-sale ?g ?m ?l2)) (on-sale ?g ?m ?l1)
                         (not (ready ?g ?m ?l3)) (ready ?g ?m ?l4)))
          (:action load
            :parameters (?g - goods ?t - truck ?m - market ?l1 ?l2 ?l3 ?l4 - level)
            :precondition (and (at ?t ?m) (ready ?g ?m ?l2) (loaded ?g ?t ?l3)
                               (next ?l2 ?l1) (next ?l4 ?l3))
            :effect (and (not (ready ?g ?m ?l2)) (ready ?g ?m ?l1)
                         (not (loaded ?g ?t ?l3)) (loaded ?g ?t ?l4)))
          (:action unload
            :parameters (?g - goods ?t - truck ?d - depot ?l1 ?l2 ?l3 ?l4 - level)
            :precondition (and (at ?t ?d) (loaded ?g ?t ?l2) (stored ?g ?l3)
                               (next ?l2 ?l1) (next ?l4 ?l3))
            :effect (and (not (loaded ?g ?t ?l2)) (loaded ?g ?t ?l1)
                         (not (stored ?g ?l3)) (stored ?g ?l4))))
    )";

    // 25 markets: m0..m21 are EMPTY (level0), ONLY m22 (6 units) and m23 (8 units) have stock!
    // Goal: (stored g0 level10) — tests BOTH actionable supply priority AND exact non-overshoot batching!
    std::ostringstream ps;
    ps << "(define (problem p-chain) (:domain synth-chain)\n"
       << "  (:objects d0 - depot\n    ";
    for (int m = 0; m < 25; ++m) ps << "m" << m << " ";
    ps << "- market\n    tr0 - truck\n    g0 - goods\n    ";
    for (int l = 0; l <= 15; ++l) ps << "l" << l << " ";
    ps << "- level)\n  (:init\n    (at tr0 d0)\n    (loaded g0 tr0 l0)\n    (stored g0 l0)\n";
    for (int l = 1; l <= 15; ++l) ps << "    (next l" << l << " l" << (l - 1) << ")\n";
    for (int m = 0; m < 25; ++m) {
        ps << "    (conn d0 m" << m << ") (conn m" << m << " d0)\n";
        ps << "    (ready g0 m" << m << " l0)\n";
        int qty = (m == 22) ? 6 : ((m == 23) ? 8 : 0);
        ps << "    (on-sale g0 m" << m << " l" << qty << ")\n";
    }
    ps << "  )\n  (:goal (stored g0 l10)))\n";

    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(ps.str());
    validate_semantics(dom, prob);

    const auto st = inspect(dom, prob, true);
    REQ(st.cc_actions == 3, "buy, load, unload must all be detected as coupled counter-chain actions");
    REQ(st.cc_supply_preds >= 3, "on-sale, ready, loaded must be detected as consuming supply predicates");

    LiftedOptions opts_v28;
    opts_v28.v28_lifted = true;
    opts_v28.run_gbfs = false;
    ResourceGuard g28(10.0, fixture_memory_mb(2048));
    SearchResult r28 = run_lifted(dom, prob, g28, opts_v28);
    REQ(r28.status == SearchStatus::Solved, "v28 lifted_agenda must solve coupled counter-chain task");
    REQ(std::string_view(r28.phase) == "lifted_agenda", "Must solve directly in lifted_agenda");

    // Count drive steps: with batching, 2 markets (6 + 4 units = 10) take only 4 drives (2 round-trips)
    // instead of 20 drives (10 round-trips without batching)!
    int drives_v28 = 0;
    for (const auto& step : r28.plan) {
        if (step.find("(drive ") == 0) ++drives_v28;
    }
    REQ(drives_v28 <= 6, "Batched execution must collapse 10 unit round-trips into <= 3 round-trips (<= 6 drives)");
    REQ(r28.plan.size() <= 40ULL, "Batched plan for 10 units must be compact (<= 40 steps)");

    LiftedOptions opts_v27;
    opts_v27.v28_lifted = false;
    opts_v27.run_gbfs = false;
    ResourceGuard g27(10.0, fixture_memory_mb(2048));
    SearchResult r27 = run_lifted(dom, prob, g27, opts_v27);
    if (r27.status == SearchStatus::Solved) {
        REQ(r28.plan.size() < r27.plan.size(),
            "v28 counter-chain batching must produce strictly shorter plan than v27");
    }

    std::cout << "[PASS] test_counter_chain_batch_execution\n";
}

// ============================================================================
// 4. CE-Delete Reasonable Goal Ordering & Irreversible-CE Dead-End Filter
// ============================================================================
void test_ce_delete_goal_order_and_irreversible_prune() {
    const std::string dom_str = R"(
        (define (domain synth-cedel)
          (:requirements :strips :typing :negative-preconditions :conditional-effects)
          (:types agent loc - object)
          (:predicates
            (avail ?a - agent)
            (busy)
            (at-base ?a - agent)
            (at-loc ?a - agent ?l - loc)
            (finished ?a - agent)
            (has-sample ?l - loc)
            (precludes ?a1 ?a2 - agent)
            (entry ?l - loc)
            (adj ?l1 ?l2 - loc))
          (:action hire
            :parameters (?a1 - agent)
            :precondition (and (avail ?a1) (not (busy)))
            :effect (and (at-base ?a1)
                         (not (avail ?a1))
                         (busy)
                         (forall (?a2 - agent)
                           (when (precludes ?a1 ?a2) (not (avail ?a2))))))
          (:action enter
            :parameters (?a - agent ?l - loc)
            :precondition (and (at-base ?a) (entry ?l))
            :effect (and (not (at-base ?a)) (at-loc ?a ?l)))
          (:action move
            :parameters (?a - agent ?l1 ?l2 - loc)
            :precondition (and (at-loc ?a ?l1) (adj ?l1 ?l2))
            :effect (and (not (at-loc ?a ?l1)) (at-loc ?a ?l2)))
          (:action sample
            :parameters (?a - agent ?l - loc)
            :precondition (at-loc ?a ?l)
            :effect (has-sample ?l))
          (:action finish
            :parameters (?a - agent ?l - loc)
            :precondition (and (at-loc ?a ?l) (entry ?l))
            :effect (and (not (at-loc ?a ?l)) (finished ?a) (not (busy)))))
    )";

    // Chain: a0 precludes a1, a1 precludes a2! So mandatory order is a2 < a1 < a0,
    // and non-oneshot goal (has-sample l2) comes before oneshot-consuming goals.
    const std::string prob_str = R"(
        (define (problem p-cedel) (:domain synth-cedel)
          (:objects a0 a1 a2 - agent l0 l1 l2 - loc)
          (:init
            (avail a0) (avail a1) (avail a2)
            (precludes a0 a1) (precludes a1 a2)
            (entry l0) (adj l0 l1) (adj l1 l0) (adj l1 l2) (adj l2 l1))
          (:goal (and (finished a0) (finished a1) (finished a2) (has-sample l2))))
    )";

    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(prob_str);
    validate_semantics(dom, prob);

    const auto st = inspect(dom, prob, true);
    REQ(st.irrev_guards && st.oneshot_guards >= 3,
        "Irreversible no-adder guards must be built for avail(a0..a2) through self-moving at-loc slice");

    // Verify CE-delete reasonable goal ordering: a2 < a1 < a0, and has-sample before finished!
    {
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        bool used = false;
        std::vector<std::string> ord;
        REQ(detail::v28_test_reasonable_goal_order(dom, prob, g, true, used, ord),
            "v28_test_reasonable_goal_order must succeed");
        REQ(used && ord.size() == 4ULL, "Reasonable goal order must activate on precludes CE-delete DAG");
        auto pos_of = [&](const std::string& s) -> int {
            auto it = std::find(ord.begin(), ord.end(), s);
            return (it == ord.end()) ? -1 : static_cast<int>(it - ord.begin());
        };
        const int p_s = pos_of("(has-sample l2)");
        const int p_2 = pos_of("(finished a2)");
        const int p_1 = pos_of("(finished a1)");
        const int p_0 = pos_of("(finished a0)");
        REQ(p_s >= 0 && p_2 >= 0 && p_1 >= 0 && p_0 >= 0, "All 4 goals must be present");
        REQ(p_s < p_2, "Non-oneshot goal (has-sample l2) must precede oneshot-consuming goals");
        REQ(p_2 < p_1 && p_1 < p_0, "CE-delete precludes DAG must enforce finished(a2) < finished(a1) < finished(a0)");
    }

    // Verify irreversible dead-end filter soundness:
    // - Hiring a0 or a1 from init deletes avail(a1) or avail(a2) while neither is past hire -> DEAD END!
    // - Hiring a2 from init precludes nobody -> SAFE (not dead end)!
    {
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        bool de0 = false, de1 = false, de2 = false;
        REQ(detail::v28_test_irreversible_dead_end(dom, prob, g, "hire", {"a0"}, de0), "check hire a0");
        REQ(detail::v28_test_irreversible_dead_end(dom, prob, g, "hire", {"a1"}, de1), "check hire a1");
        REQ(detail::v28_test_irreversible_dead_end(dom, prob, g, "hire", {"a2"}, de2), "check hire a2");
        REQ(de0 && de1, "Hiring precluding agents a0/a1 prematurely must be flagged as sound dead end");
        REQ(!de2, "Hiring non-precluding agent a2 must NOT be flagged as dead end");
    }

    // Soundness check when intermediate slice holds: if a1 is ALREADY at (at-loc a1 l1),
    // deleting (avail a1) via (hire a0) MUST NOT be flagged as a dead end!
    const std::string prob_mid_str = R"(
        (define (problem p-cedel-mid) (:domain synth-cedel)
          (:objects a0 a1 - agent l0 l1 - loc)
          (:init
            (avail a0) (avail a1) (at-loc a1 l1)
            (precludes a0 a1)
            (entry l0) (adj l0 l1) (adj l1 l0))
          (:goal (and (finished a0) (finished a1))))
    )";
    {
        const auto pmid = parse_problem_str(prob_mid_str);
        validate_semantics(dom, pmid);
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        bool de0 = true;
        REQ(detail::v28_test_irreversible_dead_end(dom, pmid, g, "hire", {"a0"}, de0), "check mid hire a0");
        REQ(!de0, "When a1 already satisfies intermediate at-loc slice, deleting avail(a1) is NOT a dead end");
    }

    // End-to-end solve of p-cedel with v28_lifted=true!
    {
        LiftedOptions opts;
        opts.v28_lifted = true;
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Solved, "run_lifted must solve CE-delete precludes task");
    }

    std::cout << "[PASS] test_ce_delete_goal_order_and_irreversible_prune\n";
}

// ============================================================================
// 5. Single-Goal Windowed Relaxation, Subtype-Static Promotion & Free-Move Tiering
// ============================================================================
void test_windowed_subtype_static_and_free_move() {
    // Case A: Single goal whose sole achiever has 20 fluent preconditions (> 16) + subtype-static predicate!
    std::ostringstream ds;
    ds << "(define (domain synth-macro)\n"
       << "  (:requirements :strips :typing)\n"
       << "  (:types item val - object\n"
       << "          ro_item rw_item - item)\n"
       << "  (:predicates\n"
       << "    (has-val ?x - item ?v - val)\n"
       << "    (done))\n"
       << "  (:constants ";
    for (int i = 0; i < 20; ++i) ds << "rw" << i << " ";
    ds << "- rw_item ro0 - ro_item v0 v1 - val)\n"
       << "  (:action set-rw\n"
       << "    :parameters (?x - rw_item)\n"
       << "    :precondition (and (has-val ro0 v1) (has-val ?x v0))\n"
       << "    :effect (and (not (has-val ?x v0)) (has-val ?x v1)))\n"
       << "  (:action finish-all\n"
       << "    :parameters ()\n"
       << "    :precondition (and (has-val ro0 v1)";
    for (int i = 0; i < 20; ++i) ds << " (has-val rw" << i << " v1)";
    ds << ")\n    :effect (done)))\n";

    std::ostringstream ps;
    ps << "(define (problem p-macro) (:domain synth-macro)\n"
       << "  (:init (has-val ro0 v1)";
    for (int i = 0; i < 20; ++i) ps << " (has-val rw" << i << " v0)";
    ps << ")\n  (:goal (done)))\n";

    {
        const auto dom = parse_domain_str(ds.str());
        const auto prob = parse_problem_str(ps.str());
        validate_semantics(dom, prob);

        const auto st = inspect(dom, prob, true);
        REQ(st.subtype_static_preds >= 1,
            "has-val on ro_item (never modified on ro_item subtype) must be promoted to subtype-static");
        REQ(st.window_pres == 20,
            "Single-goal macro achiever with 20 fluent preconditions must populate 20 window pres");

        // Pure GBFS (agenda disabled) with DemandWindowed must solve cleanly!
        LiftedOptions opts;
        opts.run_agenda = false;
        opts.run_gbfs = true;
        opts.lifted_bfws = true;
        opts.v28_lifted = true;
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Solved,
            "Single-goal windowed relaxation must solve 20-precondition macro goal cleanly");
        REQ(res.plan.size() == 21ULL, "Exact plan length must be 20 set-rw + 1 finish-all = 21");
    }

    // Case B: Smart large-branch free-move destination detection & completeness
    const std::string fm_dom_str = R"(
        (define (domain synth-freemove)
          (:requirements :strips :typing)
          (:types agent place - object)
          (:predicates
            (at ?a - agent ?p - place)
            (next ?p1 ?p2 - place)
            (visited ?p - place))
          (:action hop
            :parameters (?a - agent ?from ?to - place)
            :precondition (at ?a ?from)
            :effect (and (not (at ?a ?from)) (at ?a ?to) (visited ?to))))
    )";
    std::ostringstream fm_ps;
    fm_ps << "(define (problem p-fm) (:domain synth-freemove)\n  (:objects ag0 - agent ";
    for (int i = 0; i < 30; ++i) fm_ps << "p" << i << " ";
    fm_ps << "- place)\n  (:init (at ag0 p0) ";
    for (int i = 0; i < 29; ++i) fm_ps << "(next p" << i << " p" << (i + 1) << ") ";
    fm_ps << ")\n  (:goal (and (visited p1) (visited p25))))\n";

    {
        const auto dom = parse_domain_str(fm_dom_str);
        const auto prob = parse_problem_str(fm_ps.str());
        validate_semantics(dom, prob);
        const auto st = inspect(dom, prob, true);
        REQ(st.free_move_acts == 1, "hop(?a, ?from, ?to) must be detected as a single_free_move action");

        LiftedOptions opts;
        opts.run_agenda = false;
        opts.run_gbfs = true;
        opts.v28_lifted = true;
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Solved, "2-pass free-move tiering must preserve completeness and solve");
    }

    std::cout << "[PASS] test_windowed_subtype_static_and_free_move\n";
}

// ============================================================================
// 6. Sound Lifted Monotonic-Depletion Sink-Trap Root Unsolvability Check
// ============================================================================
void test_lifted_unsolvability_soundness() {
    const std::string base_dom = R"(
        (define (domain synth-fuel)
          (:requirements :strips :typing)
          (:types fuel space loc movable - object
                  veh cargo - movable)
          (:predicates
            (at ?m - movable ?l - loc)
            (conn ?l1 ?l2 - loc)
            (has-fuel ?l - loc ?f - fuel)
            (fnext ?f1 ?f2 - fuel)
            (in ?c - cargo ?v - veh)
            (has-space ?v - veh ?s - space)
            (snext ?s1 ?s2 - space))
          (:action move
            :parameters (?v - veh ?l1 ?l2 - loc ?f1 ?f2 - fuel)
            :precondition (and (at ?v ?l1) (conn ?l1 ?l2) (has-fuel ?l1 ?f1) (fnext ?f2 ?f1))
            :effect (and (not (at ?v ?l1)) (at ?v ?l2)
                         (not (has-fuel ?l1 ?f1)) (has-fuel ?l1 ?f2)))
          (:action load
            :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - space)
            :precondition (and (at ?c ?l) (at ?v ?l) (has-space ?v ?s1) (snext ?s2 ?s1))
            :effect (and (not (at ?c ?l)) (in ?c ?v)
                         (not (has-space ?v ?s1)) (has-space ?v ?s2)))
          (:action unload
            :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - space)
            :precondition (and (in ?c ?v) (at ?v ?l) (has-space ?v ?s1) (snext ?s1 ?s2))
            :effect (and (not (in ?c ?v)) (at ?c ?l)
                         (not (has-space ?v ?s1)) (has-space ?v ?s2))))
    )";

    // Case A: TRUE UNSOLVABLE — cargo c0 starts at l0 where fuel == f0 (dead sink), goal is (at c0 l2).
    // Vehicle v0 can drive INTO l0 from l1, load c0, but can NEVER leave l0!
    const std::string prob_uns = R"(
        (define (problem p-trap) (:domain synth-fuel)
          (:objects l0 l1 l2 - loc v0 - veh c0 - cargo f0 f1 f2 - fuel s0 s1 - space)
          (:init
            (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1)
            (fnext f0 f1) (fnext f1 f2)
            (snext s0 s1)
            (has-fuel l0 f0) (has-fuel l1 f2) (has-fuel l2 f2)
            (at v0 l1) (has-space v0 s1) (at c0 l0))
          (:goal (at c0 l2)))
    )";
    {
        const auto dom = parse_domain_str(base_dom);
        const auto prob = parse_problem_str(prob_uns);
        validate_semantics(dom, prob);

        const auto st_on = inspect(dom, prob, true);
        const auto st_off = inspect(dom, prob, false);
        REQ(st_on.trivially_unsolvable, "Monotonic-depletion sink-trap must prove p-trap unsolvable at root");
        REQ(!st_off.trivially_unsolvable, "v28_lifted=false must not fire v28 unsolvability check");

        LiftedOptions opts;
        opts.v28_lifted = true;
        ResourceGuard g(5.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Unsolvable && res.expanded == 0ULL,
            "run_lifted must immediately prove p-trap Unsolvable at root");
    }

    // Case B: SOLVABLE — cargo starts at l1 (fuel f2) with goal AT zero-fuel destination l0!
    // Vehicle can drive INTO l0 and unload c0 there without ever leaving l0!
    const std::string prob_into_zero = R"(
        (define (problem p-into-zero) (:domain synth-fuel)
          (:objects l0 l1 - loc v0 - veh c0 - cargo f0 f1 f2 - fuel s0 s1 - space)
          (:init
            (conn l0 l1) (conn l1 l0)
            (fnext f0 f1) (fnext f1 f2)
            (snext s0 s1)
            (has-fuel l0 f0) (has-fuel l1 f2)
            (at v0 l1) (has-space v0 s1) (at c0 l1))
          (:goal (at c0 l0)))
    )";
    {
        const auto dom = parse_domain_str(base_dom);
        const auto prob = parse_problem_str(prob_into_zero);
        validate_semantics(dom, prob);
        const auto st = inspect(dom, prob, true);
        REQ(!st.trivially_unsolvable, "Cargo moving INTO a zero-fuel sink is SOLVABLE — never false Unsolvable!");
        LiftedOptions opts;
        opts.v28_lifted = true;
        ResourceGuard g(5.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Solved, "p-into-zero must solve cleanly");
    }

    // Case C: SOLVABLE — domain WITH fuel donation (mprime-like) breaks monotonic depletion!
    const std::string donate_dom = R"(
        (define (domain synth-mprime)
          (:requirements :strips :typing)
          (:types fuel space loc movable - object
                  veh cargo - movable)
          (:predicates
            (at ?m - movable ?l - loc)
            (conn ?l1 ?l2 - loc)
            (has-fuel ?l - loc ?f - fuel)
            (fnext ?f1 ?f2 - fuel)
            (in ?c - cargo ?v - veh)
            (has-space ?v - veh ?s - space)
            (snext ?s1 ?s2 - space))
          (:action move
            :parameters (?v - veh ?l1 ?l2 - loc ?f1 ?f2 - fuel)
            :precondition (and (at ?v ?l1) (conn ?l1 ?l2) (has-fuel ?l1 ?f1) (fnext ?f2 ?f1))
            :effect (and (not (at ?v ?l1)) (at ?v ?l2)
                         (not (has-fuel ?l1 ?f1)) (has-fuel ?l1 ?f2)))
          (:action donate
            :parameters (?l1 ?l2 - loc ?f1 ?f2 ?g1 ?g2 - fuel)
            :precondition (and (has-fuel ?l1 ?f1) (fnext ?f2 ?f1) (has-fuel ?l2 ?g1) (fnext ?g1 ?g2))
            :effect (and (not (has-fuel ?l1 ?f1)) (has-fuel ?l1 ?f2)
                         (not (has-fuel ?l2 ?g1)) (has-fuel ?l2 ?g2)))
          (:action load
            :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - space)
            :precondition (and (at ?c ?l) (at ?v ?l) (has-space ?v ?s1) (snext ?s2 ?s1))
            :effect (and (not (at ?c ?l)) (in ?c ?v)
                         (not (has-space ?v ?s1)) (has-space ?v ?s2)))
          (:action unload
            :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - space)
            :precondition (and (in ?c ?v) (at ?v ?l) (has-space ?v ?s1) (snext ?s1 ?s2))
            :effect (and (not (in ?c ?v)) (at ?c ?l)
                         (not (has-space ?v ?s1)) (has-space ?v ?s2))))
    )";
    {
        const auto dom = parse_domain_str(donate_dom);
        const auto prob = parse_problem_str(
            std::string(prob_uns).replace(prob_uns.find("synth-fuel"), 10, "synth-mprime"));
        validate_semantics(dom, prob);
        const auto st = inspect(dom, prob, true);
        REQ(!st.trivially_unsolvable, "Domain with donate/refuel action MUST NOT be flagged unsolvable!");
        LiftedOptions opts;
        opts.v28_lifted = true;
        ResourceGuard g(5.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Solved, "Donate task must solve cleanly");
    }

    // Case D: SOLVABLE — cyclic fnext graph is NOT a DAG, so fuel is not strictly decreasing!
    const std::string prob_cyclic = R"(
        (define (problem p-cyc) (:domain synth-fuel)
          (:objects l0 l1 - loc v0 - veh c0 - cargo f0 f1 - fuel s0 s1 - space)
          (:init
            (conn l0 l1) (conn l1 l0)
            (fnext f0 f1) (fnext f1 f0)
            (snext s0 s1)
            (has-fuel l0 f0) (has-fuel l1 f1)
            (at v0 l0) (has-space v0 s1) (at c0 l0))
          (:goal (at c0 l1)))
    )";
    {
        const auto dom = parse_domain_str(base_dom);
        const auto prob = parse_problem_str(prob_cyclic);
        validate_semantics(dom, prob);
        const auto st = inspect(dom, prob, true);
        REQ(!st.trivially_unsolvable, "Cyclic static relation is NOT a DAG — must never prove Unsolvable!");
        LiftedOptions opts;
        opts.v28_lifted = true;
        ResourceGuard g(5.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Solved, "Cyclic fuel task must solve cleanly");
    }

    // Case E: Non-STRIPS (negative precondition) must bypass Section 10f completely!
    const std::string neg_dom = R"(
        (define (domain synth-neg-bypass)
          (:requirements :strips :typing :negative-preconditions)
          (:types loc - object)
          (:predicates (flag ?l - loc) (done))
          (:action noop-act
            :parameters (?l - loc)
            :precondition (not (flag ?l))
            :effect (done)))
    )";
    const std::string neg_prob = R"(
        (define (problem p-neg) (:domain synth-neg-bypass)
          (:objects l0 - loc)
          (:init (flag l0))
          (:goal (done)))
    )";
    {
        const auto dom = parse_domain_str(neg_dom);
        const auto prob = parse_problem_str(neg_prob);
        validate_semantics(dom, prob);
        const auto st = inspect(dom, prob, true);
        REQ(!st.trivially_unsolvable,
            "Domains with negative preconditions must bypass pure-STRIPS Section 10f root unsolvability");
    }

    std::cout << "[PASS] test_lifted_unsolvability_soundness\n";
}

// ============================================================================
// 7. --no-v28-lifted-sym Gating Parity Check
// ============================================================================
void test_v28_disabled_parity() {
    const std::string dom_str = R"(
        (define (domain synth-gate)
          (:requirements :strips :typing)
          (:types loc tok - object)
          (:predicates (edge ?a ?b - loc) (built ?t - tok ?a ?b - loc) (at ?l - loc))
          (:action build
            :parameters (?t - tok ?a ?b - loc)
            :precondition (edge ?a ?b)
            :effect (built ?t ?a ?b))
          (:action go
            :parameters (?t - tok ?a ?b - loc)
            :precondition (and (at ?a) (built ?t ?a ?b))
            :effect (and (not (at ?a)) (at ?b))))
    )";
    const std::string prob_str = R"(
        (define (problem p-gate) (:domain synth-gate)
          (:objects l0 l1 l2 - loc t0 t1 t2 - tok)
          (:init (edge l0 l1) (edge l1 l2) (at l0))
          (:goal (at l2)))
    )";
    const auto dom = parse_domain_str(dom_str);
    const auto prob = parse_problem_str(prob_str);
    validate_semantics(dom, prob);

    const auto st_off = inspect(dom, prob, false);
    REQ(st_off.derived_rels == 0, "v28=false: derived_rels must be 0");
    REQ(st_off.sym_classes == 0, "v28=false: sym_classes must be 0");
    REQ(st_off.cc_actions == 0, "v28=false: cc_actions must be 0");
    REQ(st_off.cc_supply_preds == 0, "v28=false: cc_supply_preds must be 0");
    REQ(!st_off.irrev_guards, "v28=false: irrev_guards must be false");
    REQ(st_off.window_pres == 0, "v28=false: window_pres must be 0");
    REQ(st_off.free_move_acts == 0, "v28=false: free_move_acts must be 0");
    REQ(st_off.subtype_static_preds == 0, "v28=false: subtype_static_preds must be 0");
    REQ(!st_off.trivially_unsolvable, "v28=false: trivially_unsolvable must be false");

    // Also test try_lifted_agenda with v28_lifted=true vs false
    {
        ResourceGuard g1(5.0, fixture_memory_mb(2048));
        SearchResult r1;
        REQ(try_lifted_agenda(dom, prob, g1, 3.0, r1, false, true, true, 0.0, true, true, true, true,
                              true, true, 0.0, true),
            "try_lifted_agenda with v28_lifted=true must solve p-gate");
        ResourceGuard g2(5.0, fixture_memory_mb(2048));
        SearchResult r2;
        REQ(try_lifted_agenda(dom, prob, g2, 3.0, r2, false, true, true, 0.0, true, true, true, true,
                              true, true, 0.0, false),
            "try_lifted_agenda with v28_lifted=false must solve p-gate");
    }

    std::cout << "[PASS] test_v28_disabled_parity\n";
}

// ============================================================================
// 8. Regression Tests: Shared Consumed One-Shot Ordering & Priority-3 MRV Tier
// ============================================================================
void test_regression_shared_oneshot_and_mrv_tier() {
    // Case A: Upstream direct producer goals and downstream multi-hop goals sharing the same
    // consumed one-shot precondition (unused ?x) must NEVER emit reverse/cycle edges
    // (downstream -> upstream). Upstream goals must remain ordered strictly before downstream!
    const std::string craft_dom = R"(
        (define (domain synth-craft-oneshot)
          (:requirements :strips :typing)
          (:types stock item mat col - object)
          (:predicates
            (unused ?x - item)
            (ready ?x - item)
            (has-mat ?x - item ?m - mat)
            (raw ?x - item)
            (painted ?x - item ?c - col)
            (stock-mat ?s - stock ?m - mat)
            (stock-avail ?s - stock))
          (:action cut-a
            :parameters (?s - stock ?x - item ?m - mat)
            :precondition (and (unused ?x) (stock-avail ?s) (stock-mat ?s ?m))
            :effect (and (not (unused ?x)) (not (stock-avail ?s))
                         (ready ?x) (has-mat ?x ?m) (raw ?x)))
          (:action cut-b
            :parameters (?s - stock ?x - item ?m - mat)
            :precondition (and (unused ?x) (stock-avail ?s) (stock-mat ?s ?m))
            :effect (and (not (unused ?x)) (not (stock-avail ?s))
                         (ready ?x) (has-mat ?x ?m) (raw ?x)))
          (:action paint-a
            :parameters (?x - item ?c - col)
            :precondition (and (ready ?x) (raw ?x))
            :effect (and (not (raw ?x)) (painted ?x ?c)))
          (:action paint-b
            :parameters (?x - item ?c - col)
            :precondition (and (ready ?x) (raw ?x))
            :effect (and (not (raw ?x)) (painted ?x ?c))))
    )";
    // Goals intentionally list downstream (painted ...) BEFORE upstream (has-mat ...)
    // so if a spurious reverse edge (painted -> has-mat) creates a symmetric 2-cycle,
    // tie-breaking puts painted first; only the cycle-free DAG orders has-mat before painted!
    const std::string craft_prob = R"(
        (define (problem p-craft) (:domain synth-craft-oneshot)
          (:objects s0 s1 s2 s3 - stock x0 x1 - item m0 m1 - mat c0 c1 - col)
          (:init
            (unused x0) (unused x1)
            (stock-avail s0) (stock-mat s0 m0)
            (stock-avail s1) (stock-mat s1 m1)
            (stock-avail s2) (stock-mat s2 m0)
            (stock-avail s3) (stock-mat s3 m1))
          (:goal (and
            (painted x0 c0) (has-mat x0 m1)
            (painted x1 c1) (has-mat x1 m1))))
    )";
    {
        const auto dom = parse_domain_str(craft_dom);
        const auto prob = parse_problem_str(craft_prob);
        validate_semantics(dom, prob);

        ResourceGuard g1(5.0, fixture_memory_mb(2048));
        bool used = false;
        std::vector<std::string> ord;
        REQ(detail::v28_test_reasonable_goal_order(dom, prob, g1, true, used, ord),
            "v28_test_reasonable_goal_order must succeed on shared-oneshot crafting task");
        REQ(used && ord.size() == 4ULL, "Goal ordering must activate on shared-oneshot crafting task");
        auto pos_of = [&](const std::string& s) -> int {
            auto it = std::find(ord.begin(), ord.end(), s);
            return (it == ord.end()) ? -1 : static_cast<int>(it - ord.begin());
        };
        REQ(pos_of("(has-mat x0 m1)") < pos_of("(painted x0 c0)"),
            "Upstream (has-mat x0 m1) must precede downstream (painted x0 c0) without reverse cycles");
        REQ(pos_of("(has-mat x1 m1)") < pos_of("(painted x1 c1)"),
            "Upstream (has-mat x1 m1) must precede downstream (painted x1 c1) without reverse cycles");

        LiftedOptions opts;
        opts.v28_lifted = true;
        opts.run_gbfs = false;
        ResourceGuard g2(5.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob, g2, opts);
        REQ(res.status == SearchStatus::Solved,
            "v28 lifted_agenda must solve shared-oneshot crafting task cleanly");
    }

    // Case B: Priority-3 MRV must NOT override small-domain fluent variables (agents) with
    // larger-domain bound-fluent variables (nodes) after flu_anchors have already been tried.
    const std::string relay_dom = R"(
        (define (domain synth-relay-mrv)
          (:requirements :strips :typing :equality)
          (:types car kit ag team node - object)
          (:predicates
            (at-kit ?k - kit ?n - node)
            (at-ag ?a - ag ?n - node)
            (at-car ?c - car ?n - node)
            (pair ?t - team ?a1 ?a2 - ag)
            (open ?k - kit)
            (closed ?k - kit)
            (done ?t - team ?n - node)
            (step ?n1 ?n2 - node))
          (:action pack
            :parameters (?a - ag ?n - node ?k - kit)
            :precondition (and (at-ag ?a ?n) (at-kit ?k ?n) (open ?k))
            :effect (and (closed ?k) (not (open ?k))))
          (:action unpack
            :parameters (?a - ag ?n - node ?k - kit)
            :precondition (and (at-ag ?a ?n) (at-kit ?k ?n) (closed ?k))
            :effect (and (open ?k) (not (closed ?k))))
          (:action drive
            :parameters (?a - ag ?n1 ?n2 - node ?c - car)
            :precondition (and (at-ag ?a ?n1) (at-car ?c ?n1))
            :effect (and (at-ag ?a ?n2) (not (at-ag ?a ?n1))
                         (at-car ?c ?n2) (not (at-car ?c ?n1))))
          (:action drive-pair
            :parameters (?a1 - ag ?n1 ?n2 - node ?c - car ?a2 - ag)
            :precondition (and (at-ag ?a1 ?n1) (at-car ?c ?n1) (at-ag ?a2 ?n1) (not (= ?a1 ?a2)))
            :effect (and (at-ag ?a1 ?n2) (not (at-ag ?a1 ?n1))
                         (at-car ?c ?n2) (not (at-car ?c ?n1))
                         (at-ag ?a2 ?n2) (not (at-ag ?a2 ?n1))))
          (:action drive-kit
            :parameters (?a - ag ?n1 ?n2 - node ?c - car ?k - kit)
            :precondition (and (at-ag ?a ?n1) (at-car ?c ?n1) (at-kit ?k ?n1) (closed ?k))
            :effect (and (at-ag ?a ?n2) (not (at-ag ?a ?n1))
                         (at-car ?c ?n2) (not (at-car ?c ?n1))
                         (at-kit ?k ?n2) (not (at-kit ?k ?n1))))
          (:action drive-kit-pair
            :parameters (?a1 - ag ?n1 ?n2 - node ?c - car ?k - kit ?a2 - ag)
            :precondition (and (at-ag ?a1 ?n1) (at-car ?c ?n1) (at-kit ?k ?n1) (closed ?k)
                               (at-ag ?a2 ?n1) (not (= ?a1 ?a2)))
            :effect (and (at-ag ?a1 ?n2) (not (at-ag ?a1 ?n1))
                         (at-car ?c ?n2) (not (at-car ?c ?n1))
                         (at-kit ?k ?n2) (not (at-kit ?k ?n1))
                         (at-ag ?a2 ?n2) (not (at-ag ?a2 ?n1))))
          (:action advance
            :parameters (?k - kit ?to - node ?a1 - ag ?from - node ?a2 - ag ?t - team)
            :precondition (and (at-kit ?k ?to) (open ?k) (at-ag ?a1 ?from) (step ?from ?to)
                               (at-ag ?a2 ?from) (not (= ?a1 ?a2)) (done ?t ?from) (pair ?t ?a1 ?a2))
            :effect (and (at-ag ?a1 ?to) (not (at-ag ?a1 ?from))
                         (at-ag ?a2 ?to) (not (at-ag ?a2 ?from))
                         (done ?t ?to) (not (done ?t ?from)))))
    )";
    std::ostringstream rps;
    rps << "(define (problem p-relay) (:domain synth-relay-mrv)\n  (:objects\n    ";
    for (int i = 0; i < 8; ++i) rps << "c" << i << " ";
    rps << "- car\n    k0 k1 - kit\n    t0 t1 - team\n    a0 a1 a2 a3 - ag\n    ";
    for (int i = 0; i <= 12; ++i) rps << "n" << i << " ";
    rps << "- node)\n  (:init\n"
        << "    (pair t0 a0 a1) (at-ag a0 n0) (at-ag a1 n0) (done t0 n0) (at-kit k0 n0) (open k0)\n"
        << "    (pair t1 a2 a3) (at-ag a2 n0) (at-ag a3 n0) (done t1 n0) (at-kit k1 n0) (open k1)\n";
    for (int i = 0; i < 8; ++i) rps << "    (at-car c" << i << " n0)\n";
    for (int i = 0; i < 12; ++i) rps << "    (step n" << i << " n" << (i + 1) << ")\n";
    rps << "  )\n  (:goal (and (done t0 n12) (done t1 n12))))\n";
    {
        const auto dom = parse_domain_str(relay_dom);
        const auto prob = parse_problem_str(rps.str());
        validate_semantics(dom, prob);
        LiftedOptions opts;
        opts.v28_lifted = true;
        opts.run_gbfs = false;
        ResourceGuard g(10.0, fixture_memory_mb(2048));
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Solved,
            "v28 lifted_agenda must solve multi-step relay task without MRV starvation");
        REQ(std::string_view(res.phase) == "lifted_agenda",
            "Relay task must solve directly in lifted_agenda");
    }

    std::cout << "[PASS] test_regression_shared_oneshot_and_mrv_tier\n";
}

} // namespace

int main() {
    test_derived_static_projection();
    test_unused_object_symmetry_soundness();
    test_counter_chain_batch_execution();
    test_ce_delete_goal_order_and_irreversible_prune();
    test_windowed_subtype_static_and_free_move();
    test_lifted_unsolvability_soundness();
    test_v28_disabled_parity();
    test_regression_shared_oneshot_and_mrv_tier();
    std::cout << "ALL v0.28 LIFTED PILLAR 5 TESTS PASSED!\n";
    return 0;
}
