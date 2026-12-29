#include "acyclic_deadends.hpp"
#include "nogoods.hpp"

#include <algorithm>
#include <chrono>
#include <limits>
#include <utility>

namespace autoplan {

namespace {

struct OpMod {
    int var = -1;
    int pre_val = -1;
    int post_val = -1;
};

enum class KillKind : std::uint8_t {
    None = 0,
    InitConsumed = 1,
    InitReqTv = 2,
    InitReqOs = 3,
    TvZeroFrozen = 4,
    TvMaxForced = 5,
    DepCons = 6,
    StarSibForced = 7,
    NonLocal = 8
};

enum class ForceKind : std::uint8_t {
    None = 0,
    TvNeedAlive = 1,
    ReqCons = 2,
    NonLocal = 3
};

} // namespace

AcyclicOneShotDeadEndDetector::AcyclicOneShotDeadEndDetector(const Task& task,
                                                             const FDREncoder& fdr,
                                                             ResourceGuard& guard,
                                                             bool enable_v24,
                                                             bool enable_v25,
                                                             bool enable_v26,
                                                             DeadEndNogoodDB* nogoods,
                                                             bool enable_v27,
                                                             bool enable_v29)
    : fdr_(fdr),
      enable_v24_(enable_v24),
      enable_v25_(enable_v25),
      enable_v26_(enable_v26),
      enable_v27_(enable_v27),
      nogoods_(nogoods) {
    if (task.has_axioms() || task.has_extra_conds()) return;

    const int num_vars = fdr_.num_vars();
    const int n_base = std::max(0, task.num_base_facts);
    const int num_ops = static_cast<int>(task.operators.size());
    const int max_vars = enable_v24_ ? 16384 : 8192;
    const int max_ops = enable_v24_ ? 300000 : 200000;
    if (num_vars <= 0 || num_vars > max_vars || n_base <= 0 || num_ops <= 0 || num_ops > max_ops) {
        return;
    }
    if (task.goal_pos.empty() && task.goal_neg.empty()) return;

    const auto t_start = std::chrono::steady_clock::now();
    const double tl = guard.time_limit_sec();
    const bool has_headroom = (tl < 0.0) || (tl - guard.elapsed_sec() >= 2.0);
    const double ctor_budget_sec =
        (enable_v29 && num_ops > 40000 && has_headroom) ? 0.35 : 0.10;
    auto over_budget = [&]() -> bool {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - t_start).count() >
               ctor_budget_sec;
    };

    std::vector<int> var_init_val(static_cast<std::size_t>(num_vars), -1);
    if (enable_v24_) {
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
    }

    // 1. Inspect every operator's exact FDR preconditions and unconditional/CE effects.
    std::vector<std::uint8_t> op_dead(static_cast<std::size_t>(num_ops), 0);
    std::vector<std::uint8_t> var_has_ce(static_cast<std::size_t>(num_vars), 0);
    std::vector<std::uint8_t> var_has_unsafe(static_cast<std::size_t>(num_vars), 0);
    std::vector<std::uint8_t> var_has_unk_pre(static_cast<std::size_t>(num_vars), 0);
    std::vector<std::uint8_t> var_in_mask2(static_cast<std::size_t>(num_vars), 0);
    std::vector<std::uint8_t> var_can_reenter_init(static_cast<std::size_t>(num_vars), 0);

    std::vector<int> op_pre_off(static_cast<std::size_t>(num_ops) + 1ULL, 0);
    std::vector<std::pair<int, int>> op_pre_data;
    op_pre_data.reserve(static_cast<std::size_t>(num_ops) * 4ULL);

    std::vector<int> op_eff_off(static_cast<std::size_t>(num_ops) + 1ULL, 0);
    std::vector<OpMod> op_eff_data;
    op_eff_data.reserve(static_cast<std::size_t>(num_ops) * 3ULL);

