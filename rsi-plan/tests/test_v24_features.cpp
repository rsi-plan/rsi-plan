#include "acyclic_deadends.hpp"
#include "bfws.hpp"
#include "continuation.hpp"
#include "fast_axioms.hpp"
#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "heuristic.hpp"
#include "landmarks.hpp"
#include "lifted.hpp"
#include "parser.hpp"
#include "potential_deadends.hpp"
#include "red_black.hpp"
#include "resource_guard.hpp"
#include "restart.hpp"
#include "search.hpp"
#include "successor_generator.hpp"
#include "task.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

using namespace autoplan;

namespace {

void require(bool cond, const char* msg, int line) {
    if (!cond) {
        std::cerr << "FAIL at line " << line << ": " << msg << "\n";
        std::exit(1);
    }
}
#define REQ(cond, msg) require((cond), (msg), __LINE__)

Task parse_and_ground(const std::string& dom_str,
                      const std::string& prob_str,
                      ResourceGuard& guard,
                      bool v22_bwd = false,
                      bool v23_gate = true,
                      bool v24_axioms = true,
                      bool v24_ground_opt = true) {
    auto dom = parse_domain_str(dom_str);
    auto prob = parse_problem_str(prob_str);
    return ground_task(dom, prob, guard, true, v22_bwd, v23_gate, v24_axioms, v24_ground_opt);
}

int find_fact_id(const Task& task, const std::string& name) {
    for (int f = 0; f < task.num_facts; ++f) {
        if (task.fact_names[static_cast<std::size_t>(f)] == name) {
            return f;
        }
    }
    return -1;
}

int find_op_by_prefix(const Task& task, const std::string& prefix) {
    for (std::size_t i = 0; i < task.operators.size(); ++i) {
        const std::string_view nm = task.op_name(static_cast<int>(i));
        if (nm.size() >= prefix.size() && nm.substr(0, prefix.size()) == prefix) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void apply_op_by_prefix(const Task& task, WorkingState& ws, const std::string& prefix) {
    const int oid = find_op_by_prefix(task, prefix);
    REQ(oid >= 0, "expected operator must exist");
    const GroundOperator& op = task.operators[static_cast<std::size_t>(oid)];
    REQ(task.is_applicable(op, ws), "expected operator must be applicable");
    WorkingState nxt(task.num_facts);
    std::vector<int> fired;
    task.apply(op, ws, nxt, fired);
    if (task.has_axioms()) {
        task.evaluate_axioms(nxt);
    }
    ws.words.swap(nxt.words);
}

std::size_t total_ground_axioms(const Task& task) {
    std::size_t total = 0;
    for (const auto& s : task.strata_axioms) total += s.size();
    return total;
}

// ============================================================================
// Pillar 1 (v24_axioms):
//   1a. Auxiliary derived-predicate factoring of large (exists ...) Or and
//       shared (forall ... (not ...)) derived preconditions.
//   1b. Ground axiom deduplication & subsumption elimination + minimum-layer
//       stratification (preserving exact evaluate_axioms & FastAxiomEvaluator).
//   1c. Forced-prefix re-rooting + lm-only recursive-axiom probe soundness.
// ============================================================================
void test_v24_p1_aux_axiom_factoring() {
    const std::string dom_str = R"(
        (define (domain aux-factor)
          (:requirements :typing :adl :derived-predicates)
          (:types item step)
          (:predicates
            (dirty ?b - item)
            (affected ?b - item)
            (alerted)
            (step-done ?s - step))
          (:derived (affected ?b - item)
            (dirty ?b))
          (:action raise-alert :parameters ()
            :precondition (and (not (alerted))
                               (exists (?b - item) (affected ?b)))
            :effect (alerted))
          (:action clean :parameters (?b - item)
            :precondition (and (alerted) (dirty ?b))
            :effect (not (dirty ?b)))
          (:action run-step :parameters (?s - step)
            :precondition (and (alerted)
                               (forall (?b - item) (not (affected ?b))))
            :effect (step-done ?s)))
    )";
    const std::string prob_str = R"(
        (define (problem p-aux)
          (:domain aux-factor)
          (:objects b1 b2 b3 b4 - item
                    s1 s2 s3 s4 - step)
          (:init (dirty b1) (dirty b2) (dirty b3) (dirty b4))
          (:goal (and (step-done s1) (step-done s2) (step-done s3) (step-done s4))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task t_off = parse_and_ground(dom_str, prob_str, guard, false, true, /*v24_axioms=*/false, true);
    Task t_on = parse_and_ground(dom_str, prob_str, guard, false, true, /*v24_axioms=*/true, true);

    const int alert_off = find_op_by_prefix(t_off, "raise-alert");
    const int alert_on = find_op_by_prefix(t_on, "raise-alert");
    REQ(alert_off >= 0 && alert_on >= 0, "raise-alert must be grounded in both tasks");
    REQ(t_off.operators[static_cast<std::size_t>(alert_off)].extra_cond >= 0,
        "without v24_axioms, 4-way exists Or remains in extra_cond");
    REQ(t_on.operators[static_cast<std::size_t>(alert_on)].extra_cond < 0,
        "with v24_axioms, large exists Or must be factored into aux derived fact (extra_cond < 0)");

    int steps_checked = 0;
    for (const auto& s : {"run-step s1", "run-step s2", "run-step s3", "run-step s4"}) {
        const int ioff = find_op_by_prefix(t_off, s);
        const int ion = find_op_by_prefix(t_on, s);
        REQ(ioff >= 0 && ion >= 0, "run-step ops must be grounded");
        REQ(t_off.operators[static_cast<std::size_t>(ioff)].neg_pre.size() == 4ULL,
            "without v24_axioms, forall not affected expands to 4 neg_pre entries");
        REQ(t_on.operators[static_cast<std::size_t>(ion)].neg_pre.size() == 1ULL,
            "with v24_axioms, shared derived neg_pre set must factor down to 1 aux neg_pre");
        ++steps_checked;
    }
    REQ(steps_checked == 4, "all 4 run-step operators checked");

    ProbeOptions probes;
    probes.agenda = false;
    probes.v24_axioms = true;
    SearchResult res_on = run_gbfs(t_on, guard, true, true, probes);
    REQ(res_on.status == SearchStatus::Solved, "factored aux-axiom task must solve");
    REQ(verify_grounded_plan(t_on, res_on), "plan must verify on factored task");
    REQ(verify_grounded_plan(t_off, res_on), "plan from factored task must verify identically on unfactored task");

    probes.v24_axioms = false;
    SearchResult res_off = run_gbfs(t_off, guard, true, true, probes);
    REQ(res_off.status == SearchStatus::Solved, "unfactored aux-axiom task must solve");
    REQ(verify_grounded_plan(t_off, res_off), "unfactored plan must verify");
    REQ(res_on.plan.size() == res_off.plan.size() && std::abs(res_on.plan_cost - res_off.plan_cost) < 1e-6,
        "factored and unfactored tasks must yield identical plan length and cost (9 actions)");
}

void test_v24_p1_axiom_simplify_and_min_layer() {
    // 4 acyclic positive derived predicates:
    //   d1 <- a (with duplicate + subsumed rule a & b) and parallel d1b <- b (both layer 0),
    //   d2 <- d1 & d1b (layer 1), d3 <- d2 (layer 2), over 7 objects (28 surviving axioms > 16).
    const std::string dom_str = R"(
        (define (domain ax-min-layer)
          (:requirements :strips :derived-predicates :negative-preconditions)
          (:predicates (a ?x) (b ?x) (d1 ?x) (d1b ?x) (d2 ?x) (d3 ?x) (done ?x))
          (:derived (d1 ?x) (a ?x))
          (:derived (d1 ?x) (a ?x))
          (:derived (d1 ?x) (and (a ?x) (b ?x)))
          (:derived (d1b ?x) (b ?x))
          (:derived (d2 ?x) (and (d1 ?x) (d1b ?x)))
          (:derived (d3 ?x) (d2 ?x))
          (:action set-a :parameters (?x)
            :precondition (not (a ?x))
            :effect (a ?x))
          (:action clr-a :parameters (?x)
            :precondition (a ?x)
            :effect (not (a ?x)))
          (:action set-b :parameters (?x)
            :precondition (not (b ?x))
            :effect (b ?x))
          (:action clr-b :parameters (?x)
            :precondition (b ?x)
            :effect (not (b ?x)))
          (:action finish :parameters (?x)
            :precondition (d3 ?x)
            :effect (done ?x)))
    )";
    const std::string prob_str = R"(
        (define (problem p-min-layer)
          (:domain ax-min-layer)
          (:objects o1 o2 o3 o4 o5 o6 o7)
          (:init (a o1) (b o1) (b o2) (a o3))
          (:goal (and (done o1) (done o2) (done o3) (done o4) (done o5) (done o6) (done o7))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task t_off = parse_and_ground(dom_str, prob_str, guard, false, true, /*v24_axioms=*/false, true);
    Task t_on = parse_and_ground(dom_str, prob_str, guard, false, true, /*v24_axioms=*/true, true);

    REQ(t_off.strata_axioms.size() == 4ULL,
        "without v24_axioms, 4 derived predicates occupy 4 separate strata");
    REQ(t_on.strata_axioms.size() == 3ULL,
        "with v24_axioms, parallel layer-0 predicates merge into 3 DAG-minimal strata");
    for (std::size_t s = 0; s < t_on.stratum_is_recursive.size(); ++s) {
        REQ(!t_on.stratum_is_recursive[s],
            "acyclic positive strata must never be marked recursive");
    }
    REQ(total_ground_axioms(t_on) == 28ULL,
        "dedup + subsumption must retain exactly 4 * 7 = 28 minimal ground axioms");
    REQ(total_ground_axioms(t_on) < total_ground_axioms(t_off),
        "redundant duplicate and subsumed rules must be dropped");

    FastAxiomEvaluator fast_on(t_on, true);
    FastAxiomEvaluator fast_off(t_off, true);
    REQ(fast_on.is_active() && fast_on.is_incremental_enabled(),
        "FastAxiomEvaluator incremental evaluation must be active on restratified axioms");

    // Map shared derived fact names between t_off and t_on for exact semantic equivalence checks.
    auto check_equiv = [&](const WorkingState& base_on,
                           const WorkingState* parent_on,
                           const std::vector<int>& changed_on) {
        WorkingState ref_on = base_on;
        t_on.evaluate_axioms(ref_on);

        WorkingState full_fast_on = base_on;
        fast_on.evaluate(full_fast_on);
        REQ(full_fast_on == ref_on, "FastAxiomEvaluator::evaluate must match Task::evaluate_axioms");

        if (parent_on != nullptr) {
            WorkingState inc_fast_on = base_on;
            for (int f = t_on.num_base_facts; f < t_on.num_facts; ++f) {
                if (parent_on->test(f)) inc_fast_on.set(f);
                else inc_fast_on.clear(f);
            }
            fast_on.evaluate_incremental(*parent_on, inc_fast_on, changed_on);
            REQ(inc_fast_on == ref_on,
                "FastAxiomEvaluator::evaluate_incremental must match Task::evaluate_axioms");
        }

        // Mirror base facts into t_off by fact name and compare all derived facts by name.
        WorkingState ws_off(t_off.num_facts);
        for (int f = 0; f < t_on.num_base_facts; ++f) {
            if (base_on.test(f)) {
                const int fo = find_fact_id(t_off, t_on.fact_names[static_cast<std::size_t>(f)]);
                REQ(fo >= 0, "base fact must exist in t_off");
                ws_off.set(fo);
            }
        }
        WorkingState fast_ws_off = ws_off;
        t_off.evaluate_axioms(ws_off);
        fast_off.evaluate(fast_ws_off);
        REQ(fast_ws_off == ws_off, "t_off FastAxiomEvaluator must match t_off Task::evaluate_axioms");

        for (int f = t_on.num_base_facts; f < t_on.num_facts; ++f) {
            const int fo = find_fact_id(t_off, t_on.fact_names[static_cast<std::size_t>(f)]);
            REQ(fo >= 0, "derived fact must exist in t_off");
            REQ(ref_on.test(f) == ws_off.test(fo),
                "merged/subsumed axiom evaluation must match original multi-stratum evaluation");
        }
    };

    WorkingState cur = t_on.initial_state;
    t_on.evaluate_axioms(cur);
    check_equiv(cur, nullptr, {});

    // Toggle base facts a/b across several objects and verify full + incremental DRed agreement.
    const std::vector<std::pair<std::string, bool>> flips = {
        {"(a o2)", true},
        {"(b o1)", false},
        {"(a o1)", false},
        {"(a o5)", true},
        {"(a o3)", false},
        {"(a o1)", true},
    };
    for (const auto& [fname, val] : flips) {
        const int fid = find_fact_id(t_on, fname);
        REQ(fid >= 0 && fid < t_on.num_base_facts, "base fact must exist");
        WorkingState parent = cur;
        WorkingState next = cur;
        if (val) next.set(fid);
        else next.clear(fid);
        check_equiv(next, &parent, {fid});
        t_on.evaluate_axioms(next);
        cur = next;
    }
}

void test_v24_p1_forced_prefix_and_lm_only_recursive() {
    const std::string dom_str = R"(
        (define (domain rec-ax-v24)
          (:requirements :strips :negative-preconditions :action-costs :derived-predicates)
          (:predicates
            (s0) (s1) (ready)
            (at ?x) (node ?x) (open ?x) (link ?x ?y)
            (reach ?x) (done))
          (:functions (total-cost))
          (:derived (reach ?x) (and (at ?x) (open ?x)))
          (:derived (reach ?y) (exists (?x) (and (reach ?x) (link ?x ?y) (open ?y))))
          (:action p1 :parameters ()
            :precondition (s0)
            :effect (and (not (s0)) (s1) (increase (total-cost) 3)))
          (:action p2 :parameters ()
            :precondition (s1)
            :effect (and (not (s1)) (ready) (increase (total-cost) 4)))
          (:action open-node :parameters (?x)
            :precondition (and (ready) (node ?x) (not (open ?x)))
            :effect (and (open ?x) (increase (total-cost) 2)))
          (:action finish :parameters ()
            :precondition (reach n3)
            :effect (and (done) (increase (total-cost) 5))))
    )";
    const std::string prob_str = R"(
        (define (problem p-rec-v24)
          (:domain rec-ax-v24)
          (:objects n0 n1 n2 n3)
          (:init (s0) (at n0) (open n0)
                 (node n1) (node n2) (node n3)
                 (link n0 n1) (link n1 n2) (link n2 n3)
                 (= (total-cost) 0))
          (:goal (done))
          (:metric minimize (total-cost)))
    )";

    ResourceGuard guard(15.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard, false, true, true, true);
    REQ(task.has_axioms() && !task.stratum_is_recursive.empty() && task.stratum_is_recursive[0],
        "reach must form a recursive axiom stratum");

    // 1. Forced-prefix re-rooting under v24_axioms=true (with v23_axioms=false)
    {
        ProbeOptions probes;
        probes.agenda = false;
        probes.v23_axioms = false;
        probes.v24_axioms = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Solved, "recursive-axiom task with forced prefix must solve");
        REQ(verify_grounded_plan(task, res), "recursive-axiom plan must verify from s0");
        REQ(std::abs(res.plan_cost - 18.0) < 1e-6, "exact plan cost must be 3+4+2+2+2+5 = 18");
    }

    // 2. lm-only recursive-axiom probe soundness (triggered when num_facts > 5000 on recursive axioms)
    {
        Task padded = task;
        constexpr int kPaddedFacts = 5020;
        padded.num_facts = kPaddedFacts;
        padded.fact_names.reserve(kPaddedFacts);
        while (static_cast<int>(padded.fact_names.size()) < kPaddedFacts) {
            padded.fact_names.push_back(
                "(pad-derived " + std::to_string(padded.fact_names.size()) + ")");
        }
        WorkingState padded_init(kPaddedFacts);
        for (int f = 0; f < task.num_base_facts; ++f) {
            if (task.initial_state.test(f)) padded_init.set(f);
        }
        padded.initial_state = std::move(padded_init);

        ResourceGuard g2(15.0, fixture_memory_mb(512));
        ProbeOptions probes;
        probes.agenda = false;
        probes.bfws = false;
        probes.red_black = false;
        probes.decoupled = false;
        probes.v23_axioms = false;
        probes.v24_axioms = true;
        SearchResult res = run_gbfs(padded, g2, true, true, probes);
        REQ(res.status == SearchStatus::Solved, "large recursive-axiom task must solve soundly");
        REQ(std::string(res.phase) == "initial" || std::string(res.phase) == "lm-only",
            "large recursive-axiom task must be solved by initial or lm-only phase");
        REQ(verify_grounded_plan(padded, res),
            "forced-prefix + lm-only recursive-axiom plan must verify soundly from s0");
        REQ(std::abs(res.plan_cost - 18.0) < 1e-6,
            "forced-prefix + lm-only plan cost must preserve prefix + suffix cost (18)");
    }
}

// ============================================================================
// Pillar 2 (v24_chains_rpg):
//   2a. Grounder effect-guard lifting, immediate empty no-op discard, and
//       goal-irrelevant existential parameter collapsing.
//   2b. Exact backward goal-relevance RPG pruning + factored CE op_ready gate
//       in Heuristic (identical h_add and h_FF vs use_v24_rpg=false).
//   2c. Deterministic forced-chain contraction (|app| == 1) in GBFS, BFWS
//       (bfws_only), and Red-Black (rb_only): solvable 10-step chain,
//       |app| == 0 dead end, and deterministic cycle dead end.
// ============================================================================
void test_v24_p2_ground_opt() {
    // 2a-i. Effect-guard lifting on guarded-CE action with zero unconditional effects
    //       + immediate empty no-op discard.
    const std::string dom_guard = R"(
        (define (domain eff-guard-lift)
          (:requirements :strips :conditional-effects)
          (:predicates (node ?x) (edge ?x ?y) (ready ?x) (reached ?x))
          (:action idle-noop :parameters (?x ?y)
            :precondition (and (node ?x) (node ?y))
            :effect (and))
          (:action step-ce :parameters (?x ?y)
            :precondition (and (node ?x) (node ?y))
            :effect (when (and (edge ?x ?y) (ready ?x))
                          (and (reached ?y) (ready ?y)))))
    )";
    const std::string prob_guard = R"(
        (define (problem p-guard)
          (:domain eff-guard-lift)
          (:objects n1 n2 n3 n4 n5)
          (:init (node n1) (node n2) (node n3) (node n4) (node n5)
                 (ready n1) (edge n1 n2) (edge n2 n5))
          (:goal (reached n5)))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task t_off = parse_and_ground(dom_guard, prob_guard, guard, false, true, true,
                                      /*v24_ground_opt=*/false);
        Task t_on = parse_and_ground(dom_guard, prob_guard, guard, false, true, true,
                                     /*v24_ground_opt=*/true);
        REQ(t_off.operators.size() == 50ULL,
            "without v24_ground_opt, 25 idle-noop + 25 step-ce ops are grounded");
        REQ(t_on.operators.size() == 2ULL,
            "with v24_ground_opt, empty no-ops discarded and effect-guard lifting keeps only 2 valid edge ops");
        REQ(find_op_by_prefix(t_on, "idle-noop") < 0, "all empty no-ops must be discarded");
        SearchResult res = run_gbfs(t_on, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(t_on, res) &&
                verify_grounded_plan(t_off, res),
            "effect-guard-lifted task must solve and verify on both tasks");
    }

