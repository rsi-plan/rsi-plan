#include "decoupled.hpp"
#include "fdr.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "landmarks.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "search.hpp"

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
            if (task.op_name(static_cast<int>(i)) == step) {
                if (task.is_applicable(task.operators[i], ws)) {
                    found = static_cast<int>(i);
                    break;
                }
            }
        }
        if (found < 0) return false;
        task.apply(task.operators[static_cast<std::size_t>(found)], ws, nxt, fired);
        ws = nxt;
        if (task.has_axioms()) task.evaluate_axioms(ws);
    }
    return task.is_goal(ws);
}

// 1. Fork decoupling: 1 truck + fuel center, 3 independent package leaves
void test_fork_decoupling() {
    const std::string dom = R"(
(define (domain mini-nomystery)
  (:requirements :strips :typing)
  (:types loc fuel pkg)
  (:predicates
    (at-t ?l - loc) (at-p ?p - pkg ?l - loc) (in-p ?p - pkg)
    (fuel-at ?f - fuel) (connected ?a ?b - loc) (dec ?f1 ?f2 - fuel))
  (:action drive
    :parameters (?a ?b - loc ?f1 ?f2 - fuel)
    :precondition (and (at-t ?a) (connected ?a ?b) (fuel-at ?f1) (dec ?f1 ?f2))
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
    const std::string prob = R"(
(define (problem p1)
  (:domain mini-nomystery)
  (:objects l0 l1 l2 l3 - loc f0 f1 f2 f3 f4 f5 f6 - fuel p1 p2 p3 - pkg)
  (:init
    (at-t l0) (fuel-at f6)
    (connected l0 l1) (connected l1 l0)
    (connected l1 l2) (connected l2 l1)
    (connected l2 l3) (connected l3 l2)
    (dec f6 f5) (dec f5 f4) (dec f4 f3) (dec f3 f2) (dec f2 f1) (dec f1 f0)
    (at-p p1 l0) (at-p p2 l1) (at-p p3 l2))
  (:goal (and (at-p p1 l3) (at-p p2 l3) (at-p p3 l0))))
)";
    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    H2Result h2 = run_h2_pruning(task, guard);
    FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
    LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);
    DecoupledEngine eng(task, fdr, lm, guard);
    check(eng.is_active(), "fork active");
    check(eng.is_strong_factoring(), "fork strong factoring");
    check(!eng.is_mobility_only(), "fork not mobility only");
    check(eng.num_leaves() == 3, "fork 3 leaves");
    check(eng.num_pure_fork_goals() == 3, "fork 3 pure fork goals");
    check(eng.num_sim_leaves() == 3, "fork 3 simulated leaves (in-p simulates non-goal locs)");
    check(eng.num_monotone_center_vars() == 1, "fork 1 monotone fuel center var");

    SearchResult res;
    DecoupledOptions opts;
    opts.deadline_sec = 5.0;
    const bool ok = eng.run(task.initial_state, opts, res);
    check(ok && res.status == SearchStatus::Solved, "fork solved");
    check(verify_plan(task, res.plan), "fork plan valid");
    std::cout << "[PASS] test_fork_decoupling len=" << res.plan.size() << "\n";
}

// 2. Mobility / Inverted-fork decoupling: robot moving across locked rooms + negative precondition
void test_mobility_decoupling() {
    const std::string dom = R"(
(define (domain mini-grid-neg)
  (:requirements :strips :typing :negative-preconditions)
  (:types cell key)
  (:predicates
    (at-robot ?c - cell) (conn ?a ?b - cell) (open ?c - cell)
    (at-key ?k - key ?c - cell) (holding ?k - key) (has-any)
    (locked-by ?c - cell ?k - key))
  (:action move
    :parameters (?a ?b - cell)
    :precondition (and (at-robot ?a) (conn ?a ?b) (open ?b))
    :effect (and (not (at-robot ?a)) (at-robot ?b)))
  (:action pickup
    :parameters (?c - cell ?k - key)
    :precondition (and (at-robot ?c) (at-key ?k ?c) (not (has-any)))
    :effect (and (not (at-key ?k ?c)) (holding ?k) (has-any)))
  (:action unlock
    :parameters (?c ?next - cell ?k - key)
    :precondition (and (at-robot ?c) (conn ?c ?next) (holding ?k) (locked-by ?next ?k))
    :effect (and (open ?next) (not (holding ?k)) (not (has-any)))))
)";
    const std::string prob = R"(
