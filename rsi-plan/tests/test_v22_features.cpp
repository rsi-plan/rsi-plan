#include "bfws.hpp"
#include "cea_heuristic.hpp"
#include "continuation.hpp"
#include "decoupled.hpp"
#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "landmarks.hpp"
#include "lifted.hpp"
#include "parser.hpp"
#include "potential_deadends.hpp"
#include "red_black.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "successor_generator.hpp"
#include "task.hpp"

#include <algorithm>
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
                      bool v22_bwd_prune = true) {
    auto dom = parse_domain_str(dom_str);
    auto prob = parse_problem_str(prob_str);
    return ground_task(dom, prob, guard, true, v22_bwd_prune);
}

// 1. Dual-polarity backward relevance pruning: dead split prefixes pruned AND
//    adversarial harmful-CE / negative-axiom dependencies soundly preserved.
void test_v22_backward_relevance_pruning() {
    // 1a. Dead reaction prefix chain gets eliminated cleanly.
    const std::string dom_dead = R"(
        (define (domain dead-chain)
          (:requirements :strips)
          (:predicates (a0) (a1) (a2) (b0) (b1) (b2) (g))
          (:action live1 :parameters () :precondition (a0) :effect (a1))
          (:action live2 :parameters () :precondition (a1) :effect (g))
          (:action dead1 :parameters () :precondition (b0) :effect (b1))
          (:action dead2 :parameters () :precondition (b1) :effect (b2)))
    )";
    const std::string prob_dead = R"(
        (define (problem p1)
          (:domain dead-chain)
          (:init (a0) (b0))
          (:goal (and (g))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task t_off = parse_and_ground(dom_dead, prob_dead, guard, false);
        Task t_on = parse_and_ground(dom_dead, prob_dead, guard, true);
        REQ(t_off.operators.size() == 4, "without bwd pruning all 4 ops grounded");
        REQ(t_on.operators.size() == 2, "with bwd pruning dead prefix ops removed");
        SearchResult res = run_gbfs(t_on, guard);
        REQ(res.status == SearchStatus::Solved, "pruned dead-chain task solves");
        REQ(verify_grounded_plan(t_on, res), "pruned dead-chain plan verifies");
    }

    // 1b. Adversarial harmful-CE soundness: disarm deletes `trap` which is NOT a precondition
    //     of `finish`, only the trigger of a harmful CE `(when (trap) (not (keep)))`!
    const std::string dom_harm_ce = R"(
        (define (domain harm-ce)
          (:requirements :strips :conditional-effects)
          (:predicates (ready) (trap) (keep) (done) (junk))
          (:action disarm :parameters ()
            :precondition (trap)
            :effect (not (trap)))
          (:action noise :parameters ()
            :precondition (ready)
            :effect (junk))
          (:action finish :parameters ()
            :precondition (ready)
            :effect (and (done)
                         (when (trap) (not (keep))))))
    )";
    const std::string prob_harm_ce = R"(
        (define (problem p1)
          (:domain harm-ce)
          (:init (ready) (trap) (keep))
          (:goal (and (done) (keep))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task t_on = parse_and_ground(dom_harm_ce, prob_harm_ce, guard, true);
        REQ(t_on.operators.size() == 2, "noise pruned while disarm and finish preserved");
        SearchResult res = run_gbfs(t_on, guard);
        REQ(res.status == SearchStatus::Solved, "harmful-CE disarm task MUST remain solvable");
        REQ(res.plan.size() == 2, "must execute disarm then finish");
        REQ(verify_grounded_plan(t_on, res), "harmful-CE plan verifies");
    }

    // 1c. Adversarial negative-axiom soundness: disabling a base fact to falsify a derived goal.
    const std::string dom_neg_ax = R"(
        (define (domain neg-ax-bwd)
          (:requirements :strips :negative-preconditions :derived-predicates)
          (:predicates (switch-on) (bad) (other) (done))
          (:derived (bad) (switch-on))
          (:action turn-off :parameters ()
            :precondition (switch-on)
            :effect (not (switch-on)))
          (:action irrelevant :parameters ()
            :precondition (switch-on)
            :effect (other))
          (:action mark-done :parameters ()
            :precondition (not (bad))
            :effect (done)))
    )";
    const std::string prob_neg_ax = R"(
        (define (problem p1)
          (:domain neg-ax-bwd)
          (:init (switch-on))
          (:goal (and (done) (not (bad)))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task t_on = parse_and_ground(dom_neg_ax, prob_neg_ax, guard, true);
        REQ(t_on.operators.size() == 2, "irrelevant op pruned while turn-off and mark-done kept");
        SearchResult res = run_gbfs(t_on, guard);
        REQ(res.status == SearchStatus::Solved, "negative-axiom task MUST remain solvable");
        REQ(verify_grounded_plan(t_on, res), "negative-axiom plan verifies");
    }
}

