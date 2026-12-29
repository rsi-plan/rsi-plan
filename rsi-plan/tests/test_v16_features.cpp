#include "fixture_memory.hpp"
#include "bfws.hpp"
#include "decoupled.hpp"
#include "fdr.hpp"
#include "grounder.hpp"
#include "heuristic.hpp"
#include "landmarks.hpp"
#include "lifted.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "successor_generator.hpp"
#include "task.hpp"

#include <algorithm>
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

void verify_plan(const Task& task, const std::vector<std::string>& plan) {
    WorkingState ws = task.initial_state;
    WorkingState next_ws(task.num_facts);
    std::vector<int> fired;
    if (task.has_axioms()) task.evaluate_axioms(ws);
    for (const auto& step : plan) {
        int found = -1;
        for (int oi = 0; oi < static_cast<int>(task.operators.size()); ++oi) {
            if (task.op_name(oi) == step) {
                found = oi;
                break;
            }
        }
        REQ(found >= 0, "plan operator exists in task");
        const auto& op = task.operators[static_cast<std::size_t>(found)];
        REQ(task.is_applicable(op, ws), "plan operator is applicable");
        task.apply(op, ws, next_ws, fired);
        ws.words.swap(next_ws.words);
        if (task.has_axioms()) task.evaluate_axioms(ws);
    }
    REQ(task.is_goal(ws), "plan reaches goal");
}

// 1. Multi-mutex FDREncoder retention + RHW/HPS multi-mutex reasonable orderings + non-blocking reas_preds
void test_v16_multi_mutex_and_landmarks() {
    const std::string bw_dom = R"(
        (define (domain bw-v16)
          (:requirements :strips)
          (:predicates (on ?x ?y) (ontable ?x) (clear ?x) (handempty) (holding ?x))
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
    const std::string bw_prob = R"(
        (define (problem bw4) (:domain bw-v16)
          (:objects a b c d)
          (:init (handempty) (ontable a) (on b a) (on c b) (on d c) (clear d))
          (:goal (and (on a b) (on b c) (on c d))))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(bw_dom);
    auto p = parse_problem_str(bw_prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);
    FDREncoder fdr(task, guard, nullptr);

    // Overlapping mutex groups must be retained even without h^2!
    REQ(!fdr.mutex_groups().empty(), "FDREncoder retains overlapping mutex groups");
    int f_on_ab = -1, f_clear_b = -1, f_hold_a = -1, f_handempty = -1;
    for (int f = 0; f < task.num_base_facts; ++f) {
        if (task.fact_names[static_cast<std::size_t>(f)] == "(on a b)") f_on_ab = f;
        if (task.fact_names[static_cast<std::size_t>(f)] == "(clear b)") f_clear_b = f;
        if (task.fact_names[static_cast<std::size_t>(f)] == "(holding a)") f_hold_a = f;
        if (task.fact_names[static_cast<std::size_t>(f)] == "(handempty)") f_handempty = f;
    }
    REQ(f_on_ab >= 0 && f_clear_b >= 0 && f_hold_a >= 0 && f_handempty >= 0, "bw facts found");
    REQ(fdr.are_facts_mutex(f_on_ab, f_clear_b), "(on a b) and (clear b) are mutex via retained mutex groups");
    REQ(fdr.are_facts_mutex(f_hold_a, f_handempty), "(holding a) and (handempty) are mutex");

    // Multi-mutex HPS + RHW landmarks produce reasonable & natural orderings and evaluate cleanly
    LandmarkGraph lm(task, guard, &fdr, nullptr);
    REQ(lm.is_active(), "LandmarkGraph active on bw4");
    REQ(lm.num_natural_orderings() > 0, "LandmarkGraph extracts natural orderings on bw4");
    REQ(lm.num_reasonable_orderings() > 0, "LandmarkGraph extracts reasonable orderings on bw4");

    // Verify collect_preferred_ops(ws, &app) matches evaluate(ws, ..., pref)
    SuccessorGenerator sg(task, fdr);
    std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(task.initial_state, pk.data());
    std::vector<int> app;
    sg.generate_applicable(pk.data(), task.initial_state, app);

    std::vector<std::uint64_t> lm1(lm.num_words(), 0ULL), lm2(lm.num_words(), 0ULL);
    std::vector<int> pref1, pref2;
    const int h1 = lm.evaluate_root(task.initial_state, lm1.data(), pref1);
    const int h2 = lm.evaluate_root_h(task.initial_state, lm2.data());
    lm.collect_preferred_ops(task.initial_state, &app, pref2);
    std::sort(pref1.begin(), pref1.end());
    std::sort(pref2.begin(), pref2.end());
    REQ(h1 == h2, "evaluate_root_h matches evaluate_root");
    REQ(lm1 == lm2, "reached bitset identical");
    REQ(pref1 == pref2, "collect_preferred_ops matches full evaluate");

    // End-to-end solve of bw4
    auto res = run_gbfs(task, guard);
    REQ(res.status == SearchStatus::Solved, "bw4 solved");
    verify_plan(task, res.plan);
    std::cout << "[PASS] test_v16_multi_mutex_and_landmarks\n";
}

// 2. Pre-grounding DNF Or splitting & static-indexed Forall in grounder.cpp
void test_v16_grounder_dnf_and_static_forall() {
    const std::string dom = R"(
        (define (domain dnf-forall)
          (:requirements :adl)
          (:types node dir)
          (:constants up down - dir)
          (:predicates
            (inc ?a ?b - node)
            (at ?n - node)
            (heading ?d - dir)
            (req ?n - node)
            (marked ?n - node)
            (done))
          (:action step
            :parameters (?n1 ?n2 - node ?d - dir)
            :precondition (and (at ?n1) (heading ?d)
              (or (and (= ?d up) (inc ?n1 ?n2))
                  (and (= ?d down) (inc ?n2 ?n1))))
            :effect (and (not (at ?n1)) (at ?n2) (marked ?n2)))
          (:action finish
            :parameters ()
            :precondition (forall (?n - node) (imply (req ?n) (marked ?n)))
            :effect (and (done)
              (forall (?n - node) (when (req ?n) (not (marked ?n)))))))
    )";
    const std::string prob = R"(
        (define (problem p1) (:domain dnf-forall)
          (:objects n0 n1 n2 n3 - node)
          (:init (at n0) (heading up) (inc n0 n1) (inc n1 n2) (inc n2 n3) (req n1) (req n2))
          (:goal (and (done) (at n2))))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);
    // DNF splitting should keep only valid inc-adjacent step groundings + finish (no extra_cond Or)
    REQ(!task.has_extra_conds(), "static Or collapsed cleanly during grounding");
    REQ(task.operators.size() <= 10, "DNF grounder avoids Cartesian blowup");
    auto res = run_gbfs(task, guard);
    REQ(res.status == SearchStatus::Solved, "dnf-forall grounded solve");
    verify_plan(task, res.plan);
    std::cout << "[PASS] test_v16_grounder_dnf_and_static_forall\n";
}

