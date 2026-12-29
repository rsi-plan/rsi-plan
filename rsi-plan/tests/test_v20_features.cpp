#include "bfws.hpp"
#include "continuation.hpp"
#include "fast_axioms.hpp"
#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "heuristic.hpp"
#include "landmarks.hpp"
#include "parser.hpp"
#include "potential_deadends.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "successor_generator.hpp"
#include "task.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <random>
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

int find_op_by_prefix(const Task& task, const std::string& prefix) {
    for (int i = 0; i < static_cast<int>(task.operators.size()); ++i) {
        if (task.op_name(i).rfind(prefix, 0) == 0) return i;
    }
    return -1;
}

// 1. Exact conditional-effect preferred operators in both Heuristic (h_FF) and LandmarkGraph (h_LM).
void test_exact_ce_preferred_ops() {
    const std::string dom = R"(
        (define (domain ce-pref-test)
          (:requirements :strips :conditional-effects)
          (:predicates (ready) (prep-done) (a) (b) (goal-f))
          (:action op-prep :parameters ()
            :precondition (ready)
            :effect (prep-done))
          (:action op-wrong :parameters ()
            :precondition (ready)
            :effect (and (a)
                         (when (prep-done) (goal-f))))
          (:action op-multi :parameters ()
            :precondition (ready)
            :effect (and (when (prep-done) (goal-f))
                         (when (ready) (b)))))
    )";
    const std::string prob = R"(
        (define (problem ce-pref-p1) (:domain ce-pref-test)
          (:init (ready))
          (:goal (and (b) (goal-f))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);

    const int op_prep = find_op_by_prefix(task, "op-prep");
    const int op_wrong = find_op_by_prefix(task, "op-wrong");
    const int op_multi = find_op_by_prefix(task, "op-multi");
    REQ(op_prep >= 0 && op_wrong >= 0 && op_multi >= 0, "all ops must exist");

    // In s0: (ready) holds, (prep-done) is FALSE.
    // op-wrong is applicable, its CE (when (prep-done) (goal-f)) is used in the relaxed plan,
    // but its CE condition does NOT hold in s0 -> must NOT be preferred under exact_ce_pref=true!
    // op-multi has a non-firing CE (goal-f) AND a firing CE (when (ready) (b)) -> MUST be preferred!
    Heuristic h_exact(task, false, true, true, true);
    std::vector<int> pref_exact;
    const double v_exact = h_exact.evaluate(task.initial_state, guard, pref_exact);
    REQ(v_exact < Heuristic::DEAD_END, "s0 must have finite h_FF");
    auto has_op = [](const std::vector<int>& v, int id) {
        return std::find(v.begin(), v.end(), id) != v.end();
    };
    REQ(has_op(pref_exact, op_prep), "op-prep must be FF-preferred");
    REQ(has_op(pref_exact, op_multi), "op-multi must be FF-preferred via firing CE (ready)->(b)");
    REQ(!has_op(pref_exact, op_wrong), "op-wrong must NOT be FF-preferred when its CE cond is false");

    // LandmarkGraph preferred ops (both CSR path and applicable_ops scan path).
    FDREncoder fdr(task, guard);
    LandmarkGraph lm_exact(task, guard, &fdr, nullptr, true, true);
    REQ(lm_exact.is_active(), "landmarks must be active");
    std::vector<std::uint64_t> reached(lm_exact.num_words(), 0ULL);
    std::vector<int> lm_pref_csr;
    (void)lm_exact.evaluate_root(task.initial_state, reached.data(), lm_pref_csr);
    REQ(!has_op(lm_pref_csr, op_wrong), "op-wrong must NOT be LM-preferred (CSR path)");
    REQ(has_op(lm_pref_csr, op_prep), "op-prep must be LM-preferred (CSR path)");
    REQ(has_op(lm_pref_csr, op_multi), "op-multi must be LM-preferred (CSR path)");

    std::vector<int> app_ops = {op_prep, op_wrong, op_multi};
    std::vector<int> lm_pref_app;
    (void)lm_exact.evaluate_root_h(task.initial_state, reached.data());
    lm_exact.collect_preferred_ops(task.initial_state, &app_ops, lm_pref_app);
    REQ(!has_op(lm_pref_app, op_wrong), "op-wrong must NOT be LM-preferred (applicable_ops path)");
    REQ(has_op(lm_pref_app, op_prep), "op-prep must be LM-preferred (applicable_ops path)");
    REQ(has_op(lm_pref_app, op_multi), "op-multi must be LM-preferred (applicable_ops path)");

    SearchResult res = run_gbfs(task, guard);
    REQ(res.status == SearchStatus::Solved, "ce-pref task must be solved");
    REQ(verify_grounded_plan(task, res), "ce-pref plan must verify");
}

