#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "task.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iostream>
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

std::string obj_list(const char* pref, int count) {
    std::string s;
    for (int i = 0; i < count; ++i) {
        s.append(pref);
        s.append(std::to_string(i));
        s.push_back(' ');
    }
    return s;
}

bool simulate_plan_on_task(const Task& task, const std::vector<std::string>& plan) {
    std::unordered_map<std::string, std::vector<int>> by_name;
    by_name.reserve(task.operators.size() * 2ULL + 16ULL);
    for (int i = 0; i < static_cast<int>(task.operators.size()); ++i) {
        by_name[std::string(task.op_name(i))].push_back(i);
    }
    WorkingState ws = task.initial_state;
    if (task.has_axioms()) task.evaluate_axioms(ws);
    std::vector<int> scratch_fired;
    for (const auto& step : plan) {
        auto it = by_name.find(step);
        if (it == by_name.end()) return false;
        int chosen = -1;
        for (int oid : it->second) {
            if (task.is_applicable(task.operators[static_cast<std::size_t>(oid)], ws)) {
                chosen = oid;
                break;
            }
        }
        if (chosen < 0) return false;
        WorkingState nxt;
        task.apply(task.operators[static_cast<std::size_t>(chosen)], ws, nxt, scratch_fired);
        if (task.has_axioms()) task.evaluate_axioms(nxt);
        ws = std::move(nxt);
    }
    return task.is_goal(ws);
}

// ============================================================================
// 1. Irreflexive Static Binary Predicate Disjointness (+ Reflexive Guard)
// ============================================================================
void test_irreflexive_static_split_and_reflexive_guard() {
    const std::string dom_str = R"(
        (define (domain irref-transfer-v28)
          (:requirements :strips :typing)
          (:types loc fuel)
          (:predicates
            (has-fuel ?l - loc ?f - fuel)
            (fnext ?f1 ?f2 - fuel)
            (diff-loc ?l1 ?l2 - loc))
          (:action donate
            :parameters (?l1 ?l2 - loc ?f11 ?f12 ?f13 ?f21 ?f22 - fuel)
            :precondition (and (diff-loc ?l1 ?l2)
                               (has-fuel ?l1 ?f11)
                               (fnext ?f12 ?f11)
                               (fnext ?f13 ?f12)
                               (has-fuel ?l2 ?f21)
                               (fnext ?f21 ?f22))
            :effect (and (not (has-fuel ?l1 ?f11))
                         (has-fuel ?l1 ?f12)
                         (not (has-fuel ?l2 ?f21))
                         (has-fuel ?l2 ?f22))))
    )";

    // 1a. Irreflexive static `diff-loc` with 38 locs x 24 fuels => unsplit ~ 38*37*22*23 ~ 711k ops.
    auto make_problem = [&](bool add_diagonal) -> std::string {
        const int nloc = 38;
        const int nfuel = 24;
        std::string p = "(define (problem p-irref) (:domain irref-transfer-v28)\n  (:objects ";
        p.append(obj_list("l", nloc));
        p.append("- loc\n            ");
        p.append(obj_list("f", nfuel));
        p.append("- fuel)\n  (:init\n");
        for (int i = 0; i + 1 < nfuel; ++i) {
            p.append("    (fnext f" + std::to_string(i) + " f" + std::to_string(i + 1) + ")\n");
        }
        for (int i = 0; i < nloc; ++i) {
            for (int j = 0; j < nloc; ++j) {
                if (i != j) {
                    p.append("    (diff-loc l" + std::to_string(i) + " l" + std::to_string(j) + ")\n");
                }
            }
        }
        if (add_diagonal) {
            p.append("    (diff-loc l0 l0)\n");
        }
        p.append("    (has-fuel l0 f4)\n");
        for (int i = 1; i < nloc; ++i) {
            p.append("    (has-fuel l" + std::to_string(i) + " f1)\n");
        }
        p.append("  )\n  (:goal (and (has-fuel l1 f2) (has-fuel l2 f2)))\n)\n");
        return p;
    };

    const DomainAST dom = parse_domain_str(dom_str);
    const ProblemAST prob_irref = parse_problem_str(make_problem(false));

    // With v28_split_ground=true: splits `donate` dramatically (< 25k ops) and desugars cleanly!
    {
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(2048));
        SplitActionPlanMap smap;
        Task t_v28 = ground_task(dom, prob_irref, guard, true, false, true, true, true, true,
                                 &smap, true, true);
        REQ(smap.active(), "v28 must split donate via irreflexive static diff-loc");
        REQ(t_v28.operators.size() < 50000ULL,
            "v28 irreflexive split must collapse ~339k ops well below 50k");

        auto sr = run_gbfs(t_v28, guard);
        REQ(sr.status == SearchStatus::Solved, "split irref-transfer task must solve");
        std::vector<std::string> concrete_plan = sr.plan;
        REQ(desugar_split_plan(smap, concrete_plan), "desugar_split_plan must succeed");
        REQ(concrete_plan.size() >= 2ULL, "desugared plan must be non-empty");

        // Verify desugared concrete plan on unsplit original task.
        SplitActionPlanMap no_smap;
        Task t_orig = ground_task(dom, prob_irref, guard, true, false, true, true, true, true,
                                  &no_smap, true, false);
        REQ(!no_smap.active(), "v28_split_ground=false must not split donate");
        REQ(t_orig.operators.size() > 250000ULL, "unsplit donate must exceed 250k ops");
        REQ(simulate_plan_on_task(t_orig, concrete_plan),
            "desugared concrete plan must be 100% valid on unsplit task");
    }

    // 1b. Soundness guard: if (diff-loc l0 l0) is in :init, diff-loc is NOT irreflexive -> MUST NOT split!
    {
        const ProblemAST prob_ref = parse_problem_str(make_problem(true));
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(2048));
        SplitActionPlanMap smap;
        Task t_ref = ground_task(dom, prob_ref, guard, true, false, true, true, true, true,
                                 &smap, true, true);
        REQ(!smap.active(), "reflexive static binary predicate must NEVER trigger irreflexive split");
    }
    std::cout << "[PASS] test_irreflexive_static_split_and_reflexive_guard\n";
}

