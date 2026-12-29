#include "fixture_memory.hpp"
#include "cea_heuristic.hpp"
#include "fdr.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "heuristic.hpp"
#include "invariants.hpp"
#include "landmarks.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "restart.hpp"
#include "state_arena.hpp"
#include "successor_generator.hpp"
#include "symmetry.hpp"
#include "task.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <set>
#include <string>
#include <vector>

#define REQUIRE(cond) \
    do { \
        if (!(cond)) { \
            std::cerr << "Test assertion failed at line " << __LINE__ << ": " #cond "\n"; \
            std::abort(); \
        } \
    } while (false)

using namespace autoplan;

namespace {

int find_fact(const Task& task, const std::string& name) {
    for (int i = 0; i < task.num_facts; ++i) {
        if (task.fact_names[static_cast<std::size_t>(i)] == name) return i;
    }
    return -1;
}

void test_parser_and_semantics() {
    const std::string dom_str = R"(
; Comment before define
(DEFINE (DOMAIN EdgeCases)
  (:REQUIREMENTS :strips :typing :negative-preconditions :disjunctive-preconditions
                 :equality :existential-preconditions :universal-preconditions
                 :quantified-preconditions :conditional-effects :action-costs :adl :derived-predicates)
  (:TYPES
    car truck - vehicle
    vehicle loc - object
    special
  )
  (:CONSTANTS
    depot1 depot2 - loc
    c_untyped
    depot1 - loc ; duplicate constant
  )
  (:PREDICATES
    (at ?v - (either car truck) ?l - loc)
    (road ?a ?b - loc)
    (open ?l - loc)
    (flag)
  )
  (:FUNCTIONS
    (total-cost)
    (dist ?a ?b - loc) - number
  )
  (:DERIVED (derived-p ?v - vehicle)
    (exists (?l - loc) (at ?v ?l))
  )
  (:ACTION noop
    :parameters ()
    :precondition ()
    :effect ()
  )
  (:ACTION drive
    :parameters (?v - vehicle ?from ?to - loc)
    :precondition (and (not (= ?from ?to))
                       (imply (road ?from ?to) (open ?to))
                       (forall (?l - loc) (or (open ?l) (not (road ?from ?l)))))
    :effect (and (when (at ?v ?from) (and (not (at ?v ?from)) (at ?v ?to)))
                 (forall (?l - loc) (when (road ?to ?l) (open ?l)))
                 (increase (total-cost) (dist ?from ?to)))
  )
)
)";

    const std::string prob_str = R"(
(define (problem edge-prob)
  (:domain edgecases)
  (:objects
    c1 - car
    t1 - truck
    u1 u2
    t1 - truck ; duplicate object
  )
  (:init
    (at c1 depot1)
    (not (flag))
    (= (total-cost) 0)
    (= (dist depot1 depot2) 3.5)
  )
  (:goal (and (derived-p c1) (at c1 depot2)))
  (:metric minimize (total-cost))
)
)";

    DomainAST dom = parse_domain_str(dom_str);
    ProblemAST prob = parse_problem_str(prob_str);
    validate_semantics(dom, prob);
    REQUIRE(dom.name == "edgecases");
    REQUIRE(dom.actions.size() == 2);
    REQUIRE(dom.functions.size() == 2);
    REQUIRE(dom.derived_predicates.size() == 1);

    // IPC zenotravel-style missing whitespace before variable: (aircraft?a)
    {
        auto d = parse_domain_str(R"(
(define (domain zeno-like)
  (:predicates (aircraft ?p))
  (:action refuel :parameters (?a) :precondition (aircraft?a) :effect ())
)
)");
        auto p = parse_problem_str("(define (problem zp) (:domain zeno-like) (:objects p1) (:init (aircraft p1)) (:goal (aircraft p1)))");
        validate_semantics(d, p);
    }

    // Semantic errors
    {
        auto d = parse_domain_str("(define (domain d1) (:predicates (p ?x)) (:action a :parameters (?x) :precondition (p ?x) :effect (not (p ?x))))");
        auto p = parse_problem_str("(define (problem p1) (:domain d2) (:init) (:goal (p a)))");
        bool caught = false;
        try {
            validate_semantics(d, p);
        } catch (const ParseError&) {
            caught = true;
        }
        REQUIRE(caught);
    }
    {
        auto d = parse_domain_str("(define (domain d1) (:predicates (p ?x)) (:action a :parameters (?x ?y) :precondition (p ?x ?y) :effect ()))");
        auto p = parse_problem_str("(define (problem p1) (:domain d1) (:objects o1) (:init) (:goal (p o1)))");
        bool caught = false;
        try {
            validate_semantics(d, p);
        } catch (const ParseError&) {
            caught = true;
        }
        REQUIRE(caught);
    }

    std::cout << "[PASS] test_parser_and_semantics\n";
}

void test_state_clear_range_and_evaluate_axioms() {
    // 1. State::clear_range across word boundaries and partial masks
    {
        State s(140); // 3 words (0..63, 64..127, 128..139)
        for (int i = 0; i < 140; ++i) s.set(i);
        s.clear_range(60, 132);
        for (int i = 0; i < 140; ++i) {
            if (i >= 60 && i < 132) {
                REQUIRE(!s.test(i));
            } else {
                REQUIRE(s.test(i));
            }
        }
        // Single-word sub-range
        State s2(128);
        for (int i = 0; i < 128; ++i) s2.set(i);
        s2.clear_range(10, 20);
        for (int i = 0; i < 128; ++i) {
            REQUIRE(s2.test(i) == (i < 10 || i >= 20));
        }
        // Exact 64-bit boundary
        State s3(128);
        for (int i = 0; i < 128; ++i) s3.set(i);
        s3.clear_range(64, 128);
        for (int i = 0; i < 128; ++i) {
            REQUIRE(s3.test(i) == (i < 64));
        }
    }

    // 2. Multi-stratum + recursive positive fixpoint in Task::evaluate_axioms
    // Base facts: 0 (edge 0->1), 1 (edge 1->2), 2 (edge 2->3), 3 (blocked 2)
    // Stratum 0 (recursive): reach(x): 4=r0, 5=r1, 6=r2, 7=r3 (r0 always if edge01; r(k+1) if r(k) & edge(k,k+1))
    // Stratum 1 (non-recursive, negative over stratum 0 or base): safe_goal = 8 if r3 && !blocked2 (Wait: let's test negation over stratum 0!)
    // Actually: stratum 0: r0 (from base 0), r1 (from r0 & base 1), r2 (from r1 & base 2)
    // Stratum 1: unreachable_r2 = 7 if not r2; target = 8 if r2 && !base3
    {
        Task t;
        t.num_base_facts = 4;
        t.num_facts = 9;
        t.fact_names = {"e01", "e12", "e23", "blk", "r0", "r1", "r2", "unreach_r2", "ok"};
        t.initial_state = State(t.num_facts);

        t.stratum_is_recursive = {true, false};
        t.strata_axioms.resize(2);
        // Stratum 0: recursive chain (ordered backwards to force multiple passes!)
        t.strata_axioms[0].push_back(Axiom{6, {5, 2}, {}, -1}); // r2 <- r1 & e23
        t.strata_axioms[0].push_back(Axiom{5, {4, 1}, {}, -1}); // r1 <- r0 & e12
        t.strata_axioms[0].push_back(Axiom{4, {0}, {}, -1});    // r0 <- e01
        // Stratum 1: negation over stratum 0
        t.strata_axioms[1].push_back(Axiom{7, {}, {6}, -1});    // unreach_r2 <- !r2
        t.strata_axioms[1].push_back(Axiom{8, {6}, {3}, -1});   // ok <- r2 & !blk

        WorkingState ws(t.num_facts);
        ws.set(0); // e01
        ws.set(1); // e12
        // Pre-dirty derived bits to ensure clear_range resets them
        ws.set(6);
        ws.set(8);
        t.evaluate_axioms(ws);
        REQUIRE(ws.test(4));
        REQUIRE(ws.test(5));
        REQUIRE(!ws.test(6));
        REQUIRE(ws.test(7));
        REQUIRE(!ws.test(8));

        // Now add e23 -> r2 becomes true, unreach_r2 becomes false, ok becomes true
        ws.set(2);
        t.evaluate_axioms(ws);
        REQUIRE(ws.test(4));
        REQUIRE(ws.test(5));
        REQUIRE(ws.test(6));
        REQUIRE(!ws.test(7));
        REQUIRE(ws.test(8));
    }

    std::cout << "[PASS] test_state_clear_range_and_evaluate_axioms\n";
}

void test_grounder_nnf_and_derived_validation() {
    // 1. NNF push-inward: (not (exists (?p - part) (not (installed ?p))))
    //    AND :derived head omitted from (:predicates ...)
    //    AND :init derived atoms ignored
    {
        const std::string dom = R"(
(define (domain nnf-dom)
  (:requirements :strips :typing :negative-preconditions :existential-preconditions :derived-predicates)
  (:types part)
  (:predicates (installed ?p - part) (done))
  (:derived (all-installed)
    (not (exists (?p - part) (not (installed ?p)))))
  (:action install
    :parameters (?p - part)
    :precondition (not (installed ?p))
    :effect (installed ?p))
  (:action finish
    :parameters ()
    :precondition (and (not (exists (?p - part) (not (installed ?p)))) (all-installed))
    :effect (done))
)
)";
        const std::string prob = R"(
(define (problem nnf-prob)
  (:domain nnf-dom)
  (:objects p1 p2 - part)
  (:init (all-installed)) ; derived atom in :init must be ignored!
  (:goal (done))
)
)";
        auto d = parse_domain_str(dom);
        auto p = parse_problem_str(prob);
        validate_semantics(d, p);
        ResourceGuard guard;
        Task t = ground_task(d, p, guard);

        REQUIRE(t.has_axioms());
        REQUIRE(t.num_base_facts > 0);
        REQUIRE(t.num_facts > t.num_base_facts);

        // Derived fact must be >= num_base_facts and FALSE initially even though (:init (all-installed)) was specified
        int all_inst_id = find_fact(t, "(all-installed)");
        REQUIRE(all_inst_id >= t.num_base_facts);
        WorkingState ws = t.initial_state;
        REQUIRE(!ws.test(all_inst_id));
        t.evaluate_axioms(ws);
        REQUIRE(!ws.test(all_inst_id));

        // Check NNF push-inward: heuristic on initial state must find a finite plan (not treat negated exists as vacuously satisfied or broken)
        Heuristic h(t);
        std::vector<int> prefs;
        double val = h.evaluate(ws, guard, prefs);
        REQUIRE(std::isfinite(val));
        REQUIRE(val >= 3.0); // install p1, install p2, finish

        // Verify solve works end-to-end
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == 3);
    }

    // 2. Unstratifiable negative cycle (self-loop and 2-node negative cycle) -> UnsupportedFeatureException
    {
        const std::string dom_self = R"(
(define (domain neg-self)
  (:requirements :strips :negative-preconditions :derived-predicates)
  (:predicates (a ?x) (bad ?x))
  (:derived (bad ?x) (and (a ?x) (not (bad ?x))))
  (:action set-a :parameters (?x) :precondition () :effect (a ?x))
)
)";
        auto d = parse_domain_str(dom_self);
        auto p = parse_problem_str("(define (problem ps) (:domain neg-self) (:objects x1) (:init (a x1)) (:goal (bad x1)))");
        validate_semantics(d, p);
        ResourceGuard guard;
        bool caught = false;
        try {
            (void)ground_task(d, p, guard);
        } catch (const UnsupportedFeatureException&) {
            caught = true;
        }
        REQUIRE(caught);
    }
    {
        const std::string dom_2cycle = R"(
(define (domain neg-2cycle)
  (:requirements :strips :negative-preconditions :derived-predicates)
  (:predicates (a ?x))
  (:derived (d1 ?x) (and (a ?x) (not (d2 ?x))))
  (:derived (d2 ?x) (d1 ?x))
  (:action set-a :parameters (?x) :precondition () :effect (a ?x))
)
)";
        auto d = parse_domain_str(dom_2cycle);
        auto p = parse_problem_str("(define (problem p2c) (:domain neg-2cycle) (:objects x1) (:init (a x1)) (:goal (d1 x1)))");
        validate_semantics(d, p);
        ResourceGuard guard;
        bool caught = false;
        try {
            (void)ground_task(d, p, guard);
        } catch (const UnsupportedFeatureException&) {
            caught = true;
        }
        REQUIRE(caught);
    }

    // 3. Action-modified derived predicate -> UnsupportedFeatureException
    {
        const std::string dom_mod = R"(
(define (domain act-mod-derived)
  (:requirements :strips :derived-predicates)
  (:predicates (a ?x) (d ?x))
  (:derived (d ?x) (a ?x))
  (:action modify-d :parameters (?x) :precondition () :effect (d ?x))
)
)";
        auto d = parse_domain_str(dom_mod);
        auto p = parse_problem_str("(define (problem pm) (:domain act-mod-derived) (:objects x1) (:init) (:goal (d x1)))");
        validate_semantics(d, p);
        ResourceGuard guard;
        bool caught = false;
        try {
            (void)ground_task(d, p, guard);
        } catch (const UnsupportedFeatureException&) {
            caught = true;
        }
        REQUIRE(caught);
    }

    std::cout << "[PASS] test_grounder_nnf_and_derived_validation\n";
}

void test_fdr_encoder_and_state_arena() {
    // 1. Closed vs open mutex groups, conditional effect rejection, simultaneous add-after-delete,
    //    is_goal_packed, count_unsatisfied_goals_packed
    const std::string dom_str = R"(
(define (domain fdr-test)
  (:requirements :strips :typing :negative-preconditions :conditional-effects)
  (:types loc pkg)
  (:predicates
    (at ?l - loc)          ; closed mutex: exactly one location true
    (open-pos ?l - loc)    ; open mutex: initially none, move sets one at a time, clear removes it
    (cond-p ?l - loc)      ; conditional effect adds -> MUST NOT form mutex group
    (flag ?k - pkg)
    (trig)
  )
  (:action move-at
    :parameters (?a ?b - loc)
    :precondition (at ?a)
    :effect (and (not (at ?a)) (at ?b))
  )
  (:action set-open
    :parameters (?a ?b - loc)
    :precondition (open-pos ?a)
    :effect (and (not (open-pos ?a)) (open-pos ?b))
  )
  (:action init-open
    :parameters (?a - loc)
    :precondition (not (open-pos ?a))
    :effect (open-pos ?a)
  )
  (:action clear-open
    :parameters (?a - loc)
    :precondition (open-pos ?a)
    :effect (not (open-pos ?a))
  )
  (:action cond-add
    :parameters (?a ?b - loc)
    :precondition (at ?a)
    :effect (when (trig) (cond-p ?b))
  )
  (:action sim-add-after-del
    :parameters (?p - pkg)
    :precondition (flag ?p)
    :effect (and (not (flag ?p)) (when (flag ?p) (flag ?p)) (trig))
  )
)
)";
    const std::string prob_str = R"(
(define (problem fdr-p)
  (:domain fdr-test)
  (:objects l1 l2 l3 - loc k1 - pkg)
  (:init (at l1) (flag k1))
  (:goal (and (at l3) (open-pos l2) (trig) (not (cond-p l1))))
)
)";
    auto d = parse_domain_str(dom_str);
    auto p = parse_problem_str(prob_str);
    validate_semantics(d, p);
    ResourceGuard guard;
    Task task = ground_task(d, p, guard);
    FDREncoder fdr(task, guard);

    // Check closed mutex for (at l1), (at l2), (at l3)
    int at1 = find_fact(task, "(at l1)");
    int at2 = find_fact(task, "(at l2)");
    int at3 = find_fact(task, "(at l3)");
    REQUIRE(at1 >= 0 && at2 >= 0 && at3 >= 0);
    int v_at = fdr.fact_to_var(at1);
    REQUIRE(fdr.fact_to_var(at2) == v_at);
    REQUIRE(fdr.fact_to_var(at3) == v_at);
    REQUIRE(fdr.var_none_val(v_at) == -1); // closed mutex!

    // Check open mutex for open-pos (initially none -> cannot be closed)
    int op1 = find_fact(task, "(open-pos l1)");
    int op2 = find_fact(task, "(open-pos l2)");
    int op3 = find_fact(task, "(open-pos l3)");
    if (op1 >= 0 && op2 >= 0 && op3 >= 0) {
        int v_op = fdr.fact_to_var(op1);
        if (fdr.fact_to_var(op2) == v_op && fdr.fact_to_var(op3) == v_op) {
            REQUIRE(fdr.var_none_val(v_op) >= 0); // open mutex!
        }
    }

    // Check cond-p is NOT grouped into a single multi-valued mutex because cond-add has conditional adds
    int cp1 = find_fact(task, "(cond-p l1)");
    int cp2 = find_fact(task, "(cond-p l2)");
    if (cp1 >= 0 && cp2 >= 0) {
        REQUIRE(fdr.fact_to_var(cp1) != fdr.fact_to_var(cp2));
    }

    // Verify pack -> unpack roundtrip == initial_state[0..num_base_facts)
    std::vector<std::uint64_t> cur_packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    std::vector<std::uint64_t> next_packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(task.initial_state, cur_packed.data());
    WorkingState unpacked(task.num_facts);
    fdr.unpack(cur_packed.data(), unpacked);
    for (int f = 0; f < task.num_base_facts; ++f) {
        REQUIRE(unpacked.test(f) == task.initial_state.test(f));
    }

    // Verify initial goal packed counts
    REQUIRE(!fdr.is_goal_packed(cur_packed.data()));
    // 4 goal atoms: (at l3) false, (open-pos l2) false, (trig) false, (not (cond-p l1)) true -> 3 unsatisfied
    REQUIRE(fdr.count_unsatisfied_goals_packed(cur_packed.data()) == 3);

    // Exhaustively check unpack(apply_to_packed) == Task::apply across all applicable ops from initial state
    // and one step further (including simultaneous add-after-delete and conditional effects!)
    std::vector<int> scratch_fired;
    WorkingState task_next(task.num_facts);
    WorkingState fdr_next(task.num_facts);

    auto verify_all_ops = [&](const WorkingState& ws, const std::vector<std::uint64_t>& ws_packed) {
        for (const auto& op : task.operators) {
            if (!task.is_applicable(op, ws)) continue;
            task.apply(op, ws, task_next, scratch_fired);
            fdr.apply_to_packed(op, ws, ws_packed.data(), next_packed.data(), scratch_fired);
            fdr.unpack(next_packed.data(), fdr_next);
            for (int f = 0; f < task.num_base_facts; ++f) {
                REQUIRE(fdr_next.test(f) == task_next.test(f));
            }
            REQUIRE(fdr.is_goal_packed(next_packed.data()) == task.is_goal(task_next));
        }
    };

    verify_all_ops(task.initial_state, cur_packed);

    // Specifically apply sim-add-after-del and verify (flag k1) remains TRUE and (trig) becomes TRUE
    int flag_k1 = find_fact(task, "(flag k1)");
    int trig_f = find_fact(task, "(trig)");
    REQUIRE(flag_k1 >= 0 && trig_f >= 0);
    bool checked_sim = false;
    for (std::size_t i = 0; i < task.operators.size(); ++i) {
        if (task.op_name(static_cast<int>(i)).rfind("sim-add-after-del", 0) == 0) {
            const auto& op = task.operators[i];
            task.apply(op, task.initial_state, task_next, scratch_fired);
            fdr.apply_to_packed(op, task.initial_state, cur_packed.data(), next_packed.data(), scratch_fired);
            fdr.unpack(next_packed.data(), fdr_next);
            REQUIRE(task_next.test(flag_k1));
            REQUIRE(task_next.test(trig_f));
            REQUIRE(fdr_next.test(flag_k1));
            REQUIRE(fdr_next.test(trig_f));
            // Also check from the post-trig state (conditional add fires!)
            verify_all_ops(fdr_next, next_packed);
            checked_sim = true;
        }
    }
    REQUIRE(checked_sim);

    // 2. StateArena + FlatStateHashSet deduplication & rehashing
    {
        const int wps = 3;
        StateArena arena(wps);
        FlatStateHashSet set(wps, 32); // small initial capacity to force multiple rehashes
        std::vector<SearchNodeMeta> metas;

        const std::uint32_t N = 1500;
        for (std::uint32_t i = 0; i < N; ++i) {
            std::uint64_t words[3] = {i, i * 2654435761ULL, i ^ 0xdeadbeefULL};
            SearchNodeMeta m;
            m.parent_id = static_cast<std::int32_t>(i) - 1;
            auto [id, inserted] = set.insert_if_absent(words, arena, m, metas);
            REQUIRE(inserted);
            REQUIRE(id == i);
            // Re-insert duplicate -> must not insert
            auto [id2, inserted2] = set.insert_if_absent(words, arena, m, metas);
            REQUIRE(!inserted2);
            REQUIRE(id2 == i);
        }
        REQUIRE(set.size() == N);
        REQUIRE(arena.size() == N);
        REQUIRE(metas.size() == N);
        REQUIRE(set.capacity() > N);

        for (std::uint32_t i = 0; i < N; ++i) {
            std::uint64_t words[3] = {i, i * 2654435761ULL, i ^ 0xdeadbeefULL};
            REQUIRE(set.find(words, arena) == i);
        }
        std::uint64_t absent[3] = {999999ULL, 1ULL, 2ULL};
        REQUIRE(set.find(absent, arena) == FlatStateHashSet::EMPTY);
    }

    std::cout << "[PASS] test_fdr_encoder_and_state_arena\n";
}

void test_heuristic_and_landmarks() {
    // Domain combining a causal chain + NNF precondition + stratified derived predicate
    const std::string dom_str = R"(
(define (domain hl-dom)
  (:requirements :strips :typing :negative-preconditions :existential-preconditions :derived-predicates)
  (:types item)
  (:predicates (k1) (k2) (has ?x - item) (done))
  (:derived (ready)
    (not (exists (?x - item) (not (has ?x)))))
  (:action get-k1 :parameters () :precondition () :effect (k1))
  (:action get-k2 :parameters () :precondition (k1) :effect (k2))
  (:action get-has :parameters (?x - item) :precondition (k2) :effect (has ?x))
  (:action finish :parameters () :precondition (ready) :effect (done))
)
)";
    const std::string prob_str = R"(