(define (problem p1)
  (:domain mini-grid-neg)
  (:objects c0 c1 c2 c3 c4 c5 - cell k1 k2 - key)
  (:init
    (at-robot c0) (open c0) (open c1) (open c2) (open c4)
    (conn c0 c1) (conn c1 c0) (conn c1 c2) (conn c2 c1)
    (conn c2 c3) (conn c3 c2) (conn c3 c4) (conn c4 c3)
    (conn c4 c5) (conn c5 c4)
    (at-key k1 c1) (locked-by c3 k1)
    (at-key k2 c4) (locked-by c5 k2))
  (:goal (and (open c5))))
)";
    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    H2Result h2 = run_h2_pruning(task, guard);
    FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
    LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);
    DecoupledEngine eng(task, fdr, lm, guard);
    check(eng.is_active(), "mobility active");
    check(eng.is_mobility_only(), "mobility only");
    check(eng.num_leaves() >= 1, "mobility leaves");

    SearchResult res;
    DecoupledOptions opts;
    opts.deadline_sec = 5.0;
    const bool ok = eng.run(task.initial_state, opts, res);
    check(ok && res.status == SearchStatus::Solved, "mobility solved");
    check(verify_plan(task, res.plan), "mobility plan valid");
    std::cout << "[PASS] test_mobility_decoupling len=" << res.plan.size() << "\n";
}

// 3. Unsolvable fork task must be proved unsolvable (insufficient fuel)
void test_unsolvable_fork() {
    const std::string dom = R"(
(define (domain mini-nomystery)
  (:requirements :strips :typing)
  (:types loc fuel pkg)
  (:predicates
    (at-t ?l - loc) (at-p ?p - pkg ?l - loc) (in-p ?p - pkg)
    (fuel-at ?f - fuel) (connected ?a ?b - loc) (dec ?f1 ?f2 - fuel))
  (:action drive
    :parameters (?a ?b - loc ?f1 ?f2 - fuel)
    :precondition (and (at-t ?a) (connected ?a ?b) (fuel-at ?f1) (dec ?f1 ?f2))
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
    const std::string prob = R"(
(define (problem p-unsolv)
  (:domain mini-nomystery)
  (:objects l0 l1 l2 l3 - loc f0 f1 f2 - fuel p1 p2 - pkg)
  (:init
    (at-t l0) (fuel-at f2)
    (connected l0 l1) (connected l1 l0)
    (connected l1 l2) (connected l2 l1)
    (connected l2 l3) (connected l3 l2)
    (dec f2 f1) (dec f1 f0)
    (at-p p1 l0) (at-p p2 l1))
  (:goal (and (at-p p1 l3) (at-p p2 l3))))
)";
    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    H2Result h2 = run_h2_pruning(task, guard);
    FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
    LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);
    DecoupledEngine eng(task, fdr, lm, guard);
    check(eng.is_active(), "unsolv fork active");

    SearchResult res;
    DecoupledOptions opts;
    opts.deadline_sec = 5.0;
    const bool ok = eng.run(task.initial_state, opts, res);
    check(ok && res.status == SearchStatus::Unsolvable, "unsolv fork proved");
    std::cout << "[PASS] test_unsolvable_fork\n";
}

// 4. Small-OR precondition normalization (pathways-style disjunctive action)
void test_small_or_normalization() {
    const std::string dom = R"(
(define (domain mini-or)
  (:requirements :adl)
  (:predicates (a) (b) (c) (d) (g))
  (:action make-a :parameters () :precondition (c) :effect (a))
  (:action make-b :parameters () :precondition (d) :effect (b))
  (:action make-c :parameters () :precondition () :effect (c))
  (:action finish :parameters () :precondition (or (a) (b)) :effect (g)))
)";
    const std::string prob = R"(
(define (problem p-or)
  (:domain mini-or)
  (:init)
  (:goal (and (g))))
)";
    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    ProbeOptions probes;
    probes.agenda = false;
    SearchResult res = run_gbfs(task, guard, true, true, probes);
    check(res.status == SearchStatus::Solved, "small OR solved");
    check(verify_plan(task, res.plan), "small OR plan valid");
    std::cout << "[PASS] test_small_or_normalization len=" << res.plan.size() << "\n";
}

