#include "decoupled.hpp"
#include "fast_axioms.hpp"
#include "fdr.hpp"
#include "grounder.hpp"
#include "heuristic.hpp"
#include "landmarks.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "search.hpp"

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

bool verify_plan(const Task& task, const std::vector<std::string>& plan) {
    WorkingState ws = task.initial_state;
    if (task.has_axioms()) task.evaluate_axioms(ws);
    WorkingState nxt(task.num_facts);
    std::vector<int> fired;
    for (const auto& step : plan) {
        int found = -1;
        for (std::size_t i = 0; i < task.operators.size(); ++i) {
            if (task.op_name(static_cast<int>(i)) == step &&
                task.is_applicable(task.operators[i], ws)) {
                found = static_cast<int>(i);
                break;
            }
        }
        if (found < 0) return false;
        task.apply(task.operators[static_cast<std::size_t>(found)], ws, nxt, fired);
        ws = nxt;
        if (task.has_axioms()) task.evaluate_axioms(ws);
    }
    return task.is_goal(ws);
}

// 1. Multi-variable atom-tuple join grounding & compiled simple action template with action costs
void test_tuple_join_and_compiled_action() {
    const std::string dom = R"(
(define (domain tuple-join-test)
  (:requirements :strips :typing :action-costs :negative-preconditions)
  (:types node coord)
  (:predicates
    (at ?n - node ?x ?y - coord)
    (adj ?x1 ?y1 ?x2 ?y2 - coord)
    (free ?x ?y - coord)
    (visited ?n - node))
  (:functions (total-cost) (step-cost ?x ?y - coord))
  (:action slide
    :parameters (?n - node ?x1 ?y1 ?x2 ?y2 - coord)
    :precondition (and (at ?n ?x1 ?y1) (adj ?x1 ?y1 ?x2 ?y2) (free ?x2 ?y2) (not (visited ?n)))
    :effect (and (not (at ?n ?x1 ?y1)) (free ?x1 ?y1)
                 (at ?n ?x2 ?y2) (not (free ?x2 ?y2))
                 (visited ?n)
                 (increase (total-cost) (step-cost ?x2 ?y2)))))
)";
    std::ostringstream pss;
    pss << "(define (problem p1) (:domain tuple-join-test)\n  (:objects n1 n2 - node ";
    for (int i = 0; i < 20; ++i) pss << "c" << i << " ";
    pss << "- coord)\n"
        << "  (:init (= (total-cost) 0)\n"
        << "         (= (step-cost c1 c2) 7) (= (step-cost c3 c4) 11)\n"
        << "         (at n1 c0 c0) (at n2 c2 c2)\n"
        << "         (adj c0 c0 c1 c2) (adj c2 c2 c3 c4)\n"
        << "         (free c1 c2) (free c3 c4))\n"
        << "  (:goal (and (at n1 c1 c2) (at n2 c3 c4)))\n"
        << "  (:metric minimize (total-cost)))\n";
    const std::string prob = pss.str();

    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    check(task.operators.size() == 2, "tuple join grounds exactly 2 reachable ops");
    SearchResult res = run_gbfs(task, guard);
    check(res.status == SearchStatus::Solved, "tuple join solved");
    check(std::abs(res.plan_cost - 18.0) < 1e-6, "compiled fluent action cost == 18");
    check(verify_plan(task, res.plan), "tuple join plan valid");
    std::cout << "[PASS] test_tuple_join_and_compiled_action\n";
}

// 2. Backward relevance pruning of stratified axioms + negative derived predicate guidance
void test_axiom_pruning_and_neg_derived_guidance() {
    const std::string dom = R"(
(define (domain psr-mini)
  (:requirements :adl :derived-predicates)
  (:types dev)
  (:predicates
    (closed ?x - dev)
    (faulty ?x - dev)
    (link ?x ?y - dev)
    (unsafe ?x - dev)
    (affected ?x - dev)
    (unused-derived ?x ?y - dev))
  (:derived (unused-derived ?x - dev ?y - dev)
    (and (closed ?x) (link ?x ?y)))
  (:derived (unsafe ?x - dev)
    (and (closed ?x)
         (or (faulty ?x)
             (exists (?y - dev) (and (link ?x ?y) (unsafe ?y))))))
  (:derived (affected ?x - dev)
    (unsafe ?x))
  (:action open-dev
    :parameters (?x - dev)
    :precondition (closed ?x)
    :effect (not (closed ?x))))
)";
    const std::string prob = R"(
