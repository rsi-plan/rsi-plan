#include "fdr.hpp"
#include "fixture_memory.hpp"
#include "h2_mutexes.hpp"
#include "landmarks.hpp"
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

// Helper to build a depth-2 staged carrier-token task with split-transaction carrier moves:
//   mode 0 = Case A (swim-s1 moves carrier tx_idle->tx_swim, swim-s2 consumes held full tank)
//   mode 1 = Case B (swim-s1 consumes held full tank tx_idle->tx_swim, swim-s2 moves carrier)
// If split_load == false, prepare/pick/drop are atomic (unsplit), testing automatic sc_tx_var discovery.
// If goal_requires_tx_idle == false, decomp/photo omit tx_idle precondition (tests Goal-Exit guard).
Task build_split_swim_staged_task(int nT,
                                  int swim_mode,
                                  bool split_load = true,
                                  bool goal_requires_tx_idle = true) {
    Task t;
    constexpr int nD = 2;
    constexpr int nL = 3; // l0 (L0), l1 (depth 1), l2 (depth 2)

    int d_surf[nD], d_done[nD], d_at[nD][nL], cap[nD][5];
    for (int d = 0; d < nD; ++d) {
        d_surf[d] = add_fact(t, "(surf d" + std::to_string(d) + ")", true);
        d_done[d] = add_fact(t, "(done d" + std::to_string(d) + ")", false);
        for (int l = 0; l < nL; ++l) {
            d_at[d][l] =
                add_fact(t, "(pos d" + std::to_string(d) + " l" + std::to_string(l) + ")", false);
        }
        for (int c = 0; c <= 4; ++c) {
            cap[d][c] =
                add_fact(t, "(cap d" + std::to_string(d) + " c" + std::to_string(c) + ")", c == 4);
        }
    }
    std::vector<int> stor(static_cast<std::size_t>(nT + 1));
    for (int i = 0; i <= nT; ++i) {
        stor[static_cast<std::size_t>(i)] =
            add_fact(t, "(stor s" + std::to_string(i) + ")", i == nT);
    }
    std::vector<int> full(static_cast<std::size_t>(nT));
    std::vector<int> unprep(static_cast<std::size_t>(nT));
    std::vector<std::array<int, nD>> held(static_cast<std::size_t>(nT));
    std::vector<std::array<int, nL>> t_at(static_cast<std::size_t>(nT));
    for (int i = 0; i < nT; ++i) {
        full[static_cast<std::size_t>(i)] = add_fact(t, "(full t" + std::to_string(i) + ")", false);
        unprep[static_cast<std::size_t>(i)] =
            add_fact(t, "(unprep t" + std::to_string(i) + ")", true);
        for (int d = 0; d < nD; ++d) {
            held[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)] = add_fact(
                t, "(held t" + std::to_string(i) + " d" + std::to_string(d) + ")", false);
        }
        for (int l = 0; l < nL; ++l) {
            t_at[static_cast<std::size_t>(i)][static_cast<std::size_t>(l)] = add_fact(
                t, "(t-at t" + std::to_string(i) + " l" + std::to_string(l) + ")", false);
        }
    }

    const int tx_idle = add_fact(t, "(tx-idle)", true);
    int tx_swim[nD];
    int tx_prep[nD], tx_pick[nD][nL], tx_drop[nD][nL];
    for (int d = 0; d < nD; ++d) {
        tx_swim[d] = add_fact(t, "(tx-swim d" + std::to_string(d) + ")", false);
        if (split_load) {
            tx_prep[d] = add_fact(t, "(tx-prep d" + std::to_string(d) + ")", false);
            for (int l = 0; l < nL; ++l) {
                tx_pick[d][l] = add_fact(
                    t, "(tx-pick d" + std::to_string(d) + " l" + std::to_string(l) + ")", false);
                tx_drop[d][l] = add_fact(
                    t, "(tx-drop d" + std::to_string(d) + " l" + std::to_string(l) + ")", false);
            }
        }
    }
    const int photo = add_fact(t, "(have-photo l2)", false);
    t.goal_pos = {photo, d_done[0], d_done[1]};

    for (int d = 0; d < nD; ++d) {
        if (split_load) {
            for (int c = 1; c <= 4; ++c) {
                add_op(t, "prep-s1 d" + std::to_string(d) + " c" + std::to_string(c),
                       {d_surf[d], cap[d][c], tx_idle}, {cap[d][c - 1], tx_prep[d]},
                       {cap[d][c], tx_idle});
            }
            for (int i = 0; i < nT; ++i) {
                for (int k = 1; k <= nT; ++k) {
                    add_op(t,
                           "prep-s2 d" + std::to_string(d) + " t" + std::to_string(i) + " k" +
                               std::to_string(k),
                           {stor[static_cast<std::size_t>(k)], unprep[static_cast<std::size_t>(i)],
                            tx_prep[d]},
                           {stor[static_cast<std::size_t>(k - 1)],
                            held[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)],
                            full[static_cast<std::size_t>(i)], tx_idle},
                           {stor[static_cast<std::size_t>(k)], unprep[static_cast<std::size_t>(i)],
                            tx_prep[d]});
                }
            }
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
                           {held[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)],
                            tx_drop[d][l]},
                           {t_at[static_cast<std::size_t>(i)][static_cast<std::size_t>(l)],
                            tx_idle},
                           {held[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)],
                            tx_drop[d][l]});
                    add_op(t,
                           "pick-s2 d" + std::to_string(d) + " l" + std::to_string(l) + " t" +
                               std::to_string(i),
                           {t_at[static_cast<std::size_t>(i)][static_cast<std::size_t>(l)],
                            tx_pick[d][l]},
                           {held[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)],
                            tx_idle},
                           {t_at[static_cast<std::size_t>(i)][static_cast<std::size_t>(l)],
                            tx_pick[d][l]});
                }
            }
        } else {
            for (int c = 1; c <= 4; ++c) {
                for (int i = 0; i < nT; ++i) {
                    for (int k = 1; k <= nT; ++k) {
                        add_op(t,
                               "prep d" + std::to_string(d) + " c" + std::to_string(c) + " t" +
                                   std::to_string(i) + " k" + std::to_string(k),
                               {d_surf[d], cap[d][c], stor[static_cast<std::size_t>(k)],
                                unprep[static_cast<std::size_t>(i)], tx_idle},
                               {cap[d][c - 1], stor[static_cast<std::size_t>(k - 1)],
                                held[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)],
                                full[static_cast<std::size_t>(i)]},
                               {cap[d][c], stor[static_cast<std::size_t>(k)],
                                unprep[static_cast<std::size_t>(i)]});
                    }
                }
            }
            for (int l = 0; l < nL; ++l) {
                for (int i = 0; i < nT; ++i) {
                    for (int c = 0; c < 4; ++c) {
                        add_op(t,
                               "drop d" + std::to_string(d) + " l" + std::to_string(l) + " c" +
                                   std::to_string(c) + " t" + std::to_string(i),
                               {d_at[d][l], cap[d][c],
                                held[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)],
                                tx_idle},
                               {cap[d][c + 1],
                                t_at[static_cast<std::size_t>(i)][static_cast<std::size_t>(l)]},
                               {cap[d][c],
                                held[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)]});
                    }
                    for (int c = 1; c <= 4; ++c) {
                        add_op(t,
                               "pick d" + std::to_string(d) + " l" + std::to_string(l) + " c" +
                                   std::to_string(c) + " t" + std::to_string(i),
                               {d_at[d][l], cap[d][c],
                                t_at[static_cast<std::size_t>(i)][static_cast<std::size_t>(l)],
                                tx_idle},
                               {cap[d][c - 1],
                                held[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)]},
                               {cap[d][c],
                                t_at[static_cast<std::size_t>(i)][static_cast<std::size_t>(l)]});
                    }
                }
            }
        }

        add_op(t, "enter d" + std::to_string(d), {d_surf[d], tx_idle}, {d_at[d][0]}, {d_surf[d]});
        if (goal_requires_tx_idle) {
            add_op(t, "decomp d" + std::to_string(d), {d_at[d][0], tx_idle}, {d_done[d]},
                   {d_at[d][0]});
        } else {
            add_op(t, "decomp d" + std::to_string(d), {d_at[d][0]}, {d_done[d]}, {d_at[d][0]});
        }

        // Split swim (Case A vs Case B)
        if (swim_mode == 0) {
            // Case A: swim-s1 moves carrier (tx_idle -> tx_swim[d], oc=0),
            //         swim-s2 consumes held full token of d (tx_swim[d] -> tx_idle, oc=1).
            for (int l = 0; l < nL; ++l) {
                for (int nl : {l - 1, l + 1}) {
                    if (nl < 0 || nl >= nL) continue;
                    add_op(t,
                           "swim-s1 d" + std::to_string(d) + " l" + std::to_string(l) + " l" +
                               std::to_string(nl),
                           {d_at[d][l], tx_idle}, {d_at[d][nl], tx_swim[d]}, {d_at[d][l], tx_idle});
                }
            }
            for (int i = 0; i < nT; ++i) {
                add_op(t, "swim-s2 d" + std::to_string(d) + " t" + std::to_string(i),
                       {held[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)],
                        full[static_cast<std::size_t>(i)], tx_swim[d]},
                       {tx_idle}, {full[static_cast<std::size_t>(i)], tx_swim[d]});
            }
        } else {
            // Case B: swim-s1 consumes held full token of d (tx_idle -> tx_swim[d], oc=1),
            //         swim-s2 moves carrier (tx_swim[d] -> tx_idle, oc=0).
            for (int i = 0; i < nT; ++i) {
                add_op(t, "swim-s1 d" + std::to_string(d) + " t" + std::to_string(i),
                       {held[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)],
                        full[static_cast<std::size_t>(i)], tx_idle},
                       {tx_swim[d]}, {full[static_cast<std::size_t>(i)], tx_idle});
            }
            for (int l = 0; l < nL; ++l) {
                for (int nl : {l - 1, l + 1}) {
                    if (nl < 0 || nl >= nL) continue;
                    add_op(t,
                           "swim-s2 d" + std::to_string(d) + " l" + std::to_string(l) + " l" +
                               std::to_string(nl),
                           {d_at[d][l], tx_swim[d]}, {d_at[d][nl], tx_idle},
                           {d_at[d][l], tx_swim[d]});
                }
            }
        }

        for (int i = 0; i < nT; ++i) {
            std::vector<int> ppre = {
                d_at[d][2], held[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)],
                full[static_cast<std::size_t>(i)]};
            if (goal_requires_tx_idle) ppre.push_back(tx_idle);
            add_op(t, "photo d" + std::to_string(d) + " t" + std::to_string(i), std::move(ppre),
                   {photo}, {full[static_cast<std::size_t>(i)]});
        }
    }
    return t;
}

