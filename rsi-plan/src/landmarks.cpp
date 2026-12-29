#include "landmarks.hpp"

#include "fdr.hpp"
#include "h2_mutexes.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstring>
#include <limits>
#include <string_view>
#include <unordered_map>

namespace autoplan {

namespace {

constexpr int kMaxLandmarks = 16384;
constexpr std::size_t kMaxFactsForLandmarks = 200000;
constexpr std::size_t kMaxOpsForLandmarks = 500000;
constexpr std::size_t kMaxOpsForLandmarksV30Strips = 900000;
constexpr std::size_t kMaxRopsForLandmarks = 1500000;
constexpr std::uint8_t kMaxDisjFactsV30 = 36;
constexpr double kDiscoveryTimeBudgetSmallSec = 1.5;
constexpr double kDiscoveryTimeBudgetLargeSec = 1.5;
constexpr double kDiscoveryTimeBudgetLargeV17Sec = 0.8;

struct LRop {
    int parent_op_id = -1;
    int ce_idx = -1;
    int extra_cond = -1;
    int extra_cond2 = -1;
    bool ce_has_overridable_del = false;
    std::vector<int> pos_pre;
    std::vector<int> adds;
};

struct FactKey {
    std::array<int, 8> facts{};
    std::vector<int> extra_facts; // non-empty iff len > 8
    std::uint8_t len = 0;

    int fact_at(std::uint8_t k) const noexcept {
        return (k < 8) ? facts[k] : extra_facts[static_cast<std::size_t>(k - 8)];
    }

    void push_fact(int f) {
        if (len < 8) {
            facts[len] = f;
        } else {
            extra_facts.push_back(f);
        }
        ++len;
    }

    bool operator==(const FactKey& other) const noexcept {
        if (len != other.len) return false;
        const std::uint8_t inline_n = (len < 8) ? len : static_cast<std::uint8_t>(8);
        for (std::uint8_t i = 0; i < inline_n; ++i) {
            if (facts[i] != other.facts[i]) return false;
        }
        if (len > 8) {
            return extra_facts == other.extra_facts;
        }
        return true;
    }
};

struct FactKeyHash {
    std::size_t operator()(const FactKey& k) const noexcept {
        std::uint64_t h = k.len;
        for (std::uint8_t i = 0; i < k.len; ++i) {
            std::uint64_t u =
                static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.fact_at(i)));
            u = (u ^ (u >> 16)) * 0x45d9f3bULL;
            h ^= u + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        }
        return static_cast<std::size_t>(h);
    }
};

std::string_view extract_pred_name(const std::string& fact_name) {
    if (fact_name.empty()) return {};
    std::size_t start = (fact_name[0] == '(') ? 1 : 0;
    std::size_t end = start;
    while (end < fact_name.size() && fact_name[end] != ' ' && fact_name[end] != ')') {
        ++end;
    }
    return std::string_view(fact_name.data() + start, end - start);
}

bool test_bit(const std::uint64_t* words, int idx) {
    return (words[static_cast<std::size_t>(idx) >> 6] >> (idx & 63)) & 1ULL;
}

void set_bit(std::uint64_t* words, int idx) {
    words[static_cast<std::size_t>(idx) >> 6] |= (1ULL << (idx & 63));
}

void erase_val(std::vector<int>& vec, int val) {
    vec.erase(std::remove(vec.begin(), vec.end(), val), vec.end());
}

} // namespace

