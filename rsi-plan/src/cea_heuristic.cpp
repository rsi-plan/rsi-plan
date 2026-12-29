#include "cea_heuristic.hpp"

#include <algorithm>
#include <chrono>
#include <functional>
#include <utility>

namespace autoplan {

namespace {

inline std::int64_t saturating_add(std::int64_t a, std::int64_t b, std::int64_t inf) noexcept {
    if (a >= inf || b >= inf) return inf;
    if (a > inf - b) return inf;
    return a + b;
}

struct RawCond {
    int var = 0;
    int val = 0;
};

struct RawTrans {
    int var = 0;
    int src_val = -1; // -1 for wildcard
    int target_val = 0;
    int op_id = -1;
    int ce_idx = -1;
    std::uint32_t cond_begin = 0;
    std::uint32_t cond_end = 0;
};

} // namespace

void CEAHeuristic::disable_and_clear() noexcept {
    active_ = false;
    contradictory_goals_ = false;
    num_vars_ = 0;
    total_values_ = 0;
    total_nodes_ = 0;

    std::vector<int>().swap(var_domain_size_);
    std::vector<int>().swap(var_none_val_);
    std::vector<int>().swap(var_val_offset_);
    std::vector<std::uint32_t>().swap(local_prob_offset_);
    std::vector<int>().swap(preds_offset_);
    std::vector<int>().swap(preds_list_);
    std::vector<std::uint32_t>().swap(specific_offsets_);
    std::vector<Transition>().swap(transitions_);
    std::vector<std::uint32_t>().swap(wildcard_offsets_);
    std::vector<Transition>().swap(wildcard_transitions_);
    std::vector<Cond>().swap(conds_);
    std::vector<SideEff>().swap(side_effs_);
    std::vector<GoalTarget>().swap(goals_);

    std::vector<std::uint64_t>().swap(scratch_packed_);
    std::vector<std::uint32_t>().swap(problem_init_stamp_);
    std::vector<std::int64_t>().swap(node_dist_);
    std::vector<std::int32_t>().swap(waiter_head_);
    std::vector<std::int32_t>().swap(best_parent_);
    std::vector<std::int32_t>().swap(best_trans_);
    std::vector<std::uint32_t>().swap(settled_stamp_);
    std::vector<std::int32_t>().swap(context_offset_);
    std::vector<std::uint32_t>().swap(visited_pref_stamp_);
    std::vector<std::uint32_t>().swap(op_pref_stamp_);

    std::vector<std::uint32_t>().swap(pos_goal_target_stamp_);
    std::vector<int>().swap(pos_goal_target_val_);
    std::vector<std::uint32_t>().swap(disj_goal_stamp_);
    std::vector<int>().swap(disj_goal_fb_val_);
    std::vector<std::int32_t>().swap(disj_goal_win_node_);
    std::vector<int>().swap(disj_goal_win_var_);
    std::vector<int>().swap(disj_goal_win_start_);
    std::vector<int>().swap(disj_goal_win_val_);

    std::vector<HeapEntry>().swap(pq_buf_);
    std::vector<WaitingTransition>().swap(waiting_trans_);
    std::vector<WaitNode>().swap(wait_nodes_);
    std::vector<int>().swap(context_pool_);
    std::vector<std::int32_t>().swap(pending_cond_nodes_);
    std::vector<ActiveGoalNode>().swap(active_goal_nodes_);
    std::vector<int>().swap(active_disj_probs_);
    std::vector<PrefStackEntry>().swap(pref_stack_);
}

CEAHeuristic::CEAHeuristic(const Task& task,
                           const FDREncoder& fdr,
                           ResourceGuard& guard,
                           double ctor_budget_sec)
    : task_(task), fdr_(fdr) {
    const auto ctor_start = std::chrono::steady_clock::now();
    auto exceeded_ctor_budget = [&]() -> bool {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - ctor_start)
                   .count() > ctor_budget_sec;
    };

    // Eligibility check
    if (task.has_axioms() || task.has_extra_conds() ||
        fdr.num_vars() <= 0 || task.operators.size() > 500000ULL) {
        active_ = false;
        return;
    }

    num_vars_ = fdr.num_vars();
    var_domain_size_.resize(static_cast<std::size_t>(num_vars_));
    var_none_val_.resize(static_cast<std::size_t>(num_vars_));
    var_val_offset_.resize(static_cast<std::size_t>(num_vars_ + 1), 0);
    local_prob_offset_.resize(static_cast<std::size_t>(num_vars_ + 1), 0);

    std::size_t sum_d2 = 0;
    int total_vals = 0;
    for (int v = 0; v < num_vars_; ++v) {
        if ((v & 1023) == 0) guard.check_periodic();
        const int d = fdr.var_domain_size(v);
        if (d < 2 || d > kMaxDomainSize) {
            disable_and_clear();
            return;
        }
        const std::size_t d2 = static_cast<std::size_t>(d) * static_cast<std::size_t>(d);
        if (sum_d2 + d2 > kMaxSumDomainSq) {
            disable_and_clear();
            return;
        }
        var_domain_size_[static_cast<std::size_t>(v)] = d;
        var_none_val_[static_cast<std::size_t>(v)] = fdr.var_none_val(v);
        var_val_offset_[static_cast<std::size_t>(v)] = total_vals;
        local_prob_offset_[static_cast<std::size_t>(v)] = static_cast<std::uint32_t>(sum_d2);
        total_vals += d;
        sum_d2 += d2;
    }
    var_val_offset_[static_cast<std::size_t>(num_vars_)] = total_vals;
    local_prob_offset_[static_cast<std::size_t>(num_vars_)] = static_cast<std::uint32_t>(sum_d2);
    total_values_ = total_vals;
    total_nodes_ = sum_d2;

    if (guard.memory_limit_mb() > 0) {
        const std::size_t limit_bytes = guard.memory_limit_mb() * 1024ULL * 1024ULL;
        const std::size_t headroom = std::min<std::size_t>(128ULL * 1024ULL * 1024ULL, limit_bytes / 4ULL);
        const std::size_t est_node_bytes = total_nodes_ * 36ULL;
        if (guard.current_vsize_bytes() + est_node_bytes + headroom >= limit_bytes) {
            disable_and_clear();
            return;
        }
    }

    // Extract goals (goal_pos and goal_neg).
    const int n_base = fdr.num_base_facts();
    {
        std::vector<int> pos_goal_val(static_cast<std::size_t>(num_vars_), -1);
        std::vector<std::pair<int, int>> disj_neg_goals;

        for (int f : task.goal_pos) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr.fact_to_var(f);
            const int val = fdr.fact_to_val(f);
            const std::size_t uv = static_cast<std::size_t>(v);
            if (pos_goal_val[uv] >= 0) {
                if (pos_goal_val[uv] != val) {
                    contradictory_goals_ = true;
                }
            } else {
                pos_goal_val[uv] = val;
                goals_.push_back(GoalTarget{v, val, false});
            }
        }

