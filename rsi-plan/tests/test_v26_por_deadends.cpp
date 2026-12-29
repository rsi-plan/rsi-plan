#include "acyclic_deadends.hpp"
#include "decoupled.hpp"
#include "fdr.hpp"
#include "freeze_deadends.hpp"
#include "h2_mutexes.hpp"
#include "landmarks.hpp"
#include "nogoods.hpp"
#include "por_oneshot.hpp"
#include "potential_deadends.hpp"
#include "resource_guard.hpp"
#include "task.hpp"

#include <algorithm>
#include <cstdint>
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

int add_fact(Task& t, const std::string& name, bool init_true = false) {
    const int id = t.num_base_facts++;
    t.num_facts = t.num_base_facts;
    t.fact_names.push_back(name);
    const std::size_t need_words = (static_cast<std::size_t>(t.num_facts) + 63ULL) / 64ULL;
    if (t.initial_state.words.size() < need_words) {
        t.initial_state.words.resize(need_words, 0ULL);
    }
    if (init_true) t.initial_state.set(id);
    return id;
}

int add_op(Task& t,
           const std::string& name,
           std::vector<int> pos_pre,
           std::vector<int> add_eff,
           std::vector<int> del_eff,
           std::vector<int> neg_pre = {},
           double cost = 1.0) {
    GroundOperator op;
    op.name_offset = static_cast<std::uint32_t>(t.op_name_pool.size());
    op.name_len = static_cast<std::uint32_t>(name.size());
    t.op_name_pool.insert(t.op_name_pool.end(), name.begin(), name.end());
    op.cost = cost;
    op.pos_pre = std::move(pos_pre);
    op.neg_pre = std::move(neg_pre);
    op.add_effects = std::move(add_eff);
    op.del_effects = std::move(del_eff);
    const int id = static_cast<int>(t.operators.size());
    t.operators.push_back(std::move(op));
    return id;
}

WorkingState apply_op(const Task& t, const WorkingState& s, int op_id) {
    const auto& op = t.operators[static_cast<std::size_t>(op_id)];
    REQ(t.is_applicable(op, s), "operator must be applicable");
    WorkingState nxt(t.num_facts);
    std::vector<int> fired;
    t.apply(op, s, nxt, fired);
    return nxt;
}

std::vector<int> applicable_ops(const Task& t, const WorkingState& s) {
    std::vector<int> out;
    for (int i = 0; i < static_cast<int>(t.operators.size()); ++i) {
        if (t.is_applicable(t.operators[static_cast<std::size_t>(i)], s)) {
            out.push_back(i);
        }
    }
    return out;
}

std::vector<std::uint64_t> pack_state(const FDREncoder& fdr, const WorkingState& s) {
    std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(s, pk.data());
    return pk;
}

// ============================================================================
// 1. CommutativeOneShotPOR: positive, dominance, singleton ample, dead end,
//    and adversarial soundness tests (neg_pre, external delete, partial pre).
// ============================================================================
void test_por_oneshot_positive_and_adversarial() {
    ResourceGuard guard(30.0);

    // 1a. Positive multi-slot commutative choice task with dominance, singleton forcing, dead end.
    {
        Task t;
        const int s0 = add_fact(t, "(slot-open s0)", true);
        const int s1 = add_fact(t, "(slot-open s1)", true);
        const int s2 = add_fact(t, "(slot-open s2)", true);
        const int g0 = add_fact(t, "(done g0)", false);
        const int g1 = add_fact(t, "(done g1)", false);
        const int g2 = add_fact(t, "(done g2)", false);
        t.goal_pos = {g0, g1, g2};

        const int op0_a = add_op(t, "s0-a", {s0}, {g0}, {s0});
        const int op0_b = add_op(t, "s0-b", {s0}, {g0, g1}, {s0}); // strictly dominates op0_a
        const int op0_c = add_op(t, "s0-c", {s0}, {g2}, {s0});
        const int op1_a = add_op(t, "s1-a", {s1}, {g1}, {s1});
        const int op1_b = add_op(t, "s1-b", {s1}, {g2}, {s1});
        const int op2_a = add_op(t, "s2-a", {s2}, {g2}, {s2});
        const int op2_noop = add_op(t, "s2-noop", {s2}, {}, {s2}); // dominated by op2_a

        FDREncoder fdr(t, guard);
        CommutativeOneShotPOR por_off(t, fdr, guard, false);
        REQ(!por_off.is_active(), "POR must be inactive when enable=false");

        CommutativeOneShotPOR por(t, fdr, guard, true);
        REQ(por.is_active(), "POR must activate on 3 verified one-shot groups");
        REQ(por.num_groups() == 3, "expected 3 verified groups");
        REQ(por.num_group_only_goals() == 3, "expected 3 group-only goals");

        // Initial state: g0 only has achievers in s0 (op0_a, op0_b), so forced single-group
        // selects non-dominated achiever {op0_b} (strictly pruning op0_a and all other groups!).
        auto pk0 = pack_state(fdr, t.initial_state);
        REQ(!por.is_dead_end(pk0.data()), "initial state must not be dead end");
        auto cands0 = applicable_ops(t, t.initial_state);
        REQ(cands0.size() == 7ULL, "all 7 ops initially applicable");
        REQ(!por.filter_applicable(pk0.data(), cands0), "initial state filter must not report dead end");
        REQ(cands0.size() == 1ULL && cands0[0] == op0_b,
            "forced single-group with dominance must collapse to singleton {op0_b}");
        REQ(por.pruned_ops_count() == 6ULL, "expected 6 ops pruned");

        // After op0_b and op1_a: g2's sole remaining achiever is op2_a -> singleton {op2_a}.
        WorkingState st1 = apply_op(t, t.initial_state, op0_b);
        WorkingState st2 = apply_op(t, st1, op1_a);
        auto pk2 = pack_state(fdr, st2);
        auto cands2 = applicable_ops(t, st2);
        REQ(cands2.size() == 2ULL, "op2_a and op2_noop applicable");
        REQ(!por.filter_applicable(pk2.data(), cands2), "st2 is still solvable");
        REQ(cands2.size() == 1ULL && cands2[0] == op2_a,
            "singleton forced achiever op2_a must be selected");

        // After op2_noop from st2: g2 has 0 active achievers -> 100% sound dead end!
        WorkingState st_dead = apply_op(t, st2, op2_noop);
        auto pk_dead = pack_state(fdr, st_dead);
        REQ(por.is_dead_end(pk_dead.data()), "0-achiever group goal must be detected as dead end");
        auto cands_dead = applicable_ops(t, st_dead);
        REQ(por.filter_applicable(pk_dead.data(), cands_dead),
            "filter_applicable must return true on dead end");
        REQ(por.dead_ends_count() >= 2ULL, "dead_ends_count must increment");

        // Suppress unused warnings
        (void)op0_a;
        (void)op0_c;
        (void)op1_b;
    }

    // 1b. Adversarial: op with neg_pre on an added fact -> MUST NOT activate on that group!
    {
        Task t;
        const int s0 = add_fact(t, "(slot-open s0)", true);
        const int s1 = add_fact(t, "(slot-open s1)", true);
        const int a0 = add_fact(t, "(flag a0)", false);
        const int a1 = add_fact(t, "(flag a1)", false);
        const int gfin = add_fact(t, "(goal-ok)", false);
        t.goal_pos = {gfin};

        add_op(t, "use-s0", {s0}, {a0}, {s0});
        add_op(t, "use-s1", {s1}, {a1}, {s1});
        // Negative precondition on a0 forbids committing to s0 before finish!
        add_op(t, "finish", {}, {gfin}, {}, /*neg_pre=*/{a0});

        FDREncoder fdr(t, guard);
        CommutativeOneShotPOR por(t, fdr, guard, true);
        REQ(!por.is_active(),
            "POR MUST NOT activate when neg_pre reads an added fact leaving <2 clean groups");
    }

    // 1c. Adversarial: outside op deletes an added fact -> group MUST be disqualified!
    {
        Task t;
        const int s0 = add_fact(t, "(slot-open s0)", true);
        const int s1 = add_fact(t, "(slot-open s1)", true);
        const int a0 = add_fact(t, "(flag a0)", false);
        const int a1 = add_fact(t, "(flag a1)", false);
        t.goal_pos = {a0, a1};

        add_op(t, "use-s0", {s0}, {a0}, {s0});
        add_op(t, "use-s1", {s1}, {a1}, {s1});
        add_op(t, "clobber-a0", {}, {}, {a0}); // deletes a0 outside s0!

        FDREncoder fdr(t, guard);
        CommutativeOneShotPOR por(t, fdr, guard, true);
        REQ(!por.is_active(),
            "POR MUST NOT activate when an added fact is deleted elsewhere leaving <2 clean groups");
    }

    // 1d. Adversarial: partial extra precondition (group_fully_applicable == false)
    //     -> MUST NOT report dead end and MUST NOT prune setup action!
    {
        Task t;
        const int s0 = add_fact(t, "(slot-open s0)", true);
        const int s1 = add_fact(t, "(slot-open s1)", true);
        const int unlocked = add_fact(t, "(unlocked)", false);
        const int x0 = add_fact(t, "(res x0)", false);
        const int g_hard = add_fact(t, "(res hard)", false);
        const int y1 = add_fact(t, "(res y1)", false);
        const int y2 = add_fact(t, "(res y2)", false);
        t.goal_pos = {g_hard};

        const int op0_a = add_op(t, "s0-early", {s0}, {x0}, {s0});
        const int op0_b = add_op(t, "s0-unlock-goal", {s0, unlocked}, {g_hard}, {s0});
        add_op(t, "s1-a", {s1, unlocked}, {y1}, {s1});
        add_op(t, "s1-b", {s1, unlocked}, {y2}, {s1});
        const int op_unlock = add_op(t, "do-unlock", {}, {unlocked}, {});

        FDREncoder fdr(t, guard);
        CommutativeOneShotPOR por(t, fdr, guard, true);
        REQ(por.is_active(), "POR should activate on 2 clean groups with never-deleted extra pre");

        auto pk0 = pack_state(fdr, t.initial_state);
        REQ(!por.is_dead_end(pk0.data()),
            "MUST NOT report dead end when sole achiever's never-deleted extra pre can become true");
        auto cands0 = applicable_ops(t, t.initial_state);
        REQ(cands0.size() == 2ULL, "op0_a and do_unlock are applicable initially");
        REQ(!por.filter_applicable(pk0.data(), cands0),
            "filter_applicable must not report dead end at initial state");
        REQ(std::find(cands0.begin(), cands0.end(), op_unlock) != cands0.end(),
            "MUST NOT prune do_unlock when group s0 is NOT fully applicable!");
        REQ(cands0.size() == 2ULL, "neither applicable op should be pruned while groups are partial");

        // After do_unlock: both groups are fully applicable and g_hard's sole achiever is op0_b.
        WorkingState st1 = apply_op(t, t.initial_state, op_unlock);
        auto pk1 = pack_state(fdr, st1);
        auto cands1 = applicable_ops(t, st1);
        REQ(!por.filter_applicable(pk1.data(), cands1), "st1 is solvable");
        REQ(cands1.size() == 1ULL && cands1[0] == op0_b,
            "once unlocked, forced singleton {op0_b} must be chosen");
        (void)op0_a;
    }

    std::cout << "[PASS] test_por_oneshot_positive_and_adversarial\n";
}