(define (problem hl-p)
  (:domain hl-dom)
  (:objects a b - item)
  (:init)
  (:goal (done))
)
)";
    auto d = parse_domain_str(dom_str);
    auto p = parse_problem_str(prob_str);
    validate_semantics(d, p);
    ResourceGuard guard;
    Task task = ground_task(d, p, guard);

    WorkingState ws = task.initial_state;
    task.evaluate_axioms(ws);

    // Heuristic h_FF
    Heuristic h_ff(task);
    std::vector<int> pref_ff;
    double h0 = h_ff.evaluate(ws, guard, pref_ff);
    REQUIRE(std::isfinite(h0));
    REQUIRE(h0 >= 4.0); // get-k1, get-k2, get-has a, get-has b, finish -> >= 5 actually
    REQUIRE(!pref_ff.empty());
    for (int op_id : pref_ff) {
        REQUIRE(op_id >= 0 && op_id < static_cast<int>(task.operators.size()));
        REQUIRE(task.is_applicable(task.operators[static_cast<std::size_t>(op_id)], ws));
    }

    // LandmarkGraph h_LM
    LandmarkGraph lm(task, guard);
    REQUIRE(lm.is_active());
    REQUIRE(lm.num_landmarks() >= 1);
    REQUIRE(lm.num_words() == static_cast<std::size_t>((lm.num_landmarks() + 63) / 64));

    std::vector<std::uint64_t> reached0(lm.num_words(), 0ULL);
    std::vector<int> pref_lm;
    int hlm0 = lm.evaluate_root(ws, reached0.data(), pref_lm);
    REQUIRE(hlm0 >= 1);
    for (int op_id : pref_lm) {
        REQUIRE(op_id >= 0 && op_id < static_cast<int>(task.operators.size()));
        REQUIRE(task.is_applicable(task.operators[static_cast<std::size_t>(op_id)], ws));
    }

    // Advance one step with get-k1 -> verify evaluate() works and preferred ops are applicable
    int op_k1 = -1;
    for (std::size_t i = 0; i < task.operators.size(); ++i) {
        if (task.op_name(static_cast<int>(i)) == "get-k1") {
            op_k1 = static_cast<int>(i);
            break;
        }
    }
    REQUIRE(op_k1 >= 0);
    WorkingState ws1;
    std::vector<int> scratch;
    task.apply(task.operators[static_cast<std::size_t>(op_k1)], ws, ws1, scratch);
    task.evaluate_axioms(ws1);

    std::vector<std::uint64_t> reached1(lm.num_words(), 0ULL);
    std::vector<int> pref_lm1;
    int hlm1 = lm.evaluate(ws1, reached0.data(), reached1.data(), pref_lm1);
    REQUIRE(hlm1 >= 0);
    for (int op_id : pref_lm1) {
        REQUIRE(task.is_applicable(task.operators[static_cast<std::size_t>(op_id)], ws1));
    }

    // Dead-end check for Heuristic on unsolvable task
    {
        auto du = parse_domain_str("(define (domain u) (:predicates (p) (q)) (:action a :parameters () :precondition (q) :effect (p)))");
        auto pu = parse_problem_str("(define (problem pu) (:domain u) (:init) (:goal (p)))");
        Task tu = ground_task(du, pu, guard);
        Heuristic hu(tu);
        std::vector<int> pref_u;
        double h_dead = hu.evaluate(tu.initial_state, guard, pref_u);
        REQUIRE(h_dead == Heuristic::DEAD_END);
        REQUIRE(pref_u.empty());
    }

    std::cout << "[PASS] test_heuristic_and_landmarks\n";
}

void test_end_to_end_gbfs() {
    // 1. STRIPS
    {
        const std::string dom = R"(
(define (domain strips-bw)
  (:requirements :strips :typing)
  (:types block)
  (:predicates (on ?x ?y - block) (ontable ?x - block) (clear ?x - block) (handempty) (holding ?x - block))
  (:action pick-up :parameters (?x - block) :precondition (and (clear ?x) (ontable ?x) (handempty))
    :effect (and (not (ontable ?x)) (not (clear ?x)) (not (handempty)) (holding ?x)))
  (:action put-down :parameters (?x - block) :precondition (holding ?x)
    :effect (and (not (holding ?x)) (clear ?x) (handempty) (ontable ?x)))
  (:action stack :parameters (?x ?y - block) :precondition (and (holding ?x) (clear ?y))
    :effect (and (not (holding ?x)) (not (clear ?y)) (clear ?x) (handempty) (on ?x ?y)))
  (:action unstack :parameters (?x ?y - block) :precondition (and (on ?x ?y) (clear ?x) (handempty))
    :effect (and (holding ?x) (clear ?y) (not (clear ?x)) (not (handempty)) (not (on ?x ?y))))
)
)";
        const std::string prob = R"(
(define (problem bw3)
  (:domain strips-bw)
  (:objects a b c - block)
  (:init (ontable a) (ontable b) (on c a) (clear c) (clear b) (handempty))
  (:goal (and (on a b) (on b c)))
)
)";
        ResourceGuard guard;
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(!res.plan.empty());
    }

    // 2. Action-cost (including 0-cost action)
    {
        const std::string dom = R"(
(define (domain cdom)
  (:requirements :strips :action-costs)
  (:predicates (at ?l) (edge ?a ?b) (free ?a ?b))
  (:functions (total-cost) - number (ecost ?a ?b) - number)
  (:action go-paid :parameters (?a ?b) :precondition (and (at ?a) (edge ?a ?b))
    :effect (and (not (at ?a)) (at ?b) (increase (total-cost) (ecost ?a ?b))))
  (:action go-free :parameters (?a ?b) :precondition (and (at ?a) (free ?a ?b))
    :effect (and (not (at ?a)) (at ?b)))
)
)";
        const std::string prob = R"(
(define (problem cprob)
  (:domain cdom)
  (:objects l1 l2 l3)
  (:init (at l1) (edge l1 l2) (= (ecost l1 l2) 7) (free l2 l3) (= (total-cost) 0))
  (:goal (at l3))
  (:metric minimize (total-cost))
)
)";
        ResourceGuard guard;
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        REQUIRE(t.has_action_costs);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == 2);
        REQUIRE(std::abs(res.plan_cost - 7.0) < 1e-9);
    }

    // 3. ADL conditional effects + forall + imply
    {
        const std::string dom = R"(
(define (domain cond-forall)
  (:requirements :strips :typing :negative-preconditions :conditional-effects :universal-preconditions :disjunctive-preconditions :equality)
  (:types item)
  (:predicates (on ?x - item) (bad ?x - item) (trigger ?x - item) (done))
  (:action flip-matching
    :parameters (?x - item)
    :precondition (and (not (bad ?x)) (or (trigger ?x) (= ?x a)))
    :effect (forall (?y - item) (when (and (not (= ?y ?x)) (not (on ?y))) (on ?y))))
  (:action finish
    :parameters ()
    :precondition (forall (?z - item) (imply (not (bad ?z)) (on ?z)))
    :effect (done))
)
)";
        const std::string prob = R"(
(define (problem p-cond)
  (:domain cond-forall)
  (:objects a b c - item)
  (:init (bad c) (trigger b))
  (:goal (done))
)
)";
        ResourceGuard guard;
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(!res.plan.empty());
    }

    // 4. Stratified recursive :derived predicates (transitive closure + negation in higher stratum)
    {
        const std::string dom = R"(
(define (domain drv-reach)
  (:requirements :strips :typing :negative-preconditions :derived-predicates)
  (:types node)
  (:predicates (edge ?u ?v - node) (active ?u - node) (blocked ?u - node) (done))
  (:derived (reach ?u - node)
    (active ?u))
  (:derived (reach ?v - node)
    (exists (?u - node) (and (reach ?u) (edge ?u ?v))))
  (:derived (safe-reach ?u - node)
    (and (reach ?u) (not (blocked ?u))))
  (:action add-edge
    :parameters (?u ?v - node)
    :precondition (not (edge ?u ?v))
    :effect (edge ?u ?v))
  (:action unblock
    :parameters (?u - node)
    :precondition (blocked ?u)
    :effect (not (blocked ?u)))
  (:action complete
    :parameters (?u - node)
    :precondition (safe-reach ?u)
    :effect (done))
)
)";
        const std::string prob = R"(
(define (problem p-drv)
  (:domain drv-reach)
  (:objects n1 n2 n3 - node)
  (:init (active n1) (edge n1 n2) (blocked n3))
  (:goal (and (safe-reach n3) (done)))
)
)";
        ResourceGuard guard;
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() >= 2);
    }

    // 5. Unsolvable + 0-action goal
    {
        const std::string dom = "(define (domain s) (:predicates (p) (q)) (:action a :parameters () :precondition (q) :effect (p)))";
        ResourceGuard guard;
        Task t0 = ground_task(parse_domain_str(dom), parse_problem_str("(define (problem p0) (:domain s) (:init (p)) (:goal (p)))"), guard);
        auto r0 = run_gbfs(t0, guard);
        REQUIRE(r0.status == SearchStatus::Solved);
        REQUIRE(r0.plan.empty());

        Task tu = ground_task(parse_domain_str(dom), parse_problem_str("(define (problem pu) (:domain s) (:init) (:goal (p)))"), guard);
        auto ru = run_gbfs(tu, guard);
        REQUIRE(ru.status == SearchStatus::Unsolvable);
    }

    // 6. Fridge-pattern negative preconditions end-to-end
    {
        const std::string dom = R"(
(define (domain fridge-like)
  (:requirements :strips :typing :negative-preconditions)
  (:types screw fridge comp)
  (:predicates (screwed ?s - screw) (fridge-on ?f - fridge) (attached ?c - comp ?f - fridge))
  (:action unscrew
    :parameters (?s - screw)
    :precondition (screwed ?s)
    :effect (not (screwed ?s)))
  (:action turn-off
    :parameters (?f - fridge)
    :precondition (fridge-on ?f)
    :effect (not (fridge-on ?f)))
  (:action attach
    :parameters (?c - comp ?f - fridge ?s1 ?s2 - screw)
    :precondition (and (not (= ?s1 ?s2)) (not (screwed ?s1)) (not (screwed ?s2))
                       (not (fridge-on ?f)) (not (attached ?c ?f)))
    :effect (attached ?c ?f))
)
)";
        const std::string prob = R"(
(define (problem fridge-p)
  (:domain fridge-like)
  (:objects s1 s2 - screw f1 - fridge c1 - comp)
  (:init (screwed s1) (screwed s2) (fridge-on f1))
  (:goal (attached c1 f1))
)
)";
        ResourceGuard guard;
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == 4);
    }

    std::cout << "[PASS] test_end_to_end_gbfs\n";
}

void test_grounder_ce_reachability_and_compaction() {
    const std::string dom = R"(
(define (domain ce-reach)
  (:requirements :strips :typing :negative-preconditions :conditional-effects)
  (:types item)
  (:predicates
    (ready)
    (trig)
    (never-reached)
    (dead-ce-fact)
    (target)
    (done)
  )
  (:action act
    :parameters ()
    :precondition (ready)
    :effect (and
      (done)
      (when (never-reached) (dead-ce-fact))
      (when (trig) (not (target)))
    )
  )
  (:action make-trig
    :parameters ()
    :precondition (ready)
    :effect (trig)
  )
)
)";
    const std::string prob = R"(
(define (problem ce-reach-p)
  (:domain ce-reach)
  (:objects x - item)
  (:init (ready) (target))
  (:goal (and (done) (not (target))))
)
)";
    ResourceGuard guard;
    Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);

    // Unreachable CE fact & trigger must be pruned and compacted away
    REQUIRE(find_fact(t, "(dead-ce-fact)") == -1);
    REQUIRE(find_fact(t, "(never-reached)") == -1);

    // Find 'act' operator and verify it kept only the ce.dels-only CE (when (trig) (not (target)))
    int act_id = -1;
    for (std::size_t i = 0; i < t.operators.size(); ++i) {
        if (t.op_name(static_cast<int>(i)) == "act") {
            act_id = static_cast<int>(i);
            break;
        }
    }
    REQUIRE(act_id >= 0);
    const GroundOperator& act_op = t.operators[static_cast<std::size_t>(act_id)];
    REQUIRE(act_op.cond_effects.size() == 1);
    REQUIRE(act_op.cond_effects[0].adds.empty());
    REQUIRE(act_op.cond_effects[0].dels.size() == 1);
    REQUIRE(act_op.cond_effects[0].dels[0] == find_fact(t, "(target)"));

    auto res = run_gbfs(t, guard);
    REQUIRE(res.status == SearchStatus::Solved);
    REQUIRE(res.plan.size() >= 2);

    std::cout << "[PASS] test_grounder_ce_reachability_and_compaction\n";
}

void test_h2_mutexes() {
    ResourceGuard guard;

    // 1. Forward + backward h2 pruning, 2N neg_pre/goal_neg, compaction, and post-compaction mutex_groups
    {
        // Closed mutex: at-0, at-1, at-trap, at-dead.
        // Moving to at-trap is a dead end (no outgoing edges), while goal is (at-1) and (not (locked)).
        // Backward h2 must prune at-trap and move-0-trap; forward h2 must prune at-dead and move-dead.
        const std::string dom = R"(
(define (domain h2-prune)
  (:requirements :strips :negative-preconditions)
  (:predicates (at0) (at1) (attrap) (atdead) (locked) (impossible))
  (:action unlock
    :parameters ()
    :precondition (locked)
    :effect (not (locked)))
  (:action move-0-1
    :parameters ()
    :precondition (and (at0) (not (locked)))
    :effect (and (not (at0)) (at1)))
  (:action move-0-trap
    :parameters ()
    :precondition (at0)
    :effect (and (not (at0)) (attrap)))
  (:action move-dead
    :parameters ()
    :precondition (and (at0) (impossible))
    :effect (and (not (at0)) (atdead)))
)
)";
        const std::string prob = R"(
(define (problem h2-prune-p)
  (:domain h2-prune)
  (:init (at0) (locked))
  (:goal (and (at1) (not (locked))))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        H2Result h2 = run_h2_pruning(t, guard);
        REQUIRE(h2.computed);
        REQUIRE(!h2.proved_unsolvable);
        REQUIRE(find_fact(t, "(atdead)") == -1);
        REQUIRE(find_fact(t, "(attrap)") == -1);
        REQUIRE(find_fact(t, "(at0)") >= 0);
        REQUIRE(find_fact(t, "(at1)") >= 0);

        // Verify post-compaction consistency of all indices & mutex_groups
        for (int f : t.goal_pos) REQUIRE(f >= 0 && f < t.num_base_facts);
        for (int f : t.goal_neg) REQUIRE(f >= 0 && f < t.num_base_facts);
        for (const auto& op : t.operators) {
            for (int f : op.pos_pre) REQUIRE(f >= 0 && f < t.num_base_facts);
            for (int f : op.neg_pre) REQUIRE(f >= 0 && f < t.num_base_facts);
            for (int f : op.add_effects) REQUIRE(f >= 0 && f < t.num_base_facts);
            for (int f : op.del_effects) REQUIRE(f >= 0 && f < t.num_base_facts);
        }
        bool found_at_group = false;
        int f_at0 = find_fact(t, "(at0)");
        int f_at1 = find_fact(t, "(at1)");
        for (const auto& grp : h2.mutex_groups) {
            REQUIRE(grp.size() >= 2);
            for (int f : grp) REQUIRE(f >= 0 && f < t.num_base_facts);
            if (std::find(grp.begin(), grp.end(), f_at0) != grp.end() &&
                std::find(grp.begin(), grp.end(), f_at1) != grp.end()) {
                found_at_group = true;
            }
        }
        REQUIRE(found_at_group);
    }

    // 2. proved_unsolvable detection (including mutex goal and goal_pos/goal_neg contradiction)
    {
        Task t;
        t.num_base_facts = 2;
        t.num_facts = 2;
        t.fact_names = {"(a)", "(b)"};
        t.initial_state = State(2);
        t.initial_state.set(0); // a true, b false
        t.goal_pos = {0, 1};    // goal requires both a and b
        // Operator toggles between a and b, so {a, b} are mutex!
        GroundOperator op0;
        op0.pos_pre = {0};
        op0.del_effects = {0};
        op0.add_effects = {1};
        GroundOperator op1;
        op1.pos_pre = {1};
        op1.del_effects = {1};
        op1.add_effects = {0};
        t.operators = {op0, op1};

        H2Result h2 = run_h2_pruning(t, guard);
        REQUIRE(h2.computed);
        REQUIRE(h2.proved_unsolvable);
    }
    {
        Task t;
        t.num_base_facts = 2;
        t.num_facts = 2;
        t.fact_names = {"(p)", "(q)"};
        t.initial_state = State(2);
        t.initial_state.set(0);
        t.goal_pos = {0};
        t.goal_neg = {0}; // contradictory 2N goal
        GroundOperator op;
        op.pos_pre = {0};
        op.add_effects = {1};
        t.operators = {op};

        H2Result h2 = run_h2_pruning(t, guard);
        REQUIRE(h2.computed);
        REQUIRE(h2.proved_unsolvable);
    }

    // 3. CE-safe forward h2: does NOT skip solvable CE goals, does NOT apply conditional deletes unconditionally,
    //    and cleans up pruned facts from ce.neg_cond / ce.dels
    {
        const std::string dom = R"(
(define (domain h2-ce)
  (:requirements :strips :negative-preconditions :conditional-effects)
  (:predicates (s0) (s1) (c) (g) (dead-f) (unused))
  (:action step
    :parameters ()
    :precondition (s0)
    :effect (and
      (not (s0))
      (s1)
      (when (c) (not (g)))
      (when (not (c)) (g))
      (when (s0) (not (dead-f)))
    )
  )
  (:action dead-op
    :parameters ()
    :precondition (dead-f)
    :effect (unused)
  )
)
)";
        const std::string prob = R"(
(define (problem h2-ce-p)
  (:domain h2-ce)
  (:init (s0) (g))
  (:goal (and (s1) (g) (not (dead-f))))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        H2Result h2 = run_h2_pruning(t, guard);
        REQUIRE(h2.computed);
        REQUIRE(!h2.proved_unsolvable);
        for (int f : t.goal_neg) REQUIRE(f >= 0 && f < t.num_base_facts);
        for (const auto& op : t.operators) {
            for (int f : op.neg_pre) REQUIRE(f >= 0 && f < t.num_base_facts);
            for (int f : op.del_effects) REQUIRE(f >= 0 && f < t.num_base_facts);
            for (const auto& ce : op.cond_effects) {
                for (int f : ce.neg_cond) REQUIRE(f >= 0 && f < t.num_base_facts);
                for (int f : ce.dels) REQUIRE(f >= 0 && f < t.num_base_facts);
            }
        }
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
    }

    // 4. Time-budget abort (0.0s) leaves Task completely untouched
    {
        const std::string dom = R"(
(define (domain h2-abort)
  (:requirements :strips)
  (:predicates (p0) (p1) (p2))
  (:action a1 :parameters () :precondition (p0) :effect (and (not (p0)) (p1)))
  (:action a2 :parameters () :precondition (p1) :effect (and (not (p1)) (p2)))
)
)";
        const std::string prob = "(define (problem p) (:domain h2-abort) (:init (p0)) (:goal (p2)))";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        const int orig_base = t.num_base_facts;
        const int orig_facts = t.num_facts;
        const std::size_t orig_ops = t.operators.size();
        const auto orig_names = t.fact_names;
        const auto orig_goal_pos = t.goal_pos;

        H2Result h2 = run_h2_pruning(t, guard, 0.0);
        REQUIRE(!h2.computed);
        REQUIRE(!h2.proved_unsolvable);
        REQUIRE(t.num_base_facts == orig_base);
        REQUIRE(t.num_facts == orig_facts);
        REQUIRE(t.operators.size() == orig_ops);
        REQUIRE(t.fact_names == orig_names);
        REQUIRE(t.goal_pos == orig_goal_pos);
    }

    std::cout << "[PASS] test_h2_mutexes\n";
}

void test_fdr_v03_upgrades() {
    ResourceGuard guard;

    // 1. h2->mutex_groups seeding with arity-0 predicates (syntactic FDR skips arity 0)
    //    plus var_dtg, goal_vars, read_var_packed, var_domain_size, var_fact
    {
        const std::string dom = R"(
(define (domain fdr-h2-seed)
  (:requirements :strips)
  (:predicates (m0) (m1) (m2) (aux))
  (:action to-m1 :parameters () :precondition (m0) :effect (and (not (m0)) (m1) (aux)))
  (:action to-m2 :parameters () :precondition (m1) :effect (and (not (m1)) (m2)))
)
)";
        const std::string prob = "(define (problem p) (:domain fdr-h2-seed) (:init (m0)) (:goal (m2)))";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        H2Result h2 = run_h2_pruning(t, guard);
        REQUIRE(h2.computed);

        FDREncoder fdr(t, guard, &h2);
        int fm0 = find_fact(t, "(m0)");
        int fm1 = find_fact(t, "(m1)");
        int fm2 = find_fact(t, "(m2)");
        int faux = find_fact(t, "(aux)");
        REQUIRE(fm0 >= 0 && fm1 >= 0 && fm2 >= 0 && faux >= 0);

        int v = fdr.fact_to_var(fm0);
        REQUIRE(fdr.fact_to_var(fm1) == v);
        REQUIRE(fdr.fact_to_var(fm2) == v);
        REQUIRE(fdr.var_domain_size(v) == 3);
        REQUIRE(fdr.var_none_val(v) == -1);

        // read_var_packed + var_fact
        std::vector<std::uint64_t> packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(t.initial_state, packed.data());
        int val0 = fdr.read_var_packed(packed.data(), v);
        REQUIRE(val0 == fdr.fact_to_val(fm0));
        REQUIRE(fdr.var_fact(v, val0) == fm0);

        // goal_vars contains v and NOT aux's var
        int v_aux = fdr.fact_to_var(faux);
        const auto& gvars = fdr.goal_vars();
        REQUIRE(std::find(gvars.begin(), gvars.end(), v) != gvars.end());
        REQUIRE(std::find(gvars.begin(), gvars.end(), v_aux) == gvars.end());

        // var_dtg transitions: val(m0) -> val(m1) and val(m1) -> val(m2)
        const auto& dtg = fdr.var_dtg(v);
        REQUIRE(dtg.size() == 3);
        int vm1 = fdr.fact_to_val(fm1);
        int vm2 = fdr.fact_to_val(fm2);
        REQUIRE(std::find(dtg[val0].begin(), dtg[val0].end(), vm1) != dtg[val0].end());
        REQUIRE(std::find(dtg[vm1].begin(), dtg[vm1].end(), vm2) != dtg[vm1].end());
    }

    // 2. CE-aware mutex rules (i)-(iv):
    //    (pos ?l) has CE moves with mutually exclusive conditions (flag vs not flag) -> valid closed mutex!
    //    (bad ?l) has CE moves with non-mutex conditions (c1 vs c2) -> MUST NOT group!
    //    (open-ce ?l) has a CE delete without compensating add -> open mutex (var_none_val >= 0)!
    {
        const std::string dom = R"(
(define (domain fdr-ce-rules)
  (:requirements :strips :typing :negative-preconditions :conditional-effects :equality)
  (:types loc)
  (:predicates
    (pos ?l - loc)
    (bad ?l - loc)
    (open-ce ?l - loc)
    (flag) (c1) (c2)
  )
  (:action move-pos
    :parameters ()
    :precondition (pos l1)
    :effect (and
      (when (flag) (and (not (pos l1)) (pos l2)))
      (when (not (flag)) (and (not (pos l1)) (pos l3)))
    )
  )
  (:action return-pos
    :parameters (?from - loc)
    :precondition (and (pos ?from) (not (= ?from l1)))
    :effect (and (not (pos ?from)) (pos l1))
  )
  (:action move-bad
    :parameters (?from - loc)
    :precondition (bad ?from)
    :effect (and
      (when (c1) (and (not (bad ?from)) (bad l2)))
      (when (c2) (and (not (bad ?from)) (bad l3)))
    )
  )
  (:action move-open
    :parameters (?from ?to - loc)
    :precondition (open-ce ?from)
    :effect (and (not (open-ce ?from)) (open-ce ?to))
  )
  (:action clear-open-ce
    :parameters (?l - loc)
    :precondition (open-ce ?l)
    :effect (when (flag) (not (open-ce ?l)))
  )
  (:action toggle-c1 :parameters () :precondition () :effect (c1))
  (:action toggle-c2 :parameters () :precondition () :effect (c2))
  (:action set-flag :parameters () :precondition () :effect (flag))
)
)";
        const std::string prob = R"(
