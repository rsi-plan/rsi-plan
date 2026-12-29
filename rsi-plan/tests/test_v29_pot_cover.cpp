#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "grounder.hpp"
#include "h2_mutexes.hpp"
#include "parser.hpp"
#include "potential_deadends.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "task.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <unordered_map>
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

std::vector<std::uint64_t> pack_state(const FDREncoder& fdr, const WorkingState& s) {
    std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(s, pk.data());
    return pk;
}

WorkingState apply_op_exact(const Task& t, const WorkingState& s, int op_id) {
    REQ(op_id >= 0 && static_cast<std::size_t>(op_id) < t.operators.size(),
        "apply_op_exact: op_id out of range");
    const auto& op = t.operators[static_cast<std::size_t>(op_id)];
    for (int f : op.pos_pre) {
        REQ(s.test(f), "apply_op_exact: pos_pre unsatisfied");
    }
    for (int f : op.neg_pre) {
        REQ(!s.test(f), "apply_op_exact: neg_pre violated");
    }
    WorkingState ns = s;
    std::vector<int> dels = op.del_effects;
    std::vector<int> adds = op.add_effects;
    for (const auto& ce : op.cond_effects) {
        bool ok = true;
        for (int f : ce.pos_cond) {
            if (!s.test(f)) {
                ok = false;
                break;
            }
        }
        if (ok) {
            for (int f : ce.neg_cond) {
                if (s.test(f)) {
                    ok = false;
                    break;
                }
            }
        }
        if (ok) {
            dels.insert(dels.end(), ce.dels.begin(), ce.dels.end());
            adds.insert(adds.end(), ce.adds.begin(), ce.adds.end());
        }
    }
    for (int f : dels) ns.clear(f);
    for (int f : adds) ns.set(f);
    return ns;
}

int find_op(const Task& t, const std::string& name) {
    for (std::size_t i = 0; i < t.operators.size(); ++i) {
        if (t.op_name(static_cast<int>(i)) == name) return static_cast<int>(i);
    }
    return -1;
}

bool simulate_plan_on_task(const Task& t, const std::vector<std::string>& plan) {
    std::unordered_map<std::string, int> by_name;
    by_name.reserve(t.operators.size() * 2ULL + 8ULL);
    for (std::size_t i = 0; i < t.operators.size(); ++i) {
        by_name.emplace(t.op_name(static_cast<int>(i)), static_cast<int>(i));
    }
    WorkingState s = t.initial_state;
    for (const std::string& step : plan) {
        auto it = by_name.find(step);
        if (it == by_name.end()) return false;
        const auto& op = t.operators[static_cast<std::size_t>(it->second)];
        for (int f : op.pos_pre) {
            if (!s.test(f)) return false;
        }
        for (int f : op.neg_pre) {
            if (s.test(f)) return false;
        }
        s = apply_op_exact(t, s, it->second);
    }
    for (int g : t.goal_pos) {
        if (!s.test(g)) return false;
    }
    for (int g : t.goal_neg) {
        if (s.test(g)) return false;
    }
    return true;
}

std::string obj_list(const std::string& prefix, int n) {
    std::string out;
    for (int i = 0; i < n; ++i) {
        out += prefix + std::to_string(i) + " ";
    }
    return out;
}

// ============================================================================
// 1. Pillar 3A: Resettable-Lock Conjunctive Set-Cover Barrier & Cover Landmarks
// ============================================================================
void test_3a_resettable_lock_cover_soundness_and_multi_reset() {
    auto build_lock_task = [](bool one_shot_resets) -> Task {
        Task t;
        // R = 2 robots (r0, r1), 5 locations (l0..l4) on a line l0-l1-l2-l3-l4.
        // Guarded bits g0..g4:
        //   l0 covers {g0, g1}, l1 covers {g2, g3}, l2 covers {g1, g4},
        //   l3 covers {g0},     l4 covers {g4}.
        // Config c0 requires {g0, g1, g2, g3} -> unique 2-cover {l0, l1}.
        // Config c1 requires {g1, g2, g3, g4} -> unique 2-cover {l1, l2}.
        int at[2][5];
        for (int r = 0; r < 2; ++r) {
            for (int l = 0; l < 5; ++l) {
                const bool init = (r == 0 && l == 3) || (r == 1 && l == 4);
                at[r][l] = add_fact(t, "(at r" + std::to_string(r) + " l" + std::to_string(l) + ")",
                                    init);
            }
        }
        int stopped[2];
        for (int r = 0; r < 2; ++r) {
            stopped[r] = add_fact(t, "(stopped r" + std::to_string(r) + ")", false);
        }
        int g[5];
        for (int i = 0; i < 5; ++i) {
            g[i] = add_fact(t, "(guarded g" + std::to_string(i) + ")", false);
        }
        const int done0 = add_fact(t, "(done c0)", false);
        const int done1 = add_fact(t, "(done c1)", false);
        const int tx_idle = add_fact(t, "(tx-idle)", true); // constant guard in all lock ops!
        t.goal_pos = {done0, done1};

        // Line moves (only when not stopped)
        for (int r = 0; r < 2; ++r) {
            for (int l = 0; l < 5; ++l) {
                for (int nl : {l - 1, l + 1}) {
                    if (nl < 0 || nl >= 5) continue;
                    add_op(t,
                           "move r" + std::to_string(r) + " l" + std::to_string(l) + " l" +
                               std::to_string(nl),
                           {at[r][l]}, {at[r][nl]}, {at[r][l]}, {stopped[r]});
                }
            }
        }

        // Lock actions (stop-and-guard)
        const std::vector<std::vector<int>> loc_cov = {
            {g[0], g[1]}, {g[2], g[3]}, {g[1], g[4]}, {g[0]}, {g[4]}};
        for (int r = 0; r < 2; ++r) {
            for (int l = 0; l < 5; ++l) {
                std::vector<int> adds = {stopped[r]};
                for (int gf : loc_cov[static_cast<std::size_t>(l)]) adds.push_back(gf);
                add_op(t, "stop r" + std::to_string(r) + " l" + std::to_string(l),
                       {at[r][l], tx_idle}, adds, {}, {stopped[r]});
            }
        }

        // Reset actions: verify-c0 and verify-c1
        std::vector<int> all_dels = {stopped[0], stopped[1], g[0], g[1], g[2], g[3], g[4]};
        add_op(t, "verify-c0", {g[0], g[1], g[2], g[3]}, {done0}, all_dels,
               one_shot_resets ? std::vector<int>{done0} : std::vector<int>{});
        add_op(t, "verify-c1", {g[1], g[2], g[3], g[4]}, {done1}, all_dels,
               one_shot_resets ? std::vector<int>{done1} : std::vector<int>{});
        return t;
    };

    // 1a. Reusable reset barriers (like recharging-robots where verify-c0 can fire again!)
    {
        Task t = build_lock_task(/*one_shot_resets=*/false);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(1024));
        H2Result h2 = run_h2_pruning(t, guard, 2.0, true, true, true, true, true, true, true, true,
                                     true);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);

        PotentialDeadEndDetector det_off(t, fdr, guard, true, true, true, true, true, true, true,
                                         true, /*enable_v29=*/false);
        REQ(!det_off.has_resettable_lock_cover(), "enable_v29=false must disable lock cover");
        REQ(det_off.cover_disjunctive_landmarks().empty(),
            "enable_v29=false must not emit cover landmarks");

        PotentialDeadEndDetector det(t, fdr, guard, true, true, true, true, true, true, true, true,
                                     /*enable_v29=*/true);
        REQ(det.is_active(), "detector must be active");
        REQ(det.has_resettable_lock_cover(), "must detect resettable-lock pool");
        REQ(!det.cover_disjunctive_landmarks().empty(), "must extract cover disjunctive landmarks");
        for (const auto& lm : det.cover_disjunctive_landmarks()) {
            for (int f : lm) {
                REQ(t.fact_names[static_cast<std::size_t>(f)] != "(tx-idle)",
                    "cover landmarks must NEVER pick constant tx-idle guard");
            }
        }

        // Initial state must be solvable with positive cover-matching flb
        auto pk0 = pack_state(fdr, t.initial_state);
        REQ(!det.matches_static(pk0.data()), "initial state must NOT be a dead end");
        int sl0 = 0;
        double flb0 = 0.0;
        const int lb0 = det.eval_concrete_resource_lb(pk0.data(), &sl0, &flb0);
        REQ(lb0 == 6, "2 configs * (2 locks + 1 reset) => exact LB = 6");
        REQ(sl0 == 0, "tight slack = 0");
        REQ(flb0 > static_cast<double>(lb0), "cover-matching DTG distance must raise flb above lb");

        // Step-1 exact dead-end pruning: locking r0 at l3 ({g0}) leaves 1 free lock,
        // which CANNOT cover c0 ({g1,g2,g3}) nor c1 ({g1,g2,g3,g4}) -> instant dead end!
        const int op_bad = find_op(t, "stop r0 l3");
        REQ(op_bad >= 0, "stop r0 l3 must exist");
        WorkingState s_bad = apply_op_exact(t, t.initial_state, op_bad);
        auto pk_bad = pack_state(fdr, s_bad);
        REQ(det.matches_static(pk_bad.data()), "locking r0 at l3 must be pruned on step 1");
        REQ(det.eval_concrete_resource_lb(pk_bad.data()) < 0,
            "eval_concrete_resource_lb must return -1 on dead lock commitment");

        // Also test matches_static_changed with only the modified vars!
        std::vector<int> chg;
        for (int v = 0; v < fdr.num_vars(); ++v) {
            if (fdr.read_var_packed(pk0.data(), v) != fdr.read_var_packed(pk_bad.data(), v)) {
                chg.push_back(v);
            }
        }
        REQ(det.matches_static_changed(pk_bad.data(), chg),
            "matches_static_changed must prune dead lock commitment via var_lock_pool_mask_");

        // Trace full valid plan: verify ZERO false dead ends at EVERY step and smooth flb!
        const std::vector<std::string> valid_plan = {
            "move r0 l3 l2", "move r0 l2 l1", "move r0 l1 l0",
            "move r1 l4 l3", "move r1 l3 l2", "move r1 l2 l1",
            "stop r0 l0", "stop r1 l1", "verify-c0",
            // Now done0 is TRUE, done1 is FALSE!
            // Multi-reset soundness test: lock r0 at l0 again (useless for c1, valid for c0!).
            // MUST NOT be pruned because r1 can lock at l1 -> fire verify-c0 -> unlock both!
            "stop r0 l0", "stop r1 l1", "verify-c0",
            // Now satisfy c1 cleanly: r0 moves l0->l1->l2, r1 stays at l1
            "move r0 l0 l1", "move r0 l1 l2",
            "stop r0 l2", "stop r1 l1", "verify-c1"
        };
        WorkingState cur = t.initial_state;
        double prev_flb = flb0;
        for (std::size_t step = 0; step < valid_plan.size(); ++step) {
            const int oi = find_op(t, valid_plan[step]);
            REQ(oi >= 0, "valid plan op must exist");
            cur = apply_op_exact(t, cur, oi);
            auto pk = pack_state(fdr, cur);
            REQ(!det.matches_static(pk.data()),
                "ZERO false dead ends along valid plan (including multi-reset detour!)");
            int sl = 0;
            double flb = 0.0;
            const int lb = det.eval_concrete_resource_lb(pk.data(), &sl, &flb);
            REQ(lb >= 0, "eval_concrete_resource_lb must NEVER return -1 on solvable state");
            if (step == 0) {
                // Moving r0 from l3->l2 moves 1 step closer to l0/l1/l2 -> flb must decrease!
                REQ(flb < prev_flb, "moving robot closer to cover hub must decrease flb");
            }
            prev_flb = flb;
        }
        for (int gf : t.goal_pos) REQ(cur.test(gf), "valid plan must reach all goals");
    }

    // 1b. One-shot resets: once done0 is true, verify-c0 is permanently blocked by (not (done c0))!
    //     Now locking r0 at l0 (valid only for blocked c0, NOT for c1) MUST be pruned!
    {
        Task t = build_lock_task(/*one_shot_resets=*/true);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(1024));
        H2Result h2 = run_h2_pruning(t, guard, 2.0, true, true, true, true, true, true, true, true,
                                     true);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(t, fdr, guard, true, true, true, true, true, true, true, true,
                                     /*enable_v29=*/true);
        REQ(det.has_resettable_lock_cover(), "one-shot reset pool must be detected");

        WorkingState cur = t.initial_state;
        for (const char* nm : {"move r0 l3 l2", "move r0 l2 l1", "move r0 l1 l0",
                               "move r1 l4 l3", "move r1 l3 l2", "move r1 l2 l1",
                               "stop r0 l0", "stop r1 l1", "verify-c0"}) {
            cur = apply_op_exact(t, cur, find_op(t, nm));
            auto pk = pack_state(fdr, cur);
            REQ(!det.matches_static(pk.data()), "prefix to done0 must be solvable");
        }
        // Now done0 is true and verify-c0 is permanently blocked -> stop r0 l0 is DEAD!
        WorkingState dead_after_c0 = apply_op_exact(t, cur, find_op(t, "stop r0 l0"));
        auto pk_dead = pack_state(fdr, dead_after_c0);
        REQ(det.matches_static(pk_dead.data()),
            "locking r0 at l0 after one-shot c0 is permanently blocked MUST be pruned");
    }
    std::cout << "[PASS] test_3a_resettable_lock_cover_soundness_and_multi_reset\n";
}

