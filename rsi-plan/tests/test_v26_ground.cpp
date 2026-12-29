#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "task.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <string>
#include <unordered_set>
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

int find_fact_id(const Task& task, const std::string& name) {
    for (int f = 0; f < task.num_facts; ++f) {
        if (task.fact_names[static_cast<std::size_t>(f)] == name) {
            return f;
        }
    }
    return -1;
}

int find_op_by_prefix(const Task& task, const std::string& prefix) {
    for (std::size_t i = 0; i < task.operators.size(); ++i) {
        const std::string_view nm = task.op_name(static_cast<int>(i));
        if (nm.size() >= prefix.size() && nm.substr(0, prefix.size()) == prefix) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

std::string obj_list(const char* pref, int count) {
    std::string s;
    for (int i = 0; i < count; ++i) {
        s.append(pref);
        s.append(std::to_string(i));
        s.push_back(' ');
    }
    return s;
}

// ============================================================================
// 1. Forward Sink / Goal-Only Fact Filtering (+ Adversarial Disjunctive/Neg/CE
//    Goal Safety & Pure-Monotone Collapsible Parameter Pruning)
// ============================================================================
void test_v26_sink_goal_only_fact_filtering() {
    // 1a. 500 irrelevant sink tuples (25 items x 20 slots) + irrelevant init sink tuples;
    //     only the 2 goal tuples of `(recorded ?x ?s)` may be instantiated under v26.
    const std::string dom_str = R"(
        (define (domain sink-filter-v26)
          (:requirements :strips :typing)
          (:types item slot)
          (:predicates
            (avail ?x - item)
            (valid-slot ?s - slot)
            (staged ?x - item)
            (recorded ?x - item ?s - slot))
          (:action stage
            :parameters (?x - item)
            :precondition (avail ?x)
            :effect (and (not (avail ?x)) (staged ?x)))
          (:action record-item
            :parameters (?x - item ?s - slot)
            :precondition (and (staged ?x) (valid-slot ?s))
            :effect (and (recorded ?x ?s))))
    )";

    std::string prob_str = "(define (problem p-sink) (:domain sink-filter-v26)\n  (:objects ";
    prob_str.append(obj_list("i", 25));
    prob_str.append("- item\n            ");
    prob_str.append(obj_list("s", 20));
    prob_str.append("- slot)\n  (:init\n");
    for (int i = 0; i < 25; ++i) {
        prob_str.append("    (avail i" + std::to_string(i) + ")\n");
        // Add 25 irrelevant initial sink tuples that are never read anywhere.
        prob_str.append("    (recorded i" + std::to_string(i) + " s19)\n");
    }
    for (int s = 0; s < 20; ++s) {
        prob_str.append("    (valid-slot s" + std::to_string(s) + ")\n");
    }
    prob_str.append("  )\n  (:goal (and (recorded i0 s0) (recorded i1 s1))))\n");

    auto dom = parse_domain_str(dom_str);
    auto prob = parse_problem_str(prob_str);

    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        // With max_ground_facts = 120, forward grounding without v26 sink filtering blows past
        // the cap creating 500 `(recorded ?x ?s)` facts BEFORE backward pruning ever runs!
        // With v26 sink filtering (v22_bwd_prune=true, v26_ground_split=true), only the 2 goal
        // tuples are ever created in forward grounding -> stays well under 120 facts!
        ResourceGuard guard_fact_cap(10.0, fixture_memory_mb(512), /*max_ground_facts=*/120);
        bool v25_blew_facts = false;
        try {
            (void)ground_task(dom, prob, guard_fact_cap, true, /*v22_bwd_prune=*/true, true, true,
                              true, true, nullptr, /*v26_ground_split=*/false);
        } catch (const ResourceLimitException&) {
            v25_blew_facts = true;
        }
        REQ(v25_blew_facts,
            "v25 (even with bwd_prune=true) must blow max_ground_facts=120 during forward grounding of 500 sink tuples");

        Task t_unpruned = ground_task(dom, prob, guard, true, false, true, true, true, true,
                                      nullptr, /*v26_ground_split=*/false);
        Task t_v26 = ground_task(dom, prob, guard_fact_cap, true, /*v22_bwd_prune=*/true, true,
                                 true, true, true, nullptr, /*v26_ground_split=*/true);

        int rec_unpruned = 0;
        for (const auto& fn : t_unpruned.fact_names) {
            if (fn.rfind("(recorded ", 0) == 0) ++rec_unpruned;
        }
        int rec_v26 = 0;
        for (const auto& fn : t_v26.fact_names) {
            if (fn.rfind("(recorded ", 0) == 0) ++rec_v26;
        }

        REQ(rec_unpruned == 500, "unpruned baseline must instantiate all 500 reachable sink tuples");
        REQ(rec_v26 == 2, "v26 forward sink filtering must instantiate ONLY the 2 goal tuples");
        REQ(find_fact_id(t_v26, "(recorded i0 s0)") >= 0 &&
                find_fact_id(t_v26, "(recorded i1 s1)") >= 0,
            "both required goal tuples must exist in v26 task");
        REQ(find_fact_id(t_v26, "(recorded i0 s19)") < 0,
            "irrelevant initial sink tuple must be skipped under v26");
        REQ(t_v26.operators.size() < t_unpruned.operators.size(),
            "dropping irrelevant sink ops must sharply reduce operator count");

        SearchResult res = run_gbfs(t_v26, guard);
        REQ(res.status == SearchStatus::Solved, "sink-filtered task must solve cleanly");
        REQ(verify_grounded_plan(t_v26, res), "plan must verify on v26 task");
        REQ(verify_grounded_plan(t_unpruned, res), "plan must verify on full unpruned task");
    }

    // 1b. Adversarial disjunctive Or goal & negative goal: pred_goal_only_ must be disabled
    //     so neither disjunct nor negatively-tested fact is dropped.
    {
        const std::string prob_or = R"(
            (define (problem p-sink-or) (:domain sink-filter-v26)
              (:objects i0 i1 - item s0 s1 - slot)
              (:init (avail i0) (valid-slot s0) (valid-slot s1))
              (:goal (or (recorded i0 s0) (recorded i0 s1))))
        )";
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto p_or = parse_problem_str(prob_or);
        Task t_or = ground_task(dom, p_or, guard, true, /*v22_bwd_prune=*/true, true, true, true,
                                true, nullptr, true);
        REQ(find_fact_id(t_or, "(recorded i0 s0)") >= 0 &&
                find_fact_id(t_or, "(recorded i0 s1)") >= 0,
            "Or goal must disable pred_goal_only filtering and keep both disjunct facts");
        SearchResult res = run_gbfs(t_or, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(t_or, res),
            "Or goal task must solve and verify cleanly");
    }

    {
        const std::string dom_neg_goal = R"(
            (define (domain sink-neggoal-v26)
              (:requirements :strips :typing :negative-preconditions)
              (:types item)
              (:predicates (flag ?x - item) (done ?x - item))
              (:action clear-flag
                :parameters (?x - item)
                :precondition (and)
                :effect (not (flag ?x)))
              (:action mark-done
                :parameters (?x - item)
                :precondition (and)
                :effect (done ?x)))
        )";
        const std::string prob_neg_goal = R"(
            (define (problem p-neggoal) (:domain sink-neggoal-v26)
              (:objects a b - item)
              (:init (flag a) (flag b))
              (:goal (and (done a) (not (flag a)))))
        )";
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto dn = parse_domain_str(dom_neg_goal);
        auto pn = parse_problem_str(prob_neg_goal);
        Task tn = ground_task(dn, pn, guard, true, /*v22_bwd_prune=*/true, true, true, true, true,
                              nullptr, true);
        REQ(find_op_by_prefix(tn, "clear-flag a") >= 0,
            "negative goal must disable both pred_goal_only and pred_pure_monotone");
        SearchResult res = run_gbfs(tn, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(tn, res),
            "negative goal task must remain solvable and verify");
    }

    // 1c. Collapsible parameter with only pure-monotone delete side effect:
    //     non-goal packages/locations must emit ZERO witness ops during forward grounding!
    {
        const std::string dom_col = R"(
            (define (domain sink-collapse-mono-v26)
              (:requirements :strips :typing)
              (:types pkg loc tick)
              (:predicates
                (in-veh ?p - pkg)
                (veh-at ?l - loc)
                (now ?t - tick)
                (before ?t1 ?t2 - tick)
                (delivered ?p - pkg ?l - loc ?t - tick))
              (:action deliver
                :parameters (?p - pkg ?l - loc ?t1 ?t2 - tick)
                :precondition (and (in-veh ?p) (veh-at ?l) (now ?t1) (before ?t1 ?t2))
                :effect (and (not (in-veh ?p)) (delivered ?p ?l ?t2))))
        )";
        std::string prob_col = "(define (problem p-col) (:domain sink-collapse-mono-v26)\n  (:objects ";
        prob_col.append(obj_list("p", 8) + "- pkg " + obj_list("l", 4) + "- loc " +
                        obj_list("t", 15) + "- tick)\n  (:init (veh-at l0) (now t0)\n");
        for (int i = 0; i < 8; ++i) prob_col.append("    (in-veh p" + std::to_string(i) + ")\n");
        for (int a = 0; a < 15; ++a) {
            for (int b = a + 1; b < 15; ++b) {
                prob_col.append("    (before t" + std::to_string(a) + " t" + std::to_string(b) + ")\n");
            }
        }
        prob_col.append("  )\n  (:goal (delivered p0 l0 t5)))\n");

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        ResourceGuard guard_op_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/4);
        auto dc = parse_domain_str(dom_col);
        auto pc = parse_problem_str(prob_col);
        bool v25_blew_ops = false;
        try {
            (void)ground_task(dc, pc, guard_op_cap, true, true, true, true, true, true, nullptr, false);
        } catch (const ResourceLimitException&) {
            v25_blew_ops = true;
        }
        REQ(v25_blew_ops,
            "v25 emits 8 ops (1 goal + 7 non-goal witnesses) during forward grounding, exceeding cap=4");
        Task tc_unpruned = ground_task(dc, pc, guard, true, false, true, true, true, true, nullptr, false);
        Task tc_v26 = ground_task(dc, pc, guard_op_cap, true, true, true, true, true, true, nullptr, true);
        REQ(tc_v26.operators.size() == 1ULL,
            "v26 pure-monotone collapsible analysis emits ONLY the 1 goal op (zero non-goal witnesses)");
        SearchResult res = run_gbfs(tc_v26, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(tc_v26, res) &&
                verify_grounded_plan(tc_unpruned, res),
            "pure-monotone collapsed task must solve and verify on both v26 and unpruned");
    }

    // 1d. Non-collapsible forward sink filtering: adaptive fact-explosion threshold
    //     min(65536, max_ground_facts / 2), untouched small/medium groundings, and
    //     strict preservation of predicates with empty goal_pos_tuples_.
    {
        const std::string dom_nc = R"(
            (define (domain sink-noncoll-v26)
              (:requirements :strips :typing)
              (:types item slot)
              (:predicates
                (avail ?x - item)
                (staged ?x - item)
                (slot-open ?s - slot)
                (recorded ?x - item ?s - slot))
              (:action stage
                :parameters (?x - item)
                :precondition (avail ?x)
                :effect (and (not (avail ?x)) (staged ?x)))
              (:action close-slot
                :parameters (?s - slot)
                :precondition (slot-open ?s)
                :effect (not (slot-open ?s)))
              (:action record-open
                :parameters (?x - item ?s - slot)
                :precondition (and (staged ?x) (slot-open ?s))
                :effect (recorded ?x ?s)))
        )";
        // Both ?x and ?s appear in fluent preconditions -> neither parameter is collapsible.
        // 25 items x 20 slots = 500 reachable (recorded ?x ?s) facts.
        std::string prob_nc = "(define (problem p-nc) (:domain sink-noncoll-v26)\n  (:objects ";
        prob_nc.append(obj_list("i", 25) + "- item " + obj_list("s", 20) + "- slot)\n  (:init\n");
        for (int i = 0; i < 25; ++i) prob_nc.append("    (avail i" + std::to_string(i) + ")\n");
        for (int s = 0; s < 20; ++s) prob_nc.append("    (slot-open s" + std::to_string(s) + ")\n");
        prob_nc.append("  )\n  (:goal (and (recorded i0 s0) (recorded i1 s1))))\n");

        auto dnc = parse_domain_str(dom_nc);
        auto pnc = parse_problem_str(prob_nc);

        // Adaptive threshold: max_ground_facts = 120 -> threshold 60 activates forward sink filter!
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        ResourceGuard guard_cap120(10.0, fixture_memory_mb(512), /*max_ground_facts=*/120);
        bool v25_blew = false;
        try {
            (void)ground_task(dnc, pnc, guard_cap120, true, /*v22_bwd_prune=*/true, true, true,
                              true, true, nullptr, /*v26_ground_split=*/false);
        } catch (const ResourceLimitException&) {
            v25_blew = true;
        }
        REQ(v25_blew, "v25 must blow max_ground_facts=120 on 500 non-collapsible sink facts");

        Task t_nc_unpruned = ground_task(dnc, pnc, guard, true, false, true, true, true, true,
                                         nullptr, false);
        Task t_nc_v26 = ground_task(dnc, pnc, guard_cap120, true, /*v22_bwd_prune=*/true, true,
                                    true, true, true, nullptr, /*v26_ground_split=*/true);
        REQ(t_nc_v26.num_facts <= 120,
            "v26 adaptive threshold (120/2 = 60) must prevent fact-cap overflow on non-collapsible sink");
        SearchResult res = run_gbfs(t_nc_v26, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(t_nc_v26, res) &&
                verify_grounded_plan(t_nc_unpruned, res),
            "adaptive-threshold sink-filtered task must solve and verify on both v26 and unpruned");

        // Small/medium grounding below 65,536 threshold (with >50% relevant ops so bwd_prune skips):
        // forward sink filtering must NOT touch facts below threshold!
        const std::string dom_small_keep = R"(
            (define (domain sink-thresh-keep-v26)
              (:requirements :strips :typing)
              (:types item)
              (:predicates
                (free ?x - item)
                (used ?x - item)
                (tag-seen ?x - item))
              (:action mark
                :parameters (?x - item)
                :precondition (free ?x)
                :effect (and (not (free ?x)) (used ?x) (tag-seen ?x))))
        )";
        std::string prob_keep = "(define (problem p-keep) (:domain sink-thresh-keep-v26)\n  (:objects ";
        prob_keep.append(obj_list("i", 100) + "- item)\n  (:init\n");
        for (int i = 0; i < 100; ++i) prob_keep.append("    (free i" + std::to_string(i) + ")\n");
        prob_keep.append("  )\n  (:goal (and");
        for (int i = 0; i < 60; ++i) prob_keep.append(" (used i" + std::to_string(i) + ")");
        prob_keep.append(")))\n");

        auto dk = parse_domain_str(dom_small_keep);
        auto pk = parse_problem_str(prob_keep);

        // With generous max_ground_facts = 1,000,000 -> threshold = 65,536 (>> 300 facts):
        // NEITHER (used ...) NOR (tag-seen ...) is stripped!
        Task t_gen = ground_task(dk, pk, guard, true, /*v22_bwd_prune=*/true, true, true,
                                 true, true, nullptr, /*v26_ground_split=*/true);
        int used_gen = 0;
        int tag_gen = 0;
        for (const auto& fn : t_gen.fact_names) {
            if (fn.rfind("(used ", 0) == 0) ++used_gen;
            if (fn.rfind("(tag-seen ", 0) == 0) ++tag_gen;
        }
        REQ(used_gen == 100 && tag_gen == 100,
            "small grounding below 65,536 threshold must keep all 100 used and 100 tag-seen facts untouched");

        // With low max_ground_facts = 350 -> adaptive threshold = 175:
        // Above 175 facts, non-goal (used ...) tuples ARE filtered, while (tag-seen ...) has
        // empty goal_pos_tuples_ and MUST NEVER be stripped!
        ResourceGuard guard_cap350(10.0, fixture_memory_mb(512), /*max_ground_facts=*/350);
        Task t_cap = ground_task(dk, pk, guard_cap350, true, /*v22_bwd_prune=*/true, true, true,
                                 true, true, nullptr, /*v26_ground_split=*/true);
        int used_cap = 0;
        int tag_cap = 0;
        for (const auto& fn : t_cap.fact_names) {
            if (fn.rfind("(used ", 0) == 0) ++used_cap;
            if (fn.rfind("(tag-seen ", 0) == 0) ++tag_cap;
        }
        REQ(tag_cap == 100,
            "predicate with empty goal_pos_tuples_ must NEVER be stripped even above fact threshold");
        REQ(used_cap < 100 && used_cap >= 60,
            "non-empty goal_pos_tuples_ sink predicate must filter non-goal tuples once above threshold");
    }
}

