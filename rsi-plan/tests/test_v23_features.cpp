#include "acyclic_deadends.hpp"
#include "bfws.hpp"
#include "decoupled.hpp"
#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "heuristic.hpp"
#include "landmarks.hpp"
#include "lifted.hpp"
#include "parser.hpp"
#include "potential_deadends.hpp"
#include "red_black.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "successor_generator.hpp"
#include "task.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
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
                      bool v23_gate = true) {
    auto dom = parse_domain_str(dom_str);
    auto prob = parse_problem_str(prob_str);
    return ground_task(dom, prob, guard, true, v22_bwd, v23_gate);
}

// 1. Forced-prefix re-rooting: exact plan reconstruction, cost preservation,
//    cycle unsolvability, and axiom re-evaluation after prefix.
void test_v23_forced_prefix_reroot() {
    const std::string dom_str = R"(
        (define (domain forced-ax)
          (:requirements :strips :action-costs :derived-predicates)
          (:predicates (s0) (s1) (s2) (g) (ready) (safe))
          (:functions (total-cost))
          (:derived (safe) (and (s1) (ready)))
          (:action step1 :parameters ()
            :precondition (s0)
            :effect (and (not (s0)) (s1) (increase (total-cost) 5)))
          (:action step2a :parameters ()
            :precondition (s1)
            :effect (and (ready) (increase (total-cost) 3)))
          (:action step2b :parameters ()
            :precondition (s1)
            :effect (and (s2) (increase (total-cost) 2)))
          (:action finish :parameters ()
            :precondition (safe)
            :effect (and (g) (increase (total-cost) 7))))
    )";
    const std::string prob_str = R"(
        (define (problem p1)
          (:domain forced-ax)
          (:init (s0) (= (total-cost) 0))
          (:goal (g))
          (:metric minimize (total-cost)))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, prob_str, guard);
        ProbeOptions probes;
        probes.agenda = false;
        probes.v23_axioms = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Solved, "forced-prefix axiom task must solve");
        REQ(verify_grounded_plan(task, res), "forced-prefix plan must verify from s0");
        REQ(std::abs(res.plan_cost - 15.0) < 1e-6, "forced-prefix plan cost must include prefix cost 5+3+7=15");
    }

    // Deterministic non-goal cycle must immediately prove unsolvable.
    const std::string dom_cyc = R"(
        (define (domain forced-cyc)
          (:requirements :strips)
          (:predicates (a) (b) (g))
          (:action ab :parameters () :precondition (a) :effect (and (not (a)) (b)))
          (:action ba :parameters () :precondition (b) :effect (and (not (b)) (a))))
    )";
    const std::string prob_cyc = R"(
        (define (problem pcyc)
          (:domain forced-cyc)
          (:init (a))
          (:goal (g)))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_cyc, prob_cyc, guard);
        ProbeOptions probes;
        probes.agenda = false;
        probes.v23_axioms = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Unsolvable, "deterministic forced cycle must prove unsolvable");
    }
}

