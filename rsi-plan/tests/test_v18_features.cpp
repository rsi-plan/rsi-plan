#include "fixture_memory.hpp"
#include "decoupled.hpp"
#include "fdr.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "heuristic.hpp"
#include "landmarks.hpp"
#include "lifted.hpp"
#include "nogoods.hpp"
#include "parser.hpp"
#include "red_black.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "successor_generator.hpp"
#include "task.hpp"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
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

// 1. Ground-SCC derived negation:
//    - Acyclic ground instance inside a recursive predicate stratum discovers exact landmarks.
//    - Cyclic ground instance never triggers a false DEAD_END or false Unsolvable.
//    - Derived landmark chains propagate instantaneously in 1 action step (ord_preds, not gn_preds).
void test_ground_scc_and_axiom_landmarks() {
    const std::string dom = R"(
        (define (domain psr-like-scc)
          (:requirements :strips :derived-predicates :negative-preconditions)
          (:predicates (edge ?x ?y) (fault ?x) (closed ?x) (unsafe ?x) (affected ?x) (done))
          (:derived (unsafe ?x) (and (closed ?x) (fault ?x)))
          (:derived (unsafe ?x) (and (closed ?x) (exists (?y) (and (edge ?y ?x) (unsafe ?y)))))
          (:derived (affected ?x) (unsafe ?x))
          (:action open
            :parameters (?x)
            :precondition (closed ?x)
            :effect (not (closed ?x)))
          (:action finish
            :parameters ()
            :precondition (and (not (affected a)) (not (affected b)) (not (affected c)))
            :effect (done)))
    )";
    // a has fault (non-cyclic base rule: closed(a) => unsafe(a));
    // b <-> c form a ground cycle with entry from a.
    const std::string prob = R"(
        (define (problem psr-like-p1) (:domain psr-like-scc)
          (:objects a b c)
          (:init (fault a) (closed a) (closed b) (closed c) (edge a b) (edge b c) (edge c b))
          (:goal (and (done) (not (affected a)) (not (affected b)) (not (affected c)))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);

    FDREncoder fdr(task, guard);
    LandmarkGraph lm(task, guard, &fdr, nullptr, true);
    REQ(lm.is_active(), "landmark graph must be active");

    WorkingState ws0 = task.initial_state;
    task.evaluate_axioms(ws0);
    Heuristic h(task, false, true);
    std::vector<int> prefs;
    double h0 = h.evaluate(ws0, guard, prefs, nullptr);
    REQ(std::isfinite(h0), "cyclic + acyclic recursive derived predicate must stay finite");

    // Apply open(a): in a single concrete step, unsafe(a), unsafe(b), unsafe(c) and all affected(*)
    // become FALSE simultaneously. Instantaneous axiom ordering must drop h_lm immediately!
    int open_a = -1;
    for (int i = 0; i < static_cast<int>(task.operators.size()); ++i) {
        if (task.op_name(i) == "open a") open_a = i;
    }
    REQ(open_a >= 0, "open a operator must exist");
    WorkingState ws1(task.num_facts);
    std::vector<int> fired;
    task.apply(task.operators[static_cast<std::size_t>(open_a)], ws0, ws1, fired);
    task.evaluate_axioms(ws1);

    std::vector<std::uint64_t> r0(lm.num_words(), 0ULL);
    std::vector<std::uint64_t> r1(lm.num_words(), 0ULL);
    const int h_lm0 = lm.evaluate_root_h(ws0, r0.data());
    const int h_lm1 = lm.evaluate_h(ws1, r0.data(), r1.data());
    REQ(h_lm1 < h_lm0, "opening a must immediately satisfy derived landmarks in 1 step");
    REQ(h_lm1 == 1, "after opening a, only (done) landmark should remain unreached");

    ProbeOptions probes;
    probes.agenda = false;
    SearchResult res = run_gbfs(task, guard, true, true, probes);
    REQ(res.status == SearchStatus::Solved, "psr-like-scc task must be solved");
    REQ(verify_grounded_plan(task, res), "plan must verify");
    std::cout << "[PASS] test_ground_scc_and_axiom_landmarks\n";
}