(define (problem fdr-ce-p)
  (:domain fdr-ce-rules)
  (:objects l1 l2 l3 - loc)
  (:init (pos l1) (bad l1) (open-ce l1))
  (:goal (and (pos l2) (bad l3) (open-ce l2)))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        FDREncoder fdr(t, guard, nullptr);

        int p1 = find_fact(t, "(pos l1)");
        int p2 = find_fact(t, "(pos l2)");
        int p3 = find_fact(t, "(pos l3)");
        REQUIRE(p1 >= 0 && p2 >= 0 && p3 >= 0);
        int vp = fdr.fact_to_var(p1);
        REQUIRE(fdr.fact_to_var(p2) == vp);
        REQUIRE(fdr.fact_to_var(p3) == vp);
        REQUIRE(fdr.var_none_val(vp) == -1);

        int b1 = find_fact(t, "(bad l1)");
        int b2 = find_fact(t, "(bad l2)");
        int b3 = find_fact(t, "(bad l3)");
        REQUIRE(b1 >= 0 && b2 >= 0 && b3 >= 0);
        // Rule (iii) violation: c1 and c2 are not mutex, so bad cannot be grouped into 1 var
        REQUIRE(!(fdr.fact_to_var(b1) == fdr.fact_to_var(b2) &&
                  fdr.fact_to_var(b2) == fdr.fact_to_var(b3)));

        int o1 = find_fact(t, "(open-ce l1)");
        int o2 = find_fact(t, "(open-ce l2)");
        int o3 = find_fact(t, "(open-ce l3)");
        if (o1 >= 0 && o2 >= 0 && o3 >= 0 &&
            fdr.fact_to_var(o1) == fdr.fact_to_var(o2) &&
            fdr.fact_to_var(o2) == fdr.fact_to_var(o3)) {
            // Rule (iv): CE deletes open-ce without compensating add -> must NOT be closed
            REQUIRE(fdr.var_none_val(fdr.fact_to_var(o1)) >= 0);
        }
    }

    std::cout << "[PASS] test_fdr_v03_upgrades\n";
}

void test_successor_generator_equivalence() {
    // Domain exercising: STRIPS pos_pre, multi-valued neg_pre, binary neg_pre,
    // derived pos_pre & neg_pre, extra_cond (Or), and 0-precondition ops.
    const std::string dom = R"(
(define (domain succ-gen-eq)
  (:requirements :strips :typing :negative-preconditions :disjunctive-preconditions :derived-predicates)
  (:types loc)
  (:predicates
    (at ?l - loc)       ; multi-valued mutex
    (bin-a) (bin-b)     ; binary base predicates
    (drv-p)             ; derived predicate
    (done)
  )
  (:derived (drv-p) (or (at l2) (bin-a)))
  (:action zero-pre
    :parameters ()
    :precondition ()
    :effect (bin-b))
  (:action move
    :parameters (?a ?b - loc)
    :precondition (at ?a)
    :effect (and (not (at ?a)) (at ?b)))
  (:action neg-mv
    :parameters ()
    :precondition (and (not (at l2)) (not (bin-a)))
    :effect (bin-a))
  (:action drv-pos-act
    :parameters ()
    :precondition (drv-p)
    :effect (done))
  (:action drv-neg-act
    :parameters ()
    :precondition (not (drv-p))
    :effect (done))
  (:action extra-cond-act
    :parameters ()
    :precondition (or (bin-a) (bin-b))
    :effect (done))
)
)";
    const std::string prob = R"(
(define (problem succ-gen-p)
  (:domain succ-gen-eq)
  (:objects l1 l2 l3 - loc)
  (:init (at l1))
  (:goal (done))
)
)";
    ResourceGuard guard;
    Task task = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
    FDREncoder fdr(task, guard);
    SuccessorGenerator sgen(task, fdr);

    int at1 = find_fact(task, "(at l1)");
    int at2 = find_fact(task, "(at l2)");
    int at3 = find_fact(task, "(at l3)");
    int ba = find_fact(task, "(bin-a)");
    int bb = find_fact(task, "(bin-b)");
    REQUIRE(at1 >= 0 && at2 >= 0 && at3 >= 0 && ba >= 0 && bb >= 0);

    std::vector<int> locs = {at1, at2, at3};
    std::vector<std::uint64_t> packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    std::vector<int> sg_ops;
    std::vector<int> ref_ops;

    // Sweep all combinations of (at l_i) x bin-a x bin-b (3 * 2 * 2 = 12 states)
    for (int loc_f : locs) {
        for (int a_val = 0; a_val <= 1; ++a_val) {
            for (int b_val = 0; b_val <= 1; ++b_val) {
                WorkingState ws(task.num_facts);
                ws.set(loc_f);
                if (a_val) ws.set(ba);
                if (b_val) ws.set(bb);
                task.evaluate_axioms(ws);
                fdr.pack(ws, packed.data());

                sg_ops.clear();
                sgen.generate_applicable(packed.data(), ws, sg_ops);
                std::sort(sg_ops.begin(), sg_ops.end());
                // Check no duplicates
                REQUIRE(std::adjacent_find(sg_ops.begin(), sg_ops.end()) == sg_ops.end());

                ref_ops.clear();
                for (int op_id = 0; op_id < static_cast<int>(task.operators.size()); ++op_id) {
                    if (task.is_applicable(task.operators[static_cast<std::size_t>(op_id)], ws)) {
                        ref_ops.push_back(op_id);
                    }
                }
                REQUIRE(sg_ops == ref_ops);
            }
        }
    }

    std::cout << "[PASS] test_successor_generator_equivalence\n";
}

void test_heuristic_v03_invariants() {
    ResourceGuard guard;

    // 1. Openstacks trap: two achievers of (shipped) both ready at BFS layer 2,
    //    but the FIRST one uses layer-1 (avail-n1) from open-stack (h_add=3),
    //    while the SECOND uses layer-0 (avail-n0) (h_add=2).
    //    h_add-cost best_supporter MUST choose the cheaper supporter (h_ff == 2, no open-stack in pref_ops).
    {
        const std::string dom = R"(
(define (domain openstacks-trap)
  (:requirements :strips :action-costs)
  (:predicates (avail-n0) (avail-n1) (ready) (shipped))
  (:functions (total-cost) - number)
  (:action prepare
    :parameters ()
    :precondition ()
    :effect (and (ready) (increase (total-cost) 0)))
  (:action open-stack
    :parameters ()
    :precondition (avail-n0)
    :effect (and (not (avail-n0)) (avail-n1) (increase (total-cost) 1)))
  (:action ship-with-open
    :parameters ()
    :precondition (and (ready) (avail-n1))
    :effect (and (shipped) (increase (total-cost) 0)))
  (:action ship-direct
    :parameters ()
    :precondition (and (ready) (avail-n0))
    :effect (and (shipped) (increase (total-cost) 0)))
)
)";
        const std::string prob = R"(
(define (problem os-trap-p)
  (:domain openstacks-trap)
  (:init (avail-n0) (= (total-cost) 0))
  (:goal (shipped))
  (:metric minimize (total-cost))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        Heuristic h(t);
        std::vector<int> prefs;
        double val = h.evaluate(t.initial_state, guard, prefs);
        REQUIRE(val == 2.0);
        // open-stack must NOT be preferred when ship-direct avoids opening a stack
        for (int op_id : prefs) {
            REQUIRE(t.op_name(op_id) != "open-stack");
        }
    }

    // 2. Unit-cost internal mode vs exact :action-costs plan_cost
    {
        const std::string dom = R"(
(define (domain cost-mode)
  (:requirements :strips :action-costs)
  (:predicates (s0) (s1) (s2) (g))
  (:functions (total-cost) - number)
  (:action jump-expensive
    :parameters ()
    :precondition (s0)
    :effect (and (g) (increase (total-cost) 50)))
  (:action step1
    :parameters ()
    :precondition (s0)
    :effect (and (s1) (increase (total-cost) 1)))
  (:action step2
    :parameters ()
    :precondition (s1)
    :effect (and (s2) (increase (total-cost) 1)))
  (:action step3
    :parameters ()
    :precondition (s2)
    :effect (and (g) (increase (total-cost) 1)))
)
)";
        const std::string prob = R"(
(define (problem cost-mode-p)
  (:domain cost-mode)
  (:init (s0) (= (total-cost) 0))
  (:goal (g))
  (:metric minimize (total-cost))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        Heuristic h(t);
        std::vector<int> prefs;
        // Unit-cost heuristic prefers 1-step jump-expensive (h_ff == 1.0, NOT 50.0 or 3.0)
        double val = h.evaluate(t.initial_state, guard, prefs);
        REQUIRE(val == 1.0);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == 1);
        REQUIRE(std::abs(res.plan_cost - 50.0) < 1e-9);
    }

    // 3. Negative base-fact propositions (fridge pattern)
    {
        const std::string dom = R"(
(define (domain fridge-h)
  (:requirements :strips :negative-preconditions)
  (:predicates (s1) (s2) (on) (attached))
  (:action unscrew1 :parameters () :precondition (s1) :effect (not (s1)))
  (:action unscrew2 :parameters () :precondition (s2) :effect (not (s2)))
  (:action turnoff :parameters () :precondition (on) :effect (not (on)))
  (:action attach
    :parameters ()
    :precondition (and (not (s1)) (not (s2)) (not (on)) (not (attached)))
    :effect (attached))
)
)";
        const std::string prob = R"(
(define (problem fridge-h-p)
  (:domain fridge-h)
  (:init (s1) (s2) (on))
  (:goal (attached))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        Heuristic h(t);
        std::vector<int> prefs;
        double val = h.evaluate(t.initial_state, guard, prefs);
        REQUIRE(std::isfinite(val));
        REQUIRE(val == 4.0);
    }

    // 4. Derived CondNode::Not relaxed-true + >= 1.0 non-goal penalty
    {
        const std::string dom = R"(
(define (domain drv-not-relaxed)
  (:requirements :strips :negative-preconditions :disjunctive-preconditions :derived-predicates)
  (:predicates (a) (b) (drv))
  (:derived (drv) (a))
  (:action clear-a :parameters () :precondition (a) :effect (not (a)))
  (:action set-b :parameters () :precondition (or (b) (not (drv))) :effect (b))
)
)";
        const std::string prob = R"(
(define (problem drv-not-p)
  (:domain drv-not-relaxed)
  (:init (a))
  (:goal (not (drv)))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        WorkingState ws = t.initial_state;
        t.evaluate_axioms(ws);
        REQUIRE(!t.is_goal(ws));

        Heuristic h(t);
        std::vector<int> prefs;
        double val = h.evaluate(ws, guard, prefs);
        // Goal is (not (drv)), which is relaxed-true -> relaxed plan length 0,
        // but non-goal penalty enforces val >= 1.0!
        REQUIRE(std::isfinite(val));
        REQUIRE(val >= 1.0);
    }

    std::cout << "[PASS] test_heuristic_v03_invariants\n";
}

void test_landmarks_v03_invariants() {
    ResourceGuard guard;

    // 1. RHW predicate/sign-class disjunctive landmarks with > 4 achievers (6 achievers!)
    {
        const std::string dom = R"(
(define (domain rhw-6ach)
  (:requirements :strips :typing)
  (:types truck key)
  (:predicates (has-key ?k - key) (ready ?t - truck) (delivered))
  (:action get-key :parameters (?k - key) :precondition () :effect (has-key ?k))
  (:action deliver
    :parameters (?t - truck ?k - key)
    :precondition (and (ready ?t) (has-key ?k))
    :effect (delivered))
)
)";
        // 2 trucks x 3 keys = 6 ground deliver actions (> 4 achievers!),
        // disjunctive classes: {(ready t1), (ready t2)} (size 2) and {(has-key k1), (has-key k2), (has-key k3)} (size 3).
        const std::string prob = R"(
(define (problem rhw-6ach-p)
  (:domain rhw-6ach)
  (:objects t1 t2 - truck k1 k2 k3 - key)
  (:init (ready t1))
  (:goal (delivered))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        FDREncoder fdr(t, guard);
        LandmarkGraph lm(t, guard, &fdr, nullptr);
        REQUIRE(lm.is_active());
        // Must find (delivered) AND the disjunctive landmark {(has-key k1), (has-key k2), (has-key k3)}!
        REQUIRE(lm.num_landmarks() >= 2);
        std::vector<std::uint64_t> reached0(lm.num_words(), 0ULL);
        std::vector<int> prefs;
        int hlm0 = lm.evaluate_root(t.initial_state, reached0.data(), prefs);
        REQUIRE(hlm0 >= 2);
        REQUIRE(!prefs.empty());
    }

    // 2. Negative base-fact landmarks (fridge pattern)
    {
        const std::string dom = R"(
(define (domain fridge-lm)
  (:requirements :strips :negative-preconditions)
  (:predicates (s1) (s2) (on) (attached))
  (:action unscrew1 :parameters () :precondition (s1) :effect (not (s1)))
  (:action unscrew2 :parameters () :precondition (s2) :effect (not (s2)))
  (:action turnoff :parameters () :precondition (on) :effect (not (on)))
  (:action attach
    :parameters ()
    :precondition (and (not (s1)) (not (s2)) (not (on)))
    :effect (attached))
)
)";
        const std::string prob = R"(
(define (problem fridge-lm-p)
  (:domain fridge-lm)
  (:init (s1) (s2) (on))
  (:goal (attached))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        FDREncoder fdr(t, guard);
        LandmarkGraph lm(t, guard, &fdr, nullptr);
        REQUIRE(lm.is_active());
        REQUIRE(lm.num_landmarks() >= 4);
        std::vector<std::uint64_t> reached0(lm.num_words(), 0ULL);
        std::vector<int> prefs;
        int hlm0 = lm.evaluate_root(t.initial_state, reached0.data(), prefs);
        REQUIRE(hlm0 >= 4);
    }

    // 3. DTG critical-value natural orderings + HPS reasonable orderings + _gn vs _n/_r re-achievement
    {
        // DTG chain: (at l0) -> (at l1) -> (at l2).
        // (at l0) is initially true; (at l2) is goal; (at l1) is DTG-critical intermediate value!
        // Once we move l0 -> l1 -> l2? Wait: if we move l0 -> l1, (at l0) is FALSE and already reached,
        // and (at l0) ->_n (at l1) is a natural/reasonable ordering (NOT _gn, and (at l0) is NOT goal).
        // So at state (at l1), (at l0) must NOT be re-achieved!
        // Contrast with _gn: (key) ->_gn (unlocked), where (key) is deleted before (unlocked) is reached -> MUST be re-achieved!
        const std::string dom = R"(
(define (domain lm-order-semantics)
  (:requirements :strips :typing)
  (:types loc)
  (:predicates (at ?l - loc) (key) (unlocked))
  (:action move
    :parameters (?a ?b - loc)
    :precondition (at ?a)
    :effect (and (not (at ?a)) (at ?b)))
  (:action step01 :parameters () :precondition (at l0) :effect (and (not (at l0)) (at l1)))
  (:action step12 :parameters () :precondition (at l1) :effect (and (not (at l1)) (at l2)))
  (:action drop-key :parameters () :precondition (key) :effect (not (key)))
  (:action get-key :parameters () :precondition () :effect (key))
  (:action unlock :parameters () :precondition (key) :effect (unlocked))
)
)";
        // Keep only deterministic chain: use separate predicates for l0/l1/l2 via typed locations without generic move
        const std::string dom_clean = R"(
(define (domain lm-sem)
  (:requirements :strips)
  (:predicates (p0) (p1) (p2) (key) (unlocked))
  (:action s01 :parameters () :precondition (p0) :effect (and (not (p0)) (p1)))
  (:action s12 :parameters () :precondition (p1) :effect (and (not (p1)) (p2)))
  (:action get-key :parameters () :precondition () :effect (key))
  (:action drop-key :parameters () :precondition (key) :effect (not (key)))
  (:action unlock :parameters () :precondition (key) :effect (unlocked))
)
)";
        const std::string prob = R"(
(define (problem lm-sem-p)
  (:domain lm-sem)
  (:init (p0) (key))
  (:goal (and (p2) (unlocked)))
)
)";
        Task t = ground_task(parse_domain_str(dom_clean), parse_problem_str(prob), guard);
        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, &h2);
        LandmarkGraph lm(t, guard, &fdr, &h2);
        REQUIRE(lm.is_active());

        std::vector<std::uint64_t> reached0(lm.num_words(), 0ULL);
        std::vector<int> prefs;
        int hlm0 = lm.evaluate_root(t.initial_state, reached0.data(), prefs);
        // p0 and key are satisfied initially; p1, p2, unlocked are unreached -> hlm0 == 3
        REQUIRE(hlm0 == 3);

        // Apply s01 -> state has (p1) and (key). p0 is now FALSE, reached, not goal, and only _n to p1 (or p1 reached!).
        // Also apply drop-key -> state has (p1) and NOT (key).
        // Now (key) ->_gn (unlocked) with (unlocked) unreached -> (key) MUST be re-achieved!
        int op_s01 = -1, op_drop = -1;
        for (std::size_t i = 0; i < t.operators.size(); ++i) {
            if (t.op_name(static_cast<int>(i)) == "s01") op_s01 = static_cast<int>(i);
            if (t.op_name(static_cast<int>(i)) == "drop-key") op_drop = static_cast<int>(i);
        }
        REQUIRE(op_s01 >= 0 && op_drop >= 0);

        WorkingState ws1, ws2;
        std::vector<int> scratch;
        t.apply(t.operators[static_cast<std::size_t>(op_s01)], t.initial_state, ws1, scratch);
        std::vector<std::uint64_t> reached1(lm.num_words(), 0ULL);
        int hlm1 = lm.evaluate(ws1, reached0.data(), reached1.data(), prefs);
        // p1 is now reached; only p2 and unlocked remain -> hlm1 == 2 (p0 is NOT re-required!)
        REQUIRE(hlm1 == 2);

        t.apply(t.operators[static_cast<std::size_t>(op_drop)], ws1, ws2, scratch);
        std::vector<std::uint64_t> reached2(lm.num_words(), 0ULL);
        int hlm2 = lm.evaluate(ws2, reached1.data(), reached2.data(), prefs);
        // Now (key) is false while its _gn successor (unlocked) is unreached -> hlm2 == 3 (key re-required!)
        REQUIRE(hlm2 == 3);
    }

    // 4. HPS reasonable orderings: blocksworld goal (on a b) & (on b c)
    //    (on a b) interferes with (on b c) if achieved first, so (on b c) ->_r (on a b)
    {
        const std::string dom = R"(
(define (domain bw-hps)
  (:requirements :strips :typing)
  (:types block)
  (:predicates (on ?x ?y - block) (ontable ?x - block) (clear ?x - block) (handempty) (holding ?x - block))
  (:action pick-up :parameters (?x - block) :precondition (and (clear ?x) (ontable ?x) (handempty))
    :effect (and (not (ontable ?x)) (not (clear ?x)) (not (handempty)) (holding ?x)))
  (:action put-down :parameters (?x - block) :precondition (holding ?x)
    :effect (and (not (holding ?x)) (clear ?x) (handempty) (ontable ?x)))
  (:action stack :parameters (?x ?y - block) :precondition (and (holding ?x) (clear ?y))
    :effect (and (not (holding ?x)) (not (clear ?y)) (clear ?x) (handempty) (on ?x ?y)))
  (:action unstack :parameters (?x ?y - block) :precondition (and (on ?x ?y) (clear ?x) (handempty))
    :effect (and (holding ?x) (clear ?y) (not (clear ?x)) (not (handempty)) (not (on ?x ?y))))
)
)";
        const std::string prob = R"(
(define (problem bw-hps-p)
  (:domain bw-hps)
  (:objects a b c - block)
  (:init (ontable a) (ontable b) (ontable c) (clear a) (clear b) (clear c) (handempty))
  (:goal (and (on a b) (on b c)))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, &h2);
        LandmarkGraph lm(t, guard, &fdr, &h2);
        REQUIRE(lm.is_active());
        REQUIRE(lm.num_landmarks() >= 2);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == 4);
    }

    std::cout << "[PASS] test_landmarks_v03_invariants\n";
}