// 2. Capacity-bounded fleet distance LB & transferable-surplus local deficit bound.
void test_v22_fleet_and_transferable_surplus_potentials() {
    const std::string dom = R"(
        (define (domain mini-mprime)
          (:requirements :strips :typing)
          (:types loc space fuel obj - object
                  veh cargo - obj)
          (:predicates
            (at ?o - obj ?l - loc)
            (conn ?l1 ?l2 - loc)
            (has-fuel ?l - loc ?f - fuel)
            (fnext ?f1 ?f2 - fuel)
            (in ?c - cargo ?v - veh)
            (has-space ?v - veh ?s - space)
            (snext ?s1 ?s2 - space)
            (neq ?l1 ?l2 - loc))
          (:action move
            :parameters (?v - veh ?l1 ?l2 - loc ?f1 ?f2 - fuel)
            :precondition (and (at ?v ?l1) (conn ?l1 ?l2) (has-fuel ?l1 ?f1) (fnext ?f2 ?f1))
            :effect (and (not (at ?v ?l1)) (at ?v ?l2) (not (has-fuel ?l1 ?f1)) (has-fuel ?l1 ?f2)))
          (:action load
            :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - space)
            :precondition (and (at ?c ?l) (at ?v ?l) (has-space ?v ?s1) (snext ?s2 ?s1))
            :effect (and (not (at ?c ?l)) (in ?c ?v) (not (has-space ?v ?s1)) (has-space ?v ?s2)))
          (:action unload
            :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - space)
            :precondition (and (in ?c ?v) (at ?v ?l) (has-space ?v ?s1) (snext ?s1 ?s2))
            :effect (and (not (in ?c ?v)) (at ?c ?l) (not (has-space ?v ?s1)) (has-space ?v ?s2)))
          (:action donate
            :parameters (?l1 ?l2 - loc ?f11 ?f12 ?f13 ?f21 ?f22 - fuel)
            :precondition (and (neq ?l1 ?l2)
                               (has-fuel ?l1 ?f11) (fnext ?f12 ?f11) (fnext ?f13 ?f12)
                               (has-fuel ?l2 ?f21) (fnext ?f21 ?f22))
            :effect (and (not (has-fuel ?l1 ?f11)) (has-fuel ?l1 ?f12)
                         (not (has-fuel ?l2 ?f21)) (has-fuel ?l2 ?f22))))
    )";

    // 2a. Solvable with donation: l0 has fuel 2 (can donate 1 to l1 which has fuel 0 and 1 cargo).
    const std::string prob_solvable = R"(
        (define (problem p-solv)
          (:domain mini-mprime)
          (:objects l0 l1 l2 - loc s0 s1 - space f0 f1 f2 - fuel v0 v1 - veh c0 c1 - cargo)
          (:init
            (conn l0 l1) (conn l1 l2) (conn l2 l0)
            (neq l0 l1) (neq l1 l0) (neq l0 l2) (neq l2 l0) (neq l1 l2) (neq l2 l1)
            (fnext f0 f1) (fnext f1 f2)
            (snext s0 s1)
            (has-fuel l0 f2) (has-fuel l1 f0) (has-fuel l2 f0)
            (at v0 l0) (at v1 l1)
            (has-space v0 s1) (has-space v1 s1)
            (at c0 l0) (at c1 l1))
          (:goal (and (at c0 l1) (at c1 l2))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom, prob_solvable, guard, true);
        FDREncoder fdr(task, guard, nullptr, true);
        PotentialDeadEndDetector pot(task, fdr, guard, true);
        REQ(pot.is_active(), "fleet/surplus potential should be active");
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!pot.matches_static(pk.data()), "solvable donation state MUST NOT be pruned");
        SearchResult res = run_gbfs(task, guard);
        REQ(res.status == SearchStatus::Solved, "solvable donation task solves");
        REQ(verify_grounded_plan(task, res), "solvable donation plan verifies");
    }

    // 2b. Unsolvable local starvation reached via a wasted move: start with l0=f2, l1=f0, l2=f1
    //     (so donate & move(l1) are forward-reachable!), then move v0 from l0->l1 consuming l0's
    //     surplus -> state (l0=f1, l1=f0, l2=f1) has D(s)=0 while c0 is at l1 -> dead end!
    const std::string prob_starved = R"(
        (define (problem p-starved)
          (:domain mini-mprime)
          (:objects l0 l1 l2 - loc s0 s1 - space f0 f1 f2 - fuel v0 v1 - veh c0 - cargo)
          (:init
            (conn l0 l1) (conn l1 l2) (conn l2 l0)
            (neq l0 l1) (neq l1 l0) (neq l0 l2) (neq l2 l0) (neq l1 l2) (neq l2 l1)
            (fnext f0 f1) (fnext f1 f2)
            (snext s0 s1)
            (has-fuel l0 f2) (has-fuel l1 f0) (has-fuel l2 f1)
            (at v0 l0) (at v1 l1)
            (has-space v0 s1) (has-space v1 s1)
            (at c0 l1))
          (:goal (and (at c0 l2))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom, prob_starved, guard, true);
        FDREncoder fdr(task, guard, nullptr, true);
        PotentialDeadEndDetector pot(task, fdr, guard, true);
        REQ(pot.is_active(), "starvation test potential active");
        std::vector<std::uint64_t> pk0(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk0.data());
        REQ(!pot.matches_static(pk0.data()), "initial state with l0=f2 can donate and MUST NOT be pruned");
        int mv_op = -1;
        for (int i = 0; i < static_cast<int>(task.operators.size()); ++i) {
            if (task.op_name(i) == "move v0 l0 l1 f2 f1") {
                mv_op = i;
                break;
            }
        }
        REQ(mv_op >= 0, "move v0 l0 l1 f2 f1 op exists");
        WorkingState ws_starved(task.num_facts);
        std::vector<int> fired;
        task.apply(task.operators[static_cast<std::size_t>(mv_op)], task.initial_state, ws_starved, fired);
        std::vector<std::uint64_t> pk_starved(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_starved, pk_starved.data());
        REQ(pot.matches_static(pk_starved.data()), "local fuel starvation (D=0, cargo at 0-fuel loc) caught at Tier-1");
    }

    // 2c. Capacity-exceeded fleet distance: start with l0=f3 and 3 cap-1 vehicles (genuinely
    //     solvable in 3 moves for 3 cargoes at K_max=1; note 2 cap-1 vehicles would already
    //     need >= 4 moves via vehicle-flow conservation, caught at root by v0.28's coupled flow LP!).
    //     Waste 1 move empty so l0=f2 -> ceil(3/1)=3 > 2 -> dead end!
    const std::string prob_cap_dead = R"(
        (define (problem p-cap-dead)
          (:domain mini-mprime)
          (:objects l0 l1 - loc s0 s1 - space f0 f1 f2 f3 - fuel v0 v1 v2 - veh c0 c1 c2 - cargo)
          (:init
            (conn l0 l1) (conn l1 l0)
            (neq l0 l1) (neq l1 l0)
            (fnext f0 f1) (fnext f1 f2) (fnext f2 f3)
            (snext s0 s1)
            (has-fuel l0 f3) (has-fuel l1 f0)
            (at v0 l0) (at v1 l0) (at v2 l0)
            (has-space v0 s1) (has-space v1 s1) (has-space v2 s1)
            (at c0 l0) (at c1 l0) (at c2 l0))
          (:goal (and (at c0 l1) (at c1 l1) (at c2 l1))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom, prob_cap_dead, guard, true);
        FDREncoder fdr(task, guard, nullptr, true);
        PotentialDeadEndDetector pot(task, fdr, guard, true);
        std::vector<std::uint64_t> pk0(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk0.data());
        REQ(!pot.matches_static(pk0.data()), "initial state with fuel=3 MUST NOT be pruned");
        int mv_op = -1;
        for (int i = 0; i < static_cast<int>(task.operators.size()); ++i) {
            if (task.op_name(i) == "move v0 l0 l1 f3 f2") {
                mv_op = i;
                break;
            }
        }
        REQ(mv_op >= 0, "move v0 l0 l1 f3 f2 op exists");
        WorkingState ws_dead(task.num_facts);
        std::vector<int> fired;
        task.apply(task.operators[static_cast<std::size_t>(mv_op)], task.initial_state, ws_dead, fired);
        std::vector<std::uint64_t> pk_dead(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_dead, pk_dead.data());
        REQ(pot.matches_static(pk_dead.data()), "capacity-exceeded fleet distance (ceil(3/1)=3 > 2) caught at Tier-1");
    }
}