// 2. Scaled dirty-reset h_add: verify exact equivalence across repeated evaluations on >20k facts.
void test_scaled_hadd_dirty_reset() {
    Task task;
    task.num_base_facts = 21000;
    task.num_facts = 21000;
    task.fact_names.resize(21000);
    for (int i = 0; i < 21000; ++i) {
        std::string fn = "f";
        fn += std::to_string(i);
        task.fact_names[static_cast<std::size_t>(i)] = std::move(fn);
    }
    task.initial_state = WorkingState(21000);
    task.initial_state.set(0);
    task.goal_pos = {6};

    // Build a small reachable chain 0 -> 1 -> ... -> 6 plus 5000 inactive ops to exercise dirty reset
    auto add_op = [&](const std::string& name, int pre, int add) {
        GroundOperator op;
        op.name_offset = static_cast<std::uint32_t>(task.op_name_pool.size());
        task.op_name_pool.insert(task.op_name_pool.end(), name.begin(), name.end());
        op.name_len = static_cast<std::uint32_t>(name.size());
        op.cost = 1.0;
        op.pos_pre = {pre};
        op.add_effects = {add};
        task.operators.push_back(std::move(op));
    };
    for (int i = 0; i < 6; ++i) add_op("step-" + std::to_string(i), i, i + 1);
    // Shortcut 0 -> 4 -> 6 (cost 2) vs 0..6 (cost 6)
    add_op("jump-a", 0, 4);
    add_op("jump-b", 4, 6);
    for (int i = 100; i < 6000; ++i) add_op("idle-" + std::to_string(i), i, i + 1);

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Heuristic h_dirty(task, false, true, true, true);
    Heuristic h_layers(task, true, true, true, true);
    REQ(h_dirty.uses_h_add(), "21k facts task must use h_add with dirty reset");
    REQ(!h_layers.uses_h_add(), "force_layers must disable h_add");

    WorkingState ws = task.initial_state;
    std::vector<int> p1, p2;
    const double d0 = h_dirty.evaluate(ws, guard, p1);
    REQ(d0 == 2.0, "h_FF on s0 must find 2-step shortcut");
    ws.set(4);
    const double d1 = h_dirty.evaluate(ws, guard, p1);
    REQ(d1 == 1.0, "h_FF after setting f4 must be 1");
    // Dead-end state: clear f0 and f4
    ws.clear(0);
    ws.clear(4);
    const double d_dead = h_dirty.evaluate(ws, guard, p1);
    REQ(d_dead == Heuristic::DEAD_END, "unreachable state must return DEAD_END");
    // Re-evaluate s0 after dead-end to verify dirty reset left zero stale entries!
    const double d0_again = h_dirty.evaluate(task.initial_state, guard, p2);
    REQ(d0_again == 2.0, "re-evaluating s0 after dead-end must still give exact h=2");
}

