#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "h2_mutexes.hpp"
#include "potential_deadends.hpp"
#include "resource_guard.hpp"
#include "task.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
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
           std::vector<CondEffect> cond_effs = {},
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
    op.cond_effects = std::move(cond_effs);
    const int id = static_cast<int>(t.operators.size());
    t.operators.push_back(std::move(op));
    return id;
}

CondEffect make_ce(std::vector<int> pos_cond, std::vector<int> adds, std::vector<int> dels) {
    CondEffect ce;
    ce.pos_cond = std::move(pos_cond);
    ce.adds = std::move(adds);
    ce.dels = std::move(dels);
    return ce;
}

int find_fact(const Task& t, const std::string& name) {
    for (int f = 0; f < t.num_base_facts; ++f) {
        if (t.fact_names[static_cast<std::size_t>(f)] == name) return f;
    }
    return -1;
}

WorkingState make_state_by_names(const Task& t, const std::vector<std::string>& names) {
    WorkingState ws(t.num_facts);
    for (const auto& nm : names) {
        const int f = find_fact(t, nm);
        REQ(f >= 0, "fact must exist in post-h2 task");
        ws.set(f);
    }
    return ws;
}

std::vector<std::uint64_t> pack_state(const FDREncoder& fdr, const WorkingState& s) {
    std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(s, pk.data());
    return pk;
}

void assert_alive_all_checks(const FDREncoder& fdr,
                             const PotentialDeadEndDetector& det,
                             const WorkingState& ws,
                             const char* ctx) {
    const auto pk = pack_state(fdr, ws);
    REQ(!det.matches_fast(pk.data()), ctx);
    REQ(!det.matches_static(pk.data()), ctx);
    REQ(!det.is_dead_end(pk.data()), ctx);
    REQ(!det.is_dead_end_dynamic(pk.data(), 1.0), ctx);
    REQ(det.eval_concrete_resource_lb(pk.data()) >= 0, ctx);
}

void verify_plan_zero_false_deadends(const Task& task,
                                     const FDREncoder& fdr,
                                     const PotentialDeadEndDetector& det,
                                     const std::vector<std::string>& plan,
                                     const char* ctx) {
    WorkingState ws = task.initial_state;
    WorkingState nxt(task.num_facts);
    std::vector<int> fired;
    assert_alive_all_checks(fdr, det, ws, ctx);
    for (const auto& step : plan) {
        int found = -1;
        for (std::size_t i = 0; i < task.operators.size(); ++i) {
            if (task.op_name(static_cast<int>(i)) == step &&
                task.is_applicable(task.operators[i], ws)) {
                found = static_cast<int>(i);
                break;
            }
        }
        REQ(found >= 0, ctx);
        task.apply(task.operators[static_cast<std::size_t>(found)], ws, nxt, fired);
        ws = nxt;
        assert_alive_all_checks(fdr, det, ws, ctx);
    }
    REQ(task.is_goal(ws), ctx);
}

// ============================================================================
// 1. Bipartite-Star & Multi-Phase Split Transaction-Lock Conservation
// ============================================================================
void test_star_and_sub01_split_tx_conservation() {
    ResourceGuard guard(10.0, fixture_memory_mb(2048));

    // 1a. Bipartite-Star lock (1 hub + 4 leaves) coupling split move and split recharge
    //     for 2 robots on a 4-node line (0-1-2-3).
    //     r0 at 0 -> goal 2 (dist 2), r1 at 0 -> goal 2 (dist 2); total min dist = 4.
    //     Init batteries: b0=3, b1=1 (exact slack = 0!).
    {
        Task t;
        const int max_b = 4;
        std::vector<std::vector<int>> bat(2, std::vector<int>(max_b + 1));
        std::vector<std::vector<int>> at(2, std::vector<int>(4));
        for (int r = 0; r < 2; ++r) {
            for (int b = 0; b <= max_b; ++b) {
                const bool init_b = (r == 0 && b == 3) || (r == 1 && b == 1);
                bat[r][b] = add_fact(t, "(bat r" + std::to_string(r) + " b" + std::to_string(b) + ")",
                                     init_b);
            }
            for (int l = 0; l < 4; ++l) {
                at[r][l] = add_fact(t, "(at r" + std::to_string(r) + " l" + std::to_string(l) + ")",
                                    l == 0);
            }
        }
        const int tx_idle = add_fact(t, "(tx_idle)", true);
        const int tx_m0 = add_fact(t, "(tx_m r0)", false);
        const int tx_m1 = add_fact(t, "(tx_m r1)", false);
        const int tx_x0 = add_fact(t, "(tx_x l0)", false);
        const int tx_x1 = add_fact(t, "(tx_x l1)", false);
        const int tx_m[2] = {tx_m0, tx_m1};
        const int tx_x[2] = {tx_x0, tx_x1};

        // Split move: s1 consumes 1 bat + sets tx_m[r]; s2 resets tx_idle + moves r
        for (int r = 0; r < 2; ++r) {
            for (int b = 1; b <= max_b; ++b) {
                add_op(t, "move_s1_r" + std::to_string(r) + "_b" + std::to_string(b),
                       {bat[r][b], tx_idle}, {bat[r][b - 1], tx_m[r]}, {bat[r][b], tx_idle});
            }
            for (int l = 0; l < 4; ++l) {
                for (int dl : {-1, 1}) {
                    const int nl = l + dl;
                    if (nl < 0 || nl >= 4) continue;
                    add_op(t,
                           "move_s2_r" + std::to_string(r) + "_" + std::to_string(l) + "_" +
                               std::to_string(nl),
                           {at[r][l], tx_m[r]}, {at[r][nl], tx_idle}, {at[r][l], tx_m[r]});
                }
            }
        }
        // Split recharge at l0/l1: s1 donor -1 & tx_idle -> tx_x[l]; s2 recv +1 & tx_x[l] -> tx_idle
        for (int l = 0; l < 2; ++l) {
            for (int r = 0; r < 2; ++r) {
                for (int b = 1; b <= max_b; ++b) {
                    add_op(t,
                           "rech_s1_r" + std::to_string(r) + "_l" + std::to_string(l) + "_b" +
                               std::to_string(b),
                           {at[r][l], bat[r][b], tx_idle}, {bat[r][b - 1], tx_x[l]},
                           {bat[r][b], tx_idle});
                }
                for (int b = 0; b < max_b; ++b) {
                    add_op(t,
                           "rech_s2_r" + std::to_string(r) + "_l" + std::to_string(l) + "_b" +
                               std::to_string(b),
                           {at[r][l], bat[r][b], tx_x[l]}, {bat[r][b + 1], tx_idle},
                           {bat[r][b], tx_x[l]});
                }
            }
        }
        t.goal_pos = {at[0][2], at[1][2]};

        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det_off(t, fdr, guard, true, true, true, true, true, true, true,
                                         false);
        PotentialDeadEndDetector det_on(t, fdr, guard, true, true, true, true, true, true, true,
                                        true);

        REQ(det_on.is_active(), "1a v0.28 must activate Star-DTG conservation");

        // Exact slack=0 valid plan (including mid-transaction move & recharge states!):
        // r0 transfers 1 bat to r1 at l0 (b0:3->2, b1:1->2), then r0 moves 0->1->2, r1 moves 0->1->2.
        const std::vector<std::string> plan = {
            "rech_s1_r0_l0_b3", "rech_s2_r1_l0_b1",
            "move_s1_r0_b2", "move_s2_r0_0_1",
            "move_s1_r0_b1", "move_s2_r0_1_2",
            "move_s1_r1_b2", "move_s2_r1_0_1",
            "move_s1_r1_b1", "move_s2_r1_1_2",
        };
        verify_plan_zero_false_deadends(t, fdr, det_on, plan,
                                        "1a zero false dead ends on slack=0 Star-lock plan");

        // Verify off-path state (b0=2, b1=1 -> total=3 < required 4) is soundly pruned by v0.28!
        WorkingState dead_ws = make_state_by_names(
            t, {"(bat r0 b2)", "(bat r1 b1)", "(at r0 l0)", "(at r1 l0)", "(tx_idle)"});
        const auto pk_dead = pack_state(fdr, dead_ws);
        REQ(det_on.matches_static(pk_dead.data()),
            "1a v0.28 must statically prune depleted battery state (3 < 4)");
        REQ(det_on.eval_concrete_resource_lb(pk_dead.data()) == -1,
            "1a v0.28 eval_concrete_resource_lb must return -1 on dead state");
        REQ(!det_off.matches_static(pk_dead.data()),
            "1a --no-v28-pot-flow must preserve legacy behavior (no Star closure)");
    }

    // 1b. Multi-phase Subset01 lock + toggled Binary idle semaphore (recharging-robots/p05 pattern)
    {
        Task t;
        const int max_b = 3;
        std::vector<std::vector<int>> bat(2, std::vector<int>(max_b + 1));
        std::vector<std::vector<int>> at(2, std::vector<int>(3));
        for (int r = 0; r < 2; ++r) {
            for (int b = 0; b <= max_b; ++b) {
                bat[r][b] = add_fact(t, "(bat r" + std::to_string(r) + " b" + std::to_string(b) + ")",
                                     (r == 0 && b == 3) || (r == 1 && b == 1));
            }
            for (int l = 0; l < 3; ++l) {
                at[r][l] = add_fact(t, "(at r" + std::to_string(r) + " l" + std::to_string(l) + ")",
                                    l == 0);
            }
        }
        const int v_idle = add_fact(t, "(tx0_idle)", true);
        const int v_m0 = add_fact(t, "(tx0_m0)", false);
        const int v_m1 = add_fact(t, "(tx0_m1)", false);
        const int v_p12 = add_fact(t, "(tx0_p12)", false);
        const int v_p11 = add_fact(t, "(tx0_p11)", false);
        const int v_p21 = add_fact(t, "(tx0_p21)", false);
        const int idle_sem = add_fact(t, "(tx_idle_sem)", true);
        const int p13_r0 = add_fact(t, "(tx_p13 r0)", false);
        const int p13_r1 = add_fact(t, "(tx_p13 r1)", false);
        const int tx_m[2] = {v_m0, v_m1};
        const int p13[2] = {p13_r0, p13_r1};

        for (int r = 0; r < 2; ++r) {
            for (int b = 1; b <= max_b; ++b) {
                add_op(t, "mv_s1_r" + std::to_string(r) + "_b" + std::to_string(b),
                       {bat[r][b], v_idle, idle_sem}, {bat[r][b - 1], tx_m[r]},
                       {bat[r][b], v_idle});
            }
            for (int l = 0; l < 3; ++l) {
                if (l + 1 < 3) {
                    add_op(t, "mv_s2_r" + std::to_string(r) + "_" + std::to_string(l) + "_u",
                           {at[r][l], tx_m[r], idle_sem}, {at[r][l + 1], v_idle},
                           {at[r][l], tx_m[r]});
                }
                if (l - 1 >= 0) {
                    add_op(t, "mv_s2_r" + std::to_string(r) + "_" + std::to_string(l) + "_d",
                           {at[r][l], tx_m[r], idle_sem}, {at[r][l - 1], v_idle},
                           {at[r][l], tx_m[r]});
                }
            }
        }
        // 5-step multi-phase recharge with toggled idle_sem (exact p05 pipeline!)
        for (int r = 0; r < 2; ++r) {
            for (int b = 1; b <= max_b; ++b) {
                add_op(t, "rc_1_r" + std::to_string(r) + "_b" + std::to_string(b),
                       {bat[r][b], v_idle, idle_sem}, {bat[r][b - 1], v_p12},
                       {bat[r][b], v_idle, idle_sem});
            }
            add_op(t, "rc_2_r" + std::to_string(r), {at[r][0], v_p12}, {v_p11, idle_sem}, {v_p12});
            add_op(t, "rc_3_r" + std::to_string(r), {at[r][0], v_p11, idle_sem}, {v_p21, p13[r]},
                   {v_p11, idle_sem});
            for (int b = 0; b < max_b; ++b) {
                add_op(t, "rc_4_r" + std::to_string(r) + "_b" + std::to_string(b),
                       {bat[r][b], p13[r]}, {bat[r][b + 1], idle_sem}, {bat[r][b], p13[r]});
            }
        }
        add_op(t, "rc_5", {v_p21, idle_sem}, {v_idle}, {v_p21});
        t.goal_pos = {at[0][2], at[1][2]};

        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(t, fdr, guard, true, true, true, true, true, true, true, true);
        REQ(det.is_active(), "1b multi-phase Subset01 conservation must activate");

        const std::vector<std::string> plan = {
            "rc_1_r0_b3", "rc_2_r0", "rc_3_r1", "rc_4_r1_b1", "rc_5",
            "mv_s1_r0_b2", "mv_s2_r0_0_u", "mv_s1_r0_b1", "mv_s2_r0_1_u",
            "mv_s1_r1_b2", "mv_s2_r1_0_u", "mv_s1_r1_b1", "mv_s2_r1_1_u",
        };
        verify_plan_zero_false_deadends(t, fdr, det, plan,
                                        "1b zero false dead ends across all 5 split phases");

        WorkingState dead_ws = make_state_by_names(
            t, {"(bat r0 b2)", "(bat r1 b1)", "(at r0 l0)", "(at r1 l0)", "(tx0_idle)",
                "(tx_idle_sem)"});
        const auto pk_dead = pack_state(fdr, dead_ws);
        REQ(det.matches_static(pk_dead.data()),
            "1b must statically prune battery=3 < 4 on multi-phase lock");
    }

    std::cout << "[PASS] test_star_and_sub01_split_tx_conservation\n";
}