// 3. Lifted ADL: forall/imply preconditions, forall/when simultaneous conditional effects,
//    DNF Or preconditions, and delete-only novelty
void test_v16_lifted_adl() {
    // 3a. Briefcaseworld-style simultaneous conditional effect + delete-only action (take-out)
    const std::string bc_dom = R"(
        (define (domain bc-v16)
          (:requirements :adl)
          (:types portable location)
          (:predicates (at ?y - portable ?x - location) (in ?x - portable) (is-at ?x - location))
          (:action move :parameters (?m ?l - location)
            :precondition (is-at ?m)
            :effect (and (is-at ?l) (not (is-at ?m))
              (forall (?x - portable) (when (in ?x) (and (at ?x ?l) (not (at ?x ?m)))))))
          (:action take-out :parameters (?x - portable)
            :precondition (in ?x)
            :effect (not (in ?x)))
          (:action put-in :parameters (?x - portable ?l - location)
            :precondition (and (not (in ?x)) (at ?x ?l) (is-at ?l))
            :effect (in ?x)))
    )";
    const std::string bc_prob = R"(
        (define (problem bc1) (:domain bc-v16)
          (:objects l0 l1 l2 - location o0 o1 - portable)
          (:init (at o0 l1) (at o1 l1) (is-at l2))
          (:goal (and (at o0 l0) (at o1 l1) (is-at l1))))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    {
        auto d = parse_domain_str(bc_dom);
        auto p = parse_problem_str(bc_prob);
        validate_semantics(d, p);
        REQ(is_lifted_eligible(d, p), "briefcaseworld lifted-eligible");
        auto res = run_lifted(d, p, guard);
        REQ(res.status == SearchStatus::Solved, "briefcaseworld lifted solved");
        Task gt = ground_task(d, p, guard);
        verify_plan(gt, res.plan);
    }

    // 3b. Trucks-style static-guarded forall/imply precondition
    const std::string tr_dom = R"(
        (define (domain tr-v16)
          (:requirements :adl)
          (:types area pkg)
          (:predicates (closer ?a1 ?a2 - area) (free ?a - area) (in ?p - pkg ?a - area) (out ?p - pkg))
          (:action unload :parameters (?p - pkg ?a1 - area)
            :precondition (and (in ?p ?a1)
              (forall (?a2 - area) (imply (closer ?a2 ?a1) (free ?a2))))
            :effect (and (not (in ?p ?a1)) (free ?a1) (out ?p))))
    )";
    const std::string tr_prob = R"(
        (define (problem tr1) (:domain tr-v16)
          (:objects a1 a2 - area p1 p2 - pkg)
          (:init (closer a1 a2) (in p1 a1) (in p2 a2))
          (:goal (and (out p2))))
    )";
    {
        auto d = parse_domain_str(tr_dom);
        auto p = parse_problem_str(tr_prob);
        validate_semantics(d, p);
        REQ(is_lifted_eligible(d, p), "forall/imply lifted-eligible");
        REQ(!is_lifted_strips_eligible(d, p), "forall/imply is ADL, not pure STRIPS");
        auto res = run_lifted(d, p, guard);
        REQ(res.status == SearchStatus::Solved, "forall/imply lifted solved");
        REQ(res.plan.size() == 2, "must unload blocking p1 before p2");
        Task gt = ground_task(d, p, guard);
        verify_plan(gt, res.plan);
    }

    // 3c. Simultaneous add-after-delete check: move(l0, l0) must NOT delete (is-at l0) or (at o0 l0)
    const std::string sim_prob = R"(
        (define (problem bc-sim) (:domain bc-v16)
          (:objects l0 l1 - location o0 - portable)
          (:init (at o0 l0) (in o0) (is-at l0))
          (:goal (and (at o0 l1) (not (in o0)))))
    )";
    {
        auto d = parse_domain_str(bc_dom);
        auto p = parse_problem_str(sim_prob);
        validate_semantics(d, p);
        auto res = run_lifted(d, p, guard);
        REQ(res.status == SearchStatus::Solved, "simultaneous CE + neg goal solved");
        Task gt = ground_task(d, p, guard);
        verify_plan(gt, res.plan);
    }
    std::cout << "[PASS] test_v16_lifted_adl\n";
}