// 3. Phase-gated conservation potential + disjunctive-carrier round-trip LB (cavediving-style).
void test_v22_phase_gated_and_round_trip_potentials() {
    const std::string dom = R"(
        (define (domain mini-dive)
          (:requirements :strips :typing :conditional-effects)
          (:types loc diver tank qty)
          (:predicates
            (at-tank ?t - tank ?l - loc)
            (in-storage ?t - tank)
            (full ?t - tank)
            (next-tank ?t1 ?t2 - tank)
            (at-diver ?d - diver ?l - loc)
            (available ?d - diver)
            (at-surface ?d - diver)
            (decompressing ?d - diver)
            (entrance ?l - loc)
            (conn ?l1 ?l2 - loc)
            (next-q ?q1 ?q2 - qty)
            (holding ?d - diver ?t - tank)
            (cap ?d - diver ?q - qty)
            (photo ?l - loc)
            (in-water))
          (:action hire :parameters (?d - diver)
            :precondition (and (available ?d) (not (in-water)))
            :effect (and (at-surface ?d) (not (available ?d)) (in-water)))
          (:action prep :parameters (?d - diver ?t1 ?t2 - tank ?q1 ?q2 - qty)
            :precondition (and (at-surface ?d) (in-storage ?t1) (next-tank ?t1 ?t2) (cap ?d ?q2) (next-q ?q1 ?q2))
            :effect (and (not (in-storage ?t1)) (in-storage ?t2) (full ?t1) (holding ?d ?t1) (not (cap ?d ?q2)) (cap ?d ?q1)))
          (:action enter :parameters (?d - diver ?l - loc)
            :precondition (and (at-surface ?d) (entrance ?l))
            :effect (and (not (at-surface ?d)) (at-diver ?d ?l)))
          (:action pickup :parameters (?d - diver ?t - tank ?l - loc ?q1 ?q2 - qty)
            :precondition (and (at-diver ?d ?l) (at-tank ?t ?l) (cap ?d ?q2) (next-q ?q1 ?q2))
            :effect (and (not (at-tank ?t ?l)) (holding ?d ?t) (not (cap ?d ?q2)) (cap ?d ?q1)))
          (:action drop :parameters (?d - diver ?t - tank ?l - loc ?q1 ?q2 - qty)
            :precondition (and (at-diver ?d ?l) (holding ?d ?t) (cap ?d ?q1) (next-q ?q1 ?q2))
            :effect (and (not (holding ?d ?t)) (at-tank ?t ?l) (not (cap ?d ?q1)) (cap ?d ?q2)))
          (:action swim :parameters (?d - diver ?t - tank ?l1 ?l2 - loc)
            :precondition (and (at-diver ?d ?l1) (holding ?d ?t) (full ?t) (conn ?l1 ?l2))
            :effect (and (not (at-diver ?d ?l1)) (at-diver ?d ?l2) (not (full ?t))))
          (:action snap :parameters (?d - diver ?l - loc ?t - tank)
            :precondition (and (at-diver ?d ?l) (holding ?d ?t) (full ?t))
            :effect (and (not (full ?t)) (photo ?l)))
          (:action decomp :parameters (?d - diver ?l - loc)
            :precondition (and (at-diver ?d ?l) (entrance ?l))
            :effect (and (not (at-diver ?d ?l)) (decompressing ?d) (not (in-water)))))
    )";

    // 3a. Solvable with 2 divers (cap 4 each => Phi=8 >= 7 needed for relay l0->l1->l2->l1->l0 + photo).
    const std::string prob_solv = R"(
        (define (problem p-dive-solv)
          (:domain mini-dive)
          (:objects l0 l1 l2 - loc d0 d1 - diver t0 t1 t2 t3 t4 t5 t6 t7 td - tank q0 q1 q2 q3 q4 - qty)
          (:init
            (entrance l0) (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1)
            (next-q q0 q1) (next-q q1 q2) (next-q q2 q3) (next-q q3 q4)
            (next-tank t0 t1) (next-tank t1 t2) (next-tank t2 t3) (next-tank t3 t4)
            (next-tank t4 t5) (next-tank t5 t6) (next-tank t6 t7) (next-tank t7 td)
            (in-storage t0)
            (available d0) (available d1)
            (cap d0 q4) (cap d1 q4))
          (:goal (and (photo l2) (decompressing d0) (decompressing d1))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom, prob_solv, guard, true);
        FDREncoder fdr(task, guard, nullptr, true);
        PotentialDeadEndDetector pot(task, fdr, guard, true);
        REQ(pot.is_active(), "phase-gated diving potential should be active");
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!pot.matches_static(pk.data()), "solvable 2-diver task MUST NOT be pruned");
        SearchResult res = run_gbfs(task, guard);
        REQ(res.status == SearchStatus::Solved, "solvable 2-diver relay task solves");
        REQ(verify_grounded_plan(task, res), "solvable 2-diver relay plan verifies");
    }

    // 3b. Dead-end: d0 already decompressing, only d1 left with cap=3 => Phi=3 < 5!
    const std::string prob_dead = R"(
        (define (problem p-dive-dead)
          (:domain mini-dive)
          (:objects l0 l1 l2 - loc d0 d1 - diver t0 t1 t2 t3 td - tank q0 q1 q2 q3 - qty)
          (:init
            (entrance l0) (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1)
            (next-q q0 q1) (next-q q1 q2) (next-q q2 q3)
            (next-tank t0 t1) (next-tank t1 t2) (next-tank t2 t3) (next-tank t3 td)
            (in-storage t0)
            (decompressing d0) (available d1)
            (cap d0 q3) (cap d1 q3))
          (:goal (and (photo l2) (decompressing d0) (decompressing d1))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom, prob_dead, guard, true);
        FDREncoder fdr(task, guard, nullptr, true);
        PotentialDeadEndDetector pot(task, fdr, guard, true);
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(pot.matches_static(pk.data()), "1-diver insufficient surface cap (3 < 5) caught at Tier-1");
    }

    // 3c. Adversarial soundness: d1 does NOT have (decompressing d1) as a goal!
    //     Only needs 2 swim out + 1 snap = 3 <= 3 (staying at l2 is valid!). MUST NOT be pruned!
    const std::string prob_one_way = R"(
        (define (problem p-dive-oneway)
          (:domain mini-dive)
          (:objects l0 l1 l2 - loc d0 d1 - diver t0 t1 t2 t3 td - tank q0 q1 q2 q3 - qty)
          (:init
            (entrance l0) (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1)
            (next-q q0 q1) (next-q q1 q2) (next-q q2 q3)
            (next-tank t0 t1) (next-tank t1 t2) (next-tank t2 t3) (next-tank t3 td)
            (in-storage t0)
            (decompressing d0) (available d1)
            (cap d0 q3) (cap d1 q3))
          (:goal (and (photo l2) (decompressing d0))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom, prob_one_way, guard, true);
        FDREncoder fdr(task, guard, nullptr, true);
        PotentialDeadEndDetector pot(task, fdr, guard, true);
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!pot.matches_static(pk.data()), "one-way diver without decompressing goal MUST NOT be pruned");
        SearchResult res = run_gbfs(task, guard);
        REQ(res.status == SearchStatus::Solved, "one-way diving task solves");
        REQ(verify_grounded_plan(task, res), "one-way diving plan verifies");
    }
}