    std::vector<int> tmp_pre_val(static_cast<std::size_t>(num_vars), -1);
    std::vector<int> touched_pre_vars;
    std::vector<int> tmp_add_val(static_cast<std::size_t>(num_vars), -1);
    std::vector<std::uint8_t> tmp_add_conflict(static_cast<std::size_t>(num_vars), 0);
    std::vector<std::uint8_t> tmp_del_flag(static_cast<std::size_t>(num_vars), 0);
    std::vector<int> tmp_del_val(static_cast<std::size_t>(num_vars), -1);
    std::vector<int> touched_eff_vars;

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
            if (tmp_pre_val[static_cast<std::size_t>(v)] < 0) {
                tmp_pre_val[static_cast<std::size_t>(v)] = val;
                touched_pre_vars.push_back(v);
            } else if (tmp_pre_val[static_cast<std::size_t>(v)] != val) {
                dead = true;
                break;
            }
        }
        if (!dead) {
            for (int f : op.neg_pre) {
                if (f < 0 || f >= n_base) continue;
                const int v = fdr_.fact_to_var(f);
                const int val = fdr_.fact_to_val(f);
                if (tmp_pre_val[static_cast<std::size_t>(v)] == val) {
                    dead = true;
                    break;
                }
                if (tmp_pre_val[static_cast<std::size_t>(v)] < 0 &&
                    fdr_.var_domain_size(v) == 2) {
                    tmp_pre_val[static_cast<std::size_t>(v)] = 1 - val;
                    touched_pre_vars.push_back(v);
                }
            }
        }

        if (dead) {
            op_dead[static_cast<std::size_t>(oi)] = 1;
            for (int v : touched_pre_vars) tmp_pre_val[static_cast<std::size_t>(v)] = -1;
            op_pre_off[static_cast<std::size_t>(oi + 1)] = static_cast<int>(op_pre_data.size());
            op_eff_off[static_cast<std::size_t>(oi + 1)] = static_cast<int>(op_eff_data.size());
            continue;
        }

        // Any variable touched by a conditional effect is excluded for strict soundness.
        for (const auto& ce : op.cond_effects) {
            for (int f : ce.adds) {
                if (f >= 0 && f < n_base) {
                    const int v = fdr_.fact_to_var(f);
                    const std::size_t uv = static_cast<std::size_t>(v);
                    var_has_ce[uv] = 1;
                    if (enable_v24_) {
                        const int val = fdr_.fact_to_val(f);
                        if (fdr_.var_domain_size(v) == 2) {
                            var_in_mask2[uv] |= static_cast<std::uint8_t>(1U << static_cast<unsigned>(val));
                        } else if (val == var_init_val[uv]) {
                            var_can_reenter_init[uv] = 1;
                        }
                    }
                }
            }
            for (int f : ce.dels) {
                if (f >= 0 && f < n_base) {
                    const int v = fdr_.fact_to_var(f);
                    const std::size_t uv = static_cast<std::size_t>(v);
                    var_has_ce[uv] = 1;
                    if (enable_v24_) {
                        const int nv = fdr_.var_none_val(v);
                        if (nv < 0) {
                            var_in_mask2[uv] = 3U;
                            var_can_reenter_init[uv] = 1;
                        } else if (fdr_.var_domain_size(v) == 2) {
                            var_in_mask2[uv] |= static_cast<std::uint8_t>(1U << static_cast<unsigned>(nv));
                        } else if (nv == var_init_val[uv]) {
                            var_can_reenter_init[uv] = 1;
                        }
                    }
                }
            }
        }

        // Unconditional adds & dels (add overrides del in PDDL)
        for (int f : op.add_effects) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            const std::size_t uv = static_cast<std::size_t>(v);
            const int val = fdr_.fact_to_val(f);
            if (enable_v24_ && tmp_pre_val[uv] != val) {
                if (fdr_.var_domain_size(v) == 2) {
                    var_in_mask2[uv] |= static_cast<std::uint8_t>(1U << static_cast<unsigned>(val));
                } else if (val == var_init_val[uv]) {
                    var_can_reenter_init[uv] = 1;
                }
            }
            if (tmp_add_val[uv] < 0) {
                tmp_add_val[uv] = val;
                touched_eff_vars.push_back(v);
            } else if (tmp_add_val[uv] != val) {
                var_has_unsafe[uv] = 1;
                tmp_add_conflict[uv] = 1;
            }
        }
        for (int f : op.del_effects) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            const std::size_t uv = static_cast<std::size_t>(v);
            const int val = fdr_.fact_to_val(f);
            if (tmp_add_val[uv] == val) continue;
            if (enable_v24_ && tmp_add_val[uv] < 0) {
                const int nv = fdr_.var_none_val(v);
                if (nv < 0) {
                    var_in_mask2[uv] = 3U;
                    var_can_reenter_init[uv] = 1;
                } else if (nv != val && (tmp_pre_val[uv] < 0 || tmp_pre_val[uv] == val)) {
                    if (fdr_.var_domain_size(v) == 2) {
                        var_in_mask2[uv] |= static_cast<std::uint8_t>(1U << static_cast<unsigned>(nv));
                    } else if (nv == var_init_val[uv]) {
                        var_can_reenter_init[uv] = 1;
                    }
                }
            }
            if (tmp_add_val[uv] < 0 && !tmp_del_flag[uv]) {
                touched_eff_vars.push_back(v);
            }
            tmp_del_flag[uv] = 1;
            if (tmp_del_val[uv] < 0) {
                tmp_del_val[uv] = val;
            } else if (tmp_del_val[uv] != val) {
                tmp_del_val[uv] = -2;
            }
        }

        for (int v : touched_eff_vars) {
            const std::size_t uv = static_cast<std::size_t>(v);
            int pre_v = tmp_pre_val[uv];
            const int add_v = tmp_add_val[uv];
            const int nv = fdr_.var_none_val(v);
            if (!tmp_add_conflict[uv]) {
                if (add_v >= 0) {
                    // (v0.25) Sound mutex-implied precondition inference for binary NONE vars:
                    // if a positive precondition of oi is proven mutex with the sole added fact
                    // of binary var v, then v == none_val holds in every reachable applicable state.
                    if (pre_v < 0 && enable_v25_ && fdr_.var_domain_size(v) == 2 && nv >= 0 &&
                        nv != add_v) {
                        const int f_add = fdr_.var_fact(v, add_v);
                        if (f_add >= 0 && f_add < n_base) {
                            for (int pf : op.pos_pre) {
                                if (pf >= 0 && pf < n_base && fdr_.are_facts_mutex(pf, f_add)) {
                                    pre_v = nv;
                                    tmp_pre_val[uv] = nv;
                                    touched_pre_vars.push_back(v);
                                    break;
                                }
                            }
                        }
                    }
                    if (pre_v >= 0) {
                        if (pre_v != add_v) {
                            op_eff_data.push_back(OpMod{v, pre_v, add_v});
                        }
                    } else {
                        var_has_unk_pre[uv] = 1;
                    }
                } else if (tmp_del_flag[uv]) {
                    if (nv >= 0 && pre_v >= 0 && tmp_del_val[uv] == pre_v) {
                        if (pre_v != nv) {
                            op_eff_data.push_back(OpMod{v, pre_v, nv});
                        }
                    } else if (nv >= 0 && pre_v >= 0 && tmp_del_val[uv] >= 0 &&
                               tmp_del_val[uv] != pre_v) {
                        // Deleting a different fact than pre_v: guaranteed no-op on v.
                    } else {
                        var_has_unsafe[uv] = 1;
                    }
                }
            }
            tmp_add_val[uv] = -1;
            tmp_add_conflict[uv] = 0;
            tmp_del_flag[uv] = 0;
            tmp_del_val[uv] = -1;
        }
        op_eff_off[static_cast<std::size_t>(oi + 1)] = static_cast<int>(op_eff_data.size());

        for (int v : touched_pre_vars) {
            op_pre_data.emplace_back(v, tmp_pre_val[static_cast<std::size_t>(v)]);
            tmp_pre_val[static_cast<std::size_t>(v)] = -1;
        }
        op_pre_off[static_cast<std::size_t>(oi + 1)] = static_cast<int>(op_pre_data.size());
    }

    if (over_budget()) return;

    // Index non-dead modifying operators per clean variable
    std::vector<std::vector<int>> var_mod_ops(static_cast<std::size_t>(num_vars));
    for (int oi = 0; oi < num_ops; ++oi) {
        if (op_dead[static_cast<std::size_t>(oi)]) continue;
        const int eb = op_eff_off[static_cast<std::size_t>(oi)];
        const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
        for (int ei = eb; ei < ee; ++ei) {
            const int v = op_eff_data[static_cast<std::size_t>(ei)].var;
            const std::size_t uv = static_cast<std::size_t>(v);
            if (!var_has_ce[uv] && !var_has_unsafe[uv] && !var_has_unk_pre[uv]) {
                var_mod_ops[uv].push_back(oi);
            }
        }
    }

    // Precompute which FDR variables have any goal constraint (positive or negative).
    std::vector<std::uint8_t> var_has_goal(static_cast<std::size_t>(num_vars), 0U);
    for (int gf : task.goal_pos) {
        if (gf >= 0 && gf < n_base) {
            var_has_goal[static_cast<std::size_t>(fdr_.fact_to_var(gf))] = 1U;
        }
    }
    for (int ngf : task.goal_neg) {
        if (ngf >= 0 && ngf < n_base) {
            var_has_goal[static_cast<std::size_t>(fdr_.fact_to_var(ngf))] = 1U;
        }
    }

    // 2. Detect verified one-shot monotonic FDR variables:
    //    - Binary (ds == 2): every modifying op has exact pre m == val0 and eff m := 1 - val0.
    //    - Star (ds >= 3, v0.25, pure non-goal): every modifying op has exact same pre m == val0
    //      and eff m := d != val0 (so m leaves val0 at most once, choosing at most one branch d).
    struct CandOneShot {
        int var = -1;
        int val0 = 0;
        int used_val = 1;
        bool is_star = false;
        bool demoted = false;
        std::vector<int> mod_ops;
    };
    std::vector<CandOneShot> cands_os;
    std::vector<int> var_oneshot_val0(static_cast<std::size_t>(num_vars), -1);
    std::vector<int> var_bin_cid(static_cast<std::size_t>(num_vars), -1);
    std::vector<int> var_star_cid_off(static_cast<std::size_t>(num_vars), -1);
    std::vector<int> star_val_to_cid;
    std::vector<std::uint8_t> op_has_oneshot(static_cast<std::size_t>(num_ops), 0);
    int cand_oneshots = 0;

    for (int m = 0; m < num_vars; ++m) {
        const std::size_t um = static_cast<std::size_t>(m);
        const int ds = fdr_.var_domain_size(m);
        const bool allow_star = enable_v25_ && ds >= 3 && ds <= 255 && var_has_goal[um] == 0U;
        if (ds != 2 && !allow_star) continue;
        if (var_has_ce[um] || var_has_unsafe[um] || var_has_unk_pre[um]) continue;
        if (var_mod_ops[um].empty()) continue;

        int seen_pre = -1;
        bool mono_ok = true;
        for (int oi : var_mod_ops[um]) {
            const int eb = op_eff_off[static_cast<std::size_t>(oi)];
            const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
            int found_pre = -1;
            int found_post = -1;
            for (int ei = eb; ei < ee; ++ei) {
                const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                if (ef.var == m) {
                    found_pre = ef.pre_val;
                    found_post = ef.post_val;
                    break;
                }
            }
            if (found_pre < 0 || found_post < 0 || found_pre >= ds || found_post >= ds ||
                found_pre == found_post) {
                mono_ok = false;
                break;
            }
            if (seen_pre < 0) {
                seen_pre = found_pre;
            } else if (seen_pre != found_pre) {
                mono_ok = false;
                break;
            }
        }
        if (mono_ok && seen_pre >= 0 && seen_pre < ds) {
            var_oneshot_val0[um] = seen_pre;
            if (ds == 2) {
                const int cid = static_cast<int>(cands_os.size());
                CandOneShot c;
                c.var = m;
                c.val0 = seen_pre;
                c.used_val = 1 - seen_pre;
                c.is_star = false;
                c.mod_ops = var_mod_ops[um];
                cands_os.push_back(std::move(c));
                var_bin_cid[um] = cid;
                ++cand_oneshots;
                for (int oi : var_mod_ops[um]) {
                    op_has_oneshot[static_cast<std::size_t>(oi)] = 1;
                }
            } else {
                std::vector<std::vector<int>> branch_ops(static_cast<std::size_t>(ds));
                for (int oi : var_mod_ops[um]) {
                    const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                    const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                    for (int ei = eb; ei < ee; ++ei) {
                        const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                        if (ef.var == m) {
                            branch_ops[static_cast<std::size_t>(ef.post_val)].push_back(oi);
                            break;
                        }
                    }
                }
                const int soff = static_cast<int>(star_val_to_cid.size());
                var_star_cid_off[um] = soff;
                star_val_to_cid.resize(static_cast<std::size_t>(soff + ds), -1);
                for (int d = 0; d < ds; ++d) {
                    if (d == seen_pre || branch_ops[static_cast<std::size_t>(d)].empty()) continue;
                    const int cid = static_cast<int>(cands_os.size());
                    CandOneShot c;
                    c.var = m;
                    c.val0 = seen_pre;
                    c.used_val = d;
                    c.is_star = true;
                    c.mod_ops = std::move(branch_ops[static_cast<std::size_t>(d)]);
                    star_val_to_cid[static_cast<std::size_t>(soff + d)] = cid;
                    for (int oi : c.mod_ops) {
                        op_has_oneshot[static_cast<std::size_t>(oi)] = 1;
                    }
                    cands_os.push_back(std::move(c));
                    ++cand_oneshots;
                }
            }
        }
    }
    auto lookup_cand = [&](int v, int post_val) -> int {
        if (v < 0 || v >= num_vars) return -1;
        const std::size_t uv = static_cast<std::size_t>(v);
        const int bc = var_bin_cid[uv];
        if (bc >= 0) {
            return (post_val == cands_os[static_cast<std::size_t>(bc)].used_val) ? bc : -1;
        }
        const int soff = var_star_cid_off[uv];
        if (soff >= 0 && post_val >= 0 && post_val < fdr_.var_domain_size(v)) {
            return star_val_to_cid[static_cast<std::size_t>(soff + post_val)];
        }
        return -1;
    };
    if (over_budget()) return;
    if (!enable_v24_ && cand_oneshots == 0) return;

    // Track var_to_tv outside Part 1.1 block so Part 1.2 can check whether a counter is already covered.
    std::vector<int> var_to_tv(static_cast<std::size_t>(num_vars), -1);
    std::vector<std::uint16_t> var_goal_mask(static_cast<std::size_t>(num_vars), 0U);

    if (cand_oneshots > 0 && !over_budget()) {
        // 3. Compute exact goal compatibility masks (supporting both positive & negative goals).
        for (int v = 0; v < num_vars; ++v) {
            const int ds = fdr_.var_domain_size(v);
            if (ds >= 2 && ds <= kMaxAcyclicDomain) {
                var_goal_mask[static_cast<std::size_t>(v)] =
                    static_cast<std::uint16_t>((1U << static_cast<unsigned>(ds)) - 1U);
            }
        }
        for (int gf : task.goal_pos) {
            if (gf < 0 || gf >= n_base) continue;
            const int v = fdr_.fact_to_var(gf);
            const int ds = fdr_.var_domain_size(v);
            if (ds >= 2 && ds <= kMaxAcyclicDomain) {
                const int val = fdr_.fact_to_val(gf);
                var_goal_mask[static_cast<std::size_t>(v)] &=
                    static_cast<std::uint16_t>(1U << static_cast<unsigned>(val));
            }
        }
        for (int ngf : task.goal_neg) {
            if (ngf < 0 || ngf >= n_base) continue;
            const int v = fdr_.fact_to_var(ngf);
            const int ds = fdr_.var_domain_size(v);
            if (ds >= 2 && ds <= kMaxAcyclicDomain) {
                const int val = fdr_.fact_to_val(ngf);
                var_goal_mask[static_cast<std::size_t>(v)] &=
                    static_cast<std::uint16_t>(~(1U << static_cast<unsigned>(val)));
            }
        }

        // 3b. (v0.25) Demote goal-constrained monotonic binary variables (e.g., 1-step goal counters
        //     whose every modifying op also consumes a pure non-goal one-shot — binary or star) from
        //     one-shots to tracked acyclic-DTG goal variables so UP/probing tracks them directly.
        if (enable_v25_) {
            std::vector<std::uint8_t> op_has_nongoal_os(static_cast<std::size_t>(num_ops), 0U);
            for (const auto& c : cands_os) {
                if (var_has_goal[static_cast<std::size_t>(c.var)] == 0U) {
                    for (int oi : c.mod_ops) {
                        op_has_nongoal_os[static_cast<std::size_t>(oi)] = 1U;
                    }
                }
            }
            for (auto& c : cands_os) {
                if (c.is_star) continue;
                const std::size_t um = static_cast<std::size_t>(c.var);
                if (var_goal_mask[um] == 0U || var_goal_mask[um] == 3U) continue;
                bool all_have_other_os = !c.mod_ops.empty();
                for (int oi : c.mod_ops) {
                    if (op_has_nongoal_os[static_cast<std::size_t>(oi)] == 0U) {
                        all_have_other_os = false;
                        break;
                    }
                }
                if (all_have_other_os) {
                    c.demoted = true;
                    var_oneshot_val0[um] = -1;
                    var_bin_cid[um] = -1;
                    --cand_oneshots;
                }
            }
        }

        // 4. Detect acyclic-DTG goal variables v whose every modifying op consumes >= 1 one-shot.
        bool part1_budget_hit = false;
        for (int v = 0; v < num_vars; ++v) {
            if ((v & 255) == 0 && over_budget()) {
                part1_budget_hit = true;
                break;
            }
            const std::size_t uv = static_cast<std::size_t>(v);
            if (var_oneshot_val0[uv] >= 0) continue;
            const int ds = fdr_.var_domain_size(v);
            if (ds < 2 || ds > kMaxAcyclicDomain) continue;
            if (var_has_ce[uv] || var_has_unsafe[uv] || var_has_unk_pre[uv]) continue;
            if (var_mod_ops[uv].empty()) continue;

            const std::uint16_t all_mask =
                static_cast<std::uint16_t>((1U << static_cast<unsigned>(ds)) - 1U);
            const std::uint16_t gmask = var_goal_mask[uv];
            if (gmask == 0U || gmask == all_mask) continue;

            // Verify every modifying op consumes at least one one-shot and build exact DTG edges.
            std::array<std::uint16_t, kMaxAcyclicDomain> out_mask{};
            std::array<std::uint16_t, kMaxAcyclicDomain> in_mask{};
            bool all_consume_os = true;
            for (int oi : var_mod_ops[uv]) {
                if (!op_has_oneshot[static_cast<std::size_t>(oi)]) {
                    all_consume_os = false;
                    break;
                }
                const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                for (int ei = eb; ei < ee; ++ei) {
                    const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                    if (ef.var == v) {
                        out_mask[static_cast<std::size_t>(ef.pre_val)] |=
                            static_cast<std::uint16_t>(1U << static_cast<unsigned>(ef.post_val));
                        in_mask[static_cast<std::size_t>(ef.post_val)] |=
                            static_cast<std::uint16_t>(1U << static_cast<unsigned>(ef.pre_val));
                        break;
                    }
                }
            }
            if (!all_consume_os) continue;

            // Kahn's topological sort to verify strict acyclicity.
            std::array<int, kMaxAcyclicDomain> indeg{};
            std::array<int, kMaxAcyclicDomain> topo{};
            int topo_n = 0;
            for (int u = 0; u < ds; ++u) {
                std::uint16_t m = in_mask[static_cast<std::size_t>(u)];
                int cnt = 0;
                while (m != 0U) {
                    ++cnt;
                    m = static_cast<std::uint16_t>(m & (m - 1U));
                }
                indeg[static_cast<std::size_t>(u)] = cnt;
                if (cnt == 0) topo[static_cast<std::size_t>(topo_n++)] = u;
            }
            for (int qi = 0; qi < topo_n; ++qi) {
                const int u = topo[static_cast<std::size_t>(qi)];
                std::uint16_t om = out_mask[static_cast<std::size_t>(u)];
                for (int w = 0; w < ds; ++w) {
                    if (((om >> static_cast<unsigned>(w)) & 1U) != 0U) {
                        if (--indeg[static_cast<std::size_t>(w)] == 0) {
                            topo[static_cast<std::size_t>(topo_n++)] = w;
                        }
                    }
                }
            }
            if (topo_n != ds) continue; // DTG contains a cycle

            TrackedVar tv;
            tv.var = v;
            tv.ds = ds;
            tv.goal_mask = gmask;
            tv.dist_to_goal.fill(kInfStep);
            tv.max_goal_dist.fill(kInfStep);
            tv.min_other_goal_dist.fill(kInfStep);

            // Compute transitive reachability can_reach[u] and longest path to goal max_goal_dist[u]
            // in reverse topological order.
            for (int i = ds - 1; i >= 0; --i) {
                const int u = topo[static_cast<std::size_t>(i)];
                std::uint16_t rm = static_cast<std::uint16_t>(1U << static_cast<unsigned>(u));
                int best_max = (((gmask >> static_cast<unsigned>(u)) & 1U) != 0U) ? 0 : -1;
                const std::uint16_t om = out_mask[static_cast<std::size_t>(u)];
                for (int w = 0; w < ds; ++w) {
                    if (((om >> static_cast<unsigned>(w)) & 1U) != 0U) {
                        rm = static_cast<std::uint16_t>(rm | tv.can_reach[static_cast<std::size_t>(w)]);
                        const std::uint8_t mw = tv.max_goal_dist[static_cast<std::size_t>(w)];
                        if (mw != kInfStep && static_cast<int>(mw) + 1 > best_max) {
                            best_max = static_cast<int>(mw) + 1;
                        }
                    }
                }
                tv.can_reach[static_cast<std::size_t>(u)] = rm;
                tv.max_goal_dist[static_cast<std::size_t>(u)] =
                    (best_max >= 0) ? static_cast<std::uint8_t>(best_max) : kInfStep;
            }

            // Reverse BFS from gmask -> shortest hop distance dist_to_goal[u] (edge weight 1).
            std::array<int, kMaxAcyclicDomain> bfs{};
            int qh = 0;
            int qt = 0;
            for (int g = 0; g < ds; ++g) {
                if (((gmask >> static_cast<unsigned>(g)) & 1U) != 0U) {
                    tv.dist_to_goal[static_cast<std::size_t>(g)] = 0;
                    bfs[static_cast<std::size_t>(qt++)] = g;
                }
            }
            while (qh < qt) {
                const int w = bfs[static_cast<std::size_t>(qh++)];
                const std::uint8_t nd =
                    static_cast<std::uint8_t>(tv.dist_to_goal[static_cast<std::size_t>(w)] + 1U);
                const std::uint16_t im = in_mask[static_cast<std::size_t>(w)];
                for (int u = 0; u < ds; ++u) {
                    if (((im >> static_cast<unsigned>(u)) & 1U) != 0U &&
                        tv.dist_to_goal[static_cast<std::size_t>(u)] == kInfStep) {
                        tv.dist_to_goal[static_cast<std::size_t>(u)] = nd;
                        bfs[static_cast<std::size_t>(qt++)] = u;
                    }
                }
            }

            // Forward BFS from each u -> minimum hop distance (>= 1) to any OTHER goal g in G_v \ {u}.
            for (int s = 0; s < ds; ++s) {
                std::array<std::uint8_t, kMaxAcyclicDomain> d;
                d.fill(kInfStep);
                d[static_cast<std::size_t>(s)] = 0;
                qh = 0;
                qt = 0;
                bfs[static_cast<std::size_t>(qt++)] = s;
                std::uint8_t best_other = kInfStep;
                while (qh < qt) {
                    const int u = bfs[static_cast<std::size_t>(qh++)];
                    const std::uint8_t du = d[static_cast<std::size_t>(u)];
                    if (u != s && ((gmask >> static_cast<unsigned>(u)) & 1U) != 0U) {
                        best_other = du;
                        break;
                    }
                    const std::uint16_t om = out_mask[static_cast<std::size_t>(u)];
                    for (int w = 0; w < ds; ++w) {
                        if (((om >> static_cast<unsigned>(w)) & 1U) != 0U &&
                            d[static_cast<std::size_t>(w)] == kInfStep) {
                            d[static_cast<std::size_t>(w)] = static_cast<std::uint8_t>(du + 1U);
                            bfs[static_cast<std::size_t>(qt++)] = w;
                        }
                    }
                }
                tv.min_other_goal_dist[static_cast<std::size_t>(s)] = best_other;
            }

            var_to_tv[uv] = static_cast<int>(tracked_vars_.size());
            tracked_vars_.push_back(tv);
        }

        if (part1_budget_hit || tracked_vars_.empty()) {
            tracked_vars_.clear();
            std::fill(var_to_tv.begin(), var_to_tv.end(), -1);
        }
    }

    if (!tracked_vars_.empty() && !over_budget()) {
        // 5. Identify provably goal-dead / forward-unreachable operators:
        //    - backward dead: unconditionally sets a tracked acyclic var to dist_to_goal == kInfStep
        //    - forward unreachable (v0.25): requires a tracked acyclic var value unreachable from init
        std::vector<std::uint8_t> op_goal_dead(static_cast<std::size_t>(num_ops), 0);
        for (int oi = 0; oi < num_ops; ++oi) {
            const std::size_t uoi = static_cast<std::size_t>(oi);
            if (op_dead[uoi]) {
                op_goal_dead[uoi] = 1;
                continue;
            }
            const int eb = op_eff_off[uoi];
            const int ee = op_eff_off[uoi + 1ULL];
            for (int ei = eb; ei < ee; ++ei) {
                const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                const int tv_idx = var_to_tv[static_cast<std::size_t>(ef.var)];
                if (tv_idx >= 0 &&
                    tracked_vars_[static_cast<std::size_t>(tv_idx)]
                            .dist_to_goal[static_cast<std::size_t>(ef.post_val)] >= kInfStep) {
                    op_goal_dead[uoi] = 1;
                    break;
                }
            }
            if (enable_v24_ && enable_v25_ && op_goal_dead[uoi] == 0U) {
                const int pb = op_pre_off[uoi];
                const int pe = op_pre_off[uoi + 1ULL];
                for (int pi = pb; pi < pe; ++pi) {
                    const auto [pv, pval] = op_pre_data[static_cast<std::size_t>(pi)];
                    const int tv_idx = var_to_tv[static_cast<std::size_t>(pv)];
                    if (tv_idx < 0) continue;
                    const int iv = var_init_val[static_cast<std::size_t>(pv)];
                    const auto& tv = tracked_vars_[static_cast<std::size_t>(tv_idx)];
                    if (iv >= 0 && iv < tv.ds &&
                        ((tv.can_reach[static_cast<std::size_t>(iv)] >>
                          static_cast<unsigned>(pval)) &
                         1U) == 0U) {
                        op_goal_dead[uoi] = 1;
                        break;
                    }
                }
            }
        }

        // 6. Build one-shot descriptors, precondition intersection masks, and bipartite incidence CSR.
        const std::size_t n_tv = tracked_vars_.size();
        std::vector<std::vector<int>> tv_inc_always_os(n_tv);
        std::vector<int> tv_total_touch_cnt(n_tv, 0);

        std::vector<int> touch_stamp(n_tv, 0);
        std::vector<std::uint16_t> touch_pre_mask(n_tv, 0U);
        std::vector<int> touch_op_cnt(n_tv, 0);
        std::vector<int> touched_tvs;
        int t_stamp = 0;

        std::vector<int> req_stamp(n_tv, 0);
        std::vector<int> req_cnt(n_tv, 0);
        std::vector<std::uint16_t> req_mask(n_tv, 0U);
        std::vector<int> req_tvs;
        int r_stamp = 0;

        std::vector<int> os_req_stamp(static_cast<std::size_t>(num_vars), 0);
        std::vector<int> os_req_cnt(static_cast<std::size_t>(num_vars), 0);
        std::vector<int> req_os_vars;

        const std::size_t n_cand = cands_os.size();
        std::vector<int> os_req_cons_stamp(n_cand, 0);
        std::vector<int> os_req_cons_cnt(n_cand, 0);
        std::vector<int> req_cons_cids;
        std::vector<std::vector<int>> temp_os_req_cons_cids;
        std::vector<int> os_to_cand;

        bool any_shared_os = false;
        bool any_non_always_mod = false;
        bool any_req_coupling = false;
        bool build_aborted = false;

        // 5b. (v0.25) Exact Co-Consumed One-Shot Deduplication & Strict-Superset Gate Elimination:
        //     (i) If two pure non-goal candidate one-shots (binary or star) share the exact identical
        //         non-empty set of live modifying ops, keep only the canonical representative in
        //         oneshots_.
        //     (ii) If a pure non-goal candidate one-shot c (not required as an already-consumed
        //          precondition of any live op) has EVERY live modifying op also consuming a strictly
        //          narrower canonical one-shot c' (|live_ops(c')| < |live_ops(c)|), c is a subsumed
        //          global gate (e.g., a seed-once gate); omitting c from oneshots_ removes its +1
        //          inflation from var_alive_cnt_ while keeping all counts 100% sound (and
        //          var_oneshot_val0[c.var] remains intact for os_req_os_var_ and trail gate detection!).
        std::vector<int> cand_twin_of(n_cand, -1);
        std::vector<std::uint8_t> cand_subsumed(n_cand, 0U);
        if (enable_v25_ && !over_budget()) {
            struct OsSig {
                std::uint64_t hash = 0;
                int cid = -1;
                std::vector<int> live_ops;
            };
            std::vector<OsSig> sigs;
            for (std::size_t cid = 0; cid < n_cand; ++cid) {
                const auto& c = cands_os[cid];
                if (c.demoted || var_has_goal[static_cast<std::size_t>(c.var)] != 0U) continue;
                OsSig s;
                s.cid = static_cast<int>(cid);
                std::uint64_t h = 0x9e3779b97f4a7c15ULL;
                for (int oi : c.mod_ops) {
                    if (op_goal_dead[static_cast<std::size_t>(oi)]) continue;
                    s.live_ops.push_back(oi);
                    std::uint64_t x = static_cast<std::uint64_t>(oi) + 0x9e3779b97f4a7c15ULL;
                    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
                    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
                    x ^= (x >> 31);
                    h ^= x + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
                }
                if (!s.live_ops.empty()) {
                    s.hash = h;
                    sigs.push_back(std::move(s));
                }
            }
            std::sort(sigs.begin(), sigs.end(), [](const OsSig& a, const OsSig& b) {
                if (a.hash != b.hash) return a.hash < b.hash;
                if (a.live_ops.size() != b.live_ops.size()) {
                    return a.live_ops.size() < b.live_ops.size();
                }
                return a.cid < b.cid;
            });
            for (std::size_t i = 0; i < sigs.size();) {
                std::size_t j = i + 1;
                while (j < sigs.size() && sigs[j].hash == sigs[i].hash &&
                       sigs[j].live_ops.size() == sigs[i].live_ops.size()) {
                    ++j;
                }
                for (std::size_t a = i; a < j; ++a) {
                    if (cand_twin_of[static_cast<std::size_t>(sigs[a].cid)] >= 0) continue;
                    for (std::size_t b = a + 1; b < j; ++b) {
                        if (cand_twin_of[static_cast<std::size_t>(sigs[b].cid)] >= 0) continue;
                        if (sigs[a].live_ops == sigs[b].live_ops) {
                            cand_twin_of[static_cast<std::size_t>(sigs[b].cid)] = sigs[a].cid;
                        }
                    }
                }
                i = j;
            }

            // Detect strict-superset subsumed pure non-goal one-shots (process ascending by size
            // so narrower canonical one-shots are kept first; zero circularity).
            std::vector<std::uint8_t> cand_is_req_cons(n_cand, 0U);
            for (int oi = 0; oi < num_ops; ++oi) {
                if (op_goal_dead[static_cast<std::size_t>(oi)]) continue;
                const int pb = op_pre_off[static_cast<std::size_t>(oi)];
                const int pe = op_pre_off[static_cast<std::size_t>(oi + 1)];
                for (int pi = pb; pi < pe; ++pi) {
                    const auto [pv, pval] = op_pre_data[static_cast<std::size_t>(pi)];
                    const int pcid = lookup_cand(pv, pval);
                    if (pcid >= 0 && !cands_os[static_cast<std::size_t>(pcid)].demoted) {
                        cand_is_req_cons[static_cast<std::size_t>(pcid)] = 1U;
                    }
                }
            }
            std::vector<std::size_t> size_order;
            size_order.reserve(sigs.size());
            for (std::size_t i = 0; i < sigs.size(); ++i) {
                if (cand_twin_of[static_cast<std::size_t>(sigs[i].cid)] < 0) {
                    size_order.push_back(i);
                }
            }
            std::sort(size_order.begin(), size_order.end(), [&](std::size_t a, std::size_t b) {
                if (sigs[a].live_ops.size() != sigs[b].live_ops.size()) {
                    return sigs[a].live_ops.size() < sigs[b].live_ops.size();
                }
                return sigs[a].cid < sigs[b].cid;
            });
            std::vector<std::size_t> op_min_os_sz(static_cast<std::size_t>(num_ops),
                                                  std::numeric_limits<std::size_t>::max());
            std::vector<int> op_cand_cnt(static_cast<std::size_t>(num_ops), 0);
            for (std::size_t idx : size_order) {
                for (int oi : sigs[idx].live_ops) {
                    ++op_cand_cnt[static_cast<std::size_t>(oi)];
                }
            }
            // Seed op_min_os_sz with all non-demoted goal one-shots (always kept / essential).
            for (std::size_t cid = 0; cid < n_cand; ++cid) {
                const auto& c = cands_os[cid];
                if (!c.demoted && var_has_goal[static_cast<std::size_t>(c.var)] != 0U) {
                    for (int oi : c.mod_ops) {
                        if (!op_goal_dead[static_cast<std::size_t>(oi)]) {
                            ++op_cand_cnt[static_cast<std::size_t>(oi)];
                            op_min_os_sz[static_cast<std::size_t>(oi)] = 0ULL;
                        }
                    }
                }
            }
            // Any non-twin pure non-goal one-shot owning a live op not covered by any other
            // candidate (op_cand_cnt == 1) or required consumed is essential and always kept.
            std::vector<std::uint8_t> cand_is_essential(n_cand, 0U);
            for (std::size_t idx : size_order) {
                const auto& s = sigs[idx];
                const std::size_t ucid = static_cast<std::size_t>(s.cid);
                bool ess = (cand_is_req_cons[ucid] != 0U);
                if (!ess) {
                    for (int oi : s.live_ops) {
                        if (op_cand_cnt[static_cast<std::size_t>(oi)] == 1) {
                            ess = true;
                            break;
                        }
                    }
                }
                if (ess) {
                    cand_is_essential[ucid] = 1U;
                    for (int oi : s.live_ops) {
                        op_min_os_sz[static_cast<std::size_t>(oi)] = 0ULL;
                    }
                }
            }
            for (std::size_t idx : size_order) {
                const auto& s = sigs[idx];
                const std::size_t ucid = static_cast<std::size_t>(s.cid);
                if (cand_is_essential[ucid] != 0U) continue;
                const std::size_t sz = s.live_ops.size();
                bool covered_by_other = true;
                for (int oi : s.live_ops) {
                    if (op_min_os_sz[static_cast<std::size_t>(oi)] >= sz) {
                        covered_by_other = false;
                        break;
                    }
                }
                if (covered_by_other) {
                    cand_subsumed[ucid] = 1U;
                } else {
                    for (int oi : s.live_ops) {
                        auto& cur = op_min_os_sz[static_cast<std::size_t>(oi)];
                        if (sz < cur) cur = sz;
                    }
                }
            }
        }

        for (std::size_t cid = 0; cid < n_cand; ++cid) {
            if ((cid & 255ULL) == 0ULL && over_budget()) {
                build_aborted = true;
                break;
            }
            const auto& c = cands_os[cid];
            if (c.demoted || cand_twin_of[cid] >= 0 || cand_subsumed[cid] != 0U) continue;
            const int m = c.var;

            int live_cnt = 0;
            ++t_stamp;
            ++r_stamp;
            touched_tvs.clear();
            req_tvs.clear();
            req_os_vars.clear();
            req_cons_cids.clear();

            for (int oi : c.mod_ops) {
                if (op_goal_dead[static_cast<std::size_t>(oi)]) continue;
                ++live_cnt;

                const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                for (int ei = eb; ei < ee; ++ei) {
                    const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                    const int tv_idx = var_to_tv[static_cast<std::size_t>(ef.var)];
                    if (tv_idx < 0) continue;
                    const std::size_t utv = static_cast<std::size_t>(tv_idx);
                    if (touch_stamp[utv] != t_stamp) {
                        touch_stamp[utv] = t_stamp;
                        touch_pre_mask[utv] = 0U;
                        touch_op_cnt[utv] = 0;
                        touched_tvs.push_back(tv_idx);
                    }
                    touch_pre_mask[utv] |=
                        static_cast<std::uint16_t>(1U << static_cast<unsigned>(ef.pre_val));
                    ++touch_op_cnt[utv];
                }

                const int pb = op_pre_off[static_cast<std::size_t>(oi)];
                const int pe = op_pre_off[static_cast<std::size_t>(oi + 1)];
                for (int pi = pb; pi < pe; ++pi) {
                    const auto [pv, pval] = op_pre_data[static_cast<std::size_t>(pi)];
                    if (pv == m) continue;
                    const int tv_idx = var_to_tv[static_cast<std::size_t>(pv)];
                    if (tv_idx >= 0) {
                        const std::size_t utv = static_cast<std::size_t>(tv_idx);
                        if (req_stamp[utv] != r_stamp) {
                            req_stamp[utv] = r_stamp;
                            req_cnt[utv] = 0;
                            req_mask[utv] = 0U;
                            req_tvs.push_back(tv_idx);
                        }
                        ++req_cnt[utv];
                        req_mask[utv] |=
                            static_cast<std::uint16_t>(1U << static_cast<unsigned>(pval));
                    } else if (var_oneshot_val0[static_cast<std::size_t>(pv)] >= 0) {
                        const std::size_t upv = static_cast<std::size_t>(pv);
                        if (pval == var_oneshot_val0[upv]) {
                            if (os_req_stamp[upv] != r_stamp) {
                                os_req_stamp[upv] = r_stamp;
                                os_req_cnt[upv] = 0;
                                req_os_vars.push_back(pv);
                            }
                            ++os_req_cnt[upv];
                        } else if (enable_v24_) {
                            const int pcid = lookup_cand(pv, pval);
                            if (pcid >= 0 && !cands_os[static_cast<std::size_t>(pcid)].demoted) {
                                const std::size_t upc = static_cast<std::size_t>(pcid);
                                if (os_req_cons_stamp[upc] != r_stamp) {
                                    os_req_cons_stamp[upc] = r_stamp;
                                    os_req_cons_cnt[upc] = 0;
                                    req_cons_cids.push_back(pcid);
                                }
                                ++os_req_cons_cnt[upc];
                            }
                        }
                    }
                }
            }

            if (live_cnt == 0 || touched_tvs.empty()) continue;

            const int os_idx = static_cast<int>(oneshots_.size());
            OneShotVar os;
            os.var = m;
            os.val0 = static_cast<std::uint8_t>(c.val0);
            os.used_val = static_cast<std::uint8_t>(c.used_val);

            os.req_off = static_cast<int>(os_req_tv_.size());
            for (int tv_idx : req_tvs) {
                const std::size_t utv = static_cast<std::size_t>(tv_idx);
                if (req_cnt[utv] != live_cnt) continue;
                const std::uint16_t all_m = static_cast<std::uint16_t>(
                    (1U << static_cast<unsigned>(tracked_vars_[utv].ds)) - 1U);
                if (req_mask[utv] == all_m) continue;
                os_req_tv_.push_back(tv_idx);
                os_req_mask_.push_back(req_mask[utv]);
                if (touch_stamp[utv] != t_stamp) any_req_coupling = true;
            }
            os.req_end = static_cast<int>(os_req_tv_.size());

            os.req_os_off = static_cast<int>(os_req_os_var_.size());
            for (int pv : req_os_vars) {
                const std::size_t upv = static_cast<std::size_t>(pv);
                if (os_req_cnt[upv] == live_cnt) {
                    os_req_os_var_.push_back(pv);
                    os_req_os_val0_.push_back(static_cast<std::uint8_t>(var_oneshot_val0[upv]));
                    any_req_coupling = true;
                }
            }
            os.req_os_end = static_cast<int>(os_req_os_var_.size());

            if (enable_v24_) {
                std::vector<int> rcv;
                for (int pcid : req_cons_cids) {
                    const std::size_t upc = static_cast<std::size_t>(pcid);
                    if (os_req_cons_cnt[upc] == live_cnt) {
                        rcv.push_back(pcid);
                        any_req_coupling = true;
                    }
                }
                temp_os_req_cons_cids.push_back(std::move(rcv));
            }

            os.touch_off = static_cast<int>(os_touch_tv_.size());
            if (touched_tvs.size() >= 2ULL) any_shared_os = true;
            for (int tv_idx : touched_tvs) {
                const std::size_t utv = static_cast<std::size_t>(tv_idx);
                os_touch_tv_.push_back(tv_idx);
                os_touch_pre_mask_.push_back(touch_pre_mask[utv]);
                ++tv_total_touch_cnt[utv];
                if (touch_op_cnt[utv] == live_cnt) {
                    tv_inc_always_os[utv].push_back(os_idx);
                } else {
                    any_non_always_mod = true;
                }
            }
            os.touch_end = static_cast<int>(os_touch_tv_.size());

            oneshots_.push_back(os);
            os_to_cand.push_back(static_cast<int>(cid));
        }

        // 7. Activate Part 1.1 only when non-trivial dead-end pruning is actually possible.
        bool nontrivial = false;
        if (!build_aborted && !oneshots_.empty()) {
            nontrivial = any_shared_os || any_non_always_mod || any_req_coupling;
            if (!nontrivial) {
                for (std::size_t ti = 0; ti < n_tv && !nontrivial; ++ti) {
                    const auto& tv = tracked_vars_[ti];
                    for (int x = 0; x < tv.ds; ++x) {
                        const std::uint8_t d = tv.dist_to_goal[static_cast<std::size_t>(x)];
                        if (d >= kInfStep || d >= 2U ||
                            static_cast<int>(d) > tv_total_touch_cnt[ti]) {
                            nontrivial = true;
                            break;
                        }
                        if (d == 0U && tv_total_touch_cnt[ti] > 0 &&
                            tv.min_other_goal_dist[static_cast<std::size_t>(x)] >= 2U) {
                            nontrivial = true;
                            break;
                        }
                    }
                }
            }
        }

        if (!nontrivial) {
            tracked_vars_.clear();
            oneshots_.clear();
            os_req_tv_.clear();
            os_req_mask_.clear();
            os_req_os_var_.clear();
            os_req_os_val0_.clear();
            os_touch_tv_.clear();
            os_touch_pre_mask_.clear();
            std::fill(var_to_tv.begin(), var_to_tv.end(), -1);
        } else {
            const std::size_t n_os_all = oneshots_.size();
            std::vector<int> cand_to_os(n_cand, -1);
            std::vector<std::uint8_t> cand_is_canon(n_cand, 0U);
            for (std::size_t mi = 0; mi < n_os_all; ++mi) {
                const std::size_t ucid = static_cast<std::size_t>(os_to_cand[mi]);
                cand_to_os[ucid] = static_cast<int>(mi);
                cand_is_canon[ucid] = 1U;
            }
            for (std::size_t cid = 0; cid < n_cand; ++cid) {
                const int rep = cand_twin_of[cid];
                if (rep >= 0 && cand_to_os[static_cast<std::size_t>(rep)] >= 0) {
                    cand_to_os[cid] = cand_to_os[static_cast<std::size_t>(rep)];
                }
            }

            // Finalize tracked_var -> always-modifying one-shots CSR.
            std::size_t total_inc = 0;
            for (const auto& lst : tv_inc_always_os) total_inc += lst.size();
            var_inc_os_.reserve(total_inc);
            for (std::size_t ti = 0; ti < n_tv; ++ti) {
                tracked_vars_[ti].inc_off = static_cast<int>(var_inc_os_.size());
                for (int os_idx : tv_inc_always_os[ti]) {
                    var_inc_os_.push_back(os_idx);
                }
                tracked_vars_[ti].inc_end = static_cast<int>(var_inc_os_.size());
            }

            // Build operator -> consumed tracked one-shots CSR & retain goal-dead operator mask
            // for sound propagate_and_filter() operator filtering.
            {
                op_is_goal_dead_ = op_goal_dead;
                op_to_consumed_os_off_.assign(static_cast<std::size_t>(num_ops) + 1ULL, 0);
                for (std::size_t mi = 0; mi < n_os_all; ++mi) {
                    const auto& mops = cands_os[static_cast<std::size_t>(os_to_cand[mi])].mod_ops;
                    for (int oi : mops) {
                        if (!op_goal_dead[static_cast<std::size_t>(oi)]) {
                            ++op_to_consumed_os_off_[static_cast<std::size_t>(oi) + 1ULL];
                        }
                    }
                }
                for (int oi = 0; oi < num_ops; ++oi) {
                    op_to_consumed_os_off_[static_cast<std::size_t>(oi) + 1ULL] +=
                        op_to_consumed_os_off_[static_cast<std::size_t>(oi)];
                }
                op_to_consumed_os_dat_.assign(
                    static_cast<std::size_t>(op_to_consumed_os_off_.back()), 0);
                std::vector<int> op_write = op_to_consumed_os_off_;
                for (std::size_t mi = 0; mi < n_os_all; ++mi) {
                    const auto& mops = cands_os[static_cast<std::size_t>(os_to_cand[mi])].mod_ops;
                    for (int oi : mops) {
                        if (!op_goal_dead[static_cast<std::size_t>(oi)]) {
                            const int pos = op_write[static_cast<std::size_t>(oi)]++;
                            op_to_consumed_os_dat_[static_cast<std::size_t>(pos)] =
                                static_cast<int>(mi);
                        }
                    }
                }
            }

            if (enable_v24_) {
                const std::size_t n_os = oneshots_.size();

                // Verify single_os_per_op per TrackedVar: every live op modifying tv consumes <= 1
                // one-shot in var_inc_os_[tv]. Guarantees 100% sound forced_cnt <= max_goal_dist!
                std::vector<int> op_os_cnt(static_cast<std::size_t>(num_ops), 0);
                for (std::size_t mi = 0; mi < n_os; ++mi) {
                    const auto& mops = cands_os[static_cast<std::size_t>(os_to_cand[mi])].mod_ops;
                    for (int oi : mops) {
                        if (!op_goal_dead[static_cast<std::size_t>(oi)]) {
                            ++op_os_cnt[static_cast<std::size_t>(oi)];
                        }
                    }
                }
                std::vector<int> op_inc_stamp(static_cast<std::size_t>(num_ops), 0);
                int inc_st_id = 0;
                for (std::size_t ti = 0; ti < n_tv; ++ti) {
                    bool fast_single = true;
                    for (int oi : var_mod_ops[static_cast<std::size_t>(tracked_vars_[ti].var)]) {
                        if (!op_goal_dead[static_cast<std::size_t>(oi)] &&
                            op_os_cnt[static_cast<std::size_t>(oi)] > 1) {
                            fast_single = false;
                            break;
                        }
                    }
                    if (fast_single) {
                        tracked_vars_[ti].single_os_per_op = true;
                    } else if (!over_budget()) {
                        ++inc_st_id;
                        bool exact_single = true;
                        for (int os_idx : tv_inc_always_os[ti]) {
                            const auto& mops =
                                cands_os[static_cast<std::size_t>(
                                             os_to_cand[static_cast<std::size_t>(os_idx)])]
                                    .mod_ops;
                            for (int oi : mops) {
                                if (op_goal_dead[static_cast<std::size_t>(oi)]) continue;
                                if (op_inc_stamp[static_cast<std::size_t>(oi)] == inc_st_id) {
                                    exact_single = false;
                                    break;
                                }
                                op_inc_stamp[static_cast<std::size_t>(oi)] = inc_st_id;
                            }
                            if (!exact_single) break;
                        }
                        tracked_vars_[ti].single_os_per_op = exact_single;
                    }
                }

                // Build reverse CSR os_inc_tv_ (one-shot -> tracked vars it MUST modify)
                std::vector<std::vector<int>> os_inc_tmp(n_os);
                for (std::size_t ti = 0; ti < n_tv; ++ti) {
                    for (int os_idx : tv_inc_always_os[ti]) {
                        os_inc_tmp[static_cast<std::size_t>(os_idx)].push_back(static_cast<int>(ti));
                    }
                }
                os_inc_tv_.reserve(total_inc);
                for (std::size_t mi = 0; mi < n_os; ++mi) {
                    oneshots_[mi].inc_tv_off = static_cast<int>(os_inc_tv_.size());
                    for (int ti : os_inc_tmp[mi]) os_inc_tv_.push_back(ti);
                    oneshots_[mi].inc_tv_end = static_cast<int>(os_inc_tv_.size());
                }

                // Build transpose CSR var_touch_os_ / var_touch_pre_mask_
                std::vector<std::vector<std::pair<int, std::uint16_t>>> tv_touch_tmp(n_tv);
                for (std::size_t mi = 0; mi < n_os; ++mi) {
                    for (int ti = oneshots_[mi].touch_off; ti < oneshots_[mi].touch_end; ++ti) {
                        const int tv_idx = os_touch_tv_[static_cast<std::size_t>(ti)];
                        const std::uint16_t pm = os_touch_pre_mask_[static_cast<std::size_t>(ti)];
                        tv_touch_tmp[static_cast<std::size_t>(tv_idx)].emplace_back(
                            static_cast<int>(mi), pm);
                    }
                }
                var_touch_os_.reserve(os_touch_tv_.size());
                var_touch_pre_mask_.reserve(os_touch_tv_.size());
                for (std::size_t ti = 0; ti < n_tv; ++ti) {
                    tracked_vars_[ti].touch_off = static_cast<int>(var_touch_os_.size());
                    for (const auto& [mi, pm] : tv_touch_tmp[ti]) {
                        var_touch_os_.push_back(mi);
                        var_touch_pre_mask_.push_back(pm);
                    }
                    tracked_vars_[ti].touch_end = static_cast<int>(var_touch_os_.size());
                }

                // Build transpose CSR tv_req_by_os_ / tv_req_by_mask_
                std::vector<std::vector<std::pair<int, std::uint16_t>>> tv_req_tmp(n_tv);
                for (std::size_t mi = 0; mi < n_os; ++mi) {
                    for (int ri = oneshots_[mi].req_off; ri < oneshots_[mi].req_end; ++ri) {
                        const int tv_idx = os_req_tv_[static_cast<std::size_t>(ri)];
                        const std::uint16_t rm = os_req_mask_[static_cast<std::size_t>(ri)];
                        tv_req_tmp[static_cast<std::size_t>(tv_idx)].emplace_back(
                            static_cast<int>(mi), rm);
                    }
                }
                tv_req_by_os_.reserve(os_req_tv_.size());
                tv_req_by_mask_.reserve(os_req_tv_.size());
                for (std::size_t ti = 0; ti < n_tv; ++ti) {
                    tracked_vars_[ti].req_by_off = static_cast<int>(tv_req_by_os_.size());
                    for (const auto& [mi, rm] : tv_req_tmp[ti]) {
                        tv_req_by_os_.push_back(mi);
                        tv_req_by_mask_.push_back(rm);
                    }
                    tracked_vars_[ti].req_by_end = static_cast<int>(tv_req_by_os_.size());
                }

                // Build os_req_cons_os_ and its transpose os_dep_cons_os_
                std::vector<std::vector<int>> dep_tmp(n_os);
                for (std::size_t mi = 0; mi < n_os; ++mi) {
                    oneshots_[mi].req_cons_off = static_cast<int>(os_req_cons_os_.size());
                    for (int pcid : temp_os_req_cons_cids[mi]) {
                        const int mj = cand_to_os[static_cast<std::size_t>(pcid)];
                        if (mj >= 0 && mj != static_cast<int>(mi)) {
                            os_req_cons_os_.push_back(mj);
                            dep_tmp[static_cast<std::size_t>(mj)].push_back(static_cast<int>(mi));
                        }
                    }
                    oneshots_[mi].req_cons_end = static_cast<int>(os_req_cons_os_.size());
                }
                for (std::size_t mi = 0; mi < n_os; ++mi) {
                    oneshots_[mi].dep_cons_off = static_cast<int>(os_dep_cons_os_.size());
                    for (int mj : dep_tmp[mi]) os_dep_cons_os_.push_back(mj);
                    oneshots_[mi].dep_cons_end = static_cast<int>(os_dep_cons_os_.size());
                }

                // Build mutually exclusive star-sibling CSR os_star_sib_ (v0.25):
                // forcing one branch of a star FDR var immediately kills all sibling branches.
                if (enable_v25_ && !star_val_to_cid.empty()) {
                    std::vector<std::vector<int>> sib_tmp(n_os);
                    std::vector<int> grp;
                    for (int v = 0; v < num_vars; ++v) {
                        const int soff = var_star_cid_off[static_cast<std::size_t>(v)];
                        if (soff < 0) continue;
                        const int ds = fdr_.var_domain_size(v);
                        grp.clear();
                        for (int d = 0; d < ds; ++d) {
                            const int cid = star_val_to_cid[static_cast<std::size_t>(soff + d)];
                            if (cid >= 0) {
                                const int mi = cand_to_os[static_cast<std::size_t>(cid)];
                                if (mi >= 0) grp.push_back(mi);
                            }
                        }
                        std::sort(grp.begin(), grp.end());
                        grp.erase(std::unique(grp.begin(), grp.end()), grp.end());
                        if (grp.size() >= 2ULL && grp.size() <= 32ULL) {
                            for (std::size_t a = 0; a < grp.size(); ++a) {
                                for (std::size_t b = 0; b < grp.size(); ++b) {
                                    if (a != b) {
                                        sib_tmp[static_cast<std::size_t>(grp[a])].push_back(grp[b]);
                                    }
                                }
                            }
                        }
                    }
                    for (std::size_t mi = 0; mi < n_os; ++mi) {
                        auto& lst = sib_tmp[mi];
                        std::sort(lst.begin(), lst.end());
                        lst.erase(std::unique(lst.begin(), lst.end()), lst.end());
                        oneshots_[mi].star_sib_off = static_cast<int>(os_star_sib_.size());
                        for (int mj : lst) os_star_sib_.push_back(mj);
                        oneshots_[mi].star_sib_end = static_cast<int>(os_star_sib_.size());
                    }
                }

                // v0.27: Sound Bipartite / Hall Matching unit-demand exclusive subset & star-collapsed RHS
                if (enable_v27_ && !over_budget()) {
                    std::vector<int> hall_cands;
                    hall_cands.reserve(n_tv);
                    for (std::size_t ti = 0; ti < n_tv; ++ti) {
                        const auto& tv = tracked_vars_[ti];
                        if (!tv.single_os_per_op) continue;
                        if (tv.touch_off >= tv.touch_end) continue;
                        bool nontrivial_dist = false;
                        for (int x = 0; x < tv.ds; ++x) {
                            const std::uint8_t d = tv.dist_to_goal[static_cast<std::size_t>(x)];
                            if (d > 0U && d < kInfStep) {
                                nontrivial_dist = true;
                                break;
                            }
                        }
                        if (!nontrivial_dist) continue;
                        // Verify EVERY live op modifying tv consumes >= 1 tracked one-shot
                        bool all_live_have_os = true;
                        for (int oi : var_mod_ops[static_cast<std::size_t>(tv.var)]) {
                            const std::size_t uoi = static_cast<std::size_t>(oi);
                            if (op_goal_dead[uoi]) continue;
                            if (op_to_consumed_os_off_[uoi] >=
                                op_to_consumed_os_off_[uoi + 1ULL]) {
                                all_live_have_os = false;
                                break;
                            }
                        }
                        if (!all_live_have_os) continue;
                        hall_cands.push_back(static_cast<int>(ti));
                    }

                    if (!hall_cands.empty()) {
                        // Compute co-modification conflicts across live modifying operators
                        std::vector<std::pair<int, int>> op_tv_pairs;
                        for (std::size_t ci = 0; ci < hall_cands.size(); ++ci) {
                            const int tv_var =
                                tracked_vars_[static_cast<std::size_t>(hall_cands[ci])].var;
                            for (int oi : var_mod_ops[static_cast<std::size_t>(tv_var)]) {
                                if (!op_goal_dead[static_cast<std::size_t>(oi)]) {
                                    op_tv_pairs.emplace_back(oi, static_cast<int>(ci));
                                }
                            }
                        }
                        std::sort(op_tv_pairs.begin(), op_tv_pairs.end());
                        op_tv_pairs.erase(std::unique(op_tv_pairs.begin(), op_tv_pairs.end()),
                                          op_tv_pairs.end());
                        std::vector<int> conflict_cnt(hall_cands.size(), 0);
                        for (std::size_t beg = 0; beg < op_tv_pairs.size();) {
                            const int oi = op_tv_pairs[beg].first;
                            std::size_t end = beg + 1ULL;
                            while (end < op_tv_pairs.size() && op_tv_pairs[end].first == oi) {
                                ++end;
                            }
                            if (end - beg >= 2ULL) {
                                for (std::size_t p = beg; p < end; ++p) {
                                    ++conflict_cnt[static_cast<std::size_t>(op_tv_pairs[p].second)];
                                }
                            }
                            beg = end;
                        }

                        std::vector<std::size_t> order(hall_cands.size());
                        for (std::size_t i = 0; i < hall_cands.size(); ++i) order[i] = i;
                        std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
                            if (conflict_cnt[a] != conflict_cnt[b]) {
                                return conflict_cnt[a] < conflict_cnt[b];
                            }
                            const auto& tva = tracked_vars_[static_cast<std::size_t>(hall_cands[a])];
                            const auto& tvb = tracked_vars_[static_cast<std::size_t>(hall_cands[b])];
                            const int da = tva.touch_end - tva.touch_off;
                            const int db = tvb.touch_end - tvb.touch_off;
                            if (da != db) return da < db;
                            return hall_cands[a] < hall_cands[b];
                        });

                        // Greedily select pairwise operator-disjoint TrackedVars (zero co-modification!)
                        std::vector<std::uint8_t> op_taken(static_cast<std::size_t>(num_ops), 0U);
                        hall_tvs_.clear();
                        hall_tvs_.reserve(hall_cands.size());
                        for (std::size_t ci : order) {
                            const int ti = hall_cands[ci];
                            const int tv_var = tracked_vars_[static_cast<std::size_t>(ti)].var;
                            bool conflict = false;
                            for (int oi : var_mod_ops[static_cast<std::size_t>(tv_var)]) {
                                const std::size_t uoi = static_cast<std::size_t>(oi);
                                if (!op_goal_dead[uoi] && op_taken[uoi] != 0U) {
                                    conflict = true;
                                    break;
                                }
                            }
                            if (conflict) continue;
                            hall_tvs_.push_back(ti);
                            for (int oi : var_mod_ops[static_cast<std::size_t>(tv_var)]) {
                                const std::size_t uoi = static_cast<std::size_t>(oi);
                                if (!op_goal_dead[uoi]) op_taken[uoi] = 1U;
                            }
                        }

                        // Map every tracked one-shot to a canonical RHS supply node keyed by os.var
                        // (collapsing mutually exclusive star siblings onto a single capacity-1 node).
                        os_rhs_id_.assign(n_os, -1);
                        num_hall_rhs_ = 0;
                        std::vector<int> var_to_rhs(static_cast<std::size_t>(num_vars), -1);
                        for (std::size_t mi = 0; mi < n_os; ++mi) {
                            const int ov = oneshots_[mi].var;
                            int& rid = var_to_rhs[static_cast<std::size_t>(ov)];
                            if (rid < 0) rid = num_hall_rhs_++;
                            os_rhs_id_[mi] = rid;
                        }

                        if (hall_tvs_.size() < 2ULL && num_hall_rhs_ == static_cast<int>(n_os)) {
                            hall_tvs_.clear();
                            os_rhs_id_.clear();
                            num_hall_rhs_ = 0;
                        }
                    }
                }
            }

            // 7b. (v0.25) Sound Trail / Frontier Component Reachability & Odd-Active Parity:
            //     Detects acyclic trail nodes (goal root -> active non-goal -> other goal) where,
            //     once an optional monotone seed gate is consumed, every non-seed live op consuming
            //     an edge one-shot requires an active trail node and every activation occurs via a
            //     consumed edge one-shot. Also verifies exact 2-endpoint even-parity transitions.
            if (enable_v25_ && !oneshots_.empty() && !over_budget()) {
                const std::size_t n_os = oneshots_.size();
                std::vector<int> cand_tv_to_trail(n_tv, -1);
                std::vector<int> cand_trail_tv;
                std::vector<std::uint16_t> cand_act_mask;
                for (std::size_t ti = 0; ti < n_tv; ++ti) {
                    const auto& tv = tracked_vars_[ti];
                    std::uint16_t amask = 0U;
                    bool has_bridge_goal = false;
                    for (int u = 0; u < tv.ds; ++u) {
                        const std::uint8_t d = tv.dist_to_goal[static_cast<std::size_t>(u)];
                        if (d > 0U && d < kInfStep) {
                            amask |= static_cast<std::uint16_t>(1U << static_cast<unsigned>(u));
                        } else if (d == 0U) {
                            const std::uint8_t mod =
                                tv.min_other_goal_dist[static_cast<std::size_t>(u)];
                            if (mod >= 2U && mod < kInfStep) {
                                has_bridge_goal = true;
                            }
                        }
                    }
                    if (has_bridge_goal && amask != 0U) {
                        cand_tv_to_trail[ti] = static_cast<int>(cand_trail_tv.size());
                        cand_trail_tv.push_back(static_cast<int>(ti));
                        cand_act_mask.push_back(amask);
                    }
                }

                const int n_tn = static_cast<int>(cand_trail_tv.size());
                if (n_tn >= 2) {
                    auto lookup_os_v25 = [&](int v, int post_val) -> int {
                        const int cid = lookup_cand(v, post_val);
                        if (cid >= 0 && cand_is_canon[static_cast<std::size_t>(cid)] != 0U) {
                            return cand_to_os[static_cast<std::size_t>(cid)];
                        }
                        return -1;
                    };
                    auto get_pre_v25 = [&](int oi, int v) -> int {
                        const int pb = op_pre_off[static_cast<std::size_t>(oi)];
                        const int pe = op_pre_off[static_cast<std::size_t>(oi + 1)];
                        for (int pi = pb; pi < pe; ++pi) {
                            if (op_pre_data[static_cast<std::size_t>(pi)].first == v) {
                                return op_pre_data[static_cast<std::size_t>(pi)].second;
                            }
                        }
                        return -1;
                    };
                    auto op_has_active_trail_pre = [&](int oi) -> bool {
                        const int pb = op_pre_off[static_cast<std::size_t>(oi)];
                        const int pe = op_pre_off[static_cast<std::size_t>(oi + 1)];
                        for (int pi = pb; pi < pe; ++pi) {
                            const auto [pv, pval] = op_pre_data[static_cast<std::size_t>(pi)];
                            const int ti = var_to_tv[static_cast<std::size_t>(pv)];
                            if (ti < 0) continue;
                            const int tn = cand_tv_to_trail[static_cast<std::size_t>(ti)];
                            if (tn >= 0 &&
                                ((cand_act_mask[static_cast<std::size_t>(tn)] >>
                                  static_cast<unsigned>(pval)) &
                                 1U) != 0U) {
                                return true;
                            }
                        }
                        return false;
                    };

                    // Collect all live ops touching any tracked one-shot or trail node.
                    std::vector<int> seed_ops;
                    bool any_ext_op = false;
                    for (int oi = 0; oi < num_ops; ++oi) {
                        if (op_goal_dead[static_cast<std::size_t>(oi)]) continue;
                        bool touches = false;
                        const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                        const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                        for (int ei = eb; ei < ee; ++ei) {
                            const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                            if (lookup_os_v25(ef.var, ef.post_val) >= 0) {
                                touches = true;
                                break;
                            }
                            const int ti = var_to_tv[static_cast<std::size_t>(ef.var)];
                            if (ti >= 0 && cand_tv_to_trail[static_cast<std::size_t>(ti)] >= 0) {
                                touches = true;
                                break;
                            }
                        }
                        if (!touches) continue;
                        if (op_has_active_trail_pre(oi)) {
                            any_ext_op = true;
                        } else {
                            seed_ops.push_back(oi);
                        }
                    }

                    int chosen_gv = -1;
                    int chosen_gval0 = -1;
                    bool gate_ok = any_ext_op;
                    if (gate_ok && !seed_ops.empty()) {
                        std::vector<int> gate_cands;
                        {
                            const int oi0 = seed_ops[0];
                            const int pb = op_pre_off[static_cast<std::size_t>(oi0)];
                            const int pe = op_pre_off[static_cast<std::size_t>(oi0 + 1)];
                            for (int pi = pb; pi < pe; ++pi) {
                                const auto [pv, pval] = op_pre_data[static_cast<std::size_t>(pi)];
                                if (fdr_.var_domain_size(pv) == 2 &&
                                    var_oneshot_val0[static_cast<std::size_t>(pv)] == pval) {
                                    gate_cands.push_back(pv);
                                }
                            }
                        }
                        for (std::size_t si = 1; si < seed_ops.size() && !gate_cands.empty(); ++si) {
                            const int oi = seed_ops[si];
                            std::size_t write = 0;
                            for (std::size_t ci = 0; ci < gate_cands.size(); ++ci) {
                                const int gv = gate_cands[ci];
                                if (get_pre_v25(oi, gv) ==
                                    var_oneshot_val0[static_cast<std::size_t>(gv)]) {
                                    gate_cands[write++] = gv;
                                }
                            }
                            gate_cands.resize(write);
                        }
                        if (gate_cands.empty()) {
                            gate_ok = false;
                        } else {
                            chosen_gv = gate_cands[0];
                            for (int gv : gate_cands) {
                                const int oi0 = seed_ops[0];
                                const int eb = op_eff_off[static_cast<std::size_t>(oi0)];
                                const int ee = op_eff_off[static_cast<std::size_t>(oi0 + 1)];
                                bool mod0 = false;
                                for (int ei = eb; ei < ee; ++ei) {
                                    if (op_eff_data[static_cast<std::size_t>(ei)].var == gv) {
                                        mod0 = true;
                                        break;
                                    }
                                }
                                if (mod0) {
                                    chosen_gv = gv;
                                    break;
                                }
                            }
                            chosen_gval0 = var_oneshot_val0[static_cast<std::size_t>(chosen_gv)];
                        }
                    }

                    if (gate_ok && !over_budget()) {
                        std::vector<std::uint8_t> is_edge_os(n_os, 0U);
                        int edge_cnt = 0;
                        for (std::size_t mi = 0; mi < n_os; ++mi) {
                            if (oneshots_[mi].var != chosen_gv) {
                                is_edge_os[mi] = 1U;
                                ++edge_cnt;
                            }
                        }
                        if (edge_cnt >= 2) {
                            std::vector<std::vector<int>> tn_to_os_tmp(
                                static_cast<std::size_t>(n_tn));
                            std::vector<std::vector<int>> os_act_tmp(n_os);
                            std::vector<int> os_ep0(n_os, -1);
                            std::vector<int> os_ep1(n_os, -1);
                            bool trail_ok = true;
                            bool parity_ok = true;
                            std::vector<int> consumed_e;
                            std::vector<int> pre_act;
                            std::vector<int> post_act;
                            std::vector<int> mod_tn;

                            for (int oi = 0; oi < num_ops && trail_ok; ++oi) {
                                if ((oi & 8191) == 0 && over_budget()) {
                                    trail_ok = false;
                                    break;
                                }
                                if (op_goal_dead[static_cast<std::size_t>(oi)]) continue;
                                if (chosen_gv >= 0 && get_pre_v25(oi, chosen_gv) == chosen_gval0) {
                                    continue; // seed op, disabled once gate flips
                                }

                                consumed_e.clear();
                                post_act.clear();
                                mod_tn.clear();
                                int delta_act = 0;
                                const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                                const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                                for (int ei = eb; ei < ee; ++ei) {
                                    const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                                    const int mi = lookup_os_v25(ef.var, ef.post_val);
                                    if (mi >= 0 && is_edge_os[static_cast<std::size_t>(mi)]) {
                                        consumed_e.push_back(mi);
                                    }
                                    const int ti = var_to_tv[static_cast<std::size_t>(ef.var)];
                                    if (ti >= 0) {
                                        const int tn =
                                            cand_tv_to_trail[static_cast<std::size_t>(ti)];
                                        if (tn >= 0) {
                                            const std::uint16_t am =
                                                cand_act_mask[static_cast<std::size_t>(tn)];
                                            const bool pre_a =
                                                ((am >> static_cast<unsigned>(ef.pre_val)) & 1U) !=
                                                0U;
                                            const bool post_a =
                                                ((am >> static_cast<unsigned>(ef.post_val)) & 1U) !=
                                                0U;
                                            mod_tn.push_back(tn);
                                            delta_act += (post_a ? 1 : 0) - (pre_a ? 1 : 0);
                                            if (!pre_a && post_a) {
                                                post_act.push_back(tn);
                                            }
                                        }
                                    }
                                }

                                if (consumed_e.empty() && mod_tn.empty()) continue;

                                pre_act.clear();
                                const int pb = op_pre_off[static_cast<std::size_t>(oi)];
                                const int pe = op_pre_off[static_cast<std::size_t>(oi + 1)];
                                for (int pi = pb; pi < pe; ++pi) {
                                    const auto [pv, pval] =
                                        op_pre_data[static_cast<std::size_t>(pi)];
                                    const int ti = var_to_tv[static_cast<std::size_t>(pv)];
                                    if (ti < 0) continue;
                                    const int tn = cand_tv_to_trail[static_cast<std::size_t>(ti)];
                                    if (tn >= 0 &&
                                        ((cand_act_mask[static_cast<std::size_t>(tn)] >>
                                          static_cast<unsigned>(pval)) &
                                         1U) != 0U) {
                                        pre_act.push_back(tn);
                                    }
                                }

                                // Condition I: Every non-seed op consuming an edge one-shot must
                                // require at least one active trail node.
                                if (!consumed_e.empty()) {
                                    if (pre_act.empty()) {
                                        trail_ok = false;
                                        break;
                                    }
                                    for (int mi : consumed_e) {
                                        for (int tn : pre_act) {
                                            tn_to_os_tmp[static_cast<std::size_t>(tn)].push_back(
                                                mi);
                                        }
                                        for (int tn : post_act) {
                                            os_act_tmp[static_cast<std::size_t>(mi)].push_back(tn);
                                        }
                                    }
                                }

                                // Condition II: Every non-seed activation of a trail node must
                                // consume an edge one-shot in E.
                                if (!post_act.empty() && consumed_e.empty()) {
                                    trail_ok = false;
                                    break;
                                }

                                // Parity Condition: Every non-seed op modifying trail nodes modifies
                                // exact 2 distinct trail nodes with even active-count delta and
                                // consistent edge endpoints on its consumed edge one-shot(s).
                                if (parity_ok && !mod_tn.empty()) {
                                    if (mod_tn.size() != 2ULL || mod_tn[0] == mod_tn[1] ||
                                        (delta_act & 1) != 0 || consumed_e.empty()) {
                                        parity_ok = false;
                                    } else {
                                        const int a = std::min(mod_tn[0], mod_tn[1]);
                                        const int b = std::max(mod_tn[0], mod_tn[1]);
                                        for (int mi : consumed_e) {
                                            const std::size_t umi = static_cast<std::size_t>(mi);
                                            if (os_ep0[umi] < 0) {
                                                os_ep0[umi] = a;
                                                os_ep1[umi] = b;
                                            } else if (os_ep0[umi] != a || os_ep1[umi] != b) {
                                                parity_ok = false;
                                                break;
                                            }
                                        }
                                    }
                                }
                            }

                            if (trail_ok) {
                                trail_active_ = true;
                                trail_parity_ok_ = parity_ok;
                                trail_gate_var_ = chosen_gv;
                                trail_gate_val0_ =
                                    static_cast<std::uint8_t>(std::max(0, chosen_gval0));
                                num_trail_nodes_ = n_tn;
                                tv_to_trail_ = std::move(cand_tv_to_trail);
                                trail_node_tv_ = std::move(cand_trail_tv);
                                trail_active_mask_ = std::move(cand_act_mask);
                                os_is_trail_edge_ = std::move(is_edge_os);

                                trail_tn_to_os_off_.assign(static_cast<std::size_t>(n_tn + 1), 0);
                                for (int tn = 0; tn < n_tn; ++tn) {
                                    auto& lst = tn_to_os_tmp[static_cast<std::size_t>(tn)];
                                    std::sort(lst.begin(), lst.end());
                                    lst.erase(std::unique(lst.begin(), lst.end()), lst.end());
                                    for (int mi : lst) trail_tn_to_os_dat_.push_back(mi);
                                    trail_tn_to_os_off_[static_cast<std::size_t>(tn + 1)] =
                                        static_cast<int>(trail_tn_to_os_dat_.size());
                                }
                                trail_os_act_off_.assign(n_os + 1ULL, 0);
                                for (std::size_t mi = 0; mi < n_os; ++mi) {
                                    auto& lst = os_act_tmp[mi];
                                    std::sort(lst.begin(), lst.end());
                                    lst.erase(std::unique(lst.begin(), lst.end()), lst.end());
                                    for (int tn : lst) trail_os_act_dat_.push_back(tn);
                                    trail_os_act_off_[mi + 1ULL] =
                                        static_cast<int>(trail_os_act_dat_.size());
                                }
                                if (trail_parity_ok_) {
                                    std::vector<std::vector<std::pair<int, int>>> cc_tmp(
                                        static_cast<std::size_t>(n_tn));
                                    for (std::size_t mi = 0; mi < n_os; ++mi) {
                                        if (os_ep0[mi] >= 0 && os_ep1[mi] >= 0) {
                                            cc_tmp[static_cast<std::size_t>(os_ep0[mi])]
                                                .emplace_back(static_cast<int>(mi), os_ep1[mi]);
                                            cc_tmp[static_cast<std::size_t>(os_ep1[mi])]
                                                .emplace_back(static_cast<int>(mi), os_ep0[mi]);
                                        }
                                    }
                                    trail_cc_off_.assign(static_cast<std::size_t>(n_tn + 1), 0);
                                    for (int tn = 0; tn < n_tn; ++tn) {
                                        for (const auto& [mi, nbr] :
                                             cc_tmp[static_cast<std::size_t>(tn)]) {
                                            trail_cc_os_.push_back(mi);
                                            trail_cc_nbr_.push_back(nbr);
                                        }
                                        trail_cc_off_[static_cast<std::size_t>(tn + 1)] =
                                            static_cast<int>(trail_cc_os_.size());
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // 8. (v0.24) Sound Monotone-Blocker Capacity Counting:
    //    Detects verified (CounterGroup, SupplyUnits+Blockers) pairs where every paid decrement
    //    of any counter consumes a distinct monotone supply fact (with optional monotone blockers),
    //    and any free decrement is provably mode-locked to fire at most once before target.
    if (enable_v24_ && !over_budget()) {
        auto is_val_monotone = [&](int v, int val0) -> bool {
            if (v < 0 || v >= num_vars || val0 < 0) return false;
            const std::size_t uv = static_cast<std::size_t>(v);
            if (fdr_.var_domain_size(v) == 2) {
                return (val0 == 0 || val0 == 1) &&
                       (((var_in_mask2[uv] >> static_cast<unsigned>(val0)) & 1U) == 0U);
            }
            return val0 == var_init_val[uv] && var_can_reenter_init[uv] == 0U;
        };

        auto op_has_ce_on_var = [&](int oi, int v) -> bool {
            const auto& op = task.operators[static_cast<std::size_t>(oi)];
            if (op.cond_effects.empty()) return false;
            for (const auto& ce : op.cond_effects) {
                for (int f : ce.adds) {
                    if (f >= 0 && f < n_base && fdr_.fact_to_var(f) == v) return true;
                }
                for (int f : ce.dels) {
                    if (f >= 0 && f < n_base && fdr_.fact_to_var(f) == v) return true;
                }
            }
            return false;
        };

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

        // Mark variables with direct goal constraints and index positive-goal achievers for 1-hop counters.
        std::vector<std::uint8_t> var_has_goal(static_cast<std::size_t>(num_vars), 0U);
        std::vector<int> fact_to_pgoal(static_cast<std::size_t>(n_base), -1);
        std::vector<int> pgoal_facts;
        for (int gf : task.goal_pos) {
            if (gf < 0 || gf >= n_base) continue;
            var_has_goal[static_cast<std::size_t>(fdr_.fact_to_var(gf))] = 1U;
            if (fact_to_pgoal[static_cast<std::size_t>(gf)] < 0) {
                fact_to_pgoal[static_cast<std::size_t>(gf)] = static_cast<int>(pgoal_facts.size());
                pgoal_facts.push_back(gf);
            }
        }
        for (int ngf : task.goal_neg) {
            if (ngf < 0 || ngf >= n_base) continue;
            var_has_goal[static_cast<std::size_t>(fdr_.fact_to_var(ngf))] = 1U;
        }

        const std::size_t n_pg = pgoal_facts.size();
        std::vector<std::vector<int>> pgoal_ach_ops(n_pg);
        std::vector<std::uint8_t> pgoal_ce_ach(n_pg, 0U);
        if (n_pg > 0) {
            for (int oi = 0; oi < num_ops; ++oi) {
                if ((oi & 8191) == 0 && over_budget()) break;
                if (op_dead[static_cast<std::size_t>(oi)]) continue;
                const auto& op = task.operators[static_cast<std::size_t>(oi)];
                for (int af : op.add_effects) {
                    if (af >= 0 && af < n_base) {
                        const int gi = fact_to_pgoal[static_cast<std::size_t>(af)];
                        if (gi >= 0) pgoal_ach_ops[static_cast<std::size_t>(gi)].push_back(oi);
                    }
                }
                for (const auto& ce : op.cond_effects) {
                    for (int af : ce.adds) {
                        if (af >= 0 && af < n_base) {
                            const int gi = fact_to_pgoal[static_cast<std::size_t>(af)];
                            if (gi >= 0) pgoal_ce_ach[static_cast<std::size_t>(gi)] = 1U;
                        }
                    }
                }
            }
        }

        struct CandCounter {
            int var = -1;
            int trigger_var = -1;
            int trigger_goal_val = -1;
            int lock_var = -1;
            int lock_val = -1;
            std::vector<std::uint16_t> dist;
            std::vector<int> paid_ops;
            std::vector<int> free_ops;
        };
        std::vector<CandCounter> cands;
        std::vector<std::uint8_t> cand_added(static_cast<std::size_t>(num_vars), 0U);

        auto try_add_candidate = [&](int cv, int trig_v, int trig_gval,
                                     const std::vector<std::uint8_t>& is_target) {
            const std::size_t ucv = static_cast<std::size_t>(cv);
            if (cv < 0 || cv >= num_vars || cand_added[ucv]) return;
            if (var_has_ce[ucv] || var_has_unsafe[ucv] || var_has_unk_pre[ucv]) return;
            const int ds = fdr_.var_domain_size(cv);
            if (ds < 2 || ds > kMaxCounterDomain || var_mod_ops[ucv].empty()) return;

            int target_cnt = 0;
            for (int u = 0; u < ds; ++u) {
                if (is_target[static_cast<std::size_t>(u)]) ++target_cnt;
            }
            if (target_cnt <= 0 || target_cnt >= ds) return;

            // Exact reverse BFS on cv's DTG -> shortest unweighted distance to target_mask.
            std::vector<std::vector<int>> in_adj(static_cast<std::size_t>(ds));
            for (int oi : var_mod_ops[ucv]) {
                const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                for (int ei = eb; ei < ee; ++ei) {
                    const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                    if (ef.var == cv) {
                        in_adj[static_cast<std::size_t>(ef.post_val)].push_back(ef.pre_val);
                        break;
                    }
                }
            }

            std::vector<std::uint16_t> dist(static_cast<std::size_t>(ds), kInfCapDist);
            std::vector<int> bfs;
            bfs.reserve(static_cast<std::size_t>(ds));
            for (int u = 0; u < ds; ++u) {
                if (is_target[static_cast<std::size_t>(u)]) {
                    dist[static_cast<std::size_t>(u)] = 0;
                    bfs.push_back(u);
                }
            }
            int max_fin = 0;
            for (std::size_t qi = 0; qi < bfs.size(); ++qi) {
                const int w = bfs[qi];
                const std::uint16_t nd = static_cast<std::uint16_t>(dist[static_cast<std::size_t>(w)] + 1U);
                for (int u : in_adj[static_cast<std::size_t>(w)]) {
                    if (dist[static_cast<std::size_t>(u)] == kInfCapDist) {
                        dist[static_cast<std::size_t>(u)] = nd;
                        if (static_cast<int>(nd) > max_fin) max_fin = static_cast<int>(nd);
                        bfs.push_back(u);
                    }
                }
            }
            if (max_fin <= 0) return;

            // Partition decrementing ops into paid_ops (consumes >=1 monotone supply) and free_ops.
            std::vector<int> paid_ops;
            std::vector<int> free_ops;
            for (int oi : var_mod_ops[ucv]) {
                const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                int pre_c = -1;
                int post_c = -1;
                for (int ei = eb; ei < ee; ++ei) {
                    const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                    if (ef.var == cv) {
                        pre_c = ef.pre_val;
                        post_c = ef.post_val;
                        break;
                    }
                }
                if (pre_c < 0 || post_c < 0) continue;
                const std::uint16_t dp = dist[static_cast<std::size_t>(pre_c)];
                const std::uint16_t dq = dist[static_cast<std::size_t>(post_c)];
                if (dp >= kInfCapDist || dq >= kInfCapDist || dp <= dq) continue;

                bool consumes_supply = false;
                for (int ei = eb; ei < ee; ++ei) {
                    const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                    if (ef.var == cv) continue;
                    if (is_val_monotone(ef.var, ef.pre_val) && !op_has_ce_on_var(oi, ef.var)) {
                        consumes_supply = true;
                        break;
                    }
                }
                if (consumes_supply) paid_ops.push_back(oi);
                else free_ops.push_back(oi);
            }
            if (paid_ops.empty()) return;

            int lock_var = -1;
            int lock_val = -1;
            if (!free_ops.empty()) {
                // Find a clean mode-lock (mv, m_locked): every op in free_ops enters m_locked
                // from != m_locked, and every op leaving m_locked requires dist[cv] == 0.
                std::vector<std::pair<int, int>> lock_cands;
                {
                    const int oi0 = free_ops[0];
                    const int eb = op_eff_off[static_cast<std::size_t>(oi0)];
                    const int ee = op_eff_off[static_cast<std::size_t>(oi0 + 1)];
                    for (int ei = eb; ei < ee; ++ei) {
                        const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                        if (ef.var == cv) continue;
                        const std::size_t umv = static_cast<std::size_t>(ef.var);
                        if (var_has_ce[umv] || var_has_unsafe[umv] || var_has_unk_pre[umv]) {
                            continue;
                        }
                        if (ef.pre_val != ef.post_val) {
                            lock_cands.emplace_back(ef.var, ef.post_val);
                        }
                    }
                }
                for (std::size_t fi = 1; fi < free_ops.size() && !lock_cands.empty(); ++fi) {
                    const int oi = free_ops[fi];
                    const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                    const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                    std::size_t write = 0;
                    for (std::size_t ci = 0; ci < lock_cands.size(); ++ci) {
                        const auto [mv, ml] = lock_cands[ci];
                        bool found = false;
                        for (int ei = eb; ei < ee; ++ei) {
                            const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                            if (ef.var == mv && ef.post_val == ml && ef.pre_val != ml) {
                                found = true;
                                break;
                            }
                        }
                        if (found) lock_cands[write++] = lock_cands[ci];
                    }
                    lock_cands.resize(write);
                }
                for (const auto& [mv, ml] : lock_cands) {
                    bool lock_ok = true;
                    for (int oj : var_mod_ops[static_cast<std::size_t>(mv)]) {
                        const int eb = op_eff_off[static_cast<std::size_t>(oj)];
                        const int ee = op_eff_off[static_cast<std::size_t>(oj + 1)];
                        bool leaves_ml = false;
                        for (int ei = eb; ei < ee; ++ei) {
                            const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                            if (ef.var == mv && ef.pre_val == ml && ef.post_val != ml) {
                                leaves_ml = true;
                                break;
                            }
                        }
                        if (!leaves_ml) continue;
                        const int cpre = get_op_pre_val(oj, cv);
                        if (cpre < 0 || cpre >= ds ||
                            dist[static_cast<std::size_t>(cpre)] != 0U) {
                            lock_ok = false;
                            break;
                        }
                    }
                    if (lock_ok) {
                        lock_var = mv;
                        lock_val = ml;
                        break;
                    }
                }
                if (lock_var < 0) return;
            }

            cand_added[ucv] = 1U;
            cands.push_back(CandCounter{cv, trig_v, trig_gval, lock_var, lock_val, std::move(dist),
                                        std::move(paid_ops), std::move(free_ops)});
        };

        // Direct goal counter candidates
        std::vector<std::uint8_t> tmp_tmask;
        for (int v = 0; v < num_vars && !over_budget(); ++v) {
            const std::size_t uv = static_cast<std::size_t>(v);
            if (!var_has_goal[uv]) continue;
            if (var_has_ce[uv] || var_has_unsafe[uv] || var_has_unk_pre[uv]) continue;
            const int ds = fdr_.var_domain_size(v);
            if (ds < 2 || ds > kMaxCounterDomain || var_mod_ops[uv].empty()) continue;
            tmp_tmask.assign(static_cast<std::size_t>(ds), 1U);
            for (int gf : task.goal_pos) {
                if (gf >= 0 && gf < n_base && fdr_.fact_to_var(gf) == v) {
                    const int val = fdr_.fact_to_val(gf);
                    for (int u = 0; u < ds; ++u) {
                        if (u != val) tmp_tmask[static_cast<std::size_t>(u)] = 0U;
                    }
                }
            }
            for (int ngf : task.goal_neg) {
                if (ngf >= 0 && ngf < n_base && fdr_.fact_to_var(ngf) == v) {
                    tmp_tmask[static_cast<std::size_t>(fdr_.fact_to_val(ngf))] = 0U;
                }
            }
            try_add_candidate(v, v, -1, tmp_tmask);
        }

        // 1-hop positive-goal triggered counter candidates
        for (std::size_t gi = 0; gi < n_pg && !over_budget(); ++gi) {
            if (pgoal_ce_ach[gi] || pgoal_ach_ops[gi].empty()) continue;
            const int gf = pgoal_facts[gi];
            const int tv = fdr_.fact_to_var(gf);
            const int tgv = fdr_.fact_to_val(gf);
            const auto& aops = pgoal_ach_ops[gi];
            std::vector<std::pair<int, int>> inter;
            {
                const int pb = op_pre_off[static_cast<std::size_t>(aops[0])];
                const int pe = op_pre_off[static_cast<std::size_t>(aops[0] + 1)];
                for (int pi = pb; pi < pe; ++pi) {
                    const auto [pv, pval] = op_pre_data[static_cast<std::size_t>(pi)];
                    if (pv != tv && !var_has_goal[static_cast<std::size_t>(pv)]) {
                        inter.emplace_back(pv, pval);
                    }
                }
            }
            for (std::size_t ai = 1; ai < aops.size() && !inter.empty(); ++ai) {
                const int oi = aops[ai];
                std::size_t write = 0;
                for (std::size_t ii = 0; ii < inter.size(); ++ii) {
                    if (get_op_pre_val(oi, inter[ii].first) == inter[ii].second) {
                        inter[write++] = inter[ii];
                    }
                }
                inter.resize(write);
            }
            for (const auto& [pv, pval] : inter) {
                if (cand_added[static_cast<std::size_t>(pv)]) continue;
                const int dsp = fdr_.var_domain_size(pv);
                if (dsp < 2 || dsp > kMaxCounterDomain) continue;
                tmp_tmask.assign(static_cast<std::size_t>(dsp), 0U);
                tmp_tmask[static_cast<std::size_t>(pval)] = 1U;
                try_add_candidate(pv, tv, tgv, tmp_tmask);
            }
        }

        // Group surviving candidate counters by shared monotone supply facts and verify soundness.
        if (!cands.empty() && !over_budget()) {
            const std::size_t n_cands = cands.size();
            // Assign canonical IDs to candidate non-counter supply keys (var, val0).
            std::vector<int> var_sup_id(static_cast<std::size_t>(num_vars) * 2ULL, -1);
            struct SupKey {
                int var = -1;
                int val0 = 0;
                int counter_freq = 0;
                int last_cand = -1;
            };
            std::vector<SupKey> sup_keys;
            auto get_sup_id = [&](int v, int val0) -> int {
                const std::size_t slot = static_cast<std::size_t>(v) * 2ULL +
                                         static_cast<std::size_t>(fdr_.var_domain_size(v) == 2 ? val0 : 0);
                int& id = var_sup_id[slot];
                if (id < 0) {
                    id = static_cast<int>(sup_keys.size());
                    sup_keys.push_back(SupKey{v, val0, 0, -1});
                }
                return id;
            };

            std::vector<int> op_cand_dec(static_cast<std::size_t>(num_ops), 0);
            for (std::size_t ci = 0; ci < n_cands; ++ci) {
                for (int oi : cands[ci].paid_ops) {
                    ++op_cand_dec[static_cast<std::size_t>(oi)];
                    const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                    const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                    for (int ei = eb; ei < ee; ++ei) {
                        const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                        if (cand_added[static_cast<std::size_t>(ef.var)]) continue;
                        if (is_val_monotone(ef.var, ef.pre_val) && !op_has_ce_on_var(oi, ef.var)) {
                            const int sid = get_sup_id(ef.var, ef.pre_val);
                            auto& sk = sup_keys[static_cast<std::size_t>(sid)];
                            if (sk.last_cand != static_cast<int>(ci)) {
                                sk.last_cand = static_cast<int>(ci);
                                ++sk.counter_freq;
                            }
                        }
                    }
                }
            }

            if (!sup_keys.empty() && !over_budget()) {
                // Select tightest supply keys per counter's paid ops and unite counters sharing supply.
                std::vector<int> dsu_par(n_cands);
                for (std::size_t i = 0; i < n_cands; ++i) dsu_par[i] = static_cast<int>(i);
                auto dsu_find = [&](int x) -> int {
                    while (dsu_par[static_cast<std::size_t>(x)] != x) {
                        dsu_par[static_cast<std::size_t>(x)] =
                            dsu_par[static_cast<std::size_t>(dsu_par[static_cast<std::size_t>(x)])];
                        x = dsu_par[static_cast<std::size_t>(x)];
                    }
                    return x;
                };
                auto dsu_unite = [&](int a, int b) {
                    a = dsu_find(a);
                    b = dsu_find(b);
                    if (a != b) dsu_par[static_cast<std::size_t>(b)] = a;
                };

                std::vector<std::uint8_t> cand_valid(n_cands, 1U);
                std::vector<std::vector<int>> cand_sel_sups(n_cands);
                std::vector<int> sup_first_cand(sup_keys.size(), -1);
                std::vector<int> op_sids;

                for (std::size_t ci = 0; ci < n_cands && !over_budget(); ++ci) {
                    auto& sel = cand_sel_sups[ci];
                    for (int oi : cands[ci].paid_ops) {
                        op_sids.clear();
                        const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                        const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                        for (int ei = eb; ei < ee; ++ei) {
                            const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                            if (cand_added[static_cast<std::size_t>(ef.var)]) continue;
                            if (is_val_monotone(ef.var, ef.pre_val) &&
                                !op_has_ce_on_var(oi, ef.var)) {
                                op_sids.push_back(get_sup_id(ef.var, ef.pre_val));
                            }
                        }
                        const int need_k = std::max(1, op_cand_dec[static_cast<std::size_t>(oi)]);
                        if (static_cast<int>(op_sids.size()) < need_k) {
                            cand_valid[ci] = 0U;
                            break;
                        }
                        if (static_cast<int>(op_sids.size()) > need_k) {
                            std::sort(op_sids.begin(), op_sids.end(), [&](int a, int b) {
                                const auto& sa = sup_keys[static_cast<std::size_t>(a)];
                                const auto& sb = sup_keys[static_cast<std::size_t>(b)];
                                if (sa.counter_freq != sb.counter_freq) {
                                    return sa.counter_freq > sb.counter_freq;
                                }
                                if (sa.var != sb.var) return sa.var < sb.var;
                                return sa.val0 < sb.val0;
                            });
                            op_sids.resize(static_cast<std::size_t>(need_k));
                        }
                        for (int sid : op_sids) sel.push_back(sid);
                    }
                    if (!cand_valid[ci]) {
                        sel.clear();
                        continue;
                    }
                    std::sort(sel.begin(), sel.end());
                    sel.erase(std::unique(sel.begin(), sel.end()), sel.end());
                    for (int sid : sel) {
                        int& first_c = sup_first_cand[static_cast<std::size_t>(sid)];
                        if (first_c < 0) first_c = static_cast<int>(ci);
                        else dsu_unite(first_c, static_cast<int>(ci));
                    }
                }

                // Collect connected components and run explicit task-wide soundness verification.
                std::vector<int> root_to_comp(n_cands, -1);
                std::vector<std::vector<int>> comp_cands;
                for (std::size_t ci = 0; ci < n_cands; ++ci) {
                    if (!cand_valid[ci]) continue;
                    const int r = dsu_find(static_cast<int>(ci));
                    if (root_to_comp[static_cast<std::size_t>(r)] < 0) {
                        root_to_comp[static_cast<std::size_t>(r)] =
                            static_cast<int>(comp_cands.size());
                        comp_cands.emplace_back();
                    }
                    comp_cands[static_cast<std::size_t>(root_to_comp[static_cast<std::size_t>(r)])]
                        .push_back(static_cast<int>(ci));
                }

                std::vector<int> op_grp_st(static_cast<std::size_t>(num_ops), 0);
                int grp_st_id = 0;
                std::vector<int> var_to_grp_c(static_cast<std::size_t>(num_vars), -1);
                std::vector<int> sup_to_grp_s(sup_keys.size(), -1);
                std::size_t total_cap_supply = 0;

                for (const auto& cc_list : comp_cands) {
                    if (over_budget() || total_cap_supply >= 8192ULL) break;
                    std::vector<int> grp_sups;
                    for (int ci : cc_list) {
                        for (int sid : cand_sel_sups[static_cast<std::size_t>(ci)]) {
                            grp_sups.push_back(sid);
                        }
                    }
                    std::sort(grp_sups.begin(), grp_sups.end());
                    grp_sups.erase(std::unique(grp_sups.begin(), grp_sups.end()), grp_sups.end());
                    if (grp_sups.empty() || grp_sups.size() > 4096ULL) continue;

                    for (std::size_t idx = 0; idx < cc_list.size(); ++idx) {
                        var_to_grp_c[static_cast<std::size_t>(
                            cands[static_cast<std::size_t>(cc_list[idx])].var)] =
                            static_cast<int>(idx);
                    }
                    for (std::size_t idx = 0; idx < grp_sups.size(); ++idx) {
                        sup_to_grp_s[static_cast<std::size_t>(grp_sups[idx])] =
                            static_cast<int>(idx);
                    }

                    // Deduplicate ALL non-dead ops touching any counter in this group and verify
                    // sum_paid_dec(oi) <= num_cons(oi) while intersecting monotone blockers.
                    ++grp_st_id;
                    std::vector<int> grp_ops;
                    for (int ci : cc_list) {
                        const int cv = cands[static_cast<std::size_t>(ci)].var;
                        for (int oi : var_mod_ops[static_cast<std::size_t>(cv)]) {
                            if (op_grp_st[static_cast<std::size_t>(oi)] != grp_st_id) {
                                op_grp_st[static_cast<std::size_t>(oi)] = grp_st_id;
                                grp_ops.push_back(oi);
                            }
                        }
                    }

                    std::vector<std::uint8_t> blk_inited(grp_sups.size(), 0U);
                    std::vector<std::vector<MonotoneFact>> sup_blks(grp_sups.size());
                    bool group_sound = true;
                    std::vector<int> oi_cons_sidxs;

                    for (int oi : grp_ops) {
                        const int eb = op_eff_off[static_cast<std::size_t>(oi)];
                        const int ee = op_eff_off[static_cast<std::size_t>(oi + 1)];
                        int sum_paid_dec = 0;
                        for (int ei = eb; ei < ee; ++ei) {
                            const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                            const int gci = var_to_grp_c[static_cast<std::size_t>(ef.var)];
                            if (gci < 0) continue;
                            const auto& cc =
                                cands[static_cast<std::size_t>(cc_list[static_cast<std::size_t>(gci)])];
                            const std::uint16_t dp = cc.dist[static_cast<std::size_t>(ef.pre_val)];
                            const std::uint16_t dq = cc.dist[static_cast<std::size_t>(ef.post_val)];
                            if (dp >= kInfCapDist || dq >= kInfCapDist || dp <= dq) continue;
                            bool is_free_locked = false;
                            if (cc.lock_var >= 0) {
                                for (int ej = eb; ej < ee; ++ej) {
                                    const auto& lf = op_eff_data[static_cast<std::size_t>(ej)];
                                    if (lf.var == cc.lock_var && lf.post_val == cc.lock_val &&
                                        lf.pre_val != cc.lock_val) {
                                        is_free_locked = true;
                                        break;
                                    }
                                }
                            }
                            if (is_free_locked) {
                                if (static_cast<int>(dp) - static_cast<int>(dq) > 1) {
                                    group_sound = false;
                                    break;
                                }
                            } else {
                                sum_paid_dec += static_cast<int>(dp - dq);
                            }
                        }
                        if (!group_sound) break;
                        if (sum_paid_dec <= 0) continue;

                        oi_cons_sidxs.clear();
                        for (int ei = eb; ei < ee; ++ei) {
                            const auto& ef = op_eff_data[static_cast<std::size_t>(ei)];
                            if (cand_added[static_cast<std::size_t>(ef.var)]) continue;
                            if (!is_val_monotone(ef.var, ef.pre_val) ||
                                op_has_ce_on_var(oi, ef.var)) {
                                continue;
                            }
                            const std::size_t slot =
                                static_cast<std::size_t>(ef.var) * 2ULL +
                                static_cast<std::size_t>(
                                    fdr_.var_domain_size(ef.var) == 2 ? ef.pre_val : 0);
                            const int sid = var_sup_id[slot];
                            if (sid < 0) continue;
                            const int gsi = sup_to_grp_s[static_cast<std::size_t>(sid)];
                            if (gsi >= 0 && sup_keys[static_cast<std::size_t>(sid)].val0 == ef.pre_val) {
                                oi_cons_sidxs.push_back(gsi);
                            }
                        }
                        if (static_cast<int>(oi_cons_sidxs.size()) < sum_paid_dec) {
                            group_sound = false;
                            break;
                        }

                        // Intersect monotone blocker preconditions for every supply consumed by oi.
                        const int pb = op_pre_off[static_cast<std::size_t>(oi)];
                        const int pe = op_pre_off[static_cast<std::size_t>(oi + 1)];
                        for (int gsi : oi_cons_sidxs) {
                            const std::size_t ugsi = static_cast<std::size_t>(gsi);
                            const int svar =
                                sup_keys[static_cast<std::size_t>(grp_sups[ugsi])].var;
                            if (!blk_inited[ugsi]) {
                                blk_inited[ugsi] = 1U;
                                for (int pi = pb; pi < pe; ++pi) {
                                    const auto [pv, pval] =
                                        op_pre_data[static_cast<std::size_t>(pi)];
                                    if (pv != svar && pval >= 0 && is_val_monotone(pv, pval)) {
                                        sup_blks[ugsi].push_back(MonotoneFact{pv, pval});
                                    }
                                }
                            } else if (!sup_blks[ugsi].empty()) {
                                std::size_t write = 0;
                                for (std::size_t bi = 0; bi < sup_blks[ugsi].size(); ++bi) {
                                    if (get_op_pre_val(oi, sup_blks[ugsi][bi].var) ==
                                        static_cast<int>(sup_blks[ugsi][bi].val0)) {
                                        sup_blks[ugsi][write++] = sup_blks[ugsi][bi];
                                    }
                                }
                                sup_blks[ugsi].resize(write);
                            }
                        }
                    }

                    for (int ci : cc_list) {
                        var_to_grp_c[static_cast<std::size_t>(
                            cands[static_cast<std::size_t>(ci)].var)] = -1;
                    }
                    for (int sid : grp_sups) {
                        sup_to_grp_s[static_cast<std::size_t>(sid)] = -1;
                    }
                    if (!group_sound) continue;

                    bool any_blocker = false;
                    for (const auto& bl : sup_blks) {
                        if (!bl.empty()) {
                            any_blocker = true;
                            break;
                        }
                    }
                    bool keep_group = (cc_list.size() >= 2ULL) || any_blocker;
                    if (!keep_group && cc_list.size() == 1ULL) {
                        const auto& cc0 = cands[static_cast<std::size_t>(cc_list[0])];
                        if (var_to_tv[static_cast<std::size_t>(cc0.var)] < 0 ||
                            cc0.lock_var >= 0 || cc0.dist.size() > static_cast<std::size_t>(kMaxAcyclicDomain)) {
                            keep_group = true;
                        }
                    }
                    if (!keep_group) continue;

                    CapacityGroup cg;
                    cg.counters.reserve(cc_list.size());
                    for (int ci : cc_list) {
                        auto& cc = cands[static_cast<std::size_t>(ci)];
                        cg.counters.push_back(CounterItem{cc.var, cc.trigger_var,
                                                          cc.trigger_goal_val, cc.lock_var,
                                                          cc.lock_val, std::move(cc.dist)});
                    }
                    cg.supply.reserve(grp_sups.size());
                    for (std::size_t ugsi = 0; ugsi < grp_sups.size(); ++ugsi) {
                        const auto& sk = sup_keys[static_cast<std::size_t>(grp_sups[ugsi])];
                        SupplyUnit su;
                        su.var = sk.var;
                        su.val0 = sk.val0;
                        su.blk_off = static_cast<int>(cg.blockers.size());
                        for (const auto& mf : sup_blks[ugsi]) cg.blockers.push_back(mf);
                        su.blk_end = static_cast<int>(cg.blockers.size());
                        cg.supply.push_back(su);
                    }
                    total_cap_supply += cg.supply.size();
                    capacity_groups_.push_back(std::move(cg));
                }
            }
        }
    }

    if (tracked_vars_.empty() && capacity_groups_.empty()) {
        return;
    }

    num_tracked_vars_ = static_cast<int>(tracked_vars_.size());
    num_oneshots_ = static_cast<int>(oneshots_.size());
    num_ops_ = num_ops;
    var_relevant_.assign(static_cast<std::size_t>(num_vars), 0U);
    for (const auto& tv : tracked_vars_) {
        if (tv.var >= 0 && tv.var < num_vars) var_relevant_[static_cast<std::size_t>(tv.var)] = 1U;
    }
    for (const auto& os : oneshots_) {
        if (os.var >= 0 && os.var < num_vars) var_relevant_[static_cast<std::size_t>(os.var)] = 1U;
    }
    for (int ov : os_req_os_var_) {
        if (ov >= 0 && ov < num_vars) var_relevant_[static_cast<std::size_t>(ov)] = 1U;
    }
    if (trail_active_ && trail_gate_var_ >= 0 && trail_gate_var_ < num_vars) {
        var_relevant_[static_cast<std::size_t>(trail_gate_var_)] = 1U;
    }
    for (const auto& cg : capacity_groups_) {
        for (const auto& cnt : cg.counters) {
            if (cnt.var >= 0 && cnt.var < num_vars) {
                var_relevant_[static_cast<std::size_t>(cnt.var)] = 1U;
            }
            if (cnt.trigger_var >= 0 && cnt.trigger_var < num_vars) {
                var_relevant_[static_cast<std::size_t>(cnt.trigger_var)] = 1U;
            }
            if (cnt.lock_var >= 0 && cnt.lock_var < num_vars) {
                var_relevant_[static_cast<std::size_t>(cnt.lock_var)] = 1U;
            }
        }
        for (const auto& sb : cg.supply) {
            if (sb.var >= 0 && sb.var < num_vars) {
                var_relevant_[static_cast<std::size_t>(sb.var)] = 1U;
            }
        }
        for (const auto& bm : cg.blockers) {
            if (bm.var >= 0 && bm.var < num_vars) {
                var_relevant_[static_cast<std::size_t>(bm.var)] = 1U;
            }
        }
    }

    // Pre-allocate reusable zero-allocation per-state scratch buffers.
    cur_val_.assign(tracked_vars_.size(), 0U);
    oneshot_dead_.assign(oneshots_.size(), 0);
    var_alive_cnt_.assign(tracked_vars_.size(), 0);
    queue_.reserve(tracked_vars_.size());
    in_queue_.assign(tracked_vars_.size(), 0);
    if (enable_v24_ && !tracked_vars_.empty()) {
        oneshot_forced_.assign(oneshots_.size(), 0);
        oneshot_avail_.assign(oneshots_.size(), 0);
        var_forced_cnt_.assign(tracked_vars_.size(), 0);
        var_zero_frozen_.assign(tracked_vars_.size(), 0);
        forced_q_.reserve(tracked_vars_.size());
        in_forced_q_.assign(tracked_vars_.size(), 0);
        kill_os_q_.reserve(oneshots_.size());
        force_os_q_.reserve(oneshots_.size());
        if (enable_v25_) {
            const std::size_t undo_cap =
                std::min<std::size_t>(16384ULL, std::max<std::size_t>(1024ULL, oneshots_.size() * 4ULL));
            probe_zf_undo_.reserve(tracked_vars_.size());
            probe_alive_dec_.reserve(undo_cap);
            probe_forced_inc_.reserve(undo_cap);
        }
        if (enable_v26_ && nogoods_ != nullptr) {
            kill_reason_kind_.assign(oneshots_.size(), 0U);
            kill_reason_id_.assign(oneshots_.size(), -1);
            kill_order_.assign(oneshots_.size(), 0);
            force_reason_kind_.assign(oneshots_.size(), 0U);
            force_reason_id_.assign(oneshots_.size(), -1);
            force_order_.assign(oneshots_.size(), 0);
            tv_zf_order_.assign(tracked_vars_.size(), 0);
            tv_forced_order_.assign(tracked_vars_.size(), 0);
            tv_maxf_order_.assign(tracked_vars_.size(), 0);
        }
        if (enable_v27_ && !hall_tvs_.empty() && num_hall_rhs_ > 0) {
            hall_match_rhs_.assign(static_cast<std::size_t>(num_hall_rhs_), -1);
            hall_match_rhs_stamp_.assign(static_cast<std::size_t>(num_hall_rhs_), 0);
            hall_vis_rhs_.assign(static_cast<std::size_t>(num_hall_rhs_), 0);
        }
    }
    if (trail_active_) {
        trail_tn_vis_.assign(static_cast<std::size_t>(num_trail_nodes_), 0);
        trail_os_reach_.assign(oneshots_.size(), 0);
        trail_bfs_q_.reserve(static_cast<std::size_t>(num_trail_nodes_));
        trail_act_list_.reserve(static_cast<std::size_t>(num_trail_nodes_));
        trail_is_act_now_.assign(static_cast<std::size_t>(num_trail_nodes_), 0U);
        trail_cc_vis_.assign(static_cast<std::size_t>(num_trail_nodes_), 0);
    }

    active_ = true;
}

bool AcyclicOneShotDeadEndDetector::is_dead_end(const std::uint64_t* packed,
                                                bool full_up) const noexcept {
    return evaluate_state(packed, full_up, nullptr);
}

bool AcyclicOneShotDeadEndDetector::propagate_and_filter(
    const std::uint64_t* packed,
    std::vector<int>* candidate_ops,
    std::vector<int>* out_forced_ops) const noexcept {
    if (out_forced_ops != nullptr) out_forced_ops->clear();
    if (!active_ || packed == nullptr || is_unproductive()) return false;

    int stamp = 0;
    if (evaluate_state(packed, true, &stamp)) {
        return true;
    }
    if (candidate_ops == nullptr || stamp <= 0 || num_oneshots_ <= 0) {
        return false;
    }

    const std::size_t orig_size = candidate_ops->size();
    std::size_t write = 0;
    for (std::size_t i = 0; i < orig_size; ++i) {
        const int oi = (*candidate_ops)[i];
        if (oi < 0 || oi >= num_ops_) {
            (*candidate_ops)[write++] = oi;
            continue;
        }
        const std::size_t uoi = static_cast<std::size_t>(oi);
        if (!op_is_goal_dead_.empty() && op_is_goal_dead_[uoi] != 0U) {
            continue;
        }
        bool dead_op = false;
        if (!op_to_consumed_os_off_.empty()) {
            const int ob = op_to_consumed_os_off_[uoi];
            const int oe = op_to_consumed_os_off_[uoi + 1ULL];
            for (int k = ob; k < oe; ++k) {
                const int mi = op_to_consumed_os_dat_[static_cast<std::size_t>(k)];
                if (oneshot_dead_[static_cast<std::size_t>(mi)] == stamp) {
                    dead_op = true;
                    break;
                }
            }
        }
        if (dead_op) continue;
        (*candidate_ops)[write++] = oi;
    }
    candidate_ops->resize(write);

    // Populate out_forced_ops from the final surviving candidate_ops
    if (out_forced_ops != nullptr && !oneshot_forced_.empty() && !op_to_consumed_os_off_.empty()) {
        for (int oi : *candidate_ops) {
            if (oi < 0 || oi >= num_ops_) continue;
            const std::size_t uoi = static_cast<std::size_t>(oi);
            const int ob = op_to_consumed_os_off_[uoi];
            const int oe = op_to_consumed_os_off_[uoi + 1ULL];
            for (int k = ob; k < oe; ++k) {
                const int mi = op_to_consumed_os_dat_[static_cast<std::size_t>(k)];
                if (oneshot_forced_[static_cast<std::size_t>(mi)] == stamp) {
                    out_forced_ops->push_back(oi);
                    break;
                }
            }
        }
    }

    const bool removed_any = (candidate_ops->size() < orig_size);
    const bool found_forced = (out_forced_ops != nullptr && !out_forced_ops->empty());
    if (removed_any || found_forced) {
        ++filter_pruned_count_;
        if (enable_v24_) ++up_only_pruned_;
    }
    return false;
}

bool AcyclicOneShotDeadEndDetector::evaluate_state(const std::uint64_t* packed,
                                                   bool full_up,
                                                   int* out_stamp) const noexcept {
    if (!active_ || packed == nullptr || is_unproductive()) return false;
    ++eval_calls_;

    // Fast O(|counters| + |supply|) Monotone-Blocker Capacity Counting check (v0.24)
    if (enable_v24_ && !capacity_groups_.empty()) {
        for (const auto& cg : capacity_groups_) {
            int demand = 0;
            for (const auto& cnt : cg.counters) {
                if (cnt.trigger_var != cnt.var &&
                    fdr_.read_var_packed(packed, cnt.trigger_var) == cnt.trigger_goal_val) {
                    continue;
                }
                const int sv = fdr_.read_var_packed(packed, cnt.var);
                const std::uint16_t d = cnt.dist_to_target[static_cast<std::size_t>(sv)];
                if (d >= kInfCapDist) return true;
                int req = static_cast<int>(d);
                if (cnt.lock_var >= 0 && req > 0 &&
                    fdr_.read_var_packed(packed, cnt.lock_var) != cnt.lock_val) {
                    --req;
                }
                demand += req;
            }
            if (demand <= 0) continue;
            int supply = 0;
            for (const auto& sb : cg.supply) {
                if (fdr_.read_var_packed(packed, sb.var) != static_cast<int>(sb.val0)) continue;
                bool blocked = false;
                for (int bi = sb.blk_off; bi < sb.blk_end; ++bi) {
                    const auto& bm = cg.blockers[static_cast<std::size_t>(bi)];
                    if (fdr_.read_var_packed(packed, bm.var) != static_cast<int>(bm.val0)) {
                        blocked = true;
                        break;
                    }
                }
                if (!blocked) {
                    ++supply;
                    if (supply >= demand) break;
                }
            }
            if (demand > supply) return true;
        }
    }

    if (num_tracked_vars_ <= 0) return false;

    const bool up_throttled =
        (up_eval_calls_ >= 2048ULL && up_only_pruned_ == 0ULL) ||
        (up_eval_calls_ >= 8192ULL && up_only_pruned_ * 1000ULL < up_eval_calls_);
    const bool run_up = enable_v24_ && full_up && !up_throttled;

    if (eval_stamp_ >= std::numeric_limits<int>::max() - 4) {
        std::fill(oneshot_dead_.begin(), oneshot_dead_.end(), 0);
        std::fill(in_queue_.begin(), in_queue_.end(), 0);
        if (enable_v24_) {
            std::fill(oneshot_forced_.begin(), oneshot_forced_.end(), 0);
            std::fill(oneshot_avail_.begin(), oneshot_avail_.end(), 0);
            std::fill(var_zero_frozen_.begin(), var_zero_frozen_.end(), 0);
            std::fill(in_forced_q_.begin(), in_forced_q_.end(), 0);
        }
        eval_stamp_ = 1;
    } else {
        ++eval_stamp_;
    }
    const int stamp = eval_stamp_;
    if (out_stamp != nullptr) *out_stamp = stamp;

    const bool track_prov =
        enable_v26_ && enable_v24_ && nogoods_ != nullptr && !var_touch_os_.empty() &&
        kill_reason_kind_.size() == oneshots_.size() &&
        tv_zf_order_.size() == tracked_vars_.size();
    bool allow_clause_emit = track_prov;
    int prop_order = 0;

    enum class WorkKind : std::uint8_t {
        OsDead = 0,
        OsForced = 1,
        TvZeroFrozen = 2,
        TvNeedAlive = 3,
        TvMaxForced = 4,
        TvAliveLtNeed = 5,
        TvForcedGtMg = 6,
        TvForcedNoOther = 7
    };
    struct WorkItem {
        WorkKind kind;
        int id;
        int max_ord;
    };

    auto try_emit_conflict = [&](const WorkItem* init_items, int n_init,
                                 const DeadEndNogoodDB::ExternalLit* extra_lit = nullptr) noexcept {
        if (!allow_clause_emit || nogoods_ == nullptr) return;
        constexpr int kMaxVisit = 24;
        constexpr int kMaxClauseLits = 12;

        WorkItem stk[kMaxVisit];
        int sp = 0;
        std::uint8_t vis_kind[kMaxVisit];
        int vis_id[kMaxVisit];
        int n_vis = 0;

        DeadEndNogoodDB::ExternalLit lits[kMaxClauseLits];
        int n_lits = 0;
        bool aborted = false;

        auto add_lit = [&](int var, int val, bool is_eq) noexcept -> bool {
            for (int i = 0; i < n_lits; ++i) {
                if (lits[i].var == var && lits[i].val == val && lits[i].is_eq == is_eq) {
                    return true;
                }
            }
            if (n_lits >= kMaxClauseLits) {
                aborted = true;
                return false;
            }
            lits[n_lits++] = DeadEndNogoodDB::ExternalLit{var, val, is_eq};
            return true;
        };

        auto push_work = [&](WorkKind k, int id, int max_ord) noexcept -> bool {
            for (int i = 0; i < n_vis; ++i) {
                if (vis_kind[i] == static_cast<std::uint8_t>(k) && vis_id[i] == id) {
                    return true;
                }
            }
            if (n_vis >= kMaxVisit || sp >= kMaxVisit) {
                aborted = true;
                return false;
            }
            vis_kind[n_vis] = static_cast<std::uint8_t>(k);
            vis_id[n_vis] = id;
            ++n_vis;
            stk[sp++] = WorkItem{k, id, max_ord};
            return true;
        };

        if (extra_lit != nullptr) {
            if (!add_lit(extra_lit->var, extra_lit->val, extra_lit->is_eq)) return;
        }
        for (int i = 0; i < n_init; ++i) {
            if (!push_work(init_items[i].kind, init_items[i].id, init_items[i].max_ord)) return;
        }

        while (sp > 0 && !aborted) {
            const WorkItem it = stk[--sp];
            switch (it.kind) {
                case WorkKind::OsDead: {
                    const std::size_t umi = static_cast<std::size_t>(it.id);
                    if (oneshot_dead_[umi] != stamp || kill_order_[umi] >= it.max_ord) {
                        aborted = true;
                        break;
                    }
                    const KillKind kk = static_cast<KillKind>(kill_reason_kind_[umi]);
                    const int kid = kill_reason_id_[umi];
                    const int ord = kill_order_[umi];
                    const auto& os = oneshots_[umi];
                    switch (kk) {
                        case KillKind::InitConsumed:
                            add_lit(os.var, static_cast<int>(os.val0), false);
                            break;
                        case KillKind::InitReqTv: {
                            const std::size_t utv = static_cast<std::size_t>(kid);
                            add_lit(tracked_vars_[utv].var, static_cast<int>(cur_val_[utv]), true);
                            break;
                        }
                        case KillKind::InitReqOs:
                            add_lit(os_req_os_var_[static_cast<std::size_t>(kid)],
                                    static_cast<int>(os_req_os_val0_[static_cast<std::size_t>(kid)]),
                                    false);
                            break;
                        case KillKind::TvZeroFrozen:
                            push_work(WorkKind::TvZeroFrozen, kid, ord);
                            break;
                        case KillKind::TvMaxForced:
                            push_work(WorkKind::TvMaxForced, kid, ord);
                            break;
                        case KillKind::DepCons: {
                            const auto& os_dep = oneshots_[static_cast<std::size_t>(kid)];
                            if (add_lit(os_dep.var, static_cast<int>(os_dep.used_val), false)) {
                                push_work(WorkKind::OsDead, kid, ord);
                            }
                            break;
                        }
                        case KillKind::StarSibForced:
                            push_work(WorkKind::OsForced, kid, ord);
                            break;
                        default:
                            aborted = true;
                            break;
                    }
                    break;
                }
                case WorkKind::OsForced: {
                    const std::size_t umi = static_cast<std::size_t>(it.id);
                    if (oneshot_forced_[umi] != stamp || force_order_[umi] >= it.max_ord) {
                        aborted = true;
                        break;
                    }
                    const ForceKind fk = static_cast<ForceKind>(force_reason_kind_[umi]);
                    const int fid = force_reason_id_[umi];
                    const int ord = force_order_[umi];
                    const auto& os = oneshots_[umi];
                    if (fk == ForceKind::TvNeedAlive) {
                        push_work(WorkKind::TvNeedAlive, fid, ord);
                    } else if (fk == ForceKind::ReqCons) {
                        if (add_lit(os.var, static_cast<int>(os.used_val), false)) {
                            push_work(WorkKind::OsForced, fid, ord);
                        }
                    } else {
                        aborted = true;
                    }
                    break;
                }
                case WorkKind::TvZeroFrozen: {
                    const std::size_t utv = static_cast<std::size_t>(it.id);
                    const auto& tv = tracked_vars_[utv];
                    const std::size_t sv = cur_val_[utv];
                    if ((var_zero_frozen_[utv] != stamp && in_queue_[utv] != stamp) ||
                        tv.dist_to_goal[sv] != 0) {
                        aborted = true;
                        break;
                    }
                    if (!add_lit(tv.var, static_cast<int>(sv), true)) break;
                    const std::uint8_t mod = tv.min_other_goal_dist[sv];
                    if (mod >= kInfStep) break;
                    const int ord = std::min(it.max_ord, tv_zf_order_[utv]);
                    const std::uint16_t reach = tv.can_reach[sv];
                    int total_touch = 0;
                    int dead_cnt = 0;
                    for (int ti = tv.touch_off; ti < tv.touch_end && !aborted; ++ti) {
                        if ((reach & var_touch_pre_mask_[static_cast<std::size_t>(ti)]) == 0U) {
                            continue;
                        }
                        ++total_touch;
                        const int mk = var_touch_os_[static_cast<std::size_t>(ti)];
                        const std::size_t umk = static_cast<std::size_t>(mk);
                        if (oneshot_dead_[umk] == stamp && kill_order_[umk] < ord) {
                            ++dead_cnt;
                            push_work(WorkKind::OsDead, mk, ord);
                        }
                    }
                    if (!aborted && (total_touch - dead_cnt) >= static_cast<int>(mod)) {
                        aborted = true;
                    }
                    break;
                }
                case WorkKind::TvNeedAlive:
                case WorkKind::TvAliveLtNeed: {
                    const std::size_t utv = static_cast<std::size_t>(it.id);
                    const auto& tv = tracked_vars_[utv];
                    const std::size_t sv = cur_val_[utv];
                    if (!add_lit(tv.var, static_cast<int>(sv), true)) break;
                    const int ord = (it.kind == WorkKind::TvNeedAlive)
                                        ? std::min(it.max_ord, tv_forced_order_[utv])
                                        : it.max_ord;
                    const int dg = static_cast<int>(tv.dist_to_goal[sv]);
                    int need = 0;
                    if (dg > 0) {
                        need = dg;
                    } else {
                        const std::uint8_t mod = tv.min_other_goal_dist[sv];
                        if (mod >= kInfStep) {
                            aborted = true;
                            break;
                        }
                        need = static_cast<int>(mod);
                        int witness_mj = -1;
                        for (int ii = tv.inc_off; ii < tv.inc_end; ++ii) {
                            const int mj = var_inc_os_[static_cast<std::size_t>(ii)];
                            const std::size_t umj = static_cast<std::size_t>(mj);
                            if (oneshot_forced_[umj] == stamp && force_order_[umj] < ord) {
                                witness_mj = mj;
                                break;
                            }
                        }
                        if (witness_mj < 0) {
                            aborted = true;
                            break;
                        }
                        if (!push_work(WorkKind::OsForced, witness_mj, ord)) break;
                    }
                    const std::uint16_t reach = tv.can_reach[sv];
                    int total_touch = 0;
                    int dead_cnt = 0;
                    for (int ti = tv.touch_off; ti < tv.touch_end && !aborted; ++ti) {
                        if ((reach & var_touch_pre_mask_[static_cast<std::size_t>(ti)]) == 0U) {
                            continue;
                        }
                        ++total_touch;
                        const int mk = var_touch_os_[static_cast<std::size_t>(ti)];
                        const std::size_t umk = static_cast<std::size_t>(mk);
                        if (oneshot_dead_[umk] == stamp && kill_order_[umk] < ord) {
                            ++dead_cnt;
                            push_work(WorkKind::OsDead, mk, ord);
                        }
                    }
                    const int alive_est = total_touch - dead_cnt;
                    if (!aborted) {
                        if (it.kind == WorkKind::TvNeedAlive && alive_est > need) aborted = true;
                        if (it.kind == WorkKind::TvAliveLtNeed && alive_est >= need) aborted = true;
                    }
                    break;
                }
                case WorkKind::TvMaxForced:
                case WorkKind::TvForcedGtMg: {
                    const std::size_t utv = static_cast<std::size_t>(it.id);
                    const auto& tv = tracked_vars_[utv];
                    const std::size_t sv = cur_val_[utv];
                    if (!tv.single_os_per_op) {
                        aborted = true;
                        break;
                    }
                    if (!add_lit(tv.var, static_cast<int>(sv), true)) break;
                    const int mg = static_cast<int>(tv.max_goal_dist[sv]);
                    const int ord = (it.kind == WorkKind::TvMaxForced)
                                        ? std::min(it.max_ord, tv_maxf_order_[utv])
                                        : it.max_ord;
                    int forced_cnt_chk = 0;
                    for (int ii = tv.inc_off; ii < tv.inc_end && !aborted; ++ii) {
                        const int mj = var_inc_os_[static_cast<std::size_t>(ii)];
                        const std::size_t umj = static_cast<std::size_t>(mj);
                        if (oneshot_forced_[umj] == stamp && force_order_[umj] < ord) {
                            ++forced_cnt_chk;
                            push_work(WorkKind::OsForced, mj, ord);
                        }
                    }
                    if (!aborted) {
                        if (it.kind == WorkKind::TvMaxForced && forced_cnt_chk < mg) aborted = true;
                        if (it.kind == WorkKind::TvForcedGtMg && forced_cnt_chk <= mg) aborted = true;
                    }
                    break;
                }
                case WorkKind::TvForcedNoOther: {
                    const std::size_t utv = static_cast<std::size_t>(it.id);
                    const auto& tv = tracked_vars_[utv];
                    const std::size_t sv = cur_val_[utv];
                    if (tv.dist_to_goal[sv] != 0 || tv.min_other_goal_dist[sv] < kInfStep) {
                        aborted = true;
                        break;
                    }
                    if (!add_lit(tv.var, static_cast<int>(sv), true)) break;
                    int witness_mj = -1;
                    for (int ii = tv.inc_off; ii < tv.inc_end; ++ii) {
                        const int mj = var_inc_os_[static_cast<std::size_t>(ii)];
                        const std::size_t umj = static_cast<std::size_t>(mj);
                        if (oneshot_forced_[umj] == stamp && force_order_[umj] < it.max_ord) {
                            witness_mj = mj;
                            break;
                        }
                    }
                    if (witness_mj < 0) {
                        aborted = true;
                    } else {
                        push_work(WorkKind::OsForced, witness_mj, it.max_ord);
                    }
                    break;
                }
            }
        }

        if (aborted || n_lits <= 0) return;

        // Final soundness guard: verify EVERY emitted literal actually holds in `packed`!
        for (int i = 0; i < n_lits; ++i) {
            const int cur_v = fdr_.read_var_packed(packed, lits[i].var);
            const bool holds = lits[i].is_eq ? (cur_v == lits[i].val) : (cur_v != lits[i].val);
            if (!holds) return;
        }
        try {
            std::vector<DeadEndNogoodDB::ExternalLit> clause(lits, lits + n_lits);
            nogoods_->add_external_clause(clause);
        } catch (...) {
        }
    };

    // Step 1: Read current values of all tracked acyclic vars; immediate dead end if goal unreachable.
    for (int tv_idx = 0; tv_idx < num_tracked_vars_; ++tv_idx) {
        const std::size_t utv = static_cast<std::size_t>(tv_idx);
        const auto& tv = tracked_vars_[utv];
        const int sv = fdr_.read_var_packed(packed, tv.var);
        if (tv.dist_to_goal[static_cast<std::size_t>(sv)] >= kInfStep) {
            if (enable_v26_ && nogoods_ != nullptr) {
                try {
                    std::vector<DeadEndNogoodDB::ExternalLit> unit{
                        DeadEndNogoodDB::ExternalLit{tv.var, sv, true}};
                    nogoods_->add_external_clause(unit);
                } catch (...) {
                }
            }
            return true;
        }
        cur_val_[utv] = static_cast<std::uint8_t>(sv);
        var_alive_cnt_[utv] = 0;
        if (run_up) var_forced_cnt_[utv] = 0;
    }

    // Step 2 & 3: Identify dead one-shots (consumed or unreachable required preconditions) and
    //             accumulate initial var_alive_cnt for every tracked acyclic variable.
    const bool track_avail = run_up && !os_dep_cons_os_.empty();
    for (int mi = 0; mi < num_oneshots_; ++mi) {
        const std::size_t umi = static_cast<std::size_t>(mi);
        const auto& os = oneshots_[umi];
        const int cur = fdr_.read_var_packed(packed, os.var);
        if (track_avail && cur != static_cast<int>(os.used_val)) {
            oneshot_avail_[umi] = stamp;
        }
        if (cur != static_cast<int>(os.val0)) {
            oneshot_dead_[umi] = stamp;
            if (track_prov) {
                kill_reason_kind_[umi] = static_cast<std::uint8_t>(KillKind::InitConsumed);
                kill_reason_id_[umi] = -1;
                kill_order_[umi] = ++prop_order;
            }
            continue;
        }
        bool dead = false;
        KillKind dk = KillKind::None;
        int did = -1;
        for (int ri = os.req_off; ri < os.req_end; ++ri) {
            const int utv_i = os_req_tv_[static_cast<std::size_t>(ri)];
            const std::size_t utv = static_cast<std::size_t>(utv_i);
            const std::uint16_t reach = tracked_vars_[utv].can_reach[cur_val_[utv]];
            if ((reach & os_req_mask_[static_cast<std::size_t>(ri)]) == 0U) {
                dead = true;
                dk = KillKind::InitReqTv;
                did = utv_i;
                break;
            }
        }
        if (!dead) {
            for (int ri = os.req_os_off; ri < os.req_os_end; ++ri) {
                if (fdr_.read_var_packed(packed, os_req_os_var_[static_cast<std::size_t>(ri)]) !=
                    static_cast<int>(os_req_os_val0_[static_cast<std::size_t>(ri)])) {
                    dead = true;
                    dk = KillKind::InitReqOs;
                    did = ri;
                    break;
                }
            }
        }
        if (dead) {
            oneshot_dead_[umi] = stamp;
            if (track_prov) {
                kill_reason_kind_[umi] = static_cast<std::uint8_t>(dk);
                kill_reason_id_[umi] = did;
                kill_order_[umi] = ++prop_order;
            }
            continue;
        }
        for (int ti = os.touch_off; ti < os.touch_end; ++ti) {
            const int tv_idx = os_touch_tv_[static_cast<std::size_t>(ti)];
            const std::size_t utv = static_cast<std::size_t>(tv_idx);
            const std::uint16_t reach = tracked_vars_[utv].can_reach[cur_val_[utv]];
            if ((reach & os_touch_pre_mask_[static_cast<std::size_t>(ti)]) != 0U) {
                ++var_alive_cnt_[utv];
            }
        }
    }

    // Fast Tier-1 0-propagation dead-end check (runs always; returns immediately when !run_up).
    queue_.clear();
    for (int tv_idx = 0; tv_idx < num_tracked_vars_; ++tv_idx) {
        const std::size_t utv = static_cast<std::size_t>(tv_idx);
        const auto& tv = tracked_vars_[utv];
        const std::size_t sv = cur_val_[utv];
        const int dg = static_cast<int>(tv.dist_to_goal[sv]);
        if (dg > 0) {
            if (var_alive_cnt_[utv] < dg) {
                if (allow_clause_emit) {
                    const WorkItem wi{WorkKind::TvAliveLtNeed, tv_idx, ++prop_order};
                    try_emit_conflict(&wi, 1);
                }
                return true;
            }
        } else {
            const std::uint8_t mod = tv.min_other_goal_dist[sv];
            if (mod >= kInfStep || var_alive_cnt_[utv] < static_cast<int>(mod)) {
                in_queue_[utv] = stamp;
                if (track_prov) tv_zf_order_[utv] = ++prop_order;
                queue_.push_back(tv_idx);
            }
        }
    }

    for (std::size_t qi = 0; qi < queue_.size(); ++qi) {
        const int tv_idx = queue_[qi];
        const auto& tv = tracked_vars_[static_cast<std::size_t>(tv_idx)];
        for (int ii = tv.inc_off; ii < tv.inc_end; ++ii) {
            const int mi = var_inc_os_[static_cast<std::size_t>(ii)];
            const std::size_t umi = static_cast<std::size_t>(mi);
            if (oneshot_dead_[umi] == stamp) continue;
            oneshot_dead_[umi] = stamp;
            if (track_prov) {
                kill_reason_kind_[umi] = static_cast<std::uint8_t>(KillKind::TvZeroFrozen);
                kill_reason_id_[umi] = tv_idx;
                kill_order_[umi] = ++prop_order;
            }

            const auto& os = oneshots_[umi];
            for (int ti = os.touch_off; ti < os.touch_end; ++ti) {
                const int tv2 = os_touch_tv_[static_cast<std::size_t>(ti)];
                const std::size_t utv2 = static_cast<std::size_t>(tv2);
                const std::uint16_t reach2 = tracked_vars_[utv2].can_reach[cur_val_[utv2]];
                if ((reach2 & os_touch_pre_mask_[static_cast<std::size_t>(ti)]) == 0U) continue;
                --var_alive_cnt_[utv2];
                if (tv2 == tv_idx) continue;

                const auto& t2 = tracked_vars_[utv2];
                const std::size_t sv2 = cur_val_[utv2];
                const int dg2 = static_cast<int>(t2.dist_to_goal[sv2]);
                if (dg2 > 0) {
                    if (var_alive_cnt_[utv2] < dg2) {
                        if (allow_clause_emit) {
                            const WorkItem wi{WorkKind::TvAliveLtNeed, tv2, ++prop_order};
                            try_emit_conflict(&wi, 1);
                        }
                        return true;
                    }
                } else {
                    const std::uint8_t mod2 = t2.min_other_goal_dist[sv2];
                    if ((mod2 >= kInfStep || var_alive_cnt_[utv2] < static_cast<int>(mod2)) &&
                        in_queue_[utv2] != stamp) {
                        in_queue_[utv2] = stamp;
                        if (track_prov) tv_zf_order_[utv2] = ++prop_order;
                        queue_.push_back(tv2);
                    }
                }
            }
        }
    }

    // v0.25 Trail / Frontier Component Reachability & Odd-Active Parity helpers
    const bool seed_done =
        enable_v25_ && trail_active_ &&
        (trail_gate_var_ < 0 ||
         fdr_.read_var_packed(packed, trail_gate_var_) != static_cast<int>(trail_gate_val0_));

    auto next_trail_stamp = [&]() noexcept -> int {
        if (trail_stamp_ >= std::numeric_limits<int>::max() - 8) {
            std::fill(trail_tn_vis_.begin(), trail_tn_vis_.end(), 0);
            std::fill(trail_os_reach_.begin(), trail_os_reach_.end(), 0);
            std::fill(trail_cc_vis_.begin(), trail_cc_vis_.end(), 0);
            trail_stamp_ = 1;
        } else {
            ++trail_stamp_;
        }
        return trail_stamp_;
    };

    auto run_trail_reach = [&](auto&& on_kill_os, bool& killed_any) noexcept -> bool {
        const int tstamp = next_trail_stamp();
        trail_bfs_q_.clear();
        trail_act_list_.clear();
        for (int tn = 0; tn < num_trail_nodes_; ++tn) {
            const std::size_t utn = static_cast<std::size_t>(tn);
            const int ti = trail_node_tv_[utn];
            const std::uint16_t bit =
                static_cast<std::uint16_t>(1U << static_cast<unsigned>(cur_val_[static_cast<std::size_t>(ti)]));
            if ((bit & trail_active_mask_[utn]) != 0U) {
                trail_is_act_now_[utn] = 1U;
                trail_act_list_.push_back(tn);
                trail_tn_vis_[utn] = tstamp;
                trail_bfs_q_.push_back(tn);
            } else {
                trail_is_act_now_[utn] = 0U;
            }
        }
        if (trail_parity_ok_ && (trail_act_list_.size() & 1ULL) != 0ULL) {
            return true;
        }
        for (std::size_t qi = 0; qi < trail_bfs_q_.size(); ++qi) {
            const int tn = trail_bfs_q_[qi];
            const int eb = trail_tn_to_os_off_[static_cast<std::size_t>(tn)];
            const int ee = trail_tn_to_os_off_[static_cast<std::size_t>(tn + 1)];
            for (int ei = eb; ei < ee; ++ei) {
                const int mi = trail_tn_to_os_dat_[static_cast<std::size_t>(ei)];
                const std::size_t umi = static_cast<std::size_t>(mi);
                if (oneshot_dead_[umi] == stamp || trail_os_reach_[umi] == tstamp) continue;
                trail_os_reach_[umi] = tstamp;
                const int ab = trail_os_act_off_[umi];
                const int ae = trail_os_act_off_[umi + 1ULL];
                for (int ai = ab; ai < ae; ++ai) {
                    const int tn2 = trail_os_act_dat_[static_cast<std::size_t>(ai)];
                    const std::size_t utn2 = static_cast<std::size_t>(tn2);
                    if (trail_tn_vis_[utn2] == tstamp) continue;
                    const int ti2 = trail_node_tv_[utn2];
                    const std::size_t uti2 = static_cast<std::size_t>(ti2);
                    const std::uint16_t reach2 = tracked_vars_[uti2].can_reach[cur_val_[uti2]];
                    if ((reach2 & trail_active_mask_[utn2]) != 0U) {
                        trail_tn_vis_[utn2] = tstamp;
                        trail_bfs_q_.push_back(tn2);
                    }
                }
            }
        }
        for (int mi = 0; mi < num_oneshots_; ++mi) {
            const std::size_t umi = static_cast<std::size_t>(mi);
            if (!os_is_trail_edge_[umi] || oneshot_dead_[umi] == stamp ||
                trail_os_reach_[umi] == tstamp) {
                continue;
            }
            killed_any = true;
            if (on_kill_os(mi)) return true;
        }
        return false;
    };

    auto check_trail_parity_cc = [&]() noexcept -> bool {
        if (!trail_parity_ok_ || trail_act_list_.empty()) return false;
        const std::size_t total_act = trail_act_list_.size();
        if ((total_act & 1ULL) != 0ULL) return true;
        const int cc_stamp = next_trail_stamp();
        std::size_t seen_act = 0;
        for (int start_tn : trail_act_list_) {
            const std::size_t ust = static_cast<std::size_t>(start_tn);
            if (trail_cc_vis_[ust] == cc_stamp) continue;
            trail_bfs_q_.clear();
            trail_cc_vis_[ust] = cc_stamp;
            trail_bfs_q_.push_back(start_tn);
            int comp_act = 0;
            for (std::size_t qi = 0; qi < trail_bfs_q_.size(); ++qi) {
                const int u = trail_bfs_q_[qi];
                const std::size_t uu = static_cast<std::size_t>(u);
                if (trail_is_act_now_[uu]) ++comp_act;
                const int eb = trail_cc_off_[uu];
                const int ee = trail_cc_off_[uu + 1ULL];
                for (int ei = eb; ei < ee; ++ei) {
                    const int mi = trail_cc_os_[static_cast<std::size_t>(ei)];
                    if (oneshot_dead_[static_cast<std::size_t>(mi)] == stamp) continue;
                    const int v = trail_cc_nbr_[static_cast<std::size_t>(ei)];
                    const std::size_t uv = static_cast<std::size_t>(v);
                    if (trail_cc_vis_[uv] != cc_stamp) {
                        trail_cc_vis_[uv] = cc_stamp;
                        trail_bfs_q_.push_back(v);
                    }
                }
            }
            if ((comp_act & 1) != 0) return true;
            seen_act += static_cast<std::size_t>(comp_act);
            if (seen_act >= total_act) break;
        }
        return false;
    };

    if (!run_up) {
        if (seed_done) {
            bool killed_any = false;
            auto fast_kill = [&](int mi) noexcept -> bool {
                const std::size_t umi = static_cast<std::size_t>(mi);
                oneshot_dead_[umi] = stamp;
                const auto& os = oneshots_[umi];
                for (int ti = os.touch_off; ti < os.touch_end; ++ti) {
                    const int tv2 = os_touch_tv_[static_cast<std::size_t>(ti)];
                    const std::size_t utv2 = static_cast<std::size_t>(tv2);
                    const std::uint16_t reach2 = tracked_vars_[utv2].can_reach[cur_val_[utv2]];
                    if ((reach2 & os_touch_pre_mask_[static_cast<std::size_t>(ti)]) == 0U) {
                        continue;
                    }
                    --var_alive_cnt_[utv2];
                    const int dg2 = static_cast<int>(tracked_vars_[utv2].dist_to_goal[cur_val_[utv2]]);
                    if (dg2 > 0 && var_alive_cnt_[utv2] < dg2) return true;
                }
                return false;
            };
            if (run_trail_reach(fast_kill, killed_any)) return true;
            if (check_trail_parity_cc()) return true;
        }
        return false;
    }

    // Step 4 (v0.24): Bidirectional Unit Propagation (FORCED + DEAD Dual-Worklist Fixpoint).
    ++up_eval_calls_;
    auto up_dead = [&]() noexcept -> bool {
        ++up_only_pruned_;
        return true;
    };

    forced_q_.clear();
    kill_os_q_.clear();
    force_os_q_.clear();

    auto kill_oneshot = [&](int mi, KillKind kk, int kid) noexcept -> bool {
        const std::size_t umi = static_cast<std::size_t>(mi);
        if (oneshot_dead_[umi] == stamp) return false;
        if (oneshot_forced_[umi] == stamp) {
            // Contradiction: forced one-shot killed
            if (allow_clause_emit && kk != KillKind::NonLocal && kk != KillKind::None) {
                const int ord = ++prop_order;
                WorkItem items[2];
                int n_it = 0;
                items[n_it++] = WorkItem{WorkKind::OsForced, mi, ord};
                DeadEndNogoodDB::ExternalLit extra_lit{};
                const DeadEndNogoodDB::ExternalLit* extra_ptr = nullptr;
                bool ok_reason = true;
                if (kk == KillKind::TvZeroFrozen) {
                    items[n_it++] = WorkItem{WorkKind::TvZeroFrozen, kid, ord};
                } else if (kk == KillKind::TvMaxForced) {
                    items[n_it++] = WorkItem{WorkKind::TvMaxForced, kid, ord};
                } else if (kk == KillKind::DepCons) {
                    const auto& os_dep = oneshots_[static_cast<std::size_t>(kid)];
                    extra_lit = DeadEndNogoodDB::ExternalLit{
                        os_dep.var, static_cast<int>(os_dep.used_val), false};
                    extra_ptr = &extra_lit;
                    items[n_it++] = WorkItem{WorkKind::OsDead, kid, ord};
                } else if (kk == KillKind::StarSibForced) {
                    items[n_it++] = WorkItem{WorkKind::OsForced, kid, ord};
                } else {
                    ok_reason = false;
                }
                if (ok_reason) try_emit_conflict(items, n_it, extra_ptr);
            }
            return true;
        }
        oneshot_dead_[umi] = stamp;
        if (allow_clause_emit) {
            kill_reason_kind_[umi] = static_cast<std::uint8_t>(kk);
            kill_reason_id_[umi] = kid;
            kill_order_[umi] = ++prop_order;
        }
        kill_os_q_.push_back(mi);
        return false;
    };

    auto force_oneshot = [&](int mi, ForceKind fk, int fid) noexcept -> bool {
        const std::size_t umi = static_cast<std::size_t>(mi);
        if (oneshot_dead_[umi] == stamp) {
            // Contradiction: dead one-shot forced
            if (allow_clause_emit && fk != ForceKind::NonLocal && fk != ForceKind::None) {
                const int ord = ++prop_order;
                WorkItem items[2];
                int n_it = 0;
                items[n_it++] = WorkItem{WorkKind::OsDead, mi, ord};
                DeadEndNogoodDB::ExternalLit extra_lit{};
                const DeadEndNogoodDB::ExternalLit* extra_ptr = nullptr;
                bool ok_reason = true;
                if (fk == ForceKind::TvNeedAlive) {
                    items[n_it++] = WorkItem{WorkKind::TvNeedAlive, fid, ord};
                } else if (fk == ForceKind::ReqCons) {
                    const auto& os_cur = oneshots_[umi];
                    extra_lit = DeadEndNogoodDB::ExternalLit{
                        os_cur.var, static_cast<int>(os_cur.used_val), false};
                    extra_ptr = &extra_lit;
                    items[n_it++] = WorkItem{WorkKind::OsForced, fid, ord};
                } else {
                    ok_reason = false;
                }
                if (ok_reason) try_emit_conflict(items, n_it, extra_ptr);
            }
            return true;
        }
        if (oneshot_forced_[umi] == stamp) return false;
        oneshot_forced_[umi] = stamp;
        if (allow_clause_emit) {
            force_reason_kind_[umi] = static_cast<std::uint8_t>(fk);
            force_reason_id_[umi] = fid;
            force_order_[umi] = ++prop_order;
        }
        force_os_q_.push_back(mi);
        return false;
    };

    auto kill_nonlocal = [&](int mi) noexcept -> bool {
        return kill_oneshot(mi, KillKind::NonLocal, -1);
    };

    auto check_tv = [&](int tv_idx, bool record_undo) noexcept -> bool {
        const std::size_t utv = static_cast<std::size_t>(tv_idx);
        const auto& tv = tracked_vars_[utv];
        const std::size_t sv = cur_val_[utv];
        const int dg = static_cast<int>(tv.dist_to_goal[sv]);
        const int alive = var_alive_cnt_[utv];
        const int forced = var_forced_cnt_[utv];
        const int mg = static_cast<int>(tv.max_goal_dist[sv]);

        if (tv.single_os_per_op && forced > mg) {
            if (allow_clause_emit && !record_undo) {
                const WorkItem wi{WorkKind::TvForcedGtMg, tv_idx, ++prop_order};
                try_emit_conflict(&wi, 1);
            }
            return true;
        }

        int need = 0;
        if (dg > 0) {
            need = dg;
        } else if (forced > 0) {
            const std::uint8_t mod = tv.min_other_goal_dist[sv];
            if (mod >= kInfStep) {
                if (allow_clause_emit && !record_undo) {
                    const WorkItem wi{WorkKind::TvForcedNoOther, tv_idx, ++prop_order};
                    try_emit_conflict(&wi, 1);
                }
                return true;
            }
            need = static_cast<int>(mod);
        }

        if (need > 0) {
            if (alive < need) {
                if (allow_clause_emit && !record_undo) {
                    const WorkItem wi{WorkKind::TvAliveLtNeed, tv_idx, ++prop_order};
                    try_emit_conflict(&wi, 1);
                }
                return true;
            }
            if (alive == need && in_forced_q_[utv] != stamp) {
                in_forced_q_[utv] = stamp;
                if (allow_clause_emit && !record_undo) tv_forced_order_[utv] = ++prop_order;
                forced_q_.push_back(tv_idx);
            }
        } else {
            const std::uint8_t mod = tv.min_other_goal_dist[sv];
            if ((mod >= kInfStep || alive < static_cast<int>(mod)) &&
                var_zero_frozen_[utv] != stamp) {
                var_zero_frozen_[utv] = stamp;
                if (allow_clause_emit && !record_undo) tv_zf_order_[utv] = ++prop_order;
                if (record_undo) probe_zf_undo_.push_back(tv_idx);
                if (in_queue_[utv] != stamp) {
                    in_queue_[utv] = stamp;
                    queue_.push_back(tv_idx);
                }
            }
        }

        if (tv.single_os_per_op && forced == mg && in_queue_[utv] != stamp) {
            in_queue_[utv] = stamp;
            if (allow_clause_emit && !record_undo) tv_maxf_order_[utv] = ++prop_order;
            queue_.push_back(tv_idx);
        }
        return false;
    };

    // Carry forward zero-frozen vars from fast 0-prop (propagate req_by kills and clear queue_)
    if (!queue_.empty()) {
        const bool has_req_by = !tv_req_by_os_.empty();
        for (int tv_idx : queue_) {
            const std::size_t utv = static_cast<std::size_t>(tv_idx);
            var_zero_frozen_[utv] = stamp;
            if (has_req_by) {
                const auto& tv = tracked_vars_[utv];
                const std::uint16_t cur_bit =
                    static_cast<std::uint16_t>(1U << static_cast<unsigned>(cur_val_[utv]));
                for (int ri = tv.req_by_off; ri < tv.req_by_end; ++ri) {
                    if ((cur_bit & tv_req_by_mask_[static_cast<std::size_t>(ri)]) == 0U) {
                        if (kill_oneshot(tv_req_by_os_[static_cast<std::size_t>(ri)],
                                         KillKind::TvZeroFrozen, tv_idx)) {
                            return up_dead();
                        }
                    }
                }
            }
        }
        queue_.clear();
    }

    // Seed initial variable triggers
    for (int tv_idx = 0; tv_idx < num_tracked_vars_; ++tv_idx) {
        if (check_tv(tv_idx, false)) return up_dead();
    }

    // Propagate Step-2/0-prop-dead unconsumed one-shots to any dependents requiring them consumed
    if (!os_dep_cons_os_.empty()) {
        for (int mi = 0; mi < num_oneshots_; ++mi) {
            const std::size_t umi = static_cast<std::size_t>(mi);
            if (oneshot_avail_[umi] == stamp && oneshot_dead_[umi] == stamp) {
                const auto& os = oneshots_[umi];
                for (int di = os.dep_cons_off; di < os.dep_cons_end; ++di) {
                    if (kill_oneshot(os_dep_cons_os_[static_cast<std::size_t>(di)],
                                     KillKind::DepCons, mi)) {
                        return up_dead();
                    }
                }
            }
        }
    }

    // v0.25: Run Trail BFS + Odd-Active CC Parity BEFORE bidirectional UP
    if (seed_done) {
        bool killed_any = false;
        if (run_trail_reach(kill_nonlocal, killed_any)) return up_dead();
        if (check_trail_parity_cc()) return up_dead();
    } else if (trail_active_) {
        trail_act_list_.clear();
    }

    auto drain_up = [&](std::size_t& kq_i, std::size_t& fq_i, std::size_t& frz_i,
                        std::size_t& frc_i, bool record_undo, int max_steps,
                        bool* out_aborted = nullptr) noexcept -> bool {
        if (out_aborted != nullptr) *out_aborted = false;
        int steps = 0;
        while (kq_i < kill_os_q_.size() || fq_i < force_os_q_.size() ||
               frz_i < queue_.size() || frc_i < forced_q_.size()) {
            if (max_steps >= 0 && steps >= max_steps) {
                if (out_aborted != nullptr) *out_aborted = true;
                return false;
            }
            ++steps;

            // 1. Drain newly killed one-shots
            while (kq_i < kill_os_q_.size()) {
                const int mi = kill_os_q_[kq_i++];
                const std::size_t umi = static_cast<std::size_t>(mi);
                const auto& os = oneshots_[umi];
                for (int ti = os.touch_off; ti < os.touch_end; ++ti) {
                    const int tv2 = os_touch_tv_[static_cast<std::size_t>(ti)];
                    const std::size_t utv2 = static_cast<std::size_t>(tv2);
                    const std::uint16_t reach2 = tracked_vars_[utv2].can_reach[cur_val_[utv2]];
                    if ((reach2 & os_touch_pre_mask_[static_cast<std::size_t>(ti)]) == 0U) {
                        continue;
                    }
                    if (record_undo) {
                        if (probe_alive_dec_.size() >= probe_alive_dec_.capacity()) {
                            if (out_aborted != nullptr) *out_aborted = true;
                            return false;
                        }
                        probe_alive_dec_.push_back(tv2);
                    }
                    --var_alive_cnt_[utv2];
                    if (check_tv(tv2, record_undo)) return true;
                }
                if (!os_dep_cons_os_.empty() && oneshot_avail_[umi] == stamp) {
                    for (int di = os.dep_cons_off; di < os.dep_cons_end; ++di) {
                        if (kill_oneshot(os_dep_cons_os_[static_cast<std::size_t>(di)],
                                         KillKind::DepCons, mi)) {
                            return true;
                        }
                    }
                }
            }

            // 2. Drain newly forced one-shots
            while (fq_i < force_os_q_.size()) {
                const int mi = force_os_q_[fq_i++];
                const auto& os = oneshots_[static_cast<std::size_t>(mi)];
                for (int ri = os.req_off; ri < os.req_end; ++ri) {
                    const int tv_r = os_req_tv_[static_cast<std::size_t>(ri)];
                    const std::size_t utvr = static_cast<std::size_t>(tv_r);
                    if (var_zero_frozen_[utvr] == stamp &&
                        ((static_cast<std::uint16_t>(1U << cur_val_[utvr]) &
                          os_req_mask_[static_cast<std::size_t>(ri)]) == 0U)) {
                        if (allow_clause_emit && !record_undo) {
                            const int ord = ++prop_order;
                            const WorkItem items[2] = {
                                WorkItem{WorkKind::OsForced, mi, ord},
                                WorkItem{WorkKind::TvZeroFrozen, tv_r, ord}};
                            try_emit_conflict(items, 2);
                        }
                        return true;
                    }
                }
                for (int ri = os.req_cons_off; ri < os.req_cons_end; ++ri) {
                    const int mj = os_req_cons_os_[static_cast<std::size_t>(ri)];
                    if (oneshot_avail_[static_cast<std::size_t>(mj)] == stamp) {
                        if (force_oneshot(mj, ForceKind::ReqCons, mi)) return true;
                    }
                }
                for (int si = os.star_sib_off; si < os.star_sib_end; ++si) {
                    if (kill_oneshot(os_star_sib_[static_cast<std::size_t>(si)],
                                     KillKind::StarSibForced, mi)) {
                        return true;
                    }
                }
                for (int ii = os.inc_tv_off; ii < os.inc_tv_end; ++ii) {
                    const int tv2 = os_inc_tv_[static_cast<std::size_t>(ii)];
                    if (record_undo) {
                        if (probe_forced_inc_.size() >= probe_forced_inc_.capacity()) {
                            if (out_aborted != nullptr) *out_aborted = true;
                            return false;
                        }
                        probe_forced_inc_.push_back(tv2);
                    }
                    ++var_forced_cnt_[static_cast<std::size_t>(tv2)];
                    if (check_tv(tv2, record_undo)) return true;
                }
            }

            // 3. Process frozen / saturated tracked variables (kill remaining non-forced incident one-shots)
            if (frz_i < queue_.size()) {
                const int tv_idx = queue_[frz_i++];
                const std::size_t utv = static_cast<std::size_t>(tv_idx);
                const auto& tv = tracked_vars_[utv];
                const KillKind kk = (var_zero_frozen_[utv] == stamp)
                                        ? KillKind::TvZeroFrozen
                                        : KillKind::TvMaxForced;
                for (int ii = tv.inc_off; ii < tv.inc_end; ++ii) {
                    const int mi = var_inc_os_[static_cast<std::size_t>(ii)];
                    const std::size_t umi = static_cast<std::size_t>(mi);
                    if (oneshot_dead_[umi] == stamp || oneshot_forced_[umi] == stamp) continue;
                    if (kill_oneshot(mi, kk, tv_idx)) return true;
                }
                if (var_zero_frozen_[utv] == stamp) {
                    const std::uint16_t cur_bit =
                        static_cast<std::uint16_t>(1U << static_cast<unsigned>(cur_val_[utv]));
                    for (int ri = tv.req_by_off; ri < tv.req_by_end; ++ri) {
                        if ((cur_bit & tv_req_by_mask_[static_cast<std::size_t>(ri)]) == 0U) {
                            if (kill_oneshot(tv_req_by_os_[static_cast<std::size_t>(ri)],
                                             KillKind::TvZeroFrozen, tv_idx)) {
                                return true;
                            }
                        }
                    }
                }
                continue;
            }

            // 4. Process forced-trigger tracked variables (force all remaining alive touching one-shots)
            if (frc_i < forced_q_.size()) {
                const int tv_idx = forced_q_[frc_i++];
                const std::size_t utv = static_cast<std::size_t>(tv_idx);
                const auto& tv = tracked_vars_[utv];
                const std::uint16_t reach = tv.can_reach[cur_val_[utv]];
                for (int ti = tv.touch_off; ti < tv.touch_end; ++ti) {
                    if ((reach & var_touch_pre_mask_[static_cast<std::size_t>(ti)]) == 0U) continue;
                    const int mi = var_touch_os_[static_cast<std::size_t>(ti)];
                    if (oneshot_dead_[static_cast<std::size_t>(mi)] == stamp) continue;
                    if (force_oneshot(mi, ForceKind::TvNeedAlive, tv_idx)) return true;
                }
            }
        }
        return false;
    };

    std::size_t kq_i = 0;
    std::size_t fq_i = 0;
    std::size_t frz_i = 0;
    std::size_t frc_i = 0;

    if (drain_up(kq_i, fq_i, frz_i, frc_i, false, -1)) return up_dead();

    // Disable local conflict-clause emission before post-UP Trail BFS and Failed-Literal probing.
    allow_clause_emit = false;

    // v0.25: Post-UP Trail BFS + CC Parity fixpoint (capped at 4 rounds)
    auto run_post_up_trail_fixpoint = [&](int max_rounds) noexcept -> bool {
        if (!seed_done) return false;
        for (int round = 0; round < max_rounds; ++round) {
            bool killed_any = false;
            if (run_trail_reach(kill_nonlocal, killed_any)) return true;
            if (check_trail_parity_cc()) return true;
            if (!killed_any) break;
            if (drain_up(kq_i, fq_i, frz_i, frc_i, false, -1)) return true;
        }
        return false;
    };

    if (seed_done && kq_i > 0) {
        if (run_post_up_trail_fixpoint(4)) return up_dead();
    }

    // Step 4b (v0.27): Sound Zero-Allocation Bipartite / Hall Matching over unit-demand exclusive
    // TrackedVars and alive canonical (star-collapsed) one-shot RHS supply nodes.
    if (enable_v27_ && full_up && !hall_tvs_.empty()) {
        const bool hall_throttled =
            (hall_calls_ >= 2048ULL && hall_pruned_ == 0ULL) ||
            (hall_calls_ >= 8192ULL && hall_pruned_ * 500ULL < hall_calls_);
        if (!hall_throttled) {
            int lhs_tv[kMaxHallDemand];
            int total_demand = 0;
            bool demand_overflow = false;
            for (int tv_idx : hall_tvs_) {
                const std::size_t utv = static_cast<std::size_t>(tv_idx);
                const auto& tv = tracked_vars_[utv];
                const std::size_t sv = cur_val_[utv];
                const int dg = static_cast<int>(tv.dist_to_goal[sv]);
                int need = 0;
                if (dg > 0) {
                    need = dg;
                } else if (var_forced_cnt_[utv] > 0) {
                    const std::uint8_t mod = tv.min_other_goal_dist[sv];
                    if (mod >= kInfStep) return up_dead();
                    need = static_cast<int>(mod);
                }
                if (need <= 0) continue;
                if (total_demand + need > kMaxHallDemand) {
                    demand_overflow = true;
                    break;
                }
                for (int c = 0; c < need; ++c) {
                    lhs_tv[total_demand++] = tv_idx;
                }
            }

            if (!demand_overflow && total_demand >= 2) {
                ++hall_calls_;
                if (hall_match_stamp_ >= std::numeric_limits<int>::max() - 8) {
                    std::fill(hall_match_rhs_stamp_.begin(), hall_match_rhs_stamp_.end(), 0);
                    hall_match_stamp_ = 1;
                } else {
                    ++hall_match_stamp_;
                }
                if (hall_vis_stamp_ >= std::numeric_limits<int>::max() - kMaxHallDemand - 8) {
                    std::fill(hall_vis_rhs_.begin(), hall_vis_rhs_.end(), 0);
                    hall_vis_stamp_ = 0;
                }
                const int mstamp = hall_match_stamp_;

                auto kuhn_dfs = [&](auto&& self, int u, int vstamp) noexcept -> bool {
                    const int tv_idx = lhs_tv[u];
                    const std::size_t utv = static_cast<std::size_t>(tv_idx);
                    const auto& tv = tracked_vars_[utv];
                    const std::uint16_t reach = tv.can_reach[cur_val_[utv]];
                    for (int ti = tv.touch_off; ti < tv.touch_end; ++ti) {
                        if ((reach & var_touch_pre_mask_[static_cast<std::size_t>(ti)]) == 0U) {
                            continue;
                        }
                        const int mi = var_touch_os_[static_cast<std::size_t>(ti)];
                        if (oneshot_dead_[static_cast<std::size_t>(mi)] == stamp) continue;
                        const int r = os_rhs_id_[static_cast<std::size_t>(mi)];
                        const std::size_t ur = static_cast<std::size_t>(r);
                        if (hall_vis_rhs_[ur] == vstamp) continue;
                        hall_vis_rhs_[ur] = vstamp;
                        if (hall_match_rhs_stamp_[ur] != mstamp ||
                            self(self, hall_match_rhs_[ur], vstamp)) {
                            hall_match_rhs_stamp_[ur] = mstamp;
                            hall_match_rhs_[ur] = u;
                            return true;
                        }
                    }
                    return false;
                };

                // Fast greedy initial pass + Kuhn augmenting-path DFS for unmatched demand copies
                std::uint8_t lhs_matched[kMaxHallDemand];
                for (int u = 0; u < total_demand; ++u) {
                    lhs_matched[u] = 0U;
                    const int tv_idx = lhs_tv[u];
                    const std::size_t utv = static_cast<std::size_t>(tv_idx);
                    const auto& tv = tracked_vars_[utv];
                    const std::uint16_t reach = tv.can_reach[cur_val_[utv]];
                    for (int ti = tv.touch_off; ti < tv.touch_end; ++ti) {
                        if ((reach & var_touch_pre_mask_[static_cast<std::size_t>(ti)]) == 0U) {
                            continue;
                        }
                        const int mi = var_touch_os_[static_cast<std::size_t>(ti)];
                        if (oneshot_dead_[static_cast<std::size_t>(mi)] == stamp) continue;
                        const int r = os_rhs_id_[static_cast<std::size_t>(mi)];
                        const std::size_t ur = static_cast<std::size_t>(r);
                        if (hall_match_rhs_stamp_[ur] != mstamp) {
                            hall_match_rhs_stamp_[ur] = mstamp;
                            hall_match_rhs_[ur] = u;
                            lhs_matched[u] = 1U;
                            break;
                        }
                    }
                }
                for (int u = 0; u < total_demand; ++u) {
                    if (lhs_matched[u] != 0U) continue;
                    const int vstamp = ++hall_vis_stamp_;
                    if (!kuhn_dfs(kuhn_dfs, u, vstamp)) {
                        ++hall_pruned_;
                        return up_dead();
                    }
                }
            }
        }
    }

    // Step 5 (v0.25): Uniform Budgeted 1-Step Failed-Literal Probing (Pop-Time Only, zero-alloc rollback)
    if (enable_v25_) {
        const bool probe_throttled =
            (probe_eval_calls_ >= 1024ULL && probe_pruned_ == 0ULL) ||
            (probe_eval_calls_ >= 4096ULL && probe_pruned_ * 500ULL < probe_eval_calls_);
        if (!probe_throttled) {
            constexpr int kMaxCands = 8;
            constexpr int kMaxProbes = 12;
            int cand_os[kMaxCands];
            int n_cand = 0;

            auto try_add_cand = [&](int mi) noexcept -> bool {
                const std::size_t umi = static_cast<std::size_t>(mi);
                if (oneshot_dead_[umi] == stamp || oneshot_forced_[umi] == stamp) return false;
                for (int ci = 0; ci < n_cand; ++ci) {
                    if (cand_os[ci] == mi) return false;
                }
                if (n_cand >= kMaxCands) return false;
                cand_os[n_cand++] = mi;
                return true;
            };

            // Uniformly collect candidate one-shots from tight (alive == need + 1) tracked variables.
            int tight_found = 0;
            for (int tv_idx = 0;
                 tv_idx < num_tracked_vars_ && tight_found < 8 && n_cand < kMaxCands;
                 ++tv_idx) {
                const std::size_t utv = static_cast<std::size_t>(tv_idx);
                const auto& tv = tracked_vars_[utv];
                const std::size_t sv = cur_val_[utv];
                const int dg = static_cast<int>(tv.dist_to_goal[sv]);
                int need = 0;
                if (dg > 0) {
                    need = dg;
                } else if (var_forced_cnt_[utv] > 0) {
                    const std::uint8_t mod = tv.min_other_goal_dist[sv];
                    if (mod < kInfStep) need = static_cast<int>(mod);
                }
                if (need < 1 || var_alive_cnt_[utv] != need + 1 || var_forced_cnt_[utv] >= need) {
                    continue;
                }
                ++tight_found;
                const std::uint16_t reach = tv.can_reach[sv];
                int added_for_tv = 0;
                for (int ti = tv.touch_off;
                     ti < tv.touch_end && n_cand < kMaxCands && added_for_tv < 2;
                     ++ti) {
                    if ((reach & var_touch_pre_mask_[static_cast<std::size_t>(ti)]) == 0U) {
                        continue;
                    }
                    const int mi = var_touch_os_[static_cast<std::size_t>(ti)];
                    if (try_add_cand(mi)) ++added_for_tv;
                }
            }

            if (n_cand > 0) {
                ++probe_eval_calls_;
                auto run_probe = [&](int mi, bool try_force) noexcept -> bool {
                    const std::size_t save_kq = kill_os_q_.size();
                    const std::size_t save_fq = force_os_q_.size();
                    const std::size_t save_q = queue_.size();
                    const std::size_t save_frq = forced_q_.size();
                    probe_zf_undo_.clear();
                    probe_alive_dec_.clear();
                    probe_forced_inc_.clear();

                    bool contra = try_force
                                      ? force_oneshot(mi, ForceKind::NonLocal, -1)
                                      : kill_oneshot(mi, KillKind::NonLocal, -1);
                    if (!contra) {
                        std::size_t pkq = save_kq;
                        std::size_t pfq = save_fq;
                        std::size_t pq = save_q;
                        std::size_t pfrq = save_frq;
                        bool aborted = false;
                        contra = drain_up(pkq, pfq, pq, pfrq, true, 128, &aborted);
                        if (!contra && !aborted && seed_done) {
                            bool killed_any = false;
                            if (run_trail_reach(kill_nonlocal, killed_any) ||
                                check_trail_parity_cc()) {
                                contra = true;
                            } else if (killed_any) {
                                contra = drain_up(pkq, pfq, pq, pfrq, true, 128, &aborted);
                            }
                        }
                    }

                    // Exact O(probe work) rollback of all 7 mutated structures
                    for (std::size_t i = save_kq; i < kill_os_q_.size(); ++i) {
                        oneshot_dead_[static_cast<std::size_t>(kill_os_q_[i])] = 0;
                    }
                    kill_os_q_.resize(save_kq);
                    for (std::size_t i = save_fq; i < force_os_q_.size(); ++i) {
                        oneshot_forced_[static_cast<std::size_t>(force_os_q_[i])] = 0;
                    }
                    force_os_q_.resize(save_fq);
                    for (std::size_t i = save_q; i < queue_.size(); ++i) {
                        in_queue_[static_cast<std::size_t>(queue_[i])] = 0;
                    }
                    queue_.resize(save_q);
                    for (std::size_t i = save_frq; i < forced_q_.size(); ++i) {
                        in_forced_q_[static_cast<std::size_t>(forced_q_[i])] = 0;
                    }
                    forced_q_.resize(save_frq);
                    for (int ti : probe_zf_undo_) {
                        var_zero_frozen_[static_cast<std::size_t>(ti)] = 0;
                    }
                    for (int ti : probe_alive_dec_) {
                        ++var_alive_cnt_[static_cast<std::size_t>(ti)];
                    }
                    for (int ti : probe_forced_inc_) {
                        --var_forced_cnt_[static_cast<std::size_t>(ti)];
                    }
                    return contra;
                };

                int probes_run = 0;
                for (int ci = 0; ci < n_cand && probes_run < kMaxProbes; ++ci) {
                    const int mi = cand_os[ci];
                    const std::size_t umi = static_cast<std::size_t>(mi);
                    if (oneshot_dead_[umi] == stamp || oneshot_forced_[umi] == stamp) continue;

                    // Test 1: Killing mi contradicts -> mi is provably FORCED (permanently kept at stamp)
                    ++probes_run;
                    if (run_probe(mi, false)) {
                        ++probe_pruned_;
                        if (force_oneshot(mi, ForceKind::NonLocal, -1) ||
                            drain_up(kq_i, fq_i, frz_i, frc_i, false, -1)) {
                            return up_dead();
                        }
                        if (run_post_up_trail_fixpoint(4)) {
                            return up_dead();
                        }
                        continue;
                    }

                    if (probes_run >= kMaxProbes) break;

                    // Test 2: Forcing mi contradicts -> mi is provably DEAD (permanently kept at stamp)
                    ++probes_run;
                    if (run_probe(mi, true)) {
                        ++probe_pruned_;
                        if (kill_oneshot(mi, KillKind::NonLocal, -1) ||
                            drain_up(kq_i, fq_i, frz_i, frc_i, false, -1)) {
                            return up_dead();
                        }
                        if (run_post_up_trail_fixpoint(4)) {
                            return up_dead();
                        }
                    }
                }
            }
        }
    }

    return false;
}

} // namespace autoplan
