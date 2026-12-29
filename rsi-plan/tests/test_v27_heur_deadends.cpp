#include "acyclic_deadends.hpp"
#include "decoupled.hpp"
#include "fdr.hpp"
#include "h2_mutexes.hpp"
#include "heuristic.hpp"
#include "landmarks.hpp"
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

std::vector<std::uint64_t> pack_state(const FDREncoder& fdr, const WorkingState& s) {
    std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(s, pk.data());
    return pk;
}

bool verify_plan_names(const Task& task, const std::vector<std::string>& plan) {
    WorkingState ws = task.initial_state;
    WorkingState nxt(task.num_facts);
    std::vector<int> fired;
    for (const auto& step : plan) {
        int found = -1;
        for (std::size_t i = 0; i < task.operators.size(); ++i) {
            if (task.op_name(static_cast<int>(i)) == step &&
                task.is_applicable(task.operators[i], ws)) {
                found = static_cast<int>(i);
                break;
            }
        }
        if (found < 0) return false;
        task.apply(task.operators[static_cast<std::size_t>(found)], ws, nxt, fired);
        ws = nxt;
    }
    return task.is_goal(ws);
}

// ============================================================================
// 1. Sound Min-Distance Conserved-Resource Lower Bound (PotentialDeadEndDetector)
// ============================================================================
void test_potential_additive_dtg_bounds() {
    ResourceGuard guard(30.0);

    // 1a-1. Two independent goal variables each needing 3 units of conserved resource (6 > 5).
    {
        Task t;
        std::vector<int> r(6), a(4), b(4);
        for (int i = 0; i < 6; ++i) r[i] = add_fact(t, "res_" + std::to_string(i), i == 5);
        for (int i = 0; i < 4; ++i) a[i] = add_fact(t, "va_" + std::to_string(i), i == 0);
        for (int i = 0; i < 4; ++i) b[i] = add_fact(t, "vb_" + std::to_string(i), i == 0);
        t.goal_pos = {a[3], b[3]};

        for (int rf = 1; rf < 6; ++rf) {
            for (int i = 0; i < 3; ++i) {
                add_op(t, "adv_a_" + std::to_string(rf) + "_" + std::to_string(i),
                       {r[rf], a[i]}, {r[rf - 1], a[i + 1]}, {r[rf], a[i]});
                add_op(t, "adv_b_" + std::to_string(rf) + "_" + std::to_string(i),
                       {r[rf], b[i]}, {r[rf - 1], b[i + 1]}, {r[rf], b[i]});
            }
        }

        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det_v27(t, fdr, guard, true, true, true, true, true, true, true);
        REQ(det_v27.is_active(), "1a-1 detector should be active");
        auto pk0 = pack_state(fdr, t.initial_state);
        REQ(det_v27.matches_static(pk0.data()),
            "1a-1 two independent goal vars (3+3=6 > 5) must be statically dead end");
    }

    // 1a-2. >64 independent goal variables (70 vars, budget 69 vs 70) + var_static_pot_mask_ check.
    {
        auto build_many_vars_task = [](int init_res, int num_gvars) {
            Task t;
            std::vector<int> r(static_cast<std::size_t>(init_res + 1));
            for (int i = 0; i <= init_res; ++i) {
                r[static_cast<std::size_t>(i)] =
                    add_fact(t, "res_" + std::to_string(i), i == init_res);
            }
            std::vector<int> g0(static_cast<std::size_t>(num_gvars));
            std::vector<int> g1(static_cast<std::size_t>(num_gvars));
            for (int k = 0; k < num_gvars; ++k) {
                g0[static_cast<std::size_t>(k)] = add_fact(t, "v" + std::to_string(k) + "_0", true);
                g1[static_cast<std::size_t>(k)] = add_fact(t, "v" + std::to_string(k) + "_1", false);
                t.goal_pos.push_back(g1[static_cast<std::size_t>(k)]);
            }
            // Extra unrelated variable to test matches_static_changed selectivity
            const int u0 = add_fact(t, "unrel_0", true);
            const int u1 = add_fact(t, "unrel_1", false);
            add_op(t, "flip_u", {u0}, {u1}, {u0});
            add_op(t, "unflip_u", {u1}, {u0}, {u1});

            for (int rf = 1; rf <= init_res; ++rf) {
                for (int k = 0; k < num_gvars; ++k) {
                    add_op(t, "adv_" + std::to_string(k) + "_" + std::to_string(rf),
                           {r[static_cast<std::size_t>(rf)], g0[static_cast<std::size_t>(k)]},
                           {r[static_cast<std::size_t>(rf - 1)], g1[static_cast<std::size_t>(k)]},
                           {r[static_cast<std::size_t>(rf)], g0[static_cast<std::size_t>(k)]});
                }
            }
            return std::tuple<Task, std::vector<int>, int>{std::move(t), std::move(g0), u0};
        };

        // Unsolvable: 70 independent goals, only 69 resource units
        {
            auto [t, g0, u0] = build_many_vars_task(69, 70);
            H2Result h2 = run_h2_pruning(t, guard);
            FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
            PotentialDeadEndDetector det_v26(t, fdr, guard, true, true, true, true, true, true, false);
            PotentialDeadEndDetector det_v27(t, fdr, guard, true, true, true, true, true, true, true);
            REQ(det_v27.is_active(), "1a-2 detector should be active");
            auto pk0 = pack_state(fdr, t.initial_state);
            REQ(!det_v26.matches_static(pk0.data()),
                "1a-2 legacy v0.26 dtg_bounds caps at 64 vars so 64 <= 69 should not static-prune");
            REQ(det_v27.matches_static(pk0.data()),
                "1a-2 v0.27 additive DTG group sums all 70 vars (70 > 69) and static-prunes");

            // 1d. Verify matches_static_changed fires for EVERY goal var (including vars > 64)
            for (int k = 0; k < 70; ++k) {
                const int gv = fdr.fact_to_var(g0[static_cast<std::size_t>(k)]);
                REQ(det_v27.matches_static_changed(pk0.data(), {gv}),
                    "1d var_static_pot_mask_ must cover every var in add_dtg_groups");
            }
            const int uv = fdr.fact_to_var(u0);
            REQ(!det_v27.matches_static_changed(pk0.data(), {uv}),
                "1d unrelated var must not trigger static check");
        }

        // Solvable: 70 independent goals, 70 resource units (must NOT false-prune!)
        {
            auto [t, g0, u0] = build_many_vars_task(70, 70);
            (void)g0;
            (void)u0;
            H2Result h2 = run_h2_pruning(t, guard);
            FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
            PotentialDeadEndDetector det_v27(t, fdr, guard, true, true, true, true, true, true, true);
            auto pk0 = pack_state(fdr, t.initial_state);
            REQ(!det_v27.matches_static(pk0.data()),
                "1a-2 solvable 70/70 task must NOT be statically pruned");
            REQ(!det_v27.is_dead_end(pk0.data()),
                "1a-2 solvable 70/70 task must NOT be declared dead end");
        }
    }

    // 1b-1. Coupled operator advances BOTH goal vars simultaneously (K = 2 -> ceil(6/2) = 3 <= 5, solvable!).
    {
        Task t;
        std::vector<int> r(6), a(4), b(4);
        for (int i = 0; i < 6; ++i) r[i] = add_fact(t, "res_" + std::to_string(i), i == 5);
        for (int i = 0; i < 4; ++i) a[i] = add_fact(t, "va_" + std::to_string(i), i == 0);
        for (int i = 0; i < 4; ++i) b[i] = add_fact(t, "vb_" + std::to_string(i), i == 0);
        t.goal_pos = {a[3], b[3]};

        for (int rf = 1; rf < 6; ++rf) {
            for (int i = 0; i < 3; ++i) {
                add_op(t, "adv_a_" + std::to_string(rf) + "_" + std::to_string(i),
                       {r[rf], a[i]}, {r[rf - 1], a[i + 1]}, {r[rf], a[i]});
                add_op(t, "adv_b_" + std::to_string(rf) + "_" + std::to_string(i),
                       {r[rf], b[i]}, {r[rf - 1], b[i + 1]}, {r[rf], b[i]});
                add_op(t, "adv_ab_" + std::to_string(rf) + "_" + std::to_string(i),
                       {r[rf], a[i], b[i]}, {r[rf - 1], a[i + 1], b[i + 1]},
                       {r[rf], a[i], b[i]});
            }
        }

        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det_v27(t, fdr, guard, true, true, true, true, true, true, true);
        auto pk0 = pack_state(fdr, t.initial_state);
        REQ(!det_v27.matches_static(pk0.data()),
            "1b-1 coupled K=2 solvable task must NOT be false-pruned statically");
        REQ(!det_v27.is_dead_end(pk0.data()),
            "1b-1 coupled K=2 solvable task must NOT be declared dead end");
    }

    // 1b-2. Pairwise-coupled triangle of 3 goal vars (each needs 3, K = 2 -> ceil(9/2) = 5):
    //       unsolvable with R = 4 (caught by v0.27 K=2 group, missed by v0.26 K=1!), solvable with R = 5.
    {
        auto build_triangle = [](int init_res) {
            Task t;
            std::vector<int> r(static_cast<std::size_t>(init_res + 1));
            for (int i = 0; i <= init_res; ++i) {
                r[static_cast<std::size_t>(i)] =
                    add_fact(t, "res_" + std::to_string(i), i == init_res);
            }
            std::vector<int> v[3];
            for (int c = 0; c < 3; ++c) {
                v[c].resize(4);
                for (int i = 0; i < 4; ++i) {
                    v[c][static_cast<std::size_t>(i)] = add_fact(
                        t, "vc" + std::to_string(c) + "_" + std::to_string(i), i == 0);
                }
                t.goal_pos.push_back(v[c][3]);
            }
            for (int rf = 1; rf <= init_res; ++rf) {
                const int r_cur = r[static_cast<std::size_t>(rf)];
                const int r_nxt = r[static_cast<std::size_t>(rf - 1)];
                for (int c = 0; c < 3; ++c) {
                    for (int i = 0; i < 3; ++i) {
                        add_op(t, "solo_" + std::to_string(c) + "_" + std::to_string(rf) + "_" +
                                      std::to_string(i),
                               {r_cur, v[c][static_cast<std::size_t>(i)]},
                               {r_nxt, v[c][static_cast<std::size_t>(i + 1)]},
                               {r_cur, v[c][static_cast<std::size_t>(i)]});
                    }
                }
                const int pairs[3][2] = {{0, 1}, {1, 2}, {0, 2}};
                for (int p = 0; p < 3; ++p) {
                    const int c1 = pairs[p][0];
                    const int c2 = pairs[p][1];
                    for (int i = 0; i < 3; ++i) {
                        for (int j = 0; j < 3; ++j) {
                            add_op(t, "pair_" + std::to_string(p) + "_" + std::to_string(rf) +
                                          "_" + std::to_string(i) + "_" + std::to_string(j),
                                   {r_cur, v[c1][static_cast<std::size_t>(i)],
                                    v[c2][static_cast<std::size_t>(j)]},
                                   {r_nxt, v[c1][static_cast<std::size_t>(i + 1)],
                                    v[c2][static_cast<std::size_t>(j + 1)]},
                                   {r_cur, v[c1][static_cast<std::size_t>(i)],
                                    v[c2][static_cast<std::size_t>(j)]});
                        }
                    }
                }
            }
            return t;
        };

        // R = 4 -> ceil(9/2) = 5 > 4 -> unsolvable!
        {
            Task t = build_triangle(4);
            H2Result h2 = run_h2_pruning(t, guard);
            FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
            PotentialDeadEndDetector det_v26(t, fdr, guard, true, true, true, true, true, true, false);
            PotentialDeadEndDetector det_v27(t, fdr, guard, true, true, true, true, true, true, true);
            auto pk0 = pack_state(fdr, t.initial_state);
            REQ(!det_v26.matches_static(pk0.data()),
                "1b-2 legacy v0.26 K=1 independent sets only see max=3 <= 4");
            REQ(det_v27.matches_static(pk0.data()),
                "1b-2 v0.27 K=2 coupled bound sees ceil(9/2)=5 > 4 and catches dead end");
        }

        // R = 5 -> solvable in 5 steps!
        {
            Task t = build_triangle(5);
            H2Result h2 = run_h2_pruning(t, guard);
            FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
            PotentialDeadEndDetector det_v27(t, fdr, guard, true, true, true, true, true, true, true);
            auto pk0 = pack_state(fdr, t.initial_state);
            REQ(!det_v27.matches_static(pk0.data()),
                "1b-2 solvable R=5 triangle must NOT be statically pruned");
            REQ(!det_v27.is_dead_end(pk0.data()),
                "1b-2 solvable R=5 triangle must NOT be declared dead end");
        }
    }

    // 1c. Conditional-effect soundness: advancing A also advances B via CE (plan cost 3 <= 5).
    {
        Task t;
        std::vector<int> r(6), a(4), b(4);
        for (int i = 0; i < 6; ++i) r[i] = add_fact(t, "res_" + std::to_string(i), i == 5);
        for (int i = 0; i < 4; ++i) a[i] = add_fact(t, "va_" + std::to_string(i), i == 0);
        for (int i = 0; i < 4; ++i) b[i] = add_fact(t, "vb_" + std::to_string(i), i == 0);
        const int trig = add_fact(t, "trig", true);
        t.goal_pos = {a[3], b[3]};

        for (int rf = 1; rf < 6; ++rf) {
            for (int i = 0; i < 3; ++i) {
                CondEffect ce;
                ce.pos_cond = {trig, b[i]};
                ce.adds = {b[i + 1]};
                ce.dels = {b[i]};
                add_op(t, "adv_a_ce_" + std::to_string(rf) + "_" + std::to_string(i),
                       {r[rf], a[i]}, {r[rf - 1], a[i + 1]}, {r[rf], a[i]}, {}, {ce});
                add_op(t, "adv_b_" + std::to_string(rf) + "_" + std::to_string(i),
                       {r[rf], b[i]}, {r[rf - 1], b[i + 1]}, {r[rf], b[i]});
            }
        }

        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det_v27(t, fdr, guard, true, true, true, true, true, true, true);
        auto pk0 = pack_state(fdr, t.initial_state);
        REQ(!det_v27.matches_static(pk0.data()),
            "1c conditional-effect solvable task must NOT be statically pruned");
        REQ(!det_v27.is_dead_end(pk0.data()),
            "1c conditional-effect solvable task must NOT be declared dead end");
    }

    std::cout << "[PASS] test_potential_additive_dtg_bounds\n";
}