    // 2a-ii. Goal-irrelevant existential parameter collapsing: deliver(?p, ?l, ?t1, ?t2)
    const std::string dom_deliv = R"(
        (define (domain deliver-collapse)
          (:requirements :typing :strips)
          (:types pkg loc time)
          (:predicates
            (at ?p - pkg ?l - loc)
            (in-truck ?p - pkg)
            (truck-at ?l - loc)
            (clock ?t - time)
            (next ?t1 ?t2 - time)
            (before ?t1 ?t2 - time)
            (delivered ?p - pkg ?l - loc ?t - time))
          (:action drive :parameters (?l1 ?l2 - loc ?t1 ?t2 - time)
            :precondition (and (truck-at ?l1) (clock ?t1) (next ?t1 ?t2))
            :effect (and (not (truck-at ?l1)) (truck-at ?l2)
                         (not (clock ?t1)) (clock ?t2)))
          (:action deliver :parameters (?p - pkg ?l - loc ?t1 ?t2 - time)
            :precondition (and (in-truck ?p) (truck-at ?l) (clock ?t1) (before ?t1 ?t2))
            :effect (and (not (in-truck ?p)) (at ?p ?l) (delivered ?p ?l ?t2))))
    )";
    const std::string prob_deliv = R"(
        (define (problem p-deliv)
          (:domain deliver-collapse)
          (:objects p1 p2 - pkg
                    l1 l2 - loc
                    t0 t1 t2 t3 t4 t5 - time)
          (:init (in-truck p1) (in-truck p2) (truck-at l1) (clock t0)
                 (next t0 t1) (next t1 t2) (next t2 t3) (next t3 t4) (next t4 t5)
                 (before t0 t1) (before t0 t2) (before t0 t3) (before t0 t4) (before t0 t5)
                 (before t1 t2) (before t1 t3) (before t1 t4) (before t1 t5)
                 (before t2 t3) (before t2 t4) (before t2 t5)
                 (before t3 t4) (before t3 t5)
                 (before t4 t5))
          (:goal (and (delivered p1 l1 t2) (at p2 l2))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task t_off = parse_and_ground(dom_deliv, prob_deliv, guard, false, true, true,
                                      /*v24_ground_opt=*/false);
        Task t_on = parse_and_ground(dom_deliv, prob_deliv, guard, false, true, true,
                                     /*v24_ground_opt=*/true);

        auto count_deliver_prefix = [](const Task& t, const std::string& pref) {
            int cnt = 0;
            for (std::size_t i = 0; i < t.operators.size(); ++i) {
                const std::string_view nm = t.op_name(static_cast<int>(i));
                if (nm.size() >= pref.size() && nm.substr(0, pref.size()) == pref) ++cnt;
            }
            return cnt;
        };

        REQ(t_on.operators.size() < t_off.operators.size(),
            "collapsing existential ?t2 parameter must shrink total ground operators");
        REQ(find_op_by_prefix(t_on, "deliver p1 l1 t0 t2") >= 0,
            "goal-relevant deadline target (deliver p1 l1 t0 t2) must be preserved");
        REQ(count_deliver_prefix(t_off, "deliver p2 l2 t1 ") == 4,
            "without collapsing, p2 at l2 from t1 grounds all 4 later ?t2 values");
        REQ(count_deliver_prefix(t_on, "deliver p2 l2 t1 ") == 1,
            "with collapsing, non-deadline target p2 at l2 from t1 keeps exactly 1 witness");

        SearchResult res = run_gbfs(t_on, guard);
        REQ(res.status == SearchStatus::Solved, "collapsed deliver task must solve");
        REQ(verify_grounded_plan(t_on, res), "collapsed deliver plan must verify on t_on");
        REQ(verify_grounded_plan(t_off, res), "collapsed deliver plan must verify on original t_off");
    }
}