// ============================================================================
// 2. Pillar 3B-1 & 3B-2: Branch-Selective CE Sub-Potentials & Disjunctive
//    Precondition Landmarks (both Mode 0 direct goal & Mode 1 depleted pool)
// ============================================================================
void test_3b_branch_subpotentials_and_disj_pre_landmarks() {
    // Build a mini-settlers CE-partitioned resource conversion task:
    //   timber(0..6), wood(0..6), coal(0..6), iron(0..3)
    //   saw-wood:       timber -= 1, wood += 1
    //   burn-coal:      timber -= 1, coal += 1
    //   build-iw(p0/p1): wood -= 2, adds (has-iw p)
    //   make-iron(p0/p1): requires (has-iw p), coal -= 2, iron += 1
    //   build-rail:     requires iron >= 1, wood >= 1 -> iron -= 1, wood -= 1, adds (rail)
    //   build-house:    requires wood >= 1 -> wood -= 1, adds (house)
    //   build-tower:    requires (has-crane p) AND wood >= 1 -> adds (tower) [tests Mode 0!]
    //   build-crane(p0/p1): timber -= 1, adds (has-crane p)
    auto build_resource_task = [](int init_timber, int init_wood, int init_coal, int init_iron,
                                  bool with_tower_goal) -> Task {
        Task t;
        int tim[7], wood[7], coal[7], iron[4];
        int tim1[7], wood1[7], coal1[7], iron1[4];
        int al_t1 = add_fact(t, "(al-t 1)", init_timber >= 1);
        int al_w1 = add_fact(t, "(al-w 1)", init_wood >= 1);
        int al_w2 = add_fact(t, "(al-w 2)", init_wood >= 2);
        int al_c2 = add_fact(t, "(al-c 2)", init_coal >= 2);
        int al_i1 = add_fact(t, "(al-i 1)", init_iron >= 1);
        int al_c1 = add_fact(t, "(al-c 1)", init_coal >= 1);
        int al_t1_1 = add_fact(t, "(al-t1 1)", false);
        int al_w1_1 = add_fact(t, "(al-w1 1)", false);
        int al_c1_1 = add_fact(t, "(al-c1 1)", false);
        int al_i1_1 = add_fact(t, "(al-i1 1)", false);
        for (int i = 0; i <= 6; ++i) {
            tim[i] = add_fact(t, "(tim " + std::to_string(i) + ")", i == init_timber);
            wood[i] = add_fact(t, "(wood " + std::to_string(i) + ")", i == init_wood);
            coal[i] = add_fact(t, "(coal " + std::to_string(i) + ")", i == init_coal);
            tim1[i] = add_fact(t, "(tim1 " + std::to_string(i) + ")", i == 0);
            wood1[i] = add_fact(t, "(wood1 " + std::to_string(i) + ")", i == 0);
            coal1[i] = add_fact(t, "(coal1 " + std::to_string(i) + ")", i == 0);
        }
        for (int i = 0; i <= 3; ++i) {
            iron[i] = add_fact(t, "(iron " + std::to_string(i) + ")", i == init_iron);
            iron1[i] = add_fact(t, "(iron1 " + std::to_string(i) + ")", i == 0);
        }
        int has_iw[2] = {add_fact(t, "(has-iw p0)", false), add_fact(t, "(has-iw p1)", false)};
        int has_cr[2] = {add_fact(t, "(has-cr p0)", false), add_fact(t, "(has-cr p1)", false)};
        const int rail = add_fact(t, "(rail)", false);
        const int house = add_fact(t, "(house)", false);
        const int tower = add_fact(t, "(tower)", false);
        t.goal_pos = {rail, house};
        if (with_tower_goal) t.goal_pos.push_back(tower);

        auto ce_dec = [](const int* arr, int mx, int step, int al1, int al2) {
            std::vector<CondEffect> ces;
            for (int v = step; v <= mx; ++v) {
                std::vector<int> dels = {arr[v]};
                if (al1 >= 0 && v - step < 1) dels.push_back(al1);
                if (al2 >= 0 && v - step < 2) dels.push_back(al2);
                ces.push_back(make_ce({arr[v]}, {arr[v - step]}, std::move(dels)));
            }
            return ces;
        };
        auto ce_inc = [](const int* arr, int mx, int step, int al1, int al2) {
            std::vector<CondEffect> ces;
            for (int v = 0; v + step <= mx; ++v) {
                std::vector<int> adds = {arr[v + step]};
                if (al1 >= 0 && v + step >= 1) adds.push_back(al1);
                if (al2 >= 0 && v + step >= 2) adds.push_back(al2);
                ces.push_back(make_ce({arr[v]}, std::move(adds), {arr[v]}));
            }
            return ces;
        };
        auto add_xfer = [&](const std::string& pfx, const int* a, int mx, int a1, int a2,
                            const int* b, int b1) {
            auto c1 = ce_dec(a, mx, 1, a1, a2);
            auto i1 = ce_inc(b, mx, 1, b1, -1);
            c1.insert(c1.end(), i1.begin(), i1.end());
            add_op(t, pfx + "-01", {a1}, {}, {}, {}, std::move(c1));
            auto c2 = ce_dec(b, mx, 1, b1, -1);
            auto i2 = ce_inc(a, mx, 1, a1, a2);
            c2.insert(c2.end(), i2.begin(), i2.end());
            add_op(t, pfx + "-10", {b1}, {}, {}, {}, std::move(c2));
        };
        add_xfer("xtim", tim, 6, al_t1, -1, tim1, al_t1_1);
        add_xfer("xwood", wood, 6, al_w1, al_w2, wood1, al_w1_1);
        add_xfer("xcoal", coal, 6, al_c1, al_c2, coal1, al_c1_1);
        add_xfer("xiron", iron, 3, al_i1, -1, iron1, al_i1_1);

        // saw-wood: timber -= 1, wood += 1
        {
            auto ces = ce_dec(tim, 6, 1, al_t1, -1);
            auto ci = ce_inc(wood, 6, 1, al_w1, al_w2);
            ces.insert(ces.end(), ci.begin(), ci.end());
            add_op(t, "saw-wood", {al_t1}, {}, {}, {}, std::move(ces));
        }
        // burn-coal: timber -= 1, coal += 1
        {
            auto ces = ce_dec(tim, 6, 1, al_t1, -1);
            auto ci = ce_inc(coal, 6, 1, al_c1, al_c2);
            ces.insert(ces.end(), ci.begin(), ci.end());
            add_op(t, "burn-coal", {al_t1}, {}, {}, {}, std::move(ces));
        }
        // build-iw(p0/p1): wood -= 2, adds has-iw
        for (int p = 0; p < 2; ++p) {
            auto ces = ce_dec(wood, 6, 2, al_w1, al_w2);
            add_op(t, "build-iw p" + std::to_string(p), {al_w2}, {has_iw[p]}, {}, {has_iw[p]},
                   std::move(ces));
        }
        // make-iron(p0/p1): requires has-iw, coal -= 2, iron += 1
        for (int p = 0; p < 2; ++p) {
            auto ces = ce_dec(coal, 6, 2, al_c1, al_c2);
            auto ci = ce_inc(iron, 3, 1, al_i1, -1);
            ces.insert(ces.end(), ci.begin(), ci.end());
            add_op(t, "make-iron p" + std::to_string(p), {has_iw[p], al_c2}, {}, {}, {},
                   std::move(ces));
        }
        // build-rail: requires al_i1, al_w1 -> iron -= 1, wood -= 1, adds rail
        {
            auto ces = ce_dec(iron, 3, 1, al_i1, -1);
            auto cw = ce_dec(wood, 6, 1, al_w1, al_w2);
            ces.insert(ces.end(), cw.begin(), cw.end());
            add_op(t, "build-rail", {al_i1, al_w1}, {rail}, {}, {rail}, std::move(ces));
        }
        // build-house: requires al_w1 -> wood -= 1, adds house
        {
            auto ces = ce_dec(wood, 6, 1, al_w1, al_w2);
            add_op(t, "build-house", {al_w1}, {house}, {}, {house}, std::move(ces));
        }
        // build-crane(p0/p1): timber -= 1, adds has-cr
        for (int p = 0; p < 2; ++p) {
            auto ces = ce_dec(tim, 6, 1, al_t1, -1);
            add_op(t, "build-crane p" + std::to_string(p), {al_t1}, {has_cr[p]}, {}, {has_cr[p]},
                   std::move(ces));
        }
        // build-tower(p0/p1): requires has-cr(p) -> adds tower (0 direct resource cost!)
        for (int p = 0; p < 2; ++p) {
            add_op(t, "build-tower p" + std::to_string(p), {has_cr[p]}, {tower}, {}, {tower});
        }
        return t;
    };

    // 2a. Exact resource budget (timber=6 -> 4 wood [2 iw + 1 rail + 1 house] + 2 coal [1 iron]):
    //     Verify ZERO false dead ends along valid plan AND over-sawing / over-burning pruned!
    {
        Task t = build_resource_task(/*tim=*/6, /*wood=*/0, /*coal=*/0, /*iron=*/0,
                                     /*with_tower_goal=*/false);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(1024));
        FDREncoder fdr(t, guard, nullptr);

        PotentialDeadEndDetector det_v28(t, fdr, guard, true, true, true, true, true, true, true,
                                         true, /*enable_v29=*/false);
        PotentialDeadEndDetector det_v29(t, fdr, guard, true, true, true, true, true, true, true,
                                         true, /*enable_v29=*/true);
        REQ(det_v29.num_potentials() > det_v28.num_potentials(),
            "v29 must retain base & branch-selective CE sub-potentials");

        // Over-sawing 5 timber into wood leaves only 1 timber for coal (need 2 for 1 iron!):
        // Merged potential (tim+wood+coal+2*iron = 6) still has 6 >= 4, so v28 CANNOT prune it!
        // v29's branch sub-potential (tim+coal+2*iron = 1 < 2) MUST prune it!
        WorkingState s_oversaw = t.initial_state;
        for (int i = 0; i < 5; ++i) s_oversaw = apply_op_exact(t, s_oversaw, find_op(t, "saw-wood"));
        auto pk_oversaw = pack_state(fdr, s_oversaw);
        REQ(!det_v28.matches_static(pk_oversaw.data()),
            "v28 merged potential alone misses over-sawing dead end");
        REQ(det_v29.matches_static(pk_oversaw.data()),
            "v29 branch-selective sub-potential (tim+coal+2*iron) must prune over-sawing!");

        // Over-burning 5 timber into coal leaves only 1 timber for wood (need 2 wood for rail+house,
        // plus 2 wood for ironworks = 4 wood!): v29's (tim+wood) sub-potential MUST prune it!
        WorkingState s_overburn = t.initial_state;
        for (int i = 0; i < 5; ++i) {
            s_overburn = apply_op_exact(t, s_overburn, find_op(t, "burn-coal"));
        }
        auto pk_overburn = pack_state(fdr, s_overburn);
        REQ(det_v29.matches_static(pk_overburn.data()),
            "v29 branch-selective sub-potential (tim+wood) must prune over-burning!");

        // Trace exact tight-budget valid plan (uses all 6 timber!): ZERO false dead ends!
        WorkingState cur = t.initial_state;
        const std::vector<std::string> plan = {
            "saw-wood", "saw-wood", "build-iw p0",
            "burn-coal", "burn-coal", "make-iron p0",
            "saw-wood", "build-rail",
            "saw-wood", "build-house"
        };
        auto pk0 = pack_state(fdr, cur);
        REQ(!det_v29.matches_static(pk0.data()), "exact-budget s0 must NOT be pruned");
        for (const std::string& step : plan) {
            cur = apply_op_exact(t, cur, find_op(t, step));
            auto pk = pack_state(fdr, cur);
            REQ(!det_v29.matches_static(pk.data()),
                "ZERO false dead ends along exact-budget valid plan");
        }
        for (int gf : t.goal_pos) REQ(cur.test(gf), "plan must achieve all goals");
    }

    // 2b. Mode 1 (Depleted Intermediate Pool Producer Landmark):
    //     timber=5 (enough for 1 iron [2] + 2 wood [rail+house] = 4, NOT enough for +2 build-iw = 6!)
    //     With iron=0, v29 MUST detect dead end at s0 (needs 4 + 2 = 6 > 5)!
    //     With iron=1 already in stock (NOT depleted!), timber=2 (exact for rail+house) is SOLVABLE!
    {
        Task t_unsol = build_resource_task(/*tim=*/5, 0, 0, /*iron=*/0, false);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(1024));
        FDREncoder fdr_u(t_unsol, guard, nullptr);
        PotentialDeadEndDetector det_v28(t_unsol, fdr_u, guard, true, true, true, true, true, true,
                                         true, true, /*enable_v29=*/false);
        PotentialDeadEndDetector det_v29(t_unsol, fdr_u, guard, true, true, true, true, true, true,
                                         true, true, /*enable_v29=*/true);
        auto pk_u = pack_state(fdr_u, t_unsol.initial_state);
        REQ(!det_v28.matches_static(pk_u.data()),
            "v28 misses depleted-iron ironworks landmark cost (5 >= 4)");
        REQ(det_v29.matches_static(pk_u.data()),
            "v29 Mode-1 disjunctive precondition landmark must prune tim=5 < 4+2=6!");

        // Soundness check: when iron=1 is already present, Mode 1 MUST NOT trigger!
        Task t_sol = build_resource_task(/*tim=*/2, 0, 0, /*iron=*/1, false);
        FDREncoder fdr_s(t_sol, guard, nullptr);
        PotentialDeadEndDetector det_s(t_sol, fdr_s, guard, true, true, true, true, true, true,
                                       true, true, /*enable_v29=*/true);
        auto pk_s = pack_state(fdr_s, t_sol.initial_state);
        REQ(!det_s.matches_static(pk_s.data()),
            "when iron pool is non-empty, Mode-1 landmark must NOT trigger (soundness!)");
    }

    // 2c. Mode 0 (Direct Goal Precondition Landmark):
    //     Goal includes (tower) whose every achiever requires (has-cr p) costing 1 timber.
    //     With iron=1, wood=2 (rail+house covered!), tim=0 -> Mode 0 requires +1 timber for crane -> DEAD!
    //     With iron=1, wood=2, tim=1 -> exact budget -> SOLVABLE with ZERO false dead ends!
    {
        Task t_dead = build_resource_task(/*tim=*/0, /*wood=*/2, 0, /*iron=*/1,
                                          /*with_tower_goal=*/true);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(1024));
        FDREncoder fdr_d(t_dead, guard, nullptr);
        PotentialDeadEndDetector det_d(t_dead, fdr_d, guard, true, true, true, true, true, true,
                                       true, true, /*enable_v29=*/true);
        auto pk_d = pack_state(fdr_d, t_dead.initial_state);
        REQ(det_d.matches_static(pk_d.data()),
            "v29 Mode-0 direct goal-precondition landmark must prune tim=0 when crane costs 1!");

        Task t_ok = build_resource_task(/*tim=*/1, /*wood=*/2, 0, /*iron=*/1,
                                        /*with_tower_goal=*/true);
        FDREncoder fdr_o(t_ok, guard, nullptr);
        PotentialDeadEndDetector det_o(t_ok, fdr_o, guard, true, true, true, true, true, true, true,
                                       true, /*enable_v29=*/true);
        WorkingState cur = t_ok.initial_state;
        REQ(!det_o.matches_static(pack_state(fdr_o, cur).data()),
            "exact budget for Mode-0 crane + rail + house must NOT be pruned");
        for (const char* nm : {"build-crane p1", "build-tower p1", "build-rail",
                               "build-house"}) {
            cur = apply_op_exact(t_ok, cur, find_op(t_ok, nm));
            REQ(!det_o.matches_static(pack_state(fdr_o, cur).data()),
                "ZERO false dead ends along Mode-0 valid plan");
        }
    }
    std::cout << "[PASS] test_3b_branch_subpotentials_and_disj_pre_landmarks\n";
}