LandmarkGraph::LandmarkGraph(const Task& task,
                             ResourceGuard& guard,
                             const FDREncoder* fdr,
                             const H2Result* h2,
                             bool use_v18_enhancements,
                             bool exact_ce_pref,
                             bool use_v21_enhancements,
                             bool use_v22_derived_prefs,
                             bool use_v23_scale,
                             bool use_v26_budget,
                             const std::vector<std::vector<int>>* extra_disj_landmarks,
                             bool use_v30_landmarks)
    : task_(task),
      exact_ce_pref_(exact_ce_pref && task.has_conditional_effects()),
      use_v21_enhancements_(use_v21_enhancements),
      use_v30_landmarks_(use_v30_landmarks) {
    guard.check_periodic();

    const bool v30_pure_strips =
        use_v30_landmarks_ && !task_.has_axioms() && !task_.has_conditional_effects() &&
        !task_.has_extra_conds() && task_.num_base_facts <= 25000;
    const std::size_t max_ops_for_lm =
        v30_pure_strips ? kMaxOpsForLandmarksV30Strips : kMaxOpsForLandmarks;
    if (task_.num_facts <= 0 ||
        static_cast<std::size_t>(task_.num_facts) > kMaxFactsForLandmarks ||
        task_.operators.size() > max_ops_for_lm) {
        return;
    }

    const auto start_time = std::chrono::steady_clock::now();
    const double large_budget_sec =
        use_v18_enhancements ? kDiscoveryTimeBudgetLargeSec : kDiscoveryTimeBudgetLargeV17Sec;
    const double max_budget_sec =
        (task_.num_facts > 5000) ? large_budget_sec : kDiscoveryTimeBudgetSmallSec;
    const double init_remaining_sec =
        (guard.time_limit_sec() >= 0.0)
            ? std::max(0.0, guard.time_limit_sec() - guard.elapsed_sec())
            : 60.0;
    const double lm_total_frac = use_v26_budget ? 0.30 : 0.12;
    const double lm_disc_frac = use_v26_budget ? 0.30 : 0.15;
    const double total_lm_cap_sec =
        (guard.time_limit_sec() >= 0.0) ? std::min(4.0, init_remaining_sec * lm_total_frac) : 4.0;
    double budget_sec = max_budget_sec;
    if (guard.time_limit_sec() >= 0.0) {
        budget_sec = std::min(max_budget_sec, init_remaining_sec * lm_disc_frac);
    }
    if (use_v23_scale && use_v18_enhancements) {
        budget_sec = std::min(budget_sec, total_lm_cap_sec * 0.60);
    }

    auto budget_exceeded = [&]() -> bool {
        const double elapsed =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - start_time).count();
        return elapsed >= budget_sec;
    };

    const int n_base = std::max(0, task_.num_base_facts);
    const int nf = task_.num_facts;
    const FDREncoder* valid_fdr =
        (fdr != nullptr && fdr->num_base_facts() == n_base) ? fdr : nullptr;
    const H2Result* valid_h2 = (h2 != nullptr && h2->computed) ? h2 : nullptr;

    // 1. Identify base & derived facts appearing negatively and assign neg_prop_id(f) = nf + slot(f)
    std::vector<int> fact_to_neg_slot(static_cast<std::size_t>(nf), -1);
    std::vector<int> neg_derived_queue;
    auto mark_neg_fact = [&](int f) {
        if (f >= 0 && f < nf && fact_to_neg_slot[static_cast<std::size_t>(f)] < 0) {
            fact_to_neg_slot[static_cast<std::size_t>(f)] = num_neg_props_++;
            neg_slot_to_fact_.push_back(f);
            if (f >= n_base) {
                neg_derived_queue.push_back(f);
            }
        }
    };

    auto scan_cond_for_neg = [&](auto& self, int node_idx) -> void {
        if (node_idx < 0) return;
        const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
        switch (n.kind) {
            case CondNode::Kind::True:
            case CondNode::Kind::False:
            case CondNode::Kind::Atom:
                break;
            case CondNode::Kind::Not:
                if (n.children.size() == 1) {
                    const CondNode& ch = task_.cond_nodes[static_cast<std::size_t>(n.children[0])];
                    if (ch.kind == CondNode::Kind::Atom) {
                        mark_neg_fact(ch.fact_id);
                    }
                }
                break;
            case CondNode::Kind::And:
            case CondNode::Kind::Or:
                for (int c : n.children) {
                    self(self, c);
                }
                break;
        }
    };

    for (int ng : task_.goal_neg) {
        mark_neg_fact(ng);
    }
    scan_cond_for_neg(scan_cond_for_neg, task_.goal_extra_cond);
    for (const auto& op : task_.operators) {
        for (int f : op.neg_pre) {
            mark_neg_fact(f);
        }
        scan_cond_for_neg(scan_cond_for_neg, op.extra_cond);
        for (const auto& ce : op.cond_effects) {
            for (int f : ce.neg_cond) {
                mark_neg_fact(f);
            }
            scan_cond_for_neg(scan_cond_for_neg, ce.extra_cond);
        }
    }
    for (const auto& stratum : task_.strata_axioms) {
        for (const auto& ax : stratum) {
            for (int f : ax.neg_cond) {
                mark_neg_fact(f);
            }
            scan_cond_for_neg(scan_cond_for_neg, ax.extra_cond);
        }
    }

    // Initial state with axioms evaluated (needed early for ws0-active cyclic SCC derivations)
    WorkingState ws0 = task_.initial_state;
    if (task_.has_axioms()) {
        task_.evaluate_axioms(ws0);
    }

    // Stratified De Morgan compilation for negative derived predicates (sound necessary conditions)
    struct NegDerivedRule {
        int head_fact = -1;
        std::vector<int> pos_facts;
        std::vector<int> neg_facts;
    };
    std::vector<NegDerivedRule> neg_derived_rules;
    if (!neg_derived_queue.empty() && task_.has_axioms() && nf > n_base) {
        const int n_der = nf - n_base;
        const std::size_t n_der_sz = static_cast<std::size_t>(n_der);
        std::vector<std::vector<const Axiom*>> head_to_ax(n_der_sz);
        std::vector<std::uint8_t> derived_is_recursive(n_der_sz, 0);
        for (std::size_t si = 0; si < task_.strata_axioms.size(); ++si) {
            const bool strat_rec =
                (si < task_.stratum_is_recursive.size() && task_.stratum_is_recursive[si]);
            for (const auto& ax : task_.strata_axioms[si]) {
                if (ax.head_fact_id >= n_base && ax.head_fact_id < nf) {
                    const std::size_t didx = static_cast<std::size_t>(ax.head_fact_id - n_base);
                    head_to_ax[didx].push_back(&ax);
                    if (strat_rec) derived_is_recursive[didx] = 1;
                }
            }
        }

        if (!use_v18_enhancements) {
            for (std::size_t qi = 0; qi < neg_derived_queue.size(); ++qi) {
                const int df = neg_derived_queue[qi];
                const std::size_t didx = static_cast<std::size_t>(df - n_base);
                const auto& rules = head_to_ax[didx];
                if (rules.empty() || derived_is_recursive[didx] != 0) {
                    neg_derived_rules.push_back(NegDerivedRule{df, {}, {}});
                    continue;
                }
                std::vector<int> common_pos = rules[0]->pos_cond;
                std::vector<int> common_neg = rules[0]->neg_cond;
                bool any_extra = (rules[0]->extra_cond >= 0);
                std::vector<int> next_common;
                for (std::size_t ri = 1; ri < rules.size(); ++ri) {
                    if (rules[ri]->extra_cond >= 0) any_extra = true;
                    if (!common_pos.empty()) {
                        next_common.clear();
                        std::set_intersection(common_pos.begin(), common_pos.end(),
                                              rules[ri]->pos_cond.begin(), rules[ri]->pos_cond.end(),
                                              std::back_inserter(next_common));
                        common_pos.swap(next_common);
                    }
                    if (!common_neg.empty()) {
                        next_common.clear();
                        std::set_intersection(common_neg.begin(), common_neg.end(),
                                              rules[ri]->neg_cond.begin(), rules[ri]->neg_cond.end(),
                                              std::back_inserter(next_common));
                        common_neg.swap(next_common);
                    }
                }
                bool emitted_any = false;
                for (int p : common_pos) {
                    mark_neg_fact(p);
                    neg_derived_rules.push_back(NegDerivedRule{df, {}, {p}});
                    emitted_any = true;
                }
                for (int q : common_neg) {
                    neg_derived_rules.push_back(NegDerivedRule{df, {q}, {}});
                    emitted_any = true;
                }
                bool has_empty_rem = false;
                std::vector<std::vector<std::pair<int, bool>>> rem_lits;
                if (!any_extra) {
                    rem_lits.reserve(rules.size());
                    for (const Axiom* ax : rules) {
                        std::vector<std::pair<int, bool>> lits;
                        for (int p : ax->pos_cond) {
                            if (!std::binary_search(common_pos.begin(), common_pos.end(), p)) {
                                lits.emplace_back(p, true);
                            }
                        }
                        for (int q : ax->neg_cond) {
                            if (!std::binary_search(common_neg.begin(), common_neg.end(), q)) {
                                lits.emplace_back(q, false);
                            }
                        }
                        if (lits.empty()) {
                            has_empty_rem = true;
                            break;
                        }
                        rem_lits.push_back(std::move(lits));
                    }
                }
                if (!any_extra && !has_empty_rem && !rem_lits.empty() && rem_lits.size() <= 6) {
                    std::size_t prod = 1;
                    for (const auto& lits : rem_lits) {
                        prod *= lits.size();
                        if (prod > 16) break;
                    }
                    if (prod <= 16) {
                        std::vector<int> cur_pos;
                        std::vector<int> cur_neg;
                        auto dfs_hs = [&](auto& self, std::size_t idx) -> void {
                            if (idx == rem_lits.size()) {
                                NegDerivedRule nr;
                                nr.head_fact = df;
                                nr.pos_facts = cur_pos;
                                nr.neg_facts = cur_neg;
                                for (int p : nr.neg_facts) mark_neg_fact(p);
                                neg_derived_rules.push_back(std::move(nr));
                                emitted_any = true;
                                return;
                            }
                            for (const auto& [fid, need_neg] : rem_lits[idx]) {
                                if (need_neg) {
                                    cur_neg.push_back(fid);
                                    self(self, idx + 1);
                                    cur_neg.pop_back();
                                } else {
                                    cur_pos.push_back(fid);
                                    self(self, idx + 1);
                                    cur_pos.pop_back();
                                }
                            }
                        };
                        dfs_hs(dfs_hs, 0);
                    }
                }
                if (!emitted_any) {
                    neg_derived_rules.push_back(NegDerivedRule{df, {}, {}});
                }
            }
        } else {
            // Exact O(|V|+|E|) iterative ground-level Tarjan SCC within each recursive stratum
            std::vector<std::uint8_t> ground_is_cyclic(n_der_sz, 0);
            std::vector<int> derived_scc_id(n_der_sz, -1);
            std::vector<int> derived_scc_pos(n_der_sz, -1);
            std::vector<std::vector<int>> cyclic_scc_members;
            int num_cyclic_sccs = 0;

            std::vector<int> fact_to_local(n_der_sz, -1);
            std::vector<int> local_to_fact;
            std::vector<std::uint8_t> has_self_loop;
            std::vector<int> adj_offsets;
            std::vector<int> adj_data;
            std::vector<int> t_index;
            std::vector<int> t_lowlink;
            std::vector<std::uint8_t> t_on_stack;
            std::vector<int> tarjan_stack;
            std::vector<std::pair<int, int>> call_stack;
            std::vector<int> scc_buf;
            std::vector<int> extra_atoms_buf;

            auto collect_cond_atoms = [&](auto& self, int node_idx, std::vector<int>& out) -> void {
                if (node_idx < 0) return;
                const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
                switch (n.kind) {
                    case CondNode::Kind::True:
                    case CondNode::Kind::False:
                        break;
                    case CondNode::Kind::Atom:
                        out.push_back(n.fact_id);
                        break;
                    case CondNode::Kind::Not:
                    case CondNode::Kind::And:
                    case CondNode::Kind::Or:
                        for (int c : n.children) self(self, c, out);
                        break;
                }
            };

            for (std::size_t si = 0; si < task_.strata_axioms.size(); ++si) {
                const bool strat_rec =
                    (si < task_.stratum_is_recursive.size() && task_.stratum_is_recursive[si]);
                if (!strat_rec) continue;
                const auto& stratum = task_.strata_axioms[si];
                if (stratum.empty()) continue;

                local_to_fact.clear();
                for (const auto& ax : stratum) {
                    if (ax.head_fact_id >= n_base && ax.head_fact_id < nf) {
                        const std::size_t didx = static_cast<std::size_t>(ax.head_fact_id - n_base);
                        if (fact_to_local[didx] < 0) {
                            fact_to_local[didx] = static_cast<int>(local_to_fact.size());
                            local_to_fact.push_back(ax.head_fact_id);
                        }
                    }
                }
                const std::size_t V = local_to_fact.size();
                if (V == 0) continue;

                has_self_loop.assign(V, 0);
                adj_offsets.assign(V + 1, 0);
                for (const auto& ax : stratum) {
                    if (ax.head_fact_id < n_base || ax.head_fact_id >= nf) continue;
                    const int u = fact_to_local[static_cast<std::size_t>(ax.head_fact_id - n_base)];
                    for (int p : ax.pos_cond) {
                        if (p >= n_base && p < nf) {
                            const int v = fact_to_local[static_cast<std::size_t>(p - n_base)];
                            if (v >= 0) {
                                if (v == u) has_self_loop[static_cast<std::size_t>(u)] = 1;
                                else ++adj_offsets[static_cast<std::size_t>(u) + 1];
                            }
                        }
                    }
                    if (ax.extra_cond >= 0) {
                        extra_atoms_buf.clear();
                        collect_cond_atoms(collect_cond_atoms, ax.extra_cond, extra_atoms_buf);
                        for (int p : extra_atoms_buf) {
                            if (p >= n_base && p < nf) {
                                const int v = fact_to_local[static_cast<std::size_t>(p - n_base)];
                                if (v >= 0) {
                                    if (v == u) has_self_loop[static_cast<std::size_t>(u)] = 1;
                                    else ++adj_offsets[static_cast<std::size_t>(u) + 1];
                                }
                            }
                        }
                    }
                }
                for (std::size_t i = 1; i <= V; ++i) {
                    adj_offsets[i] += adj_offsets[i - 1];
                }
                adj_data.resize(static_cast<std::size_t>(adj_offsets[V]));
                std::vector<int> write_pos = adj_offsets;
                for (const auto& ax : stratum) {
                    if (ax.head_fact_id < n_base || ax.head_fact_id >= nf) continue;
                    const int u = fact_to_local[static_cast<std::size_t>(ax.head_fact_id - n_base)];
                    for (int p : ax.pos_cond) {
                        if (p >= n_base && p < nf) {
                            const int v = fact_to_local[static_cast<std::size_t>(p - n_base)];
                            if (v >= 0 && v != u) {
                                adj_data[static_cast<std::size_t>(write_pos[static_cast<std::size_t>(u)]++)] = v;
                            }
                        }
                    }
                    if (ax.extra_cond >= 0) {
                        extra_atoms_buf.clear();
                        collect_cond_atoms(collect_cond_atoms, ax.extra_cond, extra_atoms_buf);
                        for (int p : extra_atoms_buf) {
                            if (p >= n_base && p < nf) {
                                const int v = fact_to_local[static_cast<std::size_t>(p - n_base)];
                                if (v >= 0 && v != u) {
                                    adj_data[static_cast<std::size_t>(write_pos[static_cast<std::size_t>(u)]++)] = v;
                                }
                            }
                        }
                    }
                }

                t_index.assign(V, -1);
                t_lowlink.assign(V, 0);
                t_on_stack.assign(V, 0);
                tarjan_stack.clear();
                call_stack.clear();
                int next_idx = 0;

                for (std::size_t start = 0; start < V; ++start) {
                    if (t_index[start] != -1) continue;
                    t_index[start] = t_lowlink[start] = next_idx++;
                    t_on_stack[start] = 1;
                    tarjan_stack.push_back(static_cast<int>(start));
                    call_stack.emplace_back(static_cast<int>(start), adj_offsets[start]);

                    while (!call_stack.empty()) {
                        const int u = call_stack.back().first;
                        const std::size_t uidx = static_cast<std::size_t>(u);
                        int& ei = call_stack.back().second;
                        if (ei < adj_offsets[uidx + 1]) {
                            const int v = adj_data[static_cast<std::size_t>(ei++)];
                            const std::size_t vidx = static_cast<std::size_t>(v);
                            if (t_index[vidx] == -1) {
                                t_index[vidx] = t_lowlink[vidx] = next_idx++;
                                t_on_stack[vidx] = 1;
                                tarjan_stack.push_back(v);
                                call_stack.emplace_back(v, adj_offsets[vidx]);
                            } else if (t_on_stack[vidx]) {
                                t_lowlink[uidx] = std::min(t_lowlink[uidx], t_index[vidx]);
                            }
                        } else {
                            call_stack.pop_back();
                            if (!call_stack.empty()) {
                                const std::size_t pidx = static_cast<std::size_t>(call_stack.back().first);
                                t_lowlink[pidx] = std::min(t_lowlink[pidx], t_lowlink[uidx]);
                            }
                            if (t_lowlink[uidx] == t_index[uidx]) {
                                scc_buf.clear();
                                while (true) {
                                    const int w = tarjan_stack.back();
                                    tarjan_stack.pop_back();
                                    t_on_stack[static_cast<std::size_t>(w)] = 0;
                                    scc_buf.push_back(w);
                                    if (w == u) break;
                                }
                                if (scc_buf.size() > 1 ||
                                    has_self_loop[static_cast<std::size_t>(scc_buf[0])]) {
                                    const int cid = num_cyclic_sccs++;
                                    cyclic_scc_members.emplace_back();
                                    auto& members = cyclic_scc_members.back();
                                    members.reserve(scc_buf.size());
                                    for (int m : scc_buf) {
                                        const int mf = local_to_fact[static_cast<std::size_t>(m)];
                                        const std::size_t mdidx = static_cast<std::size_t>(mf - n_base);
                                        ground_is_cyclic[mdidx] = 1;
                                        derived_scc_id[mdidx] = cid;
                                        derived_scc_pos[mdidx] = static_cast<int>(members.size());
                                        members.push_back(mf);
                                    }
                                }
                            }
                        }
                    }
                }

                for (int mf : local_to_fact) {
                    fact_to_local[static_cast<std::size_t>(mf - n_base)] = -1;
                }
            }

            // Strictly exact De Morgan DNF over a subset of extra_cond-free axioms (100% sound
            // necessary condition for LandmarkGraph; NEVER emits incomplete common guards alone).
            using RuleTemplate = std::pair<std::vector<int>, std::vector<int>>;
            auto compile_exact_demorgan = [&](const std::vector<const Axiom*>& rule_set,
                                              std::vector<RuleTemplate>& out_rules) -> bool {
                if (rule_set.empty()) return false;

                std::vector<int> common_pos = rule_set[0]->pos_cond;
                if (!std::is_sorted(common_pos.begin(), common_pos.end())) {
                    std::sort(common_pos.begin(), common_pos.end());
                }
                common_pos.erase(std::unique(common_pos.begin(), common_pos.end()), common_pos.end());

                std::vector<int> common_neg = rule_set[0]->neg_cond;
                if (!std::is_sorted(common_neg.begin(), common_neg.end())) {
                    std::sort(common_neg.begin(), common_neg.end());
                }
                common_neg.erase(std::unique(common_neg.begin(), common_neg.end()), common_neg.end());

                std::vector<int> next_common;
                std::vector<int> sorted_buf;
                for (std::size_t ri = 1; ri < rule_set.size(); ++ri) {
                    if (!common_pos.empty()) {
                        const auto& pc = rule_set[ri]->pos_cond;
                        next_common.clear();
                        if (std::is_sorted(pc.begin(), pc.end())) {
                            std::set_intersection(common_pos.begin(), common_pos.end(),
                                                  pc.begin(), pc.end(),
                                                  std::back_inserter(next_common));
                        } else {
                            sorted_buf = pc;
                            std::sort(sorted_buf.begin(), sorted_buf.end());
                            std::set_intersection(common_pos.begin(), common_pos.end(),
                                                  sorted_buf.begin(), sorted_buf.end(),
                                                  std::back_inserter(next_common));
                        }
                        common_pos.swap(next_common);
                    }
                    if (!common_neg.empty()) {
                        const auto& nc = rule_set[ri]->neg_cond;
                        next_common.clear();
                        if (std::is_sorted(nc.begin(), nc.end())) {
                            std::set_intersection(common_neg.begin(), common_neg.end(),
                                                  nc.begin(), nc.end(),
                                                  std::back_inserter(next_common));
                        } else {
                            sorted_buf = nc;
                            std::sort(sorted_buf.begin(), sorted_buf.end());
                            std::set_intersection(common_neg.begin(), common_neg.end(),
                                                  sorted_buf.begin(), sorted_buf.end(),
                                                  std::back_inserter(next_common));
                        }
                        common_neg.swap(next_common);
                    }
                }

                bool has_empty_rem = false;
                std::vector<std::pair<int, bool>> unit_lits;
                std::vector<std::vector<std::pair<int, bool>>> multi_lits;
                for (const Axiom* ax : rule_set) {
                    std::vector<std::pair<int, bool>> lits;
                    for (int p : ax->pos_cond) {
                        if (!std::binary_search(common_pos.begin(), common_pos.end(), p)) {
                            lits.emplace_back(p, true);
                        }
                    }
                    for (int q : ax->neg_cond) {
                        if (!std::binary_search(common_neg.begin(), common_neg.end(), q)) {
                            lits.emplace_back(q, false);
                        }
                    }
                    if (lits.empty()) {
                        has_empty_rem = true;
                        break;
                    }
                    if (lits.size() == 1) {
                        unit_lits.push_back(lits[0]);
                    } else {
                        std::sort(lits.begin(), lits.end());
                        lits.erase(std::unique(lits.begin(), lits.end()), lits.end());
                        if (lits.size() == 1) {
                            unit_lits.push_back(lits[0]);
                        } else {
                            multi_lits.push_back(std::move(lits));
                        }
                    }
                }

                auto emit_common = [&]() {
                    for (int p : common_pos) out_rules.push_back(RuleTemplate{{}, {p}});
                    for (int q : common_neg) out_rules.push_back(RuleTemplate{{q}, {}});
                };

                if (has_empty_rem) {
                    if (!common_pos.empty() || !common_neg.empty()) {
                        emit_common();
                        return true;
                    }
                    return false;
                }

                if (!unit_lits.empty()) {
                    std::sort(unit_lits.begin(), unit_lits.end());
                    unit_lits.erase(std::unique(unit_lits.begin(), unit_lits.end()),
                                    unit_lits.end());
                    std::size_t write = 0;
                    for (std::size_t i = 0; i < multi_lits.size(); ++i) {
                        bool subsumed = false;
                        for (const auto& lit : multi_lits[i]) {
                            if (std::binary_search(unit_lits.begin(), unit_lits.end(), lit)) {
                                subsumed = true;
                                break;
                            }
                        }
                        if (!subsumed) {
                            if (write != i) multi_lits[write] = std::move(multi_lits[i]);
                            ++write;
                        }
                    }
                    multi_lits.resize(write);
                }

                std::size_t prod = 1;
                for (const auto& lits : multi_lits) {
                    prod *= lits.size();
                    if (prod > 16) break;
                }
                const std::size_t per_rule_lits = unit_lits.size() + multi_lits.size();
                if (prod > 16 || per_rule_lits > 1024 || per_rule_lits * prod > 2048) {
                    return false;
                }

                emit_common();
                std::vector<int> cur_pos;
                std::vector<int> cur_neg;
                for (const auto& [fid, need_neg] : unit_lits) {
                    if (need_neg) cur_neg.push_back(fid);
                    else cur_pos.push_back(fid);
                }
                auto dfs_hs = [&](auto& self, std::size_t idx) -> void {
                    if (idx == multi_lits.size()) {
                        RuleTemplate rt{cur_pos, cur_neg};
                        if (rt.first.size() > 1) {
                            std::sort(rt.first.begin(), rt.first.end());
                            rt.first.erase(std::unique(rt.first.begin(), rt.first.end()),
                                           rt.first.end());
                        }
                        if (rt.second.size() > 1) {
                            std::sort(rt.second.begin(), rt.second.end());
                            rt.second.erase(std::unique(rt.second.begin(), rt.second.end()),
                                            rt.second.end());
                        }
                        out_rules.push_back(std::move(rt));
                        return;
                    }
                    for (const auto& [fid, need_neg] : multi_lits[idx]) {
                        if (need_neg) {
                            cur_neg.push_back(fid);
                            self(self, idx + 1);
                            cur_neg.pop_back();
                        } else {
                            cur_pos.push_back(fid);
                            self(self, idx + 1);
                            cur_pos.pop_back();
                        }
                    }
                };
                dfs_hs(dfs_hs, 0);
                return !out_rules.empty();
            };

            std::vector<RuleTemplate> templates_buf;
            std::vector<const Axiom*> clean_rules_buf;

            auto emit_necessary_for = [&](int df, const std::vector<const Axiom*>& clean_rules) -> bool {
                if (clean_rules.empty()) return false;
                templates_buf.clear();
                if (compile_exact_demorgan(clean_rules, templates_buf) && !templates_buf.empty()) {
                    for (const auto& [pf, nfv] : templates_buf) {
                        for (int p : nfv) mark_neg_fact(p);
                        neg_derived_rules.push_back(NegDerivedRule{df, pf, nfv});
                    }
                    return true;
                }
                // Sound necessary fallback: exact conjunction over all size-1 rules in clean_rules
                std::vector<int> u_pos;
                std::vector<int> u_neg;
                for (const Axiom* ax : clean_rules) {
                    if (ax->pos_cond.size() + ax->neg_cond.size() == 1) {
                        if (!ax->pos_cond.empty()) u_neg.push_back(ax->pos_cond[0]);
                        else u_pos.push_back(ax->neg_cond[0]);
                    }
                }
                if (!u_pos.empty() || !u_neg.empty()) {
                    std::sort(u_pos.begin(), u_pos.end());
                    u_pos.erase(std::unique(u_pos.begin(), u_pos.end()), u_pos.end());
                    std::sort(u_neg.begin(), u_neg.end());
                    u_neg.erase(std::unique(u_neg.begin(), u_neg.end()), u_neg.end());
                    if (u_pos.size() + u_neg.size() <= 512) {
                        for (int p : u_neg) mark_neg_fact(p);
                        neg_derived_rules.push_back(
                            NegDerivedRule{df, std::move(u_pos), std::move(u_neg)});
                        return true;
                    }
                }
                return false;
            };

            // Sound minimal-derivation-tree contrapositive cache for cyclic ground SCCs
            struct LeafSet {
                std::array<int, 4> lits{}; // sorted unique; lit = (fact << 1) | (is_neg ? 1 : 0)
                std::uint8_t len = 255;    // 255 = unset, 0..4 = valid
            };
            auto add_lit_to_set = [](LeafSet& ls, int lit) -> bool {
                const int opp = lit ^ 1;
                for (std::uint8_t i = 0; i < ls.len; ++i) {
                    if (ls.lits[i] == lit) return true;
                    if (ls.lits[i] == opp) return false;
                }
                if (ls.len >= 4) return false;
                int pos = static_cast<int>(ls.len);
                while (pos > 0 && ls.lits[static_cast<std::size_t>(pos - 1)] > lit) {
                    ls.lits[static_cast<std::size_t>(pos)] =
                        ls.lits[static_cast<std::size_t>(pos - 1)];
                    --pos;
                }
                ls.lits[static_cast<std::size_t>(pos)] = lit;
                ++ls.len;
                return true;
            };

            std::vector<std::uint8_t> scc_ws0_computed(
                static_cast<std::size_t>(num_cyclic_sccs), 0);
            std::vector<std::vector<LeafSet>> scc_ws0_leaves(
                static_cast<std::size_t>(num_cyclic_sccs));
            std::vector<std::uint8_t> scc_any_computed(
                static_cast<std::size_t>(num_cyclic_sccs), 0);
            std::vector<std::vector<LeafSet>> scc_any_leaves(
                static_cast<std::size_t>(num_cyclic_sccs));

            auto lookup_scc_min_leaf = [&](int cid, int df, bool ws0_only) -> LeafSet {
                if (cid < 0 || cid >= num_cyclic_sccs) return LeafSet{};
                const std::size_t cidx = static_cast<std::size_t>(cid);
                auto& computed_flag = ws0_only ? scc_ws0_computed[cidx] : scc_any_computed[cidx];
                auto& best = ws0_only ? scc_ws0_leaves[cidx] : scc_any_leaves[cidx];
                if (!computed_flag) {
                    computed_flag = 1;
                    const auto& members = cyclic_scc_members[cidx];
                    const std::size_t M = members.size();
                    best.assign(M, LeafSet{});
                    for (std::size_t i = 0; i < M; ++i) {
                        fact_to_local[static_cast<std::size_t>(members[i] - n_base)] =
                            static_cast<int>(i);
                    }

                    struct LocalRule {
                        int head_local = -1;
                        LeafSet ext{};
                        std::vector<int> scc_deps;
                    };
                    std::vector<LocalRule> local_rules;
                    std::vector<std::vector<int>> dep_to_rules(M);
                    std::array<std::vector<int>, 5> buckets;
                    std::vector<int> deps_buf;

                    for (std::size_t u_loc = 0; u_loc < M; ++u_loc) {
                        if ((u_loc & 255ULL) == 0ULL) guard.check_periodic();
                        const int uf = members[u_loc];
                        const auto& u_rules = head_to_ax[static_cast<std::size_t>(uf - n_base)];
                        for (const Axiom* ax : u_rules) {
                            if (ax->extra_cond >= 0) continue;
                            if (ws0_only) {
                                bool holds = true;
                                for (int p : ax->pos_cond) {
                                    if (p < 0 || p >= nf || !ws0.test(p)) {
                                        holds = false;
                                        break;
                                    }
                                }
                                if (holds) {
                                    for (int q : ax->neg_cond) {
                                        if (q < 0 || q >= nf || ws0.test(q)) {
                                            holds = false;
                                            break;
                                        }
                                    }
                                }
                                if (!holds) continue;
                            }
                            LeafSet r_ext;
                            r_ext.len = 0;
                            deps_buf.clear();
                            bool ok = true;
                            for (int p : ax->pos_cond) {
                                if (p < 0 || p >= nf) {
                                    ok = false;
                                    break;
                                }
                                if (p >= n_base &&
                                    derived_scc_id[static_cast<std::size_t>(p - n_base)] == cid) {
                                    const int v_loc =
                                        fact_to_local[static_cast<std::size_t>(p - n_base)];
                                    if (v_loc < 0 || v_loc == static_cast<int>(u_loc)) {
                                        ok = false;
                                        break;
                                    }
                                    if (std::find(deps_buf.begin(), deps_buf.end(), v_loc) ==
                                        deps_buf.end()) {
                                        deps_buf.push_back(v_loc);
                                    }
                                } else if (!add_lit_to_set(r_ext, p << 1)) {
                                    ok = false;
                                    break;
                                }
                            }
                            if (!ok) continue;
                            for (int q : ax->neg_cond) {
                                if (q < 0 || q >= nf) {
                                    ok = false;
                                    break;
                                }
                                if (q >= n_base &&
                                    derived_scc_id[static_cast<std::size_t>(q - n_base)] == cid) {
                                    ok = false;
                                    break;
                                }
                                if (!add_lit_to_set(r_ext, (q << 1) | 1)) {
                                    ok = false;
                                    break;
                                }
                            }
                            if (!ok) continue;

                            if (deps_buf.empty()) {
                                if (r_ext.len < best[u_loc].len) {
                                    best[u_loc] = r_ext;
                                    buckets[r_ext.len].push_back(static_cast<int>(u_loc));
                                }
                            } else {
                                const int r_idx = static_cast<int>(local_rules.size());
                                local_rules.push_back(
                                    LocalRule{static_cast<int>(u_loc), r_ext, deps_buf});
                                for (int dep : deps_buf) {
                                    dep_to_rules[static_cast<std::size_t>(dep)].push_back(r_idx);
                                }
                            }
                        }
                    }

                    for (std::uint8_t sz = 0; sz <= 4; ++sz) {
                        auto& bkt = buckets[sz];
                        for (std::size_t bi = 0; bi < bkt.size(); ++bi) {
                            if ((bi & 1023ULL) == 0ULL) {
                                guard.check_periodic();
                                if (budget_exceeded()) break;
                            }
                            const int v = bkt[bi];
                            if (best[static_cast<std::size_t>(v)].len != sz) continue;
                            for (int r_idx : dep_to_rules[static_cast<std::size_t>(v)]) {
                                const auto& r = local_rules[static_cast<std::size_t>(r_idx)];
                                const std::size_t hloc = static_cast<std::size_t>(r.head_local);
                                if (best[hloc].len <= sz) continue;
                                LeafSet cand = r.ext;
                                bool ok = true;
                                for (int dep : r.scc_deps) {
                                    const auto& ld = best[static_cast<std::size_t>(dep)];
                                    if (ld.len > 4) {
                                        ok = false;
                                        break;
                                    }
                                    for (std::uint8_t k = 0; k < ld.len; ++k) {
                                        if (!add_lit_to_set(cand, ld.lits[k])) {
                                            ok = false;
                                            break;
                                        }
                                    }
                                    if (!ok) break;
                                }
                                if (ok && cand.len < best[hloc].len) {
                                    best[hloc] = cand;
                                    buckets[cand.len].push_back(r.head_local);
                                }
                            }
                        }
                        if (budget_exceeded()) break;
                    }

                    for (int mf : members) {
                        fact_to_local[static_cast<std::size_t>(mf - n_base)] = -1;
                    }
                }
                const int pos = derived_scc_pos[static_cast<std::size_t>(df - n_base)];
                if (pos < 0 || static_cast<std::size_t>(pos) >= best.size()) return LeafSet{};
                return best[static_cast<std::size_t>(pos)];
            };

            for (std::size_t qi = 0; qi < neg_derived_queue.size(); ++qi) {
                const int df = neg_derived_queue[qi];
                const std::size_t didx = static_cast<std::size_t>(df - n_base);
                const auto& rules = head_to_ax[didx];
                if (rules.empty()) {
                    neg_derived_rules.push_back(NegDerivedRule{df, {}, {}});
                    continue;
                }

                clean_rules_buf.clear();
                if (!ground_is_cyclic[didx]) {
                    // Case A: acyclic ground derived fact -> exact De Morgan over extra_cond-free rules
                    for (const Axiom* ax : rules) {
                        if (ax->extra_cond < 0) clean_rules_buf.push_back(ax);
                    }
                } else {
                    // Case B: cyclic ground SCC -> sound necessary base_rules(df) (no atom in df's SCC)
                    const int my_scc = derived_scc_id[didx];
                    for (const Axiom* ax : rules) {
                        if (ax->extra_cond >= 0) continue;
                        bool uses_scc = false;
                        for (int p : ax->pos_cond) {
                            if (p >= n_base && p < nf &&
                                derived_scc_id[static_cast<std::size_t>(p - n_base)] == my_scc) {
                                uses_scc = true;
                                break;
                            }
                        }
                        if (!uses_scc) clean_rules_buf.push_back(ax);
                    }
                }

                bool handled = emit_necessary_for(df, clean_rules_buf);
                if (!handled && use_v21_enhancements_ && ground_is_cyclic[didx] &&
                    clean_rules_buf.empty()) {
                    const int my_scc = derived_scc_id[didx];
                    LeafSet found{};
                    if (ws0.test(df)) {
                        found = lookup_scc_min_leaf(my_scc, df, true);
                    }
                    if (found.len > 4) {
                        found = lookup_scc_min_leaf(my_scc, df, false);
                    }
                    if (found.len == 0) {
                        // Unconditionally true via a 0-leaf derivation tree -> not(df) is unreachable
                        handled = true;
                    } else if (found.len <= 4) {
                        for (std::uint8_t k = 0; k < found.len; ++k) {
                            const int lit = found.lits[k];
                            const int f = lit >> 1;
                            if ((lit & 1) == 0) {
                                mark_neg_fact(f);
                                neg_derived_rules.push_back(NegDerivedRule{df, {}, {f}});
                            } else {
                                neg_derived_rules.push_back(NegDerivedRule{df, {f}, {}});
                            }
                        }
                        handled = true;
                    }
                }
                if (!handled) {
                    neg_derived_rules.push_back(NegDerivedRule{df, {}, {}});
                }
            }
        }
    }

    auto neg_prop_id = [&](int fact_id) -> int {
        if (fact_id < 0 || fact_id >= nf) return -1;
        const int slot = fact_to_neg_slot[static_cast<std::size_t>(fact_id)];
        return (slot >= 0) ? (nf + slot) : -1;
    };

    const int np = nf + num_neg_props_;

    // Predicate / sign classes for RHW disjunctive landmarks:
    // disj_class(p) = pred_id(p) * 2 + (is_neg ? 1 : 0)
    std::vector<int> fact_pred_id(static_cast<std::size_t>(nf), 0);
    int num_preds = 0;
    {
        std::unordered_map<std::string_view, int> pred_to_id;
        pred_to_id.reserve(128);
        for (int f = 0; f < nf; ++f) {
            const std::string_view pname = extract_pred_name(task_.fact_names[static_cast<std::size_t>(f)]);
            auto [it, inserted] = pred_to_id.emplace(pname, num_preds);
            if (inserted) ++num_preds;
            fact_pred_id[static_cast<std::size_t>(f)] = it->second;
        }
    }
    const int num_disj_classes = std::max(1, num_preds) * 2;
    auto prop_disj_class = [&](int p) -> int {
        if (p < nf) {
            return fact_pred_id[static_cast<std::size_t>(p)] * 2;
        }
        const int bf = neg_slot_to_fact_[static_cast<std::size_t>(p - nf)];
        return fact_pred_id[static_cast<std::size_t>(bf)] * 2 + 1;
    };

    auto extract_and_atoms = [&](auto& self,
                                 int node_idx,
                                 std::vector<int>& out_pos,
                                 bool& has_non_atom) -> bool {
        if (node_idx < 0) return true;
        const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
        switch (n.kind) {
            case CondNode::Kind::True:
                return true;
            case CondNode::Kind::False:
                return false;
            case CondNode::Kind::Atom:
                out_pos.push_back(n.fact_id);
                return true;
            case CondNode::Kind::Not:
                if (n.children.size() == 1) {
                    const CondNode& ch = task_.cond_nodes[static_cast<std::size_t>(n.children[0])];
                    if (ch.kind == CondNode::Kind::Atom) {
                        const int nid = neg_prop_id(ch.fact_id);
                        if (nid >= 0) {
                            out_pos.push_back(nid);
                            return true;
                        }
                    }
                }
                has_non_atom = true;
                return true;
            case CondNode::Kind::And:
                for (int c : n.children) {
                    if (!self(self, c, out_pos, has_non_atom)) return false;
                }
                return true;
            case CondNode::Kind::Or:
                has_non_atom = true;
                return true;
        }
        return true;
    };

    auto eval_cond_stamp = [&](auto& self,
                               int node_idx,
                               const std::vector<int>& reached_stamp,
                               int stamp) -> bool {
        if (node_idx < 0) return true;
        const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
        switch (n.kind) {
            case CondNode::Kind::True:
                return true;
            case CondNode::Kind::False:
                return false;
            case CondNode::Kind::Atom:
                return reached_stamp[static_cast<std::size_t>(n.fact_id)] == stamp;
            case CondNode::Kind::Not:
                if (n.children.size() == 1) {
                    const CondNode& ch = task_.cond_nodes[static_cast<std::size_t>(n.children[0])];
                    if (ch.kind == CondNode::Kind::Atom) {
                        const int nid = neg_prop_id(ch.fact_id);
                        if (nid >= 0) {
                            return reached_stamp[static_cast<std::size_t>(nid)] == stamp;
                        }
                    }
                }
                return true; // derived Not -> relaxed-true
            case CondNode::Kind::And:
                for (int c : n.children) {
                    if (!self(self, c, reached_stamp, stamp)) return false;
                }
                return true;
            case CondNode::Kind::Or:
                for (int c : n.children) {
                    if (self(self, c, reached_stamp, stamp)) return true;
                }
                return false;
        }
        return false;
    };

    // 2. Build relaxed operators (including negative propositions, CEs, and axioms)
    std::vector<LRop> rops;
    rops.reserve(std::min<std::size_t>(task_.operators.size(), kMaxRopsForLandmarks));
    std::vector<int> base_unsat;
    std::vector<int> zero_pre_rops;
    std::vector<int> zero_pre_complex_rops;

    auto add_lrop = [&](LRop&& rop) -> bool {
        if (rops.size() >= kMaxRopsForLandmarks) return false;
        std::sort(rop.pos_pre.begin(), rop.pos_pre.end());
        rop.pos_pre.erase(std::unique(rop.pos_pre.begin(), rop.pos_pre.end()), rop.pos_pre.end());

        const int rop_id = static_cast<int>(rops.size());
        const int pre_sz = static_cast<int>(rop.pos_pre.size());
        base_unsat.push_back(pre_sz);
        if (rop.extra_cond >= 0) {
            if (pre_sz == 0) zero_pre_complex_rops.push_back(rop_id);
        } else if (pre_sz == 0) {
            zero_pre_rops.push_back(rop_id);
        }
        rops.push_back(std::move(rop));
        return true;
    };

    std::vector<char> op_adds_scratch(static_cast<std::size_t>(std::max(1, n_base)), 0);
    std::vector<char> ce_adds_scratch(static_cast<std::size_t>(std::max(1, n_base)), 0);
    std::vector<char> op_any_ce_adds_scratch;
    if (use_v21_enhancements_) {
        op_any_ce_adds_scratch.assign(static_cast<std::size_t>(std::max(1, n_base)), 0);
    }

    for (std::size_t op_idx = 0; op_idx < task_.operators.size(); ++op_idx) {
        if ((op_idx & 4095ULL) == 0ULL) {
            guard.check_periodic();
            if (use_v30_landmarks_ && budget_exceeded()) return;
        }
        const auto& op = task_.operators[op_idx];
        for (int af : op.add_effects) {
            if (af >= 0 && af < n_base) {
                op_adds_scratch[static_cast<std::size_t>(af)] = 1;
            }
        }

        // Unconditional LRop
        {
            std::vector<int> uncond_adds = op.add_effects;
            for (int df : op.del_effects) {
                if (df >= 0 && df < n_base && !op_adds_scratch[static_cast<std::size_t>(df)]) {
                    const int nid = neg_prop_id(df);
                    if (nid >= 0) uncond_adds.push_back(nid);
                }
            }
            if (!uncond_adds.empty()) {
                LRop rop;
                rop.parent_op_id = static_cast<int>(op_idx);
                rop.pos_pre = op.pos_pre;
                for (int f : op.neg_pre) {
                    const int nid = neg_prop_id(f);
                    if (nid >= 0) rop.pos_pre.push_back(nid);
                }
                bool has_non_atom = false;
                if (op.extra_cond >= 0) {
                    if (!extract_and_atoms(extract_and_atoms, op.extra_cond, rop.pos_pre,
                                           has_non_atom)) {
                        for (int af : op.add_effects) {
                            if (af >= 0 && af < n_base) op_adds_scratch[static_cast<std::size_t>(af)] = 0;
                        }
                        continue;
                    }
                    rop.extra_cond = has_non_atom ? op.extra_cond : -1;
                }
                rop.adds = std::move(uncond_adds);
                if (!add_lrop(std::move(rop))) return;
            }
        }

        // Conditional-effect LRops
        if (use_v21_enhancements_ && !op.cond_effects.empty()) {
            for (const auto& ce : op.cond_effects) {
                for (int af : ce.adds) {
                    if (af >= 0 && af < n_base) {
                        op_any_ce_adds_scratch[static_cast<std::size_t>(af)] = 1;
                    }
                }
            }
        }
        for (int ce_i = 0; ce_i < static_cast<int>(op.cond_effects.size()); ++ce_i) {
            const auto& ce = op.cond_effects[static_cast<std::size_t>(ce_i)];
            for (int af : ce.adds) {
                if (af >= 0 && af < n_base) {
                    ce_adds_scratch[static_cast<std::size_t>(af)] = 1;
                }
            }
            std::vector<int> ce_adds = ce.adds;
            bool overridable_del = false;
            for (int df : ce.dels) {
                if (df >= 0 && df < n_base &&
                    !op_adds_scratch[static_cast<std::size_t>(df)] &&
                    !ce_adds_scratch[static_cast<std::size_t>(df)]) {
                    const int nid = neg_prop_id(df);
                    if (nid >= 0) {
                        ce_adds.push_back(nid);
                        if (use_v21_enhancements_ &&
                            op_any_ce_adds_scratch[static_cast<std::size_t>(df)]) {
                            overridable_del = true;
                        }
                    }
                }
            }
            for (int af : ce.adds) {
                if (af >= 0 && af < n_base) {
                    ce_adds_scratch[static_cast<std::size_t>(af)] = 0;
                }
            }
            if (ce_adds.empty()) continue;

            LRop rop;
            rop.parent_op_id = static_cast<int>(op_idx);
            rop.ce_idx = ce_i;
            rop.ce_has_overridable_del = overridable_del;
            rop.pos_pre = op.pos_pre;
            rop.pos_pre.insert(rop.pos_pre.end(), ce.pos_cond.begin(), ce.pos_cond.end());
            for (int f : op.neg_pre) {
                const int nid = neg_prop_id(f);
                if (nid >= 0) rop.pos_pre.push_back(nid);
            }
            for (int f : ce.neg_cond) {
                const int nid = neg_prop_id(f);
                if (nid >= 0) rop.pos_pre.push_back(nid);
            }
            bool has_non_atom1 = false;
            bool has_non_atom2 = false;
            if (op.extra_cond >= 0 &&
                !extract_and_atoms(extract_and_atoms, op.extra_cond, rop.pos_pre, has_non_atom1)) {
                continue;
            }
            if (ce.extra_cond >= 0 &&
                !extract_and_atoms(extract_and_atoms, ce.extra_cond, rop.pos_pre, has_non_atom2)) {
                continue;
            }
            const int ec1 = has_non_atom1 ? op.extra_cond : -1;
            const int ec2 = has_non_atom2 ? ce.extra_cond : -1;
            if (ec1 >= 0) {
                rop.extra_cond = ec1;
                rop.extra_cond2 = ec2;
            } else {
                rop.extra_cond = ec2;
                rop.extra_cond2 = -1;
            }
            rop.adds = std::move(ce_adds);
            if (!add_lrop(std::move(rop))) return;
        }
        if (use_v21_enhancements_ && !op.cond_effects.empty()) {
            for (const auto& ce : op.cond_effects) {
                for (int af : ce.adds) {
                    if (af >= 0 && af < n_base) {
                        op_any_ce_adds_scratch[static_cast<std::size_t>(af)] = 0;
                    }
                }
            }
        }

        for (int af : op.add_effects) {
            if (af >= 0 && af < n_base) {
                op_adds_scratch[static_cast<std::size_t>(af)] = 0;
            }
        }
    }

    for (const auto& stratum : task_.strata_axioms) {
        for (const auto& ax : stratum) {
            if (ax.head_fact_id < 0) continue;
            LRop rop;
            rop.parent_op_id = -1;
            rop.pos_pre = ax.pos_cond;
            for (int f : ax.neg_cond) {
                const int nid = neg_prop_id(f);
                if (nid >= 0) rop.pos_pre.push_back(nid);
            }
            bool has_non_atom = false;
            if (ax.extra_cond >= 0) {
                if (!extract_and_atoms(extract_and_atoms, ax.extra_cond, rop.pos_pre, has_non_atom)) {
                    continue;
                }
                rop.extra_cond = has_non_atom ? ax.extra_cond : -1;
            }
            rop.adds.push_back(ax.head_fact_id);
            if (!add_lrop(std::move(rop))) return;
        }
    }

    for (const auto& nr : neg_derived_rules) {
        const int head_np = neg_prop_id(nr.head_fact);
        if (head_np < 0) continue;
        LRop rop;
        rop.parent_op_id = -1;
        rop.pos_pre = nr.pos_facts;
        for (int f : nr.neg_facts) {
            const int nid = neg_prop_id(f);
            if (nid >= 0) rop.pos_pre.push_back(nid);
        }
        rop.adds.push_back(head_np);
        if (!add_lrop(std::move(rop))) return;
    }

    // Build CSR prop -> rops (pos_pre)
    const std::size_t np_sz = static_cast<std::size_t>(np);
    std::vector<int> prop_to_rops_offsets(np_sz + 1, 0);
    for (const auto& rop : rops) {
        for (int pre : rop.pos_pre) {
            if (pre >= 0 && pre < np) {
                ++prop_to_rops_offsets[static_cast<std::size_t>(pre) + 1];
            }
        }
    }
    for (std::size_t i = 1; i <= np_sz; ++i) {
        prop_to_rops_offsets[i] += prop_to_rops_offsets[i - 1];
    }
    std::vector<int> prop_to_rops_data(
        static_cast<std::size_t>(prop_to_rops_offsets[np_sz]));
    {
        std::vector<int> write_pos = prop_to_rops_offsets;
        for (std::size_t r = 0; r < rops.size(); ++r) {
            for (int pre : rops[r].pos_pre) {
                if (pre >= 0 && pre < np) {
                    const int pos = write_pos[static_cast<std::size_t>(pre)]++;
                    prop_to_rops_data[static_cast<std::size_t>(pos)] = static_cast<int>(r);
                }
            }
        }
    }

    // Build CSR prop -> complex rops (extra_cond / extra_cond2)
    auto collect_cond_props = [&](auto& self, int node_idx, std::vector<int>& out) -> void {
        if (node_idx < 0) return;
        const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
        switch (n.kind) {
            case CondNode::Kind::True:
            case CondNode::Kind::False:
                break;
            case CondNode::Kind::Atom:
                if (n.fact_id >= 0 && n.fact_id < np) out.push_back(n.fact_id);
                break;
            case CondNode::Kind::Not:
                if (n.children.size() == 1) {
                    const CondNode& ch = task_.cond_nodes[static_cast<std::size_t>(n.children[0])];
                    if (ch.kind == CondNode::Kind::Atom) {
                        const int nid = neg_prop_id(ch.fact_id);
                        if (nid >= 0) out.push_back(nid);
                    }
                }
                break;
            case CondNode::Kind::And:
            case CondNode::Kind::Or:
                for (int c : n.children) self(self, c, out);
                break;
        }
    };

    std::vector<int> prop_to_complex_offsets(np_sz + 1, 0);
    std::vector<int> prop_to_complex_data;
    {
        std::vector<std::vector<int>> rop_cprops(rops.size());
        for (std::size_t r = 0; r < rops.size(); ++r) {
            if (rops[r].extra_cond < 0) continue;
            auto& cp = rop_cprops[r];
            collect_cond_props(collect_cond_props, rops[r].extra_cond, cp);
            if (rops[r].extra_cond2 >= 0) {
                collect_cond_props(collect_cond_props, rops[r].extra_cond2, cp);
            }
            if (!cp.empty()) {
                std::sort(cp.begin(), cp.end());
                cp.erase(std::unique(cp.begin(), cp.end()), cp.end());
                for (int p : cp) {
                    ++prop_to_complex_offsets[static_cast<std::size_t>(p) + 1];
                }
            }
        }
        for (std::size_t i = 1; i <= np_sz; ++i) {
            prop_to_complex_offsets[i] += prop_to_complex_offsets[i - 1];
        }
        prop_to_complex_data.resize(static_cast<std::size_t>(prop_to_complex_offsets[np_sz]));
        std::vector<int> write_pos = prop_to_complex_offsets;
        for (std::size_t r = 0; r < rops.size(); ++r) {
            for (int p : rop_cprops[r]) {
                const int pos = write_pos[static_cast<std::size_t>(p)]++;
                prop_to_complex_data[static_cast<std::size_t>(pos)] = static_cast<int>(r);
            }
        }
    }

    // Collect initial true propositions (positive + negative base)
    std::vector<int> init_props;
    for (std::size_t w = 0; w < ws0.words.size(); ++w) {
        std::uint64_t bits = ws0.words[w];
        const int base_f = static_cast<int>(w) << 6;
        while (bits != 0ULL) {
            const int b = std::countr_zero(bits);
            bits &= (bits - 1ULL);
            const int f = base_f + b;
            if (f >= nf) break;
            init_props.push_back(f);
        }
    }
    for (int slot = 0; slot < num_neg_props_; ++slot) {
        const int bf = neg_slot_to_fact_[static_cast<std::size_t>(slot)];
        if (!ws0.test(bf)) {
            init_props.push_back(nf + slot);
        }
    }

    // RPG scratch structures
    std::vector<int> unsat_count = base_unsat;
    std::vector<int> prop_reached_stamp(np_sz, 0);
    std::vector<int> prop_blocked_stamp(np_sz, 0);
    std::vector<int> rop_fired_stamp(rops.size(), 0);
    std::vector<int> rop_touched_stamp(rops.size(), 0);
    std::vector<int> rop_achiever_stamp(rops.size(), 0);
    std::vector<int> dirty_rops;
    std::vector<int> prop_queue;
    dirty_rops.reserve(4096);
    prop_queue.reserve(4096);
    int stamp = 0;

    // 3. Unrestricted initial RPG (for DTG reachable values and achiever reachability)
    std::vector<char> rpg_reached(np_sz, 0);
    std::vector<char> op_rpg_reachable(task_.operators.size(), 0);
    {
        ++stamp;
        dirty_rops.clear();
        prop_queue.clear();

        auto fire_init_rop = [&](int rop_id) {
            rop_fired_stamp[static_cast<std::size_t>(rop_id)] = stamp;
            const int op_id = rops[static_cast<std::size_t>(rop_id)].parent_op_id;
            if (op_id >= 0) {
                op_rpg_reachable[static_cast<std::size_t>(op_id)] = 1;
            }
            for (int eff : rops[static_cast<std::size_t>(rop_id)].adds) {
                if (prop_reached_stamp[static_cast<std::size_t>(eff)] != stamp) {
                    prop_reached_stamp[static_cast<std::size_t>(eff)] = stamp;
                    prop_queue.push_back(eff);
                }
            }
        };

        for (int p : init_props) {
            prop_reached_stamp[static_cast<std::size_t>(p)] = stamp;
            prop_queue.push_back(p);
        }
        for (int rop_id : zero_pre_rops) {
            fire_init_rop(rop_id);
        }
        for (int rop_id : zero_pre_complex_rops) {
            const auto& rop = rops[static_cast<std::size_t>(rop_id)];
            if (eval_cond_stamp(eval_cond_stamp, rop.extra_cond, prop_reached_stamp, stamp) &&
                (rop.extra_cond2 < 0 ||
                 eval_cond_stamp(eval_cond_stamp, rop.extra_cond2, prop_reached_stamp, stamp))) {
                fire_init_rop(rop_id);
            }
        }

        for (std::size_t qi = 0; qi < prop_queue.size(); ++qi) {
            if ((qi & 4095ULL) == 0ULL) guard.check_periodic();
            const int p = prop_queue[qi];
            const std::size_t pidx = static_cast<std::size_t>(p);
            const int beg = prop_to_rops_offsets[pidx];
            const int end = prop_to_rops_offsets[pidx + 1];
            for (int idx = beg; idx < end; ++idx) {
                const int rop_id = prop_to_rops_data[static_cast<std::size_t>(idx)];
                if (rop_fired_stamp[static_cast<std::size_t>(rop_id)] == stamp) continue;
                if (rop_touched_stamp[static_cast<std::size_t>(rop_id)] != stamp) {
                    rop_touched_stamp[static_cast<std::size_t>(rop_id)] = stamp;
                    dirty_rops.push_back(rop_id);
                }
                if (--unsat_count[static_cast<std::size_t>(rop_id)] <= 0) {
                    const auto& rop = rops[static_cast<std::size_t>(rop_id)];
                    if (rop.extra_cond < 0 ||
                        (eval_cond_stamp(eval_cond_stamp, rop.extra_cond, prop_reached_stamp, stamp) &&
                         (rop.extra_cond2 < 0 ||
                          eval_cond_stamp(eval_cond_stamp, rop.extra_cond2, prop_reached_stamp, stamp)))) {
                        fire_init_rop(rop_id);
                    }
                }
            }

            const int cbeg = prop_to_complex_offsets[pidx];
            const int cend = prop_to_complex_offsets[pidx + 1];
            for (int idx = cbeg; idx < cend; ++idx) {
                const int rop_id = prop_to_complex_data[static_cast<std::size_t>(idx)];
                if (rop_fired_stamp[static_cast<std::size_t>(rop_id)] == stamp) continue;
                if (unsat_count[static_cast<std::size_t>(rop_id)] > 0) continue;
                const auto& rop = rops[static_cast<std::size_t>(rop_id)];
                if (eval_cond_stamp(eval_cond_stamp, rop.extra_cond, prop_reached_stamp, stamp) &&
                    (rop.extra_cond2 < 0 ||
                     eval_cond_stamp(eval_cond_stamp, rop.extra_cond2, prop_reached_stamp, stamp))) {
                    fire_init_rop(rop_id);
                }
            }
        }

        for (int p : prop_queue) {
            rpg_reached[static_cast<std::size_t>(p)] = 1;
        }
        for (int rop_id : dirty_rops) {
            unsat_count[static_cast<std::size_t>(rop_id)] =
                base_unsat[static_cast<std::size_t>(rop_id)];
        }

        // Also mark RPG-reachable 0-effect operators
        for (std::size_t op_idx = 0; op_idx < task_.operators.size(); ++op_idx) {
            if ((op_idx & 4095ULL) == 0ULL) {
                guard.check_periodic();
                if (use_v30_landmarks_ && budget_exceeded()) return;
            }
            if (op_rpg_reachable[op_idx]) continue;
            const auto& op = task_.operators[op_idx];
            bool ok = true;
            for (int f : op.pos_pre) {
                if (!rpg_reached[static_cast<std::size_t>(f)]) { ok = false; break; }
            }
            if (!ok) continue;
            for (int f : op.neg_pre) {
                const int nid = neg_prop_id(f);
                if (nid >= 0 && !rpg_reached[static_cast<std::size_t>(nid)]) { ok = false; break; }
            }
            if (!ok) continue;
            if (op.extra_cond >= 0 &&
                !eval_cond_stamp(eval_cond_stamp, op.extra_cond, prop_reached_stamp, stamp)) {
                continue;
            }
            op_rpg_reachable[op_idx] = 1;
        }
    }

    // Precompute CSR base prop -> operators unconditionally guaranteeing that prop (for blocked RPG)
    std::vector<int> prop_to_excl_ops_offsets;
    std::vector<int> prop_to_excl_ops_data;
    std::vector<int> op_excluded_stamp;
    if (use_v21_enhancements_) {
        prop_to_excl_ops_offsets.assign(np_sz + 1, 0);
        op_excluded_stamp.assign(task_.operators.size(), 0);
        std::vector<char> op_dels_seen_scratch(static_cast<std::size_t>(std::max(1, n_base)), 0);

        for (std::size_t op_idx = 0; op_idx < task_.operators.size(); ++op_idx) {
            if ((op_idx & 4095ULL) == 0ULL) {
                guard.check_periodic();
                if (use_v30_landmarks_ && budget_exceeded()) return;
            }
            if (!op_rpg_reachable[op_idx]) continue;
            const auto& op = task_.operators[op_idx];
            for (int af : op.add_effects) {
                if (af >= 0 && af < n_base && !op_adds_scratch[static_cast<std::size_t>(af)]) {
                    op_adds_scratch[static_cast<std::size_t>(af)] = 1;
                    ++prop_to_excl_ops_offsets[static_cast<std::size_t>(af) + 1];
                }
            }
            if (!op.del_effects.empty()) {
                for (const auto& ce : op.cond_effects) {
                    for (int af : ce.adds) {
                        if (af >= 0 && af < n_base) {
                            op_any_ce_adds_scratch[static_cast<std::size_t>(af)] = 1;
                        }
                    }
                }
                for (int df : op.del_effects) {
                    if (df >= 0 && df < n_base &&
                        !op_adds_scratch[static_cast<std::size_t>(df)] &&
                        !op_any_ce_adds_scratch[static_cast<std::size_t>(df)] &&
                        !op_dels_seen_scratch[static_cast<std::size_t>(df)]) {
                        op_dels_seen_scratch[static_cast<std::size_t>(df)] = 1;
                        const int nid = neg_prop_id(df);
                        if (nid >= 0) {
                            ++prop_to_excl_ops_offsets[static_cast<std::size_t>(nid) + 1];
                        }
                    }
                }
                for (int df : op.del_effects) {
                    if (df >= 0 && df < n_base) {
                        op_dels_seen_scratch[static_cast<std::size_t>(df)] = 0;
                    }
                }
                for (const auto& ce : op.cond_effects) {
                    for (int af : ce.adds) {
                        if (af >= 0 && af < n_base) {
                            op_any_ce_adds_scratch[static_cast<std::size_t>(af)] = 0;
                        }
                    }
                }
            }
            for (int af : op.add_effects) {
                if (af >= 0 && af < n_base) {
                    op_adds_scratch[static_cast<std::size_t>(af)] = 0;
                }
            }
        }

        for (std::size_t i = 1; i <= np_sz; ++i) {
            prop_to_excl_ops_offsets[i] += prop_to_excl_ops_offsets[i - 1];
        }
        prop_to_excl_ops_data.resize(
            static_cast<std::size_t>(prop_to_excl_ops_offsets[np_sz]));
        std::vector<int> write_pos = prop_to_excl_ops_offsets;

        for (std::size_t op_idx = 0; op_idx < task_.operators.size(); ++op_idx) {
            if ((op_idx & 4095ULL) == 0ULL) {
                guard.check_periodic();
                if (use_v30_landmarks_ && budget_exceeded()) return;
            }
            if (!op_rpg_reachable[op_idx]) continue;
            const auto& op = task_.operators[op_idx];
            const int op_id = static_cast<int>(op_idx);
            for (int af : op.add_effects) {
                if (af >= 0 && af < n_base && !op_adds_scratch[static_cast<std::size_t>(af)]) {
                    op_adds_scratch[static_cast<std::size_t>(af)] = 1;
                    prop_to_excl_ops_data[static_cast<std::size_t>(
                        write_pos[static_cast<std::size_t>(af)]++)] = op_id;
                }
            }
            if (!op.del_effects.empty()) {
                for (const auto& ce : op.cond_effects) {
                    for (int af : ce.adds) {
                        if (af >= 0 && af < n_base) {
                            op_any_ce_adds_scratch[static_cast<std::size_t>(af)] = 1;
                        }
                    }
                }
                for (int df : op.del_effects) {
                    if (df >= 0 && df < n_base &&
                        !op_adds_scratch[static_cast<std::size_t>(df)] &&
                        !op_any_ce_adds_scratch[static_cast<std::size_t>(df)] &&
                        !op_dels_seen_scratch[static_cast<std::size_t>(df)]) {
                        op_dels_seen_scratch[static_cast<std::size_t>(df)] = 1;
                        const int nid = neg_prop_id(df);
                        if (nid >= 0) {
                            prop_to_excl_ops_data[static_cast<std::size_t>(
                                write_pos[static_cast<std::size_t>(nid)]++)] = op_id;
                        }
                    }
                }
                for (int df : op.del_effects) {
                    if (df >= 0 && df < n_base) {
                        op_dels_seen_scratch[static_cast<std::size_t>(df)] = 0;
                    }
                }
                for (const auto& ce : op.cond_effects) {
                    for (int af : ce.adds) {
                        if (af >= 0 && af < n_base) {
                            op_any_ce_adds_scratch[static_cast<std::size_t>(af)] = 0;
                        }
                    }
                }
            }
            for (int af : op.add_effects) {
                if (af >= 0 && af < n_base) {
                    op_adds_scratch[static_cast<std::size_t>(af)] = 0;
                }
            }
        }
    }
    decltype(op_any_ce_adds_scratch)().swap(op_any_ce_adds_scratch);

    // Compact list of initially RPG-reachable propositions for RHW forward natural orderings
    // (populated up front in v0.17 mode, or lazily in v0.18+ only if the 16 MiB bitset cap is hit)
    std::vector<int> init_reached_props;
    bool init_reached_props_built = false;
    auto build_init_reached_props = [&]() {
        if (init_reached_props_built) return;
        init_reached_props_built = true;
        init_reached_props.reserve(static_cast<std::size_t>(std::min(np, 4096)));
        if (use_v21_enhancements_ && use_v18_enhancements) {
            for (int p = 0; p < np; ++p) {
                if (rpg_reached[static_cast<std::size_t>(p)]) {
                    init_reached_props.push_back(p);
                }
            }
        } else {
            for (int p = 0; p < n_base; ++p) {
                if (rpg_reached[static_cast<std::size_t>(p)]) {
                    init_reached_props.push_back(p);
                }
            }
            for (int slot = 0; slot < num_neg_props_; ++slot) {
                if (neg_slot_to_fact_[static_cast<std::size_t>(slot)] < n_base) {
                    const int p = nf + slot;
                    if (rpg_reached[static_cast<std::size_t>(p)]) {
                        init_reached_props.push_back(p);
                    }
                }
            }
        }
    };
    if (!use_v18_enhancements && np <= 40000) {
        build_init_reached_props();
    }

    // Precompute FDR initial values and RPG-reached values per variable
    std::vector<int> var_init_val;
    std::vector<std::vector<char>> var_val_reached;
    if (valid_fdr != nullptr) {
        const int nvars = valid_fdr->num_vars();
        var_init_val.resize(static_cast<std::size_t>(nvars), 0);
        var_val_reached.resize(static_cast<std::size_t>(nvars));
        for (int v = 0; v < nvars; ++v) {
            const int D = valid_fdr->var_domain_size(v);
            var_val_reached[static_cast<std::size_t>(v)].assign(static_cast<std::size_t>(D), 0);
            int init_v = valid_fdr->var_none_val(v);
            for (int val = 0; val < D; ++val) {
                const int f = valid_fdr->var_fact(v, val);
                if (f >= 0) {
                    if (ws0.test(f)) init_v = val;
                    if (rpg_reached[static_cast<std::size_t>(f)]) {
                        var_val_reached[static_cast<std::size_t>(v)][static_cast<std::size_t>(val)] = 1;
                    }
                }
            }
            var_init_val[static_cast<std::size_t>(v)] = init_v;
            if (init_v >= 0 && init_v < D) {
                var_val_reached[static_cast<std::size_t>(v)][static_cast<std::size_t>(init_v)] = 1;
            }
        }
        for (std::size_t op_idx = 0; op_idx < task_.operators.size(); ++op_idx) {
            if ((op_idx & 4095ULL) == 0ULL) {
                guard.check_periodic();
                if (use_v30_landmarks_ && budget_exceeded()) return;
            }
            if (!op_rpg_reachable[op_idx]) continue;
            const auto& op = task_.operators[op_idx];
            for (int df : op.del_effects) {
                if (df < 0 || df >= n_base) continue;
                const int v = valid_fdr->fact_to_var(df);
                const int nv = valid_fdr->var_none_val(v);
                if (nv >= 0) {
                    var_val_reached[static_cast<std::size_t>(v)][static_cast<std::size_t>(nv)] = 1;
                }
            }
            for (const auto& ce : op.cond_effects) {
                for (int df : ce.dels) {
                    if (df < 0 || df >= n_base) continue;
                    const int v = valid_fdr->fact_to_var(df);
                    const int nv = valid_fdr->var_none_val(v);
                    if (nv >= 0) {
                        var_val_reached[static_cast<std::size_t>(v)][static_cast<std::size_t>(nv)] = 1;
                    }
                }
            }
        }
    }

    // 4. Landmark registry, cycle checking, and atomic superseding
    std::unordered_map<FactKey, int, FactKeyHash> lm_map;
    std::vector<int> prop_to_atomic_lm(np_sz, -1);
    std::vector<std::vector<int>> prop_to_disj_lms(np_sz);
    std::vector<int> worklist;
    worklist.reserve(1024);

    // Cycle check helper across combined {gn_succs, ord_succs} DAG
    std::vector<int> cycle_visited(kMaxLandmarks, 0);
    int cycle_stamp = 0;
    std::vector<int> cycle_queue;
    cycle_queue.reserve(256);

    auto creates_cycle = [&](int pred_id, int cur_id) -> bool {
        if (pred_id == cur_id) return true;
        const auto& cur_node = landmarks_[static_cast<std::size_t>(cur_id)];
        if (cur_node.gn_succs.empty() && cur_node.ord_succs.empty()) return false;
        ++cycle_stamp;
        cycle_queue.clear();
        cycle_visited[static_cast<std::size_t>(cur_id)] = cycle_stamp;
        cycle_queue.push_back(cur_id);
        for (std::size_t qi = 0; qi < cycle_queue.size(); ++qi) {
            const int u = cycle_queue[qi];
            const auto& u_node = landmarks_[static_cast<std::size_t>(u)];
            for (int v : u_node.gn_succs) {
                if (landmarks_[static_cast<std::size_t>(v)].inactive) continue;
                if (v == pred_id) return true;
                if (cycle_visited[static_cast<std::size_t>(v)] != cycle_stamp) {
                    cycle_visited[static_cast<std::size_t>(v)] = cycle_stamp;
                    cycle_queue.push_back(v);
                }
            }
            for (int v : u_node.ord_succs) {
                if (landmarks_[static_cast<std::size_t>(v)].inactive) continue;
                if (v == pred_id) return true;
                if (cycle_visited[static_cast<std::size_t>(v)] != cycle_stamp) {
                    cycle_visited[static_cast<std::size_t>(v)] = cycle_stamp;
                    cycle_queue.push_back(v);
                }
            }
        }
        return false;
    };

    auto try_add_gn_edge = [&](int pred_id, int cur_id) -> bool {
        if (pred_id < 0 || cur_id < 0 || pred_id == cur_id) return false;
        auto& pred_node = landmarks_[static_cast<std::size_t>(pred_id)];
        auto& cur_node = landmarks_[static_cast<std::size_t>(cur_id)];
        if (pred_node.inactive || cur_node.inactive) return false;

        if (std::find(cur_node.gn_preds.begin(), cur_node.gn_preds.end(), pred_id) !=
            cur_node.gn_preds.end()) {
            return true;
        }
        if (creates_cycle(pred_id, cur_id)) {
            return false;
        }
        // Promote existing ord edge if present
        if (std::find(cur_node.ord_preds.begin(), cur_node.ord_preds.end(), pred_id) !=
            cur_node.ord_preds.end()) {
            erase_val(cur_node.ord_preds, pred_id);
            erase_val(pred_node.ord_succs, cur_id);
        }
        cur_node.gn_preds.push_back(pred_id);
        pred_node.gn_succs.push_back(cur_id);
        return true;
    };

    auto try_add_ord_edge = [&](int pred_id, int cur_id) -> bool {
        if (pred_id < 0 || cur_id < 0 || pred_id == cur_id) return false;
        auto& pred_node = landmarks_[static_cast<std::size_t>(pred_id)];
        auto& cur_node = landmarks_[static_cast<std::size_t>(cur_id)];
        if (pred_node.inactive || cur_node.inactive) return false;

        if (std::find(cur_node.gn_preds.begin(), cur_node.gn_preds.end(), pred_id) !=
            cur_node.gn_preds.end()) {
            return true;
        }
        if (std::find(cur_node.ord_preds.begin(), cur_node.ord_preds.end(), pred_id) !=
            cur_node.ord_preds.end()) {
            return true;
        }
        if (creates_cycle(pred_id, cur_id)) {
            return false;
        }
        cur_node.ord_preds.push_back(pred_id);
        pred_node.ord_succs.push_back(cur_id);
        return true;
    };

    auto supersede_disj_with_atom = [&](int atom_id, int d_id) {
        auto& d_node = landmarks_[static_cast<std::size_t>(d_id)];
        if (d_node.inactive || d_id == atom_id) return;
        if (d_node.is_goal && !landmarks_[static_cast<std::size_t>(atom_id)].is_goal) {
            return; // Keep disjunctive goal active if atomic landmark is not a goal
        }

        std::vector<int> old_gn_preds = std::move(d_node.gn_preds);
        std::vector<int> old_gn_succs = std::move(d_node.gn_succs);
        std::vector<int> old_ord_preds = std::move(d_node.ord_preds);
        std::vector<int> old_ord_succs = std::move(d_node.ord_succs);
        d_node.gn_preds.clear();
        d_node.gn_succs.clear();
        d_node.ord_preds.clear();
        d_node.ord_succs.clear();
        d_node.inactive = true;

        for (int u : old_gn_preds) {
            erase_val(landmarks_[static_cast<std::size_t>(u)].gn_succs, d_id);
        }
        for (int v : old_gn_succs) {
            erase_val(landmarks_[static_cast<std::size_t>(v)].gn_preds, d_id);
        }
        for (int u : old_ord_preds) {
            erase_val(landmarks_[static_cast<std::size_t>(u)].ord_succs, d_id);
        }
        for (int v : old_ord_succs) {
            erase_val(landmarks_[static_cast<std::size_t>(v)].ord_preds, d_id);
        }

        // Sound rewiring: any predecessor u of {a, b} precedes a via weak natural ordering (_n),
        // NOT greedy-necessary (_gn) because {a, b} may have been achieved earlier via b.
        // Outgoing edges ({a, b} -> v) are dropped because v may be achieved via b before a holds.
        for (int u : old_gn_preds) {
            try_add_ord_edge(u, atom_id);
        }
        for (int u : old_ord_preds) {
            try_add_ord_edge(u, atom_id);
        }
    };

    auto add_or_get_landmark_key = [&](FactKey key, bool is_goal) -> int {
        const std::uint8_t max_lm_facts =
            use_v30_landmarks_ ? kMaxDisjFactsV30 : static_cast<std::uint8_t>(8);
        if (key.len == 0 || key.len > max_lm_facts) return -1;
        if (key.len > 1) {
            if (key.len <= 8) {
                const int n = static_cast<int>(key.len);
                for (int i = 1; i < n; ++i) {
                    const int val = key.facts[static_cast<std::size_t>(i)];
                    int j = i - 1;
                    while (j >= 0 && key.facts[static_cast<std::size_t>(j)] > val) {
                        key.facts[static_cast<std::size_t>(j + 1)] =
                            key.facts[static_cast<std::size_t>(j)];
                        --j;
                    }
                    key.facts[static_cast<std::size_t>(j + 1)] = val;
                }
                int write = 1;
                for (int i = 1; i < n; ++i) {
                    if (key.facts[static_cast<std::size_t>(i)] !=
                        key.facts[static_cast<std::size_t>(write - 1)]) {
                        key.facts[static_cast<std::size_t>(write++)] =
                            key.facts[static_cast<std::size_t>(i)];
                    }
                }
                key.len = static_cast<std::uint8_t>(write);
                key.extra_facts.clear();
            } else {
                std::array<int, kMaxDisjFactsV30> tmp{};
                const int n = static_cast<int>(key.len);
                for (int i = 0; i < n; ++i) {
                    tmp[static_cast<std::size_t>(i)] = key.fact_at(static_cast<std::uint8_t>(i));
                }
                std::sort(tmp.begin(), tmp.begin() + n);
                const int write = static_cast<int>(
                    std::unique(tmp.begin(), tmp.begin() + n) - tmp.begin());
                key.len = static_cast<std::uint8_t>(write);
                const int inline_n = std::min(write, 8);
                for (int i = 0; i < inline_n; ++i) {
                    key.facts[static_cast<std::size_t>(i)] = tmp[static_cast<std::size_t>(i)];
                }
                key.extra_facts.clear();
                if (write > 8) {
                    key.extra_facts.assign(tmp.begin() + 8, tmp.begin() + write);
                }
            }
        }

        auto it = lm_map.find(key);
        if (it != lm_map.end()) {
            const int id = it->second;
            auto& node = landmarks_[static_cast<std::size_t>(id)];
            if (node.inactive) {
                return -1;
            }
            if (is_goal && !node.is_goal) {
                node.is_goal = true;
                if (key.len == 1) {
                    const int p = key.facts[0];
                    for (int d_id : prop_to_disj_lms[static_cast<std::size_t>(p)]) {
                        supersede_disj_with_atom(id, d_id);
                    }
                }
            }
            return id;
        }

        if (static_cast<int>(landmarks_.size()) >= kMaxLandmarks) {
            return -1;
        }

        const int id = static_cast<int>(landmarks_.size());
        LandmarkNode node;
        node.facts = key.facts;
        node.extra_facts = key.extra_facts;
        node.num_facts = key.len;
        node.is_goal = is_goal;
        landmarks_.push_back(std::move(node));
        lm_map.emplace(key, id);

        if (key.len == 1) {
            const int p = key.facts[0];
            prop_to_atomic_lm[static_cast<std::size_t>(p)] = id;
            for (int d_id : prop_to_disj_lms[static_cast<std::size_t>(p)]) {
                supersede_disj_with_atom(id, d_id);
            }
        } else {
            for (std::uint8_t k = 0; k < key.len; ++k) {
                prop_to_disj_lms[static_cast<std::size_t>(key.fact_at(k))].push_back(id);
            }
        }

        if (!is_satisfied(landmarks_[static_cast<std::size_t>(id)], ws0)) {
            worklist.push_back(id);
        }
        return id;
    };

    auto add_or_get_atomic = [&](int fact_id, bool is_goal) -> int {
        FactKey key;
        key.facts[0] = fact_id;
        key.len = 1;
        return add_or_get_landmark_key(key, is_goal);
    };

    auto add_or_get_disj = [&](const std::vector<int>& facts, bool is_goal) -> int {
        if (facts.empty() || facts.size() > 4) return -1;
        FactKey key;
        key.len = static_cast<std::uint8_t>(facts.size());
        for (std::uint8_t k = 0; k < key.len; ++k) {
            key.facts[k] = facts[k];
        }
        return add_or_get_landmark_key(key, is_goal);
    };

    // Seed goal landmarks from goal_pos, goal_neg, and goal_extra_cond
    for (int g : task_.goal_pos) {
        if (g >= 0 && g < nf) {
            add_or_get_atomic(g, true);
        }
    }
    for (int ng : task_.goal_neg) {
        const int nid = neg_prop_id(ng);
        if (nid >= 0) {
            add_or_get_atomic(nid, true);
        }
    }

    auto seed_goal_cond = [&](auto& self, int node_idx) -> void {
        if (node_idx < 0) return;
        const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
        switch (n.kind) {
            case CondNode::Kind::True:
            case CondNode::Kind::False:
                break;
            case CondNode::Kind::Atom:
                add_or_get_atomic(n.fact_id, true);
                break;
            case CondNode::Kind::Not:
                if (n.children.size() == 1) {
                    const CondNode& ch = task_.cond_nodes[static_cast<std::size_t>(n.children[0])];
                    if (ch.kind == CondNode::Kind::Atom) {
                        const int nid = neg_prop_id(ch.fact_id);
                        if (nid >= 0) add_or_get_atomic(nid, true);
                    }
                }
                break;
            case CondNode::Kind::And:
                for (int c : n.children) {
                    self(self, c);
                }
                break;
            case CondNode::Kind::Or: {
                if (n.children.empty() || n.children.size() > 4) break;
                FactKey disj;
                bool all_lits = true;
                for (int c : n.children) {
                    const CondNode& cn = task_.cond_nodes[static_cast<std::size_t>(c)];
                    if (cn.kind == CondNode::Kind::Atom) {
                        disj.facts[disj.len++] = cn.fact_id;
                    } else if (cn.kind == CondNode::Kind::Not && cn.children.size() == 1) {
                        const CondNode& ch = task_.cond_nodes[static_cast<std::size_t>(cn.children[0])];
                        if (ch.kind == CondNode::Kind::Atom) {
                            const int nid = neg_prop_id(ch.fact_id);
                            if (nid >= 0) {
                                disj.facts[disj.len++] = nid;
                            } else {
                                all_lits = false;
                                break;
                            }
                        } else {
                            all_lits = false;
                            break;
                        }
                    } else {
                        all_lits = false;
                        break;
                    }
                }
                if (all_lits && disj.len > 0) {
                    add_or_get_landmark_key(disj, true);
                }
                break;
            }
        }
    };
    if (task_.goal_extra_cond >= 0) {
        seed_goal_cond(seed_goal_cond, task_.goal_extra_cond);
    }

    // Seed sound external disjunctive landmarks (e.g., v0.29/v0.30 resettable-lock set-cover landmarks)
    if (extra_disj_landmarks != nullptr) {
        const std::size_t max_ext_disj =
            use_v30_landmarks_ ? static_cast<std::size_t>(kMaxDisjFactsV30) : 8ULL;
        for (const auto& disj_vec : *extra_disj_landmarks) {
            if (disj_vec.empty() || disj_vec.size() > max_ext_disj) continue;
            FactKey key;
            bool ok = true;
            for (int f : disj_vec) {
                if (f < 0 || f >= nf) {
                    ok = false;
                    break;
                }
                key.push_fact(f);
            }
            if (ok && key.len > 0) {
                add_or_get_landmark_key(std::move(key), false);
            }
        }
    }

    if (landmarks_.empty()) {
        return;
    }

    // 5. Discovery loop: RHW shared/disjunctive landmarks + binary init + DTG critical values
    std::vector<int> first_achievers;
    std::vector<int> common_pre;
    std::vector<int> next_common_pre;
    first_achievers.reserve(128);

    std::vector<int> class_stamp(static_cast<std::size_t>(num_disj_classes), 0);
    std::vector<int> class_count(static_cast<std::size_t>(num_disj_classes), 0);
    int cstamp = 0;
    std::vector<int> cand_classes;
    std::vector<int> next_cand_classes;

    std::vector<int> dtg_vis;
    std::vector<int> dtg_queue;
    std::vector<char> dtg_blocked_reached;
    std::vector<int> s_c_scratch;
    s_c_scratch.reserve(4);

    constexpr std::size_t kMaxTotalFwdEntries = 250000;
    constexpr std::size_t kMaxPerLmFwd = 512;
    constexpr std::size_t kMaxFwdBitsetBytes = 16ULL * 1024ULL * 1024ULL;
    const std::size_t fwd_words = (np_sz + 63ULL) >> 6;
    const std::size_t max_bitset_lms =
        (use_v18_enhancements && fwd_words > 0)
            ? (kMaxFwdBitsetBytes / (fwd_words * sizeof(std::uint64_t)))
            : 0ULL;
    std::vector<int> fwd_bitset_idx;
    std::vector<std::uint64_t> fwd_bitset_data;
    std::size_t num_fwd_bitsets = 0;
    std::vector<std::vector<int>> fwd_unreached;
    std::size_t total_fwd_entries = 0;

    auto is_base_prop = [&](int p) -> bool {
        if (p < n_base) return true;
        if (p >= nf) {
            return neg_slot_to_fact_[static_cast<std::size_t>(p - nf)] < n_base;
        }
        return false;
    };

    bool step5_timed_out = false;
    for (std::size_t wi = 0; wi < worklist.size(); ++wi) {
        guard.check_periodic();
        if (budget_exceeded()) {
            step5_timed_out = true;
            break;
        }
        if (static_cast<int>(landmarks_.size()) >= kMaxLandmarks) {
            break;
        }

        const int cur_lm_id = worklist[wi];
        const auto& cur_lm_ref = landmarks_[static_cast<std::size_t>(cur_lm_id)];
        if (cur_lm_ref.inactive) {
            continue;
        }
        std::array<int, kMaxDisjFactsV30> cur_facts{};
        const std::uint8_t cur_nfacts = cur_lm_ref.num_facts;
        for (std::uint8_t k = 0; k < cur_nfacts; ++k) {
            cur_facts[k] = cur_lm_ref.fact_at(k);
        }

        // Blocked RPG for cur_facts
        ++stamp;
        dirty_rops.clear();
        prop_queue.clear();
        first_achievers.clear();

        for (std::uint8_t k = 0; k < cur_nfacts; ++k) {
            prop_blocked_stamp[static_cast<std::size_t>(cur_facts[k])] = stamp;
        }
        if (use_v21_enhancements_) {
            for (std::uint8_t k = 0; k < cur_nfacts; ++k) {
                const int p = cur_facts[k];
                if (is_base_prop(p)) {
                    const int beg = prop_to_excl_ops_offsets[static_cast<std::size_t>(p)];
                    const int end = prop_to_excl_ops_offsets[static_cast<std::size_t>(p) + 1];
                    for (int idx = beg; idx < end; ++idx) {
                        const int op_id = prop_to_excl_ops_data[static_cast<std::size_t>(idx)];
                        op_excluded_stamp[static_cast<std::size_t>(op_id)] = stamp;
                    }
                }
            }
        }

        auto fire_rop = [&](int rop_id) {
            rop_fired_stamp[static_cast<std::size_t>(rop_id)] = stamp;
            const auto& rop = rops[static_cast<std::size_t>(rop_id)];
            if (use_v21_enhancements_ && rop.parent_op_id >= 0) {
                if (op_excluded_stamp[static_cast<std::size_t>(rop.parent_op_id)] == stamp) {
                    for (int eff : rop.adds) {
                        if (prop_blocked_stamp[static_cast<std::size_t>(eff)] == stamp) {
                            if (rop_achiever_stamp[static_cast<std::size_t>(rop_id)] != stamp) {
                                rop_achiever_stamp[static_cast<std::size_t>(rop_id)] = stamp;
                                first_achievers.push_back(rop_id);
                            }
                            break;
                        }
                    }
                    return;
                }
                if (rop.ce_idx >= 0) {
                    bool hit_blocked = false;
                    bool ce_excl = false;
                    for (int eff : rop.adds) {
                        if (prop_blocked_stamp[static_cast<std::size_t>(eff)] == stamp) {
                            hit_blocked = true;
                            if (!rop.ce_has_overridable_del || eff < n_base) {
                                ce_excl = true;
                                break;
                            } else if (eff >= nf) {
                                const int df = neg_slot_to_fact_[static_cast<std::size_t>(eff - nf)];
                                const auto& pop =
                                    task_.operators[static_cast<std::size_t>(rop.parent_op_id)];
                                bool readded = false;
                                for (const auto& ce2 : pop.cond_effects) {
                                    if (std::find(ce2.adds.begin(), ce2.adds.end(), df) !=
                                        ce2.adds.end()) {
                                        readded = true;
                                        break;
                                    }
                                }
                                if (!readded) {
                                    ce_excl = true;
                                    break;
                                }
                            }
                        }
                    }
                    if (hit_blocked) {
                        if (rop_achiever_stamp[static_cast<std::size_t>(rop_id)] != stamp) {
                            rop_achiever_stamp[static_cast<std::size_t>(rop_id)] = stamp;
                            first_achievers.push_back(rop_id);
                        }
                        if (ce_excl) return;
                    }
                }
            }
            for (int eff : rop.adds) {
                if (prop_blocked_stamp[static_cast<std::size_t>(eff)] == stamp) {
                    if (rop_achiever_stamp[static_cast<std::size_t>(rop_id)] != stamp) {
                        rop_achiever_stamp[static_cast<std::size_t>(rop_id)] = stamp;
                        first_achievers.push_back(rop_id);
                    }
                } else if (prop_reached_stamp[static_cast<std::size_t>(eff)] != stamp) {
                    prop_reached_stamp[static_cast<std::size_t>(eff)] = stamp;
                    prop_queue.push_back(eff);
                }
            }
        };

        for (int p : init_props) {
            prop_reached_stamp[static_cast<std::size_t>(p)] = stamp;
            prop_queue.push_back(p);
        }
        for (int rop_id : zero_pre_rops) {
            fire_rop(rop_id);
        }
        for (int rop_id : zero_pre_complex_rops) {
            const auto& rop = rops[static_cast<std::size_t>(rop_id)];
            if (eval_cond_stamp(eval_cond_stamp, rop.extra_cond, prop_reached_stamp, stamp) &&
                (rop.extra_cond2 < 0 ||
                 eval_cond_stamp(eval_cond_stamp, rop.extra_cond2, prop_reached_stamp, stamp))) {
                fire_rop(rop_id);
            }
        }

        for (std::size_t qi = 0; qi < prop_queue.size(); ++qi) {
            const int p = prop_queue[qi];
            const std::size_t pidx = static_cast<std::size_t>(p);
            const int beg = prop_to_rops_offsets[pidx];
            const int end = prop_to_rops_offsets[pidx + 1];
            for (int idx = beg; idx < end; ++idx) {
                const int rop_id = prop_to_rops_data[static_cast<std::size_t>(idx)];
                if (rop_fired_stamp[static_cast<std::size_t>(rop_id)] == stamp) continue;

                if (rop_touched_stamp[static_cast<std::size_t>(rop_id)] != stamp) {
                    rop_touched_stamp[static_cast<std::size_t>(rop_id)] = stamp;
                    dirty_rops.push_back(rop_id);
                }
                if (--unsat_count[static_cast<std::size_t>(rop_id)] <= 0) {
                    const auto& rop = rops[static_cast<std::size_t>(rop_id)];
                    if (rop.extra_cond < 0 ||
                        (eval_cond_stamp(eval_cond_stamp, rop.extra_cond, prop_reached_stamp, stamp) &&
                         (rop.extra_cond2 < 0 ||
                          eval_cond_stamp(eval_cond_stamp, rop.extra_cond2, prop_reached_stamp, stamp)))) {
                        fire_rop(rop_id);
                    }
                }
            }

            const int cbeg = prop_to_complex_offsets[pidx];
            const int cend = prop_to_complex_offsets[pidx + 1];
            for (int idx = cbeg; idx < cend; ++idx) {
                const int rop_id = prop_to_complex_data[static_cast<std::size_t>(idx)];
                if (rop_fired_stamp[static_cast<std::size_t>(rop_id)] == stamp) continue;
                if (unsat_count[static_cast<std::size_t>(rop_id)] > 0) continue;
                const auto& rop = rops[static_cast<std::size_t>(rop_id)];
                if (eval_cond_stamp(eval_cond_stamp, rop.extra_cond, prop_reached_stamp, stamp) &&
                    (rop.extra_cond2 < 0 ||
                     eval_cond_stamp(eval_cond_stamp, rop.extra_cond2, prop_reached_stamp, stamp))) {
                    fire_rop(rop_id);
                }
            }
        }

        for (int rop_id : dirty_rops) {
            unsat_count[static_cast<std::size_t>(rop_id)] =
                base_unsat[static_cast<std::size_t>(rop_id)];
        }

        // RHW forward natural orderings: record blocked-RPG reachability per landmark L1
        {
            bool record_fwd = use_v21_enhancements_ && use_v18_enhancements;
            if (!record_fwd) {
                record_fwd = true;
                for (std::uint8_t k = 0; k < cur_nfacts; ++k) {
                    if (!is_base_prop(cur_facts[k])) {
                        record_fwd = false;
                        break;
                    }
                }
            }
            if (record_fwd) {
                if (use_v18_enhancements && num_fwd_bitsets < max_bitset_lms) {
                    if (static_cast<int>(fwd_bitset_idx.size()) <= cur_lm_id) {
                        fwd_bitset_idx.resize(static_cast<std::size_t>(cur_lm_id) + 1, -1);
                    }
                    const std::size_t row_id = num_fwd_bitsets++;
                    fwd_bitset_idx[static_cast<std::size_t>(cur_lm_id)] = static_cast<int>(row_id);
                    const std::size_t old_sz = fwd_bitset_data.size();
                    fwd_bitset_data.resize(old_sz + fwd_words, 0ULL);
                    std::uint64_t* row = fwd_bitset_data.data() + old_sz;
                    for (int p : prop_queue) {
                        set_bit(row, p);
                    }
                    for (std::uint8_t k = 0; k < cur_nfacts; ++k) {
                        set_bit(row, cur_facts[k]);
                    }
                } else {
                    if (use_v18_enhancements) {
                        build_init_reached_props();
                    }
                    if (!init_reached_props.empty() && total_fwd_entries < kMaxTotalFwdEntries) {
                        if (static_cast<int>(fwd_unreached.size()) <= cur_lm_id) {
                            fwd_unreached.resize(static_cast<std::size_t>(cur_lm_id) + 1);
                        }
                        auto& fu = fwd_unreached[static_cast<std::size_t>(cur_lm_id)];
                        if (use_v18_enhancements) {
                            // Ultra-large fallback: prioritize existing atomic landmarks first
                            for (int p : init_reached_props) {
                                if (prop_to_atomic_lm[static_cast<std::size_t>(p)] >= 0 &&
                                    prop_reached_stamp[static_cast<std::size_t>(p)] != stamp &&
                                    prop_blocked_stamp[static_cast<std::size_t>(p)] != stamp) {
                                    fu.push_back(p);
                                    if (fu.size() >= kMaxPerLmFwd) break;
                                }
                            }
                            if (fu.size() < kMaxPerLmFwd) {
                                for (int p : init_reached_props) {
                                    if (prop_to_atomic_lm[static_cast<std::size_t>(p)] < 0 &&
                                        prop_reached_stamp[static_cast<std::size_t>(p)] != stamp &&
                                        prop_blocked_stamp[static_cast<std::size_t>(p)] != stamp) {
                                        fu.push_back(p);
                                        if (fu.size() >= kMaxPerLmFwd) break;
                                    }
                                }
                            }
                        } else {
                            for (int p : init_reached_props) {
                                if (prop_reached_stamp[static_cast<std::size_t>(p)] != stamp &&
                                    prop_blocked_stamp[static_cast<std::size_t>(p)] != stamp) {
                                    fu.push_back(p);
                                    if (fu.size() >= kMaxPerLmFwd) break;
                                }
                            }
                        }
                        total_fwd_entries += fu.size();
                    }
                }
            }
        }

        // DTG critical-value natural landmarks (_n) using blocked-RPG reachability
        if (valid_fdr != nullptr && cur_nfacts == 1 && cur_facts[0] < n_base) {
            const int lf = cur_facts[0];
            const int v = valid_fdr->fact_to_var(lf);
            const int val_L = valid_fdr->fact_to_val(lf);
            const int D = (v >= 0) ? valid_fdr->var_domain_size(v) : 0;
            if (D >= 3) {
                const int init_val = var_init_val[static_cast<std::size_t>(v)];
                const auto& dtg = valid_fdr->var_dtg(v);
                const auto& init_reached_vals = var_val_reached[static_cast<std::size_t>(v)];
                if (init_val != val_L &&
                    dtg.size() == static_cast<std::size_t>(D) &&
                    init_reached_vals[static_cast<std::size_t>(init_val)] &&
                    init_reached_vals[static_cast<std::size_t>(val_L)]) {
                    dtg_blocked_reached.assign(static_cast<std::size_t>(D), 0);
                    for (int d = 0; d < D; ++d) {
                        if (d == val_L) {
                            dtg_blocked_reached[static_cast<std::size_t>(d)] = 1;
                            continue;
                        }
                        const int f_d = valid_fdr->var_fact(v, d);
                        if (f_d >= 0) {
                            dtg_blocked_reached[static_cast<std::size_t>(d)] =
                                (prop_reached_stamp[static_cast<std::size_t>(f_d)] == stamp) ? 1 : 0;
                        } else {
                            dtg_blocked_reached[static_cast<std::size_t>(d)] =
                                init_reached_vals[static_cast<std::size_t>(d)];
                        }
                    }
                    dtg_blocked_reached[static_cast<std::size_t>(init_val)] = 1;

                    auto dtg_reaches_without = [&](int blocked_val) -> bool {
                        dtg_vis.assign(static_cast<std::size_t>(D), 0);
                        dtg_queue.clear();
                        dtg_vis[static_cast<std::size_t>(init_val)] = 1;
                        dtg_queue.push_back(init_val);
                        for (std::size_t qi = 0; qi < dtg_queue.size(); ++qi) {
                            const int u = dtg_queue[qi];
                            if (u == val_L) return true;
                            for (int w : dtg[static_cast<std::size_t>(u)]) {
                                if (w < 0 || w >= D || w == blocked_val) continue;
                                if (!dtg_blocked_reached[static_cast<std::size_t>(w)]) continue;
                                if (!dtg_vis[static_cast<std::size_t>(w)]) {
                                    if (w == val_L) return true;
                                    dtg_vis[static_cast<std::size_t>(w)] = 1;
                                    dtg_queue.push_back(w);
                                }
                            }
                        }
                        return false;
                    };

                    if (dtg_reaches_without(-1)) {
                        for (int excl = 0; excl < D; ++excl) {
                            if (excl == init_val || excl == val_L) continue;
                            if (!dtg_blocked_reached[static_cast<std::size_t>(excl)]) continue;
                            const int f_excl = valid_fdr->var_fact(v, excl);
                            if (f_excl < 0) continue;
                            if (!dtg_reaches_without(excl)) {
                                const int excl_id = add_or_get_atomic(f_excl, false);
                                if (excl_id >= 0) {
                                    try_add_ord_edge(excl_id, cur_lm_id);
                                }
                            }
                        }
                    }
                }
            }
        }

        if (first_achievers.empty()) {
            continue;
        }

        // Binary variable initial-value condition (when fdr != nullptr)
        int bin_var = -1;
        int bin_init_prop = -1;
        if (valid_fdr != nullptr && cur_nfacts == 1) {
            const int lf = cur_facts[0];
            int v = -1;
            int val_L = -1;
            if (lf < n_base) {
                v = valid_fdr->fact_to_var(lf);
                val_L = valid_fdr->fact_to_val(lf);
            } else if (lf >= nf) {
                const int bf = neg_slot_to_fact_[static_cast<std::size_t>(lf - nf)];
                if (bf >= 0 && bf < n_base) {
                    v = valid_fdr->fact_to_var(bf);
                    if (v >= 0 && valid_fdr->var_domain_size(v) == 2) {
                        val_L = 1 - valid_fdr->fact_to_val(bf);
                    }
                }
            }
            if (v >= 0 && valid_fdr->var_domain_size(v) == 2) {
                const int init_v = var_init_val[static_cast<std::size_t>(v)];
                if (init_v != val_L) {
                    const int f_init = valid_fdr->var_fact(v, init_v);
                    int ip = -1;
                    if (f_init >= 0) {
                        ip = f_init;
                    } else {
                        const int f_other = valid_fdr->var_fact(v, 1 - init_v);
                        if (f_other >= 0) ip = neg_prop_id(f_other);
                    }
                    if (ip >= 0 && ip != lf) {
                        bin_var = v;
                        bin_init_prop = ip;
                    }
                }
            }
        }

        auto prop_belongs_to_bin_var = [&](int p) -> bool {
            if (bin_var < 0) return false;
            if (p < n_base) return valid_fdr->fact_to_var(p) == bin_var;
            if (p >= nf) {
                const int bf = neg_slot_to_fact_[static_cast<std::size_t>(p - nf)];
                return (bf >= 0 && bf < n_base) && valid_fdr->fact_to_var(bf) == bin_var;
            }
            return false;
        };

        auto effective_pre_includes_bin_init = [&](int rop_id) -> bool {
            if (bin_init_prop < 0) return false;
            for (int p : rops[static_cast<std::size_t>(rop_id)].pos_pre) {
                if (prop_belongs_to_bin_var(p)) return false;
            }
            return true;
        };

        // Shared preconditions across all M achievers -> atomic landmarks p ->_gn cur_lm_id
        common_pre = rops[static_cast<std::size_t>(first_achievers[0])].pos_pre;
        if (effective_pre_includes_bin_init(first_achievers[0])) {
            auto it = std::lower_bound(common_pre.begin(), common_pre.end(), bin_init_prop);
            if (it == common_pre.end() || *it != bin_init_prop) {
                common_pre.insert(it, bin_init_prop);
            }
        }

        for (std::size_t ai = 1; ai < first_achievers.size() && !common_pre.empty(); ++ai) {
            const int rop_id = first_achievers[ai];
            const auto& other = rops[static_cast<std::size_t>(rop_id)].pos_pre;
            const bool add_bin = effective_pre_includes_bin_init(rop_id);

            next_common_pre.clear();
            std::set_intersection(common_pre.begin(), common_pre.end(),
                                  other.begin(), other.end(),
                                  std::back_inserter(next_common_pre));
            if (add_bin &&
                std::binary_search(common_pre.begin(), common_pre.end(), bin_init_prop) &&
                !std::binary_search(next_common_pre.begin(), next_common_pre.end(), bin_init_prop)) {
                auto it = std::lower_bound(next_common_pre.begin(), next_common_pre.end(),
                                           bin_init_prop);
                next_common_pre.insert(it, bin_init_prop);
            }
            common_pre.swap(next_common_pre);
        }

        auto cur_facts_contains = [&](int p) -> bool {
            for (std::uint8_t k = 0; k < cur_nfacts; ++k) {
                if (cur_facts[k] == p) return true;
            }
            return false;
        };

        if (!common_pre.empty()) {
            common_pre.erase(
                std::remove_if(common_pre.begin(), common_pre.end(),
                               [&](int p) { return cur_facts_contains(p); }),
                common_pre.end());
        }

        // Instantaneous axiom landmarks (derived/negated-derived facts or any axiom first achiever)
        // can become true in the SAME state as their preconditions (0 actions apart). In v0.21+,
        // keep them as instantaneous greedy-necessary (_gn) edges (checked against out_reached)
        // so Pass 2 needed-again and HPS Case 2 reasonable orderings fire on axiom supports too.
        bool cur_achieved_by_axiom = false;
        if (use_v18_enhancements || use_v21_enhancements_) {
            for (std::uint8_t k = 0; k < cur_nfacts; ++k) {
                if (!is_base_prop(cur_facts[k])) {
                    cur_achieved_by_axiom = true;
                    break;
                }
            }
            if (!cur_achieved_by_axiom) {
                for (int rop_id : first_achievers) {
                    if (rops[static_cast<std::size_t>(rop_id)].parent_op_id < 0) {
                        cur_achieved_by_axiom = true;
                        break;
                    }
                }
            }
        }
        if (use_v21_enhancements_ && cur_achieved_by_axiom) {
            landmarks_[static_cast<std::size_t>(cur_lm_id)].is_instantaneous = true;
        }

        for (int p : common_pre) {
            const int pred_id = add_or_get_atomic(p, false);
            if (pred_id >= 0) {
                if (cur_achieved_by_axiom && !use_v21_enhancements_) {
                    try_add_ord_edge(pred_id, cur_lm_id);
                } else {
                    try_add_gn_edge(pred_id, cur_lm_id);
                }
            }
        }

        // RHW predicate/sign-class disjunctive landmarks (arbitrary M >= 2, no M <= 4 cap)
        const int M = static_cast<int>(first_achievers.size());
        if (M >= 2) {
            cand_classes.clear();
            ++cstamp;

            auto consider_pre_for_cands = [&](int p) {
                if (cur_facts_contains(p)) return;
                if (prop_to_atomic_lm[static_cast<std::size_t>(p)] >= 0) return;
                const int C = prop_disj_class(p);
                if (class_stamp[static_cast<std::size_t>(C)] != cstamp) {
                    class_stamp[static_cast<std::size_t>(C)] = cstamp;
                    class_count[static_cast<std::size_t>(C)] = 1;
                    cand_classes.push_back(C);
                }
            };

            for (int p : rops[static_cast<std::size_t>(first_achievers[0])].pos_pre) {
                consider_pre_for_cands(p);
            }
            if (effective_pre_includes_bin_init(first_achievers[0])) {
                consider_pre_for_cands(bin_init_prop);
            }

            for (int ai = 1; ai < M && !cand_classes.empty(); ++ai) {
                const int rop_id = first_achievers[static_cast<std::size_t>(ai)];
                ++cstamp;
                auto mark_class = [&](int p) {
                    if (cur_facts_contains(p)) return;
                    if (prop_to_atomic_lm[static_cast<std::size_t>(p)] >= 0) return;
                    const int C = prop_disj_class(p);
                    if (class_stamp[static_cast<std::size_t>(C)] != cstamp &&
                        class_count[static_cast<std::size_t>(C)] == ai) {
                        class_stamp[static_cast<std::size_t>(C)] = cstamp;
                        class_count[static_cast<std::size_t>(C)] = ai + 1;
                    }
                };
                for (int p : rops[static_cast<std::size_t>(rop_id)].pos_pre) {
                    mark_class(p);
                }
                if (effective_pre_includes_bin_init(rop_id)) {
                    mark_class(bin_init_prop);
                }

                next_cand_classes.clear();
                for (int C : cand_classes) {
                    if (class_count[static_cast<std::size_t>(C)] == ai + 1) {
                        next_cand_classes.push_back(C);
                    }
                }
                cand_classes.swap(next_cand_classes);
            }

            for (int C : cand_classes) {
                s_c_scratch.clear();
                bool ok = true;
                auto collect_from_prop = [&](int p) {
                    if (!ok) return;
                    if (cur_facts_contains(p)) return;
                    if (prop_to_atomic_lm[static_cast<std::size_t>(p)] >= 0) return;
                    if (prop_disj_class(p) != C) return;
                    if (is_prop_satisfied(p, ws0)) {
                        ok = false;
                        return;
                    }
                    if (std::find(s_c_scratch.begin(), s_c_scratch.end(), p) == s_c_scratch.end()) {
                        if (s_c_scratch.size() >= 4) {
                            ok = false;
                            return;
                        }
                        s_c_scratch.push_back(p);
                    }
                };

                for (int ai = 0; ai < M && ok; ++ai) {
                    const int rop_id = first_achievers[static_cast<std::size_t>(ai)];
                    for (int p : rops[static_cast<std::size_t>(rop_id)].pos_pre) {
                        collect_from_prop(p);
                    }
                    if (effective_pre_includes_bin_init(rop_id)) {
                        collect_from_prop(bin_init_prop);
                    }
                }

                if (ok && s_c_scratch.size() >= 2 && s_c_scratch.size() <= 4) {
                    const int pred_id = add_or_get_disj(s_c_scratch, false);
                    if (pred_id >= 0) {
                        if (cur_achieved_by_axiom && !use_v21_enhancements_) {
                            try_add_ord_edge(pred_id, cur_lm_id);
                        } else {
                            try_add_gn_edge(pred_id, cur_lm_id);
                        }
                    }
                }
            }
        }
    }

    // Release heavy RPG / discovery structures before building CSR & HPS orderings
    decltype(rops)().swap(rops);
    decltype(base_unsat)().swap(base_unsat);
    decltype(zero_pre_rops)().swap(zero_pre_rops);
    decltype(zero_pre_complex_rops)().swap(zero_pre_complex_rops);
    decltype(prop_to_rops_offsets)().swap(prop_to_rops_offsets);
    decltype(prop_to_rops_data)().swap(prop_to_rops_data);
    decltype(prop_to_complex_offsets)().swap(prop_to_complex_offsets);
    decltype(prop_to_complex_data)().swap(prop_to_complex_data);
    decltype(prop_to_excl_ops_offsets)().swap(prop_to_excl_ops_offsets);
    decltype(prop_to_excl_ops_data)().swap(prop_to_excl_ops_data);
    decltype(op_excluded_stamp)().swap(op_excluded_stamp);
    decltype(unsat_count)().swap(unsat_count);
    decltype(prop_reached_stamp)().swap(prop_reached_stamp);
    decltype(prop_blocked_stamp)().swap(prop_blocked_stamp);
    decltype(rop_fired_stamp)().swap(rop_fired_stamp);
    decltype(rop_touched_stamp)().swap(rop_touched_stamp);
    decltype(rop_achiever_stamp)().swap(rop_achiever_stamp);
    decltype(dirty_rops)().swap(dirty_rops);
    decltype(prop_queue)().swap(prop_queue);
    decltype(lm_map)().swap(lm_map);
    decltype(prop_to_disj_lms)().swap(prop_to_disj_lms);
    decltype(worklist)().swap(worklist);
    decltype(init_reached_props)().swap(init_reached_props);

    const int n_lms = static_cast<int>(landmarks_.size());
    bool any_active = false;
    for (const auto& lm : landmarks_) {
        if (!lm.inactive) {
            any_active = true;
            break;
        }
    }
    if (!any_active) {
        return;
    }

    // 6. Build CSR mapping active landmark props -> real operators that achieve them
    prop_to_lm_slot_.assign(np_sz, -1);
    int num_slots = 0;
    std::vector<std::pair<int, int>> derived_lm_slots; // (prop, slot)
    for (const auto& lm : landmarks_) {
        if (lm.inactive) continue;
        for (std::uint8_t k = 0; k < lm.num_facts; ++k) {
            const int p = lm.fact_at(k);
            if (prop_to_lm_slot_[static_cast<std::size_t>(p)] < 0) {
                const int slot = num_slots++;
                prop_to_lm_slot_[static_cast<std::size_t>(p)] = slot;
                if (task_.has_axioms() && !is_base_prop(p)) {
                    has_derived_lms_ = true;
                    if (use_v22_derived_prefs) {
                        derived_lm_slots.emplace_back(p, slot);
                    }
                }
            }
        }
    }

    std::vector<std::vector<int>> slot_ops(static_cast<std::size_t>(num_slots));
    std::vector<std::vector<int>> slot_ces(static_cast<std::size_t>(num_slots));
    for (std::size_t op_idx = 0; op_idx < task_.operators.size(); ++op_idx) {
        if ((op_idx & 4095ULL) == 0ULL) {
            guard.check_periodic();
        }
        const auto& op = task_.operators[op_idx];
        const int op_id = static_cast<int>(op_idx);

        auto record_ach = [&](int p, int ce_idx) {
            if (p < 0 || p >= np) return;
            const int slot = prop_to_lm_slot_[static_cast<std::size_t>(p)];
            if (slot >= 0) {
                auto& vec = slot_ops[static_cast<std::size_t>(slot)];
                auto& cvec = slot_ces[static_cast<std::size_t>(slot)];
                if (vec.empty() || vec.back() != op_id) {
                    vec.push_back(op_id);
                    cvec.push_back(ce_idx);
                } else {
                    int& cur = cvec.back();
                    if (cur != -1) {
                        if (ce_idx == -1) cur = -1;
                        else if (cur != ce_idx) cur = -2;
                    }
                }
            }
        };

        for (int f : op.add_effects) {
            if (f >= 0 && f < n_base) {
                op_adds_scratch[static_cast<std::size_t>(f)] = 1;
            }
            record_ach(f, -1);
        }
        for (int df : op.del_effects) {
            if (df >= 0 && df < n_base && !op_adds_scratch[static_cast<std::size_t>(df)]) {
                record_ach(neg_prop_id(df), -1);
            }
        }
        for (int ce_i = 0; ce_i < static_cast<int>(op.cond_effects.size()); ++ce_i) {
            const auto& ce = op.cond_effects[static_cast<std::size_t>(ce_i)];
            for (int f : ce.adds) {
                if (f >= 0 && f < n_base) {
                    ce_adds_scratch[static_cast<std::size_t>(f)] = 1;
                }
                record_ach(f, ce_i);
            }
            for (int df : ce.dels) {
                if (df >= 0 && df < n_base &&
                    !op_adds_scratch[static_cast<std::size_t>(df)] &&
                    !ce_adds_scratch[static_cast<std::size_t>(df)]) {
                    record_ach(neg_prop_id(df), ce_i);
                }
            }
            for (int f : ce.adds) {
                if (f >= 0 && f < n_base) {
                    ce_adds_scratch[static_cast<std::size_t>(f)] = 0;
                }
            }
        }
        for (int f : op.add_effects) {
            if (f >= 0 && f < n_base) {
                op_adds_scratch[static_cast<std::size_t>(f)] = 0;
            }
        }
    }

    // 6a. Bounded axiom-support backchaining for derived-predicate landmark preferred operators.
    // Strictly gated on axiom tasks (zero overhead on STRIPS / non-axiom tasks).
    if (use_v22_derived_prefs && task_.has_axioms() && !derived_lm_slots.empty() &&
        n_base > 0 && nf > n_base) {
        constexpr int kMaxBackchainDepth = 3;
        constexpr std::size_t kMaxSupportBaseLits = 64;
        constexpr std::size_t kMaxOpsPerDerivedSlot = 128;
        constexpr double kDerivedPrefBudgetSec = 0.10;
        const auto derived_pref_start = std::chrono::steady_clock::now();
        auto derived_pref_timeout = [&]() -> bool {
            return std::chrono::duration<double>(std::chrono::steady_clock::now() -
                                                 derived_pref_start)
                       .count() >= kDerivedPrefBudgetSec;
        };

        const int n_der = nf - n_base;
        std::vector<std::vector<const Axiom*>> head_to_axioms(static_cast<std::size_t>(n_der));
        for (const auto& stratum : task_.strata_axioms) {
            for (const auto& ax : stratum) {
                if (ax.head_fact_id >= n_base && ax.head_fact_id < nf) {
                    head_to_axioms[static_cast<std::size_t>(ax.head_fact_id - n_base)].push_back(&ax);
                }
            }
        }

        struct BackchainItem {
            int fact_id = -1;
            bool want_pos = true;
            int depth = 0;
        };
        std::vector<int> lit_seen_stamp(static_cast<std::size_t>(nf) * 2ULL, 0);
        int cur_lit_stamp = 0;
        std::vector<BackchainItem> bfs_q;
        bfs_q.reserve(256);
        std::vector<std::pair<int, bool>> slot_base_lits;
        slot_base_lits.reserve(kMaxSupportBaseLits);
        std::vector<std::vector<int>> base_lit_to_slots(static_cast<std::size_t>(n_base) * 2ULL);
        bool any_base_support = false;

        for (std::size_t di = 0; di < derived_lm_slots.size(); ++di) {
            if ((di & 31ULL) == 0ULL) {
                guard.check_periodic();
                if (derived_pref_timeout()) break;
            }
            const int prop = derived_lm_slots[di].first;
            const int slot = derived_lm_slots[di].second;
            const bool root_want_pos = (prop < nf);
            const int d_root =
                root_want_pos ? prop : neg_slot_to_fact_[static_cast<std::size_t>(prop - nf)];
            if (d_root < n_base || d_root >= nf) continue;

            if (cur_lit_stamp == std::numeric_limits<int>::max()) {
                std::fill(lit_seen_stamp.begin(), lit_seen_stamp.end(), 0);
                cur_lit_stamp = 1;
            } else {
                ++cur_lit_stamp;
            }
            bfs_q.clear();
            slot_base_lits.clear();

            const std::size_t root_lk =
                (static_cast<std::size_t>(d_root) << 1) | (root_want_pos ? 1ULL : 0ULL);
            lit_seen_stamp[root_lk] = cur_lit_stamp;
            bfs_q.push_back(BackchainItem{d_root, root_want_pos, 0});

            auto enqueue_lit = [&](int f, bool need_pos, int next_depth) {
                if (f < 0 || f >= nf || slot_base_lits.size() >= kMaxSupportBaseLits) return;
                const std::size_t lk =
                    (static_cast<std::size_t>(f) << 1) | (need_pos ? 1ULL : 0ULL);
                if (lit_seen_stamp[lk] == cur_lit_stamp) return;
                lit_seen_stamp[lk] = cur_lit_stamp;
                if (f < n_base) {
                    slot_base_lits.emplace_back(f, need_pos);
                } else if (next_depth <= kMaxBackchainDepth && bfs_q.size() < 256ULL) {
                    bfs_q.push_back(BackchainItem{f, need_pos, next_depth});
                }
            };

            auto walk_extra = [&](auto& self, int node_idx, bool want_pos, int next_depth) -> void {
                if (node_idx < 0 || slot_base_lits.size() >= kMaxSupportBaseLits) return;
                const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
                switch (n.kind) {
                    case CondNode::Kind::True:
                    case CondNode::Kind::False:
                        break;
                    case CondNode::Kind::Atom:
                        enqueue_lit(n.fact_id, want_pos, next_depth);
                        break;
                    case CondNode::Kind::Not:
                        if (!n.children.empty()) {
                            self(self, n.children[0], !want_pos, next_depth);
                        }
                        break;
                    case CondNode::Kind::And:
                    case CondNode::Kind::Or:
                        for (int c : n.children) {
                            if (slot_base_lits.size() >= kMaxSupportBaseLits) break;
                            self(self, c, want_pos, next_depth);
                        }
                        break;
                }
            };

            for (std::size_t qi = 0; qi < bfs_q.size() && slot_base_lits.size() < kMaxSupportBaseLits; ++qi) {
                const BackchainItem cur = bfs_q[qi];
                const auto& rules = head_to_axioms[static_cast<std::size_t>(cur.fact_id - n_base)];
                for (const Axiom* ax : rules) {
                    if (slot_base_lits.size() >= kMaxSupportBaseLits) break;
                    if (cur.want_pos) {
                        for (int f : ax->pos_cond) enqueue_lit(f, true, cur.depth + 1);
                        for (int f : ax->neg_cond) enqueue_lit(f, false, cur.depth + 1);
                        if (ax->extra_cond >= 0) {
                            walk_extra(walk_extra, ax->extra_cond, true, cur.depth + 1);
                        }
                    } else {
                        for (int f : ax->pos_cond) enqueue_lit(f, false, cur.depth + 1);
                        for (int f : ax->neg_cond) enqueue_lit(f, true, cur.depth + 1);
                        if (ax->extra_cond >= 0) {
                            walk_extra(walk_extra, ax->extra_cond, false, cur.depth + 1);
                        }
                    }
                }
            }

            for (const auto& [bf, need_pos] : slot_base_lits) {
                const std::size_t bl =
                    (static_cast<std::size_t>(bf) << 1) | (need_pos ? 1ULL : 0ULL);
                base_lit_to_slots[bl].push_back(slot);
                any_base_support = true;
            }
        }

        if (any_base_support && !derived_pref_timeout()) {
            auto record_derived_ach = [&](std::size_t bl, int op_id, int ce_idx) {
                const auto& slots = base_lit_to_slots[bl];
                for (int slot : slots) {
                    auto& vec = slot_ops[static_cast<std::size_t>(slot)];
                    auto& cvec = slot_ces[static_cast<std::size_t>(slot)];
                    if (!vec.empty() && vec.back() == op_id) {
                        if (!exact_ce_pref_) continue;
                        if (cvec.back() == -1 || cvec.back() == ce_idx) continue;
                        if (vec.size() >= kMaxOpsPerDerivedSlot) continue;
                        vec.push_back(op_id);
                        cvec.push_back(ce_idx);
                        continue;
                    }
                    if (vec.size() >= kMaxOpsPerDerivedSlot) continue;
                    vec.push_back(op_id);
                    cvec.push_back(ce_idx);
                }
            };

            for (std::size_t op_idx = 0; op_idx < task_.operators.size(); ++op_idx) {
                if ((op_idx & 4095ULL) == 0ULL) {
                    guard.check_periodic();
                    if (derived_pref_timeout()) break;
                }
                const auto& op = task_.operators[op_idx];
                const int op_id = static_cast<int>(op_idx);

                for (int f : op.add_effects) {
                    if (f >= 0 && f < n_base) {
                        op_adds_scratch[static_cast<std::size_t>(f)] = 1;
                        record_derived_ach((static_cast<std::size_t>(f) << 1) | 1ULL, op_id, -1);
                    }
                }
                for (int df : op.del_effects) {
                    if (df >= 0 && df < n_base && !op_adds_scratch[static_cast<std::size_t>(df)]) {
                        record_derived_ach(static_cast<std::size_t>(df) << 1, op_id, -1);
                    }
                }
                for (int ce_i = 0; ce_i < static_cast<int>(op.cond_effects.size()); ++ce_i) {
                    const auto& ce = op.cond_effects[static_cast<std::size_t>(ce_i)];
                    for (int f : ce.adds) {
                        if (f >= 0 && f < n_base) {
                            ce_adds_scratch[static_cast<std::size_t>(f)] = 1;
                            record_derived_ach((static_cast<std::size_t>(f) << 1) | 1ULL, op_id, ce_i);
                        }
                    }
                    for (int df : ce.dels) {
                        if (df >= 0 && df < n_base &&
                            !op_adds_scratch[static_cast<std::size_t>(df)] &&
                            !ce_adds_scratch[static_cast<std::size_t>(df)]) {
                            record_derived_ach(static_cast<std::size_t>(df) << 1, op_id, ce_i);
                        }
                    }
                    for (int f : ce.adds) {
                        if (f >= 0 && f < n_base) {
                            ce_adds_scratch[static_cast<std::size_t>(f)] = 0;
                        }
                    }
                }
                for (int f : op.add_effects) {
                    if (f >= 0 && f < n_base) {
                        op_adds_scratch[static_cast<std::size_t>(f)] = 0;
                    }
                }
            }
        }
    }

    lm_slot_to_ops_offsets_.assign(static_cast<std::size_t>(num_slots) + 1, 0);
    for (int s = 0; s < num_slots; ++s) {
        lm_slot_to_ops_offsets_[static_cast<std::size_t>(s) + 1] =
            lm_slot_to_ops_offsets_[static_cast<std::size_t>(s)] +
            static_cast<int>(slot_ops[static_cast<std::size_t>(s)].size());
    }
    const std::size_t total_slot_ops =
        static_cast<std::size_t>(lm_slot_to_ops_offsets_[static_cast<std::size_t>(num_slots)]);
    lm_slot_to_ops_data_.reserve(total_slot_ops);
    if (exact_ce_pref_) {
        lm_slot_to_ce_idx_.reserve(total_slot_ops);
    }
    for (int s = 0; s < num_slots; ++s) {
        const auto& vec = slot_ops[static_cast<std::size_t>(s)];
        lm_slot_to_ops_data_.insert(lm_slot_to_ops_data_.end(), vec.begin(), vec.end());
        if (exact_ce_pref_) {
            const auto& cvec = slot_ces[static_cast<std::size_t>(s)];
            lm_slot_to_ce_idx_.insert(lm_slot_to_ce_idx_.end(), cvec.begin(), cvec.end());
        }
    }
    if (num_neg_props_ > 0) {
        fact_to_neg_slot_ = fact_to_neg_slot;
    }

    // Precompute transitive reachability bitsets over current {gn, ord} DAG when n_lms <= 4096
    // for O(1) cycle checks in Step 6b and Step 7.
    const bool has_fwd_data = (!fwd_bitset_idx.empty() || !fwd_unreached.empty());
    bool use_reach_bitset = false;
    std::size_t lm_words = 0;
    std::vector<std::uint64_t> desc_bits;
    std::vector<std::uint64_t> anc_bits;
    if (use_v18_enhancements && n_lms > 0 && n_lms <= 4096) {
        std::vector<int> init_in_deg(static_cast<std::size_t>(n_lms), 0);
        int init_active = 0;
        for (int i = 0; i < n_lms; ++i) {
            const auto& lm = landmarks_[static_cast<std::size_t>(i)];
            if (lm.inactive) continue;
            ++init_active;
            init_in_deg[static_cast<std::size_t>(i)] =
                static_cast<int>(lm.gn_preds.size() + lm.ord_preds.size());
        }
        std::vector<int> init_topo;
        init_topo.reserve(static_cast<std::size_t>(init_active));
        for (int i = 0; i < n_lms; ++i) {
            if (!landmarks_[static_cast<std::size_t>(i)].inactive &&
                init_in_deg[static_cast<std::size_t>(i)] == 0) {
                init_topo.push_back(i);
            }
        }
        for (std::size_t qi = 0; qi < init_topo.size(); ++qi) {
            const int u = init_topo[qi];
            const auto& u_node = landmarks_[static_cast<std::size_t>(u)];
            for (int v : u_node.gn_succs) {
                if (!landmarks_[static_cast<std::size_t>(v)].inactive &&
                    --init_in_deg[static_cast<std::size_t>(v)] == 0) {
                    init_topo.push_back(v);
                }
            }
            for (int v : u_node.ord_succs) {
                if (!landmarks_[static_cast<std::size_t>(v)].inactive &&
                    --init_in_deg[static_cast<std::size_t>(v)] == 0) {
                    init_topo.push_back(v);
                }
            }
        }
        if (static_cast<int>(init_topo.size()) == init_active) {
            use_reach_bitset = true;
            lm_words = (static_cast<std::size_t>(n_lms) + 63ULL) >> 6;
            desc_bits.assign(static_cast<std::size_t>(n_lms) * lm_words, 0ULL);
            if (has_fwd_data) {
                anc_bits.assign(static_cast<std::size_t>(n_lms) * lm_words, 0ULL);
                for (int u : init_topo) {
                    const auto& u_node = landmarks_[static_cast<std::size_t>(u)];
                    const std::uint64_t* anc_u = anc_bits.data() + static_cast<std::size_t>(u) * lm_words;
                    auto prop_anc = [&](int v) {
                        if (landmarks_[static_cast<std::size_t>(v)].inactive) return;
                        std::uint64_t* anc_v = anc_bits.data() + static_cast<std::size_t>(v) * lm_words;
                        set_bit(anc_v, u);
                        for (std::size_t w = 0; w < lm_words; ++w) anc_v[w] |= anc_u[w];
                    };
                    for (int v : u_node.gn_succs) prop_anc(v);
                    for (int v : u_node.ord_succs) prop_anc(v);
                }
            }
            for (std::size_t ti = init_topo.size(); ti > 0; --ti) {
                const int u = init_topo[ti - 1];
                const auto& u_node = landmarks_[static_cast<std::size_t>(u)];
                std::uint64_t* desc_u = desc_bits.data() + static_cast<std::size_t>(u) * lm_words;
                auto prop_desc = [&](int v) {
                    if (landmarks_[static_cast<std::size_t>(v)].inactive) return;
                    const std::uint64_t* desc_v = desc_bits.data() + static_cast<std::size_t>(v) * lm_words;
                    set_bit(desc_u, v);
                    for (std::size_t w = 0; w < lm_words; ++w) desc_u[w] |= desc_v[w];
                };
                for (int v : u_node.gn_succs) prop_desc(v);
                for (int v : u_node.ord_succs) prop_desc(v);
            }
        }
    }

    // 6b. RHW forward natural orderings (_n): L1 <_n L2 whenever L2 is unreachable in L1's
    // blocked RPG and no single operator achieves both L1 and L2 simultaneously.
    const auto step6b_start = std::chrono::steady_clock::now();
    double step6b_budget_sec =
        (use_v21_enhancements_ && step5_timed_out) ? 0.20 : 0.35;
    if (use_v23_scale && use_v18_enhancements) {
        const double remaining = (guard.time_limit_sec() >= 0.0)
            ? std::max(0.0, guard.time_limit_sec() - guard.elapsed_sec())
            : 60.0;
        step6b_budget_sec = std::min(1.0, remaining * (use_v26_budget ? 0.15 : 0.03));
    } else if (guard.time_limit_sec() >= 0.0) {
        const double remaining = std::max(0.0, guard.time_limit_sec() - guard.elapsed_sec());
        step6b_budget_sec = std::min(step6b_budget_sec, remaining * (use_v26_budget ? 0.15 : 0.05));
    }
    auto step6b_budget_exceeded = [&]() -> bool {
        if (guard.time_limit_sec() >= 0.0 && guard.elapsed_sec() >= guard.time_limit_sec()) {
            return true;
        }
        if (use_v23_scale && use_v18_enhancements) {
            const auto now_tp = std::chrono::steady_clock::now();
            const double total_elapsed =
                std::chrono::duration<double>(now_tp - start_time).count();
            if (total_elapsed >= total_lm_cap_sec) return true;
            const double elapsed =
                std::chrono::duration<double>(now_tp - step6b_start).count();
            return elapsed >= step6b_budget_sec;
        }
        if (use_v21_enhancements_) {
            const double elapsed =
                std::chrono::duration<double>(std::chrono::steady_clock::now() - step6b_start).count();
            return elapsed >= step6b_budget_sec;
        }
        if (!use_v18_enhancements || step5_timed_out) return budget_exceeded();
        const double elapsed =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - step6b_start).count();
        return elapsed >= step6b_budget_sec;
    };

    if (has_fwd_data && !step6b_budget_exceeded()) {
        auto slots_share_op = [&](int s1, int s2) -> bool {
            if (s1 < 0 || s2 < 0) return false;
            int i1 = lm_slot_to_ops_offsets_[static_cast<std::size_t>(s1)];
            const int e1 = lm_slot_to_ops_offsets_[static_cast<std::size_t>(s1 + 1)];
            int i2 = lm_slot_to_ops_offsets_[static_cast<std::size_t>(s2)];
            const int e2 = lm_slot_to_ops_offsets_[static_cast<std::size_t>(s2 + 1)];
            const int n1 = e1 - i1;
            const int n2 = e2 - i2;
            if (n1 <= 0 || n2 <= 0) return false;
            const int* d = lm_slot_to_ops_data_.data();
            if (d[e1 - 1] < d[i2] || d[e2 - 1] < d[i1]) return false;
            if (n1 * 8 < n2) {
                for (int k = i1; k < e1; ++k) {
                    if (std::binary_search(d + i2, d + e2, d[k])) return true;
                }
                return false;
            }
            if (n2 * 8 < n1) {
                for (int k = i2; k < e2; ++k) {
                    if (std::binary_search(d + i1, d + e1, d[k])) return true;
                }
                return false;
            }
            while (i1 < e1 && i2 < e2) {
                const int o1 = d[i1];
                const int o2 = d[i2];
                if (o1 == o2) return true;
                if (o1 < o2) ++i1;
                else ++i2;
            }
            return false;
        };

        struct ActiveAtomicLm {
            int lm_id = -1;
            int prop = -1;
            int slot = -1;
            bool is_base = true;
        };
        std::vector<ActiveAtomicLm> active_atomic_lms;
        if (!fwd_bitset_idx.empty()) {
            active_atomic_lms.reserve(static_cast<std::size_t>(n_lms));
            const bool allow_derived_fwd = use_v21_enhancements_ && use_v18_enhancements;
            for (int L2 = 0; L2 < n_lms; ++L2) {
                const auto& lm2 = landmarks_[static_cast<std::size_t>(L2)];
                if (lm2.inactive || lm2.num_facts != 1) continue;
                const int p2 = lm2.facts[0];
                if (p2 >= 0 && p2 < np && rpg_reached[static_cast<std::size_t>(p2)]) {
                    const bool base2 = is_base_prop(p2);
                    if (base2 || allow_derived_fwd) {
                        active_atomic_lms.push_back(
                            ActiveAtomicLm{L2, p2, prop_to_lm_slot_[static_cast<std::size_t>(p2)], base2});
                    }
                }
            }
        }

        std::vector<int> succ_stamp(static_cast<std::size_t>(n_lms), 0);
        int cur_succ_stamp = 0;
        std::vector<int> anc_nodes_buf;
        std::vector<int> desc_nodes_buf;
        constexpr int kMaxFwdNatEdges = 250000;
        int added_fwd_edges = 0;

        const bool reduce_ord_edges = use_reach_bitset && (n_lms > 64);
        auto try_add_fwd_ord = [&](int L1, int L2) -> bool {
            if (succ_stamp[static_cast<std::size_t>(L2)] == cur_succ_stamp) return false;
            if (use_reach_bitset) {
                const std::uint64_t* desc_L2 =
                    desc_bits.data() + static_cast<std::size_t>(L2) * lm_words;
                if (test_bit(desc_L2, L1)) return false;

                const std::uint64_t* desc_L1 =
                    desc_bits.data() + static_cast<std::size_t>(L1) * lm_words;
                const bool already_desc = test_bit(desc_L1, L2);
                if (reduce_ord_edges && already_desc) return false;

                landmarks_[static_cast<std::size_t>(L2)].ord_preds.push_back(L1);
                landmarks_[static_cast<std::size_t>(L1)].ord_succs.push_back(L2);
                succ_stamp[static_cast<std::size_t>(L2)] = cur_succ_stamp;

                if (!already_desc) {
                    const std::uint64_t* anc_L1 =
                        anc_bits.data() + static_cast<std::size_t>(L1) * lm_words;
                    anc_nodes_buf.clear();
                    anc_nodes_buf.push_back(L1);
                    for (std::size_t w = 0; w < lm_words; ++w) {
                        std::uint64_t bits = anc_L1[w];
                        const int base = static_cast<int>(w) << 6;
                        while (bits != 0ULL) {
                            const int b = std::countr_zero(bits);
                            bits &= (bits - 1ULL);
                            const int a = base + b;
                            if (!test_bit(desc_bits.data() + static_cast<std::size_t>(a) * lm_words, L2)) {
                                anc_nodes_buf.push_back(a);
                            }
                        }
                    }
                    desc_nodes_buf.clear();
                    desc_nodes_buf.push_back(L2);
                    for (std::size_t w = 0; w < lm_words; ++w) {
                        std::uint64_t bits = desc_L2[w];
                        const int base = static_cast<int>(w) << 6;
                        while (bits != 0ULL) {
                            const int b = std::countr_zero(bits);
                            bits &= (bits - 1ULL);
                            const int d = base + b;
                            if (!test_bit(anc_bits.data() + static_cast<std::size_t>(d) * lm_words, L1)) {
                                desc_nodes_buf.push_back(d);
                            }
                        }
                    }
                    for (int a : anc_nodes_buf) {
                        std::uint64_t* da = desc_bits.data() + static_cast<std::size_t>(a) * lm_words;
                        set_bit(da, L2);
                        for (std::size_t w = 0; w < lm_words; ++w) da[w] |= desc_L2[w];
                    }
                    for (int d : desc_nodes_buf) {
                        std::uint64_t* ad = anc_bits.data() + static_cast<std::size_t>(d) * lm_words;
                        set_bit(ad, L1);
                        for (std::size_t w = 0; w < lm_words; ++w) ad[w] |= anc_L1[w];
                    }
                }
                return true;
            }
            if (try_add_ord_edge(L1, L2)) {
                succ_stamp[static_cast<std::size_t>(L2)] = cur_succ_stamp;
                return true;
            }
            return false;
        };

        for (int L1 = 0; L1 < n_lms; ++L1) {
            if ((L1 & 31) == 0) {
                guard.check_periodic();
                if (step6b_budget_exceeded()) break;
            }
            if (added_fwd_edges >= kMaxFwdNatEdges) break;

            const auto& lm1 = landmarks_[static_cast<std::size_t>(L1)];
            if (lm1.inactive) continue;

            const int row_id =
                (L1 < static_cast<int>(fwd_bitset_idx.size()))
                    ? fwd_bitset_idx[static_cast<std::size_t>(L1)]
                    : -1;
            const bool has_fu =
                (row_id < 0 && L1 < static_cast<int>(fwd_unreached.size()) &&
                 !fwd_unreached[static_cast<std::size_t>(L1)].empty());
            if (row_id < 0 && !has_fu) continue;

            ++cur_succ_stamp;
            for (int v : lm1.gn_succs) succ_stamp[static_cast<std::size_t>(v)] = cur_succ_stamp;
            for (int v : lm1.ord_succs) succ_stamp[static_cast<std::size_t>(v)] = cur_succ_stamp;

            if (row_id >= 0) {
                const std::uint64_t* row =
                    fwd_bitset_data.data() + static_cast<std::size_t>(row_id) * fwd_words;
                for (const auto& cand : active_atomic_lms) {
                    const int L2 = cand.lm_id;
                    if (L2 == L1 || succ_stamp[static_cast<std::size_t>(L2)] == cur_succ_stamp) {
                        continue;
                    }
                    if (test_bit(row, cand.prop)) continue;
                    bool co_ach = false;
                    if (cand.is_base) {
                        for (std::uint8_t k = 0; k < lm1.num_facts; ++k) {
                            const int f1 = lm1.fact_at(k);
                            if (f1 == cand.prop) {
                                co_ach = true;
                                break;
                            }
                            if (is_base_prop(f1) &&
                                slots_share_op(prop_to_lm_slot_[static_cast<std::size_t>(f1)],
                                               cand.slot)) {
                                co_ach = true;
                                break;
                            }
                        }
                    } else {
                        for (std::uint8_t k = 0; k < lm1.num_facts; ++k) {
                            if (lm1.fact_at(k) == cand.prop) {
                                co_ach = true;
                                break;
                            }
                        }
                    }
                    if (!co_ach && try_add_fwd_ord(L1, L2)) {
                        if (++added_fwd_edges >= kMaxFwdNatEdges) break;
                    }
                }
            } else {
                const auto& fu = fwd_unreached[static_cast<std::size_t>(L1)];
                for (int p2 : fu) {
                    const int L2 = prop_to_atomic_lm[static_cast<std::size_t>(p2)];
                    if (L2 < 0 || L2 == L1 ||
                        landmarks_[static_cast<std::size_t>(L2)].inactive ||
                        succ_stamp[static_cast<std::size_t>(L2)] == cur_succ_stamp) {
                        continue;
                    }
                    const bool base2 = is_base_prop(p2);
                    const int s2 = prop_to_lm_slot_[static_cast<std::size_t>(p2)];
                    bool co_ach = false;
                    if (base2) {
                        for (std::uint8_t k = 0; k < lm1.num_facts; ++k) {
                            const int f1 = lm1.fact_at(k);
                            if (f1 == p2) {
                                co_ach = true;
                                break;
                            }
                            if (is_base_prop(f1) &&
                                slots_share_op(prop_to_lm_slot_[static_cast<std::size_t>(f1)], s2)) {
                                co_ach = true;
                                break;
                            }
                        }
                    } else {
                        for (std::uint8_t k = 0; k < lm1.num_facts; ++k) {
                            if (lm1.fact_at(k) == p2) {
                                co_ach = true;
                                break;
                            }
                        }
                    }
                    if (!co_ach && try_add_fwd_ord(L1, L2)) {
                        if (++added_fwd_edges >= kMaxFwdNatEdges) break;
                    }
                }
            }
        }
    }
    // Transitive reduction of natural orderings (_n) on larger landmark graphs (> 64 landmarks):
    // drops any ord_pred p of v that already transitively reaches another gn_pred/ord_pred q of v.
    // Preserves the exact transitive closure of {gn, ord}, desc_bits, evaluate_h, and frontier.
    if (use_reach_bitset && n_lms > 64) {
        std::vector<std::uint64_t> pred_mask(lm_words, 0ULL);
        std::vector<int> keep_preds;
        bool removed_any_ord = false;
        for (int v = 0; v < n_lms; ++v) {
            if ((v & 63) == 0) guard.check_periodic();
            auto& lm = landmarks_[static_cast<std::size_t>(v)];
            if (lm.inactive || lm.ord_preds.empty()) continue;
            if (lm.ord_preds.size() + lm.gn_preds.size() <= 1) continue;

            for (int q : lm.gn_preds) {
                if (!landmarks_[static_cast<std::size_t>(q)].inactive) {
                    set_bit(pred_mask.data(), q);
                }
            }
            for (int q : lm.ord_preds) {
                if (!landmarks_[static_cast<std::size_t>(q)].inactive) {
                    set_bit(pred_mask.data(), q);
                }
            }

            keep_preds.clear();
            for (int p : lm.ord_preds) {
                const std::uint64_t* desc_p =
                    desc_bits.data() + static_cast<std::size_t>(p) * lm_words;
                bool redundant = false;
                for (std::size_t w = 0; w < lm_words; ++w) {
                    if ((desc_p[w] & pred_mask[w]) != 0ULL) {
                        redundant = true;
                        break;
                    }
                }
                if (!redundant) {
                    keep_preds.push_back(p);
                }
            }

            for (int q : lm.gn_preds) {
                pred_mask[static_cast<std::size_t>(q) >> 6] = 0ULL;
            }
            for (int q : lm.ord_preds) {
                pred_mask[static_cast<std::size_t>(q) >> 6] = 0ULL;
            }

            if (keep_preds.size() != lm.ord_preds.size()) {
                lm.ord_preds.assign(keep_preds.begin(), keep_preds.end());
                removed_any_ord = true;
            }
        }
        if (removed_any_ord) {
            for (int u = 0; u < n_lms; ++u) {
                landmarks_[static_cast<std::size_t>(u)].ord_succs.clear();
            }
            for (int v = 0; v < n_lms; ++v) {
                const auto& lm = landmarks_[static_cast<std::size_t>(v)];
                if (lm.inactive) continue;
                for (int p : lm.ord_preds) {
                    landmarks_[static_cast<std::size_t>(p)].ord_succs.push_back(v);
                }
            }
        }
    }
    decltype(prop_to_atomic_lm)().swap(prop_to_atomic_lm);
    decltype(fwd_unreached)().swap(fwd_unreached);
    decltype(fwd_bitset_idx)().swap(fwd_bitset_idx);
    decltype(fwd_bitset_data)().swap(fwd_bitset_data);
    decltype(anc_bits)().swap(anc_bits);

    // 7. Complete HPS reasonable orderings (_r) via multi-mutex interferes(A, B)
    //    (Hoffmann, Porteous & Sebastia JAIR 2004):
    //    - Unified mutexes across ALL overlapping FDR invariant groups + h^2 + negation + unit axioms.
    //    - Shared-effect AND shared-precondition/prevail mutexes across RPG-reachable achievers of A.
    //    - Goal orderings (A <_r B for all goal B) AND non-goal gn-ancestor candidates.
    //    - Dedicated grace budget (decoupled from step5_timed_out in v0.21+).
    const auto step7_start = std::chrono::steady_clock::now();
    double step7_grace_sec =
        (use_v21_enhancements_ && step5_timed_out) ? 0.25 : 0.4;
    if (use_v23_scale && use_v18_enhancements) {
        const double remaining = (guard.time_limit_sec() >= 0.0)
            ? std::max(0.0, guard.time_limit_sec() - guard.elapsed_sec())
            : 60.0;
        step7_grace_sec =
            (remaining > 0.5) ? std::min(1.5, remaining * (use_v26_budget ? 0.15 : 0.05)) : 0.0;
    } else if (guard.time_limit_sec() >= 0.0) {
        const double remaining = std::max(0.0, guard.time_limit_sec() - guard.elapsed_sec());
        step7_grace_sec =
            (remaining > 0.5) ? std::min(step7_grace_sec, remaining * (use_v26_budget ? 0.15 : 0.08))
                              : 0.0;
    }
    auto step7_budget_exceeded = [&]() -> bool {
        if (guard.time_limit_sec() >= 0.0 && guard.elapsed_sec() >= guard.time_limit_sec()) {
            return true;
        }
        if (use_v23_scale && use_v18_enhancements) {
            const auto now_tp = std::chrono::steady_clock::now();
            const double total_elapsed =
                std::chrono::duration<double>(now_tp - start_time).count();
            if (total_elapsed >= total_lm_cap_sec) return true;
            if (!budget_exceeded()) return false;
            const double elapsed =
                std::chrono::duration<double>(now_tp - step7_start).count();
            return elapsed >= step7_grace_sec;
        }
        if (use_v21_enhancements_) {
            if (!budget_exceeded()) return false;
            const double elapsed =
                std::chrono::duration<double>(std::chrono::steady_clock::now() - step7_start).count();
            return elapsed >= step7_grace_sec;
        }
        if (!use_v18_enhancements || step5_timed_out) return budget_exceeded();
        if (!budget_exceeded()) return false;
        const double elapsed =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - step7_start).count();
        return elapsed >= step7_grace_sec;
    };

    if (!step7_budget_exceeded()) {
        // Snapshot natural + greedy-necessary predecessors BEFORE adding reasonable orderings
        std::vector<std::vector<int>> nat_gn_preds(static_cast<std::size_t>(n_lms));
        for (int i = 0; i < n_lms; ++i) {
            const auto& lm = landmarks_[static_cast<std::size_t>(i)];
            if (lm.inactive) continue;
            auto& npv = nat_gn_preds[static_cast<std::size_t>(i)];
            npv.reserve(lm.gn_preds.size() + lm.ord_preds.size());
            npv.insert(npv.end(), lm.gn_preds.begin(), lm.gn_preds.end());
            npv.insert(npv.end(), lm.ord_preds.begin(), lm.ord_preds.end());
        }

        // Sound O(|axioms|) unit-axiom implication closure (x =>+ d implies (x, not(d)) are mutex)
        std::vector<std::vector<int>> neg_slot_implied_by;
        std::vector<std::vector<int>> fact_to_implied_neg_props;
        bool has_unit_ax_implications = false;
        if (use_v21_enhancements_ && task_.has_axioms() && num_neg_props_ > 0 && nf > n_base) {
            std::vector<int> unit_in_off(static_cast<std::size_t>(nf) + 1, 0);
            std::size_t num_unit_edges = 0;
            for (const auto& stratum : task_.strata_axioms) {
                for (const auto& ax : stratum) {
                    if (ax.extra_cond < 0 && ax.pos_cond.size() == 1 && ax.neg_cond.empty() &&
                        ax.head_fact_id >= n_base && ax.head_fact_id < nf) {
                        const int x = ax.pos_cond[0];
                        if (x >= 0 && x < nf && x != ax.head_fact_id) {
                            ++unit_in_off[static_cast<std::size_t>(ax.head_fact_id) + 1];
                            ++num_unit_edges;
                        }
                    }
                }
            }
            if (num_unit_edges > 0) {
                for (std::size_t i = 1; i <= static_cast<std::size_t>(nf); ++i) {
                    unit_in_off[i] += unit_in_off[i - 1];
                }
                std::vector<int> unit_in_dat(num_unit_edges);
                std::vector<int> write_pos = unit_in_off;
                for (const auto& stratum : task_.strata_axioms) {
                    for (const auto& ax : stratum) {
                        if (ax.extra_cond < 0 && ax.pos_cond.size() == 1 && ax.neg_cond.empty() &&
                            ax.head_fact_id >= n_base && ax.head_fact_id < nf) {
                            const int x = ax.pos_cond[0];
                            if (x >= 0 && x < nf && x != ax.head_fact_id) {
                                unit_in_dat[static_cast<std::size_t>(
                                    write_pos[static_cast<std::size_t>(ax.head_fact_id)]++)] = x;
                            }
                        }
                    }
                }

                neg_slot_implied_by.resize(static_cast<std::size_t>(num_neg_props_));
                fact_to_implied_neg_props.resize(static_cast<std::size_t>(nf));
                std::vector<int> imp_vis(static_cast<std::size_t>(nf), 0);
                int imp_stamp = 0;
                std::vector<std::pair<int, int>> imp_q;
                imp_q.reserve(64);
                constexpr std::size_t kMaxImpPerSlot = 64;
                constexpr std::size_t kMaxTotalImp = 200000;
                constexpr int kMaxImpDepth = 8;
                std::size_t total_imp = 0;

                for (int slot = 0; slot < num_neg_props_ && total_imp < kMaxTotalImp; ++slot) {
                    if ((slot & 255) == 0) guard.check_periodic();
                    const int d = neg_slot_to_fact_[static_cast<std::size_t>(slot)];
                    if (d < n_base || d >= nf) continue;
                    if (unit_in_off[static_cast<std::size_t>(d)] ==
                        unit_in_off[static_cast<std::size_t>(d) + 1]) {
                        continue;
                    }
                    ++imp_stamp;
                    imp_q.clear();
                    imp_vis[static_cast<std::size_t>(d)] = imp_stamp;
                    imp_q.emplace_back(d, 0);
                    auto& out = neg_slot_implied_by[static_cast<std::size_t>(slot)];
                    for (std::size_t qi = 0; qi < imp_q.size() && out.size() < kMaxImpPerSlot; ++qi) {
                        const int cur = imp_q[qi].first;
                        const int depth = imp_q[qi].second;
                        if (depth >= kMaxImpDepth) continue;
                        const int beg = unit_in_off[static_cast<std::size_t>(cur)];
                        const int end = unit_in_off[static_cast<std::size_t>(cur) + 1];
                        for (int idx = beg; idx < end; ++idx) {
                            const int pred = unit_in_dat[static_cast<std::size_t>(idx)];
                            if (imp_vis[static_cast<std::size_t>(pred)] != imp_stamp) {
                                imp_vis[static_cast<std::size_t>(pred)] = imp_stamp;
                                out.push_back(pred);
                                imp_q.emplace_back(pred, depth + 1);
                                if (out.size() >= kMaxImpPerSlot) break;
                            }
                        }
                    }
                    if (!out.empty()) {
                        std::sort(out.begin(), out.end());
                        has_unit_ax_implications = true;
                        total_imp += out.size();
                        const int np_id = nf + slot;
                        for (int x : out) {
                            fact_to_implied_neg_props[static_cast<std::size_t>(x)].push_back(np_id);
                        }
                    }
                }
            }
        }

        // Unified mutex groups: FDR variable partitions + all verified overlapping FDR groups + h^2
        std::vector<std::vector<int>> var_to_lms;
        if (valid_fdr != nullptr) {
            var_to_lms.resize(static_cast<std::size_t>(valid_fdr->num_vars()));
        }
        std::vector<std::vector<int>> fact_to_mgroups(static_cast<std::size_t>(std::max(1, n_base)));
        std::vector<std::vector<int>> mgroup_to_lms;
        int total_mgroups = 0;
        auto register_mgroup = [&](const std::vector<int>& mg) {
            if (mg.size() < 2) return;
            const int gid = total_mgroups++;
            for (int f : mg) {
                if (f >= 0 && f < n_base) {
                    fact_to_mgroups[static_cast<std::size_t>(f)].push_back(gid);
                }
            }
        };
        if (valid_fdr != nullptr) {
            for (const auto& mg : valid_fdr->mutex_groups()) {
                register_mgroup(mg);
            }
        }
        if (valid_h2 != nullptr) {
            for (const auto& mg : valid_h2->mutex_groups) {
                register_mgroup(mg);
            }
        }
        mgroup_to_lms.resize(static_cast<std::size_t>(total_mgroups));

        std::vector<std::vector<int>> active_prop_lms(np_sz);
        for (int i = 0; i < n_lms; ++i) {
            const auto& lm = landmarks_[static_cast<std::size_t>(i)];
            if (lm.inactive || lm.num_facts != 1) continue;
            const int p = lm.facts[0];
            active_prop_lms[static_cast<std::size_t>(p)].push_back(i);
            if (p < n_base) {
                if (valid_fdr != nullptr) {
                    const int v = valid_fdr->fact_to_var(p);
                    if (v >= 0) {
                        auto& vl = var_to_lms[static_cast<std::size_t>(v)];
                        if (vl.empty() || vl.back() != i) vl.push_back(i);
                    }
                }
                for (int gid : fact_to_mgroups[static_cast<std::size_t>(p)]) {
                    auto& gl = mgroup_to_lms[static_cast<std::size_t>(gid)];
                    if (gl.empty() || gl.back() != i) gl.push_back(i);
                }
            }
        }

        // Propositions that can possibly be mutex with at least one active atomic landmark
        std::vector<std::uint8_t> prop_can_mutex_lm(np_sz, 0);
        for (int f = 0; f < n_base; ++f) {
            bool relevant = false;
            if (valid_fdr != nullptr) {
                const int v = valid_fdr->fact_to_var(f);
                if (v >= 0 && !var_to_lms[static_cast<std::size_t>(v)].empty()) {
                    relevant = true;
                }
            }
            if (!relevant) {
                for (int gid : fact_to_mgroups[static_cast<std::size_t>(f)]) {
                    if (!mgroup_to_lms[static_cast<std::size_t>(gid)].empty()) {
                        relevant = true;
                        break;
                    }
                }
            }
            if (!relevant) {
                const int nid = neg_prop_id(f);
                if (nid >= 0 && !active_prop_lms[static_cast<std::size_t>(nid)].empty()) {
                    relevant = true;
                }
            }
            if (!relevant && has_unit_ax_implications) {
                for (int np_id : fact_to_implied_neg_props[static_cast<std::size_t>(f)]) {
                    if (!active_prop_lms[static_cast<std::size_t>(np_id)].empty()) {
                        relevant = true;
                        break;
                    }
                }
            }
            prop_can_mutex_lm[static_cast<std::size_t>(f)] = relevant ? 1 : 0;
        }
        if (use_v21_enhancements_) {
            for (int f = n_base; f < nf; ++f) {
                bool relevant = false;
                const int nid = neg_prop_id(f);
                if (nid >= 0 && !active_prop_lms[static_cast<std::size_t>(nid)].empty()) {
                    relevant = true;
                }
                if (!relevant && has_unit_ax_implications) {
                    for (int np_id : fact_to_implied_neg_props[static_cast<std::size_t>(f)]) {
                        if (!active_prop_lms[static_cast<std::size_t>(np_id)].empty()) {
                            relevant = true;
                            break;
                        }
                    }
                }
                prop_can_mutex_lm[static_cast<std::size_t>(f)] = relevant ? 1 : 0;
            }
            for (int slot = 0; slot < num_neg_props_; ++slot) {
                bool relevant = false;
                const int bf = neg_slot_to_fact_[static_cast<std::size_t>(slot)];
                if (bf >= 0 && bf < nf && !active_prop_lms[static_cast<std::size_t>(bf)].empty()) {
                    relevant = true;
                }
                if (!relevant && has_unit_ax_implications) {
                    for (int x : neg_slot_implied_by[static_cast<std::size_t>(slot)]) {
                        if (!active_prop_lms[static_cast<std::size_t>(x)].empty()) {
                            relevant = true;
                            break;
                        }
                    }
                }
                prop_can_mutex_lm[static_cast<std::size_t>(nf + slot)] = relevant ? 1 : 0;
            }
        }

        auto are_props_mutex = [&](int p1, int p2) -> bool {
            if (p1 == p2) return false;
            const int neg_limit = use_v21_enhancements_ ? nf : n_base;
            if (p1 < neg_limit && p2 >= nf && neg_slot_to_fact_[static_cast<std::size_t>(p2 - nf)] == p1) {
                return true;
            }
            if (p2 < neg_limit && p1 >= nf && neg_slot_to_fact_[static_cast<std::size_t>(p1 - nf)] == p2) {
                return true;
            }
            if (has_unit_ax_implications) {
                if (p1 < nf && p2 >= nf) {
                    const auto& imp = neg_slot_implied_by[static_cast<std::size_t>(p2 - nf)];
                    if (!imp.empty() && std::binary_search(imp.begin(), imp.end(), p1)) {
                        return true;
                    }
                } else if (p2 < nf && p1 >= nf) {
                    const auto& imp = neg_slot_implied_by[static_cast<std::size_t>(p1 - nf)];
                    if (!imp.empty() && std::binary_search(imp.begin(), imp.end(), p2)) {
                        return true;
                    }
                }
            }
            if (p1 < n_base && p2 < n_base) {
                if (valid_fdr != nullptr && valid_fdr->are_facts_mutex(p1, p2)) {
                    return true;
                }
                if (valid_h2 != nullptr) {
                    const auto& g1 = fact_to_mgroups[static_cast<std::size_t>(p1)];
                    const auto& g2 = fact_to_mgroups[static_cast<std::size_t>(p2)];
                    if (!g1.empty() && !g2.empty()) {
                        std::size_t i1 = 0, i2 = 0;
                        while (i1 < g1.size() && i2 < g2.size()) {
                            if (g1[i1] == g2[i2]) return true;
                            if (g1[i1] < g2[i2]) ++i1;
                            else ++i2;
                        }
                    }
                }
            }
            return false;
        };

        // Precompute common_dels[A] (deleted landmark props) and common_adds[A] (added mutex-relevant
        // base facts) across all RPG-reachable achievers of each atomic landmark A.
        std::vector<std::vector<int>> common_dels(static_cast<std::size_t>(n_lms));
        std::vector<std::vector<int>> common_adds(static_cast<std::size_t>(n_lms));
        std::vector<int> op_dels_buf;
        std::vector<int> op_adds_buf;
        std::vector<int> next_buf;
        std::vector<int> ach_ops_buf;
        std::vector<int> ce_add_stamp(static_cast<std::size_t>(std::max(1, n_base)), 0);
        std::vector<int> ce_del_stamp(static_cast<std::size_t>(std::max(1, n_base)), 0);
        int ce_stamp = 0;

        auto collect_op_effects = [&](int op_id, std::vector<int>& out_dels, std::vector<int>& out_adds) {
            out_dels.clear();
            out_adds.clear();
            const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
            for (int af : op.add_effects) {
                if (af >= 0 && af < n_base) {
                    op_adds_scratch[static_cast<std::size_t>(af)] = 1;
                }
            }
            const bool has_ces = !op.cond_effects.empty();
            if (has_ces) {
                ++ce_stamp;
                for (const auto& ce : op.cond_effects) {
                    for (int af : ce.adds) {
                        if (af >= 0 && af < n_base) ce_add_stamp[static_cast<std::size_t>(af)] = ce_stamp;
                    }
                    for (int df : ce.dels) {
                        if (df >= 0 && df < n_base) ce_del_stamp[static_cast<std::size_t>(df)] = ce_stamp;
                    }
                }
            }
            for (int af : op.add_effects) {
                if (af >= 0 && af < n_base &&
                    (!has_ces || ce_del_stamp[static_cast<std::size_t>(af)] != ce_stamp)) {
                    if (prop_can_mutex_lm[static_cast<std::size_t>(af)]) {
                        out_adds.push_back(af);
                    }
                    const int nid = neg_prop_id(af);
                    if (nid >= 0 && prop_to_lm_slot_[static_cast<std::size_t>(nid)] >= 0) {
                        out_dels.push_back(nid);
                    }
                }
            }
            for (int df : op.del_effects) {
                if (df >= 0 && df < n_base &&
                    !op_adds_scratch[static_cast<std::size_t>(df)] &&
                    prop_to_lm_slot_[static_cast<std::size_t>(df)] >= 0 &&
                    (!has_ces || ce_add_stamp[static_cast<std::size_t>(df)] != ce_stamp)) {
                    out_dels.push_back(df);
                }
            }
            for (int af : op.add_effects) {
                if (af >= 0 && af < n_base) {
                    op_adds_scratch[static_cast<std::size_t>(af)] = 0;
                }
            }
            std::sort(out_dels.begin(), out_dels.end());
            out_dels.erase(std::unique(out_dels.begin(), out_dels.end()), out_dels.end());
            std::sort(out_adds.begin(), out_adds.end());
            out_adds.erase(std::unique(out_adds.begin(), out_adds.end()), out_adds.end());
        };

        // Reverse indices for fast O(degree) lookup of interfering landmarks A for each goal B
        std::vector<std::vector<int>> prop_del_by_lms(np_sz);
        std::vector<std::vector<int>> prop_add_by_lms;
        if (has_unit_ax_implications) {
            prop_add_by_lms.resize(static_cast<std::size_t>(std::max(1, n_base)));
        }
        std::vector<std::vector<int>> var_add_by_lms;
        if (valid_fdr != nullptr) {
            var_add_by_lms.resize(static_cast<std::size_t>(valid_fdr->num_vars()));
        }
        std::vector<std::vector<int>> mgroup_add_by_lms(static_cast<std::size_t>(total_mgroups));

        for (int i = 0; i < n_lms; ++i) {
            if ((i & 255) == 0) {
                guard.check_periodic();
                if (step7_budget_exceeded()) break;
            }
            const auto& lm = landmarks_[static_cast<std::size_t>(i)];
            if (lm.inactive || lm.num_facts != 1) continue;

            const int p = lm.facts[0];
            if (!is_base_prop(p)) continue;
            const int slot = prop_to_lm_slot_[static_cast<std::size_t>(p)];
            if (slot < 0) continue;
            ach_ops_buf.clear();
            const int beg = lm_slot_to_ops_offsets_[static_cast<std::size_t>(slot)];
            const int end = lm_slot_to_ops_offsets_[static_cast<std::size_t>(slot + 1)];
            for (int idx = beg; idx < end; ++idx) {
                const int op_id = lm_slot_to_ops_data_[static_cast<std::size_t>(idx)];
                if (op_rpg_reachable[static_cast<std::size_t>(op_id)]) {
                    ach_ops_buf.push_back(op_id);
                }
            }
            if (ach_ops_buf.empty()) continue;

            auto& cd = common_dels[static_cast<std::size_t>(i)];
            auto& ca = common_adds[static_cast<std::size_t>(i)];
            collect_op_effects(ach_ops_buf[0], cd, ca);
            for (std::size_t ai = 1; ai < ach_ops_buf.size(); ++ai) {
                if (cd.empty() && ca.empty()) break;
                collect_op_effects(ach_ops_buf[ai], op_dels_buf, op_adds_buf);
                if (!cd.empty()) {
                    next_buf.clear();
                    std::set_intersection(cd.begin(), cd.end(),
                                          op_dels_buf.begin(), op_dels_buf.end(),
                                          std::back_inserter(next_buf));
                    cd.swap(next_buf);
                }
                if (!ca.empty()) {
                    next_buf.clear();
                    std::set_intersection(ca.begin(), ca.end(),
                                          op_adds_buf.begin(), op_adds_buf.end(),
                                          std::back_inserter(next_buf));
                    ca.swap(next_buf);
                }
            }
            // Drop self-fact from common_adds
            if (!ca.empty()) {
                erase_val(ca, p);
            }
            for (int dp : cd) {
                prop_del_by_lms[static_cast<std::size_t>(dp)].push_back(i);
            }
            for (int af : ca) {
                if (has_unit_ax_implications &&
                    !fact_to_implied_neg_props[static_cast<std::size_t>(af)].empty()) {
                    prop_add_by_lms[static_cast<std::size_t>(af)].push_back(i);
                }
                if (valid_fdr != nullptr) {
                    const int v = valid_fdr->fact_to_var(af);
                    if (v >= 0) {
                        auto& vl = var_add_by_lms[static_cast<std::size_t>(v)];
                        if (vl.empty() || vl.back() != i) vl.push_back(i);
                    }
                }
                for (int gid : fact_to_mgroups[static_cast<std::size_t>(af)]) {
                    auto& gl = mgroup_add_by_lms[static_cast<std::size_t>(gid)];
                    if (gl.empty() || gl.back() != i) gl.push_back(i);
                }
            }
        }

        // Exact HPS interferes(A, B) for atomic landmarks A != B:
        // A interferes with B iff achieving A is impossible while B holds or destroys B.
        auto interferes = [&](int A, int B) -> bool {
            const auto& lmA = landmarks_[static_cast<std::size_t>(A)];
            const auto& lmB = landmarks_[static_cast<std::size_t>(B)];
            if (lmA.num_facts != 1 || lmB.num_facts != 1) return false;
            const int a = lmA.facts[0];
            const int b = lmB.facts[0];
            if (a == b) return false;
            // 1. A and B are mutex
            if (are_props_mutex(a, b)) return true;
            // 2a. All RPG-reachable achievers of A delete B
            const auto& cd = common_dels[static_cast<std::size_t>(A)];
            if (!cd.empty() && std::binary_search(cd.begin(), cd.end(), b)) return true;
            // 2b. All RPG-reachable achievers of A add a shared effect E mutex with B
            for (int e : common_adds[static_cast<std::size_t>(A)]) {
                if (e != a && e != b && are_props_mutex(e, b)) return true;
            }
            // Note: HPS 2004 Case 3 prevail/precondition interference (common_pres[A] mutex B)
            // is intentionally omitted matching Fast Downward (issue202), as shared resource
            // preconditions (e.g., holding/handempty) generate spurious cross-subgoal cycles.
            return false;
        };

        std::vector<int> cand_stamp(static_cast<std::size_t>(n_lms), 0);
        int cands_id = 0;
        std::vector<int> cand_lms;
        cand_lms.reserve(128);
        std::vector<int> anc_q;
        anc_q.reserve(128);

        for (int B = 0; B < n_lms; ++B) {
            if ((B & 63) == 0) {
                guard.check_periodic();
                if (step7_budget_exceeded()) break;
            }
            const auto& lmB = landmarks_[static_cast<std::size_t>(B)];
            if (lmB.inactive || lmB.num_facts != 1) continue;

            ++cands_id;
            cand_lms.clear();
            auto add_cand = [&](int A) {
                if (A == B) return;
                const auto& lmA = landmarks_[static_cast<std::size_t>(A)];
                if (lmA.inactive || lmA.num_facts != 1) return;
                if (cand_stamp[static_cast<std::size_t>(A)] != cands_id) {
                    cand_stamp[static_cast<std::size_t>(A)] = cands_id;
                    cand_lms.push_back(A);
                }
            };

            if (lmB.is_goal) {
                // HPS Case 1 (Goal B): any atomic landmark A interfering with B -> A <_r B
                const int b = lmB.facts[0];
                if (b < n_base) {
                    const int nid = neg_prop_id(b);
                    if (nid >= 0) {
                        for (int A : active_prop_lms[static_cast<std::size_t>(nid)]) add_cand(A);
                    }
                    if (valid_fdr != nullptr) {
                        const int v = valid_fdr->fact_to_var(b);
                        if (v >= 0) {
                            for (int A : var_to_lms[static_cast<std::size_t>(v)]) add_cand(A);
                            for (int A : var_add_by_lms[static_cast<std::size_t>(v)]) add_cand(A);
                        }
                    }
                    for (int gid : fact_to_mgroups[static_cast<std::size_t>(b)]) {
                        for (int A : mgroup_to_lms[static_cast<std::size_t>(gid)]) add_cand(A);
                        for (int A : mgroup_add_by_lms[static_cast<std::size_t>(gid)]) add_cand(A);
                    }
                    if (has_unit_ax_implications) {
                        for (int np_id : fact_to_implied_neg_props[static_cast<std::size_t>(b)]) {
                            for (int A : active_prop_lms[static_cast<std::size_t>(np_id)]) add_cand(A);
                        }
                    }
                } else if (use_v21_enhancements_ && b < nf) {
                    const int nid = neg_prop_id(b);
                    if (nid >= 0) {
                        for (int A : active_prop_lms[static_cast<std::size_t>(nid)]) add_cand(A);
                    }
                    if (has_unit_ax_implications) {
                        for (int np_id : fact_to_implied_neg_props[static_cast<std::size_t>(b)]) {
                            for (int A : active_prop_lms[static_cast<std::size_t>(np_id)]) add_cand(A);
                        }
                    }
                } else if (b >= nf) {
                    const int bf = neg_slot_to_fact_[static_cast<std::size_t>(b - nf)];
                    for (int A : active_prop_lms[static_cast<std::size_t>(bf)]) add_cand(A);
                    if (has_unit_ax_implications) {
                        for (int x : neg_slot_implied_by[static_cast<std::size_t>(b - nf)]) {
                            for (int A : active_prop_lms[static_cast<std::size_t>(x)]) add_cand(A);
                            if (x < n_base) {
                                for (int A : prop_add_by_lms[static_cast<std::size_t>(x)]) add_cand(A);
                            }
                        }
                    }
                }
                for (int A : prop_del_by_lms[static_cast<std::size_t>(b)]) add_cand(A);
            } else if (!lmB.gn_succs.empty()) {
                // HPS Case 2 (Non-goal B): collect _n/_gn ancestors of all C with B <_gn C
                anc_q.clear();
                for (int C : lmB.gn_succs) {
                    if (landmarks_[static_cast<std::size_t>(C)].inactive) continue;
                    for (int P : nat_gn_preds[static_cast<std::size_t>(C)]) {
                        if (P == B || landmarks_[static_cast<std::size_t>(P)].inactive) continue;
                        if (cand_stamp[static_cast<std::size_t>(P)] != cands_id) {
                            cand_stamp[static_cast<std::size_t>(P)] = cands_id;
                            anc_q.push_back(P);
                            if (landmarks_[static_cast<std::size_t>(P)].num_facts == 1) {
                                cand_lms.push_back(P);
                            }
                        }
                    }
                }
                for (std::size_t qi = 0; qi < anc_q.size(); ++qi) {
                    const int u = anc_q[qi];
                    for (int P : nat_gn_preds[static_cast<std::size_t>(u)]) {
                        if (P == B || landmarks_[static_cast<std::size_t>(P)].inactive) continue;
                        if (cand_stamp[static_cast<std::size_t>(P)] != cands_id) {
                            cand_stamp[static_cast<std::size_t>(P)] = cands_id;
                            anc_q.push_back(P);
                            if (landmarks_[static_cast<std::size_t>(P)].num_facts == 1) {
                                cand_lms.push_back(P);
                            }
                        }
                    }
                }
            } else {
                continue;
            }

            for (int A : cand_lms) {
                if (interferes(A, B)) {
                    // Add heuristic reasonable ordering A <_r B (avoiding duplicate with _gn/_n and
                    // trivial 2-cycles with existing _gn/_n/reas). Because _r only marks B needed-again
                    // while A is not past (never blocking past[B]), _r cannot deadlock downstream landmarks.
                    auto& lmB_mut = landmarks_[static_cast<std::size_t>(B)];
                    const bool cyc = use_reach_bitset
                        ? test_bit(desc_bits.data() + static_cast<std::size_t>(B) * lm_words, A)
                        : creates_cycle(A, B);
                    const bool already_ordered =
                        use_reach_bitset &&
                        test_bit(desc_bits.data() + static_cast<std::size_t>(A) * lm_words, B);
                    if (!cyc && !already_ordered &&
                        std::find(lmB_mut.gn_preds.begin(), lmB_mut.gn_preds.end(), A) == lmB_mut.gn_preds.end() &&
                        std::find(lmB_mut.ord_preds.begin(), lmB_mut.ord_preds.end(), A) == lmB_mut.ord_preds.end() &&
                        std::find(lmB_mut.reas_preds.begin(), lmB_mut.reas_preds.end(), A) == lmB_mut.reas_preds.end()) {
                        const auto& lmA_cur = landmarks_[static_cast<std::size_t>(A)];
                        if (std::find(lmA_cur.reas_preds.begin(), lmA_cur.reas_preds.end(), B) ==
                            lmA_cur.reas_preds.end()) {
                            lmB_mut.reas_preds.push_back(A);
                        }
                    }
                }
            }
        }
    }
    decltype(desc_bits)().swap(desc_bits);

    // 8. Topological sort across active landmarks along combined {_gn, _n} edges,
    //    plus compaction & topological reindexing in v0.21+ for single-pass evaluation.
    std::vector<int> in_degree(static_cast<std::size_t>(n_lms), 0);
    int active_count = 0;
    for (int i = 0; i < n_lms; ++i) {
        const auto& lm = landmarks_[static_cast<std::size_t>(i)];
        if (lm.inactive) continue;
        ++active_count;
        in_degree[static_cast<std::size_t>(i)] =
            static_cast<int>(lm.gn_preds.size() + lm.ord_preds.size());
    }
    topo_order_.reserve(static_cast<std::size_t>(active_count));
    for (int i = 0; i < n_lms; ++i) {
        if (!landmarks_[static_cast<std::size_t>(i)].inactive &&
            in_degree[static_cast<std::size_t>(i)] == 0) {
            topo_order_.push_back(i);
        }
    }
    for (std::size_t qi = 0; qi < topo_order_.size(); ++qi) {
        if ((qi & 4095ULL) == 0ULL) guard.check_periodic();
        const int u = topo_order_[qi];
        const auto& u_node = landmarks_[static_cast<std::size_t>(u)];
        for (int v : u_node.gn_succs) {
            if (!landmarks_[static_cast<std::size_t>(v)].inactive &&
                --in_degree[static_cast<std::size_t>(v)] == 0) {
                topo_order_.push_back(v);
            }
        }
        for (int v : u_node.ord_succs) {
            if (!landmarks_[static_cast<std::size_t>(v)].inactive &&
                --in_degree[static_cast<std::size_t>(v)] == 0) {
                topo_order_.push_back(v);
            }
        }
    }

    if (use_v21_enhancements_ && active_count > 0) {
        std::vector<int> new_order;
        if (static_cast<int>(topo_order_.size()) == active_count) {
            new_order = topo_order_;
        } else {
            new_order.reserve(static_cast<std::size_t>(active_count));
            std::vector<int> eval_in_deg(static_cast<std::size_t>(n_lms), 0);
            std::vector<std::uint8_t> in_order(static_cast<std::size_t>(n_lms), 0);
            for (int i = 0; i < n_lms; ++i) {
                const auto& lm = landmarks_[static_cast<std::size_t>(i)];
                if (lm.inactive) continue;
                int deg = static_cast<int>(lm.ord_preds.size());
                if (lm.is_instantaneous) deg += static_cast<int>(lm.gn_preds.size());
                eval_in_deg[static_cast<std::size_t>(i)] = deg;
                if (deg == 0) {
                    new_order.push_back(i);
                    in_order[static_cast<std::size_t>(i)] = 1;
                }
            }
            for (std::size_t qi = 0; qi < new_order.size(); ++qi) {
                const int u = new_order[qi];
                const auto& u_node = landmarks_[static_cast<std::size_t>(u)];
                for (int v : u_node.ord_succs) {
                    const auto& vn = landmarks_[static_cast<std::size_t>(v)];
                    if (!vn.inactive && --eval_in_deg[static_cast<std::size_t>(v)] == 0) {
                        new_order.push_back(v);
                        in_order[static_cast<std::size_t>(v)] = 1;
                    }
                }
                for (int v : u_node.gn_succs) {
                    const auto& vn = landmarks_[static_cast<std::size_t>(v)];
                    if (!vn.inactive && vn.is_instantaneous &&
                        --eval_in_deg[static_cast<std::size_t>(v)] == 0) {
                        new_order.push_back(v);
                        in_order[static_cast<std::size_t>(v)] = 1;
                    }
                }
            }
            for (int i = 0; i < n_lms; ++i) {
                if (!landmarks_[static_cast<std::size_t>(i)].inactive &&
                    !in_order[static_cast<std::size_t>(i)]) {
                    new_order.push_back(i);
                }
            }
        }

        const int new_n = static_cast<int>(new_order.size());
        std::vector<int> old_to_new(static_cast<std::size_t>(n_lms), -1);
        for (int new_id = 0; new_id < new_n; ++new_id) {
            old_to_new[static_cast<std::size_t>(new_order[static_cast<std::size_t>(new_id)])] =
                new_id;
        }
        auto remap_vec = [&](std::vector<int>& vec) {
            std::size_t w = 0;
            for (std::size_t i = 0; i < vec.size(); ++i) {
                const int nid = old_to_new[static_cast<std::size_t>(vec[i])];
                if (nid >= 0) {
                    vec[w++] = nid;
                }
            }
            vec.resize(w);
        };

        std::vector<LandmarkNode> compacted(static_cast<std::size_t>(new_n));
        for (int new_id = 0; new_id < new_n; ++new_id) {
            const int old_id = new_order[static_cast<std::size_t>(new_id)];
            LandmarkNode node = std::move(landmarks_[static_cast<std::size_t>(old_id)]);
            remap_vec(node.gn_preds);
            remap_vec(node.gn_succs);
            remap_vec(node.ord_preds);
            remap_vec(node.ord_succs);
            remap_vec(node.reas_preds);
            compacted[static_cast<std::size_t>(new_id)] = std::move(node);
        }
        landmarks_.swap(compacted);
        topo_order_.resize(static_cast<std::size_t>(new_n));
        for (int i = 0; i < new_n; ++i) {
            topo_order_[static_cast<std::size_t>(i)] = i;
        }

        has_eval_cycle_ = false;
        for (int i = 0; i < new_n; ++i) {
            const auto& lm = landmarks_[static_cast<std::size_t>(i)];
            for (int p : lm.ord_preds) {
                if (p >= i) {
                    has_eval_cycle_ = true;
                    break;
                }
            }
            if (!has_eval_cycle_ && lm.is_instantaneous) {
                for (int p : lm.gn_preds) {
                    if (p >= i) {
                        has_eval_cycle_ = true;
                        break;
                    }
                }
            }
            if (has_eval_cycle_) break;
        }
    } else {
        has_eval_cycle_ = true;
    }

    const int final_n_lms = static_cast<int>(landmarks_.size());
    num_words_ = (landmarks_.size() + 63) / 64;
    active_mask_.assign(num_words_, 0ULL);
    goal_or_has_gn_succ_mask_.assign(num_words_, 0ULL);
    has_reas_pred_mask_.assign(num_words_, 0ULL);
    for (int i = 0; i < final_n_lms; ++i) {
        const auto& lm = landmarks_[static_cast<std::size_t>(i)];
        if (lm.inactive) continue;
        set_bit(active_mask_.data(), i);
        if (lm.is_goal || !lm.gn_succs.empty()) {
            set_bit(goal_or_has_gn_succ_mask_.data(), i);
        }
        if (!lm.reas_preds.empty()) {
            set_bit(has_reas_pred_mask_.data(), i);
        }
    }

    active_ = !topo_order_.empty();
    if (!active_) {
        has_derived_lms_ = false;
    }
    if (active_) {
        op_pref_stamp_.assign(task_.operators.size(), 0);
        slot_pref_stamp_.assign(static_cast<std::size_t>(num_slots), 0);
        frontier_lms_scratch_.reserve(64);
        fallback_lms_scratch_.reserve(64);
        last_reached_scratch_.assign(num_words_, 0ULL);
    }
}