// ============================================================================
// 1. Pillar 1: Split-Transaction Carrier-Move Cost Lifting in StagedCutInfo
//    (Case A, Case B, unsplit-load auto-tx discovery, transient-state safety,
//     and Goal-Exit soundness guard)
// ============================================================================
void test_1_split_tx_staged_cut_case_a_and_b() {
    ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(1024));

    // 1a. Case A (split load + split swim): 6-tank unsolvable vs 8-tank solvable
    {
        Task t6 = build_split_swim_staged_task(/*nT=*/6, /*swim_mode=*/0, /*split_load=*/true);
        H2Result h2_6 = run_h2_pruning(t6, guard, 2.0, true, true, true, true, true, true, true,
                                       true, true);
        FDREncoder fdr6(t6, guard, h2_6.computed ? &h2_6 : nullptr);

        PotentialDeadEndDetector det_off(t6, fdr6, guard, true, true, true, true, true, true, true,
                                         true, true, /*enable_v30=*/false);
        REQ(!det_off.has_fleet_or_staged_cut(),
            "v30=false must NOT activate StagedCut on Case-A split swim");

        PotentialDeadEndDetector det_on(t6, fdr6, guard, true, true, true, true, true, true, true,
                                        true, true, /*enable_v30=*/true);
        REQ(det_on.has_fleet_or_staged_cut(),
            "v30=true MUST activate StagedCut on Case-A split swim!");
        REQ(det_on.debug_summary().find("mvtx=1") != std::string::npos,
            "Case-A StagedCut must record lifted move locks (mvtx=1)");
        REQ(det_on.matches_static(pack_state(fdr6, t6.initial_state).data()),
            "6-tank Case-A split-swim task is provably unsolvable (needs >=7 tanks)");

        // Solvable 8-tank Case A: trace full tight 7-tank plan including EVERY mid-tx swim-s1 state!
        Task t8 = build_split_swim_staged_task(/*nT=*/8, /*swim_mode=*/0, /*split_load=*/true);
        H2Result h2_8 = run_h2_pruning(t8, guard, 2.0, true, true, true, true, true, true, true,
                                       true, true);
        FDREncoder fdr8(t8, guard, h2_8.computed ? &h2_8 : nullptr);
        PotentialDeadEndDetector det8(t8, fdr8, guard, true, true, true, true, true, true, true,
                                      true, true, /*enable_v30=*/true);
        REQ(det8.has_fleet_or_staged_cut(), "8-tank Case-A task must activate StagedCut");

        const std::vector<std::string> plan_a = {
            "prep-s1 d0 c4", "prep-s2 d0 t0 k8",
            "prep-s1 d0 c3", "prep-s2 d0 t1 k7",
            "prep-s1 d0 c2", "prep-s2 d0 t2 k6",
            "enter d0",
            "swim-s1 d0 l0 l1", "swim-s2 d0 t0",
            "drop-s1 d0 l1 c1", "drop-s2 d0 l1 t1",
            "swim-s1 d0 l1 l0", "swim-s2 d0 t2",
            "decomp d0",
            "prep-s1 d1 c4", "prep-s2 d1 t3 k5",
            "prep-s1 d1 c3", "prep-s2 d1 t4 k4",
            "prep-s1 d1 c2", "prep-s2 d1 t5 k3",
            "prep-s1 d1 c1", "prep-s2 d1 t6 k2",
            "enter d1",
            "swim-s1 d1 l0 l1", "swim-s2 d1 t3",
            "swim-s1 d1 l1 l2", "swim-s2 d1 t4",
            "photo d1 t5",
            "swim-s1 d1 l2 l1", "swim-s2 d1 t6",
            "drop-s1 d1 l1 c0", "drop-s2 d1 l1 t3",
            "pick-s1 d1 l1 c1", "pick-s2 d1 l1 t1",
            "swim-s1 d1 l1 l0", "swim-s2 d1 t1",
            "decomp d1"
        };
        WorkingState cur = t8.initial_state;
        REQ(!det8.matches_static(pack_state(fdr8, cur).data()), "8-tank Case-A s0 is solvable");
        for (const std::string& nm : plan_a) {
            cur = apply_op_exact(t8, cur, find_op(t8, nm));
            REQ(!det8.matches_static(pack_state(fdr8, cur).data()),
                "ZERO false dead ends along Case-A split-swim plan (including swim-s1 transient!)");
        }
        for (int gf : t8.goal_pos) REQ(cur.test(gf), "Case-A plan must reach all goals");

        // Dead-end idle state: d0 enters with only 1 tank -> 1 + 4 = 5 < 7!
        WorkingState bad = apply_op_exact(t8, t8.initial_state, find_op(t8, "prep-s1 d0 c4"));
        bad = apply_op_exact(t8, bad, find_op(t8, "prep-s2 d0 t0 k8"));
        bad = apply_op_exact(t8, bad, find_op(t8, "enter d0"));
        REQ(det8.matches_static(pack_state(fdr8, bad).data()),
            "Case-A idle dead end (insufficient entry capacity) MUST be pruned!");

        // Transient state safety: right after swim-s1 (tx_var == tx_swim[d0]), StagedCut MUST skip!
        WorkingState mid_bad = apply_op_exact(t8, bad, find_op(t8, "swim-s1 d0 l0 l1"));
        REQ(!det8.matches_static(pack_state(fdr8, mid_bad).data()),
            "Transient lifted move-lock state s[tx_var]==tx_swim MUST conservatively skip StagedCut!");
    }

    // 1b. Case A with UNSPLIT load/unload (only swim split -> automatic sc_tx_var discovery!)
    {
        Task t6u = build_split_swim_staged_task(/*nT=*/6, /*swim_mode=*/0, /*split_load=*/false);
        H2Result h2_u = run_h2_pruning(t6u, guard, 2.0, true, true, true, true, true, true, true,
                                       true, true);
        FDREncoder fdr_u(t6u, guard, h2_u.computed ? &h2_u : nullptr);
        PotentialDeadEndDetector det_u(t6u, fdr_u, guard, true, true, true, true, true, true, true,
                                       true, true, /*enable_v30=*/true);
        REQ(det_u.has_fleet_or_staged_cut(),
            "Unsplit-load + split-swim must auto-discover sc_tx_var and activate StagedCut!");
        REQ(det_u.matches_static(pack_state(fdr_u, t6u.initial_state).data()),
            "6-tank unsplit-load + Case-A split-swim must prune unsolvable s0");
    }

    // 1c. Case B (swim-s1 consumes held full tank, swim-s2 moves carrier):
    {
        Task t6b = build_split_swim_staged_task(/*nT=*/6, /*swim_mode=*/1, /*split_load=*/true);
        H2Result h2_6b = run_h2_pruning(t6b, guard, 2.0, true, true, true, true, true, true, true,
                                        true, true);
        FDREncoder fdr6b(t6b, guard, h2_6b.computed ? &h2_6b : nullptr);

        PotentialDeadEndDetector det_off(t6b, fdr6b, guard, true, true, true, true, true, true,
                                         true, true, true, /*enable_v30=*/false);
        REQ(!det_off.has_fleet_or_staged_cut(),
            "v30=false must NOT activate StagedCut on Case-B split swim");

        PotentialDeadEndDetector det_on(t6b, fdr6b, guard, true, true, true, true, true, true, true,
                                        true, true, /*enable_v30=*/true);
        REQ(det_on.has_fleet_or_staged_cut(),
            "v30=true MUST activate StagedCut on Case-B split swim!");
        REQ(det_on.debug_summary().find("mvtx=1") != std::string::npos,
            "Case-B StagedCut must record lifted move locks (mvtx=1)");
        REQ(det_on.matches_static(pack_state(fdr6b, t6b.initial_state).data()),
            "6-tank Case-B split-swim task must prune unsolvable s0");

        // Solvable 8-tank Case B: CRITICAL transient-state check!
        // When d1 is at l1 with ONLY 1 full tank (t1) and executes swim-s1 d1 t1,
        // d1 is STILL at l1 (depth 1 -> needs 1 exit tank!) with 0 full tanks left!
        // Without the transient-lock skip guard, this solvable state would be falsely pruned!
        Task t8b = build_split_swim_staged_task(/*nT=*/8, /*swim_mode=*/1, /*split_load=*/true);
        H2Result h2_8b = run_h2_pruning(t8b, guard, 2.0, true, true, true, true, true, true, true,
                                        true, true);
        FDREncoder fdr8b(t8b, guard, h2_8b.computed ? &h2_8b : nullptr);
        PotentialDeadEndDetector det8b(t8b, fdr8b, guard, true, true, true, true, true, true, true,
                                       true, true, /*enable_v30=*/true);
        REQ(det8b.has_fleet_or_staged_cut(), "8-tank Case-B task must activate StagedCut");

        const std::vector<std::string> plan_b = {
            "prep-s1 d0 c4", "prep-s2 d0 t0 k8",
            "prep-s1 d0 c3", "prep-s2 d0 t1 k7",
            "prep-s1 d0 c2", "prep-s2 d0 t2 k6",
            "enter d0",
            "swim-s1 d0 t0", "swim-s2 d0 l0 l1",
            "drop-s1 d0 l1 c1", "drop-s2 d0 l1 t1",
            "swim-s1 d0 t2", "swim-s2 d0 l1 l0",
            "decomp d0",
            "prep-s1 d1 c4", "prep-s2 d1 t3 k5",
            "prep-s1 d1 c3", "prep-s2 d1 t4 k4",
            "prep-s1 d1 c2", "prep-s2 d1 t5 k3",
            "prep-s1 d1 c1", "prep-s2 d1 t6 k2",
            "enter d1",
            "swim-s1 d1 t3", "swim-s2 d1 l0 l1",
            "swim-s1 d1 t4", "swim-s2 d1 l1 l2",
            "photo d1 t5",
            "swim-s1 d1 t6", "swim-s2 d1 l2 l1",
            "drop-s1 d1 l1 c0", "drop-s2 d1 l1 t3",
            "pick-s1 d1 l1 c1", "pick-s2 d1 l1 t1",
            "swim-s1 d1 t1", // <-- CRITICAL: d1 at l1 with 0 full tanks left (mid-tx!)
            "swim-s2 d1 l1 l0",
            "decomp d1"
        };
        WorkingState cur = t8b.initial_state;
        REQ(!det8b.matches_static(pack_state(fdr8b, cur).data()), "8-tank Case-B s0 is solvable");
        for (const std::string& nm : plan_b) {
            cur = apply_op_exact(t8b, cur, find_op(t8b, nm));
            REQ(!det8b.matches_static(pack_state(fdr8b, cur).data()),
                "ZERO false dead ends along Case-B plan (including 0-tank mid-tx swim-s1 state!)");
        }
        for (int gf : t8b.goal_pos) REQ(cur.test(gf), "Case-B plan must reach all goals");

        // Dead-end idle state on Case B:
        WorkingState bad = apply_op_exact(t8b, t8b.initial_state, find_op(t8b, "prep-s1 d0 c4"));
        bad = apply_op_exact(t8b, bad, find_op(t8b, "prep-s2 d0 t0 k8"));
        bad = apply_op_exact(t8b, bad, find_op(t8b, "enter d0"));
        REQ(det8b.matches_static(pack_state(fdr8b, bad).data()),
            "Case-B idle dead end MUST be pruned!");
    }

    // 1d. Case A Goal-Exit soundness guard: when goal-achieving ops (decomp/photo) do NOT
    //     require tx_idle and tx_idle is not a goal, a diver could finish on its last swim-s1
    //     without ever firing swim-s2 -> Case A MUST NOT unsafely lift tx_swim!
    {
        Task t6_noguard = build_split_swim_staged_task(/*nT=*/6, /*swim_mode=*/0,
                                                       /*split_load=*/true,
                                                       /*goal_requires_tx_idle=*/false);
        H2Result h2_ng = run_h2_pruning(t6_noguard, guard, 2.0, true, true, true, true, true, true,
                                        true, true, true);
        FDREncoder fdr_ng(t6_noguard, guard, h2_ng.computed ? &h2_ng : nullptr);
        PotentialDeadEndDetector det_ng(t6_noguard, fdr_ng, guard, true, true, true, true, true,
                                        true, true, true, true, /*enable_v30=*/true);
        // 6 tanks IS ACTUALLY SOLVABLE when decomp d1 doesn't require tx_idle:
        // d0 uses 3 tanks (drop t1 at l1), d1 uses t3 (l0->l1), t4 (l1->l2), t5 (photo),
        // t1 (l2->l1), then swim-s1 d1 l1 l0 (FREE! skips swim-s2!) + decomp d1!
        REQ(!det_ng.matches_static(pack_state(fdr_ng, t6_noguard.initial_state).data()),
            "Case-A Goal-Exit guard MUST NOT falsely prune when goal can be reached while tx==lv!");
    }

    std::cout << "[PASS] test_1_split_tx_staged_cut_case_a_and_b\n";
}