// ============================================================================
// 3. Pillar 3B-3: Split-Transaction-Aware StagedCutInfo (2-step prepare/pickup/drop)
// ============================================================================
void test_3b3_split_tx_staged_cut() {
    // 2 divers (d0, d1), capacity 0..4 (start 4), 1 shared split-tx lock variable:
    //   tx_idle, l_prep(d), l_pick(d, l), l_drop(d, l)
    // Locations: surf -> ent -> c1 -> c2 (goal photo at c2, all divers must decompress to done!).
    // 6 tanks t0..t5: in-storage -> held(d) via prepare_s1/s2; held(d) <-> at(l) via drop/pickup_s1/s2.
    Task t;
    const int nD = 2;
    const int nT = 6;
    const int nL = 3; // 0=ent, 1=c1, 2=c2
    int d_surf[nD], d_done[nD], d_at[nD][nL];
    int cap[nD][5];
    for (int d = 0; d < nD; ++d) {
        d_surf[d] = add_fact(t, "(at-surf d" + std::to_string(d) + ")", true);
        d_done[d] = add_fact(t, "(decompressed d" + std::to_string(d) + ")", false);
        for (int l = 0; l < nL; ++l) {
            d_at[d][l] = add_fact(
                t, "(at-diver d" + std::to_string(d) + " l" + std::to_string(l) + ")", false);
        }
        for (int c = 0; c <= 4; ++c) {
            cap[d][c] = add_fact(
                t, "(cap d" + std::to_string(d) + " c" + std::to_string(c) + ")", c == 4);
        }
    }
    int full[nT], held[nT][nD], t_at[nT][nL];
    int stor[nT + 1];
    for (int i = 0; i <= nT; ++i) {
        stor[i] = add_fact(t, "(next-tank s" + std::to_string(i) + ")", i == 0);
    }
    for (int i = 0; i < nT; ++i) {
        full[i] = add_fact(t, "(full t" + std::to_string(i) + ")", false);
        for (int d = 0; d < nD; ++d) {
            held[i][d] = add_fact(
                t, "(held t" + std::to_string(i) + " d" + std::to_string(d) + ")", false);
        }
        for (int l = 0; l < nL; ++l) {
            t_at[i][l] = add_fact(
                t, "(t-at t" + std::to_string(i) + " l" + std::to_string(l) + ")", false);
        }
    }
    const int tx_idle = add_fact(t, "(tx-idle)", true);
    int tx_prep[nD], tx_pick[nD][nL], tx_drop[nD][nL];
    for (int d = 0; d < nD; ++d) {
        tx_prep[d] = add_fact(t, "(tx-prep d" + std::to_string(d) + ")", false);
        for (int l = 0; l < nL; ++l) {
            tx_pick[d][l] = add_fact(
                t, "(tx-pick d" + std::to_string(d) + " l" + std::to_string(l) + ")", false);
            tx_drop[d][l] = add_fact(
                t, "(tx-drop d" + std::to_string(d) + " l" + std::to_string(l) + ")", false);
        }
    }
    const int photo = add_fact(t, "(have-photo l2)", false);
    t.goal_pos = {photo, d_done[0], d_done[1]};

    // Split prepare: s1(d, c->c-1, tx_idle->tx_prep[d]), s2(d, t: stor[i]->stor[i+1], held[t][d], full[t], tx_prep->idle)
    for (int d = 0; d < nD; ++d) {
        for (int c = 1; c <= 4; ++c) {
            add_op(t, "prep-s1 d" + std::to_string(d) + " c" + std::to_string(c),
                   {d_surf[d], cap[d][c], tx_idle}, {cap[d][c - 1], tx_prep[d]},
                   {cap[d][c], tx_idle});
        }
        for (int i = 0; i < nT; ++i) {
            add_op(t, "prep-s2 d" + std::to_string(d) + " t" + std::to_string(i),
                   {stor[i], tx_prep[d]}, {stor[i + 1], held[i][d], full[i], tx_idle},
                   {stor[i], tx_prep[d]});
        }
    }
    // Split drop & pickup at cave locations l0..l2
    for (int d = 0; d < nD; ++d) {
        for (int l = 0; l < nL; ++l) {
            for (int c = 0; c < 4; ++c) {
                add_op(t,
                       "drop-s1 d" + std::to_string(d) + " l" + std::to_string(l) + " c" +
                           std::to_string(c),
                       {d_at[d][l], cap[d][c], tx_idle}, {cap[d][c + 1], tx_drop[d][l]},
                       {cap[d][c], tx_idle});
            }
            for (int c = 1; c <= 4; ++c) {
                add_op(t,
                       "pick-s1 d" + std::to_string(d) + " l" + std::to_string(l) + " c" +
                           std::to_string(c),
                       {d_at[d][l], cap[d][c], tx_idle}, {cap[d][c - 1], tx_pick[d][l]},
                       {cap[d][c], tx_idle});
            }
            for (int i = 0; i < nT; ++i) {
                add_op(t,
                       "drop-s2 d" + std::to_string(d) + " l" + std::to_string(l) + " t" +
                           std::to_string(i),
                       {held[i][d], tx_drop[d][l]}, {t_at[i][l], tx_idle},
                       {held[i][d], tx_drop[d][l]});
                add_op(t,
                       "pick-s2 d" + std::to_string(d) + " l" + std::to_string(l) + " t" +
                           std::to_string(i),
                       {t_at[i][l], tx_pick[d][l]}, {held[i][d], tx_idle},
                       {t_at[i][l], tx_pick[d][l]});
            }
        }
    }
    // enter-water, decompress, swim, photograph (all require tx_idle)
    for (int d = 0; d < nD; ++d) {
        add_op(t, "enter d" + std::to_string(d), {d_surf[d], tx_idle}, {d_at[d][0]}, {d_surf[d]});
        add_op(t, "decomp d" + std::to_string(d), {d_at[d][0], tx_idle}, {d_done[d]}, {d_at[d][0]});
        for (int l = 0; l < nL; ++l) {
            for (int nl : {l - 1, l + 1}) {
                if (nl < 0 || nl >= nL) continue;
                for (int i = 0; i < nT; ++i) {
                    add_op(t,
                           "swim d" + std::to_string(d) + " l" + std::to_string(l) + " l" +
                               std::to_string(nl) + " t" + std::to_string(i),
                           {d_at[d][l], held[i][d], full[i], tx_idle}, {d_at[d][nl]},
                           {d_at[d][l], full[i]});
                }
            }
        }
        for (int i = 0; i < nT; ++i) {
            add_op(t, "photo d" + std::to_string(d) + " t" + std::to_string(i),
                   {d_at[d][2], held[i][d], full[i], tx_idle}, {photo}, {full[i]});
        }
    }

    ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(1024));
    H2Result h2 = run_h2_pruning(t, guard, 2.0, true, true, true, true, true, true, true, true,
                                 true);
    FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);

    PotentialDeadEndDetector det_v28(t, fdr, guard, true, true, true, true, true, true, true, true,
                                     /*enable_v29=*/false);
    REQ(!det_v28.has_fleet_or_staged_cut(),
        "v28 must not activate StagedCut on split-tx carriers");

    PotentialDeadEndDetector det_v29(t, fdr, guard, true, true, true, true, true, true, true, true,
                                     /*enable_v29=*/true);
    REQ(det_v29.has_fleet_or_staged_cut(),
        "v29 must activate split-tx-aware StagedCutInfo!");
    REQ(det_v29.debug_summary().find("stx=1") != std::string::npos,
        "StagedCutInfo must record split_tx_var (stx=1)");

    // Soundness along a complete valid plan (including mid-transaction prep-s1 states!):
    // d0 loads 4 tanks, enters, swims l0->l1 (t0), drops t1, swims l1->l0 (t2), decomp (1 tank t3 lost? no, drops t3 at l0!)
    // Actually simpler: d0 loads 3 tanks (t0,t1,t2), enters, swims l0->l1 (t0), drops t1 at l1, swims l1->l0 (t2), decomp.
    // d1 loads 4 tanks (t3,t4,t5? only 3 tanks left: t3,t4,t5!): enters, swims l0->l1 (t3), picks up t1 at l1,
    // swims l1->l2 (t4), photos (t5), swims l2->l1 (t1), wait: needs 1 more tank for l1->l0!
    // Total tanks needed for depth 2 + photo:
    //   d0: enter, swim l0->l1 (t0), drop t1 & t2 at l1, swim l1->l0 (t3), decomp (4 tanks!)
    //   d1: load t4, t5 (2 tanks): enter, swim l0->l1 (t4), pick t1 & t2, swim l1->l2 (t5), photo (t1),
    //       swim l2->l1 (t2), wait: needs 1 more for l1->l0 -> that's 7 tanks! Wait:
    //   Let's check exact minimum tanks for 1 photo at depth 2 with capacity 4:
    //   d0 carries 4 tanks (t0..t3): l0->l1 (t0), l1->l2 (t1), photo (t2), l2->l1 (t3) -> stuck at l1!
    //   So 1 diver alone can't do depth 2 + photo (needs 5 tanks: 2 in + 1 photo + 2 out)!
    //   With 2 divers (total 6 tanks t0..t5):
    //     d0 loads 3 tanks (t0, t1, t2): enter, l0->l1 (t0), drop t1 at l1, l1->l0 (t2), decomp.
    //     Wait: then d1 only has 3 tanks left (t3, t4, t5) -> enter, l0->l1 (t3), pick t1 -> holds 3 tanks at l1:
    //     l1->l2 (t4), photo (t5), l2->l1 (t1) -> 0 tanks at l1 (needs 1 more!).
    //   Wait: 7 tanks are needed! So with 6 tanks this task is ACTUALLY UNSOLVABLE!
    //   CHECK! Let's verify det_v29 catches it, AND let's test an 8-tank SOLVABLE variant too!
    auto pk6 = pack_state(fdr, t.initial_state);
    REQ(det_v29.matches_static(pk6.data()),
        "6-tank depth-2 staged task is provably unsolvable (needs >=7 tanks) -> StagedCut must prune s0!");

    // Now test 8-tank SOLVABLE split-tx task and trace every state (including mid-tx prep-s1)!
    Task t8;
    const int nT8 = 8;
    int d8_surf[nD], d8_done[nD], d8_at[nD][nL], cap8[nD][5];
    for (int d = 0; d < nD; ++d) {
        d8_surf[d] = add_fact(t8, "(at-surf d" + std::to_string(d) + ")", true);
        d8_done[d] = add_fact(t8, "(decompressed d" + std::to_string(d) + ")", false);
        for (int l = 0; l < nL; ++l) {
            d8_at[d][l] = add_fact(
                t8, "(at-diver d" + std::to_string(d) + " l" + std::to_string(l) + ")", false);
        }
        for (int c = 0; c <= 4; ++c) {
            cap8[d][c] = add_fact(
                t8, "(cap d" + std::to_string(d) + " c" + std::to_string(c) + ")", c == 4);
        }
    }
    int full8[nT8], unprep8[nT8], held8[nT8][nD], t_at8[nT8][nL];
    int stor8[nT8 + 1];
    for (int i = 0; i <= nT8; ++i) {
        stor8[i] = add_fact(t8, "(stor-cnt s" + std::to_string(i) + ")", i == nT8);
    }
    for (int i = 0; i < nT8; ++i) {
        full8[i] = add_fact(t8, "(full t" + std::to_string(i) + ")", false);
        unprep8[i] = add_fact(t8, "(unprep t" + std::to_string(i) + ")", true);
        for (int d = 0; d < nD; ++d) {
            held8[i][d] = add_fact(
                t8, "(held t" + std::to_string(i) + " d" + std::to_string(d) + ")", false);
        }
        for (int l = 0; l < nL; ++l) {
            t_at8[i][l] = add_fact(
                t8, "(t-at t" + std::to_string(i) + " l" + std::to_string(l) + ")", false);
        }
    }
    const int tx8_idle = add_fact(t8, "(tx-idle)", true);
    int tx8_prep[nD], tx8_pick[nD][nL], tx8_drop[nD][nL];
    for (int d = 0; d < nD; ++d) {
        tx8_prep[d] = add_fact(t8, "(tx-prep d" + std::to_string(d) + ")", false);
        for (int l = 0; l < nL; ++l) {
            tx8_pick[d][l] = add_fact(
                t8, "(tx-pick d" + std::to_string(d) + " l" + std::to_string(l) + ")", false);
            tx8_drop[d][l] = add_fact(
                t8, "(tx-drop d" + std::to_string(d) + " l" + std::to_string(l) + ")", false);
        }
    }
    const int photo8 = add_fact(t8, "(have-photo l2)", false);
    t8.goal_pos = {photo8, d8_done[0], d8_done[1]};
    for (int d = 0; d < nD; ++d) {
        for (int c = 1; c <= 4; ++c) {
            add_op(t8, "prep-s1 d" + std::to_string(d) + " c" + std::to_string(c),
                   {d8_surf[d], cap8[d][c], tx8_idle}, {cap8[d][c - 1], tx8_prep[d]},
                   {cap8[d][c], tx8_idle});
        }
        for (int i = 0; i < nT8; ++i) {
            for (int k = 1; k <= nT8; ++k) {
                add_op(t8,
                       "prep-s2 d" + std::to_string(d) + " t" + std::to_string(i) + " k" +
                           std::to_string(k),
                       {stor8[k], unprep8[i], tx8_prep[d]},
                       {stor8[k - 1], held8[i][d], full8[i], tx8_idle},
                       {stor8[k], unprep8[i], tx8_prep[d]});
            }
        }
        for (int l = 0; l < nL; ++l) {
            for (int c = 0; c < 4; ++c) {
                add_op(t8,
                       "drop-s1 d" + std::to_string(d) + " l" + std::to_string(l) + " c" +
                           std::to_string(c),
                       {d8_at[d][l], cap8[d][c], tx8_idle}, {cap8[d][c + 1], tx8_drop[d][l]},
                       {cap8[d][c], tx8_idle});
            }
            for (int c = 1; c <= 4; ++c) {
                add_op(t8,
                       "pick-s1 d" + std::to_string(d) + " l" + std::to_string(l) + " c" +
                           std::to_string(c),
                       {d8_at[d][l], cap8[d][c], tx8_idle}, {cap8[d][c - 1], tx8_pick[d][l]},
                       {cap8[d][c], tx8_idle});
            }
            for (int i = 0; i < nT8; ++i) {
                add_op(t8,
                       "drop-s2 d" + std::to_string(d) + " l" + std::to_string(l) + " t" +
                           std::to_string(i),
                       {held8[i][d], tx8_drop[d][l]}, {t_at8[i][l], tx8_idle},
                       {held8[i][d], tx8_drop[d][l]});
                add_op(t8,
                       "pick-s2 d" + std::to_string(d) + " l" + std::to_string(l) + " t" +
                           std::to_string(i),
                       {t_at8[i][l], tx8_pick[d][l]}, {held8[i][d], tx8_idle},
                       {t_at8[i][l], tx8_pick[d][l]});
            }
        }
        add_op(t8, "enter d" + std::to_string(d), {d8_surf[d], tx8_idle}, {d8_at[d][0]},
               {d8_surf[d]});
        add_op(t8, "decomp d" + std::to_string(d), {d8_at[d][0], tx8_idle}, {d8_done[d]},
               {d8_at[d][0]});
        for (int l = 0; l < nL; ++l) {
            for (int nl : {l - 1, l + 1}) {
                if (nl < 0 || nl >= nL) continue;
                for (int i = 0; i < nT8; ++i) {
                    add_op(t8,
                           "swim d" + std::to_string(d) + " l" + std::to_string(l) + " l" +
                               std::to_string(nl) + " t" + std::to_string(i),
                           {d8_at[d][l], held8[i][d], full8[i], tx8_idle}, {d8_at[d][nl]},
                           {d8_at[d][l], full8[i]});
                }
            }
        }
        for (int i = 0; i < nT8; ++i) {
            add_op(t8, "photo d" + std::to_string(d) + " t" + std::to_string(i),
                   {d8_at[d][2], held8[i][d], full8[i], tx8_idle}, {photo8}, {full8[i]});
        }
    }
    H2Result h2_8 = run_h2_pruning(t8, guard, 2.0, true, true, true, true, true, true, true, true,
                                   true);
    FDREncoder fdr8(t8, guard, h2_8.computed ? &h2_8 : nullptr);
    PotentialDeadEndDetector det8(t8, fdr8, guard, true, true, true, true, true, true, true, true,
                                  /*enable_v29=*/true);
    REQ(det8.has_fleet_or_staged_cut(), "8-tank split-tx task must activate StagedCutInfo");
    REQ(det8.debug_summary().find("stx=1") != std::string::npos,
        "8-tank StagedCutInfo must record split_tx_var (stx=1)");

    // Exact 7-tank plan (uses capacity 3 on d0 + capacity 4 on d1 -> tight entry capacity = 7!)
    // Mid-transaction prep-s1 states test +1 in-flight credit soundness!
    const std::vector<std::string> plan8 = {
        "prep-s1 d0 c4", "prep-s2 d0 t0 k8",
        "prep-s1 d0 c3", "prep-s2 d0 t1 k7",
        "prep-s1 d0 c2", "prep-s2 d0 t2 k6",
        "enter d0", "swim d0 l0 l1 t0",
        "drop-s1 d0 l1 c1", "drop-s2 d0 l1 t1",
        "swim d0 l1 l0 t2", "decomp d0",
        "prep-s1 d1 c4", "prep-s2 d1 t3 k5",
        "prep-s1 d1 c3", "prep-s2 d1 t4 k4",
        "prep-s1 d1 c2", "prep-s2 d1 t5 k3",
        "prep-s1 d1 c1", "prep-s2 d1 t6 k2",
        "enter d1", "swim d1 l0 l1 t3",
        "swim d1 l1 l2 t4", "photo d1 t5",
        "swim d1 l2 l1 t6",
        "drop-s1 d1 l1 c0", "drop-s2 d1 l1 t3",
        "pick-s1 d1 l1 c1", "pick-s2 d1 l1 t1",
        "swim d1 l1 l0 t1", "decomp d1"
    };
    WorkingState cur = t8.initial_state;
    REQ(!det8.matches_static(pack_state(fdr8, cur).data()), "8-tank s0 must be solvable");
    for (const std::string& nm : plan8) {
        cur = apply_op_exact(t8, cur, find_op(t8, nm));
        REQ(!det8.matches_static(pack_state(fdr8, cur).data()),
            "ZERO false dead ends along 8-tank split-tx plan (including prep-s1 in-flight!)");
    }
    for (int gf : t8.goal_pos) REQ(cur.test(gf), "plan8 must reach all goals");

    // Dead-end check on 8-tank task: if d0 enters with ONLY 1 tank (leaving 1 + 4 = 5 < 7 future supply),
    // StagedCut one-trip entry cut MUST immediately prune!
    WorkingState bad8 = apply_op_exact(t8, t8.initial_state, find_op(t8, "prep-s1 d0 c4"));
    bad8 = apply_op_exact(t8, bad8, find_op(t8, "prep-s2 d0 t0 k8"));
    bad8 = apply_op_exact(t8, bad8, find_op(t8, "enter d0"));
    REQ(det8.matches_static(pack_state(fdr8, bad8).data()),
        "entering cave with insufficient remaining entry capacity (1+4=5 < 7) MUST be pruned!");
    std::cout << "[PASS] test_3b3_split_tx_staged_cut\n";
}