// ============================================================================
// 2. Dominated Pure-Monotone No-Op Pruning (Positive & Adversarial Soundness)
// ============================================================================
void test_v26_dominated_pure_monotone_pruning() {
    // 2a. Positive pruning: `archive` deletes pure-monotone `(holding ?p)` and adds
    //     goal-only `(archived ?p ?l)`. All non-goal groundings become pure-monotone
    //     deletes and must be dropped during forward grounding, along with `discard`.
    const std::string dom_mono = R"(
        (define (domain mono-prune-v26)
          (:requirements :strips :typing)
          (:types pkg loc)
          (:predicates
            (holding ?p - pkg)
            (valid-loc ?l - loc)
            (archived ?p - pkg ?l - loc))
          (:action archive
            :parameters (?p - pkg ?l - loc)
            :precondition (and (holding ?p) (valid-loc ?l))
            :effect (and (not (holding ?p)) (archived ?p ?l)))
          (:action discard
            :parameters (?p - pkg)
            :precondition (holding ?p)
            :effect (not (holding ?p))))
    )";
    std::string prob_mono = "(define (problem p-mono) (:domain mono-prune-v26)\n  (:objects ";
    prob_mono.append(obj_list("p", 15));
    prob_mono.append("- pkg ");
    prob_mono.append(obj_list("l", 20));
    prob_mono.append("- loc)\n  (:init\n");
    for (int i = 0; i < 15; ++i) prob_mono.append("    (holding p" + std::to_string(i) + ")\n");
    for (int j = 0; j < 20; ++j) prob_mono.append("    (valid-loc l" + std::to_string(j) + ")\n");
    prob_mono.append("  )\n  (:goal (archived p0 l0)))\n");

    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        ResourceGuard guard_op_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/20);
        auto dom = parse_domain_str(dom_mono);
        auto prob = parse_problem_str(prob_mono);

        bool v25_blew_ops = false;
        try {
            (void)ground_task(dom, prob, guard_op_cap, true, true, true, true, true, true, nullptr, false);
        } catch (const ResourceLimitException&) {
            v25_blew_ops = true;
        }
        REQ(v25_blew_ops,
            "v25 grounds 30 ops (15 archive witnesses + 15 discard) before bwd_prune, exceeding max_ground_ops=20");

        Task t_unpruned = ground_task(dom, prob, guard, true, false, true, true, true, true, nullptr, false);
        Task t_v26 = ground_task(dom, prob, guard_op_cap, true, true, true, true, true, true, nullptr, true);

        REQ(t_v26.operators.size() == 1ULL,
            "v26 must drop all non-goal archive ops and all 15 pure-monotone discard ops during grounding");
        REQ(find_op_by_prefix(t_v26, "archive p0 l0") >= 0,
            "goal-achieving op archive p0 l0 must be preserved");
        REQ(find_op_by_prefix(t_v26, "discard") < 0,
            "standalone pure-monotone delete op discard must be dropped");

        SearchResult res = run_gbfs(t_v26, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(t_v26, res) &&
                verify_grounded_plan(t_unpruned, res),
            "pruned pure-monotone task must solve and verify on both v26 and unpruned");
    }

    // 2b. Adversarial negative precondition: another action requires `(not (holding ?p))`!
    //     `holding` is NOT pure-monotone -> `discard` / non-goal `archive` MUST NOT be dropped!
    {
        const std::string dom_neg_pre = R"(
            (define (domain mono-adv-negpre-v26)
              (:requirements :strips :typing :negative-preconditions)
              (:types pkg loc)
              (:predicates
                (holding ?p - pkg)
                (valid-loc ?l - loc)
                (archived ?p - pkg ?l - loc)
                (cleared ?p - pkg))
              (:action archive
                :parameters (?p - pkg ?l - loc)
                :precondition (and (holding ?p) (valid-loc ?l))
                :effect (and (not (holding ?p)) (archived ?p ?l)))
              (:action confirm-clear
                :parameters (?p - pkg)
                :precondition (not (holding ?p))
                :effect (cleared ?p)))
        )";
        const std::string prob_neg_pre = R"(
            (define (problem p-adv-negpre) (:domain mono-adv-negpre-v26)
              (:objects p0 - pkg l0 l1 - loc)
              (:init (holding p0) (valid-loc l0) (valid-loc l1))
              (:goal (cleared p0)))
        )";
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto dom = parse_domain_str(dom_neg_pre);
        auto prob = parse_problem_str(prob_neg_pre);
        Task t = ground_task(dom, prob, guard, true, /*v22_bwd_prune=*/true, true, true, true, true,
                             nullptr, true);
        REQ(find_op_by_prefix(t, "archive p0 ") >= 0,
            "must NOT drop archive when deleted predicate appears negatively in another precondition");
        SearchResult res = run_gbfs(t, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(t, res),
            "adversarial negative-precondition task MUST solve cleanly");
    }

    // 2c. Adversarial harmful CE condition: `(holding ?p)` appears POSITIVELY in a CE
    //     `(when (holding ?p) (not (safe)))`, so deleting `(holding ?p)` is REQUIRED to disarm it!
    {
        const std::string dom_ce_disarm = R"(
            (define (domain mono-adv-ce-v26)
              (:requirements :strips :typing :conditional-effects)
              (:types pkg loc)
              (:predicates
                (holding ?p - pkg)
                (valid-loc ?l - loc)
                (archived ?p - pkg ?l - loc)
                (safe) (done))
              (:action archive
                :parameters (?p - pkg ?l - loc)
                :precondition (and (holding ?p) (valid-loc ?l))
                :effect (and (not (holding ?p)) (archived ?p ?l)))
              (:action finish
                :parameters (?p - pkg)
                :precondition (safe)
                :effect (and (done)
                             (when (holding ?p) (not (safe))))))
        )";
        const std::string prob_ce_disarm = R"(
            (define (problem p-adv-ce) (:domain mono-adv-ce-v26)
              (:objects p0 - pkg l0 - loc)
              (:init (holding p0) (valid-loc l0) (safe))
              (:goal (and (done) (safe))))
        )";
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto dom = parse_domain_str(dom_ce_disarm);
        auto prob = parse_problem_str(prob_ce_disarm);
        Task t = ground_task(dom, prob, guard, true, true, true, true, true, true, nullptr, true);
        REQ(find_op_by_prefix(t, "archive p0 l0") >= 0,
            "must NOT drop delete op when deleted predicate appears in a CE condition");
        SearchResult res = run_gbfs(t, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(t, res),
            "adversarial CE-disarm task MUST solve by deleting (holding p0) before finish");
        REQ(res.plan.size() == 2ULL, "must execute archive then finish");
    }

    // 2d. Adversarial derived axiom body: `(holding ?p)` appears in a derived predicate body.
    {
        const std::string dom_ax = R"(
            (define (domain mono-adv-ax-v26)
              (:requirements :strips :typing :negative-preconditions :derived-predicates)
              (:types pkg)
              (:predicates (holding ?p - pkg) (busy ?p - pkg) (done))
              (:derived (busy ?p - pkg) (holding ?p))
              (:action drop-pkg
                :parameters (?p - pkg)
                :precondition (holding ?p)
                :effect (not (holding ?p)))
              (:action finish
                :parameters (?p - pkg)
                :precondition (not (busy ?p))
                :effect (done)))
        )";
        const std::string prob_ax = R"(
            (define (problem p-adv-ax) (:domain mono-adv-ax-v26)
              (:objects p0 - pkg)
              (:init (holding p0))
              (:goal (done)))
        )";
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto dom = parse_domain_str(dom_ax);
        auto prob = parse_problem_str(prob_ax);
        Task t = ground_task(dom, prob, guard, true, true, true, true, true, true, nullptr, true);
        REQ(find_op_by_prefix(t, "drop-pkg p0") >= 0,
            "must NOT drop delete op when deleted predicate appears in a derived axiom body");
        SearchResult res = run_gbfs(t, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(t, res),
            "adversarial derived-axiom task MUST solve cleanly");
    }
}

