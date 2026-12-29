#include "acyclic_deadends.hpp"
#include "bfws.hpp"
#include "decoupled.hpp"
#include "fast_axioms.hpp"
#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "freeze_deadends.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "heuristic.hpp"
#include "landmarks.hpp"
#include "lifted.hpp"
#include "nogoods.hpp"
#include "orbit_symmetry.hpp"
#include "parser.hpp"
#include "potential_deadends.hpp"
#include "red_black.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "successor_generator.hpp"
#include "symmetry.hpp"
#include "task.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <utility>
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
                      bool v23_gate = true,
                      bool v24_axioms = true,
                      bool v24_ground_opt = true,
                      bool v25_ground_opt = true) {
    auto dom = parse_domain_str(dom_str);
    auto prob = parse_problem_str(prob_str);
    return ground_task(dom, prob, guard, true, v22_bwd, v23_gate, v24_axioms, v24_ground_opt,
                       v25_ground_opt);
}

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

void apply_op_by_prefix(const Task& task, WorkingState& ws, const std::string& prefix) {
    const int oid = find_op_by_prefix(task, prefix);
    REQ(oid >= 0, "expected operator must exist");
    const GroundOperator& op = task.operators[static_cast<std::size_t>(oid)];
    REQ(task.is_applicable(op, ws), "expected operator must be applicable");
    WorkingState nxt(task.num_facts);
    std::vector<int> fired;
    task.apply(op, ws, nxt, fired);
    if (task.has_axioms()) {
        task.evaluate_axioms(nxt);
    }
    ws.words.swap(nxt.words);
}

std::vector<std::string> sorted_op_names(const Task& task) {
    std::vector<std::string> names;
    names.reserve(task.operators.size());
    for (std::size_t i = 0; i < task.operators.size(); ++i) {
        names.emplace_back(task.op_name(static_cast<int>(i)));
    }
    std::sort(names.begin(), names.end());
    return names;
}

// ============================================================================
// Pillar 1 (v25_axioms_mem):
//   - Positive-monotone recursive derived predicates with negative derived
//     goals (fault-isolation graph where closing a breaker derives `(affected)`
//     unless a switch on the active fault path is opened via a pure-delete op).
//   - Verify clean concrete solve & plan verification, zero false heuristic
//     dead ends, padded lm-only causal-tracing solve, unsolvable proof when
//     the fault switch is stuck, and zero false Unsolvable under tight memory.
// ============================================================================
void test_v25_p1_axioms_fault_isolation_and_mem_soundness() {
    const std::string dom_str = R"(
        (define (domain fault-iso-v25)
          (:requirements :typing :strips :negative-preconditions :derived-predicates)
          (:types node sw)
          (:predicates
            (is-source ?b - sw ?n - node)
            (wire ?m - node ?s - sw ?n - node)
            (closed ?s - sw)
            (switchable ?s - sw)
            (is-breaker ?b - sw)
            (faulty ?n - node)
            (fed ?n - node)
            (affected))
          (:derived (fed ?n - node)
            (exists (?b - sw) (and (is-source ?b ?n) (closed ?b))))
          (:derived (fed ?n - node)
            (exists (?m - node ?s - sw)
              (and (fed ?m) (wire ?m ?s ?n) (closed ?s))))
          (:derived (affected)
            (exists (?n - node) (and (fed ?n) (faulty ?n))))
          (:action close-breaker :parameters (?b - sw)
            :precondition (and (is-breaker ?b) (not (closed ?b)))
            :effect (closed ?b))
          (:action open-switch :parameters (?s - sw)
            :precondition (and (switchable ?s) (closed ?s))
            :effect (not (closed ?s)))
          (:action close-switch :parameters (?s - sw)
            :precondition (and (switchable ?s) (not (closed ?s)))
            :effect (closed ?s)))
    )";

    // 1a. Solvable fault-isolation graph:
    //     Source brk -> n0 -> sw-load -> n1 -> sw-end -> nload (target).
    //     Fault branch: n0 -> sw-f1 -> nf1 -> sw-f2 -> nfault (faulty).
    //     Plus distractor closed switches sw-d1..sw-d8 on side branches.
    //     Closing brk derives (affected) unless sw-f1 or sw-f2 is opened via pure-delete op.
    const std::string prob_solv = R"(
        (define (problem p-fault-solv)
          (:domain fault-iso-v25)
          (:objects n0 n1 nload nf1 nfault nd1 nd2 nd3 nd4 - node
                    brk sw-load sw-end sw-f1 sw-f2 sw-d1 sw-d2 sw-d3 sw-d4 - sw)
          (:init
            (is-breaker brk)
            (is-source brk n0)
            (wire n0 sw-load n1) (closed sw-load) (switchable sw-load)
            (wire n1 sw-end nload) (closed sw-end) (switchable sw-end)
            (wire n0 sw-f1 nf1) (closed sw-f1) (switchable sw-f1)
            (wire nf1 sw-f2 nfault) (closed sw-f2) (switchable sw-f2)
            (faulty nfault)
            (wire n0 sw-d1 nd1) (closed sw-d1) (switchable sw-d1)
            (wire nd1 sw-d2 nd2) (closed sw-d2) (switchable sw-d2)
            (wire n1 sw-d3 nd3) (closed sw-d3) (switchable sw-d3)
            (wire nd3 sw-d4 nd4) (closed sw-d4) (switchable sw-d4))
          (:goal (and (fed nload) (not (affected)))))
    )";

    {
        ResourceGuard guard(15.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, prob_solv, guard);
        REQ(task.has_axioms(), "fault-isolation task must contain derived axioms");
        bool has_rec = false;
        for (bool r : task.stratum_is_recursive) {
            if (r) has_rec = true;
        }
        REQ(has_rec, "fed must form a recursive derived stratum");

        // Soundness check: neither initial state nor post-close-breaker (affected=true) state
        // may be flagged DEAD_END by Heuristic (opening sw-f1 or sw-f2 resolves (affected)).
        Heuristic h(task, false, true, true, true, true, false, true, &guard);
        std::vector<int> pref;
        WorkingState ws0 = task.initial_state;
        task.evaluate_axioms(ws0);
        const double h0 = h.evaluate(ws0, guard, pref);
        REQ(std::isfinite(h0) && h0 != Heuristic::DEAD_END,
            "solvable initial fault-isolation state must not be a false heuristic dead end");

        WorkingState ws_aff = ws0;
        apply_op_by_prefix(task, ws_aff, "close-breaker brk");
        const int f_aff = find_fact_id(task, "(affected)");
        const int f_load = find_fact_id(task, "(fed nload)");
        REQ(f_aff >= 0 && f_load >= 0, "derived facts (affected) and (fed nload) must exist");
        REQ(ws_aff.test(f_aff) && ws_aff.test(f_load),
            "closing breaker before isolating fault must derive both (fed nload) and (affected)");
        const double h_aff = h.evaluate(ws_aff, guard, pref);
        REQ(std::isfinite(h_aff) && h_aff != Heuristic::DEAD_END,
            "recoverable affected state (switch still openable) must NOT be a false dead end");

        // Solve with v25_axioms_mem=true
        ProbeOptions probes;
        probes.agenda = false;
        probes.v25_axioms_mem = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Solved,
            "v25_axioms_mem must solve fault-isolation negative-derived-goal task");
        REQ(verify_grounded_plan(task, res), "fault-isolation plan must verify concretely");
        bool opened_fault_sw = false;
        for (const auto& step : res.plan) {
            if (step == "open-switch sw-f1" || step == "open-switch sw-f2") {
                opened_fault_sw = true;
                break;
            }
        }
        REQ(opened_fault_sw,
            "concrete fault-isolation plan must open a switch on the active fault path");

        // Padded >5000 facts copy to exercise large recursive-axiom lm-only + causal trace path
        Task padded = task;
        constexpr int kPaddedFacts = 5020;
        padded.num_facts = kPaddedFacts;
        padded.fact_names.reserve(kPaddedFacts);
        while (static_cast<int>(padded.fact_names.size()) < kPaddedFacts) {
            std::string nm("(pad-derived ");
            nm += std::to_string(padded.fact_names.size());
            nm += ')';
            padded.fact_names.push_back(std::move(nm));
        }
        WorkingState pad_init(kPaddedFacts);
        for (int f = 0; f < task.num_base_facts; ++f) {
            if (task.initial_state.test(f)) pad_init.set(f);
        }
        padded.initial_state = std::move(pad_init);

        ResourceGuard g_pad(15.0, fixture_memory_mb(512));
        ProbeOptions p_pad;
        p_pad.agenda = false;
        p_pad.bfws = false;
        p_pad.red_black = false;
        p_pad.decoupled = false;
        p_pad.v24_axioms = true;
        p_pad.v25_axioms_mem = true;
        SearchResult res_pad = run_gbfs(padded, g_pad, true, true, p_pad);
        REQ(res_pad.status == SearchStatus::Solved,
            "padded recursive-axiom fault-isolation task must solve under v25_axioms_mem");
        REQ(verify_grounded_plan(padded, res_pad),
            "padded recursive-axiom fault-isolation plan must verify");
    }

    // 1b. Unsolvable fault-isolation case: fault switch sw-f1 and sw-f2 are NOT switchable,
    //     so any state feeding nload necessarily derives (affected) -> provably Unsolvable.
    const std::string prob_unsolv = R"(
        (define (problem p-fault-unsolv)
          (:domain fault-iso-v25)
          (:objects n0 n1 nload nf1 nfault - node
                    brk sw-load sw-end sw-f1 sw-f2 - sw)
          (:init
            (is-breaker brk)
            (is-source brk n0)
            (wire n0 sw-load n1) (closed sw-load) (switchable sw-load)
            (wire n1 sw-end nload) (closed sw-end) (switchable sw-end)
            (wire n0 sw-f1 nf1) (closed sw-f1)
            (wire nf1 sw-f2 nfault) (closed sw-f2)
            (faulty nfault))
          (:goal (and (fed nload) (not (affected)))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task t_unsolv = parse_and_ground(dom_str, prob_unsolv, guard);
        ProbeOptions probes;
        probes.agenda = false;
        probes.v25_axioms_mem = true;
        SearchResult res = run_gbfs(t_unsolv, guard, true, true, probes);
        REQ(res.status == SearchStatus::Unsolvable,
            "unisolatable fault-isolation task must be proved Unsolvable");
    }

    // 1c. Memory-capped soundness under v25_axioms_mem: tight memory limit triggering
    //     critical/emergency/hard-stop edge shedding MUST NEVER return false Unsolvable.
    {
        const std::string dom_mem = R"(
            (define (domain mem-cap-sound)
              (:requirements :typing :strips :negative-preconditions)
              (:types item)
              (:predicates (on ?x - item) (done))
              (:action flip-on :parameters (?x - item)
                :precondition (not (on ?x))
                :effect (on ?x))
              (:action flip-off :parameters (?x - item)
                :precondition (on ?x)
                :effect (not (on ?x)))
              (:action finish :parameters ()
                :precondition (and (on x0) (on x1) (on x2) (on x3) (on x4) (on x5)
                                   (on x6) (on x7) (on x8) (on x9) (on x10) (on x11))
                :effect (done)))
        )";
        std::string prob_mem = "(define (problem p-mem-cap) (:domain mem-cap-sound)\n  (:objects ";
        for (int i = 0; i < 36; ++i) {
            prob_mem.push_back('x');
            prob_mem += std::to_string(i);
            prob_mem.push_back(' ');
        }
        prob_mem += "- item)\n  (:init)\n  (:goal (done)))\n";

        ResourceGuard probe_guard;
        Task t_mem = parse_and_ground(dom_mem, prob_mem, probe_guard);

        const std::size_t rss_mb = probe_guard.current_rss_bytes() / (1024ULL * 1024ULL);
        const std::size_t vsize_mb = probe_guard.current_vsize_bytes() / (1024ULL * 1024ULL);
        const std::size_t cur_mb = std::max(rss_mb, vsize_mb);
        // Set cap so current process memory sits inside critical/emergency band (~85%)
        // without exceeding 100% hard cutoff immediately.
        const std::size_t tight_mb = std::max<std::size_t>(2, (cur_mb * 100ULL) / 86ULL + 1ULL);

        ProbeOptions probes;
        probes.agenda = false;
        probes.bfws = false;
        probes.red_black = false;
        probes.decoupled = false;
        probes.v25_axioms_mem = true;

        ResourceGuard tight_guard(4.0, tight_mb);
        SearchResult res;
        try {
            res = run_gbfs(t_mem, tight_guard, false, false, probes);
        } catch (const ResourceLimitException&) {
            res.status = SearchStatus::ResourceLimit;
        }
        REQ(res.status != SearchStatus::Unsolvable,
            "memory-capped v25_axioms_mem search must NEVER return false Unsolvable");
        if (res.status == SearchStatus::Solved) {
            REQ(verify_grounded_plan(t_mem, res), "solved plan under tight memory must verify");
        }
    }
}

// ============================================================================
// Pillar 2 (v25_bfws_portfolio):
//   2a. Multi-valued w2_vars_ prioritization (>260 binary distractor vars +
//       multi-valued position vars) in BfwsEngine.
//   2b. Nullary complement-lock FDR guard (v25_fdr): arity-0 state-machine
//       flags locked by arity-0 complement flag are NOT merged, while
//       arity-1+ object-indexed flags ARE merged.
//   2c. Forced-chain 0-applicable nogood learning & goal-drop break in both
//       BfwsEngine and GBFS.
// ============================================================================
void test_v25_p2_bfws_multival_w2_vars() {
    // 270 binary distractor flags + 2 non-goal multi-valued robot positions (ds=5 each).
    // Goal is (synced), achieved only when r1 reaches p4 and r2 reaches p4 together:
    // exploring r1 alone sees all 5 values of at-r1; exploring r2 alone sees all 5 values of at-r2;
    // reaching (at-r1 p4) & (at-r2 p4) requires width-2 novelty over (at-r1, at-r2).
    // Because num_vars > 260 > kMaxW2Vars(256), Tier-2 multi-valued prioritization guarantees both
    // at-r1 and at-r2 are placed into w2_vars_ instead of being crowded out by the 270 binary flags.
    const std::string dom_str = R"(
        (define (domain mv-w2-prio)
          (:requirements :typing :strips :negative-preconditions)
          (:types flag pos)
          (:predicates
            (flg ?f - flag)
            (at-r1 ?p - pos)
            (at-r2 ?p - pos)
            (adj ?a ?b - pos)
            (synced))
          (:action set-flg :parameters (?f - flag)
            :precondition (not (flg ?f))
            :effect (flg ?f))
          (:action move-r1 :parameters (?a ?b - pos)
            :precondition (and (at-r1 ?a) (adj ?a ?b))
            :effect (and (not (at-r1 ?a)) (at-r1 ?b)))
          (:action move-r2 :parameters (?a ?b - pos)
            :precondition (and (at-r2 ?a) (adj ?a ?b))
            :effect (and (not (at-r2 ?a)) (at-r2 ?b)))
          (:action sync-both :parameters ()
            :precondition (and (at-r1 p4) (at-r2 p4))
            :effect (synced)))
    )";

    std::string prob_str = "(define (problem p-mv-w2) (:domain mv-w2-prio)\n  (:objects ";
    for (int i = 0; i < 270; ++i) {
        prob_str.push_back('f');
        prob_str += std::to_string(i);
        prob_str.push_back(' ');
    }
    prob_str += "- flag\n            p0 p1 p2 p3 p4 - pos)\n  (:init\n"
                "    (at-r1 p0) (at-r2 p0)\n"
                "    (adj p0 p1) (adj p1 p0) (adj p1 p2) (adj p2 p1)\n"
                "    (adj p2 p3) (adj p3 p2) (adj p3 p4) (adj p4 p3))\n"
                "  (:goal (synced)))\n";

    ResourceGuard guard(15.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard);
    FDREncoder fdr(task, guard, nullptr, true, true, true);
    REQ(fdr.num_vars() > 260,
        "synthetic task must have >260 FDR variables to trigger w2_vars_ prioritization");

    const int fr1 = find_fact_id(task, "(at-r1 p0)");
    const int fr2 = find_fact_id(task, "(at-r2 p0)");
    REQ(fr1 >= 0 && fr2 >= 0, "multi-valued position facts must exist");
    REQ(fdr.var_domain_size(fdr.fact_to_var(fr1)) == 5 &&
            fdr.var_domain_size(fdr.fact_to_var(fr2)) == 5,
        "at-r1 and at-r2 must be 5-valued FDR variables");

    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);
    BfwsEngine bfws(task, fdr, sg, nullptr, lm, guard, nullptr, true, true, nullptr, nullptr,
                    true, true, true, nullptr, nullptr, /*enable_v25_bfws=*/true);

    BfwsOptions bopt;
    bopt.max_width = 2;
    bopt.prune_above_width = true; // Strictly width-2 novelty over w2_vars_!
    bopt.use_v25_bfws = true;
    SearchResult res;
    REQ(bfws.run(task.initial_state, bopt, res) && res.status == SearchStatus::Solved,
        "BfwsEngine with v25 multi-valued w2_vars_ prioritization must solve width-2 task cleanly");
    REQ(verify_grounded_plan(task, res), "BfwsEngine multi-valued w2_vars_ plan must verify");
}

void test_v25_p2_nullary_complement_lock_fdr_guard() {
    // Domain combining:
    //  1. Arity-0 state-machine flags (mode-a), (mode-b) locked by arity-0 complement flag (mode-lock).
    //  2. Arity-1 object-indexed flags (slot-at ?s) locked by complement flag (slot-lock).
    //  3. Arity-3 object-indexed flags (road-connect ?r ?a ?b) locked by (in-place ?r).
    const std::string dom_str = R"(
        (define (domain nullary-vs-arity1-lock)
          (:requirements :strips :negative-preconditions)
          (:predicates
            (mode-lock) (mode-a) (mode-b)
            (slot-lock) (slot-at ?s) (is-slot ?s)
            (in-place ?r) (road-connect ?r ?a ?b) (adj ?a ?b) (is-road ?r))
          (:action enter-mode-a :parameters ()
            :precondition (not (mode-lock))
            :effect (and (mode-lock) (mode-a)))
          (:action enter-mode-b :parameters ()
            :precondition (not (mode-lock))
            :effect (and (mode-lock) (mode-b)))
          (:action exit-mode-a :parameters ()
            :precondition (and (mode-lock) (mode-a))
            :effect (and (not (mode-lock)) (not (mode-a))))
          (:action exit-mode-b :parameters ()
            :precondition (and (mode-lock) (mode-b))
            :effect (and (not (mode-lock)) (not (mode-b))))
          (:action claim-slot :parameters (?s)
            :precondition (and (is-slot ?s) (not (slot-lock)))
            :effect (and (slot-lock) (slot-at ?s)))
          (:action release-slot :parameters (?s)
            :precondition (and (slot-lock) (slot-at ?s))
            :effect (and (not (slot-lock)) (not (slot-at ?s))))
          (:action place-road :parameters (?r ?a ?b)
            :precondition (and (is-road ?r) (adj ?a ?b) (not (in-place ?r)))
            :effect (and (in-place ?r) (road-connect ?r ?a ?b)))
          (:action remove-road :parameters (?r ?a ?b)
            :precondition (and (in-place ?r) (road-connect ?r ?a ?b))
            :effect (and (not (in-place ?r)) (not (road-connect ?r ?a ?b)))))
    )";
    const std::string prob_str = R"(
        (define (problem p-nullary-lock)
          (:domain nullary-vs-arity1-lock)
          (:objects s1 s2 s3 r1 a1 a2 a3)
          (:init (is-slot s1) (is-slot s2) (is-slot s3)
                 (is-road r1) (adj a1 a2) (adj a2 a3) (adj a1 a3))
          (:goal (and (mode-b) (slot-at s2) (road-connect r1 a2 a3))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard);

    // Explicitly feed the nullary candidate {(mode-a), (mode-b)} into lifted_invariants so
    // FDREncoder::verify_candidate exercises the complement-flag lock fallback directly on it.
    LiftedInvariant nullary_cand;
    nullary_cand.arity = 0;
    nullary_cand.parts.push_back(LiftedInvariantPart{"mode-a", -1, {}});
    nullary_cand.parts.push_back(LiftedInvariantPart{"mode-b", -1, {}});
    task.lifted_invariants.push_back(std::move(nullary_cand));

    const int fm_a = find_fact_id(task, "(mode-a)");
    const int fm_b = find_fact_id(task, "(mode-b)");
    const int fs1 = find_fact_id(task, "(slot-at s1)");
    const int fs2 = find_fact_id(task, "(slot-at s2)");
    const int fs3 = find_fact_id(task, "(slot-at s3)");
    const int fr12 = find_fact_id(task, "(road-connect r1 a1 a2)");
    const int fr23 = find_fact_id(task, "(road-connect r1 a2 a3)");
    const int fr13 = find_fact_id(task, "(road-connect r1 a1 a3)");
    REQ(fm_a >= 0 && fm_b >= 0 && fs1 >= 0 && fs2 >= 0 && fs3 >= 0 &&
            fr12 >= 0 && fr23 >= 0 && fr13 >= 0,
        "all nullary, arity-1, and arity-3 facts must exist");

    // Control (v25_fdr=false): complement-lock merges the nullary pair {(mode-a), (mode-b)}.
    FDREncoder fdr_off(task, guard, /*h2=*/nullptr, true, /*v24_fdr=*/true, /*v25_fdr=*/false);
    REQ(fdr_off.fact_to_var(fm_a) == fdr_off.fact_to_var(fm_b),
        "without v25_fdr guard, complement-lock fallback merges nullary (mode-a)/(mode-b)");

    // v0.25 (v25_fdr=true): nullary flags MUST NOT be merged by complement-lock, while arity-1
    // (slot-at) and arity-3 (road-connect) object-indexed flags ARE still merged!
    FDREncoder fdr_on(task, guard, /*h2=*/nullptr, true, /*v24_fdr=*/true, /*v25_fdr=*/true);
    REQ(fdr_on.fact_to_var(fm_a) != fdr_on.fact_to_var(fm_b),
        "with v25_fdr=true, arity-0 state-machine flags must NOT be merged via complement-lock");
    REQ(fdr_on.var_domain_size(fdr_on.fact_to_var(fm_a)) == 2 &&
            fdr_on.var_domain_size(fdr_on.fact_to_var(fm_b)) == 2,
        "unmerged arity-0 flags must remain separate binary FDR variables");

    const int vs1 = fdr_on.fact_to_var(fs1);
    REQ(vs1 >= 0 && vs1 == fdr_on.fact_to_var(fs2) && vs1 == fdr_on.fact_to_var(fs3) &&
            fdr_on.var_domain_size(vs1) == 4,
        "with v25_fdr=true, arity-1 complement-locked (slot-at ?s) must STILL merge into 1 FDR var");

    const int vr1 = fdr_on.fact_to_var(fr12);
    REQ(vr1 >= 0 && vr1 == fdr_on.fact_to_var(fr23) && vr1 == fdr_on.fact_to_var(fr13) &&
            fdr_on.var_domain_size(vr1) == 4,
        "with v25_fdr=true, arity-3 complement-locked (road-connect r1 ?a ?b) must STILL merge");
}