// 3. Bit-exact DRed incremental axiom evaluation vs Task::evaluate_axioms on multi-stratum
//    recursive + cyclic + negated-stratum axioms over 200 randomized transitions.
void test_dred_incremental_axioms_bit_exact() {
    const std::string dom = R"(
        (define (domain dred-graph)
          (:requirements :strips :derived-predicates :negative-preconditions)
          (:predicates
            (edge ?x ?y)
            (source ?x)
            (reach ?x)
            (blocked ?x)
            (safe ?x)
            (safe-reach ?x))
          ;; Stratum 0 (recursive): reach(x) from source(x) along edge(u, v)
          (:derived (reach ?x) (source ?x))
          (:derived (reach ?x) (exists (?y) (and (reach ?y) (edge ?y ?x))))
          ;; Stratum 1 (non-recursive with negation on stratum 0): safe(x) iff not reach(x) and not blocked(x)
          (:derived (safe ?x) (and (not (reach ?x)) (not (blocked ?x))))
          ;; Stratum 2 (recursive depending on stratum 1 and base edges): safe-reach(x)
          (:derived (safe-reach ?x) (safe ?x))
          (:derived (safe-reach ?x) (exists (?y) (and (safe-reach ?y) (edge ?y ?x) (not (blocked ?x)))))
          (:action add-edge :parameters (?x ?y)
            :precondition (not (edge ?x ?y))
            :effect (edge ?x ?y))
          (:action del-edge :parameters (?x ?y)
            :precondition (edge ?x ?y)
            :effect (not (edge ?x ?y)))
          (:action toggle-block-on :parameters (?x)
            :precondition (not (blocked ?x))
            :effect (blocked ?x))
          (:action toggle-block-off :parameters (?x)
            :precondition (blocked ?x)
            :effect (not (blocked ?x))))
    )";
    const std::string prob = R"(
        (define (problem dred-p1) (:domain dred-graph)
          (:objects n0 n1 n2 n3 n4 n5)
          (:init (source n0)
                 (edge n0 n1) (edge n1 n2) (edge n2 n1)
                 (edge n2 n3) (edge n3 n4) (edge n4 n3)
                 (edge n4 n5))
          (:goal (safe-reach n5)))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto d = parse_domain_str(dom);
    auto p = parse_problem_str(prob);
    validate_semantics(d, p);
    Task task = ground_task(d, p, guard);
    REQ(task.has_axioms(), "dred-graph must have axioms");

    FastAxiomEvaluator fast_ax(task, true);
    REQ(fast_ax.is_active(), "fast axioms must be active");
    REQ(fast_ax.is_incremental_enabled(), "DRed incremental mode must be enabled");

    WorkingState cur = task.initial_state;
    fast_ax.evaluate(cur);
    WorkingState ref = task.initial_state;
    task.evaluate_axioms(ref);
    REQ(cur.words == ref.words, "initial fast_ax.evaluate must match Task::evaluate_axioms");

    std::mt19937 rng(42);
    WorkingState child(task.num_facts);
    std::vector<int> fired;
    std::vector<int> changed;

    for (int step = 0; step < 200; ++step) {
        std::vector<int> app;
        for (int oi = 0; oi < static_cast<int>(task.operators.size()); ++oi) {
            if (task.is_applicable(task.operators[static_cast<std::size_t>(oi)], cur)) {
                app.push_back(oi);
            }
        }
        REQ(!app.empty(), "must have applicable ops");
        const int chosen = app[rng() % app.size()];
        const GroundOperator& op = task.operators[static_cast<std::size_t>(chosen)];

        // Copy parent (base + derived), update only base facts, collect changed base facts.
        child = cur;
        changed.clear();
        for (int f : op.del_effects) {
            if (child.test(f)) {
                child.clear(f);
                changed.push_back(f);
            }
        }
        for (int f : op.add_effects) {
            if (!child.test(f)) {
                child.set(f);
                changed.push_back(f);
            }
        }
        fast_ax.evaluate_incremental(cur, child, changed);

        // Compute exact reference from scratch with Task::evaluate_axioms.
        task.apply(op, cur, ref, fired);
        task.evaluate_axioms(ref);

        REQ(child.words == ref.words,
            "DRed evaluate_incremental must match Task::evaluate_axioms bit-for-bit on every step");
        cur.words.swap(child.words);
    }
}

