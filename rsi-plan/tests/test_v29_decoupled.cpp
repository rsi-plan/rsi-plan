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
#include <string>
#include <vector>

namespace autoplan {
namespace v28_dec_detail {
std::size_t last_dom_pruned(const DecoupledEngine& e) noexcept;
}
namespace v29_dec_detail {
bool last_used_dom(const DecoupledEngine& e) noexcept;
bool last_used_two_stage(const DecoupledEngine& e) noexcept;
}
} // namespace autoplan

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

// 1. Symmetric mobility leaf detection, use_dom == false, and asymmetric negative check.
void test_symmetric_mobility_no_dom() {
    const std::string dom_sym = R"(
(define (domain sym-corridor)
  (:requirements :strips :typing)
  (:types cell)
  (:predicates
    (at ?c - cell) (adj ?a ?b - cell) (flag ?c - cell))
  (:action step
    :parameters (?a ?b - cell)
    :precondition (and (at ?a) (adj ?a ?b))
    :effect (and (not (at ?a)) (at ?b)))
  (:action mark
    :parameters (?c - cell)
    :precondition (and (at ?c))
    :effect (and (flag ?c))))
)";
    const std::string prob_sym = R"(
(define (problem p-sym)
  (:domain sym-corridor)
  (:objects c0 c1 c2 c3 c4 c5 - cell)
  (:init
    (at c0)
    (adj c0 c1) (adj c1 c0)
    (adj c1 c2) (adj c2 c1)
    (adj c2 c3) (adj c3 c2)
    (adj c3 c4) (adj c4 c3)
    (adj c4 c5) (adj c5 c4))
  (:goal (and (flag c0) (flag c1) (flag c2) (flag c3) (flag c4) (flag c5))))
)";
    {
        ResourceGuard guard(10.0);
        auto d = parse_domain_str(dom_sym);
        auto p = parse_problem_str(prob_sym);
        Task task = ground_task(d, p, guard);
        H2Result h2 = run_h2_pruning(task, guard);
        FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
        LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);

        DecoupledEngine eng(task, fdr, lm, guard, true, nullptr, nullptr,
                            true, true, true, true, 0.0, true, true, true, true);
        check(eng.is_active(), "sym mobility active");
        check(eng.is_mobility_only(), "sym mobility is 1-leaf");
        check(eng.is_symmetric_mobility(), "sym mobility detected");
        check(eng.leaf_op_compression_ratio() >= 0.5, "sym mobility high op compression");

        SearchResult res;
        DecoupledOptions opts;
        opts.use_v29_dec = true;
        opts.deadline_sec = 5.0;
        const bool ok = eng.run(task.initial_state, opts, res);
        check(ok && res.status == SearchStatus::Solved, "sym mobility solved");
        check(verify_plan(task, res.plan), "sym mobility plan valid");
        check(!v29_dec_detail::last_used_dom(eng), "sym mobility skipped center_buckets (use_dom==false)");
        check(v28_dec_detail::last_dom_pruned(eng) == 0, "sym mobility zero dom_pruned");

        // Verify v29 gating: disabling v29 restores legacy behavior.
        DecoupledEngine eng_off(task, fdr, lm, guard, true, nullptr, nullptr,
                                true, true, true, true, 0.0, true, true, true, false);
        check(eng_off.is_active(), "sym mobility off active");
        check(!eng_off.is_symmetric_mobility(), "sym mobility gated off when enable_v29_dec=false");
        SearchResult res_off;
        DecoupledOptions opts_off;
        opts_off.use_v29_dec = false;
        opts_off.deadline_sec = 5.0;
        check(eng_off.run(task.initial_state, opts_off, res_off) &&
                  res_off.status == SearchStatus::Solved,
              "sym mobility off solved");
        check(v29_dec_detail::last_used_dom(eng_off), "legacy mode keeps use_dom==true");
    }

    // Asymmetric directed edge -> must NOT be classified as symmetric_mobility.
    const std::string prob_asym = R"(