void test_v24_p2_heuristic_rpg_and_ce_gate() {
    // Operator `fire-all` has 2 preconditions (p1, p2), 4 goal-relevant CEs (triggers factored
    // CE op_ready gate because ce_cnt >= 3 and |pre| >= 2), and 4 dead CEs adding junk1..junk4
    // (pruned by exact backward goal-relevance RPG pruning).
    const std::string dom_str = R"(
        (define (domain multi-ce-rpg)
          (:requirements :strips :conditional-effects :action-costs)
          (:predicates (p1) (p2) (c1) (c2) (c3) (c4) (g1) (g2) (g3) (g4)
                       (junk1) (junk2) (junk3) (junk4) (token))
          (:functions (total-cost))
          (:action get-p1 :parameters () :precondition (token)
            :effect (and (p1) (increase (total-cost) 3)))
          (:action get-p2 :parameters () :precondition (token)
            :effect (and (p2) (increase (total-cost) 5)))
          (:action get-c1 :parameters () :precondition (token)
            :effect (and (c1) (increase (total-cost) 2)))
          (:action get-c2 :parameters () :precondition (token)
            :effect (and (c2) (increase (total-cost) 4)))
          (:action get-c3 :parameters () :precondition (token)
            :effect (and (c3) (increase (total-cost) 6)))
          (:action get-c4 :parameters () :precondition (token)
            :effect (and (c4) (increase (total-cost) 8)))
          (:action burn-token :parameters () :precondition (token)
            :effect (and (not (token)) (increase (total-cost) 1)))
          (:action fire-all :parameters ()
            :precondition (and (p1) (p2))
            :effect (and (when (c1) (g1))
                         (when (c2) (g2))
                         (when (c3) (g3))
                         (when (c4) (g4))
                         (when (c1) (junk1))
                         (when (c2) (junk2))
                         (when (c3) (junk3))
                         (when (c4) (junk4))
                         (increase (total-cost) 7))))
    )";
    const std::string prob_str = R"(
        (define (problem p-ce-rpg)
          (:domain multi-ce-rpg)
          (:init (token) (= (total-cost) 0))
          (:goal (and (g1) (g2) (g3) (g4)))
          (:metric minimize (total-cost)))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard, false, true, true, true);

    Heuristic hadd_off(task, /*force_layers=*/false, true, true, true, true, false,
                       /*use_v24_rpg=*/false, &guard);
    Heuristic hadd_on(task, /*force_layers=*/false, true, true, true, true, false,
                      /*use_v24_rpg=*/true, &guard);
    REQ(hadd_off.uses_h_add() && hadd_on.uses_h_add(), "both heuristics must use h_add");
    REQ(hadd_on.fact_cost_size() > hadd_off.fact_cost_size(),
        "use_v24_rpg=true must create factored CE op_ready gate proposition");

    Heuristic hff_off(task, /*force_layers=*/true, true, true, true, true, false,
                      /*use_v24_rpg=*/false, &guard);
    Heuristic hff_on(task, /*force_layers=*/true, true, true, true, true, false,
                     /*use_v24_rpg=*/true, &guard);
    REQ(!hff_off.uses_h_add() && !hff_on.uses_h_add(), "forced-layer heuristics must use layered h_FF");

    auto check_same = [&](const WorkingState& ws, bool expect_dead_end) {
        std::vector<int> p_off, p_on;
        const double v_add_off = hadd_off.evaluate(ws, guard, p_off);
        const double v_add_on = hadd_on.evaluate(ws, guard, p_on);
        if (expect_dead_end) {
            REQ(v_add_off == Heuristic::DEAD_END && v_add_on == Heuristic::DEAD_END,
                "both h_add must report DEAD_END");
        } else {
            REQ(std::isfinite(v_add_off) && std::abs(v_add_off - v_add_on) < 1e-9,
                "h_add values must match IDENTICALLY with use_v24_rpg true vs false");
        }

        const double v_ff_off = hff_off.evaluate(ws, guard, p_off);
        const double v_ff_on = hff_on.evaluate(ws, guard, p_on);
        if (expect_dead_end) {
            REQ(v_ff_off == Heuristic::DEAD_END && v_ff_on == Heuristic::DEAD_END,
                "both layered h_FF must report DEAD_END");
        } else {
            REQ(std::isfinite(v_ff_off) && std::abs(v_ff_off - v_ff_on) < 1e-9,
                "layered h_FF values must match IDENTICALLY with use_v24_rpg true vs false");
        }
    };

    WorkingState ws = task.initial_state;
    check_same(ws, false);
    apply_op_by_prefix(task, ws, "get-p1");
    check_same(ws, false);
    apply_op_by_prefix(task, ws, "get-c1");
    apply_op_by_prefix(task, ws, "get-c3");
    check_same(ws, false);
    apply_op_by_prefix(task, ws, "get-p2");
    check_same(ws, false);

    // Dead-end state: burn token before acquiring c2/c4
    WorkingState ws_dead = ws;
    apply_op_by_prefix(task, ws_dead, "burn-token");
    check_same(ws_dead, true);

    // Reach goal state via get-c2, get-c4, fire-all -> h == 0
    apply_op_by_prefix(task, ws, "get-c2");
    apply_op_by_prefix(task, ws, "get-c4");
    check_same(ws, false);
    apply_op_by_prefix(task, ws, "fire-all");
    check_same(ws, false);
}