void test_h2_forward_only_mutex_soundness_and_mem_guards() {
    ResourceGuard guard;

    // 1. Backward-only dead-end mutex regression (SPEC §3.2 #1):
    //    init=(a), goal=(and (b) (not (a))),
    //    op1: pre=(), eff=(b),
    //    op2: pre=(and (a) (not (b))), eff=(and (not (a)) (b)).
    //    Backward h^2 omits (a, b) because (a, b) cannot reach the goal,
    //    but (a, b) IS forward-reachable via op1, so {a, b} must NEVER be emitted as a mutex
    //    and run_gbfs must NEVER output (op1).
    {
        const std::string dom = R"(
(define (domain h2-bwd-soundness)
  (:requirements :strips :negative-preconditions)
  (:predicates (a) (b))
  (:action op1
    :parameters ()
    :precondition ()
    :effect (b))
  (:action op2
    :parameters ()
    :precondition (and (a) (not (b)))
    :effect (and (not (a)) (b)))
)
)";
        const std::string prob = R"(
(define (problem h2-bwd-soundness-p)
  (:domain h2-bwd-soundness)
  (:init (a))
  (:goal (and (b) (not (a))))
)
)";
        Task t_orig = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        Task t_h2 = t_orig;
        H2Result h2 = run_h2_pruning(t_h2, guard);
        REQUIRE(h2.computed);
        REQUIRE(!h2.proved_unsolvable);

        int fa = find_fact(t_h2, "(a)");
        int fb = find_fact(t_h2, "(b)");
        REQUIRE(fa >= 0 && fb >= 0);
        for (const auto& grp : h2.mutex_groups) {
            bool has_a = std::find(grp.begin(), grp.end(), fa) != grp.end();
            bool has_b = std::find(grp.begin(), grp.end(), fb) != grp.end();
            REQUIRE(!(has_a && has_b));
        }

        FDREncoder fdr(t_h2, guard, &h2);
        REQUIRE(fdr.fact_to_var(fa) != fdr.fact_to_var(fb));

        auto res = run_gbfs(t_orig, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan == std::vector<std::string>{"op2"});
    }

    // 2. Unsolvable backward-only mutex trap:
    //    Same a, b, op1, while op2 also requires (x), (y), (z). Each flip-* operator flips two
    //    bits among {x, y, z}, preserving even parity (x + y + z) mod 2 == 0 from init (0,0,0),
    //    so (x, y, z) can never hold simultaneously and the task is genuinely Unsolvable.
    //    Both forward and backward h^2 keep all facts/ops alive, while backward h^2 omits {a, b};
    //    buggy backward-h^2 mutex {a, b} let op1 overwrite a->b and emit an invalid plan!
    {
        const std::string dom = R"(
(define (domain h2-bwd-unsolv-trap)
  (:requirements :strips :negative-preconditions)
  (:predicates (a) (b) (x) (y) (z))
  (:action op1
    :parameters ()
    :precondition ()
    :effect (b))
  (:action flip-xy-00
    :parameters ()
    :precondition (and (not (x)) (not (y)))
    :effect (and (x) (y)))
  (:action flip-xz-00
    :parameters ()
    :precondition (and (not (x)) (not (z)))
    :effect (and (x) (z)))
  (:action flip-yz-00
    :parameters ()
    :precondition (and (not (y)) (not (z)))
    :effect (and (y) (z)))
  (:action flip-yz-10
    :parameters ()
    :precondition (and (y) (not (z)))
    :effect (and (not (y)) (z)))
  (:action flip-xz-10
    :parameters ()
    :precondition (and (x) (not (z)))
    :effect (and (not (x)) (z)))
  (:action op2
    :parameters ()
    :precondition (and (a) (not (b)) (x) (y) (z))
    :effect (and (not (a)) (b)))
)
)";
        const std::string prob = R"(
(define (problem h2-bwd-unsolv-trap-p)
  (:domain h2-bwd-unsolv-trap)
  (:init (a))
  (:goal (and (b) (not (a))))
)
)";
        Task t_orig = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        Task t_h2 = t_orig;
        H2Result h2 = run_h2_pruning(t_h2, guard);
        REQUIRE(h2.computed);
        REQUIRE(!h2.proved_unsolvable);

        int fa = find_fact(t_h2, "(a)");
        int fb = find_fact(t_h2, "(b)");
        REQUIRE(fa >= 0 && fb >= 0);
        for (const auto& grp : h2.mutex_groups) {
            bool has_a = std::find(grp.begin(), grp.end(), fa) != grp.end();
            bool has_b = std::find(grp.begin(), grp.end(), fb) != grp.end();
            REQUIRE(!(has_a && has_b));
        }

        FDREncoder fdr(t_h2, guard, &h2);
        REQUIRE(fdr.fact_to_var(fa) != fdr.fact_to_var(fb));

        auto res = run_gbfs(t_orig, guard);
        REQUIRE(res.status == SearchStatus::Unsolvable);
    }

    // 3. Operator-count guard skips h2 cleanly without mutating Task, and ResourceGuard checks VmSize.
    {
        Task t;
        t.num_base_facts = 2;
        t.num_facts = 2;
        t.fact_names = {"(a)", "(b)"};
        t.initial_state = State(2);
        t.initial_state.set(0);
        t.goal_pos = {1};
        GroundOperator op;
        op.pos_pre = {0};
        op.add_effects = {1};
        t.operators.assign(160001, op);

        H2Result h2 = run_h2_pruning(t, guard);
        REQUIRE(!h2.computed);
        REQUIRE(!h2.proved_unsolvable);
        REQUIRE(t.operators.size() == 160001);

        REQUIRE(guard.current_vsize_bytes() > 0);
        ResourceGuard tiny_mem_guard(-1.0, 1);
        bool caught_mem = false;
        try {
            tiny_mem_guard.check_periodic(true);
        } catch (const ResourceLimitException&) {
            caught_mem = true;
        }
        REQUIRE(caught_mem);
    }

    std::cout << "[PASS] test_h2_forward_only_mutex_soundness_and_mem_guards\n";
}

void test_v04_chunked_storage_and_hash_set() {
    // 1. StateArena chunk-boundary straddle tests (wps = 3 and wps = 5 crossing > 1 chunk)
    for (int wps : {3, 5}) {
        StateArena arena(wps);
        arena.reserve(1000000000ULL); // must be bounded/no-op, never allocate giant slab
        const std::size_t spc = arena.states_per_chunk();
        REQUIRE(spc >= 1024);
        const std::uint32_t total = static_cast<std::uint32_t>(spc + 128);

        std::vector<std::uint64_t> buf(static_cast<std::size_t>(wps), 0ULL);
        for (std::uint32_t i = 0; i < total; ++i) {
            for (int w = 0; w < wps; ++w) {
                buf[static_cast<std::size_t>(w)] =
                    (static_cast<std::uint64_t>(i) * 0x9e3779b97f4a7c15ULL) ^
                    (static_cast<std::uint64_t>(w + 1) * 0xbf58476d1ce4e5b9ULL);
            }
            const std::uint32_t id = (i % 3 == 0) ? arena.allocate_node() : arena.push_state(buf.data());
            REQUIRE(id == i);
            if (i % 3 == 0) {
                std::uint64_t* dst = arena.get_mut(id);
                for (int w = 0; w < wps; ++w) {
                    dst[w] = buf[static_cast<std::size_t>(w)];
                }
            }
        }
        REQUIRE(arena.size() == total);
        REQUIRE(arena.words_per_state() == wps);
        REQUIRE(arena.bytes_used() ==
                static_cast<std::size_t>(total) * static_cast<std::size_t>(wps) * sizeof(std::uint64_t));

        // Verify all states including states immediately before, at, and after states_per_chunk
        for (std::uint32_t i = 0; i < total; ++i) {
            const std::uint64_t* ptr = arena.get(i);
            for (int w = 0; w < wps; ++w) {
                const std::uint64_t expected =
                    (static_cast<std::uint64_t>(i) * 0x9e3779b97f4a7c15ULL) ^
                    (static_cast<std::uint64_t>(w + 1) * 0xbf58476d1ce4e5b9ULL);
                REQUIRE(ptr[w] == expected);
            }
        }
    }

    // 2. FlatStateHashSet linear-hashing growth with both std::vector and PagedVector MetaContainer
    {
        const int wps = 5;
        StateArena arena_vec(wps);
        FlatStateHashSet set_vec(wps, 16);
        std::vector<SearchNodeMeta> metas_vec;

        StateArena arena_paged(wps);
        FlatStateHashSet set_paged(wps, 16);
        PagedVector<SearchNodeMeta> metas_paged;

        // Cross > 65,536 elements (both PagedVector chunk boundary and StateArena chunk boundary)
        const std::uint32_t N = 70000;
        std::uint64_t words[5] = {};
        for (std::uint32_t i = 0; i < N; ++i) {
            for (int w = 0; w < wps; ++w) {
                words[w] = (static_cast<std::uint64_t>(i) + 1ULL) *
                           (0x100000001b3ULL + static_cast<std::uint64_t>(w) * 17ULL);
            }
            SearchNodeMeta m;
            m.parent_id = static_cast<std::int32_t>(i) - 1;
            m.op_id = static_cast<std::int32_t>(i % 13);
            m.h_ff = static_cast<float>(i % 97);

            auto [id_v, ins_v] = set_vec.insert_if_absent(words, arena_vec, m, metas_vec);
            REQUIRE(ins_v);
            REQUIRE(id_v == i);

            auto [id_p, ins_p] = set_paged.find_or_insert(words, arena_paged, metas_paged);
            REQUIRE(ins_p);
            REQUIRE(id_p == i);

            if ((i & 255U) == 0U) {
                auto [dup_v, ins_dup_v] = set_vec.insert_if_absent(words, arena_vec, m, metas_vec);
                REQUIRE(!ins_dup_v && dup_v == i);
                auto [dup_p, ins_dup_p] = set_paged.find_or_insert(words, arena_paged, metas_paged);
                REQUIRE(!ins_dup_p && dup_p == i);
            }
        }
        REQUIRE(set_vec.size() == N && set_vec.capacity() > N);
        REQUIRE(set_paged.size() == N && set_paged.capacity() > N);
        REQUIRE(metas_vec.size() == N && metas_paged.size() == N);

        for (std::uint32_t i = 0; i < N; ++i) {
            for (int w = 0; w < wps; ++w) {
                words[w] = (static_cast<std::uint64_t>(i) + 1ULL) *
                           (0x100000001b3ULL + static_cast<std::uint64_t>(w) * 17ULL);
            }
            REQUIRE(set_vec.find(words, arena_vec) == i);
            REQUIRE(set_paged.find(words, arena_paged) == i);
        }
        std::uint64_t missing[5] = {7ULL, 8ULL, 9ULL, 10ULL, 11ULL};
        REQUIRE(set_vec.find(missing, arena_vec) == FlatStateHashSet::EMPTY);
        REQUIRE(set_paged.find(missing, arena_paged) == FlatStateHashSet::EMPTY);
    }

    // 3. PagedMinHeap across > 65,536 elements
    {
        struct Item {
            float key;
            std::uint32_t seq;
            bool operator>(const Item& o) const noexcept {
                if (key != o.key) return key > o.key;
                return seq > o.seq;
            }
        };
        PagedMinHeap<Item> heap;
        const std::uint32_t M = 70000;
        for (std::uint32_t i = 0; i < M; ++i) {
            const std::uint32_t val = (i * 2654435761U) % M;
            heap.push(Item{static_cast<float>(val), i});
        }
        REQUIRE(heap.size() == M);
        float prev_key = -1.0f;
        for (std::uint32_t i = 0; i < M; ++i) {
            const Item cur = heap.top();
            heap.pop();
            REQUIRE(cur.key >= prev_key);
            prev_key = cur.key;
        }
        REQUIRE(heap.empty());
    }

    std::cout << "[PASS] test_v04_chunked_storage_and_hash_set\n";
}

void test_cea_heuristic_and_search_integration() {
    ResourceGuard guard;

    // 1. neg_pre & goal_neg on binary (D=2, none_val=0) and multi-valued (D>=3) FDR variables
    {
        const std::string dom = R"(
(define (domain cea-neg)
  (:requirements :strips :typing :negative-preconditions)
  (:types loc)
  (:predicates (at ?l - loc) (locked) (dirty))
  (:action move
    :parameters (?a ?b - loc)
    :precondition (and (at ?a) (not (locked)))
    :effect (and (not (at ?a)) (at ?b)))
  (:action escape-from-l1
    :parameters (?b - loc)
    :precondition (not (at l1))
    :effect (at ?b))
  (:action unlock
    :parameters ()
    :precondition (locked)
    :effect (not (locked)))
  (:action clean
    :parameters ()
    :precondition (and (dirty) (not (at l1)))
    :effect (not (dirty)))
)
)";
        // Case A: binary neg_pre (not (locked)) and binary goal_neg (not (dirty)) + closed D=3 goal_pos (at l3)
        const std::string prob_a = R"(
(define (problem cea-neg-a)
  (:domain cea-neg)
  (:objects l1 l2 l3 - loc)
  (:init (at l1) (locked) (dirty))
  (:goal (and (at l3) (not (dirty))))
)
)";
        Task ta = ground_task(parse_domain_str(dom), parse_problem_str(prob_a), guard);
        FDREncoder fdra(ta, guard);
        CEAHeuristic ceaa(ta, fdra, guard);
        REQUIRE(ceaa.is_active());
        std::vector<std::uint64_t> packed_a(static_cast<std::size_t>(fdra.words_per_state()), 0ULL);
        fdra.pack(ta.initial_state, packed_a.data());
        std::vector<int> prefs_a;
        double ha = ceaa.evaluate(ta.initial_state, packed_a.data(), guard, prefs_a);
        REQUIRE(std::isfinite(ha));
        REQUIRE(ha >= 3.0);
        for (int op_id : prefs_a) {
            REQUIRE(ta.is_applicable(ta.operators[static_cast<std::size_t>(op_id)], ta.initial_state));
        }

        // Case B: multi-valued (D=3) goal_neg (not (at l1)) while initially (at l1) and locked
        const std::string prob_b = R"(
(define (problem cea-neg-b)
  (:domain cea-neg)
  (:objects l1 l2 l3 - loc)
  (:init (at l1) (locked))
  (:goal (not (at l1)))
)
)";
        Task tb = ground_task(parse_domain_str(dom), parse_problem_str(prob_b), guard);
        FDREncoder fdrb(tb, guard);
        CEAHeuristic ceab(tb, fdrb, guard);
        REQUIRE(ceab.is_active());
        std::vector<std::uint64_t> packed_b(static_cast<std::size_t>(fdrb.words_per_state()), 0ULL);
        fdrb.pack(tb.initial_state, packed_b.data());
        std::vector<int> prefs_b;
        double hb = ceab.evaluate(tb.initial_state, packed_b.data(), guard, prefs_b);
        REQUIRE(std::isfinite(hb));
        REQUIRE(hb >= 2.0); // unlock + move l1->l2/l3
        REQUIRE(!prefs_b.empty());
        for (int op_id : prefs_b) {
            REQUIRE(tb.is_applicable(tb.operators[static_cast<std::size_t>(op_id)], tb.initial_state));
        }
        auto res_b = run_gbfs(tb, guard);
        REQUIRE(res_b.status == SearchStatus::Solved);
    }

    // 2. Conditional effects + add-after-delete + wildcard transitions
    {
        const std::string dom = R"(
(define (domain cea-ce-wild)
  (:requirements :strips :typing :negative-preconditions :conditional-effects)
  (:types mode)
  (:predicates (m ?x - mode) (trig) (flag) (done))
  (:action set-trig :parameters () :precondition () :effect (trig))
  (:action wild-set-m
    :parameters (?to - mode)
    :precondition ()
    :effect (and (not (m m0)) (not (m m1)) (not (m m2)) (m ?to)))
  (:action ce-add-after-del
    :parameters ()
    :precondition (and (m m2) (flag))
    :effect (and
      (not (flag))
      (when (trig) (and (flag) (done)))
    ))
)
)";
        const std::string prob = R"(
(define (problem cea-ce-wild-p)
  (:domain cea-ce-wild)
  (:objects m0 m1 m2 - mode)
  (:init (m m0) (flag))
  (:goal (and (flag) (done)))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        FDREncoder fdr(t, guard);
        CEAHeuristic cea(t, fdr, guard);
        REQUIRE(cea.is_active());
        std::vector<std::uint64_t> packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(t.initial_state, packed.data());
        std::vector<int> prefs;
        double h = cea.evaluate(t.initial_state, packed.data(), guard, prefs);
        REQUIRE(std::isfinite(h));
        REQUIRE(h >= 2.0);
        for (int op_id : prefs) {
            REQUIRE(t.is_applicable(t.operators[static_cast<std::size_t>(op_id)], t.initial_state));
        }
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
    }

    // 3. 0-cost actions under cost_type=one (unit transition cost in CEA, exact action cost in plan)
    {
        const std::string dom = R"(
(define (domain cea-zero-cost)
  (:requirements :strips :action-costs)
  (:predicates (s0) (s1) (s2))
  (:functions (total-cost) - number)
  (:action step01 :parameters () :precondition (s0) :effect (and (not (s0)) (s1) (increase (total-cost) 0)))
  (:action step12 :parameters () :precondition (s1) :effect (and (not (s1)) (s2) (increase (total-cost) 0)))
)
)";
        const std::string prob = R"(
(define (problem cea-zero-p)
  (:domain cea-zero-cost)
  (:init (s0) (= (total-cost) 0))
  (:goal (s2))
  (:metric minimize (total-cost))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        FDREncoder fdr(t, guard);
        CEAHeuristic cea(t, fdr, guard);
        REQUIRE(cea.is_active());
        std::vector<std::uint64_t> packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(t.initial_state, packed.data());
        std::vector<int> prefs;
        double h = cea.evaluate(t.initial_state, packed.data(), guard, prefs);
        REQUIRE(h == 2.0); // unit-cost transitions, NOT 0.0!
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == 2);
        REQUIRE(std::abs(res.plan_cost - 0.0) < 1e-9);
    }

    // 4. Cyclic causal graph (solvable and dead-end)
    {
        const std::string dom_solv = R"(
(define (domain cea-cyc-solv)
  (:requirements :strips)
  (:predicates (a) (b) (ready))
  (:action init-r :parameters () :precondition () :effect (ready))
  (:action set-a :parameters () :precondition (or_not_used) :effect ())
)
)";
        (void)dom_solv;
        const std::string dom = R"(
(define (domain cea-cyc)
  (:requirements :strips :negative-preconditions)
  (:predicates (a0) (a1) (b0) (b1) (gate))
  (:action open-gate :parameters () :precondition () :effect (gate))
  (:action a-01 :parameters () :precondition (and (a0) (b0)) :effect (and (not (a0)) (a1)))
  (:action b-01 :parameters () :precondition (and (b0) (a1)) :effect (and (not (b0)) (b1)))
  (:action a-10 :parameters () :precondition (and (a1) (b1)) :effect (and (not (a1)) (a0)))
  (:action b-10 :parameters () :precondition (and (b1) (a0) (gate)) :effect (and (not (b1)) (b0)))
)
)";
        const std::string prob_solv = R"(
(define (problem cea-cyc-p1)
  (:domain cea-cyc)
  (:init (a0) (b0))
  (:goal (and (a0) (b1)))
)
)";
        Task ts = ground_task(parse_domain_str(dom), parse_problem_str(prob_solv), guard);
        FDREncoder fdrs(ts, guard);
        CEAHeuristic ceas(ts, fdrs, guard);
        REQUIRE(ceas.is_active());
        std::vector<std::uint64_t> ps(static_cast<std::size_t>(fdrs.words_per_state()), 0ULL);
        fdrs.pack(ts.initial_state, ps.data());
        std::vector<int> prefs;
        double hs = ceas.evaluate(ts.initial_state, ps.data(), guard, prefs);
        REQUIRE(std::isfinite(hs));
        REQUIRE(hs >= 2.0);
        auto res = run_gbfs(ts, guard);
        REQUIRE(res.status == SearchStatus::Solved);

        // Dead-end cyclic dependency: a0->a1 requires b1, b0->b1 requires a1, init (a0, b0)
        const std::string dom_dead = R"(
(define (domain cea-cyc-dead)
  (:requirements :strips)
  (:predicates (a0) (a1) (b0) (b1))
  (:action a-01 :parameters () :precondition (and (a0) (b1)) :effect (and (not (a0)) (a1)))
  (:action b-01 :parameters () :precondition (and (b0) (a1)) :effect (and (not (b0)) (b1)))
)
)";
        const std::string prob_dead = R"(
(define (problem cea-cyc-p2)
  (:domain cea-cyc-dead)
  (:init (a0) (b0))
  (:goal (and (a1) (b1)))
)
)";
        Task td = ground_task(parse_domain_str(dom_dead), parse_problem_str(prob_dead), guard);
        FDREncoder fdrd(td, guard);
        CEAHeuristic cead(td, fdrd, guard);
        REQUIRE(cead.is_active());
        std::vector<std::uint64_t> pd(static_cast<std::size_t>(fdrd.words_per_state()), 0ULL);
        fdrd.pack(td.initial_state, pd.data());
        double hd = cead.evaluate(td.initial_state, pd.data(), guard, prefs);
        REQUIRE(hd == CEAHeuristic::DEAD_END);
    }

    // 5. Cap / unsupported disablement (!is_active() returns finite fallback 0.0, NEVER DEAD_END)
    {
        // (a) Axioms -> !is_active()
        const std::string dom_ax = R"(
(define (domain cea-ax)
  (:requirements :strips :derived-predicates)
  (:predicates (a) (d))
  (:derived (d) (a))
  (:action set-a :parameters () :precondition () :effect (a))
)
)";
        Task tax = ground_task(parse_domain_str(dom_ax),
                               parse_problem_str("(define (problem p) (:domain cea-ax) (:init) (:goal (d)))"),
                               guard);
        FDREncoder fdr_ax(tax, guard);
        CEAHeuristic cea_ax(tax, fdr_ax, guard);
        REQUIRE(!cea_ax.is_active());
        std::vector<int> prefs;
        REQUIRE(cea_ax.evaluate(tax.initial_state, nullptr, guard, prefs) == 0.0);

        // (b) extra_cond -> !is_active()
        const std::string dom_ec = R"(