// 5. Multi-variable (3-var) coupled pure-fork leaf task:
//    Each item has coupled attributes {surf, treat, col} co-modified by overlapping 2-var/3-var
//    finishing ops after a center setup op, forming 3-var pure-fork goal leaves.
void test_multivar_pure_fork_leaf() {
    const std::string dom = R"(
(define (domain mini-coupled-finish)
  (:requirements :strips :typing)
  (:types item surf treat col stage)
  (:predicates
    (stage-at ?s - stage) (next-stage ?a ?b - stage) (stage-ready ?s - stage)
    (unprepared ?i - item) (prepared ?i - item)
    (item-surf ?i - item ?u - surf)
    (item-treat ?i - item ?t - treat)
    (item-col ?i - item ?c - col)
    (is-rough ?u - surf) (is-smooth ?u - surf) (is-glossy ?u - surf)
    (is-raw ?t - treat) (is-coated ?t - treat) (is-sealed ?t - treat)
    (is-plain ?c - col) (is-natural ?c - col) (is-dye ?c - col)
    (can-dye ?c1 ?c2 - col))
  (:action advance-stage
    :parameters (?a ?b - stage)
    :precondition (and (stage-at ?a) (next-stage ?a ?b))
    :effect (and (not (stage-at ?a)) (stage-at ?b)))
  (:action setup-item
    :parameters (?i - item ?s - stage)
    :precondition (and (stage-at ?s) (stage-ready ?s) (unprepared ?i))
    :effect (and (not (unprepared ?i)) (prepared ?i)))
  (:action glaze-rough
    :parameters (?i - item ?u - surf ?t1 ?t2 - treat ?c1 ?c2 - col)
    :precondition (and (prepared ?i) (item-surf ?i ?u) (is-rough ?u)
                       (item-treat ?i ?t1) (is-raw ?t1) (is-coated ?t2)
                       (item-col ?i ?c1) (can-dye ?c1 ?c2))
    :effect (and (not (item-treat ?i ?t1)) (item-treat ?i ?t2)
                 (not (item-col ?i ?c1)) (item-col ?i ?c2)))
  (:action strip-plane
    :parameters (?i - item ?u1 ?u2 - surf ?t1 ?t2 - treat ?c1 ?c2 - col)
    :precondition (and (prepared ?i) (item-surf ?i ?u1) (is-rough ?u1) (is-smooth ?u2)
                       (item-treat ?i ?t1) (is-coated ?t1) (is-raw ?t2)
                       (item-col ?i ?c1) (is-dye ?c1) (is-plain ?c2))
    :effect (and (not (item-surf ?i ?u1)) (item-surf ?i ?u2)
                 (not (item-treat ?i ?t1)) (item-treat ?i ?t2)
                 (not (item-col ?i ?c1)) (item-col ?i ?c2)))
  (:action plane-raw
    :parameters (?i - item ?u1 ?u2 - surf ?t - treat ?c1 ?c2 - col)
    :precondition (and (prepared ?i) (item-surf ?i ?u1) (is-rough ?u1) (is-smooth ?u2)
                       (item-treat ?i ?t) (is-raw ?t)
                       (item-col ?i ?c1) (is-plain ?c1) (is-natural ?c2))
    :effect (and (not (item-surf ?i ?u1)) (item-surf ?i ?u2)
                 (not (item-col ?i ?c1)) (item-col ?i ?c2)))
  (:action coat-smooth
    :parameters (?i - item ?u - surf ?t1 ?t2 - treat ?c1 ?c2 - col)
    :precondition (and (prepared ?i) (item-surf ?i ?u) (is-smooth ?u)
                       (item-treat ?i ?t1) (is-raw ?t1) (is-coated ?t2)
                       (item-col ?i ?c1) (can-dye ?c1 ?c2))
    :effect (and (not (item-treat ?i ?t1)) (item-treat ?i ?t2)
                 (not (item-col ?i ?c1)) (item-col ?i ?c2)))
  (:action seal-item
    :parameters (?i - item ?u1 ?u2 - surf ?t1 ?t2 - treat)
    :precondition (and (prepared ?i) (item-surf ?i ?u1) (is-smooth ?u1) (is-glossy ?u2)
                       (item-treat ?i ?t1) (is-coated ?t1) (is-sealed ?t2))
    :effect (and (not (item-surf ?i ?u1)) (item-surf ?i ?u2)
                 (not (item-treat ?i ?t1)) (item-treat ?i ?t2))))
)";
    const std::string prob = R"(
(define (problem p-mv-fork)
  (:domain mini-coupled-finish)
  (:objects
    i1 i2 - item
    u-rough u-smooth u-glossy - surf
    t-raw t-coated t-sealed - treat
    c-plain c-natural c-blue c-green - col
    s0 s1 - stage)
  (:init
    (stage-at s0) (next-stage s0 s1) (stage-ready s1)
    (unprepared i1) (unprepared i2)
    (item-surf i1 u-rough) (item-treat i1 t-raw) (item-col i1 c-plain)
    (item-surf i2 u-rough) (item-treat i2 t-raw) (item-col i2 c-plain)
    (is-rough u-rough) (is-smooth u-smooth) (is-glossy u-glossy)
    (is-raw t-raw) (is-coated t-coated) (is-sealed t-sealed)
    (is-plain c-plain) (is-natural c-natural) (is-dye c-blue) (is-dye c-green)
    (can-dye c-plain c-blue) (can-dye c-plain c-green)
    (can-dye c-natural c-blue) (can-dye c-natural c-green))
  (:goal (and
    (stage-at s1)
    (item-surf i1 u-glossy) (item-treat i1 t-sealed) (item-col i1 c-blue)
    (item-surf i2 u-smooth) (item-treat i2 t-coated) (item-col i2 c-green))))
)";
    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    H2Result h2 = run_h2_pruning(task, guard);
    FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
    LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);

    // With allow_multivar = false, no multi-var leaves should be created
    DecoupledEngine eng_no_mv(task, fdr, lm, guard, false);
    check(eng_no_mv.num_multivar_leaves() == 0, "allow_multivar=false has 0 multivar leaves");

    // With allow_multivar = true, both items merge into 3-var pure-fork goal leaves
    DecoupledEngine eng(task, fdr, lm, guard, true);
    check(eng.is_active(), "mv pure-fork active");
    check(eng.is_strong_factoring(), "mv pure-fork strong factoring");
    check(eng.num_multivar_leaves() >= 2, "mv pure-fork >= 2 multivar leaves");
    check(eng.num_pure_fork_goals() >= 2, "mv pure-fork >= 2 pure-fork goals");

    SearchResult res;
    DecoupledOptions opts;
    opts.deadline_sec = 5.0;
    const bool ok = eng.run(task.initial_state, opts, res);
    check(ok && res.status == SearchStatus::Solved, "mv pure-fork solved");
    check(verify_plan(task, res.plan), "mv pure-fork plan valid");
    std::cout << "[PASS] test_multivar_pure_fork_leaf mv_leaves=" << eng.num_multivar_leaves()
              << " pf=" << eng.num_pure_fork_goals() << " len=" << res.plan.size() << "\n";
}