// 2. Binary initial-value negative landmarks & non-truncated natural orderings on pure STRIPS.
void test_complete_rhw_and_binary_neg_landmarks() {
    const std::string dom = R"(
        (define (domain mini-bw)
          (:requirements :strips)
          (:predicates (on ?x ?y) (ontable ?x) (clear ?x) (holding ?x) (handempty))
          (:action pickup :parameters (?x)
            :precondition (and (clear ?x) (ontable ?x) (handempty))
            :effect (and (holding ?x) (not (ontable ?x)) (not (clear ?x)) (not (handempty))))
          (:action putdown :parameters (?x)
            :precondition (holding ?x)
            :effect (and (ontable ?x) (clear ?x) (handempty) (not (holding ?x))))
          (:action stack :parameters (?x ?y)
            :precondition (and (holding ?x) (clear ?y))
            :effect (and (on ?x ?y) (clear ?x) (handempty) (not (holding ?x)) (not (clear ?y))))
          (:action unstack :parameters (?x ?y)
            :precondition (and (on ?x ?y) (clear ?x) (handempty))
            :effect (and (holding ?x) (clear ?y) (not (on ?x ?y)) (not (clear ?x)) (not (handempty)))))
    )";
    const std::string prob = R"(
        (define (problem mini-bw-p1) (:domain mini-bw)
          (:objects a b c d)
          (:init (handempty) (ontable a) (on b a) (on c b) (on d c) (clear d))
          (:goal (and (on a b) (on b c) (on c d))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);
    FDREncoder fdr(task, guard);

    LandmarkGraph lm_old(task, guard, &fdr, nullptr, false);
    LandmarkGraph lm_new(task, guard, &fdr, nullptr, true);
    REQ(lm_new.is_active(), "v18 landmark graph must be active");
    REQ(lm_new.num_landmarks() >= lm_old.num_landmarks(),
        "v18 binary negative landmarks must not reduce discovered landmarks");
    REQ(lm_new.num_natural_orderings() >= lm_old.num_natural_orderings(),
        "v18 exact natural orderings must be >= v17");

    ProbeOptions probes;
    probes.agenda = false;
    SearchResult res = run_gbfs(task, guard, true, true, probes);
    REQ(res.status == SearchStatus::Solved, "mini-bw must be solved");
    REQ(verify_grounded_plan(task, res), "mini-bw plan must verify");
    std::cout << "[PASS] test_complete_rhw_and_binary_neg_landmarks\n";
}