// 4. Sound Co-Consumption Independent-Set Irreversible-Resource Supply-Demand Dead-End Detector
void test_v16_sound_consumable_resource_dead_end() {
    const std::string sp_dom = R"(
        (define (domain sp-v16)
          (:requirements :strips :typing)
          (:types location locatable - object man nut spanner - locatable)
          (:predicates
            (at ?m - locatable ?l - location)
            (carrying ?m - man ?s - spanner)
            (useable ?s - spanner)
            (link ?l1 ?l2 - location)
            (tightened ?n - nut)
            (loose ?n - nut))
          (:action walk :parameters (?start ?end - location ?m - man)
            :precondition (and (at ?m ?start) (link ?start ?end))
            :effect (and (not (at ?m ?start)) (at ?m ?end)))
          (:action pickup :parameters (?l - location ?s - spanner ?m - man)
            :precondition (and (at ?m ?l) (at ?s ?l))
            :effect (and (not (at ?s ?l)) (carrying ?m ?s)))
          (:action tighten :parameters (?l - location ?s - spanner ?m - man ?n - nut)
            :precondition (and (at ?m ?l) (at ?n ?l) (carrying ?m ?s) (useable ?s) (loose ?n))
            :effect (and (not (loose ?n)) (not (useable ?s)) (tightened ?n))))
    )";
    // 4a. Solvable: 2 spanners at l1, l2; 2 nuts at gate. Skipping s1 at l1 must be DEAD_END!
    const std::string sp_solv = R"(
        (define (problem sp-ok) (:domain sp-v16)
          (:objects bob - man s1 s2 - spanner n1 n2 - nut shed l1 l2 gate - location)
          (:init (at bob shed) (at s1 l1) (at s2 l2) (useable s1) (useable s2)
                 (at n1 gate) (at n2 gate) (loose n1) (loose n2)
                 (link shed l1) (link l1 l2) (link l2 gate))
          (:goal (and (tightened n1) (tightened n2))))
    )";
    // 4b. Unsolvable: only 1 spanner for 2 nuts -> must immediately return DEAD_END / Unsolvable!
    const std::string sp_unsat = R"(
        (define (problem sp-bad) (:domain sp-v16)
          (:objects bob - man s1 - spanner n1 n2 - nut shed l1 gate - location)
          (:init (at bob shed) (at s1 l1) (useable s1)
                 (at n1 gate) (at n2 gate) (loose n1) (loose n2)
                 (link shed l1) (link l1 gate))
          (:goal (and (tightened n1) (tightened n2))))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    {
        auto d = parse_domain_str(sp_dom);
        auto p = parse_problem_str(sp_solv);
        validate_semantics(d, p);
        Task task = ground_task(d, p, guard);
        Heuristic h(task);
        std::vector<int> prefs;
        // Root state is solvable -> must be finite!
        const double h0 = h.evaluate(task.initial_state, guard, prefs);
        REQ(std::isfinite(h0) && h0 > 0.0, "solvable spanner root has finite h");

        // Walk shed->l1->l2 WITHOUT picking up s1 -> only s2 reachable for 2 nuts -> DEAD_END!
        WorkingState ws = task.initial_state;
        WorkingState nxt(task.num_facts);
        std::vector<int> fired;
        for (const char* nm : {"walk shed l1 bob", "walk l1 l2 bob"}) {
            int oi = -1;
            for (int i = 0; i < static_cast<int>(task.operators.size()); ++i) {
                if (task.op_name(i) == nm) { oi = i; break; }
            }
            REQ(oi >= 0, "walk op found");
            task.apply(task.operators[static_cast<std::size_t>(oi)], ws, nxt, fired);
            ws.words.swap(nxt.words);
        }
        const double h_dead = h.evaluate(ws, guard, prefs);
        REQ(h_dead == Heuristic::DEAD_END, "skipping needed spanner detected as sound DEAD_END");

        // End-to-end search solves cleanly
        auto res = run_gbfs(task, guard);
        REQ(res.status == SearchStatus::Solved, "spanner solvable task solved");
        verify_plan(task, res.plan);
    }
    {
        auto d = parse_domain_str(sp_dom);
        auto p = parse_problem_str(sp_unsat);
        validate_semantics(d, p);
        Task task = ground_task(d, p, guard);
        Heuristic h(task);
        std::vector<int> prefs;
        const double h0 = h.evaluate(task.initial_state, guard, prefs);
        REQ(h0 == Heuristic::DEAD_END, "insufficient spanners at root is immediate DEAD_END");
        auto res = run_gbfs(task, guard);
        REQ(res.status == SearchStatus::Unsolvable, "insufficient spanners proved Unsolvable");
    }
    std::cout << "[PASS] test_v16_sound_consumable_resource_dead_end\n";
}