// 4. Derived-predicate landmark preferred operators (backchaining through axioms).
void test_v22_derived_landmark_prefs() {
    const std::string dom = R"(
        (define (domain ax-pref)
          (:requirements :strips :typing :negative-preconditions :derived-predicates)
          (:types node)
          (:predicates
            (closed ?x - node)
            (adj ?x - node ?y - node)
            (source ?x - node)
            (fed ?x - node))
          (:derived (fed ?x - node)
            (and (closed ?x) (source ?x)))
          (:derived (fed ?x - node)
            (exists (?y - node) (and (adj ?x ?y) (closed ?x) (fed ?y))))
          (:action close-sw :parameters (?x - node)
            :precondition (not (closed ?x))
            :effect (closed ?x)))
    )";
    const std::string prob = R"(
        (define (problem p1)
          (:domain ax-pref)
          (:objects n1 n2 n3 - node)
          (:init (source n1) (adj n1 n2) (adj n2 n1) (adj n2 n3) (adj n3 n2) (closed n1))
          (:goal (and (fed n3))))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom, prob, guard, true);
    FDREncoder fdr(task, guard, nullptr, true);
    LandmarkGraph lm(task, guard, &fdr, nullptr, true, true, false, true);
    REQ(lm.is_active(), "landmark graph active on axiom task");
    REQ(lm.has_derived_landmarks(), "derived landmarks detected");

    WorkingState ws0 = task.initial_state;
    task.evaluate_axioms(ws0);
    std::vector<std::uint64_t> reached(lm.num_words(), 0ULL);
    std::vector<int> prefs;
    const int h0 = lm.evaluate_root(ws0, reached.data(), prefs);
    REQ(h0 >= 1, "unreached derived goal landmark gives h_lm >= 1");
    REQ(!prefs.empty(), "derived landmark backchaining produces non-empty base preferred ops");
}