bool LandmarkGraph::is_prop_satisfied(int prop_id, const WorkingState& ws) const {
    if (prop_id < task_.num_facts) {
        return ws.test(prop_id);
    }
    const int bf = neg_slot_to_fact_[static_cast<std::size_t>(prop_id - task_.num_facts)];
    return !ws.test(bf);
}

bool LandmarkGraph::is_satisfied(const LandmarkNode& lm, const WorkingState& ws) const {
    for (std::uint8_t k = 0; k < lm.num_facts; ++k) {
        if (is_prop_satisfied(lm.fact_at(k), ws)) return true;
    }
    return false;
}

int LandmarkGraph::evaluate_root_h(const WorkingState& ws0,
                                   std::uint64_t* out_reached) const {
    if (!active_) return 0;

    std::memset(out_reached, 0, num_words_ * sizeof(std::uint64_t));

    for (int lm_id : topo_order_) {
        const auto& lm = landmarks_[static_cast<std::size_t>(lm_id)];
        if (lm.inactive || !is_satisfied(lm, ws0)) continue;
        bool preds_ok = true;
        for (int p : lm.gn_preds) {
            if (!test_bit(out_reached, p)) {
                preds_ok = false;
                break;
            }
        }
        if (preds_ok) {
            for (int p : lm.ord_preds) {
                if (!test_bit(out_reached, p)) {
                    preds_ok = false;
                    break;
                }
            }
        }
        if (preds_ok) {
            set_bit(out_reached, lm_id);
        }
    }

    std::memcpy(last_reached_scratch_.data(), out_reached, num_words_ * sizeof(std::uint64_t));
    if (use_v21_enhancements_) {
        return compute_h_only(ws0, out_reached);
    }
    return compute_h_and_frontier(ws0, out_reached);
}