// 4. Native positive-axiom RPG inside BfwsEngine + forced-root chain baseline reset.
void test_bfws_positive_axiom_rpg_and_forced_root() {
    // 4a. Positive-axiom task -> BfwsEngine must NOT fall back to Heuristic.
    const std::string dom_pos = R"(
        (define (domain pos-ax-chain)
          (:requirements :strips :derived-predicates)
          (:predicates (at ?x) (next ?x ?y) (can-step ?y) (done ?x))
          (:derived (can-step ?y) (exists (?x) (and (at ?x) (next ?x ?y))))
          (:action step :parameters (?x ?y)
            :precondition (and (at ?x) (next ?x ?y) (can-step ?y))
            :effect (and (not (at ?x)) (at ?y) (done ?y))))
    )";
    const std::string prob_pos = R"(
        (define (problem pos-ax-p1) (:domain pos-ax-chain)
          (:objects a b c d e)
          (:init (at a) (next a b) (next b c) (next c d) (next d e))
          (:goal (and (at e) (done c) (done d))))
    )";
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    {
        auto d = parse_domain_str(dom_pos);
        auto p = parse_problem_str(prob_pos);
        validate_semantics(d, p);
        Task task = ground_task(d, p, guard);
        WorkingState ws0 = task.initial_state;
        task.evaluate_axioms(ws0);

        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine bfws(task, fdr, sg, nullptr, lm, guard, nullptr, true, true, nullptr);
        REQ(!bfws.uses_fallback_heuristic(),
            "positive-axiom task must use native axiom RPG inside BfwsEngine");

        BfwsOptions opt;
        opt.max_width = 2;
        opt.prune_above_width = true;
        opt.use_landmarks = false;
        SearchResult res;
        REQ(bfws.run(ws0, opt, res), "2-bfws must solve positive-axiom task");
        REQ(res.status == SearchStatus::Solved, "status must be Solved");
        REQ(verify_grounded_plan(task, res), "plan must verify");
    }

    // 4b. Forced-root chain + InitialContinuation::reset_baseline unit check.
    {
        InitialContinuation cont(0.0, 5.0, 60.0, {1, 50, 1.0}, 0.5, 1);
        REQ(cont.best().goals == 1 && cont.best().ff == 1.0, "initial baseline set");
        cont.reset_baseline({20, 30, 18.0});
        REQ(cont.best().goals == 20 && cont.best().landmarks == 30 && cont.best().ff == 18.0,
            "reset_baseline must update best records cleanly");
        cont.observe({15, 25, 12.0});
        REQ(cont.best().goals == 15 && cont.best().landmarks == 25 && cont.best().ff == 12.0,
            "subsequent observations must improve against reset baseline");
    }
}