// ============================================================================
// 3. Fact-Aware Backward Relevance Commit Gate (nf >= 4096 & >= 50% fact trim
//    even when < 50% of operators are irrelevant)
// ============================================================================
void test_v26_fact_aware_bwd_prune_gate() {
    // `trace` is read by `consume-trace` (so it is NOT pred_goal_only_), and 4,600 trace
    // facts are initially true in :init while only 10 relevant ops exist vs 4 irrelevant
    // `consume-trace` ops (< 50% op reduction, so v25 skips bwd_prune, whereas v26 triggers
    // the fact-aware commit gate because nf_sz >= 4096 and num_rel_facts * 2 <= nf_sz!).
    // Add a dummy action reading `(consumed ?x)` with an impossible static guard so `consumed`
    // is NOT pred_goal_only_, and let `consume-trace` modify `(trace ?x)` so `trace` is fluent
    // (not static!), ensuring all 4,600 `(trace x_i)` base facts and all 3 dead `consume-trace`
    // ops reach `prune_irrelevant_operators_and_facts`.
    const std::string dom_str2 = R"(
        (define (domain bwd-fact-gate-v26)
          (:requirements :strips :typing)
          (:types step item)
          (:predicates
            (at ?s - step)
            (edge ?s1 ?s2 - step)
            (trace ?x - item)
            (mark ?x - item)
            (consumed ?x - item)
            (never-true ?x - item)
            (dummy-out ?x - item))
          (:action advance
            :parameters (?s1 ?s2 - step)
            :precondition (and (at ?s1) (edge ?s1 ?s2))
            :effect (and (not (at ?s1)) (at ?s2)))
          (:action consume-trace
            :parameters (?x - item)
            :precondition (and (trace ?x) (mark ?x))
            :effect (and (not (trace ?x)) (consumed ?x)))
          (:action dummy-reader
            :parameters (?x - item)
            :precondition (and (consumed ?x) (never-true ?x))
            :effect (dummy-out ?x)))
    )";

    std::string prob_str = "(define (problem p-bfg) (:domain bwd-fact-gate-v26)\n  (:objects ";
    prob_str.append(obj_list("s", 12));
    prob_str.append("- step\n            ");
    prob_str.append(obj_list("x", 4600));
    prob_str.append("- item)\n  (:init\n    (at s0)\n");
    for (int i = 0; i < 11; ++i) {
        prob_str.append("    (edge s" + std::to_string(i) + " s" + std::to_string(i + 1) + ")\n");
    }
    // 4,600 irrelevant initial fluent `(trace x_i)` facts (not goal-only because consume-trace reads trace!)
    for (int i = 0; i < 4600; ++i) {
        prob_str.append("    (trace x" + std::to_string(i) + ")\n");
    }
    // Only 3 items have `(mark x_i)` -> 3 irrelevant ops vs 11 relevant ops (3/14 = 21% < 50%!)
    prob_str.append("    (mark x0) (mark x1) (mark x2)\n"
                    "  )\n  (:goal (at s11)))\n");

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto dom = parse_domain_str(dom_str2);
    auto prob = parse_problem_str(prob_str);

    Task t_v25 = ground_task(dom, prob, guard, true, /*v22_bwd_prune=*/true, /*v23_bwd_gate=*/true,
                             true, true, true, nullptr, /*v26_ground_split=*/false);
    Task t_v26 = ground_task(dom, prob, guard, true, /*v22_bwd_prune=*/true, /*v23_bwd_gate=*/true,
                             true, true, true, nullptr, /*v26_ground_split=*/true);

    REQ(t_v25.num_base_facts >= 4600,
        "v25 bwd_prune must skip commit when < 50% of operators are irrelevant");
    REQ(t_v26.num_base_facts <= 64,
        "v26 fact-aware commit gate must prune the 4,600 irrelevant trace facts");
    REQ(t_v26.operators.size() == 11ULL,
        "v26 fact-aware bwd_prune must retain all 11 relevant advance ops and drop the 3 dead ops");

    SearchResult res = run_gbfs(t_v26, guard);
    REQ(res.status == SearchStatus::Solved, "fact-pruned task must solve cleanly");
    REQ(verify_grounded_plan(t_v26, res), "plan must verify on v26 pruned task");
    REQ(verify_grounded_plan(t_v25, res), "plan must verify on v25 unpruned task");

    // 3b. Large absolute op reduction commit gate (num_ops >= 32,768, removed >= 16,384,
    //     rel_ops <= 0.75 * num_ops, while rel_ops > 0.50 * num_ops and nf_sz < 4096).
    {
        const std::string dom_abs = R"(
            (define (domain bwd-abs-op-gate-v26)
              (:requirements :strips :typing)
              (:types tag)
              (:predicates
                (rel-a ?x - tag)
                (rel-b ?y - tag)
                (dead-a ?x - tag)
                (dead-b ?y - tag)
                (goal-flag)
                (dead-flag)
                (never-flag)
                (dummy-flag))
              (:action rel-op
                :parameters (?x ?y - tag)
                :precondition (and (rel-a ?x) (rel-b ?y))
                :effect (goal-flag))
              (:action dead-op
                :parameters (?x ?y - tag)
                :precondition (and (dead-a ?x) (dead-b ?y))
                :effect (dead-flag))
              (:action dummy-read
                :parameters ()
                :precondition (and (dead-flag) (never-flag))
                :effect (dummy-flag)))
        )";
        // 150*150 = 22,500 relevant ops + 135*135 = 18,225 dead ops -> total 40,725 ops (>= 32,768),
        // removed = 18,225 (>= 16,384), 22,500/40,725 = 55.2% (<= 75% and > 50%!), nf_sz << 4096!
        std::string prob_abs = "(define (problem p-abs) (:domain bwd-abs-op-gate-v26)\n  (:objects ";
        prob_abs.append(obj_list("t", 150) + "- tag)\n  (:init\n");
        for (int i = 0; i < 150; ++i) {
            prob_abs.append("    (rel-a t" + std::to_string(i) + ") (rel-b t" + std::to_string(i) + ")\n");
        }
        for (int i = 0; i < 135; ++i) {
            prob_abs.append("    (dead-a t" + std::to_string(i) + ") (dead-b t" + std::to_string(i) + ")\n");
        }
        prob_abs.append("  )\n  (:goal (goal-flag)))\n");

        ResourceGuard g2(15.0, fixture_memory_mb(512));
        auto da = parse_domain_str(dom_abs);
        auto pa = parse_problem_str(prob_abs);
        Task ta_v25 = ground_task(da, pa, g2, true, true, true, true, true, true, nullptr, false);
        Task ta_v26 = ground_task(da, pa, g2, true, true, true, true, true, true, nullptr, true);
        REQ(ta_v25.operators.size() == 40725ULL,
            "v25 must skip bwd_prune when > 50% of ops are relevant (22,500 / 40,725)");
        REQ(ta_v26.operators.size() == 22500ULL,
            "v26 large-abs-op-reduction gate must prune all 18,225 dead ops");
    }
}