(define (domain cea-ec)
  (:requirements :strips :disjunctive-preconditions)
  (:predicates (a) (b) (g))
  (:action set-a :parameters () :precondition () :effect (a))
  (:action set-b :parameters () :precondition () :effect (b))
  (:action set-g :parameters () :precondition () :effect (g))
)
)";
        Task tec = ground_task(parse_domain_str(dom_ec),
                               parse_problem_str("(define (problem p) (:domain cea-ec) (:init) (:goal (and (g) (or (a) (b)))))"),
                               guard);
        REQUIRE(tec.has_extra_conds());
        FDREncoder fdr_ec(tec, guard);
        CEAHeuristic cea_ec(tec, fdr_ec, guard);
        REQUIRE(!cea_ec.is_active());
        REQUIRE(cea_ec.evaluate(tec.initial_state, nullptr, guard, prefs) == 0.0);

        // (c) operators > 500000 -> !is_active()
        {
            Task tbig;
            tbig.num_base_facts = 2;
            tbig.num_facts = 2;
            tbig.fact_names = {"(a)", "(b)"};
            tbig.initial_state = State(2);
            tbig.initial_state.set(0);
            tbig.goal_pos = {1};
            GroundOperator op;
            op.pos_pre = {0};
            op.add_effects = {1};
            tbig.operators.assign(500001, op);
            FDREncoder fdr_big(tbig, guard);
            CEAHeuristic cea_big(tbig, fdr_big, guard);
            REQUIRE(!cea_big.is_active());
            REQUIRE(cea_big.evaluate(tbig.initial_state, nullptr, guard, prefs) == 0.0);
        }

        // (d) D_v > 2048 -> !is_active() (synthetic H2 mutex group of size 2049)
        {
            constexpr int D = 2049;
            Task tdv;
            tdv.num_base_facts = D;
            tdv.num_facts = D;
            tdv.fact_names.reserve(D);
            H2Result h2;
            h2.computed = true;
            std::vector<int> grp;
            grp.reserve(D);
            for (int i = 0; i < D; ++i) {
                tdv.fact_names.push_back("(f" + std::to_string(i) + ")");
                grp.push_back(i);
            }
            h2.mutex_groups.push_back(std::move(grp));
            tdv.initial_state = State(D);
            tdv.initial_state.set(0);
            tdv.goal_pos = {D - 1};
            GroundOperator op;
            op.pos_pre = {0};
            op.del_effects = {0};
            op.add_effects = {D - 1};
            tdv.operators.push_back(op);

            FDREncoder fdr_dv(tdv, guard, &h2);
            REQUIRE(fdr_dv.var_domain_size(0) >= D);
            CEAHeuristic cea_dv(tdv, fdr_dv, guard);
            REQUIRE(!cea_dv.is_active());
            REQUIRE(cea_dv.evaluate(tdv.initial_state, nullptr, guard, prefs) == 0.0);
        }
    }

    // 6. Non-pruning invariant: h_cea == DEAD_END while task is genuinely solvable (h_ff finite) -> search MUST solve!
    {
        const std::string dom = R"(
(define (domain cea-incomp-solv)
  (:requirements :strips :typing)
  (:types loc)
  (:predicates (at ?l - loc) (has-key))
  (:action op1-bad
    :parameters ()
    :precondition (at l0)
    :effect (and (not (at l0)) (at l1) (not (has-key))))
  (:action op1-mid
    :parameters ()
    :precondition (at l0)
    :effect (and (not (at l0)) (at lmid)))
  (:action op1-good
    :parameters ()
    :precondition (at lmid)
    :effect (and (not (at lmid)) (at l1)))
  (:action op2
    :parameters ()
    :precondition (and (at l1) (has-key))
    :effect (and (not (at l1)) (at l2)))
)
)";
        const std::string prob = R"(
(define (problem cea-incomp-p)
  (:domain cea-incomp-solv)
  (:objects l0 lmid l1 l2 - loc)
  (:init (at l0) (has-key))
  (:goal (at l2))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        FDREncoder fdr(t, guard);
        REQUIRE(fdr.num_vars() == 2); // 1 multi-valued loc var (D=4), 1 binary key var (D=2)
        CEAHeuristic cea(t, fdr, guard);
        REQUIRE(cea.is_active());
        std::vector<std::uint64_t> packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(t.initial_state, packed.data());
        std::vector<int> prefs;
        // CEA takes 1-step op1-bad (which deletes has-key) -> DEAD_END for (at l2)
        REQUIRE(cea.evaluate(t.initial_state, packed.data(), guard, prefs) == CEAHeuristic::DEAD_END);
        // h_FF is finite and search MUST still solve via op1-mid -> op1-good -> op2!
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan == (std::vector<std::string>{"op1-mid", "op1-good", "op2"}));
    }

    std::cout << "[PASS] test_cea_heuristic_and_search_integration\n";
}

void test_v04b_cost_format_and_cea_guards() {
    // 1. format_plan_cost() exact integers (>= 1e6) & floating point / non-finite values
    REQUIRE(format_plan_cost(0.0) == "0");
    REQUIRE(format_plan_cost(-0.0) == "0");
    REQUIRE(format_plan_cost(42.0) == "42");
    REQUIRE(format_plan_cost(-42.0) == "-42");
    REQUIRE(format_plan_cost(16777217.0) == "16777217");
    REQUIRE(format_plan_cost(1000000000003.0) == "1000000000003");
    REQUIRE(format_plan_cost(12.5) == "12.5");
    REQUIRE(format_plan_cost(1.23456789012345) == "1.23456789012345");
    REQUIRE(format_plan_cost(std::numeric_limits<double>::infinity()) == "inf");

    ResourceGuard guard;

    // 2. fdr.num_vars() > 128 guard in run_gbfs: solvable 130-var task skips CEA cleanly and solves
    {
        constexpr int NV = 130;
        Task t;
        t.num_base_facts = NV;
        t.num_facts = NV;
        t.fact_names.reserve(NV);
        t.initial_state = State(NV);
        for (int i = 0; i < NV; ++i) {
            t.fact_names.push_back("(f" + std::to_string(i) + ")");
            t.goal_pos.push_back(i);
            GroundOperator op;
            op.add_effects = {i};
            t.operators.push_back(std::move(op));
        }
        FDREncoder fdr(t, guard);
        REQUIRE(fdr.num_vars() == NV);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == static_cast<std::size_t>(NV));
    }

    // 3. CEAHeuristic kMaxEvalContextInts overflow inside ensure_problem_initialized()
    //    must disable CEA cleanly (!is_active(), return 0.0, NEVER DEAD_END).
    {
        constexpr int D0 = 1600;
        constexpr int kNumBin = 20001;
        // Facts: [0..D0-1] = v0 mutex group; D0 = v1; [D0+1 .. D0+kNumBin] = binary preds
        const int v1_fact = D0;
        const int bin_base = D0 + 1;
        const int total_facts = bin_base + kNumBin;

        Task t;
        t.num_base_facts = total_facts;
        t.num_facts = total_facts;
        t.fact_names.reserve(static_cast<std::size_t>(total_facts));
        for (int i = 0; i < total_facts; ++i) {
            t.fact_names.push_back("(p" + std::to_string(i) + ")");
        }

        H2Result h2;
        h2.computed = true;
        std::vector<int> grp0;
        grp0.reserve(D0);
        for (int i = 0; i < D0; ++i) grp0.push_back(i);
        h2.mutex_groups.push_back(std::move(grp0));

        t.initial_state = State(total_facts);
        t.initial_state.set(0);
        for (int b = 0; b < kNumBin; ++b) {
            t.initial_state.set(bin_base + b);
        }
        t.goal_pos = {D0 - 1};

        // Chain v0: 0 -> 1 -> ... -> D0-2 (1598 steps)
        for (int i = 0; i < D0 - 2; ++i) {
            GroundOperator op;
            op.pos_pre = {i};
            op.del_effects = {i};
            op.add_effects = {i + 1};
            t.operators.push_back(std::move(op));
        }
        // Anchor op on v0 (0 -> 0? No, D0-3 -> D0-2 or 0 -> 1) giving v0 20,000 preds:
        // make D0-2 -> D0-1 require v1_fact AND first 20,000 binary facts,
        // and v1: 0 -> 1 require all 20,001 binary facts.
        {
            GroundOperator op_last;
            op_last.pos_pre.reserve(20002);
            op_last.pos_pre.push_back(D0 - 2);
            op_last.pos_pre.push_back(v1_fact);
            for (int b = 0; b < 20000; ++b) {
                op_last.pos_pre.push_back(bin_base + b);
            }
            op_last.del_effects = {D0 - 2};
            op_last.add_effects = {D0 - 1};
            t.operators.push_back(std::move(op_last));
        }
        {
            GroundOperator op_v1;
            op_v1.pos_pre.reserve(kNumBin);
            for (int b = 0; b < kNumBin; ++b) {
                op_v1.pos_pre.push_back(bin_base + b);
            }
            op_v1.add_effects = {v1_fact};
            t.operators.push_back(std::move(op_v1));
        }

        FDREncoder fdr(t, guard, &h2);
        CEAHeuristic cea(t, fdr, guard);
        REQUIRE(cea.is_active());

        std::vector<std::uint64_t> packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(t.initial_state, packed.data());
        std::vector<int> prefs;
        const double h = cea.evaluate(t.initial_state, packed.data(), guard, prefs);
        REQUIRE(h == 0.0);
        REQUIRE(!cea.is_active());
        REQUIRE(prefs.empty());
    }

    std::cout << "[PASS] test_v04b_cost_format_and_cea_guards\n";
}

void test_v04c_symmetric_pref_fallback() {
    ResourceGuard guard;

    // 1. Deterministic empty pref_lm with active LandmarkGraph -> symmetric fallback populates Q_LM_PREF from pref_ff
    {
        const std::string dom = R"(
(define (domain sym-fallback)
  (:requirements :strips)
  (:predicates (mid-a) (mid-b) (g))
  (:action make-a :parameters () :precondition () :effect (mid-a))
  (:action make-b :parameters () :precondition () :effect (mid-b))
  (:action finish-a :parameters () :precondition (mid-a) :effect (g))
  (:action finish-b :parameters () :precondition (mid-b) :effect (g))
)
)";
        const std::string prob = R"(
(define (problem sym-fallback-p)
  (:domain sym-fallback)
  (:init)
  (:goal (g))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        FDREncoder fdr(t, guard);
        LandmarkGraph lm(t, guard, &fdr, nullptr);
        REQUIRE(lm.is_active());
        REQUIRE(lm.num_landmarks() >= 1);

        std::vector<std::uint64_t> reached0(lm.num_words(), 0ULL);
        std::vector<int> root_pref_lm;
        int hlm0 = lm.evaluate_root(t.initial_state, reached0.data(), root_pref_lm);
        REQUIRE(hlm0 >= 1);
        REQUIRE(root_pref_lm.empty()); // only (g) is a landmark; neither finish-a nor finish-b is applicable at s0

        Heuristic h_ff(t);
        std::vector<int> root_pref_ff;
        double hff0 = h_ff.evaluate(t.initial_state, guard, root_pref_ff);
        REQUIRE(std::isfinite(hff0));
        REQUIRE(!root_pref_ff.empty()); // pref_ff has make-a / make-b, exercising empty_fallback

        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == 2);
    }

    // 2. Openstacks-like consumable-order structure with active LandmarkGraph and exact action cost
    {
        const std::string dom = R"(
(define (domain os-sym-fallback)
  (:requirements :strips :typing :action-costs)
  (:types count order)
  (:predicates
    (avail ?n - count)
    (next ?n1 ?n2 - count)
    (started ?o - order)
    (made ?o - order)
    (shipped ?o - order)
  )
  (:functions (total-cost) - number)
  (:action open-stack
    :parameters (?n1 ?n2 - count)
    :precondition (and (avail ?n1) (next ?n1 ?n2))
    :effect (and (not (avail ?n1)) (avail ?n2) (increase (total-cost) 1)))
  (:action start-order
    :parameters (?o - order ?n1 ?n2 - count)
    :precondition (and (avail ?n1) (next ?n1 ?n2))
    :effect (and (started ?o) (increase (total-cost) 0)))
  (:action make-order
    :parameters (?o - order)
    :precondition (started ?o)
    :effect (and (made ?o) (increase (total-cost) 0)))
  (:action ship-order
    :parameters (?o - order)
    :precondition (made ?o)
    :effect (and (shipped ?o) (increase (total-cost) 0)))
)
)";
        const std::string prob = R"(
(define (problem os-sym-p)
  (:domain os-sym-fallback)
  (:objects n0 n1 n2 - count o1 o2 - order)
  (:init (avail n0) (next n0 n1) (next n1 n2) (= (total-cost) 0))
  (:goal (and (shipped o1) (shipped o2)))
  (:metric minimize (total-cost))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        FDREncoder fdr(t, guard);
        LandmarkGraph lm(t, guard, &fdr, nullptr);
        REQUIRE(lm.is_active());
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() >= 6);
        REQUIRE(std::abs(res.plan_cost - 0.0) < 1e-9);
    }

    std::cout << "[PASS] test_v04c_symmetric_pref_fallback\n";
}

void test_v05_upgrade_a_lifted_invariants_and_fdr() {
    ResourceGuard guard;

    auto verify_strips_equiv = [&](const Task& task, const FDREncoder& fdr, const WorkingState& ws) {
        std::vector<std::uint64_t> cur_packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        std::vector<std::uint64_t> next_packed_ref(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        std::vector<std::uint64_t> next_packed_strips(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws, cur_packed.data());

        WorkingState task_next(task.num_facts);
        WorkingState ref_unpacked(task.num_facts);
        WorkingState strips_unpacked(task.num_facts);
        std::vector<int> scratch_fired;

        for (const auto& op : task.operators) {
            if (!task.is_applicable(op, ws)) continue;
            if (!op.cond_effects.empty()) continue;
            task.apply(op, ws, task_next, scratch_fired);
            fdr.apply_to_packed(op, ws, cur_packed.data(), next_packed_ref.data(), scratch_fired);
            fdr.apply_to_packed_strips(op, cur_packed.data(), next_packed_strips.data());
            fdr.unpack(next_packed_ref.data(), ref_unpacked);
            fdr.unpack(next_packed_strips.data(), strips_unpacked);
            for (int f = 0; f < task.num_base_facts; ++f) {
                REQUIRE(ref_unpacked.test(f) == task_next.test(f));
                REQUIRE(strips_unpacked.test(f) == task_next.test(f));
            }
            REQUIRE(fdr.is_goal_packed(next_packed_strips.data()) == task.is_goal(task_next));
        }
    };

    // 1. (either t1 t2) union types + hierarchical types + clear-like arg0 interference without h2
    {
        const std::string dom = R"(
(define (domain either-hier)
  (:requirements :strips :typing)
  (:types
    car truck - vehicle
    vehicle - movable
    depot hub - place
  )
  (:predicates
    (at ?v - (either car truck) ?p - place)
    (road ?a ?b - place)
    (inspected ?m - movable)
  )
  (:action drive
    :parameters (?v - (either car truck) ?from ?to - place)
    :precondition (and (at ?v ?from) (road ?from ?to))
    :effect (and (not (at ?v ?from)) (at ?v ?to) (inspected ?v)))
)
)";
        const std::string prob = R"(
(define (problem either-hier-p)
  (:domain either-hier)
  (:objects c1 - car t1 - truck d1 - depot h1 h2 - hub)
  (:init
    (at c1 d1) (at t1 h1)
    (road d1 h1) (road h1 h2) (road h2 d1)
  )
  (:goal (and (at c1 h2) (at t1 d1) (inspected c1) (inspected t1)))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        REQUIRE(!t.lifted_invariants.empty());

        FDREncoder fdr(t, guard, nullptr);
        int c1_d1 = find_fact(t, "(at c1 d1)");
        int c1_h1 = find_fact(t, "(at c1 h1)");
        int c1_h2 = find_fact(t, "(at c1 h2)");
        int t1_d1 = find_fact(t, "(at t1 d1)");
        int t1_h1 = find_fact(t, "(at t1 h1)");
        int t1_h2 = find_fact(t, "(at t1 h2)");
        REQUIRE(c1_d1 >= 0 && c1_h1 >= 0 && c1_h2 >= 0);
        REQUIRE(t1_d1 >= 0 && t1_h1 >= 0 && t1_h2 >= 0);

        int vc = fdr.fact_to_var(c1_d1);
        REQUIRE(fdr.fact_to_var(c1_h1) == vc);
        REQUIRE(fdr.fact_to_var(c1_h2) == vc);
        REQUIRE(fdr.var_domain_size(vc) == 3);
        REQUIRE(fdr.var_none_val(vc) == -1);

        int vt = fdr.fact_to_var(t1_d1);
        REQUIRE(vt != vc);
        REQUIRE(fdr.fact_to_var(t1_h1) == vt);
        REQUIRE(fdr.fact_to_var(t1_h2) == vt);
        REQUIRE(fdr.var_domain_size(vt) == 3);
        REQUIRE(fdr.var_none_val(vt) == -1);

        verify_strips_equiv(t, fdr, t.initial_state);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() >= 3);
    }

    // 2. 0-ary predicate in multi-predicate invariant: (handempty) + (holding ?x), without h2
    {
        const std::string dom = R"(
(define (domain bw-lifted)
  (:requirements :strips :typing)
  (:types block)
  (:predicates
    (on ?x ?y - block)
    (ontable ?x - block)
    (clear ?x - block)
    (handempty)
    (holding ?x - block)
  )
  (:action pick-up
    :parameters (?x - block)
    :precondition (and (clear ?x) (ontable ?x) (handempty))
    :effect (and (not (ontable ?x)) (not (clear ?x)) (not (handempty)) (holding ?x)))
  (:action put-down
    :parameters (?x - block)
    :precondition (holding ?x)
    :effect (and (not (holding ?x)) (clear ?x) (handempty) (ontable ?x)))
  (:action stack
    :parameters (?x ?y - block)
    :precondition (and (holding ?x) (clear ?y))
    :effect (and (not (holding ?x)) (not (clear ?y)) (clear ?x) (handempty) (on ?x ?y)))
  (:action unstack
    :parameters (?x ?y - block)
    :precondition (and (on ?x ?y) (clear ?x) (handempty))
    :effect (and (holding ?x) (clear ?y) (not (clear ?x)) (not (handempty)) (not (on ?x ?y))))
)
)";
        const std::string prob = R"(
(define (problem bw-lifted-4)
  (:domain bw-lifted)
  (:objects b1 b2 b3 b4 - block)
  (:init (ontable b1) (ontable b2) (on b3 b1) (on b4 b2) (clear b3) (clear b4) (handempty))
  (:goal (and (on b1 b2) (on b2 b3) (on b3 b4)))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        REQUIRE(!t.lifted_invariants.empty());

        // Check at least one multi-predicate invariant includes a counted_pos == -1 part (handempty)
        bool has_zero_ary_multi_part = false;
        for (const auto& inv : t.lifted_invariants) {
            if (inv.parts.size() >= 2) {
                for (const auto& part : inv.parts) {
                    if (part.counted_pos == -1) {
                        has_zero_ary_multi_part = true;
                        break;
                    }
                }
            }
        }
        REQUIRE(has_zero_ary_multi_part);

        // Verify FDREncoder collapses multi-predicate blocksworld into <= 12 SAS+ variables even without h2
        FDREncoder fdr(t, guard, nullptr);
        int f_he = find_fact(t, "(handempty)");
        int f_h1 = find_fact(t, "(holding b1)");
        REQUIRE(f_he >= 0 && f_h1 >= 0);

        // Multi-predicate lifted invariants must collapse num_vars well below num_base_facts
        REQUIRE(fdr.num_vars() <= 12);
        REQUIRE(fdr.num_vars() < t.num_base_facts);

        // Verify strips equivalence at initial state and after an unstack step
        verify_strips_equiv(t, fdr, t.initial_state);
        WorkingState ws1;
        std::vector<int> scratch;
        for (const auto& op : t.operators) {
            if (t.is_applicable(op, t.initial_state)) {
                t.apply(op, t.initial_state, ws1, scratch);
                verify_strips_equiv(t, fdr, ws1);
                break;
            }
        }

        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(!res.plan.empty());
    }

    // 2b. 0-ary (handempty) + (holding ?b) strictly largest group (5 boxes, 2 places -> size 6 vs size 3)
    {
        const std::string dom = R"(
(define (domain box-handempty)
  (:requirements :strips :typing)
  (:types box place)
  (:predicates
    (box-at ?b - box ?p - place)
    (handempty)
    (holding ?b - box)
    (clear-marker ?b - box)
  )
  (:action pick
    :parameters (?b - box ?p - place)
    :precondition (and (box-at ?b ?p) (handempty))
    :effect (and (not (box-at ?b ?p)) (not (handempty)) (holding ?b) (clear-marker ?b)))
  (:action drop
    :parameters (?b - box ?p - place)
    :precondition (holding ?b)
    :effect (and (not (holding ?b)) (handempty) (box-at ?b ?p)))
)
)";
        const std::string prob = R"(
(define (problem box-handempty-p)
  (:domain box-handempty)
  (:objects b1 b2 b3 b4 b5 - box p1 p2 - place)
  (:init (box-at b1 p1) (box-at b2 p1) (box-at b3 p1) (box-at b4 p1) (box-at b5 p1) (handempty))
  (:goal (and (box-at b1 p2) (box-at b2 p2)))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        REQUIRE(!t.lifted_invariants.empty());
        FDREncoder fdr(t, guard, nullptr);

        int f_he = find_fact(t, "(handempty)");
        int f_h1 = find_fact(t, "(holding b1)");
        int f_h2 = find_fact(t, "(holding b2)");
        int f_h3 = find_fact(t, "(holding b3)");
        int f_h4 = find_fact(t, "(holding b4)");
        int f_h5 = find_fact(t, "(holding b5)");
        REQUIRE(f_he >= 0 && f_h1 >= 0 && f_h2 >= 0 && f_h3 >= 0 && f_h4 >= 0 && f_h5 >= 0);

        int v_hand = fdr.fact_to_var(f_he);
        REQUIRE(fdr.fact_to_var(f_h1) == v_hand);
        REQUIRE(fdr.fact_to_var(f_h2) == v_hand);
        REQUIRE(fdr.fact_to_var(f_h3) == v_hand);
        REQUIRE(fdr.fact_to_var(f_h4) == v_hand);
        REQUIRE(fdr.fact_to_var(f_h5) == v_hand);
        REQUIRE(fdr.var_domain_size(v_hand) == 6);
        REQUIRE(fdr.var_none_val(v_hand) == -1);

        verify_strips_equiv(t, fdr, t.initial_state);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == 4);
    }

    // 3. Constants directly in action preconditions & effects
    {
        const std::string dom = R"(
(define (domain const-inv)
  (:requirements :strips :typing)
  (:types pkg loc)
  (:constants depot - loc)
  (:predicates
    (at ?p - pkg ?l - loc)
    (in-van ?p - pkg)
    (van-at ?l - loc)
  )
  (:action load-at-depot
    :parameters (?p - pkg)
    :precondition (and (at ?p depot) (van-at depot))
    :effect (and (not (at ?p depot)) (in-van ?p)))
  (:action unload
    :parameters (?p - pkg ?l - loc)
    :precondition (and (in-van ?p) (van-at ?l))
    :effect (and (not (in-van ?p)) (at ?p ?l)))
  (:action drive
    :parameters (?a ?b - loc)
    :precondition (van-at ?a)
    :effect (and (not (van-at ?a)) (van-at ?b)))
)
)";
        const std::string prob = R"(
(define (problem const-inv-p)
  (:domain const-inv)
  (:objects p1 p2 - pkg l1 l2 - loc)
  (:init (at p1 depot) (at p2 depot) (van-at depot))
  (:goal (and (at p1 l1) (at p2 l2)))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        REQUIRE(!t.lifted_invariants.empty());
        FDREncoder fdr(t, guard, nullptr);

        int p1_dep = find_fact(t, "(at p1 depot)");
        int p1_l1 = find_fact(t, "(at p1 l1)");
        int p1_l2 = find_fact(t, "(at p1 l2)");
        int p1_van = find_fact(t, "(in-van p1)");
        REQUIRE(p1_dep >= 0 && p1_l1 >= 0 && p1_l2 >= 0 && p1_van >= 0);

        int vp1 = fdr.fact_to_var(p1_dep);
        REQUIRE(fdr.fact_to_var(p1_l1) == vp1);
        REQUIRE(fdr.fact_to_var(p1_l2) == vp1);
        REQUIRE(fdr.fact_to_var(p1_van) == vp1);
        REQUIRE(fdr.var_none_val(vp1) == -1);

        verify_strips_equiv(t, fdr, t.initial_state);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() >= 6);
    }

    std::cout << "[PASS] test_v05_upgrade_a_lifted_invariants_and_fdr\n";
}