// 6. Multi-variable leaf with partial CenterOp preconditions and partial CenterOp effects,
//    plus a precondition-only CenterOp on a non-goal multi-var leaf (critical soundness case).
void test_multivar_partial_center_op() {
    const std::string dom = R"(
(define (domain mini-mv-partial)
  (:requirements :strips :typing)
  (:types item)
  (:predicates
    (mode-0) (mode-1) (mode-2)
    (ph-0 ?i - item) (ph-1 ?i - item) (ph-2 ?i - item)
    (tg-0 ?i - item) (tg-1 ?i - item) (tg-2 ?i - item))
  (:action prep-x
    :parameters (?i - item)
    :precondition (and (mode-0) (ph-0 ?i) (tg-0 ?i))
    :effect (and (not (ph-0 ?i)) (ph-1 ?i) (not (tg-0 ?i)) (tg-1 ?i)))
  (:action prep-y
    :parameters (?i - item)
    :precondition (and (mode-0) (ph-0 ?i) (tg-0 ?i))
    :effect (and (not (ph-0 ?i)) (ph-1 ?i) (not (tg-0 ?i)) (tg-2 ?i)))
  (:action cycle-a
    :parameters (?i - item)
    :precondition (and (mode-0) (ph-1 ?i) (tg-2 ?i))
    :effect (and (not (ph-1 ?i)) (ph-2 ?i) (not (tg-2 ?i)) (tg-0 ?i)))
  (:action re-prep
    :parameters (?i - item)
    :precondition (and (mode-0) (ph-2 ?i) (tg-0 ?i))
    :effect (and (not (ph-2 ?i)) (ph-1 ?i) (not (tg-0 ?i)) (tg-1 ?i)))
  (:action sync-advance
    :parameters (?i - item)
    :precondition (and (mode-0) (ph-1 ?i))
    :effect (and (not (mode-0)) (mode-1) (not (ph-1 ?i)) (ph-2 ?i)))
  (:action finish-with
    :parameters (?i - item)
    :precondition (and (mode-1) (ph-1 ?i))
    :effect (and (not (mode-1)) (mode-2))))
)";
    const std::string prob = R"(
(define (problem p-mv-partial)
  (:domain mini-mv-partial)
  (:objects p1 p2 - item)
  (:init
    (mode-0)
    (ph-0 p1) (tg-0 p1)
    (ph-0 p2) (tg-0 p2))
  (:goal (and (mode-2) (ph-2 p1) (tg-1 p1))))
)";
    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    H2Result h2 = run_h2_pruning(task, guard);
    FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
    LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);
    DecoupledEngine eng(task, fdr, lm, guard, true);
    check(eng.is_active(), "mv partial active");
    check(eng.num_multivar_leaves() == 2, "mv partial 2 multivar leaves");

    SearchResult res;
    DecoupledOptions opts;
    opts.deadline_sec = 5.0;
    const bool ok = eng.run(task.initial_state, opts, res);
    check(ok && res.status == SearchStatus::Solved, "mv partial solved");
    check(verify_plan(task, res.plan), "mv partial plan valid");
    std::cout << "[PASS] test_multivar_partial_center_op mv_leaves=" << eng.num_multivar_leaves()
              << " len=" << res.plan.size() << "\n";
}

// 7. Conflicting goal_pos on the same FDR variable must immediately return Unsolvable
void test_conflicting_goal_pos_unsolvable() {
    const std::string dom = R"(
(define (domain mini-conflict)
  (:requirements :strips :typing)
  (:types loc pkg)
  (:predicates (at-t ?l - loc) (at-p ?p - pkg ?l - loc) (in-p ?p - pkg) (conn ?a ?b - loc))
  (:action drive
    :parameters (?a ?b - loc)
    :precondition (and (at-t ?a) (conn ?a ?b))
    :effect (and (not (at-t ?a)) (at-t ?b)))
  (:action load
    :parameters (?p - pkg ?l - loc)
    :precondition (and (at-t ?l) (at-p ?p ?l))
    :effect (and (not (at-p ?p ?l)) (in-p ?p)))
  (:action unload
    :parameters (?p - pkg ?l - loc)
    :precondition (and (at-t ?l) (in-p ?p))
    :effect (and (not (in-p ?p)) (at-p ?p ?l))))
)";
    const std::string prob = R"(