// 2. Acyclic-DTG one-shot resource counting & forced-parity dead-end detector:
//    must prune provable dead ends (including multi-valued negative goals) and
//    NEVER falsely prune a solvable state.
void test_v23_acyclic_oneshot_deadends() {
    // 2-vertex parity graph: each vertex has deg0 -> deg1 -> deg2, goal is (not (deg1 v))
    // (i.e. G_v = {deg0, deg2}), plus cell c needs deg2 via edges e1, e2, e3.
    const std::string dom_str = R"(
        (define (domain parity-edges)
          (:requirements :strips :negative-preconditions)
          (:predicates
            (e-avail ?e) (e-used ?e)
            (deg0 ?v) (deg1 ?v) (deg2 ?v)
            (inc ?e ?v))
          (:action use-edge-01 :parameters (?e ?u ?v)
            :precondition (and (e-avail ?e) (inc ?e ?u) (inc ?e ?v) (deg0 ?u) (deg0 ?v))
            :effect (and (not (e-avail ?e)) (e-used ?e)
                         (not (deg0 ?u)) (deg1 ?u)
                         (not (deg0 ?v)) (deg1 ?v)))
          (:action use-edge-12 :parameters (?e ?u ?v)
            :precondition (and (e-avail ?e) (inc ?e ?u) (inc ?e ?v) (deg1 ?u) (deg1 ?v))
            :effect (and (not (e-avail ?e)) (e-used ?e)
                         (not (deg1 ?u)) (deg2 ?u)
                         (not (deg1 ?v)) (deg2 ?v))))
    )";
    // Solvable: 2 parallel edges e1, e2 between v1 and v2, goal (deg2 v1) & (not (deg1 v2))
    const std::string prob_solv = R"(
        (define (problem p-solv)
          (:domain parity-edges)
          (:objects e1 e2 v1 v2)
          (:init (e-avail e1) (e-avail e2)
                 (inc e1 v1) (inc e1 v2) (inc e2 v1) (inc e2 v2)
                 (deg0 v1) (deg0 v2))
          (:goal (and (deg2 v1) (not (deg1 v2)))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, prob_solv, guard);
        FDREncoder fdr(task, guard);
        AcyclicOneShotDeadEndDetector det(task, fdr, guard);
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det.is_dead_end(pk.data()), "solvable parity instance must NOT be marked dead end");
        SearchResult res = run_gbfs(task, guard);
        REQ(res.status == SearchStatus::Solved, "solvable parity instance must solve");
        REQ(verify_grounded_plan(task, res), "solvable parity plan must verify");
    }

    // Unsolvable: only 1 edge e1 between v1 and v2, goal (deg2 v1) & (not (deg1 v2))
    const std::string prob_unsolv = R"(
        (define (problem p-unsolv)
          (:domain parity-edges)
          (:objects e1 v1 v2)
          (:init (e-avail e1)
                 (inc e1 v1) (inc e1 v2)
                 (deg0 v1) (deg0 v2))
          (:goal (and (deg2 v1) (not (deg1 v2)))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, prob_unsolv, guard);
        FDREncoder fdr(task, guard);
        AcyclicOneShotDeadEndDetector det(task, fdr, guard);
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(det.is_active(), "acyclic one-shot detector should activate on parity-edges");
        REQ(det.is_dead_end(pk.data()), "1-edge deg2 target must be proven dead end by one-shot counting");
    }
}

// 3. Koehler-Hoffmann reasonable goal ordering in grounded agenda & lifted agenda:
//    construct a 12-block tower presented in adversarial top-down goal order.
void test_v23_goal_ordering() {
    const std::string dom_bw = R"(
        (define (domain bw-order)
          (:requirements :strips)
          (:predicates (on ?x ?y) (ontable ?x) (clear ?x) (holding ?x) (handempty))
          (:action pick-up :parameters (?x)
            :precondition (and (clear ?x) (ontable ?x) (handempty))
            :effect (and (not (ontable ?x)) (not (clear ?x)) (not (handempty)) (holding ?x)))
          (:action put-down :parameters (?x)
            :precondition (holding ?x)
            :effect (and (not (holding ?x)) (clear ?x) (handempty) (ontable ?x)))
          (:action stack :parameters (?x ?y)
            :precondition (and (holding ?x) (clear ?y))
            :effect (and (not (holding ?x)) (not (clear ?y)) (clear ?x) (handempty) (on ?x ?y)))
          (:action unstack :parameters (?x ?y)
            :precondition (and (on ?x ?y) (clear ?x) (handempty))
            :effect (and (holding ?x) (clear ?y) (not (clear ?x)) (not (handempty)) (not (on ?x ?y)))))
    )";
    // Adversarial top-down goal order: 13-block tower (12 goals -> triggers grounded agenda)
    const std::string prob_bw = R"(
        (define (problem p13)
          (:domain bw-order)
          (:objects b1 b2 b3 b4 b5 b6 b7 b8 b9 b10 b11 b12 b13)
          (:init (handempty)
                 (ontable b1) (clear b1) (ontable b2) (clear b2) (ontable b3) (clear b3)
                 (ontable b4) (clear b4) (ontable b5) (clear b5) (ontable b6) (clear b6)
                 (ontable b7) (clear b7) (ontable b8) (clear b8) (ontable b9) (clear b9)
                 (ontable b10) (clear b10) (ontable b11) (clear b11) (ontable b12) (clear b12)
                 (ontable b13) (clear b13))
          (:goal (and (on b13 b12) (on b12 b11) (on b11 b10) (on b10 b9) (on b9 b8)
                      (on b8 b7) (on b7 b6) (on b6 b5) (on b5 b4)
                      (on b4 b3) (on b3 b2) (on b2 b1))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_bw, prob_bw, guard);
        SearchResult ag_res;
        bool ok = try_agenda(task, guard, ag_res, true);
        REQ(ok && ag_res.status == SearchStatus::Solved,
            "Koehler-Hoffmann goal ordering must solve 13-block top-down tower in grounded agenda");
        REQ(verify_grounded_plan(task, ag_res), "grounded agenda tower plan must verify");
        REQ(ag_res.plan.size() == 24ULL, "13-block tower from table should take exactly 24 actions");
    }
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto dom = parse_domain_str(dom_bw);
        auto prob = parse_problem_str(prob_bw);
        SearchResult lag_res;
        bool ok = try_lifted_agenda(dom, prob, guard, 5.0, lag_res, false, true, true, 2.0, true, true);
        REQ(ok && lag_res.status == SearchStatus::Solved,
            "Koehler-Hoffmann goal ordering must solve 13-block top-down tower in lifted agenda");
    }
}