// ============================================================================
// 2. DecoupledEngine: constructor time budget & <1% compression gate.
// ============================================================================
void test_decoupled_ctor_budget_and_compression_gate() {
    // 2a. Star-decouplable fork task: activates normally, bails cleanly on tiny ctor_budget_sec.
    {
        ResourceGuard guard(30.0);
        Task t;
        const int c0 = add_fact(t, "(hub c0)", true);
        const int c1 = add_fact(t, "(hub c1)", false);
        const int c2 = add_fact(t, "(hub c2)", false);
        const int p0 = add_fact(t, "(phase p0)", true);
        const int p1 = add_fact(t, "(phase p1)", false);
        const int l0a = add_fact(t, "(leaf0 a)", true);
        const int l0b = add_fact(t, "(leaf0 b)", false);
        const int l1a = add_fact(t, "(leaf1 a)", true);
        const int l1b = add_fact(t, "(leaf1 b)", false);
        const int l2a = add_fact(t, "(leaf2 a)", true);
        const int l2b = add_fact(t, "(leaf2 b)", false);
        t.goal_pos = {l0b, l1b, l2b};

        // Coupled center transitions modify both hub and phase, keeping them in the center.
        add_op(t, "hub-01a", {c0, p0}, {c1, p1}, {c0, p0});
        add_op(t, "hub-01b", {c0, p1}, {c1, p0}, {c0, p1});
        add_op(t, "hub-12a", {c1, p0}, {c2, p1}, {c1, p0});
        add_op(t, "hub-12b", {c1, p1}, {c2, p0}, {c1, p1});
        add_op(t, "hub-20a", {c2, p0}, {c0, p1}, {c2, p0});
        add_op(t, "hub-20b", {c2, p1}, {c0, p0}, {c2, p1});
        add_op(t, "l0-go", {c1, l0a}, {l0b}, {l0a});
        add_op(t, "l1-go", {c2, l1a}, {l1b}, {l1a});
        add_op(t, "l2-go", {c2, l2a}, {l2b}, {l2a});

        H2Result h2;
        h2.computed = true;
        h2.mutex_groups = {{c0, c1, c2}, {p0, p1}, {l0a, l0b}, {l1a, l1b}, {l2a, l2b}};
        FDREncoder fdr(t, guard, &h2);
        LandmarkGraph lm(t, guard, &fdr);

        DecoupledEngine dec_ok(t, fdr, lm, guard, false, nullptr, nullptr,
                               true, true, true, true, 1.5, true);
        REQ(dec_ok.is_active(), "clean fork task must activate DecoupledEngine with normal budget");
        REQ(dec_ok.num_leaves() == 3, "expected 3 pure-fork leaves");

        // Tight 1-nanosecond ctor budget must trigger clean timeout bailout with active_ = false.
        DecoupledEngine dec_to(t, fdr, lm, guard, false, nullptr, nullptr,
                               true, true, true, true, 1e-9, true);
        REQ(!dec_to.is_active(), "DecoupledEngine must bail out cleanly on expired ctor_budget_sec");
    }

    // 2b. <1% operator compression gate on >= 100,000 center ops (4 leaf ops vs 102,080 center ops).
    {
        ResourceGuard guard(30.0);
        Task t;
        constexpr int kHubDom = 320; // 320 * 319 = 102,080 distinct coupled center transitions
        std::vector<int> hub(kHubDom);
        for (int i = 0; i < kHubDom; ++i) {
            hub[static_cast<std::size_t>(i)] =
                add_fact(t, "(hub h" + std::to_string(i) + ")", i == 0);
        }
        const int ph0 = add_fact(t, "(ph p0)", true);
        const int ph1 = add_fact(t, "(ph p1)", false);
        const int la0 = add_fact(t, "(la v0)", true);
        const int la1 = add_fact(t, "(la v1)", false);
        const int lb0 = add_fact(t, "(lb v0)", true);
        const int lb1 = add_fact(t, "(lb v1)", false);
        t.goal_pos = {la1, lb1};

        t.operators.reserve(static_cast<std::size_t>(kHubDom * (kHubDom - 1) + 4));
        for (int i = 0; i < kHubDom; ++i) {
            for (int j = 0; j < kHubDom; ++j) {
                if (i == j) continue;
                GroundOperator op;
                op.cost = 1.0;
                const int p_pre = ((i + j) & 1) == 0 ? ph0 : ph1;
                const int p_post = ((i + j) & 1) == 0 ? ph1 : ph0;
                op.pos_pre = {hub[static_cast<std::size_t>(i)], p_pre};
                op.add_effects = {hub[static_cast<std::size_t>(j)], p_post};
                op.del_effects = {hub[static_cast<std::size_t>(i)], p_pre};
                t.operators.push_back(std::move(op));
            }
        }
        add_op(t, "la-go", {hub[1], la0}, {la1}, {la0});
        add_op(t, "la-bk", {hub[2], la1}, {la0}, {la1});
        add_op(t, "lb-go", {hub[3], lb0}, {lb1}, {lb0});
        add_op(t, "lb-bk", {hub[4], lb1}, {lb0}, {lb1});

        H2Result h2;
        h2.computed = true;
        h2.mutex_groups = {hub, {ph0, ph1}, {la0, la1}, {lb0, lb1}};
        FDREncoder fdr(t, guard, &h2);
        Task empty_t;
        LandmarkGraph lm(empty_t, guard);

        // Pure-fork goal factorings (num_pf_goals >= 2) are preserved despite <1% op ratio.
        DecoupledEngine dec_pf(t, fdr, lm, guard, false, nullptr, nullptr,
                               true, true, true, true, 5.0, true);
        REQ(dec_pf.is_active(),
            "v0.26 must preserve strong pure-fork goal factoring (num_pf_goals >= 2)");

        // Non-pure-fork (< 2 pf goals) with <1% leaf-op compression and >= 100k center ops:
        // adding center ops gated on la1/lb1 makes la/lb non-pure-fork.
        add_op(t, "c-use-la", {hub[1], la1, ph0}, {hub[5], ph1}, {hub[1], ph0});
        add_op(t, "c-use-lb", {hub[3], lb1, ph0}, {hub[6], ph1}, {hub[3], ph0});
        FDREncoder fdr_npf(t, guard, &h2);

        DecoupledEngine dec_v25(t, fdr_npf, lm, guard, false, nullptr, nullptr,
                                true, true, true, true, 5.0, false);
        REQ(dec_v25.is_active(),
            "without v0.26 compression gate, 2 non-pf goal leaves + 102k center ops activates");

        DecoupledEngine dec_v26(t, fdr_npf, lm, guard, false, nullptr, nullptr,
                                true, true, true, true, 5.0, true);
        REQ(!dec_v26.is_active(),
            "v0.26 compression gate MUST reject non-pf <1% compression factoring with >= 100k center ops");
    }

    // 2c. High-op small-center pure-fork monotonicity scaling:
    //     D=1000 monotone counter + cyclic 66-value hub (4,290 distinct residual signatures,
    //     53,454 center ops -> D * sigs = 4.29M > 4M and D * total_btr = 53.45M > 4M).
    //     Must prove monotonicity when pf_small_center holds (num_pf_goals >= 2 && |center| <= 4),
    //     while still enforcing strict non-pf caps when num_pf_goals < 2.
    {
        ResourceGuard guard(30.0);
        Task t;
        constexpr int kLocs = 66;
        constexpr int kResDom = 1000;
        std::vector<int> loc(kLocs);
        for (int i = 0; i < kLocs; ++i) {
            loc[static_cast<std::size_t>(i)] =
                add_fact(t, "(loc p" + std::to_string(i) + ")", i == 0);
        }
        std::vector<int> res(kResDom);
        for (int k = 0; k < kResDom; ++k) {
            res[static_cast<std::size_t>(k)] =
                add_fact(t, "(res r" + std::to_string(k) + ")", k == kResDom - 1);
        }
        const int la0 = add_fact(t, "(la v0)", true);
        const int la1 = add_fact(t, "(la v1)", false);
        const int lb0 = add_fact(t, "(lb v0)", true);
        const int lb1 = add_fact(t, "(lb v1)", false);
        t.goal_pos = {la1, lb1};

        t.operators.reserve(54000ULL);
        auto push_move = [&](int from_l, int to_l, int k) {
            GroundOperator op;
            op.cost = 1.0;
            op.pos_pre = {loc[static_cast<std::size_t>(from_l)],
                          res[static_cast<std::size_t>(k)]};
            op.add_effects = {loc[static_cast<std::size_t>(to_l)],
                              res[static_cast<std::size_t>(k - 1)]};
            op.del_effects = {loc[static_cast<std::size_t>(from_l)],
                              res[static_cast<std::size_t>(k)]};
            t.operators.push_back(std::move(op));
        };
        for (int k = 1; k < kResDom - 12; ++k) {
            push_move(0, 1, k);
            push_move(1, 0, k);
        }
        for (int k = kResDom - 12; k < kResDom; ++k) {
            for (int i = 0; i < kLocs; ++i) {
                for (int j = 0; j < kLocs; ++j) {
                    if (i == j) continue;
                    push_move(i, j, k);
                }
            }
        }
        add_op(t, "la-go", {loc[1], la0}, {la1}, {la0});
        add_op(t, "lb-go", {loc[2], lb0}, {lb1}, {lb0});

        H2Result h2;
        h2.computed = true;
        h2.mutex_groups = {loc, res, {la0, la1}, {lb0, lb1}};
        FDREncoder fdr(t, guard, &h2);
        Task empty_t;
        LandmarkGraph lm(empty_t, guard);

        DecoupledEngine dec_pf_mono(t, fdr, lm, guard, false, nullptr, nullptr,
                                    true, true, true, true, 1.2, true);
        REQ(dec_pf_mono.is_active(),
            "small-center pure-fork task must activate DecoupledEngine");
        REQ(dec_pf_mono.num_pure_fork_goals() == 2,
            "expected 2 pure-fork goals");
        REQ(dec_pf_mono.num_monotone_center_vars() == 1,
            "pf_small_center must prove monotone center var despite D*sigs > 4M and D*total_btr > 4M");

        // Adding a center op gated on la1 reduces pure-fork goals to 1 (< 2), disabling
        // pf_small_center relaxed caps so strict non-pf caps remain enforced.
        add_op(t, "c-read-la", {loc[1], res[kResDom - 1], la1}, {loc[3], res[kResDom - 2]},
               {loc[1], res[kResDom - 1]});
        FDREncoder fdr_npf(t, guard, &h2);
        DecoupledEngine dec_npf_mono(t, fdr_npf, lm, guard, false, nullptr, nullptr,
                                     true, true, true, true, 1.2, true);
        REQ(dec_npf_mono.is_active(),
            "non-pf 53k-op task with 2 goal leaves should still activate DecoupledEngine");
        REQ(dec_npf_mono.num_pure_fork_goals() == 1,
            "expected 1 pure-fork goal after gating a center op on la1");
        REQ(dec_npf_mono.num_monotone_center_vars() == 0,
            "non-pf_small_center task must still enforce strict non-pf monotonicity caps");
    }

    std::cout << "[PASS] test_decoupled_ctor_budget_and_compression_gate\n";
}