(define (problem p-conflict)
  (:domain mini-conflict)
  (:objects l0 l1 l2 - loc p1 p2 - pkg)
  (:init
    (at-t l0)
    (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1)
    (at-p p1 l0) (at-p p2 l1))
  (:goal (and (at-p p1 l1) (at-p p1 l2) (at-p p2 l2))))
)";
    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    FDREncoder fdr(task, guard, nullptr);
    LandmarkGraph lm(task, guard, &fdr, nullptr);
    DecoupledEngine eng(task, fdr, lm, guard);

    SearchResult res;
    DecoupledOptions opts;
    opts.deadline_sec = 5.0;
    const bool ok = eng.run(task.initial_state, opts, res);
    check(ok && res.status == SearchStatus::Unsolvable, "conflicting goal_pos returns Unsolvable");
    std::cout << "[PASS] test_conflicting_goal_pos_unsolvable\n";
}

// 8. Single-variable trivial leaf (op_frac < 0.20) must NOT falsely activate
void test_trivial_single_leaf_not_activated() {
    const std::string dom = R"(
(define (domain mini-trivial-leaf)
  (:requirements :strips :typing :negative-preconditions)
  (:types pos step)
  (:predicates
    (at ?p - pos) (adj ?a ?b - pos)
    (cur-step ?s - step) (next-step ?a ?b - step)
    (blocked))
  (:action hop
    :parameters (?a ?b - pos)
    :precondition (and (at ?a) (adj ?a ?b))
    :effect (and (not (at ?a)) (at ?b)))
  (:action tick
    :parameters (?a ?b - step)
    :precondition (and (cur-step ?a) (next-step ?a ?b) (not (blocked)))
    :effect (and (not (cur-step ?a)) (cur-step ?b)))
  (:action trigger-block
    :parameters ()
    :precondition ()
    :effect (blocked)))
)";
    std::ostringstream pss;
    pss << "(define (problem p-triv)\n"
        << "  (:domain mini-trivial-leaf)\n"
        << "  (:objects p0 p1 p2 p3 p4 - pos ";
    for (int i = 0; i <= 30; ++i) pss << "s" << i << " ";
    pss << "- step)\n  (:init (at p0) (adj p0 p1) (adj p1 p2) (adj p2 p3) (adj p3 p4) (cur-step s0)\n";
    for (int i = 0; i < 30; ++i) pss << "    (next-step s" << i << " s" << (i + 1) << ")\n";
    pss << "  )\n  (:goal (and (cur-step s30) (at p4))))\n";

    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(pss.str());
    Task task = ground_task(d, p, guard);
    FDREncoder fdr(task, guard, nullptr);
    LandmarkGraph lm(task, guard, &fdr, nullptr);
    DecoupledEngine eng(task, fdr, lm, guard);
    check(!eng.is_active(), "single-var trivial leaf with op_frac < 0.20 must not activate");
    std::cout << "[PASS] test_trivial_single_leaf_not_activated\n";
}

// 9. Backward-relevance dead-var projection + compressed 1-watched RPG + sound unreached-cut learning
void test_backward_relevance_and_cut_learning() {
    const std::string dom = R"(
(define (domain mini-rel-cut)
  (:requirements :strips :typing)
  (:types loc pkg tag)
  (:predicates
    (at-t ?l - loc) (conn ?a ?b - loc)
    (at-p ?p - pkg ?l - loc) (in-p ?p - pkg)
    (mode-good) (mode-bad) (has-seal ?p - pkg)
    (dead-log ?p - pkg ?l - loc ?t - tag))
  (:action drive
    :parameters (?a ?b - loc)
    :precondition (and (at-t ?a) (conn ?a ?b))
    :effect (and (not (at-t ?a)) (at-t ?b)))
  (:action load
    :parameters (?p - pkg ?l - loc)
    :precondition (and (at-t ?l) (at-p ?p ?l))
    :effect (and (not (at-p ?p ?l)) (in-p ?p)))
  (:action unload
    :parameters (?p - pkg ?l - loc)
    :precondition (and (at-t ?l) (in-p ?p))
    :effect (and (not (in-p ?p)) (at-p ?p ?l)))
  (:action break-mode
    :parameters ()
    :precondition (mode-good)
    :effect (and (not (mode-good)) (mode-bad)))
  (:action seal-pkg
    :parameters (?p - pkg ?l - loc)
    :precondition (and (mode-good) (at-t ?l) (at-p ?p ?l))
    :effect (and (has-seal ?p)))
  (:action write-dead-log
    :parameters (?p - pkg ?l - loc ?t - tag)
    :precondition (and (at-t ?l) (at-p ?p ?l))
    :effect (and (dead-log ?p ?l ?t))))
)";
    std::ostringstream pss;
    pss << "(define (problem p-rel-cut)\n"
        << "  (:domain mini-rel-cut)\n"
        << "  (:objects l0 l1 l2 - loc p1 p2 p3 - pkg ";
    for (int i = 0; i < 20; ++i) pss << "t" << i << " ";
    pss << "- tag)\n"
        << "  (:init (at-t l0) (mode-good)\n"
        << "    (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1)\n"
        << "    (at-p p1 l0) (at-p p2 l1) (at-p p3 l0))\n"
        << "  (:goal (and (at-p p1 l2) (at-p p2 l2) (at-p p3 l1) (has-seal p1) (has-seal p2))))\n";

    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(pss.str());
    Task task = ground_task(d, p, guard);
    // Run without h2 so all dead-log binary variables remain in FDR and must be projected out by DecoupledEngine
    FDREncoder fdr(task, guard, nullptr);
    LandmarkGraph lm(task, guard, &fdr, nullptr);
    DecoupledEngine eng(task, fdr, lm, guard, true);
    check(eng.is_active(), "rel-cut active");
    check(eng.num_leaves() >= 3, "rel-cut >= 3 pkg leaves");

    SearchResult res;
    DecoupledOptions opts;
    opts.deadline_sec = 5.0;
    const bool ok = eng.run(task.initial_state, opts, res);
    check(ok && res.status == SearchStatus::Solved, "rel-cut solved");
    check(verify_plan(task, res.plan), "rel-cut plan valid");

    // Unsolvable variant: starts in mode-bad so has-seal is delete-relaxation unreachable immediately
    std::string prob_unsolv = pss.str();
    const std::size_t pos = prob_unsolv.find("(mode-good)");
    check(pos != std::string::npos, "found mode-good");
    prob_unsolv.replace(pos, 11, "(mode-bad)");
    auto p2 = parse_problem_str(prob_unsolv);
    Task task2 = ground_task(d, p2, guard);
    FDREncoder fdr2(task2, guard, nullptr);
    LandmarkGraph lm2(task2, guard, &fdr2, nullptr);
    DecoupledEngine eng2(task2, fdr2, lm2, guard, true);
    check(eng2.is_active(), "rel-cut unsolv active");
    SearchResult res2;
    const bool ok2 = eng2.run(task2.initial_state, opts, res2);
    check(ok2 && res2.status == SearchStatus::Unsolvable, "rel-cut unsolv proved");
    std::cout << "[PASS] test_backward_relevance_and_cut_learning len=" << res.plan.size() << "\n";
}