(define (problem p-asym)
  (:domain sym-corridor)
  (:objects c0 c1 c2 c3 c4 c5 - cell)
  (:init
    (at c0)
    (adj c0 c1) (adj c1 c0)
    (adj c1 c2) (adj c2 c1)
    (adj c2 c3)
    (adj c3 c4) (adj c4 c3)
    (adj c4 c5) (adj c5 c4))
  (:goal (and (flag c2) (flag c5))))
)";
    {
        ResourceGuard guard(10.0);
        auto d = parse_domain_str(dom_sym);
        auto p = parse_problem_str(prob_asym);
        Task task = ground_task(d, p, guard);
        H2Result h2 = run_h2_pruning(task, guard);
        FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
        LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);
        DecoupledEngine eng(task, fdr, lm, guard, true, nullptr, nullptr,
                            true, true, true, true, 0.0, true, true, true, true);
        check(eng.is_active(), "asym mobility active");
        check(!eng.is_symmetric_mobility(), "directed edge must NOT set symmetric_mobility");
    }
    std::cout << "[PASS] test_symmetric_mobility_no_dom\n";
}

// 2. Prevail-coupled leaf-buffer merging {L, v} + pure-fork preservation check.
void test_prevail_coupled_leaf_buffer() {
    const std::string dom = R"(
(define (domain carrier-buffer)
  (:requirements :strips :typing :negative-preconditions)
  (:types pos)
  (:predicates
    (at ?p - pos)
    (has-item)
    (painted ?p - pos)
    (adj ?a ?b - pos)
    (supply ?p - pos))
  (:action move
    :parameters (?a ?b - pos)
    :precondition (and (at ?a) (adj ?a ?b))
    :effect (and (not (at ?a)) (at ?b)))
  (:action take-item
    :parameters (?p - pos)
    :precondition (and (at ?p) (supply ?p) (not (has-item)))
    :effect (and (has-item)))
  (:action drop-item
    :parameters (?p - pos)
    :precondition (and (at ?p) (supply ?p) (has-item))
    :effect (and (not (has-item))))
  (:action apply-item
    :parameters (?p - pos)
    :precondition (and (at ?p) (has-item) (not (painted ?p)))
    :effect (and (painted ?p) (not (has-item))))
  (:action scrape-item
    :parameters (?p - pos)
    :precondition (and (at ?p) (not (has-item)) (painted ?p))
    :effect (and (not (painted ?p)) (has-item))))
)";
    const std::string prob = R"(
(define (problem p-buf)
  (:domain carrier-buffer)
  (:objects p0 p1 p2 p3 p4 p5 p6 p7 p8 p9 - pos)
  (:init
    (at p0) (supply p0)
    (adj p0 p1) (adj p1 p0)
    (adj p1 p2) (adj p2 p1)
    (adj p2 p3) (adj p3 p2)
    (adj p3 p4) (adj p4 p3)
    (adj p4 p5) (adj p5 p4)
    (adj p5 p6) (adj p6 p5)
    (adj p6 p7) (adj p7 p6)
    (adj p7 p8) (adj p8 p7)
    (adj p8 p9) (adj p9 p8)
    (adj p9 p0) (adj p0 p9)
    (adj p0 p5) (adj p5 p0)
    (adj p2 p7) (adj p7 p2)
    (painted p1))
  (:goal (and (painted p1) (painted p3) (painted p5) (painted p7) (painted p9) (not (has-item)))))
)";
    {
        ResourceGuard guard(10.0);
        auto d = parse_domain_str(dom);
        auto p = parse_problem_str(prob);
        Task task = ground_task(d, p, guard);
        H2Result h2 = run_h2_pruning(task, guard);
        FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
        LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);

        DecoupledEngine eng(task, fdr, lm, guard, true, nullptr, nullptr,
                            true, true, true, true, 0.0, true, true, true, true);
        DecoupledEngine eng_off(task, fdr, lm, guard, true, nullptr, nullptr,
                                true, true, true, true, 0.0, true, true, true, false);
        check(eng.is_active(), "prevail-buf active");
        check(eng.num_leaves() == 1, "prevail-buf 1 leaf");
        check(eng.num_multivar_leaves() == 1, "prevail-buf merged {at, has-item} into 2-var leaf");
        check(eng.is_symmetric_mobility(), "prevail-buf leaf is symmetric");
        check(eng_off.num_multivar_leaves() == 0, "v29 disabled does not merge prevail-buf");
        check(eng.num_leaf_ops() == eng_off.num_leaf_ops() + 2,
              "prevail-buf increases num_leaf_ops by exact take/drop ops");

        SearchResult res;
        DecoupledOptions opts;
        opts.use_v29_dec = true;
        opts.deadline_sec = 5.0;
        const bool ok = eng.run(task.initial_state, opts, res);
        check(ok && res.status == SearchStatus::Solved, "prevail-buf solved");
        check(verify_plan(task, res.plan), "prevail-buf plan valid including neg leaf goal");
        check(!v29_dec_detail::last_used_dom(eng), "prevail-buf symmetric skips center_buckets");
    }

    // Pure-fork regression check: truck + 3 packages must keep 3 pure-fork leaves.
    const std::string fork_dom = R"(