void test_v25_p2_forced_chain_nogood_and_goal_drop() {
    // From `start`, bad branches enter a 3-step deterministic forced chain (b0->b1->b2->b3)
    // that deletes (token) and ends in a 0-applicable dead end at b3.
    // The valid sibling branch enters a forced chain (g0->g1->g2) that satisfies goal (mid-ok)
    // at g1 (triggering the v25 goal-drop break inside forced-chain contraction!) before branching
    // at g2 to achieve (final-ok).
    const std::string dom_str = R"(
        (define (domain chain-ng-gdrop)
          (:requirements :strips)
          (:predicates
            (at ?p) (token) (mid-ok) (final-ok)
            (bad-entry ?b) (bad-step ?a ?b)
            (good-step ?a ?b))
          (:action take-bad :parameters (?b)
            :precondition (and (at start) (token) (bad-entry ?b))
            :effect (and (not (at start)) (not (token)) (at ?b) (mid-ok)))
          (:action step-bad :parameters (?a ?b)
            :precondition (and (at ?a) (bad-step ?a ?b))
            :effect (and (not (at ?a)) (at ?b)))
          (:action take-good :parameters ()
            :precondition (and (at start) (token))
            :effect (and (not (at start)) (at g0)))
          (:action step-good-mid :parameters ()
            :precondition (and (at g0) (token))
            :effect (and (not (at g0)) (at g1) (mid-ok)))
          (:action step-good-next :parameters (?a ?b)
            :precondition (and (at ?a) (good-step ?a ?b) (token))
            :effect (and (not (at ?a)) (at ?b)))
          (:action finish-good :parameters ()
            :precondition (and (at g2) (token) (mid-ok))
            :effect (final-ok)))
    )";
    const std::string prob_str = R"(
        (define (problem p-chain-ng)
          (:domain chain-ng-gdrop)
          (:objects start b0 b1 b2 b3 c0 c1 c2 c3 g0 g1 g2 g3)
          (:init
            (at start) (token)
            (bad-entry b0) (bad-step b0 b1) (bad-step b1 b2) (bad-step b2 b3)
            (bad-entry c0) (bad-step c0 c1) (bad-step c1 c2) (bad-step c2 c3)
            (good-step g1 g2) (good-step g2 g3))
          (:goal (and (mid-ok) (final-ok))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard);

    // 1. Direct BfwsEngine (max_width=1 enables forced-chain contraction) with DeadEndNogoodDB:
    //    verify 0-applicable forced-chain dead end learns nogood (size > 0) AND solves sibling branch!
    {
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        DeadEndNogoodDB nogoods(task, fdr, guard);
        nogoods.set_utraps_enabled(false); // Isolate learn_from_dead_end at 0-applicable chain end

        BfwsEngine bfws(task, fdr, sg, nullptr, lm, guard, &nogoods, true, true, nullptr, nullptr,
                        true, true, true, nullptr, nullptr, /*enable_v25_bfws=*/true);
        BfwsOptions bopt;
        bopt.max_width = 1;
        bopt.prune_above_width = false;
        bopt.use_v24_chains = true;
        bopt.use_v25_bfws = true;
        SearchResult res;
        REQ(bfws.run(task.initial_state, bopt, res) && res.status == SearchStatus::Solved,
            "BfwsEngine forced-chain contraction must solve valid sibling branch");
        REQ(verify_grounded_plan(task, res), "BfwsEngine forced-chain plan must verify");
        REQ(nogoods.size() > 0ULL,
            "0-applicable dead end at end of forced chain must learn >= 1 nogood clause");
    }

    // 2. Pure GBFS path with v24_chains_rpg=true & v25_bfws_portfolio=true
    {
        ProbeOptions probes;
        probes.agenda = false;
        probes.bfws = false;
        probes.red_black = false;
        probes.decoupled = false;
        probes.v24_chains_rpg = true;
        probes.v25_bfws_portfolio = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Solved,
            "GBFS forced-chain contraction + goal-drop break must solve valid sibling branch");
        REQ(verify_grounded_plan(task, res), "GBFS forced-chain plan must verify");
    }
}

// ============================================================================
// Pillar 3 (v25_rb_ce):
//   3a. Conditional-effect black trigger repair in RedBlackEngine::evaluate().
//   3b. Global-potential resource awareness on transferable resources (no false
//       DEAD_END on solvable transferable-fuel state).
//   3c. Cyclic-SCC compact blocker retention (ds <= 4) with clean sound solving
//       and no infinite recursion.
// ============================================================================
void test_v25_p3_rb_ce_trigger_repair() {
    // `dial` (d0 <-> d1 <-> d2) is an invertible black variable; `pulse-1` and `pulse-2`
    // have NO unconditional precondition on `dial`, only conditional effects gated on
    // `(dial d2)` and `(dial d0)` respectively. Achieving `(stage2)` requires repairing
    // `dial` to d2 before firing `pulse-1`, then back to d0 before firing `pulse-2`.
    const std::string dom_str = R"(
        (define (domain rb-ce-repair-v25)
          (:requirements :strips :conditional-effects)
          (:predicates (dial ?d) (adj ?a ?b) (ready) (stage1) (stage2))
          (:action turn :parameters (?a ?b)
            :precondition (and (dial ?a) (adj ?a ?b))
            :effect (and (not (dial ?a)) (dial ?b)))
          (:action pulse-1 :parameters ()
            :precondition (ready)
            :effect (when (dial d2) (stage1)))
          (:action pulse-2 :parameters ()
            :precondition (stage1)
            :effect (when (dial d0) (stage2))))
    )";
    const std::string prob_str = R"(
        (define (problem p-ce-repair)
          (:domain rb-ce-repair-v25)
          (:objects d0 d1 d2)
          (:init (ready) (dial d0) (adj d0 d1) (adj d1 d0) (adj d1 d2) (adj d2 d1))
          (:goal (stage2)))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard);
    FDREncoder fdr(task, guard, nullptr, true, true, true);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);

    const int turn01_id = find_op_by_prefix(task, "turn d0 d1");
    const int turn12_id = find_op_by_prefix(task, "turn d1 d2");
    REQ(turn01_id >= 0 && turn12_id >= 0, "turn d0->d1 and d1->d2 operators must exist");

    RedBlackEngine rbe_off(task, fdr, sg, nullptr, lm, guard, nullptr, true, nullptr, nullptr,
                           true, /*enable_v24_rb=*/true, /*enable_v25_rb=*/false);
    RedBlackEngine rbe_on(task, fdr, sg, nullptr, lm, guard, nullptr, true, nullptr, nullptr,
                          true, /*enable_v24_rb=*/true, /*enable_v25_rb=*/true);
    REQ(rbe_on.is_active() && rbe_on.num_black_vars() >= 1,
        "RedBlackEngine must activate with black dial variable");

    std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(task.initial_state, pk.data());

    std::vector<int> rb_plan_off, rb_pref_off;
    rbe_off.evaluate(task.initial_state, pk.data(), rb_plan_off, rb_pref_off);
    REQ(std::find(rb_plan_off.begin(), rb_plan_off.end(), turn01_id) == rb_plan_off.end(),
        "without v25 CE black trigger repair, evaluate() does not repair dial before pulse-1");

    std::vector<int> rb_plan, rb_pref;
    const double h_val = rbe_on.evaluate(task.initial_state, pk.data(), rb_plan, rb_pref);
    REQ(std::isfinite(h_val) && h_val < RedBlackEngine::DEAD_END * 0.5,
        "evaluate() must return finite heuristic on solvable CE-trigger task");

    // Verify evaluate() repaired the black CE trigger `dial` from d0 -> d1 -> d2 in rb_plan!
    const bool repaired_01 =
        (std::find(rb_plan.begin(), rb_plan.end(), turn01_id) != rb_plan.end());
    const bool repaired_12 =
        (std::find(rb_plan.begin(), rb_plan.end(), turn12_id) != rb_plan.end());
    REQ(repaired_01 && repaired_12,
        "v25 CE black trigger repair must emit turn d0->d1 and d1->d2 before pulse-1");
    REQ(std::find(rb_pref.begin(), rb_pref.end(), turn01_id) != rb_pref.end(),
        "applicable first repair step turn d0->d1 must be marked preferred");

    RedBlackOptions ro;
    ro.use_v24_rb = true;
    ro.use_v25_rb = true;
    SearchResult res;
    REQ(rbe_on.run(task.initial_state, ro, res) && res.status == SearchStatus::Solved,
        "RedBlackEngine with v25 CE trigger repair must solve cleanly");
    REQ(verify_grounded_plan(task, res), "Red-Black CE trigger repair plan must verify");
}

void test_v25_p3_rb_global_potential_transferable_resource() {
    // Transferable-fuel task (mprime-like):
    // l0 has fuel=2, l1 has fuel=0, l2 has fuel=0; vehicle v0 & cargo c0 at l0, goal (at c0 l2).
    // Solvable by donating 1 fuel l0->l1 (leaving l0=1, l1=1), loading c0, driving l0->l1->l2.
    // RedBlackEngine with global-potential awareness MUST NOT falsely mark this state DEAD_END.
    const std::string dom_str = R"(
        (define (domain rb-xfer-fuel)
          (:requirements :typing :strips)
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
            :effect (and (not (at ?v ?l1)) (at ?v ?l2)
                         (not (has-fuel ?l1 ?f1)) (has-fuel ?l1 ?f2)))
          (:action load
            :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - space)
            :precondition (and (at ?c ?l) (at ?v ?l) (has-space ?v ?s1) (snext ?s2 ?s1))
            :effect (and (not (at ?c ?l)) (in ?c ?v)
                         (not (has-space ?v ?s1)) (has-space ?v ?s2)))
          (:action unload
            :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - space)
            :precondition (and (in ?c ?v) (at ?v ?l) (has-space ?v ?s1) (snext ?s1 ?s2))
            :effect (and (not (in ?c ?v)) (at ?c ?l)
                         (not (has-space ?v ?s1)) (has-space ?v ?s2)))
          (:action donate
            :parameters (?l1 ?l2 - loc ?f11 ?f12 ?f13 ?f21 ?f22 - fuel)
            :precondition (and (neq ?l1 ?l2)
                               (has-fuel ?l1 ?f11) (fnext ?f12 ?f11) (fnext ?f13 ?f12)
                               (has-fuel ?l2 ?f21) (fnext ?f21 ?f22))
            :effect (and (not (has-fuel ?l1 ?f11)) (has-fuel ?l1 ?f12)
                         (not (has-fuel ?l2 ?f21)) (has-fuel ?l2 ?f22))))
    )";
    const std::string prob_str = R"(
        (define (problem p-rb-xfer)
          (:domain rb-xfer-fuel)
          (:objects l0 l1 l2 - loc s0 s1 - space f0 f1 f2 - fuel v0 - veh c0 - cargo)
          (:init
            (conn l0 l1) (conn l1 l2) (conn l2 l0)
            (neq l0 l1) (neq l1 l0) (neq l0 l2) (neq l2 l0) (neq l1 l2) (neq l2 l1)
            (fnext f0 f1) (fnext f1 f2)
            (snext s0 s1)
            (has-fuel l0 f2) (has-fuel l1 f0) (has-fuel l2 f0)
            (at v0 l0) (has-space v0 s1) (at c0 l0))
          (:goal (at c0 l2)))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard);
    FDREncoder fdr(task, guard, nullptr, true, true, true);
    PotentialDeadEndDetector pot(task, fdr, guard, true, true, true, true);
    REQ(pot.is_active(), "PotentialDeadEndDetector must discover global fuel potential");

    const int fl0 = find_fact_id(task, "(has-fuel l0 f2)");
    REQ(fl0 >= 0 && pot.is_global_potential_var(fdr.fact_to_var(fl0)),
        "fuel variable at l0 must be recognized as a global potential variable");

    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);
    RedBlackEngine rbe(task, fdr, sg, nullptr, lm, guard, nullptr, true, &pot, nullptr,
                       true, true, /*enable_v25_rb=*/true);
    REQ(rbe.is_active() && rbe.num_black_vars() >= 1,
        "RedBlackEngine must activate on transferable-fuel task");

    std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    std::vector<int> rb_plan, rb_pref;
    fdr.pack(task.initial_state, pk.data());
    const double h0 = rbe.evaluate(task.initial_state, pk.data(), rb_plan, rb_pref);
    REQ(std::isfinite(h0) && h0 < RedBlackEngine::DEAD_END * 0.5,
        "solvable transferable-fuel state with fuel(l1)=0 and donor fuel(l0)=2 must NOT be DEAD_END");

    RedBlackOptions ro;
    ro.use_v25_rb = true;
    SearchResult res;
    REQ(rbe.run(task.initial_state, ro, res) && res.status == SearchStatus::Solved,
        "RedBlackEngine must solve transferable-fuel task cleanly");
    REQ(verify_grounded_plan(task, res), "Red-Black transferable-fuel plan must verify");
}

void test_v25_p3_rb_cyclic_scc_compact_blocker() {
    // Cyclic causal graph between carrier `pos` (p0 <-> p1 <-> p2 <-> p3, ds=4)
    // and compact reversible blocker `gate` (closed <-> open, ds=2 <= 4):
    //   - crossing p1 <-> p2 requires (gate-open)   [edge gate -> pos]
    //   - opening/closing gate requires (pos p1)    [edge pos -> gate]
    // With enable_v25_rb=true, the cyclic-SCC compact blocker retention pass keeps BOTH
    // `pos` and `gate` BLACK and solves cleanly with zero infinite recursion.
    const std::string dom_str = R"(
        (define (domain rb-cyclic-blk)
          (:requirements :strips)
          (:predicates (pos ?p) (gate-closed) (gate-open) (visited-p3))
          (:action move-01 :parameters ()
            :precondition (pos p0) :effect (and (not (pos p0)) (pos p1)))
          (:action move-10 :parameters ()
            :precondition (pos p1) :effect (and (not (pos p1)) (pos p0)))
          (:action open-gate :parameters ()
            :precondition (and (pos p1) (gate-closed))
            :effect (and (not (gate-closed)) (gate-open)))
          (:action close-gate :parameters ()
            :precondition (and (pos p1) (gate-open))
            :effect (and (not (gate-open)) (gate-closed)))
          (:action cross-12 :parameters ()
            :precondition (and (pos p1) (gate-open))
            :effect (and (not (pos p1)) (pos p2)))
          (:action cross-21 :parameters ()
            :precondition (and (pos p2) (gate-open))
            :effect (and (not (pos p2)) (pos p1)))
          (:action move-23 :parameters ()
            :precondition (pos p2) :effect (and (not (pos p2)) (pos p3) (visited-p3)))
          (:action move-32 :parameters ()
            :precondition (pos p3) :effect (and (not (pos p3)) (pos p2))))
    )";
    const std::string prob_str = R"(
        (define (problem p-cyclic-blk)
          (:domain rb-cyclic-blk)
          (:objects p0 p1 p2 p3)
          (:init (pos p0) (gate-closed))
          (:goal (and (visited-p3) (pos p0) (gate-closed))))
    )";

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    Task task = parse_and_ground(dom_str, prob_str, guard);
    FDREncoder fdr(task, guard, nullptr, true, true, true);
    SuccessorGenerator sg(task, fdr);
    LandmarkGraph lm(task, guard, &fdr);

    RedBlackEngine rbe_off(task, fdr, sg, nullptr, lm, guard, nullptr, true, nullptr, nullptr,
                           true, true, /*enable_v25_rb=*/false);
    RedBlackEngine rbe_on(task, fdr, sg, nullptr, lm, guard, nullptr, true, nullptr, nullptr,
                          true, true, /*enable_v25_rb=*/true);

    REQ(rbe_on.is_active(), "RedBlackEngine must activate on cyclic-SCC compact blocker task");
    REQ(rbe_on.num_black_vars() > rbe_off.num_black_vars(),
        "enable_v25_rb=true must retain compact reversible blocker (ds<=4) inside cyclic SCC");

    std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    std::vector<int> rb_plan, rb_pref;
    fdr.pack(task.initial_state, pk.data());
    const double h0 = rbe_on.evaluate(task.initial_state, pk.data(), rb_plan, rb_pref);
    REQ(std::isfinite(h0) && h0 < RedBlackEngine::DEAD_END * 0.5,
        "cyclic-SCC black blocker evaluate() must terminate cleanly without false DEAD_END");

    RedBlackOptions ro;
    ro.use_v25_rb = true;
    SearchResult res;
    REQ(rbe_on.run(task.initial_state, ro, res) && res.status == SearchStatus::Solved,
        "RedBlackEngine must solve cyclic-SCC compact blocker task soundly");
    REQ(verify_grounded_plan(task, res), "cyclic-SCC compact blocker RB plan must verify");
}

// ============================================================================
// Pillar 4 (v25_deadends):
//   4a. PotentialDeadEndDetector live-depleted Fleet reachability (no_refuel)
//       AND 0-1 transfer-surplus bound (mprime-like) + adversarial soundness.
//   4b. PotentialDeadEndDetector conflict-aware staged cuts: asymmetric DAG
//       (d1 -> d2) NOT capped vs symmetric mutual preclusion (d1 <-> d2) capped.
//   4c. AcyclicOneShotDeadEndDetector trail reachability (premature loop
//       closure), odd-active CC parity, solvable loop soundness, and 1-step
//       failed-literal probing.
//   4d. FreezeDeadEndDetector: 2x2 freeze deadlock, Hall bipartite matching
//       deadlock, solvable temporarily-adjacent push puzzle soundness, and
//       non-mutex CE citycar-like inactivation (!is_active()).
// ============================================================================
void test_v25_p4_potential_fleet_live_depleted_and_surplus() {
    // Part 1: Non-refuelable Fleet (no donate action): live-depleted reachability.
    const std::string dom_norefuel = R"(
        (define (domain fleet-norefuel-v25)
          (:requirements :typing :strips)
          (:types loc space fuel obj - object
                  veh cargo - obj)
          (:predicates
            (at ?o - obj ?l - loc)
            (conn ?l1 ?l2 - loc)
            (has-fuel ?l - loc ?f - fuel)
            (fnext ?f1 ?f2 - fuel)
            (in ?c - cargo ?v - veh)
            (has-space ?v - veh ?s - space)
            (snext ?s1 ?s2 - space))
          (:action move
            :parameters (?v - veh ?l1 ?l2 - loc ?f1 ?f2 - fuel)
            :precondition (and (at ?v ?l1) (conn ?l1 ?l2) (has-fuel ?l1 ?f1) (fnext ?f2 ?f1))
            :effect (and (not (at ?v ?l1)) (at ?v ?l2)
                         (not (has-fuel ?l1 ?f1)) (has-fuel ?l1 ?f2)))
          (:action load
            :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - space)
            :precondition (and (at ?c ?l) (at ?v ?l) (has-space ?v ?s1) (snext ?s2 ?s1))
            :effect (and (not (at ?c ?l)) (in ?c ?v)
                         (not (has-space ?v ?s1)) (has-space ?v ?s2)))
          (:action unload
            :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - space)
            :precondition (and (in ?c ?v) (at ?v ?l) (has-space ?v ?s1) (snext ?s1 ?s2))
            :effect (and (not (in ?c ?v)) (at ?c ?l)
                         (not (has-space ?v ?s1)) (has-space ?v ?s2))))
    )";
    // Chain l0 <-> l1 <-> l2 <-> l3. Initial fuel: l0=3, l1=1, l2=3, l3=3 (Phi=10).
    // c0 is at l0 (goal l3), v0 is at l0, v1 is at l1.
    // Moving v1 empty from l1->l2 depletes bridge node l1 to f0 (permanently exit-dead),
    // severing every live path from l0 to l3 even though Phi=9 >> dist(l0,l3)=3 and fuel(l0)=3!
    const std::string prob_bridge = R"(
        (define (problem p-bridge-dep)
          (:domain fleet-norefuel-v25)
          (:objects l0 l1 l2 l3 - loc s0 s1 - space f0 f1 f2 f3 - fuel
                    v0 v1 - veh c0 - cargo)
          (:init
            (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1) (conn l2 l3) (conn l3 l2)
            (fnext f0 f1) (fnext f1 f2) (fnext f2 f3)
            (snext s0 s1)
            (has-fuel l0 f3) (has-fuel l1 f1) (has-fuel l2 f3) (has-fuel l3 f3)
            (at v0 l0) (at v1 l1) (has-space v0 s1) (has-space v1 s1)
            (at c0 l0))
          (:goal (at c0 l3)))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_norefuel, prob_bridge, guard);
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        PotentialDeadEndDetector det_off(task, fdr, guard, true, true, true, /*enable_v25=*/false);
        PotentialDeadEndDetector det_on(task, fdr, guard, true, true, true, /*enable_v25=*/true);
        REQ(det_on.is_active(), "PotentialDeadEndDetector must activate on fleet-norefuel");

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det_on.matches_static(pk.data()) && !det_on.is_dead_end(pk.data()),
            "solvable initial bridge state must NOT be pruned");

        // Deplete bridge node l1 (f1 -> f0) by driving v1 empty l1 -> l2:
        WorkingState ws_cut = task.initial_state;
        apply_op_by_prefix(task, ws_cut, "move v1 l1 l2 f1 f0");
        fdr.pack(ws_cut, pk.data());
        REQ(!det_off.matches_static(pk.data()),
            "without v25 live-depleted reachability, depleted intermediate bridge l1 is not caught statically");
        REQ(det_on.matches_static(pk.data()) && det_on.eval_concrete_resource_lb(pk.data()) == -1,
            "with v25=true, live-depleted Fleet reachability must statically prune severed bridge");
    }

    // Also verify cargo stranded directly on a depleted non-refuelable node is pruned statically.
    const std::string prob_strand = R"(
        (define (problem p-strand-dep)
          (:domain fleet-norefuel-v25)
          (:objects l0 l1 l2 l3 - loc s0 s1 - space f0 f1 f2 f3 - fuel v0 v1 - veh c0 - cargo)
          (:init
            (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1) (conn l2 l3) (conn l3 l2)
            (fnext f0 f1) (fnext f1 f2) (fnext f2 f3)
            (snext s0 s1)
            (has-fuel l0 f3) (has-fuel l1 f1) (has-fuel l2 f3) (has-fuel l3 f3)
            (at v0 l0) (at v1 l1) (has-space v0 s1) (has-space v1 s1) (at c0 l1))
          (:goal (at c0 l3)))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_norefuel, prob_strand, guard);
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        PotentialDeadEndDetector det_on(task, fdr, guard, true, true, true, /*enable_v25=*/true);
        REQ(det_on.is_active(), "PotentialDeadEndDetector must activate on stranded-cargo task");

        WorkingState ws_dead = task.initial_state;
        apply_op_by_prefix(task, ws_dead, "move v1 l1 l2 f1 f0"); // Leaves c0 stranded at 0-fuel l1!
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_dead, pk.data());
        REQ(det_on.matches_static(pk.data()),
            "cargo stranded on depleted non-refuelable node l1 must be pruned statically");
    }

    // Part 2: Transferable fuel (mprime-like) 0-1 transfer-surplus bound S_r(s) = sum max(0, h - 1).
    const std::string dom_mprime = R"(
        (define (domain fleet-mprime-v25)
          (:requirements :typing :strips)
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
            :effect (and (not (at ?v ?l1)) (at ?v ?l2)
                         (not (has-fuel ?l1 ?f1)) (has-fuel ?l1 ?f2)))
          (:action load
            :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - space)
            :precondition (and (at ?c ?l) (at ?v ?l) (has-space ?v ?s1) (snext ?s2 ?s1))
            :effect (and (not (at ?c ?l)) (in ?c ?v)
                         (not (has-space ?v ?s1)) (has-space ?v ?s2)))
          (:action unload
            :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - space)
            :precondition (and (in ?c ?v) (at ?v ?l) (has-space ?v ?s1) (snext ?s1 ?s2))
            :effect (and (not (in ?c ?v)) (at ?c ?l)
                         (not (has-space ?v ?s1)) (has-space ?v ?s2)))
          (:action donate
            :parameters (?l1 ?l2 - loc ?f11 ?f12 ?f13 ?f21 ?f22 - fuel)
            :precondition (and (neq ?l1 ?l2)
                               (has-fuel ?l1 ?f11) (fnext ?f12 ?f11) (fnext ?f13 ?f12)
                               (has-fuel ?l2 ?f21) (fnext ?f21 ?f22))
            :effect (and (not (has-fuel ?l1 ?f11)) (has-fuel ?l1 ?f12)
                         (not (has-fuel ?l2 ?f21)) (has-fuel ?l2 ?f22))))
    )";

    // 2a. Dead end: cargo c0 starts at l0 (goal l3) along chain l0 <-> l1 <-> l2 <-> l3 <-> l4.
    //     Fuel: l0=f2 (S_1(s)=1), l1=f0, l2=f0, l3=f1, l4=f1 (Phi=4 >= dist(l0,l3)=3, l0 has fuel!).
    //     Moving c0 from l0 -> l1 -> l2 -> l3 requires departing 2 distinct zero-fuel bridge nodes
    //     (l1 and l2), strictly exceeding S_1(s)=1 while transfers remain enabled (l0=f2 >= 2)!
    const std::string prob_surplus_dead = R"(
        (define (problem p-surplus-dead)
          (:domain fleet-mprime-v25)
          (:objects l0 l1 l2 l3 l4 - loc s0 s1 - space f0 f1 f2 f3 - fuel
                    v0 v1 - veh c0 - cargo)
          (:init
            (conn l0 l1) (conn l1 l0) (conn l1 l2) (conn l2 l1)
            (conn l2 l3) (conn l3 l2) (conn l3 l4) (conn l4 l0)
            (neq l0 l1) (neq l0 l2) (neq l0 l3) (neq l0 l4)
            (neq l1 l0) (neq l1 l2) (neq l1 l3) (neq l1 l4)
            (neq l2 l0) (neq l2 l1) (neq l2 l3) (neq l2 l4)
            (neq l3 l0) (neq l3 l1) (neq l3 l2) (neq l3 l4)
            (neq l4 l0) (neq l4 l1) (neq l4 l2) (neq l4 l3)
            (fnext f0 f1) (fnext f1 f2) (fnext f2 f3)
            (snext s0 s1)
            (has-fuel l0 f2) (has-fuel l1 f0) (has-fuel l2 f0) (has-fuel l3 f1) (has-fuel l4 f1)
            (at v0 l0) (at v1 l4) (has-space v0 s1) (has-space v1 s1) (at c0 l0))
          (:goal (at c0 l3)))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_mprime, prob_surplus_dead, guard);
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        PotentialDeadEndDetector det_off(task, fdr, guard, true, true, true, /*enable_v25=*/false);
        PotentialDeadEndDetector det_on(task, fdr, guard, true, true, true, /*enable_v25=*/true);

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det_off.matches_static(pk.data()),
            "without v25 transfer-surplus bound, 2 zero-fuel departures vs S_1=1 (with transfers enabled) is missed statically");
        REQ(det_on.matches_static(pk.data()) && det_on.eval_concrete_resource_lb(pk.data()) == -1,
            "with v25=true, 0-1 transfer-surplus bound must statically prune z_req(2) > S_1(1)");
    }

    // 2b. Adversarial soundness check: SOLVABLE state where cargo c0 starts on 0-fuel node l1
    //     WITH donor l0 having fuel==2 (S_1(s) == 1 == z_req_cnt) -> MUST NOT be marked dead end!
    const std::string prob_surplus_solv = R"(
        (define (problem p-surplus-solv)
          (:domain fleet-mprime-v25)
          (:objects l0 l1 l2 - loc s0 s1 - space f0 f1 f2 - fuel v0 - veh c0 - cargo)
          (:init
            (conn l0 l1) (conn l1 l2) (conn l2 l0)
            (neq l0 l1) (neq l1 l0) (neq l0 l2) (neq l2 l0) (neq l1 l2) (neq l2 l1)
            (fnext f0 f1) (fnext f1 f2)
            (snext s0 s1)
            (has-fuel l0 f2) (has-fuel l1 f0) (has-fuel l2 f0)
            (at v0 l1) (has-space v0 s1) (at c0 l1))
          (:goal (at c0 l2)))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_mprime, prob_surplus_solv, guard);
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        PotentialDeadEndDetector det_on(task, fdr, guard, true, true, true, /*enable_v25=*/true);

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det_on.matches_static(pk.data()) && !det_on.is_dead_end(pk.data()),
            "adversarial soundness: cargo on 0-fuel node with donor fuel==2 (S_1==1) MUST NOT be dead end");

        ProbeOptions probes;
        probes.v25_deadends = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
            "solvable 0-fuel-cargo + donor-fuel-2 task must solve and verify");
    }
}