// ============================================================================
// 2. CE-Partitioned Value-Delta Conservation, GFP Inductive Mutexes & Safety
// ============================================================================
void test_ce_partitioned_conservation_and_conversions() {
    ResourceGuard guard(10.0, fixture_memory_mb(2048));

    // 2a. Multi-resource CE conversions (timber -> wood(1), coal(1), 2*iron(2)) + -2 ladder
    //     guarded ONLY by separate atleast predicates with separate CEs (proving GFP works!).
    {
        Task t;
        const int max_t = 4;
        const int max_w = 4;
        const int max_c = 4;
        const int max_i = 2;
        std::vector<int> tim(max_t + 1), al_t1, wood(max_w + 1), coal(max_c + 1), iron(max_i + 1);
        for (int k = 0; k <= max_t; ++k) tim[k] = add_fact(t, "(tim " + std::to_string(k) + ")", k == 4);
        const int al_t_1 = add_fact(t, "(al_tim 1)", true);
        const int al_t_2 = add_fact(t, "(al_tim 2)", true);
        for (int k = 0; k <= max_w; ++k) wood[k] = add_fact(t, "(wood " + std::to_string(k) + ")", k == 0);
        const int al_w_1 = add_fact(t, "(al_wood 1)", false);
        const int al_w_2 = add_fact(t, "(al_wood 2)", false);
        for (int k = 0; k <= max_c; ++k) coal[k] = add_fact(t, "(coal " + std::to_string(k) + ")", k == 0);
        const int al_c_1 = add_fact(t, "(al_coal 1)", false);
        const int al_c_2 = add_fact(t, "(al_coal 2)", false);
        for (int k = 0; k <= max_i; ++k) iron[k] = add_fact(t, "(iron " + std::to_string(k) + ")", k == 0);
        const int al_i_1 = add_fact(t, "(al_iron 1)", false);
        const int house = add_fact(t, "(house)", false);
        const int rail = add_fact(t, "(rail)", false);
        const int mill = add_fact(t, "(mill)", false);

        auto dec_ces = [&](const std::vector<int>& lvl, int al1, int al2, int step) {
            std::vector<CondEffect> ces;
            const int mx = static_cast<int>(lvl.size()) - 1;
            for (int k = step; k <= mx; ++k) {
                ces.push_back(make_ce({lvl[k]}, {lvl[k - step]}, {lvl[k]}));
                if (k - step < 1 && al1 >= 0) {
                    ces.push_back(make_ce({lvl[k]}, {}, {al1}));
                }
                if (k - step < 2 && al2 >= 0) {
                    ces.push_back(make_ce({lvl[k]}, {}, {al2}));
                }
            }
            return ces;
        };
        auto inc_ces = [&](const std::vector<int>& lvl, int al1, int al2) {
            std::vector<CondEffect> ces;
            const int mx = static_cast<int>(lvl.size()) - 1;
            for (int k = 0; k < mx; ++k) {
                std::vector<int> adds = {lvl[k + 1]};
                if (k + 1 >= 1 && al1 >= 0) adds.push_back(al1);
                if (k + 1 >= 2 && al2 >= 0) adds.push_back(al2);
                ces.push_back(make_ce({lvl[k]}, std::move(adds), {lvl[k]}));
            }
            return ces;
        };

        // saw-wood: timber -1, wood +1
        {
            auto ces = dec_ces(tim, al_t_1, al_t_2, 1);
            auto ices = inc_ces(wood, al_w_1, al_w_2);
            ces.insert(ces.end(), ices.begin(), ices.end());
            add_op(t, "saw-wood", {al_t_1}, {}, {}, {}, std::move(ces));
        }
        // burn-coal: timber -1, coal +1
        {
            auto ces = dec_ces(tim, al_t_1, al_t_2, 1);
            auto ices = inc_ces(coal, al_c_1, al_c_2);
            ces.insert(ces.end(), ices.begin(), ices.end());
            add_op(t, "burn-coal", {al_t_1}, {}, {}, {}, std::move(ces));
        }
        // make-iron: coal -2, iron +1 (weight 2!)
        {
            auto ces = dec_ces(coal, al_c_1, al_c_2, 2);
            auto ices = inc_ces(iron, al_i_1, -1);
            ces.insert(ces.end(), ices.begin(), ices.end());
            add_op(t, "make-iron", {al_c_2}, {}, {}, {}, std::move(ces));
        }
        // build-mill (multi-step -2 jump on timber!)
        add_op(t, "build-mill", {al_t_2}, {mill}, {}, {}, dec_ces(tim, al_t_1, al_t_2, 2));
        // build-house: wood -2 -> house
        add_op(t, "build-house", {al_w_2}, {house}, {}, {}, dec_ces(wood, al_w_1, al_w_2, 2));
        // build-rail: iron -1 -> rail (consumes weight 2 of timber+wood+coal+2*iron!)
        add_op(t, "build-rail", {al_i_1}, {rail}, {}, {}, dec_ces(iron, al_i_1, -1, 1));
        // Also reverse-enable bidirectional Path spine via dummy swap-back ops between p0 and p1
        // Wait: add a 2nd place p1 so timber/wood/coal/iron all have bidirectional +/-1 paths!
        std::vector<int> tim1(max_t + 1), wood1(max_w + 1), coal1(max_c + 1), iron1(max_i + 1);
        for (int k = 0; k <= max_t; ++k) tim1[k] = add_fact(t, "(tim1 " + std::to_string(k) + ")", k == 0);
        const int al_t1_1 = add_fact(t, "(al_tim1 1)", false);
        for (int k = 0; k <= max_w; ++k) wood1[k] = add_fact(t, "(wood1 " + std::to_string(k) + ")", k == 0);
        const int al_w1_1 = add_fact(t, "(al_wood1 1)", false);
        for (int k = 0; k <= max_c; ++k) coal1[k] = add_fact(t, "(coal1 " + std::to_string(k) + ")", k == 0);
        const int al_c1_1 = add_fact(t, "(al_coal1 1)", false);
        for (int k = 0; k <= max_i; ++k) iron1[k] = add_fact(t, "(iron1 " + std::to_string(k) + ")", k == 0);
        const int al_i1_1 = add_fact(t, "(al_iron1 1)", false);

        auto add_xfer_pair = [&](const std::string& pfx,
                                 const std::vector<int>& a, int a1, int a2,
                                 const std::vector<int>& b, int b1) {
            auto c1 = dec_ces(a, a1, a2, 1);
            auto i1 = inc_ces(b, b1, -1);
            c1.insert(c1.end(), i1.begin(), i1.end());
            add_op(t, pfx + "_01", {a1}, {}, {}, {}, std::move(c1));
            auto c2 = dec_ces(b, b1, -1, 1);
            auto i2 = inc_ces(a, a1, a2);
            c2.insert(c2.end(), i2.begin(), i2.end());
            add_op(t, pfx + "_10", {b1}, {}, {}, {}, std::move(c2));
        };
        add_xfer_pair("xtim", tim, al_t_1, al_t_2, tim1, al_t1_1);
        add_xfer_pair("xwood", wood, al_w_1, al_w_2, wood1, al_w1_1);
        add_xfer_pair("xcoal", coal, al_c_1, al_c_2, coal1, al_c1_1);
        add_xfer_pair("xiron", iron, al_i_1, -1, iron1, al_i1_1);

        t.goal_pos = {house, rail};

        // Run WITHOUT h2 (nullptr) to force our GFP inductive prover to prove every mutex!
        FDREncoder fdr(t, guard, nullptr);
        PotentialDeadEndDetector det_off(t, fdr, guard, true, true, true, true, true, true, true,
                                         false);
        PotentialDeadEndDetector det_on(t, fdr, guard, true, true, true, true, true, true, true,
                                        true);
        REQ(det_on.is_active(), "2a CE-partitioned multi-resource conservation must activate");

        // Exact slack=0 solution plan: 2 saw-wood -> build-house; 2 burn-coal -> make-iron -> build-rail
        const std::vector<std::string> plan = {
            "saw-wood", "saw-wood", "build-house",
            "burn-coal", "burn-coal", "make-iron", "build-rail",
        };
        verify_plan_zero_false_deadends(t, fdr, det_on, plan,
                                        "2a zero false dead ends along exact slack=0 conversion plan");

        // Building the optional mill wastes 2 timber -> remaining 2 < required 4 -> MUST PRUNE!
        WorkingState ws_after_mill(t.num_facts);
        std::vector<int> fired;
        int mill_oi = -1;
        for (std::size_t i = 0; i < t.operators.size(); ++i) {
            if (t.op_name(static_cast<int>(i)) == "build-mill") {
                mill_oi = static_cast<int>(i);
                break;
            }
        }
        REQ(mill_oi >= 0 && t.is_applicable(t.operators[static_cast<std::size_t>(mill_oi)],
                                            t.initial_state),
            "2a build-mill must be applicable at root");
        t.apply(t.operators[static_cast<std::size_t>(mill_oi)], t.initial_state, ws_after_mill,
                fired);
        const auto pk_mill = pack_state(fdr, ws_after_mill);
        REQ(det_on.matches_static(pk_mill.data()),
            "2a wasting 2 timber on build-mill leaves 2 < 4 (house=2 + rail=2) -> MUST prune");
        REQ(!det_off.matches_static(pk_mill.data()),
            "2a --no-v28-pot-flow must not activate CE conservation");
    }

    // 2b. CRITICAL UNCOVERED-VALUE SAFETY TEST:
    //     op_step has CEs decrementing v on {1,2,3} (uncovered value 0!), pre = {guard_on},
    //     and ALSO achieves goal g. Another op can turn guard_on true when v == 0, so v == 0
    //     is NOT mutex with guard_on! Executing op_step at v == 0 is a valid 0-delta no-op on v
    //     that solves the task. MUST have ZERO false dead ends!
    {
        Task t;
        std::vector<int> v0(4), v1(4);
        for (int k = 0; k <= 3; ++k) {
            v0[k] = add_fact(t, "(res0 " + std::to_string(k) + ")", k == 0);
            v1[k] = add_fact(t, "(res1 " + std::to_string(k) + ")", k == 0);
        }
        const int guard_on = add_fact(t, "(guard_on)", true);
        const int g_done = add_fact(t, "(g_done)", false);

        // Bidirectional CE transfers between v0 and v1 so both are Path vars
        {
            std::vector<CondEffect> c01, c10;
            for (int k = 1; k <= 3; ++k) {
                c01.push_back(make_ce({v0[k]}, {v0[k - 1]}, {v0[k]}));
                c10.push_back(make_ce({v1[k]}, {v1[k - 1]}, {v1[k]}));
            }
            for (int k = 0; k < 3; ++k) {
                c01.push_back(make_ce({v1[k]}, {v1[k + 1]}, {v1[k]}));
                c10.push_back(make_ce({v0[k]}, {v0[k + 1]}, {v0[k]}));
            }
            add_op(t, "x01", {guard_on}, {}, {}, {}, std::move(c01));
            add_op(t, "x10", {guard_on}, {}, {}, {}, std::move(c10));
        }
        // op_step: pre={guard_on}, uncond add={g_done}, CE decrements v0 ONLY for k=1..3 (NOT k=0!)
        {
            std::vector<CondEffect> ces;
            for (int k = 1; k <= 3; ++k) {
                ces.push_back(make_ce({v0[k]}, {v0[k - 1]}, {v0[k]}));
            }
            add_op(t, "op_step", {guard_on}, {g_done}, {}, {}, std::move(ces));
        }
        t.goal_pos = {g_done};

        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(t, fdr, guard, true, true, true, true, true, true, true, true);

        // Root has v0=0, v1=0, guard_on=true -> solvable in 1 step by op_step!
        verify_plan_zero_false_deadends(
            t, fdr, det, {"op_step"},
            "2b uncovered value 0 is NOT mutex with guard_on -> MUST NOT false-prune!");
    }

    std::cout << "[PASS] test_ce_partitioned_conservation_and_conversions\n";
}