(define (domain mini-fork)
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
    const std::string fork_prob = R"(
(define (problem p-fork)
  (:domain mini-fork)
  (:objects l0 l1 l2 l3 - loc p1 p2 p3 - pkg)
  (:init
    (at-t l0)
    (conn l0 l1) (conn l1 l0)
    (conn l1 l2) (conn l2 l1)
    (conn l2 l3) (conn l3 l2)
    (at-p p1 l0) (at-p p2 l1) (at-p p3 l2))
  (:goal (and (at-p p1 l3) (at-p p2 l3) (at-p p3 l0))))
)";
    {
        ResourceGuard guard(10.0);
        auto d = parse_domain_str(fork_dom);
        auto p = parse_problem_str(fork_prob);
        Task task = ground_task(d, p, guard);
        H2Result h2 = run_h2_pruning(task, guard);
        FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
        LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);
        DecoupledEngine eng(task, fdr, lm, guard, true, nullptr, nullptr,
                            true, true, true, true, 0.0, true, true, true, true);
        check(eng.is_active(), "fork preservation active");
        check(eng.num_leaves() == 3, "fork keeps 3 package leaves");
        check(eng.num_pure_fork_goals() == 3, "fork keeps 3 pure-fork goals");
        check(eng.num_multivar_leaves() == 0, "fork does not swallow pkg into truck");
    }
    std::cout << "[PASS] test_prevail_coupled_leaf_buffer\n";
}

// 3. Synthetic reversible-preservation-goal ramp task (height 6 with full zero restoration).
void test_two_stage_rev_pres_ramp() {
    const std::string dom = R"(
(define (domain synth-ramp)
  (:requirements :typing :negative-preconditions)
  (:types lvl cell)
  (:predicates
    (elev ?c - cell ?h - lvl)
    (agent ?c - cell)
    (carry)
    (next ?hi ?lo - lvl)
    (adj ?a ?b - cell)
    (base ?c - cell))
  (:action walk
    :parameters (?a ?b - cell ?h - lvl)
    :precondition (and (agent ?a) (adj ?a ?b) (elev ?a ?h) (elev ?b ?h))
    :effect (and (not (agent ?a)) (agent ?b)))
  (:action climb
    :parameters (?a - cell ?ha - lvl ?b - cell ?hb - lvl)
    :precondition (and (agent ?a) (adj ?a ?b) (elev ?a ?ha) (elev ?b ?hb) (next ?hb ?ha))
    :effect (and (not (agent ?a)) (agent ?b)))
  (:action descend
    :parameters (?a - cell ?ha - lvl ?b - cell ?hb - lvl)
    :precondition (and (agent ?a) (adj ?a ?b) (elev ?a ?ha) (elev ?b ?hb) (next ?ha ?hb))
    :effect (and (not (agent ?a)) (agent ?b)))
  (:action stack
    :parameters (?r ?t - cell ?h0 ?h1 - lvl)
    :precondition (and (agent ?r) (adj ?r ?t) (elev ?r ?h0) (elev ?t ?h0)
                       (next ?h1 ?h0) (carry) (not (base ?t)))
    :effect (and (not (elev ?t ?h0)) (elev ?t ?h1) (not (carry))))
  (:action unstack
    :parameters (?r ?t - cell ?h1 ?h0 - lvl)
    :precondition (and (agent ?r) (adj ?r ?t) (elev ?r ?h0) (elev ?t ?h1)
                       (next ?h1 ?h0) (not (carry)))
    :effect (and (not (elev ?t ?h1)) (elev ?t ?h0) (carry)))
  (:action fetch
    :parameters (?c - cell)
    :precondition (and (agent ?c) (not (carry)) (base ?c))
    :effect (and (carry)))
  (:action discard
    :parameters (?c - cell)
    :precondition (and (agent ?c) (carry) (base ?c))
    :effect (and (not (carry)))))
)";
    const std::string prob = R"(