int LandmarkGraph::evaluate_root(const WorkingState& ws0,
                                 std::uint64_t* out_reached,
                                 std::vector<int>& out_pref_ops) const {
    out_pref_ops.clear();
    if (!active_) return 0;
    const int h_lm = evaluate_root_h(ws0, out_reached);
    if (use_v21_enhancements_) {
        collect_preferred_ops(ws0, out_reached, nullptr, out_pref_ops);
    } else {
        collect_preferred_ops(ws0, nullptr, nullptr, out_pref_ops);
    }
    return h_lm;
}

int LandmarkGraph::evaluate_h(const WorkingState& ws,
                              const std::uint64_t* parent_reached,
                              std::uint64_t* out_reached) const {
    if (!active_) return 0;

    std::memcpy(out_reached, parent_reached, num_words_ * sizeof(std::uint64_t));

    // Propagate newly reached landmarks; non-instantaneous gn_preds require strictly earlier
    // reachability (parent_reached), while instantaneous axiom gn_preds and ord_preds (_n)
    // allow simultaneous achievement in the same transition (checked against out_reached).
    // When landmarks are compacted in topological order with no evaluation back-edges, a
    // single forward pass over 0..n-1 reaches the exact fixpoint.
    auto run_eval_pass = [&]() -> bool {
        bool changed = false;
        for (std::size_t w = 0; w < num_words_; ++w) {
            std::uint64_t unreached = (~out_reached[w]) & active_mask_[w];
            const int base_id = static_cast<int>(w) << 6;
            while (unreached != 0ULL) {
                const int b = std::countr_zero(unreached);
                unreached &= (unreached - 1ULL);
                const int lm_id = base_id + b;
                const auto& lm = landmarks_[static_cast<std::size_t>(lm_id)];
                if (!is_satisfied(lm, ws)) continue;
                bool preds_ok = true;
                if (!lm.gn_preds.empty()) {
                    const std::uint64_t* gn_src =
                        (use_v21_enhancements_ && lm.is_instantaneous) ? out_reached : parent_reached;
                    for (int p : lm.gn_preds) {
                        if (!test_bit(gn_src, p)) {
                            preds_ok = false;
                            break;
                        }
                    }
                }
                if (preds_ok) {
                    for (int p : lm.ord_preds) {
                        if (!test_bit(out_reached, p)) {
                            preds_ok = false;
                            break;
                        }
                    }
                }
                if (preds_ok) {
                    set_bit(out_reached, lm_id);
                    changed = true;
                }
            }
        }
        return changed;
    };

    if (use_v21_enhancements_ && !has_eval_cycle_) {
        (void)run_eval_pass();
    } else {
        while (run_eval_pass()) {}
    }

    std::memcpy(last_reached_scratch_.data(), out_reached, num_words_ * sizeof(std::uint64_t));
    if (use_v21_enhancements_) {
        return compute_h_only(ws, out_reached);
    }
    return compute_h_and_frontier(ws, out_reached);
}