void test_v24_p2_forced_chain_contraction() {
    // (a) Solvable 10-step deterministic forced chain with distinct costs 1..10 (total = 55)
    const std::string dom_solv = R"(
        (define (domain chain10)
          (:requirements :strips :action-costs)
          (:predicates (at ?p) (next ?a ?b))
          (:functions (step-cost ?a ?b) (total-cost))
          (:action step :parameters (?a ?b)
            :precondition (and (at ?a) (next ?a ?b))
            :effect (and (not (at ?a)) (at ?b)
                         (increase (total-cost) (step-cost ?a ?b)))))
    )";
    const std::string prob_solv = R"(
        (define (problem p-chain10)
          (:domain chain10)
          (:objects p0 p1 p2 p3 p4 p5 p6 p7 p8 p9 p10)
          (:init (at p0)
                 (next p0 p1) (next p1 p2) (next p2 p3) (next p3 p4) (next p4 p5)
                 (next p5 p6) (next p6 p7) (next p7 p8) (next p8 p9) (next p9 p10)
                 (= (step-cost p0 p1) 1) (= (step-cost p1 p2) 2)
                 (= (step-cost p2 p3) 3) (= (step-cost p3 p4) 4)
                 (= (step-cost p4 p5) 5) (= (step-cost p5 p6) 6)
                 (= (step-cost p6 p7) 7) (= (step-cost p7 p8) 8)
                 (= (step-cost p8 p9) 9) (= (step-cost p9 p10) 10)
                 (= (total-cost) 0))
          (:goal (at p10))
          (:metric minimize (total-cost)))
    )";

    // (b)/(c) Forced-chain dead-end (|app|==0) and deterministic 3-step cycle tests:
    //     Verify forced-chain contraction directly in GBFS (run_gbfs), BfwsEngine (bypassing h^2),
    //     and RedBlackEngine (bypassing h^2), plus confirm prob_cyc bypasses h^2 cleanly!
    const std::string dom_rot = R"(
        (define (domain chain-rot)
          (:requirements :strips :negative-preconditions)
          (:predicates (k1) (k2) (k3) (done) (goal-done))
          (:action step-r1 :parameters ()
            :precondition (and (k1) (k2) (not (k3)) (not (done)))
            :effect (and (not (k1)) (k3)))
          (:action step-r2 :parameters ()
            :precondition (and (k2) (k3) (not (k1)) (not (done)))
            :effect (and (not (k2)) (k1)))
          (:action step-r3 :parameters ()
            :precondition (and (k1) (k3) (not (k2)) (not (done)))
            :effect (and (not (k3)) (k2)))
          (:action unlock :parameters ()
            :precondition (and (k1) (k2) (k3))
            :effect (goal-done)))
    )";
    const std::string dom_dead = R"(
        (define (domain chain-dead)
          (:requirements :strips :negative-preconditions)
          (:predicates (at ?p) (k1) (k2) (k3) (goal-done)
                       (rot1 ?a ?b) (rot2 ?a ?b) (rot3 ?a ?b))
          (:action step-r1 :parameters (?a ?b)
            :precondition (and (at ?a) (rot1 ?a ?b) (k1))
            :effect (and (not (at ?a)) (at ?b) (not (k1)) (k3)))
          (:action step-r2 :parameters (?a ?b)
            :precondition (and (at ?a) (rot2 ?a ?b) (k2))
            :effect (and (not (at ?a)) (at ?b) (not (k2)) (k1)))
          (:action step-r3 :parameters (?a ?b)
            :precondition (and (at ?a) (rot3 ?a ?b) (k3))
            :effect (and (not (at ?a)) (at ?b) (not (k3)) (k2)))
          (:action unlock :parameters ()
            :precondition (and (k1) (k2) (k3))
            :effect (goal-done)))
    )";
    const std::string prob_dead = R"(
        (define (problem p-chain-dead)
          (:domain chain-dead)
          (:objects p0 p1 p2 p3 p4)
          (:init (at p0) (k1) (k2)
                 (rot1 p0 p1) (rot2 p1 p2) (rot3 p2 p3) (rot1 p3 p4))
          (:goal (goal-done)))
    )";
    const std::string prob_cyc = R"(
        (define (problem p-chain-cyc)
          (:domain chain-rot)
          (:init (k1) (k2))
          (:goal (goal-done)))
    )";

    auto make_engine_probes = [](int mode) {
        ProbeOptions p;
        p.agenda = false;
        p.v24_chains_rpg = true;
        // Disable static dead-end detectors so forced-chain contraction itself proves (b) and (c).
        p.v21_potentials = false;
        p.v23_oneshot = false;
        if (mode == 0) {
            p.bfws = false;
            p.red_black = false;
            p.decoupled = false;
        } else if (mode == 1) {
            p.bfws_only = true;
        } else {
            p.rb_only = true;
        }
        return p;
    };

    ResourceGuard guard(15.0, fixture_memory_mb(512));
    Task t_solv = parse_and_ground(dom_solv, prob_solv, guard);
    Task t_dead = parse_and_ground(dom_dead, prob_dead, guard);
    Task t_cyc = parse_and_ground(dom_rot, prob_cyc, guard);

    // Directly exercise BfwsEngine and RedBlackEngine forced-chain contraction on BOTH t_dead and
    // t_cyc without h^2 pruning, confirming forced-chain contraction itself proves Unsolvable.
    for (const Task* ut : {&t_dead, &t_cyc}) {
        FDREncoder fdr_d(*ut, guard, nullptr, true, true);
        SuccessorGenerator sg_d(*ut, fdr_d);
        LandmarkGraph lm_d(*ut, guard, &fdr_d, nullptr);
        BfwsEngine bfws_d(*ut, fdr_d, sg_d, nullptr, lm_d, guard, nullptr, true, true,
                          nullptr, nullptr, false, false, true, nullptr);
        BfwsOptions bo;
        bo.max_width = 2;
        bo.prune_above_width = false;
        bo.use_v24_chains = true;
        SearchResult rb_res;
        REQ(bfws_d.run(ut->initial_state, bo, rb_res) &&
                rb_res.status == SearchStatus::Unsolvable,
            "BfwsEngine forced-chain contraction must prove dead/cyclic chain Unsolvable without h^2");

        RedBlackEngine rbe_d(*ut, fdr_d, sg_d, nullptr, lm_d, guard, nullptr, true,
                             nullptr, nullptr, true, true);
        if (rbe_d.is_active()) {
            RedBlackOptions ro;
            ro.use_v24_chains = true;
            SearchResult rbe_res;
            REQ(rbe_d.run(ut->initial_state, ro, rbe_res) &&
                    rbe_res.status == SearchStatus::Unsolvable,
                "RedBlackEngine forced-chain contraction must prove dead/cyclic chain Unsolvable");
        }
    }

    for (int mode = 0; mode < 3; ++mode) {
        ProbeOptions p = make_engine_probes(mode);

        SearchResult r_solv = run_gbfs(t_solv, guard, true, true, p);
        REQ(r_solv.status == SearchStatus::Solved,
            "10-step forced chain must solve in GBFS, BFWS, and Red-Black");
        REQ(r_solv.plan.size() == 10ULL, "10-step forced chain must produce exact length 10");
        REQ(std::abs(r_solv.plan_cost - 55.0) < 1e-6,
            "10-step forced chain must preserve exact total cost 1+2+...+10 = 55");
        REQ(verify_grounded_plan(t_solv, r_solv), "10-step forced chain plan must verify");

        SearchResult r_dead = run_gbfs(t_dead, guard, true, true, p);
        REQ(r_dead.status == SearchStatus::Unsolvable,
            "forced chain ending in |app|==0 must be proved Unsolvable in GBFS, BFWS, and RB");

        SearchResult r_cyc = run_gbfs(t_cyc, guard, true, true, p);
        REQ(r_cyc.status == SearchStatus::Unsolvable,
            "forced chain hitting deterministic cycle must be proved Unsolvable in GBFS, BFWS, and RB");
    }
}

// ============================================================================
// Pillar 3 (v24_rb_ce):
//   3a. Complement-lock + single-fixed-arg arity-3+ syntactic mutex discovery
//       in FDREncoder without h^2.
//   3b. CE-aware Red-Black activation, solving, check_rb_dead_end soundness on
//       CE-modified black vars, plus monotonic add-only facts & wildcard DTG
//       transitions.
// ============================================================================
void test_v24_p3_fdr_complement_lock_arity3() {
    const std::string dom_str = R"(
        (define (domain road-lock)
          (:requirements :strips :negative-preconditions)
          (:predicates
            (adj ?a ?b)
            (in-place ?r)
            (road-connect ?r ?a ?b))
          (:action place-road :parameters (?r ?a ?b)
            :precondition (and (not (in-place ?r)) (adj ?a ?b))
            :effect (and (in-place ?r) (road-connect ?r ?a ?b)))
          (:action remove-road :parameters (?r ?a ?b)
            :precondition (and (in-place ?r) (road-connect ?r ?a ?b))
            :effect (and (not (in-place ?r)) (not (road-connect ?r ?a ?b)))))
    )";
    const std::string prob_str = R"(
        (define (problem p-road)
          (:domain road-lock)
          (:objects r1 a1 a2 a3)
          (:init (adj a1 a2) (adj a2 a3) (adj a1 a3))
          (:goal (road-connect r1 a2 a3)))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard);

    const int f12 = find_fact_id(task, "(road-connect r1 a1 a2)");
    const int f23 = find_fact_id(task, "(road-connect r1 a2 a3)");
    const int f13 = find_fact_id(task, "(road-connect r1 a1 a3)");
    REQ(f12 >= 0 && f23 >= 0 && f13 >= 0, "all 3 road-connect facts must be grounded");

    // Without h^2 (nullptr), compare v24_fdr=false vs v24_fdr=true
    FDREncoder fdr_off(task, guard, /*h2=*/nullptr, true, /*v24_fdr=*/false);
    FDREncoder fdr_on(task, guard, /*h2=*/nullptr, true, /*v24_fdr=*/true);

    const int v12_off = fdr_off.fact_to_var(f12);
    const int v23_off = fdr_off.fact_to_var(f23);
    const int v13_off = fdr_off.fact_to_var(f13);
    REQ(!(v12_off == v23_off && v23_off == v13_off),
        "without v24_fdr and without h^2, complement-locked arity-3 predicate is not merged");

    const int v12_on = fdr_on.fact_to_var(f12);
    const int v23_on = fdr_on.fact_to_var(f23);
    const int v13_on = fdr_on.fact_to_var(f13);
    REQ(v12_on >= 0 && v12_on == v23_on && v23_on == v13_on,
        "with v24_fdr=true (without h^2), complement-locked arity-3 road-connect must form 1 FDR var");
    REQ(fdr_on.var_domain_size(v12_on) == 4,
        "merged road-connect variable must have domain size 4 (3 positions + none_val)");
}