// ============================================================================
// 2. Sound Bipartite / Hall Matching (AcyclicOneShotDeadEndDetector)
// ============================================================================
void test_acyclic_hall_matching() {
    ResourceGuard guard(30.0);

    // 2a-1. Classic Hall subset violation: 4 unit-demand vars & 4 providers (global supply 4 >= 4),
    //       where subset {X0, X1, X2} shares ONLY {S0, S1} (each individually has alive=2 > need=1!),
    //       while X3 can use {S0, S1, S2, S3} (single connected component, defeats global counting & UP).
    {
        auto build_hall_subset_task = [](bool solvable) {
            Task t;
            int x0[4], x1[4];
            for (int j = 0; j < 4; ++j) {
                x0[j] = add_fact(t, "x" + std::to_string(j) + "_0", true);
                x1[j] = add_fact(t, "x" + std::to_string(j) + "_1", false);
                t.goal_pos.push_back(x1[j]);
            }
            int s0[4], s1[4];
            for (int i = 0; i < 4; ++i) {
                s0[i] = add_fact(t, "s" + std::to_string(i) + "_0", true);
                s1[i] = add_fact(t, "s" + std::to_string(i) + "_1", false);
            }
            // X0, X1, X2 share only {S0, S1} when unsolvable; add S2->X2 when solvable.
            for (int i = 0; i < 2; ++i) {
                for (int j = 0; j < 3; ++j) {
                    add_op(t, "assign_" + std::to_string(i) + "_" + std::to_string(j),
                           {s0[i], x0[j]}, {s1[i], x1[j]}, {s0[i], x0[j]});
                }
            }
            if (solvable) {
                add_op(t, "assign_2_2", {s0[2], x0[2]}, {s1[2], x1[2]}, {s0[2], x0[2]});
            }
            // X3 can use any of {S0, S1, S2, S3}
            for (int i = 0; i < 4; ++i) {
                add_op(t, "assign_" + std::to_string(i) + "_3",
                       {s0[i], x0[3]}, {s1[i], x1[3]}, {s0[i], x0[3]});
            }
            return t;
        };

        // Unsolvable Hall subset {X0, X1, X2} -> {S0, S1}
        {
            Task t = build_hall_subset_task(false);
            H2Result h2 = run_h2_pruning(t, guard);
            FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
            AcyclicOneShotDeadEndDetector det_v26(t, fdr, guard, true, true, true, nullptr, false);
            AcyclicOneShotDeadEndDetector det_v27(t, fdr, guard, true, true, true, nullptr, true);
            REQ(det_v27.is_active(), "2a-1 detector should be active");
            auto pk0 = pack_state(fdr, t.initial_state);
            REQ(!det_v26.is_dead_end(pk0.data(), true),
                "2a-1 legacy v0.26 without Hall matching cannot catch proper-subset Hall violation");
            REQ(det_v27.is_dead_end(pk0.data(), true),
                "2a-1 v0.27 Hall matching must catch 3 unit demands sharing only 2 providers");
        }

        // Solvable (X2 also gets S2 -> perfect matching exists!)
        {
            Task t = build_hall_subset_task(true);
            H2Result h2 = run_h2_pruning(t, guard);
            FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
            AcyclicOneShotDeadEndDetector det_v27(t, fdr, guard, true, true, true, nullptr, true);
            auto pk0 = pack_state(fdr, t.initial_state);
            REQ(!det_v27.is_dead_end(pk0.data(), true),
                "2a-1 solvable 4-demand / 4-provider matching task must NOT be pruned");
        }
    }

    // 2a-2. Star-sibling collapsing: 4 unit demands {X0..X3} sharing branches of ONLY 3 star
    //       one-shot vars {M0, M1, M2} (each var has alive = 3 >= need + 2, defeating UP & 1-step
    //       probing, plus X4 with {M0_br4, S0, S1} so global supply >= 5).
    {
        Task t;
        int x0[5], x1[5];
        for (int j = 0; j < 5; ++j) {
            x0[j] = add_fact(t, "x" + std::to_string(j) + "_0", true);
            x1[j] = add_fact(t, "x" + std::to_string(j) + "_1", false);
            t.goal_pos.push_back(x1[j]);
        }
        int m[3][5];
        for (int s = 0; s < 3; ++s) {
            for (int d = 0; d < 5; ++d) {
                m[s][d] = add_fact(t, "m" + std::to_string(s) + "_" + std::to_string(d), d == 0);
            }
        }
        const int s0_0 = add_fact(t, "s0_0", true);
        const int s0_1 = add_fact(t, "s0_1", false);
        const int s1_0 = add_fact(t, "s1_0", true);
        const int s1_1 = add_fact(t, "s1_1", false);

        for (int s = 0; s < 3; ++s) {
            for (int j = 0; j < 4; ++j) {
                add_op(t, "m" + std::to_string(s) + "_br" + std::to_string(j + 1),
                       {m[s][0], x0[j]}, {m[s][j + 1], x1[j]}, {m[s][0], x0[j]});
            }
        }
        add_op(t, "m0_br4_x4", {m[0][0], x0[4]}, {m[0][4], x1[4]}, {m[0][0], x0[4]});
        add_op(t, "s0_x4", {s0_0, x0[4]}, {s0_1, x1[4]}, {s0_0, x0[4]});
        add_op(t, "s1_x4", {s1_0, x0[4]}, {s1_1, x1[4]}, {s1_0, x0[4]});

        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        AcyclicOneShotDeadEndDetector det_v26(t, fdr, guard, true, true, true, nullptr, false);
        AcyclicOneShotDeadEndDetector det_v27(t, fdr, guard, true, true, true, nullptr, true);
        auto pk0 = pack_state(fdr, t.initial_state);
        REQ(!det_v26.is_dead_end(pk0.data(), true),
            "2a-2 legacy v0.26 sees alive=3 (> need+1) per var and global supply >= 5");
        REQ(det_v27.is_dead_end(pk0.data(), true),
            "2a-2 v0.27 star-sibling collapsing maps M0..M2 branches to 3 RHS nodes for 4 demands -> catches dead end");
    }

    // 2b. Co-modification exclusion soundness: single operator modifies BOTH X0 and X1 simultaneously!
    {
        Task t;
        int x0[3], x1[3];
        for (int j = 0; j < 3; ++j) {
            x0[j] = add_fact(t, "x" + std::to_string(j) + "_0", true);
            x1[j] = add_fact(t, "x" + std::to_string(j) + "_1", false);
            t.goal_pos.push_back(x1[j]);
        }
        int s0[2], s1[2];
        for (int i = 0; i < 2; ++i) {
            s0[i] = add_fact(t, "s" + std::to_string(i) + "_0", true);
            s1[i] = add_fact(t, "s" + std::to_string(i) + "_1", false);
        }
        for (int i = 0; i < 2; ++i) {
            for (int j = 0; j < 3; ++j) {
                add_op(t, "solo_" + std::to_string(i) + "_" + std::to_string(j),
                       {s0[i], x0[j]}, {s1[i], x1[j]}, {s0[i], x0[j]});
            }
        }
        // Joint operator consuming s0 and advancing BOTH x0 and x1 -> solvable in 2 steps!
        add_op(t, "joint_01", {s0[0], x0[0], x0[1]}, {s1[0], x1[0], x1[1]},
               {s0[0], x0[0], x0[1]});

        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        AcyclicOneShotDeadEndDetector det_v27(t, fdr, guard, true, true, true, nullptr, true);
        auto pk0 = pack_state(fdr, t.initial_state);
        REQ(!det_v27.is_dead_end(pk0.data(), true),
            "2b co-modifying operator must exclude conflicting vars from hall_tvs_ (zero false dead ends)");
    }

    // 2c. Zero-one-shot transition soundness: X2 has a free transition consuming no one-shot -> solvable!
    {
        Task t;
        int x0[3], x1[3];
        for (int j = 0; j < 3; ++j) {
            x0[j] = add_fact(t, "x" + std::to_string(j) + "_0", true);
            x1[j] = add_fact(t, "x" + std::to_string(j) + "_1", false);
            t.goal_pos.push_back(x1[j]);
        }
        int s0[2], s1[2];
        for (int i = 0; i < 2; ++i) {
            s0[i] = add_fact(t, "s" + std::to_string(i) + "_0", true);
            s1[i] = add_fact(t, "s" + std::to_string(i) + "_1", false);
        }
        for (int i = 0; i < 2; ++i) {
            for (int j = 0; j < 3; ++j) {
                add_op(t, "use_" + std::to_string(i) + "_" + std::to_string(j),
                       {s0[i], x0[j]}, {s1[i], x1[j]}, {s0[i], x0[j]});
            }
        }
        add_op(t, "free_x2", {x0[2]}, {x1[2]}, {x0[2]});

        H2Result h2 = run_h2_pruning(t, guard);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        AcyclicOneShotDeadEndDetector det_v27(t, fdr, guard, true, true, true, nullptr, true);
        auto pk0 = pack_state(fdr, t.initial_state);
        REQ(!det_v27.is_dead_end(pk0.data(), true),
            "2c variable with zero-one-shot transition must NOT cause false dead end");
    }

    std::cout << "[PASS] test_acyclic_hall_matching\n";
}