// ============================================================================
// 2. Pillar 2A + Pillar 3: Zero-Enumeration Cover-Extendability Landmarks (>64
//    covers overflow), >8-Fact LandmarkGraph Support (up to 36 facts), and
//    Unweighted B_rem Q_RES Guidance
// ============================================================================
void test_2_zero_enum_cover_landmarks_and_large_lm_graph() {
    // R = 8 robots, 16 guarded bits partitioned into 4 independent 4-bit blocks:
    //   Block b (b = 0..3) has bits {4b, 4b+1, 4b+2, 4b+3}.
    //   In each block, 6 distinct 2-bit hub locations cover every pair of bits in that block:
    //     {0,1}, {2,3}, {0,2}, {1,3}, {0,3}, {1,2} -> 3 distinct 2-covers per block.
    //   Across 4 blocks: 3^4 = 81 > kMaxCovers (64) inclusion-minimal 8-covers!
    //   Plus 1 non-extendable decoy hub location covering ONLY {g0} (1 bit):
    //     full_mask & ~{g0} still requires 8 locks > R-1 = 7 -> MUST be pruned by extendability!
    //   Plus 1 start location l_start (0 bits) connected to decoy & hubs via a path so robots
    //   must move to reach hubs -> tests unweighted B_rem Q_RES distance gradient!
    //   Each required bit b is covered by 3 extendable hubs x 8 robots = 24 facts (> 8, <= 36)!
    Task t;
    constexpr int R = 8;
    constexpr int nBlocks = 4;
    constexpr int nBits = 16;
    // Locations: 0..23 = 6 pair-hubs per block (4*6=24), 24 = decoy hub ({g0}), 25 = mid, 26 = start
    constexpr int nLoc = 27;
    const int l_decoy = 24;
    const int l_mid = 25;
    const int l_start = 26;

    int at[R][nLoc];
    for (int r = 0; r < R; ++r) {
        for (int l = 0; l < nLoc; ++l) {
            at[r][l] = add_fact(t, "(at r" + std::to_string(r) + " l" + std::to_string(l) + ")",
                                l == l_start);
        }
    }
    int stopped[R];
    for (int r = 0; r < R; ++r) {
        stopped[r] = add_fact(t, "(stopped r" + std::to_string(r) + ")", false);
    }
    int g[nBits];
    for (int i = 0; i < nBits; ++i) {
        g[i] = add_fact(t, "(guarded g" + std::to_string(i) + ")", false);
    }
    const int done0 = add_fact(t, "(done c0)", false);
    t.goal_pos = {done0};

    // Graph: l_start <-> l_mid <-> every hub (0..24)
    auto add_edge = [&](int r, int u, int v) {
        add_op(t, "mv r" + std::to_string(r) + " l" + std::to_string(u) + " l" + std::to_string(v),
               {at[r][u]}, {at[r][v]}, {at[r][u]}, {stopped[r]});
    };
    for (int r = 0; r < R; ++r) {
        add_edge(r, l_start, l_mid);
        add_edge(r, l_mid, l_start);
        for (int h = 0; h <= l_decoy; ++h) {
            add_edge(r, l_mid, h);
            add_edge(r, h, l_mid);
        }
    }

    // Lock ops: stop at each pair-hub (0..23) and at decoy hub (24)
    const int pairs[6][2] = {{0, 1}, {2, 3}, {0, 2}, {1, 3}, {0, 3}, {1, 2}};
    for (int r = 0; r < R; ++r) {
        for (int blk = 0; blk < nBlocks; ++blk) {
            for (int pi = 0; pi < 6; ++pi) {
                const int loc = blk * 6 + pi;
                const int b1 = blk * 4 + pairs[pi][0];
                const int b2 = blk * 4 + pairs[pi][1];
                add_op(t, "stop r" + std::to_string(r) + " l" + std::to_string(loc), {at[r][loc]},
                       {stopped[r], g[b1], g[b2]}, {}, {stopped[r]});
            }
        }
        // Decoy non-extendable hub: only covers g[0]!
        add_op(t, "stop r" + std::to_string(r) + " l" + std::to_string(l_decoy), {at[r][l_decoy]},
               {stopped[r], g[0]}, {}, {stopped[r]});
    }

    // Mandatory reset op verify-c0 requiring all 16 bits g[0..15]
    std::vector<int> pre_c0(g, g + nBits);
    std::vector<int> del_c0;
    for (int r = 0; r < R; ++r) del_c0.push_back(stopped[r]);
    for (int i = 0; i < nBits; ++i) del_c0.push_back(g[i]);
    add_op(t, "verify-c0", pre_c0, {done0}, del_c0);

    ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(1024));
    H2Result h2 =
        run_h2_pruning(t, guard, 2.0, true, true, true, true, true, true, true, true, true);
    FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);

    // Toggle-off (v30=false): kMaxCovers=64 overflows -> ZERO cover landmarks, flat frac_lb!
    PotentialDeadEndDetector det_off(t, fdr, guard, true, true, true, true, true, true, true, true,
                                     true, /*enable_v30=*/false);
    REQ(det_off.has_resettable_lock_cover(), "lock pool must be detected");
    REQ(det_off.cover_disjunctive_landmarks().empty(),
        "enable_v30=false must emit ZERO cover landmarks when kMaxCovers=64 overflows (81 covers)");

    // Toggle-on (v30=true): zero-enumeration cover-extendability emits 24-fact sound landmarks!
    PotentialDeadEndDetector det_on(t, fdr, guard, true, true, true, true, true, true, true, true,
                                    true, /*enable_v30=*/true);
    REQ(det_on.has_resettable_lock_cover(), "v30=true lock pool must be detected");
    const auto& clms = det_on.cover_disjunctive_landmarks();
    REQ(!clms.empty(), "v30=true MUST emit cover-extendability landmarks despite >64 covers!");

    bool saw_size_24 = false;
    for (const auto& lm : clms) {
        REQ(lm.size() > 8ULL && lm.size() <= 36ULL,
            "every emitted cover landmark must have size in (8, 36] (expected 24 = 3 hubs * 8 bots)");
        if (lm.size() == 24ULL) saw_size_24 = true;
        // Decoy location l_decoy (24) MUST NOT appear in any landmark because it is non-extendable!
        for (int f : lm) {
            for (int r = 0; r < R; ++r) {
                REQ(f != at[r][l_decoy],
                    "non-extendable decoy hub l24 must be pruned by can_cover_homogeneous!");
            }
        }
    }
    REQ(saw_size_24, "expected exact 24-fact (3 extendable hubs x 8 robots) cover landmarks!");

    // Check smooth Q_RES unweighted B_rem matching distance gradient when min_covers is empty!
    auto pk0 = pack_state(fdr, t.initial_state);
    double flb0_off = 0.0, flb0_on = 0.0;
    const int lb0_off = det_off.eval_concrete_resource_lb(pk0.data(), nullptr, &flb0_off);
    const int lb0_on = det_on.eval_concrete_resource_lb(pk0.data(), nullptr, &flb0_on);
    REQ(lb0_off >= 9 && lb0_on >= 9, "base step LB must be >= 9 (8 locks + 1 reset)");
    REQ(flb0_off == static_cast<double>(lb0_off),
        "v30=false has no distance gradient when min_covers overflowed");
    REQ(flb0_on > static_cast<double>(lb0_on) + 5.0,
        "v30=true unweighted B_rem matching must supply strong robot-to-hub distance in frac_lb!");

    // Moving robot r0 1 step closer (l_start -> l_mid) MUST strictly decrease frac_lb!
    WorkingState s1 = apply_op_exact(t, t.initial_state, find_op(t, "mv r0 l26 l25"));
    double flb1_on = 0.0;
    REQ(det_on.eval_concrete_resource_lb(pack_state(fdr, s1).data(), nullptr, &flb1_on) >= 0,
        "s1 must not be a dead end");
    REQ(flb1_on < flb0_on - 0.5, "moving r0 closer to hubs must decrease Q_RES frac_lb!");

    // LandmarkGraph >8-fact retention test: use_v30_landmarks=false vs true!
    LandmarkGraph lm_off(t, guard, &fdr, h2.computed ? &h2 : nullptr, true, true, true, true, true,
                         true, &clms, /*use_v30_landmarks=*/false);
    LandmarkGraph lm_on(t, guard, &fdr, h2.computed ? &h2 : nullptr, true, true, true, true, true,
                        true, &clms, /*use_v30_landmarks=*/true);
    REQ(lm_on.is_active(), "LandmarkGraph must be active");
    REQ(lm_on.num_landmarks() > lm_off.num_landmarks(),
        "use_v30_landmarks=true MUST retain >8-fact cover landmarks dropped by use_v30_landmarks=false!");

    // Verify evaluation & overflow-fact satisfaction (index >= 8) and preferred ops on LandmarkGraph!
    std::vector<std::uint64_t> reached0(lm_on.num_words(), 0ULL);
    std::vector<int> prefs0;
    const int h0 = lm_on.evaluate_root(t.initial_state, reached0.data(), prefs0);
    REQ(h0 >= static_cast<int>(clms.size()), "root h_lm must count unsatisfied 24-fact landmarks");

    // Move robot r7 (last robot -> facts sit at overflow indices >= 8 inside the 24-fact landmark!)
    // from l_start -> l_mid -> l0 (hub covering {g0, g1}):
    WorkingState s_mid = apply_op_exact(t, t.initial_state, find_op(t, "mv r7 l26 l25"));
    std::vector<std::uint64_t> reached_mid(lm_on.num_words(), 0ULL);
    std::vector<int> prefs_mid;
    const int h_mid = lm_on.evaluate(s_mid, reached0.data(), reached_mid.data(), prefs_mid);
    REQ(h_mid == h0, "at l_mid, 24-fact hub landmarks are still unsatisfied");
    // Preferred ops at s_mid MUST include mv r7 l25 l0 (achieving an overflow fact at index >= 8!)
    const int op_r7_to_l0 = find_op(t, "mv r7 l25 l0");
    REQ(std::find(prefs_mid.begin(), prefs_mid.end(), op_r7_to_l0) != prefs_mid.end(),
        "collect_preferred_ops must emit preferred op achieving overflow fact (index >= 8)!");

    WorkingState s_l0 = apply_op_exact(t, s_mid, op_r7_to_l0);
    std::vector<std::uint64_t> reached_l0(lm_on.num_words(), 0ULL);
    std::vector<int> prefs_l0;
    const int h_l0 = lm_on.evaluate(s_l0, reached_mid.data(), reached_l0.data(), prefs_l0);
    REQ(h_l0 < h_mid,
        "reaching an overflow fact (index >= 8) MUST satisfy the 24-fact disjunctive landmark!");

    // Verify soundness of EVERY emitted cover landmark along a complete valid plan!
    WorkingState sp = t.initial_state;
    const int chosen_hubs[8] = {0, 1, 6, 7, 12, 13, 18, 19}; // pairs {0,1}&{2,3} in each block
    std::vector<std::uint8_t> lm_hit(clms.size(), 0);
    auto mark_hits = [&](const WorkingState& ws) {
        for (std::size_t li = 0; li < clms.size(); ++li) {
            if (lm_hit[li]) continue;
            for (int f : clms[li]) {
                if (ws.test(f)) {
                    lm_hit[li] = 1;
                    break;
                }
            }
        }
    };
    mark_hits(sp);
    for (int r = 0; r < R; ++r) {
        sp = apply_op_exact(t, sp, find_op(t, "mv r" + std::to_string(r) + " l26 l25"));
        mark_hits(sp);
        sp = apply_op_exact(
            t, sp,
            find_op(t, "mv r" + std::to_string(r) + " l25 l" + std::to_string(chosen_hubs[r])));
        mark_hits(sp);
        sp = apply_op_exact(
            t, sp, find_op(t, "stop r" + std::to_string(r) + " l" + std::to_string(chosen_hubs[r])));
        mark_hits(sp);
    }
    sp = apply_op_exact(t, sp, find_op(t, "verify-c0"));
    mark_hits(sp);
    REQ(sp.test(done0), "valid 8-robot plan must achieve goal");
    for (std::size_t li = 0; li < clms.size(); ++li) {
        REQ(lm_hit[li] != 0, "EVERY emitted cover-extendability landmark must be 100% sound!");
    }

    std::cout << "[PASS] test_2_zero_enum_cover_landmarks_and_large_lm_graph\n";
}

// ============================================================================
// 3. Pillar 2B: Potential-Coupled Pairwise-Incompatible Lock-Cover Dead-End
//    Pruning (Direct, Split-Tx Case A & B, Reset Safety, Disjoint-Carrier Guard)
// ============================================================================
Task build_battery_lock_pool_task(int init_bat0,
                                  int init_bat1,
                                  int init_bat2,
                                  int split_move_mode, // 0=direct, 1=Case A, 2=Case B
                                  bool add_multi_car_sync_move = false) {
    // R = 3 robots on a line l0 - l1 - l2 - l3 - l4 - l5.
    // Transferable battery levels 0..8 per robot -> global conservation potential Phi = sum bat(r)!
    // Mandatory reset verify-c0 requires {g0, g1, g2}:
    //   l0 covers {g0}, l3 covers {g1}, l5 covers {g2} (pairwise incompatible!).
    // Secondary reset verify-c1 requires {g3} (covered at l0) -> unlocks all 3 robots & clears g0..g3!
    // Initial positions: r0 at l0, r1 at l0, r2 at l0.
    // Minimum total move cost for verify-c0 from (l0, l0, l0) = 0 + 3 + 5 = 8!
    Task t;
    constexpr int R = 3;
    constexpr int L = 6;
    constexpr int maxB = 8;

    int at[R][L];
    int bat[R][maxB + 1];
    int stopped[R];
    const int init_bats[R] = {init_bat0, init_bat1, init_bat2};
    for (int r = 0; r < R; ++r) {
        for (int l = 0; l < L; ++l) {
            at[r][l] =
                add_fact(t, "(at r" + std::to_string(r) + " l" + std::to_string(l) + ")", l == 0);
        }
        for (int b = 0; b <= maxB; ++b) {
            bat[r][b] = add_fact(t, "(bat r" + std::to_string(r) + " b" + std::to_string(b) + ")",
                                 b == init_bats[r]);
        }
        stopped[r] = add_fact(t, "(stopped r" + std::to_string(r) + ")", false);
    }
    int g[4];
    for (int i = 0; i < 4; ++i) {
        g[i] = add_fact(t, "(guarded g" + std::to_string(i) + ")", false);
    }
    const int done0 = add_fact(t, "(done c0)", false);
    t.goal_pos = {done0};

    int tx_idle = -1;
    int tx_mv[R] = {-1, -1, -1};
    if (split_move_mode > 0) {
        tx_idle = add_fact(t, "(tx-idle)", true);
        for (int r = 0; r < R; ++r) {
            tx_mv[r] = add_fact(t, "(tx-mv r" + std::to_string(r) + ")", false);
        }
    }

    // Battery transfers (sum_delta == 0 -> single coupled global potential Phi = sum_r bat(r))
    for (int r1 = 0; r1 < R; ++r1) {
        for (int r2 = 0; r2 < R; ++r2) {
            if (r1 == r2) continue;
            for (int b1 = 1; b1 <= maxB; ++b1) {
                for (int b2 = 0; b2 < maxB; ++b2) {
                    std::vector<int> pre = {bat[r1][b1], bat[r2][b2]};
                    if (tx_idle >= 0) pre.push_back(tx_idle);
                    add_op(t,
                           "xfer r" + std::to_string(r1) + " r" + std::to_string(r2) + " " +
                               std::to_string(b1) + " " + std::to_string(b2),
                           std::move(pre), {bat[r1][b1 - 1], bat[r2][b2 + 1]},
                           {bat[r1][b1], bat[r2][b2]});
                }
            }
        }
    }

    // Moves along the line l0..l5 costing 1 battery
    for (int r = 0; r < R; ++r) {
        if (split_move_mode == 0) {
            for (int l = 0; l < L; ++l) {
                for (int nl : {l - 1, l + 1}) {
                    if (nl < 0 || nl >= L) continue;
                    for (int b = 1; b <= maxB; ++b) {
                        add_op(t,
                               "mv r" + std::to_string(r) + " l" + std::to_string(l) + " l" +
                                   std::to_string(nl) + " b" + std::to_string(b),
                               {at[r][l], bat[r][b]}, {at[r][nl], bat[r][b - 1]},
                               {at[r][l], bat[r][b]}, {stopped[r]});
                    }
                }
            }
        } else if (split_move_mode == 1) {
            // Case A: mv-s1 moves carrier (tx_idle -> tx_mv[r], oc=0),
            //         mv-s2 spends battery (tx_mv[r] -> tx_idle, oc=1).
            for (int l = 0; l < L; ++l) {
                for (int nl : {l - 1, l + 1}) {
                    if (nl < 0 || nl >= L) continue;
                    add_op(t,
                           "mv-s1 r" + std::to_string(r) + " l" + std::to_string(l) + " l" +
                               std::to_string(nl),
                           {at[r][l], tx_idle}, {at[r][nl], tx_mv[r]}, {at[r][l], tx_idle},
                           {stopped[r]});
                }
            }
            for (int b = 1; b <= maxB; ++b) {
                add_op(t, "mv-s2 r" + std::to_string(r) + " b" + std::to_string(b),
                       {bat[r][b], tx_mv[r]}, {bat[r][b - 1], tx_idle}, {bat[r][b], tx_mv[r]});
            }
        } else {
            // Case B: mv-s1 spends battery (tx_idle -> tx_mv[r], oc=1),
            //         mv-s2 moves carrier (tx_mv[r] -> tx_idle, oc=0).
            for (int b = 1; b <= maxB; ++b) {
                add_op(t, "mv-s1 r" + std::to_string(r) + " b" + std::to_string(b),
                       {bat[r][b], tx_idle}, {bat[r][b - 1], tx_mv[r]}, {bat[r][b], tx_idle},
                       {stopped[r]});
            }
            for (int l = 0; l < L; ++l) {
                for (int nl : {l - 1, l + 1}) {
                    if (nl < 0 || nl >= L) continue;
                    add_op(t,
                           "mv-s2 r" + std::to_string(r) + " l" + std::to_string(l) + " l" +
                               std::to_string(nl),
                           {at[r][l], tx_mv[r]}, {at[r][nl], tx_idle}, {at[r][l], tx_mv[r]});
                }
            }
        }
    }

    // Optional joint carrier move (moves r1 and r2 together for ONLY 1 battery -> violates
    // disjoint-carrier-move invariant!)
    if (add_multi_car_sync_move) {
        for (int l = 0; l + 1 < L; ++l) {
            for (int b = 1; b <= maxB; ++b) {
                add_op(t, "sync-mv l" + std::to_string(l) + " b" + std::to_string(b),
                       {at[1][l], at[2][l], bat[1][b]}, {at[1][l + 1], at[2][l + 1], bat[1][b - 1]},
                       {at[1][l], at[2][l], bat[1][b]}, {stopped[1], stopped[2]});
            }
        }
    }

    // Lock actions (stop at l0 -> g0 & g3, l3 -> g1, l5 -> g2; l1/l2/l4 cover nothing)
    for (int r = 0; r < R; ++r) {
        auto add_stop = [&](int loc, std::vector<int> g_adds) {
            std::vector<int> pre = {at[r][loc]};
            if (tx_idle >= 0) pre.push_back(tx_idle);
            std::vector<int> adds = {stopped[r]};
            adds.insert(adds.end(), g_adds.begin(), g_adds.end());
            add_op(t, "stop r" + std::to_string(r) + " l" + std::to_string(loc), std::move(pre),
                   std::move(adds), {}, {stopped[r]});
        };
        add_stop(0, {g[0], g[3]});
        add_stop(3, {g[1]});
        add_stop(5, {g[2]});
    }

    // Resets: verify-c0 (mandatory for done0) and verify-c1 (reusable unlocker requiring g3)
    std::vector<int> all_dels = {stopped[0], stopped[1], stopped[2], g[0], g[1], g[2], g[3]};
    std::vector<int> pre_c0 = {g[0], g[1], g[2]};
    std::vector<int> pre_c1 = {g[3]};
    if (tx_idle >= 0) {
        pre_c0.push_back(tx_idle);
        pre_c1.push_back(tx_idle);
    }
    add_op(t, "verify-c0", std::move(pre_c0), {done0}, all_dels);
    add_op(t, "verify-c1", std::move(pre_c1), {}, all_dels);
    return t;
}

