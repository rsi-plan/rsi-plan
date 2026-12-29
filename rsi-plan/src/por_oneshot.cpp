#include "por_oneshot.hpp"

#include <algorithm>
#include <limits>
#include <utility>
#include <vector>

namespace autoplan {

namespace {

void collect_cond_node_facts(const Task& task,
                             int root_node,
                             std::vector<int>& out_facts,
                             std::vector<int>& stk) {
    if (root_node < 0) return;
    stk.clear();
    stk.push_back(root_node);
    while (!stk.empty()) {
        const int nid = stk.back();
        stk.pop_back();
        if (nid < 0 || static_cast<std::size_t>(nid) >= task.cond_nodes.size()) continue;
        const CondNode& cn = task.cond_nodes[static_cast<std::size_t>(nid)];
        if (cn.kind == CondNode::Kind::Atom) {
            if (cn.fact_id >= 0) out_facts.push_back(cn.fact_id);
        } else {
            for (int ch : cn.children) {
                stk.push_back(ch);
            }
        }
    }
}

} // namespace

CommutativeOneShotPOR::CommutativeOneShotPOR(const Task& task,
                                             const FDREncoder& fdr,
                                             ResourceGuard& guard,
                                             bool enable)
    : fdr_(fdr) {
    if (!enable || task.has_axioms() || task.goal_extra_cond >= 0 ||
        fdr.num_vars() == 0 || fdr.num_base_facts() <= 0 || task.operators.empty()) {
        return;
    }

    const int n_base = fdr.num_base_facts();
    const int n_vars = fdr.num_vars();
    const int n_ops = static_cast<int>(task.operators.size());

    std::vector<std::uint8_t> fact_deleted(static_cast<std::size_t>(n_base), 0U);
    std::vector<std::uint8_t> fact_added(static_cast<std::size_t>(n_base), 0U);
    std::vector<std::uint8_t> fact_neg_read(static_cast<std::size_t>(n_base), 0U);
    std::vector<std::uint8_t> fact_in_ce_cond(static_cast<std::size_t>(n_base), 0U);
    std::vector<std::uint8_t> fact_in_goal_pos(static_cast<std::size_t>(n_base), 0U);
    std::vector<std::uint8_t> fact_in_goal_neg(static_cast<std::size_t>(n_base), 0U);

    for (int f : task.goal_pos) {
        if (f >= 0 && f < n_base) {
            fact_in_goal_pos[static_cast<std::size_t>(f)] = 1U;
        }
    }
    for (int f : task.goal_neg) {
        if (f >= 0 && f < n_base) {
            fact_in_goal_neg[static_cast<std::size_t>(f)] = 1U;
            fact_neg_read[static_cast<std::size_t>(f)] = 1U;
        }
    }

    std::vector<std::vector<int>> var_touch_ops(static_cast<std::size_t>(n_vars));
    std::vector<std::uint8_t> var_bad(static_cast<std::size_t>(n_vars), 0U);
    std::vector<int> var_seen_stamp(static_cast<std::size_t>(n_vars), -1);
    std::vector<int> cond_facts;
    std::vector<int> cond_stk;

    auto touch_fact = [&](int f, int op_id, bool op_disqualified) {
        if (f < 0 || f >= n_base) return;
        const int v = fdr.fact_to_var(f);
        if (v < 0 || v >= n_vars) return;
        const std::size_t uv = static_cast<std::size_t>(v);
        if (op_disqualified) {
            var_bad[uv] = 1U;
        }
        if (var_seen_stamp[uv] != op_id) {
            var_seen_stamp[uv] = op_id;
            if (!var_bad[uv]) {
                var_touch_ops[uv].push_back(op_id);
            }
        }
    };

    for (int op_id = 0; op_id < n_ops; ++op_id) {
        if ((op_id & 4095) == 0) guard.check_periodic();
        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_id)];
        const bool op_disq = !op.neg_pre.empty() || !op.cond_effects.empty() || op.extra_cond >= 0;