// 3. Multi-variable Star-Topology Decoupled Search (coupled 2-var pure-fork leaves).
void test_multivar_decoupled() {
    const std::string dom = R"(
        (define (domain coupled-finish)
          (:requirements :strips)
          (:predicates
            (hub-a) (hub-b)
            (p1-raw) (p1-smooth) (p1-unpainted) (p1-red)
            (p2-raw) (p2-smooth) (p2-unpainted) (p2-red))
          (:action switch-hub
            :parameters ()
            :precondition (hub-a)
            :effect (and (not (hub-a)) (hub-b)))
          (:action switch-back
            :parameters ()
            :precondition (hub-b)
            :effect (and (not (hub-b)) (hub-a)))
          (:action finish-p1
            :parameters ()
            :precondition (and (hub-b) (p1-raw) (p1-unpainted))
            :effect (and (not (p1-raw)) (p1-smooth) (not (p1-unpainted)) (p1-red)))
          (:action finish-p2
            :parameters ()
            :precondition (and (hub-b) (p2-raw) (p2-unpainted))
            :effect (and (not (p2-raw)) (p2-smooth) (not (p2-unpainted)) (p2-red))))
    )";
    const std::string prob = R"(
        (define (problem coupled-finish-p1) (:domain coupled-finish)
          (:init (hub-a) (p1-raw) (p1-unpainted) (p2-raw) (p2-unpainted))
          (:goal (and (hub-a) (p1-smooth) (p1-red) (p2-smooth) (p2-red))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);
    FDREncoder fdr(task, guard);
    LandmarkGraph lm(task, guard, &fdr, nullptr, true);

    DecoupledEngine dec_1var(task, fdr, lm, guard, false);
    REQ(!dec_1var.is_active(), "1-var decoupled should not activate when all ops modify 2 vars");

    DecoupledEngine dec_mv(task, fdr, lm, guard, true);
    REQ(dec_mv.is_active(), "multi-var decoupled must activate on 2-var coupled fork leaves");
    REQ(dec_mv.num_multivar_leaves() >= 2, "must discover >=2 multi-var leaves");

    WorkingState ws0 = task.initial_state;
    DecoupledOptions opts;
    opts.deadline_sec = 5.0;
    SearchResult res;
    REQ(dec_mv.run(ws0, opts, res), "multi-var decoupled must solve");
    REQ(res.status == SearchStatus::Solved, "status must be Solved");
    REQ(verify_grounded_plan(task, res), "multi-var decoupled plan must verify");
    std::cout << "[PASS] test_multivar_decoupled\n";
}

// 4. CE-safe backward-h^2 + DTG sink trap + u-trap soundness.
void test_ce_h2_and_structural_dead_ends() {
    // Domain with conditional effect where entering trap state is a dead end, while normal CE path solves.
    const std::string dom = R"(
        (define (domain ce-bwd-test)
          (:requirements :strips :conditional-effects)
          (:predicates (s0) (s1) (s2) (flag) (bonus) (dead-flag) (goal-ok))
          (:action bad-step
            :parameters ()
            :precondition (s0)
            :effect (and (not (s0)) (s2) (when (flag) (dead-flag))))
          (:action good-step
            :parameters ()
            :precondition (s0)
            :effect (and (not (s0)) (s1) (when (flag) (bonus))))
          (:action win
            :parameters ()
            :precondition (and (s1) (bonus))
            :effect (goal-ok)))
    )";
    const std::string prob = R"(
        (define (problem ce-bwd-p1) (:domain ce-bwd-test)
          (:init (s0) (flag))
          (:goal (goal-ok)))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task orig = ground_task(d, p, guard);
    Task task = orig;

    H2Result h2 = run_h2_pruning(task, guard, 0.35, true);
    REQ(h2.computed && !h2.proved_unsolvable, "CE-safe h^2 must not falsely declare solvable task unsolvable");

    FDREncoder fdr(task, guard, &h2);
    DeadEndNogoodDB ng(task, fdr, guard);
    ng.seed_h2_dead_end_pairs(h2);
    ng.seed_structural_dead_ends(&h2);

    ProbeOptions probes;
    probes.agenda = false;
    SearchResult res = run_gbfs(orig, guard, true, true, probes);
    REQ(res.status == SearchStatus::Solved, "CE task must still solve");
    REQ(verify_grounded_plan(orig, res), "CE task plan must verify against original unpruned task");
    std::cout << "[PASS] test_ce_h2_and_structural_dead_ends\n";
}