// ============================================================================
// 3. Fast Zero-Alloc build_monotone_center_vars() & Decoupled op_seed / Hygiene
// ============================================================================
void test_decoupled_fast_mono_and_seed() {
    ResourceGuard guard(30.0);

    // Star-topology task:
    //  - Center hub H in {0..3}
    //  - Center monotone acyclic resource R in {0..7} (consumed by moving H, ALSO read by a leaf edge!)
    //  - 3 independent 1-var goal leaves L0, L1, L2 in {0..4} (state 4 = held/buffer, 0..3 = nodes)
    Task t;
    std::vector<int> hub(4), res(8);
    for (int i = 0; i < 4; ++i) hub[i] = add_fact(t, "h_" + std::to_string(i), i == 0);
    for (int i = 0; i < 8; ++i) res[i] = add_fact(t, "r_" + std::to_string(i), i == 7);

    std::vector<std::vector<int>> leaf(3, std::vector<int>(5));
    const int init_l[3] = {0, 1, 2};
    const int goal_l[3] = {3, 3, 0};
    for (int k = 0; k < 3; ++k) {
        for (int s = 0; s < 5; ++s) {
            leaf[static_cast<std::size_t>(k)][static_cast<std::size_t>(s)] = add_fact(
                t, "l" + std::to_string(k) + "_" + std::to_string(s), s == init_l[k]);
        }
        t.goal_pos.push_back(
            leaf[static_cast<std::size_t>(k)][static_cast<std::size_t>(goal_l[k])]);
    }

    // Center transitions moving hub along 0-1-2-3 while decrementing res (intentionally varying pre order)
    for (int a = 0; a < 4; ++a) {
        for (int b : {a - 1, a + 1}) {
            if (b < 0 || b >= 4) continue;
            for (int rf = 1; rf < 8; ++rf) {
                if ((rf & 1) == 0) {
                    add_op(t, "mv_" + std::to_string(a) + "_" + std::to_string(b) + "_" +
                                  std::to_string(rf),
                           {res[rf], hub[a]}, {res[rf - 1], hub[b]}, {res[rf], hub[a]});
                } else {
                    add_op(t, "mv_" + std::to_string(a) + "_" + std::to_string(b) + "_" +
                                  std::to_string(rf),
                           {hub[a], res[rf]}, {hub[b], res[rf - 1]}, {hub[a], res[rf]});
                }
            }
        }
    }
    // Leaf transitions: pick/drop at hub location; leaf 2 pick also requires res >= 1 (exercises LeafResSig!)
    for (int k = 0; k < 3; ++k) {
        const auto& lv = leaf[static_cast<std::size_t>(k)];
        for (int loc = 0; loc < 4; ++loc) {
            if (k == 2) {
                for (int rf = 1; rf < 8; ++rf) {
                    add_op(t, "take_" + std::to_string(k) + "_" + std::to_string(loc) + "_" +
                                  std::to_string(rf),
                           {res[rf], hub[loc], lv[static_cast<std::size_t>(loc)]}, {lv[4]},
                           {lv[static_cast<std::size_t>(loc)]});
                }
            } else {
                add_op(t, "take_" + std::to_string(k) + "_" + std::to_string(loc),
                       {hub[loc], lv[static_cast<std::size_t>(loc)]}, {lv[4]},
                       {lv[static_cast<std::size_t>(loc)]});
            }
            add_op(t, "put_" + std::to_string(k) + "_" + std::to_string(loc),
                   {hub[loc], lv[4]}, {lv[static_cast<std::size_t>(loc)]}, {lv[4]});
        }
    }

    H2Result h2 = run_h2_pruning(t, guard);
    FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
    LandmarkGraph lm(t, guard, &fdr, h2.computed ? &h2 : nullptr);

    DecoupledEngine eng_v26(t, fdr, lm, guard, true, nullptr, nullptr, true, true, true, true,
                            0.0, true, false);
    DecoupledEngine eng_v27(t, fdr, lm, guard, true, nullptr, nullptr, true, true, true, true,
                            0.0, true, true);

    REQ(eng_v26.is_active() && eng_v27.is_active(), "3 both decoupled engines must be active");
    REQ(eng_v26.num_monotone_center_vars() >= 1, "3 monotone center var should be discovered");
    REQ(eng_v27.num_monotone_center_vars() == eng_v26.num_monotone_center_vars(),
        "3 monotone center var count must match legacy exactly");

    const int r_var = fdr.fact_to_var(res[0]);
    const int r_dom = fdr.var_domain_size(r_var);
    for (int v = 0; v < fdr.num_vars(); ++v) {
        const int ds = fdr.var_domain_size(v);
        for (int a = 0; a < ds; ++a) {
            for (int b = 0; b < ds; ++b) {
                REQ(eng_v27.monotone_var_dominates(v, a, b) ==
                        eng_v26.monotone_var_dominates(v, a, b),
                    "3 fast zero-alloc mono dominance bits must match legacy bit-for-bit");
            }
        }
    }
    // Specifically verify higher resource value dominates lower value on r_var
    // (on bipartite 0-1-2-3 with h^2 pruning, res[4] and res[2] share parity and res[4] dominates res[2])
    const int val_hi = fdr.fact_to_val(res[4]);
    const int val_lo = fdr.fact_to_val(res[2]);
    REQ(r_dom == 8 && eng_v27.monotone_var_dominates(r_var, val_hi, val_lo),
        "3 higher monotone resource value must dominate lower value");
    REQ(!eng_v27.monotone_var_dominates(r_var, val_lo, val_hi),
        "3 lower monotone resource value must NOT dominate higher value");

    // Verify DecoupledEngine::run solves cleanly with op_seed = 0, op_seed != 0, and use_v27_dec = false
    for (std::uint64_t seed : {0ULL, 1ULL, 42ULL, 0xdeadbeefULL}) {
        DecoupledOptions opts;
        opts.use_v27_dec = true;
        opts.op_seed = seed;
        opts.deadline_sec = guard.elapsed_sec() + 5.0;
        SearchResult sr;
        const bool done = eng_v27.run(t.initial_state, opts, sr);
        REQ(done && sr.status == SearchStatus::Solved, "3 decoupled run with op_seed must solve");
        REQ(verify_plan_names(t, sr.plan), "3 decoupled plan must self-verify");
    }
    {
        DecoupledOptions opts;
        opts.use_v27_dec = false;
        opts.op_seed = 42ULL;
        opts.deadline_sec = guard.elapsed_sec() + 5.0;
        SearchResult sr;
        const bool done = eng_v26.run(t.initial_state, opts, sr);
        REQ(done && sr.status == SearchStatus::Solved, "3 legacy decoupled run must solve");
        REQ(verify_plan_names(t, sr.plan), "3 legacy decoupled plan must self-verify");
    }

    std::cout << "[PASS] test_decoupled_fast_mono_and_seed\n";
}