int LandmarkGraph::evaluate(const WorkingState& ws,
                            const std::uint64_t* parent_reached,
                            std::uint64_t* out_reached,
                            std::vector<int>& out_pref_ops) const {
    out_pref_ops.clear();
    if (!active_) return 0;
    const int h_lm = evaluate_h(ws, parent_reached, out_reached);
    if (use_v21_enhancements_) {
        collect_preferred_ops(ws, out_reached, nullptr, out_pref_ops);
    } else {
        collect_preferred_ops(ws, nullptr, nullptr, out_pref_ops);
    }
    return h_lm;
}

int LandmarkGraph::compute_h_only(const WorkingState& ws,
                                  const std::uint64_t* reached) const {
    int h_lm = 0;
    for (std::size_t w = 0; w < num_words_; ++w) {
        // Pass 1: all unreached (not yet past) active landmarks via popcount
        h_lm += std::popcount((~reached[w]) & active_mask_[w]);

        // Pass 2 & 3: reached (past) active landmarks that are still future/needed-again:
        //  (a) unsatisfied goal landmarks,
        //  (b) unsatisfied landmarks with an unreached greedy-necessary successor, or
        //  (c) landmarks with an unreached reasonable parent.
        std::uint64_t cand =
            reached[w] & (goal_or_has_gn_succ_mask_[w] | has_reas_pred_mask_[w]);
        const int base_id = static_cast<int>(w) << 6;
        while (cand != 0ULL) {
            const int b = std::countr_zero(cand);
            cand &= (cand - 1ULL);
            const int i = base_id + b;
            const auto& lm = landmarks_[static_cast<std::size_t>(i)];
            bool needed = false;
            if (!lm.reas_preds.empty()) {
                for (int rp : lm.reas_preds) {
                    if (!test_bit(reached, rp)) {
                        needed = true;
                        break;
                    }
                }
            }
            if (!needed && !is_satisfied(lm, ws)) {
                needed = lm.is_goal;
                if (!needed) {
                    for (int succ : lm.gn_succs) {
                        if (!landmarks_[static_cast<std::size_t>(succ)].inactive &&
                            !test_bit(reached, succ)) {
                            needed = true;
                            break;
                        }
                    }
                }
            }
            if (needed) {
                ++h_lm;
            }
        }
    }
    return h_lm;
}