        for (int f : op.pos_pre) {
            touch_fact(f, op_id, op_disq);
        }
        for (int f : op.neg_pre) {
            if (f >= 0 && f < n_base) fact_neg_read[static_cast<std::size_t>(f)] = 1U;
            touch_fact(f, op_id, true);
        }
        if (op.extra_cond >= 0) {
            cond_facts.clear();
            collect_cond_node_facts(task, op.extra_cond, cond_facts, cond_stk);
            for (int f : cond_facts) {
                if (f >= 0 && f < n_base) fact_neg_read[static_cast<std::size_t>(f)] = 1U;
                touch_fact(f, op_id, true);
            }
        }
        for (int f : op.add_effects) {
            if (f >= 0 && f < n_base) fact_added[static_cast<std::size_t>(f)] = 1U;
            touch_fact(f, op_id, op_disq);
        }
        for (int f : op.del_effects) {
            if (f >= 0 && f < n_base) fact_deleted[static_cast<std::size_t>(f)] = 1U;
            touch_fact(f, op_id, op_disq);
        }
        for (const CondEffect& ce : op.cond_effects) {
            for (int f : ce.pos_cond) {
                if (f >= 0 && f < n_base) {
                    fact_in_ce_cond[static_cast<std::size_t>(f)] = 1U;
                    fact_neg_read[static_cast<std::size_t>(f)] = 1U;
                }
                touch_fact(f, op_id, true);
            }
            for (int f : ce.neg_cond) {
                if (f >= 0 && f < n_base) {
                    fact_in_ce_cond[static_cast<std::size_t>(f)] = 1U;
                    fact_neg_read[static_cast<std::size_t>(f)] = 1U;
                }
                touch_fact(f, op_id, true);
            }
            if (ce.extra_cond >= 0) {
                cond_facts.clear();
                collect_cond_node_facts(task, ce.extra_cond, cond_facts, cond_stk);
                for (int f : cond_facts) {
                    if (f >= 0 && f < n_base) {
                        fact_in_ce_cond[static_cast<std::size_t>(f)] = 1U;
                        fact_neg_read[static_cast<std::size_t>(f)] = 1U;
                    }
                    touch_fact(f, op_id, true);
                }
            }
            for (int f : ce.adds) {
                if (f >= 0 && f < n_base) fact_added[static_cast<std::size_t>(f)] = 1U;
                touch_fact(f, op_id, true);
            }
            for (int f : ce.dels) {
                if (f >= 0 && f < n_base) fact_deleted[static_cast<std::size_t>(f)] = 1U;
                touch_fact(f, op_id, true);
            }
        }
    }

    std::vector<std::uint64_t> init_packed(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    fdr.pack(task.initial_state, init_packed.data());

    op_to_group_.assign(static_cast<std::size_t>(n_ops), -1);
    op_to_goidx_.assign(static_cast<std::size_t>(n_ops), -1);

    for (int v = 0; v < n_vars; ++v) {
        if ((v & 1023) == 0) guard.check_periodic();
        const std::size_t uv = static_cast<std::size_t>(v);
        if (var_bad[uv]) continue;
        const auto& ops = var_touch_ops[uv];
        if (ops.empty()) continue;

        const int ds = fdr.var_domain_size(v);
        if (ds < 2) continue;
        const int val0 = fdr.read_var_packed(init_packed.data(), v);
        if (val0 < 0 || val0 >= ds) continue;
        const int f0 = fdr.var_fact(v, val0);
        if (f0 < 0 || f0 >= n_base) continue;
        if (!task.initial_state.test(f0)) continue;

        // (C2') Global conditions on v and f0
        const std::size_t uf0 = static_cast<std::size_t>(f0);
        if (fact_added[uf0] || fact_in_goal_pos[uf0] || fact_neg_read[uf0]) continue;

        bool v_goal_neg_bad = false;
        for (int val = 0; val < ds; ++val) {
            if (val == val0) continue;
            const int fv = fdr.var_fact(v, val);
            if (fv >= 0 && fv < n_base && fact_in_goal_neg[static_cast<std::size_t>(fv)]) {
                v_goal_neg_bad = true;
                break;
            }
        }
        if (v_goal_neg_bad) continue;

        const int none_val = fdr.var_none_val(v);
        bool all_ops_ok = true;
        for (int op_id : ops) {
            if (op_to_group_[static_cast<std::size_t>(op_id)] >= 0) {
                all_ops_ok = false;
                break;
            }
            const GroundOperator& op = task.operators[static_cast<std::size_t>(op_id)];
            // (C1')
            if (!op.neg_pre.empty() || !op.cond_effects.empty() || op.extra_cond >= 0) {
                all_ops_ok = false;
                break;
            }
            bool has_f0_pre = false;
            for (int p : op.pos_pre) {
                if (p < 0 || p >= n_base) {
                    all_ops_ok = false;
                    break;
                }
                if (p == f0) {
                    has_f0_pre = true;
                } else {
                    if (fdr.fact_to_var(p) == v || fact_deleted[static_cast<std::size_t>(p)]) {
                        all_ops_ok = false;
                        break;
                    }
                }
            }
            if (!all_ops_ok || !has_f0_pre) {
                all_ops_ok = false;
                break;
            }

            // (C2') & (C3): deletes ONLY f0
            bool has_f0_del = false;
            for (int d : op.del_effects) {
                if (d != f0) {
                    all_ops_ok = false;
                    break;
                }
                has_f0_del = true;
            }
            if (!all_ops_ok || !has_f0_del) {
                all_ops_ok = false;
                break;
            }

            // (C3) & (C4): add effects
            int added_v_fact = -1;
            for (int a : op.add_effects) {
                if (a < 0 || a >= n_base || a == f0) {
                    all_ops_ok = false;
                    break;
                }
                const std::size_t ua = static_cast<std::size_t>(a);
                if (fact_neg_read[ua] || fact_in_ce_cond[ua]) {
                    all_ops_ok = false;
                    break;
                }
                if (fdr.fact_to_var(a) == v) {
                    if (added_v_fact >= 0 && added_v_fact != a) {
                        all_ops_ok = false;
                        break;
                    }
                    added_v_fact = a;
                } else {
                    if (fact_deleted[ua]) {
                        all_ops_ok = false;
                        break;
                    }
                }
            }
            if (!all_ops_ok) break;
            if (added_v_fact < 0 && (none_val < 0 || none_val == val0)) {
                all_ops_ok = false;
                break;
            }
        }
        if (!all_ops_ok) continue;

        OneShotGroup grp;
        grp.var = v;
        grp.val0 = val0;
        grp.op_off = static_cast<int>(group_ops_.size());
        grp.all_always_enabled = true;
        const int gi = static_cast<int>(groups_.size());
        for (int op_id : ops) {
            const int go_idx = static_cast<int>(group_ops_.size());
            group_ops_.push_back(op_id);
            op_to_group_[static_cast<std::size_t>(op_id)] = gi;
            op_to_goidx_[static_cast<std::size_t>(op_id)] = go_idx;
        }
        grp.op_end = static_cast<int>(group_ops_.size());
        groups_.push_back(grp);
    }

    if (groups_.size() < 2) {
        groups_.clear();
        group_ops_.clear();
        op_to_group_.clear();
        op_to_goidx_.clear();
        return;
    }

    active_ = true;

    // Build extra preconditions CSR and strict add-dominance per group.
    const int n_gops = static_cast<int>(group_ops_.size());
    gop_epre_off_.assign(static_cast<std::size_t>(n_gops) + 1, 0);
    gop_dominated_.assign(static_cast<std::size_t>(n_gops), 0U);

    std::vector<std::pair<int, int>> tmp_epre;
    for (int gi = 0; gi < static_cast<int>(groups_.size()); ++gi) {
        OneShotGroup& grp = groups_[static_cast<std::size_t>(gi)];
        const int f0 = fdr.var_fact(grp.var, grp.val0);
        for (int go_idx = grp.op_off; go_idx < grp.op_end; ++go_idx) {
            gop_epre_off_[static_cast<std::size_t>(go_idx)] = static_cast<int>(gop_epre_var_.size());
            const int op_id = group_ops_[static_cast<std::size_t>(go_idx)];
            const GroundOperator& op = task.operators[static_cast<std::size_t>(op_id)];
            tmp_epre.clear();
            for (int p : op.pos_pre) {
                if (p == f0) continue;
                tmp_epre.emplace_back(fdr.fact_to_var(p), fdr.fact_to_val(p));
            }
            if (!tmp_epre.empty()) {
                std::sort(tmp_epre.begin(), tmp_epre.end());
                tmp_epre.erase(std::unique(tmp_epre.begin(), tmp_epre.end()), tmp_epre.end());
                grp.all_always_enabled = false;
                for (const auto& vv : tmp_epre) {
                    gop_epre_var_.push_back(vv.first);
                    gop_epre_val_.push_back(vv.second);
                }
            }
        }
    }
    gop_epre_off_[static_cast<std::size_t>(n_gops)] = static_cast<int>(gop_epre_var_.size());

    // Strict add-dominance inside each group.
    // An unobservable fact on grp.var (not in goal_pos; by C2/C3 never read anywhere) can be
    // omitted from add comparison safely while keeping all goal and external add_effects intact.
    std::vector<std::vector<std::pair<int, int>>> grp_epres;
    std::vector<std::vector<int>> grp_adds;
    for (int gi = 0; gi < static_cast<int>(groups_.size()); ++gi) {
        if ((gi & 63) == 0) guard.check_periodic();
        const OneShotGroup& grp = groups_[static_cast<std::size_t>(gi)];
        const int sz = grp.op_end - grp.op_off;
        if (sz <= 1 || sz > 512) continue;

        grp_epres.resize(static_cast<std::size_t>(sz));
        grp_adds.resize(static_cast<std::size_t>(sz));
        for (int k = 0; k < sz; ++k) {
            const int go_idx = grp.op_off + k;
            const int op_id = group_ops_[static_cast<std::size_t>(go_idx)];
            const GroundOperator& op = task.operators[static_cast<std::size_t>(op_id)];
            auto& ep = grp_epres[static_cast<std::size_t>(k)];
            ep.clear();
            for (int p = gop_epre_off_[static_cast<std::size_t>(go_idx)];
                 p < gop_epre_off_[static_cast<std::size_t>(go_idx) + 1]; ++p) {
                ep.emplace_back(gop_epre_var_[static_cast<std::size_t>(p)],
                                gop_epre_val_[static_cast<std::size_t>(p)]);
            }
            auto& ad = grp_adds[static_cast<std::size_t>(k)];
            ad.clear();
            for (int a : op.add_effects) {
                if (fdr.fact_to_var(a) == grp.var &&
                    !fact_in_goal_pos[static_cast<std::size_t>(a)]) {
                    continue;
                }
                ad.push_back(a);
            }
            std::sort(ad.begin(), ad.end());
            ad.erase(std::unique(ad.begin(), ad.end()), ad.end());
        }

        for (int i = 0; i < sz; ++i) {
            const int op1_id = group_ops_[static_cast<std::size_t>(grp.op_off + i)];
            const double c1 = task.operators[static_cast<std::size_t>(op1_id)].cost;
            const auto& ep1 = grp_epres[static_cast<std::size_t>(i)];
            const auto& ad1 = grp_adds[static_cast<std::size_t>(i)];
            for (int j = 0; j < sz; ++j) {
                if (i == j) continue;
                const int op2_id = group_ops_[static_cast<std::size_t>(grp.op_off + j)];
                const double c2 = task.operators[static_cast<std::size_t>(op2_id)].cost;
                if (c2 > c1) continue;
                const auto& ep2 = grp_epres[static_cast<std::size_t>(j)];
                const auto& ad2 = grp_adds[static_cast<std::size_t>(j)];
                if (ep2.size() > ep1.size() || ad1.size() > ad2.size()) continue;
                if (!std::includes(ep1.begin(), ep1.end(), ep2.begin(), ep2.end())) continue;
                if (!std::includes(ad2.begin(), ad2.end(), ad1.begin(), ad1.end())) continue;
                const bool strictly_better = (c2 < c1) || (ep2.size() < ep1.size()) ||
                                             (ad1.size() < ad2.size()) || (op2_id < op1_id);
                if (strictly_better) {
                    gop_dominated_[static_cast<std::size_t>(grp.op_off + i)] = 1U;
                    break;
                }
            }
        }
    }

    // Identify group-only positive goals: every achiever across ALL task operators belongs to a verified group.
    std::vector<std::uint8_t> fact_has_nongroup_ach(static_cast<std::size_t>(n_base), 0U);
    for (int op_id = 0; op_id < n_ops; ++op_id) {
        if ((op_id & 4095) == 0) guard.check_periodic();
        if (op_to_group_[static_cast<std::size_t>(op_id)] >= 0) continue;
        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_id)];
        for (int a : op.add_effects) {
            if (a >= 0 && a < n_base) fact_has_nongroup_ach[static_cast<std::size_t>(a)] = 1U;
        }
        for (const CondEffect& ce : op.cond_effects) {
            for (int a : ce.adds) {
                if (a >= 0 && a < n_base) fact_has_nongroup_ach[static_cast<std::size_t>(a)] = 1U;
            }
        }
    }

    std::vector<int> fact_to_gg(static_cast<std::size_t>(n_base), -1);
    for (int g : task.goal_pos) {
        if (g < 0 || g >= n_base) continue;
        const std::size_t ug = static_cast<std::size_t>(g);
        if (fact_to_gg[ug] >= 0 || fact_has_nongroup_ach[ug]) continue;
        const int gv = fdr.fact_to_var(g);
        const int gval = fdr.fact_to_val(g);
        if (gv < 0 || gval < 0) continue;
        const int gg_idx = static_cast<int>(group_goals_.size());
        fact_to_gg[ug] = gg_idx;
        GroupGoal gg;
        gg.fact_id = g;
        gg.fdr_var = gv;
        gg.fdr_val = gval;
        group_goals_.push_back(gg);
    }

    const int n_gg = static_cast<int>(group_goals_.size());
    std::vector<std::vector<int>> gg_achs(static_cast<std::size_t>(n_gg));
    gop_goals_off_.assign(static_cast<std::size_t>(n_gops) + 1, 0);
    std::vector<int> tmp_gg;
    for (int go_idx = 0; go_idx < n_gops; ++go_idx) {
        gop_goals_off_[static_cast<std::size_t>(go_idx)] = static_cast<int>(gop_goals_dat_.size());
        const int op_id = group_ops_[static_cast<std::size_t>(go_idx)];
        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_id)];
        tmp_gg.clear();
        for (int a : op.add_effects) {
            if (a >= 0 && a < n_base) {
                const int gg_idx = fact_to_gg[static_cast<std::size_t>(a)];
                if (gg_idx >= 0) tmp_gg.push_back(gg_idx);
            }
        }
        if (!tmp_gg.empty()) {
            std::sort(tmp_gg.begin(), tmp_gg.end());
            tmp_gg.erase(std::unique(tmp_gg.begin(), tmp_gg.end()), tmp_gg.end());
            for (int gg_idx : tmp_gg) {
                gop_goals_dat_.push_back(gg_idx);
                gg_achs[static_cast<std::size_t>(gg_idx)].push_back(go_idx);
            }
        }
    }
    gop_goals_off_[static_cast<std::size_t>(n_gops)] = static_cast<int>(gop_goals_dat_.size());

    for (int gg_idx = 0; gg_idx < n_gg; ++gg_idx) {
        GroupGoal& gg = group_goals_[static_cast<std::size_t>(gg_idx)];
        gg.ach_off = static_cast<int>(goal_ach_ops_.size());
        for (int go_idx : gg_achs[static_cast<std::size_t>(gg_idx)]) {
            const int op_id = group_ops_[static_cast<std::size_t>(go_idx)];
            goal_ach_ops_.push_back(op_id);
            goal_ach_gidx_.push_back(op_to_group_[static_cast<std::size_t>(op_id)]);
            goal_ach_goidx_.push_back(go_idx);
        }
        gg.ach_end = static_cast<int>(goal_ach_ops_.size());
    }

    scratch_grp_active_.assign(groups_.size(), 0U);
    scratch_goal_unsat_.assign(group_goals_.size(), 0U);
    scratch_pref_stamp_.assign(groups_.size(), 0);
    scratch_cand_stamp_.assign(group_ops_.size(), 0);
    scratch_tmp_ops_.reserve(64);
}