void test_v24_p3_red_black_ce_and_wildcards() {
    // Part 1: CE-aware Red-Black + check_rb_dead_end soundness on CE-modified black vars.
    // `pos` (p0->p1->p2) is ONLY moved by a conditional effect gated on (switch),
    // alongside unconditional non-invertible `stage` (s0->s1->s2) so rb_dead_end_active_ is true.
    const std::string dom_ce_rb = R"(
        (define (domain rb-ce-sound)
          (:requirements :strips :conditional-effects)
          (:predicates (pos ?p) (stage ?s) (switch) (go))
          (:action flip-on :parameters ()
            :precondition (go)
            :effect (switch))
          (:action advance-stage01 :parameters ()
            :precondition (stage s0)
            :effect (and (not (stage s0)) (stage s1)))
          (:action advance-stage12 :parameters ()
            :precondition (and (stage s1) (pos p2))
            :effect (and (not (stage s1)) (stage s2)))
          (:action pulse-ce :parameters ()
            :precondition (go)
            :effect (and (when (and (switch) (pos p0))
                               (and (not (pos p0)) (pos p1)))
                         (when (and (switch) (pos p1))
                               (and (not (pos p1)) (pos p2))))))
    )";
    const std::string prob_ce_rb = R"(
        (define (problem p-rb-ce)
          (:domain rb-ce-sound)
          (:objects p0 p1 p2 s0 s1 s2)
          (:init (go) (pos p0) (stage s0))
          (:goal (and (pos p2) (stage s2))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_ce_rb, prob_ce_rb, guard);
        FDREncoder fdr(task, guard, nullptr, true, true);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);

        RedBlackEngine rbe(task, fdr, sg, nullptr, lm, guard, nullptr, true, nullptr, nullptr,
                           true, /*enable_v24_rb=*/true);
        REQ(rbe.is_active() && rbe.num_black_vars() >= 1,
            "CE-aware RedBlackEngine must activate on CE-modified black variable task");

        // Verify evaluate() NEVER returns a false DEAD_END on solvable states (before & after switch)
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        std::vector<int> rb_plan, rb_pref;
        WorkingState ws = task.initial_state;
        fdr.pack(ws, pk.data());
        REQ(rbe.evaluate(ws, pk.data(), rb_plan, rb_pref) < RedBlackEngine::DEAD_END * 0.5,
            "initial state with switch=false must NOT be a false RB dead end");

        apply_op_by_prefix(task, ws, "flip-on");
        fdr.pack(ws, pk.data());
        REQ(rbe.evaluate(ws, pk.data(), rb_plan, rb_pref) < RedBlackEngine::DEAD_END * 0.5,
            "post-switch state must NOT be a false RB dead end");

        apply_op_by_prefix(task, ws, "pulse-ce");
        fdr.pack(ws, pk.data());
        REQ(rbe.evaluate(ws, pk.data(), rb_plan, rb_pref) < RedBlackEngine::DEAD_END * 0.5,
            "intermediate CE-moved state (pos p1) must NOT be a false RB dead end");

        RedBlackOptions ro;
        ro.use_v24_rb = true;
        ro.use_v24_chains = true;
        SearchResult res;
        REQ(rbe.run(task.initial_state, ro, res) && res.status == SearchStatus::Solved,
            "CE-aware RedBlackEngine must solve the task");
        REQ(verify_grounded_plan(task, res), "CE-aware Red-Black plan must verify");
    }

    // Pure CE-only black variable task: confirm enable_v24_rb=true activates where legacy RB cannot.
    const std::string dom_ce_only = R"(
        (define (domain rb-ce-only)
          (:requirements :strips :conditional-effects)
          (:predicates (pos ?p) (arm) (go))
          (:action do-arm :parameters () :precondition (go) :effect (arm))
          (:action step-ce :parameters ()
            :precondition (go)
            :effect (and (when (and (arm) (pos p0)) (and (not (pos p0)) (pos p1)))
                         (when (and (arm) (pos p1)) (and (not (pos p1)) (pos p2))))))
    )";
    const std::string prob_ce_only = R"(
        (define (problem p-rb-ce-only)
          (:domain rb-ce-only)
          (:objects p0 p1 p2)
          (:init (go) (pos p0))
          (:goal (pos p2)))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_ce_only, prob_ce_only, guard);
        FDREncoder fdr(task, guard, nullptr, true, true);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);

        RedBlackEngine rbe_off(task, fdr, sg, nullptr, lm, guard, nullptr, true, nullptr, nullptr,
                               true, /*enable_v24_rb=*/false);
        RedBlackEngine rbe_on(task, fdr, sg, nullptr, lm, guard, nullptr, true, nullptr, nullptr,
                              true, /*enable_v24_rb=*/true);
        REQ(!rbe_off.is_active(), "without v24_rb, CE-only variable is forced RED so RB is inactive");
        REQ(rbe_on.is_active() && rbe_on.num_black_vars() >= 1,
            "with v24_rb, CE-only variable becomes black and RB activates");

        SearchResult res;
        RedBlackOptions ro;
        ro.use_v24_rb = true;
        REQ(rbe_on.run(task.initial_state, ro, res) && res.status == SearchStatus::Solved,
            "v24_rb must solve CE-only black variable task");
        REQ(verify_grounded_plan(task, res), "CE-only RB plan must verify");
    }

    // Part 2: Monotonic add-only facts + wildcard DTG transitions (full-delete reset without
    //         precondition on mode) stay active and sound under v24_fdr + v24_rb.
    const std::string dom_wild = R"(
        (define (domain rb-wild-mono)
          (:requirements :strips)
          (:predicates (mode ?m) (visited ?l) (can-reset) (done))
          (:action m01 :parameters ()
            :precondition (mode m0)
            :effect (and (not (mode m0)) (mode m1) (visited l1) (visited l2)))
          (:action m12 :parameters ()
            :precondition (mode m1)
            :effect (and (not (mode m1)) (mode m2) (visited l3) (visited l4)))
          (:action reset-to-m0 :parameters ()
            :precondition (can-reset)
            :effect (and (mode m0) (not (mode m1)) (not (mode m2))))
          (:action finish :parameters ()
            :precondition (and (mode m0) (visited l1) (visited l2) (visited l3) (visited l4))
            :effect (done)))
    )";
    const std::string prob_wild = R"(
        (define (problem p-wild)
          (:domain rb-wild-mono)
          (:objects m0 m1 m2 l1 l2 l3 l4)
          (:init (mode m0) (can-reset))
          (:goal (done)))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_wild, prob_wild, guard);
        FDREncoder fdr(task, guard, nullptr, true, /*v24_fdr=*/true);
        const int fm0 = find_fact_id(task, "(mode m0)");
        const int fm1 = find_fact_id(task, "(mode m1)");
        const int fm2 = find_fact_id(task, "(mode m2)");
        REQ(fm0 >= 0 && fm1 >= 0 && fm2 >= 0, "mode facts must exist");
        REQ(fdr.fact_to_var(fm0) == fdr.fact_to_var(fm1) &&
                fdr.fact_to_var(fm1) == fdr.fact_to_var(fm2),
            "full-delete reset-to-m0 must keep mode as a single 3-valued FDR variable");

        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        RedBlackEngine rbe(task, fdr, sg, nullptr, lm, guard, nullptr, true, nullptr, nullptr,
                           true, /*enable_v24_rb=*/true);
        REQ(rbe.is_active() && rbe.num_black_vars() >= 1,
            "RB must stay active with monotonic add-only facts and wildcard DTG transitions");

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        std::vector<int> rb_plan, rb_pref;
        fdr.pack(task.initial_state, pk.data());
        REQ(rbe.evaluate(task.initial_state, pk.data(), rb_plan, rb_pref) <
                RedBlackEngine::DEAD_END * 0.5,
            "wildcard DTG task must NOT produce false dead end");

        ProbeOptions probes;
        probes.agenda = false;
        probes.rb_only = true;
        probes.v24_rb_ce = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Solved, "RB must solve wildcard-DTG + monotonic-facts task");
        REQ(verify_grounded_plan(task, res), "wildcard-DTG RB plan must verify");
    }
}

// ============================================================================
// Pillar 4 (v24_deadends):
//   4a. Bidirectional FORCED+DEAD unit propagation in AcyclicOneShotDeadEndDetector
//       (beats 0-propagation alone, and 100% sound on solvable states).
//   4b. Monotone-blocker capacity counting in AcyclicOneShotDeadEndDetector
//       (demand > supply -> true; demand <= supply -> false).
//   4c. One-Trip Carrier Entry-Capacity Cut in PotentialDeadEndDetector
//       (under-loaded entry pruned under enable_v24=true, solvable init NOT pruned).
// ============================================================================
void test_v24_p4_acyclic_forced_propagation() {
    // 3 vertices u, v, w with acyclic DTG deg0 -> deg1 -> deg2, and 2 one-shot edges:
    //   e1 connects (u, w), e2 connects (v, w).
    const std::string dom_str = R"(
        (define (domain forced-oneshot)
          (:requirements :strips)
          (:predicates
            (e-avail ?e) (e-used ?e)
            (edge ?e ?u ?v)
            (deg ?v ?d)
            (next ?d1 ?d2))
          (:action use-edge :parameters (?e ?u ?v ?du1 ?du2 ?dv1 ?dv2)
            :precondition (and (e-avail ?e) (edge ?e ?u ?v)
                               (deg ?u ?du1) (next ?du1 ?du2)
                               (deg ?v ?dv1) (next ?dv1 ?dv2))
            :effect (and (not (e-avail ?e)) (e-used ?e)
                         (not (deg ?u ?du1)) (deg ?u ?du2)
                         (not (deg ?v ?dv1)) (deg ?v ?dv2))))
    )";

    // Unsolvable: u wants deg1 (alive=1 -> FORCES e1), v wants deg1 (alive=1 -> FORCES e2),
    // w wants deg1 (max_goal_dist=1, forced=2 > 1 -> CONTRADICTION!).
    // 0-propagation alone sees alive >= dg for every vertex and 0 frozen vertices -> returns false.
    const std::string prob_unsolv = R"(
        (define (problem p-forced-dead)
          (:domain forced-oneshot)
          (:objects e1 e2 u v w deg0 deg1 deg2)
          (:init (e-avail e1) (e-avail e2)
                 (edge e1 u w) (edge e2 v w)
                 (deg u deg0) (deg v deg0) (deg w deg0)
                 (next deg0 deg1) (next deg1 deg2))
          (:goal (and (deg u deg1) (deg v deg1) (deg w deg1))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, prob_unsolv, guard);
        FDREncoder fdr(task, guard);
        AcyclicOneShotDeadEndDetector det_off(task, fdr, guard, /*enable_v24=*/false);
        AcyclicOneShotDeadEndDetector det_on(task, fdr, guard, /*enable_v24=*/true);

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());

        REQ(det_off.is_active() && det_on.is_active(),
            "acyclic one-shot detector must activate on forced-oneshot puzzle");
        REQ(!det_off.is_dead_end(pk.data()),
            "0-propagation alone (enable_v24=false) cannot detect the FORCED-edge contradiction");
        REQ(det_on.is_dead_end(pk.data()),
            "bidirectional FORCED+DEAD propagation (enable_v24=true) must immediately prove dead end");
    }

    // Solvable counterpart: w wants deg2 (e1 and e2 both forced -> deg(u)=1, deg(v)=1, deg(w)=2).
    const std::string prob_solv = R"(
        (define (problem p-forced-solv)
          (:domain forced-oneshot)
          (:objects e1 e2 u v w deg0 deg1 deg2)
          (:init (e-avail e1) (e-avail e2)
                 (edge e1 u w) (edge e2 v w)
                 (deg u deg0) (deg v deg0) (deg w deg0)
                 (next deg0 deg1) (next deg1 deg2))
          (:goal (and (deg u deg1) (deg v deg1) (deg w deg2))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, prob_solv, guard);
        FDREncoder fdr(task, guard);
        AcyclicOneShotDeadEndDetector det_on(task, fdr, guard, /*enable_v24=*/true);

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det_on.is_dead_end(pk.data()),
            "solvable forced-oneshot state must NOT be falsely pruned (100% sound)");

        SearchResult res = run_gbfs(task, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
            "solvable forced-oneshot task must solve and verify");
    }
}