// 5. Lifted ForwardRule blowup fix: schema with 200 ground preconditions and 200 ground adds
//    must compile & solve in milliseconds without blowing up memory.
void test_lifted_ground_heavy_schema_no_blowup() {
    std::ostringstream dom;
    dom << "(define (domain ground-heavy)\n"
        << "  (:requirements :strips :typing)\n"
        << "  (:types item)\n"
        << "  (:constants";
    for (int i = 0; i < 200; ++i) dom << " c" << i;
    dom << " - item)\n"
        << "  (:predicates (ready ?x - item) (done ?x - item) (step ?x - item))\n"
        << "  (:action big-copy\n"
        << "    :parameters (?s - item)\n"
        << "    :precondition (and (step ?s)";
    for (int i = 0; i < 200; ++i) dom << " (ready c" << i << ")";
    dom << ")\n"
        << "    :effect (and";
    for (int i = 0; i < 200; ++i) dom << " (done c" << i << ")";
    dom << ")))\n";

    std::ostringstream prob;
    prob << "(define (problem gh-p1) (:domain ground-heavy)\n"
         << "  (:objects s0 - item)\n"
         << "  (:init (step s0)";
    for (int i = 0; i < 200; ++i) prob << " (ready c" << i << ")";
    prob << ")\n"
         << "  (:goal (and (done c0) (done c199))))\n";

    ResourceGuard guard(5.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom.str());
    auto p = parse_problem_str(prob.str());
    validate_semantics(d, p);

    const auto t0 = std::chrono::steady_clock::now();
    LiftedOptions opts;
    opts.lifted_bfws = true;
    SearchResult res = run_lifted(d, p, guard, opts);
    const double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    REQ(res.status == SearchStatus::Solved, "ground-heavy lifted task must solve");
    REQ(dt < 2.0, "ground-heavy lifted compilation & solve must finish fast without ForwardRule blowup");
    std::cout << "[PASS] test_lifted_ground_heavy_schema_no_blowup (" << dt << "s)\n";
}

// 6. Deep h_add cost saturation (> 2^34 >> kInfCost32) must saturate at kMaxFiniteCost32,
//    never collapsing to DEAD_END or declaring a solvable deep-chain task unsolvable.
void test_hadd_deep_saturation_soundness() {
    std::ostringstream dom;
    dom << "(define (domain deep-sat)\n"
        << "  (:requirements :strips)\n"
        << "  (:predicates";
    for (int i = 0; i <= 34; ++i) dom << " (a" << i << ") (b" << i << ")";
    dom << ")\n";
    for (int i = 1; i <= 34; ++i) {
        dom << "  (:action step-a" << i << " :parameters ()\n"
            << "    :precondition (and (a" << (i - 1) << ") (b" << (i - 1) << "))\n"
            << "    :effect (a" << i << "))\n"
            << "  (:action step-b" << i << " :parameters ()\n"
            << "    :precondition (and (a" << (i - 1) << ") (b" << (i - 1) << "))\n"
            << "    :effect (b" << i << "))\n";
    }
    dom << ")\n";

    std::string prob =
        "(define (problem deep-sat-p1) (:domain deep-sat)\n"
        "  (:init (a0) (b0))\n"
        "  (:goal (a34)))\n";

    ResourceGuard guard(5.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom.str());
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);

    Heuristic h(task, false, true);
    REQ(h.uses_h_add(), "small deep-sat task must use h_add");
    std::vector<int> pref;
    const double h0 = h.evaluate(task.initial_state, guard, pref);
    REQ(h0 != Heuristic::DEAD_END && h0 >= 30.0,
        "saturated h_add must remain finite and extract a valid relaxed plan");

    ProbeOptions probes;
    probes.agenda = false;
    SearchResult res = run_gbfs(task, guard, true, true, probes);
    REQ(res.status == SearchStatus::Solved, "saturated h_add task must solve, never false Unsolvable");
    REQ(verify_grounded_plan(task, res), "deep-sat plan must verify");
    std::cout << "[PASS] test_hadd_deep_saturation_soundness (h0=" << h0 << ")\n";
}

} // namespace

int main() {
    test_ground_scc_and_axiom_landmarks();
    test_complete_rhw_and_binary_neg_landmarks();
    test_multivar_decoupled();
    test_ce_h2_and_structural_dead_ends();
    test_lifted_ground_heavy_schema_no_blowup();
    test_hadd_deep_saturation_soundness();
    std::cout << "All v0.18 feature tests passed!\n";
    return 0;
}