        for (int f : task.goal_neg) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr.fact_to_var(f);
            const int val = fdr.fact_to_val(f);
            const std::size_t uv = static_cast<std::size_t>(v);
            const int d = var_domain_size_[uv];
            if (d == 2) {
                const int target_val = (var_none_val_[uv] == 0 && val == 1) ? 0 : (1 - val);
                if (pos_goal_val[uv] >= 0) {
                    if (pos_goal_val[uv] != target_val) {
                        contradictory_goals_ = true;
                    }
                } else {
                    pos_goal_val[uv] = target_val;
                    goals_.push_back(GoalTarget{v, target_val, false});
                }
            } else {
                if (pos_goal_val[uv] == val) {
                    contradictory_goals_ = true;
                }
                disj_neg_goals.emplace_back(v, val);
            }
        }

        if (!disj_neg_goals.empty()) {
            std::sort(disj_neg_goals.begin(), disj_neg_goals.end());
            disj_neg_goals.erase(std::unique(disj_neg_goals.begin(), disj_neg_goals.end()),
                                 disj_neg_goals.end());
            for (const auto& [v, fb] : disj_neg_goals) {
                goals_.push_back(GoalTarget{v, fb, true});
            }
        }
    }

    // Pass 1: Extract labeled DTG transitions from Task::operators + FDREncoder.
    std::vector<RawTrans> raw_trans;
    std::vector<RawCond> raw_conds;
    std::vector<std::uint32_t> var_raw_count(static_cast<std::size_t>(num_vars_), 0);

    std::vector<int> pre_stamp(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> pre_val(static_cast<std::size_t>(num_vars_), -1);
    std::vector<int> pre_vars;
    pre_vars.reserve(32);

    std::vector<int> ce_pre_stamp(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> ce_pre_val(static_cast<std::size_t>(num_vars_), -1);
    std::vector<int> ce_pre_vars;
    ce_pre_vars.reserve(32);

    std::vector<int> touch_stamp(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> touched_vars;
    touched_vars.reserve(32);
    std::vector<std::vector<int>> var_uadds(static_cast<std::size_t>(num_vars_));
    std::vector<std::vector<int>> var_udels(static_cast<std::size_t>(num_vars_));

    std::vector<int> ce_touch_stamp(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> ce_touched_vars;
    ce_touched_vars.reserve(16);
    std::vector<std::vector<int>> ce_adds_map(static_cast<std::size_t>(num_vars_));
    std::vector<std::vector<int>> ce_dels_map(static_cast<std::size_t>(num_vars_));

    std::vector<RawCond> combined_conds;
    combined_conds.reserve(64);

    int op_stamp = 0;
    int ce_stamp = 0;

    const int num_ops = static_cast<int>(task.operators.size());
    for (int op_id = 0; op_id < num_ops; ++op_id) {
        if ((op_id & 1023) == 0) {
            guard.check_periodic();
            if (exceeded_ctor_budget()) {
                disable_and_clear();
                return;
            }
        }
        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_id)];
        ++op_stamp;
        pre_vars.clear();
        bool op_conflict = false;

        for (int f : op.pos_pre) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr.fact_to_var(f);
            const int val = fdr.fact_to_val(f);
            const std::size_t uv = static_cast<std::size_t>(v);
            if (pre_stamp[uv] != op_stamp) {
                pre_stamp[uv] = op_stamp;
                pre_val[uv] = val;
                pre_vars.push_back(v);
            } else if (pre_val[uv] != val) {
                op_conflict = true;
                break;
            }
        }
        if (op_conflict) continue;

        for (int f : op.neg_pre) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr.fact_to_var(f);
            const int val = fdr.fact_to_val(f);
            const std::size_t uv = static_cast<std::size_t>(v);
            if (pre_stamp[uv] == op_stamp && pre_val[uv] == val) {
                op_conflict = true;
                break;
            }
            if (var_domain_size_[uv] == 2) {
                const int req = (var_none_val_[uv] == 0 && val == 1) ? 0 : (1 - val);
                if (pre_stamp[uv] != op_stamp) {
                    pre_stamp[uv] = op_stamp;
                    pre_val[uv] = req;
                    pre_vars.push_back(v);
                } else if (pre_val[uv] != req) {
                    op_conflict = true;
                    break;
                }
            }
            // For D >= 3 without conflicting pos_pre, multi-valued negative condition is soundly relaxed.
        }
        if (op_conflict) continue;

        // Collect unconditional effects.
        touched_vars.clear();
        auto note_u_var = [&](int v) {
            const std::size_t uv = static_cast<std::size_t>(v);
            if (touch_stamp[uv] != op_stamp) {
                touch_stamp[uv] = op_stamp;
                touched_vars.push_back(v);
                var_uadds[uv].clear();
                var_udels[uv].clear();
            }
        };
        for (int f : op.add_effects) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr.fact_to_var(f);
            note_u_var(v);
            var_uadds[static_cast<std::size_t>(v)].push_back(fdr.fact_to_val(f));
        }
        for (int f : op.del_effects) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr.fact_to_var(f);
            note_u_var(v);
            var_udels[static_cast<std::size_t>(v)].push_back(fdr.fact_to_val(f));
        }

        auto append_raw_trans = [&](int v, int src_val, int target_val, int ce_idx,
                                    const std::vector<RawCond>& conds_vec) -> bool {
            if (raw_trans.size() >= kMaxTransitions) return false;
            if (raw_conds.size() + conds_vec.size() > kMaxCondsAndEffs) return false;
            const std::uint32_t c_begin = static_cast<std::uint32_t>(raw_conds.size());
            raw_conds.insert(raw_conds.end(), conds_vec.begin(), conds_vec.end());
            const std::uint32_t c_end = static_cast<std::uint32_t>(raw_conds.size());
            raw_trans.push_back(RawTrans{v, src_val, target_val, op_id, ce_idx, c_begin, c_end});
            ++var_raw_count[static_cast<std::size_t>(v)];
            return true;
        };

        for (int v : touched_vars) {
            const std::size_t uv = static_cast<std::size_t>(v);
            auto& uadds = var_uadds[uv];
            auto& udels = var_udels[uv];
            std::sort(uadds.begin(), uadds.end());
            uadds.erase(std::unique(uadds.begin(), uadds.end()), uadds.end());
            std::sort(udels.begin(), udels.end());
            udels.erase(std::unique(udels.begin(), udels.end()), udels.end());

            if (!uadds.empty() && !udels.empty()) {
                std::size_t wpos = 0;
                for (int dval : udels) {
                    if (!std::binary_search(uadds.begin(), uadds.end(), dval)) {
                        udels[wpos++] = dval;
                    }
                }
                udels.resize(wpos);
            }

            combined_conds.clear();
            for (int cv : pre_vars) {
                if (cv != v) {
                    combined_conds.push_back(RawCond{cv, pre_val[static_cast<std::size_t>(cv)]});
                }
            }
            const int req_val = (pre_stamp[uv] == op_stamp) ? pre_val[uv] : -1;

            if (!uadds.empty()) {
                for (int w : uadds) {
                    if (req_val >= 0 && req_val == w) continue;
                    if (!append_raw_trans(v, req_val, w, -1, combined_conds)) {
                        disable_and_clear();
                        return;
                    }
                }
            } else {
                const int nv = var_none_val_[uv];
                if (nv >= 0 && !udels.empty()) {
                    for (int u : udels) {
                        if (u == nv) continue;
                        if (req_val >= 0 && req_val != u) continue;
                        if (!append_raw_trans(v, u, nv, -1, combined_conds)) {
                            disable_and_clear();
                            return;
                        }
                    }
                }
            }
        }

        // Process conditional effects.
        for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
            const CondEffect& ce = op.cond_effects[ci];
            if (ce.adds.empty() && ce.dels.empty()) continue;

            ++ce_stamp;
            ce_pre_vars.clear();
            bool ce_conflict = false;

            for (int f : ce.pos_cond) {
                if (f < 0 || f >= n_base) continue;
                const int v = fdr.fact_to_var(f);
                const int val = fdr.fact_to_val(f);
                const std::size_t uv = static_cast<std::size_t>(v);
                if (pre_stamp[uv] == op_stamp && pre_val[uv] != val) {
                    ce_conflict = true;
                    break;
                }
                if (ce_pre_stamp[uv] != ce_stamp) {
                    ce_pre_stamp[uv] = ce_stamp;
                    ce_pre_val[uv] = val;
                    ce_pre_vars.push_back(v);
                } else if (ce_pre_val[uv] != val) {
                    ce_conflict = true;
                    break;
                }
            }
            if (ce_conflict) continue;

            for (int f : ce.neg_cond) {
                if (f < 0 || f >= n_base) continue;
                const int v = fdr.fact_to_var(f);
                const int val = fdr.fact_to_val(f);
                const std::size_t uv = static_cast<std::size_t>(v);
                if ((pre_stamp[uv] == op_stamp && pre_val[uv] == val) ||
                    (ce_pre_stamp[uv] == ce_stamp && ce_pre_val[uv] == val)) {
                    ce_conflict = true;
                    break;
                }
                if (var_domain_size_[uv] == 2) {
                    const int req = (var_none_val_[uv] == 0 && val == 1) ? 0 : (1 - val);
                    if (pre_stamp[uv] == op_stamp && pre_val[uv] != req) {
                        ce_conflict = true;
                        break;
                    }
                    if (ce_pre_stamp[uv] != ce_stamp) {
                        ce_pre_stamp[uv] = ce_stamp;
                        ce_pre_val[uv] = req;
                        ce_pre_vars.push_back(v);
                    } else if (ce_pre_val[uv] != req) {
                        ce_conflict = true;
                        break;
                    }
                }
            }
            if (ce_conflict) continue;

            // Check negative preconditions of op against ce.pos_cond on D >= 3 variables.
            for (int f : op.neg_pre) {
                if (f < 0 || f >= n_base) continue;
                const int v = fdr.fact_to_var(f);
                const int val = fdr.fact_to_val(f);
                const std::size_t uv = static_cast<std::size_t>(v);
                if (ce_pre_stamp[uv] == ce_stamp && ce_pre_val[uv] == val) {
                    ce_conflict = true;
                    break;
                }
            }
            if (ce_conflict) continue;

            ce_touched_vars.clear();
            auto note_ce_var = [&](int v) {
                const std::size_t uv = static_cast<std::size_t>(v);
                if (ce_touch_stamp[uv] != ce_stamp) {
                    ce_touch_stamp[uv] = ce_stamp;
                    ce_touched_vars.push_back(v);
                    ce_adds_map[uv].clear();
                    ce_dels_map[uv].clear();
                }
            };
            for (int f : ce.adds) {
                if (f < 0 || f >= n_base) continue;
                const int v = fdr.fact_to_var(f);
                note_ce_var(v);
                ce_adds_map[static_cast<std::size_t>(v)].push_back(fdr.fact_to_val(f));
            }
            for (int f : ce.dels) {
                if (f < 0 || f >= n_base) continue;
                const int v = fdr.fact_to_var(f);
                note_ce_var(v);
                ce_dels_map[static_cast<std::size_t>(v)].push_back(fdr.fact_to_val(f));
            }

            for (int v : ce_touched_vars) {
                const std::size_t uv = static_cast<std::size_t>(v);
                auto& cadds = ce_adds_map[uv];
                auto& cdels = ce_dels_map[uv];
                std::sort(cadds.begin(), cadds.end());
                cadds.erase(std::unique(cadds.begin(), cadds.end()), cadds.end());
                std::sort(cdels.begin(), cdels.end());
                cdels.erase(std::unique(cdels.begin(), cdels.end()), cdels.end());

                const bool has_uadds = (touch_stamp[uv] == op_stamp && !var_uadds[uv].empty());
                if (!cdels.empty() && (!cadds.empty() || has_uadds)) {
                    std::size_t wpos = 0;
                    for (int dval : cdels) {
                        if (!std::binary_search(cadds.begin(), cadds.end(), dval) &&
                            (!has_uadds ||
                             !std::binary_search(var_uadds[uv].begin(), var_uadds[uv].end(), dval))) {
                            cdels[wpos++] = dval;
                        }
                    }
                    cdels.resize(wpos);
                }

                combined_conds.clear();
                for (int cv : pre_vars) {
                    if (cv != v) {
                        combined_conds.push_back(RawCond{cv, pre_val[static_cast<std::size_t>(cv)]});
                    }
                }
                for (int cv : ce_pre_vars) {
                    if (cv != v && pre_stamp[static_cast<std::size_t>(cv)] != op_stamp) {
                        combined_conds.push_back(RawCond{cv, ce_pre_val[static_cast<std::size_t>(cv)]});
                    }
                }

                int req_val = -1;
                if (pre_stamp[uv] == op_stamp) {
                    req_val = pre_val[uv];
                } else if (ce_pre_stamp[uv] == ce_stamp) {
                    req_val = ce_pre_val[uv];
                }

                if (!cadds.empty()) {
                    for (int w : cadds) {
                        if (req_val >= 0 && req_val == w) continue;
                        if (!append_raw_trans(v, req_val, w, static_cast<int>(ci), combined_conds)) {
                            disable_and_clear();
                            return;
                        }
                    }
                } else if (!has_uadds) {
                    const int nv = var_none_val_[uv];
                    if (nv >= 0 && !cdels.empty()) {
                        for (int u : cdels) {
                            if (u == nv) continue;
                            if (req_val >= 0 && req_val != u) continue;
                            if (!append_raw_trans(v, u, nv, static_cast<int>(ci), combined_conds)) {
                                disable_and_clear();
                                return;
                            }
                        }
                    }
                }
            }
        }
    }

    // Release Pass-1 per-var scratch maps before Pass 2.
    std::vector<std::vector<int>>().swap(var_uadds);
    std::vector<std::vector<int>>().swap(var_udels);
    std::vector<std::vector<int>>().swap(ce_adds_map);
    std::vector<std::vector<int>>().swap(ce_dels_map);

    // Group raw transitions by variable v via CSR.
    std::vector<std::uint32_t> var_raw_offsets(static_cast<std::size_t>(num_vars_ + 1), 0);
    for (int v = 0; v < num_vars_; ++v) {
        var_raw_offsets[static_cast<std::size_t>(v + 1)] =
            var_raw_offsets[static_cast<std::size_t>(v)] + var_raw_count[static_cast<std::size_t>(v)];
    }
    std::vector<std::uint32_t> var_raw_indices(raw_trans.size(), 0);
    {
        std::vector<std::uint32_t> wpos = var_raw_offsets;
        for (std::uint32_t ti = 0; ti < static_cast<std::uint32_t>(raw_trans.size()); ++ti) {
            const int v = raw_trans[ti].var;
            var_raw_indices[wpos[static_cast<std::size_t>(v)]++] = ti;
        }
    }

    // Count specific transitions per (v, src_val) and wildcard transitions per v.
    specific_offsets_.assign(static_cast<std::size_t>(total_values_ + 1), 0);
    wildcard_offsets_.assign(static_cast<std::size_t>(num_vars_ + 1), 0);
    std::size_t num_specific = 0;
    std::size_t num_wildcard = 0;
    for (const RawTrans& rt : raw_trans) {
        if (rt.src_val >= 0) {
            const int val_id = var_val_offset_[static_cast<std::size_t>(rt.var)] + rt.src_val;
            ++specific_offsets_[static_cast<std::size_t>(val_id + 1)];
            ++num_specific;
        } else {
            ++wildcard_offsets_[static_cast<std::size_t>(rt.var + 1)];
            ++num_wildcard;
        }
    }
    for (int i = 0; i < total_values_; ++i) {
        specific_offsets_[static_cast<std::size_t>(i + 1)] +=
            specific_offsets_[static_cast<std::size_t>(i)];
    }
    for (int v = 0; v < num_vars_; ++v) {
        wildcard_offsets_[static_cast<std::size_t>(v + 1)] +=
            wildcard_offsets_[static_cast<std::size_t>(v)];
    }

    transitions_.resize(num_specific);
    wildcard_transitions_.resize(num_wildcard);
    std::vector<std::uint32_t> spec_write = specific_offsets_;
    std::vector<std::uint32_t> wild_write = wildcard_offsets_;

    // Pass 2: Build preds(v), final conds_, and side_effs_ restricted to preds(v).
    preds_offset_.assign(static_cast<std::size_t>(num_vars_ + 1), 0);
    conds_.reserve(raw_conds.size());

    std::vector<int> var_pred_stamp(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> var_pred_slot(static_cast<std::size_t>(num_vars_), -1);
    std::vector<int> v_preds;

    std::vector<int> se_stamp(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> se_add_val(static_cast<std::size_t>(num_vars_), -1);
    std::vector<std::vector<int>> se_dels;
    std::vector<int> se_preds;
    int se_cur_stamp = 0;

    for (int v = 0; v < num_vars_; ++v) {
        if ((v & 255) == 0) {
            guard.check_periodic();
            if (exceeded_ctor_budget()) {
                disable_and_clear();
                return;
            }
        }
        const int pred_mark = v + 1;
        v_preds.clear();

        const std::uint32_t r_begin = var_raw_offsets[static_cast<std::size_t>(v)];
        const std::uint32_t r_end = var_raw_offsets[static_cast<std::size_t>(v + 1)];
        for (std::uint32_t ri = r_begin; ri < r_end; ++ri) {
            const RawTrans& rt = raw_trans[var_raw_indices[ri]];
            for (std::uint32_t ci = rt.cond_begin; ci < rt.cond_end; ++ci) {
                const int cv = raw_conds[ci].var;
                if (var_pred_stamp[static_cast<std::size_t>(cv)] != pred_mark) {
                    var_pred_stamp[static_cast<std::size_t>(cv)] = pred_mark;
                    var_pred_slot[static_cast<std::size_t>(cv)] = static_cast<int>(v_preds.size());
                    v_preds.push_back(cv);
                }
            }
        }

        preds_list_.insert(preds_list_.end(), v_preds.begin(), v_preds.end());
        preds_offset_[static_cast<std::size_t>(v + 1)] = static_cast<int>(preds_list_.size());

        const int num_preds = static_cast<int>(v_preds.size());
        if (static_cast<int>(se_dels.size()) < num_preds) {
            se_dels.resize(static_cast<std::size_t>(num_preds));
        }

        for (std::uint32_t ri = r_begin; ri < r_end; ++ri) {
            if ((ri & 1023U) == 0U) {
                guard.check_periodic();
                if (exceeded_ctor_budget()) {
                    disable_and_clear();
                    return;
                }
            }
            const RawTrans& rt = raw_trans[var_raw_indices[ri]];

            const std::uint32_t c_begin = static_cast<std::uint32_t>(conds_.size());
            for (std::uint32_t ci = rt.cond_begin; ci < rt.cond_end; ++ci) {
                const RawCond& rc = raw_conds[ci];
                conds_.push_back(Cond{var_pred_slot[static_cast<std::size_t>(rc.var)], rc.val});
            }
            const std::uint32_t c_end = static_cast<std::uint32_t>(conds_.size());

            const std::uint32_t e_begin = static_cast<std::uint32_t>(side_effs_.size());
            if (num_preds > 0) {
                ++se_cur_stamp;
                se_preds.clear();
                const GroundOperator& op = task.operators[static_cast<std::size_t>(rt.op_id)];

                auto note_se_pred = [&](int cv) -> int {
                    if (var_pred_stamp[static_cast<std::size_t>(cv)] != pred_mark) return -1;
                    const int slot = var_pred_slot[static_cast<std::size_t>(cv)];
                    if (se_stamp[static_cast<std::size_t>(slot)] != se_cur_stamp) {
                        se_stamp[static_cast<std::size_t>(slot)] = se_cur_stamp;
                        se_add_val[static_cast<std::size_t>(slot)] = -1;
                        se_dels[static_cast<std::size_t>(slot)].clear();
                        se_preds.push_back(slot);
                    }
                    return slot;
                };

                for (int f : op.add_effects) {
                    if (f < 0 || f >= n_base) continue;
                    const int slot = note_se_pred(fdr.fact_to_var(f));
                    if (slot >= 0) {
                        se_add_val[static_cast<std::size_t>(slot)] = fdr.fact_to_val(f);
                    }
                }
                for (int f : op.del_effects) {
                    if (f < 0 || f >= n_base) continue;
                    const int slot = note_se_pred(fdr.fact_to_var(f));
                    if (slot >= 0) {
                        se_dels[static_cast<std::size_t>(slot)].push_back(fdr.fact_to_val(f));
                    }
                }
                if (rt.ce_idx >= 0) {
                    const CondEffect& ce = op.cond_effects[static_cast<std::size_t>(rt.ce_idx)];
                    for (int f : ce.adds) {
                        if (f < 0 || f >= n_base) continue;
                        const int slot = note_se_pred(fdr.fact_to_var(f));
                        if (slot >= 0) {
                            se_add_val[static_cast<std::size_t>(slot)] = fdr.fact_to_val(f);
                        }
                    }
                    for (int f : ce.dels) {
                        if (f < 0 || f >= n_base) continue;
                        const int slot = note_se_pred(fdr.fact_to_var(f));
                        if (slot >= 0) {
                            se_dels[static_cast<std::size_t>(slot)].push_back(fdr.fact_to_val(f));
                        }
                    }
                }

                for (int slot : se_preds) {
                    const int cv = v_preds[static_cast<std::size_t>(slot)];
                    const int add_v = se_add_val[static_cast<std::size_t>(slot)];
                    if (add_v >= 0) {
                        side_effs_.push_back(SideEff{slot, -1, add_v});
                    } else {
                        const int nv = var_none_val_[static_cast<std::size_t>(cv)];
                        if (nv >= 0) {
                            auto& dels = se_dels[static_cast<std::size_t>(slot)];
                            if (dels.size() > 1) {
                                std::sort(dels.begin(), dels.end());
                                dels.erase(std::unique(dels.begin(), dels.end()), dels.end());
                            }
                            for (int dval : dels) {
                                if (dval != nv) {
                                    side_effs_.push_back(SideEff{slot, dval, nv});
                                }
                            }
                        }
                    }
                }

                if (conds_.size() + side_effs_.size() > kMaxCondsAndEffs) {
                    disable_and_clear();
                    return;
                }
            }
            const std::uint32_t e_end = static_cast<std::uint32_t>(side_effs_.size());

            Transition tr{rt.op_id, rt.target_val, c_begin, c_end, e_begin, e_end};
            if (rt.src_val >= 0) {
                const int val_id = var_val_offset_[static_cast<std::size_t>(v)] + rt.src_val;
                transitions_[spec_write[static_cast<std::size_t>(val_id)]++] = tr;
            } else {
                wildcard_transitions_[wild_write[static_cast<std::size_t>(v)]++] = tr;
            }
        }
    }

    // Free construction temporaries before allocating runtime arrays.
    std::vector<RawTrans>().swap(raw_trans);
    std::vector<RawCond>().swap(raw_conds);
    std::vector<std::uint32_t>().swap(var_raw_offsets);
    std::vector<std::uint32_t>().swap(var_raw_indices);

    if (exceeded_ctor_budget()) {
        disable_and_clear();
        return;
    }

    if (guard.memory_limit_mb() > 0) {
        const std::size_t limit_bytes = guard.memory_limit_mb() * 1024ULL * 1024ULL;
        const std::size_t headroom = std::min<std::size_t>(128ULL * 1024ULL * 1024ULL, limit_bytes / 4ULL);
        const std::size_t est_runtime_bytes = total_nodes_ * 32ULL;
        if (guard.current_vsize_bytes() + est_runtime_bytes + headroom >= limit_bytes) {
            disable_and_clear();
            return;
        }
    }

    // Allocate per-evaluation tables.
    scratch_packed_.assign(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
    problem_init_stamp_.assign(static_cast<std::size_t>(total_values_), 0U);
    node_dist_.resize(total_nodes_);
    waiter_head_.resize(total_nodes_);
    best_parent_.resize(total_nodes_);
    best_trans_.resize(total_nodes_);
    settled_stamp_.assign(total_nodes_, 0U);
    context_offset_.resize(total_nodes_);
    visited_pref_stamp_.assign(total_nodes_, 0U);
    op_pref_stamp_.assign(task.operators.size(), 0U);

    pos_goal_target_stamp_.assign(static_cast<std::size_t>(total_values_), 0U);
    pos_goal_target_val_.assign(static_cast<std::size_t>(total_values_), -1);
    disj_goal_stamp_.assign(static_cast<std::size_t>(total_values_), 0U);
    disj_goal_fb_val_.assign(static_cast<std::size_t>(total_values_), -1);
    disj_goal_win_node_.assign(static_cast<std::size_t>(total_values_), -1);
    disj_goal_win_var_.assign(static_cast<std::size_t>(total_values_), 0);
    disj_goal_win_start_.assign(static_cast<std::size_t>(total_values_), 0);
    disj_goal_win_val_.assign(static_cast<std::size_t>(total_values_), 0);

    pq_buf_.reserve(512);
    waiting_trans_.reserve(512);
    wait_nodes_.reserve(1024);
    context_pool_.reserve(4096);
    pending_cond_nodes_.reserve(32);
    active_goal_nodes_.reserve(goals_.size());
    active_disj_probs_.reserve(goals_.size());
    pref_stack_.reserve(128);

    active_ = true;
}

std::int32_t CEAHeuristic::ensure_problem_initialized(int v,
                                                      int start_val,
                                                      const std::uint64_t* packed_state) {
    const int prob_id = var_val_offset_[static_cast<std::size_t>(v)] + start_val;
    const std::int32_t prob_base =
        static_cast<std::int32_t>(local_prob_offset_[static_cast<std::size_t>(v)]) +
        start_val * var_domain_size_[static_cast<std::size_t>(v)];
    if (problem_init_stamp_[static_cast<std::size_t>(prob_id)] == eval_stamp_) {
        return prob_base;
    }

    const int p_begin = preds_offset_[static_cast<std::size_t>(v)];
    const int p_end = preds_offset_[static_cast<std::size_t>(v + 1)];
    const int num_preds = p_end - p_begin;
    if (context_pool_.size() + static_cast<std::size_t>(num_preds) > kMaxEvalContextInts) {
        return -1;
    }

    problem_init_stamp_[static_cast<std::size_t>(prob_id)] = eval_stamp_;

    const int d = var_domain_size_[static_cast<std::size_t>(v)];
    for (int u = 0; u < d; ++u) {
        const std::size_t idx = static_cast<std::size_t>(prob_base + u);
        node_dist_[idx] = kInfCost;
        waiter_head_[idx] = -1;
        best_parent_[idx] = -1;
        best_trans_[idx] = -1;
        settled_stamp_[idx] = 0U;
        visited_pref_stamp_[idx] = 0U;
    }

    const std::int32_t start_node = prob_base + start_val;
    node_dist_[static_cast<std::size_t>(start_node)] = 0;

    // Initialize start_node context from current state packed_state.
    if (num_preds > 0) {
        const std::int32_t ctx_off = static_cast<std::int32_t>(context_pool_.size());
        context_offset_[static_cast<std::size_t>(start_node)] = ctx_off;
        context_pool_.resize(static_cast<std::size_t>(ctx_off + num_preds));
        for (int i = 0; i < num_preds; ++i) {
            const int cv = preds_list_[static_cast<std::size_t>(p_begin + i)];
            context_pool_[static_cast<std::size_t>(ctx_off + i)] =
                fdr_.read_var_packed(packed_state, cv);
        }
    }

    pq_buf_.push_back(HeapEntry{0, start_node, v,
                                static_cast<std::int16_t>(start_val),
                                static_cast<std::int16_t>(start_val)});
    std::push_heap(pq_buf_.begin(), pq_buf_.end(), std::greater<HeapEntry>{});

    return prob_base;
}

bool CEAHeuristic::materialize_context(int v, std::int32_t u_node) {
    const int p_begin = preds_offset_[static_cast<std::size_t>(v)];
    const int p_end = preds_offset_[static_cast<std::size_t>(v + 1)];
    const int num_preds = p_end - p_begin;
    if (num_preds <= 0) return true;

    if (context_pool_.size() + static_cast<std::size_t>(num_preds) > kMaxEvalContextInts) {
        return false;
    }

    const std::int32_t parent_node = best_parent_[static_cast<std::size_t>(u_node)];
    const std::int32_t enc_t = best_trans_[static_cast<std::size_t>(u_node)];
    const std::int32_t parent_ctx_off = context_offset_[static_cast<std::size_t>(parent_node)];
    const std::int32_t u_ctx_off = static_cast<std::int32_t>(context_pool_.size());
    context_offset_[static_cast<std::size_t>(u_node)] = u_ctx_off;
    context_pool_.resize(static_cast<std::size_t>(u_ctx_off + num_preds));

    for (int i = 0; i < num_preds; ++i) {
        context_pool_[static_cast<std::size_t>(u_ctx_off + i)] =
            context_pool_[static_cast<std::size_t>(parent_ctx_off + i)];
    }

    const Transition& tr = (enc_t >= 0)
                               ? transitions_[static_cast<std::size_t>(enc_t)]
                               : wildcard_transitions_[static_cast<std::size_t>(-2 - enc_t)];
    for (std::uint32_t ci = tr.cond_begin; ci < tr.cond_end; ++ci) {
        const Cond& c = conds_[ci];
        context_pool_[static_cast<std::size_t>(u_ctx_off + c.pred_idx)] = c.val;
    }
    for (std::uint32_t ei = tr.eff_begin; ei < tr.eff_end; ++ei) {
        const SideEff& se = side_effs_[ei];
        int& slot_val = context_pool_[static_cast<std::size_t>(u_ctx_off + se.pred_idx)];
        if (se.match_val < 0 || slot_val == se.match_val) {
            slot_val = se.new_val;
        }
    }
    return true;
}

void CEAHeuristic::relax_target(std::int32_t target_node,
                                std::int32_t source_node,
                                std::int32_t enc_trans_idx,
                                std::int64_t new_cost,
                                int target_var,
                                int target_start_val,
                                int target_val) {
    const std::size_t t_idx = static_cast<std::size_t>(target_node);
    if (settled_stamp_[t_idx] == eval_stamp_) return;
    if (new_cost < node_dist_[t_idx]) {
        node_dist_[t_idx] = new_cost;
        best_parent_[t_idx] = source_node;
        best_trans_[t_idx] = enc_trans_idx;
        pq_buf_.push_back(HeapEntry{new_cost, target_node, target_var,
                                    static_cast<std::int16_t>(target_start_val),
                                    static_cast<std::int16_t>(target_val)});
        std::push_heap(pq_buf_.begin(), pq_buf_.end(), std::greater<HeapEntry>{});
    }
}

double CEAHeuristic::evaluate(const WorkingState& ws,
                              const std::uint64_t* packed_state,
                              ResourceGuard& guard,
                              std::vector<int>& out_pref_ops) {
    out_pref_ops.clear();
    if (!active_) {
        return 0.0;
    }
    if (contradictory_goals_) {
        return DEAD_END;
    }
    if (goals_.empty()) {
        return 0.0;
    }

    if (packed_state == nullptr) {
        fdr_.pack(ws, scratch_packed_.data());
        packed_state = scratch_packed_.data();
    }

    if (++eval_stamp_ == 0U) {
        std::fill(problem_init_stamp_.begin(), problem_init_stamp_.end(), 0U);
        std::fill(settled_stamp_.begin(), settled_stamp_.end(), 0U);
        std::fill(visited_pref_stamp_.begin(), visited_pref_stamp_.end(), 0U);
        std::fill(op_pref_stamp_.begin(), op_pref_stamp_.end(), 0U);
        std::fill(pos_goal_target_stamp_.begin(), pos_goal_target_stamp_.end(), 0U);
        std::fill(disj_goal_stamp_.begin(), disj_goal_stamp_.end(), 0U);
        eval_stamp_ = 1U;
    }

    pq_buf_.clear();
    waiting_trans_.clear();
    wait_nodes_.clear();
    context_pool_.clear();
    active_goal_nodes_.clear();
    active_disj_probs_.clear();
    pref_stack_.clear();

    int remaining_goals = 0;

    for (const GoalTarget& gt : goals_) {
        const int cur_val = fdr_.read_var_packed(packed_state, gt.var);
        if (!gt.is_neg_disj) {
            if (cur_val == gt.val) continue;
            const std::int32_t prob_base = ensure_problem_initialized(gt.var, cur_val, packed_state);
            if (prob_base < 0) {
                disable_and_clear();
                out_pref_ops.clear();
                return 0.0;
            }
            const std::int32_t target_node = prob_base + gt.val;
            const int prob_id = var_val_offset_[static_cast<std::size_t>(gt.var)] + cur_val;
            pos_goal_target_stamp_[static_cast<std::size_t>(prob_id)] = eval_stamp_;
            pos_goal_target_val_[static_cast<std::size_t>(prob_id)] = gt.val;
            active_goal_nodes_.push_back(ActiveGoalNode{target_node, gt.var, cur_val, gt.val});
            ++remaining_goals;
        } else {
            if (cur_val != gt.val) continue;
            if (ensure_problem_initialized(gt.var, cur_val, packed_state) < 0) {
                disable_and_clear();
                out_pref_ops.clear();
                return 0.0;
            }
            const int prob_id = var_val_offset_[static_cast<std::size_t>(gt.var)] + cur_val;
            disj_goal_stamp_[static_cast<std::size_t>(prob_id)] = eval_stamp_;
            disj_goal_fb_val_[static_cast<std::size_t>(prob_id)] = gt.val;
            disj_goal_win_node_[static_cast<std::size_t>(prob_id)] = -1;
            active_disj_probs_.push_back(prob_id);
            ++remaining_goals;
        }
    }

    if (remaining_goals == 0) {
        return 0.0;
    }

    std::uint64_t pop_count = 0;
    while (!pq_buf_.empty() && remaining_goals > 0) {
        if ((++pop_count & 4095ULL) == 0ULL) {
            guard.check_periodic();
        }
        std::pop_heap(pq_buf_.begin(), pq_buf_.end(), std::greater<HeapEntry>{});
        const HeapEntry top = pq_buf_.back();
        pq_buf_.pop_back();

        const std::int32_t u_node = top.local_node;
        const std::size_t u_idx = static_cast<std::size_t>(u_node);
        if (settled_stamp_[u_idx] == eval_stamp_) {
            continue;
        }
        const std::int64_t u_dist = top.dist;
        if (u_dist != node_dist_[u_idx]) {
            continue;
        }
        settled_stamp_[u_idx] = eval_stamp_;

        const int v = top.var;
        const int start_val = top.start_val;
        const int u = top.val;
        const std::size_t uv = static_cast<std::size_t>(v);
        const std::size_t prob_id =
            static_cast<std::size_t>(var_val_offset_[uv] + start_val);

        if (pos_goal_target_stamp_[prob_id] == eval_stamp_ &&
            u == pos_goal_target_val_[prob_id]) {
            pos_goal_target_stamp_[prob_id] = 0U;
            --remaining_goals;
        }
        if (disj_goal_stamp_[prob_id] == eval_stamp_ &&
            u != disj_goal_fb_val_[prob_id]) {
            disj_goal_stamp_[prob_id] = 0U;
            disj_goal_win_node_[prob_id] = u_node;
            disj_goal_win_var_[prob_id] = v;
            disj_goal_win_start_[prob_id] = start_val;
            disj_goal_win_val_[prob_id] = u;
            --remaining_goals;
        }
        if (remaining_goals == 0) {
            break;
        }

        // Wake up any transitions waiting on u_node.
        std::int32_t w_idx = waiter_head_[u_idx];
        waiter_head_[u_idx] = -1;
        while (w_idx >= 0) {
            const WaitNode wn = wait_nodes_[static_cast<std::size_t>(w_idx)];
            w_idx = wn.next;
            WaitingTransition& wt = waiting_trans_[static_cast<std::size_t>(wn.wt_idx)];
            wt.total_cost = saturating_add(wt.total_cost, u_dist, kInfCost);
            if (--wt.remaining_unsat == 0) {
                relax_target(wt.target_node, wt.source_node, wt.trans_idx, wt.total_cost,
                             wt.target_var, wt.target_start_val, wt.target_val);
            }
        }

        // Materialize u_node's context lazily if u != start_val.
        const int p_begin = preds_offset_[uv];
        const int p_end = preds_offset_[uv + 1];
        const int num_preds = p_end - p_begin;
        if (num_preds > 0 && u != start_val) {
            if (!materialize_context(v, u_node)) {
                disable_and_clear();
                out_pref_ops.clear();
                return 0.0;
            }
        }
        const std::int32_t u_ctx_off = (num_preds > 0) ? context_offset_[u_idx] : -1;
        const std::int32_t prob_base =
            static_cast<std::int32_t>(local_prob_offset_[uv]) + start_val * var_domain_size_[uv];

        auto process_transition = [&](const Transition& tr,
                                      std::int32_t enc_trans_idx,
                                      bool is_wildcard) -> bool {
            if (is_wildcard && tr.target_val == u) return true;
            if (is_wildcard && u != start_val && tr.cond_begin == tr.cond_end) return true;

            const std::int32_t target_node = prob_base + tr.target_val;
            const std::size_t t_idx = static_cast<std::size_t>(target_node);
            if (settled_stamp_[t_idx] == eval_stamp_) return true;
            if (u_dist + 1 >= node_dist_[t_idx]) return true;

            if (tr.cond_begin == tr.cond_end) {
                relax_target(target_node, u_node, enc_trans_idx, u_dist + 1,
                             v, start_val, tr.target_val);
                return true;
            }

            std::int64_t cond_sum = 0;
            pending_cond_nodes_.clear();

            for (std::uint32_t ci = tr.cond_begin; ci < tr.cond_end; ++ci) {
                const Cond& c = conds_[ci];
                const int cv = preds_list_[static_cast<std::size_t>(p_begin + c.pred_idx)];
                const int ctx_val = context_pool_[static_cast<std::size_t>(u_ctx_off + c.pred_idx)];
                if (ctx_val == c.val) continue;

                const std::int32_t c_prob_base =
                    ensure_problem_initialized(cv, ctx_val, packed_state);
                if (c_prob_base < 0) {
                    return false;
                }
                const std::int32_t c_node = c_prob_base + c.val;
                const std::size_t c_idx = static_cast<std::size_t>(c_node);
                if (settled_stamp_[c_idx] == eval_stamp_) {
                    cond_sum = saturating_add(cond_sum, node_dist_[c_idx], kInfCost);
                } else {
                    pending_cond_nodes_.push_back(c_node);
                }
            }

            const std::int64_t base_total = saturating_add(u_dist + 1, cond_sum, kInfCost);
            if (base_total >= node_dist_[t_idx]) return true;

            if (pending_cond_nodes_.empty()) {
                relax_target(target_node, u_node, enc_trans_idx, base_total,
                             v, start_val, tr.target_val);
                return true;
            }

            if (wait_nodes_.size() + pending_cond_nodes_.size() > kMaxEvalWaitNodes) {
                return false;
            }

            const std::int32_t wt_idx = static_cast<std::int32_t>(waiting_trans_.size());
            waiting_trans_.push_back(WaitingTransition{
                target_node, u_node, enc_trans_idx, v,
                static_cast<std::int16_t>(start_val),
                static_cast<std::int16_t>(tr.target_val),
                base_total,
                static_cast<std::int32_t>(pending_cond_nodes_.size())});

            for (std::int32_t c_node : pending_cond_nodes_) {
                const std::int32_t wn_idx = static_cast<std::int32_t>(wait_nodes_.size());
                wait_nodes_.push_back(WaitNode{wt_idx, waiter_head_[static_cast<std::size_t>(c_node)]});
                waiter_head_[static_cast<std::size_t>(c_node)] = wn_idx;
            }
            return true;
        };

        const std::size_t val_id = static_cast<std::size_t>(var_val_offset_[uv] + u);
        const std::uint32_t s_begin = specific_offsets_[val_id];
        const std::uint32_t s_end = specific_offsets_[val_id + 1];
        for (std::uint32_t ti = s_begin; ti < s_end; ++ti) {
            if (!process_transition(transitions_[ti], static_cast<std::int32_t>(ti), false)) {
                disable_and_clear();
                out_pref_ops.clear();
                return 0.0;
            }
        }

        const std::uint32_t w_begin = wildcard_offsets_[uv];
        const std::uint32_t w_end = wildcard_offsets_[uv + 1];
        for (std::uint32_t wi = w_begin; wi < w_end; ++wi) {
            if (!process_transition(wildcard_transitions_[wi], -2 - static_cast<std::int32_t>(wi), true)) {
                disable_and_clear();
                out_pref_ops.clear();
                return 0.0;
            }
        }
    }

    // Sum goal costs and check reachability.
    std::int64_t total_h = 0;
    for (const ActiveGoalNode& ag : active_goal_nodes_) {
        const std::size_t idx = static_cast<std::size_t>(ag.local_node);
        if (settled_stamp_[idx] != eval_stamp_ || node_dist_[idx] >= kInfCost) {
            return DEAD_END;
        }
        total_h = saturating_add(total_h, node_dist_[idx], kInfCost);
        if (total_h >= kInfCost) {
            return DEAD_END;
        }
    }
    for (int prob_id : active_disj_probs_) {
        const std::int32_t win_node = disj_goal_win_node_[static_cast<std::size_t>(prob_id)];
        if (win_node < 0 ||
            settled_stamp_[static_cast<std::size_t>(win_node)] != eval_stamp_ ||
            node_dist_[static_cast<std::size_t>(win_node)] >= kInfCost) {
            return DEAD_END;
        }
        total_h = saturating_add(total_h, node_dist_[static_cast<std::size_t>(win_node)], kInfCost);
        if (total_h >= kInfCost) {
            return DEAD_END;
        }
    }

    // Extract preferred operators by tracing back shortest paths to goals.
    for (const ActiveGoalNode& ag : active_goal_nodes_) {
        const std::size_t idx = static_cast<std::size_t>(ag.local_node);
        if (visited_pref_stamp_[idx] != eval_stamp_) {
            visited_pref_stamp_[idx] = eval_stamp_;
            pref_stack_.push_back(PrefStackEntry{ag.local_node, ag.var, ag.start_val, ag.val});
        }
    }
    for (int prob_id : active_disj_probs_) {
        const std::size_t p_idx = static_cast<std::size_t>(prob_id);
        const std::int32_t win_node = disj_goal_win_node_[p_idx];
        if (visited_pref_stamp_[static_cast<std::size_t>(win_node)] != eval_stamp_) {
            visited_pref_stamp_[static_cast<std::size_t>(win_node)] = eval_stamp_;
            pref_stack_.push_back(PrefStackEntry{
                win_node, disj_goal_win_var_[p_idx],
                disj_goal_win_start_[p_idx], disj_goal_win_val_[p_idx]});
        }
    }

    while (!pref_stack_.empty()) {
        const PrefStackEntry cur_g = pref_stack_.back();
        pref_stack_.pop_back();

        const int v = cur_g.var;
        const int start_val = cur_g.start_val;
        const std::size_t uv = static_cast<std::size_t>(v);
        const std::int32_t start_node =
            static_cast<std::int32_t>(local_prob_offset_[uv]) + start_val * var_domain_size_[uv] + start_val;
        const int preds_base = preds_offset_[uv];

        std::int32_t curr = cur_g.local_node;
        while (curr != start_node) {
            const std::size_t c_idx = static_cast<std::size_t>(curr);
            const std::int32_t parent = best_parent_[c_idx];
            const std::int32_t enc_t = best_trans_[c_idx];
            if (parent < 0 || enc_t == -1) break;

            const Transition& tr = (enc_t >= 0)
                                       ? transitions_[static_cast<std::size_t>(enc_t)]
                                       : wildcard_transitions_[static_cast<std::size_t>(-2 - enc_t)];
            bool all_conds_hold_in_s0 = true;
            if (tr.cond_begin < tr.cond_end) {
                const std::int32_t p_ctx_off = context_offset_[static_cast<std::size_t>(parent)];
                for (std::uint32_t ci = tr.cond_begin; ci < tr.cond_end; ++ci) {
                    const Cond& c = conds_[ci];
                    const int cv = preds_list_[static_cast<std::size_t>(preds_base + c.pred_idx)];
                    if (fdr_.read_var_packed(packed_state, cv) != c.val) {
                        all_conds_hold_in_s0 = false;
                    }
                    const int ctx_val = context_pool_[static_cast<std::size_t>(p_ctx_off + c.pred_idx)];
                    if (ctx_val != c.val) {
                        const std::size_t ucv = static_cast<std::size_t>(cv);
                        const std::int32_t c_node =
                            static_cast<std::int32_t>(local_prob_offset_[ucv]) +
                            ctx_val * var_domain_size_[ucv] + c.val;
                        if (visited_pref_stamp_[static_cast<std::size_t>(c_node)] != eval_stamp_) {
                            visited_pref_stamp_[static_cast<std::size_t>(c_node)] = eval_stamp_;
                            pref_stack_.push_back(PrefStackEntry{c_node, cv, ctx_val, c.val});
                        }
                    }
                }
            }

            const int op_id = tr.op_id;
            if (all_conds_hold_in_s0 &&
                op_pref_stamp_[static_cast<std::size_t>(op_id)] != eval_stamp_ &&
                task_.is_applicable(task_.operators[static_cast<std::size_t>(op_id)], ws)) {
                op_pref_stamp_[static_cast<std::size_t>(op_id)] = eval_stamp_;
                out_pref_ops.push_back(op_id);
            }

            curr = parent;
            if (curr == start_node) break;
            if (visited_pref_stamp_[static_cast<std::size_t>(curr)] == eval_stamp_) break;
            visited_pref_stamp_[static_cast<std::size_t>(curr)] = eval_stamp_;
        }
    }

    return static_cast<double>(total_h);
}

} // namespace autoplan