(define (problem p-ramp6)
  (:domain synth-ramp)
  (:objects
    h0 h1 h2 h3 h4 h5 h6 - lvl
    c00 c01 c02 c10 c11 c12 c20 c21 c22 - cell)
  (:init
    (agent c00) (base c00)
    (elev c00 h0) (elev c01 h0) (elev c02 h0)
    (elev c10 h0) (elev c11 h0) (elev c12 h0)
    (elev c20 h0) (elev c21 h0) (elev c22 h0)
    (next h1 h0) (next h2 h1) (next h3 h2) (next h4 h3) (next h5 h4) (next h6 h5)
    (adj c00 c01) (adj c01 c00) (adj c01 c02) (adj c02 c01)
    (adj c10 c11) (adj c11 c10) (adj c11 c12) (adj c12 c11)
    (adj c20 c21) (adj c21 c20) (adj c21 c22) (adj c22 c21)
    (adj c00 c10) (adj c10 c00) (adj c10 c20) (adj c20 c10)
    (adj c01 c11) (adj c11 c01) (adj c11 c21) (adj c21 c11)
    (adj c02 c12) (adj c12 c02) (adj c12 c22) (adj c22 c12))
  (:goal (and
    (elev c00 h0) (elev c01 h0) (elev c02 h0)
    (elev c10 h0) (elev c11 h0) (elev c12 h0)
    (elev c20 h0) (elev c21 h0) (elev c22 h6)
    (not (carry)))))
)";
    ResourceGuard guard(10.0);
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    Task task = ground_task(d, p, guard);
    H2Result h2 = run_h2_pruning(task, guard);
    FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
    LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);

    DecoupledEngine eng(task, fdr, lm, guard, true, nullptr, nullptr,
                        true, true, true, true, 0.0, true, true, true, true);
    check(eng.is_active(), "ramp6 active");
    check(eng.num_leaves() == 1, "ramp6 1 leaf");
    check(eng.num_multivar_leaves() == 1, "ramp6 merged {agent, carry} leaf");
    check(eng.is_symmetric_mobility(), "ramp6 symmetric mobility");
    check(eng.has_reversible_pres_goals(), "ramp6 detected reversible preservation goals");

    SearchResult res;
    DecoupledOptions opts;
    opts.use_v29_dec = true;
    opts.deadline_sec = 5.0;
    const bool ok = eng.run(task.initial_state, opts, res);
    check(ok && res.status == SearchStatus::Solved, "ramp6 solved via 2-stage");
    check(v29_dec_detail::last_used_two_stage(eng), "ramp6 used two-stage path");
    check(verify_plan(task, res.plan), "ramp6 plan concretely verified");

    // Verify gating off disables detection.
    DecoupledEngine eng_off(task, fdr, lm, guard, true, nullptr, nullptr,
                            true, true, true, true, 0.0, true, true, true, false);
    check(!eng_off.has_reversible_pres_goals(), "ramp6 detection gated off when v29=false");
    std::cout << "[PASS] test_two_stage_rev_pres_ramp len=" << res.plan.size()
              << " exp=" << res.expanded << "\n";
}

// 4. Negative & soundness checks:
//    (a) Irreversible G_init_c variable must NOT trigger has_reversible_pres_goals().
//    (b) Truly unsolvable reversible-pres-goal task must still prove Unsolvable cleanly.
//    (c) Solvable task where a naive Stage-1 mid-state is a dead end must NOT return false
//        Unsolvable and must still solve via fallback!
void test_irreversible_and_soundness() {
    // 4a: Irreversible switch (can flip 0->1, cannot flip 1->0)
    const std::string dom_irrev = R"(
(define (domain irrev-pres)
  (:requirements :strips :typing)
  (:types pos)
  (:predicates (at ?p - pos) (adj ?a ?b - pos) (clean ?p - pos) (dirty ?p - pos) (done))
  (:action move
    :parameters (?a ?b - pos)
    :precondition (and (at ?a) (adj ?a ?b))
    :effect (and (not (at ?a)) (at ?b)))
  (:action soil
    :parameters (?p - pos)
    :precondition (and (at ?p) (clean ?p))
    :effect (and (not (clean ?p)) (dirty ?p)))
  (:action finish
    :parameters (?p - pos)
    :precondition (and (at ?p) (dirty ?p))
    :effect (and (done))))
)";
    const std::string prob_irrev = R"(