int LandmarkGraph::compute_h_and_frontier(const WorkingState& ws,
                                          const std::uint64_t* reached) const {
    int h_lm = 0;

    frontier_lms_scratch_.clear();
    fallback_lms_scratch_.clear();

    auto classify_needed = [&](int i, const LandmarkNode& lm) {
        ++h_lm;
        bool preds_reached = true;
        for (int p : lm.gn_preds) {
            if (!test_bit(reached, p)) {
                preds_reached = false;
                break;
            }
        }
        if (preds_reached) {
            for (int p : lm.ord_preds) {
                if (!test_bit(reached, p)) {
                    preds_reached = false;
                    break;
                }
            }
        }
        if (preds_reached) {
            for (int p : lm.reas_preds) {
                if (!test_bit(reached, p)) {
                    preds_reached = false;
                    break;
                }
            }
        }
        if (preds_reached) {
            frontier_lms_scratch_.push_back(i);
        } else {
            fallback_lms_scratch_.push_back(i);
        }
    };

    // Pass 1: all unreached (not yet past) active landmarks
    for (std::size_t w = 0; w < num_words_; ++w) {
        std::uint64_t unreached = (~reached[w]) & active_mask_[w];
        const int base_id = static_cast<int>(w) << 6;
        while (unreached != 0ULL) {
            const int b = std::countr_zero(unreached);
            unreached &= (unreached - 1ULL);
            const int i = base_id + b;
            classify_needed(i, landmarks_[static_cast<std::size_t>(i)]);
        }
    }

    // Pass 2: reached (past) active landmarks that are still future/needed-again:
    //  (a) unsatisfied goal landmarks,
    //  (b) unsatisfied landmarks with an unreached greedy-necessary successor, or
    //  (c) landmarks with an unreached reasonable parent (exact LAMA progress_reasonable_orderings).
    for (std::size_t w = 0; w < num_words_; ++w) {
        std::uint64_t cand = reached[w] & (goal_or_has_gn_succ_mask_[w] | has_reas_pred_mask_[w]);
        const int base_id = static_cast<int>(w) << 6;
        while (cand != 0ULL) {
            const int b = std::countr_zero(cand);
            cand &= (cand - 1ULL);
            const int i = base_id + b;
            const auto& lm = landmarks_[static_cast<std::size_t>(i)];
            bool needed = false;
            if (!lm.reas_preds.empty()) {
                for (int rp : lm.reas_preds) {
                    if (!test_bit(reached, rp)) {
                        needed = true;
                        break;
                    }
                }
            }
            if (!needed && !is_satisfied(lm, ws)) {
                needed = lm.is_goal;
                if (!needed) {
                    for (int succ : lm.gn_succs) {
                        if (!landmarks_[static_cast<std::size_t>(succ)].inactive &&
                            !test_bit(reached, succ)) {
                            needed = true;
                            break;
                        }
                    }
                }
            }
            if (needed) {
                classify_needed(i, lm);
            }
        }
    }

    return h_lm;
}