// ============================================================================
// 3. h2 Fact x Op work gate (nf <= 1024 with >160k ops allowed under v0.26).
// ============================================================================
void test_h2_fact_op_work_gate() {
    ResourceGuard guard(30.0);

    // 3a. Small N (64 facts, W_est=2) with 165,000 ops: rejected by legacy 160k cap,
    //     accepted and cleanly pruned under use_v26_h2 = true.
    Task base_task;
    const int f_init = add_fact(base_task, "(p0)", true);
    const int f_goal = add_fact(base_task, "(p1)", false);
    const int f_unreach = add_fact(base_task, "(p_dead)", false);
    for (int i = 3; i < 64; ++i) {
        add_fact(base_task, "(pad " + std::to_string(i) + ")", false);
    }
    base_task.goal_pos = {f_goal};

    base_task.operators.reserve(165002ULL);
    add_op(base_task, "solve", {f_init}, {f_goal}, {});
    add_op(base_task, "dead-op", {f_unreach}, {f_goal}, {});
    for (int k = 0; k < 165000; ++k) {
        GroundOperator op;
        op.cost = 1.0;
        op.pos_pre = {f_init};
        op.add_effects = {f_goal};
        base_task.operators.push_back(std::move(op));
    }

    {
        Task t_old = base_task;
        H2Result r_old = run_h2_pruning(t_old, guard, 2.0, true, true, true, true, true, true, false);
        REQ(!r_old.computed, "legacy flat 160k cap must skip 165k-op task when use_v26_h2=false");
    }
    {
        Task t_v26 = base_task;
        H2Result r_v26 = run_h2_pruning(t_v26, guard, 2.0, true, true, true, true, true, true, true);
        REQ(r_v26.computed, "v0.26 Fact x Op gate must run h2 on 64-fact 165k-op task");
        REQ(!r_v26.proved_unsolvable, "solvable task must not be proved unsolvable");
        REQ(t_v26.num_base_facts < base_task.num_base_facts,
            "h2 must compact away unreachable facts");
    }

    // 3b. High Fact x Op product in the extended (>160k) tier (N=4000 => W_est=125, 205,000 ops
    //     => 25.6M > 25M): cleanly skipped!
    {
        Task t_big;
        const int fa = add_fact(t_big, "(a)", true);
        const int fb = add_fact(t_big, "(b)", false);
        for (int i = 2; i < 4000; ++i) {
            add_fact(t_big, "(z " + std::to_string(i) + ")", false);
        }
        t_big.goal_pos = {fb};
        t_big.operators.resize(205000ULL);
        t_big.operators[0].pos_pre = {fa};
        t_big.operators[0].add_effects = {fb};
        H2Result r_big = run_h2_pruning(t_big, guard, 2.0, true, true, true, true, true, true, true);
        REQ(!r_big.computed, "v0.26 Fact x Op work gate must reject >160k-op tasks exceeding 25M ops*W");
    }

    std::cout << "[PASS] test_h2_fact_op_work_gate\n";
}