void test_v25_p4_potential_conflict_aware_staged_cuts() {
    // One-trip cave-diving staged-cut domain with 2 divers d1, d2 (capacity q4 each),
    // 7 tanks in storage, cave l0 <-> l1 <-> l2 (depth 2), goal:
    //   (and (have-photo l2) (not (in-cave d1)) (not (in-cave d2)))
    // Because both divers must exit the cave to clear (in-cave ?d), staged_lb = 7 tanks
    // (exceeding any single diver's cap=4, while two divers supply 4+4 = 8 >= 7!).
    //
    // Variant A (Asymmetric DAG preclusion d1 -> d2):
    //   hire-d1 deletes (available d2), while hire-d2 does NOT delete (available d1).
    //   Solvable by hiring d2 BEFORE d1! MUST NOT be capped or pruned!
    // Variant B (Symmetric mutual preclusion d1 <-> d2):
    //   hire-d1 deletes (available d2) AND hire-d2 deletes (available d1).
    //   At most 1 diver in {d1, d2} can ever be hired -> max supply = max(4,4) = 4 < 7 -> DEAD END!
    auto make_diver_domain = [](bool symmetric_conflict) {
        std::string dom = R"(
            (define (domain conflict-staged-v25)
              (:requirements :typing :strips :negative-preconditions)
              (:types location diver tank quantity)
              (:predicates
                (available ?d - diver)
                (at-surface ?d - diver)
                (at-diver ?d - diver ?l - location)
                (in-cave ?d - diver)
                (decompressing ?d - diver)
                (at-tank ?t - tank ?l - location)
                (in-storage ?t - tank)
                (full ?t - tank)
                (next-tank ?t1 ?t2 - tank)
                (cave-entrance ?l - location)
                (connected ?l1 ?l2 - location)
                (next-quantity ?q1 ?q2 - quantity)
                (holding ?d - diver ?t - tank)
                (capacity ?d - diver ?q - quantity)
                (have-photo ?l - location))
              (:action hire-d1 :parameters ()
                :precondition (available d1)
                :effect (and (not (available d1)) (at-surface d1) (not (available d2))))
              (:action hire-d2 :parameters ()
                :precondition (available d2)
                :effect (and (not (available d2)) (at-surface d2))";
        if (symmetric_conflict) {
            dom += " (not (available d1))";
        }
        dom += R"())
              (:action prepare-tank :parameters (?d - diver ?t1 ?t2 - tank ?q1 ?q2 - quantity)
                :precondition (and (at-surface ?d) (in-storage ?t1)
                                   (next-quantity ?q1 ?q2) (capacity ?d ?q2)
                                   (next-tank ?t1 ?t2))
                :effect (and (not (in-storage ?t1)) (in-storage ?t2)
                             (not (capacity ?d ?q2)) (capacity ?d ?q1)
                             (full ?t1) (holding ?d ?t1)))
              (:action enter-water :parameters (?d - diver ?l - location)
                :precondition (and (at-surface ?d) (cave-entrance ?l))
                :effect (and (not (at-surface ?d)) (at-diver ?d ?l) (in-cave ?d)))
              (:action pickup-tank :parameters (?d - diver ?t - tank ?l - location ?q1 ?q2 - quantity)
                :precondition (and (at-diver ?d ?l) (at-tank ?t ?l)
                                   (next-quantity ?q1 ?q2) (capacity ?d ?q2))
                :effect (and (not (at-tank ?t ?l)) (holding ?d ?t)
                             (not (capacity ?d ?q2)) (capacity ?d ?q1)))
              (:action drop-tank :parameters (?d - diver ?t - tank ?l - location ?q1 ?q2 - quantity)
                :precondition (and (at-diver ?d ?l) (holding ?d ?t)
                                   (next-quantity ?q1 ?q2) (capacity ?d ?q1))
                :effect (and (not (holding ?d ?t)) (at-tank ?t ?l)
                             (not (capacity ?d ?q1)) (capacity ?d ?q2)))
              (:action swim :parameters (?d - diver ?t - tank ?l1 ?l2 - location)
                :precondition (and (at-diver ?d ?l1) (holding ?d ?t)
                                   (full ?t) (connected ?l1 ?l2))
                :effect (and (not (at-diver ?d ?l1)) (at-diver ?d ?l2)
                             (not (full ?t))))
              (:action photograph :parameters (?d - diver ?l - location ?t - tank)
                :precondition (and (at-diver ?d ?l) (holding ?d ?t) (full ?t))
                :effect (and (not (full ?t)) (have-photo ?l)))
              (:action decompress :parameters (?d - diver ?l - location)
                :precondition (and (at-diver ?d ?l) (cave-entrance ?l) (in-cave ?d))
                :effect (and (not (at-diver ?d ?l)) (not (in-cave ?d)) (decompressing ?d))))
        )";
        return dom;
    };

    const std::string prob_str = R"(
        (define (problem p-conflict-staged)
          (:domain conflict-staged-v25)
          (:objects l0 l1 l2 - location
                    d1 d2 - diver
                    t0 t1 t2 t3 t4 t5 t6 t7 - tank
                    q0 q1 q2 q3 q4 - quantity)
          (:init (available d1) (available d2)
                 (capacity d1 q4) (capacity d2 q4)
                 (cave-entrance l0)
                 (connected l0 l1) (connected l1 l0)
                 (connected l1 l2) (connected l2 l1)
                 (in-storage t0)
                 (next-tank t0 t1) (next-tank t1 t2) (next-tank t2 t3) (next-tank t3 t4)
                 (next-tank t4 t5) (next-tank t5 t6) (next-tank t6 t7)
                 (next-quantity q0 q1) (next-quantity q1 q2)
                 (next-quantity q2 q3) (next-quantity q3 q4))
          (:goal (and (have-photo l2) (not (in-cave d1)) (not (in-cave d2)))))
    )";

    // A. Adversarial soundness: asymmetric DAG preclusion (d1 -> d2) MUST NOT be capped/pruned!
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(make_diver_domain(/*symmetric=*/false), prob_str, guard);
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        PotentialDeadEndDetector det_on(task, fdr, guard, true, true, true, /*enable_v25=*/true);
        REQ(det_on.is_active() && det_on.debug_summary().find("1trip=1") != std::string::npos,
            "one-trip staged-cut detector must activate on asymmetric diver task");

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det_on.matches_static(pk.data()) && !det_on.is_dead_end(pk.data()),
            "adversarial soundness: asymmetric DAG preclusion (d1->d2) must NOT be falsely capped/pruned");

        ProbeOptions probes;
        probes.v25_deadends = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
            "asymmetric DAG preclusion task (hire d2 before d1) must solve and verify");
    }

    // B. Symmetric mutual preclusion (d1 <-> d2): MUST be soundly capped and pruned!
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(make_diver_domain(/*symmetric=*/true), prob_str, guard);
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        PotentialDeadEndDetector det_off(task, fdr, guard, true, true, true, /*enable_v25=*/false);
        PotentialDeadEndDetector det_on(task, fdr, guard, true, true, true, /*enable_v25=*/true);
        REQ(det_on.is_active() && det_on.debug_summary().find("1trip=1") != std::string::npos,
            "one-trip staged-cut detector must activate on symmetric diver task");

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det_off.matches_static(pk.data()),
            "without v25 symmetric clique cap, supply sums both rivals (4+4=8 >= 7)");
        REQ(det_on.matches_static(pk.data()) && det_on.eval_concrete_resource_lb(pk.data()) == -1,
            "with v25=true, symmetric mutual preclusion (d1<->d2) must cap supply to max(4,4)=4 < 7");

        ProbeOptions probes;
        probes.v25_deadends = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Unsolvable,
            "symmetric mutual preclusion staged-cut task must be proved Unsolvable");
    }
}

void test_v25_p4_acyclic_trail_parity_and_probing() {
    // Part 1: Single-loop trail puzzle (Slitherlink-style) testing:
    //   (a) Premature loop closure (trail reachability kills unreachable required clue edges),
    //   (b) Disconnected odd-active components (odd-active CC parity),
    //   (c) Solvable loop completion (100% sound across every intermediate state).
    const std::string dom_trail = R"(
        (define (domain trail-loop-v25)
          (:requirements :strips :negative-preconditions)
          (:predicates
            (unstarted)
            (e-avail ?e) (e-used ?e)
            (edge ?e ?u ?v)
            (e-cell ?e ?c)
            (e-nocell ?e)
            (deg ?v ?d)
            (cell-cnt ?c ?k)
            (cnext ?k1 ?k2))
          (:action start-nocell :parameters (?e ?u ?v)
            :precondition (and (unstarted) (e-avail ?e) (e-nocell ?e) (edge ?e ?u ?v)
                               (deg ?u d0) (deg ?v d0))
            :effect (and (not (unstarted)) (not (e-avail ?e)) (e-used ?e)
                         (not (deg ?u d0)) (deg ?u d1)
                         (not (deg ?v d0)) (deg ?v d1)))
          (:action start-cell :parameters (?e ?u ?v ?c ?k1 ?k2)
            :precondition (and (unstarted) (e-avail ?e) (e-cell ?e ?c) (edge ?e ?u ?v)
                               (deg ?u d0) (deg ?v d0) (cell-cnt ?c ?k1) (cnext ?k1 ?k2))
            :effect (and (not (unstarted)) (not (e-avail ?e)) (e-used ?e)
                         (not (deg ?u d0)) (deg ?u d1)
                         (not (deg ?v d0)) (deg ?v d1)
                         (not (cell-cnt ?c ?k1)) (cell-cnt ?c ?k2)))
          (:action extend-nocell :parameters (?e ?u ?v)
            :precondition (and (e-avail ?e) (e-nocell ?e) (edge ?e ?u ?v)
                               (deg ?u d1) (deg ?v d0))
            :effect (and (not (e-avail ?e)) (e-used ?e)
                         (not (deg ?u d1)) (deg ?u d2)
                         (not (deg ?v d0)) (deg ?v d1)))
          (:action extend-cell :parameters (?e ?u ?v ?c ?k1 ?k2)
            :precondition (and (e-avail ?e) (e-cell ?e ?c) (edge ?e ?u ?v)
                               (deg ?u d1) (deg ?v d0) (cell-cnt ?c ?k1) (cnext ?k1 ?k2))
            :effect (and (not (e-avail ?e)) (e-used ?e)
                         (not (deg ?u d1)) (deg ?u d2)
                         (not (deg ?v d0)) (deg ?v d1)
                         (not (cell-cnt ?c ?k1)) (cell-cnt ?c ?k2)))
          (:action close-nocell :parameters (?e ?u ?v)
            :precondition (and (e-avail ?e) (e-nocell ?e) (edge ?e ?u ?v)
                               (deg ?u d1) (deg ?v d1))
            :effect (and (not (e-avail ?e)) (e-used ?e)
                         (not (deg ?u d1)) (deg ?u d2)
                         (not (deg ?v d1)) (deg ?v d2)))
          (:action close-cell :parameters (?e ?u ?v ?c ?k1 ?k2)
            :precondition (and (e-avail ?e) (e-cell ?e ?c) (edge ?e ?u ?v)
                               (deg ?u d1) (deg ?v d1) (cell-cnt ?c ?k1) (cnext ?k1 ?k2))
            :effect (and (not (e-avail ?e)) (e-used ?e)
                         (not (deg ?u d1)) (deg ?u d2)
                         (not (deg ?v d1)) (deg ?v d2)
                         (not (cell-cnt ?c ?k1)) (cell-cnt ?c ?k2))))
    )";

    // 1a + 1c: Two triangles (v0-v1-v2 and v3-v4-v5) linked by two bridges e6(v1-v3) & e7(v2-v4).
    // Clue cR requires 2 edges from right triangle {e3, e4, e5}.
    const std::string prob_loop = R"(
        (define (problem p-trail-loop)
          (:domain trail-loop-v25)
          (:objects v0 v1 v2 v3 v4 v5 d0 d1 d2 e0 e1 e2 e3 e4 e5 e6 e7 cR k0 k1 k2 k3)
          (:init
            (unstarted)
            (deg v0 d0) (deg v1 d0) (deg v2 d0) (deg v3 d0) (deg v4 d0) (deg v5 d0)
            (cell-cnt cR k0) (cnext k0 k1) (cnext k1 k2) (cnext k2 k3)
            (e-avail e0) (e-nocell e0) (edge e0 v0 v1) (edge e0 v1 v0)
            (e-avail e1) (e-nocell e1) (edge e1 v1 v2) (edge e1 v2 v1)
            (e-avail e2) (e-nocell e2) (edge e2 v2 v0) (edge e2 v0 v2)
            (e-avail e3) (e-cell e3 cR) (edge e3 v3 v5) (edge e3 v5 v3)
            (e-avail e4) (e-cell e4 cR) (edge e4 v5 v4) (edge e4 v4 v5)
            (e-avail e5) (e-cell e5 cR) (edge e5 v4 v3) (edge e5 v3 v4)
            (e-avail e6) (e-nocell e6) (edge e6 v1 v3) (edge e6 v3 v1)
            (e-avail e7) (e-nocell e7) (edge e7 v2 v4) (edge e7 v4 v2))
          (:goal (and (not (deg v0 d1)) (not (deg v1 d1)) (not (deg v2 d1))
                      (not (deg v3 d1)) (not (deg v4 d1)) (not (deg v5 d1))
                      (cell-cnt cR k2))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_trail, prob_loop, guard);
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        AcyclicOneShotDeadEndDetector det_off(task, fdr, guard, true, /*enable_v25=*/false);
        AcyclicOneShotDeadEndDetector det_on(task, fdr, guard, true, /*enable_v25=*/true);
        REQ(det_on.is_active(), "AcyclicOneShotDeadEndDetector must activate on trail-loop");

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);

        // Premature loop closure on left triangle (e0 -> e1 -> e2): 0 active nodes left,
        // while cR still requires 2 edges from {e3, e4, e5}!
        WorkingState ws_prem = task.initial_state;
        apply_op_by_prefix(task, ws_prem, "start-nocell e0 v0 v1");
        apply_op_by_prefix(task, ws_prem, "extend-nocell e1 v1 v2");
        apply_op_by_prefix(task, ws_prem, "close-nocell e2 v2 v0");
        fdr.pack(ws_prem, pk.data());
        REQ(!det_off.is_dead_end(pk.data(), true),
            "without v25 trail reachability, premature closed loop with free right-clue edges is missed");
        REQ(det_on.is_dead_end(pk.data(), false) && det_on.is_dead_end(pk.data(), true),
            "with v25=true, premature loop closure must be pruned by trail reachability");

        // Solvable 6-cycle completion: e0(v0-v1) -> e6(v1-v3) -> e3(v3-v5) -> e4(v5-v4) -> e7(v4-v2) -> e2(v2-v0).
        // Verify ZERO false dead ends across every single state along the valid plan!
        WorkingState ws_ok = task.initial_state;
        fdr.pack(ws_ok, pk.data());
        REQ(!det_on.is_dead_end(pk.data(), true), "initial loop state must not be dead end");
        const std::vector<std::string> valid_steps = {
            "start-nocell e0 v0 v1",
            "extend-nocell e6 v1 v3",
            "extend-cell e3 v3 v5 cr k0 k1",
            "extend-cell e4 v5 v4 cr k1 k2",
            "extend-nocell e7 v4 v2",
            "close-nocell e2 v2 v0",
        };
        for (const auto& step : valid_steps) {
            apply_op_by_prefix(task, ws_ok, step);
            fdr.pack(ws_ok, pk.data());
            REQ(!det_on.is_dead_end(pk.data(), true),
                "no state along solvable loop completion may be falsely pruned");
        }
        REQ(task.is_goal(ws_ok), "6-step loop must satisfy all goals");

        SearchResult res = run_gbfs(task, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
            "solvable trail-loop task must solve and verify");
    }

    // 1b. Disconnected odd-active components (Odd-Active CC Parity):
    //     Left 4-cycle (v0-v1-v2-v6-v0) + SINGLE bridge e_br(v1-v3) + right triangle (v3-v4-v5-v3).
    //     Crossing bridge via e0(v0-v1) then e_br(v1-v3) leaves 1 active node (v0) on the left
    //     and 1 active node (v3) on the right in disconnected remaining-edge components!
    const std::string prob_odd_cc = R"(
        (define (problem p-trail-odd-cc)
          (:domain trail-loop-v25)
          (:objects v0 v1 v2 v3 v4 v5 v6 d0 d1 d2 e0 e1 e2 e3 e4 e5 e6 e7 e8 cR k0 k1 k2 k3)
          (:init
            (unstarted)
            (deg v0 d0) (deg v1 d0) (deg v2 d0) (deg v3 d0) (deg v4 d0) (deg v5 d0) (deg v6 d0)
            (cell-cnt cR k0) (cnext k0 k1) (cnext k1 k2) (cnext k2 k3)
            (e-avail e0) (e-nocell e0) (edge e0 v0 v1) (edge e0 v1 v0)
            (e-avail e1) (e-nocell e1) (edge e1 v1 v2) (edge e1 v2 v1)
            (e-avail e2) (e-nocell e2) (edge e2 v2 v6) (edge e2 v6 v2)
            (e-avail e6) (e-nocell e6) (edge e6 v6 v0) (edge e6 v0 v6)
            (e-avail e8) (e-nocell e8) (edge e8 v2 v0) (edge e8 v0 v2)
            (e-avail e7) (e-nocell e7) (edge e7 v1 v3) (edge e7 v3 v1)
            (e-avail e3) (e-cell e3 cR) (edge e3 v3 v4) (edge e3 v4 v3)
            (e-avail e4) (e-cell e4 cR) (edge e4 v4 v5) (edge e4 v5 v4)
            (e-avail e5) (e-cell e5 cR) (edge e5 v5 v3) (edge e5 v3 v5))
          (:goal (and (not (deg v0 d1)) (not (deg v1 d1)) (not (deg v2 d1))
                      (not (deg v3 d1)) (not (deg v4 d1)) (not (deg v5 d1)) (not (deg v6 d1))
                      (cell-cnt cR k2))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_trail, prob_odd_cc, guard);
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        AcyclicOneShotDeadEndDetector det_off(task, fdr, guard, true, /*enable_v25=*/false);
        AcyclicOneShotDeadEndDetector det_on(task, fdr, guard, true, /*enable_v25=*/true);

        WorkingState ws_odd = task.initial_state;
        apply_op_by_prefix(task, ws_odd, "start-nocell e0 v0 v1");
        apply_op_by_prefix(task, ws_odd, "extend-nocell e7 v1 v3"); // Consumes sole bridge e7!
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws_odd, pk.data());

        REQ(!det_off.is_dead_end(pk.data(), true),
            "without v25 odd-active CC parity, disconnected odd-active components escape UP");
        REQ(det_on.is_dead_end(pk.data(), false) && det_on.is_dead_end(pk.data(), true),
            "with v25=true, disconnected odd-active components (1 left, 1 right) must be pruned");
    }

    // Part 2: 1-Step Failed-Literal Probing (Step 5):
    //   3-vertex odd-matching triangle (u, v, w) where each vertex wants deg=1 and has 2 incident
    //   edges (alive == need + 1 = 2 everywhere, so bidirectional UP cannot force or kill anything).
    //   Probing e1=(u,v): forcing e1 kills e2,e3 -> w starved; killing e1 forces e2,e3 -> w overshoots!
    const std::string dom_probe = R"(
        (define (domain probe-oneshot-v25)
          (:requirements :strips)
          (:predicates (e-avail ?e) (e-used ?e) (edge ?e ?u ?v) (deg ?v ?d) (next ?d1 ?d2))
          (:action use-edge :parameters (?e ?u ?v ?du1 ?du2 ?dv1 ?dv2)
            :precondition (and (e-avail ?e) (edge ?e ?u ?v)
                               (deg ?u ?du1) (next ?du1 ?du2)
                               (deg ?v ?dv1) (next ?dv1 ?dv2))
            :effect (and (not (e-avail ?e)) (e-used ?e)
                         (not (deg ?u ?du1)) (deg ?u ?du2)
                         (not (deg ?v ?dv1)) (deg ?v ?dv2))))
    )";
    const std::string prob_tri_dead = R"(
        (define (problem p-tri-dead)
          (:domain probe-oneshot-v25)
          (:objects e1 e2 e3 u v w d0 d1 d2)
          (:init (e-avail e1) (e-avail e2) (e-avail e3)
                 (edge e1 u v) (edge e2 u w) (edge e3 v w)
                 (deg u d0) (deg v d0) (deg w d0)
                 (next d0 d1) (next d1 d2))
          (:goal (and (deg u d1) (deg v d1) (deg w d1))))
    )";
    const std::string prob_tri_solv = R"(
        (define (problem p-tri-solv)
          (:domain probe-oneshot-v25)
          (:objects e1 e2 e3 u v w d0 d1 d2)
          (:init (e-avail e1) (e-avail e2) (e-avail e3)
                 (edge e1 u v) (edge e2 u w) (edge e3 v w)
                 (deg u d0) (deg v d0) (deg w d0)
                 (next d0 d1) (next d1 d2))
          (:goal (and (deg u d1) (deg v d1) (deg w d2))))
    )";
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task t_dead = parse_and_ground(dom_probe, prob_tri_dead, guard);
        FDREncoder fdr_d(t_dead, guard, nullptr, true, true, true);
        AcyclicOneShotDeadEndDetector det_off(t_dead, fdr_d, guard, true, /*enable_v25=*/false);
        AcyclicOneShotDeadEndDetector det_on(t_dead, fdr_d, guard, true, /*enable_v25=*/true);

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr_d.words_per_state()), 0ULL);
        fdr_d.pack(t_dead.initial_state, pk.data());
        REQ(!det_off.is_dead_end(pk.data(), true),
            "without v25 failed-literal probing, slack-1 odd triangle escapes UP");
        REQ(det_on.is_dead_end(pk.data(), true),
            "with v25=true, 1-step failed-literal probing must immediately prove odd triangle dead end");

        Task t_solv = parse_and_ground(dom_probe, prob_tri_solv, guard);
        FDREncoder fdr_s(t_solv, guard, nullptr, true, true, true);
        AcyclicOneShotDeadEndDetector det_s(t_solv, fdr_s, guard, true, /*enable_v25=*/true);
        pk.assign(static_cast<std::size_t>(fdr_s.words_per_state()), 0ULL);
        fdr_s.pack(t_solv.initial_state, pk.data());
        REQ(!det_s.is_dead_end(pk.data(), true),
            "solvable triangle (deg u=1, v=1, w=2) must NOT be falsely pruned by probing");
    }
}