bool CommutativeOneShotPOR::fact_true(int /*fact_id*/,
                                      int var,
                                      int val,
                                      const std::uint64_t* packed) const noexcept {
    return fdr_.read_var_packed(packed, var) == val;
}

bool CommutativeOneShotPOR::op_extra_pres_sat(int go_idx,
                                              const std::uint64_t* packed) const noexcept {
    const int beg = gop_epre_off_[static_cast<std::size_t>(go_idx)];
    const int end = gop_epre_off_[static_cast<std::size_t>(go_idx) + 1];
    for (int p = beg; p < end; ++p) {
        if (fdr_.read_var_packed(packed, gop_epre_var_[static_cast<std::size_t>(p)]) !=
            gop_epre_val_[static_cast<std::size_t>(p)]) {
            return false;
        }
    }
    return true;
}

bool CommutativeOneShotPOR::group_fully_applicable(int gi,
                                                   const std::uint64_t* packed) const noexcept {
    const OneShotGroup& grp = groups_[static_cast<std::size_t>(gi)];
    if (fdr_.read_var_packed(packed, grp.var) != grp.val0) return false;
    if (grp.all_always_enabled) return true;
    for (int go_idx = grp.op_off; go_idx < grp.op_end; ++go_idx) {
        if (!op_extra_pres_sat(go_idx, packed)) return false;
    }
    return true;
}