// ============================================================================
// 2. Asymmetric Static Binary 2-Hop Disjointness (+ 2-Cycle Soundness Guard)
// ============================================================================
void test_asymmetric_2hop_disjointness_and_cycle_guard() {
    const std::string dom_str = R"(
        (define (domain asym-shift-v28)
          (:requirements :strips :typing)
          (:types card pos)
          (:predicates
            (next ?p1 ?p2 - pos)
            (card-at ?c - card ?x ?y - pos)
            (cursor ?c - card)
            (shifted ?c - card)
            (setup-ok))
          (:action seed-card
            :parameters (?c - card ?x ?y - pos)
            :precondition (setup-ok)
            :effect (and (card-at ?c ?x ?y) (cursor ?c)))
          (:action shift-card
            :parameters (?cm - card ?x ?y - pos ?cnext - card ?nextx ?prevx - pos)
            :precondition (and (cursor ?cm)
                               (card-at ?cm ?x ?y)
                               (card-at ?cnext ?nextx ?y)
                               (next ?x ?prevx)
                               (next ?nextx ?x))
            :effect (and (not (card-at ?cm ?x ?y))
                         (card-at ?cm ?prevx ?y)
                         (not (cursor ?cm))
                         (cursor ?cnext)
                         (shifted ?cm))))
    )";

    auto make_problem = [&](bool add_2cycle) -> std::string {
        // 8 positions x 8 positions x 122 cards -> shift-card unsplit = 122*122*6*8 = 714,432 ops!
        const int npos = 8;
        const int ncards = 122;
        std::string p = "(define (problem p-asym) (:domain asym-shift-v28)\n  (:objects ";
        p.append(obj_list("c", ncards));
        p.append("- card\n            ");
        p.append(obj_list("p", npos));
        p.append("- pos)\n  (:init\n    (setup-ok)\n");
        for (int i = 0; i + 1 < npos; ++i) {
            p.append("    (next p" + std::to_string(i + 1) + " p" + std::to_string(i) + ")\n");
        }
        if (add_2cycle) {
            // Make `next` irreflexive yet NOT asymmetric (2-cycle p0 <-> p1)!
            p.append("    (next p0 p1)\n");
        }
        p.append("    (card-at c8 p1 p0) (card-at c16 p2 p0) (cursor c8)\n");
        p.append("  )\n  (:goal (and (card-at c8 p0 p0) (cursor c16) (shifted c8)))\n)\n");
        return p;
    };

    const DomainAST dom = parse_domain_str(dom_str);

    // 2a. Strict chain (asymmetric): splits shift-card on I={?x, ?y} via 2-hop next(?nextx,?x)&next(?x,?prevx) => ?nextx != ?prevx!
    {
        const ProblemAST prob_asym = parse_problem_str(make_problem(false));
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(2048));
        SplitActionPlanMap smap;
        Task t_v28 = ground_task(dom, prob_asym, guard, true, false, true, true, true, true,
                                 &smap, true, true);
        REQ(smap.active(), "asymmetric 2-hop static predicate must enable shift-card split");
        REQ(t_v28.operators.size() < 30000ULL,
            "shift-card split must reduce ~290k ops well below 30k");

        auto sr = run_gbfs(t_v28, guard);
        REQ(sr.status == SearchStatus::Solved, "split asym-shift task must solve");
        std::vector<std::string> concrete = sr.plan;
        REQ(desugar_split_plan(smap, concrete), "desugar_split_plan must succeed on asym-shift");

        SplitActionPlanMap no_smap;
        Task t_orig = ground_task(dom, prob_asym, guard, true, false, true, true, true, true,
                                  &no_smap, true, false);
        REQ(!no_smap.active(), "v28_split_ground=false must not split shift-card");
        REQ(simulate_plan_on_task(t_orig, concrete),
            "desugared asym-shift plan must be 100% valid on unsplit task");
    }

    // 2b. Soundness guard: 2-cycle (next p0 p1) & (next p1 p0) breaks asymmetry -> MUST NOT split!
    {
        const ProblemAST prob_cyc = parse_problem_str(make_problem(true));
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(2048));
        SplitActionPlanMap smap;
        Task t_cyc = ground_task(dom, prob_cyc, guard, true, false, true, true, true, true,
                                 &smap, true, true);
        REQ(!smap.active(), "2-cycle static binary predicate must NEVER trigger 2-hop asymmetric split");
    }
    std::cout << "[PASS] test_asymmetric_2hop_disjointness_and_cycle_guard\n";
}