// ============================================================================
// 4. FreezeDeadEndDetector: >512 domain scaling + multi-agent non-goal blockers
//    (both dead-end and adversarial solvable cases).
// ============================================================================
void test_freeze_deadends_2048_and_multiagent() {
    ResourceGuard guard(30.0);

    // 4a. 600-cell domain (>512): inactive under enable_v26=false, active & sound under enable_v26=true.
    {
        constexpr int kCells = 600;
        Task t;
        std::vector<int> t0_at(kCells), t1_at(kCells), clr(kCells);
        for (int c = 0; c < kCells; ++c) {
            t0_at[static_cast<std::size_t>(c)] =
                add_fact(t, "(at t0 c" + std::to_string(c) + ")", c == 2);
            t1_at[static_cast<std::size_t>(c)] =
                add_fact(t, "(at t1 c" + std::to_string(c) + ")", c == 3);
            clr[static_cast<std::size_t>(c)] =
                add_fact(t, "(clear c" + std::to_string(c) + ")", c != 2 && c != 3);
        }
        t.goal_pos = {t0_at[kCells - 1], t1_at[kCells - 2]};

        auto add_step = [&](const std::vector<int>& tok, int u, int v) {
            add_op(t, "mv", {tok[static_cast<std::size_t>(u)], clr[static_cast<std::size_t>(v)]},
                   {tok[static_cast<std::size_t>(v)], clr[static_cast<std::size_t>(u)]},
                   {tok[static_cast<std::size_t>(u)], clr[static_cast<std::size_t>(v)]});
        };
        // Dead-end 2-cell pocket {0, 1} separated from main chain {2 .. kCells-1}
        add_step(t0_at, 0, 1);
        add_step(t0_at, 1, 0);
        add_step(t1_at, 0, 1);
        add_step(t1_at, 1, 0);
        for (int c = 2; c + 1 < kCells; ++c) {
            add_step(t0_at, c, c + 1);
            add_step(t0_at, c + 1, c);
            add_step(t1_at, c, c + 1);
            add_step(t1_at, c + 1, c);
        }

        H2Result h2;
        h2.computed = true;
        h2.mutex_groups.push_back(t0_at);
        h2.mutex_groups.push_back(t1_at);
        for (int c = 0; c < kCells; ++c) {
            h2.mutex_groups.push_back(
                {t0_at[static_cast<std::size_t>(c)], t1_at[static_cast<std::size_t>(c)],
                 clr[static_cast<std::size_t>(c)]});
        }
        FDREncoder fdr(t, guard, &h2);

        FreezeDeadEndDetector frz_old(t, fdr, guard, true, false);
        REQ(!frz_old.is_active(), "enable_v26=false must keep 512 cap and stay inactive for 600 cells");

        FreezeDeadEndDetector frz_v26(t, fdr, guard, true, true);
        REQ(frz_v26.is_active(), "enable_v26=true must activate on 600-cell domain");
        REQ(frz_v26.num_cells() == kCells, "expected 600 tracked cells");

        // Solvable state (t0 at c2, t1 at c3): MUST NOT prune!
        auto pk_solv = pack_state(fdr, t.initial_state);
        REQ(!frz_v26.is_dead_end(pk_solv.data(), true), "solvable 600-cell state must not be dead end");

        // Dead-end frozen state (t0 at c0, t1 at c1 inside mutually-blocked 2-cell pocket):
        WorkingState st_dead(t.num_facts);
        st_dead.set(t0_at[0]);
        st_dead.set(t1_at[1]);
        for (int c = 2; c < kCells; ++c) st_dead.set(clr[static_cast<std::size_t>(c)]);
        auto pk_dead = pack_state(fdr, st_dead);
        REQ(frz_v26.is_dead_end(pk_dead.data(), false),
            "mutually frozen 600-cell tokens must be detected as dead end");
    }

    // 4b & 4c. Multi-agent mover-at-cell blocking (dead end vs solvable escape vs mover-already-in-place).
    auto build_multiagent_task = [&](bool give_agent_escape) -> std::tuple<Task, std::vector<int>, std::vector<int>, std::vector<int>> {
        Task t;
        constexpr int kC = 4; // c0, c1, c2, c3
        std::vector<int> box(kC), ag(kC), clr(kC);
        for (int c = 0; c < kC; ++c) {
            box[static_cast<std::size_t>(c)] =
                add_fact(t, "(at box0 c" + std::to_string(c) + ")", c == 1);
            ag[static_cast<std::size_t>(c)] =
                add_fact(t, "(at agent0 c" + std::to_string(c) + ")", c == 0);
            clr[static_cast<std::size_t>(c)] =
                add_fact(t, "(clear c" + std::to_string(c) + ")", c >= 2);
        }
        // Only box0 has a goal (c3); agent0 is a non-goal movable agent!
        t.goal_pos = {box[3]};

        // agent0 moves: c0->c1 (needs clear c1), c3->c2 (needs clear c2), c2->c3 (needs clear c3)
        add_op(t, "ag-01", {ag[0], clr[1]}, {ag[1], clr[0]}, {ag[0], clr[1]});
        add_op(t, "ag-10", {ag[1], clr[0]}, {ag[0], clr[1]}, {ag[1], clr[0]});
        add_op(t, "ag-32", {ag[3], clr[2]}, {ag[2], clr[3]}, {ag[3], clr[2]});
        add_op(t, "ag-23", {ag[2], clr[3]}, {ag[3], clr[2]}, {ag[2], clr[3]});
        if (give_agent_escape) {
            add_op(t, "ag-03", {ag[0], clr[3]}, {ag[3], clr[0]}, {ag[0], clr[3]});
        }

        // box0 moves:
        //   c1 -> c0 requires clear(c0)
        //   c1 -> c2 requires clear(c2) AND agent0 at c3 (mover-at-cell pre!)
        //   c2 -> c3 requires clear(c3)
        add_op(t, "box-10", {box[1], clr[0]}, {box[0], clr[1]}, {box[1], clr[0]});
        add_op(t, "box-01", {box[0], clr[1]}, {box[1], clr[0]}, {box[0], clr[1]});
        add_op(t, "box-12-with-ag3", {box[1], clr[2], ag[3]}, {box[2], clr[1]}, {box[1], clr[2]});
        add_op(t, "box-23", {box[2], clr[3]}, {box[3], clr[2]}, {box[2], clr[3]});
        add_op(t, "box-32", {box[3], clr[2]}, {box[2], clr[3]}, {box[3], clr[2]});
        return {std::move(t), std::move(box), std::move(ag), std::move(clr)};
    };

    // 4b: Without escape: agent0 at c0 is frozen by box0 at c1; box0 at c1 cannot move c1->c0
    //     (blocked by agent0 at c0) nor c1->c2 (agent0 is frozen at c0 != c3) -> DEAD END!
    {
        auto [t, box, ag, clr] = build_multiagent_task(false);
        H2Result h2;
        h2.computed = true;
        h2.mutex_groups.push_back(box);
        h2.mutex_groups.push_back(ag);
        for (int c = 0; c < 4; ++c) {
            h2.mutex_groups.push_back({box[static_cast<std::size_t>(c)],
                                       ag[static_cast<std::size_t>(c)],
                                       clr[static_cast<std::size_t>(c)]});
        }
        FDREncoder fdr(t, guard, &h2);
        FreezeDeadEndDetector frz(t, fdr, guard, true, true);
        REQ(frz.is_active(), "multi-agent FreezeDeadEndDetector must activate");
        REQ(frz.num_tokens() == 1 && frz.num_total_tokens() == 2,
            "expected 1 goal token + 1 non-goal movable agent");

        auto pk_dead = pack_state(fdr, t.initial_state);
        REQ(frz.is_dead_end(pk_dead.data(), true),
            "frozen non-goal agent blocking goal token must be detected as dead end");

        // Adversarial check: if agent0 IS ALREADY at c3 (and box0 at c1), box-12-with-ag3 IS
        // enabled even if agent0 were otherwise immobile -> MUST NOT report dead end!
        WorkingState st_ag3(t.num_facts);
        st_ag3.set(box[1]);
        st_ag3.set(ag[3]);
        st_ag3.set(clr[0]);
        st_ag3.set(clr[2]);
        auto pk_ag3 = pack_state(fdr, st_ag3);
        REQ(!frz.is_dead_end(pk_ag3.data(), true),
            "MUST NOT report dead end when mover agent is already positioned at required cell");
    }

    // 4c: Adversarial solvable multi-agent task: agent0 at c0 CAN escape to c3, unfreezing box0!
    {
        auto [t, box, ag, clr] = build_multiagent_task(true);
        H2Result h2;
        h2.computed = true;
        h2.mutex_groups.push_back(box);
        h2.mutex_groups.push_back(ag);
        for (int c = 0; c < 4; ++c) {
            h2.mutex_groups.push_back({box[static_cast<std::size_t>(c)],
                                       ag[static_cast<std::size_t>(c)],
                                       clr[static_cast<std::size_t>(c)]});
        }
        FDREncoder fdr(t, guard, &h2);
        FreezeDeadEndDetector frz(t, fdr, guard, true, true);
        REQ(frz.is_active(), "solvable multi-agent FreezeDeadEndDetector must activate");

        auto pk_solv = pack_state(fdr, t.initial_state);
        REQ(!frz.is_dead_end(pk_solv.data(), true),
            "MUST NOT prune solvable multi-agent state where non-goal agent can move out of the way");
    }

    std::cout << "[PASS] test_freeze_deadends_2048_and_multiagent\n";
}