void test_v25_p4_freeze_deadends_and_soundness() {
    // Sokoban-style push puzzle domain (exact-1 mutex per cell over {clear, player, stones}):
    const std::string dom_soko = R"(
        (define (domain mini-soko-v25)
          (:requirements :typing :strips)
          (:types thing loc - object
                  player stone - thing)
          (:predicates
            (at ?t - thing ?l - loc)
            (clear ?l - loc)
            (adj ?a ?b - loc)
            (push-line ?p ?s ?d - loc)
            (is-goal ?l - loc)
            (is-nongoal ?l - loc)
            (at-goal ?s - stone))
          (:action move :parameters (?p - player ?from ?to - loc)
            :precondition (and (at ?p ?from) (clear ?to) (adj ?from ?to))
            :effect (and (not (at ?p ?from)) (at ?p ?to)
                         (not (clear ?to)) (clear ?from)))
          (:action push-to-goal :parameters (?p - player ?s - stone ?pfrom ?sfrom ?sto - loc)
            :precondition (and (at ?p ?pfrom) (at ?s ?sfrom) (clear ?sto)
                               (push-line ?pfrom ?sfrom ?sto) (is-goal ?sto))
            :effect (and (not (at ?p ?pfrom)) (at ?p ?sfrom)
                         (not (at ?s ?sfrom)) (at ?s ?sto)
                         (not (clear ?sto)) (clear ?pfrom)
                         (at-goal ?s)))
          (:action push-to-nongoal :parameters (?p - player ?s - stone ?pfrom ?sfrom ?sto - loc)
            :precondition (and (at ?p ?pfrom) (at ?s ?sfrom) (clear ?sto)
                               (push-line ?pfrom ?sfrom ?sto) (is-nongoal ?sto))
            :effect (and (not (at ?p ?pfrom)) (at ?p ?sfrom)
                         (not (at ?s ?sfrom)) (at ?s ?sto)
                         (not (clear ?sto)) (clear ?pfrom)
                         (not (at-goal ?s)))))
    )";

    auto grid_facts = [](int rows, int cols) {
        std::string s;
        auto cid = [](int r, int c) {
            std::string out(1, 'c');
            out += std::to_string(r);
            out.push_back('_');
            out += std::to_string(c);
            return out;
        };
        const int dr[4] = {-1, 1, 0, 0};
        const int dc[4] = {0, 0, -1, 1};
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                for (int d = 0; d < 4; ++d) {
                    const int r1 = r + dr[d];
                    const int c1 = c + dc[d];
                    if (r1 >= 0 && r1 < rows && c1 >= 0 && c1 < cols) {
                        s.append(" (adj ");
                        s.append(cid(r, c));
                        s.push_back(' ');
                        s.append(cid(r1, c1));
                        s.push_back(')');
                        const int r2 = r1 + dr[d];
                        const int c2 = c1 + dc[d];
                        if (r2 >= 0 && r2 < rows && c2 >= 0 && c2 < cols) {
                            s.append(" (push-line ");
                            s.append(cid(r, c));
                            s.push_back(' ');
                            s.append(cid(r1, c1));
                            s.push_back(' ');
                            s.append(cid(r2, c2));
                            s.push_back(')');
                        }
                    }
                }
            }
        }
        return s;
    };

    // 1. 2x2 freeze deadlock on a 5x5 grid:
    //    Initially s1@c1_1, s2@c1_3 (1-cell gap!), s3@c2_1, s4@c2_2, p0@c1_4 (solvable: not frozen).
    //    Pushing s2 left from c1_3 -> c1_2 completes the 2x2 block {c1_1, c1_2, c2_1, c2_2},
    //    where all 4 stones mutually block every push -> freeze fixpoint detects deadlock!
    {
        std::string prob = "(define (problem p-freeze-2x2) (:domain mini-soko-v25)\n"
                           "  (:objects p0 - player s1 s2 s3 s4 - stone\n            ";
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                prob.push_back('c');
                prob += std::to_string(r);
                prob.push_back('_');
                prob += std::to_string(c);
                prob.push_back(' ');
            }
        }
        prob.append("- loc)\n  (:init\n");
        prob.append(grid_facts(5, 5));
        prob.append("\n    (at p0 c1_4) (at s1 c1_1) (at s2 c1_3) (at s3 c2_1) (at s4 c2_2)\n");
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                const bool occ = (r == 1 && c == 4) || (r == 1 && c == 1) ||
                                 (r == 1 && c == 3) || (r == 2 && c == 1) || (r == 2 && c == 2);
                std::string nm(1, 'c');
                nm.append(std::to_string(r));
                nm.push_back('_');
                nm.append(std::to_string(c));
                if (!occ) {
                    prob.append(" (clear ");
                    prob.append(nm);
                    prob.push_back(')');
                }
                if (r == 4 && c < 4) {
                    prob.append(" (is-goal ");
                    prob.append(nm);
                    prob.push_back(')');
                } else {
                    prob.append(" (is-nongoal ");
                    prob.append(nm);
                    prob.push_back(')');
                }
            }
        }
        prob += ")\n  (:goal (and (at-goal s1) (at-goal s2) (at-goal s3) (at-goal s4))))\n";

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_soko, prob, guard);
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        FreezeDeadEndDetector det(task, fdr, guard, /*enable_v25=*/true);
        REQ(det.is_active() && det.num_tokens() == 4,
            "FreezeDeadEndDetector must activate on 4-stone Sokoban grid");

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det.is_dead_end(pk.data(), /*full_matching=*/true),
            "initial non-blocked 4-stone state must NOT be flagged dead end");

        WorkingState ws_frozen = task.initial_state;
        apply_op_by_prefix(task, ws_frozen, "push-to-nongoal p0 s2 c1_4 c1_3 c1_2");
        fdr.pack(ws_frozen, pk.data());
        REQ(det.is_dead_end(pk.data(), /*full_matching=*/false),
            "2x2 freeze deadlock must be detected by fast freeze fixpoint alone");
        REQ(det.is_dead_end(pk.data(), /*full_matching=*/true),
            "2x2 freeze deadlock must be detected with full matching");
    }

    // 2. Bipartite Hall-matching deadlock (2 movable stones, 2 shared goal slots {t4, b2},
    //    both stones can reach every cell from init, then pushing both one-way into the top lane
    //    leaves BOTH stones movable yet able to reach ONLY {t4}):
    //    Freeze-only returns false, while Kuhn bipartite Hall matching returns true!
    {
        const std::string prob_hall = R"(
            (define (problem p-hall-dead)
              (:domain mini-soko-v25)
              (:objects p0 - player s1 s2 - stone
                        t0 t1 t2 t3 t4 t5 m0 m1 m2 m3 b1 b2 b3 - loc)
              (:init
                (adj t0 t1) (adj t1 t0) (adj t1 t2) (adj t2 t1)
                (adj t2 t3) (adj t3 t2) (adj t3 t4) (adj t4 t3) (adj t4 t5) (adj t5 t4)
                (push-line t0 t1 t2) (push-line t2 t1 t0)
                (push-line t1 t2 t3) (push-line t3 t2 t1)
                (push-line t2 t3 t4) (push-line t4 t3 t2)
                (push-line t3 t4 t5) (push-line t5 t4 t3)
                (adj m0 m1) (adj m1 m0) (adj m1 m2) (adj m2 m1) (adj m2 m3) (adj m3 m2)
                (adj m1 t0) (adj t0 m1) (adj t2 m3) (adj m3 t2) (adj m2 m0) (adj m0 m2)
                (adj m1 t1) (adj t1 m1)
                (adj m1 b1) (adj b1 m1) (adj b1 b2) (adj b2 b1) (adj b2 b3) (adj b3 b2)
                (push-line m0 m1 t1)
                (push-line m3 m2 m1) (push-line b1 m1 m2)
                (push-line m2 m1 b1) (push-line m1 b1 b2) (push-line b1 b2 b3)
                (at p0 m0) (at s2 m1) (at s1 m2)
                (clear t0) (clear t1) (clear t2) (clear t3) (clear t4) (clear t5)
                (clear m3) (clear b1) (clear b2) (clear b3)
                (is-nongoal t0) (is-nongoal t1) (is-nongoal t2) (is-nongoal t3)
                (is-goal t4) (is-nongoal t5)
                (is-nongoal m0) (is-nongoal m1) (is-nongoal m2) (is-nongoal m3)
                (is-nongoal b1) (is-goal b2) (is-nongoal b3))
              (:goal (and (at-goal s1) (at-goal s2))))
        )";

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_soko, prob_hall, guard);
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        FreezeDeadEndDetector det(task, fdr, guard, /*enable_v25=*/true);
        REQ(det.is_active() && det.num_tokens() == 2,
            "FreezeDeadEndDetector must activate on 2-stone bipartite Hall puzzle");

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det.is_dead_end(pk.data(), /*full_matching=*/true),
            "initial solvable 2-stone 2-goal-slot state must NOT be flagged dead end");

        // Push both s2 and s1 one-way into the top lane (s2@t3, s1@t1):
        // both can still move freely, yet neither can reach b2 (only 1 goal slot t4 for 2 stones!).
        WorkingState ws_hall = task.initial_state;
        apply_op_by_prefix(task, ws_hall, "push-to-nongoal p0 s2 m0 m1 t1");
        apply_op_by_prefix(task, ws_hall, "move p0 m1 t0");
        apply_op_by_prefix(task, ws_hall, "push-to-nongoal p0 s2 t0 t1 t2");
        apply_op_by_prefix(task, ws_hall, "push-to-nongoal p0 s2 t1 t2 t3");
        apply_op_by_prefix(task, ws_hall, "move p0 t2 m3");
        apply_op_by_prefix(task, ws_hall, "push-to-nongoal p0 s1 m3 m2 m1");
        apply_op_by_prefix(task, ws_hall, "move p0 m2 m0");
        apply_op_by_prefix(task, ws_hall, "push-to-nongoal p0 s1 m0 m1 t1");
        fdr.pack(ws_hall, pk.data());
        REQ(!det.is_dead_end(pk.data(), /*full_matching=*/false),
            "both stones are currently movable so freeze-only check must return false");
        REQ(det.is_dead_end(pk.data(), /*full_matching=*/true),
            "bipartite Hall matching must prove 2 stones with 1 reachable goal slot is a dead end");
    }

    // 3. Adversarial soundness check #1: Solvable push puzzle where stone s1 is temporarily
    //    blocked by adjacent stone s2, which CAN move away first!
    //    Geometry:
    //      Horizontal tunnel row 1: c1_0 - c1_1(s1) - c1_2(s2) - c1_3(goal1)
    //      Vertical cross at col 2: c0_2 - c1_2(s2) - c2_2(goal2)
    //      Player corridor around top: c0_0(p0) - c0_1 - c0_2 and c0_0 - c1_0.
    //    Initially s1 at c1_1 can ONLY move horizontally, which is blocked by s2 at c1_2!
    //    Yet s2 at c1_2 CAN be pushed down to c2_2 (goal2), unblocking c1_2 so s1 can then be
    //    pushed from c1_1 -> c1_2 -> c1_3 (goal1)!
    {
        const std::string prob_solv_adj = R"(
            (define (problem p-soko-solv-adj)
              (:domain mini-soko-v25)
              (:objects p0 - player s1 s2 - stone
                        c0_0 c0_1 c0_2 c1_0 c1_1 c1_2 c1_3 c2_2 - loc)
              (:init
                (adj c0_0 c0_1) (adj c0_1 c0_0) (adj c0_1 c0_2) (adj c0_2 c0_1)
                (adj c0_0 c1_0) (adj c1_0 c0_0)
                (adj c1_0 c1_1) (adj c1_1 c1_0) (adj c1_1 c1_2) (adj c1_2 c1_1)
                (adj c1_2 c1_3) (adj c1_3 c1_2)
                (adj c0_2 c1_2) (adj c1_2 c0_2) (adj c1_2 c2_2) (adj c2_2 c1_2)
                (push-line c1_0 c1_1 c1_2) (push-line c1_2 c1_1 c1_0)
                (push-line c1_1 c1_2 c1_3) (push-line c1_3 c1_2 c1_1)
                (push-line c0_2 c1_2 c2_2) (push-line c2_2 c1_2 c0_2)
                (at p0 c0_0) (at s1 c1_1) (at s2 c1_2)
                (clear c0_1) (clear c0_2) (clear c1_0) (clear c1_3) (clear c2_2)
                (is-nongoal c0_0) (is-nongoal c0_1) (is-nongoal c0_2)
                (is-nongoal c1_0) (is-nongoal c1_1) (is-nongoal c1_2)
                (is-goal c1_3) (is-goal c2_2))
              (:goal (and (at-goal s1) (at-goal s2))))
        )";

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_soko, prob_solv_adj, guard);
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        FreezeDeadEndDetector det(task, fdr, guard, /*enable_v25=*/true);
        REQ(det.is_active(), "FreezeDeadEndDetector must activate on solvable push puzzle");

        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(task.initial_state, pk.data());
        REQ(!det.is_dead_end(pk.data(), true),
            "adversarial soundness: stone temporarily blocked by movable adjacent stone MUST NOT be pruned");

        ProbeOptions probes;
        probes.v25_deadends = true;
        SearchResult res = run_gbfs(task, guard, true, true, probes);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
            "solvable adjacent-stone push puzzle must solve and verify");
    }

    // 4. Adversarial soundness check #2: Non-mutex CE task (citycar-like `destroy_road` that
    //    places a car onto a junction via conditional effect without clearing `(clear ?j)`)
    //    MUST NOT activate FreezeDeadEndDetector (`!is_active()`).
    {
        const std::string dom_citycar = R"(
            (define (domain mini-citycar-ce)
              (:requirements :typing :strips :conditional-effects)
              (:types car junc road)
              (:predicates
                (at-car ?c - car ?j - junc)
                (on-road ?c - car ?r - road)
                (clear ?j - junc)
                (road-conn ?r - road ?j1 ?j2 - junc)
                (built ?r - road))
              (:action drive-to-road :parameters (?c - car ?r - road ?j1 ?j2 - junc)
                :precondition (and (at-car ?c ?j1) (built ?r) (road-conn ?r ?j1 ?j2))
                :effect (and (not (at-car ?c ?j1)) (clear ?j1) (on-road ?c ?r)))
              (:action drive-off-road :parameters (?c - car ?r - road ?j1 ?j2 - junc)
                :precondition (and (on-road ?c ?r) (built ?r) (road-conn ?r ?j1 ?j2) (clear ?j2))
                :effect (and (not (on-road ?c ?r)) (not (clear ?j2)) (at-car ?c ?j2)))
              (:action destroy-road :parameters (?r - road ?j1 ?j2 - junc)
                :precondition (and (built ?r) (road-conn ?r ?j1 ?j2))
                :effect (and (not (built ?r))
                             (forall (?c - car)
                               (when (on-road ?c ?r)
                                 (and (not (on-road ?c ?r)) (at-car ?c ?j1)))))))
        )";
        const std::string prob_citycar = R"(
            (define (problem p-citycar)
              (:domain mini-citycar-ce)
              (:objects c1 c2 - car j0 j1 j2 j3 - junc r1 r2 - road)
              (:init
                (at-car c1 j0) (at-car c2 j2) (clear j1) (clear j3)
                (built r1) (built r2)
                (road-conn r1 j0 j1) (road-conn r2 j2 j3))
              (:goal (and (at-car c1 j1) (at-car c2 j3))))
        )";
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_citycar, prob_citycar, guard);
        REQ(task.has_conditional_effects(), "mini-citycar task must contain conditional effects");
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        FreezeDeadEndDetector det(task, fdr, guard, /*enable_v25=*/true);
        REQ(!det.is_active(),
            "adversarial soundness: non-mutex CE citycar-like task MUST NOT activate FreezeDeadEndDetector");
    }
}

// ============================================================================
// Pillar 5 (v25_lifted_ground):
//   5a. Static-graph A* guided DemandRelaxation on a large synthetic 15x15
//       grid (225 cells, num_objects >= 200) solved cleanly by run_lifted
//       with v25_lifted=true.
//   5b. Static AC-3 domain tightening in both ground_task(..., v25_ground_opt=true)
//       and run_lifted: verify exact identical reachable operator set (zero
//       missing valid operators, statically dead bindings eliminated).
// ============================================================================
void test_v25_p5_lifted_static_graph_astar_grid() {
    const std::string dom_str = R"(
        (define (domain grid15-lifted)
          (:requirements :typing :strips)
          (:types agent cell)
          (:predicates
            (at ?a - agent ?c - cell)
            (adj ?c1 ?c2 - cell)
            (key-at ?c - cell)
            (has-key ?a - agent))
          (:action move :parameters (?a - agent ?from ?to - cell)
            :precondition (and (at ?a ?from) (adj ?from ?to))
            :effect (and (not (at ?a ?from)) (at ?a ?to)))
          (:action pickup-key :parameters (?a - agent ?c - cell)
            :precondition (and (at ?a ?c) (key-at ?c))
            :effect (and (not (key-at ?c)) (has-key ?a))))
    )";

    // 15x15 = 225 cells (+ 1 agent = 226 objects >= 200) with two internal barrier walls
    // (each with a single doorway) so greedy Manhattan/BFS must navigate around obstacles.
    constexpr int kN = 15;
    auto is_wall = [](int r, int c) {
        if (c == 5 && r != 12) return true;
        if (c == 10 && r != 2) return true;
        return false;
    };
    auto cname = [](int r, int c) {
        std::string out("c_");
        out += std::to_string(r);
        out.push_back('_');
        out += std::to_string(c);
        return out;
    };

    std::string prob_str = "(define (problem p-grid15) (:domain grid15-lifted)\n  (:objects a1 - agent\n    ";
    int obj_cnt = 1;
    for (int r = 0; r < kN; ++r) {
        for (int c = 0; c < kN; ++c) {
            prob_str.append(cname(r, c));
            prob_str.push_back(' ');
            ++obj_cnt;
        }
    }
    REQ(obj_cnt == 226 && obj_cnt >= 200, "15x15 grid must have >= 200 objects");
    prob_str.append("- cell)\n  (:init\n    (at a1 c_0_0) (key-at c_0_7)\n");
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
    for (int r = 0; r < kN; ++r) {
        for (int c = 0; c < kN; ++c) {
            if (is_wall(r, c)) continue;
            for (int d = 0; d < 4; ++d) {
                const int nr = r + dr[d];
                const int nc = c + dc[d];
                if (nr >= 0 && nr < kN && nc >= 0 && nc < kN && !is_wall(nr, nc)) {
                    prob_str.append("    (adj ");
                    prob_str.append(cname(r, c));
                    prob_str.push_back(' ');
                    prob_str.append(cname(nr, nc));
                    prob_str.append(")\n");
                }
            }
        }
    }
    prob_str += "  )\n  (:goal (and (has-key a1) (at a1 c_14_14))))\n";

    auto dom = parse_domain_str(dom_str);
    auto prob = parse_problem_str(prob_str);
    REQ(is_lifted_eligible(dom, prob), "15x15 grid must be lifted-eligible");

    // 1. Lifted GBFS + DemandRelaxation directly (run_agenda=false forces DemandRelaxation A* path!)
    {
        ResourceGuard guard(15.0, fixture_memory_mb(512));
        LiftedOptions lopt;
        lopt.run_agenda = false;
        lopt.run_gbfs = true;
        lopt.v25_lifted = true;
        SearchResult lres = run_lifted(dom, prob, guard, lopt);
        REQ(lres.status == SearchStatus::Solved,
            "run_lifted (GBFS + v25 static-graph A* DemandRelaxation) must solve 15x15 grid");
        Task gt = ground_task(dom, prob, guard);
        REQ(verify_grounded_plan(gt, lres),
            "lifted 15x15 grid GBFS plan must verify against exact grounded semantics");
    }

    // 2. Full run_lifted (agenda + GBFS) with v25_lifted=true
    {
        ResourceGuard guard(15.0, fixture_memory_mb(512));
        LiftedOptions lopt;
        lopt.run_agenda = true;
        lopt.run_gbfs = true;
        lopt.v25_lifted = true;
        SearchResult lres = run_lifted(dom, prob, guard, lopt);
        REQ(lres.status == SearchStatus::Solved,
            "full run_lifted with v25_lifted=true must solve 15x15 grid cleanly");
        Task gt = ground_task(dom, prob, guard);
        REQ(verify_grounded_plan(gt, lres),
            "full lifted 15x15 grid plan must verify against exact grounded semantics");
    }
}