// ============================================================================
// 3. Sub-1M Selective Splitting & 0-Var / Disguised-0-Var Separator Guard
// ============================================================================
void test_sub1m_selective_split_and_0sep_guard() {
    // 3a. Disconnected carrier + clock schema in (200k, 1M) ops (trucks-drive pattern):
    //     MUST NOT split below 1M (neither via I={} nor via a disguised 1-var I={?t}).
    {
        const std::string dom_str = R"(
            (define (domain carrier-clock-v28)
              (:requirements :strips :typing)
              (:types truck loc tm)
              (:predicates
                (at ?t - truck ?l - loc)
                (conn ?l1 ?l2 - loc)
                (time-now ?tm - tm)
                (tnext ?t1 ?t2 - tm))
              (:action drive
                :parameters (?t - truck ?from ?to - loc ?t1 ?t2 - tm)
                :precondition (and (at ?t ?from) (conn ?from ?to) (time-now ?t1) (tnext ?t1 ?t2))
                :effect (and (not (at ?t ?from)) (at ?t ?to) (not (time-now ?t1)) (time-now ?t2))))
        )";
        // 7 trucks x 20*19 edges x 265 time transitions = 704,900 ops (in (650k, 1M)!).
        std::string p = "(define (problem p-cc) (:domain carrier-clock-v28)\n  (:objects ";
        p.append(obj_list("tr", 7) + "- truck\n            ");
        p.append(obj_list("l", 20) + "- loc\n            ");
        p.append(obj_list("t", 266) + "- tm)\n  (:init\n");
        for (int i = 0; i < 20; ++i) {
            for (int j = 0; j < 20; ++j) {
                if (i != j) p.append("    (conn l" + std::to_string(i) + " l" + std::to_string(j) + ")\n");
            }
        }
        for (int i = 0; i < 265; ++i) {
            p.append("    (tnext t" + std::to_string(i) + " t" + std::to_string(i + 1) + ")\n");
        }
        p.append("    (at tr0 l0) (at tr1 l1) (at tr2 l2) (at tr3 l3) (at tr4 l4) (at tr5 l5) (at tr6 l6) (time-now t0)\n");
        p.append("  )\n  (:goal (at tr0 l5))\n)\n");

        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(2048));
        SplitActionPlanMap smap;
        Task t = ground_task(parse_domain_str(dom_str), parse_problem_str(p), guard,
                             true, false, true, true, true, true, &smap, true, true);
        REQ(t.operators.size() > 650000ULL && t.operators.size() < 1000000ULL,
            "carrier-clock must be in the (650k, 1M) valley");
        REQ(!smap.active(),
            "sub-1M selective split must NEVER use 0-var or disguised 0-var separators");
    }

    // 3b. Genuine 1-var coupled separator in (650k, 1M) ops (labyrinth / mystery valley):
    //     MUST split under v28_split_ground=true (bringing ops << 200k) and stay unsplit under false!
    {
        const std::string dom_str = R"(
            (define (domain coupled-sub1m-v28)
              (:requirements :strips :typing :equality)
              (:types bot loc lvl)
              (:predicates
                (at ?r - bot ?l - loc)
                (bat ?r - bot ?b - lvl)
                (bprev ?b1 ?b2 - lvl))
              (:action recharge
                :parameters (?r1 ?r2 - bot ?l - loc ?a1 ?a2 ?b1 ?b2 - lvl)
                :precondition (and (not (= ?r1 ?r2))
                                   (at ?r1 ?l) (at ?r2 ?l)
                                   (bat ?r1 ?a1) (bat ?r2 ?b1)
                                   (bprev ?a2 ?a1) (bprev ?b1 ?b2))
                :effect (and (not (bat ?r1 ?a1)) (bat ?r1 ?a2)
                             (not (bat ?r2 ?b1)) (bat ?r2 ?b2))))
        )";
        // 12 bots x 11 bots x 6 locs x 30*30 battery pairs = 712,800 ops!
        std::string p = "(define (problem p-sub1m) (:domain coupled-sub1m-v28)\n  (:objects ";
        p.append(obj_list("r", 12) + "- bot\n            ");
        p.append(obj_list("l", 6) + "- loc\n            ");
        p.append(obj_list("b", 31) + "- lvl)\n  (:init\n");
        for (int i = 0; i < 30; ++i) {
            p.append("    (bprev b" + std::to_string(i) + " b" + std::to_string(i + 1) + ")\n");
        }
        for (int r = 0; r < 12; ++r) {
            for (int l = 0; l < 6; ++l) {
                p.append("    (at r" + std::to_string(r) + " l" + std::to_string(l) + ")\n");
            }
            p.append("    (bat r" + std::to_string(r) + " b15)\n");
        }
        p.append("  )\n  (:goal (and (bat r0 b16) (bat r1 b14)))\n)\n");

        const DomainAST dom = parse_domain_str(dom_str);
        const ProblemAST prob = parse_problem_str(p);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(2048));

        SplitActionPlanMap smap_off;
        Task t_off = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                 &smap_off, true, false);
        REQ(!smap_off.active(), "v28_split_ground=false must leave sub-1M task unsplit");
        REQ(t_off.operators.size() > 650000ULL, "unsplit recharge must exceed 650k ops");

        SplitActionPlanMap smap_on;
        Task t_on = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                &smap_on, true, true);
        REQ(smap_on.active(), "v28_split_ground=true must split sub-1M coupled schema");
        REQ(t_on.operators.size() < 20000ULL, "split sub-1M task must collapse well below 20k ops");

        auto sr = run_gbfs(t_on, guard);
        REQ(sr.status == SearchStatus::Solved, "split sub-1M task must solve");
        std::vector<std::string> concrete = sr.plan;
        REQ(desugar_split_plan(smap_on, concrete), "desugar_split_plan must succeed");
        REQ(simulate_plan_on_task(t_off, concrete),
            "desugared sub-1M plan must be 100% valid on unsplit task");
    }
    std::cout << "[PASS] test_sub1m_selective_split_and_0sep_guard\n";
}