void test_v05_upgrade_b_rpg_bfs_and_axioms() {
    ResourceGuard guard;

    // 1. pos_pre + (or ...) extra_cond RPG-BFS re-wakeup via prop_to_complex_
    //    AND zero_pre_complex_rops_ with delayed (or ...) satisfaction
    {
        const std::string dom = R"(
(define (domain rpg-complex-wakeup)
  (:requirements :strips :disjunctive-preconditions)
  (:predicates (armed) (s0) (mid) (alt) (key-a) (key-b) (g1) (g2))
  (:action step1
    :parameters ()
    :precondition (s0)
    :effect (mid))
  (:action step2
    :parameters ()
    :precondition (mid)
    :effect (key-a))
  (:action make-alt
    :parameters ()
    :precondition (mid)
    :effect (alt))
  (:action step2-alt
    :parameters ()
    :precondition (alt)
    :effect (key-b))
  (:action finish-pos-plus-or
    :parameters ()
    :precondition (and (armed) (or (key-a) (key-b)))
    :effect (g1))
  (:action finish-zero-pos-or
    :parameters ()
    :precondition (or (key-a) (key-b))
    :effect (g2))
)
)";
        const std::string prob = R"(
(define (problem rpg-complex-p)
  (:domain rpg-complex-wakeup)
  (:init (armed) (s0))
  (:goal (and (g1) (g2)))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        REQUIRE(t.has_extra_conds());
        Heuristic h(t);
        std::vector<int> prefs;
        double val = h.evaluate(t.initial_state, guard, prefs);
        REQUIRE(std::isfinite(val));
        REQUIRE(val != Heuristic::DEAD_END);
        REQUIRE(val >= 4.0); // step1, step2, finish-pos-plus-or, finish-zero-pos-or

        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == 4);
    }

    // 2. Settle-on-pop layer isolation:
    //    Layer L+1 facts pushed into next_layer_ must NOT fire layer-L ops prematurely.
    //    op-a: s0 -> f1 (L0 -> L1)
    //    op-b: f1 -> f2 (L1 -> L2) [listed before op-shortcut]
    //    op-detour: f2 -> g (L2 -> L3) [listed before op-shortcut]
    //    op-shortcut: f1 -> g (L1 -> L2)
    //    Under proper layer isolation: f1 settles at L1; op-b pushes f2 to L2 (not settled in L1),
    //    so op-detour cannot fire in L1, and op-shortcut reaches g at L2 (h_ff == 2.0, NOT 3.0).
    {
        const std::string dom = R"(
(define (domain layer-iso)
  (:requirements :strips)
  (:predicates (s0) (f1) (f2) (g))
  (:action op-a :parameters () :precondition (s0) :effect (f1))
  (:action op-b :parameters () :precondition (f1) :effect (f2))
  (:action op-detour :parameters () :precondition (f2) :effect (g))
  (:action op-shortcut :parameters () :precondition (f1) :effect (g))
)
)";
        const std::string prob = R"(
(define (problem layer-iso-p)
  (:domain layer-iso)
  (:init (s0))
  (:goal (g))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        Heuristic h(t);
        std::vector<int> prefs;
        double val = h.evaluate(t.initial_state, guard, prefs);
        REQUIRE(val == 2.0);
    }

    // 3. 0-cost intra-layer :derived axiom propagation (multi-stratum + recursive) in Heuristic
    {
        const std::string dom = R"(
(define (domain axiom-zero-cost-rpg)
  (:requirements :strips :typing :derived-predicates)
  (:types node)
  (:predicates (start) (edge ?u ?v - node) (seed ?u - node)
               (reach ?u - node) (ready ?u - node) (done))
  (:derived (reach ?u - node) (seed ?u))
  (:derived (reach ?v - node) (exists (?u - node) (and (reach ?u) (edge ?u ?v))))
  (:derived (ready ?u - node) (reach ?u))
  (:action trigger
    :parameters ()
    :precondition (start)
    :effect (seed n0))
  (:action finish
    :parameters ()
    :precondition (ready n3)
    :effect (done))
)
)";
        const std::string prob = R"(
(define (problem axiom-zero-cost-p)
  (:domain axiom-zero-cost-rpg)
  (:objects n0 n1 n2 n3 - node)
  (:init (start) (edge n0 n1) (edge n1 n2) (edge n2 n3))
  (:goal (done))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        WorkingState ws = t.initial_state;
        t.evaluate_axioms(ws);
        Heuristic h(t);
        std::vector<int> prefs;
        double val = h.evaluate(ws, guard, prefs);
        // Only 2 real actions (trigger, finish); 4 axiom steps must propagate at 0 cost within layer!
        REQUIRE(val == 2.0);

        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == 2);
    }

    std::cout << "[PASS] test_v05_upgrade_b_rpg_bfs_and_axioms\n";
}

void test_v05_upgrade_c_derived_ce_and_lazy_search() {
    ResourceGuard guard;

    // Non-root lazy pop with conditional effects referencing BOTH positive and negative :derived predicates:
    // - At s0: base-ready = false, base-blk = true -> drv-ready = false, drv-blk = true.
    // - After enable-ready: drv-ready = true, drv-blk = true.
    // - Op fire-ce has:
    //     (when (drv-ready) (got-good))
    //     (when (not (drv-blk)) (bad-flag))
    // - If lazy pop forgot evaluate_axioms(parent_ws) after fdr.unpack(parent_packed, parent_ws),
    //   then drv-ready would be false (goal unreachable!) AND drv-blk would be false (spurious bad-flag!).
    const std::string dom = R"(
(define (domain drv-ce-lazy)
  (:requirements :strips :negative-preconditions :conditional-effects :derived-predicates)
  (:predicates
    (step0) (base-ready) (base-blk)
    (drv-ready) (drv-blk)
    (fired) (got-good) (bad-flag) (done)
  )
  (:derived (drv-ready) (base-ready))
  (:derived (drv-blk) (base-blk))
  (:action enable-ready
    :parameters ()
    :precondition (step0)
    :effect (and (not (step0)) (base-ready)))
  (:action fire-ce
    :parameters ()
    :precondition (not (fired))
    :effect (and
      (fired)
      (when (drv-ready) (got-good))
      (when (not (drv-blk)) (bad-flag))
    ))
  (:action complete
    :parameters ()
    :precondition (and (got-good) (not (bad-flag)))
    :effect (done))
)
)";
    const std::string prob = R"(
(define (problem drv-ce-lazy-p)
  (:domain drv-ce-lazy)
  (:init (step0) (base-blk))
  (:goal (and (done) (not (bad-flag))))
)
)";
    Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
    REQUIRE(t.has_axioms());
    REQUIRE(t.has_conditional_effects());

    auto res = run_gbfs(t, guard);
    REQUIRE(res.status == SearchStatus::Solved);
    REQUIRE(res.plan.size() >= 3);

    // Independently simulate returned plan with Task::evaluate_axioms + Task::apply
    WorkingState ws = t.initial_state;
    t.evaluate_axioms(ws);
    std::vector<int> scratch;
    for (const std::string& step_name : res.plan) {
        int found_op = -1;
        for (std::size_t i = 0; i < t.operators.size(); ++i) {
            if (t.op_name(static_cast<int>(i)) == step_name) {
                found_op = static_cast<int>(i);
                break;
            }
        }
        REQUIRE(found_op >= 0);
        const auto& op = t.operators[static_cast<std::size_t>(found_op)];
        REQUIRE(t.is_applicable(op, ws));
        WorkingState next_ws;
        t.apply(op, ws, next_ws, scratch);
        t.evaluate_axioms(next_ws);
        ws = std::move(next_ws);
    }
    REQUIRE(t.is_goal(ws));
    int bad_f = find_fact(t, "(bad-flag)");
    if (bad_f >= 0) {
        REQUIRE(!ws.test(bad_f));
    }

    std::cout << "[PASS] test_v05_upgrade_c_derived_ce_and_lazy_search\n";
}

void test_v05_upgrade_d_cond_effect_limit() {
    // 1. Direct ResourceGuard::check_grounding_limits contract
    {
        ResourceGuard guard(-1.0, 0, 1000000, 2000000, 100);
        REQUIRE(guard.max_ground_cond_effects() == 100);
        // Default 2-arg call (num_cond_effects = 0) must not throw
        guard.check_grounding_limits(10, 10);
        guard.check_grounding_limits(10, 10, 100);

        bool caught = false;
        std::string msg;
        try {
            guard.check_grounding_limits(10, 10, 101);
        } catch (const ResourceLimitException& e) {
            caught = true;
            msg = e.what();
        }
        REQUIRE(caught);
        REQUIRE(msg.find("grounding cond-effect limit exceeded") != std::string::npos);
    }

    // 2. Grounder throws ResourceLimitException("grounding cond-effect limit exceeded")
    //    well before fact or operator limits are reached.
    {
        const std::string dom = R"(
(define (domain ce-limit-dom)
  (:requirements :strips :typing :conditional-effects)
  (:types agent item)
  (:predicates (ready ?a - agent) (trig ?i - item) (done ?i - item) (finished))
  (:action clear-trig
    :parameters (?i - item)
    :precondition (trig ?i)
    :effect (not (trig ?i)))
  (:action fanout
    :parameters (?a - agent)
    :precondition (ready ?a)
    :effect (and
      (finished)
      (forall (?i - item) (when (trig ?i) (done ?i)))
    ))
)
)";
        std::string prob = "(define (problem ce-limit-p) (:domain ce-limit-dom)\n  (:objects ";
        for (int a = 0; a < 10; ++a) prob.append("a").append(std::to_string(a)).push_back(' ');
        prob += "- agent ";
        for (int i = 0; i < 30; ++i) prob.append("i").append(std::to_string(i)).push_back(' ');
        prob += "- item)\n  (:init ";
        for (int a = 0; a < 10; ++a) prob += "(ready a" + std::to_string(a) + ") ";
        for (int i = 0; i < 30; ++i) prob += "(trig i" + std::to_string(i) + ") ";
        prob += ")\n  (:goal (finished))\n)";

        auto d = parse_domain_str(dom);
        auto p = parse_problem_str(prob);
        validate_semantics(d, p);

        // 10 ops * 30 CEs = 300 CEs > limit 50, while facts=71 << 10000 and ops=10 << 10000
        ResourceGuard tight_ce_guard(-1.0, 0, 10000, 10000, 50);
        bool caught = false;
        std::string msg;
        try {
            (void)ground_task(d, p, tight_ce_guard);
        } catch (const ResourceLimitException& e) {
            caught = true;
            msg = e.what();
        }
        REQUIRE(caught);
        REQUIRE(msg.find("grounding cond-effect limit exceeded") != std::string::npos);
    }

    std::cout << "[PASS] test_v05_upgrade_d_cond_effect_limit\n";
}

void test_v06_upgrade_a_bucketed_h_add_and_overflow() {
    ResourceGuard guard;

    // 1. Additive supporter accuracy (h_add chooses 4-step path over 5-step equal-h_max path)
    {
        const std::string dom = R"(
(define (domain hadd-supporter)
  (:requirements :strips)
  (:predicates (s0) (p1a) (p1) (p2a) (p2) (q1a) (q1b) (q1) (q2) (g))
  (:action step-p1a :parameters () :precondition (s0) :effect (p1a))
  (:action step-p1  :parameters () :precondition (p1a) :effect (p1))
  (:action step-p2a :parameters () :precondition (s0) :effect (p2a))
  (:action step-p2  :parameters () :precondition (p2a) :effect (p2))
  (:action win-p    :parameters () :precondition (and (p1) (p2)) :effect (g))
  (:action step-q1a :parameters () :precondition (s0) :effect (q1a))
  (:action step-q1b :parameters () :precondition (q1a) :effect (q1b))
  (:action step-q1  :parameters () :precondition (q1b) :effect (q1))
  (:action win-q    :parameters () :precondition (and (q1) (q2)) :effect (g))
)
)";
        const std::string prob = R"(
(define (problem hadd-supporter-p)
  (:domain hadd-supporter)
  (:init (s0) (q2))
  (:goal (g))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        Heuristic h(t);
        REQUIRE(h.uses_h_add());
        REQUIRE(h.bucket_count() == 4096);
        REQUIRE(h.fact_cost_size() > 0);
        std::vector<int> prefs;
        const double val = h.evaluate(t.initial_state, guard, prefs);
        // h_add(p1,p2)=2+2=4 -> win-p cost 5; h_add(q1,q2)=3+0=3 -> win-q cost 4.
        // h_FF must extract win-q's 4-action relaxed plan (not win-p's 5-action plan).
        REQUIRE(val == 4.0);
        REQUIRE(prefs.size() == 1);
        REQUIRE(t.op_name(prefs[0]) == "step-q1a");
    }

    // 2. 0-cost axiom monotonic settling within current cost bucket
    {
        const std::string dom = R"(
(define (domain hadd-axiom-mono)
  (:requirements :strips :derived-predicates)
  (:predicates (s0) (m1) (m2) (m3) (k1) (k2) (d1) (d2) (done))
  (:derived (d1) (m3))
  (:derived (d1) (k2))
  (:derived (d2) (d1))
  (:action a-m1 :parameters () :precondition (s0) :effect (m1))
  (:action a-m2 :parameters () :precondition (m1) :effect (m2))
  (:action a-m3 :parameters () :precondition (m2) :effect (m3))
  (:action a-k1 :parameters () :precondition (s0) :effect (k1))
  (:action a-k2 :parameters () :precondition (k1) :effect (k2))
  (:action finish :parameters () :precondition (d2) :effect (done))
)
)";
        const std::string prob = R"(
(define (problem hadd-axiom-mono-p)
  (:domain hadd-axiom-mono)
  (:init (s0))
  (:goal (done))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        WorkingState ws = t.initial_state;
        t.evaluate_axioms(ws);
        Heuristic h(t);
        REQUIRE(h.uses_h_add());
        std::vector<int> prefs;
        const double val = h.evaluate(ws, guard, prefs);
        // k1 -> k2 (cost 2) -> d1 (0-cost axiom, cost 2) -> d2 (0-cost axiom, cost 2) -> finish (cost 3)
        REQUIRE(val == 3.0);
    }

    // 3. Overflow heap (c >= 4096)
    {
        const int chain_len = 4105;
        Task t;
        t.num_base_facts = chain_len + 2;
        t.num_facts = chain_len + 2;
        t.fact_names.resize(static_cast<std::size_t>(t.num_facts));
        for (int i = 0; i < t.num_facts; ++i) {
            t.fact_names[static_cast<std::size_t>(i)] = "f" + std::to_string(i);
        }
        t.initial_state = State(t.num_facts);
        t.initial_state.set(0);
        t.goal_pos = {chain_len};

        for (int i = 0; i < chain_len; ++i) {
            GroundOperator op;
            op.name_offset = static_cast<std::uint32_t>(t.op_name_pool.size());
            const std::string nm = "step_" + std::to_string(i);
            op.name_len = static_cast<std::uint16_t>(nm.size());
            t.op_name_pool.insert(t.op_name_pool.end(), nm.begin(), nm.end());
            op.pos_pre = {i};
            op.add_effects = {i + 1};
            t.operators.push_back(std::move(op));
        }

        Heuristic h(t);
        REQUIRE(h.uses_h_add());
        REQUIRE(h.bucket_count() == 4096);
        REQUIRE(h.fact_cost_size() == static_cast<std::size_t>(t.num_facts));

        std::vector<int> prefs;
        const double val = h.evaluate(t.initial_state, guard, prefs);
        REQUIRE(val == static_cast<double>(chain_len));
        REQUIRE(prefs.size() == 1);
        REQUIRE(prefs[0] == 0);

        // Unreachable goal above 4096 must cleanly return DEAD_END
        t.goal_pos = {chain_len + 1};
        Heuristic h_dead(t);
        const double dead_val = h_dead.evaluate(t.initial_state, guard, prefs);
        REQUIRE(dead_val == Heuristic::DEAD_END);
        REQUIRE(prefs.empty());
    }

    // 4. RPG-BFS fallback when num_props_ > 50000 (must NOT allocate bucketed h_add structures)
    {
        Task t;
        t.num_base_facts = 50005;
        t.num_facts = 50005;
        t.initial_state = State(t.num_facts);
        t.initial_state.set(0);
        t.goal_pos = {3};
        for (int i = 0; i < 3; ++i) {
            GroundOperator op;
            op.name_offset = static_cast<std::uint32_t>(t.op_name_pool.size());
            const std::string nm = "op_" + std::to_string(i);
            op.name_len = static_cast<std::uint16_t>(nm.size());
            t.op_name_pool.insert(t.op_name_pool.end(), nm.begin(), nm.end());
            op.pos_pre = {i};
            op.add_effects = {i + 1};
            t.operators.push_back(std::move(op));
        }
        Heuristic h(t);
        REQUIRE(!h.uses_h_add());
        REQUIRE(h.bucket_count() == 0);
        REQUIRE(h.fact_cost_size() == 0);
        std::vector<int> prefs;
        REQUIRE(h.evaluate(t.initial_state, guard, prefs) == 3.0);
        REQUIRE(prefs.size() == 1);
    }

    std::cout << "[PASS] test_v06_upgrade_a_bucketed_h_add_and_overflow\n";
}

void test_v06_upgrade_b_e_adaptive_search_and_tiebreak() {
    ResourceGuard guard;

    // 1. SearchNodeMeta size & g_depth default + PagedMinHeap::bytes_used()
    {
        static_assert(sizeof(SearchNodeMeta) <= 28);
        SearchNodeMeta m;
        REQUIRE(m.g_depth == 0U);

        PagedMinHeap<std::uint64_t> heap;
        REQUIRE(heap.bytes_used() == 0);
        for (std::uint64_t i = 0; i < 100; ++i) {
            heap.push(100ULL - i);
        }
        REQUIRE(heap.size() == 100);
        REQUIRE(heap.bytes_used() == 100 * sizeof(std::uint64_t));
        REQUIRE(heap.top() == 1ULL);
        heap.clear();
        REQUIRE(heap.bytes_used() == 0);
    }

    // 2. High-branching (> 48 applicable ops) triggers lazy SearchEdge path & solves cleanly
    {
        const std::string dom = R"(
(define (domain branch60)
  (:requirements :strips :typing :negative-preconditions)
  (:types item)
  (:predicates (flag ?x - item) (done))
  (:action set-flag
    :parameters (?x - item)
    :precondition (not (flag ?x))
    :effect (flag ?x))
  (:action finish
    :parameters ()
    :precondition (and (flag i0) (flag i1) (flag i2))
    :effect (done))
)
)";
        std::string prob = "(define (problem branch60-p) (:domain branch60)\n  (:objects ";
        for (int i = 0; i < 60; ++i) prob.append("i").append(std::to_string(i)).push_back(' ');
        prob += "- item)\n  (:init)\n  (:goal (done))\n)";

        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        REQUIRE(t.operators.size() == 61);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == 4);

        WorkingState ws = t.initial_state;
        std::vector<int> scratch;
        for (const auto& step : res.plan) {
            int found = -1;
            for (std::size_t oi = 0; oi < t.operators.size(); ++oi) {
                if (t.op_name(static_cast<int>(oi)) == step) {
                    found = static_cast<int>(oi);
                    break;
                }
            }
            REQUIRE(found >= 0);
            REQUIRE(t.is_applicable(t.operators[static_cast<std::size_t>(found)], ws));
            WorkingState next_ws;
            t.apply(t.operators[static_cast<std::size_t>(found)], ws, next_ws, scratch);
            ws = std::move(next_ws);
        }
        REQUIRE(t.is_goal(ws));
    }

    // 3. Eager path (<= 48 ops) with g_depth tie-breaking and action costs
    {
        const std::string dom = R"(
(define (domain grid-depth)
  (:requirements :strips :typing :action-costs)
  (:types cell)
  (:predicates (at ?c - cell) (adj ?a ?b - cell))
  (:functions (total-cost) - number)
  (:action move
    :parameters (?a ?b - cell)
    :precondition (and (at ?a) (adj ?a ?b))
    :effect (and (not (at ?a)) (at ?b) (increase (total-cost) 1)))
)
)";
        std::string prob = "(define (problem grid-depth-p) (:domain grid-depth)\n  (:objects ";
        for (int i = 0; i <= 10; ++i) prob.append("c").append(std::to_string(i)).push_back(' ');
        prob += "- cell)\n  (:init (at c0) (= (total-cost) 0)\n";
        for (int i = 0; i < 10; ++i) {
            prob += "    (adj c" + std::to_string(i) + " c" + std::to_string(i + 1) + ")\n";
            prob += "    (adj c" + std::to_string(i + 1) + " c" + std::to_string(i) + ")\n";
        }
        prob += "  )\n  (:goal (at c10))\n  (:metric minimize (total-cost))\n)";

        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() == 10);
        REQUIRE(std::abs(res.plan_cost - 10.0) < 1e-9);
    }

    std::cout << "[PASS] test_v06_upgrade_b_e_adaptive_search_and_tiebreak\n";
}

void test_v06_upgrade_c_cea_eligibility_and_ctor_budget() {
    ResourceGuard guard;

    // 70 FDR variables (64 < 70 <= 128) -> CEAHeuristic active and search succeeds
    const std::string dom = R"(
(define (domain cea70)
  (:requirements :strips :typing :negative-preconditions)
  (:types sw)
  (:predicates (on ?s - sw))
  (:action flip-on
    :parameters (?s - sw)
    :precondition (not (on ?s))
    :effect (on ?s))
)
)";
    std::string prob = "(define (problem cea70-p) (:domain cea70)\n  (:objects ";
    for (int i = 0; i < 70; ++i) prob.append("s").append(std::to_string(i)).push_back(' ');
    prob += "- sw)\n  (:init)\n  (:goal (and ";
    for (int i = 0; i < 10; ++i) prob += "(on s" + std::to_string(i) + ") ";
    prob += "))\n)";

    Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
    FDREncoder fdr(t, guard);
    REQUIRE(fdr.num_vars() == 70);

    CEAHeuristic cea(t, fdr, guard);
    REQUIRE(cea.is_active());
    std::vector<std::uint64_t> packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(t.initial_state, packed.data());
    std::vector<int> prefs;
    const double h = cea.evaluate(t.initial_state, packed.data(), guard, prefs);
    REQUIRE(std::isfinite(h));
    REQUIRE(h == 10.0);

    // Construction budget exceeded -> clean disable_and_clear()
    CEAHeuristic cea_budget_exceeded(t, fdr, guard, -1.0);
    REQUIRE(!cea_budget_exceeded.is_active());
    REQUIRE(cea_budget_exceeded.evaluate(t.initial_state, packed.data(), guard, prefs) == 0.0);

    auto res = run_gbfs(t, guard);
    REQUIRE(res.status == SearchStatus::Solved);
    REQUIRE(res.plan.size() == 10);

    std::cout << "[PASS] test_v06_upgrade_c_cea_eligibility_and_ctor_budget\n";
}