void test_v25_p5_static_ac3_domain_tightening() {
    // 4-parameter action `hop-chain(?a ?b ?c ?d)` with cascading static predicates + inequality:
    //   (link1 ?a ?b) & (link2 ?b ?c) & (link3 ?c ?d) & (not (= ?a ?c)) & (valid-end ?d)
    // plus a completely statically dead action `dead-chain(?a ?b ?c)` whose join is empty.
    // Multi-pass AC-3 eliminates all dead objects/bindings while retaining the EXACT identical
    // set of reachable ground operators!
    const std::string dom_str = R"(
        (define (domain ac3-tighten-v25)
          (:requirements :typing :strips :equality :negative-preconditions)
          (:types node)
          (:predicates
            (token ?x - node)
            (reached ?x - node)
            (link1 ?a ?b - node)
            (link2 ?b ?c - node)
            (link3 ?c ?d - node)
            (dead-a ?a ?b - node)
            (dead-b ?b ?c - node)
            (valid-end ?d - node))
          (:action hop-chain :parameters (?a ?b ?c ?d - node)
            :precondition (and (token ?a)
                               (link1 ?a ?b) (link2 ?b ?c) (link3 ?c ?d)
                               (valid-end ?d) (not (= ?a ?c)))
            :effect (and (not (token ?a)) (token ?d) (reached ?d)))
          (:action dead-chain :parameters (?a ?b ?c - node)
            :precondition (and (token ?a) (dead-a ?a ?b) (dead-b ?b ?c))
            :effect (reached ?c)))
    )";

    std::string prob_str = "(define (problem p-ac3) (:domain ac3-tighten-v25)\n  (:objects ";
    for (int i = 0; i < 30; ++i) {
        prob_str.append("n");
        prob_str.append(std::to_string(i));
        prob_str.append(" ");
    }
    prob_str.append("- node)\n  (:init (token n0)\n");
    // Many distractor link1 edges n0..n19 -> n1..n20
    for (int i = 0; i < 20; ++i) {
        prob_str.append("    (link1 n");
        prob_str.append(std::to_string(i));
        prob_str.append(" n");
        prob_str.append(std::to_string(i + 1));
        prob_str.append(")\n");
    }
    // Narrower link2 edges (including one self-cycle n0->n1->n0 blocked by (not (= ?a ?c))!)
    prob_str.append("    (link2 n1 n0)\n");
    for (int i = 1; i <= 10; ++i) {
        prob_str.append("    (link2 n");
        prob_str.append(std::to_string(i));
        prob_str.append(" n");
        prob_str.append(std::to_string(i + 1));
        prob_str.append(")\n");
    }
    // Even narrower link3 edges: only n2->n3, n5->n6, n6->n7, n10->n11
    prob_str.append("    (link3 n0 n3) (link3 n2 n3) (link3 n5 n6) (link3 n6 n7) (link3 n10 n11)\n");
    // Only n3 and n6 are valid-end (n3 feeds next hop n3->n4->n5->n6!)
    prob_str.append("    (valid-end n3) (valid-end n6)\n");
    // Disjoint dead-a (n0..n9 -> n10..n19) vs dead-b (n20..n24 -> n25..n29): empty static join!
    for (int i = 0; i < 10; ++i) {
        prob_str.append("    (dead-a n");
        prob_str.append(std::to_string(i));
        prob_str.append(" n");
        prob_str.append(std::to_string(i + 10));
        prob_str.append(")\n");
    }
    for (int i = 20; i < 25; ++i) {
        prob_str.append("    (dead-b n");
        prob_str.append(std::to_string(i));
        prob_str.append(" n");
        prob_str.append(std::to_string(i + 5));
        prob_str.append(")\n");
    }
    prob_str.append("  )\n  (:goal (reached n6)))\n");

    ResourceGuard guard(10.0, fixture_memory_mb(512));
    auto dom = parse_domain_str(dom_str);
    auto prob = parse_problem_str(prob_str);

    // 1. Compare ground_task with v25_ground_opt=false vs v25_ground_opt=true:
    //    exact identical reachable operator set, zero missing valid ops, zero dead-chain ops!
    Task t_off = ground_task(dom, prob, guard, true, false, true, true, true,
                             /*v25_ground_opt=*/false);
    Task t_on = ground_task(dom, prob, guard, true, false, true, true, true,
                            /*v25_ground_opt=*/true);

    const std::vector<std::string> ops_off = sorted_op_names(t_off);
    const std::vector<std::string> ops_on = sorted_op_names(t_on);
    REQ(ops_on == ops_off,
        "v25_ground_opt static AC-3 must preserve the EXACT identical reachable operator set");
    REQ(find_op_by_prefix(t_on, "dead-chain") < 0,
        "statically dead action dead-chain must have 0 grounded instances");
    REQ(find_op_by_prefix(t_on, "hop-chain n0 n1 n2 n3") >= 0 &&
            find_op_by_prefix(t_on, "hop-chain n3 n4 n5 n6") >= 0,
        "valid 2-hop solution operators must be preserved by AC-3");
    REQ(find_op_by_prefix(t_on, "hop-chain n0 n1 n0 n3") < 0,
        "inequality-violating binding (?a=?c=n0) must be eliminated");

    SearchResult gres = run_gbfs(t_on, guard);
    REQ(gres.status == SearchStatus::Solved && verify_grounded_plan(t_on, gres) &&
            verify_grounded_plan(t_off, gres),
        "AC-3 grounded task must solve and verify identically on both t_on and t_off");

    // 2. Verify run_lifted with v25_lifted=false and v25_lifted=true both solve and match exact semantics.
    for (bool use_v25 : {false, true}) {
        LiftedOptions lopt;
        lopt.run_agenda = true;
        lopt.run_gbfs = true;
        lopt.v25_lifted = use_v25;
        SearchResult lres = run_lifted(dom, prob, guard, lopt);
        REQ(lres.status == SearchStatus::Solved,
            "run_lifted must solve AC-3 chain task cleanly");
        REQ(verify_grounded_plan(t_off, lres),
            "lifted AC-3 plan must verify against unoptimized grounded task");
        REQ(lres.plan.size() == 2ULL, "exact 2-hop chain plan must have length 2");
    }

    // 3. Statically dead unsolvable variant: remove (valid-end n6) so goal (reached n6) has zero
    //    valid groundings -> both ground_task + run_gbfs and run_lifted prove Unsolvable!
    std::string prob_unsolv = prob_str;
    const std::size_t pos_ve6 = prob_unsolv.find("(valid-end n6)");
    REQ(pos_ve6 != std::string::npos, "valid-end n6 must exist in template problem");
    prob_unsolv.erase(pos_ve6, std::string("(valid-end n6)").size());

    auto prob_u = parse_problem_str(prob_unsolv);
    Task tu_off = ground_task(dom, prob_u, guard, true, false, true, true, true, false);
    Task tu_on = ground_task(dom, prob_u, guard, true, false, true, true, true, true);
    REQ(sorted_op_names(tu_on) == sorted_op_names(tu_off),
        "AC-3 operator set must also match identically on unsolvable problem");
    REQ(run_gbfs(tu_on, guard).status == SearchStatus::Unsolvable,
        "statically dead goal must be proved Unsolvable in grounded search");

    LiftedOptions lu_opt;
    lu_opt.run_agenda = true;
    lu_opt.run_gbfs = true;
    lu_opt.v25_lifted = true;
    REQ(run_lifted(dom, prob_u, guard, lu_opt).status == SearchStatus::Unsolvable,
        "statically dead goal must be proved Unsolvable in lifted AC-3 search");
}

// ============================================================================
// Wave-2 Test 1: Stratified-Axiom Proof-and-Cut (multi-fault + backup reroute
// + dynamic cut rollback + unsolvable soundness)
// ============================================================================
void test_v25_w2_stratified_axiom_proof_and_cut() {
    const std::string dom_str = R"(
        (define (domain psr-proofcut-v25)
          (:requirements :strips :typing :negative-preconditions :derived-predicates)
          (:types node pad)
          (:predicates
            (power ?n - node)
            (conn ?a ?b - node)
            (closed ?a ?b - node)
            (open ?a ?b - node)
            (faulted ?n - node)
            (live ?n - node)
            (fault-active ?n - node)
            (any-fault)
            (pa ?p - pad)
            (pb ?p - pad))
          (:derived (live ?n - node) (power ?n))
          (:derived (live ?n - node)
            (exists (?m - node) (and (live ?m) (conn ?m ?n) (closed ?m ?n))))
          (:derived (fault-active ?n - node)
            (and (live ?n) (faulted ?n)))
          (:derived (any-fault)
            (exists (?n - node) (fault-active ?n)))
          (:action close-switch
            :parameters (?a ?b - node)
            :precondition (and (conn ?a ?b) (open ?a ?b) (not (any-fault)))
            :effect (and (closed ?a ?b) (not (open ?a ?b))))
          (:action open-switch
            :parameters (?a ?b - node)
            :precondition (and (conn ?a ?b) (closed ?a ?b))
            :effect (and (open ?a ?b) (not (closed ?a ?b))))
          (:action flip-pad
            :parameters (?p - pad)
            :precondition (pa ?p)
            :effect (and (pb ?p) (not (pa ?p)))))
    )";

    auto build_prob = [&](bool include_backup, int num_pads) -> std::string {
        std::string p = "(define (problem p-psr-cut) (:domain psr-proofcut-v25)\n"
                        "  (:objects src f1 n1 b1 b2 tgt1 f2 m1 c1 tgt2 - node\n";
        if (num_pads > 0) {
            p.append("            ");
            for (int i = 0; i < num_pads; ++i) {
                p.append("d");
                p.append(std::to_string(i));
                p.push_back(' ');
            }
            p.append("- pad\n");
        }
        p.append("  )\n  (:init\n"
                 "    (power src)\n"
                 "    ;; Faulted primary path 1: src -> f1 -> n1 -> tgt1 (f1 is faulted!)\n"
                 "    (faulted f1)\n"
                 "    (conn src f1) (open src f1)\n"
                 "    (conn f1 n1) (closed f1 n1)\n"
                 "    (conn n1 tgt1) (closed n1 tgt1)\n"
                 "    ;; Faulted active path 2: src -> f2 -> m1 -> tgt2 (initially energized -> any-fault!)\n"
                 "    (faulted f2)\n"
                 "    (conn src f2) (closed src f2)\n"
                 "    (conn f2 m1) (closed f2 m1)\n"
                 "    (conn m1 tgt2) (open m1 tgt2)\n"
                 "    ;; Healthy backup path 2: src -> c1 -> tgt2\n"
                 "    (conn src c1) (open src c1)\n"
                 "    (conn c1 tgt2) (open c1 tgt2)\n");
        if (include_backup) {
            p.append("    ;; Healthy backup path 1: src -> b1 -> b2 -> tgt1\n"
                     "    (conn src b1) (open src b1)\n"
                     "    (conn b1 b2) (open b1 b2)\n"
                     "    (conn b2 tgt1) (open b2 tgt1)\n");
        }
        for (int i = 0; i < num_pads; ++i) {
            p.append("    (pa d");
            p.append(std::to_string(i));
            p.append(")\n");
        }
        p.append("  )\n  (:goal (and (live tgt1) (live tgt2) (not (any-fault)))))\n");
        return p;
    };

    // 1. Compact multi-fault + backup-rerouting + negative-derived-precondition instance
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, build_prob(true, 0), guard);
        REQ(task.has_axioms() && !task.goal_neg.empty(),
            "proof-and-cut task must contain recursive axioms and negative derived goal");

        ProbeOptions opts;
        opts.v24_axioms = true;
        opts.v25_axioms_mem = true;
        SearchResult res = run_gbfs(task, guard, true, true, opts);
        REQ(res.status == SearchStatus::Solved,
            "multi-fault stratified axiom task with healthy backup paths must solve");
        REQ(verify_grounded_plan(task, res),
            "multi-fault stratified axiom plan must pass full grounded verification");
        // First step MUST open (src, f2) because (any-fault) blocks every close-switch!
        REQ(!res.plan.empty() && res.plan[0].find("open-switch src f2") == 0ULL,
            "plan must clear active initial fault before closing backup switches");
    }

    // 2. Large-fact (>5000 facts) variant eligible for lm-only Proof-and-Cut probe
    {
        ResourceGuard guard(15.0, fixture_memory_mb(768));
        Task task = parse_and_ground(dom_str, build_prob(true, 2520), guard);
        REQ(task.num_facts > 5000,
            "padded axiom proof-and-cut task must exceed 5000 facts to enable lm-only probe");

        ProbeOptions opts;
        opts.agenda = false;
        opts.bfws = false;
        opts.red_black = false;
        opts.decoupled = false;
        opts.v24_axioms = true;
        opts.v25_axioms_mem = true;
        SearchResult res = run_gbfs(task, guard, true, true, opts);
        REQ(res.status == SearchStatus::Solved,
            "large-fact (>5000) stratified axiom task must solve cleanly");
        REQ(verify_grounded_plan(task, res),
            "large-fact stratified axiom plan must pass grounded verification");
    }

    // 3. Unsolvable variant (backup path to tgt1 removed: every path hits faulted f1)
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, build_prob(false, 0), guard);
        ProbeOptions opts;
        opts.v24_axioms = true;
        opts.v25_axioms_mem = true;
        SearchResult res = run_gbfs(task, guard, true, true, opts);
        REQ(res.status == SearchStatus::Unsolvable,
            "unsolvable multi-fault axiom task without backup path must prove Unsolvable");
    }
}

// ============================================================================
// Wave-2 Test 2: Reactive Treewidth Action-Schema Splitting (purely reactive
// trigger on operator explosion, 2-step + pure-static Or, 3-step crossing-neq,
// 2-round splitting, exact cost, desugar & unsolvable soundness)
// ============================================================================
void test_v25_w2_treewidth_action_splitting() {
    auto obj_list = [](int n) -> std::string {
        std::string out;
        for (int i = 0; i < n; ++i) {
            out.append("o");
            out.append(std::to_string(i));
            out.push_back(' ');
        }
        return out;
    };

    // 1. Purely reactive guard + 2-step split + pure-static Or + exact action-cost preservation
    {
        const std::string dom_str = R"(
            (define (domain split-2step-or-v25)
              (:requirements :strips :typing :disjunctive-preconditions :action-costs)
              (:types item)
              (:predicates
                (tag1 ?a ?m - item)
                (tag2 ?a ?m - item)
                (src-ready ?a ?b - item)
                (dst-slot ?c ?d - item)
                (mid-hit ?m - item)
                (delivered ?c ?d - item))
              (:functions (total-cost))
              (:action transfer
                :parameters (?a ?b ?m ?c ?d - item)
                :precondition (and (or (tag1 ?a ?m) (tag2 ?a ?m))
                                   (src-ready ?a ?b)
                                   (dst-slot ?c ?d))
                :effect (and (not (src-ready ?a ?b))
                             (not (dst-slot ?c ?d))
                             (mid-hit ?m)
                             (delivered ?c ?d)
                             (increase (total-cost) 7))))
        )";

        auto build_prob = [&](bool dense_explosion) -> std::string {
            std::string p = "(define (problem p-s2) (:domain split-2step-or-v25)\n  (:objects ";
            p.append(obj_list(15));
            p.append("- item)\n  (:init (= (total-cost) 0)\n");
            if (dense_explosion) {
                // 10 src-ready x 15 mid x 10 dst-slot = 1,500 unsplit ops (> 500 op limit),
                // whereas 2-step split grounds only 150 + 150 = 300 ops (<= 500)!
                for (int i = 0; i < 10; ++i) {
                    p.append("    (src-ready o0 o");
                    p.append(std::to_string(i));
                    p.append(") (dst-slot o2 o");
                    p.append(std::to_string(i));
                    p.append(")\n");
                }
            } else {
                p.append("    (src-ready o0 o1) (dst-slot o2 o3)\n");
            }
            for (int a = 0; a < 15; ++a) {
                for (int m = 0; m < 15; ++m) {
                    if ((a + m) % 2 == 0) {
                        p.append("    (tag1 o");
                    } else {
                        p.append("    (tag2 o");
                    }
                    p.append(std::to_string(a));
                    p.append(" o");
                    p.append(std::to_string(m));
                    p.append(")\n");
                }
            }
            p.append("  )\n  (:goal (and (delivered o2 o3) (mid-hit o4)))\n"
                     "  (:metric minimize (total-cost)))\n");
            return p;
        };

        auto dom = parse_domain_str(dom_str);

        // 1a. Non-exploding problem must NOT split (purely reactive splitter!)
        {
            ResourceGuard guard_big(10.0, fixture_memory_mb(512));
            auto prob_small = parse_problem_str(build_prob(false));
            SplitActionPlanMap smap_small;
            Task t_nosplit = ground_task(dom, prob_small, guard_big, true, false, true, true, true,
                                         true, &smap_small);
            REQ(!smap_small.active(),
                "reactive splitter must NOT split when unsplit grounding fits under op cap");
            REQ(run_gbfs(t_nosplit, guard_big).status == SearchStatus::Solved,
                "unsplit small task must solve cleanly");
        }

        // 1b. Operator-limit explosion triggers reactive Round-1 2-step pure-static-Or split!
        {
            ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/500);
            ResourceGuard guard_big(10.0, fixture_memory_mb(512));
            auto prob = parse_problem_str(build_prob(true));

            SplitActionPlanMap smap;
            Task t_split =
                ground_task(dom, prob, guard_cap, true, false, true, true, true, true, &smap);
            Task t_orig =
                ground_task(dom, prob, guard_big, true, false, true, true, true, true, nullptr);

            REQ(smap.active() && smap.entries.size() == 1ULL,
                "reactive op-limit explosion must trigger Round-1 treewidth splitting");
            REQ(smap.entries[0].orig_name == "transfer" && smap.entries[0].split3_name.empty(),
                "pure-static-Or split without crossing neq must be a 2-step split");
            REQ(t_split.operators.size() < t_orig.operators.size(),
                "2-step split must strictly reduce grounded operator count");

            SearchResult res = run_gbfs(t_split, guard_big);
            REQ(res.status == SearchStatus::Solved, "2-step split task must solve cleanly");
            REQ(verify_grounded_plan(t_split, res), "raw split plan must verify on split task");
            REQ(std::abs(res.plan_cost - 7.0) < 1e-6,
                "split action must preserve exact action cost 7.0");
            REQ(desugar_split_plan(smap, res.plan),
                "desugar_split_plan must succeed on 2-step plan");
            REQ(res.plan.size() == 1ULL, "desugared 2-step plan must collapse to 1 original action");
            REQ(verify_grounded_plan(t_orig, res),
                "desugared 2-step plan must verify against original unsplit Task");
        }
    }

    // 2. Reactive 3-step crossing-neq split: solvable (o1 != o0) AND unsolvable (o0 == o0)!
    {
        const std::string dom_str = R"(
            (define (domain split-3step-neq-v25)
              (:requirements :strips :typing :equality :negative-preconditions :action-costs)
              (:types item)
              (:predicates
                (pair-a-m ?a ?m - item)
                (pair-c-m ?c ?m - item)
                (src-ready ?a ?b - item)
                (dst-slot ?c ?d - item)
                (mid-ok ?m - item)
                (done ?c ?d - item))
              (:functions (total-cost))
              (:action pair-transfer
                :parameters (?a ?b ?m ?c ?d - item)
                :precondition (and (pair-a-m ?a ?m)
                                   (pair-c-m ?c ?m)
                                   (src-ready ?a ?b)
                                   (mid-ok ?m)
                                   (dst-slot ?c ?d)
                                   (not (= ?a ?c)))
                :effect (and (not (src-ready ?a ?b))
                             (not (mid-ok ?m))
                             (not (dst-slot ?c ?d))
                             (done ?c ?d)
                             (increase (total-cost) 11))))
        )";

        auto make_prob = [&](const char* special_a) -> std::string {
            std::string p = "(define (problem p-s3) (:domain split-3step-neq-v25)\n  (:objects ";
            p.append(obj_list(15));
            p.append("- item)\n  (:init (= (total-cost) 0)\n");
            // Distractor pool over m=o5..o9, a/c=o1..o4 (dense static pair-a-m / pair-c-m so
            // est_all >> 8192 and unsplit grounding > 500 ops, triggering reactive 3-step split!)
            for (int m = 5; m < 10; ++m) {
                p.append("    (mid-ok o");
                p.append(std::to_string(m));
                p.append(")\n");
                for (int x = 1; x <= 4; ++x) {
                    p.append("    (pair-a-m o");
                    p.append(std::to_string(x));
                    p.append(" o");
                    p.append(std::to_string(m));
                    p.append(") (pair-c-m o");
                    p.append(std::to_string(x));
                    p.append(" o");
                    p.append(std::to_string(m));
                    p.append(")\n");
                }
            }
            for (int b = 1; b <= 4; ++b) {
                for (int x = 1; x <= 4; ++x) {
                    p.append("    (src-ready o");
                    p.append(std::to_string(x));
                    p.append(" o");
                    p.append(std::to_string(b));
                    p.append(") (dst-slot o");
                    p.append(std::to_string(x));
                    p.append(" o");
                    p.append(std::to_string(b));
                    p.append(")\n");
                }
            }
            // Isolated goal lane via m=o14: only c=o0 pairs with m=o14; a=special_a pairs with o14.
            // When special_a == "o1" (!= o0): solvable. When special_a == "o0" (== o0): Unsolvable!
            p.append("    (mid-ok o14) (pair-a-m ");
            p.append(special_a);
            p.append(" o14) (pair-c-m o0 o14)\n"
                     "    (src-ready ");
            p.append(special_a);
            p.append(" o1) (dst-slot o0 o3)\n"
                     "  )\n  (:goal (done o0 o3))\n"
                     "  (:metric minimize (total-cost)))\n");
            return p;
        };

        auto dom = parse_domain_str(dom_str);

        // Solvable: ?a = o1 != ?c = o0
        {
            ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/500);
            ResourceGuard guard_big(10.0, fixture_memory_mb(512));
            auto prob = parse_problem_str(make_prob("o1"));
            SplitActionPlanMap smap;
            Task t_split =
                ground_task(dom, prob, guard_cap, true, false, true, true, true, true, &smap);
            Task t_orig =
                ground_task(dom, prob, guard_big, true, false, true, true, true, true, nullptr);

            REQ(smap.active() && !smap.entries.empty(),
                "crossing-neq 5-param action must trigger reactive treewidth splitting");
            bool has_3step = false;
            for (const auto& e : smap.entries) {
                if (!e.split3_name.empty()) {
                    has_3step = true;
                }
            }
            REQ(has_3step, "crossing-neq split must emit a 3-step split3 unlock schema");

            SearchResult res = run_gbfs(t_split, guard_big);
            REQ(res.status == SearchStatus::Solved, "solvable 3-step crossing-neq task must solve");
            REQ(verify_grounded_plan(t_split, res), "raw 3-step split plan must verify on split task");
            REQ(std::abs(res.plan_cost - 11.0) < 1e-6,
                "3-step split must preserve exact action cost 11.0");
            REQ(desugar_split_plan(smap, res.plan),
                "desugar_split_plan must collapse 3-step transaction cleanly");
            REQ(res.plan.size() == 1ULL, "desugared 3-step plan must have 1 original action");
            REQ(verify_grounded_plan(t_orig, res),
                "desugared 3-step plan must verify against original unsplit Task");
        }

        // Unsolvable adversarial soundness: ?a = o0 == ?c = o0 violates (not (= ?a ?c))!
        {
            ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/500);
            ResourceGuard guard_big(10.0, fixture_memory_mb(512));
            auto prob_u = parse_problem_str(make_prob("o0"));
            SplitActionPlanMap smap_u;
            Task t_split_u =
                ground_task(dom, prob_u, guard_cap, true, false, true, true, true, true, &smap_u);
            REQ(smap_u.active(), "unsolvable crossing-neq instance must still split identically");
            SearchResult res_u = run_gbfs(t_split_u, guard_big);
            REQ(res_u.status == SearchStatus::Unsolvable,
                "3-step crossing-neq lock must soundly prove Unsolvable when ?a == ?c");
        }
    }

    // 3. Reactive 2-round splitting (7-param schema -> 4-param halves > 8192 -> 2nd round split)
    //    + malformed plan rejection in desugar_split_plan
    {
        const std::string dom_str = R"(
            (define (domain split-2round-v25)
              (:requirements :strips :typing :action-costs)
              (:types item)
              (:predicates
                (p1 ?a ?b - item)
                (p2 ?b ?m - item)
                (p3 ?c ?m - item)
                (q1 ?m ?d - item)
                (q2 ?d ?e - item)
                (q3 ?m ?f - item)
                (goal-hit ?e ?f - item))
              (:functions (total-cost))
              (:action wide-join
                :parameters (?a ?b ?c ?m ?d ?e ?f - item)
                :precondition (and (p1 ?a ?b) (p2 ?b ?m) (p3 ?c ?m)
                                   (q1 ?m ?d) (q2 ?d ?e) (q3 ?m ?f))
                :effect (and (not (p1 ?a ?b)) (not (p2 ?b ?m)) (not (p3 ?c ?m))
                             (not (q1 ?m ?d)) (not (q2 ?d ?e)) (not (q3 ?m ?f))
                             (goal-hit ?e ?f)
                             (increase (total-cost) 19))))
        )";

        std::string prob_str = "(define (problem p-2r) (:domain split-2round-v25)\n  (:objects ";
        prob_str.append(obj_list(10));
        prob_str.append("- item)\n  (:init (= (total-cost) 0)\n");
        // Populate small Cartesian factors around m=o3 so unsplit = 4*1*4*1*4*4*2 = 512..1024 ops (> 300),
        // while 2-round split grounds < 60 ops (<= 300)!
        for (int a = 0; a < 4; ++a) {
            prob_str.append("    (p1 o");
            prob_str.append(std::to_string(a));
            prob_str.append(" o1)\n");
        }
        prob_str.append("    (p2 o1 o3) (p2 o1 o4)\n");
        for (int c = 2; c < 6; ++c) {
            prob_str.append("    (p3 o");
            prob_str.append(std::to_string(c));
            prob_str.append(" o3) (p3 o");
            prob_str.append(std::to_string(c));
            prob_str.append(" o4)\n");
        }
        prob_str.append("    (q1 o3 o4) (q1 o4 o4)\n");
        for (int e = 5; e < 9; ++e) {
            prob_str.append("    (q2 o4 o");
            prob_str.append(std::to_string(e));
            prob_str.append(")\n");
        }
        for (int f = 6; f < 10; ++f) {
            prob_str.append("    (q3 o3 o");
            prob_str.append(std::to_string(f));
            prob_str.append(") (q3 o4 o");
            prob_str.append(std::to_string(f));
            prob_str.append(")\n");
        }
        prob_str.append("  )\n  (:goal (goal-hit o5 o6))\n"
                        "  (:metric minimize (total-cost)))\n");

        ResourceGuard guard_cap(10.0, fixture_memory_mb(512), 1000000, /*max_ground_ops=*/300);
        ResourceGuard guard_big(10.0, fixture_memory_mb(512));
        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);

        SplitActionPlanMap smap;
        Task t_split =
            ground_task(dom, prob, guard_cap, true, false, true, true, true, true, &smap);
        Task t_orig =
            ground_task(dom, prob, guard_big, true, false, true, true, true, true, nullptr);

        REQ(smap.active() && smap.entries.size() >= 2ULL,
            "7-param 10-object schema must trigger reactive 2-round splitting (>= 2 map entries)");

        SearchResult res = run_gbfs(t_split, guard_big);
        REQ(res.status == SearchStatus::Solved, "2-round split task must solve cleanly");
        REQ(res.plan.size() >= 3ULL,
            "raw 2-round split plan must contain multi-step split transactions");
        REQ(verify_grounded_plan(t_split, res), "raw 2-round split plan must verify on split task");
        REQ(std::abs(res.plan_cost - 19.0) < 1e-6,
            "2-round split must preserve exact action cost 19.0");

        // Adversarial malformed-plan checks on desugar_split_plan before desugaring valid plan
        {
            std::vector<std::string> truncated = res.plan;
            truncated.pop_back();
            REQ(!desugar_split_plan(smap, truncated),
                "desugar_split_plan must reject truncated split transaction");

            std::vector<std::string> orphan = {res.plan.back()};
            REQ(!desugar_split_plan(smap, orphan),
                "desugar_split_plan must reject orphan split2/split3 step");
        }

        REQ(desugar_split_plan(smap, res.plan),
            "desugar_split_plan must recursively collapse 2-round plan");
        REQ(res.plan.size() == 1ULL,
            "desugared 2-round plan must collapse to exactly 1 original wide-join action");
        REQ(verify_grounded_plan(t_orig, res),
            "desugared 2-round plan must verify against original unsplit Task");
    }
}