// ============================================================================
// 4. Stamped / Dirty-Reset Heuristic::evaluate() Exact Parity (use_v27_rpg)
// ============================================================================
void check_heur_parity(const Task& t,
                       const std::vector<WorkingState>& states,
                       ResourceGuard& guard,
                       const char* label) {
    Heuristic h_v26(t, false, true, true, true, true, false, true, &guard, false);
    Heuristic h_v27(t, false, true, true, true, true, false, true, &guard, true);
    REQ(h_v26.uses_h_add() && h_v27.uses_h_add(), "4 both heuristics should use h_add");

    std::vector<int> pref26, pref27, rp26, rp27;
    for (std::size_t si = 0; si < states.size(); ++si) {
        const double v26 = h_v26.evaluate(states[si], guard, pref26, &rp26);
        const double v27 = h_v27.evaluate(states[si], guard, pref27, &rp27);
        const bool inf26 = std::isinf(v26);
        const bool inf27 = std::isinf(v27);
        if (inf26 != inf27 || (!inf26 && v26 != v27)) {
            std::cerr << "FAIL " << label << " state " << si << ": h26=" << v26
                      << " vs h27=" << v27 << "\n";
            std::exit(1);
        }
        REQ(pref26 == pref27, "4 preferred operators must match identically");
        REQ(rp26 == rp27, "4 relaxed plan operators must match identically");
    }
}