(define (problem p-irrev)
  (:domain irrev-pres)
  (:objects p0 p1 p2 p3 p4 - pos)
  (:init
    (at p0)
    (adj p0 p1) (adj p1 p0) (adj p1 p2) (adj p2 p1)
    (adj p2 p3) (adj p3 p2) (adj p3 p4) (adj p4 p3)
    (clean p0) (clean p1) (clean p2) (clean p3) (clean p4))
  (:goal (and (clean p0) (clean p1) (clean p2) (clean p3) (done))))
)";
    {
        ResourceGuard guard(10.0);
        auto d = parse_domain_str(dom_irrev);
        auto p = parse_problem_str(prob_irrev);
        Task task = ground_task(d, p, guard);
        H2Result h2 = run_h2_pruning(task, guard);
        FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
        LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);
        DecoupledEngine eng(task, fdr, lm, guard, true, nullptr, nullptr,
                            true, true, true, true, 0.0, true, true, true, true);
        check(eng.is_active(), "irrev active");
        check(!eng.has_reversible_pres_goals(),
              "irreversible G_init_c MUST NOT trigger has_reversible_pres_goals");
        SearchResult res;
        DecoupledOptions opts;
        opts.deadline_sec = 5.0;
        check(eng.run(task.initial_state, opts, res) && res.status == SearchStatus::Solved,
              "irrev still solved cleanly");
        check(verify_plan(task, res.plan), "irrev plan valid");
    }

    // 4b & 4c: Reversible G_init_c switches + trap action (Stage-1 can hit a dead-end mid-state
    // if it fires trap-goal instead of safe-goal -> must NEVER return false Unsolvable!).
    const std::string dom_trap = R"(
(define (domain rev-trap)
  (:requirements :strips :typing)
  (:types pos)
  (:predicates
    (at ?p - pos) (adj ?a ?b - pos)
    (sw-off ?p - pos) (sw-on ?p - pos)
    (alive) (goal-reached) (safe-key))
  (:action move
    :parameters (?a ?b - pos)
    :precondition (and (at ?a) (adj ?a ?b))
    :effect (and (not (at ?a)) (at ?b)))
  (:action flip-on
    :parameters (?p - pos)
    :precondition (and (at ?p) (sw-off ?p) (alive))
    :effect (and (not (sw-off ?p)) (sw-on ?p)))
  (:action flip-off
    :parameters (?p - pos)
    :precondition (and (at ?p) (sw-on ?p) (alive))
    :effect (and (not (sw-on ?p)) (sw-off ?p)))
  (:action trap-achieve
    :parameters (?p - pos)
    :precondition (and (at ?p) (sw-on ?p) (alive))
    :effect (and (goal-reached) (not (alive))))
  (:action get-safe-key
    :parameters (?p - pos)
    :precondition (and (at ?p) (sw-on ?p) (alive))
    :effect (and (safe-key)))
  (:action safe-achieve
    :parameters (?p - pos)
    :precondition (and (at ?p) (safe-key) (alive))
    :effect (and (goal-reached))))
)";
    const std::string prob_trap = R"(
(define (problem p-trap)
  (:domain rev-trap)
  (:objects p0 p1 p2 p3 p4 p5 - pos)
  (:init
    (at p0) (alive)
    (adj p0 p1) (adj p1 p0) (adj p0 p2) (adj p2 p0) (adj p0 p3) (adj p3 p0) (adj p0 p4) (adj p4 p0) (adj p0 p5) (adj p5 p0)
    (adj p1 p2) (adj p2 p1) (adj p1 p3) (adj p3 p1) (adj p1 p4) (adj p4 p1) (adj p1 p5) (adj p5 p1)
    (adj p2 p3) (adj p3 p2) (adj p2 p4) (adj p4 p2) (adj p2 p5) (adj p5 p2)
    (adj p3 p4) (adj p4 p3) (adj p3 p5) (adj p5 p3)
    (adj p4 p5) (adj p5 p4)
    (sw-off p0) (sw-off p1) (sw-off p2) (sw-off p3) (sw-off p4))
  (:goal (and (sw-off p0) (sw-off p1) (sw-off p2) (sw-off p3) (sw-off p4) (goal-reached))))
)";
    {
        ResourceGuard guard(10.0);
        auto d = parse_domain_str(dom_trap);
        auto p = parse_problem_str(prob_trap);
        Task task = ground_task(d, p, guard);
        H2Result h2 = run_h2_pruning(task, guard);
        FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
        LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);
        DecoupledEngine eng(task, fdr, lm, guard, true, nullptr, nullptr,
                            true, true, true, true, 0.0, true, true, true, true);
        check(eng.is_active(), "trap task active");
        check(eng.has_reversible_pres_goals(), "trap task detects rev pres goals");
        SearchResult res;
        DecoupledOptions opts;
        opts.deadline_sec = 5.0;
        const bool ok = eng.run(task.initial_state, opts, res);
        check(ok && res.status == SearchStatus::Solved,
              "trap task MUST solve (never false Unsolvable from Stage-1 dead-end mid-state)");
        check(verify_plan(task, res.plan), "trap task plan concretely verified");
    }

    // 4c: Truly unsolvable reversible-pres-goal task (trap-achieve is the ONLY way to reach goal,
    // which kills alive so sw-on can never be restored to sw-off!).
    const std::string dom_unsolv = R"(