// ============================================================================
// Wave-2 Test 3: General Conflict-Avoiding Single-Goal FF, Monotonic-Fact
// Subgoal Chaining & Triple-Queue Q_NOV Fallback (try_agenda)
// ============================================================================
void test_v25_w2_monotonic_agenda_chaining_and_eviction() {
    const std::string dom_str = R"(
        (define (domain mono-checkpoint-dag-v25)
          (:requirements :strips :typing :negative-preconditions)
          (:types data level)
          (:predicates
            (raw ?d - data)
            (dep ?out ?in1 ?in2 - data)
            (in-ram ?d - data)
            (saved ?d - data)
            (used ?l - level)
            (inc ?l1 ?l2 - level))
          (:action load-raw
            :parameters (?d - data ?l1 ?l2 - level)
            :precondition (and (raw ?d) (not (in-ram ?d)) (used ?l1) (inc ?l1 ?l2))
            :effect (and (in-ram ?d) (not (used ?l1)) (used ?l2)))
          (:action compute
            :parameters (?out ?a ?b - data ?l1 ?l2 - level)
            :precondition (and (dep ?out ?a ?b) (in-ram ?a) (in-ram ?b)
                               (not (in-ram ?out)) (used ?l1) (inc ?l1 ?l2))
            :effect (and (in-ram ?out) (not (used ?l1)) (used ?l2)))
          (:action save-checkpoint
            :parameters (?d - data)
            :precondition (in-ram ?d)
            :effect (saved ?d))
          (:action reload-checkpoint
            :parameters (?d - data ?l1 ?l2 - level)
            :precondition (and (saved ?d) (not (in-ram ?d)) (used ?l1) (inc ?l1 ?l2))
            :effect (and (in-ram ?d) (not (used ?l1)) (used ?l2)))
          (:action evict-ram
            :parameters (?d - data ?l2 ?l1 - level)
            :precondition (and (in-ram ?d) (used ?l2) (inc ?l1 ?l2))
            :effect (and (not (in-ram ?d)) (not (used ?l2)) (used ?l1))))
    )";

    auto build_prob = [&](int cap) -> std::string {
        std::string p = "(define (problem p-dag) (:domain mono-checkpoint-dag-v25)\n  (:objects ";
        for (int i = 0; i < 14; ++i) {
            p.append("d");
            p.append(std::to_string(i));
            p.push_back(' ');
        }
        p.append("- data\n            ");
        for (int i = 0; i <= cap; ++i) {
            p.append("c");
            p.append(std::to_string(i));
            p.push_back(' ');
        }
        p.append("- level)\n  (:init\n    (used c0)\n");
        for (int i = 0; i < cap; ++i) {
            p.append("    (inc c");
            p.append(std::to_string(i));
            p.append(" c");
            p.append(std::to_string(i + 1));
            p.append(")\n");
        }
        p.append("    (raw d0) (raw d1)\n"
                 "    ;; 14-node DAG (12 monotonic goals -> activates try_agenda directly!)\n"
                 "    ;; with capacity 3 requiring checkpoint save + buffer eviction + reload:\n");
        for (int i = 2; i < 14; ++i) {
            p.append("    (dep d");
            p.append(std::to_string(i));
            p.append(" d");
            p.append(std::to_string(i - 1));
            p.append(" d");
            p.append(std::to_string(i - 2));
            p.append(")\n");
        }
        p.append("  )\n  (:goal (and");
        for (int i = 2; i < 14; ++i) {
            p.append(" (saved d");
            p.append(std::to_string(i));
            p.push_back(')');
        }
        p.append(")))\n");
        return p;
    };

    // 1. Solvable with RAM capacity 3: cannot hold all 6 nodes at once -> must save, evict, chain!
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, build_prob(3), guard);
        SearchResult ares;
        const bool ok = try_agenda(task, guard, ares, /*use_v23_goal_order=*/true,
                                   /*use_v24_agenda=*/true);
        REQ(ok && ares.status == SearchStatus::Solved,
            "try_agenda must solve monotonic checkpoint + buffer eviction DAG");
        REQ(verify_grounded_plan(task, ares),
            "try_agenda monotonic chaining plan must pass grounded verification");
        bool used_evict = false;
        for (const auto& step : ares.plan) {
            if (step.find("evict-ram") == 0ULL) {
                used_evict = true;
                break;
            }
        }
        REQ(used_evict, "capacity-3 plan for 6-node DAG must perform RAM buffer evictions");
    }

    // 2. Unsolvable with RAM capacity 2: computing any 2-input node requires 3 live slots!
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, build_prob(2), guard);
        SearchResult ares;
        const bool ok = try_agenda(task, guard, ares, true, true);
        REQ(!ok || ares.status != SearchStatus::Solved,
            "try_agenda must NOT falsely solve capacity-2 unsolvable DAG");
        SearchResult gres = run_gbfs(task, guard);
        REQ(gres.status == SearchStatus::Unsolvable,
            "capacity-2 unsolvable DAG must prove Unsolvable");
    }
}

// ============================================================================
// Wave-2 Test 4: OrbitSymmetry + CE-Enabled Symmetry (exact orbit collapse,
// in-place aliasing, GBFS + BFWS + Red-Black soundness & unsolvable soundness)
// ============================================================================
void test_v25_w2_orbit_and_ce_symmetry() {
    const std::string dom_str = R"(
        (define (domain sym-ce-carriers-v25)
          (:requirements :strips :typing :conditional-effects)
          (:types robot pkg loc)
          (:predicates
            (at-r ?r - robot ?l - loc)
            (at-p ?p - pkg ?l - loc)
            (in ?p - pkg ?r - robot)
            (free ?r - robot)
            (road ?a ?b - loc)
            (delivered ?p - pkg))
          (:action load
            :parameters (?r - robot ?p - pkg ?l - loc)
            :precondition (and (at-r ?r ?l) (at-p ?p ?l) (free ?r))
            :effect (and (in ?p ?r) (not (free ?r))))
          (:action move
            :parameters (?r - robot ?from ?to - loc)
            :precondition (and (at-r ?r ?from) (road ?from ?to))
            :effect (and (not (at-r ?r ?from))
                         (at-r ?r ?to)
                         (forall (?p - pkg)
                           (when (in ?p ?r)
                             (and (not (at-p ?p ?from)) (at-p ?p ?to))))))
          (:action unload-deliver
            :parameters (?r - robot ?p - pkg ?l - loc)
            :precondition (and (at-r ?r ?l) (in ?p ?r))
            :effect (and (not (in ?p ?r)) (free ?r) (delivered ?p))))
    )";

    auto build_prob = [&](bool solvable) -> std::string {
        std::string p =
            "(define (problem p-sym-ce) (:domain sym-ce-carriers-v25)\n"
            "  (:objects r0 r1 r2 - robot p0 p1 p2 - pkg depot mid dst - loc)\n"
            "  (:init\n"
            "    (road depot mid) (road mid depot)\n";
        if (solvable) {
            p.append("    (road mid dst) (road dst mid)\n");
        }
        p.append("    (at-r r0 depot) (at-r r1 depot) (at-r r2 depot)\n"
                 "    (free r0) (free r1) (free r2)\n"
                 "    (at-p p0 depot) (at-p p1 depot) (at-p p2 depot)\n"
                 "  )\n"
                 "  (:goal (and (at-p p0 dst) (at-p p1 dst) (at-p p2 dst)\n"
                 "              (delivered p0) (delivered p1) (delivered p2))))\n");
        return p;
    };

    // 1. Solvable CE-enabled symmetric task: verify TaskSymmetry + OrbitSymmetry + GBFS/BFWS/RB
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, build_prob(true), guard);
        H2Result h2 = run_h2_pruning(task, guard);
        REQ(!h2.proved_unsolvable, "solvable symmetric CE task must not be h^2-pruned");
        FDREncoder fdr(task, guard, &h2, true, true, true);
        TaskSymmetry sym(task, guard);
        REQ(sym.is_active(),
            "Wave-2 TaskSymmetry must activate on tasks with conditional effects");

        OrbitSymmetry osym(task, fdr, sym, guard);
        REQ(osym.is_active() && osym.words_per_state() == fdr.words_per_state(),
            "OrbitSymmetry must activate on symmetric CE carrier task");

        // Build two symmetric states differing by permuting (r0, p0) <-> (r1, p1):
        // sA: r0 loads p0 and moves to mid; sB: r1 loads p1 and moves to mid.
        WorkingState wsA = task.initial_state;
        apply_op_by_prefix(task, wsA, "load r0 p0 depot");
        apply_op_by_prefix(task, wsA, "move r0 depot mid");

        WorkingState wsB = task.initial_state;
        apply_op_by_prefix(task, wsB, "load r1 p1 depot");
        apply_op_by_prefix(task, wsB, "move r1 depot mid");

        // Non-equivalent state sDiff: r0 loads p0 and stays at depot (r1 moves empty to mid).
        WorkingState wsDiff = task.initial_state;
        apply_op_by_prefix(task, wsDiff, "load r0 p0 depot");
        apply_op_by_prefix(task, wsDiff, "move r1 depot mid");

        const int wps = fdr.words_per_state();
        std::vector<std::uint64_t> pkA(static_cast<std::size_t>(wps), 0ULL);
        std::vector<std::uint64_t> pkB(static_cast<std::size_t>(wps), 0ULL);
        std::vector<std::uint64_t> pkDiff(static_cast<std::size_t>(wps), 0ULL);
        fdr.pack(wsA, pkA.data());
        fdr.pack(wsB, pkB.data());
        fdr.pack(wsDiff, pkDiff.data());
        REQ(pkA != pkB, "distinct symmetric states must differ before canonicalization");

        std::vector<std::uint64_t> canA(static_cast<std::size_t>(wps), 0ULL);
        std::vector<std::uint64_t> canB(static_cast<std::size_t>(wps), 0ULL);
        std::vector<std::uint64_t> canA2(static_cast<std::size_t>(wps), 0ULL);
        std::vector<std::uint64_t> canDiff(static_cast<std::size_t>(wps), 0ULL);
        osym.canonicalize_packed(pkA.data(), canA.data());
        osym.canonicalize_packed(pkB.data(), canB.data());
        osym.canonicalize_packed(canA.data(), canA2.data());
        osym.canonicalize_packed(pkDiff.data(), canDiff.data());

        REQ(canA == canB,
            "OrbitSymmetry must collapse symmetrically permuted states to identical canonical bits");
        REQ(canA == canA2, "OrbitSymmetry canonicalization must be idempotent");
        REQ(canA != canDiff,
            "OrbitSymmetry must NOT conflate structurally non-equivalent states");

        // In-place aliasing check: packed == out_canon
        std::vector<std::uint64_t> inplace = pkB;
        osym.canonicalize_packed(inplace.data(), inplace.data());
        REQ(inplace == canA,
            "OrbitSymmetry::canonicalize_packed must support exact in-place aliasing");

        // Concrete plan verification in GBFS + BFWS + Red-Black with OrbitSymmetry
        SearchResult gres = run_gbfs(task, guard);
        REQ(gres.status == SearchStatus::Solved && verify_grounded_plan(task, gres),
            "GBFS must solve and verify CE-symmetric task");

        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        WorkingState ws0 = task.initial_state;

        BfwsEngine bfws(task, fdr, sg, &sym, lm, guard);
        BfwsOptions bopts;
        bopts.max_width = 2;
        bopts.prune_above_width = false;
        bopts.orbit_sym = &osym;
        SearchResult bres;
        REQ(bfws.run(ws0, bopts, bres) && bres.status == SearchStatus::Solved &&
                verify_grounded_plan(task, bres),
            "BfwsEngine with OrbitSymmetry must solve and verify CE-symmetric task");

        RedBlackEngine rb(task, fdr, sg, &sym, lm, guard, nullptr, true, nullptr, nullptr,
                          true, true, true);
        RedBlackOptions ropts;
        ropts.orbit_sym = &osym;
        SearchResult rres;
        REQ(rb.run(ws0, ropts, rres) && rres.status == SearchStatus::Solved &&
                verify_grounded_plan(task, rres),
            "RedBlackEngine with OrbitSymmetry must solve and verify CE-symmetric task");
    }

    // 2. Unsolvable soundness under OrbitSymmetry (GBFS + BFWS + Red-Black)
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, build_prob(false), guard);
        // Do not run h^2 pruning before OrbitSymmetry here (h^2 alone could immediately prove
        // unsolvable!) — test OrbitSymmetry directly on the grounded unsolvable task!
        FDREncoder fdr(task, guard, nullptr, true, true, true);
        TaskSymmetry sym(task, guard);
        OrbitSymmetry osym(task, fdr, sym, guard);
        REQ(sym.is_active() && osym.is_active(),
            "unsolvable symmetric CE task must still activate OrbitSymmetry");

        REQ(run_gbfs(task, guard).status == SearchStatus::Unsolvable,
            "GBFS must prove Unsolvable on disconnected symmetric CE task");

        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        WorkingState ws0 = task.initial_state;

        BfwsEngine bfws(task, fdr, sg, &sym, lm, guard);
        BfwsOptions bopts;
        bopts.max_width = 2;
        bopts.prune_above_width = false;
        bopts.orbit_sym = &osym;
        SearchResult bres;
        REQ(bfws.run(ws0, bopts, bres) && bres.status == SearchStatus::Unsolvable,
            "complete BfwsEngine with OrbitSymmetry must prove Unsolvable");

        RedBlackEngine rb(task, fdr, sg, &sym, lm, guard, nullptr, true, nullptr, nullptr,
                          true, true, true);
        RedBlackOptions ropts;
        ropts.orbit_sym = &osym;
        SearchResult rres;
        REQ(rb.run(ws0, ropts, rres) && rres.status == SearchStatus::Unsolvable,
            "RedBlackEngine with OrbitSymmetry must prove Unsolvable");
    }
}