void LandmarkGraph::collect_preferred_ops(const WorkingState& ws,
                                          const std::vector<int>* applicable_ops,
                                          std::vector<int>& out_pref_ops) const {
    if (!active_) {
        out_pref_ops.clear();
        return;
    }
    const std::uint64_t* reached =
        use_v21_enhancements_ ? last_reached_scratch_.data() : nullptr;
    collect_preferred_ops(ws, reached, applicable_ops, out_pref_ops);
}

void LandmarkGraph::collect_preferred_ops(const WorkingState& ws,
                                          const std::uint64_t* reached,
                                          const std::vector<int>* applicable_ops,
                                          std::vector<int>& out_pref_ops) const {
    out_pref_ops.clear();
    if (!active_) return;
    if (reached != nullptr) {
        (void)compute_h_and_frontier(ws, reached);
    }

    auto ce_cond_holds = [&](const CondEffect& ce) -> bool {
        for (int f : ce.pos_cond) {
            if (!ws.test(f)) return false;
        }
        for (int f : ce.neg_cond) {
            if (ws.test(f)) return false;
        }
        if (ce.extra_cond >= 0 && !task_.eval_cond_node(ce.extra_cond, ws)) {
            return false;
        }
        return true;
    };

    const int nf_all = task_.num_facts;
    const int n_base_all = std::max(0, task_.num_base_facts);
    auto ce_achieves_prop = [&](const GroundOperator& op, int prop) -> bool {
        if (prop < nf_all) {
            for (const auto& ce : op.cond_effects) {
                if (std::find(ce.adds.begin(), ce.adds.end(), prop) != ce.adds.end() &&
                    ce_cond_holds(ce)) {
                    return true;
                }
            }
            return false;
        }
        const int df = neg_slot_to_fact_[static_cast<std::size_t>(prop - nf_all)];
        if (df < 0 || df >= n_base_all) return false;
        if (std::find(op.add_effects.begin(), op.add_effects.end(), df) != op.add_effects.end()) {
            return false;
        }
        for (const auto& ce : op.cond_effects) {
            if (std::find(ce.dels.begin(), ce.dels.end(), df) != ce.dels.end() &&
                std::find(ce.adds.begin(), ce.adds.end(), df) == ce.adds.end() &&
                ce_cond_holds(ce)) {
                return true;
            }
        }
        return false;
    };

    auto collect_for_lms = [&](const std::vector<int>& lm_ids) {
        if (lm_ids.empty()) return;

        // When applicable_ops is already available and landmark fanin is much larger than
        // |applicable_ops|, scan applicable_ops against stamped target slots instead of
        // calling task_.is_applicable() tens of thousands of times (e.g. hiking/woodworking).
        if (applicable_ops != nullptr) {
            std::size_t total_slot_ops = 0;
            const std::size_t thresh = applicable_ops->size() * 2ULL + 64ULL;
            for (int lm_id : lm_ids) {
                const auto& lm = landmarks_[static_cast<std::size_t>(lm_id)];
                for (std::uint8_t k = 0; k < lm.num_facts; ++k) {
                    const int slot = prop_to_lm_slot_[static_cast<std::size_t>(lm.fact_at(k))];
                    if (slot < 0) continue;
                    total_slot_ops += static_cast<std::size_t>(
                        lm_slot_to_ops_offsets_[static_cast<std::size_t>(slot + 1)] -
                        lm_slot_to_ops_offsets_[static_cast<std::size_t>(slot)]);
                    if (total_slot_ops > thresh) break;
                }
                if (total_slot_ops > thresh) break;
            }
            if (total_slot_ops > thresh) {
                if (slot_pref_stamp_id_ == std::numeric_limits<int>::max()) {
                    std::fill(slot_pref_stamp_.begin(), slot_pref_stamp_.end(), 0);
                    slot_pref_stamp_id_ = 1;
                } else {
                    ++slot_pref_stamp_id_;
                }
                const int sstamp = slot_pref_stamp_id_;
                bool any_neg_target = false;
                bool any_derived_target = false;
                const int nf = task_.num_facts;
                const int n_base = std::max(0, task_.num_base_facts);
                auto is_derived_p = [&](int p) -> bool {
                    if (p < n_base) return false;
                    if (p < nf) return true;
                    return neg_slot_to_fact_[static_cast<std::size_t>(p - nf)] >= n_base;
                };
                for (int lm_id : lm_ids) {
                    const auto& lm = landmarks_[static_cast<std::size_t>(lm_id)];
                    for (std::uint8_t k = 0; k < lm.num_facts; ++k) {
                        const int p = lm.fact_at(k);
                        const int slot = prop_to_lm_slot_[static_cast<std::size_t>(p)];
                        if (slot >= 0) {
                            slot_pref_stamp_[static_cast<std::size_t>(slot)] = sstamp;
                            if (p >= nf) any_neg_target = true;
                            if (has_derived_lms_ && is_derived_p(p)) any_derived_target = true;
                        }
                    }
                }
                int der_op_stamp = 0;
                if (any_derived_target) {
                    if (op_pref_stamp_id_ == std::numeric_limits<int>::max()) {
                        std::fill(op_pref_stamp_.begin(), op_pref_stamp_.end(), 0);
                        op_pref_stamp_id_ = 1;
                    } else {
                        ++op_pref_stamp_id_;
                    }
                    der_op_stamp = op_pref_stamp_id_;
                }
                const bool check_neg = any_neg_target && !fact_to_neg_slot_.empty();
                for (int op_id : *applicable_ops) {
                    const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
                    bool hit = false;
                    for (int f : op.add_effects) {
                        if (f >= 0 && f < nf) {
                            const int s = prop_to_lm_slot_[static_cast<std::size_t>(f)];
                            if (s >= 0 && slot_pref_stamp_[static_cast<std::size_t>(s)] == sstamp) {
                                hit = true;
                                break;
                            }
                        }
                    }
                    if (!hit && check_neg) {
                        for (int df : op.del_effects) {
                            if (df >= 0 && df < n_base) {
                                const int ns = fact_to_neg_slot_[static_cast<std::size_t>(df)];
                                if (ns >= 0) {
                                    const int s = prop_to_lm_slot_[static_cast<std::size_t>(nf + ns)];
                                    if (s >= 0 && slot_pref_stamp_[static_cast<std::size_t>(s)] == sstamp) {
                                        if (std::find(op.add_effects.begin(), op.add_effects.end(), df) ==
                                            op.add_effects.end()) {
                                            hit = true;
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (!hit && !op.cond_effects.empty()) {
                        for (const auto& ce : op.cond_effects) {
                            bool ce_match = false;
                            for (int f : ce.adds) {
                                if (f >= 0 && f < nf) {
                                    const int s = prop_to_lm_slot_[static_cast<std::size_t>(f)];
                                    if (s >= 0 && slot_pref_stamp_[static_cast<std::size_t>(s)] == sstamp) {
                                        ce_match = true;
                                        break;
                                    }
                                }
                            }
                            if (!ce_match && check_neg) {
                                for (int df : ce.dels) {
                                    if (df >= 0 && df < n_base) {
                                        const int ns = fact_to_neg_slot_[static_cast<std::size_t>(df)];
                                        if (ns >= 0) {
                                            const int s = prop_to_lm_slot_[static_cast<std::size_t>(nf + ns)];
                                            if (s >= 0 && slot_pref_stamp_[static_cast<std::size_t>(s)] == sstamp) {
                                                if (std::find(op.add_effects.begin(), op.add_effects.end(), df) ==
                                                        op.add_effects.end() &&
                                                    std::find(ce.adds.begin(), ce.adds.end(), df) == ce.adds.end()) {
                                                    ce_match = true;
                                                    break;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            if (ce_match && (!exact_ce_pref_ || ce_cond_holds(ce))) {
                                hit = true;
                                break;
                            }
                        }
                    }
                    if (hit) {
                        if (any_derived_target) {
                            op_pref_stamp_[static_cast<std::size_t>(op_id)] = der_op_stamp;
                        }
                        out_pref_ops.push_back(op_id);
                    }
                }
                if (any_derived_target) {
                    for (int lm_id : lm_ids) {
                        const auto& lm = landmarks_[static_cast<std::size_t>(lm_id)];
                        for (std::uint8_t k = 0; k < lm.num_facts; ++k) {
                            const int prop = lm.fact_at(k);
                            if (!is_derived_p(prop)) continue;
                            const int slot = prop_to_lm_slot_[static_cast<std::size_t>(prop)];
                            if (slot < 0) continue;
                            const int beg = lm_slot_to_ops_offsets_[static_cast<std::size_t>(slot)];
                            const int end = lm_slot_to_ops_offsets_[static_cast<std::size_t>(slot + 1)];
                            if (!exact_ce_pref_) {
                                for (int idx = beg; idx < end; ++idx) {
                                    const int op_id = lm_slot_to_ops_data_[static_cast<std::size_t>(idx)];
                                    if (op_pref_stamp_[static_cast<std::size_t>(op_id)] == der_op_stamp) continue;
                                    op_pref_stamp_[static_cast<std::size_t>(op_id)] = der_op_stamp;
                                    if (task_.is_applicable(task_.operators[static_cast<std::size_t>(op_id)], ws)) {
                                        out_pref_ops.push_back(op_id);
                                    }
                                }
                            } else {
                                for (int idx = beg; idx < end; ++idx) {
                                    const int op_id = lm_slot_to_ops_data_[static_cast<std::size_t>(idx)];
                                    if (op_pref_stamp_[static_cast<std::size_t>(op_id)] == der_op_stamp) continue;
                                    const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
                                    const int ce_idx = lm_slot_to_ce_idx_[static_cast<std::size_t>(idx)];
                                    if (ce_idx == -1) {
                                        op_pref_stamp_[static_cast<std::size_t>(op_id)] = der_op_stamp;
                                        if (task_.is_applicable(op, ws)) {
                                            out_pref_ops.push_back(op_id);
                                        }
                                    } else {
                                        if (!task_.is_applicable(op, ws)) {
                                            op_pref_stamp_[static_cast<std::size_t>(op_id)] = der_op_stamp;
                                            continue;
                                        }
                                        if (ce_idx >= 0 &&
                                            ce_cond_holds(op.cond_effects[static_cast<std::size_t>(ce_idx)])) {
                                            op_pref_stamp_[static_cast<std::size_t>(op_id)] = der_op_stamp;
                                            out_pref_ops.push_back(op_id);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                return;
            }
        }

        if (op_pref_stamp_id_ == std::numeric_limits<int>::max()) {
            std::fill(op_pref_stamp_.begin(), op_pref_stamp_.end(), 0);
            op_pref_stamp_id_ = 1;
        } else {
            ++op_pref_stamp_id_;
        }
        const int stamp = op_pref_stamp_id_;

        for (int lm_id : lm_ids) {
            const auto& lm = landmarks_[static_cast<std::size_t>(lm_id)];
            for (std::uint8_t k = 0; k < lm.num_facts; ++k) {
                const int prop = lm.fact_at(k);
                const int slot = prop_to_lm_slot_[static_cast<std::size_t>(prop)];
                if (slot < 0) continue;
                const int beg = lm_slot_to_ops_offsets_[static_cast<std::size_t>(slot)];
                const int end = lm_slot_to_ops_offsets_[static_cast<std::size_t>(slot + 1)];
                if (!exact_ce_pref_) {
                    for (int idx = beg; idx < end; ++idx) {
                        const int op_id = lm_slot_to_ops_data_[static_cast<std::size_t>(idx)];
                        if (op_pref_stamp_[static_cast<std::size_t>(op_id)] == stamp) continue;
                        op_pref_stamp_[static_cast<std::size_t>(op_id)] = stamp;
                        if (task_.is_applicable(task_.operators[static_cast<std::size_t>(op_id)], ws)) {
                            out_pref_ops.push_back(op_id);
                        }
                    }
                } else {
                    for (int idx = beg; idx < end; ++idx) {
                        const int op_id = lm_slot_to_ops_data_[static_cast<std::size_t>(idx)];
                        if (op_pref_stamp_[static_cast<std::size_t>(op_id)] == stamp) continue;
                        const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
                        const int ce_idx = lm_slot_to_ce_idx_[static_cast<std::size_t>(idx)];
                        if (ce_idx == -1) {
                            op_pref_stamp_[static_cast<std::size_t>(op_id)] = stamp;
                            if (task_.is_applicable(op, ws)) {
                                out_pref_ops.push_back(op_id);
                            }
                        } else {
                            if (!task_.is_applicable(op, ws)) {
                                op_pref_stamp_[static_cast<std::size_t>(op_id)] = stamp;
                                continue;
                            }
                            bool fires = false;
                            if (ce_idx >= 0) {
                                fires = ce_cond_holds(op.cond_effects[static_cast<std::size_t>(ce_idx)]);
                            } else {
                                fires = ce_achieves_prop(op, prop);
                            }
                            if (fires) {
                                op_pref_stamp_[static_cast<std::size_t>(op_id)] = stamp;
                                out_pref_ops.push_back(op_id);
                            }
                        }
                    }
                }
            }
        }
    };

    if (!frontier_lms_scratch_.empty()) {
        collect_for_lms(frontier_lms_scratch_);
    }
    if (out_pref_ops.empty() && !fallback_lms_scratch_.empty()) {
        collect_for_lms(fallback_lms_scratch_);
    }
}

int LandmarkGraph::compute_h_and_prefs(const WorkingState& ws,
                                       const std::uint64_t* reached,
                                       std::vector<int>& out_pref_ops) const {
    if (use_v21_enhancements_) {
        const int h_lm = compute_h_only(ws, reached);
        collect_preferred_ops(ws, reached, nullptr, out_pref_ops);
        return h_lm;
    }
    const int h_lm = compute_h_and_frontier(ws, reached);
    collect_preferred_ops(ws, nullptr, nullptr, out_pref_ops);
    return h_lm;
}

} // namespace autoplan