(define (problem p1)
  (:domain psr-mini)
  (:objects d1 d2 d3 d4 - dev)
  (:init (closed d1) (closed d2) (closed d3) (closed d4)
         (faulty d2) (link d1 d2) (link d2 d3) (link d3 d4))
  (:goal (and (not (affected d1)) (not (affected d2)))))
)";
    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);

    // Unused derived predicate (unused-derived) must be pruned completely!
    for (const auto& fn : task.fact_names) {
        check(fn.find("unused-derived") == std::string::npos, "irrelevant derived fact pruned");
    }

    WorkingState ws0 = task.initial_state;
    task.evaluate_axioms(ws0);
    FDREncoder fdr(task, guard, nullptr);
    LandmarkGraph lm(task, guard, &fdr, nullptr);
    Heuristic h(task, false);
    std::vector<int> pff, plm;
    const double h0 = h.evaluate(ws0, guard, pff);
    check(std::isfinite(h0) && h0 >= 1.0, "neg derived h_FF finite and informative");
    check(!pff.empty(), "neg derived h_FF produces preferred operators");
    check(lm.is_active() && lm.num_landmarks() >= 2, "neg derived landmarks active");
    std::vector<std::uint64_t> reached(lm.num_words(), 0ULL);
    const int hlm0 = lm.evaluate_root(ws0, reached.data(), plm);
    check(hlm0 >= 2, "neg derived h_LM counts unsatisfied negative derived goals");

    SearchResult res = run_gbfs(task, guard);
    check(res.status == SearchStatus::Solved, "psr-mini solved");
    check(verify_plan(task, res.plan), "psr-mini plan valid");
    std::cout << "[PASS] test_axiom_pruning_and_neg_derived_guidance hff=" << h0
              << " hlm=" << hlm0 << "\n";
}

// 3. Soundness test for incomplete negated derived predicate:
//    (unsafe d1) holds because (closed d1) AND (closed d2), where ONLY d2 can be opened (d1 is stuck closed!).
//    Common-guard rule only knows (not (closed d1)) -> (not (unsafe d1)), which cannot fire;
//    two-pass fallback MUST prevent a false DEAD_END and allow solving by opening d2!
void test_incomplete_neg_derived_soundness() {
    const std::string dom = R"(
(define (domain neg-derived-sound)
  (:requirements :adl :derived-predicates)
  (:types dev)
  (:predicates
    (closed ?x - dev)
    (openable ?x - dev)
    (link ?x ?y - dev)
    (bad ?x - dev))
  (:derived (bad ?x - dev)
    (and (closed ?x)
         (exists (?y - dev) (and (link ?x ?y) (closed ?y)))))
  (:action open-dev
    :parameters (?x - dev)
    :precondition (and (closed ?x) (openable ?x))
    :effect (not (closed ?x))))
)";
    // Create 8 linked neighbors so hitting-set product > 16 -> forces incomplete common-guard fallback!
    const std::string prob = R"(
(define (problem p-sound)
  (:domain neg-derived-sound)
  (:objects d0 n1 n2 n3 n4 n5 n6 n7 n8 - dev)
  (:init (closed d0) (closed n1) (openable n1)
         (link d0 n1) (link d0 n2) (link d0 n3) (link d0 n4)
         (link d0 n5) (link d0 n6) (link d0 n7) (link d0 n8))
  (:goal (and (not (bad d0)))))
)";
    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    WorkingState ws0 = task.initial_state;
    task.evaluate_axioms(ws0);
    Heuristic h(task, false);
    std::vector<int> pref;
    const double h0 = h.evaluate(ws0, guard, pref);
    check(std::isfinite(h0), "incomplete neg-derived MUST NOT produce false DEAD_END");
    SearchResult res = run_gbfs(task, guard);
    check(res.status == SearchStatus::Solved, "solvable via non-common-guard path");
    check(verify_plan(task, res.plan), "soundness plan valid");
    std::cout << "[PASS] test_incomplete_neg_derived_soundness\n";
}