// ============================================================================
// Wave-2 Test 5: AcyclicOneShotDeadEndDetector Post-h^2 Star One-Shots +
// propagate_and_filter + trail_commute_ok() + trail-dfs + adversarial rejection
// ============================================================================
void test_v25_w2_acyclic_star_oneshots_and_trail_dfs() {
    auto build_slither_domain = [](bool include_link_1_0, bool add_cross_edge_guard) -> std::string {
        std::string d =
            "(define (domain slither-w2-v25)\n"
            "  (:requirements :strips :typing :negative-preconditions)\n"
            "  (:types node cell cap)\n"
            "  (:predicates\n"
            "    (cap-inc ?lo ?hi - cap)\n"
            "    (cell-cap ?c - cell ?k - cap)\n"
            "    (cell-edge ?c1 ?c2 - cell ?n1 ?n2 - node)\n";
        if (add_cross_edge_guard) {
            d.append("    (guarded-edge ?c1 ?c2 - cell ?n1 ?n2 - node)\n");
        }
        d.append("    (deg0 ?n - node) (deg1 ?n - node) (deg2 ?n - node)\n"
                 "    (linked ?n1 ?n2 - node)\n"
                 "    (disable-seed))\n");

        auto emit_link = [&](const char* name, const char* d1_pre, const char* d1_post,
                             const char* d2_pre, const char* d2_post, bool is_seed,
                             const char* edge_pred, const char* extra_pre) {
            d.append("  (:action ");
            d.append(name);
            d.append("\n"
                     "    :parameters (?n1 ?n2 - node ?c1 - cell ?f1 ?t1 - cap\n"
                     "                 ?c2 - cell ?f2 ?t2 - cap)\n"
                     "    :precondition (and (not (linked ?n1 ?n2))\n"
                     "                       (");
            d.append(d1_pre);
            d.append(" ?n1) (");
            d.append(d2_pre);
            d.append(" ?n2)\n                       (");
            d.append(edge_pred);
            d.append(" ?c1 ?c2 ?n1 ?n2)\n"
                     "                       (cell-cap ?c1 ?f1) (cell-cap ?c2 ?f2)\n"
                     "                       (cap-inc ?t1 ?f1) (cap-inc ?t2 ?f2)");
            if (is_seed) {
                d.append("\n                       (not (disable-seed))");
            }
            if (extra_pre != nullptr) {
                d.append("\n                       ");
                d.append(extra_pre);
            }
            d.append(")\n"
                     "    :effect (and (linked ?n1 ?n2)\n"
                     "                 (not (");
            d.append(d1_pre);
            d.append(" ?n1)) (");
            d.append(d1_post);
            d.append(" ?n1)\n"
                     "                 (not (");
            d.append(d2_pre);
            d.append(" ?n2)) (");
            d.append(d2_post);
            d.append(" ?n2)\n"
                     "                 (not (cell-cap ?c1 ?f1)) (cell-cap ?c1 ?t1)\n"
                     "                 (not (cell-cap ?c2 ?f2)) (cell-cap ?c2 ?t2)");
            if (is_seed) {
                d.append("\n                 (disable-seed)");
            }
            d.append("))\n");
        };

        emit_link("link-0-0", "deg0", "deg1", "deg0", "deg1", true, "cell-edge", nullptr);
        emit_link("link-0-1", "deg0", "deg1", "deg1", "deg2", false, "cell-edge", nullptr);
        if (include_link_1_0) {
            emit_link("link-1-0", "deg1", "deg2", "deg0", "deg1", false, "cell-edge", nullptr);
        }
        emit_link("link-1-1", "deg1", "deg2", "deg1", "deg2", false, "cell-edge", nullptr);
        if (add_cross_edge_guard) {
            emit_link("link-0-1-guarded", "deg0", "deg1", "deg1", "deg2", false,
                      "guarded-edge", "(linked n01 n02)");
            emit_link("link-1-0-guarded", "deg1", "deg2", "deg0", "deg1", false,
                      "guarded-edge", "(linked n01 n02)");
            emit_link("link-1-1-guarded", "deg1", "deg2", "deg1", "deg2", false,
                      "guarded-edge", "(linked n01 n02)");
        }
        d.append(")\n");
        return d;
    };

    // 2x2 cell grid (3x3 nodes n00..n22, 4 inner cells c00..c11, 8 outer border cells).
    // When cap00=1, cap10=1, cap01=3, cap11=3: unique 6-edge loop around c01+c11,
    // and cap-1 cells c00/c10 induce post-h^2 star one-shot variables (ds >= 3)!
    auto build_2x2_prob = [](int cap00, int cap01, int cap10, int cap11,
                             bool flip_vertical_for_directed,
                             bool guard_inner_mid_edge) -> std::string {
        std::string p =
            "(define (problem p-slither-2x2) (:domain slither-w2-v25)\n"
            "  (:objects cap0 cap1 cap2 cap3 cap4 - cap\n"
            "    n00 n01 n02 n10 n11 n12 n20 n21 n22 - node\n"
            "    c00 c01 c10 c11\n"
            "    ot0 ot1 ob0 ob1 ol0 ol1 or0 or1 - cell)\n"
            "  (:init\n"
            "    (cap-inc cap0 cap1) (cap-inc cap1 cap2)\n"
            "    (cap-inc cap2 cap3) (cap-inc cap3 cap4)\n"
            "    (deg0 n00) (deg0 n01) (deg0 n02)\n"
            "    (deg0 n10) (deg0 n11) (deg0 n12)\n"
            "    (deg0 n20) (deg0 n21) (deg0 n22)\n"
            "    (cell-cap ot0 cap1) (cell-cap ot1 cap1)\n"
            "    (cell-cap ob0 cap1) (cell-cap ob1 cap1)\n"
            "    (cell-cap ol0 cap1) (cell-cap ol1 cap1)\n"
            "    (cell-cap or0 cap1) (cell-cap or1 cap1)\n";
        auto add_cap = [&](const char* cname, int k) {
            p.append("    (cell-cap ");
            p.append(cname);
            p.append(" cap");
            p.append(std::to_string(k));
            p.append(")\n");
        };
        add_cap("c00", cap00);
        add_cap("c01", cap01);
        add_cap("c10", cap10);
        add_cap("c11", cap11);

        // Horizontal edges
        p.append("    (cell-edge c00 ot0 n00 n01)\n"
                 "    (cell-edge c01 ot1 n01 n02)\n"
                 "    (cell-edge c00 c10 n10 n11)\n");
        if (guard_inner_mid_edge) {
            p.append("    (guarded-edge c01 c11 n11 n12)\n");
        } else {
            p.append("    (cell-edge c01 c11 n11 n12)\n");
        }
        p.append("    (cell-edge c10 ob0 n20 n21)\n"
                 "    (cell-edge c11 ob1 n21 n22)\n");
        // Vertical edges (optionally oriented bottom->top so directed link-0-1-only can walk down)
        if (flip_vertical_for_directed) {
            p.append("    (cell-edge c00 ol0 n10 n00)\n"
                     "    (cell-edge c00 c01 n11 n01)\n"
                     "    (cell-edge c01 or0 n12 n02)\n"
                     "    (cell-edge c10 ol1 n20 n10)\n"
                     "    (cell-edge c10 c11 n21 n11)\n"
                     "    (cell-edge c11 or1 n22 n12)\n");
        } else {
            p.append("    (cell-edge c00 ol0 n00 n10)\n"
                     "    (cell-edge c00 c01 n01 n11)\n"
                     "    (cell-edge c01 or0 n02 n12)\n"
                     "    (cell-edge c10 ol1 n10 n20)\n"
                     "    (cell-edge c10 c11 n11 n21)\n"
                     "    (cell-edge c11 or1 n12 n22)\n");
        }
        p.append("  )\n  (:goal (and\n"
                 "    (not (deg1 n00)) (not (deg1 n01)) (not (deg1 n02))\n"
                 "    (not (deg1 n10)) (not (deg1 n11)) (not (deg1 n12))\n"
                 "    (not (deg1 n20)) (not (deg1 n21)) (not (deg1 n22))\n");
        if (cap00 < 4) p.append("    (cell-cap c00 cap0)\n");
        if (cap01 < 4) p.append("    (cell-cap c01 cap0)\n");
        if (cap10 < 4) p.append("    (cell-cap c10 cap0)\n");
        if (cap11 < 4) p.append("    (cell-cap c11 cap0)\n");
        p.append("  )))\n");
        return p;
    };

    const std::string dom_std = build_slither_domain(true, false);

    // 1. Solvable post-h^2 2x2 trail puzzle: star one-shots (ds >= 3), trail_active +
    //    trail_parity_ok, propagate_and_filter dead-op removal & forced-op marking,
    //    uniform 1-step FL probing, and GBFS + BFWS soundness!
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_std, build_2x2_prob(1, 3, 4, 3, false, false), guard);
        Task task_h2 = task;
        H2Result h2 = run_h2_pruning(task_h2, guard);
        REQ(!h2.proved_unsolvable, "solvable 2x2 puzzle must not be h^2-pruned");
        FDREncoder fdr(task_h2, guard, &h2, true, true, true);

        // Confirm post-h^2 FDR actually synthesized a star one-shot variable (ds >= 3) over linked facts
        bool has_star_linked_var = false;
        for (int v = 0; v < fdr.num_vars(); ++v) {
            if (fdr.var_domain_size(v) >= 3) {
                int linked_vals = 0;
                for (int d = 0; d < fdr.var_domain_size(v); ++d) {
                    const int f = fdr.var_fact(v, d);
                    if (f >= 0 &&
                        task_h2.fact_names[static_cast<std::size_t>(f)].find("(linked ") == 0ULL) {
                        ++linked_vals;
                    }
                }
                if (linked_vals >= 2) {
                    has_star_linked_var = true;
                    break;
                }
            }
        }
        REQ(has_star_linked_var,
            "post-h^2 FDR on cap-1 2x2 grid must create >= 1 multi-valued star linked var");

        AcyclicOneShotDeadEndDetector det(task_h2, fdr, guard, true, true);
        REQ(det.is_active() && det.num_oneshots() >= 6,
            "AcyclicOneShotDeadEndDetector must activate with star one-shots on post-h^2 2x2 puzzle");
        REQ(det.trail_active() && det.trail_parity_ok(),
            "post-h^2 2x2 puzzle must verify trail_active() && trail_parity_ok()");

        // Exercise propagate_and_filter on initial state and mid-trail state
        WorkingState ws = task_h2.initial_state;
        std::vector<std::uint64_t> packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws, packed.data());
        SuccessorGenerator sg(task_h2, fdr);
        std::vector<int> cands;
        sg.generate_applicable(packed.data(), ws, cands);
        std::vector<int> forced;
        REQ(!det.propagate_and_filter(packed.data(), &cands, &forced),
            "solvable 2x2 initial state must NOT be pruned by propagate_and_filter");
        REQ(!cands.empty(), "solvable 2x2 initial state must retain live candidate ops");

        // Apply 2 valid steps: link-0-0 n01 n02, then link-1-0 n02 n12.
        // Now n01 has deg1 and (n01,n11) is its ONLY surviving edge to reach deg2, while
        // (n11,n12) would exhaust c01's last cap1 and strand n01!
        // -> propagate_and_filter must mark (n01,n11) forced AND prune dead op (n11,n12)!
        apply_op_by_prefix(task_h2, ws, "link-0-0 n01 n02 c01 cap3 cap2");
        apply_op_by_prefix(task_h2, ws, "link-1-0 n02 n12 c01 cap2 cap1");
        fdr.pack(ws, packed.data());
        cands.clear();
        forced.clear();
        sg.generate_applicable(packed.data(), ws, cands);
        const std::vector<int> orig_cands = cands;
        REQ(!det.propagate_and_filter(packed.data(), &cands, &forced),
            "valid 2-step trail state must NOT be marked dead end by propagate_and_filter");
        REQ(!cands.empty() && cands.size() < orig_cands.size(),
            "propagate_and_filter must soundly prune dead-branch candidate ops");
        REQ(!forced.empty(),
            "propagate_and_filter must identify proven-forced continuation ops");

        // Taking any candidate op pruned by propagate_and_filter must enter a provable dead end!
        {
            int dead_oid = -1;
            for (int oid : orig_cands) {
                if (std::find(cands.begin(), cands.end(), oid) == cands.end()) {
                    dead_oid = oid;
                    break;
                }
            }
            REQ(dead_oid >= 0, "at least one applicable candidate must have been pruned");
            WorkingState ws_dead(task_h2.num_facts);
            std::vector<int> fired;
            task_h2.apply(task_h2.operators[static_cast<std::size_t>(dead_oid)], ws, ws_dead,
                          fired);
            fdr.pack(ws_dead, packed.data());
            REQ(det.is_dead_end(packed.data(), true),
                "taking an op pruned by propagate_and_filter must land in a proven dead end");
        }

        // Standard GBFS and BFWS (with &det) must both solve and verify cleanly
        SearchResult res = run_gbfs(task, guard);
        REQ(res.status == SearchStatus::Solved, "solvable 2x2 puzzle must solve via standard search");
        REQ(res.plan.size() == 6ULL, "unique 2x2 loop solution must have length 6");
        REQ(verify_grounded_plan(task, res), "2x2 puzzle plan must pass grounded verification");

        LandmarkGraph lm(task_h2, guard, &fdr);
        BfwsEngine bfws(task_h2, fdr, sg, nullptr, lm, guard, nullptr, true, true, nullptr, &det);
        BfwsOptions bopts;
        bopts.max_width = 2;
        bopts.prune_above_width = false;
        SearchResult bres;
        REQ(bfws.run(task_h2.initial_state, bopts, bres) && bres.status == SearchStatus::Solved &&
                verify_grounded_plan(task_h2, bres),
            "BfwsEngine with AcyclicOneShotDeadEndDetector must solve and verify 2x2 puzzle");
    }

    // 2. Unsolvable 2x2 puzzle (diagonal 3/1/1/3 -> provably impossible single loop)
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_std, build_2x2_prob(3, 1, 1, 3, false, false), guard);
        Task task_h2 = task;
        H2Result h2 = run_h2_pruning(task_h2, guard);
        if (!h2.proved_unsolvable) {
            FDREncoder fdr(task_h2, guard, &h2, true, true, true);
            AcyclicOneShotDeadEndDetector det(task_h2, fdr, guard, true, true);
            REQ(det.is_active() && det.trail_active() && det.trail_parity_ok(),
                "unsolvable 2x2 puzzle must activate general star one-shot + parity detector");
            SuccessorGenerator sg(task_h2, fdr);
            LandmarkGraph lm(task_h2, guard, &fdr);
            BfwsEngine bfws(task_h2, fdr, sg, nullptr, lm, guard, nullptr, true, true, nullptr,
                            &det);
            BfwsOptions bopts;
            bopts.max_width = 2;
            bopts.prune_above_width = false;
            SearchResult bres;
            REQ(bfws.run(task_h2.initial_state, bopts, bres) &&
                    bres.status == SearchStatus::Unsolvable,
                "BfwsEngine with AcyclicOneShotDeadEndDetector must prove Unsolvable");
        }

        SearchResult res = run_gbfs(task, guard);
        REQ(res.status == SearchStatus::Unsolvable,
            "impossible diagonal 3/1/1/3 2x2 puzzle must prove Unsolvable");
    }

    // 3. Cross-edge prevail precondition variant: sound solving under general star one-shots
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        const std::string dom_cross = build_slither_domain(true, true);
        Task task = parse_and_ground(dom_cross, build_2x2_prob(1, 3, 1, 3, false, true), guard);
        SearchResult res = run_gbfs(task, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
            "solvable cross-edge puzzle must solve and verify soundly");
    }

    // 4. Directed/asymmetric edge traversal variant (missing link-1-0): sound solving!
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        const std::string dom_dir = build_slither_domain(false, false);
        Task task = parse_and_ground(dom_dir, build_2x2_prob(1, 3, 1, 3, true, false), guard);
        SearchResult res = run_gbfs(task, guard);
        REQ(res.status == SearchStatus::Solved && verify_grounded_plan(task, res),
            "solvable directed trail puzzle must solve and verify soundly");
    }
}

// ============================================================================
// Wave-2 Test 6: High-Arity RPG Dominance (|P1| <= 8) & Add-Group Skipping
// ============================================================================
void test_v25_w2_high_arity_rpg_dom_and_add_group_skip() {
    // Construct a synthetic Task directly with num_facts=64 and >= 10,500 operators
    // so BOTH high-arity dominance (num_rops >= 10000 && num_rops > 15 * num_props)
    // AND add-group skipping (num_rops >= 2048) activate deterministically!
    Task task;
    task.num_facts = 64;
    task.num_base_facts = 64;
    task.has_action_costs = true;
    task.fact_names.reserve(64);
    for (int f = 0; f < 64; ++f) {
        std::string nm("f");
        nm.append(std::to_string(f));
        task.fact_names.push_back(std::move(nm));
    }
    task.initial_state = WorkingState(64);
    for (int f = 0; f < 8; ++f) task.initial_state.set(f);
    task.goal_pos = {60, 61, 62, 63};

    auto add_op = [&](const char* prefix, int id, std::vector<int> pre, std::vector<int> adds,
                      double cost) {
        std::string nm(prefix);
        nm.push_back('_');
        nm.append(std::to_string(id));
        GroundOperator op;
        op.name_offset = static_cast<std::uint32_t>(task.op_name_pool.size());
        op.name_len = static_cast<std::uint32_t>(nm.size());
        task.op_name_pool.insert(task.op_name_pool.end(), nm.begin(), nm.end());
        op.pos_pre = std::move(pre);
        op.add_effects = std::move(adds);
        op.cost = cost;
        task.operators.push_back(std::move(op));
    };

    // 1. Canonical dominating operators with high-arity preconditions (|P1| = 5, 6, 7, 8)
    //    forming a 3-stage relaxed chain from {0..7} -> {10..17} -> {20..27} -> {60..63}.
    add_op("dom_s1_a", 0, {0, 1, 2, 3, 4}, {10, 11}, 2.0);
    add_op("dom_s1_b", 1, {0, 1, 2, 3, 4, 5}, {12, 13}, 3.0);
    add_op("dom_s1_c", 2, {0, 1, 2, 3, 4, 5, 6}, {14, 15}, 4.0);
    add_op("dom_s1_d", 3, {0, 1, 2, 3, 4, 5, 6, 7}, {16, 17}, 5.0);

    add_op("dom_s2_a", 4, {10, 11, 12, 13, 14}, {20, 21, 22}, 6.0);
    add_op("dom_s2_b", 5, {10, 11, 12, 13, 14, 15, 16, 17}, {23, 24, 25}, 7.0);

    add_op("dom_s3_a", 6, {20, 21, 22, 23, 24}, {60, 61}, 4.0);
    add_op("dom_s3_b", 7, {20, 21, 22, 23, 24, 25}, {62, 63}, 5.0);

    // Non-dominated alternate shortcut requiring unlock fact 8 (must NOT be pruned by dominance!)
    add_op("alt_cheap", 8, {0, 1, 2, 3, 4, 5, 6, 7, 8}, {20, 21, 22, 23, 24, 25}, 1.0);

    int op_id = 100;
    // 2. Sub-pass 1 (exact same-precondition |P| <= 8) + Sub-pass 2 (subset-precondition |P1| <= 8)
    //    dominated operators: higher/equal cost, superset preconditions, subset add effects.
    for (int i = 0; i < 2000; ++i) {
        const int extra1 = 30 + (i % 15);
        const int extra2 = 45 + ((i / 15) % 10);
        // Same-precondition dominated (|P|=5..8)
        add_op("dup5", op_id++, {0, 1, 2, 3, 4}, {10, 11}, 2.0 + static_cast<double>(i % 4));
        add_op("dup8", op_id++, {0, 1, 2, 3, 4, 5, 6, 7}, {16, 17},
               5.0 + static_cast<double>(i % 3));
        // Proper-superset dominated (|P1|=5..8 subset of |P2|=7..10)
        add_op("sup6", op_id++, {0, 1, 2, 3, 4, 5, extra1}, {12}, 3.0 + static_cast<double>(i % 5));
        add_op("sup8", op_id++, {10, 11, 12, 13, 14, 15, 16, 17, extra1, extra2}, {23, 24},
               8.0 + static_cast<double>(i % 3));
    }

    // 3. Shared add-effect groups (many distinct operators sharing identical add sets {30,31}, {32,33},
    //    {34,35}) to exercise Wave-2 add-group skipping once those facts are achieved.
    for (int i = 0; i < 3000; ++i) {
        const int p0 = i % 8;
        const int p1 = (i / 8) % 8;
        const int p2 = 10 + (i % 8);
        std::vector<int> pre = {p0, p1, p2};
        std::sort(pre.begin(), pre.end());
        pre.erase(std::unique(pre.begin(), pre.end()), pre.end());
        const int grp = i % 3;
        add_op("addgrp", op_id++, std::move(pre), {30 + grp * 2, 31 + grp * 2},
               1.0 + static_cast<double>(i % 5));
    }
    REQ(task.operators.size() >= 11000ULL,
        "synthetic RPG dominance task must exceed 10,000 operators");

    ResourceGuard guard(10.0, fixture_memory_mb(512));

    // Compare both h_add (force_layers=false) and h_FF (force_layers=true) with opts OFF vs ON!
    Heuristic h_add_off(task, /*force_layers=*/false, true, true, true,
                        /*use_v23_rpg_dom=*/false, false, /*use_v24_rpg=*/false, &guard);
    Heuristic h_add_on(task, /*force_layers=*/false, true, true, true,
                       /*use_v23_rpg_dom=*/true, false, /*use_v24_rpg=*/true, &guard);
    Heuristic h_ff_off(task, /*force_layers=*/true, true, true, true,
                       /*use_v23_rpg_dom=*/false, false, /*use_v24_rpg=*/false, &guard);
    Heuristic h_ff_on(task, /*force_layers=*/true, true, true, true,
                      /*use_v23_rpg_dom=*/true, false, /*use_v24_rpg=*/true, &guard);

    REQ(h_add_off.uses_h_add() && h_add_on.uses_h_add(),
        "force_layers=false with action costs must select h_add mode");
    REQ(!h_ff_off.uses_h_add() && !h_ff_on.uses_h_add(),
        "force_layers=true must select layered h_FF mode");

    auto make_ws = [&](const std::vector<int>& facts) -> WorkingState {
        WorkingState ws(task.num_facts);
        for (int f : facts) ws.set(f);
        return ws;
    };

    const std::vector<std::vector<int>> test_states = {
        {0, 1, 2, 3, 4, 5, 6, 7},                             // initial reachable state
        {0, 1, 2, 3, 4, 5, 6, 7, 8},                          // alt_cheap unlocked (must NOT be pruned!)
        {0, 1, 2, 3, 4, 5, 6, 7, 10, 11, 12, 13, 30, 31},     // partial stage 1 + add-group pre-satisfied
        {10, 11, 12, 13, 14, 15, 16, 17, 32, 33, 34, 35},     // stage 2 entry
        {20, 21, 22, 23, 24, 25},                             // stage 3 entry
        {60, 61, 62, 63},                                     // goal state (h == 0)
        {0, 1, 2, 3},                                         // dead-end state (missing fact 4)
        {0, 1, 2, 3, 4, 5, 6},                                // dead-end state (missing fact 7 -> no 16,17!)
        {20, 21, 22, 23, 24},                                 // dead-end state (missing fact 25 -> no 62,63!)
    };

    std::vector<int> pref_off, pref_on;
    for (std::size_t si = 0; si < test_states.size(); ++si) {
        const WorkingState ws = make_ws(test_states[si]);
        const double va_off = h_add_off.evaluate(ws, guard, pref_off);
        const double va_on = h_add_on.evaluate(ws, guard, pref_on);
        const bool da_off = std::isinf(va_off);
        const bool da_on = std::isinf(va_on);
        REQ(da_off == da_on,
            "high-arity RPG dominance + add-group skipping must preserve exact h_add dead ends");
        if (!da_off) {
            REQ(std::abs(va_off - va_on) < 1e-6,
                "high-arity RPG dominance + add-group skipping must preserve EXACT h_add values");
        }

        const double vf_off = h_ff_off.evaluate(ws, guard, pref_off);
        const double vf_on = h_ff_on.evaluate(ws, guard, pref_on);
        const bool df_off = std::isinf(vf_off);
        const bool df_on = std::isinf(vf_on);
        REQ(df_off == df_on,
            "high-arity RPG dominance + add-group skipping must preserve exact h_FF dead ends");
        REQ(df_off == da_off, "h_FF and h_add dead-end classification must agree");
        if (!df_off) {
            REQ(std::abs(vf_off - vf_on) < 1e-6,
                "high-arity RPG dominance + add-group skipping must preserve EXACT h_FF values");
        }
    }

    // Verify alt_cheap strictly lowers h_add when fact 8 is present (proving cheaper non-dominated op survived!)
    const double h_base = h_add_on.evaluate(make_ws(test_states[0]), guard, pref_on);
    const double h_alt = h_add_on.evaluate(make_ws(test_states[1]), guard, pref_on);
    REQ(h_alt < h_base,
        "cheaper higher-arity operator alt_cheap must NOT be pruned by costlier smaller-arity ops");
}