// ============================================================================
// 4. 0-Variable Separator Arity-4 Cartesian Product Splitting + Desugaring
//    (Unit-Cost, Action-Cost, and Unsolvable Adversarial Check)
// ============================================================================
void test_v26_zero_var_arity4_splitting() {
    auto build_dom = [](bool with_costs) -> std::string {
        std::string d =
            "(define (domain split-0var-a4-v26)\n"
            "  (:requirements :strips :typing :negative-preconditions";
        if (with_costs) d.append(" :action-costs");
        d.append(")\n"
                 "  (:types left right)\n"
                 "  (:predicates\n"
                 "    (left-ok ?a ?b - left)\n"
                 "    (right-ok ?c ?d - right)\n"
                 "    (done-left ?a ?b - left)\n"
                 "    (done-right ?c ?d - right))\n");
        if (with_costs) {
            d.append("  (:functions (total-cost) (pair-cost ?a ?b - left))\n");
        }
        d.append("  (:action pair-dispatch\n"
                 "    :parameters (?a ?b - left ?c ?d - right)\n"
                 "    :precondition (and (left-ok ?a ?b) (right-ok ?c ?d)\n"
                 "                       (not (done-left ?a ?b)) (not (done-right ?c ?d)))\n"
                 "    :effect (and (not (left-ok ?a ?b))\n"
                 "                 (not (right-ok ?c ?d))\n"
                 "                 (done-left ?a ?b)\n"
                 "                 (done-right ?c ?d)\n");
        if (with_costs) {
            d.append("                 (increase (total-cost) (pair-cost ?a ?b))\n");
        }
        d.append("    )))\n");
        return d;
    };

    auto build_prob = [](bool with_costs, bool solvable) -> std::string {
        // 8x8 = 64 left pairs, 8x8 = 64 right pairs -> est_all = 4096 (in [2048, 8192]!),
        // while 0-var split gives 64 + 64 = 128 ops (ratio = 0.03125 <= 0.15, only 1 lock fact!).
        std::string p = "(define (problem p-0v) (:domain split-0var-a4-v26)\n  (:objects ";
        p.append(obj_list("l", 8));
        p.append("- left ");
        p.append(obj_list("r", 8));
        p.append("- right)\n  (:init\n");
        if (with_costs) p.append("    (= (total-cost) 0)\n");
        for (int a = 0; a < 8; ++a) {
            for (int b = 0; b < 8; ++b) {
                p.append("    (left-ok l" + std::to_string(a) + " l" + std::to_string(b) + ")\n");
                if (with_costs) {
                    p.append("    (= (pair-cost l" + std::to_string(a) + " l" + std::to_string(b) + ") 13)\n");
                }
            }
        }
        if (solvable) {
            for (int c = 0; c < 8; ++c) {
                for (int d = 0; d < 8; ++d) {
                    p.append("    (right-ok r" + std::to_string(c) + " r" + std::to_string(d) + ")\n");
                }
            }
        } else {
            // Leave r0 r0 missing from right-ok so goal (done-right r0 r0) is unreachable,
            // while keeping 63 right pairs so unsplit grounding still exceeds the 500-op cap.
            for (int c = 0; c < 8; ++c) {
                for (int d = 0; d < 8; ++d) {
                    if (c == 0 && d == 0) continue;
                    p.append("    (right-ok r" + std::to_string(c) + " r" + std::to_string(d) + ")\n");
                }
            }
        }
        p.append("  )\n  (:goal (and (done-left l0 l1) (done-right r0 r0)))");
        if (with_costs) p.append("\n  (:metric minimize (total-cost))");
        p.append(")\n");
        return p;
    };

    // 4a. Unit-cost & 4b. Action-cost solvable checks
    for (bool with_costs : {false, true}) {
        auto dom = parse_domain_str(build_dom(with_costs));
        auto prob = parse_problem_str(build_prob(with_costs, true));

        // Verify v25 cannot split arity-4 / est=4096 under 500-op cap
        {
            ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/500);
            SplitActionPlanMap smap_v25;
            bool threw_v25 = false;
            try {
                (void)ground_task(dom, prob, guard_cap, true, false, true, true, true, true,
                                  &smap_v25, /*v26_ground_split=*/false);
            } catch (const ResourceLimitException&) {
                threw_v25 = true;
            }
            REQ(threw_v25 && !smap_v25.active(),
                "v25 must NOT split arity-4 / est=4096 schema under 500-op cap");
        }

        // Verify v26 splits via 0-variable separator and solves with exact cost
        {
            ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/500);
            ResourceGuard guard_big(10.0, fixture_memory_mb(512));
            SplitActionPlanMap smap;
            Task t_split = ground_task(dom, prob, guard_cap, true, false, true, true, true, true,
                                       &smap, /*v26_ground_split=*/true);
            Task t_orig = ground_task(dom, prob, guard_big, true, false, true, true, true, true,
                                      nullptr, /*v26_ground_split=*/true);

            REQ(smap.active() && smap.entries.size() == 1ULL,
                "v26 must split arity-4 0-var Cartesian product schema");
            const auto& e = smap.entries[0];
            REQ(e.orig_name == "pair-dispatch" && e.split3_name.empty(),
                "0-var Cartesian split must be a 2-step split of pair-dispatch");
            std::unordered_set<int> p1(e.split1_param_map.begin(), e.split1_param_map.end());
            int shared = 0;
            for (int p : e.split2_param_map) {
                if (p1.contains(p)) ++shared;
            }
            REQ(shared == 0, "0-var separator must share 0 interface parameters between split1 and split2");
            REQ(t_split.operators.size() < t_orig.operators.size() / 4ULL,
                "0-var split must dramatically compress grounded operator count");

            SearchResult res = run_gbfs(t_split, guard_big);
            REQ(res.status == SearchStatus::Solved, "0-var split task must solve cleanly");
            REQ(verify_grounded_plan(t_split, res), "raw 0-var split plan must verify on split task");
            const double expected_cost = with_costs ? 13.0 : 1.0;
            REQ(std::abs(res.plan_cost - expected_cost) < 1e-6,
                "0-var split must preserve exact unit/action cost");
            REQ(desugar_split_plan(smap, res.plan),
                "desugar_split_plan must collapse 0-var split plan cleanly");
            REQ(res.plan.size() == 1ULL, "desugared 0-var plan must have exactly 1 original action");
            REQ(verify_grounded_plan(t_orig, res),
                "desugared 0-var plan must verify against original unsplit Task");
        }
    }

    // 4c. Unsolvable adversarial check (unit-cost): split task must prove Unsolvable
    {
        auto dom = parse_domain_str(build_dom(false));
        auto prob_u = parse_problem_str(build_prob(false, false));
        ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/500);
        ResourceGuard guard_big(10.0, fixture_memory_mb(512));
        SplitActionPlanMap smap_u;
        Task t_split_u = ground_task(dom, prob_u, guard_cap, true, false, true, true, true, true,
                                     &smap_u, /*v26_ground_split=*/true);
        REQ(smap_u.active(), "unsolvable arity-4 0-var task must still split");
        SearchResult res_u = run_gbfs(t_split_u, guard_big);
        REQ(res_u.status == SearchStatus::Unsolvable,
            "unsolvable 0-var split task must soundly prove Unsolvable");
    }
}