// 10. Multi-variable leaf with partial-effect CenterOps achieves exact CenterOp-aware simulation
void test_multivar_partial_eff_simulation() {
    const std::string dom = R"(
(define (domain mini-mv-sim-partial)
  (:requirements :strips :typing)
  (:types item)
  (:predicates
    (tool-a) (tool-b)
    (st-0 ?i - item) (st-1 ?i - item) (st-2 ?i - item)
    (col-0 ?i - item) (col-1 ?i - item) (col-2 ?i - item))
  (:action switch-to-b
    :parameters ()
    :precondition (tool-a)
    :effect (and (not (tool-a)) (tool-b)))
  (:action switch-to-a
    :parameters ()
    :precondition (tool-b)
    :effect (and (not (tool-b)) (tool-a)))
  (:action finish-1
    :parameters (?i - item)
    :precondition (and (tool-a) (st-0 ?i) (col-0 ?i))
    :effect (and (not (st-0 ?i)) (st-1 ?i) (not (col-0 ?i)) (col-1 ?i)))
  (:action finish-2
    :parameters (?i - item)
    :precondition (and (tool-a) (st-1 ?i) (col-1 ?i))
    :effect (and (not (st-1 ?i)) (st-2 ?i) (not (col-1 ?i)) (col-2 ?i)))
  (:action finish-alt
    :parameters (?i - item)
    :precondition (and (tool-a) (st-0 ?i) (col-0 ?i))
    :effect (and (not (st-0 ?i)) (st-1 ?i) (not (col-0 ?i)) (col-2 ?i)))
  (:action reset-col-from-2
    :parameters (?i - item)
    :precondition (and (tool-b) (col-2 ?i))
    :effect (and (not (tool-b)) (tool-a) (not (col-2 ?i)) (col-1 ?i))))
)";
    const std::string prob = R"(
(define (problem p-mv-sim-partial)
  (:domain mini-mv-sim-partial)
  (:objects p1 p2 p3 - item)
  (:init
    (tool-a)
    (st-0 p1) (col-0 p1)
    (st-0 p2) (col-0 p2)
    (st-0 p3) (col-0 p3))
  (:goal (and (st-2 p1) (col-2 p1) (st-2 p2) (col-2 p2) (st-2 p3) (col-1 p3))))
)";
    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    H2Result h2 = run_h2_pruning(task, guard);
    FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
    LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);
    DecoupledEngine eng(task, fdr, lm, guard, true);
    check(eng.is_active(), "mv-sim-partial active");
    check(eng.num_multivar_leaves() == 3, "mv-sim-partial 3 multivar leaves");
    check(eng.num_sim_leaves() >= 2, "mv-sim-partial CenterOp-aware sim active on partial-eff leaves");

    SearchResult res;
    DecoupledOptions opts;
    opts.deadline_sec = 5.0;
    const bool ok = eng.run(task.initial_state, opts, res);
    check(ok && res.status == SearchStatus::Solved, "mv-sim-partial solved");
    check(verify_plan(task, res.plan), "mv-sim-partial plan valid");
    std::cout << "[PASS] test_multivar_partial_eff_simulation sim=" << eng.num_sim_leaves()
              << " len=" << res.plan.size() << "\n";
}

