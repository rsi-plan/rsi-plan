#include "freeze_deadends.hpp"

#include <algorithm>
#include <bit>
#include <chrono>
#include <limits>
#include <utility>

namespace autoplan {

namespace {

constexpr int kMaxFreezeVars = 8192;
constexpr int kMaxFreezeOps = 200000;
constexpr int kMaxFreezeTokDom = 512;
constexpr int kMaxFreezeTokens = 128;
constexpr int kMaxFreezeCells = 512;
constexpr int kMaxBipartiteTokens = 64;
constexpr int kMaxBipartiteGoals = 64;

struct FreezeOpMod {
    int var = -1;
    int pre_val = -1;
    int post_val = -1;
};

} // namespace

FreezeDeadEndDetector::FreezeDeadEndDetector(const Task& task,
                                             const FDREncoder& fdr,
                                             ResourceGuard& guard,
                                             bool enable_v25,
                                             bool enable_v26)
    : fdr_(fdr) {
    if (!enable_v25 || task.has_axioms() || task.has_conditional_effects() ||
        task.has_extra_conds()) {
        return;
    }

    const int max_tok_dom = enable_v26 ? 2048 : kMaxFreezeTokDom;
    const int max_cells = enable_v26 ? 2048 : kMaxFreezeCells;

    const int num_vars = fdr_.num_vars();
    const int n_base = std::max(0, task.num_base_facts);
    const int num_ops = static_cast<int>(task.operators.size());
    if (num_vars <= 0 || num_vars > kMaxFreezeVars || n_base <= 0 || num_ops <= 0 ||
        num_ops > kMaxFreezeOps || task.goal_pos.empty()) {
        return;
    }

    const auto& mutex_groups = fdr_.mutex_groups();
    if (mutex_groups.empty()) return;

    const auto t_start = std::chrono::steady_clock::now();
    const double ctor_budget_sec = enable_v26 ? 0.12 : 0.05;
    auto over_budget = [&]() -> bool {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - t_start).count() >
               ctor_budget_sec;
    };

    // 1. Initial FDR state values (used for inductive goal-cell verification).
    std::vector<int> var_init_val(static_cast<std::size_t>(num_vars), -1);
    for (int v = 0; v < num_vars; ++v) {
        const int ds = fdr_.var_domain_size(v);
        int found = -1;
        int cnt = 0;
        for (int d = 0; d < ds; ++d) {
            const int f = fdr_.var_fact(v, d);
            if (f >= 0 && f < n_base && task.initial_state.test(f)) {
                found = d;
                ++cnt;
            }
        }
        if (cnt == 1) var_init_val[static_cast<std::size_t>(v)] = found;
        else if (cnt == 0) var_init_val[static_cast<std::size_t>(v)] = fdr_.var_none_val(v);
    }

    // 2. Parse exact unconditional STRIPS operator preconditions and variable effects.
    std::vector<std::uint8_t> op_dead(static_cast<std::size_t>(num_ops), 0U);
    std::vector<std::uint8_t> var_has_unsafe(static_cast<std::size_t>(num_vars), 0U);
    std::vector<std::uint8_t> var_has_unk_pre(static_cast<std::size_t>(num_vars), 0U);

    std::vector<int> op_pre_off(static_cast<std::size_t>(num_ops) + 1ULL, 0);
    std::vector<std::pair<int, int>> op_pre_data;
    op_pre_data.reserve(static_cast<std::size_t>(num_ops) * 4ULL);

    std::vector<int> op_eff_off(static_cast<std::size_t>(num_ops) + 1ULL, 0);
    std::vector<FreezeOpMod> op_eff_data;
    op_eff_data.reserve(static_cast<std::size_t>(num_ops) * 3ULL);

    std::vector<int> tmp_pre_val(static_cast<std::size_t>(num_vars), -1);
    std::vector<int> touched_pre_vars;
    std::vector<int> tmp_add_val(static_cast<std::size_t>(num_vars), -1);
    std::vector<std::uint8_t> tmp_add_conflict(static_cast<std::size_t>(num_vars), 0U);
    std::vector<std::uint8_t> tmp_del_flag(static_cast<std::size_t>(num_vars), 0U);
    std::vector<int> tmp_del_val(static_cast<std::size_t>(num_vars), -1);
    std::vector<int> touched_eff_vars;

    // Index positive binary goal facts for 1-hop auxiliary goal flag discovery (e.g. at-goal / in-depot).
    std::vector<int> fact_to_bgoal(static_cast<std::size_t>(n_base), -1);
    struct BinGoalInfo {
        int fact = -1;
        int var = -1;
        int val = -1;
        std::vector<int> add_ops; // all non-dead ops with fact in add_effects
    };
    std::vector<BinGoalInfo> bin_goals;
    std::vector<int> var_direct_goal(static_cast<std::size_t>(num_vars), -1);
    std::vector<std::uint8_t> var_goal_conflict(static_cast<std::size_t>(num_vars), 0U);

    for (int gf : task.goal_pos) {
        if (gf < 0 || gf >= n_base) continue;
        const int v = fdr_.fact_to_var(gf);
        const int val = fdr_.fact_to_val(gf);
        const std::size_t uv = static_cast<std::size_t>(v);
        if (var_direct_goal[uv] < 0) var_direct_goal[uv] = val;
        else if (var_direct_goal[uv] != val) var_goal_conflict[uv] = 1U;

        if (fdr_.var_domain_size(v) == 2 && fdr_.var_fact(v, val) == gf &&
            fact_to_bgoal[static_cast<std::size_t>(gf)] < 0) {
            fact_to_bgoal[static_cast<std::size_t>(gf)] = static_cast<int>(bin_goals.size());
            bin_goals.push_back(BinGoalInfo{gf, v, val, {}});
        }
    }

    for (int oi = 0; oi < num_ops; ++oi) {
        if ((oi & 4095) == 0) {
            guard.check_periodic();
            if (over_budget()) return;
        }
        const auto& op = task.operators[static_cast<std::size_t>(oi)];
        touched_pre_vars.clear();
        touched_eff_vars.clear();

        bool dead = false;
        for (int f : op.pos_pre) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            const std::size_t uv = static_cast<std::size_t>(v);
            if (tmp_pre_val[uv] < 0) {
                tmp_pre_val[uv] = val;
                touched_pre_vars.push_back(v);
            } else if (tmp_pre_val[uv] != val) {
                dead = true;
                break;
            }
        }
        if (!dead) {
            for (int f : op.neg_pre) {
                if (f < 0 || f >= n_base) continue;
                const int v = fdr_.fact_to_var(f);
                const int val = fdr_.fact_to_val(f);
                const std::size_t uv = static_cast<std::size_t>(v);
                if (tmp_pre_val[uv] == val) {
                    dead = true;
                    break;
                }
                if (tmp_pre_val[uv] < 0 && fdr_.var_domain_size(v) == 2) {
                    tmp_pre_val[uv] = 1 - val;
                    touched_pre_vars.push_back(v);
                }
            }
        }

        if (dead) {
            op_dead[static_cast<std::size_t>(oi)] = 1U;
            for (int v : touched_pre_vars) tmp_pre_val[static_cast<std::size_t>(v)] = -1;
            op_pre_off[static_cast<std::size_t>(oi + 1)] = static_cast<int>(op_pre_data.size());
            op_eff_off[static_cast<std::size_t>(oi + 1)] = static_cast<int>(op_eff_data.size());
            continue;
        }