// ============================================================================
// 4. Pillar 3C: Principled Sub-1M Split Gate, High-Density Sub-650k Split,
//    and Pure Static-Witness Action Parameter Projection
// ============================================================================
void test_3c_split_gate_and_static_witness_projection() {
    // 4a. Weak sub-1M split (~1.2x reduction in (650k, 1M]): v29_ground=true MUST REJECT!
    {
        // Schema 1 (unsplit-heavy filler): 520,000 ops (arity 3 -> below split min_arity=4!)
        // Schema 2 (splittable): 200,000 ops -> splits to ~4,000 ops.
        // Total: 720,000 -> ~524,000 (~1.37x reduction, <= 650k, so v28 weak gate accepted it,
        // while v29's strict >= 2.5x gate REJECTS it!).
        const std::string dom_str = R"(
            (define (domain weak-sub1m-v29)
              (:requirements :strips :typing :equality)
              (:types item a b)
              (:predicates
                (p1 ?x - item ?u - a)
                (p2 ?x - item ?v - b)
                (q ?x - item ?u - a ?v - b)
                (done))
              (:action big-unsplit
                :parameters (?x - item ?u - a ?v - b)
                :precondition (and (p1 ?x ?u) (p2 ?x ?v))
                :effect (and (q ?x ?u ?v)))
              (:action split-me
                :parameters (?x - item ?u1 ?u2 - a ?v1 ?v2 - b)
                :precondition (and (p1 ?x ?u1) (p1 ?x ?u2) (p2 ?x ?v1) (p2 ?x ?v2)
                                   (not (= ?u1 ?u2)) (not (= ?v1 ?v2)))
                :effect (and (done))))
        )";
        // item=20, a=16, b=16:
        //   big-unsplit: 20 * 16 * 16 = 5,120? Need ~520k -> item=200, a=52, b=50 => 520,000!
        //   Keep a, b smaller with 2nd action: item=50, a=104, b=100 => 520,000;
        //   split-me needs ~200k => use separate small types!
        const std::string dom2 = R"(
            (define (domain weak-sub1m-v29b)
              (:requirements :strips :typing :equality)
              (:types t1 t2 t3 s1 s2 s3)
              (:predicates
                (f1 ?x - t1) (f2 ?y - t2) (f3 ?z - t3) (fok)
                (g1 ?a - s1 ?b - s2) (g2 ?a - s1 ?c - s3) (gdone))
              (:action bulk3
                :parameters (?x - t1 ?y - t2 ?z - t3)
                :precondition (and (f1 ?x) (f2 ?y) (f3 ?z))
                :effect (and (fok) (not (f1 ?x)) (not (f2 ?y)) (not (f3 ?z))))
              (:action spl4
                :parameters (?a - s1 ?b1 ?b2 - s2 ?c1 ?c2 - s3)
                :precondition (and (g1 ?a ?b1) (g1 ?a ?b2) (g2 ?a ?c1) (g2 ?a ?c2)
                                   (not (= ?b1 ?b2)) (not (= ?c1 ?c2)))
                :effect (and (gdone) (not (g1 ?a ?b1)) (not (g1 ?a ?b2))
                             (not (g2 ?a ?c1)) (not (g2 ?a ?c2)))))
        )";
        // bulk3: 80 * 80 * 80 = 512,000 ops (arity 3 -> never split)
        // spl4: 10 * (12*11) * (12*11) = 174,240 ops (splits to ~2,640 ops)
        // Total: 686,240 -> ~514,640 (1.33x reduction <= 650k!)
        std::string p = "(define (problem p-weak) (:domain weak-sub1m-v29b)\n  (:objects ";
        p += obj_list("x", 80) + "- t1 " + obj_list("y", 80) + "- t2 " + obj_list("z", 80) +
             "- t3\n            ";
        p += obj_list("a", 10) + "- s1 " + obj_list("b", 12) + "- s2 " + obj_list("c", 12) +
             "- s3)\n  (:init\n";
        for (int i = 0; i < 80; ++i) {
            p += "    (f1 x" + std::to_string(i) + ") (f2 y" + std::to_string(i) + ") (f3 z" +
                 std::to_string(i) + ")\n";
        }
        for (int a = 0; a < 10; ++a) {
            for (int b = 0; b < 12; ++b) {
                p += "    (g1 a" + std::to_string(a) + " b" + std::to_string(b) + ")\n";
                p += "    (g2 a" + std::to_string(a) + " c" + std::to_string(b) + ")\n";
            }
        }
        p += "  )\n  (:goal (and (fok) (gdone)))\n)\n";
        (void)dom_str;
        const DomainAST dom = parse_domain_str(dom2);
        const ProblemAST prob = parse_problem_str(p);
        ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(2048));

        SplitActionPlanMap smap_v28;
        Task t_v28 = ground_task(dom, prob, guard, true, false, true, true, true, true, &smap_v28,
                                 true, true, /*v29_ground=*/false);
        REQ(smap_v28.active(), "v28 weak sub-1M gate accepted <=650k 1.33x split");

        SplitActionPlanMap smap_v29;
        Task t_v29 = ground_task(dom, prob, guard, true, false, true, true, true, true, &smap_v29,
                                 true, true, /*v29_ground=*/true);
        REQ(!smap_v29.active(), "v29 strict >=2.5x sub-1M gate MUST reject 1.33x split!");
        REQ(t_v29.operators.size() == 686240ULL, "unsplit task must retain exact 686,240 ops");
    }

    // 4b. High-density sub-650k split trigger (like recharging-robots/p13):
    //     ~180k ops with only ~400 base facts (density ~450 >= 250) -> splits >=10x to <=25k ops!
    {
        const std::string dom_str = R"(
            (define (domain high-density-v29)
              (:requirements :strips :typing :equality)
              (:types bot loc lvl)
              (:predicates
                (at ?r - bot ?l - loc)
                (adj ?l1 ?l2 - loc)
                (bat ?r - bot ?b - lvl)
                (bprev ?b1 ?b2 - lvl))
              (:action move
                :parameters (?r - bot ?l1 ?l2 - loc)
                :precondition (and (at ?r ?l1) (adj ?l1 ?l2))
                :effect (and (not (at ?r ?l1)) (at ?r ?l2)))
              (:action xfer
                :parameters (?r1 ?r2 - bot ?l - loc ?a1 ?a2 ?b1 ?b2 - lvl)
                :precondition (and (not (= ?r1 ?r2))
                                   (at ?r1 ?l) (at ?r2 ?l)
                                   (bat ?r1 ?a1) (bat ?r2 ?b1)
                                   (bprev ?a2 ?a1) (bprev ?b1 ?b2))
                :effect (and (not (bat ?r1 ?a1)) (bat ?r1 ?a2)
                             (not (bat ?r2 ?b1)) (bat ?r2 ?b2))))
        )";
        // 8 bots x 7 bots x 4 locs x 30 * 30 = 201,600 xfer + 48 move = 201,648 ops,
        // base facts = 8 * (4 + 31) = 280 (density = 720 >= 250!)
        std::string p = "(define (problem p-hd) (:domain high-density-v29)\n  (:objects ";
        p += obj_list("r", 8) + "- bot " + obj_list("l", 4) + "- loc " + obj_list("b", 31) +
             "- lvl)\n  (:init\n";
        for (int i = 0; i < 30; ++i) {
            p += "    (bprev b" + std::to_string(i) + " b" + std::to_string(i + 1) + ")\n";
        }
        for (int l = 0; l < 3; ++l) {
            p += "    (adj l" + std::to_string(l) + " l" + std::to_string(l + 1) + ")\n";
            p += "    (adj l" + std::to_string(l + 1) + " l" + std::to_string(l) + ")\n";
        }
        for (int r = 0; r < 8; ++r) {
            p += "    (at r" + std::to_string(r) + " l0)\n";
            p += "    (bat r" + std::to_string(r) + " b15)\n";
        }
        p += "  )\n  (:goal (and (bat r0 b17) (bat r1 b13)))\n)\n";
        const DomainAST dom = parse_domain_str(dom_str);
        const ProblemAST prob = parse_problem_str(p);
        ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(2048));

        SplitActionPlanMap smap_off;
        Task t_off = ground_task(dom, prob, guard, true, false, true, true, true, true, &smap_off,
                                 true, true, /*v29_ground=*/false);
        REQ(!smap_off.active(), "v29_ground=false must leave sub-650k task unsplit");
        REQ(t_off.operators.size() == 201648ULL, "unsplit high-density task must have 201,648 ops");

        SplitActionPlanMap smap_on;
        Task t_on = ground_task(dom, prob, guard, true, false, true, true, true, true, &smap_on,
                                true, true, /*v29_ground=*/true);
        REQ(smap_on.active(), "v29_ground=true must split high-density sub-650k task!");
        REQ(t_on.operators.size() <= 25000ULL && t_on.operators.size() * 10ULL <= 201648ULL,
            "high-density split must achieve >=10x reduction and <=25k ops");

        auto sr = run_gbfs(t_on, guard);
        REQ(sr.status == SearchStatus::Solved, "split high-density task must solve");
        std::vector<std::string> concrete = sr.plan;
        REQ(desugar_split_plan(smap_on, concrete), "desugar_split_plan must succeed");
        REQ(simulate_plan_on_task(t_off, concrete),
            "desugared high-density plan must execute with 100% validity on unsplit task");
    }

    // 4c. Pure Static-Witness Action Parameter Projection (multi-witness + concrete VAL validity):
    {
        const std::string dom_str = R"(
            (define (domain static-witness-v29)
              (:requirements :strips :typing :equality)
              (:types node wit)
              (:predicates
                (at ?n - node)
                (edge ?n1 ?n2 - node)
                (cert1 ?n1 - node ?w1 - wit)
                (cert2 ?n2 - node ?w2 - wit)
                (pair-ok ?w1 ?w2 - wit)
                (blocked ?w - wit))
              (:action hop-witness
                :parameters (?from ?to - node ?w1 ?w2 - wit)
                :precondition (and (at ?from) (edge ?from ?to)
                                   (cert1 ?from ?w1) (cert2 ?to ?w2)
                                   (pair-ok ?w1 ?w2) (not (= ?w1 ?w2)))
                :effect (and (not (at ?from)) (at ?to)))
              (:action mark-block
                :parameters (?w - wit)
                :precondition (not (blocked ?w))
                :effect (blocked ?w))
              (:action hop-fluent-w
                :parameters (?from ?to - node ?w - wit)
                :precondition (and (at ?from) (edge ?from ?to) (not (blocked ?w)))
                :effect (and (not (at ?from)) (at ?to))))
        )";
        // 5 nodes in a line, 6 witnesses where every distinct pair (w1, w2) is valid => 6*5 = 30
        // static witness pairs per (from, to) edge!
        // hop-witness: 4 edges * 30 witness pairs = 120 ops unprojected -> ONLY 4 ops projected!
        // hop-fluent-w: ?w appears in fluent neg_pre (not (blocked ?w)) -> MUST NOT be projected (4*6=24 ops)!
        std::string p = "(define (problem p-wit) (:domain static-witness-v29)\n  (:objects ";
        p += obj_list("n", 5) + "- node " + obj_list("w", 6) + "- wit)\n  (:init\n    (at n0)\n";
        for (int i = 0; i < 4; ++i) {
            p += "    (edge n" + std::to_string(i) + " n" + std::to_string(i + 1) + ")\n";
        }
        for (int i = 0; i < 5; ++i) {
            for (int w = 0; w < 6; ++w) {
                p += "    (cert1 n" + std::to_string(i) + " w" + std::to_string(w) + ")\n";
                p += "    (cert2 n" + std::to_string(i) + " w" + std::to_string(w) + ")\n";
            }
        }
        for (int w1 = 0; w1 < 6; ++w1) {
            for (int w2 = 0; w2 < 6; ++w2) {
                if (w1 != w2) {
                    p += "    (pair-ok w" + std::to_string(w1) + " w" + std::to_string(w2) + ")\n";
                }
            }
        }
        p += "  )\n  (:goal (at n4))\n)\n";
        const DomainAST dom = parse_domain_str(dom_str);
        const ProblemAST prob = parse_problem_str(p);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(1024));

        Task t_off = ground_task(dom, prob, guard, true, false, true, true, true, true, nullptr,
                                 true, true, /*v29_ground=*/false);
        Task t_on = ground_task(dom, prob, guard, true, false, true, true, true, true, nullptr,
                                true, true, /*v29_ground=*/true);

        auto count_prefix = [](const Task& tk, const std::string& pref) {
            std::size_t c = 0;
            for (std::size_t i = 0; i < tk.operators.size(); ++i) {
                if (tk.op_name(static_cast<int>(i)).rfind(pref, 0) == 0) ++c;
            }
            return c;
        };
        REQ(count_prefix(t_off, "hop-witness ") == 120ULL,
            "unprojected hop-witness must have 4*30 = 120 ops");
        REQ(count_prefix(t_on, "hop-witness ") == 4ULL,
            "v29 pure static-witness projection must collapse 120 -> 4 ops (30x!)");
        REQ(count_prefix(t_on, "hop-fluent-w ") == 24ULL,
            "fluent neg_pre param ?w in hop-fluent-w must NEVER be projected!");

        auto sr = run_gbfs(t_on, guard);
        REQ(sr.status == SearchStatus::Solved, "projected task must solve");
        REQ(simulate_plan_on_task(t_off, sr.plan),
            "projected plan with concrete witness args must execute validly on unprojected task!");
    }

    // 4d. Functionally determined static-witness params must be skipped (0% reduction no-op),
    //     keeping genuine non-functional witnesses eligible even when a functional param bridges args.
    {
        const std::string dom_str = R"(
            (define (domain func-witness-v29)
              (:requirements :strips :typing)
              (:types node wit)
              (:predicates
                (at ?n - node)
                (edge ?n1 ?n2 - node)
                (func-next ?a ?b - node)
                (cert ?n - node ?w - wit))
              (:action hop-func-only
                :parameters (?from ?to ?fsum - node)
                :precondition (and (at ?from) (edge ?from ?to) (func-next ?from ?fsum))
                :effect (and (not (at ?from)) (at ?to)))
              (:action hop-func-and-wit
                :parameters (?from ?to ?mid - node ?w - wit)
                :precondition (and (at ?from) (func-next ?from ?mid) (func-next ?mid ?to)
                                   (cert ?from ?w))
                :effect (and (not (at ?from)) (at ?to))))
        )";
        std::string p = "(define (problem p-fwit) (:domain func-witness-v29)\n  (:objects ";
        p += obj_list("n", 5) + "- node " + obj_list("w", 6) + "- wit)\n  (:init\n    (at n0)\n";
        for (int i = 0; i < 4; ++i) {
            p += "    (edge n" + std::to_string(i) + " n" + std::to_string(i + 1) + ")\n";
            p += "    (func-next n" + std::to_string(i) + " n" + std::to_string(i + 1) + ")\n";
        }
        for (int i = 0; i < 5; ++i) {
            for (int w = 0; w < 6; ++w) {
                p += "    (cert n" + std::to_string(i) + " w" + std::to_string(w) + ")\n";
            }
        }
        p += "  )\n  (:goal (at n4))\n)\n";
        const DomainAST dom = parse_domain_str(dom_str);
        const ProblemAST prob = parse_problem_str(p);
        ResourceGuard guard(fixture_time_sec(10.0), fixture_memory_mb(1024));

        Task t_off = ground_task(dom, prob, guard, true, false, true, true, true, true, nullptr,
                                 true, true, /*v29_ground=*/false);
        Task t_on = ground_task(dom, prob, guard, true, false, true, true, true, true, nullptr,
                                true, true, /*v29_ground=*/true);

        auto collect_prefix = [](const Task& tk, const std::string& pref) {
            std::vector<std::string> out;
            for (std::size_t i = 0; i < tk.operators.size(); ++i) {
                std::string nm(tk.op_name(static_cast<int>(i)));
                if (nm.rfind(pref, 0) == 0) out.push_back(std::move(nm));
            }
            return out;
        };
        const auto fo_off = collect_prefix(t_off, "hop-func-only ");
        const auto fo_on = collect_prefix(t_on, "hop-func-only ");
        REQ(fo_off.size() == 4ULL && fo_on == fo_off,
            "functionally determined witness must be skipped (exact op count & order preserved)");
        const auto fw_off = collect_prefix(t_off, "hop-func-and-wit ");
        const auto fw_on = collect_prefix(t_on, "hop-func-and-wit ");
        REQ(fw_off.size() == 18ULL && fw_on.size() == 3ULL,
            "skipping functional ?mid keeps non-functional ?w collapsible (18 -> 3 ops)");

        auto sr = run_gbfs(t_on, guard);
        REQ(sr.status == SearchStatus::Solved, "func-witness task must solve");
        REQ(simulate_plan_on_task(t_off, sr.plan),
            "func-witness plan must execute validly on unprojected task");
    }
    std::cout << "[PASS] test_3c_split_gate_and_static_witness_projection\n";
}