// ============================================================================
// Wave-2 Test 7: Buffered YAHSP Decoupled Lookahead + Monotone-Aware Factoring
// + Red-Black Capacity-Var & Surplus-Donor Repair
// ============================================================================
void test_v25_w2_decoupled_yahsp_monotone_and_rb_cap_donor() {
    // Part A: Buffered YAHSP Decoupled Lookahead + Monotone-Aware Factoring
    {
        const std::string dom_dec = R"(
            (define (domain dec-mono-yahsp-v25)
              (:requirements :strips :typing)
              (:types loc item flev)
              (:predicates
                (at-bot ?l - loc)
                (road ?a ?b - loc)
                (fuel ?f - flev)
                (fnext ?lo ?hi - flev)
                (target-loc ?i - item ?l - loc)
                (stage0 ?i - item)
                (stage1 ?i - item)
                (stage2 ?i - item)
                (delivered ?i - item))
              (:action move
                :parameters (?a ?b - loc ?f1 ?f2 - flev)
                :precondition (and (at-bot ?a) (road ?a ?b) (fuel ?f2) (fnext ?f1 ?f2))
                :effect (and (not (at-bot ?a)) (at-bot ?b)
                             (not (fuel ?f2)) (fuel ?f1)))
              (:action prep-1
                :parameters (?i - item)
                :precondition (stage0 ?i)
                :effect (and (not (stage0 ?i)) (stage1 ?i)))
              (:action prep-2
                :parameters (?i - item)
                :precondition (stage1 ?i)
                :effect (and (not (stage1 ?i)) (stage2 ?i)))
              (:action deliver
                :parameters (?i - item ?l - loc)
                :precondition (and (at-bot ?l) (target-loc ?i ?l) (stage2 ?i))
                :effect (and (not (stage2 ?i)) (delivered ?i))))
        )";

        auto build_dec_prob = [](bool solvable) -> std::string {
            std::string p =
                "(define (problem p-dec-mono) (:domain dec-mono-yahsp-v25)\n"
                "  (:objects l0 l1 l2 l3 l4 - loc i0 i1 i2 i3 - item\n"
                "            f0 f1 f2 f3 f4 - flev)\n"
                "  (:init\n"
                "    (at-bot l0) (fuel f4)\n"
                "    (fnext f0 f1) (fnext f1 f2) (fnext f2 f3) (fnext f3 f4)\n"
                "    (road l0 l1) (road l1 l0) (road l1 l2) (road l2 l1)\n"
                "    (road l2 l3) (road l3 l2)\n";
            if (solvable) {
                p.append("    (road l3 l4) (road l4 l3)\n");
            }
            p.append("    (target-loc i0 l1) (target-loc i1 l2)\n"
                     "    (target-loc i2 l3) (target-loc i3 l4)\n"
                     "    (stage0 i0) (stage0 i1) (stage0 i2) (stage0 i3)\n"
                     "  )\n"
                     "  (:goal (and (delivered i0) (delivered i1)\n"
                     "              (delivered i2) (delivered i3))))\n");
            return p;
        };

        // Solvable decoupled star task with monotone fuel center var (D = 5)
        {
            ResourceGuard guard(10.0, fixture_memory_mb(512));
            Task task = parse_and_ground(dom_dec, build_dec_prob(true), guard);
            H2Result h2 = run_h2_pruning(task, guard);
            FDREncoder fdr(task, guard, &h2, true, true, true);
            LandmarkGraph lm(task, guard, &fdr);
            DecoupledEngine dec(task, fdr, lm, guard, true, nullptr, nullptr,
                                true, true, true, /*enable_v25_dec=*/true);
            REQ(dec.is_active() && dec.num_leaves() >= 4,
                "DecoupledEngine must activate with 4 item leaves on star topology");
            REQ(dec.num_monotone_center_vars() >= 1,
                "DecoupledEngine must detect monotone fuel center var (D >= 3)");

            WorkingState ws0 = task.initial_state;
            DecoupledOptions dopts;
            dopts.use_v25_decoupled = true;
            dopts.deadline_sec = 5.0;
            SearchResult dres;
            REQ(dec.run(ws0, dopts, dres) && dres.status == SearchStatus::Solved,
                "DecoupledEngine with v25 buffered YAHSP lookahead must solve star task");
            REQ(verify_grounded_plan(task, dres),
                "DecoupledEngine plan must pass grounded concrete verification");
        }

        // Unsolvable decoupled star task (l4 disconnected) -> must prove Unsolvable cleanly!
        {
            ResourceGuard guard(10.0, fixture_memory_mb(512));
            Task task = parse_and_ground(dom_dec, build_dec_prob(false), guard);
            FDREncoder fdr(task, guard, nullptr, true, true, true);
            LandmarkGraph lm(task, guard, &fdr);
            DecoupledEngine dec(task, fdr, lm, guard, true, nullptr, nullptr,
                                true, true, true, true);
            if (dec.is_active()) {
                WorkingState ws0 = task.initial_state;
                DecoupledOptions dopts;
                dopts.use_v25_decoupled = true;
                dopts.deadline_sec = 5.0;
                SearchResult dres;
                REQ(dec.run(ws0, dopts, dres) && dres.status == SearchStatus::Unsolvable,
                    "DecoupledEngine must prove Unsolvable when leaf target location is unreachable");
            }
            REQ(run_gbfs(task, guard).status == SearchStatus::Unsolvable,
                "GBFS must prove Unsolvable on disconnected decoupled task");
        }
    }

    // Part B: Red-Black Capacity-Var & Surplus-Donor Repair (transferable fuel + vehicle slot)
    {
        const std::string dom_rb = R"(
            (define (domain rb-cap-donor-v25)
              (:requirements :strips :typing :equality :negative-preconditions)
              (:types veh cargo loc flev slev)
              (:predicates
                (road ?a ?b - loc)
                (at-v ?v - veh ?l - loc)
                (at-c ?c - cargo ?l - loc)
                (in-c ?c - cargo ?v - veh)
                (fuel ?l - loc ?f - flev)
                (fnext ?f1 ?f2 - flev)
                (space ?v - veh ?s - slev)
                (snext ?s1 ?s2 - slev))
              (:action load
                :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - slev)
                :precondition (and (at-c ?c ?l) (at-v ?v ?l) (space ?v ?s2) (snext ?s1 ?s2))
                :effect (and (not (at-c ?c ?l)) (in-c ?c ?v)
                             (not (space ?v ?s2)) (space ?v ?s1)))
              (:action unload
                :parameters (?c - cargo ?v - veh ?l - loc ?s1 ?s2 - slev)
                :precondition (and (in-c ?c ?v) (at-v ?v ?l) (space ?v ?s1) (snext ?s1 ?s2))
                :effect (and (not (in-c ?c ?v)) (at-c ?c ?l)
                             (not (space ?v ?s1)) (space ?v ?s2)))
              (:action drive
                :parameters (?v - veh ?from ?to - loc ?f1 ?f2 - flev)
                :precondition (and (at-v ?v ?from) (road ?from ?to)
                                   (fuel ?from ?f2) (fnext ?f1 ?f2))
                :effect (and (not (at-v ?v ?from)) (at-v ?v ?to)
                             (not (fuel ?from ?f2)) (fuel ?from ?f1)))
              (:action transfer-fuel
                :parameters (?src ?dst - loc ?sf0 ?sf1 ?sf2 ?df1 ?df2 - flev)
                :precondition (and (not (= ?src ?dst))
                                   (fuel ?src ?sf2) (fnext ?sf1 ?sf2) (fnext ?sf0 ?sf1)
                                   (fuel ?dst ?df1) (fnext ?df1 ?df2))
                :effect (and (not (fuel ?src ?sf2)) (fuel ?src ?sf1)
                             (not (fuel ?dst ?df1)) (fuel ?dst ?df2))))
        )";

        auto build_rb_prob = [](const char* rich_fuel) -> std::string {
            std::string p =
                "(define (problem p-rb-donor) (:domain rb-cap-donor-v25)\n"
                "  (:objects v0 - veh c0 c1 - cargo\n"
                "            l0 l1 l2 l_poor l_rich - loc\n"
                "            f0 f1 f2 f3 f4 - flev s0 s1 - slev)\n"
                "  (:init\n"
                "    (fnext f0 f1) (fnext f1 f2) (fnext f2 f3) (fnext f3 f4)\n"
                "    (snext s0 s1)\n"
                "    (road l0 l1) (road l1 l0) (road l1 l2) (road l2 l1)\n"
                "    (road l0 l_poor) (road l_poor l0)\n"
                "    (at-v v0 l0) (space v0 s1)\n"
                "    (at-c c0 l0) (at-c c1 l_poor)\n"
                "    (fuel l0 f0) (fuel l1 f0) (fuel l2 f0)\n"
                "    (fuel l_poor f1) (fuel l_rich ";
            p.append(rich_fuel);
            p.append(")\n"
                     "  )\n"
                     "  (:goal (and (at-c c0 l2) (at-c c1 l0))))\n");
            return p;
        };

        // Solvable: l_rich has f4 (surplus 3 -> can donate 3 units while keeping f1) + l_poor has f1.
        // Needs 4 drives: l0->l_poor (1), load c1, l_poor->l0 (2), unload c1,
        // load c0, l0->l1 (3), l1->l2 (4), unload c0!
        {
            ResourceGuard guard(10.0, fixture_memory_mb(512));
            Task task = parse_and_ground(dom_rb, build_rb_prob("f4"), guard);
            H2Result h2 = run_h2_pruning(task, guard);
            FDREncoder fdr(task, guard, &h2, true, true, true);
            SuccessorGenerator sg(task, fdr);
            LandmarkGraph lm(task, guard, &fdr);
            PotentialDeadEndDetector pot(task, fdr, guard, true, true, true, true);
            REQ(pot.is_active(),
                "PotentialDeadEndDetector must detect transferable fuel potential");

            RedBlackEngine rb(task, fdr, sg, nullptr, lm, guard, nullptr, true, &pot, nullptr,
                              true, true, /*enable_v25_rb=*/true);
            REQ(rb.is_active(), "RedBlackEngine must activate on capacity+fuel task");

            WorkingState ws0 = task.initial_state;
            RedBlackOptions ropts;
            ropts.use_v25_rb = true;
            ropts.deadline_sec = 5.0;
            SearchResult rres;
            REQ(rb.run(ws0, ropts, rres) && rres.status == SearchStatus::Solved,
                "RedBlackEngine with surplus-donor + capacity-var repair must solve tight fuel task");
            REQ(verify_grounded_plan(task, rres),
                "RedBlackEngine capacity+donor plan must pass grounded verification");
        }

        // Unsolvable: l_rich has f2 (surplus only 1) -> total usable fuel = 2 < 4 drives!
        {
            ResourceGuard guard(10.0, fixture_memory_mb(512));
            Task task = parse_and_ground(dom_rb, build_rb_prob("f2"), guard);
            H2Result h2 = run_h2_pruning(task, guard);
            FDREncoder fdr(task, guard, &h2, true, true, true);
            SuccessorGenerator sg(task, fdr);
            LandmarkGraph lm(task, guard, &fdr);
            PotentialDeadEndDetector pot(task, fdr, guard, true, true, true, true);

            RedBlackEngine rb(task, fdr, sg, nullptr, lm, guard, nullptr, true, &pot, nullptr,
                              true, true, true);
            WorkingState ws0 = task.initial_state;
            RedBlackOptions ropts;
            ropts.use_v25_rb = true;
            ropts.deadline_sec = 5.0;
            SearchResult rres;
            REQ(rb.run(ws0, ropts, rres) && rres.status == SearchStatus::Unsolvable,
                "RedBlackEngine must soundly prove Unsolvable when total fuel is insufficient");
        }
    }
}

// ============================================================================
// Wave-2 Test 8: Lifted Wave-2 (overflow-free >1024 hybrid h_add/h_max,
// CE-clobber disarming, MustDeleteOneShot/MayDeleteOneShot ordering + bundling,
// transactional goal-local micro-search & unsolvable soundness)
// ============================================================================
void test_v25_w2_lifted_hybrid_ce_oneshot_microsearch() {
    // 1. Overflow-free hybrid h_add / h_max (> 1024 cost chain = 2500.0)
    {
        const std::string dom_str = R"(
            (define (domain lifted-highcost-v25)
              (:requirements :strips :typing :action-costs)
              (:types node)
              (:predicates
                (at ?n - node)
                (edge ?a ?b - node)
                (done ?n - node))
              (:functions (total-cost))
              (:action step
                :parameters (?a ?b - node)
                :precondition (and (at ?a) (edge ?a ?b))
                :effect (and (not (at ?a)) (at ?b) (increase (total-cost) 250)))
              (:action finish
                :parameters (?n - node)
                :precondition (at ?n)
                :effect (and (done ?n) (increase (total-cost) 50))))
        )";

        std::string prob_str = "(define (problem p-hc) (:domain lifted-highcost-v25)\n  (:objects ";
        for (int i = 0; i <= 10; ++i) {
            prob_str.append("n");
            prob_str.append(std::to_string(i));
            prob_str.push_back(' ');
        }
        prob_str.append("- node)\n  (:init (= (total-cost) 0) (at n0)\n");
        for (int i = 0; i < 10; ++i) {
            prob_str.append("    (edge n");
            prob_str.append(std::to_string(i));
            prob_str.append(" n");
            prob_str.append(std::to_string(i + 1));
            prob_str.append(")\n");
        }
        prob_str.append("  )\n  (:goal (and (done n10) (at n10)))\n"
                        "  (:metric minimize (total-cost)))\n");

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);
        Task t_ground = ground_task(dom, prob, guard);

        LiftedOptions lopt;
        lopt.run_agenda = true;
        lopt.run_gbfs = true;
        lopt.v25_lifted = true;
        SearchResult res = run_lifted(dom, prob, guard, lopt);
        REQ(res.status == SearchStatus::Solved,
            "lifted Wave-2 must solve >1024 cost chain without bucket overflow");
        REQ(std::abs(res.plan_cost - 2550.0) < 1e-6,
            "lifted >1024 cost chain must report exact plan cost 2550.0");
        REQ(verify_grounded_plan(t_ground, res),
            "lifted >1024 cost chain plan must verify against grounded Task");
    }

    // 2. CE-clobber disarming (briefcaseworld-style forall/when move)
    {
        const std::string dom_str = R"(
            (define (domain lifted-ce-disarm-v25)
              (:requirements :strips :typing :conditional-effects)
              (:types loc obj)
              (:predicates
                (is-at ?l - loc)
                (at ?o - obj ?l - loc)
                (in ?o - obj))
              (:action move
                :parameters (?from ?to - loc)
                :precondition (is-at ?from)
                :effect (and (not (is-at ?from)) (is-at ?to)
                             (forall (?x - obj)
                               (when (in ?x)
                                 (and (not (at ?x ?from)) (at ?x ?to))))))
              (:action put-in
                :parameters (?x - obj ?l - loc)
                :precondition (and (is-at ?l) (at ?x ?l))
                :effect (in ?x))
              (:action take-out
                :parameters (?x - obj)
                :precondition (in ?x)
                :effect (not (in ?x))))
        )";

        const std::string prob_str = R"(
            (define (problem p-ce-disarm) (:domain lifted-ce-disarm-v25)
              (:objects home office lab - loc o1 o2 o3 - obj)
              (:init
                (is-at home)
                ;; o1 is ALREADY at its goal home, but currently INSIDE the briefcase!
                ;; Moving briefcase to office without taking o1 out first clobbers (at o1 home)!
                (at o1 home) (in o1)
                (at o2 home) (in o2)
                (at o3 office))
              (:goal (and (at o1 home) (at o2 office) (at o3 lab) (is-at lab))))
        )";

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);
        Task t_ground = ground_task(dom, prob, guard);

        LiftedOptions lopt;
        lopt.run_agenda = true;
        lopt.run_gbfs = true;
        lopt.v25_lifted = true;
        SearchResult res = run_lifted(dom, prob, guard, lopt);
        REQ(res.status == SearchStatus::Solved,
            "lifted CE-clobber disarming must solve briefcaseworld-style task");
        REQ(verify_grounded_plan(t_ground, res),
            "lifted CE-clobber disarming plan must verify against grounded Task");
    }

    // 3. MustDeleteOneShot / MayDeleteOneShot ordering + bundling in lifted agenda
    {
        const std::string dom_str = R"(
            (define (domain lifted-oneshot-order-v25)
              (:requirements :strips :typing)
              (:types tool part voucher)
              (:predicates
                (has-tool ?t - tool)
                (has-voucher ?v - voucher)
                (needs-tool ?p - part ?t - tool)
                (built ?p - part ?t - tool)
                (recycled ?t - tool)
                (audited ?v - voucher)
                (fast-done ?p - part ?v - voucher))
              (:action build-part
                :parameters (?p - part ?t - tool)
                :precondition (and (needs-tool ?p ?t) (has-tool ?t))
                :effect (built ?p ?t))
              (:action recycle-tool
                :parameters (?t - tool)
                :precondition (has-tool ?t)
                :effect (and (not (has-tool ?t)) (recycled ?t)))
              (:action audit-voucher
                :parameters (?v - voucher)
                :precondition (has-voucher ?v)
                :effect (audited ?v))
              (:action fast-burn-voucher
                :parameters (?p - part ?v - voucher)
                :precondition (has-voucher ?v)
                :effect (and (not (has-voucher ?v)) (fast-done ?p ?v)))
              (:action fast-safe-build
                :parameters (?p - part ?t - tool ?v - voucher)
                :precondition (built ?p ?t)
                :effect (fast-done ?p ?v)))
        )";

        // Adversarial goal ordering: irreversible (recycled t1) and MayDeleteOneShot (fast-done p1 v1)
        // appear FIRST, before (built p1 t1), (built p2 t1), and (audited v1)!
        const std::string prob_str = R"(
            (define (problem p-oneshot-ord) (:domain lifted-oneshot-order-v25)
              (:objects t1 - tool p1 p2 - part v1 - voucher)
              (:init
                (has-tool t1) (has-voucher v1)
                (needs-tool p1 t1) (needs-tool p2 t1))
              (:goal (and (recycled t1) (fast-done p1 v1) (audited v1)
                          (built p1 t1) (built p2 t1))))
        )";

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto dom = parse_domain_str(dom_str);
        auto prob = parse_problem_str(prob_str);
        Task t_ground = ground_task(dom, prob, guard);

        // Run lifted agenda ALONE (run_gbfs=false) to prove one-shot ordering orders builds before recycle!
        LiftedOptions lopt;
        lopt.run_agenda = true;
        lopt.run_gbfs = false;
        lopt.v25_lifted = true;
        SearchResult res = run_lifted(dom, prob, guard, lopt);
        REQ(res.status == SearchStatus::Solved,
            "lifted agenda with MustDeleteOneShot/MayDeleteOneShot ordering must solve directly");
        REQ(verify_grounded_plan(t_ground, res),
            "lifted one-shot ordered plan must verify against grounded Task");
    }

    // 4. Transactional goal-local micro-search (Sussman anomaly) + unsolvable lifted soundness
    {
        const std::string dom_bw = R"(
            (define (domain lifted-blocks-v25)
              (:requirements :strips)
              (:predicates
                (on ?x ?y) (ontable ?x) (clear ?x) (handempty) (holding ?x))
              (:action pick-up
                :parameters (?x)
                :precondition (and (clear ?x) (ontable ?x) (handempty))
                :effect (and (not (ontable ?x)) (not (clear ?x)) (not (handempty)) (holding ?x)))
              (:action put-down
                :parameters (?x)
                :precondition (holding ?x)
                :effect (and (not (holding ?x)) (clear ?x) (handempty) (ontable ?x)))
              (:action stack
                :parameters (?x ?y)
                :precondition (and (holding ?x) (clear ?y))
                :effect (and (not (holding ?x)) (not (clear ?y)) (clear ?x) (handempty) (on ?x ?y)))
              (:action unstack
                :parameters (?x ?y)
                :precondition (and (on ?x ?y) (clear ?x) (handempty))
                :effect (and (holding ?x) (clear ?y) (not (clear ?x)) (not (handempty)) (not (on ?x ?y)))))
        )";

        const std::string prob_sussman = R"(
            (define (problem p-sussman) (:domain lifted-blocks-v25)
              (:objects a b c)
              (:init (on c a) (ontable a) (ontable b) (clear c) (clear b) (handempty))
              (:goal (and (on a b) (on b c))))
        )";

        // Unsolvable blocksworld goal: mutual cycle (on a b) AND (on b a)!
        const std::string prob_unsolv = R"(
            (define (problem p-bw-unsolv) (:domain lifted-blocks-v25)
              (:objects a b)
              (:init (ontable a) (ontable b) (clear a) (clear b) (handempty))
              (:goal (and (on a b) (on b a))))
        )";

        ResourceGuard guard(10.0, fixture_memory_mb(512));
        auto dom = parse_domain_str(dom_bw);

        {
            auto prob = parse_problem_str(prob_sussman);
            Task t_ground = ground_task(dom, prob, guard);
            LiftedOptions lopt;
            lopt.run_agenda = true;
            lopt.run_gbfs = true;
            lopt.v25_lifted = true;
            SearchResult res = run_lifted(dom, prob, guard, lopt);
            REQ(res.status == SearchStatus::Solved,
                "lifted Wave-2 transactional micro-search must solve Sussman anomaly");
            REQ(verify_grounded_plan(t_ground, res),
                "lifted Sussman anomaly plan must verify against grounded Task");
        }

        {
            auto prob_u = parse_problem_str(prob_unsolv);
            LiftedOptions lopt;
            lopt.run_agenda = true;
            lopt.run_gbfs = true;
            lopt.v25_lifted = true;
            SearchResult res_u = run_lifted(dom, prob_u, guard, lopt);
            REQ(res_u.status == SearchStatus::Unsolvable,
                "unsolvable cyclic blocksworld goal must prove Unsolvable in lifted Wave-2");
        }
    }
}

// ============================================================================
// Wave-2.2 Test 9: compact_derived_plan (Pass 1 net-canceling pure-add/del
// reversal shortcutting + Pass 2 single-action redundancy elimination +
// Pass 3 zero-trust verify_grounded_plan gate)
// ============================================================================
void test_v25_w22_compact_derived_plan() {
    const std::string dom_str = R"(
        (define (domain psr-compact-w22)
          (:requirements :strips :typing :negative-preconditions :derived-predicates)
          (:types node)
          (:predicates
            (power ?n - node)
            (conn ?a ?b - node)
            (closed ?a ?b - node)
            (faulted ?n - node)
            (live ?n - node)
            (any-fault))
          (:derived (live ?n - node) (power ?n))
          (:derived (live ?n - node)
            (exists (?m - node) (and (live ?m) (conn ?m ?n) (closed ?m ?n))))
          (:derived (any-fault)
            (exists (?n - node) (and (live ?n) (faulted ?n))))
          (:action close-switch
            :parameters (?a ?b - node)
            :precondition (and (conn ?a ?b) (live ?a) (not (closed ?a ?b)) (not (any-fault)))
            :effect (closed ?a ?b))
          (:action open-switch
            :parameters (?a ?b - node)
            :precondition (and (conn ?a ?b) (closed ?a ?b))
            :effect (not (closed ?a ?b))))
    )";

    auto build_prob = [](int chain_len, bool include_final_link) -> std::string {
        std::string p = "(define (problem p-compact-w22) (:domain psr-compact-w22)\n  (:objects ";
        for (int i = 0; i <= chain_len; ++i) {
            p.append("s");
            p.append(std::to_string(i));
            p.push_back(' ');
        }
        p.append("d1 d2 - node)\n  (:init\n    (power s0)\n"
                 "    ;; Tempting 3-hop decoy shortcut s0 -> d1 -> d2 -> sN with faulted d2:\n"
                 "    ;; GBFS enters d1 (and/or d2 -> any-fault -> open d1 d2), creating redundant\n"
                 "    ;; pure-add/pure-delete switches before traversing the healthy backbone.\n"
                 "    (faulted d2)\n"
                 "    (conn s0 d1) (conn d1 d2) (conn d2 s");
        p.append(std::to_string(chain_len));
        p.append(")\n");
        const int last_edge = include_final_link ? chain_len : (chain_len - 1);
        for (int i = 0; i < last_edge; ++i) {
            p.append("    (conn s");
            p.append(std::to_string(i));
            p.append(" s");
            p.append(std::to_string(i + 1));
            p.append(")\n");
        }
        p.append("  )\n  (:goal (and (live s");
        p.append(std::to_string(chain_len));
        p.append(") (not (any-fault)) (not (closed s0 d1)) (not (closed d1 d2)))))\n");
        return p;
    };

    // 1. Solvable: compare v25_axioms_mem=false (raw GBFS plan with redundant decoy/reversals)
    //    vs v25_axioms_mem=true (compact_derived_plan Pass 1 + Pass 2 + Pass 3 verify gate).
    {
        ResourceGuard guard(15.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, build_prob(22, true), guard);
        REQ(task.has_axioms() && !task.has_extra_conds(),
            "compact_derived_plan test task must have recursive axioms and no extra_conds");

        auto make_opts = [](bool enable_compact) {
            ProbeOptions opts;
            opts.agenda = false;
            opts.bfws = false;
            opts.red_black = false;
            opts.decoupled = false;
            opts.v24_axioms = true;
            opts.v25_axioms_mem = enable_compact;
            return opts;
        };

        SearchResult res_raw = run_gbfs(task, guard, true, true, make_opts(false));
        SearchResult res_cmp = run_gbfs(task, guard, true, true, make_opts(true));

        REQ(res_raw.status == SearchStatus::Solved && verify_grounded_plan(task, res_raw),
            "uncompacted derived-predicate search must solve and verify");
        REQ(res_cmp.status == SearchStatus::Solved && verify_grounded_plan(task, res_cmp),
            "compacted derived-predicate plan must pass zero-trust grounded verification");
        REQ(res_raw.plan.size() >= 23ULL,
            "raw GBFS plan must have length >= 23 (22 backbone + decoy/reversal steps) to trigger compaction");
        REQ(res_cmp.plan.size() < res_raw.plan.size(),
            "compact_derived_plan must strictly reduce redundant/canceling open/close actions");
        REQ(res_cmp.plan.size() == 22ULL && std::abs(res_cmp.plan_cost - 22.0) < 1e-6,
            "compact_derived_plan must compact decoy/reversal plan down to exact 22-step backbone");
    }

    // 2. Unsolvable soundness: removing final healthy edge leaves only faulted path
    {
        ResourceGuard guard(10.0, fixture_memory_mb(512));
        Task task = parse_and_ground(dom_str, build_prob(6, false), guard);
        ProbeOptions opts;
        opts.v24_axioms = true;
        opts.v25_axioms_mem = true;
        SearchResult res = run_gbfs(task, guard, true, true, opts);
        REQ(res.status == SearchStatus::Unsolvable,
            "disconnected healthy backbone leaving only faulted path must prove Unsolvable");
    }
}

} // namespace

int main() {
    test_v25_p1_axioms_fault_isolation_and_mem_soundness();
    test_v25_p2_bfws_multival_w2_vars();
    test_v25_p2_nullary_complement_lock_fdr_guard();
    test_v25_p2_forced_chain_nogood_and_goal_drop();
    test_v25_p3_rb_ce_trigger_repair();
    test_v25_p3_rb_global_potential_transferable_resource();
    test_v25_p3_rb_cyclic_scc_compact_blocker();
    test_v25_p4_potential_fleet_live_depleted_and_surplus();
    test_v25_p4_potential_conflict_aware_staged_cuts();
    test_v25_p4_acyclic_trail_parity_and_probing();
    test_v25_p4_freeze_deadends_and_soundness();
    test_v25_p5_lifted_static_graph_astar_grid();
    test_v25_p5_static_ac3_domain_tightening();
    test_v25_w2_stratified_axiom_proof_and_cut();
    test_v25_w2_treewidth_action_splitting();
    test_v25_w2_monotonic_agenda_chaining_and_eviction();
    test_v25_w2_orbit_and_ce_symmetry();
    test_v25_w2_acyclic_star_oneshots_and_trail_dfs();
    test_v25_w2_high_arity_rpg_dom_and_add_group_skip();
    test_v25_w2_decoupled_yahsp_monotone_and_rb_cap_donor();
    test_v25_w2_lifted_hybrid_ce_oneshot_microsearch();
    test_v25_w22_compact_derived_plan();
    std::cout << "test_v25_features PASSED\n";
    return 0;
}