void test_v06_upgrade_d_fdr_novelty_bounds_safety() {
    ResourceGuard guard;

    // >48 applicable ops + derived predicate + plateau-safe novelty bounds
    const std::string dom = R"(
(define (domain nov-bounds)
  (:requirements :strips :typing :negative-preconditions :derived-predicates)
  (:types item)
  (:constants i0 i1 i2 i3 - item)
  (:predicates (marked ?x - item) (done) (gate-ready))
  (:derived (gate-ready)
    (and (marked i0) (marked i1) (marked i2) (marked i3)))
  (:action mark
    :parameters (?x - item)
    :precondition (not (marked ?x))
    :effect (marked ?x))
  (:action unmark
    :parameters (?x - item)
    :precondition (marked ?x)
    :effect (not (marked ?x)))
  (:action finish
    :parameters ()
    :precondition (gate-ready)
    :effect (done))
)
)";
    std::string prob = "(define (problem nov-bounds-p) (:domain nov-bounds)\n  (:objects ";
    for (int i = 4; i < 55; ++i) prob.append("i").append(std::to_string(i)).push_back(' ');
    prob += "- item)\n  (:init)\n  (:goal (and (gate-ready) (done)))\n)";

    Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
    REQUIRE(t.has_axioms());
    REQUIRE(t.operators.size() > 48);

    auto res = run_gbfs(t, guard);
    REQUIRE(res.status == SearchStatus::Solved);
    REQUIRE(res.plan.size() >= 5);

    WorkingState ws = t.initial_state;
    t.evaluate_axioms(ws);
    std::vector<int> scratch;
    for (const auto& step : res.plan) {
        int found = -1;
        for (std::size_t oi = 0; oi < t.operators.size(); ++oi) {
            if (t.op_name(static_cast<int>(oi)) == step) {
                found = static_cast<int>(oi);
                break;
            }
        }
        REQUIRE(found >= 0);
        REQUIRE(t.is_applicable(t.operators[static_cast<std::size_t>(found)], ws));
        WorkingState next_ws;
        t.apply(t.operators[static_cast<std::size_t>(found)], ws, next_ws, scratch);
        t.evaluate_axioms(next_ws);
        ws = std::move(next_ws);
    }
    REQUIRE(t.is_goal(ws));

    std::cout << "[PASS] test_v06_upgrade_d_fdr_novelty_bounds_safety\n";
}

void test_v07_state_hash_set_and_cow_lm_arena() {
    // 1. FlatStateHashSet::bytes_used() accuracy and monotonic growth across splits
    {
        const int wps = 2;
        StateArena arena(wps);
        FlatStateHashSet set(wps, 16);
        std::vector<SearchNodeMeta> metas;

        REQUIRE(set.capacity() == 16);
        REQUIRE(set.size() == 0);
        REQUIRE(set.bytes_used() == 16ULL * sizeof(std::uint32_t));

        std::size_t prev_bytes = set.bytes_used();
        for (std::uint32_t i = 0; i < 200; ++i) {
            std::uint64_t words[2] = {i + 1ULL, (i + 1ULL) * 0x9e3779b97f4a7c15ULL};
            SearchNodeMeta m;
            auto [id, inserted] = set.insert_if_absent(words, arena, m, metas);
            REQUIRE(inserted);
            REQUIRE(id == i);
            const std::size_t expected =
                (set.capacity() + set.size()) * sizeof(std::uint32_t);
            REQUIRE(set.bytes_used() == expected);
            REQUIRE(set.bytes_used() > prev_bytes);
            prev_bytes = set.bytes_used();

            // Duplicate insertion must NOT increase bytes_used()
            auto [id2, inserted2] = set.insert_if_absent(words, arena, m, metas);
            REQUIRE(!inserted2);
            REQUIRE(id2 == id);
            REQUIRE(set.bytes_used() == prev_bytes);
        }
        REQUIRE(set.capacity() > 16);
    }

    // 2. CoW LmArena + v5_lm end-to-end on > 64 landmarks (lm_words >= 2) with decoy branches
    {
        ResourceGuard guard(10.0, fixture_memory_mb(256));
        const int N = 70;
        Task t;
        t.num_base_facts = N + 10;
        t.num_facts = N + 10;
        t.fact_names.reserve(static_cast<std::size_t>(t.num_facts));
        for (int i = 0; i < N; ++i) {
            t.fact_names.push_back("(s" + std::to_string(i) + ")");
        }
        for (int d = 0; d < 10; ++d) {
            t.fact_names.push_back("(decoy" + std::to_string(d) + ")");
        }
        t.initial_state = State(t.num_facts);
        t.initial_state.set(0);
        t.goal_pos = {N - 1};

        auto push_op = [&](const std::string& nm,
                           std::vector<int> pre,
                           std::vector<int> add,
                           std::vector<int> del) {
            GroundOperator op;
            op.name_offset = static_cast<std::uint32_t>(t.op_name_pool.size());
            op.name_len = static_cast<std::uint32_t>(nm.size());
            t.op_name_pool.insert(t.op_name_pool.end(), nm.begin(), nm.end());
            op.pos_pre = std::move(pre);
            op.add_effects = std::move(add);
            op.del_effects = std::move(del);
            t.operators.push_back(std::move(op));
        };

        for (int i = 0; i < N - 1; ++i) {
            push_op("step_" + std::to_string(i), {i}, {i + 1}, {i});
        }
        for (int d = 0; d < 10; ++d) {
            push_op("toggle_on_" + std::to_string(d), {}, {N + d}, {});
            push_op("toggle_off_" + std::to_string(d), {N + d}, {}, {N + d});
        }

        FDREncoder fdr(t, guard);
        LandmarkGraph lm(t, guard, &fdr, nullptr);
        REQUIRE(lm.is_active());
        REQUIRE(lm.num_landmarks() >= N);
        REQUIRE(lm.num_words() >= 2);

        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() >= static_cast<std::size_t>(N - 1));

        WorkingState ws = t.initial_state;
        std::vector<int> scratch;
        for (const std::string& step : res.plan) {
            int found = -1;
            for (std::size_t oi = 0; oi < t.operators.size(); ++oi) {
                if (t.op_name(static_cast<int>(oi)) == step) {
                    found = static_cast<int>(oi);
                    break;
                }
            }
            REQUIRE(found >= 0);
            REQUIRE(t.is_applicable(t.operators[static_cast<std::size_t>(found)], ws));
            WorkingState next_ws;
            t.apply(t.operators[static_cast<std::size_t>(found)], ws, next_ws, scratch);
            ws = std::move(next_ws);
        }
        REQUIRE(t.is_goal(ws));
    }

    std::cout << "[PASS] test_v07_state_hash_set_and_cow_lm_arena\n";
}

void test_v07_task_symmetry() {
    ResourceGuard guard;

    auto make_op = [](Task& t,
                      const std::string& nm,
                      std::vector<int> pos_pre,
                      std::vector<int> neg_pre,
                      std::vector<int> adds,
                      std::vector<int> dels,
                      std::vector<CondEffect> ces = {},
                      double cost = 1.0) -> int {
        GroundOperator op;
        op.name_offset = static_cast<std::uint32_t>(t.op_name_pool.size());
        op.name_len = static_cast<std::uint32_t>(nm.size());
        t.op_name_pool.insert(t.op_name_pool.end(), nm.begin(), nm.end());
        op.cost = cost;
        op.pos_pre = std::move(pos_pre);
        op.neg_pre = std::move(neg_pre);
        op.add_effects = std::move(adds);
        op.del_effects = std::move(dels);
        op.cond_effects = std::move(ces);
        const int id = static_cast<int>(t.operators.size());
        t.operators.push_back(std::move(op));
        return id;
    };

    // 1. Exact symmetry detection + asymmetric goal rejection
    {
        const std::string dom = R"(
(define (domain sym-goal)
  (:requirements :strips :typing)
  (:types item)
  (:predicates (ready ?x - item) (done ?x - item))
  (:action finish
    :parameters (?x - item)
    :precondition (ready ?x)
    :effect (done ?x))
)
)";
        const std::string prob = R"(
(define (problem sym-goal-p)
  (:domain sym-goal)
  (:objects a b c d - item)
  (:init (ready a) (ready b) (ready c) (ready d))
  (:goal (done d))
)
)";
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        TaskSymmetry sym(t, guard);
        REQUIRE(sym.is_active());
        REQUIRE(sym.num_classes() == 1);
        REQUIRE(sym.classes()[0].size() == 3); // d excluded due to goal asymmetry

        // Only 2 objects where 1 is in goal -> no class of size >= 2 -> inactive
        Task t2 = ground_task(
            parse_domain_str(dom),
            parse_problem_str("(define (problem p2) (:domain sym-goal) (:objects a d - item) (:init (ready a) (ready d)) (:goal (done d)))"),
            guard);
        TaskSymmetry sym2(t2, guard);
        REQUIRE(!sym2.is_active());
    }

    // 2. -0.0 vs +0.0 normalized 0.0 cost symmetry vs distinct positive cost asymmetry
    {
        Task t_zero;
        t_zero.num_base_facts = 4;
        t_zero.num_facts = 4;
        t_zero.fact_names = {"(p a)", "(p b)", "(g a)", "(g b)"};
        t_zero.initial_state = State(4);
        t_zero.initial_state.set(0);
        t_zero.initial_state.set(1);
        t_zero.goal_pos = {2, 3};
        t_zero.has_action_costs = true;
        make_op(t_zero, "act a", {0}, {}, {2}, {}, {}, -0.0);
        make_op(t_zero, "act b", {1}, {}, {3}, {}, {}, +0.0);

        TaskSymmetry sym_zero(t_zero, guard);
        REQUIRE(sym_zero.is_active());
        REQUIRE(sym_zero.num_classes() == 1);
        REQUIRE(sym_zero.classes()[0].size() == 2);

        Task t_diff = t_zero;
        t_diff.operators[0].cost = 1.0;
        t_diff.operators[1].cost = 2.0;
        TaskSymmetry sym_diff(t_diff, guard);
        REQUIRE(!sym_diff.is_active());
    }

    // 3. Duplicate-object-in-op edge case: (on a a) and (p a b) & (q a) must NOT prune canonical ops
    {
        Task t;
        // Objects: a, b, c
        // Facts: 0..2 (on x x), 3..8 (p x y) for x!=y, 9..11 (q x), 12 (done)
        t.num_base_facts = 13;
        t.num_facts = 13;
        t.fact_names = {
            "(on a a)", "(on b b)", "(on c c)",
            "(p a b)", "(p a c)", "(p b a)", "(p b c)", "(p c a)", "(p c b)",
            "(q a)", "(q b)", "(q c)",
            "(done)"
        };
        t.initial_state = State(13);
        for (int f = 0; f < 12; ++f) t.initial_state.set(f);
        t.goal_pos = {12};

        const int op_self_a = make_op(t, "self a", {0}, {}, {12}, {});
        const int op_self_b = make_op(t, "self b", {1}, {}, {12}, {});
        const int op_self_c = make_op(t, "self c", {2}, {}, {12}, {});
        // pair ops: (p x y) & (q x) -> x appears twice (in p and in q)
        const int op_pair_ab = make_op(t, "pair a b", {3, 9}, {}, {12}, {});
        const int op_pair_ac = make_op(t, "pair a c", {4, 9}, {}, {12}, {});
        const int op_pair_ba = make_op(t, "pair b a", {5, 10}, {}, {12}, {});
        const int op_pair_bc = make_op(t, "pair b c", {6, 10}, {}, {12}, {});
        const int op_pair_ca = make_op(t, "pair c a", {7, 11}, {}, {12}, {});
        const int op_pair_cb = make_op(t, "pair c b", {8, 11}, {}, {12}, {});

        TaskSymmetry sym(t, guard);
        REQUIRE(sym.is_active());
        REQUIRE(sym.num_classes() == 1);
        REQUIRE(sym.classes()[0].size() == 3);

        // In empty working state, a, b, c all share the empty-signature bucket [a, b, c]
        WorkingState ws_empty(13);
        std::vector<int> cand = {
            op_self_a, op_self_b, op_self_c,
            op_pair_ab, op_pair_ac, op_pair_ba, op_pair_bc, op_pair_ca, op_pair_cb
        };
        std::vector<std::uint64_t> pff(t.operators.size(), 0ULL);
        std::vector<std::uint64_t> plm(t.operators.size(), 0ULL);
        std::vector<std::uint64_t> pcea(t.operators.size(), 0ULL);

        sym.prune_applicable_ops(ws_empty, cand, pff, plm, pcea, 1ULL);
        // Canonical self_a and pair_ab (and pair_ba which also has {a,b}) MUST survive;
        // non-canonical self_b, self_c, pair_ac, pair_bc, pair_ca, pair_cb MUST be pruned.
        REQUIRE(std::find(cand.begin(), cand.end(), op_self_a) != cand.end());
        REQUIRE(std::find(cand.begin(), cand.end(), op_self_b) == cand.end());
        REQUIRE(std::find(cand.begin(), cand.end(), op_self_c) == cand.end());
        REQUIRE(std::find(cand.begin(), cand.end(), op_pair_ab) != cand.end());
        REQUIRE(std::find(cand.begin(), cand.end(), op_pair_ac) == cand.end());
        REQUIRE(std::find(cand.begin(), cand.end(), op_pair_bc) == cand.end());
        REQUIRE(std::find(cand.begin(), cand.end(), op_pair_ca) == cand.end());
        REQUIRE(std::find(cand.begin(), cand.end(), op_pair_cb) == cand.end());
    }

    // 4. cond_effects asymmetry across all 4 CE vectors (pos_cond, neg_cond, adds, dels)
    for (int mode = 0; mode < 4; ++mode) {
        Task t;
        // Facts: 0=(p a), 1=(p b), 2=(tag a), 3=(tag b), 4=(done)
        t.num_base_facts = 5;
        t.num_facts = 5;
        t.fact_names = {"(p a)", "(p b)", "(tag a)", "(tag b)", "(done)"};
        t.initial_state = State(5);
        t.initial_state.set(0);
        t.initial_state.set(1);
        t.goal_pos = {4};

        CondEffect ce_a;
        if (mode == 0) ce_a.pos_cond = {2};
        else if (mode == 1) ce_a.neg_cond = {2};
        else if (mode == 2) ce_a.adds = {2};
        else ce_a.dels = {2};

        make_op(t, "act a", {0}, {}, {4}, {}, {ce_a});
        make_op(t, "act b", {1}, {}, {4}, {}, {}); // missing CE on b

        TaskSymmetry sym(t, guard);
        REQUIRE(!sym.is_active());
    }
    // Symmetric CondEffects on a and b -> active!
    {
        Task t;
        t.num_base_facts = 5;
        t.num_facts = 5;
        t.fact_names = {"(p a)", "(p b)", "(tag a)", "(tag b)", "(done)"};
        t.initial_state = State(5);
        t.initial_state.set(0);
        t.initial_state.set(1);
        t.goal_pos = {4};
        CondEffect ce_a;
        ce_a.pos_cond = {2};
        ce_a.adds = {4};
        CondEffect ce_b;
        ce_b.pos_cond = {3};
        ce_b.adds = {4};
        make_op(t, "act a", {0}, {}, {}, {}, {ce_a});
        make_op(t, "act b", {1}, {}, {}, {}, {ce_b});
        TaskSymmetry sym(t, guard);
        REQUIRE(sym.is_active());
        REQUIRE(sym.num_classes() == 1);
        REQUIRE(sym.classes()[0].size() == 2);
    }

    // 5. Duplicate (pred_id, args[]) synthetic fact names cleanly disable TaskSymmetry
    {
        Task t;
        t.num_base_facts = 3;
        t.num_facts = 3;
        t.fact_names = {"(p a)", "(p a)", "(p b)"};
        t.initial_state = State(3);
        t.goal_pos = {2};
        make_op(t, "op1", {}, {}, {0}, {});
        make_op(t, "op2", {}, {}, {1}, {});
        TaskSymmetry sym(t, guard);
        REQUIRE(!sym.is_active());
    }

    // 6. Zero-incident-fact objects in ws + preferred-op transfer (pref_ff / pref_lm / pref_cea)
    {
        Task t;
        // Objects a, b, c, d all symmetric; in ws only (mark d) is true, so a, b, c have 0 incident facts.
        // Facts: 0..3 (mark a..d), 4 (done)
        t.num_base_facts = 5;
        t.num_facts = 5;
        t.fact_names = {"(mark a)", "(mark b)", "(mark c)", "(mark d)", "(done)"};
        t.initial_state = State(5);
        t.goal_pos = {4};

        const int op_a = make_op(t, "act a", {}, {}, {0, 4}, {});
        const int op_b = make_op(t, "act b", {}, {}, {1, 4}, {});
        const int op_c = make_op(t, "act c", {}, {}, {2, 4}, {});
        const int op_d = make_op(t, "act d", {}, {}, {3, 4}, {});
        // Also touch mark facts in another symmetric operator
        make_op(t, "touch a", {0}, {}, {4}, {});
        make_op(t, "touch b", {1}, {}, {4}, {});
        make_op(t, "touch c", {2}, {}, {4}, {});
        make_op(t, "touch d", {3}, {}, {4}, {});

        TaskSymmetry sym(t, guard);
        REQUIRE(sym.is_active());
        REQUIRE(sym.num_classes() == 1);
        REQUIRE(sym.classes()[0].size() == 4);

        WorkingState ws(5);
        ws.set(3); // only d has a true incident fact; a, b, c have 0 incident true facts

        std::vector<int> cand = {op_a, op_b, op_c, op_d};
        std::vector<std::uint64_t> pff(t.operators.size(), 0ULL);
        std::vector<std::uint64_t> plm(t.operators.size(), 0ULL);
        std::vector<std::uint64_t> pcea(t.operators.size(), 0ULL);
        const std::uint64_t eid = 42ULL;
        pff[static_cast<std::size_t>(op_b)] = eid;
        plm[static_cast<std::size_t>(op_c)] = eid;
        pcea[static_cast<std::size_t>(op_b)] = eid;

        sym.prune_applicable_ops(ws, cand, pff, plm, pcea, eid);
        // Empty-signature bucket [a, b, c] keeps op_a; singleton bucket [d] keeps op_d
        REQUIRE(cand.size() == 2);
        REQUIRE(cand[0] == op_a);
        REQUIRE(cand[1] == op_d);
        // Preferred marks MUST transfer from pruned op_b / op_c onto canonical op_a
        REQUIRE(pff[static_cast<std::size_t>(op_a)] == eid);
        REQUIRE(plm[static_cast<std::size_t>(op_a)] == eid);
        REQUIRE(pcea[static_cast<std::size_t>(op_a)] == eid);

        // 2-object pair preferred-op transfer: pair(b, c) -> pair(a, b)
        Task tp;
        tp.num_base_facts = 10;
        tp.num_facts = 10;
        tp.fact_names = {
            "(r a b)", "(r a c)", "(r b a)", "(r b c)", "(r c a)", "(r c b)",
            "(m a)", "(m b)", "(m c)", "(done)"
        };
        tp.initial_state = State(10);
        tp.goal_pos = {9};
        const int p_ab = make_op(tp, "pair a b", {}, {}, {0, 9}, {});
        make_op(tp, "pair a c", {}, {}, {1, 9}, {});
        make_op(tp, "pair b a", {}, {}, {2, 9}, {});
        const int p_bc = make_op(tp, "pair b c", {}, {}, {3, 9}, {});
        make_op(tp, "pair c a", {}, {}, {4, 9}, {});
        make_op(tp, "pair c b", {}, {}, {5, 9}, {});
        make_op(tp, "tm a", {6}, {}, {9}, {});
        make_op(tp, "tm b", {7}, {}, {9}, {});
        make_op(tp, "tm c", {8}, {}, {9}, {});

        TaskSymmetry sym_pair(tp, guard);
        REQUIRE(sym_pair.is_active());
        WorkingState wsp(10); // all a, b, c have 0 true incident facts
        std::vector<int> cand_p = {p_ab, p_bc};
        std::vector<std::uint64_t> pff2(tp.operators.size(), 0ULL);
        std::vector<std::uint64_t> plm2(tp.operators.size(), 0ULL);
        std::vector<std::uint64_t> pcea2(tp.operators.size(), 0ULL);
        pff2[static_cast<std::size_t>(p_bc)] = 7ULL;
        plm2[static_cast<std::size_t>(p_bc)] = 7ULL;
        sym_pair.prune_applicable_ops(wsp, cand_p, pff2, plm2, pcea2, 7ULL);
        REQUIRE(cand_p.size() == 1);
        REQUIRE(cand_p[0] == p_ab);
        REQUIRE(pff2[static_cast<std::size_t>(p_ab)] == 7ULL);
        REQUIRE(plm2[static_cast<std::size_t>(p_ab)] == 7ULL);
    }

    // 7. has_axioms() / has_extra_conds() disables TaskSymmetry
    {
        Task t_ax;
        t_ax.num_base_facts = 2;
        t_ax.num_facts = 3;
        t_ax.fact_names = {"(p a)", "(p b)", "(drv)"};
        t_ax.initial_state = State(3);
        t_ax.goal_pos = {2};
        t_ax.strata_axioms.resize(1);
        t_ax.strata_axioms[0].push_back(Axiom{2, {0}, {}, -1});
        t_ax.stratum_is_recursive.push_back(false);
        make_op(t_ax, "a", {}, {}, {0}, {});
        make_op(t_ax, "b", {}, {}, {1}, {});
        REQUIRE(t_ax.has_axioms());
        TaskSymmetry sym_ax(t_ax, guard);
        REQUIRE(!sym_ax.is_active());

        Task t_ec;
        t_ec.num_base_facts = 3;
        t_ec.num_facts = 3;
        t_ec.fact_names = {"(p a)", "(p b)", "(done)"};
        t_ec.initial_state = State(3);
        t_ec.goal_pos = {2};
        CondNode cn_a{CondNode::Kind::Atom, 0, {}};
        CondNode cn_b{CondNode::Kind::Atom, 1, {}};
        CondNode cn_or{CondNode::Kind::Or, -1, {0, 1}};
        t_ec.cond_nodes = {cn_a, cn_b, cn_or};
        t_ec.goal_extra_cond = 2;
        make_op(t_ec, "a", {}, {}, {0, 2}, {});
        make_op(t_ec, "b", {}, {}, {1, 2}, {});
        REQUIRE(t_ec.has_extra_conds());
        TaskSymmetry sym_ec(t_ec, guard);
        REQUIRE(!sym_ec.is_active());
    }

    std::cout << "[PASS] test_v07_task_symmetry\n";
}