// 5. Lifted Pass-1 ban fallback & content-hash stability + Portfolio Continuation helpers.
void test_v22_lifted_and_continuation() {
    const std::string dom = R"(
        (define (domain lifted-alt)
          (:requirements :strips :typing)
          (:types obj loc)
          (:predicates (at ?o - obj ?l - loc) (conn ?a ?b - loc))
          (:action move :parameters (?o - obj ?a ?b - loc)
            :precondition (and (at ?o ?a) (conn ?a ?b))
            :effect (and (not (at ?o ?a)) (at ?o ?b))))
    )";
    const std::string prob = R"(
        (define (problem p1)
          (:domain lifted-alt)
          (:objects o1 o2 - obj l0 l1 l2 - loc)
          (:init (conn l0 l1) (conn l1 l2) (at o1 l0) (at o2 l0))
          (:goal (and (at o1 l2) (at o2 l2))))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    LiftedOptions opts;
    opts.v21_fixes = true;
    opts.v22_fixes = true;
    SearchResult res = run_lifted(d, p, guard, opts);
    REQ(res.status == SearchStatus::Solved, "v22 lifted solves simple transport");
    REQ(res.plan.size() == 4, "v22 lifted produces 4-step plan");

    InitialContinuation cont(0.0, 4.0, 60.0, {10, 20, 15.0}, 0.5, 1);
    REQ(cont.max_grants() == 1, "initial max_grants == 1");
    cont.set_max_grants(2);
    REQ(cont.max_grants() == 2, "set_max_grants updates to 2");
}