void test_3_potential_coupled_lock_cover_deadends() {
    ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(1024));

    // 3a. Direct moves: Phi = 7 < min(M_free, M_all) = 8 -> dead end!
    {
        Task t7 = build_battery_lock_pool_task(3, 2, 2, /*split_move_mode=*/0);
        H2Result h2 =
            run_h2_pruning(t7, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr(t7, guard, h2.computed ? &h2 : nullptr);

        PotentialDeadEndDetector det_off(t7, fdr, guard, true, true, true, true, true, true, true,
                                         true, true, /*enable_v30=*/false);
        REQ(det_off.debug_summary().find("pcov=1") == std::string::npos,
            "v30=false must NOT enable potential-coupled lock cover");
        REQ(!det_off.matches_static(pack_state(fdr, t7.initial_state).data()),
            "v30=false cannot catch potential-coupled lock-cover dead end at s0 (Phi=7 < 8)");

        PotentialDeadEndDetector det_on(t7, fdr, guard, true, true, true, true, true, true, true,
                                        true, true, /*enable_v30=*/true);
        REQ(det_on.debug_summary().find("pcov=1") != std::string::npos,
            "v30=true MUST enable potential-coupled lock cover (pcov=1)");
        auto pk7 = pack_state(fdr, t7.initial_state);
        REQ(det_on.matches_static(pk7.data()),
            "v30=true MUST prune s0 when min(M_free, M_all)=8 > Phi(s0)=7!");
        REQ(det_on.eval_concrete_resource_lb(pk7.data()) < 0,
            "eval_concrete_resource_lb must also return -1 on pot-coupled lock-cover dead end");
    }

    // 3b. Direct moves: Solvable (Phi = 8 == 8) + Reset safety (M_free = INF > Phi, M_all = 0 <= Phi!)
    {
        Task t8 = build_battery_lock_pool_task(0, 3, 5, /*split_move_mode=*/0);
        H2Result h2 =
            run_h2_pruning(t8, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr(t8, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(t8, fdr, guard, true, true, true, true, true, true, true, true,
                                     true, /*enable_v30=*/true);
        REQ(det.debug_summary().find("pcov=1") != std::string::npos, "pcov=1 must be active");

        // Trace tight Phi=8 plan: ZERO false dead ends!
        const std::vector<std::string> plan8 = {
            "stop r0 l0",
            "mv r1 l0 l1 b3", "mv r1 l1 l2 b2", "mv r1 l2 l3 b1", "stop r1 l3",
            "mv r2 l0 l1 b5", "mv r2 l1 l2 b4", "mv r2 l2 l3 b3",
            "mv r2 l3 l4 b2", "mv r2 l4 l5 b1", "stop r2 l5",
            "verify-c0"
        };
        WorkingState cur = t8.initial_state;
        REQ(!det.matches_static(pack_state(fdr, cur).data()), "Phi=8 s0 must be solvable");
        for (const std::string& nm : plan8) {
            cur = apply_op_exact(t8, cur, find_op(t8, nm));
            REQ(!det.matches_static(pack_state(fdr, cur).data()),
                "ZERO false dead ends along tight Phi=8 plan!");
        }
        REQ(cur.test(t8.goal_pos[0]), "plan8 must reach goal");

        // CRITICAL RESET-SAFETY TEST:
        // Move r1 to l3 and lock it (g1=true, stopped r1=true),
        // move r2 to l5 and lock it (g2=true, stopped r2=true),
        // lock r0 at l0 (g0=true, g3=true, stopped r0=true) — WAIT: now fire verify-c1 instead of
        // verify-c0? Even sharper: construct state where r1 is locked at l3 (0 bat), r2 is locked at
        // l5 (0 bat), r0 is FREE at l0 (0 bat), g0=false, g1=false, g2=false, g3=true!
        // Here k_free = 1 < |B_rem| = 3 => M_free = INF > Phi(s) = 0!!
        // BUT verify-c1 CAN FIRE (g3=true!), unlocking r1 (already at l3!) and r2 (already at l5!),
        // so M_all = 0 <= Phi(s) = 0, and THEN stop r0 l0, stop r1 l3, stop r2 l5, verify-c0 SOLVES IT!
        // Therefore matches_static MUST return FALSE (NOT a dead end)!
        WorkingState s_reset_ok = t8.initial_state;
        s_reset_ok = apply_op_exact(t8, s_reset_ok, find_op(t8, "mv r1 l0 l1 b3"));
        s_reset_ok = apply_op_exact(t8, s_reset_ok, find_op(t8, "mv r1 l1 l2 b2"));
        s_reset_ok = apply_op_exact(t8, s_reset_ok, find_op(t8, "mv r1 l2 l3 b1"));
        s_reset_ok = apply_op_exact(t8, s_reset_ok, find_op(t8, "mv r2 l0 l1 b5"));
        s_reset_ok = apply_op_exact(t8, s_reset_ok, find_op(t8, "mv r2 l1 l2 b4"));
        s_reset_ok = apply_op_exact(t8, s_reset_ok, find_op(t8, "mv r2 l2 l3 b3"));
        s_reset_ok = apply_op_exact(t8, s_reset_ok, find_op(t8, "mv r2 l3 l4 b2"));
        s_reset_ok = apply_op_exact(t8, s_reset_ok, find_op(t8, "mv r2 l4 l5 b1"));
        // Lock r0 at l0 (sets g0 & g3), fire verify-c1 (unlocks all, clears g0..g3) -> wait, we want
        // g3=true while g1=false, g2=false, and r1, r2 locked:
        // Lock r0 at l0 (g0, g3), lock r1 at l3 (g1), now if we instead test:
        // r0 locked at l0 (sets g0 & g3), r1 locked at l3 (sets g1), r2 locked at l5 -> already solves!
        // Wait: to get g1=false, g2=false with r1 locked at l3 and r2 locked at l5 is unreachable
        // unless r1 locked at l0 first; simpler reachable state with M_free > Phi and M_all <= Phi:
        // Suppose r0 starts with bat=0, r1 with bat=3, r2 with bat=5 -> total Phi=8.
        // Move r1->l3, r2->l5 (Phi=0!), lock r0 at l0 (g0, g3, stopped r0).
        // Now fire verify-c1 -> all 3 free at (l0, l3, l5) with Phi=0 -> lock all 3 -> verify-c0!
        // Even better: lock r0 at l0 FIRST (stopped r0, g0, g3), move r1->l3 and lock r1 (stopped r1, g1),
        // wait: then r2 at l5 is still free and can cover g2.
        // How to make M_free > Phi while M_all <= Phi in a 100% reachable state?
        // Lock r1 at l0 (stopped r1, g0=true, g3=true)! Now r1 (at l0) is LOCKED, r0 (at l0, bat 0)
        // and r2 (at l0, bat 5) are free, and r1 had bat 3! Move r2->l5? Still M_free=3+5=8.
        // To have M_free > Phi AND M_all <= Phi with 0 extra tricks:
        // Give r0 bat=2, r1 bat=3, r2 bat=5 (total 10):
        //   r0 moves l0->l2 (2 steps, Phi=8), r1 moves l0->l3 (3 steps, Phi=5), r2 moves l0->l5 (5 steps, Phi=0).
        //   Wait: at (l2, l3, l5) with Phi=0, r0 can't reach l0!
        //   Instead: give r0 bat=0, r1 bat=3, r2 bat=5: r0 stops at l0 (g0, g3, stopped r0),
        //   r1 moves l0->l3 (Phi=5), r2 moves l0->l5 (Phi=0). Now g0=T, g3=T, r0 locked at l0,
        //   r1 free at l3, r2 free at l5 -> M_free = 0.
        //   What if we lock r0 at l3 AND r2 at l0 (setting g3=T!), while r1 is free at l0 with Phi=5?
        //   Let's check distances at (r0=l3 locked, r1=l0 free, r2=l0 locked) with g0=T, g3=T, g1=T, g2=F, Phi=5:
        //     r1 (free) at l0 -> l5 costs 5 == Phi (tight!).
        //   Now make r1 move 1 step to l1? No, l1->l5 is 4.
        //   WAIT: what if r0 is at l5 (locked, g2=false? impossible if l5 sets g2; l0 sets g0 & g3!)
        //   Suppose r0 (at l0) locks (sets g0, g3), r1 (at l0) ALSO locks (sets g0, g3 -> WASTED LOCK!),
        //   r2 is FREE at l0 with Phi = 8 (say bat = 8)!
        //   LOOK AT THAT REACHABLE STATE!!
        //   - r0 locked at l0, r1 locked at l0, r2 free at l0; g0=true, g3=true, g1=false, g2=false; Phi = 8!
        //   - Uncovered bits of verify-c0: rem_mask = {g1, g2} (2 pairwise-incompatible bits!).
        //   - Free locks: ONLY {r2} (`k_free = 1 < |B_rem| = 2`) => **`M_free = INF > Phi = 8`**!!
        //   - **HOWEVER**, `verify-c1` can fire RIGHT NOW (since `g3 == true`!), unlocking r0 and r1
        //     (clearing `g0`), and from `(l0, l0, l0)` with `Phi = 8`:
        //     `M_all = dist(l0->l0) + dist(l0->l3) + dist(l0->l5) = 0 + 3 + 5 = 8 <= Phi = 8`!!
        //   - SO THIS STATE IS 100% SOLVABLE (fire `verify-c1`, then run `plan8`!) EVEN THOUGH `M_free == INF`!
        WorkingState s_wasted = apply_op_exact(t8, t8.initial_state, find_op(t8, "stop r0 l0"));
        s_wasted = apply_op_exact(t8, s_wasted, find_op(t8, "stop r1 l0"));
        // Verify: k_free = 1 (only r2 free), rem_mask = {g1, g2} -> M_free = INF > 8, M_all = 8 <= 8!
        REQ(!det.matches_static(pack_state(fdr, s_wasted).data()),
            "RESET SAFETY: M_free=INF > Phi=8 MUST NOT prune because verify-c1 unlocks all & M_all=8 <= Phi!");
        // And verify it actually reaches the goal from s_wasted!
        WorkingState s_rec = apply_op_exact(t8, s_wasted, find_op(t8, "verify-c1"));
        for (const std::string& nm : plan8) {
            s_rec = apply_op_exact(t8, s_rec, find_op(t8, nm));
            REQ(!det.matches_static(pack_state(fdr, s_rec).data()),
                "ZERO false dead ends along post-reset recovery plan!");
        }
        REQ(s_rec.test(t8.goal_pos[0]), "recovery plan after verify-c1 must reach goal");

        // Now waste 1 battery step (r2 moves l0->l1->l0: Phi drops 8 -> 6 < M_all = 8) -> DEAD END!
        WorkingState s_dead = apply_op_exact(t8, t8.initial_state, find_op(t8, "mv r2 l0 l1 b5"));
        s_dead = apply_op_exact(t8, s_dead, find_op(t8, "mv r2 l1 l0 b4"));
        auto pk_dead = pack_state(fdr, s_dead);
        REQ(det.matches_static(pk_dead.data()),
            "after wasting 2 battery (Phi=6 < 8), matches_static MUST prune!");
        // Also verify matches_static_changed catches it when only battery var changed!
        std::vector<int> all_vars;
        for (int v = 0; v < fdr.num_vars(); ++v) all_vars.push_back(v);
        REQ(det.matches_static_changed(pk_dead.data(), all_vars),
            "matches_static_changed must also catch pot-coupled lock-cover dead end");
    }

    // 3c. Split-tx moves (BOTH Case A and Case B) via compute_split_tx_min_move_cost:
    for (int smode : {1, 2}) {
        // Unsolvable Phi = 7 < 8:
        Task t7s = build_battery_lock_pool_task(3, 2, 2, /*split_move_mode=*/smode);
        H2Result h2_7s =
            run_h2_pruning(t7s, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr7s(t7s, guard, h2_7s.computed ? &h2_7s : nullptr);
        PotentialDeadEndDetector det7s(t7s, fdr7s, guard, true, true, true, true, true, true, true,
                                       true, true, /*enable_v30=*/true);
        REQ(det7s.debug_summary().find("pcov=1") != std::string::npos,
            "split-tx move (Case A/B) must lift move cost and enable pcov=1!");
        REQ(det7s.matches_static(pack_state(fdr7s, t7s.initial_state).data()),
            "split-tx move Phi=7 < 8 must be pruned at idle s0!");

        // Solvable Phi = 8: trace complete split-tx plan including EVERY mid-tx mv-s1 state!
        Task t8s = build_battery_lock_pool_task(0, 3, 5, /*split_move_mode=*/smode);
        H2Result h2_8s =
            run_h2_pruning(t8s, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr8s(t8s, guard, h2_8s.computed ? &h2_8s : nullptr);
        PotentialDeadEndDetector det8s(t8s, fdr8s, guard, true, true, true, true, true, true, true,
                                       true, true, /*enable_v30=*/true);
        REQ(det8s.debug_summary().find("pcov=1") != std::string::npos, "pcov=1 must be active");

        WorkingState cur = t8s.initial_state;
        REQ(!det8s.matches_static(pack_state(fdr8s, cur).data()), "split-tx Phi=8 s0 solvable");
        auto do_split_mv = [&](int r, int l1, int l2, int b) {
            if (smode == 1) {
                cur = apply_op_exact(t8s, cur,
                                     find_op(t8s, "mv-s1 r" + std::to_string(r) + " l" +
                                                      std::to_string(l1) + " l" +
                                                      std::to_string(l2)));
                REQ(!det8s.matches_static(pack_state(fdr8s, cur).data()),
                    "Case-A mid-tx mv-s1 state must NEVER falsely prune!");
                cur = apply_op_exact(t8s, cur,
                                     find_op(t8s, "mv-s2 r" + std::to_string(r) + " b" +
                                                      std::to_string(b)));
            } else {
                cur = apply_op_exact(t8s, cur,
                                     find_op(t8s, "mv-s1 r" + std::to_string(r) + " b" +
                                                      std::to_string(b)));
                // CRITICAL for Case B: battery ALREADY dropped by 1 before carrier moved!
                // Without the split-tx non-idle skip guard, this tight state would falsely prune!
                REQ(!det8s.matches_static(pack_state(fdr8s, cur).data()),
                    "Case-B mid-tx mv-s1 state (bat already decremented!) must NEVER falsely prune!");
                cur = apply_op_exact(t8s, cur,
                                     find_op(t8s, "mv-s2 r" + std::to_string(r) + " l" +
                                                      std::to_string(l1) + " l" +
                                                      std::to_string(l2)));
            }
            REQ(!det8s.matches_static(pack_state(fdr8s, cur).data()),
                "post-move idle state along tight split-tx plan must not falsely prune!");
        };
        cur = apply_op_exact(t8s, cur, find_op(t8s, "stop r0 l0"));
        do_split_mv(1, 0, 1, 3);
        do_split_mv(1, 1, 2, 2);
        do_split_mv(1, 2, 3, 1);
        cur = apply_op_exact(t8s, cur, find_op(t8s, "stop r1 l3"));
        do_split_mv(2, 0, 1, 5);
        do_split_mv(2, 1, 2, 4);
        do_split_mv(2, 2, 3, 3);
        do_split_mv(2, 3, 4, 2);
        do_split_mv(2, 4, 5, 1);
        cur = apply_op_exact(t8s, cur, find_op(t8s, "stop r2 l5"));
        cur = apply_op_exact(t8s, cur, find_op(t8s, "verify-c0"));
        REQ(cur.test(t8s.goal_pos[0]), "split-tx plan must reach goal");
    }

    // 3d. Disjoint-carrier-move soundness guard: when sync-mv moves BOTH r1 and r2 for 1 battery,
    //     Phi = 5 IS SOLVABLE (3 sync-mvs move r1 & r2 from l0->l3 for 3 bat, then r2 moves
    //     l3->l5 for 2 bat -> total 5 < 3 + 5 = 8)!
    //     Disjoint-carrier guard MUST disable pcov=1 and MUST NOT falsely prune!
    {
        Task t_sync = build_battery_lock_pool_task(0, 3, 2, /*split_move_mode=*/0,
                                                   /*add_multi_car_sync_move=*/true);
        H2Result h2_sy = run_h2_pruning(t_sync, guard, 2.0, true, true, true, true, true, true,
                                        true, true, true);
        FDREncoder fdr_sy(t_sync, guard, h2_sy.computed ? &h2_sy : nullptr);
        PotentialDeadEndDetector det_sy(t_sync, fdr_sy, guard, true, true, true, true, true, true,
                                        true, true, true, /*enable_v30=*/true);
        REQ(det_sy.debug_summary().find("pcov=1") == std::string::npos,
            "DISJOINT-CARRIER GUARD: pcov=1 MUST be disabled when an op moves 2+ carriers!");
        REQ(!det_sy.matches_static(pack_state(fdr_sy, t_sync.initial_state).data()),
            "Phi=5 task solvable via sync-mv MUST NOT be falsely pruned!");

        // Verify the 5-battery sync-mv plan actually solves the task!
        WorkingState cur = t_sync.initial_state;
        cur = apply_op_exact(t_sync, cur, find_op(t_sync, "stop r0 l0"));
        cur = apply_op_exact(t_sync, cur, find_op(t_sync, "sync-mv l0 b3"));
        cur = apply_op_exact(t_sync, cur, find_op(t_sync, "sync-mv l1 b2"));
        cur = apply_op_exact(t_sync, cur, find_op(t_sync, "sync-mv l2 b1"));
        cur = apply_op_exact(t_sync, cur, find_op(t_sync, "stop r1 l3"));
        cur = apply_op_exact(t_sync, cur, find_op(t_sync, "mv r2 l3 l4 b2"));
        cur = apply_op_exact(t_sync, cur, find_op(t_sync, "mv r2 l4 l5 b1"));
        cur = apply_op_exact(t_sync, cur, find_op(t_sync, "stop r2 l5"));
        cur = apply_op_exact(t_sync, cur, find_op(t_sync, "verify-c0"));
        REQ(cur.test(t_sync.goal_pos[0]), "sync-mv plan must reach goal with only 5 battery!");
    }

    std::cout << "[PASS] test_3_potential_coupled_lock_cover_deadends\n";
}

// ============================================================================
// 4. Pillar 4: High-CE disj_pre_landmarks Cap Scaling (>128 vars, e.g. 160 vars)
// ============================================================================
void test_4_disj_pre_landmarks_cap_256() {
    // Construct a 160-var Mode-0 disj_pre_landmark high-CE task:
    //   Global conservation potential: raw fuel counter r_0..r_3 (height 0..3).
    //   160 independent prerequisite binary facts p_0..p_159 (each achieved via CE spending 1 raw).
    //   Goal g_main is achieved by 160 FREE ops finish_i (i=0..159), where finish_i requires p_i
    //   (oc=0, so neither DTG nor disj_rt_goals sees g_main!).
    //   Also goal g_extra is in G_add (k_denom=1), costing 2 raw fuel directly (independent of p_i).
    //   So when g_main and g_extra are unsat and all p_i == false:
    //     G_add = d(g_extra)=2, PLUS Mode-0 disj_pre_landmark cost_lb = 1 (must achieve some p_i!)
    //     => total LB = 3!
    //   With init raw = 2:
    //     enable_v30=false (cap 128): drops 160-fact req_facts -> LB = 2 <= 2 (NOT pruned!)
    //     enable_v30=true  (cap 256): retains 160-fact req_facts -> LB = 3 > 2 (PRUNED!)
    //   With init raw = 3: solvable (NOT pruned anywhere along plan)!
    auto build_cap160_task = [](int init_raw) -> Task {
        Task t;
        constexpr int N = 160;
        constexpr int maxR = 3;
        int raw[maxR + 1];
        for (int k = 0; k <= maxR; ++k) {
            raw[k] = add_fact(t, "(raw r" + std::to_string(k) + ")", k == init_raw);
        }
        std::vector<int> p(N);
        for (int i = 0; i < N; ++i) {
            p[static_cast<std::size_t>(i)] = add_fact(t, "(prep p" + std::to_string(i) + ")", false);
        }
        const int ce_on = add_fact(t, "(ce-on)", true);
        const int g_main = add_fact(t, "(g-main)", false);
        const int g_extra = add_fact(t, "(g-extra)", false);
        t.goal_pos = {g_main, g_extra};

        // Achieve p_i via conditional effect by spending 1 raw (high-CE pattern!)
        for (int i = 0; i < N; ++i) {
            for (int k = 1; k <= maxR; ++k) {
                CondEffect ce;
                ce.pos_cond = {ce_on};
                ce.adds = {p[static_cast<std::size_t>(i)]};
                add_op(t, "make-p" + std::to_string(i) + "-k" + std::to_string(k), {raw[k]},
                       {raw[k - 1]}, {raw[k]}, {}, {ce});
            }
        }
        // Achieve g_main by consuming p_i at zero raw cost (only Mode-0 disj_pre_landmark catches it!)
        for (int i = 0; i < N; ++i) {
            add_op(t, "finish-" + std::to_string(i), {p[static_cast<std::size_t>(i)]}, {g_main},
                   {p[static_cast<std::size_t>(i)]});
        }
        // Achieve g_extra by spending 2 raw
        for (int k = 2; k <= maxR; ++k) {
            add_op(t, "do-extra-k" + std::to_string(k), {raw[k]}, {raw[k - 2], g_extra}, {raw[k]});
        }
        return t;
    };

    ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(1024));

    // Unsolvable raw = 2 (needs 1 for some p_i + 2 for g_extra = 3!)
    {
        Task t2 = build_cap160_task(/*init_raw=*/2);
        H2Result h2 =
            run_h2_pruning(t2, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr(t2, guard, h2.computed ? &h2 : nullptr);

        PotentialDeadEndDetector det_off(t2, fdr, guard, true, true, true, true, true, true, true,
                                         true, true, /*enable_v30=*/false);
        REQ(det_off.debug_summary().find("dpl=") == std::string::npos,
            "enable_v30=false (cap 128) must drop 160-fact disj_pre_landmark");
        REQ(!det_off.matches_static(pack_state(fdr, t2.initial_state).data()),
            "enable_v30=false cannot prune raw=2 dead end without 160-fact disj_pre_landmark");

        PotentialDeadEndDetector det_on(t2, fdr, guard, true, true, true, true, true, true, true,
                                        true, true, /*enable_v30=*/true);
        REQ(det_on.debug_summary().find("dpl=1") != std::string::npos,
            "enable_v30=true (cap 256) MUST retain 160-fact disj_pre_landmark (dpl=1)!");
        REQ(det_on.matches_static(pack_state(fdr, t2.initial_state).data()),
            "enable_v30=true MUST prune raw=2 dead end (2 + 1 = 3 > 2)!");
    }

    // Solvable raw = 3: must NOT falsely prune anywhere along plan!
    {
        Task t3 = build_cap160_task(/*init_raw=*/3);
        H2Result h2 =
            run_h2_pruning(t3, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr(t3, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(t3, fdr, guard, true, true, true, true, true, true, true, true,
                                     true, /*enable_v30=*/true);
        REQ(det.debug_summary().find("dpl=1") != std::string::npos, "dpl=1 must be active");
        WorkingState cur = t3.initial_state;
        REQ(!det.matches_static(pack_state(fdr, cur).data()), "raw=3 s0 is solvable");
        cur = apply_op_exact(t3, cur, find_op(t3, "make-p0-k3"));
        REQ(!det.matches_static(pack_state(fdr, cur).data()), "after make-p0 (raw=2) is solvable");
        cur = apply_op_exact(t3, cur, find_op(t3, "finish-0"));
        REQ(!det.matches_static(pack_state(fdr, cur).data()), "after finish-0 (raw=2) is solvable");
        cur = apply_op_exact(t3, cur, find_op(t3, "do-extra-k2"));
        REQ(!det.matches_static(pack_state(fdr, cur).data()), "goal state is solvable");
        REQ(cur.test(t3.goal_pos[0]) && cur.test(t3.goal_pos[1]), "must reach both goals");
    }

    std::cout << "[PASS] test_4_disj_pre_landmarks_cap_256\n";
}

// ============================================================================
// 5. Pillar 3B: STRIPS Landmark Op Cap Scaling (500k -> 900k when pure STRIPS
//    with num_base_facts <= 25000 and use_v30_landmarks=true)
// ============================================================================
void test_5_strips_landmark_op_cap_900k() {
    Task t;
    const int f_init = add_fact(t, "(start)", true);
    const int f_mid = add_fact(t, "(mid)", false);
    const int f_goal = add_fact(t, "(goal)", false);
    const int f_pad = add_fact(t, "(pad)", false);
    t.goal_pos = {f_goal};

    add_op(t, "step1", {f_init}, {f_mid}, {});
    add_op(t, "step2", {f_mid}, {f_goal}, {});
    // Add 500,010 trivial STRIPS filler ops so task.operators.size() == 500,012 in (500k, 900k]!
    t.operators.reserve(500020ULL);
    for (int i = 0; i < 500010; ++i) {
        GroundOperator op;
        op.pos_pre = {f_pad};
        op.add_effects = {f_pad};
        t.operators.push_back(std::move(op));
    }

    ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(1536));
    LandmarkGraph lm_off(t, guard, nullptr, nullptr, true, true, true, true, true, true, nullptr,
                         /*use_v30_landmarks=*/false);
    REQ(!lm_off.is_active(), "use_v30_landmarks=false must skip LandmarkGraph above 500k ops");

    LandmarkGraph lm_on(t, guard, nullptr, nullptr, true, true, true, true, true, true, nullptr,
                        /*use_v30_landmarks=*/true);
    REQ(lm_on.is_active(),
        "use_v30_landmarks=true MUST activate LandmarkGraph on pure STRIPS 500k..900k ops!");
    REQ(lm_on.num_landmarks() >= 2, "must discover both (mid) and (goal) landmarks");

    std::cout << "[PASS] test_5_strips_landmark_op_cap_900k\n";
}

// ============================================================================
// 6. Audit [C1] Soundness Regression: Split-Tx Move Partner That ALSO Achieves
//    a Goal MUST NOT Be Double-Counted (Zero False Dead Ends on Solvable s0!)
// ============================================================================
void test_6_audit_c1_move_partner_achieves_goal() {
    ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(1024));

    // Build tight 7-tank Case A (mode=0) AND Case B (mode=1) split-swim tasks where the
    // token-consuming split-swim partner op ALSO achieves a goal fact `g_swim_done`
    // (unconditionally for Case A, via CE for Case B).
    // Without the [C1] fix, StagedCut double-counts the swim-partner's token once as move cost
    // and once as act_goal weight -> computes LB = 8 > 7 and FALSELY prunes solvable s0!
    for (int mode : {0, 1}) {
        Task t = build_split_swim_staged_task(/*nT=*/7, /*swim_mode=*/mode, /*split_load=*/true);
        const int g_swim = add_fact(t, "(swim-achieved)", false);
        t.goal_pos.push_back(g_swim);

        const std::string partner_prefix = (mode == 0) ? "swim-s2 " : "swim-s1 ";
        int patched = 0;
        for (std::size_t oi = 0; oi < t.operators.size(); ++oi) {
            if (t.op_name(static_cast<int>(oi)).rfind(partner_prefix, 0) == 0) {
                if (mode == 0) {
                    t.operators[oi].add_effects.push_back(g_swim);
                } else {
                    CondEffect ce;
                    ce.adds.push_back(g_swim);
                    t.operators[oi].cond_effects.push_back(std::move(ce));
                }
                ++patched;
            }
        }
        REQ(patched > 0, "must patch split-swim partner ops to also achieve g_swim");

        H2Result h2 =
            run_h2_pruning(t, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr(t, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(t, fdr, guard, true, true, true, true, true, true, true, true,
                                     true, /*enable_v30=*/true);

        // Solvable 7-tank plan: MUST NOT falsely prune s0 or any state along the plan!
        const std::vector<std::string> plan_a = {
            "prep-s1 d0 c4", "prep-s2 d0 t0 k7",
            "prep-s1 d0 c3", "prep-s2 d0 t1 k6",
            "prep-s1 d0 c2", "prep-s2 d0 t2 k5",
            "enter d0",
            "swim-s1 d0 l0 l1", "swim-s2 d0 t0",
            "drop-s1 d0 l1 c1", "drop-s2 d0 l1 t1",
            "swim-s1 d0 l1 l0", "swim-s2 d0 t2",
            "decomp d0",
            "prep-s1 d1 c4", "prep-s2 d1 t3 k4",
            "prep-s1 d1 c3", "prep-s2 d1 t4 k3",
            "prep-s1 d1 c2", "prep-s2 d1 t5 k2",
            "prep-s1 d1 c1", "prep-s2 d1 t6 k1",
            "enter d1",
            "swim-s1 d1 l0 l1", "swim-s2 d1 t3",
            "swim-s1 d1 l1 l2", "swim-s2 d1 t4",
            "photo d1 t5",
            "swim-s1 d1 l2 l1", "swim-s2 d1 t6",
            "drop-s1 d1 l1 c0", "drop-s2 d1 l1 t3",
            "pick-s1 d1 l1 c1", "pick-s2 d1 l1 t1",
            "swim-s1 d1 l1 l0", "swim-s2 d1 t1",
            "decomp d1"
        };
        const std::vector<std::string> plan_b = {
            "prep-s1 d0 c4", "prep-s2 d0 t0 k7",
            "prep-s1 d0 c3", "prep-s2 d0 t1 k6",
            "prep-s1 d0 c2", "prep-s2 d0 t2 k5",
            "enter d0",
            "swim-s1 d0 t0", "swim-s2 d0 l0 l1",
            "drop-s1 d0 l1 c1", "drop-s2 d0 l1 t1",
            "swim-s1 d0 t2", "swim-s2 d0 l1 l0",
            "decomp d0",
            "prep-s1 d1 c4", "prep-s2 d1 t3 k4",
            "prep-s1 d1 c3", "prep-s2 d1 t4 k3",
            "prep-s1 d1 c2", "prep-s2 d1 t5 k2",
            "prep-s1 d1 c1", "prep-s2 d1 t6 k1",
            "enter d1",
            "swim-s1 d1 t3", "swim-s2 d1 l0 l1",
            "swim-s1 d1 t4", "swim-s2 d1 l1 l2",
            "photo d1 t5",
            "swim-s1 d1 t6", "swim-s2 d1 l2 l1",
            "drop-s1 d1 l1 c0", "drop-s2 d1 l1 t3",
            "pick-s1 d1 l1 c1", "pick-s2 d1 l1 t1",
            "swim-s1 d1 t1", "swim-s2 d1 l1 l0",
            "decomp d1"
        };

        WorkingState cur = t.initial_state;
        REQ(!det.matches_static(pack_state(fdr, cur).data()),
            "[C1] solvable 7-tank s0 MUST NOT be falsely pruned when move partner achieves goal!");
        for (const std::string& nm : (mode == 0 ? plan_a : plan_b)) {
            cur = apply_op_exact(t, cur, find_op(t, nm));
            REQ(!det.matches_static(pack_state(fdr, cur).data()),
                "[C1] ZERO false dead ends along solvable 7-tank plan!");
        }
        for (int gf : t.goal_pos) {
            REQ(cur.test(gf), "[C1] 7-tank plan must achieve all goals including g_swim");
        }
    }

    std::cout << "[PASS] test_6_audit_c1_move_partner_achieves_goal\n";
}

// ============================================================================
// 7. Blockers 1-4: Mixed phase_b (prep) + phase_a (pick/drop with loc-free
//    tx locks -> V_poss Step 7 Cond 3) + Case-B split swim (V_exit Step 4
//    dead_held) verifying BOTH one_trip_entry_cut AND dead_held soundly!
// ============================================================================
Task build_mixed_phase_staged_task(int nD, int nT) {
    Task t;
    constexpr int nL = 3; // l0 (L0), l1 (depth 1), l2 (depth 2)

    std::vector<int> d_surf(static_cast<std::size_t>(nD));
    std::vector<int> d_done(static_cast<std::size_t>(nD));
    std::vector<std::array<int, nL>> d_at(static_cast<std::size_t>(nD));
    std::vector<std::array<int, 5>> cap(static_cast<std::size_t>(nD));
    for (int d = 0; d < nD; ++d) {
        const std::size_t ud = static_cast<std::size_t>(d);
        d_surf[ud] = add_fact(t, "(surf d" + std::to_string(d) + ")", true);
        d_done[ud] = add_fact(t, "(done d" + std::to_string(d) + ")", false);
        for (int l = 0; l < nL; ++l) {
            d_at[ud][static_cast<std::size_t>(l)] =
                add_fact(t, "(pos d" + std::to_string(d) + " l" + std::to_string(l) + ")", false);
        }
        for (int c = 0; c <= 4; ++c) {
            cap[ud][static_cast<std::size_t>(c)] =
                add_fact(t, "(cap d" + std::to_string(d) + " c" + std::to_string(c) + ")", c == 4);
        }
    }

    std::vector<int> stor(static_cast<std::size_t>(nT + 1));
    for (int i = 0; i <= nT; ++i) {
        stor[static_cast<std::size_t>(i)] =
            add_fact(t, "(stor s" + std::to_string(i) + ")", i == nT);
    }
    std::vector<int> full(static_cast<std::size_t>(nT));
    std::vector<int> unprep(static_cast<std::size_t>(nT));
    std::vector<std::vector<int>> held(static_cast<std::size_t>(nT),
                                       std::vector<int>(static_cast<std::size_t>(nD)));
    std::vector<std::array<int, nL>> t_at(static_cast<std::size_t>(nT));
    for (int i = 0; i < nT; ++i) {
        const std::size_t ui = static_cast<std::size_t>(i);
        full[ui] = add_fact(t, "(full t" + std::to_string(i) + ")", false);
        unprep[ui] = add_fact(t, "(unprep t" + std::to_string(i) + ")", true);
        for (int d = 0; d < nD; ++d) {
            held[ui][static_cast<std::size_t>(d)] =
                add_fact(t, "(held t" + std::to_string(i) + " d" + std::to_string(d) + ")", false);
        }
        for (int l = 0; l < nL; ++l) {
            t_at[ui][static_cast<std::size_t>(l)] =
                add_fact(t, "(t-at t" + std::to_string(i) + " l" + std::to_string(l) + ")", false);
        }
    }

    // Shared 1-sum tx variable mixing phase_b (tx_prep) and phase_a (loc-independent tx_pick/tx_drop)
    // plus Case-B split swim (tx_swim)!
    const int tx_idle = add_fact(t, "(tx-idle)", true);
    std::vector<int> tx_prep(static_cast<std::size_t>(nD));
    std::vector<int> tx_pick(static_cast<std::size_t>(nD));
    std::vector<int> tx_drop(static_cast<std::size_t>(nD));
    std::vector<int> tx_swim(static_cast<std::size_t>(nD));
    for (int d = 0; d < nD; ++d) {
        const std::size_t ud = static_cast<std::size_t>(d);
        tx_prep[ud] = add_fact(t, "(tx-prep d" + std::to_string(d) + ")", false);
        tx_pick[ud] = add_fact(t, "(tx-pick d" + std::to_string(d) + ")", false);
        tx_drop[ud] = add_fact(t, "(tx-drop d" + std::to_string(d) + ")", false);
        tx_swim[ud] = add_fact(t, "(tx-swim d" + std::to_string(d) + ")", false);
    }

    const int photo = add_fact(t, "(have-photo l2)", false);
    t.goal_pos.push_back(photo);
    for (int d = 0; d < nD; ++d) {
        t.goal_pos.push_back(d_done[static_cast<std::size_t>(d)]);
    }

    for (int d = 0; d < nD; ++d) {
        const std::size_t ud = static_cast<std::size_t>(d);
        // phase_b prepare: s1 decrements cap (tx_idle -> tx_prep[d]), s2 creates held full token
        for (int c = 1; c <= 4; ++c) {
            add_op(t, "prep-s1 d" + std::to_string(d) + " c" + std::to_string(c),
                   {d_surf[ud], cap[ud][static_cast<std::size_t>(c)], tx_idle},
                   {cap[ud][static_cast<std::size_t>(c - 1)], tx_prep[ud]},
                   {cap[ud][static_cast<std::size_t>(c)], tx_idle});
        }
        for (int i = 0; i < nT; ++i) {
            const std::size_t ui = static_cast<std::size_t>(i);
            for (int k = 1; k <= nT; ++k) {
                add_op(t,
                       "prep-s2 d" + std::to_string(d) + " t" + std::to_string(i) + " k" +
                           std::to_string(k),
                       {stor[static_cast<std::size_t>(k)], unprep[ui], tx_prep[ud]},
                       {stor[static_cast<std::size_t>(k - 1)], held[ui][ud], full[ui], tx_idle},
                       {stor[static_cast<std::size_t>(k)], unprep[ui], tx_prep[ud]});
            }
        }

        // phase_a pickup & drop with LOCATION-INDEPENDENT tx_pick[d] / tx_drop[d]!
        // Entry ops pin d_at[d][l] across l0, l1, l2 -> singleton intersection is EMPTY,
        // so Step 7 Condition 3 REQUIRES V_poss(tx_drop[d], d) = {l0, l1, l2} (Blocker 2)!
        for (int l = 0; l < nL; ++l) {
            const std::size_t ul = static_cast<std::size_t>(l);
            for (int i = 0; i < nT; ++i) {
                const std::size_t ui = static_cast<std::size_t>(i);
                add_op(t,
                       "drop-s1 d" + std::to_string(d) + " l" + std::to_string(l) + " t" +
                           std::to_string(i),
                       {d_at[ud][ul], held[ui][ud], tx_idle}, {t_at[ui][ul], tx_drop[ud]},
                       {held[ui][ud], tx_idle});
                add_op(t,
                       "pick-s1 d" + std::to_string(d) + " l" + std::to_string(l) + " t" +
                           std::to_string(i),
                       {d_at[ud][ul], t_at[ui][ul], tx_idle}, {held[ui][ud], tx_pick[ud]},
                       {t_at[ui][ul], tx_idle});
            }
        }
        for (int c = 0; c < 4; ++c) {
            add_op(t, "drop-s2 d" + std::to_string(d) + " c" + std::to_string(c),
                   {cap[ud][static_cast<std::size_t>(c)], tx_drop[ud]},
                   {cap[ud][static_cast<std::size_t>(c + 1)], tx_idle},
                   {cap[ud][static_cast<std::size_t>(c)], tx_drop[ud]});
        }
        for (int c = 1; c <= 4; ++c) {
            add_op(t, "pick-s2 d" + std::to_string(d) + " c" + std::to_string(c),
                   {cap[ud][static_cast<std::size_t>(c)], tx_pick[ud]},
                   {cap[ud][static_cast<std::size_t>(c - 1)], tx_idle},
                   {cap[ud][static_cast<std::size_t>(c)], tx_pick[ud]});
        }

        // enter / decomp
        add_op(t, "enter d" + std::to_string(d), {d_surf[ud], tx_idle}, {d_at[ud][0]},
               {d_surf[ud]});
        add_op(t, "decomp d" + std::to_string(d), {d_at[ud][0], tx_idle}, {d_done[ud]},
               {d_at[ud][0]});

        // Case-B split swim: s1 consumes full tank WITHOUT carrier-location pre (needs Blocker 3
        // V_exit(tx_swim[d], d) = {l0, l1, l2} so d_done[d] stays dead for dead_held!)
        for (int i = 0; i < nT; ++i) {
            const std::size_t ui = static_cast<std::size_t>(i);
            add_op(t, "swim-s1 d" + std::to_string(d) + " t" + std::to_string(i),
                   {held[ui][ud], full[ui], tx_idle}, {tx_swim[ud]}, {full[ui], tx_idle});
        }
        for (int l = 0; l < nL; ++l) {
            for (int nl : {l - 1, l + 1}) {
                if (nl < 0 || nl >= nL) continue;
                add_op(t,
                       "swim-s2 d" + std::to_string(d) + " l" + std::to_string(l) + " l" +
                           std::to_string(nl),
                       {d_at[ud][static_cast<std::size_t>(l)], tx_swim[ud]},
                       {d_at[ud][static_cast<std::size_t>(nl)], tx_idle},
                       {d_at[ud][static_cast<std::size_t>(l)], tx_swim[ud]});
            }
        }

        for (int i = 0; i < nT; ++i) {
            const std::size_t ui = static_cast<std::size_t>(i);
            add_op(t, "photo d" + std::to_string(d) + " t" + std::to_string(i),
                   {d_at[ud][2], held[ui][ud], full[ui], tx_idle}, {photo}, {full[ui]});
        }
    }
    return t;
}

void test_7_mixed_phase_split_cap_vposs_vexit() {
    ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(1024));

    // 7a. 2 divers, 10 storage tanks: ordinary Phi=10 >= 7 cannot prune bad entry, ONLY
    //     mixed-phase SplitCapCand (Blocker 1) + V_poss Step 7 Cond 3 (Blocker 2) -> 1trip=1!
    {
        Task t10 = build_mixed_phase_staged_task(/*nD=*/2, /*nT=*/10);
        H2Result h2 =
            run_h2_pruning(t10, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr(t10, guard, h2.computed ? &h2 : nullptr);

        PotentialDeadEndDetector det_off(t10, fdr, guard, true, true, true, true, true, true, true,
                                         true, true, /*enable_v30=*/false);
        REQ(!det_off.has_fleet_or_staged_cut(),
            "enable_v30=false must reject mixed phase_a + phase_b SplitCapCand");

        PotentialDeadEndDetector det_on(t10, fdr, guard, true, true, true, true, true, true, true,
                                        true, true, /*enable_v30=*/true);
        REQ(det_on.has_fleet_or_staged_cut(),
            "enable_v30=true MUST accept mixed phase_a + phase_b SplitCapCand!");
        const std::string summ = det_on.debug_summary();
        REQ(summ.find("1trip=1") != std::string::npos,
            "mixed-phase + V_poss Step 7 Cond 3 MUST activate one_trip_entry_cut (1trip=1)!");
        REQ(summ.find("mvtx=1") != std::string::npos, "mvtx=1 must be active");

        // Dead end caught ONLY by one_trip_entry_cut (Phi=10 >= 7, but supply_l = 1 + 4 = 5 < 7!):
        WorkingState bad = apply_op_exact(t10, t10.initial_state, find_op(t10, "prep-s1 d0 c4"));
        bad = apply_op_exact(t10, bad, find_op(t10, "prep-s2 d0 t0 k10"));
        bad = apply_op_exact(t10, bad, find_op(t10, "enter d0"));
        REQ(det_on.matches_static(pack_state(fdr, bad).data()),
            "one_trip_entry_cut (1trip=1) MUST prune Phi=10 state when supply_l=5 < 7!");

        // Solvable tight 7-tank plan on 2-diver mixed-phase task: ZERO false dead ends!
        const std::vector<std::string> plan = {
            "prep-s1 d0 c4", "prep-s2 d0 t0 k10",
            "prep-s1 d0 c3", "prep-s2 d0 t1 k9",
            "prep-s1 d0 c2", "prep-s2 d0 t2 k8",
            "enter d0",
            "swim-s1 d0 t0", "swim-s2 d0 l0 l1",
            "drop-s1 d0 l1 t1", "drop-s2 d0 c1",
            "swim-s1 d0 t2", "swim-s2 d0 l1 l0",
            "decomp d0",
            "prep-s1 d1 c4", "prep-s2 d1 t3 k7",
            "prep-s1 d1 c3", "prep-s2 d1 t4 k6",
            "prep-s1 d1 c2", "prep-s2 d1 t5 k5",
            "prep-s1 d1 c1", "prep-s2 d1 t6 k4",
            "enter d1",
            "swim-s1 d1 t3", "swim-s2 d1 l0 l1",
            "swim-s1 d1 t4", "swim-s2 d1 l1 l2",
            "photo d1 t5",
            "swim-s1 d1 t6", "swim-s2 d1 l2 l1",
            "drop-s1 d1 l1 t3", "drop-s2 d1 c0",
            "pick-s1 d1 l1 t1", "pick-s2 d1 c1",
            "swim-s1 d1 t1", "swim-s2 d1 l1 l0",
            "decomp d1"
        };
        WorkingState cur = t10.initial_state;
        REQ(!det_on.matches_static(pack_state(fdr, cur).data()), "mixed-phase s0 is solvable");
        for (const std::string& nm : plan) {
            cur = apply_op_exact(t10, cur, find_op(t10, nm));
            REQ(!det_on.matches_static(pack_state(fdr, cur).data()),
                "ZERO false dead ends along complete mixed-phase plan (incl. all mid-tx states)!");
        }
        for (int gf : t10.goal_pos) REQ(cur.test(gf), "mixed-phase plan must reach all goals");
    }

    // 7b. Isolate Blocker 3 (Step 4 V_exit -> dead_held):
    //     3 divers (cap 4 each), 7 tanks total!
    //     d0 preps 1 tank (t0), enters l0, and immediately decomps while STILL holding full t0!
    //     Now d1 and d2 are still at surface -> sc_future_load = 4 + 4 = 8 >= 7 (1trip CANNOT prune!),
    //     Phi = 7 >= 7 (raw budget CANNOT prune!),
    //     BUT done(d0) is verified DEAD via V_exit(tx_swim[d0], d0) = {l0, l1, l2} -> dead_held = 1,
    //     so effective budget = 7 - 1 = 6 < 7 -> PROVABLE DEAD END caught ONLY by Blocker 3!
    {
        Task t3d = build_mixed_phase_staged_task(/*nD=*/3, /*nT=*/7);
        H2Result h2 =
            run_h2_pruning(t3d, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr(t3d, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(t3d, fdr, guard, true, true, true, true, true, true, true,
                                     true, true, /*enable_v30=*/true);
        REQ(det.has_fleet_or_staged_cut(), "3-diver mixed-phase StagedCut must activate");
        REQ(!det.matches_static(pack_state(fdr, t3d.initial_state).data()),
            "3-diver 7-tank s0 is solvable (d0 decomps empty, d1+d2 complete photo in 7 tanks)");

        // If d0 enters WITHOUT any tank and decomps, still solvable (dead_held == 0)!
        WorkingState ok_empty = apply_op_exact(t3d, t3d.initial_state, find_op(t3d, "enter d0"));
        ok_empty = apply_op_exact(t3d, ok_empty, find_op(t3d, "decomp d0"));
        REQ(!det.matches_static(pack_state(fdr, ok_empty).data()),
            "d0 decomping empty leaves 7 live tanks -> MUST NOT prune!");

        // If d0 preps t0, enters, and decomps holding full t0 -> dead_held = 1 -> budget 6 < 7!
        WorkingState bad_dh =
            apply_op_exact(t3d, t3d.initial_state, find_op(t3d, "prep-s1 d0 c4"));
        bad_dh = apply_op_exact(t3d, bad_dh, find_op(t3d, "prep-s2 d0 t0 k7"));
        bad_dh = apply_op_exact(t3d, bad_dh, find_op(t3d, "enter d0"));
        // Still at l0 (not dead yet — d0 could drop t0 at l0!) -> MUST NOT prune!
        REQ(!det.matches_static(pack_state(fdr, bad_dh).data()),
            "d0 at l0 holding t0 can still drop t0 -> MUST NOT prune!");
        bad_dh = apply_op_exact(t3d, bad_dh, find_op(t3d, "decomp d0"));
        REQ(det.matches_static(pack_state(fdr, bad_dh).data()),
            "Blocker 3 (V_exit dead_held=1) MUST prune d0 decomping with wasted full tank!");
    }

    std::cout << "[PASS] test_7_mixed_phase_split_cap_vposs_vexit\n";
}

// ============================================================================
// 8. recharging-robots/p20 Tightness & Speed:
//    - 3B Exact branch-and-bound max-IS beats greedy (size 4 vs 3)
//    - 3C Sound inter-reset matching lower bound d_inter(r1 -> r2)
//    - 3A matches_static_changed fast path (skipping cover DFS on bat/car changes)
// ============================================================================
void test_8_exact_max_is_and_inter_reset_d_inter() {
    ResourceGuard guard(fixture_time_sec(15.0), fixture_memory_mb(1024));

    // 8a. 3B Exact Max-IS B&B beats min-degree greedy (4 vs 3):
    //     8 guarded bits g[0..7], R = 4 robots on star graph: l_start - l_mid - l_hub[0..5].
    //     Hub cover masks:
    //       h0: {4, 0}, h1: {4, 1}, h2: {0, 5, 6}, h3: {1, 5, 6},
    //       h4: {2, 5, 6, 7}, h5: {3, 5, 6, 7}.
    //     Closed neighborhood sizes: bit 4 has size 3 ({4,0,1}) -> min-degree greedy picks 4 FIRST,
    //     killing 0 & 1, ending with {4, 2, 3} (size 3 -> LB = 6 <= 7, MISSES dead end!).
    //     Exact B&B finds {0, 1, 2, 3} (size 4 -> LB = 8 > 7, PRUNES dead end!).
    {
        auto build_max_is_trap = [](int total_bat) -> Task {
            Task t;
            constexpr int R = 4;
            constexpr int nLoc = 8; // 0..5 = hubs, 6 = mid, 7 = start
            constexpr int maxB = 8;
            int at[R][nLoc], bat[R][maxB + 1], stopped[R];
            for (int r = 0; r < R; ++r) {
                const int ib = (r == 0) ? total_bat : 0;
                for (int l = 0; l < nLoc; ++l) {
                    at[r][l] = add_fact(
                        t, "(at r" + std::to_string(r) + " l" + std::to_string(l) + ")", l == 7);
                }
                for (int b = 0; b <= maxB; ++b) {
                    bat[r][b] = add_fact(
                        t, "(bat r" + std::to_string(r) + " b" + std::to_string(b) + ")", b == ib);
                }
                stopped[r] = add_fact(t, "(stopped r" + std::to_string(r) + ")", false);
            }
            int g[8];
            for (int i = 0; i < 8; ++i) g[i] = add_fact(t, "(g b" + std::to_string(i) + ")", false);
            const int done0 = add_fact(t, "(done c0)", false);
            t.goal_pos = {done0};

            for (int r1 = 0; r1 < R; ++r1) {
                for (int r2 = 0; r2 < R; ++r2) {
                    if (r1 == r2) continue;
                    for (int b1 = 1; b1 <= maxB; ++b1) {
                        for (int b2 = 0; b2 < maxB; ++b2) {
                            add_op(t,
                                   "xf " + std::to_string(r1) + " " + std::to_string(r2) + " " +
                                       std::to_string(b1) + " " + std::to_string(b2),
                                   {bat[r1][b1], bat[r2][b2]}, {bat[r1][b1 - 1], bat[r2][b2 + 1]},
                                   {bat[r1][b1], bat[r2][b2]});
                        }
                    }
                }
            }
            auto add_mv = [&](int r, int u, int v) {
                for (int b = 1; b <= maxB; ++b) {
                    add_op(t,
                           "mv r" + std::to_string(r) + " " + std::to_string(u) + " " +
                               std::to_string(v) + " b" + std::to_string(b),
                           {at[r][u], bat[r][b]}, {at[r][v], bat[r][b - 1]},
                           {at[r][u], bat[r][b]}, {stopped[r]});
                }
            };
            for (int r = 0; r < R; ++r) {
                add_mv(r, 7, 6);
                add_mv(r, 6, 7);
                for (int h = 0; h < 6; ++h) {
                    add_mv(r, 6, h);
                    add_mv(r, h, 6);
                }
            }
            const std::vector<std::vector<int>> hbits = {
                {4, 0}, {4, 1}, {0, 5, 6}, {1, 5, 6}, {2, 5, 6, 7}, {3, 5, 6, 7}};
            for (int r = 0; r < R; ++r) {
                for (int h = 0; h < 6; ++h) {
                    std::vector<int> adds = {stopped[r]};
                    for (int bi : hbits[static_cast<std::size_t>(h)]) adds.push_back(g[bi]);
                    add_op(t, "stop r" + std::to_string(r) + " h" + std::to_string(h), {at[r][h]},
                           std::move(adds), {}, {stopped[r]});
                }
            }
            std::vector<int> pre_c0(g, g + 8);
            std::vector<int> del_c0;
            for (int r = 0; r < R; ++r) del_c0.push_back(stopped[r]);
            for (int i = 0; i < 8; ++i) del_c0.push_back(g[i]);
            add_op(t, "verify-c0", std::move(pre_c0), {done0}, std::move(del_c0));
            return t;
        };

        // Phi = 7 < 4 * 2 = 8: exact max-IS B&B MUST prune s0!
        Task t7 = build_max_is_trap(/*total_bat=*/7);
        H2Result h2_7 =
            run_h2_pruning(t7, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr7(t7, guard, h2_7.computed ? &h2_7 : nullptr);
        PotentialDeadEndDetector det7(t7, fdr7, guard, true, true, true, true, true, true, true,
                                      true, true, /*enable_v30=*/true);
        REQ(det7.matches_static(pack_state(fdr7, t7.initial_state).data()),
            "3B exact max-IS B&B (size 4 -> LB=8 > Phi=7) MUST prune greedy-trap s0!");

        // Phi = 8 == 8: solvable (MUST NOT falsely prune)!
        Task t8 = build_max_is_trap(/*total_bat=*/8);
        H2Result h2_8 =
            run_h2_pruning(t8, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr8(t8, guard, h2_8.computed ? &h2_8 : nullptr);
        PotentialDeadEndDetector det8(t8, fdr8, guard, true, true, true, true, true, true, true,
                                      true, true, /*enable_v30=*/true);
        REQ(!det8.matches_static(pack_state(fdr8, t8.initial_state).data()),
            "3B exact max-IS B&B must NOT falsely prune solvable Phi=8 s0!");
    }

    // Helper for 2-mandatory-reset battery lock-pool task on line l0..l6:
    //   verify-c0 requires {g0, g1} (l0 -> g0, l1 -> g1)
    //   verify-c1 requires {g2, g3} if c1_two_bits else {g2} (l5 -> g2, l6 -> g3; or l6 -> g2)
    auto build_two_reset_task = [](int R,
                                   const std::vector<int>& init_loc,
                                   const std::vector<int>& init_bat,
                                   bool c1_two_bits) -> Task {
        Task t;
        constexpr int L = 7;
        constexpr int maxB = 16;
        std::vector<std::array<int, L>> at(static_cast<std::size_t>(R));
        std::vector<std::array<int, maxB + 1>> bat(static_cast<std::size_t>(R));
        std::vector<int> stopped(static_cast<std::size_t>(R));
        for (int r = 0; r < R; ++r) {
            const std::size_t ur = static_cast<std::size_t>(r);
            for (int l = 0; l < L; ++l) {
                at[ur][static_cast<std::size_t>(l)] =
                    add_fact(t, "(at r" + std::to_string(r) + " l" + std::to_string(l) + ")",
                             l == init_loc[ur]);
            }
            for (int b = 0; b <= maxB; ++b) {
                bat[ur][static_cast<std::size_t>(b)] =
                    add_fact(t, "(bat r" + std::to_string(r) + " b" + std::to_string(b) + ")",
                             b == init_bat[ur]);
            }
            stopped[ur] = add_fact(t, "(stopped r" + std::to_string(r) + ")", false);
        }
        int g[4];
        for (int i = 0; i < 4; ++i) g[i] = add_fact(t, "(g b" + std::to_string(i) + ")", false);
        const int done0 = add_fact(t, "(done c0)", false);
        const int done1 = add_fact(t, "(done c1)", false);
        t.goal_pos = {done0, done1};

        for (int r1 = 0; r1 < R; ++r1) {
            for (int r2 = 0; r2 < R; ++r2) {
                if (r1 == r2) continue;
                for (int b1 = 1; b1 <= maxB; ++b1) {
                    for (int b2 = 0; b2 < maxB; ++b2) {
                        add_op(t,
                               "xf r" + std::to_string(r1) + " r" + std::to_string(r2) + " " +
                                   std::to_string(b1) + " " + std::to_string(b2),
                               {bat[static_cast<std::size_t>(r1)][static_cast<std::size_t>(b1)],
                                bat[static_cast<std::size_t>(r2)][static_cast<std::size_t>(b2)]},
                               {bat[static_cast<std::size_t>(r1)][static_cast<std::size_t>(b1 - 1)],
                                bat[static_cast<std::size_t>(r2)][static_cast<std::size_t>(b2 + 1)]},
                               {bat[static_cast<std::size_t>(r1)][static_cast<std::size_t>(b1)],
                                bat[static_cast<std::size_t>(r2)][static_cast<std::size_t>(b2)]});
                    }
                }
            }
        }
        for (int r = 0; r < R; ++r) {
            const std::size_t ur = static_cast<std::size_t>(r);
            for (int l = 0; l < L; ++l) {
                for (int nl : {l - 1, l + 1}) {
                    if (nl < 0 || nl >= L) continue;
                    for (int b = 1; b <= maxB; ++b) {
                        add_op(t,
                               "mv r" + std::to_string(r) + " l" + std::to_string(l) + " l" +
                                   std::to_string(nl) + " b" + std::to_string(b),
                               {at[ur][static_cast<std::size_t>(l)],
                                bat[ur][static_cast<std::size_t>(b)]},
                               {at[ur][static_cast<std::size_t>(nl)],
                                bat[ur][static_cast<std::size_t>(b - 1)]},
                               {at[ur][static_cast<std::size_t>(l)],
                                bat[ur][static_cast<std::size_t>(b)]},
                               {stopped[ur]});
                    }
                }
            }
            add_op(t, "stop r" + std::to_string(r) + " l0", {at[ur][0]}, {stopped[ur], g[0]}, {},
                   {stopped[ur]});
            add_op(t, "stop r" + std::to_string(r) + " l1", {at[ur][1]}, {stopped[ur], g[1]}, {},
                   {stopped[ur]});
            if (c1_two_bits) {
                add_op(t, "stop r" + std::to_string(r) + " l5", {at[ur][5]}, {stopped[ur], g[2]},
                       {}, {stopped[ur]});
                add_op(t, "stop r" + std::to_string(r) + " l6", {at[ur][6]}, {stopped[ur], g[3]},
                       {}, {stopped[ur]});
            } else {
                add_op(t, "stop r" + std::to_string(r) + " l6", {at[ur][6]}, {stopped[ur], g[2]},
                       {}, {stopped[ur]});
            }
        }

        std::vector<int> all_dels;
        for (int r = 0; r < R; ++r) all_dels.push_back(stopped[static_cast<std::size_t>(r)]);
        for (int i = 0; i < (c1_two_bits ? 4 : 3); ++i) all_dels.push_back(g[i]);
        add_op(t, "verify-c0", {g[0], g[1]}, {done0}, all_dels);
        if (c1_two_bits) {
            add_op(t, "verify-c1", {g[2], g[3]}, {done1}, all_dels);
        } else {
            add_op(t, "verify-c1", {g[2]}, {done1}, all_dels);
        }
        return t;
    };

    // 8b. 3C Dead end when BOTH orders exceed pot_budget + 3A fast matches_static_changed:
    //     R = 2 at (l3, l3): cost(c0)=5, cost(c1)=5, d_inter(c0->c1)=10, d_inter(c1->c0)=10!
    //     Both orders need >= 15 battery; with Phi = 14, single-reset LB=5 <= 14 misses it,
    //     while d_inter catches min(5+10, 5+10) = 15 > 14!
    {
        Task t14 = build_two_reset_task(2, {3, 3}, {7, 7}, /*c1_two_bits=*/true);
        H2Result h2 =
            run_h2_pruning(t14, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr(t14, guard, h2.computed ? &h2 : nullptr);

        PotentialDeadEndDetector det_off(t14, fdr, guard, true, true, true, true, true, true, true,
                                         true, true, /*enable_v30=*/false);
        REQ(!det_off.matches_static(pack_state(fdr, t14.initial_state).data()),
            "enable_v30=false cannot catch 2-reset inter-reset dead end");

        PotentialDeadEndDetector det_on(t14, fdr, guard, true, true, true, true, true, true, true,
                                        true, true, /*enable_v30=*/true);
        REQ(det_on.debug_summary().find("ir=1") != std::string::npos,
            "v30=true must build inter-reset d_inter table (ir=1)");
        auto pk14 = pack_state(fdr, t14.initial_state);
        REQ(det_on.matches_static(pk14.data()),
            "3C d_inter MUST prune s0 when min(5+10, 5+10)=15 > Phi=14!");

        // 3A fast path: pass ONLY a carrier/battery variable in changed_vars (run_cover_dfs=false!)
        int bat0_var = -1;
        for (int f = 0; f < t14.num_base_facts; ++f) {
            if (t14.fact_names[static_cast<std::size_t>(f)] == "(bat r0 b7)") {
                bat0_var = fdr.fact_to_var(f);
                break;
            }
        }
        REQ(bat0_var >= 0, "must locate bat0_var");
        REQ(det_on.matches_static_changed(pk14.data(), {bat0_var}),
            "3A fast path (only bat var changed, cover DFS skipped) MUST STILL prune via d_inter!");
    }

    // 8c. 3C Solvable asymmetric order: (r0=l0, r1=l1), Phi = 10:
    //     Order c1->c0 costs 10 + 10 = 20 > 10, BUT order c0->c1 costs 0 + 10 = 10 <= 10!
    //     Must NOT falsely prune at s0 or anywhere along the tight 10-battery plan!
    {
        Task t10 = build_two_reset_task(2, {0, 1}, {5, 5}, /*c1_two_bits=*/true);
        H2Result h2 =
            run_h2_pruning(t10, guard, 2.0, true, true, true, true, true, true, true, true, true);
        FDREncoder fdr(t10, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(t10, fdr, guard, true, true, true, true, true, true, true,
                                     true, true, /*enable_v30=*/true);
        REQ(det.debug_summary().find("ir=1") != std::string::npos, "ir=1 must be active");

        const std::vector<std::string> plan10 = {
            "stop r0 l0", "stop r1 l1", "verify-c0",
            "mv r0 l0 l1 b5", "mv r0 l1 l2 b4", "mv r0 l2 l3 b3",
            "mv r0 l3 l4 b2", "mv r0 l4 l5 b1", "stop r0 l5",
            "mv r1 l1 l2 b5", "mv r1 l2 l3 b4", "mv r1 l3 l4 b3",
            "mv r1 l4 l5 b2", "mv r1 l5 l6 b1", "stop r1 l6",
            "verify-c1"
        };
        WorkingState cur = t10.initial_state;
        REQ(!det.matches_static(pack_state(fdr, cur).data()),
            "asymmetric order c0->c1 fits 0+10<=10 -> s0 MUST NOT be pruned!");
        for (const std::string& nm : plan10) {
            cur = apply_op_exact(t10, cur, find_op(t10, nm));
            REQ(!det.matches_static(pack_state(fdr, cur).data()),
                "ZERO false dead ends along tight 10-battery 2-reset plan!");
        }
        REQ(cur.test(t10.goal_pos[0]) && cur.test(t10.goal_pos[1]),
            "plan10 must achieve both done0 and done1");
    }

    // 8d. 3C Free-robot soundness guard (R = 3 > |B_1| = 2):
    //     r0 at l0, r1 at l1, r2 ALREADY at l6; Phi = 0!
    //     verify-c0 needs {g0, g1} (2 robots), verify-c1 needs {g2} at l6 (1 robot).
    //     Because R - |B_1| = 1 free robot covers B_2 at cost 0, d_inter(c0->c1) MUST be 0,
    //     so Phi = 0 is 100% SOLVABLE and MUST NEVER falsely prune!
    {
        Task t_free = build_two_reset_task(3, {0, 1, 6}, {0, 0, 0}, /*c1_two_bits=*/false);
        H2Result h2 =
            run_h2_pruning(t_free, guard, 2.0, true, true, true, true, true, true, true, true,
                           true);
        FDREncoder fdr(t_free, guard, h2.computed ? &h2 : nullptr);
        PotentialDeadEndDetector det(t_free, fdr, guard, true, true, true, true, true, true, true,
                                     true, true, /*enable_v30=*/true);

        const std::vector<std::string> plan0 = {
            "stop r0 l0", "stop r1 l1", "verify-c0", "stop r2 l6", "verify-c1"
        };
        WorkingState cur = t_free.initial_state;
        REQ(!det.matches_static(pack_state(fdr, cur).data()),
            "FREE-ROBOT GUARD: R=3 > |B_1|=2 free robot covers B_2 at cost 0 -> MUST NOT prune!");
        for (const std::string& nm : plan0) {
            cur = apply_op_exact(t_free, cur, find_op(t_free, nm));
            REQ(!det.matches_static(pack_state(fdr, cur).data()),
                "ZERO false dead ends along 0-battery free-robot 2-reset plan!");
        }
        REQ(cur.test(t_free.goal_pos[0]) && cur.test(t_free.goal_pos[1]),
            "0-battery plan must reach both goals");
    }

    std::cout << "[PASS] test_8_exact_max_is_and_inter_reset_d_inter\n";
}

} // namespace

int main() {
    test_1_split_tx_staged_cut_case_a_and_b();
    test_2_zero_enum_cover_landmarks_and_large_lm_graph();
    test_3_potential_coupled_lock_cover_deadends();
    test_4_disj_pre_landmarks_cap_256();
    test_5_strips_landmark_op_cap_900k();
    test_6_audit_c1_move_partner_achieves_goal();
    test_7_mixed_phase_split_cap_vposs_vexit();
    test_8_exact_max_is_and_inter_reset_d_inter();
    std::cout << "ALL v0.30 Pillar 2 (pot-cover) unit tests PASSED!\n";
    return 0;
}