// ============================================================================
// 5. 2-Variable Interface Treewidth-2 Splitting (4-Cycle Primal Graph +
//    Tight Static Pair Bound + Crossing `neq` + Negative Precondition)
// ============================================================================
void test_v26_two_var_treewidth2_splitting() {
    // 4-cycle primal graph: ?a - ?b - ?c - ?d - ?a, plus static diagonal `(diag ?a ?c)`
    // restricting the 2-var interface `I = {?a, ?c}` to a compact pair set (<= 256),
    // crossing inequality `(not (= ?b ?d))`, negative fluent precondition `(not (blocked ?d))`,
    // and explicit action cost 17.
    // Removing ANY 0 or 1 parameter leaves a connected graph -> ONLY a 2-var separator works!
    const std::string dom_str = R"(
        (define (domain split-tw2-cycle-v26)
          (:requirements :strips :typing :equality :negative-preconditions :action-costs)
          (:types node)
          (:predicates
            (token)
            (diag ?a ?c - node)
            (e-ab ?a ?b - node)
            (e-bc ?b ?c - node)
            (e-cd ?c ?d - node)
            (e-da ?d ?a - node)
            (ready-b ?b - node)
            (ready-d ?d - node)
            (blocked ?d - node)
            (done-b ?b - node)
            (done-d ?d - node))
          (:functions (total-cost))
          (:action cycle-op
            :parameters (?a ?b ?c ?d - node)
            :precondition (and (token)
                               (diag ?a ?c)
                               (e-ab ?a ?b) (e-bc ?b ?c)
                               (e-cd ?c ?d) (e-da ?d ?a)
                               (ready-b ?b) (ready-d ?d)
                               (not (done-b ?b)) (not (done-d ?d))
                               (not (blocked ?d))
                               (not (= ?b ?d)))
            :effect (and (not (token))
                         (not (ready-b ?b))
                         (not (ready-d ?d))
                         (done-b ?b)
                         (done-d ?d)
                         (increase (total-cost) 17))))
    )";

    auto build_prob = [](bool allow_distinct_goal_bd, bool block_goal_d) -> std::string {
        // Objects:
        //   anchor nodes n0..n21 (22 nodes -> raw 22*22 = 484 > 256, tightened by `diag` to 11 pairs!),
        //   distractor side nodes n22..n51 (30 nodes on pairs i=0..9 -> 10*30*29 = 8,700 > 8,192 ops),
        //   isolated goal lane on pair (n10, n21) connecting ONLY goal_b (n52 or n53) and n53!
        //   2-var split has ~10*30 + 10*30 + 30 = ~630 ops << 8,700!
        std::string p = "(define (problem p-tw2) (:domain split-tw2-cycle-v26)\n  (:objects ";
        p.append(obj_list("n", 54));
        p.append("- node)\n  (:init (= (total-cost) 0) (token)\n");

        // 10 distractor diagonal pairs (n0,n11)..(n9,n20)
        for (int i = 0; i < 10; ++i) {
            const std::string a = "n" + std::to_string(i);
            const std::string c = "n" + std::to_string(11 + i);
            p.append("    (diag " + a + " " + c + ")\n");
            for (int s = 22; s < 52; ++s) {
                const std::string sn = "n" + std::to_string(s);
                p.append("    (e-ab " + a + " " + sn + ") (e-bc " + sn + " " + c + ")\n");
                p.append("    (e-cd " + c + " " + sn + ") (e-da " + sn + " " + a + ")\n");
            }
        }
        // Dedicated isolated 11th goal lane on pair (n10, n21):
        //   - For ?b: ONLY goal_b (n52 when distinct, or n53 when forced equal to ?d = n53)
        //   - For ?d: ONLY n53 (and optionally blocked)
        const std::string goal_b = allow_distinct_goal_bd ? "n52" : "n53";
        p.append("    (diag n10 n21)\n");
        p.append("    (e-ab n10 " + goal_b + ") (e-bc " + goal_b + " n21)\n");
        p.append("    (e-cd n21 n53) (e-da n53 n10)\n");

        for (int s = 22; s < 54; ++s) {
            const std::string sn = "n" + std::to_string(s);
            p.append("    (ready-b " + sn + ") (ready-d " + sn + ")\n");
        }
        if (block_goal_d) {
            p.append("    (blocked n53)\n");
        }
        p.append("  )\n  (:goal (and (done-b " + goal_b + ") (done-d n53)))\n"
                 "  (:metric minimize (total-cost)))\n");
        return p;
    };

    auto dom = parse_domain_str(dom_str);

    // 5a. Solvable 4-cycle with 2-var interface + crossing neq + negative pre
    {
        auto prob = parse_problem_str(build_prob(true, false));

        // v25 (only 0/1-var cuts) cannot split a 4-cycle and hits the 2,000-op cap
        {
            ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/2000);
            SplitActionPlanMap smap_v25;
            bool threw_v25 = false;
            try {
                (void)ground_task(dom, prob, guard_cap, true, false, true, true, true, true,
                                  &smap_v25, /*v26_ground_split=*/false);
            } catch (const ResourceLimitException&) {
                threw_v25 = true;
            }
            REQ(threw_v25 && !smap_v25.active(),
                "v25 (|I| <= 1) must NOT be able to split a 4-cycle primal graph");
        }

        // v26 splits via 2-var interface I = {?a, ?c} (with pair_bound tightened by `diag`!)
        {
            ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/2000);
            ResourceGuard guard_big(10.0, fixture_memory_mb(512));
            SplitActionPlanMap smap;
            Task t_split = ground_task(dom, prob, guard_cap, true, false, true, true, true, true,
                                       &smap, /*v26_ground_split=*/true);
            Task t_orig = ground_task(dom, prob, guard_big, true, false, true, true, true, true,
                                      nullptr, /*v26_ground_split=*/true);

            REQ(smap.active() && smap.entries.size() == 1ULL,
                "v26 must split 4-cycle action via 2-variable interface");
            const auto& e = smap.entries[0];
            REQ(e.orig_name == "cycle-op", "split entry must correspond to cycle-op");
            REQ(!e.split3_name.empty(),
                "crossing (not (= ?b ?d)) across 2-var interface must emit a 3-step split3 unlock");
            std::unordered_set<int> p1(e.split1_param_map.begin(), e.split1_param_map.end());
            int shared = 0;
            for (int p : e.split2_param_map) {
                if (p1.contains(p)) ++shared;
            }
            REQ(shared == 2, "4-cycle split must use a 2-variable interface (2 shared params)");
            REQ(t_split.operators.size() < t_orig.operators.size() / 4ULL,
                "2-var split must drastically reduce grounded operators vs unsplit");

            SearchResult res = run_gbfs(t_split, guard_big);
            REQ(res.status == SearchStatus::Solved, "2-var 4-cycle split task must solve");
            REQ(res.plan.size() == 3ULL, "3-step crossing-neq split plan must have 3 split actions");
            REQ(verify_grounded_plan(t_split, res), "raw 2-var split plan must verify on split task");
            REQ(std::abs(res.plan_cost - 17.0) < 1e-6,
                "2-var split must preserve exact action cost 17.0");

            // Adversarial desugar check: corrupting a shared interface arg in split2 must be rejected
            {
                std::vector<std::string> bad_plan = res.plan;
                const std::size_t pos = bad_plan[1].find("n21");
                REQ(pos != std::string::npos, "split2 must carry shared 2-var interface arg n21");
                bad_plan[1].replace(pos, 3, "n11");
                REQ(!desugar_split_plan(smap, bad_plan),
                    "desugar_split_plan must reject mismatched 2-var interface arguments");
            }

            REQ(desugar_split_plan(smap, res.plan),
                "desugar_split_plan must collapse 2-var 3-step plan cleanly");
            REQ(res.plan.size() == 1ULL, "desugared 2-var plan must have 1 original cycle-op action");
            REQ(verify_grounded_plan(t_orig, res),
                "desugared 2-var plan must verify against original unsplit Task");
        }
    }

    // 5b. Adversarial unsolvable: forced ?b == ?d == n49 violates crossing (not (= ?b ?d))
    {
        auto prob_eq = parse_problem_str(build_prob(false, false));
        ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/2000);
        ResourceGuard guard_big(10.0, fixture_memory_mb(512));
        SplitActionPlanMap smap_u;
        Task t_u = ground_task(dom, prob_eq, guard_cap, true, false, true, true, true, true,
                               &smap_u, /*v26_ground_split=*/true);
        REQ(smap_u.active(), "unsolvable crossing-neq 2-var instance must still split");
        REQ(run_gbfs(t_u, guard_big).status == SearchStatus::Unsolvable,
            "2-var crossing-neq lock must soundly prove Unsolvable when ?b == ?d");
    }

    // 5c. Adversarial unsolvable: (blocked n49) violates negative precondition (not (blocked ?d))
    {
        auto prob_blk = parse_problem_str(build_prob(true, true));
        ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/2000);
        ResourceGuard guard_big(10.0, fixture_memory_mb(512));
        SplitActionPlanMap smap_b;
        Task t_b = ground_task(dom, prob_blk, guard_cap, true, false, true, true, true, true,
                               &smap_b, /*v26_ground_split=*/true);
        REQ(smap_b.active(), "blocked negative-precondition 2-var instance must still split");
        REQ(run_gbfs(t_b, guard_big).status == SearchStatus::Unsolvable,
            "2-var split must preserve negative precondition (not (blocked ?d)) and prove Unsolvable");
    }

    // 5d. 2-var interface where tightening requires projecting a 3-ary static predicate `(tri ?a ?c ?b)`
    //     (raw dom_size[a]*dom_size[c] = 400 > 256, tri has 300 valid tuples > 256, but only
    //      10 distinct (?a, ?c) pairs <= 256!).
    {
        const std::string dom_tri = R"(
            (define (domain split-tw2-triproj-v26)
              (:requirements :strips :typing :negative-preconditions)
              (:types node)
              (:predicates
                (tri-ab ?a ?c ?b - node)
                (tri-cd ?a ?c ?d - node)
                (r-b ?b - node)
                (r-d ?d - node)
                (g-b ?b - node)
                (g-d ?d - node))
              (:action tri-join
                :parameters (?a ?b ?c ?d - node)
                :precondition (and (tri-ab ?a ?c ?b) (tri-cd ?a ?c ?d)
                                   (r-b ?b) (r-d ?d)
                                   (not (g-b ?b)) (not (g-d ?d)))
                :effect (and (not (r-b ?b)) (not (r-d ?d))
                             (g-b ?b) (g-d ?d))))
        )";
        // 20 values for ?a (n0..n19), 20 values for ?c (n20..n39) -> raw product 400 > 256!
        // 10 pairs (n0,n20)..(n9,n29) each paired with 30 side nodes n40..n69 ->
        //   tri-ab has 300 valid tuples (> 256!), tri-cd has 300 valid tuples (> 256!),
        //   projection onto (?a, ?c) has ONLY 10 distinct pairs (<= 256)!
        //   Unsplit = 10 * 30 * 30 = 9,000 > 8,192; 2-var split = 300 + 300 = 600 ops!
        std::string prob_tri = "(define (problem p-tri) (:domain split-tw2-triproj-v26)\n  (:objects ";
        prob_tri.append(obj_list("n", 70) + "- node)\n  (:init\n");
        for (int i = 0; i < 10; ++i) {
            const std::string a = "n" + std::to_string(i);
            const std::string c = "n" + std::to_string(20 + i);
            for (int s = 40; s < 70; ++s) {
                const std::string sn = "n" + std::to_string(s);
                prob_tri.append("    (tri-ab " + a + " " + c + " " + sn + ")\n");
                prob_tri.append("    (tri-cd " + a + " " + c + " " + sn + ")\n");
            }
        }
        // Make n10..n19 and n30..n39 appear in 1-tuple noise? No, AC-3 tightens ?a to 10 and ?c to 10
        // unless 10 more pairs exist! Give 20 distinct ?a (n0..n19) and 20 distinct ?c (n20..n39) via
        // 20 disjoint pairs (n0,n20)..(n19,n39), so AC-3 dom_size[a]=20, dom_size[c]=20 (raw 400 > 256!),
        // tri-ab has 20*22 = 440 tuples (> 256!), projection onto (?a,?c) has 20 distinct pairs (<= 256)!
        for (int i = 10; i < 20; ++i) {
            const std::string a = "n" + std::to_string(i);
            const std::string c = "n" + std::to_string(20 + i);
            for (int s = 40; s < 62; ++s) {
                const std::string sn = "n" + std::to_string(s);
                prob_tri.append("    (tri-ab " + a + " " + c + " " + sn + ")\n");
                prob_tri.append("    (tri-cd " + a + " " + c + " " + sn + ")\n");
            }
        }
        for (int s = 40; s < 70; ++s) {
            const std::string sn = "n" + std::to_string(s);
            prob_tri.append("    (r-b " + sn + ") (r-d " + sn + ")\n");
        }
        prob_tri.append("  )\n  (:goal (and (g-b n40) (g-d n69))))\n");

        auto dt = parse_domain_str(dom_tri);
        auto pt = parse_problem_str(prob_tri);
        ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/2000);
        ResourceGuard guard_big(10.0, fixture_memory_mb(512));
        SplitActionPlanMap smap_tri;
        Task t_tri = ground_task(dt, pt, guard_cap, true, false, true, true, true, true,
                                 &smap_tri, /*v26_ground_split=*/true);
        Task t_tri_orig = ground_task(dt, pt, guard_big, true, false, true, true, true, true,
                                      nullptr, /*v26_ground_split=*/true);
        REQ(smap_tri.active() && smap_tri.entries.size() == 1ULL,
            "3-ary static projection must tighten 2-var pair_bound from 400 -> 20 <= 256 and split");
        REQ(t_tri.operators.size() < 1500ULL && t_tri_orig.operators.size() > 10000ULL,
            "3-ary projected 2-var split must compress >10,000 ops down to <1,500 ops");
        SearchResult res = run_gbfs(t_tri, guard_big);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(t_tri, res),
            "3-ary projected 2-var split task must solve and verify");
        REQ(desugar_split_plan(smap_tri, res.plan) && res.plan.size() == 1ULL &&
                verify_grounded_plan(t_tri_orig, res),
            "3-ary projected 2-var split plan must desugar and verify on original Task");
    }
}

// ============================================================================
// 6. Reactive-Only Generalized Splitting (No Proactive Rewrite Below 1M Ops;
//    Hard-Cap & kSplitTriggerOps Reactive 0/1/2-Var Splitting)
// ============================================================================
void test_v26_reactive_split_trigger_no_proactive() {
    const std::string dom_str = R"(
        (define (domain reactive-split-v26)
          (:requirements :strips :typing :negative-preconditions)
          (:types a b c d)
          (:predicates
            (p-ab ?x - a ?y - b)
            (p-cd ?z - c ?w - d)
            (done-ab ?x - a ?y - b)
            (done-cd ?z - c ?w - d))
          (:action mega-join
            :parameters (?x - a ?y - b ?z - c ?w - d)
            :precondition (and (p-ab ?x ?y) (p-cd ?z ?w)
                               (not (done-ab ?x ?y)) (not (done-cd ?z ?w)))
            :effect (and (not (p-ab ?x ?y)) (not (p-cd ?z ?w))
                         (done-ab ?x ?y) (done-cd ?z ?w))))
    )";

    auto build_prob = [](int na, int nb, int nc, int nd) -> std::string {
        std::string p = "(define (problem p-react) (:domain reactive-split-v26)\n  (:objects ";
        p.append(obj_list("a", na) + "- a ");
        p.append(obj_list("b", nb) + "- b ");
        p.append(obj_list("c", nc) + "- c ");
        p.append(obj_list("d", nd) + "- d)\n  (:init\n");
        for (int i = 0; i < na; ++i) {
            for (int j = 0; j < nb; ++j) {
                p.append("    (p-ab a" + std::to_string(i) + " b" + std::to_string(j) + ")\n");
            }
        }
        for (int i = 0; i < nc; ++i) {
            for (int j = 0; j < nd; ++j) {
                p.append("    (p-cd c" + std::to_string(i) + " d" + std::to_string(j) + ")\n");
            }
        }
        p.append("  )\n  (:goal (and (done-ab a0 b0) (done-cd c0 d0))))\n");
        return p;
    };

    auto dom = parse_domain_str(dom_str);

    // 6a. Medium-large task (10 * 32 * 10 * 32 = 102,400 ops << 1,000,000 kSplitTriggerOps):
    //     With default generous ResourceGuard (2,000,000 op limit), v26 MUST NOT proactively
    //     rewrite tasks grounding cleanly below 1,000,000 ops!
    auto prob_med = parse_problem_str(build_prob(10, 32, 10, 32));
    {
        ResourceGuard guard(15.0, fixture_memory_mb(1024));
        SplitActionPlanMap smap_unsplit;
        Task t_unsplit = ground_task(dom, prob_med, guard, true, false, true, true, true, true,
                                     &smap_unsplit, /*v26_ground_split=*/true);
        REQ(!smap_unsplit.active(),
            "v26 reactive-only splitter must NOT proactively rewrite tasks below 1,000,000 ops");
        REQ(t_unsplit.operators.size() == 102400ULL,
            "unsplit grounding below 1M ops must produce exact 102,400 ops");

        // 6b. Same 102,400-op task under hard operator cap (50,000 ops):
        //     - v26 reactively splits arity-4 0-var schema down to < 2,000 ops!
        //     - v25 cannot split arity-4 and hits ResourceLimitException!
        {
            ResourceGuard guard_cap(15.0, fixture_memory_mb(1024), 1000000, /*max_ground_ops=*/50000);
            SplitActionPlanMap smap_v25;
            bool v25_threw = false;
            try {
                (void)ground_task(dom, prob_med, guard_cap, true, false, true, true, true, true,
                                  &smap_v25, /*v26_ground_split=*/false);
            } catch (const ResourceLimitException&) {
                v25_threw = true;
            }
            REQ(v25_threw && !smap_v25.active(),
                "v25 must NOT split arity-4 schema under hard operator cap");
        }
        {
            ResourceGuard guard_cap(15.0, fixture_memory_mb(1024), 1000000, /*max_ground_ops=*/50000);
            SplitActionPlanMap smap_cap;
            Task t_cap = ground_task(dom, prob_med, guard_cap, true, false, true, true, true, true,
                                     &smap_cap, /*v26_ground_split=*/true);
            REQ(smap_cap.active(),
                "v26 must reactively split arity-4 0-var schema when hard operator cap is hit");
            REQ(t_cap.operators.size() < 2000ULL,
                "reactive hard-cap split must compress 102,400 ops down to < 2,000 split ops");

            SearchResult res = run_gbfs(t_cap, guard);
            REQ(res.status == SearchStatus::Solved, "reactively split task must solve cleanly");
            REQ(verify_grounded_plan(t_cap, res), "raw reactive split plan must verify");
            REQ(std::abs(res.plan_cost - 1.0) < 1e-6, "unit-cost reactive split must preserve cost 1.0");
            REQ(desugar_split_plan(smap_cap, res.plan), "reactive split plan must desugar cleanly");
            REQ(res.plan.size() == 1ULL, "desugared reactive plan must have 1 original mega-join action");
            REQ(verify_grounded_plan(t_unsplit, res),
                "desugared reactive plan must verify against full 102,400-op original Task");
        }
    }

    // 6c. Huge task exceeding kSplitTriggerOps (32 * 32 * 32 * 32 = 1,048,576 > 1,000,000 ops)
    //     under default generous ResourceGuard (max_ground_ops = 2,000,000):
    //     v26 must trigger reactively at kSplitTriggerOps and compress to 2,048 split ops!
    {
        auto prob_huge = parse_problem_str(build_prob(32, 32, 32, 32));
        ResourceGuard guard(20.0, fixture_memory_mb(2048));
        SplitActionPlanMap smap_huge;
        Task t_huge = ground_task(dom, prob_huge, guard, true, false, true, true, true, true,
                                  &smap_huge, /*v26_ground_split=*/true);
        REQ(smap_huge.active(),
            "v26 must reactively split when grounding crosses kSplitTriggerOps = 1,000,000");
        REQ(t_huge.operators.size() <= 4096ULL,
            "reactive kSplitTriggerOps split must compress 1,048,576 ops down to 2,048 split ops");

        SearchResult res = run_gbfs(t_huge, guard);
        REQ(res.status == SearchStatus::Solved, "reactive >1M split task must solve cleanly");
        REQ(verify_grounded_plan(t_huge, res), "raw reactive >1M split plan must verify");
        REQ(std::abs(res.plan_cost - 1.0) < 1e-6, "reactive >1M unit-cost split must preserve cost 1.0");
        REQ(desugar_split_plan(smap_huge, res.plan), "reactive >1M split plan must desugar cleanly");
        REQ(res.plan.size() == 1ULL, "desugared >1M plan must have 1 original mega-join action");
    }

    // 6d. Small task (4 * 5 * 4 * 5 = 400 ops): remains completely untouched!
    {
        auto prob_small = parse_problem_str(build_prob(4, 5, 4, 5));
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        SplitActionPlanMap smap_small;
        Task t_small = ground_task(dom, prob_small, guard, true, false, true, true, true, true,
                                   &smap_small, /*v26_ground_split=*/true);
        REQ(!smap_small.active(),
            "reactive splitter must NOT touch small tasks");
        REQ(t_small.operators.size() == 400ULL,
            "small task must keep exact 400 unsplit ops");
        SearchResult res = run_gbfs(t_small, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(t_small, res),
            "untouched small task must solve and verify cleanly");
    }
}