// ============================================================================
// 5. AcyclicOneShotDeadEndDetector -> DeadEndNogoodDB::add_external_clause.
// ============================================================================
void test_acyclic_up_conflict_nogoods() {
    ResourceGuard guard(30.0);

    // 5a. Direct DeadEndNogoodDB::add_external_clause tests (eq, neq, merge, reject contradictions/oversize).
    {
        Task t;
        const int v0a = add_fact(t, "(a 0)", true);
        const int v0b = add_fact(t, "(a 1)", false);
        const int v0c = add_fact(t, "(a 2)", false);
        const int v1a = add_fact(t, "(b 0)", true);
        const int v1b = add_fact(t, "(b 1)", false);
        t.goal_pos = {v0c, v1b};
        add_op(t, "op1", {v0a}, {v0b}, {v0a});
        add_op(t, "op2", {v0b}, {v0c}, {v0b});
        add_op(t, "op3", {v1a}, {v1b}, {v1a});

        H2Result h2;
        h2.computed = true;
        h2.mutex_groups = {{v0a, v0b, v0c}, {v1a, v1b}};
        FDREncoder fdr(t, guard, &h2);
        DeadEndNogoodDB db(t, fdr, guard);

        const int var0 = fdr.fact_to_var(v0a);
        const int val0a = fdr.fact_to_val(v0a);
        const int val0b = fdr.fact_to_val(v0b);
        const int var1 = fdr.fact_to_var(v1a);
        const int val1a = fdr.fact_to_val(v1a);

        // Contradictory lits on same var must be rejected
        REQ(!db.add_external_clause({{var0, val0a, true}, {var0, val0b, true}}),
            "contradictory eq lits must be rejected");
        REQ(!db.add_external_clause({{var0, val0a, true}, {var0, val0a, false}}),
            "eq+neq contradiction must be rejected");
        // Empty and >12 lits must be rejected
        REQ(!db.add_external_clause({}), "empty clause must be rejected");
        std::vector<DeadEndNogoodDB::ExternalLit> big13(13, {var0, val0a, true});
        REQ(!db.add_external_clause(big13), ">12 literals must be rejected");

        // Valid mixed eq/neq clause: (var0 != val0a && var1 == val1a)
        REQ(db.add_external_clause({{var0, val0a, false}, {var1, val1a, true}}),
            "valid external clause must insert");
        REQ(db.size() == 1ULL, "DB size must be 1");

        WorkingState st_match(t.num_facts);
        st_match.set(v0b);
        st_match.set(v1a);
        auto pk_match = pack_state(fdr, st_match);
        REQ(db.matches_any(pk_match.data()), "matching state must trigger external clause");

        auto pk_nomatch = pack_state(fdr, t.initial_state);
        REQ(!db.matches_any(pk_nomatch.data()), "non-matching state must not trigger external clause");
    }

    // 5b. End-to-end AcyclicOneShotDeadEndDetector -> DeadEndNogoodDB local UP conflict extraction.
    //     3 acyclic counters c0, c1, c2 (0 -> 1 -> 2, goals c0==2, c1==2, c2==2) driven by
    //     one-shots os0..os4 (where os1 is shared between c0 and c1).
    {
        Task t;
        int c[3][3];
        for (int i = 0; i < 3; ++i) {
            for (int v = 0; v < 3; ++v) {
                c[i][v] = add_fact(t, "(cnt c" + std::to_string(i) + " v" + std::to_string(v) + ")",
                                   v == 0);
            }
        }
        int os[5];
        for (int m = 0; m < 5; ++m) {
            os[m] = add_fact(t, "(tok m" + std::to_string(m) + ")", true);
        }
        t.goal_pos = {c[0][2], c[1][2], c[2][2]};

        auto adv1 = [&](int ci, int m) {
            add_op(t, "adv", {c[ci][0], os[m]}, {c[ci][1]}, {c[ci][0], os[m]});
            add_op(t, "adv", {c[ci][1], os[m]}, {c[ci][2]}, {c[ci][1], os[m]});
        };
        // os[0] advances c0 only; os[1] advances BOTH c0 and c1; os[2] advances c1 only;
        // os[3], os[4] advance c2 only; plus dummy waste ops that consume os[m] without advancing
        // (Wait: to keep os[m] in var_inc_os of c0/c1 cleanly, os[0] always advances c0, os[1]
        //  always advances c0 & c1, os[2] always advances c1, os[3],os[4] always advance c2).
        adv1(0, 0);
        // os[1] simultaneously advances c0 and c1
        for (int a = 0; a < 2; ++a) {
            for (int b = 0; b < 2; ++b) {
                add_op(t, "adv01", {c[0][a], c[1][b], os[1]}, {c[0][a + 1], c[1][b + 1]},
                       {c[0][a], c[1][b], os[1]});
            }
        }
        adv1(1, 2);
        adv1(2, 3);
        adv1(2, 4);
        // Add an extra one-shot os[5] on c0 so initial state is solvable in multiple ways,
        // and consuming os[0] & os[5] while c0==0 triggers a clean local UP contradiction!
        const int os5 = add_fact(t, "(tok m5)", true);
        add_op(t, "adv0-5a", {c[0][0], os5}, {c[0][1]}, {c[0][0], os5});
        add_op(t, "adv0-5b", {c[0][1], os5}, {c[0][2]}, {c[0][1], os5});

        H2Result h2;
        h2.computed = true;
        for (int i = 0; i < 3; ++i) {
            h2.mutex_groups.push_back({c[i][0], c[i][1], c[i][2]});
        }
        FDREncoder fdr(t, guard, &h2);
        DeadEndNogoodDB nogoods(t, fdr, guard);
        AcyclicOneShotDeadEndDetector acyc(t, fdr, guard, true, true, true, &nogoods);

        REQ(acyc.is_active(), "AcyclicOneShotDeadEndDetector must activate on shared one-shot DAG");
        REQ(nogoods.size() == 0ULL, "no nogoods before any dead end");

        // Initial state is solvable (e.g. os0, os1, os2, os3, os4): must NOT prune!
        auto pk_init = pack_state(fdr, t.initial_state);
        REQ(!acyc.is_dead_end(pk_init.data(), true), "solvable initial state must not be dead end");
        REQ(nogoods.size() == 0ULL, "no nogood emitted on solvable state");

        // Construct local UP dead-end state: c0==0 (needs 2 steps), os0 & os5 already consumed,
        // leaving only os1 alive for c0 (alive=1 < dg=2)! Meanwhile c2==0, os3/os4 untouched.
        WorkingState st_dead(t.num_facts);
        st_dead.set(c[0][0]);
        st_dead.set(c[1][0]);
        st_dead.set(c[2][0]);
        st_dead.set(os[1]);
        st_dead.set(os[2]);
        st_dead.set(os[3]);
        st_dead.set(os[4]);
        auto pk_dead = pack_state(fdr, st_dead);

        REQ(acyc.is_dead_end(pk_dead.data(), true), "insufficient alive one-shots must be dead end");
        REQ(nogoods.size() >= 1ULL, "local UP contradiction MUST emit a nogood clause into DB");
        REQ(nogoods.matches_any(pk_dead.data()), "emitted nogood clause MUST match dead-end state");

        // Generalization check: different c2/os3/os4 values with same (c0==0, !os0, !os5) must ALSO match!
        WorkingState st_dead_gen(t.num_facts);
        st_dead_gen.set(c[0][0]);
        st_dead_gen.set(c[1][2]);
        st_dead_gen.set(c[2][2]);
        st_dead_gen.set(os[1]);
        auto pk_dead_gen = pack_state(fdr, st_dead_gen);
        REQ(nogoods.matches_any(pk_dead_gen.data()),
            "emitted local UP nogood must generalize across unrelated variables");

        // Exhaustive soundness check: NO solvable state (where c0 can still reach 2) may match!
        for (int c0v = 0; c0v < 3; ++c0v) {
            for (int b0 = 0; b0 < 2; ++b0) {
                for (int b1 = 0; b1 < 2; ++b1) {
                    for (int b5 = 0; b5 < 2; ++b5) {
                        const int need0 = 2 - c0v;
                        const int avail0 = b0 + b1 + b5;
                        if (avail0 < need0) continue; // unsolvable on c0
                        WorkingState st_s(t.num_facts);
                        st_s.set(c[0][c0v]);
                        st_s.set(c[1][2]);
                        st_s.set(c[2][2]);
                        if (b0) st_s.set(os[0]);
                        if (b1) st_s.set(os[1]);
                        if (b5) st_s.set(os5);
                        st_s.set(os[2]);
                        st_s.set(os[3]);
                        st_s.set(os[4]);
                        auto pk_s = pack_state(fdr, st_s);
                        REQ(!nogoods.matches_any(pk_s.data()),
                            "emitted external nogood MUST NEVER match ANY solvable state!");
                    }
                }
            }
        }
    }

    std::cout << "[PASS] test_acyclic_up_conflict_nogoods\n";
}