// 5. Basin-escape resync after forced root transition (psr-large wait pattern) + BFWS partition cache
void test_v16_basin_escape_and_bfws_cache() {
    const std::string dom = R"(
        (define (domain wait-basin)
          (:requirements :strips :conditional-effects)
          (:predicates (init-phase) (done-wait) (a) (b) (c) (g1) (g2) (g3))
          (:action wait :parameters ()
            :precondition (init-phase)
            :effect (and (not (init-phase)) (done-wait)
              (when (a) (not (g1))) (when (b) (not (g2))) (when (c) (not (g3)))))
          (:action fix1 :parameters () :precondition (done-wait) :effect (g1))
          (:action fix2 :parameters () :precondition (and (done-wait) (g1)) :effect (g2))
          (:action fix3 :parameters () :precondition (and (done-wait) (g2)) :effect (g3)))
    )";
    const std::string prob = R"(
        (define (problem wb1) (:domain wait-basin)
          (:init (init-phase) (a) (b) (c) (g1) (g2) (g3))
          (:goal (and (done-wait) (g1) (g2) (g3))))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);
    auto res = run_gbfs(task, guard);
    REQ(res.status == SearchStatus::Solved, "basin-escape wait task solved");
    verify_plan(task, res.plan);

    // Also test BFWS directly on the same task
    FDREncoder fdr(task, guard, nullptr);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr, nullptr);
    BfwsEngine bfws(task, fdr, sg, nullptr, lm, guard, nullptr);
    BfwsOptions bo;
    bo.max_width = 2;
    bo.prune_above_width = false;
    bo.use_landmarks = true;
    bo.deadline_sec = 5.0;
    SearchResult bres;
    REQ(bfws.run(task.initial_state, bo, bres), "BFWS solves wait-basin");
    REQ(bres.status == SearchStatus::Solved, "BFWS status Solved");
    verify_plan(task, bres.plan);
    std::cout << "[PASS] test_v16_basin_escape_and_bfws_cache\n";
}

} // namespace

int main() {
    test_v16_multi_mutex_and_landmarks();
    test_v16_grounder_dnf_and_static_forall();
    test_v16_lifted_adl();
    test_v16_sound_consumable_resource_dead_end();
    test_v16_basin_escape_and_bfws_cache();
    std::cout << "ALL v0.16 FEATURE TESTS PASSED!\n";
    return 0;
}