(define (domain rev-unsolv)
  (:requirements :strips :typing)
  (:types pos)
  (:predicates
    (at ?p - pos) (adj ?a ?b - pos)
    (sw-off ?p - pos) (sw-on ?p - pos)
    (alive) (goal-reached))
  (:action move
    :parameters (?a ?b - pos)
    :precondition (and (at ?a) (adj ?a ?b))
    :effect (and (not (at ?a)) (at ?b)))
  (:action flip-on
    :parameters (?p - pos)
    :precondition (and (at ?p) (sw-off ?p) (alive))
    :effect (and (not (sw-off ?p)) (sw-on ?p)))
  (:action flip-off
    :parameters (?p - pos)
    :precondition (and (at ?p) (sw-on ?p) (alive))
    :effect (and (not (sw-on ?p)) (sw-off ?p)))
  (:action trap-achieve
    :parameters (?p - pos)
    :precondition (and (at ?p) (sw-on ?p) (alive))
    :effect (and (goal-reached) (not (alive)))))
)";
    const std::string prob_unsolv = R"(
(define (problem p-unsolv)
  (:domain rev-unsolv)
  (:objects p0 p1 p2 p3 p4 p5 - pos)
  (:init
    (at p0) (alive)
    (adj p0 p1) (adj p1 p0) (adj p0 p2) (adj p2 p0) (adj p0 p3) (adj p3 p0) (adj p0 p4) (adj p4 p0) (adj p0 p5) (adj p5 p0)
    (adj p1 p2) (adj p2 p1) (adj p1 p3) (adj p3 p1) (adj p1 p4) (adj p4 p1) (adj p1 p5) (adj p5 p1)
    (adj p2 p3) (adj p3 p2) (adj p2 p4) (adj p4 p2) (adj p2 p5) (adj p5 p2)
    (adj p3 p4) (adj p4 p3) (adj p3 p5) (adj p5 p3)
    (adj p4 p5) (adj p5 p4)
    (sw-off p0) (sw-off p1) (sw-off p2) (sw-off p3) (sw-off p4))
  (:goal (and (sw-off p0) (sw-off p1) (sw-off p2) (sw-off p3) (sw-off p4) (goal-reached))))
)";
    {
        ResourceGuard guard(10.0);
        auto d = parse_domain_str(dom_unsolv);
        auto p = parse_problem_str(prob_unsolv);
        Task task = ground_task(d, p, guard);
        H2Result h2 = run_h2_pruning(task, guard);
        FDREncoder fdr(task, guard, h2.computed ? &h2 : nullptr);
        LandmarkGraph lm(task, guard, &fdr, h2.computed ? &h2 : nullptr);
        DecoupledEngine eng(task, fdr, lm, guard, true, nullptr, nullptr,
                            true, true, true, true, 0.0, true, true, true, true);
        check(eng.is_active(), "rev-unsolv active");
        check(eng.has_reversible_pres_goals(), "rev-unsolv detects rev pres goals");
        SearchResult res;
        DecoupledOptions opts;
        opts.deadline_sec = 5.0;
        const bool ok = eng.run(task.initial_state, opts, res);
        check(ok && res.status == SearchStatus::Unsolvable,
              "rev-unsolv proved Unsolvable via full-G fallback");
    }
    std::cout << "[PASS] test_irreversible_and_soundness\n";
}

} // namespace

int main() {
    test_symmetric_mobility_no_dom();
    test_prevail_coupled_leaf_buffer();
    test_two_stage_rev_pres_ramp();
    test_irreversible_and_soundness();
    std::cout << "ALL test_v29_decoupled PASSED!\n";
    return 0;
}