// ============================================================================
// 3. Split-Transaction Fleet (ds=70 > 64), Stationary Container & Lock Guard
// ============================================================================
void test_split_fleet_large_cap_and_stationary_leaf() {
    ResourceGuard guard(10.0, fixture_memory_mb(2048));

    auto build_split_fleet = [&](int cargo_init_loc, int cargo_goal_loc, bool cargo_in_stat,
                                 std::vector<int> init_fuels) {
        Task t;
        // 4-cycle l0-l1-l2-l4-l0 (dist(l0,l2)=2, non-path road graph) + dead-end l2 -> l3 (fuel=0)
        const int L = 5;
        const int max_f = 5; // >= 4 consuming ops per fuel DAG so Step 4b builds S_agg
        const int cap_ds = 70; // > 64! Tests raised is_unit_cap & Path ds <= 256 limit!
        std::vector<std::vector<int>> fuel(L, std::vector<int>(max_f + 1));
        for (int l = 0; l < L; ++l) {
            for (int f = 0; f <= max_f; ++f) {
                fuel[l][f] = add_fact(t, "(fuel l" + std::to_string(l) + " f" + std::to_string(f) + ")",
                                      f == init_fuels[static_cast<std::size_t>(l)]);
            }
        }
        // Mobile carrier v0 at l0 with capacity 68 (ds=70: s0..s69, init s68!)
        std::vector<int> at_v0(L);
        for (int l = 0; l < L; ++l) {
            at_v0[l] = add_fact(t, "(at v0 l" + std::to_string(l) + ")", l == 0);
        }
        std::vector<int> sp_v0(cap_ds);
        for (int s = 0; s < cap_ds; ++s) {
            sp_v0[s] = add_fact(t, "(sp v0 s" + std::to_string(s) + ")", s == 68);
        }
        // Stationary carrier v1 at l3 (static location, no move ops, only load/unload at l3!)
        std::vector<int> sp_v1(3);
        for (int s = 0; s < 3; ++s) {
            sp_v1[s] = add_fact(t, "(sp v1 s" + std::to_string(s) + ")",
                                s == (cargo_in_stat ? 1 : 2));
        }
        // Cargo c0: at l0..l4, in v0, or in stationary v1!
        std::vector<int> at_c(L);
        for (int l = 0; l < L; ++l) {
            at_c[l] = add_fact(t, "(at c0 l" + std::to_string(l) + ")",
                               !cargo_in_stat && l == cargo_init_loc);
        }
        const int in_v0 = add_fact(t, "(in c0 v0)", false);
        const int in_v1 = add_fact(t, "(in c0 v1)", cargo_in_stat);

        // Star transaction lock V_tx: idle + p1_0(l0,l1,l2,l4) + p1_1/2(v0,v1)
        const int tx_idle = add_fact(t, "(tx_idle)", true);
        std::vector<int> tx_mv(L, -1);
        for (int l : {0, 1, 2, 4}) {
            tx_mv[l] = add_fact(t, "(tx_mv l" + std::to_string(l) + ")", false);
        }
        const int tx_ld0 = add_fact(t, "(tx_ld v0)", false);
        const int tx_un0 = add_fact(t, "(tx_un v0)", false);
        const int tx_ld1 = add_fact(t, "(tx_ld v1)", false);
        const int tx_un1 = add_fact(t, "(tx_un v1)", false);

        // Split move_s1 (for l0, l1, l2, l4 only — l3 has fuel=0 so no outgoing moves!)
        for (int l : {0, 1, 2, 4}) {
            for (int f = 1; f <= max_f; ++f) {
                add_op(t, "mv_s1_l" + std::to_string(l) + "_f" + std::to_string(f),
                       {fuel[l][f], tx_idle}, {fuel[l][f - 1], tx_mv[l]}, {fuel[l][f], tx_idle});
            }
        }
        const std::vector<std::pair<int, int>> edges = {
            {0, 1}, {1, 0}, {1, 2}, {2, 1}, {2, 4}, {4, 2}, {4, 0}, {0, 4}, {2, 3}};
        for (const auto& [u, v] : edges) {
            add_op(t, "mv_s2_" + std::to_string(u) + "_" + std::to_string(v),
                   {at_v0[u], tx_mv[u]}, {at_v0[v], tx_idle}, {at_v0[u], tx_mv[u]});
        }
        // Split load/unload for mobile v0
        for (int l = 0; l < L; ++l) {
            add_op(t, "ld_s1_v0_l" + std::to_string(l), {at_v0[l], at_c[l], tx_idle},
                   {in_v0, tx_ld0}, {at_c[l], tx_idle});
            add_op(t, "un_s1_v0_l" + std::to_string(l), {at_v0[l], in_v0, tx_idle},
                   {at_c[l], tx_un0}, {in_v0, tx_idle});
        }
        for (int s = 1; s < cap_ds; ++s) {
            add_op(t, "ld_s2_v0_s" + std::to_string(s), {sp_v0[s], tx_ld0},
                   {sp_v0[s - 1], tx_idle}, {sp_v0[s], tx_ld0});
            add_op(t, "un_s2_v0_s" + std::to_string(s - 1), {sp_v0[s - 1], tx_un0},
                   {sp_v0[s], tx_idle}, {sp_v0[s - 1], tx_un0});
        }
        // Split load/unload for stationary v1 at l3 (creates degree-1 leaf in_v1 <-> at_c[3]!)
        add_op(t, "ld_s1_v1_l3", {at_c[3], tx_idle}, {in_v1, tx_ld1}, {at_c[3], tx_idle});
        add_op(t, "un_s1_v1_l3", {in_v1, tx_idle}, {at_c[3], tx_un1}, {in_v1, tx_idle});
        for (int s = 1; s < 3; ++s) {
            add_op(t, "ld_s2_v1_s" + std::to_string(s), {sp_v1[s], tx_ld1},
                   {sp_v1[s - 1], tx_idle}, {sp_v1[s], tx_ld1});
            add_op(t, "un_s2_v1_s" + std::to_string(s - 1), {sp_v1[s - 1], tx_un1},
                   {sp_v1[s], tx_idle}, {sp_v1[s - 1], tx_un1});
        }

        t.goal_pos = {at_c[cargo_goal_loc]};
        return std::make_tuple(std::move(t), fuel, at_v0, sp_v0, at_c, in_v0, tx_idle, tx_mv);
    };

    // 3a-1. Solvable case (l0 -> l2) with init_fuels={4, 4, 4, 0, 4} (so h2 keeps >=4 levels/loc):
    //       Verifies concrete LB >= 2, solvable plan, mid-tx fuel(l0)==0 while tx==tx_mv[0] is ALIVE,
    //       and fuel(l0)==0 while tx==tx_idle is DEAD!
    {
        auto [t, fuel, at_v0, sp_v0, at_c, in_v0, tx_idle, tx_mv] =
            build_split_fleet(0, 2, false, {4, 4, 4, 0, 4});
        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det_off(t, fdr, guard, true, true, true, true, true, true, true,
                                         false);
        PotentialDeadEndDetector det_on(t, fdr, guard, true, true, true, true, true, true, true,
                                        true);
        const auto pk_root = pack_state(fdr, t.initial_state);
        const int rlb = det_on.eval_concrete_resource_lb(pk_root.data());
        REQ(rlb >= 2, "3a-1 split fleet must compute concrete resource LB >= 2 (dist l0->l2)");

        const std::vector<std::string> plan = {
            "ld_s1_v0_l0", "ld_s2_v0_s68",
            "mv_s1_l0_f4", "mv_s2_0_1",
            "mv_s1_l1_f4", "mv_s2_1_2",
            "un_s1_v0_l2", "un_s2_v0_s67",
        };
        verify_plan_zero_false_deadends(
            t, fdr, det_on, plan,
            "3a-1 zero false dead ends along split load/move/unload plan");

        // Mid-transaction state: fuel(l0)==0, fuel(l1)==1, c0 in v0 at l0, tx == tx_mv[0] (just paid fuel!):
        // MUST NOT be falsely pruned even though fuel(l0)==0!
        WorkingState mid_tx = make_state_by_names(
            t, {"(fuel l0 f0)", "(fuel l1 f1)", "(fuel l2 f0)", "(fuel l4 f0)",
                "(at v0 l0)", "(sp v0 s67)", "(sp v1 s2)", "(in c0 v0)", "(tx_mv l0)"});
        if (find_fact(t, "(fuel l3 f0)") >= 0) mid_tx.set(find_fact(t, "(fuel l3 f0)"));
        assert_alive_all_checks(fdr, det_on, mid_tx,
                                "3a-1 mid-tx state (fuel(l0)=0, tx=tx_mv[0]) must NOT be dead");

        // Mid-search local fuel exhaustion: tx==idle, fuel(l0)==0, c0 at l0 -> MUST prune via split loc_pot_idx!
        WorkingState dead_loc = make_state_by_names(
            t, {"(fuel l0 f0)", "(fuel l1 f3)", "(fuel l2 f3)", "(fuel l4 f3)",
                "(at v0 l0)", "(sp v0 s68)", "(sp v1 s2)", "(at c0 l0)", "(tx_idle)"});
        if (find_fact(t, "(fuel l3 f0)") >= 0) dead_loc.set(find_fact(t, "(fuel l3 f0)"));
        const auto pk_dloc = pack_state(fdr, dead_loc);
        (void)fuel; (void)at_v0; (void)sp_v0; (void)at_c; (void)in_v0; (void)tx_idle; (void)tx_mv;
        REQ(det_on.matches_static(pk_dloc.data()),
            "3a-1 must prune local fuel(l0)=0 with tx==idle via split-lock loc_pot_idx resolution");
        REQ(!det_off.matches_static(pk_dloc.data()),
            "3a-1 --no-v28-pot-flow must not build ds=70 split fleet");
    }

    // 3a-2. Unsolvable trapped cargo at l3 (AND inside stationary carrier v1 at l3!), goal l0:
    //       MUST be proven unsolvable at root!
    for (bool in_stat : {false, true}) {
        auto [t, fuel, at_v0, sp_v0, at_c, in_v0, tx_idle, tx_mv] =
            build_split_fleet(3, 0, in_stat, {4, 4, 4, 0, 4});
        (void)fuel; (void)at_v0; (void)sp_v0; (void)at_c; (void)in_v0; (void)tx_idle; (void)tx_mv;
        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(t, fdr, guard, true, true, true, true, true, true, true, true);
        const auto pk_root = pack_state(fdr, t.initial_state);
        REQ(det.matches_static(pk_root.data()),
            "3a-2 cargo trapped at 0-fuel l3 (or inside stationary v1) must be dead at root");
        REQ(det.eval_concrete_resource_lb(pk_root.data()) == -1,
            "3a-2 eval_concrete_resource_lb must return -1 at root");
    }

    std::cout << "[PASS] test_split_fleet_large_cap_and_stationary_leaf\n";
}