// 6. Red-Black lazy high-fanout expansion (> 16 applicable ops) soundness.
void test_v22_red_black_lazy_high_fanout() {
    const std::string dom = R"(
        (define (domain high-fanout-rb)
          (:requirements :strips :typing)
          (:types item)
          (:predicates (ready ?x - item) (done ?x - item) (used ?x - item) (tok))
          (:action do-a :parameters (?x - item)
            :precondition (and (ready ?x) (tok))
            :effect (and (done ?x) (not (ready ?x))))
          (:action noop-b :parameters (?x - item)
            :precondition (ready ?x)
            :effect (and (used ?x))))
    )";
    std::string objs;
    std::string init;
    for (int i = 0; i < 12; ++i) {
        objs += " i" + std::to_string(i);
        init += " (ready i" + std::to_string(i) + ")";
    }
    const std::string prob =
        "(define (problem p1) (:domain high-fanout-rb) (:objects" + objs +
        " - item) (:init (tok)" + init +
        ") (:goal (and (done i0) (done i1) (done i2))))";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom, prob, guard, true);
    ProbeOptions probes;
    probes.rb_only = true;
    probes.agenda = false;
    probes.v22_portfolio = true;
    SearchResult res = run_gbfs(task, guard, true, true, probes);
    REQ(res.status == SearchStatus::Solved, "RB lazy high-fanout solves cleanly");
    REQ(verify_grounded_plan(task, res), "RB lazy high-fanout plan verifies");
}

} // namespace

int main() {
    test_v22_backward_relevance_pruning();
    test_v22_fleet_and_transferable_surplus_potentials();
    test_v22_phase_gated_and_round_trip_potentials();
    test_v22_derived_landmark_prefs();
    test_v22_lifted_and_continuation();
    test_v22_red_black_lazy_high_fanout();
    std::cout << "All v0.22 feature & soundness tests passed!\n";
    return 0;
}