void test_v24_p4_monotone_blocker_capacity() {
    // Reversible counters (cyclic DTG via undo-step so tracked_vars_ is empty and only
    // Monotone-Blocker Capacity Counting activates): c1 needs 2 steps, c2 needs 1 step
    // (total demand = 3); 3 monotone supply units s1..s3 each gated by monotone blocker gate-open.
    const std::string dom_str = R"(
        (define (domain blocker-cap)
          (:requirements :strips)
          (:predicates
            (cnt ?c ?n) (next ?n1 ?n2)
            (avail ?s) (gate-open ?s))
          (:action advance :parameters (?c ?n1 ?n2 ?s)
            :precondition (and (cnt ?c ?n1) (next ?n1 ?n2) (avail ?s) (gate-open ?s))
            :effect (and (not (cnt ?c ?n1)) (cnt ?c ?n2) (not (avail ?s))))
          (:action undo-step :parameters (?c ?n1 ?n2)
            :precondition (and (cnt ?c ?n2) (next ?n1 ?n2))
            :effect (and (not (cnt ?c ?n2)) (cnt ?c ?n1)))
          (:action close-gate :parameters (?s)
            :precondition (gate-open ?s)
            :effect (not (gate-open ?s))))
    )";
    const std::string prob_str = R"(
        (define (problem p-blk-cap)
          (:domain blocker-cap)
          (:objects c1 c2 n0 n1 n2 s1 s2 s3)
          (:init (cnt c1 n0) (cnt c2 n1)
                 (next n0 n1) (next n1 n2)
                 (avail s1) (avail s2) (avail s3)
                 (gate-open s1) (gate-open s2) (gate-open s3))
          (:goal (and (cnt c1 n2) (cnt c2 n2))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard);
    FDREncoder fdr(task, guard);
    AcyclicOneShotDeadEndDetector det_off(task, fdr, guard, /*enable_v24=*/false);
    AcyclicOneShotDeadEndDetector det_on(task, fdr, guard, /*enable_v24=*/true);

    REQ(det_on.is_active(), "monotone-blocker capacity counting must activate under enable_v24=true");

    std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(task.initial_state, pk.data());
    // demand = 3 <= supply = 3 -> NOT dead end
    REQ(!det_on.is_dead_end(pk.data()),
        "demand (3) <= supply (3) must return false (100% sound)");

    // Close gate s3: all 3 (avail s_i) remain true, but unblocked supply drops to 2 < demand 3!
    WorkingState ws_blk = task.initial_state;
    apply_op_by_prefix(task, ws_blk, "close-gate s3");
    fdr.pack(ws_blk, pk.data());
    REQ(!det_off.is_dead_end(pk.data()),
        "without v24 capacity counting, monotone-blocker shortage is not detected");
    REQ(det_on.is_dead_end(pk.data()),
        "monotone-blocker capacity counting must prove dead end when demand (3) > unblocked supply (2)");

    // Solvable initial state solves & verifies cleanly
    SearchResult res = run_gbfs(task, guard);
    REQ(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
        "blocker-cap initial state must solve and verify");
}

void test_v24_p4_one_trip_carrier_entry_cut() {
    // Mini 1-trip diver staged-cut domain:
    // Diver d0 starts at surface with capacity q4 and 4 tanks in storage (t0..t3 + terminal t4).
    // Cave: entrance l0 <-> deep l1. Goal: (have-photo l1) and (decompressing d0) -> staged_lb = 3.
    // If d0 prepares only 2 tanks (t0, t1) and enters l0 (one-way: cannot return to surface),
    // storage still has 2 tanks (Phi_global = 4 >= 3), but Supply_L = 2 + 0 < 3 -> DEAD END!
    const std::string dom_str = R"(
        (define (domain mini-one-trip)
          (:requirements :typing :strips)
          (:types location diver tank quantity)
          (:predicates
            (at-tank ?t - tank ?l - location)
            (in-storage ?t - tank)
            (full ?t - tank)
            (next-tank ?t1 ?t2 - tank)
            (at-diver ?d - diver ?l - location)
            (at-surface ?d - diver)
            (decompressing ?d - diver)
            (cave-entrance ?l - location)
            (connected ?l1 ?l2 - location)
            (next-quantity ?q1 ?q2 - quantity)
            (holding ?d - diver ?t - tank)
            (capacity ?d - diver ?q - quantity)
            (have-photo ?l - location))
          (:action prepare-tank :parameters (?d - diver ?t1 ?t2 - tank ?q1 ?q2 - quantity)
            :precondition (and (at-surface ?d) (in-storage ?t1)
                               (next-quantity ?q1 ?q2) (capacity ?d ?q2)
                               (next-tank ?t1 ?t2))
            :effect (and (not (in-storage ?t1)) (in-storage ?t2)
                         (not (capacity ?d ?q2)) (capacity ?d ?q1)
                         (full ?t1) (holding ?d ?t1)))
          (:action enter-water :parameters (?d - diver ?l - location)
            :precondition (and (at-surface ?d) (cave-entrance ?l))
            :effect (and (not (at-surface ?d)) (at-diver ?d ?l)))
          (:action pickup-tank :parameters (?d - diver ?t - tank ?l - location ?q1 ?q2 - quantity)
            :precondition (and (at-diver ?d ?l) (at-tank ?t ?l)
                               (next-quantity ?q1 ?q2) (capacity ?d ?q2))
            :effect (and (not (at-tank ?t ?l)) (holding ?d ?t)
                         (not (capacity ?d ?q2)) (capacity ?d ?q1)))
          (:action drop-tank :parameters (?d - diver ?t - tank ?l - location ?q1 ?q2 - quantity)
            :precondition (and (at-diver ?d ?l) (holding ?d ?t)
                               (next-quantity ?q1 ?q2) (capacity ?d ?q1))
            :effect (and (not (holding ?d ?t)) (at-tank ?t ?l)
                         (not (capacity ?d ?q1)) (capacity ?d ?q2)))
          (:action swim :parameters (?d - diver ?t - tank ?l1 ?l2 - location)
            :precondition (and (at-diver ?d ?l1) (holding ?d ?t)
                               (full ?t) (connected ?l1 ?l2))
            :effect (and (not (at-diver ?d ?l1)) (at-diver ?d ?l2)
                         (not (full ?t))))
          (:action photograph :parameters (?d - diver ?l - location ?t - tank)
            :precondition (and (at-diver ?d ?l) (holding ?d ?t) (full ?t))
            :effect (and (not (full ?t)) (have-photo ?l)))
          (:action decompress :parameters (?d - diver ?l - location)
            :precondition (and (at-diver ?d ?l) (cave-entrance ?l))
            :effect (and (not (at-diver ?d ?l)) (decompressing ?d))))
    )";
    const std::string prob_str = R"(
        (define (problem p-one-trip)
          (:domain mini-one-trip)
          (:objects l0 l1 - location
                    d0 - diver
                    t0 t1 t2 t3 t4 - tank
                    q0 q1 q2 q3 q4 - quantity)
          (:init (at-surface d0) (capacity d0 q4)
                 (cave-entrance l0)
                 (connected l0 l1) (connected l1 l0)
                 (in-storage t0)
                 (next-tank t0 t1) (next-tank t1 t2) (next-tank t2 t3) (next-tank t3 t4)
                 (next-quantity q0 q1) (next-quantity q1 q2)
                 (next-quantity q2 q3) (next-quantity q3 q4))
          (:goal (and (have-photo l1) (decompressing d0))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard);
    H2Result h2 = run_h2_pruning(task, guard, 0.5);
    REQ(!h2.proved_unsolvable, "mini-one-trip task must be solvable");
    FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);

    PotentialDeadEndDetector det_off(task, fdr, guard, true, true, /*enable_v24=*/false);
    PotentialDeadEndDetector det_on(task, fdr, guard, true, true, /*enable_v24=*/true);

    REQ(det_on.is_active(), "PotentialDeadEndDetector must activate on mini-one-trip");
    REQ(det_on.debug_summary().find("1trip=1") != std::string::npos,
        "One-Trip Carrier Entry-Capacity Cut (1trip=1) must activate under enable_v24=true");

    std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(task.initial_state, pk.data());
    REQ(!det_on.matches_static(pk.data()) && !det_on.is_dead_end(pk.data()),
        "solvable initial state (at-surface, cap=4 >= 3) must NOT be pruned");

    // Prepare only 2 tanks (t0, t1) and enter water at l0: Supply_L = 2 < staged_lb = 3,
    // while storage still holds t2, t3 (Phi_global = 4 >= 3).
    WorkingState ws_under = task.initial_state;
    apply_op_by_prefix(task, ws_under, "prepare-tank d0 t0 t1 q3 q4");
    apply_op_by_prefix(task, ws_under, "prepare-tank d0 t1 t2 q2 q3");
    apply_op_by_prefix(task, ws_under, "enter-water d0 l0");
    fdr.pack(ws_under, pk.data());

    REQ(!det_off.matches_static(pk.data()),
        "without enable_v24, global staged-cut sees Phi=4 >= 3 and does NOT statically prune under-loaded entry");
    REQ(det_off.eval_concrete_resource_lb(pk.data()) >= 0,
        "without enable_v24, concrete global resource LB is finite (>= 0)");
    REQ(det_on.matches_static(pk.data()),
        "with enable_v24=true, One-Trip Entry-Capacity Cut must immediately prune under-loaded entry (Supply_L=2 < 3)");
    REQ(det_on.eval_concrete_resource_lb(pk.data()) == -1,
        "with enable_v24=true, concrete global resource LB must return -1 (dead end)");

    // Full search from initial state must solve and verify
    SearchResult res = run_gbfs(task, guard);
    REQ(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
        "mini-one-trip task must solve and verify");
}