// ============================================================================
// 4. Heterogeneous Fleet-Fuel Flow Dual LP, Multi-Hop Safety & Zero Barrier
// ============================================================================
struct RingFleetHandles {
    Task task;
    std::vector<std::vector<int>> fuel;
    std::vector<std::vector<int>> at_v;
    std::vector<std::vector<int>> sp_v;
    std::vector<std::vector<int>> at_c;
    std::vector<std::vector<int>> in_c;
    std::vector<int> caps;
};

RingFleetHandles build_ring_fleet(int L,
                                  int max_f,
                                  const std::vector<int>& init_f,
                                  const std::vector<int>& car_init,
                                  const std::vector<int>& car_caps,
                                  const std::vector<int>& cargo_init,
                                  const std::vector<int>& cargo_goal,
                                  bool allow_donate) {
    RingFleetHandles h;
    h.caps = car_caps;
    Task& t = h.task;
    const int ncar = static_cast<int>(car_init.size());
    const int ncg = static_cast<int>(cargo_init.size());

    h.fuel.assign(static_cast<std::size_t>(L), std::vector<int>(static_cast<std::size_t>(max_f + 1)));
    for (int l = 0; l < L; ++l) {
        for (int f = 0; f <= max_f; ++f) {
            h.fuel[l][f] = add_fact(t, "(fuel l" + std::to_string(l) + " f" + std::to_string(f) + ")",
                                    f == init_f[static_cast<std::size_t>(l)]);
        }
    }
    h.at_v.assign(static_cast<std::size_t>(ncar), std::vector<int>(static_cast<std::size_t>(L)));
    h.sp_v.resize(static_cast<std::size_t>(ncar));
    for (int k = 0; k < ncar; ++k) {
        for (int l = 0; l < L; ++l) {
            h.at_v[k][l] = add_fact(t, "(at v" + std::to_string(k) + " l" + std::to_string(l) + ")",
                                    l == car_init[static_cast<std::size_t>(k)]);
        }
        const int cap = car_caps[static_cast<std::size_t>(k)];
        h.sp_v[k].resize(static_cast<std::size_t>(cap + 1));
        for (int s = 0; s <= cap; ++s) {
            h.sp_v[k][s] = add_fact(t, "(sp v" + std::to_string(k) + " s" + std::to_string(s) + ")",
                                    s == cap);
        }
    }
    h.at_c.assign(static_cast<std::size_t>(ncg), std::vector<int>(static_cast<std::size_t>(L)));
    h.in_c.assign(static_cast<std::size_t>(ncg), std::vector<int>(static_cast<std::size_t>(ncar)));
    for (int c = 0; c < ncg; ++c) {
        for (int l = 0; l < L; ++l) {
            h.at_c[c][l] = add_fact(t, "(at c" + std::to_string(c) + " l" + std::to_string(l) + ")",
                                    l == cargo_init[static_cast<std::size_t>(c)]);
        }
        for (int k = 0; k < ncar; ++k) {
            h.in_c[c][k] = add_fact(t, "(in c" + std::to_string(c) + " v" + std::to_string(k) + ")",
                                    false);
        }
    }

    // Ring edges l <-> (l+1)%L
    for (int k = 0; k < ncar; ++k) {
        for (int l = 0; l < L; ++l) {
            for (int nb : {(l + 1) % L, (l + L - 1) % L}) {
                for (int f = 1; f <= max_f; ++f) {
                    add_op(t,
                           "mv_v" + std::to_string(k) + "_" + std::to_string(l) + "_" +
                               std::to_string(nb) + "_f" + std::to_string(f),
                           {h.at_v[k][l], h.fuel[l][f]}, {h.at_v[k][nb], h.fuel[l][f - 1]},
                           {h.at_v[k][l], h.fuel[l][f]});
                }
            }
        }
        const int cap = car_caps[static_cast<std::size_t>(k)];
        for (int c = 0; c < ncg; ++c) {
            for (int l = 0; l < L; ++l) {
                for (int s = 1; s <= cap; ++s) {
                    add_op(t,
                           "ld_c" + std::to_string(c) + "_v" + std::to_string(k) + "_l" +
                               std::to_string(l) + "_s" + std::to_string(s),
                           {h.at_v[k][l], h.at_c[c][l], h.sp_v[k][s]},
                           {h.in_c[c][k], h.sp_v[k][s - 1]}, {h.at_c[c][l], h.sp_v[k][s]});
                    add_op(t,
                           "un_c" + std::to_string(c) + "_v" + std::to_string(k) + "_l" +
                               std::to_string(l) + "_s" + std::to_string(s - 1),
                           {h.at_v[k][l], h.in_c[c][k], h.sp_v[k][s - 1]},
                           {h.at_c[c][l], h.sp_v[k][s]}, {h.in_c[c][k], h.sp_v[k][s - 1]});
                }
            }
        }
    }
    if (allow_donate) {
        // Donate from any l1 (f >= 2, rem >= 1) to any l2 (f < max_f)
        for (int l1 = 0; l1 < L; ++l1) {
            for (int l2 = 0; l2 < L; ++l2) {
                if (l1 == l2) continue;
                for (int f1 = 2; f1 <= max_f; ++f1) {
                    for (int f2 = 0; f2 < max_f; ++f2) {
                        add_op(t,
                               "don_" + std::to_string(l1) + "_" + std::to_string(l2) + "_" +
                                   std::to_string(f1) + "_" + std::to_string(f2),
                               {h.fuel[l1][f1], h.fuel[l2][f2]},
                               {h.fuel[l1][f1 - 1], h.fuel[l2][f2 + 1]},
                               {h.fuel[l1][f1], h.fuel[l2][f2]});
                    }
                }
            }
        }
    }
    for (int c = 0; c < ncg; ++c) {
        t.goal_pos.push_back(h.at_c[c][cargo_goal[static_cast<std::size_t>(c)]]);
    }
    return h;
}