// ============================================================================
// 4. Subtype-Static & Ever-Addable Predicate Specialization (+ Soundness)
// ============================================================================
void test_subtype_static_and_ever_addable_specialization() {
    // 4a. Pure subtype-static read-only INPUT vs read-write OUTPUT + (either inp out) + derived pred.
    {
        const std::string dom_str = R"(
            (define (domain subtype-static-v28)
              (:requirements :adl :derived-predicates)
              (:types str idx ch - object
                      inp out - str)
              (:predicates
                (val ?s - str ?i - idx ?c - ch)
                (val2 ?s - str ?c - ch)
                (copied ?i - idx ?c - ch)
                (copied-neg ?i - idx)
                (either-ok)
                (derived-hit ?s - str)
                (ready))
              (:derived (derived-hit ?s - str)
                (exists (?c - ch) (val2 ?s ?c)))
              (:action write-out
                :parameters (?o - out ?i - idx ?c - ch)
                :precondition (ready)
                :effect (val ?o ?i ?c))
              (:action write-either
                :parameters (?s - (either inp out) ?c - ch)
                :precondition (ready)
                :effect (val2 ?s ?c))
              (:action copy-from-input
                :parameters (?in - inp)
                :precondition (ready)
                :effect (and
                  (forall (?i - idx ?c - ch)
                    (when (val ?in ?i ?c) (copied ?i ?c)))
                  (forall (?i - idx)
                    (when (not (val ?in ?i c0)) (copied-neg ?i)))))
              (:action finish-either
                :parameters (?in - inp)
                :precondition (and (derived-hit ?in) (copied i1 c2) (copied-neg i2))
                :effect (either-ok)))
        )";

        std::string prob_str = "(define (problem p-sub) (:domain subtype-static-v28)\n  (:objects ";
        prob_str.append("in0 - inp  out0 - out\n            ");
        prob_str.append(obj_list("i", 30) + "- idx\n            ");
        prob_str.append(obj_list("c", 15) + "- ch)\n  (:init\n");
        prob_str.append("    (ready)\n");
        prob_str.append("    (val in0 i0 c0)\n");
        prob_str.append("    (val in0 i1 c2)\n");
        prob_str.append("    (val in0 i2 c3)\n");
        prob_str.append("  )\n  (:goal (either-ok))\n)\n");

        const DomainAST dom = parse_domain_str(dom_str);
        const ProblemAST prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(2048));

        Task t_v28 = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                 nullptr, true, true);
        Task t_off = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                 nullptr, true, false);

        // Under v28: copy-from-input's `val in0 ?i ?c` is 100% subtype-static!
        // All statically-true CE conditions collapse into UNCONDITIONAL add effects (0 CEs!),
        // and all statically-false CE conditions are pruned!
        std::size_t copy_ces_v28 = 0, copy_adds_v28 = 0;
        for (int i = 0; i < static_cast<int>(t_v28.operators.size()); ++i) {
            if (t_v28.op_name(i) == "copy-from-input in0") {
                copy_ces_v28 = t_v28.operators[static_cast<std::size_t>(i)].cond_effects.size();
                copy_adds_v28 = t_v28.operators[static_cast<std::size_t>(i)].add_effects.size();
            }
        }
        REQ(copy_ces_v28 == 0ULL,
            "subtype-static CE conditions on read-only inp must collapse completely (0 CEs)");
        REQ(copy_adds_v28 == 3ULL + 29ULL,
            "3 positive init tuples + 29 negative non-c0 indices must become unconditional adds");

        // Both v28 and baseline must solve (proving (either inp out) & derived pred were NOT broken!).
        auto sr_v28 = run_gbfs(t_v28, guard);
        REQ(sr_v28.status == SearchStatus::Solved, "subtype-static task must solve under v28");
        REQ(simulate_plan_on_task(t_off, sr_v28.plan),
            "v28 plan must be 100% valid on baseline unspecialized task");
    }

    // 4b. Ever-addable upper bound with supertype reset delete (flashfill pattern!):
    //     Ground add effect `(val in0 i5 c7)` starts FALSE in :init, added later by `reset`,
    //     while `reset` has `(forall (?s - str ...) (when (val ?s ...) (not (val ?s ...))))`.
    //     `reset ; copy-in` MUST still achieve `(copied i5 c7)`!
    {
        const std::string dom_str = R"(
            (define (domain ever-add-reset-v28)
              (:requirements :adl)
              (:types str idx ch - object
                      inp out - str)
              (:constants in0 - inp out0 - out i0 i5 i9 - idx c0 c7 c9 - ch)
              (:predicates
                (val ?s - str ?i - idx ?c - ch)
                (copied ?i - idx ?c - ch)
                (phase0) (phase1))
              (:action write-out
                :parameters (?o - out ?i - idx ?c - ch)
                :precondition (phase0)
                :effect (val ?o ?i ?c))
              (:action reset-to-phase1
                :parameters ()
                :precondition (phase0)
                :effect (and
                  (not (phase0)) (phase1)
                  (val in0 i5 c7)
                  (forall (?s - str ?i - idx ?c - ch)
                    (when (val ?s ?i ?c) (not (val ?s ?i ?c))))))
              (:action copy-in
                :parameters (?in - inp)
                :precondition (phase1)
                :effect (forall (?i - idx ?c - ch)
                          (when (val ?in ?i ?c) (copied ?i ?c)))))
        )";
        const std::string prob_str = R"(
            (define (problem p-ever) (:domain ever-add-reset-v28)
              (:init (phase0) (val in0 i0 c0))
              (:goal (copied i5 c7)))
        )";

        const DomainAST dom = parse_domain_str(dom_str);
        const ProblemAST prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(2048));

        Task t_v28 = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                 nullptr, true, true);
        Task t_off = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                 nullptr, true, false);

        // `copy-in in0` should only have CEs for the 2 ever-addable tuples {(i0,c0), (i5,c7)}, NOT all 9!
        std::size_t ce_cnt = 999;
        for (int i = 0; i < static_cast<int>(t_v28.operators.size()); ++i) {
            if (t_v28.op_name(i) == "copy-in in0") {
                ce_cnt = t_v28.operators[static_cast<std::size_t>(i)].cond_effects.size();
            }
        }
        REQ(ce_cnt == 2ULL, "ever-addable bound must keep exactly {(i0,c0),(i5,c7)} CEs");

        auto sr = run_gbfs(t_v28, guard);
        REQ(sr.status == SearchStatus::Solved,
            "ground-added tuple (val in0 i5 c7) must remain reachable and solvable");
        REQ(simulate_plan_on_task(t_off, sr.plan),
            "ever-addable plan must be 100% valid on unspecialized task");
    }
    std::cout << "[PASS] test_subtype_static_and_ever_addable_specialization\n";
}