void test_v07_heuristic_non_replenishable() {
    ResourceGuard guard;

    auto add_op = [](Task& t,
                     const std::string& nm,
                     std::vector<int> pos_pre,
                     std::vector<int> adds,
                     std::vector<int> dels,
                     std::vector<CondEffect> ces = {}) -> int {
        GroundOperator op;
        op.name_offset = static_cast<std::uint32_t>(t.op_name_pool.size());
        op.name_len = static_cast<std::uint32_t>(nm.size());
        t.op_name_pool.insert(t.op_name_pool.end(), nm.begin(), nm.end());
        op.pos_pre = std::move(pos_pre);
        op.add_effects = std::move(adds);
        op.del_effects = std::move(dels);
        op.cond_effects = std::move(ces);
        const int id = static_cast<int>(t.operators.size());
        t.operators.push_back(std::move(op));
        return id;
    };

    // 1a. Provably unsolvable irreversible-resource shortage (1 res for 2+ dependent goals) -> sound DEAD_END (v0.16)
    {
        Task t;
        // 0: res (non-replenishable: only deleted, never added), 1: g1, 2: g2, 3: g3
        t.num_base_facts = 4;
        t.num_facts = 4;
        t.fact_names = {"(res)", "(g1)", "(g2)", "(g3)"};
        t.initial_state = State(4);
        t.initial_state.set(0);
        t.goal_pos = {1, 2};
        add_op(t, "make-g1", {0}, {1}, {0});
        add_op(t, "make-g2", {0}, {2}, {0});
        add_op(t, "make-g3", {0}, {3}, {0});

        Heuristic h2(t);
        std::vector<int> prefs;
        const double v2 = h2.evaluate(t.initial_state, guard, prefs);
        REQUIRE(v2 == Heuristic::DEAD_END);
    }

    // 1b. Soft conflict penalty (h_len + 2 * nr_conflicts) on a solvable task with slower fallback
    {
        Task t;
        // 0: res (non-replenishable), 1: g1, 2: g2, 3: g3, 4: slow1, 5: slow2, 6: slow3
        t.num_base_facts = 7;
        t.num_facts = 7;
        t.fact_names = {"(res)", "(g1)", "(g2)", "(g3)", "(slow1)", "(slow2)", "(slow3)"};
        t.initial_state = State(7);
        t.initial_state.set(0);
        t.goal_pos = {1, 2};
        add_op(t, "make-g1", {0}, {1}, {0});
        add_op(t, "make-g2", {0}, {2}, {0});
        add_op(t, "make-g3", {0}, {3}, {0});
        // Slower 2-step non-consuming alternatives so the task is solvable (not dead-end),
        // while FF still selects the 1-step consuming supporters and triggers the conflict penalty.
        add_op(t, "prep1", {}, {4}, {});
        add_op(t, "alt-g1", {4}, {1}, {});
        add_op(t, "prep2", {}, {5}, {});
        add_op(t, "alt-g2", {5}, {2}, {});
        add_op(t, "prep3", {}, {6}, {});
        add_op(t, "alt-g3", {6}, {3}, {});

        Heuristic h2(t);
        std::vector<int> prefs;
        const double v2 = h2.evaluate(t.initial_state, guard, prefs);
        REQUIRE(std::isfinite(v2));
        REQUIRE(v2 != Heuristic::DEAD_END);
        REQUIRE(v2 == 4.0); // h_len=2, nr_conflicts=1 -> 2 + 2*1 = 4

        t.goal_pos = {1, 2, 3};
        Heuristic h3(t);
        const double v3 = h3.evaluate(t.initial_state, guard, prefs);
        REQUIRE(std::isfinite(v3));
        REQUIRE(v3 == 7.0); // h_len=3, nr_conflicts=2 -> 3 + 2*2 = 7
    }

    // 2. op_id single-charging invariant: 2 triggered CEs of the same op sharing an
    //    unconditional non-replenishable delete must charge it only ONCE.
    {
        Task t;
        // 0: res (non-replenishable), 1: g1, 2: g2
        t.num_base_facts = 3;
        t.num_facts = 3;
        t.fact_names = {"(res)", "(g1)", "(g2)"};
        t.initial_state = State(3);
        t.initial_state.set(0);
        t.goal_pos = {1, 2};

        CondEffect ce0;
        ce0.adds = {1};
        CondEffect ce1;
        ce1.adds = {2};
        add_op(t, "dual-ce", {0}, {}, {0}, {ce0, ce1});

        Heuristic h(t);
        std::vector<int> prefs;
        const double val = h.evaluate(t.initial_state, guard, prefs);
        REQUIRE(val == 1.0); // 1 op, 0 self-conflicts (must NOT be 1 + 2 = 3!)
    }

    // 3. push_rop duplicate-merge intersection: identical (pre, adds) where only one
    //    deletes a non-replenishable fact -> intersection yields empty nr_del (no false conflict)
    {
        Task t;
        // 0: s0, 1: res (non-replenishable), 2: g1, 3: g2
        t.num_base_facts = 4;
        t.num_facts = 4;
        t.fact_names = {"(s0)", "(res)", "(g1)", "(g2)"};
        t.initial_state = State(4);
        t.initial_state.set(0);
        t.initial_state.set(1);
        t.goal_pos = {2, 3};

        // Registered unsafe first, safe second: both have pre={s0}, adds={g1}
        CondEffect ce_unsafe;
        ce_unsafe.adds = {2};
        ce_unsafe.dels = {1};
        add_op(t, "op-unsafe", {0}, {}, {}, {ce_unsafe});

        CondEffect ce_safe;
        ce_safe.adds = {2};
        add_op(t, "op-safe", {0}, {}, {}, {ce_safe});

        add_op(t, "op-g2", {1}, {3}, {1});

        Heuristic h(t);
        std::vector<int> prefs;
        const double val = h.evaluate(t.initial_state, guard, prefs);
        REQUIRE(val == 2.0); // h_len=2, nr_conflicts=0
    }

    // 4. fire_rop_h_add guard (fact_cost_ > 0 && best_supporter_ >= 0):
    //    0-cost axiom over an already-true derived fact must not crash or corrupt best_supporter_
    {
        Task t;
        // 0: a, 1: g, 2: drv (derived)
        t.num_base_facts = 2;
        t.num_facts = 3;
        t.fact_names = {"(a)", "(g)", "(drv)"};
        t.strata_axioms.resize(1);
        t.strata_axioms[0].push_back(Axiom{2, {0}, {}, -1}); // drv <- a
        t.strata_axioms[0].push_back(Axiom{2, {}, {}, -1});  // 0-pre 0-cost axiom drv <- true
        t.stratum_is_recursive.push_back(false);
        t.initial_state = State(3);
        t.initial_state.set(0);
        t.goal_pos = {1};
        add_op(t, "finish", {2}, {1}, {});

        WorkingState ws = t.initial_state;
        t.evaluate_axioms(ws);
        REQUIRE(ws.test(2));

        Heuristic h(t);
        REQUIRE(h.uses_h_add());
        std::vector<int> prefs;
        const double val = h.evaluate(ws, guard, prefs);
        REQUIRE(val == 1.0);
        REQUIRE(prefs.size() == 1);
    }

    // 5. Scarcity tie-breaking in BOTH h_add (small) and RPG-BFS (num_facts > 25000)
    for (int num_facts : {10, 25005}) {
        Task t;
        // 0: s0, 1: r_scarce, 2: r_free, 3: g, 4: dummy
        t.num_base_facts = num_facts;
        t.num_facts = num_facts;
        t.fact_names.resize(static_cast<std::size_t>(num_facts));
        for (int i = 0; i < num_facts; ++i) {
            t.fact_names[static_cast<std::size_t>(i)] = "(f" + std::to_string(i) + ")";
        }
        t.initial_state = State(num_facts);
        t.initial_state.set(0);
        t.initial_state.set(1);
        t.initial_state.set(2);
        t.goal_pos = {3};

        // op_scarce registered FIRST: deletes r_scarce (which is also deleted by op_dummy -> scarcity=2)
        const int op_scarce = add_op(t, "op-scarce", {0, 1}, {3}, {1});
        // op_abundant registered SECOND: deletes r_free (scarcity=1) -> strictly lower scarcity!
        const int op_abundant = add_op(t, "op-abundant", {0, 2}, {3}, {2});
        add_op(t, "op-dummy", {1}, {4}, {1});
        (void)op_scarce;

        Heuristic h(t);
        REQUIRE(h.uses_h_add() == (num_facts <= 25000));
        std::vector<int> prefs;
        const double val = h.evaluate(t.initial_state, guard, prefs);
        REQUIRE(val == 1.0);
        REQUIRE(prefs.size() == 1);
        REQUIRE(prefs[0] == op_abundant);
    }

    std::cout << "[PASS] test_v07_heuristic_non_replenishable\n";
}

void test_v07_search_symmetry_cow_high_mem_cea() {
    // 1. Symmetric + non-replenishable childsnack-style task end-to-end
    {
        const std::string dom = R"(
(define (domain childsnack-mini)
  (:requirements :strips :typing :negative-preconditions)
  (:types child bread content sandwich tray place)
  (:constants kitchen - place)
  (:predicates
    (at_kitchen_bread ?b - bread)
    (at_kitchen_content ?c - content)
    (at_kitchen_sandwich ?s - sandwich)
    (no_gluten_bread ?b - bread)
    (no_gluten_content ?c - content)
    (ontray ?s - sandwich ?t - tray)
    (no_gluten_sandwich ?s - sandwich)
    (allergic_gluten ?c - child)
    (not_allergic_gluten ?c - child)
    (served ?c - child)
    (waiting ?c - child ?p - place)
    (at ?t - tray ?p - place)
    (notexist ?s - sandwich)
  )
  (:action make_sandwich_no_gluten
    :parameters (?s - sandwich ?b - bread ?c - content)
    :precondition (and (at_kitchen_bread ?b) (at_kitchen_content ?c)
                       (no_gluten_bread ?b) (no_gluten_content ?c) (notexist ?s))
    :effect (and (not (at_kitchen_bread ?b)) (not (at_kitchen_content ?c))
                 (at_kitchen_sandwich ?s) (no_gluten_sandwich ?s) (not (notexist ?s))))
  (:action make_sandwich
    :parameters (?s - sandwich ?b - bread ?c - content)
    :precondition (and (at_kitchen_bread ?b) (at_kitchen_content ?c) (notexist ?s))
    :effect (and (not (at_kitchen_bread ?b)) (not (at_kitchen_content ?c))
                 (at_kitchen_sandwich ?s) (not (notexist ?s))))
  (:action put_on_tray
    :parameters (?s - sandwich ?t - tray)
    :precondition (and (at_kitchen_sandwich ?s) (at ?t kitchen))
    :effect (and (not (at_kitchen_sandwich ?s)) (ontray ?s ?t)))
  (:action serve_sandwich_no_gluten
    :parameters (?s - sandwich ?c - child ?t - tray ?p - place)
    :precondition (and (allergic_gluten ?c) (ontray ?s ?t) (waiting ?c ?p)
                       (no_gluten_sandwich ?s) (at ?t ?p))
    :effect (and (not (ontray ?s ?t)) (served ?c)))
  (:action serve_sandwich
    :parameters (?s - sandwich ?c - child ?t - tray ?p - place)
    :precondition (and (not_allergic_gluten ?c) (waiting ?c ?p)
                       (ontray ?s ?t) (at ?t ?p))
    :effect (and (not (ontray ?s ?t)) (served ?c)))
  (:action move_tray
    :parameters (?t - tray ?p1 ?p2 - place)
    :precondition (at ?t ?p1)
    :effect (and (not (at ?t ?p1)) (at ?t ?p2)))
)
)";
        const std::string prob = R"(
(define (problem cs-mini-p)
  (:domain childsnack-mini)
  (:objects
    ch1 ch2 ch3 ch4 - child
    b1 b2 b3 b4 b5 - bread
    c1 c2 c3 c4 c5 - content
    s1 s2 s3 s4 s5 - sandwich
    tr1 tr2 - tray
    t1 t2 - place
  )
  (:init
    (at tr1 kitchen) (at tr2 kitchen)
    (at_kitchen_bread b1) (at_kitchen_bread b2) (at_kitchen_bread b3)
    (at_kitchen_bread b4) (at_kitchen_bread b5)
    (at_kitchen_content c1) (at_kitchen_content c2) (at_kitchen_content c3)
    (at_kitchen_content c4) (at_kitchen_content c5)
    (no_gluten_bread b1) (no_gluten_bread b2) (no_gluten_bread b3)
    (no_gluten_content c1) (no_gluten_content c2) (no_gluten_content c3)
    (notexist s1) (notexist s2) (notexist s3) (notexist s4) (notexist s5)
    (allergic_gluten ch1) (allergic_gluten ch2) (allergic_gluten ch3)
    (not_allergic_gluten ch4)
    (waiting ch1 t1) (waiting ch2 t2) (waiting ch3 t1) (waiting ch4 t2)
  )
  (:goal (and (served ch1) (served ch2) (served ch3) (served ch4)))
)
)";
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        TaskSymmetry sym(t, guard);
        REQUIRE(sym.is_active());
        REQUIRE(sym.num_classes() >= 3); // sandwiches, no-gluten breads/contents, trays

        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(!res.plan.empty());

        WorkingState ws = t.initial_state;
        std::vector<int> scratch;
        for (const std::string& step : res.plan) {
            int found = -1;
            for (std::size_t oi = 0; oi < t.operators.size(); ++oi) {
                if (t.op_name(static_cast<int>(oi)) == step) {
                    found = static_cast<int>(oi);
                    break;
                }
            }
            REQUIRE(found >= 0);
            REQUIRE(t.is_applicable(t.operators[static_cast<std::size_t>(found)], ws));
            WorkingState next_ws;
            t.apply(t.operators[static_cast<std::size_t>(found)], ws, next_ws, scratch);
            ws = std::move(next_ws);
        }
        REQUIRE(t.is_goal(ws));
    }

    // 2. high_mem_mode / low memory budget completeness:
    //    must either solve cleanly or return ResourceLimit (NEVER false Unsolvable)
    {
        const std::string dom = R"(
(define (domain tight-mem)
  (:requirements :strips :typing :negative-preconditions)
  (:types item)
  (:predicates (on ?x - item) (done))
  (:action flip :parameters (?x - item) :precondition (not (on ?x)) :effect (on ?x))
  (:action finish :parameters () :precondition (and (on x0) (on x1) (on x2)) :effect (done))
)
)";
        std::string prob = "(define (problem tight-mem-p) (:domain tight-mem)\n  (:objects ";
        for (int i = 0; i < 40; ++i) prob.append("x").append(std::to_string(i)).push_back(' ');
        prob += "- item)\n  (:init)\n  (:goal (done))\n)";

        ResourceGuard probe_guard;
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), probe_guard);

        const std::size_t rss_mb = probe_guard.current_rss_bytes() / (1024ULL * 1024ULL);
        const std::size_t vsize_mb = probe_guard.current_vsize_bytes() / (1024ULL * 1024ULL);
        const std::size_t cur_mb = std::max(rss_mb, vsize_mb);
        // Set memory limit around ~1.25x current process footprint so >70% RSS triggers
        // high_mem_mode without exceeding the 90% hard ResourceGuard cutoff immediately.
        const std::size_t tight_mb = std::max<std::size_t>(2, (cur_mb * 100ULL) / 80ULL + 2ULL);

        ResourceGuard tight_guard(5.0, tight_mb);
        SearchResult res;
        try {
            res = run_gbfs(t, tight_guard);
        } catch (const ResourceLimitException&) {
            res.status = SearchStatus::ResourceLimit;
        }
        REQUIRE(res.status != SearchStatus::Unsolvable);
        REQUIRE(res.status == SearchStatus::Solved || res.status == SearchStatus::ResourceLimit);

        // Also verify 1 MiB guard either solves fast or returns ResourceLimit (never Unsolvable)
        ResourceGuard tiny_guard(5.0, 1);
        SearchStatus tiny_status = SearchStatus::Unsolvable;
        try {
            tiny_status = run_gbfs(t, tiny_guard).status;
        } catch (const ResourceLimitException&) {
            tiny_status = SearchStatus::ResourceLimit;
        }
        REQUIRE(tiny_status == SearchStatus::Solved || tiny_status == SearchStatus::ResourceLimit);

        // And with >256 ticks / forced check under 1 MiB, ResourceGuard throws ResourceLimitException
        bool tiny_threw = false;
        try {
            tiny_guard.check_periodic(true, true);
        } catch (const ResourceLimitException&) {
            tiny_threw = true;
        }
        REQUIRE(tiny_threw);
    }

    // 3. CEA stagnation / watchdog behavior on task triggering CEA (<= 128 vars)
    //    Construct a solvable 40-var problem where CEA is blind on a 12-bit combination lock /
    //    high-branching plateau (> 4096 expansions while h_FF/h_LM progress) or active CEA search.
    {
        const std::string dom = R"(
(define (domain cea-watchdog)
  (:requirements :strips :typing :negative-preconditions)
  (:types bit stage)
  (:constants s0 s1 s2 s3 s4 s5 - stage)
  (:predicates
    (at-stage ?s - stage)
    (next-stage ?a ?b - stage)
    (set-bit ?b - bit)
    (done)
  )
  (:action toggle-on
    :parameters (?b - bit)
    :precondition (not (set-bit ?b))
    :effect (set-bit ?b))
  (:action toggle-off
    :parameters (?b - bit)
    :precondition (set-bit ?b)
    :effect (not (set-bit ?b)))
  (:action advance
    :parameters (?a ?b - stage)
    :precondition (and (at-stage ?a) (next-stage ?a ?b) (set-bit b0) (set-bit b1))
    :effect (and (not (at-stage ?a)) (at-stage ?b)))
  (:action finish
    :parameters ()
    :precondition (at-stage s5)
    :effect (done))
)
)";
        std::string prob = "(define (problem cea-watchdog-p) (:domain cea-watchdog)\n  (:objects ";
        for (int i = 0; i < 32; ++i) prob.append("b").append(std::to_string(i)).push_back(' ');
        prob += "- bit)\n  (:init (at-stage s0) (next-stage s0 s1) (next-stage s1 s2) "
                "(next-stage s2 s3) (next-stage s3 s4) (next-stage s4 s5))\n"
                "  (:goal (done))\n)";

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task t = ground_task(parse_domain_str(dom), parse_problem_str(prob), guard);
        FDREncoder fdr(t, guard);
        REQUIRE(fdr.num_vars() > 0 && fdr.num_vars() <= 128);
        CEAHeuristic cea(t, fdr, guard);
        REQUIRE(cea.is_active());

        auto res = run_gbfs(t, guard);
        REQUIRE(res.status == SearchStatus::Solved);
        REQUIRE(res.plan.size() >= 6);
    }

    std::cout << "[PASS] test_v07_search_symmetry_cow_high_mem_cea\n";
}

void test_restart_policy() {
    // The first ten seconds were spent grounding. Progress postpones a
    // restart, but memory pressure can force it while time remains.
    RestartPolicy policy(SearchPhase::Default, 10, 60, true);
    REQUIRE(!policy.should_restart(14, false));
    REQUIRE(policy.should_restart(15, false));
    policy.progress(14);
    REQUIRE(!policy.should_restart(18, false));
    REQUIRE(policy.should_restart(18, true));
    REQUIRE(policy.should_restart(19, false));
    REQUIRE(!policy.should_restart(56, true));
    RestartPolicy second(SearchPhase::FactNovelty, 20, 60, true);
    REQUIRE(!second.should_restart(27, false));
    REQUIRE(second.should_restart(28, false));
    REQUIRE(!RestartPolicy(SearchPhase::Layered, 0, 60, true).should_restart(40, true));
    REQUIRE(!RestartPolicy(SearchPhase::Default, 0, -1, true).enabled());
    REQUIRE(!RestartPolicy(SearchPhase::Default, 0, 1, true).enabled());
    REQUIRE(!RestartPolicy(SearchPhase::Default, 0, 60, false).enabled());

    ResourceGuard guard(10, fixture_memory_mb(512));
    Task task = ground_task(parse_domain_str(R"(
(define (domain layers)
  (:requirements :strips)
  (:predicates (root) (mid) (goal))
  (:action a :parameters () :precondition (root) :effect (mid))
  (:action b :parameters () :precondition (mid) :effect (goal)))
)"), parse_problem_str(R"(
(define (problem chain) (:domain layers) (:init (root)) (:goal (goal)))
)"), guard);
    Heuristic standard(task);
    Heuristic layered(task, true);
    REQUIRE(standard.uses_h_add());
    REQUIRE(!layered.uses_h_add());
    std::vector<int> prefs;
    REQUIRE(layered.evaluate(task.initial_state, guard, prefs) == 2);
    auto result = run_gbfs(task, guard, false);
    REQUIRE(result.status == SearchStatus::Solved);
    REQUIRE(result.restarts == 0);
    REQUIRE(result.plan.size() == 2);
    std::cout << "[PASS] test_restart_policy\n";
}

} // namespace

int main() {
    test_restart_policy();
    test_parser_and_semantics();
    test_state_clear_range_and_evaluate_axioms();
    test_grounder_nnf_and_derived_validation();
    test_fdr_encoder_and_state_arena();
    test_heuristic_and_landmarks();
    test_end_to_end_gbfs();
    test_grounder_ce_reachability_and_compaction();
    test_h2_mutexes();
    test_fdr_v03_upgrades();
    test_successor_generator_equivalence();
    test_heuristic_v03_invariants();
    test_landmarks_v03_invariants();
    test_h2_forward_only_mutex_soundness_and_mem_guards();
    test_v04_chunked_storage_and_hash_set();
    test_cea_heuristic_and_search_integration();
    test_v04b_cost_format_and_cea_guards();
    test_v04c_symmetric_pref_fallback();
    test_v05_upgrade_a_lifted_invariants_and_fdr();
    test_v05_upgrade_b_rpg_bfs_and_axioms();
    test_v05_upgrade_c_derived_ce_and_lazy_search();
    test_v05_upgrade_d_cond_effect_limit();
    test_v06_upgrade_a_bucketed_h_add_and_overflow();
    test_v06_upgrade_b_e_adaptive_search_and_tiebreak();
    test_v06_upgrade_c_cea_eligibility_and_ctor_budget();
    test_v06_upgrade_d_fdr_novelty_bounds_safety();
    test_v07_state_hash_set_and_cow_lm_arena();
    test_v07_task_symmetry();
    test_v07_heuristic_non_replenishable();
    test_v07_search_symmetry_cow_high_mem_cea();
    std::cout << "All C++ unit tests passed!\n";
    return 0;
}