bool CommutativeOneShotPOR::is_dead_end(const std::uint64_t* packed) const noexcept {
    if (!active_ || group_goals_.empty()) return false;
    for (const GroupGoal& gg : group_goals_) {
        if (fact_true(gg.fact_id, gg.fdr_var, gg.fdr_val, packed)) continue;
        bool has_active_ach = false;
        for (int k = gg.ach_off; k < gg.ach_end; ++k) {
            const int gi = goal_ach_gidx_[static_cast<std::size_t>(k)];
            const OneShotGroup& grp = groups_[static_cast<std::size_t>(gi)];
            if (fdr_.read_var_packed(packed, grp.var) == grp.val0) {
                has_active_ach = true;
                break;
            }
        }
        if (!has_active_ach) {
            ++dead_ends_count_;
            return true;
        }
    }
    return false;
}

bool CommutativeOneShotPOR::filter_applicable(const std::uint64_t* packed,
                                              std::vector<int>& candidate_ops,
                                              const std::vector<int>* preferred_ops) const noexcept {
    if (!active_) return false;

    const int n_grps = static_cast<int>(groups_.size());
    bool any_active_grp = false;
    for (int gi = 0; gi < n_grps; ++gi) {
        const OneShotGroup& grp = groups_[static_cast<std::size_t>(gi)];
        const bool act = (fdr_.read_var_packed(packed, grp.var) == grp.val0);
        scratch_grp_active_[static_cast<std::size_t>(gi)] = act ? 1U : 0U;
        if (act) any_active_grp = true;
    }

    // Check group-only goals for sound dead ends and forced single-group / MRV ample sets.
    const int n_gg = static_cast<int>(group_goals_.size());
    int forced_gg = -1;
    int forced_nondom_cnt = std::numeric_limits<int>::max();
    int best_mrv_gg = -1;
    int best_mrv_pot_cnt = std::numeric_limits<int>::max();

    for (int gg_idx = 0; gg_idx < n_gg; ++gg_idx) {
        const GroupGoal& gg = group_goals_[static_cast<std::size_t>(gg_idx)];
        if (fact_true(gg.fact_id, gg.fdr_var, gg.fdr_val, packed)) {
            scratch_goal_unsat_[static_cast<std::size_t>(gg_idx)] = 0U;
            continue;
        }
        scratch_goal_unsat_[static_cast<std::size_t>(gg_idx)] = 1U;

        int pot_cnt = 0;
        int nondom_cnt = 0;
        int first_gi = -1;
        bool single_group = true;
        bool all_pot_enabled = true;
        bool has_full_grp = false;

        for (int k = gg.ach_off; k < gg.ach_end; ++k) {
            const int gi = goal_ach_gidx_[static_cast<std::size_t>(k)];
            if (scratch_grp_active_[static_cast<std::size_t>(gi)] == 0U) continue;
            const int go_idx = goal_ach_goidx_[static_cast<std::size_t>(k)];
            ++pot_cnt;
            if (gop_dominated_[static_cast<std::size_t>(go_idx)] == 0U) ++nondom_cnt;
            if (first_gi < 0) {
                first_gi = gi;
            } else if (first_gi != gi) {
                single_group = false;
            }
            if (!op_extra_pres_sat(go_idx, packed)) {
                all_pot_enabled = false;
            }
            if (!has_full_grp && group_fully_applicable(gi, packed)) {
                has_full_grp = true;
            }
        }

        if (pot_cnt == 0) {
            ++dead_ends_count_;
            return true;
        }

        if (single_group && all_pot_enabled) {
            if (nondom_cnt < forced_nondom_cnt) {
                forced_nondom_cnt = nondom_cnt;
                forced_gg = gg_idx;
            }
        }
        if (has_full_grp && pot_cnt < best_mrv_pot_cnt) {
            best_mrv_pot_cnt = pot_cnt;
            best_mrv_gg = gg_idx;
        }
    }

    if (!any_active_grp || candidate_ops.empty()) return false;

    // Stamp candidate_ops for O(1) membership verification.
    if (scratch_cand_id_ >= std::numeric_limits<int>::max() - 1) {
        std::fill(scratch_cand_stamp_.begin(), scratch_cand_stamp_.end(), 0);
        scratch_cand_id_ = 1;
    } else {
        ++scratch_cand_id_;
    }
    const int cid = scratch_cand_id_;
    for (int op_id : candidate_ops) {
        if (op_id >= 0 && static_cast<std::size_t>(op_id) < op_to_goidx_.size()) {
            const int go_idx = op_to_goidx_[static_cast<std::size_t>(op_id)];
            if (go_idx >= 0) {
                scratch_cand_stamp_[static_cast<std::size_t>(go_idx)] = cid;
            }
        }
    }

    // 1. Forced single-group ample set (includes singleton |E(g, s)| == 1).
    if (forced_gg >= 0) {
        const GroupGoal& gg = group_goals_[static_cast<std::size_t>(forced_gg)];
        scratch_tmp_ops_.clear();
        bool all_in_cand = true;
        for (int k = gg.ach_off; k < gg.ach_end; ++k) {
            const int gi = goal_ach_gidx_[static_cast<std::size_t>(k)];
            if (scratch_grp_active_[static_cast<std::size_t>(gi)] == 0U) continue;
            const int go_idx = goal_ach_goidx_[static_cast<std::size_t>(k)];
            if (gop_dominated_[static_cast<std::size_t>(go_idx)] != 0U) continue;
            if (scratch_cand_stamp_[static_cast<std::size_t>(go_idx)] == cid) {
                scratch_tmp_ops_.push_back(goal_ach_ops_[static_cast<std::size_t>(k)]);
            } else {
                all_in_cand = false;
            }
        }
        if (!scratch_tmp_ops_.empty() || !all_in_cand) {
            // If all_in_cand is false and scratch_tmp_ops_ is empty, every non-dominated achiever
            // was already removed by an earlier sound filter, so 0 successors remain.
            const std::size_t orig = candidate_ops.size();
            if (scratch_tmp_ops_.size() < orig) {
                pruned_ops_count_ += (orig - scratch_tmp_ops_.size());
                candidate_ops = scratch_tmp_ops_;
            }
            return false;
        }
    }

    // Stamp groups containing preferred operators (tie-breaker only, never affects soundness).
    if (scratch_stamp_ >= std::numeric_limits<int>::max() - 1) {
        std::fill(scratch_pref_stamp_.begin(), scratch_pref_stamp_.end(), 0);
        scratch_stamp_ = 1;
    } else {
        ++scratch_stamp_;
    }
    const int pstamp = scratch_stamp_;
    if (preferred_ops != nullptr) {
        for (int op_id : *preferred_ops) {
            if (op_id >= 0 && static_cast<std::size_t>(op_id) < op_to_group_.size()) {
                const int gi = op_to_group_[static_cast<std::size_t>(op_id)];
                if (gi >= 0) {
                    scratch_pref_stamp_[static_cast<std::size_t>(gi)] = pstamp;
                }
            }
        }
    }

    auto score_group = [&](int gi, int& out_nondom_cand, int& out_unsat_cover) -> bool {
        if (scratch_grp_active_[static_cast<std::size_t>(gi)] == 0U) return false;
        if (!group_fully_applicable(gi, packed)) return false;
        const OneShotGroup& grp = groups_[static_cast<std::size_t>(gi)];
        int nondom_cand = 0;
        int unsat_cover = 0;
        for (int go_idx = grp.op_off; go_idx < grp.op_end; ++go_idx) {
            if (gop_dominated_[static_cast<std::size_t>(go_idx)] != 0U) continue;
            if (scratch_cand_stamp_[static_cast<std::size_t>(go_idx)] != cid) continue;
            ++nondom_cand;
            for (int p = gop_goals_off_[static_cast<std::size_t>(go_idx)];
                 p < gop_goals_off_[static_cast<std::size_t>(go_idx) + 1]; ++p) {
                const int gg_idx = gop_goals_dat_[static_cast<std::size_t>(p)];
                if (scratch_goal_unsat_[static_cast<std::size_t>(gg_idx)] != 0U) {
                    ++unsat_cover;
                }
            }
        }
        if (nondom_cand == 0) return false;
        out_nondom_cand = nondom_cand;
        out_unsat_cover = unsat_cover;
        return true;
    };

    int chosen_gi = -1;
    bool chosen_pref = false;
    int chosen_cover = -1;
    int chosen_sz = std::numeric_limits<int>::max();

    auto consider_group = [&](int gi) {
        int nd_cnt = 0;
        int ucov = 0;
        if (!score_group(gi, nd_cnt, ucov)) return;
        const bool has_pref = (scratch_pref_stamp_[static_cast<std::size_t>(gi)] == pstamp);
        if (chosen_gi < 0 ||
            (has_pref != chosen_pref ? has_pref :
            (ucov != chosen_cover ? (ucov > chosen_cover) :
            (nd_cnt != chosen_sz ? (nd_cnt < chosen_sz) : (gi < chosen_gi))))) {
            chosen_gi = gi;
            chosen_pref = has_pref;
            chosen_cover = ucov;
            chosen_sz = nd_cnt;
        }
    };

    // 2. If there is an MRV unsatisfied group-only goal covered by >= 1 fully-applicable group,
    // pick the best covering group.
    if (best_mrv_gg >= 0) {
        const GroupGoal& gg = group_goals_[static_cast<std::size_t>(best_mrv_gg)];
        int prev_gi = -1;
        for (int k = gg.ach_off; k < gg.ach_end; ++k) {
            const int gi = goal_ach_gidx_[static_cast<std::size_t>(k)];
            if (gi == prev_gi) continue;
            prev_gi = gi;
            consider_group(gi);
        }
    }

    // 3. Fallback: pick any fully-applicable active group (always 100% sound by C1'-C4).
    if (chosen_gi < 0) {
        for (int gi = 0; gi < n_grps; ++gi) {
            consider_group(gi);
        }
    }

    if (chosen_gi < 0) return false;

    const OneShotGroup& grp = groups_[static_cast<std::size_t>(chosen_gi)];
    scratch_tmp_ops_.clear();
    for (int go_idx = grp.op_off; go_idx < grp.op_end; ++go_idx) {
        if (gop_dominated_[static_cast<std::size_t>(go_idx)] != 0U) continue;
        if (scratch_cand_stamp_[static_cast<std::size_t>(go_idx)] == cid) {
            scratch_tmp_ops_.push_back(group_ops_[static_cast<std::size_t>(go_idx)]);
        }
    }
    if (!scratch_tmp_ops_.empty() && scratch_tmp_ops_.size() < candidate_ops.size()) {
        pruned_ops_count_ += (candidate_ops.size() - scratch_tmp_ops_.size());
        candidate_ops = scratch_tmp_ops_;
    }
    return false;
}

} // namespace autoplan