void test_heuristic_stamped_reset_parity() {
    ResourceGuard guard(30.0);

    // 4a. High-fact (> 4096 facts) STRIPS task: triggers hadd_stamped_ under v27 vs full fill under v26.
    {
        Task t;
        constexpr int kNumFacts = 4500;
        std::vector<int> f(static_cast<std::size_t>(kNumFacts));
        for (int i = 0; i < kNumFacts; ++i) {
            f[static_cast<std::size_t>(i)] = add_fact(t, "p_" + std::to_string(i), i == 0 || i == 100);
        }
        t.goal_pos = {f[15], f[115]};

        // Two independent chains 0->15 and 100->115, plus shortcut edges & distractor ops across 4500 facts
        for (int i = 0; i < 15; ++i) {
            add_op(t, "c1_" + std::to_string(i), {f[static_cast<std::size_t>(i)]},
                   {f[static_cast<std::size_t>(i + 1)]}, {f[static_cast<std::size_t>(i)]});
            add_op(t, "c2_" + std::to_string(i), {f[static_cast<std::size_t>(100 + i)]},
                   {f[static_cast<std::size_t>(101 + i)]}, {f[static_cast<std::size_t>(100 + i)]});
        }
        add_op(t, "skip_c1", {f[2], f[102]}, {f[6]}, {});
        for (int i = 200; i < kNumFacts - 1; i += 2) {
            add_op(t, "d_" + std::to_string(i), {f[static_cast<std::size_t>(i)]},
                   {f[static_cast<std::size_t>(i + 1)]}, {});
        }

        std::vector<WorkingState> states;
        // Diverse sequence: initial, intermediate, dead-end, goal, back to initial, multi-fact
        states.push_back(t.initial_state);
        {
            WorkingState s(t.num_facts);
            s.set(f[3]);
            s.set(f[105]);
            states.push_back(s);
        }
        {
            WorkingState s(t.num_facts);
            s.set(f[200]); // dead end: neither chain reachable
            states.push_back(s);
        }
        {
            WorkingState s(t.num_facts);
            s.set(f[15]);
            s.set(f[115]); // goal
            states.push_back(s);
        }
        {
            WorkingState s(t.num_facts);
            s.set(f[2]);
            s.set(f[102]); // triggers skip_c1
            states.push_back(s);
        }
        states.push_back(t.initial_state);
        {
            WorkingState s(t.num_facts);
            s.set(f[0]); // only chain 1 reachable -> dead end
            states.push_back(s);
        }
        {
            WorkingState s(t.num_facts);
            s.set(f[10]);
            s.set(f[110]);
            states.push_back(s);
        }

        check_heur_parity(t, states, guard, "4a-high-fact-strips");
    }

    // 4b. Negative-precondition task with > 2500 facts.
    {
        Task t;
        constexpr int kNumFacts = 2600;
        std::vector<int> f(static_cast<std::size_t>(kNumFacts));
        for (int i = 0; i < kNumFacts; ++i) {
            f[static_cast<std::size_t>(i)] = add_fact(t, "np_" + std::to_string(i), i == 0 || i == 1);
        }
        t.goal_pos = {f[4]};
        t.goal_neg = {f[1]};

        add_op(t, "clear_1", {f[1]}, {f[2]}, {f[1]});
        add_op(t, "step_23", {f[0], f[2]}, {f[3]}, {}, {f[1]});
        add_op(t, "step_34", {f[3]}, {f[4]}, {}, {f[1]});
        add_op(t, "block_dead", {f[1]}, {f[5]}, {f[0]});

        std::vector<WorkingState> states;
        states.push_back(t.initial_state);
        {
            WorkingState s(t.num_facts);
            s.set(f[0]);
            s.set(f[2]);
            states.push_back(s);
        }
        {
            WorkingState s(t.num_facts);
            s.set(f[1]);
            s.set(f[5]); // f[0] gone -> step_23 unreachable -> dead end
            states.push_back(s);
        }
        {
            WorkingState s(t.num_facts);
            s.set(f[3]);
            states.push_back(s);
        }
        states.push_back(t.initial_state);

        check_heur_parity(t, states, guard, "4b-neg-pre-high-fact");
    }

    // 4c. Conditional-effect + complex extra_cond (Or/And) task with > 2500 facts:
    //     explicitly tests stale complex-rop wakeup protection across consecutive evaluations!
    {
        Task t;
        constexpr int kNumFacts = 2600;
        std::vector<int> f(static_cast<std::size_t>(kNumFacts));
        for (int i = 0; i < kNumFacts; ++i) {
            f[static_cast<std::size_t>(i)] = add_fact(t, "ce_" + std::to_string(i), i == 0 || i == 1);
        }
        t.goal_pos = {f[6]};

        // Extra cond: (or f[2] f[3])
        const int n_a2 = static_cast<int>(t.cond_nodes.size());
        t.cond_nodes.push_back(CondNode{CondNode::Kind::Atom, f[2], {}});
        const int n_a3 = static_cast<int>(t.cond_nodes.size());
        t.cond_nodes.push_back(CondNode{CondNode::Kind::Atom, f[3], {}});
        const int n_or = static_cast<int>(t.cond_nodes.size());
        t.cond_nodes.push_back(CondNode{CondNode::Kind::Or, -1, {n_a2, n_a3}});

        add_op(t, "make_2", {f[0]}, {f[2]}, {});
        add_op(t, "make_3", {f[1]}, {f[3]}, {});

        // Op requiring flat pre {f[0], f[1]} AND extra_cond (or f[2] f[3]) via CE
        {
            CondEffect ce;
            ce.pos_cond = {f[0], f[1]};
            ce.extra_cond = n_or;
            ce.adds = {f[5]};
            add_op(t, "complex_ce_op", {f[0]}, {f[4]}, {}, {}, {ce});
        }
        // Zero-pre complex op requiring only (or f[2] f[3])
        {
            GroundOperator op;
            const std::string name = "zero_pre_complex";
            op.name_offset = static_cast<std::uint32_t>(t.op_name_pool.size());
            op.name_len = static_cast<std::uint32_t>(name.size());
            t.op_name_pool.insert(t.op_name_pool.end(), name.begin(), name.end());
            op.cost = 1.0;
            op.extra_cond = n_or;
            op.add_effects = {f[7]};
            t.operators.push_back(std::move(op));
        }
        add_op(t, "finish", {f[5], f[7]}, {f[6]}, {});

        std::vector<WorkingState> states;
        // Eval 1: f[0], f[1] true -> complex_ce_op reaches unsat==0 and fires!
        states.push_back(t.initial_state);
        // Eval 2: ONLY f[1] true (f[0] FALSE!) -> complex_ce_op has flat pre f[0] unsat,
        //         even though (or f[2] f[3]) becomes true via make_3 -> MUST NOT fire stale unsat==0!
        {
            WorkingState s(t.num_facts);
            s.set(f[1]);
            states.push_back(s);
        }
        // Eval 3: f[0], f[1], f[2] all true -> complex_ce_op fires immediately
        {
            WorkingState s(t.num_facts);
            s.set(f[0]);
            s.set(f[1]);
            s.set(f[2]);
            states.push_back(s);
        }
        // Eval 4: back to dead end (only f[3] true)
        {
            WorkingState s(t.num_facts);
            s.set(f[3]);
            states.push_back(s);
        }
        // Eval 5: back to initial
        states.push_back(t.initial_state);

        check_heur_parity(t, states, guard, "4c-ce-complex-high-fact");
    }

    // 4d. High-fact (> 9000 facts) task with non-replenishable resource + extra precondition
    //     (exercises pool.need_rpg_fixpoint cap at <= 8192 under use_v27_rpg = true).
    {
        Task t;
        constexpr int kNumFacts = 9000;
        std::vector<int> f(static_cast<std::size_t>(kNumFacts));
        for (int i = 0; i < kNumFacts; ++i) {
            f[static_cast<std::size_t>(i)] =
                add_fact(t, "hf_" + std::to_string(i), i == 0 || i == 1 || i == 2);
        }
        t.goal_pos = {f[10], f[11]};
        // f[1], f[2] are never-added consumable resources; f[0] enables reaching f[5]
        add_op(t, "prep", {f[0]}, {f[5]}, {});
        add_op(t, "consume_1", {f[1], f[5]}, {f[10]}, {f[1]});
        add_op(t, "consume_2", {f[2], f[5]}, {f[11]}, {f[2]});

        Heuristic h_v26(t, false, true, true, true, true, false, true, &guard, false);
        Heuristic h_v27(t, false, true, true, true, true, false, true, &guard, true);
        std::vector<int> pref26, pref27;
        const double v26 = h_v26.evaluate(t.initial_state, guard, pref26);
        const double v27 = h_v27.evaluate(t.initial_state, guard, pref27);
        REQ(!std::isinf(v27) && v27 == v26, "4d >9k-fact solvable state must match h_FF exactly");
        REQ(pref26 == pref27, "4d >9k-fact preferred ops must match exactly");
    }

    std::cout << "[PASS] test_heuristic_stamped_reset_parity\n";
}

// ============================================================================
// 5. Pass-2 Potential Dead-Ends: agg_pot Ordering, Q_RES Onboard Cargo, & Sound MSF Fast-Skip
// ============================================================================
struct SyntheticFleetTask {
    Task task;
    int num_locs = 0;
    int num_cars = 0;
    int cap = 0;
    int num_items = 0;
    std::vector<std::vector<int>> res_f;      // [loc][lvl]
    std::vector<std::vector<int>> car_f;      // [car][loc]
    std::vector<std::vector<int>> cap_f;      // [car][rem_cap]
    std::vector<std::vector<int>> item_loc_f; // [item][loc]
    std::vector<std::vector<int>> item_car_f; // [item][car]
};