// ============================================================================
// 5. Pillar 3D: Control-Variable-Pivoted Backward-h^2 (> 160k ops STRIPS)
// ============================================================================
void test_3d_ctrl_pivoted_bwd_h2() {
    // Build a > 160,000-op STRIPS split-transaction task (bypassing full h^2!) with:
    //  - Exact-1 control variable C of size 19: (procnone) + 18 (do_k) states
    //  - C-gated argument register G: (arg_0 .. arg_99), active ONLY during (do_*) states!
    //  - Good reaction chain: procnone -> do_0(arg_a) -> do_1(arg_a) -> procnone + (goal_ok)
    //    where ONLY arg_0 can advance do_0 -> do_1 (so (do_0, arg_1..arg_99) are backward-dead!)
    //  - Dead reaction chain: procnone -> do_dead_0(arg_a) -> do_dead_1(arg_a) with NO exit back
    //    to procnone! So (do_dead_0) and (do_dead_1) are dead-end units!
    //  - Filler reactions do_2..do_15 with 12,000 ops each -> total ~168,200 ops (> 160k)!
    auto build_large_ctrl_task = [](bool solvable) -> Task {
        Task t;
        const int procnone = add_fact(t, "(procnone)", true);
        int do_st[18];
        for (int k = 0; k < 18; ++k) {
            do_st[k] = add_fact(t, "(do_" + std::to_string(k) + ")", false);
        }
        int arg[100];
        for (int a = 0; a < 100; ++a) {
            arg[a] = add_fact(t, "(arg " + std::to_string(a) + ")", false);
        }
        const int tok_ready = add_fact(t, "(tok-ready)", true);
        const int goal_ok = add_fact(t, "(goal-ok)", false);
        // Ensure N > 4096 so full h^2 (use_v26_h2) bails out above 160k ops,
        // genuinely exercising run_ctrl_pivoted_bwd_h2 (as in organic-synthesis-split/p18).
        for (int pad = 0; pad < 4200; ++pad) {
            add_fact(t, "(pad " + std::to_string(pad) + ")", false);
        }
        t.goal_pos = {procnone, goal_ok};

        // Good reaction (do_0 -> do_1 -> procnone + goal_ok):
        // Step 1: procnone -> do_0 + arg[a] for all a in 0..99
        for (int a = 0; a < 100; ++a) {
            add_op(t, "good-s1-" + std::to_string(a), {procnone, tok_ready}, {do_st[0], arg[a]},
                   {procnone});
        }
        // Step 2: ONLY arg[0] can transition do_0 -> do_1 (if solvable)!
        if (solvable) {
            add_op(t, "good-s2-0", {do_st[0], arg[0]}, {do_st[1]}, {do_st[0]});
            add_op(t, "good-s3-0", {do_st[1], arg[0]}, {procnone, goal_ok}, {do_st[1], arg[0]});
        }

        // Dead-end trap reaction (do_16 -> do_17, NEVER returns to procnone!):
        for (int a = 0; a < 50; ++a) {
            add_op(t, "trap-s1-" + std::to_string(a), {procnone}, {do_st[16], arg[a]}, {procnone});
            add_op(t, "trap-s2-" + std::to_string(a), {do_st[16], arg[a]}, {do_st[17]},
                   {do_st[16]});
        }

        // Bulk reversible reactions do_2..do_15 (14 states * 12,000 ops = 168,000 ops -> > 160k!)
        for (int k = 2; k <= 15; ++k) {
            for (int a = 0; a < 100; ++a) {
                for (int copy = 0; copy < 60; ++copy) {
                    add_op(t, "fill-s1", {procnone}, {do_st[k], arg[a]}, {procnone});
                    add_op(t, "fill-s2", {do_st[k], arg[a]}, {procnone}, {do_st[k], arg[a]});
                }
            }
        }
        return t;
    };

    // 5a. Solvable >160k-op task:
    {
        Task t_off = build_large_ctrl_task(/*solvable=*/true);
        REQ(t_off.operators.size() > 160000ULL && t_off.operators.size() <= 550000ULL,
            "task must sit in (160k, 550k] window");
        ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(1500));

        H2Result h2_off = run_h2_pruning(t_off, guard, 3.0, true, true, true, true, true, true,
                                         true, true, /*use_v29_h2=*/false);
        REQ(!h2_off.computed, "use_v29_h2=false must bail out above 160k ops");

        Task t_on = build_large_ctrl_task(/*solvable=*/true);
        const std::size_t orig_ops = t_on.operators.size();
        H2Result h2_on = run_h2_pruning(t_on, guard, 3.0, true, true, true, true, true, true,
                                        true, true, /*use_v29_h2=*/true, /*use_v30_h2=*/false);
        REQ(h2_on.computed, "use_v29_h2=true must run ctrl-pivoted backward-h2!");
        REQ(!h2_on.proved_unsolvable, "solvable task must NOT be proved unsolvable!");
        REQ(t_on.operators.size() < orig_ops, "must prune backward-dead trap/arg operators");

        // Verify dead_end_units contains trap states do_16 and do_17, and NOT do_0/do_1/procnone!
        auto has_unit = [&](const std::string& nm) {
            for (int u : h2_on.dead_end_units) {
                if (t_on.fact_names[static_cast<std::size_t>(u)] == nm) return true;
            }
            return false;
        };
        REQ(has_unit("(do_16)") && has_unit("(do_17)"),
            "trap control states do_16 and do_17 must be emitted as dead_end_units");
        REQ(!has_unit("(procnone)") && !has_unit("(do_0)") && !has_unit("(do_1)"),
            "solvable control states must NEVER be in dead_end_units");

        // Verify dead_end_pairs catches (do_0, arg 5) and NEVER flags solvable (do_0, arg 0)!
        auto has_pair = [&](const std::string& n1, const std::string& n2) {
            for (const auto& [a, b] : h2_on.dead_end_pairs) {
                const auto& sa = t_on.fact_names[static_cast<std::size_t>(a)];
                const auto& sb = t_on.fact_names[static_cast<std::size_t>(b)];
                if ((sa == n1 && sb == n2) || (sa == n2 && sb == n1)) return true;
            }
            return false;
        };
        REQ(has_pair("(do_0)", "(arg 5)"),
            "dead pair ((do_0), (arg 5)) must be detected by ctrl-pivoted backward-h2!");
        REQ(!has_pair("(do_0)", "(arg 0)"),
            "solvable pair ((do_0), (arg 0)) must NEVER be marked dead!");
        REQ(!h2_on.mutex_groups.empty(), "must emit exact-1 control & C-gated mutex groups");

        // Verify pruned task still solves cleanly!
        auto sr = run_gbfs(t_on, guard);
        REQ(sr.status == SearchStatus::Solved, "pruned ctrl-pivoted task must solve cleanly");
        REQ(simulate_plan_on_task(t_off, sr.plan),
            "plan from ctrl-pivoted pruned task must be 100% valid on original task");
    }

    // 5b. Unsolvable >160k-op task:
    {
        Task t_unsol = build_large_ctrl_task(/*solvable=*/false);
        ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(1500));
        H2Result h2_u = run_h2_pruning(t_unsol, guard, 3.0, true, true, true, true, true, true,
                                       true, true, /*use_v29_h2=*/true);
        REQ(h2_u.computed && h2_u.proved_unsolvable,
            "ctrl-pivoted backward-h2 must prove unsolvable >160k-op task unsolvable!");
    }
    std::cout << "[PASS] test_3d_ctrl_pivoted_bwd_h2\n";
}

} // namespace

int main() {
    test_3a_resettable_lock_cover_soundness_and_multi_reset();
    test_3b_branch_subpotentials_and_disj_pre_landmarks();
    test_3b3_split_tx_staged_cut();
    test_3c_split_gate_and_static_witness_projection();
    test_3d_ctrl_pivoted_bwd_h2();
    std::cout << "ALL v0.29 Pillar 3 (pot-cover) unit tests PASSED!\n";
    return 0;
}