// ============================================================================
// 5. Forced-CE Persistence Interference in Forward h^2 (v21 AND v20 paths!)
// ============================================================================
void test_forced_ce_h2_unsolvable_and_soundness() {
    // 5a. Unsolvable coupled-CE catch-22 (miconic-fulladl pattern):
    //     board-both boards p1 whenever (not (served p1)) AND p2 whenever (not (served p2)).
    //     Serving p1 requires (not (boarded p2)), serving p2 requires (not (boarded p1)).
    {
        const std::string dom_str = R"(
            (define (domain ce-catch22-v28)
              (:requirements :adl)
              (:predicates (b1) (b2) (s1) (s2))
              (:action board-both
                :parameters ()
                :precondition (and)
                :effect (and
                  (when (not (s1)) (b1))
                  (when (not (s2)) (b2))))
              (:action serve1
                :parameters ()
                :precondition (and (b1) (not (b2)))
                :effect (and (not (b1)) (s1)))
              (:action serve2
                :parameters ()
                :precondition (and (b2) (not (b1)))
                :effect (and (not (b2)) (s2))))
        )";
        const std::string prob_str = R"(
            (define (problem p-c22) (:domain ce-catch22-v28)
              (:init)
              (:goal (s1)))
        )";
        const DomainAST dom = parse_domain_str(dom_str);
        const ProblemAST prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(2048));
        Task base = ground_task(dom, prob, guard);

        // Baseline (use_v28_h2 = false) does NOT detect unsolvability.
        {
            Task t = base;
            H2Result r = run_h2_pruning(t, guard, 1.0, true, true, false, true, true, true, false, false);
            REQ(!r.proved_unsolvable, "baseline h^2 without forced-CE must not prove catch-22 unsolvable");
        }
        // v28 (use_v28_h2 = true) on BOTH v21 AND v20 paths MUST prove unsolvable!
        for (bool use_v21 : {true, false}) {
            Task t = base;
            H2Result r = run_h2_pruning(t, guard, 1.0, true, true, false, use_v21, true, true, false, true);
            REQ(r.computed && r.proved_unsolvable,
                "v28 forced-CE h^2 must prove catch-22 unsolvable on both v21 and v20");
        }
    }

    // 5b. CRITICAL MONOTONICITY / DELAYED-FALSIFIER SOUNDNESS TEST:
    //     In Round 1, `s1` (comp_lit of `not(s1)`) is NOT reachable yet, so `board-both` blocks
    //     `(b2, not(b1))` in Round 1. In Round 2, `stage1 -> unlock-s1` makes `s1` reachable!
    //     `board-both` MUST re-fire and unblock `(b2, not(b1))` so the SOLVABLE task is NOT
    //     falsely declared unsolvable!
    {
        const std::string dom_str = R"(
            (define (domain ce-delayed-falsifier-v28)
              (:requirements :adl)
              (:predicates (b1) (b2) (s1) (s2) (stage1) (goal-done))
              (:action board-both
                :parameters ()
                :precondition (and)
                :effect (and
                  (when (not (s1)) (b1))
                  (when (not (s2)) (b2))))
              (:action make-stage1
                :parameters ()
                :precondition (and)
                :effect (stage1))
              (:action unlock-s1
                :parameters ()
                :precondition (stage1)
                :effect (s1))
              (:action finish
                :parameters ()
                :precondition (and (b2) (not (b1)))
                :effect (goal-done)))
        )";
        const std::string prob_str = R"(
            (define (problem p-delay) (:domain ce-delayed-falsifier-v28)
              (:init)
              (:goal (goal-done)))
        )";
        const DomainAST dom = parse_domain_str(dom_str);
        const ProblemAST prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(2048));
        Task base = ground_task(dom, prob, guard);

        for (bool use_v21 : {true, false}) {
            Task t = base;
            H2Result r = run_h2_pruning(t, guard, 1.0, true, true, false, use_v21, true, true, false, true);
            REQ(r.computed && !r.proved_unsolvable,
                "delayed falsifier becoming reachable on round 2 must NEVER cause false unsolvability");
            auto sr = run_gbfs(t, guard);
            REQ(sr.status == SearchStatus::Solved,
                "solvable delayed-falsifier task must remain solvable after v28 h^2 pruning");
            REQ(simulate_plan_on_task(base, sr.plan),
                "plan after v28 h^2 pruning must be valid on original task");
        }
    }

    // 5c. ADD-OVERRIDES-DELETE SOUNDNESS TEST:
    //     Sibling CE1 deletes `keep` unconditionally, while sibling CE2 (or uncond effect) ADDS `keep`.
    //     Under PDDL simultaneous semantics add wins, so `keep` persists!
    {
        const std::string dom_str = R"(
            (define (domain ce-add-wins-v28)
              (:requirements :adl)
              (:predicates (keep) (trig) (step-done))
              (:action simult-op
                :parameters ()
                :precondition (and)
                :effect (and
                  (step-done)
                  (when (keep) (not (keep)))
                  (when (trig) (keep)))))
        )";
        const std::string prob_str = R"(
            (define (problem p-addwins) (:domain ce-add-wins-v28)
              (:init (keep) (trig))
              (:goal (and (step-done) (keep))))
        )";
        const DomainAST dom = parse_domain_str(dom_str);
        const ProblemAST prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(2048));
        Task base = ground_task(dom, prob, guard);

        for (bool use_v21 : {true, false}) {
            Task t = base;
            H2Result r = run_h2_pruning(t, guard, 1.0, true, true, false, use_v21, true, true, false, true);
            REQ(r.computed && !r.proved_unsolvable,
                "add-overrides-delete CE must NEVER cause false unsolvability in v28 h^2");
            auto sr = run_gbfs(t, guard);
            REQ(sr.status == SearchStatus::Solved,
                "add-overrides-delete task must solve after v28 h^2 pruning");
            REQ(simulate_plan_on_task(base, sr.plan), "plan must be valid on original task");
        }
    }

    // 5d. Grounder DNF Flattening on CE+Disjunctive-Precondition task (miconic-fulladl pattern):
    //     Verify exact flattening removes extra_conds so h^2 proves unsolvability end-to-end.
    {
        const std::string dom_str = R"(
            (define (domain ce-dnf-miconic-v28)
              (:requirements :adl)
              (:predicates (at0) (at1) (b1) (b2) (s1) (s2) (safeA) (safeB))
              (:action stop0
                :parameters ()
                :precondition (and (at0) (or (safeA) (safeB)))
                :effect (and
                  (when (not (s1)) (b1))
                  (when (not (s2)) (b2))))
              (:action move01
                :parameters ()
                :precondition (and (at0) (not (b2)))
                :effect (and (not (at0)) (at1)))
              (:action stop1
                :parameters ()
                :precondition (and (at1) (not (b1)))
                :effect (and (when (b2) (and (not (b2)) (s2)))))
              (:action serve1
                :parameters ()
                :precondition (and (at1) (b1))
                :effect (and (not (b1)) (s1))))
        )";
        const std::string prob_str = R"(
            (define (problem p-cednf) (:domain ce-dnf-miconic-v28)
              (:init (at0) (safeA))
              (:goal (and (s1) (s2))))
        )";
        const DomainAST dom = parse_domain_str(dom_str);
        const ProblemAST prob = parse_problem_str(prob_str);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(2048));

        Task t_v28 = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                 nullptr, true, true);
        REQ(!t_v28.has_extra_conds(), "v28 must flatten small DNF extra_cond on CE operators");

        Task t_h2 = t_v28;
        H2Result r = run_h2_pruning(t_h2, guard, 1.0, true, true, false, true, true, true, false, true);
        REQ(r.computed && r.proved_unsolvable,
            "flattened CE+DNF catch-22 task must be proved unsolvable by v28 h^2");
    }

    std::cout << "[PASS] test_forced_ce_h2_unsolvable_and_soundness\n";
}

} // namespace

int main() {
    test_irreflexive_static_split_and_reflexive_guard();
    test_asymmetric_2hop_disjointness_and_cycle_guard();
    test_sub1m_selective_split_and_0sep_guard();
    test_subtype_static_and_ever_addable_specialization();
    test_forced_ce_h2_unsolvable_and_soundness();
    std::cout << "test_v28_split_h2 PASSED\n";
    return 0;
}