SyntheticFleetTask build_synthetic_fleet_task(
    int num_locs,
    const std::vector<std::pair<int, int>>& edges,
    const std::vector<int>& init_res,
    int max_res,
    int num_cars,
    int cap,
    const std::vector<int>& init_car_loc,
    const std::vector<int>& init_item_loc,
    const std::vector<int>& goal_item_loc) {
    SyntheticFleetTask ft;
    ft.num_locs = num_locs;
    ft.num_cars = num_cars;
    ft.cap = cap;
    ft.num_items = static_cast<int>(init_item_loc.size());
    Task& t = ft.task;

    ft.res_f.resize(static_cast<std::size_t>(num_locs));
    for (int l = 0; l < num_locs; ++l) {
        ft.res_f[static_cast<std::size_t>(l)].resize(static_cast<std::size_t>(max_res + 1));
        for (int r = 0; r <= max_res; ++r) {
            ft.res_f[static_cast<std::size_t>(l)][static_cast<std::size_t>(r)] = add_fact(
                t, "locres_" + std::to_string(l) + "_" + std::to_string(r),
                r == init_res[static_cast<std::size_t>(l)]);
        }
    }

    ft.car_f.resize(static_cast<std::size_t>(num_cars));
    ft.cap_f.resize(static_cast<std::size_t>(num_cars));
    for (int k = 0; k < num_cars; ++k) {
        ft.car_f[static_cast<std::size_t>(k)].resize(static_cast<std::size_t>(num_locs));
        for (int l = 0; l < num_locs; ++l) {
            ft.car_f[static_cast<std::size_t>(k)][static_cast<std::size_t>(l)] = add_fact(
                t, "car_" + std::to_string(k) + "_at_" + std::to_string(l),
                l == init_car_loc[static_cast<std::size_t>(k)]);
        }
        ft.cap_f[static_cast<std::size_t>(k)].resize(static_cast<std::size_t>(cap + 1));
        for (int u = 0; u <= cap; ++u) {
            ft.cap_f[static_cast<std::size_t>(k)][static_cast<std::size_t>(u)] = add_fact(
                t, "cap_" + std::to_string(k) + "_" + std::to_string(u), u == cap);
        }
    }

    ft.item_loc_f.resize(static_cast<std::size_t>(ft.num_items));
    ft.item_car_f.resize(static_cast<std::size_t>(ft.num_items));
    for (int p = 0; p < ft.num_items; ++p) {
        ft.item_loc_f[static_cast<std::size_t>(p)].resize(static_cast<std::size_t>(num_locs));
        for (int l = 0; l < num_locs; ++l) {
            ft.item_loc_f[static_cast<std::size_t>(p)][static_cast<std::size_t>(l)] = add_fact(
                t, "item_" + std::to_string(p) + "_at_" + std::to_string(l),
                l == init_item_loc[static_cast<std::size_t>(p)]);
        }
        ft.item_car_f[static_cast<std::size_t>(p)].resize(static_cast<std::size_t>(num_cars));
        for (int k = 0; k < num_cars; ++k) {
            ft.item_car_f[static_cast<std::size_t>(p)][static_cast<std::size_t>(k)] =
                add_fact(t, "item_" + std::to_string(p) + "_in_" + std::to_string(k), false);
        }
        t.goal_pos.push_back(
            ft.item_loc_f[static_cast<std::size_t>(p)]
                         [static_cast<std::size_t>(goal_item_loc[static_cast<std::size_t>(p)])]);
    }

    // Move operators consuming 1 unit of origin location resource
    for (int k = 0; k < num_cars; ++k) {
        for (const auto& [u, v] : edges) {
            for (int r = 1; r <= max_res; ++r) {
                add_op(t,
                       "mv_" + std::to_string(k) + "_" + std::to_string(u) + "_" +
                           std::to_string(v) + "_" + std::to_string(r),
                       {ft.car_f[static_cast<std::size_t>(k)][static_cast<std::size_t>(u)],
                        ft.res_f[static_cast<std::size_t>(u)][static_cast<std::size_t>(r)]},
                       {ft.car_f[static_cast<std::size_t>(k)][static_cast<std::size_t>(v)],
                        ft.res_f[static_cast<std::size_t>(u)][static_cast<std::size_t>(r - 1)]},
                       {ft.car_f[static_cast<std::size_t>(k)][static_cast<std::size_t>(u)],
                        ft.res_f[static_cast<std::size_t>(u)][static_cast<std::size_t>(r)]});
            }
        }
    }

    // Load / unload operators coupled with carrier capacity
    for (int p = 0; p < ft.num_items; ++p) {
        for (int k = 0; k < num_cars; ++k) {
            for (int l = 0; l < num_locs; ++l) {
                for (int u = 1; u <= cap; ++u) {
                    add_op(t,
                           "ld_" + std::to_string(p) + "_" + std::to_string(k) + "_" +
                               std::to_string(l) + "_" + std::to_string(u),
                           {ft.car_f[static_cast<std::size_t>(k)][static_cast<std::size_t>(l)],
                            ft.item_loc_f[static_cast<std::size_t>(p)][static_cast<std::size_t>(l)],
                            ft.cap_f[static_cast<std::size_t>(k)][static_cast<std::size_t>(u)]},
                           {ft.item_car_f[static_cast<std::size_t>(p)][static_cast<std::size_t>(k)],
                            ft.cap_f[static_cast<std::size_t>(k)]
                                    [static_cast<std::size_t>(u - 1)]},
                           {ft.item_loc_f[static_cast<std::size_t>(p)][static_cast<std::size_t>(l)],
                            ft.cap_f[static_cast<std::size_t>(k)][static_cast<std::size_t>(u)]});
                }
                for (int u = 0; u < cap; ++u) {
                    add_op(t,
                           "ul_" + std::to_string(p) + "_" + std::to_string(k) + "_" +
                               std::to_string(l) + "_" + std::to_string(u),
                           {ft.car_f[static_cast<std::size_t>(k)][static_cast<std::size_t>(l)],
                            ft.item_car_f[static_cast<std::size_t>(p)][static_cast<std::size_t>(k)],
                            ft.cap_f[static_cast<std::size_t>(k)][static_cast<std::size_t>(u)]},
                           {ft.item_loc_f[static_cast<std::size_t>(p)][static_cast<std::size_t>(l)],
                            ft.cap_f[static_cast<std::size_t>(k)]
                                    [static_cast<std::size_t>(u + 1)]},
                           {ft.item_car_f[static_cast<std::size_t>(p)][static_cast<std::size_t>(k)],
                            ft.cap_f[static_cast<std::size_t>(k)][static_cast<std::size_t>(u)]});
                }
            }
        }
    }

    return ft;
}

WorkingState make_fleet_state(const SyntheticFleetTask& ft,
                              const std::vector<int>& res_lvls,
                              const std::vector<int>& car_locs,
                              const std::vector<int>& item_pos) {
    // item_pos[p] >= 0 => at location item_pos[p]; item_pos[p] <= -1 => onboard car (-item_pos[p]-1)
    WorkingState s(ft.task.num_facts);
    for (int l = 0; l < ft.num_locs; ++l) {
        s.set(ft.res_f[static_cast<std::size_t>(l)]
                      [static_cast<std::size_t>(res_lvls[static_cast<std::size_t>(l)])]);
    }
    std::vector<int> used(static_cast<std::size_t>(ft.num_cars), 0);
    for (int p = 0; p < ft.num_items; ++p) {
        const int ip = item_pos[static_cast<std::size_t>(p)];
        if (ip >= 0) {
            s.set(ft.item_loc_f[static_cast<std::size_t>(p)][static_cast<std::size_t>(ip)]);
        } else {
            const int k = -ip - 1;
            s.set(ft.item_car_f[static_cast<std::size_t>(p)][static_cast<std::size_t>(k)]);
            ++used[static_cast<std::size_t>(k)];
        }
    }
    for (int k = 0; k < ft.num_cars; ++k) {
        s.set(ft.car_f[static_cast<std::size_t>(k)]
                      [static_cast<std::size_t>(car_locs[static_cast<std::size_t>(k)])]);
        const int rem = std::max(0, ft.cap - used[static_cast<std::size_t>(k)]);
        s.set(ft.cap_f[static_cast<std::size_t>(k)][static_cast<std::size_t>(rem)]);
    }
    return s;
}