// ============================================================================
// Pillar 5 (v24_agenda_lifted):
//   5a. Monotonic-goal bounded concrete single-goal GBFS fallback in try_agenda:
//       2-slot reversible RAM where saving #3 requires releasing pinned #1 first
//       while keeping #2 in RAM (plain relaxed-plan agenda fails, v24 solves).
//   5b. EDF deadline ordering and FFD decreasing-chain ordering in both
//       try_agenda and run_lifted.
// ============================================================================
void test_v24_p5_monotonic_agenda_gbfs_fallback() {
    // 2 slots RAM (r0 <-> r1 <-> r2). x1 is pinned (needs unpin + release), x2 is unpinned
    // (1-step release), x3 depends on (in-ram x2) + free slot. After saving x1 and x2, RAM
    // is r0; delete-relaxed agenda mistakenly releases x2 (cost 1) instead of unpinning+releasing
    // x1 (cost 2), hits a state cycle and fails under use_v24_agenda=false. With use_v24_agenda=true,
    // monotonic concrete single-goal GBFS solves x3 and then saves y1..y9 (12 monotonic goals total).
    const std::string dom_str = R"(
        (define (domain ram-mono-agenda)
          (:requirements :typing :strips)
          (:types item slot tail)
          (:predicates
            (ram ?r - slot) (next ?r1 ?r2 - slot)
            (idle ?x - item) (in-ram ?x - item)
            (pinned ?x - item) (unpinned ?x - item)
            (is-p ?x - item) (is-u ?x - item)
            (dep ?x ?d - item)
            (saved ?x - item)
            (tail-done ?y - tail))
          (:action compute-p :parameters (?x - item ?r1 ?r2 - slot)
            :precondition (and (is-p ?x) (idle ?x) (ram ?r2) (next ?r1 ?r2))
            :effect (and (not (idle ?x)) (in-ram ?x) (pinned ?x)
                         (not (ram ?r2)) (ram ?r1)))
          (:action compute-u :parameters (?x - item ?r1 ?r2 - slot)
            :precondition (and (is-u ?x) (idle ?x) (ram ?r2) (next ?r1 ?r2))
            :effect (and (not (idle ?x)) (in-ram ?x) (unpinned ?x)
                         (not (ram ?r2)) (ram ?r1)))
          (:action compute-dep :parameters (?x ?d - item ?r1 ?r2 - slot)
            :precondition (and (dep ?x ?d) (idle ?x) (in-ram ?d) (ram ?r2) (next ?r1 ?r2))
            :effect (and (not (idle ?x)) (in-ram ?x) (unpinned ?x)
                         (not (ram ?r2)) (ram ?r1)))
          (:action unpin :parameters (?x - item)
            :precondition (and (in-ram ?x) (pinned ?x))
            :effect (and (not (pinned ?x)) (unpinned ?x)))
          (:action release-u :parameters (?x - item ?r1 ?r2 - slot)
            :precondition (and (in-ram ?x) (unpinned ?x) (ram ?r1) (next ?r1 ?r2))
            :effect (and (not (in-ram ?x)) (not (unpinned ?x)) (idle ?x)
                         (not (ram ?r1)) (ram ?r2)))
          (:action save :parameters (?x - item)
            :precondition (in-ram ?x)
            :effect (saved ?x))
          (:action finish-tail :parameters (?y - tail)
            :precondition (saved x3)
            :effect (tail-done ?y)))
    )";
    const std::string prob_str = R"(
        (define (problem p-ram-mono)
          (:domain ram-mono-agenda)
          (:objects x1 x2 x3 - item
                    r0 r1 r2 - slot
                    y1 y2 y3 y4 y5 y6 y7 y8 y9 - tail)
          (:init (ram r2) (next r0 r1) (next r1 r2)
                 (idle x1) (idle x2) (idle x3)
                 (is-p x1) (is-u x2) (dep x3 x2))
          (:goal (and (saved x1) (saved x2) (saved x3)
                      (tail-done y1) (tail-done y2) (tail-done y3)
                      (tail-done y4) (tail-done y5) (tail-done y6)
                      (tail-done y7) (tail-done y8) (tail-done y9))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard);

    SearchResult res_off;
    const bool ok_off = try_agenda(task, guard, res_off, true, /*use_v24_agenda=*/false);
    REQ(!ok_off,
        "plain relaxed-plan agenda (use_v24_agenda=false) must fail on reversible-RAM cycle");

    SearchResult res_on;
    const bool ok_on = try_agenda(task, guard, res_on, true, /*use_v24_agenda=*/true);
    REQ(ok_on && res_on.status == SearchStatus::Solved,
        "monotonic-goal concrete single-goal GBFS fallback (use_v24_agenda=true) must solve");
    REQ(verify_grounded_plan(task, res_on), "v24 agenda monotonic-fallback plan must verify");
}

void test_v24_p5_edf_and_ffd_ordering() {
    // 5b-i. EDF deadline-ordered task (12 jobs j1..j12 with deadlines t1..t12 listed in
    //       adversarial reverse order). Tested in both try_agenda and run_lifted.
    const std::string dom_edf = R"(
        (define (domain edf-jobs)
          (:requirements :typing :strips)
          (:types job time)
          (:predicates
            (now ?t - time)
            (next ?t1 ?t2 - time)
            (before-eq ?t1 ?t2 - time)
            (deadline ?j - job ?t - time)
            (raw ?j - job)
            (ready ?j - job)
            (done ?j - job ?t - time))
          (:action prep :parameters (?j - job)
            :precondition (raw ?j)
            :effect (and (not (raw ?j)) (ready ?j)))
          (:action do-job :parameters (?j - job ?t1 ?t2 ?dl - time)
            :precondition (and (ready ?j) (now ?t1) (next ?t1 ?t2)
                               (deadline ?j ?dl) (before-eq ?t2 ?dl))
            :effect (and (not (ready ?j)) (not (now ?t1)) (now ?t2) (done ?j ?dl))))
    )";
    std::string prob_edf =
        "(define (problem p-edf) (:domain edf-jobs)\n"
        "  (:objects j1 j2 j3 j4 j5 j6 j7 j8 j9 j10 j11 j12 - job\n"
        "            t0 t1 t2 t3 t4 t5 t6 t7 t8 t9 t10 t11 t12 - time)\n"
        "  (:init (now t0)\n";
    for (int i = 0; i < 12; ++i) {
        prob_edf += "    (next t" + std::to_string(i) + " t" + std::to_string(i + 1) + ")\n";
    }
    // j1..j6 (smallest fact_ids) have loose deadline t12; j7..j12 have tight deadline t6.
    // Because any single loose job still leaves t1..t6 reachable for j7..j12,
    // Koehler-Hoffmann finds no ordering edge; fact_id/goal order exhausts t0..t6
    // on loose jobs unless EDF prioritizes deadline t6 before t12.
    for (int i = 1; i <= 12; ++i) {
        const int dl = (i <= 6) ? 12 : 6;
        prob_edf += "    (raw j" + std::to_string(i) + ") (deadline j" + std::to_string(i) +
                    " t" + std::to_string(dl) + ")\n";
        for (int k = i; k <= 12; ++k) {
            prob_edf += "    (before-eq t" + std::to_string(i) + " t" + std::to_string(k) + ")\n";
        }
    }
    prob_edf += "  )\n  (:goal (and";
    for (int i = 1; i <= 12; ++i) {
        const int dl = (i <= 6) ? 12 : 6;
        prob_edf += " (done j" + std::to_string(i) + " t" + std::to_string(dl) + ")";
    }
    prob_edf += ")))\n";

    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto dom = parse_domain_str(dom_edf);
        auto prob = parse_problem_str(prob_edf);
        Task task = ground_task(dom, prob, guard);

        SearchResult ag_off;
        REQ(!try_agenda(task, guard, ag_off, true, /*use_v24_agenda=*/false),
            "without EDF ordering, adversarial reverse deadlines must fail in try_agenda");

        SearchResult ag_on;
        REQ(try_agenda(task, guard, ag_on, true, /*use_v24_agenda=*/true) &&
                ag_on.status == SearchStatus::Solved,
            "with EDF ordering (use_v24_agenda=true), try_agenda must solve reverse deadlines");
        REQ(verify_grounded_plan(task, ag_on), "grounded EDF agenda plan must verify");

        LiftedOptions lopt;
        lopt.run_agenda = true;
        lopt.run_gbfs = false;
        lopt.v24_lifted = true;
        SearchResult lres = run_lifted(dom, prob, guard, lopt);
        REQ(lres.status == SearchStatus::Solved,
            "run_lifted with v24_lifted=true EDF must solve adversarial deadline task in lifted agenda");
        REQ(verify_grounded_plan(task, lres), "lifted EDF plan must validate against grounded task");
    }

    // 5b-ii. FFD decreasing-chain finite-capacity bin-packing task:
    //        5 bins of capacity 4 (c4->c3->c2->c1->c0); 8 small items (size 1) listed BEFORE
    //        4 large items (size 3). Small-first fails under both round-robin and first-fit,
    //        while FFD (large-first) solves deterministically in both try_agenda and run_lifted.
    const std::string dom_ffd = R"(
        (define (domain ffd-bins)
          (:requirements :typing :strips)
          (:types item bin cap)
          (:predicates
            (cap-at ?b - bin ?c - cap)
            (next ?c1 ?c2 - cap)
            (size1 ?i - item)
            (size3 ?i - item)
            (raw ?i - item)
            (ready ?i - item)
            (packed ?i - item))
          (:action prep :parameters (?i - item)
            :precondition (raw ?i)
            :effect (and (not (raw ?i)) (ready ?i)))
          (:action pack1 :parameters (?i - item ?b - bin ?c0 ?c1 - cap)
            :precondition (and (size1 ?i) (ready ?i) (cap-at ?b ?c1) (next ?c0 ?c1))
            :effect (and (not (ready ?i)) (packed ?i)
                         (not (cap-at ?b ?c1)) (cap-at ?b ?c0)))
          (:action pack3 :parameters (?i - item ?b - bin ?c0 ?c1 ?c2 ?c3 - cap)
            :precondition (and (size3 ?i) (ready ?i) (cap-at ?b ?c3)
                               (next ?c0 ?c1) (next ?c1 ?c2) (next ?c2 ?c3))
            :effect (and (not (ready ?i)) (packed ?i)
                         (not (cap-at ?b ?c3)) (cap-at ?b ?c0))))
    )";
    const std::string prob_ffd = R"(
        (define (problem p-ffd)
          (:domain ffd-bins)
          (:objects s1 s2 s3 s4 s5 s6 s7 s8 l1 l2 l3 l4 - item
                    b1 b2 b3 b4 b5 - bin
                    c0 c1 c2 c3 c4 - cap)
          (:init (next c0 c1) (next c1 c2) (next c2 c3) (next c3 c4)
                 (cap-at b1 c4) (cap-at b2 c4) (cap-at b3 c4) (cap-at b4 c4) (cap-at b5 c4)
                 (raw s1) (raw s2) (raw s3) (raw s4) (raw s5) (raw s6) (raw s7) (raw s8)
                 (size1 s1) (size1 s2) (size1 s3) (size1 s4)
                 (size1 s5) (size1 s6) (size1 s7) (size1 s8)
                 (raw l1) (raw l2) (raw l3) (raw l4)
                 (size3 l1) (size3 l2) (size3 l3) (size3 l4))
          (:goal (and (packed s1) (packed s2) (packed s3) (packed s4)
                      (packed s5) (packed s6) (packed s7) (packed s8)
                      (packed l1) (packed l2) (packed l3) (packed l4))))
    )";

    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto dom = parse_domain_str(dom_ffd);
        auto prob = parse_problem_str(prob_ffd);
        Task task = ground_task(dom, prob, guard);

        SearchResult ag_off;
        REQ(!try_agenda(task, guard, ag_off, true, /*use_v24_agenda=*/false),
            "without FFD ordering, small-first bin packing must fail in try_agenda");

        SearchResult ag_on;
        REQ(try_agenda(task, guard, ag_on, true, /*use_v24_agenda=*/true) &&
                ag_on.status == SearchStatus::Solved,
            "with FFD ordering (use_v24_agenda=true), try_agenda must pack all 12 items");
        REQ(verify_grounded_plan(task, ag_on), "grounded FFD agenda plan must verify");

        LiftedOptions lopt;
        lopt.run_agenda = true;
        lopt.run_gbfs = false;
        lopt.v24_lifted = true;
        SearchResult lres = run_lifted(dom, prob, guard, lopt);
        REQ(lres.status == SearchStatus::Solved,
            "run_lifted with v24_lifted=true FFD must solve adversarial bin-packing task in lifted agenda");
        REQ(verify_grounded_plan(task, lres), "lifted FFD plan must validate against grounded task");
    }
}