// ============================================================================
// 6. PotentialDeadEndDetector: >32 potentials (64-bit mask widening) AND
//    exact Multi-Trip Transfer-Surplus Inequality (positive + boundary solvable).
// ============================================================================
void test_potential_64_and_multitrip_transfer_surplus() {
    ResourceGuard guard(30.0);

    // 6a. 36 independent resource-counter potentials (>16 and >32 to verify 64-bit bitmasks).
    {
        constexpr int kPots = 36;
        Task t;
        std::vector<std::array<int, 4>> r(kPots);
        std::vector<int> g(kPots);
        H2Result h2;
        h2.computed = true;
        for (int k = 0; k < kPots; ++k) {
            for (int lv = 0; lv < 4; ++lv) {
                r[static_cast<std::size_t>(k)][static_cast<std::size_t>(lv)] = add_fact(
                    t, "(res r" + std::to_string(k) + " l" + std::to_string(lv) + ")", lv == 3);
            }
            g[static_cast<std::size_t>(k)] =
                add_fact(t, "(goal g" + std::to_string(k) + ")", false);
            t.goal_pos.push_back(g[static_cast<std::size_t>(k)]);
            h2.mutex_groups.push_back({r[static_cast<std::size_t>(k)][0],
                                       r[static_cast<std::size_t>(k)][1],
                                       r[static_cast<std::size_t>(k)][2],
                                       r[static_cast<std::size_t>(k)][3]});

            // Achieving g_k transitions l3 -> l1 (cost 2, post-height 1 > 0 => positive deadline!);
            // waste ops step down l3->l2->l1->l0 (4 total consuming ops per resource).
            add_op(t, "ach", {r[static_cast<std::size_t>(k)][3]},
                   {r[static_cast<std::size_t>(k)][1], g[static_cast<std::size_t>(k)]},
                   {r[static_cast<std::size_t>(k)][3]});
            add_op(t, "waste32", {r[static_cast<std::size_t>(k)][3]},
                   {r[static_cast<std::size_t>(k)][2]},
                   {r[static_cast<std::size_t>(k)][3]});
            add_op(t, "waste21", {r[static_cast<std::size_t>(k)][2]},
                   {r[static_cast<std::size_t>(k)][1]},
                   {r[static_cast<std::size_t>(k)][2]});
            add_op(t, "waste10", {r[static_cast<std::size_t>(k)][1]},
                   {r[static_cast<std::size_t>(k)][0]},
                   {r[static_cast<std::size_t>(k)][1]});
        }

        FDREncoder fdr(t, guard, &h2);
        PotentialDeadEndDetector pot16(t, fdr, guard, true, true, true, true, false, false);
        REQ(pot16.is_active() && pot16.num_potentials() == 16ULL,
            "enable_v26=false must cap potentials at 16");

        PotentialDeadEndDetector pot64(t, fdr, guard, true, true, true, true, true, true);
        REQ(pot64.is_active() && pot64.num_potentials() >= 36ULL,
            "enable_v26=true must support >= 36 independent potentials (beyond 32-bit mask!)");

        auto pk_init = pack_state(fdr, t.initial_state);
        REQ(!pot64.matches_static(pk_init.data()), "initial state must be solvable");

        // Waste the LAST resource r[35] (l3 -> l2) so g[35] (cost 2, post-height 1 => needs 3)
        // is now provably dead!
        WorkingState st_dead35 = t.initial_state;
        st_dead35.clear(r[35][3]);
        st_dead35.set(r[35][2]);
        auto pk_dead35 = pack_state(fdr, st_dead35);
        const int v_r35 = fdr.fact_to_var(r[35][2]);
        REQ(pot64.matches_static_changed(pk_dead35.data(), {v_r35}),
            "64-bit var_static_pot_mask_ must catch dead end on potential index >= 32");
    }

    // 6b. Exact Multi-Trip Transfer-Surplus Inequality:
    //     3 locations (loc0, loc1, loc2), 1 capacity-1 carrier, 4 cargos:
    //     p0, p1 start at loc0 -> goal loc2 (2 trips from loc0);
    //     p2, p3 start at loc1 -> goal loc2 (2 trips from loc1);
    //     Local energy vars res0, res1, res2 in {0..4}:
    //       - Moving carrier from loc_i -> loc_j costs 1 from res_i (non-transfer op).
    //       - Transferring 1 unit from res_i -> res_j requires res_i >= r_rem + 1 (post >= r_rem).
    auto run_multitrip_scenario = [&](int r_rem, int h0, int h1, int h2_val, bool expect_dead,
                                      bool verify_concrete_plan) {
        Task t;
        constexpr int kLocs = 3;
        constexpr int kMaxH = 5; // values 0..4
        constexpr int kCargos = 4;

        std::vector<int> car(kLocs);
        for (int l = 0; l < kLocs; ++l) {
            car[static_cast<std::size_t>(l)] =
                add_fact(t, "(at-car c0 l" + std::to_string(l) + ")", l == 0);
        }
        const int cap0 = add_fact(t, "(cap c0 n0)", false);
        const int cap1 = add_fact(t, "(cap c0 n1)", true);

        std::vector<std::vector<int>> res(kLocs, std::vector<int>(kMaxH));
        const int init_h[3] = {h0, h1, h2_val};
        for (int l = 0; l < kLocs; ++l) {
            for (int h = 0; h < kMaxH; ++h) {
                res[static_cast<std::size_t>(l)][static_cast<std::size_t>(h)] = add_fact(
                    t, "(lvl l" + std::to_string(l) + " v" + std::to_string(h) + ")",
                    h == init_h[l]);
            }
        }

        // Each cargo var has 4 values: at l0, at l1, at l2, or in c0
        std::vector<std::vector<int>> pkg(kCargos, std::vector<int>(kLocs + 1));
        for (int p = 0; p < kCargos; ++p) {
            const int start_l = (p < 2) ? 0 : 1;
            for (int l = 0; l < kLocs; ++l) {
                pkg[static_cast<std::size_t>(p)][static_cast<std::size_t>(l)] = add_fact(
                    t, "(at-pkg p" + std::to_string(p) + " l" + std::to_string(l) + ")",
                    l == start_l);
            }
            pkg[static_cast<std::size_t>(p)][kLocs] =
                add_fact(t, "(in-pkg p" + std::to_string(p) + " c0)", false);
            t.goal_pos.push_back(pkg[static_cast<std::size_t>(p)][2]); // all goals at loc2
        }

        // Move ops: car l1 -> l2 consumes 1 from res[l1]
        for (int l1 = 0; l1 < kLocs; ++l1) {
            for (int l2 = 0; l2 < kLocs; ++l2) {
                if (l1 == l2) continue;
                for (int h = 1; h < kMaxH; ++h) {
                    add_op(t, "drive",
                           {car[static_cast<std::size_t>(l1)],
                            res[static_cast<std::size_t>(l1)][static_cast<std::size_t>(h)]},
                           {car[static_cast<std::size_t>(l2)],
                            res[static_cast<std::size_t>(l1)][static_cast<std::size_t>(h - 1)]},
                           {car[static_cast<std::size_t>(l1)],
                            res[static_cast<std::size_t>(l1)][static_cast<std::size_t>(h)]});
                }
            }
        }
        // Load / unload ops
        for (int p = 0; p < kCargos; ++p) {
            for (int l = 0; l < kLocs; ++l) {
                add_op(t, "load",
                       {car[static_cast<std::size_t>(l)],
                        pkg[static_cast<std::size_t>(p)][static_cast<std::size_t>(l)], cap1},
                       {pkg[static_cast<std::size_t>(p)][kLocs], cap0},
                       {pkg[static_cast<std::size_t>(p)][static_cast<std::size_t>(l)], cap1});
                add_op(t, "unload",
                       {car[static_cast<std::size_t>(l)], pkg[static_cast<std::size_t>(p)][kLocs],
                        cap0},
                       {pkg[static_cast<std::size_t>(p)][static_cast<std::size_t>(l)], cap1},
                       {pkg[static_cast<std::size_t>(p)][kLocs], cap0});
            }
        }
        // Pure transfer ops: res[l1] (h -> h-1, with h-1 >= r_rem) -> res[l2] (h2 -> h2+1)
        for (int l1 = 0; l1 < kLocs; ++l1) {
            for (int l2 = 0; l2 < kLocs; ++l2) {
                if (l1 == l2) continue;
                for (int h = r_rem + 1; h < kMaxH; ++h) {
                    for (int h2_cur = 0; h2_cur + 1 < kMaxH; ++h2_cur) {
                        add_op(
                            t, "xfer",
                            {res[static_cast<std::size_t>(l1)][static_cast<std::size_t>(h)],
                             res[static_cast<std::size_t>(l2)][static_cast<std::size_t>(h2_cur)]},
                            {res[static_cast<std::size_t>(l1)][static_cast<std::size_t>(h - 1)],
                             res[static_cast<std::size_t>(l2)]
                                [static_cast<std::size_t>(h2_cur + 1)]},
                            {res[static_cast<std::size_t>(l1)][static_cast<std::size_t>(h)],
                             res[static_cast<std::size_t>(l2)][static_cast<std::size_t>(h2_cur)]});
                    }
                }
            }
        }

        H2Result h2;
        h2.computed = true;
        h2.mutex_groups.push_back(car);
        h2.mutex_groups.push_back({cap0, cap1});
        for (int l = 0; l < kLocs; ++l) h2.mutex_groups.push_back(res[static_cast<std::size_t>(l)]);
        for (int p = 0; p < kCargos; ++p) h2.mutex_groups.push_back(pkg[static_cast<std::size_t>(p)]);

        FDREncoder fdr(t, guard, &h2);
        PotentialDeadEndDetector pot(t, fdr, guard, true, true, true, true, true, true);
        REQ(pot.is_active(), "transfer-network PotentialDeadEndDetector must activate");

        auto pk0 = pack_state(fdr, t.initial_state);
        const bool dead = pot.matches_static(pk0.data());
        if (expect_dead) {
            REQ(dead, "multi-trip transfer-surplus inequality must detect 2-trip deficit dead end");
        } else {
            REQ(!dead, "MUST NOT falsely prune solvable transfer-surplus boundary state");
            REQ(!pot.is_dead_end(pk0.data()),
                "full potential is_dead_end MUST NOT prune solvable boundary state");
        }

        if (verify_concrete_plan) {
            // Execute an explicit concrete plan verifying solvability:
            //   1. xfer l0 -> l1 (3->2, 1->2)
            //   2. load p0@l0, drive l0->l2, unload p0@l2
            //   3. drive l2->l0, load p1@l0, drive l0->l2, unload p1@l2
            //   4. drive l2->l1, load p2@l1, drive l1->l2, unload p2@l2
            //   5. drive l2->l1, load p3@l1, drive l1->l2, unload p3@l2
            WorkingState ws = t.initial_state;
            auto run_matching = [&](const std::string& nm, const std::vector<int>& req_add) {
                for (int oi = 0; oi < static_cast<int>(t.operators.size()); ++oi) {
                    if (t.op_name(oi) != nm) continue;
                    const auto& op = t.operators[static_cast<std::size_t>(oi)];
                    if (!t.is_applicable(op, ws)) continue;
                    bool ok = true;
                    for (int af : req_add) {
                        if (std::find(op.add_effects.begin(), op.add_effects.end(), af) ==
                            op.add_effects.end()) {
                            ok = false;
                            break;
                        }
                    }
                    if (ok) {
                        ws = apply_op(t, ws, oi);
                        return;
                    }
                }
                REQ(false, "concrete boundary verification step must succeed");
            };
            run_matching("xfer", {res[0][2], res[1][2]});
            run_matching("load", {pkg[0][kLocs]});
            run_matching("drive", {car[2]});
            run_matching("unload", {pkg[0][2]});
            run_matching("drive", {car[0]});
            run_matching("load", {pkg[1][kLocs]});
            run_matching("drive", {car[2]});
            run_matching("unload", {pkg[1][2]});
            run_matching("drive", {car[1]});
            run_matching("load", {pkg[2][kLocs]});
            run_matching("drive", {car[2]});
            run_matching("unload", {pkg[2][2]});
            run_matching("drive", {car[1]});
            run_matching("load", {pkg[3][kLocs]});
            run_matching("drive", {car[2]});
            run_matching("unload", {pkg[3][2]});
            REQ(t.is_goal(ws), "concrete boundary plan must reach exact goal state!");
        }
    };

    // Dead end: r_rem=1, h0=2 (req=2 => surplus 0), h1=1 (req=2 => deficit 1), h2=1 (surplus 0).
    // Note total Phi=4 == 4 departures (and h1=1 >= 1 so dep_zero[l1]==0), yet 2-trip deficit > 0!
    run_multitrip_scenario(/*r_rem=*/1, /*h0=*/2, /*h1=*/1, /*h2=*/1,
                           /*expect_dead=*/true, /*verify_concrete_plan=*/false);

    // Dead end with r_rem=2: h0=3 (req=2, r=2 => surplus 1), h1=0 (req=2 => deficit 2), h2=2 (surplus 0).
    run_multitrip_scenario(/*r_rem=*/2, /*h0=*/3, /*h1=*/0, /*h2=*/2,
                           /*expect_dead=*/true, /*verify_concrete_plan=*/false);

    // Adversarial solvable boundary (r_rem=2 overlapping with req=2!):
    // h0=3 (donates 1 leaving 2 >= r_rem=2, then spends 2 on 2 trips!), h1=1 (becomes 2, spends 2),
    // h2=3 (3 return drives l2->l0, l2->l1, l2->l1!). Concrete plan verified end-to-end!
    run_multitrip_scenario(/*r_rem=*/2, /*h0=*/3, /*h1=*/1, /*h2=*/3,
                           /*expect_dead=*/false, /*verify_concrete_plan=*/true);

    std::cout << "[PASS] test_potential_64_and_multitrip_transfer_surplus\n";
}

} // namespace

int main() {
    test_por_oneshot_positive_and_adversarial();
    test_decoupled_ctor_budget_and_compression_gate();
    test_h2_fact_op_work_gate();
    test_freeze_deadends_2048_and_multiagent();
    test_acyclic_up_conflict_nogoods();
    test_potential_64_and_multitrip_transfer_surplus();
    std::cout << "ALL v0.26 POR & DEAD-END UNIT TESTS PASSED\n";
    return 0;
}