        for (int v : touched_pre_vars) {
            op_pre_data.emplace_back(v, tmp_pre_val[static_cast<std::size_t>(v)]);
        }
        op_pre_off[static_cast<std::size_t>(oi + 1)] = static_cast<int>(op_pre_data.size());

        for (int f : op.add_effects) {
            if (f < 0 || f >= n_base) continue;
            const int bg = fact_to_bgoal[static_cast<std::size_t>(f)];
            if (bg >= 0) {
                bin_goals[static_cast<std::size_t>(bg)].add_ops.push_back(oi);
            }
            const int v = fdr_.fact_to_var(f);
            const std::size_t uv = static_cast<std::size_t>(v);
            const int val = fdr_.fact_to_val(f);
            if (tmp_add_val[uv] < 0) {
                tmp_add_val[uv] = val;
                touched_eff_vars.push_back(v);
            } else if (tmp_add_val[uv] != val) {
                var_has_unsafe[uv] = 1U;
                tmp_add_conflict[uv] = 1U;
            }
        }
        for (int f : op.del_effects) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            const std::size_t uv = static_cast<std::size_t>(v);
            const int val = fdr_.fact_to_val(f);
            if (tmp_add_val[uv] == val) continue; // add overrides del
            if (tmp_add_val[uv] < 0 && !tmp_del_flag[uv]) {
                touched_eff_vars.push_back(v);
            }
            tmp_del_flag[uv] = 1U;
            if (tmp_del_val[uv] < 0) tmp_del_val[uv] = val;
            else if (tmp_del_val[uv] != val) tmp_del_val[uv] = -2;
        }

        for (int v : touched_eff_vars) {
            const std::size_t uv = static_cast<std::size_t>(v);
            const int pre_v = tmp_pre_val[uv];
            const int add_v = tmp_add_val[uv];
            const int nv = fdr_.var_none_val(v);
            if (!tmp_add_conflict[uv]) {
                if (add_v >= 0) {
                    if (pre_v >= 0) {
                        if (pre_v != add_v) {
                            op_eff_data.push_back(FreezeOpMod{v, pre_v, add_v});
                        }
                    } else {
                        var_has_unk_pre[uv] = 1U;
                        op_eff_data.push_back(FreezeOpMod{v, -1, add_v});
                    }
                } else if (tmp_del_flag[uv]) {
                    if (nv >= 0 && pre_v >= 0 && tmp_del_val[uv] == pre_v) {
                        if (pre_v != nv) {
                            op_eff_data.push_back(FreezeOpMod{v, pre_v, nv});
                        }
                    } else if (nv >= 0 && pre_v >= 0 && tmp_del_val[uv] >= 0 &&
                               tmp_del_val[uv] != pre_v) {
                        // Guaranteed no-op on v
                    } else {
                        var_has_unsafe[uv] = 1U;
                    }
                }
            }
            tmp_add_val[uv] = -1;
            tmp_add_conflict[uv] = 0U;
            tmp_del_flag[uv] = 0U;
            tmp_del_val[uv] = -1;
        }
        op_eff_off[static_cast<std::size_t>(oi + 1)] = static_cast<int>(op_eff_data.size());

        for (int v : touched_pre_vars) tmp_pre_val[static_cast<std::size_t>(v)] = -1;
    }

    if (over_budget()) return;

    auto get_op_pre_val = [&](int oi, int v) -> int {
        const int pb = op_pre_off[static_cast<std::size_t>(oi)];
        const int pe = op_pre_off[static_cast<std::size_t>(oi + 1)];
        for (int pi = pb; pi < pe; ++pi) {
            if (op_pre_data[static_cast<std::size_t>(pi)].first == v) {
                return op_pre_data[static_cast<std::size_t>(pi)].second;
            }
        }
        return -1;
    };

    // Index clean multi-valued variable modifying ops (every op has exact pre != post).
    std::vector<std::uint8_t> is_clean_mv(static_cast<std::size_t>(num_vars), 0U);
    for (int v = 0; v < num_vars; ++v) {
        const std::size_t uv = static_cast<std::size_t>(v);
        const int ds = fdr_.var_domain_size(v);
        if (ds >= 4 && ds <= max_tok_dom && !var_has_unsafe[uv] && !var_has_unk_pre[uv]) {
            is_clean_mv[uv] = 1U;
        }
    }

    std::vector<std::vector<int>> var_mod_ops(static_cast<std::size_t>(num_vars));
    for (int oi = 0; oi < num_ops; ++oi) {
        if (op_dead[static_cast<std::size_t>(oi)]) continue;
        const int eb = op_eff_off[static_cast<std::size_t>(oi)];
        const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
        for (int ei = eb; ei < ee; ++ei) {
            const int v = op_eff_data[static_cast<std::size_t>(ei)].var;
            if (is_clean_mv[static_cast<std::size_t>(v)]) {
                var_mod_ops[static_cast<std::size_t>(v)].push_back(oi);
            }
        }
    }

    // 3. Discover goal-constrained movable candidate tokens:
    //    (a) Direct positive goal on clean multi-valued variable v, OR
    //    (b) 1-hop binary goal flag gv whose every achieving op modifies v (filtering shared agents
    //        such as a mobile agent variable by selecting the unique minimum-frequency owner of each flag).
    struct CandTok {
        int var = -1;
        int ds = 0;
        int goal_var = -1;
        int goal_val = -1;
        int bgoal_idx = -1; // index into bin_goals if !goal_on_pos
        bool goal_on_pos = true;
        bool is_goal_token = true;
    };
    std::vector<CandTok> cands;
    std::vector<int> var_to_cand(static_cast<std::size_t>(num_vars), -1);

    for (int v = 0; v < num_vars; ++v) {
        const std::size_t uv = static_cast<std::size_t>(v);
        if (!is_clean_mv[uv] || var_mod_ops[uv].empty()) continue;
        if (var_direct_goal[uv] >= 0 && !var_goal_conflict[uv]) {
            var_to_cand[uv] = static_cast<int>(cands.size());
            cands.push_back(
                CandTok{v, fdr_.var_domain_size(v), v, var_direct_goal[uv], -1, true, true});
        }
    }

    if (!bin_goals.empty() && !over_budget()) {
        std::vector<std::vector<int>> bg_shared_mv(bin_goals.size());
        std::vector<int> var_bg_freq(static_cast<std::size_t>(num_vars), 0);
        std::vector<int> op_seen_v(static_cast<std::size_t>(num_vars), 0);
        int seen_st = 0;

        for (std::size_t gi = 0; gi < bin_goals.size(); ++gi) {
            const auto& bg = bin_goals[gi];
            if (var_goal_conflict[static_cast<std::size_t>(bg.var)] || bg.add_ops.empty()) {
                continue;
            }
            bool first_ach = true;
            std::vector<int> inter;
            for (int oi : bg.add_ops) {
                if (get_op_pre_val(oi, bg.var) == bg.val) continue; // already true before op
                const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                if (first_ach) {
                    first_ach = false;
                    for (int ei = eb; ei < ee; ++ei) {
                        const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                        if (ef.var != bg.var && is_clean_mv[static_cast<std::size_t>(ef.var)] &&
                            ef.pre_val >= 0 && ef.post_val >= 0 && ef.pre_val != ef.post_val) {
                            inter.push_back(ef.var);
                        }
                    }
                    std::sort(inter.begin(), inter.end());
                    inter.erase(std::unique(inter.begin(), inter.end()), inter.end());
                } else {
                    ++seen_st;
                    for (int ei = eb; ei < ee; ++ei) {
                        const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                        if (ef.var != bg.var && is_clean_mv[static_cast<std::size_t>(ef.var)] &&
                            ef.pre_val >= 0 && ef.post_val >= 0 && ef.pre_val != ef.post_val) {
                            op_seen_v[static_cast<std::size_t>(ef.var)] = seen_st;
                        }
                    }
                    std::size_t write = 0;
                    for (int v : inter) {
                        if (op_seen_v[static_cast<std::size_t>(v)] == seen_st) {
                            inter[write++] = v;
                        }
                    }
                    inter.resize(write);
                }
                if (inter.empty()) break;
            }
            if (!first_ach && !inter.empty()) {
                for (int v : inter) ++var_bg_freq[static_cast<std::size_t>(v)];
                bg_shared_mv[gi] = std::move(inter);
            }
        }

        for (std::size_t gi = 0; gi < bin_goals.size(); ++gi) {
            const auto& sh = bg_shared_mv[gi];
            if (sh.empty()) continue;
            int min_freq = std::numeric_limits<int>::max();
            for (int v : sh) {
                const int f = var_bg_freq[static_cast<std::size_t>(v)];
                if (f < min_freq) min_freq = f;
            }
            int owner = -1;
            int min_cnt = 0;
            for (int v : sh) {
                if (var_bg_freq[static_cast<std::size_t>(v)] == min_freq) {
                    owner = v;
                    ++min_cnt;
                }
            }
            if (min_cnt == 1 && owner >= 0 &&
                var_to_cand[static_cast<std::size_t>(owner)] < 0 &&
                !var_mod_ops[static_cast<std::size_t>(owner)].empty()) {
                var_to_cand[static_cast<std::size_t>(owner)] = static_cast<int>(cands.size());
                cands.push_back(CandTok{owner, fdr_.var_domain_size(owner), bin_goals[gi].var,
                                        bin_goals[gi].val, static_cast<int>(gi), false, true});
            }
        }
    }

    const std::size_t min_goal_cands = enable_v26 ? 1ULL : 2ULL;
    if (cands.size() < min_goal_cands || over_budget()) return;
    const std::size_t num_goal_cands = cands.size();

    // 4. Discover shared mutex-verified cells from fdr_.mutex_groups().
    struct CellCand {
        int gid = -1;
        int mg_size = 0;
        std::vector<std::pair<int, int>> pairs; // (cand_idx, val)
    };
    std::vector<CellCand> cell_cands;
    std::vector<int> cand_seen(cands.size(), 0);
    int mg_st = 0;

    for (std::size_t gid = 0; gid < mutex_groups.size(); ++gid) {
        if ((gid & 1023ULL) == 0ULL && over_budget()) return;
        const auto& mg = mutex_groups[gid];
        if (mg.size() < 2ULL) continue;
        ++mg_st;
        std::vector<std::pair<int, int>> pairs;
        bool dup_tok = false;
        for (int f : mg) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            const int ci = var_to_cand[static_cast<std::size_t>(v)];
            if (ci < 0) continue;
            if (cand_seen[static_cast<std::size_t>(ci)] == mg_st) {
                dup_tok = true;
                break;
            }
            cand_seen[static_cast<std::size_t>(ci)] = mg_st;
            pairs.emplace_back(ci, fdr_.fact_to_val(f));
        }
        if (!dup_tok && pairs.size() >= 2ULL) {
            cell_cands.push_back(
                CellCand{static_cast<int>(gid), static_cast<int>(mg.size()), std::move(pairs)});
        }
    }
    // Under enable_v26: if only 1 goal token exists (or < 2 goal-only cells), allow cells shared
    // between >= 1 goal token and >= 1 clean non-goal movable variable in the same mutex group.
    if (enable_v26 && cell_cands.size() < 2ULL) {
        cell_cands.clear();
        std::vector<int> ng_seen(static_cast<std::size_t>(num_vars), 0);
        for (std::size_t gid = 0; gid < mutex_groups.size(); ++gid) {
            if ((gid & 1023ULL) == 0ULL && over_budget()) return;
            const auto& mg = mutex_groups[gid];
            if (mg.size() < 2ULL) continue;
            ++mg_st;
            std::vector<std::pair<int, int>> pairs;
            bool dup_tok = false;
            int n_nongoal_mv = 0;
            for (int f : mg) {
                if (f < 0 || f >= n_base) continue;
                const int v = fdr_.fact_to_var(f);
                const std::size_t uv = static_cast<std::size_t>(v);
                const int ci = var_to_cand[uv];
                if (ci >= 0) {
                    if (cand_seen[static_cast<std::size_t>(ci)] == mg_st) {
                        dup_tok = true;
                        break;
                    }
                    cand_seen[static_cast<std::size_t>(ci)] = mg_st;
                    pairs.emplace_back(ci, fdr_.fact_to_val(f));
                } else if (is_clean_mv[uv] && !var_mod_ops[uv].empty()) {
                    if (ng_seen[uv] == mg_st) {
                        dup_tok = true;
                        break;
                    }
                    ng_seen[uv] = mg_st;
                    ++n_nongoal_mv;
                }
            }
            if (!dup_tok && !pairs.empty() &&
                (pairs.size() + static_cast<std::size_t>(n_nongoal_mv) >= 2ULL)) {
                cell_cands.push_back(
                    CellCand{static_cast<int>(gid), static_cast<int>(mg.size()), std::move(pairs)});
            }
        }
    }
    if (cell_cands.empty()) return;

    std::sort(cell_cands.begin(), cell_cands.end(), [](const CellCand& a, const CellCand& b) {
        if (a.pairs.size() != b.pairs.size()) return a.pairs.size() > b.pairs.size();
        if (a.mg_size != b.mg_size) return a.mg_size > b.mg_size;
        return a.gid < b.gid;
    });

    std::vector<std::vector<int>> cand_val_to_cell(cands.size());
    for (std::size_t ci = 0; ci < cands.size(); ++ci) {
        cand_val_to_cell[ci].assign(static_cast<std::size_t>(cands[ci].ds), -1);
    }

    int raw_num_cells = 0;
    std::vector<int> selected_cell_gids;
    for (const auto& cc : cell_cands) {
        if (raw_num_cells >= max_cells) break;
        bool clash = false;
        for (const auto& [ci, val] : cc.pairs) {
            if (cand_val_to_cell[static_cast<std::size_t>(ci)][static_cast<std::size_t>(val)] >=
                0) {
                clash = true;
                break;
            }
        }
        if (clash) continue;
        const int cid = raw_num_cells++;
        selected_cell_gids.push_back(cc.gid);
        for (const auto& [ci, val] : cc.pairs) {
            cand_val_to_cell[static_cast<std::size_t>(ci)][static_cast<std::size_t>(val)] = cid;
        }
    }
    if (raw_num_cells < 2) return;

    // Under enable_v26: include clean non-goal movable variables participating cleanly in >= 2
    // of the selected shared cell mutex groups (multi-agent blocker / mover tokens).
    if (enable_v26) {
        std::vector<std::vector<std::pair<int, int>>> ng_val_cells(
            static_cast<std::size_t>(num_vars));
        std::vector<std::uint8_t> ng_bad(static_cast<std::size_t>(num_vars), 0U);
        std::vector<int> ng_cell_stamp(static_cast<std::size_t>(num_vars), -1);
        for (int cid = 0; cid < raw_num_cells; ++cid) {
            const auto& mg = mutex_groups[static_cast<std::size_t>(
                selected_cell_gids[static_cast<std::size_t>(cid)])];
            for (int f : mg) {
                if (f < 0 || f >= n_base) continue;
                const int v = fdr_.fact_to_var(f);
                const std::size_t uv = static_cast<std::size_t>(v);
                if (var_to_cand[uv] >= 0 || !is_clean_mv[uv] || var_mod_ops[uv].empty() ||
                    ng_bad[uv]) {
                    continue;
                }
                if (ng_cell_stamp[uv] == cid) {
                    ng_bad[uv] = 1U;
                    continue;
                }
                ng_cell_stamp[uv] = cid;
                ng_val_cells[uv].emplace_back(fdr_.fact_to_val(f), cid);
            }
        }
        for (int v = 0; v < num_vars; ++v) {
            const std::size_t uv = static_cast<std::size_t>(v);
            if (var_to_cand[uv] >= 0 || ng_bad[uv] || ng_val_cells[uv].size() < 2ULL) continue;
            const int ds = fdr_.var_domain_size(v);
            std::vector<int> v2c(static_cast<std::size_t>(ds), -1);
            bool val_clash = false;
            int mapped_cnt = 0;
            for (const auto& [val, cid] : ng_val_cells[uv]) {
                if (val < 0 || val >= ds || v2c[static_cast<std::size_t>(val)] >= 0) {
                    val_clash = true;
                    break;
                }
                v2c[static_cast<std::size_t>(val)] = cid;
                ++mapped_cnt;
            }
            if (!val_clash && mapped_cnt >= 2) {
                var_to_cand[uv] = static_cast<int>(cands.size());
                cands.push_back(CandTok{v, ds, -1, -1, -1, false, false});
                cand_val_to_cell.push_back(std::move(v2c));
            }
        }
    }

    // Keep tokens that map >= 2 values into shared cells (goal tokens first, capped at kMaxFreezeTokens).
    std::vector<int> kept_cands;
    num_goal_tokens_ = 0;
    for (std::size_t ci = 0; ci < cands.size(); ++ci) {
        int mapped = 0;
        for (int c : cand_val_to_cell[ci]) {
            if (c >= 0) ++mapped;
        }
        if (mapped >= 2) {
            kept_cands.push_back(static_cast<int>(ci));
            if (ci < num_goal_cands) ++num_goal_tokens_;
            if (static_cast<int>(kept_cands.size()) >= kMaxFreezeTokens) break;
        }
    }
    if (num_goal_tokens_ < 1 || kept_cands.size() < 2ULL) return;

    // Compact cell IDs to cells actually referenced by kept tokens.
    std::vector<int> old_to_new_cell(static_cast<std::size_t>(raw_num_cells), -1);
    int compact_cells = 0;
    for (int ci : kept_cands) {
        for (int c : cand_val_to_cell[static_cast<std::size_t>(ci)]) {
            if (c >= 0 && old_to_new_cell[static_cast<std::size_t>(c)] < 0) {
                old_to_new_cell[static_cast<std::size_t>(c)] = compact_cells++;
            }
        }
    }
    if (compact_cells < 2) return;
    num_cells_ = compact_cells;

    tokens_.resize(kept_cands.size());
    std::vector<int> var_to_tok(static_cast<std::size_t>(num_vars), -1);
    std::vector<std::vector<int>> cell_facts(static_cast<std::size_t>(num_cells_));
    for (std::size_t ti = 0; ti < kept_cands.size(); ++ti) {
        const auto& ct = cands[static_cast<std::size_t>(kept_cands[ti])];
        auto& tok = tokens_[ti];
        tok.var = ct.var;
        tok.ds = ct.ds;
        tok.goal_var = ct.goal_var;
        tok.goal_val = ct.goal_val;
        tok.goal_on_pos = ct.goal_on_pos;
        tok.is_goal_token = ct.is_goal_token;
        var_to_tok[static_cast<std::size_t>(ct.var)] = static_cast<int>(ti);
        tok.val_to_cell.assign(static_cast<std::size_t>(ct.ds), -1);
        for (int u = 0; u < ct.ds; ++u) {
            const int oc = cand_val_to_cell[static_cast<std::size_t>(kept_cands[ti])]
                                           [static_cast<std::size_t>(u)];
            if (oc >= 0) {
                const int nc = old_to_new_cell[static_cast<std::size_t>(oc)];
                tok.val_to_cell[static_cast<std::size_t>(u)] = nc;
                const int f = fdr_.var_fact(ct.var, u);
                if (f >= 0 && f < n_base) {
                    cell_facts[static_cast<std::size_t>(nc)].push_back(f);
                }
            }
        }
    }

    if (over_budget()) return;

    // 5. Build 100% inductively verified mutex-blocker index:
    //    (a) fact_blocks_cells[p]: cells c where p is mutex with EVERY token fact occupying cell c
    //        (requires cell c empty of all tokens).
    //    (b) fact_mover_tok[p] / fact_mover_cell[p] (under enable_v26): token fact p = (at mover, c)
    //        mutex with every OTHER token fact at c (requires mover at c and no other token at c).
    std::vector<int> cell_anchor_fact(static_cast<std::size_t>(num_cells_), -1);
    std::vector<std::uint8_t> is_anchor_fact(static_cast<std::size_t>(n_base), 0U);
    for (int c = 0; c < num_cells_; ++c) {
        if (!cell_facts[static_cast<std::size_t>(c)].empty()) {
            const int f0 = cell_facts[static_cast<std::size_t>(c)][0];
            cell_anchor_fact[static_cast<std::size_t>(c)] = f0;
            is_anchor_fact[static_cast<std::size_t>(f0)] = 1U;
        }
    }

    std::vector<std::vector<int>> anchor_to_mgs(static_cast<std::size_t>(n_base));
    for (std::size_t gid = 0; gid < mutex_groups.size(); ++gid) {
        if ((gid & 1023ULL) == 0ULL && over_budget()) return;
        for (int f : mutex_groups[gid]) {
            if (f >= 0 && f < n_base && is_anchor_fact[static_cast<std::size_t>(f)]) {
                anchor_to_mgs[static_cast<std::size_t>(f)].push_back(static_cast<int>(gid));
            }
        }
    }

    std::vector<std::vector<int>> fact_blocks_cells(static_cast<std::size_t>(n_base));
    std::vector<int> p_seen(static_cast<std::size_t>(n_base), 0);
    int p_st = 0;
    for (int c = 0; c < num_cells_; ++c) {
        if ((c & 31) == 0 && over_budget()) return;
        const int f0 = cell_anchor_fact[static_cast<std::size_t>(c)];
        if (f0 < 0) continue;
        const auto& cf = cell_facts[static_cast<std::size_t>(c)];
        ++p_st;
        for (int gid : anchor_to_mgs[static_cast<std::size_t>(f0)]) {
            for (int p : mutex_groups[static_cast<std::size_t>(gid)]) {
                if (p < 0 || p >= n_base || p_seen[static_cast<std::size_t>(p)] == p_st) continue;
                p_seen[static_cast<std::size_t>(p)] = p_st;
                bool mutex_all = true;
                for (int fj : cf) {
                    if (!fdr_.are_facts_mutex(p, fj)) {
                        mutex_all = false;
                        break;
                    }
                }
                if (mutex_all) {
                    fact_blocks_cells[static_cast<std::size_t>(p)].push_back(c);
                }
            }
        }
    }

    std::vector<int> fact_mover_tok;
    std::vector<int> fact_mover_cell;
    if (enable_v26) {
        fact_mover_tok.assign(static_cast<std::size_t>(n_base), -1);
        fact_mover_cell.assign(static_cast<std::size_t>(n_base), -1);
        for (std::size_t tj = 0; tj < tokens_.size(); ++tj) {
            const auto& tok = tokens_[tj];
            for (int u = 0; u < tok.ds; ++u) {
                const int c = tok.val_to_cell[static_cast<std::size_t>(u)];
                if (c < 0) continue;
                const int p = fdr_.var_fact(tok.var, u);
                if (p < 0 || p >= n_base) continue;
                const auto& cf = cell_facts[static_cast<std::size_t>(c)];
                bool has_other = false;
                bool mutex_others = true;
                for (int fj : cf) {
                    const int ot = var_to_tok[static_cast<std::size_t>(fdr_.fact_to_var(fj))];
                    if (ot == static_cast<int>(tj)) continue;
                    has_other = true;
                    if (!fdr_.are_facts_mutex(p, fj)) {
                        mutex_others = false;
                        break;
                    }
                }
                if (has_other && mutex_others) {
                    fact_mover_tok[static_cast<std::size_t>(p)] = static_cast<int>(tj);
                    fact_mover_cell[static_cast<std::size_t>(p)] = c;
                }
            }
        }
    }

    // 6. Build exhaustive per-token cell transitions with verified blocker preconditions.
    bool any_blockable_cell = false;
    bool all_goal_stay_in_cells = true;
    std::vector<int> req_cells_buf;
    std::vector<std::pair<int, int>> mover_reqs_buf;

    for (std::size_t ti = 0; ti < tokens_.size(); ++ti) {
        if (over_budget()) return;
        auto& tok = tokens_[ti];
        const int v = tok.var;
        std::vector<std::vector<Transition>> ctrans(static_cast<std::size_t>(num_cells_));
        std::vector<std::uint8_t> cell_mapped(static_cast<std::size_t>(num_cells_), 0U);
        for (int c : tok.val_to_cell) {
            if (c >= 0) cell_mapped[static_cast<std::size_t>(c)] = 1U;
        }

        for (int oi : var_mod_ops[static_cast<std::size_t>(v)]) {
            int pre_v = -1;
            int post_v = -1;
            const int eb = op_eff_off[static_cast<std::size_t>(oi)];
            const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
            for (int ei = eb; ei < ee; ++ei) {
                const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                if (ef.var == v) {
                    pre_v = ef.pre_val;
                    post_v = ef.post_val;
                    break;
                }
            }
            if (pre_v < 0 || post_v < 0 || pre_v == post_v) continue;
            const int c_src = tok.val_to_cell[static_cast<std::size_t>(pre_v)];
            const int c_dst = tok.val_to_cell[static_cast<std::size_t>(post_v)];
            if (tok.is_goal_token && (c_src < 0 || c_dst < 0)) all_goal_stay_in_cells = false;
            if (c_src < 0) continue;

            req_cells_buf.clear();
            mover_reqs_buf.clear();
            const auto& op = task.operators[static_cast<std::size_t>(oi)];
            for (int p : op.pos_pre) {
                if (p < 0 || p >= n_base) continue;
                for (int bc : fact_blocks_cells[static_cast<std::size_t>(p)]) {
                    if (bc != c_src) req_cells_buf.push_back(bc);
                }
                if (enable_v26) {
                    const int mt = fact_mover_tok[static_cast<std::size_t>(p)];
                    const int mc = fact_mover_cell[static_cast<std::size_t>(p)];
                    if (mt >= 0 && mt != static_cast<int>(ti) && mc >= 0 && mc != c_src) {
                        mover_reqs_buf.emplace_back(mc, mt);
                    }
                }
            }

            int req1 = -1;
            int req2 = -1;
            int mover_tok = -1;
            if (c_dst >= 0 && c_dst != c_src) {
                for (int bc : req_cells_buf) {
                    if (bc == c_dst) {
                        req1 = c_dst;
                        break;
                    }
                }
            }
            for (int bc : req_cells_buf) {
                if (req1 < 0) {
                    req1 = bc;
                } else if (bc != req1 && req2 < 0) {
                    req2 = bc;
                    break;
                }
            }
            if (req2 < 0 && !mover_reqs_buf.empty()) {
                for (const auto& [mc, mt] : mover_reqs_buf) {
                    if (mc != req1) {
                        req2 = mc;
                        mover_tok = mt;
                        break;
                    }
                }
            }
            ctrans[static_cast<std::size_t>(c_src)].push_back(
                Transition{c_dst, req1, req2, mover_tok});
        }

        tok.trans_off.assign(static_cast<std::size_t>(num_cells_ + 1), 0);
        for (int c = 0; c < num_cells_; ++c) {
            auto& lst = ctrans[static_cast<std::size_t>(c)];
            std::sort(lst.begin(), lst.end(), [](const Transition& a, const Transition& b) {
                if (a.next_cell != b.next_cell) return a.next_cell < b.next_cell;
                if (a.req_cell1 != b.req_cell1) return a.req_cell1 < b.req_cell1;
                if (a.req_cell2 != b.req_cell2) return a.req_cell2 < b.req_cell2;
                return a.mover_tok < b.mover_tok;
            });
            lst.erase(std::unique(lst.begin(), lst.end(),
                                  [](const Transition& a, const Transition& b) {
                                      return a.next_cell == b.next_cell &&
                                             a.req_cell1 == b.req_cell1 &&
                                             a.req_cell2 == b.req_cell2 &&
                                             a.mover_tok == b.mover_tok;
                                  }),
                      lst.end());

            if (cell_mapped[static_cast<std::size_t>(c)] && !lst.empty()) {
                bool all_blocked_possible = true;
                for (const auto& tr : lst) {
                    if (tr.req_cell1 < 0 && tr.req_cell2 < 0) {
                        all_blocked_possible = false;
                        break;
                    }
                }
                if (all_blocked_possible) any_blockable_cell = true;
            }
            for (const auto& tr : lst) tok.trans_dat.push_back(tr);
            tok.trans_off[static_cast<std::size_t>(c + 1)] = static_cast<int>(tok.trans_dat.size());
        }
    }

    if (!any_blockable_cell || over_budget()) {
        tokens_.clear();
        num_cells_ = 0;
        num_goal_tokens_ = 0;
        return;
    }

    // 7. Inductively verify shared exclusive goal cells for Sound Hall Bipartite Matching
    //    (LHS = goal tokens [0 .. num_goal_tokens_), while frozen non-goal tokens still block cells).
    if (all_goal_stay_in_cells && num_goal_tokens_ >= 2 &&
        num_goal_tokens_ <= kMaxBipartiteTokens && !over_budget()) {
        bool bip_ok = true;
        std::vector<std::uint8_t> cell_is_any_goal(static_cast<std::size_t>(num_cells_), 0U);
        const std::size_t n_goal_sz = static_cast<std::size_t>(num_goal_tokens_);

        for (std::size_t ti = 0; ti < n_goal_sz && bip_ok; ++ti) {
            auto& tok = tokens_[ti];
            const auto& ct = cands[static_cast<std::size_t>(kept_cands[ti])];
            tok.is_goal_cell.assign(static_cast<std::size_t>(num_cells_), 0U);
            std::vector<std::uint8_t> is_gval(static_cast<std::size_t>(tok.ds), 0U);

            if (tok.goal_on_pos) {
                if (tok.goal_val >= 0 && tok.goal_val < tok.ds) {
                    is_gval[static_cast<std::size_t>(tok.goal_val)] = 1U;
                } else {
                    bip_ok = false;
                }
            } else {
                const auto& bg = bin_goals[static_cast<std::size_t>(ct.bgoal_idx)];
                const int gv = bg.var;
                const int gval = bg.val;
                const int gf = bg.fact;
                const int other_gf = fdr_.var_fact(gv, 1 - gval);

                // Initial state check
                if (var_init_val[static_cast<std::size_t>(gv)] == gval) {
                    const int iv = var_init_val[static_cast<std::size_t>(tok.var)];
                    if (iv < 0 || iv >= tok.ds) {
                        bip_ok = false;
                        break;
                    }
                    is_gval[static_cast<std::size_t>(iv)] = 1U;
                }

                // Case (a): every op adding gf
                for (int oi : bg.add_ops) {
                    int post_v = -1;
                    const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                    const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                    for (int ei = eb; ei < ee; ++ei) {
                        const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                        if (ef.var == tok.var) {
                            post_v = ef.post_val;
                            break;
                        }
                    }
                    if (post_v < 0) post_v = get_op_pre_val(oi, tok.var);
                    if (post_v < 0 || post_v >= tok.ds) {
                        bip_ok = false;
                        break;
                    }
                    is_gval[static_cast<std::size_t>(post_v)] = 1U;
                }
                if (!bip_ok) break;

                // Case (b): every op modifying tok.var that does NOT clear gv and can fire with gv==gval
                for (int oi : var_mod_ops[static_cast<std::size_t>(tok.var)]) {
                    const auto& op = task.operators[static_cast<std::size_t>(oi)];
                    bool adds_gf = false;
                    bool adds_other = false;
                    for (int af : op.add_effects) {
                        if (af == gf) adds_gf = true;
                        else if (other_gf >= 0 && af == other_gf) adds_other = true;
                    }
                    if (adds_gf) continue; // already handled in Case (a)
                    bool dels_gf = false;
                    for (int df : op.del_effects) {
                        if (df == gf) {
                            dels_gf = true;
                            break;
                        }
                    }
                    if (dels_gf || adds_other) continue; // clears gv -> post state has gv != gval

                    // Check if op can fire while gv == gval
                    if (get_op_pre_val(oi, gv) == 1 - gval) continue;
                    bool pre_mutex_gf = false;
                    for (int pf : op.pos_pre) {
                        if (fdr_.are_facts_mutex(pf, gf)) {
                            pre_mutex_gf = true;
                            break;
                        }
                    }
                    if (pre_mutex_gf) continue;

                    const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                    const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                    for (int ei = eb; ei < ee; ++ei) {
                        const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                        if (ef.var == tok.var && ef.post_val >= 0 && ef.post_val < tok.ds) {
                            is_gval[static_cast<std::size_t>(ef.post_val)] = 1U;
                            break;
                        }
                    }
                }
            }

            bool any_gc = false;
            for (int u = 0; u < tok.ds; ++u) {
                if (!is_gval[static_cast<std::size_t>(u)]) continue;
                const int c = tok.val_to_cell[static_cast<std::size_t>(u)];
                if (c < 0) {
                    bip_ok = false;
                    break;
                }
                tok.is_goal_cell[static_cast<std::size_t>(c)] = 1U;
                cell_is_any_goal[static_cast<std::size_t>(c)] = 1U;
                any_gc = true;
            }
            if (!any_gc) bip_ok = false;
        }

        // Bulletproof soundness: require NO goal-token transition can exit the mapped cell set.
        if (bip_ok) {
            for (std::size_t ti = 0; ti < n_goal_sz && bip_ok; ++ti) {
                for (const auto& tr : tokens_[ti].trans_dat) {
                    if (tr.next_cell < 0) {
                        bip_ok = false;
                        break;
                    }
                }
            }
        }

        if (bip_ok) {
            goal_cells_.clear();
            cell_to_gslot_.assign(static_cast<std::size_t>(num_cells_), -1);
            for (int c = 0; c < num_cells_; ++c) {
                if (!cell_is_any_goal[static_cast<std::size_t>(c)]) continue;
                if (static_cast<int>(goal_cells_.size()) >= kMaxBipartiteGoals) {
                    bip_ok = false;
                    break;
                }
                // Verify pairwise mutual exclusion among all tokens occupying goal cell c.
                const auto& cf = cell_facts[static_cast<std::size_t>(c)];
                for (std::size_t a = 0; a < cf.size() && bip_ok; ++a) {
                    for (std::size_t b = a + 1ULL; b < cf.size(); ++b) {
                        if (!fdr_.are_facts_mutex(cf[a], cf[b])) {
                            bip_ok = false;
                            break;
                        }
                    }
                }
                if (!bip_ok) break;
                cell_to_gslot_[static_cast<std::size_t>(c)] = static_cast<int>(goal_cells_.size());
                goal_cells_.push_back(c);
            }
        }

        if (bip_ok && !goal_cells_.empty()) {
            // Precompute static non-frozen goal-slot reachability bitmasks via reverse-graph BFS.
            const std::size_t n_tok_bip = n_goal_sz;
            const std::size_t n_cells_sz = static_cast<std::size_t>(num_cells_);
            static_reach_bitmask_.assign(n_tok_bip * n_cells_sz, 0ULL);
            std::vector<int> rev_off(n_cells_sz + 1ULL, 0);
            std::vector<int> rev_dat;
            std::vector<int> rev_vis(n_cells_sz, 0);
            std::vector<int> rev_q;
            rev_q.reserve(n_cells_sz);
            int rev_stamp = 0;

            for (std::size_t ti = 0; ti < n_tok_bip && bip_ok; ++ti) {
                if (over_budget()) {
                    bip_ok = false;
                    break;
                }
                const auto& tok = tokens_[ti];
                std::fill(rev_off.begin(), rev_off.end(), 0);
                for (int u = 0; u < num_cells_; ++u) {
                    const int tb = tok.trans_off[static_cast<std::size_t>(u)];
                    const int te = tok.trans_off[static_cast<std::size_t>(u + 1)];
                    for (int ei = tb; ei < te; ++ei) {
                        const int v = tok.trans_dat[static_cast<std::size_t>(ei)].next_cell;
                        if (v >= 0 && v < num_cells_) {
                            ++rev_off[static_cast<std::size_t>(v) + 1ULL];
                        }
                    }
                }
                for (int c = 0; c < num_cells_; ++c) {
                    rev_off[static_cast<std::size_t>(c) + 1ULL] +=
                        rev_off[static_cast<std::size_t>(c)];
                }
                rev_dat.assign(static_cast<std::size_t>(rev_off.back()), 0);
                std::vector<int> wpos = rev_off;
                for (int u = 0; u < num_cells_; ++u) {
                    const int tb = tok.trans_off[static_cast<std::size_t>(u)];
                    const int te = tok.trans_off[static_cast<std::size_t>(u + 1)];
                    for (int ei = tb; ei < te; ++ei) {
                        const int v = tok.trans_dat[static_cast<std::size_t>(ei)].next_cell;
                        if (v >= 0 && v < num_cells_) {
                            rev_dat[static_cast<std::size_t>(wpos[static_cast<std::size_t>(v)]++)] = u;
                        }
                    }
                }

                std::uint64_t* tok_masks = static_reach_bitmask_.data() + ti * n_cells_sz;
                for (std::size_t gs = 0; gs < goal_cells_.size(); ++gs) {
                    const int gc = goal_cells_[gs];
                    if (!tok.is_goal_cell[static_cast<std::size_t>(gc)]) continue;
                    const std::uint64_t bit = 1ULL << gs;
                    ++rev_stamp;
                    rev_q.clear();
                    rev_vis[static_cast<std::size_t>(gc)] = rev_stamp;
                    rev_q.push_back(gc);
                    tok_masks[static_cast<std::size_t>(gc)] |= bit;
                    for (std::size_t qi = 0; qi < rev_q.size(); ++qi) {
                        const int cur = rev_q[qi];
                        const int rb = rev_off[static_cast<std::size_t>(cur)];
                        const int re = rev_off[static_cast<std::size_t>(cur + 1)];
                        for (int ri = rb; ri < re; ++ri) {
                            const int prev = rev_dat[static_cast<std::size_t>(ri)];
                            const std::size_t uprev = static_cast<std::size_t>(prev);
                            if (rev_vis[uprev] != rev_stamp) {
                                rev_vis[uprev] = rev_stamp;
                                rev_q.push_back(prev);
                                tok_masks[uprev] |= bit;
                            }
                        }
                    }
                }
            }
        }

        if (bip_ok && !goal_cells_.empty()) {
            has_bipartite_goals_ = true;
        } else {
            goal_cells_.clear();
            cell_to_gslot_.clear();
            static_reach_bitmask_.clear();
        }
    }

    // 8. Finalize relevant variable/operator masks and pre-allocate zero-allocation scratch buffers.
    var_relevant_.assign(static_cast<std::size_t>(num_vars), 0U);
    for (const auto& tok : tokens_) {
        if (tok.var >= 0 && tok.var < num_vars) {
            var_relevant_[static_cast<std::size_t>(tok.var)] = 1U;
        }
        if (tok.goal_var >= 0 && tok.goal_var < num_vars) {
            var_relevant_[static_cast<std::size_t>(tok.goal_var)] = 1U;
        }
    }

    op_relevant_.assign(static_cast<std::size_t>(num_ops), 0U);
    for (int oi = 0; oi < num_ops; ++oi) {
        const auto& op = task.operators[static_cast<std::size_t>(oi)];
        bool rel = false;
        for (int f : op.add_effects) {
            if (f >= 0 && f < n_base) {
                const int v = fdr_.fact_to_var(f);
                if (v >= 0 && v < num_vars && var_relevant_[static_cast<std::size_t>(v)] != 0U) {
                    rel = true;
                    break;
                }
            }
        }
        if (!rel) {
            for (int f : op.del_effects) {
                if (f >= 0 && f < n_base) {
                    const int v = fdr_.fact_to_var(f);
                    if (v >= 0 && v < num_vars &&
                        var_relevant_[static_cast<std::size_t>(v)] != 0U) {
                        rel = true;
                        break;
                    }
                }
            }
        }
        if (rel) op_relevant_[static_cast<std::size_t>(oi)] = 1U;
    }

    const std::size_t n_tok = tokens_.size();
    tok_cell_.assign(n_tok, -1);
    tok_at_goal_.assign(n_tok, 0U);
    tok_can_move_.assign(n_tok, 0U);
    cell_free_.assign(static_cast<std::size_t>(num_cells_), 0U);
    cell_frozen_.assign(static_cast<std::size_t>(num_cells_), 0U);
    cell_frozen_tok_.assign(static_cast<std::size_t>(num_cells_), -1);
    bfs_q_.reserve(static_cast<std::size_t>(num_cells_));
    vis_stamp_.assign(static_cast<std::size_t>(num_cells_), 0);
    if (has_bipartite_goals_) {
        match_slot_.assign(goal_cells_.size(), -1);
        tok_reach_mask_.assign(static_cast<std::size_t>(num_goal_tokens_), 0ULL);
    }

    active_ = true;
}