void test_v27_pass2_agg_ordering_onboard_and_msf_skip() {
    ResourceGuard guard(30.0);

    // 5a. agg_pot MUST be ordered BEFORE |S|=1 potentials, build an active global fleet, and
    //     skip redundant single-var |S|=1 fleets (while enable_v27=false preserves v0.26 order).
    {
        const int L = 5;
        std::vector<std::pair<int, int>> edges;
        for (int i = 0; i < L - 1; ++i) {
            edges.emplace_back(i, i + 1);
            edges.emplace_back(i + 1, i);
        }
        auto ft = build_synthetic_fleet_task(L, edges, {4, 4, 4, 4, 4}, 4, 2, 2, {0, 4}, {0, 4},
                                             {4, 0});
        H2Result h2 = run_h2_pruning(ft.task, guard);
        FDREncoder fdr(ft.task, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det_v26(ft.task, fdr, guard, true, true, true, true, true, true,
                                         false);
        PotentialDeadEndDetector det_v27(ft.task, fdr, guard, true, true, true, true, true, true,
                                         true);
        REQ(det_v26.is_active() && det_v27.is_active(), "5a both detectors must be active");

        const std::string s26 = det_v26.debug_summary();
        const std::string s27 = det_v27.debug_summary();
        REQ(s26.find("P0(|S|=1,") != std::string::npos,
            "5a toggle-off must preserve legacy v0.26 P0(|S|=1) ordering");
        const std::size_t p0_pos = s27.find("P0(|S|=5,");
        const std::size_t p1_pos = s27.find("P1(|S|=1,");
        REQ(p0_pos != std::string::npos && p1_pos != std::string::npos && p0_pos < p1_pos,
            "5a v0.27 must order multi-var agg_pot P0(|S|=5) BEFORE single-var P1(|S|=1)");
        const std::string p0_slice = s27.substr(p0_pos, p1_pos - p0_pos);
        REQ(p0_slice.find(",flt=") != std::string::npos,
            "5a v0.27 global agg_pot P0 must build an active fleet");

        auto pk0 = pack_state(fdr, ft.task.initial_state);
        int slack27 = 0;
        double frac27 = 0.0;
        const int lb27 = det_v27.eval_concrete_resource_lb(pk0.data(), &slack27, &frac27);
        REQ(lb27 >= 4 && slack27 < std::numeric_limits<int>::max() / 2,
            "5a v0.27 global agg_pot fleet must surface positive concrete resource LB and slack");
    }

    // 5b. Q_RES Onboard-Cargo Blind Spot Fix: unloading an onboard cargo at goal_loc MUST reduce
    //     out_frac_lb by exactly 0.25, while leaving integer lb / slack / dead-end detection intact.
    {
        const int L = 5;
        std::vector<std::pair<int, int>> edges;
        for (int i = 0; i < L - 1; ++i) {
            edges.emplace_back(i, i + 1);
            edges.emplace_back(i + 1, i);
        }
        auto ft = build_synthetic_fleet_task(L, edges, {5, 5, 5, 5, 5}, 5, 1, 2, {0}, {0, 0},
                                             {3, 4});
        H2Result h2 = run_h2_pruning(ft.task, guard);
        FDREncoder fdr(ft.task, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det_v26(ft.task, fdr, guard, true, true, true, true, true, true,
                                         false);
        PotentialDeadEndDetector det_v27(ft.task, fdr, guard, true, true, true, true, true, true,
                                         true);

        // Case 1: item 0 onboard carrier 0 AT goal_loc 3, while item 1 is still on ground at loc 0
        WorkingState s_onb = make_fleet_state(ft, {5, 5, 5, 5, 5}, {3}, {-1, 0});
        WorkingState s_unl = make_fleet_state(ft, {5, 5, 5, 5, 5}, {3}, {3, 0});
        auto pk_onb = pack_state(fdr, s_onb);
        auto pk_unl = pack_state(fdr, s_unl);

        int sl26_onb = 0, sl26_unl = 0, sl27_onb = 0, sl27_unl = 0;
        double fr26_onb = 0.0, fr26_unl = 0.0, fr27_onb = 0.0, fr27_unl = 0.0;
        const int lb26_onb = det_v26.eval_concrete_resource_lb(pk_onb.data(), &sl26_onb, &fr26_onb);
        const int lb26_unl = det_v26.eval_concrete_resource_lb(pk_unl.data(), &sl26_unl, &fr26_unl);
        const int lb27_onb = det_v27.eval_concrete_resource_lb(pk_onb.data(), &sl27_onb, &fr27_onb);
        const int lb27_unl = det_v27.eval_concrete_resource_lb(pk_unl.data(), &sl27_unl, &fr27_unl);

        REQ(lb26_onb > 0 && lb27_onb == lb26_onb && lb27_unl == lb26_unl && lb27_onb == lb27_unl,
            "5b integer lb must be identical before/after unload and match v0.26");
        REQ(sl26_onb == sl26_unl && sl27_onb == sl27_unl && sl27_onb == sl26_onb,
            "5b integer slack must be identical before/after unload and match v0.26 tightest slack");
        REQ(std::abs(fr26_onb - fr26_unl) < 1e-9,
            "5b toggle-off must preserve legacy v0.26 Delta frac == 0.0");
        REQ(std::abs((fr27_onb - fr27_unl) - 0.25) < 1e-9,
            "5b v0.27 unloading onboard cargo at goal_loc must drop out_frac_lb by exactly 0.25");

        // Case 1b: Loading an unloaded cargo away from its goal_loc must ALSO strictly decrease
        //          out_frac_lb by 0.25 (+0.50 -> +0.25) so Q_RES monotonically favors pickup->unload!
        WorkingState s_pre_load = make_fleet_state(ft, {5, 5, 5, 5, 5}, {0}, {3, 0});
        WorkingState s_post_load = make_fleet_state(ft, {5, 5, 5, 5, 5}, {0}, {3, -1});
        auto pk_pre = pack_state(fdr, s_pre_load);
        auto pk_post = pack_state(fdr, s_post_load);
        int sl_pre = 0, sl_post = 0;
        double fr_pre = 0.0, fr_post = 0.0;
        const int lb_pre = det_v27.eval_concrete_resource_lb(pk_pre.data(), &sl_pre, &fr_pre);
        const int lb_post = det_v27.eval_concrete_resource_lb(pk_post.data(), &sl_post, &fr_post);
        REQ(lb_pre == lb_post && sl_pre == sl_post,
            "5b-1b loading away from goal must preserve integer lb and slack");
        REQ(std::abs((fr_pre - fr_post) - 0.25) < 1e-9,
            "5b-1b loading unloaded cargo away from goal must drop out_frac_lb by exactly 0.25");

        // Case 2: Both items onboard at their own goal_loc (pot_lb == 0, 2 -> 1 -> 0 onboard)
        auto ft2 = build_synthetic_fleet_task(L, edges, {4, 4, 4, 4, 4}, 4, 1, 2, {3}, {0, 0},
                                              {3, 3});
        H2Result h2_2 = run_h2_pruning(ft2.task, guard);
        FDREncoder fdr2(ft2.task, guard, h2_2.computed ? &h2_2 : nullptr);
        PotentialDeadEndDetector det2(ft2.task, fdr2, guard, true, true, true, true, true, true,
                                      true);
        auto pk_2 = pack_state(fdr2, make_fleet_state(ft2, {4, 4, 4, 4, 4}, {3}, {-1, -1}));
        auto pk_1 = pack_state(fdr2, make_fleet_state(ft2, {4, 4, 4, 4, 4}, {3}, {3, -1}));
        auto pk_0 = pack_state(fdr2, make_fleet_state(ft2, {4, 4, 4, 4, 4}, {3}, {3, 3}));
        int sl2 = 0, sl1 = 0, sl0 = 0;
        double f2 = 0.0, f1 = 0.0, f0 = 0.0;
        REQ(det2.eval_concrete_resource_lb(pk_2.data(), &sl2, &f2) == 0, "5b-2 lb must stay 0");
        REQ(det2.eval_concrete_resource_lb(pk_1.data(), &sl1, &f1) == 0, "5b-2 lb must stay 0");
        REQ(det2.eval_concrete_resource_lb(pk_0.data(), &sl0, &f0) == 0, "5b-2 lb must stay 0");
        REQ(std::abs(f2 - 0.50) < 1e-9 && std::abs(f1 - 0.25) < 1e-9 && std::abs(f0 - 0.0) < 1e-9,
            "5b-2 unloading 2->1->0 onboard cargos at goal_loc must step frac_lb 0.50->0.25->0.00");

        // Case 3: Tight budget (budget == pot_lb == 0, slack == 0) with 2 onboard items at goal_loc:
        //         frac_lb == 0.50 > budget == 0, MUST NOT be declared dead end!
        auto pk_tight = pack_state(fdr2, make_fleet_state(ft2, {0, 0, 0, 0, 0}, {3}, {-1, -1}));
        int sl_t = 0;
        double f_t = 0.0;
        const int lb_t = det2.eval_concrete_resource_lb(pk_tight.data(), &sl_t, &f_t);
        REQ(lb_t == 0 && sl_t == 0 && std::abs(f_t - 0.50) < 1e-9,
            "5b-3 zero-budget state with onboard cargos already at goal_loc must remain solvable");
        REQ(!det2.matches_static(pk_tight.data()) && !det2.is_dead_end(pk_tight.data()),
            "5b-3 onboard frac_lb bonus must NEVER cause a false dead end");
    }

    // 5c. Sound Fast-Skip for compute_fleet_msf_lb (connected symmetric + disconnected asymmetric):
    //     100% bit-for-bit identical dead-end verdicts across loose, borderline, tight, exit-dead,
    //     and unreachable fleet states!
    {
        // (i) Connected symmetric 7-location path (sym_full_mst_2x = 12, max_finite_sym_dist = 6)
        const int L = 7;
        std::vector<std::pair<int, int>> edges;
        for (int i = 0; i < L - 1; ++i) {
            edges.emplace_back(i, i + 1);
            edges.emplace_back(i + 1, i);
        }
        auto ft = build_synthetic_fleet_task(L, edges, {8, 8, 8, 8, 8, 8, 8}, 8, 2, 2, {0, 6},
                                             {0, 2, 4, 6}, {6, 5, 1, 0});
        H2Result h2 = run_h2_pruning(ft.task, guard);
        FDREncoder fdr(ft.task, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det_v26(ft.task, fdr, guard, true, true, true, true, true, true,
                                         false);
        PotentialDeadEndDetector det_v27(ft.task, fdr, guard, true, true, true, true, true, true,
                                         true);

        const int car0_var = fdr.fact_to_var(ft.car_f[0][0]);
        struct FleetCase {
            std::vector<int> res;
            std::vector<int> cars;
            std::vector<int> items;
            int expected_dead; // 0 = alive, 1 = dead, -1 = check parity only
        };
        std::vector<FleetCase> cases = {
            // Very loose budget (total=56 >> sym_full_mst_2x=12): triggers O(1) MSF fast-skip!
            {{8, 8, 8, 8, 8, 8, 8}, {0, 6}, {0, 2, 4, 6}, 0},
            {{5, 5, 5, 5, 5, 5, 5}, {3, 3}, {1, 2, 4, 5}, 0},
            {{6, 6, 6, 6, 6, 6, 6}, {1, 5}, {-1, 2, -2, 6}, 0},
            // Borderline / tight budgets where MSF is decisive (budget <= msf_ub, exact MSF runs)
            // Pure-MSF boundary: cars at 3, items at {5,5,1,1} (goals {6,5,1,0}) =>
            // lb_dist=1, sum_d=2, all locs 1..5 exit-live, exact lb_msf = 6:
            //   budget=6 -> solvable (alive); budget=5 -> dead end caught ONLY by MSF!
            {{0, 1, 1, 2, 1, 1, 0}, {3, 3}, {5, 5, 1, 1}, 0},
            {{0, 1, 1, 1, 1, 1, 0}, {3, 3}, {5, 5, 1, 1}, 1},
            {{1, 1, 1, 1, 1, 1, 1}, {0, 0}, {6, 5, 1, 0}, 0},
            {{1, 0, 0, 1, 0, 0, 0}, {0, 3}, {1, 5, 1, 0}, 1},
            {{1, 1, 0, 0, 0, 0, 0}, {0, 0}, {0, 5, 1, 0}, 1},
            // Exit-dead zero-mobile-carrier state (num_v0 == 0, num_req > 0) despite HUGE budget!
            {{0, 8, 8, 8, 8, 8, 0}, {0, 6}, {2, 3, 4, 5}, 1},
            // Single mobile carrier, other trapped, huge budget (alive) vs unreachable target
            {{0, 8, 8, 8, 8, 8, 8}, {0, 6}, {2, 3, 4, 5}, 0},
            // Tight MSF boundary: 1 carrier at 3, items at 0 (goal 6) & 6 (goal 0)
            {{2, 2, 2, 2, 2, 2, 2}, {3, 3}, {0, 5, 1, 6}, -1},
            {{1, 1, 1, 2, 1, 1, 1}, {3, 3}, {0, 5, 1, 6}, -1},
            {{0, 1, 1, 2, 1, 1, 0}, {3, 3}, {0, 5, 1, 6}, 1},
        };

        for (std::size_t ci = 0; ci < cases.size(); ++ci) {
            const auto& fc = cases[ci];
            WorkingState s = make_fleet_state(ft, fc.res, fc.cars, fc.items);
            auto pk = pack_state(fdr, s);

            const bool m26 = det_v26.matches_static(pk.data());
            const bool m27 = det_v27.matches_static(pk.data());
            const bool mc26 = det_v26.matches_static_changed(pk.data(), {car0_var});
            const bool mc27 = det_v27.matches_static_changed(pk.data(), {car0_var});
            int sl26 = 0, sl27 = 0;
            double fr26 = 0.0, fr27 = 0.0;
            const int lb26 = det_v26.eval_concrete_resource_lb(pk.data(), &sl26, &fr26);
            const int lb27 = det_v27.eval_concrete_resource_lb(pk.data(), &sl27, &fr27);

            REQ(m27 == m26, "5c-i matches_static with MSF fast-skip must match v0.26 identically");
            REQ(mc27 == mc26,
                "5c-i matches_static_changed with MSF fast-skip must match v0.26 identically");
            REQ(m27 == (lb27 < 0),
                "5c-i dead_end_only=true fast-skip must match dead_end_only=false exact MSF");
            REQ((lb27 < 0) == (lb26 < 0), "5c-i resource LB dead-end verdict must match v0.26");
            if (lb27 >= 0) {
                REQ(lb27 == lb26 && sl27 >= sl26,
                    "5c-i non-dead-end integer lb must match v0.26 identically");
            }
            if (fc.expected_dead >= 0) {
                REQ(m27 == (fc.expected_dead != 0),
                    "5c-i state must match expected solvability verdict");
            }
        }
    }

    {
        // (ii) One-way bridged asymmetric fleet graph (all_pairs_reachable == false,
        //      symmetric_dist == false, yet initial state is solvable so h^2 keeps all edges!):
        //      SCC A: 0 -> 1 -> 2 -> 0 (1-way cycle), one-way bridge 2 -> 3, SCC B: 3 <-> 4 <-> 5.
        const int L = 6;
        std::vector<std::pair<int, int>> edges = {
            {0, 1}, {1, 2}, {2, 0}, {2, 3},
            {3, 4}, {4, 3}, {4, 5}, {5, 4}
        };
        auto ft = build_synthetic_fleet_task(L, edges, {8, 8, 8, 8, 8, 8}, 8, 1, 2, {0}, {0, 3},
                                             {2, 5});
        H2Result h2 = run_h2_pruning(ft.task, guard);
        FDREncoder fdr(ft.task, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det_v26(ft.task, fdr, guard, true, true, true, true, true, true,
                                         false);
        PotentialDeadEndDetector det_v27(ft.task, fdr, guard, true, true, true, true, true, true,
                                         true);

        // Huge budget (48 >> m * max_finite_sym_dist), yet carrier crossed 2->3 to loc 3
        // leaving item 0 stranded at loc 0 (d(3, 0) == kInfDist -> unreachable dead end!).
        {
            WorkingState s = make_fleet_state(ft, {8, 8, 8, 8, 8, 8}, {3}, {0, 3});
            auto pk = pack_state(fdr, s);
            REQ(det_v26.matches_static(pk.data()),
                "5c-ii v0.26 must catch unreachable one-way-bridge dead end");
            REQ(det_v27.matches_static(pk.data()),
                "5c-ii v0.27 MSF fast-skip must STILL catch unreachable SCC under huge budget");
            REQ(det_v27.eval_concrete_resource_lb(pk.data()) < 0,
                "5c-ii exact eval must agree on unreachable SCC");
        }
        // Carrier still at loc 0 (can deliver 0->2 then cross 2->3->5):
        // loose budget (alive) vs tight budget (dead end: needs >= 5 steps, only 1 total)!
        {
            WorkingState s_loose = make_fleet_state(ft, {8, 8, 8, 8, 8, 8}, {0}, {0, 3});
            WorkingState s_tight = make_fleet_state(ft, {1, 0, 0, 0, 0, 0}, {0}, {0, 5});
            auto pk_loose = pack_state(fdr, s_loose);
            auto pk_tight = pack_state(fdr, s_tight);
            REQ(!det_v26.matches_static(pk_loose.data()) &&
                    !det_v27.matches_static(pk_loose.data()),
                "5c-ii loose reachable directed state must be alive in both v0.26 and v0.27");
            REQ(det_v26.matches_static(pk_tight.data()) && det_v27.matches_static(pk_tight.data()),
                "5c-ii tight directed state must be dead end in both v0.26 and v0.27");
        }
    }

    std::cout << "[PASS] test_v27_pass2_agg_ordering_onboard_and_msf_skip\n";
}

} // namespace

int main() {
    test_potential_additive_dtg_bounds();
    test_acyclic_hall_matching();
    test_decoupled_fast_mono_and_seed();
    test_heuristic_stamped_reset_parity();
    test_v27_pass2_agg_ordering_onboard_and_msf_skip();
    std::cout << "ALL v0.27 Pillar 4 unit tests PASSED!\n";
    return 0;
}