// 11. Leaf-edge-aware monotone center variable dominance (deadline clock read by leaf ops)
//     plus release-time soundness negative control (later time enables leaf op that earlier time cannot).
void test_leaf_edge_monotone_center_var() {
    const std::string dom = R"(
(define (domain mini-clock-deliver)
  (:requirements :strips :typing)
  (:types loc pkg tm)
  (:predicates
    (at-t ?l - loc) (conn ?a ?b - loc)
    (time-now ?t - tm) (next-t ?a ?b - tm) (le ?a ?b - tm)
    (at-p ?p - pkg ?l - loc) (in-p ?p - pkg) (delivered ?p - pkg)
    (dest ?p - pkg ?l - loc) (deadline ?p - pkg ?t - tm))
  (:action drive
    :parameters (?a ?b - loc ?t1 ?t2 - tm)
    :precondition (and (at-t ?a) (conn ?a ?b) (time-now ?t1) (next-t ?t1 ?t2))
    :effect (and (not (at-t ?a)) (at-t ?b) (not (time-now ?t1)) (time-now ?t2)))
  (:action load
    :parameters (?p - pkg ?l - loc)
    :precondition (and (at-t ?l) (at-p ?p ?l))
    :effect (and (not (at-p ?p ?l)) (in-p ?p)))
  (:action unload
    :parameters (?p - pkg ?l - loc)
    :precondition (and (at-t ?l) (in-p ?p))
    :effect (and (not (in-p ?p)) (at-p ?p ?l)))
  (:action deliver
    :parameters (?p - pkg ?l - loc ?t1 ?td - tm)
    :precondition (and (at-p ?p ?l) (dest ?p ?l) (time-now ?t1) (deadline ?p ?td) (le ?t1 ?td))
    :effect (and (not (at-p ?p ?l)) (delivered ?p))))
)";
    const std::string prob = R"(
(define (problem p-clock-deliver)
  (:domain mini-clock-deliver)
  (:objects l0 l1 l2 - loc p1 p2 - pkg t0 t1 t2 t3 t4 - tm)
  (:init
    (at-t l0) (time-now t0)
    (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1)
    (next-t t0 t1) (next-t t1 t2) (next-t t2 t3) (next-t t3 t4)
    (le t0 t0) (le t0 t1) (le t0 t2) (le t0 t3) (le t0 t4)
    (le t1 t1) (le t1 t2) (le t1 t3) (le t1 t4)
    (le t2 t2) (le t2 t3) (le t2 t4)
    (le t3 t3) (le t3 t4)
    (le t4 t4)
    (at-p p1 l0) (dest p1 l2) (deadline p1 t3)
    (at-p p2 l1) (dest p2 l2) (deadline p2 t4))
  (:goal (and (delivered p1) (delivered p2))))
)";
    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    H2Result h2 = run_h2_pruning(task, guard);
    FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
    LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);
    DecoupledEngine eng(task, fdr, lm, guard, true);
    check(eng.is_active(), "clock-deliver active");
    check(eng.num_monotone_center_vars() >= 1,
          "leaf-edge-aware monotone dominance must detect time-now");

    SearchResult res;
    DecoupledOptions opts;
    opts.deadline_sec = 5.0;
    const bool ok = eng.run(task.initial_state, opts, res);
    check(ok && res.status == SearchStatus::Solved, "clock-deliver solved");
    check(verify_plan(task, res.plan), "clock-deliver plan valid");

    // Soundness negative control: a leaf op with a release-time window (only enabled at t2..t4,
    // NOT at t0..t1) MUST NOT falsely allow t0 to dominate t2 (which would prune the only solution!).
    const std::string prob_release = R"(
(define (problem p-clock-release)
  (:domain mini-clock-deliver)
  (:objects l0 l1 l2 - loc p1 p2 - pkg t0 t1 t2 t3 t4 - tm)
  (:init
    (at-t l0) (time-now t0)
    (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1)
    (next-t t0 t1) (next-t t1 t2) (next-t t2 t3) (next-t t3 t4)
    (le t2 t3) (le t3 t3)
    (le t2 t4) (le t3 t4) (le t4 t4)
    (at-p p1 l0) (dest p1 l0) (deadline p1 t3)
    (at-p p2 l0) (dest p2 l0) (deadline p2 t4))
  (:goal (and (delivered p1) (delivered p2))))
)";
    auto pr = parse_problem_str(prob_release);
    Task task_r = ground_task(d, pr, guard);
    H2Result h2_r = run_h2_pruning(task_r, guard);
    FDREncoder fdr_r(task_r, guard, h2_r.computed ? &h2_r : nullptr);
    LandmarkGraph lm_r(task_r, guard, &fdr_r, h2_r.computed ? &h2_r : nullptr);
    DecoupledEngine eng_r(task_r, fdr_r, lm_r, guard, true);
    check(eng_r.is_active(), "clock-release active");
    SearchResult res_r;
    const bool ok_r = eng_r.run(task_r.initial_state, opts, res_r);
    check(ok_r && res_r.status == SearchStatus::Solved,
          "clock-release solved (t0 must NOT falsely dominate t2!)");
    check(verify_plan(task_r, res_r.plan), "clock-release plan valid");
    std::cout << "[PASS] test_leaf_edge_monotone_center_var mono=" << eng.num_monotone_center_vars()
              << " len=" << res.plan.size() << " release_len=" << res_r.plan.size() << "\n";
}