bool FreezeDeadEndDetector::dfs_augment_mask(int tok_idx,
                                             std::uint64_t& visited_slots) const noexcept {
    std::uint64_t rem = tok_reach_mask_[static_cast<std::size_t>(tok_idx)] & ~visited_slots;
    while (rem != 0ULL) {
        const int gs = std::countr_zero(rem);
        const std::uint64_t bit = 1ULL << gs;
        rem ^= bit;
        if ((visited_slots & bit) != 0ULL) continue;
        visited_slots |= bit;
        const int owner = match_slot_[static_cast<std::size_t>(gs)];
        if (owner < 0 || dfs_augment_mask(owner, visited_slots)) {
            match_slot_[static_cast<std::size_t>(gs)] = tok_idx;
            return true;
        }
        rem &= ~visited_slots;
    }
    return false;
}

bool FreezeDeadEndDetector::is_dead_end(const std::uint64_t* packed,
                                        bool full_matching) const noexcept {
    if (!active_ || packed == nullptr || is_unproductive()) return false;
    ++eval_calls_;

    const int n_tok = static_cast<int>(tokens_.size());
    const int n_goal = num_goal_tokens_;
    const int n_cells = num_cells_;

    // cell_free_[c] stores current frozen-token occupancy count on cell c (0 == free).
    // cell_frozen_tok_[c] stores -1 if free, unique frozen tok_idx if count==1, or -2 if >=2.
    for (int c = 0; c < n_cells; ++c) {
        cell_free_[static_cast<std::size_t>(c)] = 0U;
        cell_frozen_tok_[static_cast<std::size_t>(c)] = -1;
    }

    bool all_goal_in_cells = true;
    int unmoved_cnt = 0;
    for (int i = 0; i < n_tok; ++i) {
        const std::size_t ui = static_cast<std::size_t>(i);
        const auto& tok = tokens_[ui];
        const int sv = fdr_.read_var_packed(packed, tok.var);
        const int c = tok.val_to_cell[static_cast<std::size_t>(sv)];
        tok_cell_[ui] = c;
        if (tok.is_goal_token) {
            const int gv = tok.goal_on_pos ? sv : fdr_.read_var_packed(packed, tok.goal_var);
            tok_at_goal_[ui] = (gv == tok.goal_val) ? 1U : 0U;
        } else {
            tok_at_goal_[ui] = 1U;
        }
        if (c >= 0) {
            tok_can_move_[ui] = 0U;
            const std::size_t uc = static_cast<std::size_t>(c);
            if (cell_free_[uc] == 0U) {
                cell_frozen_tok_[uc] = i;
            } else {
                cell_frozen_tok_[uc] = -2;
            }
            ++cell_free_[uc];
            ++unmoved_cnt;
        } else {
            tok_can_move_[ui] = 1U;
            if (tok.is_goal_token) all_goal_in_cells = false;
        }
    }

    // 1. Least-fixpoint first-movability freeze detection (zero-alloc).
    bool changed = (unmoved_cnt > 0);
    while (changed) {
        changed = false;
        for (int i = 0; i < n_tok; ++i) {
            const std::size_t ui = static_cast<std::size_t>(i);
            if (tok_can_move_[ui]) continue;
            const int c = tok_cell_[ui];
            const auto& tok = tokens_[ui];
            const int tb = tok.trans_off[static_cast<std::size_t>(c)];
            const int te = tok.trans_off[static_cast<std::size_t>(c + 1)];
            for (int ti = tb; ti < te; ++ti) {
                const auto& tr = tok.trans_dat[static_cast<std::size_t>(ti)];
                if (tr.req_cell1 >= 0 && cell_free_[static_cast<std::size_t>(tr.req_cell1)] != 0U) {
                    continue;
                }
                if (tr.req_cell2 >= 0) {
                    const std::size_t ur2 = static_cast<std::size_t>(tr.req_cell2);
                    if (tr.mover_tok < 0) {
                        if (cell_free_[ur2] != 0U) continue;
                    } else {
                        const std::uint8_t cf = cell_free_[ur2];
                        const int ft = cell_frozen_tok_[ur2];
                        if (cf > 1U || (cf == 1U && ft != tr.mover_tok)) continue;
                        const std::size_t umt = static_cast<std::size_t>(tr.mover_tok);
                        if (!tok_can_move_[umt] && tok_cell_[umt] != tr.req_cell2) continue;
                    }
                }
                tok_can_move_[ui] = 1U;
                const std::size_t uc = static_cast<std::size_t>(c);
                --cell_free_[uc];
                if (cell_free_[uc] == 0U) {
                    cell_frozen_tok_[uc] = -1;
                } else {
                    int rem_tok = -1;
                    int rem_cnt = 0;
                    for (int j = 0; j < n_tok; ++j) {
                        if (!tok_can_move_[static_cast<std::size_t>(j)] &&
                            tok_cell_[static_cast<std::size_t>(j)] == c) {
                            rem_tok = j;
                            ++rem_cnt;
                        }
                    }
                    cell_frozen_tok_[uc] = (rem_cnt == 1) ? rem_tok : ((rem_cnt == 0) ? -1 : -2);
                }
                changed = true;
                break;
            }
        }
    }

    bool any_frozen = false;
    for (int i = 0; i < n_tok; ++i) {
        const std::size_t ui = static_cast<std::size_t>(i);
        if (!tok_can_move_[ui]) {
            if (tokens_[ui].is_goal_token && !tok_at_goal_[ui]) {
                return true; // Provably frozen goal token not at goal!
            }
            any_frozen = true;
        }
    }

    // 2. Pop-time sound Hall bipartite goal-token-to-goal matching through non-frozen reachability.
    if (!full_matching || !has_bipartite_goals_ || !all_goal_in_cells) {
        return false;
    }

    const int n_slots = static_cast<int>(goal_cells_.size());
    if (n_slots < n_goal) return true;

    const std::size_t n_cells_sz = static_cast<std::size_t>(n_cells);
    std::uint64_t union_mask = 0ULL;

    if (!any_frozen) {
        // Fast path: zero BFSes when no token is frozen; read precomputed static reach bitmasks!
        for (int i = 0; i < n_goal; ++i) {
            const std::size_t ui = static_cast<std::size_t>(i);
            const std::uint64_t mask =
                static_reach_bitmask_[ui * n_cells_sz + static_cast<std::size_t>(tok_cell_[ui])];
            if (mask == 0ULL) return true;
            tok_reach_mask_[ui] = mask;
            union_mask |= mask;
        }
    } else {
        for (int c = 0; c < n_cells; ++c) {
            cell_frozen_[static_cast<std::size_t>(c)] =
                (cell_free_[static_cast<std::size_t>(c)] != 0U) ? 1U : 0U;
        }
        std::uint64_t blocked_gslots = 0ULL;
        for (int i = n_goal; i < n_tok; ++i) {
            const std::size_t ui = static_cast<std::size_t>(i);
            if (!tok_can_move_[ui] && tok_cell_[ui] >= 0) {
                const int gs = cell_to_gslot_[static_cast<std::size_t>(tok_cell_[ui])];
                if (gs >= 0) blocked_gslots |= (1ULL << gs);
            }
        }

        for (int i = 0; i < n_goal; ++i) {
            const std::size_t ui = static_cast<std::size_t>(i);
            const int c0 = tok_cell_[ui];
            if (!tok_can_move_[ui]) {
                const int gs = cell_to_gslot_[static_cast<std::size_t>(c0)];
                if (gs < 0) return false; // Defensive guard
                const std::uint64_t bit = 1ULL << gs;
                if ((bit & blocked_gslots) != 0ULL) return true;
                tok_reach_mask_[ui] = bit;
                union_mask |= bit;
                continue;
            }

            if ((static_reach_bitmask_[ui * n_cells_sz + static_cast<std::size_t>(c0)] &
                 ~blocked_gslots) == 0ULL) {
                return true;
            }

            if (cur_stamp_ >= std::numeric_limits<int>::max() - 4) {
                std::fill(vis_stamp_.begin(), vis_stamp_.end(), 0);
                cur_stamp_ = 1;
            } else {
                ++cur_stamp_;
            }
            const int vst = cur_stamp_;
            const auto& tok = tokens_[ui];
            bfs_q_.clear();
            vis_stamp_[static_cast<std::size_t>(c0)] = vst;
            bfs_q_.push_back(c0);

            std::uint64_t mask = 0ULL;
            for (std::size_t qi = 0; qi < bfs_q_.size(); ++qi) {
                const int u = bfs_q_[qi];
                if (tok.is_goal_cell[static_cast<std::size_t>(u)]) {
                    const int gs = cell_to_gslot_[static_cast<std::size_t>(u)];
                    if (gs >= 0) mask |= (1ULL << gs);
                }
                const int tb = tok.trans_off[static_cast<std::size_t>(u)];
                const int te = tok.trans_off[static_cast<std::size_t>(u + 1)];
                for (int ti = tb; ti < te; ++ti) {
                    const auto& tr = tok.trans_dat[static_cast<std::size_t>(ti)];
                    if (tr.next_cell < 0) continue;
                    if (tr.req_cell1 >= 0 && cell_frozen_[static_cast<std::size_t>(tr.req_cell1)]) {
                        continue;
                    }
                    if (tr.req_cell2 >= 0) {
                        const std::size_t ur2 = static_cast<std::size_t>(tr.req_cell2);
                        if (tr.mover_tok < 0) {
                            if (cell_frozen_[ur2]) continue;
                        } else {
                            const std::uint8_t cf = cell_free_[ur2];
                            const int ft = cell_frozen_tok_[ur2];
                            if (cf > 1U || (cf == 1U && ft != tr.mover_tok)) continue;
                            const std::size_t umt = static_cast<std::size_t>(tr.mover_tok);
                            if (!tok_can_move_[umt] && tok_cell_[umt] != tr.req_cell2) continue;
                        }
                    }
                    const std::size_t unxt = static_cast<std::size_t>(tr.next_cell);
                    if (cell_frozen_[unxt]) continue;
                    if (vis_stamp_[unxt] != vst) {
                        vis_stamp_[unxt] = vst;
                        bfs_q_.push_back(tr.next_cell);
                    }
                }
            }
            mask &= ~blocked_gslots;
            if (mask == 0ULL) return true; // Token cannot reach any valid goal cell!
            tok_reach_mask_[ui] = mask;
            union_mask |= mask;
        }
    }

    if (std::popcount(union_mask) < n_goal) return true; // Global Hall violation!

    // Bitmask greedy initial matching + Kuhn's DFS augmenting paths (zero-alloc).
    for (int gs = 0; gs < n_slots; ++gs) match_slot_[static_cast<std::size_t>(gs)] = -1;
    std::uint64_t free_slots = (n_slots == 64) ? ~0ULL : ((1ULL << n_slots) - 1ULL);
    std::uint64_t unmatched_toks = 0ULL;
    for (int i = 0; i < n_goal; ++i) {
        const std::uint64_t avail = tok_reach_mask_[static_cast<std::size_t>(i)] & free_slots;
        if (avail != 0ULL) {
            const int gs = std::countr_zero(avail);
            match_slot_[static_cast<std::size_t>(gs)] = i;
            free_slots &= ~(1ULL << gs);
        } else {
            unmatched_toks |= (1ULL << i);
        }
    }
    while (unmatched_toks != 0ULL) {
        const int i = std::countr_zero(unmatched_toks);
        unmatched_toks &= (unmatched_toks - 1ULL);
        std::uint64_t visited_slots = 0ULL;
        if (!dfs_augment_mask(i, visited_slots)) {
            return true; // Max matching < n_goal -> Hall violation!
        }
    }

    return false;
}

} // namespace autoplan