// ============================================================================
// 7. Adversarial Crossing-neq Singleton AC-3 Soundness Test (Two-Phase AC-3)
// ============================================================================
void test_v26_crossing_neq_singleton_ac3_soundness() {
    // 8-parameter 2-var-splittable action with `(= ?d1 val_a)` and crossing `(not (= ?d1 ?d2))`.
    // Single-phase AC-3 previously stripped `val_a` from `?d2` using the crossing `neq` itself,
    // causing `domains_overlap(?d1, ?d2)` to return false and silently dropping the crossing `neq`!
    // Two-phase AC-3 (Phi_base first) MUST emit `(not (= ?d2 val_a))` on the half owning `?d2`
    // (with no s3 needed), forbidding ANY grounding with `?d2 = val_a`!
    auto split_tokens = [](std::string_view sv) -> std::vector<std::string> {
        std::vector<std::string> out;
        std::size_t i = 0;
        while (i < sv.size()) {
            while (i < sv.size() && sv[i] == ' ') ++i;
            const std::size_t s = i;
            while (i < sv.size() && sv[i] != ' ') ++i;
            if (i > s) out.emplace_back(sv.substr(s, i - s));
        }
        return out;
    };

    // 7a. Direct `(= ?d1 val_a)` singleton in s1 -> `extra_pre2_neq_const` in s2
    {
        const std::string dom_str = R"(
            (define (domain split-sing-neq-v26)
              (:requirements :strips :typing :equality :negative-preconditions)
              (:types anchor side)
              (:constants val_a - side)
              (:predicates
                (token)
                (diag ?i1 ?i2 - anchor)
                (l-c1 ?i1 - anchor ?a1 - side)
                (l-c2 ?i2 - anchor ?a2 - side)
                (l-tri ?a1 ?a2 ?d1 - side)
                (r-c1 ?i1 - anchor ?b1 - side)
                (r-c2 ?i2 - anchor ?b2 - side)
                (r-tri ?b1 ?b2 ?d2 - side)
                (ready-l ?a1 ?a2 ?d1 - side)
                (ready-r ?b1 ?b2 ?d2 - side)
                (done-l ?a1 ?a2 ?d1 - side)
                (done-r ?b1 ?b2 ?d2 - side))
              (:action bridge-op
                :parameters (?i1 ?i2 - anchor ?a1 ?a2 ?d1 - side ?b1 ?b2 ?d2 - side)
                :precondition (and (token)
                                   (diag ?i1 ?i2)
                                   (l-c1 ?i1 ?a1) (l-c2 ?i2 ?a2) (l-tri ?a1 ?a2 ?d1)
                                   (r-c1 ?i1 ?b1) (r-c2 ?i2 ?b2) (r-tri ?b1 ?b2 ?d2)
                                   (ready-l ?a1 ?a2 ?d1) (ready-r ?b1 ?b2 ?d2)
                                   (= ?d1 val_a)
                                   (not (= ?d1 ?d2)))
                :effect (and (not (token))
                             (not (ready-l ?a1 ?a2 ?d1))
                             (not (ready-r ?b1 ?b2 ?d2))
                             (done-l ?a1 ?a2 ?d1)
                             (done-r ?b1 ?b2 ?d2))))
        )";

        auto build_prob = [](const std::string& goal_d2) -> std::string {
            // 10 anchor pairs (i0,j0)..(i9,j9).
            // Left:  6 a1 (s0..s5) x 5 a2 (s0..s4) x 1 d1 (val_a) = 30 per pair -> est1 = 300.
            // Right: 5 b1 (s0..s4) x 4 b2 (s0..s3) x 3 d2 (val_a, s1, s2; 2 valid after != val_a)
            //        = 40 valid per pair -> est2 = 400.
            // Unsplit: 10 * 30 * 40 = 12,000 > 8,192; 2-var split: 300 + 400 = 700 ops!
            std::string p = "(define (problem p-sneq) (:domain split-sing-neq-v26)\n  (:objects ";
            p.append(obj_list("i", 10) + obj_list("j", 10) + "- anchor ");
            p.append(obj_list("s", 6) + "- side)\n  (:init (token)\n");
            for (int k = 0; k < 10; ++k) {
                const std::string i1 = "i" + std::to_string(k);
                const std::string i2 = "j" + std::to_string(k);
                p.append("    (diag " + i1 + " " + i2 + ")\n");
                for (int a1 = 0; a1 < 6; ++a1) {
                    p.append("    (l-c1 " + i1 + " s" + std::to_string(a1) + ")\n");
                }
                for (int a2 = 0; a2 < 5; ++a2) {
                    p.append("    (l-c2 " + i2 + " s" + std::to_string(a2) + ")\n");
                }
                for (int b1 = 0; b1 < 5; ++b1) {
                    p.append("    (r-c1 " + i1 + " s" + std::to_string(b1) + ")\n");
                }
                for (int b2 = 0; b2 < 4; ++b2) {
                    p.append("    (r-c2 " + i2 + " s" + std::to_string(b2) + ")\n");
                }
            }
            for (int a1 = 0; a1 < 6; ++a1) {
                for (int a2 = 0; a2 < 5; ++a2) {
                    p.append("    (l-tri s" + std::to_string(a1) + " s" + std::to_string(a2) + " val_a)"
                             " (ready-l s" + std::to_string(a1) + " s" + std::to_string(a2) + " val_a)\n");
                }
            }
            const std::vector<std::string> d2_vals{"val_a", "s1", "s2"};
            for (int b1 = 0; b1 < 5; ++b1) {
                for (int b2 = 0; b2 < 4; ++b2) {
                    for (const auto& dv : d2_vals) {
                        p.append("    (r-tri s" + std::to_string(b1) + " s" + std::to_string(b2) +
                                 " " + dv + ")"
                                 " (ready-r s" + std::to_string(b1) + " s" + std::to_string(b2) +
                                 " " + dv + ")\n");
                    }
                }
            }
            p.append("  )\n  (:goal (and (done-l s0 s0 val_a) (done-r s0 s0 " + goal_d2 + "))))\n");
            return p;
        };

        auto dom = parse_domain_str(dom_str);

        // Solvable goal with ?d2 = s1 (!= val_a):
        {
            auto prob_ok = parse_problem_str(build_prob("s1"));
            ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/2000);
            ResourceGuard guard_big(10.0, fixture_memory_mb(512));
            SplitActionPlanMap smap;
            Task t_split = ground_task(dom, prob_ok, guard_cap, true, false, true, true, true, true,
                                       &smap, /*v26_ground_split=*/true);
            Task t_orig = ground_task(dom, prob_ok, guard_big, true, false, true, true, true, true,
                                      nullptr, /*v26_ground_split=*/true);

            REQ(smap.active() && smap.entries.size() == 1ULL,
                "8-param 2-var singleton crossing-neq schema must split");
            const auto& e = smap.entries[0];
            REQ(e.orig_name == "bridge-op" && e.split3_name.empty(),
                "singleton crossing-neq must compile via unary const neq without emitting s3");

            // Find which split half owns original param index 7 (?d2) and verify ZERO groundings
            // bind ?d2 = val_a!
            std::string d2_act;
            int d2_pos = -1;
            for (std::size_t k = 0; k < e.split2_param_map.size(); ++k) {
                if (e.split2_param_map[k] == 7) {
                    d2_act = e.split2_name;
                    d2_pos = static_cast<int>(k);
                }
            }
            if (d2_pos < 0) {
                for (std::size_t k = 0; k < e.split1_param_map.size(); ++k) {
                    if (e.split1_param_map[k] == 7) {
                        d2_act = e.split1_name;
                        d2_pos = static_cast<int>(k);
                    }
                }
            }
            REQ(d2_pos >= 0, "split entry must map ?d2 (param index 7) to one split half");
            int d2_ops_checked = 0;
            for (std::size_t oi = 0; oi < t_split.operators.size(); ++oi) {
                auto toks = split_tokens(t_split.op_name(static_cast<int>(oi)));
                if (!toks.empty() && toks[0] == d2_act) {
                    ++d2_ops_checked;
                    REQ(toks.size() > static_cast<std::size_t>(1 + d2_pos),
                        "split op must carry expected parameter count");
                    REQ(toks[static_cast<std::size_t>(1 + d2_pos)] != "val_a",
                        "CRITICAL SOUNDNESS: s2 must NEVER ground with ?d2 = val_a");
                }
            }
            REQ(d2_ops_checked == 400, "s2 must ground exact 400 valid operators (excluding val_a)");

            SearchResult res = run_gbfs(t_split, guard_big);
            REQ(res.status == SearchStatus::Solved, "solvable singleton crossing-neq task must solve");
            REQ(verify_grounded_plan(t_split, res), "raw split plan must verify on split Task");
            REQ(desugar_split_plan(smap, res.plan), "split plan must desugar cleanly");
            REQ(res.plan.size() == 1ULL, "desugared plan must have 1 original bridge-op action");
            REQ(verify_grounded_plan(t_orig, res),
                "desugared plan must pass exact concrete validation on ORIGINAL unsplit Task");
        }

        // Adversarial UNSOLVABLE goal requiring ?d2 = val_a (violates `(not (= ?d1 ?d2))`):
        {
            auto prob_bad = parse_problem_str(build_prob("val_a"));
            ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/2000);
            ResourceGuard guard_big(10.0, fixture_memory_mb(512));
            SplitActionPlanMap smap_u;
            Task t_split_u = ground_task(dom, prob_bad, guard_cap, true, false, true, true, true, true,
                                         &smap_u, /*v26_ground_split=*/true);
            REQ(smap_u.active(), "adversarial unsolvable singleton crossing-neq task must still split");
            SearchResult res_u = run_gbfs(t_split_u, guard_big);
            REQ(res_u.status == SearchStatus::Unsolvable,
                "CRITICAL SOUNDNESS: forbidden ?d2 = val_a goal must prove Unsolvable");
        }
    }

    // 7b. Reverse orientation + problem-object singleton deduced via static unary predicate
    //     (exercises `extra_pre1_neq_const` when the smaller half owns ?d2 and the singleton
    //     ?d1 is in g2!).
    {
        const std::string dom_rev = R"(
            (define (domain split-sing-neq-rev-v26)
              (:requirements :strips :typing :equality :negative-preconditions)
              (:types anchor side)
              (:predicates
                (token)
                (diag ?i1 ?i2 - anchor)
                (is-fixed ?d1 - side)
                (l-c1 ?i1 - anchor ?a1 - side)
                (l-c2 ?i2 - anchor ?a2 - side)
                (l-tri ?a1 ?a2 ?d1 - side)
                (r-c1 ?i1 - anchor ?b1 - side)
                (r-c2 ?i2 - anchor ?b2 - side)
                (r-tri ?b1 ?b2 ?d2 - side)
                (ready-l ?a1 ?a2 ?d1 - side)
                (ready-r ?b1 ?b2 ?d2 - side)
                (done-l ?a1 ?a2 ?d1 - side)
                (done-r ?b1 ?b2 ?d2 - side))
              (:action bridge-rev
                :parameters (?i1 ?i2 - anchor ?a1 ?a2 ?d1 - side ?b1 ?b2 ?d2 - side)
                :precondition (and (token)
                                   (diag ?i1 ?i2)
                                   (is-fixed ?d1)
                                   (l-c1 ?i1 ?a1) (l-c2 ?i2 ?a2) (l-tri ?a1 ?a2 ?d1)
                                   (r-c1 ?i1 ?b1) (r-c2 ?i2 ?b2) (r-tri ?b1 ?b2 ?d2)
                                   (ready-l ?a1 ?a2 ?d1) (ready-r ?b1 ?b2 ?d2)
                                   (not (= ?d1 ?d2)))
                :effect (and (not (token))
                             (not (ready-l ?a1 ?a2 ?d1))
                             (not (ready-r ?b1 ?b2 ?d2))
                             (done-l ?a1 ?a2 ?d1)
                             (done-r ?b1 ?b2 ?d2))))
        )";

        auto build_prob_rev = [](const std::string& goal_d2) -> std::string {
            // Left (singleton ?d1 = s0): 8 a1 x 5 a2 x 1 d1 = 40 per pair -> est = 400 (larger -> s2!).
            // Right (?d2 in {s0, s1, s2}, 2 valid): 5 b1 x 3 b2 x 2 d2 = 30 per pair -> est = 300 (smaller -> s1!).
            // Unsplit = 10 * 40 * 30 = 12,000 > 8,192.
            std::string p = "(define (problem p-sneq-rev) (:domain split-sing-neq-rev-v26)\n  (:objects ";
            p.append(obj_list("i", 10) + obj_list("j", 10) + "- anchor ");
            p.append(obj_list("s", 8) + "- side)\n  (:init (token) (is-fixed s0)\n");
            for (int k = 0; k < 10; ++k) {
                const std::string i1 = "i" + std::to_string(k);
                const std::string i2 = "j" + std::to_string(k);
                p.append("    (diag " + i1 + " " + i2 + ")\n");
                for (int a1 = 0; a1 < 8; ++a1) p.append("    (l-c1 " + i1 + " s" + std::to_string(a1) + ")\n");
                for (int a2 = 0; a2 < 5; ++a2) p.append("    (l-c2 " + i2 + " s" + std::to_string(a2) + ")\n");
                for (int b1 = 0; b1 < 5; ++b1) p.append("    (r-c1 " + i1 + " s" + std::to_string(b1) + ")\n");
                for (int b2 = 0; b2 < 3; ++b2) p.append("    (r-c2 " + i2 + " s" + std::to_string(b2) + ")\n");
            }
            for (int a1 = 0; a1 < 8; ++a1) {
                for (int a2 = 0; a2 < 5; ++a2) {
                    p.append("    (l-tri s" + std::to_string(a1) + " s" + std::to_string(a2) + " s0)"
                             " (ready-l s" + std::to_string(a1) + " s" + std::to_string(a2) + " s0)\n");
                }
            }
            for (int b1 = 0; b1 < 5; ++b1) {
                for (int b2 = 0; b2 < 3; ++b2) {
                    for (int dv = 0; dv < 3; ++dv) {
                        p.append("    (r-tri s" + std::to_string(b1) + " s" + std::to_string(b2) +
                                 " s" + std::to_string(dv) + ")"
                                 " (ready-r s" + std::to_string(b1) + " s" + std::to_string(b2) +
                                 " s" + std::to_string(dv) + ")\n");
                    }
                }
            }
            p.append("  )\n  (:goal (and (done-l s0 s0 s0) (done-r s0 s0 " + goal_d2 + "))))\n");
            return p;
        };

        auto dom = parse_domain_str(dom_rev);
        {
            auto prob_ok = parse_problem_str(build_prob_rev("s2"));
            ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/2000);
            ResourceGuard guard_big(10.0, fixture_memory_mb(512));
            SplitActionPlanMap smap;
            Task t_split = ground_task(dom, prob_ok, guard_cap, true, false, true, true, true, true,
                                       &smap, /*v26_ground_split=*/true);
            Task t_orig = ground_task(dom, prob_ok, guard_big, true, false, true, true, true, true,
                                      nullptr, /*v26_ground_split=*/true);
            REQ(smap.active() && smap.entries.size() == 1ULL && smap.entries[0].split3_name.empty(),
                "reverse singleton crossing-neq must split without s3");
            const auto& e = smap.entries[0];
            // ?d2 (param index 7) should be in split1 (smaller side est1 = 300 < 400).
            int d2_pos = -1;
            std::string d2_act;
            for (std::size_t k = 0; k < e.split1_param_map.size(); ++k) {
                if (e.split1_param_map[k] == 7) {
                    d2_act = e.split1_name;
                    d2_pos = static_cast<int>(k);
                }
            }
            REQ(d2_pos >= 0, "reverse orientation must place ?d2 in split1 (exercising extra_pre1_neq_const)");
            int checked = 0;
            for (std::size_t oi = 0; oi < t_split.operators.size(); ++oi) {
                auto toks = split_tokens(t_split.op_name(static_cast<int>(oi)));
                if (!toks.empty() && toks[0] == d2_act) {
                    ++checked;
                    REQ(toks[static_cast<std::size_t>(1 + d2_pos)] != "s0",
                        "CRITICAL SOUNDNESS: split1 must NEVER ground with ?d2 = s0");
                }
            }
            REQ(checked == 300, "split1 must ground exact 300 valid operators (excluding s0)");

            SearchResult res = run_gbfs(t_split, guard_big);
            REQ(res.status == SearchStatus::Solved && verify_grounded_plan(t_split, res) &&
                    desugar_split_plan(smap, res.plan) && res.plan.size() == 1ULL &&
                    verify_grounded_plan(t_orig, res),
                "reverse singleton crossing-neq plan must solve, desugar, and validate on original Task");
        }
        {
            auto prob_bad = parse_problem_str(build_prob_rev("s0"));
            ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/2000);
            ResourceGuard guard_big(10.0, fixture_memory_mb(512));
            SplitActionPlanMap smap_u;
            Task t_split_u = ground_task(dom, prob_bad, guard_cap, true, false, true, true, true, true,
                                         &smap_u, /*v26_ground_split=*/true);
            REQ(smap_u.active(), "reverse adversarial unsolvable instance must still split");
            REQ(run_gbfs(t_split_u, guard_big).status == SearchStatus::Unsolvable,
                "CRITICAL SOUNDNESS: reverse forbidden ?d2 = s0 goal must prove Unsolvable");
        }
    }
}