// 12. Pure inverted-fork 1-var mobility graph with low op_frac (< 0.20) due to many CenterOps
//     reading the agent position (e.g. swap/pickup/putdown) must still activate mobility decoupling.
void test_pure_mobility_graph_low_op_frac() {
    const std::string dom = R"(
(define (domain mini-pure-mobility)
  (:requirements :strips :typing)
  (:types cell item)
  (:predicates
    (at-agent ?c - cell) (conn ?a ?b - cell)
    (at-item ?i - item ?c - cell) (holding ?i - item) (hand-empty)
    (diff ?a ?b - item))
  (:action move
    :parameters (?a ?b - cell)
    :precondition (and (at-agent ?a) (conn ?a ?b))
    :effect (and (not (at-agent ?a)) (at-agent ?b)))
  (:action pickup
    :parameters (?c - cell ?i - item)
    :precondition (and (at-agent ?c) (at-item ?i ?c) (hand-empty))
    :effect (and (not (at-item ?i ?c)) (not (hand-empty)) (holding ?i)))
  (:action putdown
    :parameters (?c - cell ?i - item)
    :precondition (and (at-agent ?c) (holding ?i))
    :effect (and (not (holding ?i)) (hand-empty) (at-item ?i ?c)))
  (:action swap-item
    :parameters (?c - cell ?new ?old - item)
    :precondition (and (at-agent ?c) (holding ?old) (at-item ?new ?c) (diff ?new ?old))
    :effect (and (not (holding ?old)) (not (at-item ?new ?c))
                 (holding ?new) (at-item ?old ?c))))
)";
    std::ostringstream pss;
    pss << "(define (problem p-pure-mob)\n"
        << "  (:domain mini-pure-mobility)\n"
        << "  (:objects ";
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) pss << "c" << r << "-" << c << " ";
    }
    pss << "- cell k0 k1 k2 k3 k4 - item)\n"
        << "  (:init (at-agent c0-0) (hand-empty)\n";
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            if (r + 1 < 8) {
                pss << "    (conn c" << r << "-" << c << " c" << (r + 1) << "-" << c << ")\n";
                pss << "    (conn c" << (r + 1) << "-" << c << " c" << r << "-" << c << ")\n";
            }
            if (c + 1 < 8) {
                pss << "    (conn c" << r << "-" << c << " c" << r << "-" << (c + 1) << ")\n";
                pss << "    (conn c" << r << "-" << (c + 1) << " c" << r << "-" << c << ")\n";
            }
        }
    }
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (i != j) pss << "    (diff k" << i << " k" << j << ")\n";
        }
    }
    pss << "    (at-item k0 c0-1) (at-item k1 c1-0) (at-item k2 c0-2)\n"
        << "    (at-item k3 c2-0) (at-item k4 c1-1))\n"
        << "  (:goal (and (at-item k0 c7-7) (at-item k1 c7-0)\n"
        << "              (at-item k2 c0-7) (at-item k3 c4-4) (at-item k4 c5-5))))\n";

    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(pss.str());
    Task task = ground_task(d, p, guard);
    H2Result h2 = run_h2_pruning(task, guard);
    FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
    LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);
    DecoupledEngine eng(task, fdr, lm, guard, true);
    check(eng.is_active(), "pure mobility low-op-frac active");
    check(eng.is_mobility_only(), "pure mobility low-op-frac is mobility_only");
    check(!eng.is_strong_factoring(), "pure mobility low-op-frac is not strong_factoring");
    check(eng.num_leaf_ops() >= 200, "pure mobility low-op-frac has >= 200 leaf ops");

    SearchResult res;
    DecoupledOptions opts;
    opts.deadline_sec = 5.0;
    const bool ok = eng.run(task.initial_state, opts, res);
    check(ok && res.status == SearchStatus::Solved, "pure mobility low-op-frac solved");
    check(verify_plan(task, res.plan), "pure mobility low-op-frac plan valid");
    std::cout << "[PASS] test_pure_mobility_graph_low_op_frac lops=" << eng.num_leaf_ops()
              << " len=" << res.plan.size() << "\n";
}

} // namespace

int main() {
    test_fork_decoupling();
    test_mobility_decoupling();
    test_unsolvable_fork();
    test_small_or_normalization();
    test_multivar_pure_fork_leaf();
    test_multivar_partial_center_op();
    test_conflicting_goal_pos_unsolvable();
    test_trivial_single_leaf_not_activated();
    test_backward_relevance_and_cut_learning();
    test_multivar_partial_eff_simulation();
    test_leaf_edge_monotone_center_var();
    test_pure_mobility_graph_low_op_frac();
    std::cout << "All DecoupledEngine tests passed!\n";
    return 0;
}