// ============================================================================
// Pillar 6 (v24_portfolio):
//   6a. RestartPolicy patience_override behavior & InitialContinuation
//       rolling_progress=true with 2 grants.
//   6b. SearchPhase::LmFreeDiverse / run_gbfs with v24_portfolio=true solves
//       cleanly and verifies.
// ============================================================================
void test_v24_p6_restart_and_continuation() {
    // 1. RestartPolicy patience_override
    {
        RestartPolicy def_pol(SearchPhase::Default, 0.0, 100.0, true, 0.0, 0.0, 0.0);
        REQ(def_pol.enabled(), "default RestartPolicy must be enabled");
        REQ(!def_pol.should_restart(5.0, false),
            "without patience_override, default patience on 100s budget is 10s");
        REQ(def_pol.should_restart(10.0, false),
            "default policy restarts at 10s without progress");

        RestartPolicy ovr_pol(SearchPhase::Default, 0.0, 100.0, true, 0.0, 0.0,
                              /*patience_override=*/3.0);
        REQ(ovr_pol.enabled(), "patience_override RestartPolicy must be enabled");
        REQ(!ovr_pol.should_restart(2.5, false), "must not restart before 3.0s override");
        REQ(ovr_pol.should_restart(3.0, false), "must restart at 3.0s patience_override");
        ovr_pol.progress(2.5);
        REQ(!ovr_pol.should_restart(5.0, false), "progress(2.5) resets 3.0s patience timer");
        REQ(ovr_pol.should_restart(5.5, false), "restarts 3.0s after progress(2.5)");
        REQ(!ovr_pol.should_restart(98.0, false),
            "must leave at least one patience interval (3.0s) before deadline 100s");

        RestartPolicy lmfree_pol(SearchPhase::LmFreeDiverse, 0.0, 50.0, true, 0.0, 0.0, 4.0);
        REQ(lmfree_pol.enabled(), "SearchPhase::LmFreeDiverse RestartPolicy must be enabled");
        REQ(!lmfree_pol.should_restart(3.5, false) && lmfree_pol.should_restart(4.0, false),
            "LmFreeDiverse honors patience_override=4.0");
    }

    // 2. InitialContinuation rolling_progress=true with 2 grants
    {
        // Control: rolling_progress=false rejects switching metrics (goals in W1, landmarks in W2)
        InitialContinuation strict_cont(0.0, 10.0, 60.0, InitialRecord{10, 10, 10.0},
                                        /*reserve_frac=*/0.5, /*max_grants=*/2,
                                        /*rolling_progress=*/false);
        REQ(strict_cont.active(), "strict InitialContinuation must be active");
        strict_cont.observe(InitialRecord{9, 10, 10.0});
        REQ(!strict_cont.poll(5.0, false), "first half-window establishes baseline only");
        strict_cont.observe(InitialRecord{9, 8, 10.0}); // landmarks improved, goals flat
        REQ(!strict_cont.poll(10.0, false) && strict_cont.grants() == 0,
            "rolling_progress=false must not grant when different metric improves");

        // v24: rolling_progress=true with max_grants=2 grants when ANY metric improves per window
        InitialContinuation roll_cont(0.0, 10.0, 60.0, InitialRecord{10, 10, 10.0},
                                      /*reserve_frac=*/0.5, /*max_grants=*/2,
                                      /*rolling_progress=*/true);
        REQ(roll_cont.active() && roll_cont.max_grants() == 2,
            "rolling InitialContinuation must be active with max_grants=2");
        roll_cont.observe(InitialRecord{9, 10, 10.0}); // W1: goals improved
        REQ(!roll_cont.poll(5.0, false), "first half-window never grants prematurely");

        roll_cont.observe(InitialRecord{9, 8, 10.0}); // W2: landmarks improved -> Grant 1
        REQ(roll_cont.poll(10.0, false), "rolling_progress=true must issue Grant 1 on landmark drop");
        REQ(roll_cont.grants() == 1 && std::abs(roll_cont.until() - 15.0) < 1e-9,
            "Grant 1 must advance until() from 10 to 15");

        roll_cont.observe(InitialRecord{9, 8, 7.0}); // W3: ff improved -> Grant 2
        REQ(roll_cont.poll(15.0, false), "rolling_progress=true must issue Grant 2 on ff drop");
        REQ(roll_cont.grants() == 2 && std::abs(roll_cont.until() - 20.0) < 1e-9,
            "Grant 2 must advance until() from 15 to 20");

        roll_cont.observe(InitialRecord{8, 8, 7.0}); // W4: cap at 2 grants!
        REQ(!roll_cont.poll(20.0, false) && !roll_cont.active() && roll_cont.grants() == 2,
            "rolling_progress=true must stop strictly after max_grants=2");

        // Flat window under rolling_progress=true still stops immediately
        InitialContinuation flat_cont(0.0, 10.0, 60.0, InitialRecord{10, 10, 10.0},
                                      0.5, 2, /*rolling_progress=*/true);
        flat_cont.observe(InitialRecord{9, 10, 10.0});
        REQ(!flat_cont.poll(5.0, false), "first window establishes trend");
        REQ(!flat_cont.poll(10.0, false) && !flat_cont.active() && flat_cont.grants() == 0,
            "flat window must not earn a grant even with rolling_progress=true");
    }
}

void test_v24_p6_portfolio_search() {
    // Landmark-rich multi-goal logistics-style task solved under v24_portfolio=true
    const std::string dom_str = R"(
        (define (domain port-task)
          (:requirements :typing :strips)
          (:types pkg loc)
          (:predicates
            (at ?p - pkg ?l - loc)
            (in-veh ?p - pkg)
            (veh-at ?l - loc)
            (road ?a ?b - loc)
            (sealed ?p - pkg))
          (:action drive :parameters (?a ?b - loc)
            :precondition (and (veh-at ?a) (road ?a ?b))
            :effect (and (not (veh-at ?a)) (veh-at ?b)))
          (:action load :parameters (?p - pkg ?l - loc)
            :precondition (and (veh-at ?l) (at ?p ?l))
            :effect (and (not (at ?p ?l)) (in-veh ?p)))
          (:action unload :parameters (?p - pkg ?l - loc)
            :precondition (and (veh-at ?l) (in-veh ?p))
            :effect (and (not (in-veh ?p)) (at ?p ?l)))
          (:action seal :parameters (?p - pkg ?l - loc)
            :precondition (at ?p ?l)
            :effect (sealed ?p)))
    )";
    const std::string prob_str = R"(
        (define (problem p-port)
          (:domain port-task)
          (:objects p1 p2 p3 - pkg
                    l0 l1 l2 l3 - loc)
          (:init (veh-at l0)
                 (at p1 l0) (at p2 l1) (at p3 l2)
                 (road l0 l1) (road l1 l0)
                 (road l1 l2) (road l2 l1)
                 (road l2 l3) (road l3 l2))
          (:goal (and (at p1 l3) (at p2 l3) (at p3 l0)
                      (sealed p1) (sealed p2) (sealed p3))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard);

    // 1. Full v24_portfolio=true run
    {
        ProbeOptions probes;
        probes.agenda = false;
        probes.v24_portfolio = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Solved, "v24_portfolio=true full search must solve");
        REQ(verify_grounded_plan(task, res), "v24_portfolio=true plan must verify");
    }

    // 2. GBFS-only path with v24_portfolio=true (exercises v24 continuation + queue setup directly)
    {
        ProbeOptions probes;
        probes.agenda = false;
        probes.bfws = false;
        probes.red_black = false;
        probes.decoupled = false;
        probes.v24_portfolio = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Solved, "GBFS with v24_portfolio=true must solve");
        REQ(verify_grounded_plan(task, res), "GBFS v24_portfolio=true plan must verify");
    }
}

} // namespace

int main() {
    test_v24_p1_aux_axiom_factoring();
    test_v24_p1_axiom_simplify_and_min_layer();
    test_v24_p1_forced_prefix_and_lm_only_recursive();
    test_v24_p2_ground_opt();
    test_v24_p2_heuristic_rpg_and_ce_gate();
    test_v24_p2_forced_chain_contraction();
    test_v24_p3_fdr_complement_lock_arity3();
    test_v24_p3_red_black_ce_and_wildcards();
    test_v24_p4_acyclic_forced_propagation();
    test_v24_p4_monotone_blocker_capacity();
    test_v24_p4_one_trip_carrier_entry_cut();
    test_v24_p5_monotonic_agenda_gbfs_fallback();
    test_v24_p5_edf_and_ffd_ordering();
    test_v24_p6_restart_and_continuation();
    test_v24_p6_portfolio_search();
    std::cout << "test_v24_features PASSED\n";
    return 0;
}