// 4. Red-Black multi-valued negative goals & fixed v22 RB regressions.
void test_v23_red_black_neg_goals() {
    const std::string dom_str = R"(
        (define (domain mv-neg)
          (:requirements :strips :negative-preconditions)
          (:predicates (s0) (s1) (s2) (k))
          (:action a01 :parameters () :precondition (s0) :effect (and (not (s0)) (s1)))
          (:action a12 :parameters () :precondition (and (s1) (k)) :effect (and (not (s1)) (s2)))
          (:action getk :parameters () :precondition (s1) :effect (k)))
    )";
    const std::string prob_str = R"(
        (define (problem pmv)
          (:domain mv-neg)
          (:init (s0))
          (:goal (and (not (s0)) (not (s1)))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, prob_str, guard);
        ProbeOptions probes;
        probes.agenda = false;
        probes.rb_only = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Solved || res.status == SearchStatus::ResourceLimit,
            "RB must handle multi-valued negative goals cleanly");
        if (res.status == SearchStatus::Solved) {
            REQ(verify_grounded_plan(task, res), "RB multi-valued neg-goal plan must verify");
        }
        // Full search must solve and verify.
        ProbeOptions full_p;
        full_p.agenda = false;
        SearchResult res2 = run_gbfs(task, guard, true, true, full_p);
        REQ(res2.status == SearchStatus::Solved && verify_grounded_plan(task, res2),
            "full search on multi-valued neg goal must solve and verify");
    }
}

// 5. Invariant-preserving backward-pruning gate: must NOT commit minor (<30% CE, 0-op) trims
//    that shatter exact-1 SAS+ mutex groups.
void test_v23_bwd_prune_gate() {
    const std::string dom_str = R"(
        (define (domain ce-mutex-gate)
          (:requirements :strips :conditional-effects)
          (:predicates (at-lv ?x ?l) (go ?x) (done))
          (:action step :parameters (?x)
            :precondition (go ?x)
            :effect (and (when (at-lv ?x l0) (and (not (at-lv ?x l0)) (at-lv ?x l1)))
                         (when (at-lv ?x l1) (and (not (at-lv ?x l1)) (at-lv ?x l2)))
                         (when (at-lv ?x l2) (and (not (at-lv ?x l2)) (at-lv ?x l3)))
                         (when (at-lv ?x l3) (and (not (at-lv ?x l3)) (at-lv ?x l4)))
                         (when (at-lv ?x l4) (and (not (at-lv ?x l4)) (at-lv ?x l5)))))
          (:action finish :parameters (?x)
            :precondition (at-lv ?x l4)
            :effect (done)))
    )";
    const std::string prob_str = R"(
        (define (problem p1)
          (:domain ce-mutex-gate)
          (:objects p1 l0 l1 l2 l3 l4 l5)
          (:init (go p1) (at-lv p1 l0))
          (:goal (done)))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task t_off = parse_and_ground(dom_str, prob_str, guard, false, true);
        Task t_gated = parse_and_ground(dom_str, prob_str, guard, true, true);
        // Only 1/5 CEs (20%) and 0/2 ops are irrelevant, so v23_bwd_gate skips the minor trim!
        REQ(t_gated.operators.size() == t_off.operators.size(), "both ops retained");
        REQ(t_gated.num_base_facts == t_off.num_base_facts,
            "v23 gate must skip minor (<30% CE, 0-op) fact trims");
        SearchResult res = run_gbfs(t_gated, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(t_gated, res),
            "gated CE task must solve and verify");
    }
}

} // namespace

int main() {
    test_v23_forced_prefix_reroot();
    test_v23_acyclic_oneshot_deadends();
    test_v23_goal_ordering();
    test_v23_red_black_neg_goals();
    test_v23_bwd_prune_gate();
    std::cout << "test_v23_features PASSED\n";
    return 0;
}