void test_heterogeneous_fleet_fuel_flow_dual_and_zero_barrier() {
    ResourceGuard guard(10.0, fixture_memory_mb(2048));

    // 4a. Heterogeneous 6-node ring (v0 cap=3 at l0, v1 cap=1 at l3), 3 cargos at l3 -> l0.
    //     Classic ceil(sum_cdist / K_max) = ceil(9 / 3) = 3.
    //     True coupled optimum = 6 (v0 drives 3 empty steps 0->1->2->3, loads 3 cargos, drives 3->2->1->0!).
    {
        auto h = build_ring_fleet(6, 5, {5, 1, 1, 0, 1, 1}, {0, 3}, {3, 1}, {3, 3, 3}, {0, 0, 0},
                                  true);
        H2Result h2 = run_h2_pruning(h.task, guard);
        FDREncoder fdr(h.task, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det_off(h.task, fdr, guard, true, true, true, true, true, true,
                                         true, false);
        PotentialDeadEndDetector det_on(h.task, fdr, guard, true, true, true, true, true, true,
                                        true, true);

        const auto pk_root = pack_state(fdr, h.task.initial_state);
        const int lb_off = det_off.eval_concrete_resource_lb(pk_root.data());
        const int lb_on = det_on.eval_concrete_resource_lb(pk_root.data());
        REQ(lb_off <= 4, "4a legacy v0.27 LB should be loose (<= 4)");
        REQ(lb_on >= 6, "4a v0.28 dual-bank coupled flow LP must tighten LB to >= 6!");

        // Solvable plan USING multi-hop re-donation l0(5->4)->l1(1->2)->l3(0->1) + v0 empty positioning!
        // Specifically: don l0->l1 (l0:4,l1:2), don l1->l3 (l1:1,l3:1), don l0->l2 (l0:3,l2:2),
        // then v0 moves 0->1->2->3, loads all 3 cargos, moves 3->2->1->0, unloads all 3!
        // Note: l1 received 1 then donated 1 (multi-hop re-donation A->B->C!).
        const std::vector<std::string> plan = {
            "don_0_1_5_1",
            "don_1_3_2_0",
            "don_0_2_4_1",
            "mv_v0_0_1_f3", "mv_v0_1_2_f1", "mv_v0_2_3_f2",
            "ld_c0_v0_l3_s3", "ld_c1_v0_l3_s2", "ld_c2_v0_l3_s1",
            "mv_v0_3_2_f1", "mv_v0_2_1_f1", "mv_v0_1_0_f0", // wait: l1 has f=0! Let's donate 1 more to l1!
        };
        (void)plan;
        const std::vector<std::string> valid_plan = {
            "don_0_1_5_1",
            "don_1_3_2_0",
            "don_0_2_4_1",
            "don_0_1_3_1",
            "mv_v0_0_1_f2", "mv_v0_1_2_f2", "mv_v0_2_3_f2",
            "ld_c0_v0_l3_s3", "ld_c1_v0_l3_s2", "ld_c2_v0_l3_s1",
            "mv_v0_3_2_f1", "mv_v0_2_1_f1", "mv_v0_1_0_f1",
            "un_c0_v0_l0_s0", "un_c1_v0_l0_s1", "un_c2_v0_l0_s2",
        };
        verify_plan_zero_false_deadends(
            h.task, fdr, det_on, valid_plan,
            "4a zero false dead ends along solvable multi-hop re-donation + empty-reposition plan");

        // Unsolvable state: total fuel = 5 (< certified dual flow LB 6, yet > legacy lb_dist 3!)
        WorkingState dead_ws = make_state_by_names(
            h.task, {"(fuel l0 f1)", "(fuel l1 f1)", "(fuel l2 f1)", "(fuel l3 f1)",
                     "(fuel l4 f1)", "(fuel l5 f0)", "(at v0 l0)", "(at v1 l3)",
                     "(sp v0 s3)", "(sp v1 s1)", "(at c0 l3)", "(at c1 l3)", "(at c2 l3)"});
        const auto pk_dead = pack_state(fdr, dead_ws);
        REQ(det_on.matches_static(pk_dead.data()),
            "4a v0.28 dual-bank LP must statically prune total_fuel=5 < 6");
        REQ(det_on.eval_concrete_resource_lb(pk_dead.data()) == -1,
            "4a v0.28 eval_concrete_resource_lb must return -1 on fuel=5 < 6");
        REQ(!det_off.matches_static(pk_dead.data()),
            "4a legacy v0.27 cannot prune fuel=5 (> ceil(9/3)=3)");

        // 4c. Capacity-aware Q_RES onboard weight: loading c0 onto cap=3 v0 at l3 must yield
        //     strictly smaller out_frac_lb than loading c0 onto cap=1 v1 at l3, and BOTH < unloaded!
        auto make_load_ws = [&](int mode) {
            // mode 0: unloaded; mode 1: onboard v1 (cap=1); mode 2: onboard v0 (cap=3)
            std::vector<std::string> nms = {
                "(fuel l0 f2)", "(fuel l1 f2)", "(fuel l2 f2)",
                "(fuel l3 f2)", "(fuel l4 f2)", "(fuel l5 f2)",
                "(at v0 l3)", "(at v1 l3)",
                mode == 2 ? "(sp v0 s2)" : "(sp v0 s3)",
                mode == 1 ? "(sp v1 s0)" : "(sp v1 s1)",
                mode == 0 ? "(at c0 l3)" : (mode == 1 ? "(in c0 v1)" : "(in c0 v0)"),
                "(at c1 l3)", "(at c2 l3)"};
            return make_state_by_names(h.task, nms);
        };
        double f_unl = 0.0, f_small = 0.0, f_big = 0.0;
        int sl = 0;
        REQ(det_on.eval_concrete_resource_lb(pack_state(fdr, make_load_ws(0)).data(), &sl,
                                             &f_unl) >= 0,
            "4c unloaded state must be alive");
        REQ(det_on.eval_concrete_resource_lb(pack_state(fdr, make_load_ws(1)).data(), &sl,
                                             &f_small) >= 0,
            "4c cap=1 loaded state must be alive");
        REQ(det_on.eval_concrete_resource_lb(pack_state(fdr, make_load_ws(2)).data(), &sl,
                                             &f_big) >= 0,
            "4c cap=3 loaded state must be alive");
        REQ(f_big < f_small - 1e-6 && f_small < f_unl - 1e-6,
            "4c Q_RES out_frac_lb must strictly prefer cap=3 load < cap=1 load < unloaded");
    }

    // 4b. Zero-Fuel Separating Barrier Cutset:
    //     6-node ring, 1 vehicle (cap=2 at l1), 3 cargos at l1 -> l4 (need ceil(3/2)=2 crossings of Z={0,3}!).
    //     Unsolvable state: fuel={0, 3, 1, 0, 1, 1} -> avail_ext = min(3-1, 3-2)=1 < need_Z=2!
    //     Solvable state:   fuel={0, 5, 2, 0, 2, 2} -> avail_ext >= 2, valid plan exists!
    {
        auto h = build_ring_fleet(6, 5, {0, 5, 2, 0, 2, 2}, {1}, {2}, {1, 1, 1}, {4, 4, 4}, true);
        H2Result h2 = run_h2_pruning(h.task, guard);
        FDREncoder fdr(h.task, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(h.task, fdr, guard, true, true, true, true, true, true, true,
                                     true);

        // Solvable plan across the initial zero-fuel barrier {0, 3}:
        // donate 2 from l1 (5->3) to l3 (0->2), donate 1 from l1 (3->2) to l2 (2->3),
        // carry c0,c1 via 1->2->3->4, unload, return 4->3->2->1, carry c2 via 1->2->3->4, unload!
        const std::vector<std::string> plan = {
            "don_1_3_5_0", "don_1_3_4_1", "don_1_2_3_2", "don_4_3_2_2",
            "ld_c0_v0_l1_s2", "ld_c1_v0_l1_s1",
            "mv_v0_1_2_f2", "mv_v0_2_3_f3", "mv_v0_3_4_f3",
            "un_c0_v0_l4_s0", "un_c1_v0_l4_s1",
            "mv_v0_4_3_f1", "mv_v0_3_2_f2", "mv_v0_2_1_f2",
            "ld_c2_v0_l1_s2",
            "mv_v0_1_2_f1", "mv_v0_2_3_f1", "mv_v0_3_4_f1",
            "un_c2_v0_l4_s1",
        };
        verify_plan_zero_false_deadends(
            h.task, fdr, det, plan,
            "4b zero false dead ends on solvable zero-barrier crossing plan");

        // Unsolvable barrier state: fuel={0, 3, 1, 0, 1, 1} (total fuel=6, wait: let's set fuel={0,3,1,0,1,1})
        // Z = {0, 3}, cross_cargos = 3, min_z_deps = ceil(3/2) = 2,
        // avail_ext: l1 has f=3, req=2 -> min(3-1, 3-2) = 1; l2,l4,l5 have f=1=r -> 0!
        // Total avail_ext = 1 < need_Z = 2 -> PROVABLY DEAD END!
        WorkingState dead_b = make_state_by_names(
            h.task, {"(fuel l0 f0)", "(fuel l1 f3)", "(fuel l2 f1)", "(fuel l3 f0)",
                     "(fuel l4 f1)", "(fuel l5 f1)", "(at v0 l1)", "(sp v0 s2)",
                     "(at c0 l1)", "(at c1 l1)", "(at c2 l1)"});
        const auto pk_db = pack_state(fdr, dead_b);
        REQ(det.matches_static(pk_db.data()),
            "4b zero-fuel separating barrier (need_Z=2 > avail_ext=1) must prune statically");
    }

    std::cout << "[PASS] test_heterogeneous_fleet_fuel_flow_dual_and_zero_barrier\n";
}

// ============================================================================
// 5. Generalized Multi-Var Deadlines (|S|=2 Split Clock+Lock, trucks/p07 pattern)
// ============================================================================
void test_multi_var_deadlines_and_tier2_guard() {
    ResourceGuard guard(10.0, fixture_memory_mb(2048));

    Task t;
    // Clock t0 -> t1 -> t2 -> t3 -> t4 (height 4..0) split through Binary lock tx_drv (nv=0,
    // exact trucks/p07 0-sep split encoding: drv_s1 sets tx_drv & advances clk; drv_s2 clears tx_drv & moves!)
    std::vector<int> clk(5);
    for (int i = 0; i < 5; ++i) {
        clk[i] = add_fact(t, "(time t" + std::to_string(i) + ")", i == 0);
    }
    const int tx_drv = add_fact(t, "(tx_drv)", false);
    const int at0 = add_fact(t, "(at p0)", true);
    const int at1 = add_fact(t, "(at p1)", false);
    const int at2 = add_fact(t, "(at p2)", false);
    const int deliv = add_fact(t, "(deliv)", false);

    // Split drive: s1 advances clock t_i -> t_{i+1} and adds tx_drv (neg_pre: !tx_drv);
    // s2 moves on a 3-node triangle (p0-p1-p2) & deletes tx_drv!
    for (int i = 0; i < 4; ++i) {
        add_op(t, "drv_s1_" + std::to_string(i), {clk[i]}, {clk[i + 1], tx_drv}, {clk[i]},
               {tx_drv});
    }
    const int ats[3] = {at0, at1, at2};
    for (int u = 0; u < 3; ++u) {
        for (int v = 0; v < 3; ++v) {
            if (u == v) continue;
            add_op(t, "drv_s2_" + std::to_string(u) + std::to_string(v), {ats[u], tx_drv},
                   {ats[v]}, {ats[u], tx_drv});
        }
    }
    // Deliver ONLY allowed at t0, t1, or t2 (deadline: min_post_phi >= 2!)
    for (int i = 0; i <= 2; ++i) {
        add_op(t, "deliver_t" + std::to_string(i), {at1, clk[i]}, {deliv}, {}, {tx_drv});
    }
    t.goal_pos = {deliv};

    H2Result h2 = run_h2_pruning(t, guard);
    FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
    PotentialDeadEndDetector det_off(t, fdr, guard, true, true, true, true, true, true, true,
                                     false);
    PotentialDeadEndDetector det_on(t, fdr, guard, true, true, true, true, true, true, true, true);

    REQ(det_on.is_active(), "5 multi-var split clock+lock potential must activate");
    REQ(det_on.num_potentials() == 1ULL,
        "5 dominated single-var clock pot & bogus lock local pot must be suppressed (only P0)");
    REQ(det_off.num_potentials() > 1ULL,
        "5 legacy v0.27 creates redundant single-var clock pot + bogus lock local pot");

    // Solvable plan within deadline (t0 -> t1 -> deliver at t1)
    verify_plan_zero_false_deadends(t, fdr, det_on, {"drv_s1_0", "drv_s2_01", "deliver_t1"},
                                    "5 zero false dead ends on valid pre-deadline plan");

    // Past-deadline state: clk == t3 (phi == 1 < min_post_phi == 2) -> MUST prune at Tier-0 fast!
    WorkingState past_dl = make_state_by_names(t, {"(time t3)", "(at p1)"});
    const auto pk_past = pack_state(fdr, past_dl);
    REQ(det_on.matches_fast(pk_past.data()),
        "5 multi-var (|S|=2) deadline must prune past-deadline state at Tier-0 matches_fast");
    REQ(det_on.matches_static(pk_past.data()),
        "5 multi-var (|S|=2) deadline must prune past-deadline state at matches_static");

    std::cout << "[PASS] test_multi_var_deadlines_and_tier2_guard\n";
}

// ============================================================================
// Suite 6: Adversarial Soundness Regressions for Split-Lock Local Consumption
//   6a. Carrier-touching lock setter MUST NOT be double-counted in loc_min_out_pot
//   6b. Offsetting fuel rebate on lock consumer MUST compute net_dec = direct_dec + sdec
// ============================================================================
void test_split_lock_local_consumption_soundness() {
    ResourceGuard guard(10.0, fixture_memory_mb(2048));

    // 6a: op1 moves c1 (l0->l1), sets tx: idle->L1 (+1), fuel(l0): -2.
    //     op2 moves c2 (l0->l1), resets tx: L1->idle (-1).
    //     Total fuel(l0)=2 is genuinely solvable for 2 cap-1 cargos (load c1, load c2, op1, op2, unload both)!
    {
        Task t;
        int f0[3], f1[3];
        for (int i = 0; i <= 2; ++i) {
            f0[i] = add_fact(t, "(fuel l0 f" + std::to_string(i) + ")");
            f1[i] = add_fact(t, "(fuel l1 f" + std::to_string(i) + ")");
        }
        const int tx_idle = add_fact(t, "(tx idle)");
        const int tx_l1 = add_fact(t, "(tx l1)");
        const int tx_l2 = add_fact(t, "(tx l2)");
        const int c1_0 = add_fact(t, "(at c1 l0)"), c1_1 = add_fact(t, "(at c1 l1)");
        const int c2_0 = add_fact(t, "(at c2 l0)"), c2_1 = add_fact(t, "(at c2 l1)");
        const int s1_0 = add_fact(t, "(sp c1 s0)"), s1_1 = add_fact(t, "(sp c1 s1)");
        const int s2_0 = add_fact(t, "(sp c2 s0)"), s2_1 = add_fact(t, "(sp c2 s1)");
        const int p1_0 = add_fact(t, "(at p1 l0)"), p1_1 = add_fact(t, "(at p1 l1)"),
                  p1_c1 = add_fact(t, "(in p1 c1)"), p1_c2 = add_fact(t, "(in p1 c2)");
        const int p2_0 = add_fact(t, "(at p2 l0)"), p2_1 = add_fact(t, "(at p2 l1)"),
                  p2_c1 = add_fact(t, "(in p2 c1)"), p2_c2 = add_fact(t, "(in p2 c2)");

        t.num_base_facts = t.num_facts;
        t.initial_state = WorkingState(t.num_facts);
        for (int f : {f0[2], f1[0], tx_idle, c1_0, c2_0, s1_1, s2_1, p1_0, p2_0}) {
            t.initial_state.set(f);
        }
        t.goal_pos = {p1_1, p2_1};

        // Load/unload for (p1,p2) x (c1,c2) x (l0,l1)
        const int p_at[2][2] = {{p1_0, p1_1}, {p2_0, p2_1}};
        const int p_in[2][2] = {{p1_c1, p1_c2}, {p2_c1, p2_c2}};
        const int c_at[2][2] = {{c1_0, c1_1}, {c2_0, c2_1}};
        const int c_sp[2][2] = {{s1_0, s1_1}, {s2_0, s2_1}};
        for (int pi = 0; pi < 2; ++pi) {
            for (int ci = 0; ci < 2; ++ci) {
                for (int li = 0; li < 2; ++li) {
                    add_op(t, "load_p" + std::to_string(pi) + "_c" + std::to_string(ci) + "_l" + std::to_string(li),
                           {p_at[pi][li], c_at[ci][li], c_sp[ci][1], tx_idle},
                           {p_in[pi][ci], c_sp[ci][0]}, {p_at[pi][li], c_sp[ci][1]});
                    add_op(t, "unload_p" + std::to_string(pi) + "_c" + std::to_string(ci) + "_l" + std::to_string(li),
                           {p_in[pi][ci], c_at[ci][li], c_sp[ci][0], tx_idle},
                           {p_at[pi][li], c_sp[ci][1]}, {p_in[pi][ci], c_sp[ci][0]});
                }
            }
        }
        // op1: moves c1 l0->l1, tx: idle->l1 (+1), fuel(l0): 2->0 (-2)
        add_op(t, "op1", {c1_0, tx_idle, f0[2]}, {c1_1, tx_l1, f0[0]}, {c1_0, tx_idle, f0[2]});
        // op1b: moves c1 l1->l0, tx: idle->l2 (+1), fuel(l1): 2->0 (-2)
        add_op(t, "op1b", {c1_1, tx_idle, f1[2]}, {c1_0, tx_l2, f1[0]}, {c1_1, tx_idle, f1[2]});
        // op2: moves c2 l0->l1, tx: l1->idle (-1)
        add_op(t, "op2", {c2_0, tx_l1}, {c2_1, tx_idle}, {c2_0, tx_l1});
        // op2b: moves c2 l1->l0, tx: l2->idle (-1)
        add_op(t, "op2b", {c2_1, tx_l2}, {c2_0, tx_idle}, {c2_1, tx_l2});

        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(t, fdr, guard, true, true, true, true, true, true, true, true);
        verify_plan_zero_false_deadends(
            t, fdr, det,
            {"load_p0_c0_l0", "load_p1_c1_l0", "op1", "op2", "unload_p0_c0_l1", "unload_p1_c1_l1"},
            "6a carrier-touching lock setter must NEVER trigger false dead end");
    }

    // 6b: prime (carrier-disjoint): fuel(l0): -2, tx: idle->L2 (+2).
    //     drive_rebate: moves c1 l0->l1, tx: L2->idle (-2), fuel(l0): +1 (net cost = 1!).
    //     With fuel(l0)=3 and 2 cap-1 cargos (plus return with fuel(l1)=1), net fuel needed = 2 + 1 = 3 <= 4!
    {
        Task t;
        int f0[5], f1[3];
        for (int i = 0; i <= 4; ++i) f0[i] = add_fact(t, "(fuel l0 f" + std::to_string(i) + ")");
        for (int i = 0; i <= 2; ++i) f1[i] = add_fact(t, "(fuel l1 f" + std::to_string(i) + ")");
        const int tx_idle = add_fact(t, "(tx idle)");
        const int tx_l1 = add_fact(t, "(tx l1)");
        const int tx_l2 = add_fact(t, "(tx l2)");
        const int c1_0 = add_fact(t, "(at c1 l0)"), c1_1 = add_fact(t, "(at c1 l1)");
        const int c2_0 = add_fact(t, "(at c2 l0)"), c2_1 = add_fact(t, "(at c2 l1)");
        const int s1_0 = add_fact(t, "(sp c1 s0)"), s1_1 = add_fact(t, "(sp c1 s1)");
        const int s2_0 = add_fact(t, "(sp c2 s0)"), s2_1 = add_fact(t, "(sp c2 s1)");
        const int p1_0 = add_fact(t, "(at p1 l0)"), p1_1 = add_fact(t, "(at p1 l1)"),
                  p1_c1 = add_fact(t, "(in p1 c1)"), p1_c2 = add_fact(t, "(in p1 c2)");
        const int p2_0 = add_fact(t, "(at p2 l0)"), p2_1 = add_fact(t, "(at p2 l1)"),
                  p2_c1 = add_fact(t, "(in p2 c1)"), p2_c2 = add_fact(t, "(in p2 c2)");

        t.num_base_facts = t.num_facts;
        t.initial_state = WorkingState(t.num_facts);
        for (int f : {f0[3], f1[0], tx_idle, c1_0, c2_0, s1_1, s2_1, p1_0, p2_0}) {
            t.initial_state.set(f);
        }
        t.goal_pos = {p1_1, p2_1};

        const int p_at[2][2] = {{p1_0, p1_1}, {p2_0, p2_1}};
        const int p_in[2][2] = {{p1_c1, p1_c2}, {p2_c1, p2_c2}};
        const int c_at[2][2] = {{c1_0, c1_1}, {c2_0, c2_1}};
        const int c_sp[2][2] = {{s1_0, s1_1}, {s2_0, s2_1}};
        for (int pi = 0; pi < 2; ++pi) {
            for (int ci = 0; ci < 2; ++ci) {
                for (int li = 0; li < 2; ++li) {
                    add_op(t, "load_p" + std::to_string(pi) + "_c" + std::to_string(ci) + "_l" + std::to_string(li),
                           {p_at[pi][li], c_at[ci][li], c_sp[ci][1], tx_idle},
                           {p_in[pi][ci], c_sp[ci][0]}, {p_at[pi][li], c_sp[ci][1]});
                    add_op(t, "unload_p" + std::to_string(pi) + "_c" + std::to_string(ci) + "_l" + std::to_string(li),
                           {p_in[pi][ci], c_at[ci][li], c_sp[ci][0], tx_idle},
                           {p_at[pi][li], c_sp[ci][1]}, {p_in[pi][ci], c_sp[ci][0]});
                }
            }
        }
        // Fuel chain step helpers (so fuel(l0) is a Path 0..4 and tx is a Path 0..2)
        for (int fv = 2; fv <= 4; ++fv) {
            add_op(t, "prime_" + std::to_string(fv), {tx_idle, f0[fv]}, {tx_l2, f0[fv - 2]},
                   {tx_idle, f0[fv]});
        }
        add_op(t, "tx_step_up", {tx_idle, f0[1]}, {tx_l1, f0[0]}, {tx_idle, f0[1]});
        add_op(t, "tx_step_dn", {tx_l1, f0[0]}, {tx_idle, f0[1]}, {tx_l1, f0[0]});
        add_op(t, "tx_step_21", {tx_l2, f0[0]}, {tx_l1, f0[1]}, {tx_l2, f0[0]});
        for (int ci = 0; ci < 2; ++ci) {
            for (int fv = 0; fv <= 3; ++fv) {
                add_op(t, "drive_rebate_c" + std::to_string(ci) + "_f" + std::to_string(fv),
                       {c_at[ci][0], tx_l2, f0[fv]},
                       {c_at[ci][1], tx_idle, f0[fv + 1]},
                       {c_at[ci][0], tx_l2, f0[fv]});
            }
            for (int fv = 1; fv <= 2; ++fv) {
                add_op(t, "drive_back_c" + std::to_string(ci) + "_f" + std::to_string(fv),
                       {c_at[ci][1], tx_idle, f1[fv]},
                       {c_at[ci][0], tx_idle, f1[fv - 1]},
                       {c_at[ci][1], f1[fv]});
            }
        }
        // Donate 1 unit (requires >= 2)
        for (int a = 2; a <= 4; ++a) {
            for (int b = 0; b <= 1; ++b) {
                add_op(t, "donate_01_" + std::to_string(a) + "_" + std::to_string(b),
                       {tx_idle, f0[a], f1[b]}, {f0[a - 1], f1[b + 1]}, {f0[a], f1[b]});
            }
        }

        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(t, fdr, guard, true, true, true, true, true, true, true, true);
        verify_plan_zero_false_deadends(
            t, fdr, det,
            {"load_p0_c0_l0", "load_p1_c1_l0", "prime_3", "drive_rebate_c0_f1",
             "prime_2", "drive_rebate_c1_f0", "unload_p0_c0_l1", "unload_p1_c1_l1"},
            "6b offsetting rebate on lock consumer must NEVER trigger false dead end");
    }

    std::cout << "[PASS] test_split_lock_local_consumption_soundness\n";
}

} // namespace

int main() {
    test_star_and_sub01_split_tx_conservation();
    test_ce_partitioned_conservation_and_conversions();
    test_split_fleet_large_cap_and_stationary_leaf();
    test_heterogeneous_fleet_fuel_flow_dual_and_zero_barrier();
    test_multi_var_deadlines_and_tier2_guard();
    test_split_lock_local_consumption_soundness();
    std::cout << "ALL v0.28 Pillar 3 (pot-flow) unit tests PASSED!\n";
    return 0;
}