// 5. Sound PotentialDeadEndDetector tests across all 3 families:
//    (a) Weighted DAG + Per-Goal Deadlines (trucks/nomystery)
//    (b) Coupled Transfer Conservation + Transfer-Disabled Gate + LM-cut (mprime/mystery)
//    (c) Replenishment-Escape Local Potential (cavediving)
void test_potential_dead_ends_all_families() {
    ResourceGuard guard(10.0, fixture_memory_mb(512));
    ProbeOptions pot_opts;
    pot_opts.v20_potentials = true;

    // 5a. Family 1: DAG time/fuel + strict per-goal deadline.
    const std::string dom_dag = R"(
        (define (domain mini-deadline)
          (:requirements :strips)
          (:predicates (t ?x) (next ?x ?y) (at ?l) (p-at ?p ?l) (delivered ?p)
                       (le ?t1 ?t2) (deadline ?p ?td))
          (:action drive :parameters (?l1 ?l2 ?t1 ?t2)
            :precondition (and (at ?l1) (t ?t1) (next ?t1 ?t2))
            :effect (and (not (at ?l1)) (at ?l2) (not (t ?t1)) (t ?t2)))
          (:action deliver :parameters (?p ?l ?t1 ?t2 ?td)
            :precondition (and (at ?l) (p-at ?p ?l) (t ?t1) (next ?t1 ?t2) (deadline ?p ?td) (le ?t2 ?td))
            :effect (and (delivered ?p) (not (p-at ?p ?l)) (not (t ?t1)) (t ?t2))))
    )";
    const std::string prob_dag_ok = R"(
        (define (problem dag-ok) (:domain mini-deadline)
          (:objects t0 t1 t2 t3 l0 l1 p1)
          (:init (t t0) (at l0) (p-at p1 l1)
                 (next t0 t1) (next t1 t2) (next t2 t3)
                 (le t0 t2) (le t1 t2) (le t2 t2)
                 (deadline p1 t2))
          (:goal (delivered p1)))
    )";
    const std::string prob_dag_dead = R"(
        (define (problem dag-dead) (:domain mini-deadline)
          (:objects t0 t1 t2 t3 l0 l1 p1)
          (:init (t t1) (at l0) (p-at p1 l1)
                 (next t0 t1) (next t1 t2) (next t2 t3)
                 (le t0 t2) (le t1 t2) (le t2 t2)
                 (deadline p1 t2))
          (:goal (delivered p1)))
    )";
    {
        // Solvable: t0 -> drive(l0,l1,t0,t1) -> deliver(p1,l1,t1,t2,t2).
        auto d = parse_domain_str(dom_dag);
        auto p = parse_problem_str(prob_dag_ok);
        validate_semantics(d, p);
        Task task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        PotentialDeadEndDetector det(task, fdr, guard);
        REQ(det.is_active(), "DAG deadline potential must activate");
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det.is_dead_end(pk.data()), "solvable deadline boundary state must NOT be dead end");
        SearchResult res = run_gbfs(task, guard, true, true, pot_opts);
        REQ(res.status == SearchStatus::Solved, "dag-ok must be solved");
        REQ(verify_grounded_plan(task, res), "dag-ok plan must verify");
    }
    {
        // Unsolvable: starts at t1, needs 1 drive + 1 deliver = 2 ticks, so finishes at t3 > t2.
        auto d = parse_domain_str(dom_dag);
        auto p = parse_problem_str(prob_dag_dead);
        validate_semantics(d, p);
        Task task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        PotentialDeadEndDetector det(task, fdr, guard);
        REQ(det.is_active(), "DAG deadline potential must activate on dag-dead");
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(det.is_dead_end(pk.data()), "unsolvable deadline state MUST be detected as dead end");
        SearchResult res = run_gbfs(task, guard, true, true, pot_opts);
        REQ(res.status == SearchStatus::Unsolvable, "dag-dead must be proved Unsolvable");
    }

    // 5b. Family 2: Coupled Transfer Conservation + Transfer-Disabled Gate + LM-cut (mini mprime).
    const std::string dom_xfer = R"(
        (define (domain mini-mprime)
          (:requirements :strips :negative-preconditions :equality)
          (:predicates (fuel ?l ?n) (succ ?n1 ?n2) (conn ?a ?b) (at ?v ?l) (done ?v) (target ?v ?l))
          (:action move :parameters (?v ?l1 ?l2 ?n1 ?n2)
            :precondition (and (at ?v ?l1) (conn ?l1 ?l2) (fuel ?l1 ?n2) (succ ?n1 ?n2))
            :effect (and (not (at ?v ?l1)) (at ?v ?l2)
                         (not (fuel ?l1 ?n2)) (fuel ?l1 ?n1)))
          (:action donate :parameters (?la ?lb ?na2 ?na1 ?na0 ?nb0 ?nb1)
            :precondition (and (not (= ?la ?lb))
                               (fuel ?la ?na2) (succ ?na1 ?na2) (succ ?na0 ?na1)
                               (fuel ?lb ?nb0) (succ ?nb0 ?nb1))
            :effect (and (not (fuel ?la ?na2)) (fuel ?la ?na1)
                         (not (fuel ?lb ?nb0)) (fuel ?lb ?nb1)))
          (:action finish :parameters (?v ?l)
            :precondition (and (at ?v ?l) (target ?v ?l))
            :effect (done ?v)))
    )";
    // Transfer-disabled test: v1 at l0 needs to go l0->l1->l2 (2 moves, 2 fuel).
    // Initial state has fuel=(2,0,1): solvable via donate(l0->l1) then move l0->l1->l2!
    // After wasting fuel at l0 so fuel=(1,0,1), total fuel=2 still, but max_h=1 < 2 -> transfer disabled,
    // so l1 can NEVER get fuel -> Transfer-Disabled Gate MUST catch fuel=(1,0,1) as dead end!
    const std::string prob_xfer_gate = R"(
        (define (problem xfer-gate-test) (:domain mini-mprime)
          (:objects l0 l1 l2 f0 f1 f2 f3 v1)
          (:init (succ f0 f1) (succ f1 f2) (succ f2 f3)
                 (conn l0 l1) (conn l1 l2) (conn l1 l0)
                 (fuel l0 f2) (fuel l1 f0) (fuel l2 f1)
                 (at v1 l0) (target v1 l2))
          (:goal (done v1)))
    )";
    // LM-cut test: v1 at l0 -> l1 (needs 1 fuel), v2 at l0 -> l2 (needs 1 fuel),
    // v3 at l0 -> l1 (needs 1 fuel) => total 3 fuel needed, only 2 fuel available at l0!
    // Each goal individually needs h^max = 1 <= 2, while h^LM-cut = 3 > 2!
    const std::string prob_xfer_lmcut = R"(
        (define (problem xfer-lmcut-dead) (:domain mini-mprime)
          (:objects l0 l1 l2 f0 f1 f2 f3 v1 v2 v3)
          (:init (succ f0 f1) (succ f1 f2) (succ f2 f3)
                 (conn l0 l1) (conn l0 l2)
                 (fuel l0 f2) (fuel l1 f0) (fuel l2 f0)
                 (at v1 l0) (at v2 l0) (at v3 l0)
                 (target v1 l1) (target v2 l2) (target v3 l1))
          (:goal (and (done v1) (done v2) (done v3))))
    )";
    const std::string prob_xfer_ok = R"(
        (define (problem xfer-ok) (:domain mini-mprime)
          (:objects l0 l1 l2 f0 f1 f2 f3 v1 v2)
          (:init (succ f0 f1) (succ f1 f2) (succ f2 f3)
                 (conn l0 l1) (conn l1 l2)
                 (fuel l0 f2) (fuel l1 f0) (fuel l2 f0)
                 (at v1 l0) (at v2 l1)
                 (target v1 l1) (target v2 l2))
          (:goal (and (done v1) (done v2))))
    )";
    {
        auto d = parse_domain_str(dom_xfer);
        auto p = parse_problem_str(prob_xfer_gate);
        validate_semantics(d, p);
        Task task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        PotentialDeadEndDetector det(task, fdr, guard);
        REQ(det.is_active(), "coupled transfer potential must activate");
        std::vector<std::uint64_t> pk0(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk0.data());
        REQ(!det.is_dead_end(pk0.data()), "solvable fuel=(2,0,1) state must NOT be flagged dead end");

        // Construct dead state fuel=(1,0,1) with v1 at l1 (after moving l0->l1 without donating first!):
        // now l0=1, l1=0, l2=1 -> max_h=1 < 2 -> transfer disabled -> l1 can never get fuel to move l1->l2!
        const int mv_op = find_op_by_prefix(task, "move v1 l0 l1");
        REQ(mv_op >= 0, "move v1 l0 l1 must exist");
        WorkingState ws_bad(task.num_facts);
        std::vector<int> fired;
        task.apply(task.operators[static_cast<std::size_t>(mv_op)], task.initial_state, ws_bad, fired);
        std::vector<std::uint64_t> pk_bad(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_bad, pk_bad.data());
        REQ(det.is_dead_end(pk_bad.data()),
            "transfer-disabled fuel=(1,0,1) state with v1 at l1 MUST be caught as dead end");

        SearchResult res = run_gbfs(task, guard, true, true, pot_opts);
        REQ(res.status == SearchStatus::Solved, "xfer-gate-test must be solved");
        REQ(verify_grounded_plan(task, res), "xfer-gate-test plan must verify");
    }
    {
        auto d = parse_domain_str(dom_xfer);
        auto p = parse_problem_str(prob_xfer_lmcut);
        validate_semantics(d, p);
        Task task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        PotentialDeadEndDetector det(task, fdr, guard);
        REQ(det.is_active(), "coupled transfer potential must activate on lmcut test");
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(det.is_dead_end(pk.data()),
            "LM-cut over coupled fuel conservation MUST catch 3-move demand > 2 total fuel");
        SearchResult res = run_gbfs(task, guard, true, true, pot_opts);
        REQ(res.status == SearchStatus::Unsolvable, "xfer-lmcut-dead must be proved Unsolvable");
    }
    {
        // Solvable via donate(l0 -> l1) then move(v1, l0, l1) + move(v2, l1, l2)!
        auto d = parse_domain_str(dom_xfer);
        auto p = parse_problem_str(prob_xfer_ok);
        validate_semantics(d, p);
        Task task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        PotentialDeadEndDetector det(task, fdr, guard);
        REQ(det.is_active(), "coupled transfer potential must activate on xfer-ok");
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det.is_dead_end(pk.data()), "solvable donate+move state must NOT be flagged dead end");
        SearchResult res = run_gbfs(task, guard, true, true, pot_opts);
        REQ(res.status == SearchStatus::Solved, "xfer-ok must be solved");
        REQ(verify_grounded_plan(task, res), "xfer-ok plan must verify");
    }

    // 5c. Family 3: Replenishment-Escape Local Potential (mini cavediving).
    const std::string dom_dive = R"(
        (define (domain mini-dive)
          (:requirements :strips)
          (:predicates (at-surface) (in-water) (at ?l) (conn ?a ?b) (entrance ?l)
                       (in-storage ?t) (next-tank ?t1 ?t2) (full ?t) (photo ?l))
          (:action prepare-tank :parameters (?t1 ?t2)
            :precondition (and (at-surface) (in-storage ?t1) (next-tank ?t1 ?t2))
            :effect (and (not (in-storage ?t1)) (in-storage ?t2) (full ?t1)))
          (:action enter :parameters (?l)
            :precondition (and (at-surface) (entrance ?l))
            :effect (and (not (at-surface)) (in-water) (at ?l)))
          (:action decompress :parameters (?l)
            :precondition (and (in-water) (at ?l) (entrance ?l))
            :effect (and (not (in-water)) (not (at ?l)) (at-surface)))
          (:action swim :parameters (?a ?b ?t)
            :precondition (and (in-water) (at ?a) (conn ?a ?b) (full ?t))
            :effect (and (not (at ?a)) (at ?b) (not (full ?t))))
          (:action snap :parameters (?l ?t)
            :precondition (and (in-water) (at ?l) (full ?t))
            :effect (and (photo ?l) (not (full ?t)))))
    )";
    // Staged storage + active pool (cavediving):
    // Start at surface with 6 tanks in storage (t0..t5). Cave depth 2: l0 - l1 - l2.
    // Goal: photo l2 AND at-surface (needs 5 full tanks total: l0->l1->l2, snap, l2->l1->l0).
    // If diver prepares only 3 tanks (t0, t1, t2), enters l0, swims l0->l1 (uses t0) and l1->l2 (uses t1),
    // diver is at l2 with ONLY 1 full tank (t2) while 3 tanks remain in storage (t3..t5).
    // Delete-relaxation h_FF reuses t2 twice and misses this dead end!
    // Replenishment-Escape computes h^max(s -> at-surface | O \ {prepare-tank}) = 2 > 1 -> DEAD END!
    const std::string prob_dive = R"(
        (define (problem dive-escape) (:domain mini-dive)
          (:objects l0 l1 l2 t0 t1 t2 t3 t4 t5 tdummy)
          (:init (at-surface) (entrance l0)
                 (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1)
                 (in-storage t0)
                 (next-tank t0 t1) (next-tank t1 t2) (next-tank t2 t3)
                 (next-tank t3 t4) (next-tank t4 t5) (next-tank t5 tdummy))
          (:goal (and (photo l2) (at-surface))))
    )";
    {
        auto d = parse_domain_str(dom_dive);
        auto p = parse_problem_str(prob_dive);
        validate_semantics(d, p);
        Task task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        PotentialDeadEndDetector det(task, fdr, guard);
        REQ(det.is_active(), "cavediving local replenishment-escape potential must activate");
        REQ(det.num_potentials() == 2, "must discover both global storage+full and local full potentials");

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det.is_dead_end(pk.data()), "initial surface state must NOT be dead end");

        // Step: prepare t0, t1, t2 -> enter l0 -> swim l0->l1 (t0) -> swim l1->l2 (t1)
        WorkingState ws = task.initial_state;
        WorkingState nxt(task.num_facts);
        std::vector<int> fired;
        auto apply_by_prefix = [&](const std::string& pref) {
            const int oid = find_op_by_prefix(task, pref);
            REQ(oid >= 0, "expected operator must exist");
            REQ(task.is_applicable(task.operators[static_cast<std::size_t>(oid)], ws),
                "expected operator must be applicable");
            task.apply(task.operators[static_cast<std::size_t>(oid)], ws, nxt, fired);
            ws.words.swap(nxt.words);
        };
        apply_by_prefix("prepare-tank t0 t1");
        apply_by_prefix("prepare-tank t1 t2");
        apply_by_prefix("prepare-tank t2 t3");
        apply_by_prefix("enter l0");
        apply_by_prefix("swim l0 l1 t0");
        // At l1 with 2 full tanks (t1, t2): CAN still escape l1->l0 (cost 1 <= 2)!
        fdr.pack(ws, pk.data());
        REQ(!det.is_dead_end(pk.data()), "l1 with 2 full tanks can escape -> NOT dead end");

        // Swim deeper l1->l2 using t1 -> now at l2 with ONLY 1 full tank (t2) -> trapped!
        apply_by_prefix("swim l1 l2 t1");
        fdr.pack(ws, pk.data());
        Heuristic h_ff(task);
        std::vector<int> tmp_pref;
        REQ(h_ff.evaluate(ws, guard, tmp_pref) < Heuristic::DEAD_END,
            "delete-relaxation h_FF misses this underwater dead end");
        REQ(det.is_dead_end(pk.data()),
            "Replenishment-Escape MUST catch underwater l2 state with 1 full tank as dead end");

        SearchResult res = run_gbfs(task, guard, true, true, pot_opts);
        REQ(res.status == SearchStatus::Solved, "dive-escape must be solved");
        REQ(verify_grounded_plan(task, res), "dive-escape plan must verify");
    }
}

} // namespace

int main() {
    test_exact_ce_preferred_ops();
    std::cout << "[PASS] test_exact_ce_preferred_ops\n";
    test_scaled_hadd_dirty_reset();
    std::cout << "[PASS] test_scaled_hadd_dirty_reset\n";
    test_dred_incremental_axioms_bit_exact();
    std::cout << "[PASS] test_dred_incremental_axioms_bit_exact\n";
    test_bfws_positive_axiom_rpg_and_forced_root();
    std::cout << "[PASS] test_bfws_positive_axiom_rpg_and_forced_root\n";
    test_potential_dead_ends_all_families();
    std::cout << "[PASS] test_potential_dead_ends_all_families\n";
    std::cout << "All v0.20 feature tests passed!\n";
    return 0;
}