// 4. High-domain monotone center variable (> 256 values) in DecoupledEngine
void test_high_domain_monotone_center() {
    const std::string dom = R"(
(define (domain big-fuel-fork)
  (:requirements :strips :typing)
  (:types loc fuel pkg)
  (:predicates
    (at-t ?l - loc) (at-p ?p - pkg ?l - loc) (in-p ?p - pkg)
    (fuel-at ?f - fuel) (conn ?a ?b - loc) (dec ?f1 ?f2 - fuel))
  (:action drive
    :parameters (?a ?b - loc ?f1 ?f2 - fuel)
    :precondition (and (at-t ?a) (conn ?a ?b) (fuel-at ?f1) (dec ?f1 ?f2))
    :effect (and (not (at-t ?a)) (at-t ?b) (not (fuel-at ?f1)) (fuel-at ?f2)))
  (:action load
    :parameters (?p - pkg ?l - loc)
    :precondition (and (at-t ?l) (at-p ?p ?l))
    :effect (and (not (at-p ?p ?l)) (in-p ?p)))
  (:action unload
    :parameters (?p - pkg ?l - loc)
    :precondition (and (at-t ?l) (in-p ?p))
    :effect (and (not (in-p ?p)) (at-p ?p ?l))))
)";
    std::ostringstream pss;
    constexpr int F = 300;
    pss << "(define (problem p-bigfuel) (:domain big-fuel-fork)\n  (:objects l0 l1 l2 l3 - loc ";
    for (int i = 0; i <= F; ++i) pss << "f" << i << " ";
    pss << "- fuel p1 p2 - pkg)\n  (:init (at-t l0) (fuel-at f300)\n"
        << "         (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1) (conn l2 l3) (conn l3 l2)\n         ";
    for (int i = F; i >= 1; --i) pss << "(dec f" << i << " f" << (i - 1) << ") ";
    pss << "\n         (at-p p1 l0) (at-p p2 l1))\n  (:goal (and (at-p p1 l3) (at-p p2 l0))))\n";
    const std::string prob = pss.str();

    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    FDREncoder fdr(task, guard, nullptr);
    LandmarkGraph lm(task, guard, &fdr, nullptr);
    DecoupledEngine eng(task, fdr, lm, guard);
    check(eng.is_active(), "big fuel fork active");
    check(eng.num_sim_leaves() == 2, "big fuel sim leaves == 2");
    check(eng.num_monotone_center_vars() == 1, "big fuel monotone center detected for dom=301");
    SearchResult res;
    DecoupledOptions opts;
    opts.deadline_sec = 5.0;
    check(eng.run(task.initial_state, opts, res) && res.status == SearchStatus::Solved,
          "big fuel fork solved");
    check(verify_plan(task, res.plan), "big fuel fork plan valid");
    std::cout << "[PASS] test_high_domain_monotone_center len=" << res.plan.size() << "\n";
}

void test_fast_axiom_evaluator() {
    // Multi-stratum recursive + negated-derived problem with > 20 axioms to exercise watch-list engine
    const std::string dom = R"PDDL(
(define (domain fast-ax)
  (:requirements :strips :typing :derived-predicates :negative-preconditions)
  (:types node)
  (:predicates (edge ?a ?b - node) (src ?a - node) (blocked ?a - node)
               (reach ?a - node) (safe ?a - node))
  (:derived (reach ?a - node)
    (and (src ?a) (not (blocked ?a))))
  (:derived (reach ?b - node)
    (exists (?a - node) (and (reach ?a) (edge ?a ?b) (not (blocked ?b)))))
  (:derived (safe ?a - node)
    (not (reach ?a)))
  (:action toggle-block
    :parameters (?a - node)
    :precondition (not (blocked ?a))
    :effect (blocked ?a))
)
)PDDL";
    std::ostringstream prob;
    prob << "(define (problem p1) (:domain fast-ax) (:objects";
    for (int i = 0; i < 20; ++i) prob << " n" << i;
    prob << " - node) (:init (src n0)";
    for (int i = 0; i < 19; ++i) prob << " (edge n" << i << " n" << (i + 1) << ")";
    for (int i = 0; i < 18; i += 2) prob << " (edge n" << i << " n" << (i + 2) << ")";
    prob << ") (:goal (and (safe n19) (safe n15))))\n";

    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob.str());
    Task task = ground_task(d, p, guard);
    FastAxiomEvaluator fast_ev(task);
    check(fast_ev.is_active(), "FastAxiomEvaluator active");

    // Verify exact bit-for-bit equality against Task::evaluate_axioms across 64 distinct base states
    std::uint64_t rng = 0x123456789abcdefULL;
    for (int trial = 0; trial < 64; ++trial) {
        WorkingState ws_ref(task.num_facts);
        WorkingState ws_fast(task.num_facts);
        if (trial == 0) {
            ws_ref = task.initial_state;
        } else {
            for (int f = 0; f < task.num_base_facts; ++f) {
                rng ^= rng << 13;
                rng ^= rng >> 7;
                rng ^= rng << 17;
                if ((rng & 3ULL) != 0ULL) ws_ref.set(f);
            }
        }
        ws_fast = ws_ref;
        task.evaluate_axioms(ws_ref);
        fast_ev.evaluate(ws_fast);
        check(ws_ref.words == ws_fast.words, "FastAxiomEvaluator matches Task::evaluate_axioms exactly");
    }
    std::cout << "[PASS] test_fast_axiom_evaluator (64 states exact match)\n";
}

} // namespace

int main() {
    test_tuple_join_and_compiled_action();
    test_axiom_pruning_and_neg_derived_guidance();
    test_incomplete_neg_derived_soundness();
    test_high_domain_monotone_center();
    test_fast_axiom_evaluator();
    std::cout << "All v0.15 feature tests passed!\n";
    return 0;
}