// ============================================================================
// 8. Two-Round Schema Splitting (s2 carrying tx_idle / tx_p2 split again in
//    Round 2 with crossing neq `has_neq_step == true`) + Desugaring & Soundness
// ============================================================================
void test_v26_two_round_splitting_with_round2_crossing_neq() {
    // 6-parameter schema with 3 disconnected static-pair components:
    //   C1 = (?a1, ?a2): 5 keys (k0..k4) x 10 ua (u0..u9) = 50 pairs
    //   C2 = (?b1, ?b2): 6 keys (k0..k5) x  8 vb (v0..v7) = 48 pairs
    //   C3 = (?c1, ?c2): 6 keys (k0..k5) x  8 wc (w0..w7) = 48 pairs
    // Round 1 splits C1 (s1, 50 ops) vs C2 U C3 (s2, arity 4, est = 2,304 >= 2,048).
    // Round 2 splits s2 into C2 vs C3 with crossing `(not (= ?b1 ?c1))` (`has_neq_step == true`),
    // emitting s2__s1, s2__s2, and s2__s3!
    // An unsplit companion action `seal` requires `(done-c ?k ?w)` and the idle transaction lock,
    // verifying that nested transaction locks cycle cleanly back to idle.
    auto build_dom = [](bool with_r1_neq) -> std::string {
        const std::string dname = with_r1_neq ? "split-r2-txp2-v26" : "split-r2-txidle-v26";
        const std::string aname = with_r1_neq ? "tri-stage-neq" : "tri-stage";
        std::string d =
            "(define (domain " + dname + ")\n"
            "  (:requirements :strips :typing :equality :negative-preconditions)\n"
            "  (:types key ua vb wc)\n"
            "  (:predicates\n"
            "    (token)\n"
            "    (pair-a ?a1 - key ?a2 - ua)\n"
            "    (pair-b ?b1 - key ?b2 - vb)\n"
            "    (pair-c ?c1 - key ?c2 - wc)\n"
            "    (r-a ?a1 - key ?a2 - ua)\n"
            "    (r-b ?b1 - key ?b2 - vb)\n"
            "    (r-c ?c1 - key ?c2 - wc)\n"
            "    (done-a ?a1 - key ?a2 - ua)\n"
            "    (done-b ?b1 - key ?b2 - vb)\n"
            "    (done-c ?c1 - key ?c2 - wc)\n"
            "    (sealed ?k - key))\n"
            "  (:action " + aname + "\n"
            "    :parameters (?a1 - key ?a2 - ua ?b1 - key ?b2 - vb ?c1 - key ?c2 - wc)\n"
            "    :precondition (and (token)\n"
            "                       (pair-a ?a1 ?a2) (pair-b ?b1 ?b2) (pair-c ?c1 ?c2)\n"
            "                       (r-a ?a1 ?a2) (not (done-a ?a1 ?a2))\n"
            "                       (r-b ?b1 ?b2) (r-c ?c1 ?c2)\n";
        if (with_r1_neq) {
            d.append("                       (not (= ?a1 ?b1))\n");
        }
        d.append(
            "                       (not (= ?b1 ?c1)))\n"
            "    :effect (and (not (token))\n"
            "                 (not (r-a ?a1 ?a2)) (done-a ?a1 ?a2)\n"
            "                 (not (r-b ?b1 ?b2)) (done-b ?b1 ?b2)\n"
            "                 (not (r-c ?c1 ?c2)) (done-c ?c1 ?c2)))\n"
            "  (:action seal\n"
            "    :parameters (?k - key ?w - wc)\n"
            "    :precondition (done-c ?k ?w)\n"
            "    :effect (sealed ?k)))\n");
        return d;
    };

    enum class Mode { Solvable, ViolateR2Neq, ViolateR1Neq };
    auto build_prob = [](bool with_r1_neq, Mode mode) -> std::string {
        const std::string dname = with_r1_neq ? "split-r2-txp2-v26" : "split-r2-txidle-v26";
        std::string p = "(define (problem p-r2) (:domain " + dname + ")\n  (:objects ";
        p.append(obj_list("k", 6) + "- key ");
        p.append(obj_list("u", 10) + "- ua ");
        p.append(obj_list("v", 8) + "- vb ");
        p.append(obj_list("w", 8) + "- wc)\n  (:init (token)\n");

        // Static tables identical across all modes so Round 1 + Round 2 splitting is identical.
        for (int a1 = 0; a1 < 5; ++a1) {
            for (int a2 = 0; a2 < 10; ++a2) {
                p.append("    (pair-a k" + std::to_string(a1) + " u" + std::to_string(a2) + ")\n");
            }
        }
        for (int b1 = 0; b1 < 6; ++b1) {
            for (int b2 = 0; b2 < 8; ++b2) {
                p.append("    (pair-b k" + std::to_string(b1) + " v" + std::to_string(b2) + ")\n");
            }
        }
        for (int c1 = 0; c1 < 6; ++c1) {
            for (int c2 = 0; c2 < 8; ++c2) {
                p.append("    (pair-c k" + std::to_string(c1) + " w" + std::to_string(c2) + ")\n");
            }
        }

        if (mode == Mode::Solvable) {
            for (int a1 = 0; a1 < 5; ++a1) {
                for (int a2 = 0; a2 < 10; ++a2) {
                    p.append("    (r-a k" + std::to_string(a1) + " u" + std::to_string(a2) + ")\n");
                }
            }
            for (int b1 = 0; b1 < 6; ++b1) {
                for (int b2 = 0; b2 < 8; ++b2) {
                    p.append("    (r-b k" + std::to_string(b1) + " v" + std::to_string(b2) + ")\n");
                }
            }
            for (int c1 = 0; c1 < 6; ++c1) {
                for (int c2 = 0; c2 < 8; ++c2) {
                    p.append("    (r-c k" + std::to_string(c1) + " w" + std::to_string(c2) + ")\n");
                }
            }
            p.append("  )\n  (:goal (and (done-a k0 u0) (done-b k1 v0) (sealed k2))))\n");
        } else if (mode == Mode::ViolateR2Neq) {
            // Only r-c with c1 = k1 exists (still >1,200 unsplit ops via other b1 != k1 so reactive
            // splitting triggers under cap=1000), making goal (done-b k1 v0) provably impossible!
            for (int a2 = 0; a2 < 5; ++a2) {
                p.append("    (r-a k0 u" + std::to_string(a2) + ")\n");
            }
            for (int b1 = 0; b1 < 6; ++b1) {
                for (int b2 = 0; b2 < 8; ++b2) {
                    p.append("    (r-b k" + std::to_string(b1) + " v" + std::to_string(b2) + ")\n");
                }
            }
            for (int c2 = 0; c2 < 8; ++c2) {
                p.append("    (r-c k1 w" + std::to_string(c2) + ")\n");
            }
            p.append("  )\n  (:goal (done-b k1 v0)))\n");
        } else {
            // ViolateR1Neq: only r-a with a1 = k1 exists (5 * 32 * 8 = 1,280 unsplit ops > cap=1000),
            // making goal (and (done-b k1 v0) (done-c k2 w0)) provably impossible under (?a1 != ?b1)!
            for (int a2 = 0; a2 < 5; ++a2) {
                p.append("    (r-a k1 u" + std::to_string(a2) + ")\n");
            }
            for (int b1 = 0; b1 < 6; ++b1) {
                for (int b2 = 0; b2 < 8; ++b2) {
                    p.append("    (r-b k" + std::to_string(b1) + " v" + std::to_string(b2) + ")\n");
                }
            }
            for (int c2 = 0; c2 < 8; ++c2) {
                p.append("    (r-c k2 w" + std::to_string(c2) + ")\n");
            }
            p.append("  )\n  (:goal (and (done-b k1 v0) (done-c k2 w0))))\n");
        }
        return p;
    };

    // 8a (with_r1_neq=false): Round 1 s2 carries tx_idle, then Round 2 splits s2 with has_neq_step=true.
    // 8b (with_r1_neq=true):  Round 1 s2 carries tx_p2,   then Round 2 splits s2 with has_neq_step=true.
    for (bool with_r1_neq : {false, true}) {
        const std::string expected_orig = with_r1_neq ? "tri-stage-neq" : "tri-stage";
        auto dom = parse_domain_str(build_dom(with_r1_neq));

        // Solvable check: two-round split, solve, desugar, and verify on original unsplit Task.
        {
            auto prob = parse_problem_str(build_prob(with_r1_neq, Mode::Solvable));
            ResourceGuard guard_cap(15.0, fixture_memory_mb(1024), 1000000, /*max_ground_ops=*/1000);
            ResourceGuard guard_big(15.0, fixture_memory_mb(1024));
            SplitActionPlanMap smap;
            Task t_split = ground_task(dom, prob, guard_cap, true, false, true, true, true, true,
                                       &smap, /*v26_ground_split=*/true);
            Task t_orig = ground_task(dom, prob, guard_big, true, false, true, true, true, true,
                                      nullptr, /*v26_ground_split=*/true);

            REQ(smap.active() && smap.entries.size() == 2ULL,
                "6-param schema must undergo TWO rounds of splitting (2 entries in SplitActionPlanMap)");
            const auto& e1 = smap.entries[0];
            const auto& e2 = smap.entries[1];
            REQ(e1.orig_name == expected_orig, "Round-1 entry must split the original 6-param schema");
            REQ(e1.split3_name.empty() == !with_r1_neq,
                "Round-1 split3 presence must match whether Round 1 carries tx_p2 vs tx_idle");
            REQ(e2.orig_name == e1.split2_name,
                "Round-2 entry must split Round-1 s2 (carrying tx_idle/tx_p2)");
            REQ(!e2.split3_name.empty(),
                "Round-2 split of s2 must emit s3 for crossing neq (has_neq_step == true)");
            REQ(t_split.operators.size() < 500ULL && t_orig.operators.size() > 50000ULL,
                "two-round split must compress >50,000 original ops down to <500 split ops");

            SearchResult res = run_gbfs(t_split, guard_big);
            REQ(res.status == SearchStatus::Solved, "two-round split task must solve cleanly");
            REQ(verify_grounded_plan(t_split, res), "raw two-round split plan must verify on split Task");
            const std::size_t expected_split_steps = with_r1_neq ? 6ULL : 5ULL;
            REQ(res.plan.size() == expected_split_steps,
                "raw two-round split plan must contain exact nested transaction steps plus seal");
            REQ(std::abs(res.plan_cost - 2.0) < 1e-6,
                "two-round unit-cost split must preserve exact original cost 2.0");

            REQ(desugar_split_plan(smap, res.plan),
                "desugar_split_plan must collapse nested Round-2 + Round-1 plan cleanly");
            REQ(res.plan.size() == 2ULL,
                "desugared two-round plan must have exact 2 original actions (tri-stage + seal)");
            REQ(verify_grounded_plan(t_orig, res),
                "desugared two-round plan must pass exact concrete verification on original unsplit Task");
        }

        // Adversarial unsolvable check: Round-2 crossing neq `(not (= ?b1 ?c1))` violated.
        {
            auto prob_u2 = parse_problem_str(build_prob(with_r1_neq, Mode::ViolateR2Neq));
            ResourceGuard guard_cap(15.0, fixture_memory_mb(1024), 1000000, /*max_ground_ops=*/1000);
            ResourceGuard guard_big(15.0, fixture_memory_mb(1024));
            SplitActionPlanMap smap_u2;
            Task t_u2 = ground_task(dom, prob_u2, guard_cap, true, false, true, true, true, true,
                                    &smap_u2, /*v26_ground_split=*/true);
            REQ(smap_u2.active() && smap_u2.entries.size() == 2ULL &&
                    smap_u2.entries[1].orig_name == smap_u2.entries[0].split2_name &&
                    !smap_u2.entries[1].split3_name.empty(),
                "adversarial Round-2 crossing-neq unsolvable instance must undergo identical 2-round split");
            REQ(run_gbfs(t_u2, guard_big).status == SearchStatus::Unsolvable,
                "CRITICAL SOUNDNESS: violating Round-2 crossing neq on split s2 must prove Unsolvable");
        }

        // Adversarial unsolvable check (8b): Round-1 crossing neq `(not (= ?a1 ?b1))` violated.
        if (with_r1_neq) {
            auto prob_u1 = parse_problem_str(build_prob(true, Mode::ViolateR1Neq));
            ResourceGuard guard_cap(15.0, fixture_memory_mb(1024), 1000000, /*max_ground_ops=*/1000);
            ResourceGuard guard_big(15.0, fixture_memory_mb(1024));
            SplitActionPlanMap smap_u1;
            Task t_u1 = ground_task(dom, prob_u1, guard_cap, true, false, true, true, true, true,
                                    &smap_u1, /*v26_ground_split=*/true);
            REQ(smap_u1.active() && smap_u1.entries.size() == 2ULL &&
                    smap_u1.entries[1].orig_name == smap_u1.entries[0].split2_name &&
                    !smap_u1.entries[1].split3_name.empty(),
                "adversarial Round-1 crossing-neq unsolvable instance must undergo identical 2-round split");
            REQ(run_gbfs(t_u1, guard_big).status == SearchStatus::Unsolvable,
                "CRITICAL SOUNDNESS: violating Round-1 crossing neq across 2-round split must prove Unsolvable");
        }
    }
}

} // namespace

int main() {
    test_v26_sink_goal_only_fact_filtering();
    test_v26_dominated_pure_monotone_pruning();
    test_v26_fact_aware_bwd_prune_gate();
    test_v26_zero_var_arity4_splitting();
    test_v26_two_var_treewidth2_splitting();
    test_v26_reactive_split_trigger_no_proactive();
    test_v26_crossing_neq_singleton_ac3_soundness();
    test_v26_two_round_splitting_with_round2_crossing_neq();
    std::cout << "test_v26_ground PASSED\n";
    return 0;
}
