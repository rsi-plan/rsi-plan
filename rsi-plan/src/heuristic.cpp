#include "heuristic.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstring>
#include <iterator>
#include <limits>
#include <unordered_map>

namespace autoplan {

namespace {

inline std::int64_t saturating_add(std::int64_t a, std::int64_t b, std::int64_t inf) noexcept {
    return (a >= inf - b) ? inf : (a + b);
}

inline int clamp_tie_cost(std::int64_t v) noexcept {
    constexpr std::int64_t kMaxTie = 1000000000LL;
    return (v >= kMaxTie) ? static_cast<int>(kMaxTie) : static_cast<int>(v);
}

inline std::uint64_t splitmix64(std::uint64_t x) noexcept {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

} // namespace

Heuristic::Heuristic(const Task& task,
                     bool force_layers,
                     bool use_v18_axioms,
                     bool exact_ce_pref,
                     bool scale_h_add,
                     bool use_v23_rpg_dom,
                     bool use_v23_scale_hadd,
                     bool use_v24_rpg,
                     ResourceGuard* guard,
                     bool use_v27_rpg)
    : task_(task),
      use_v27_rpg_(use_v27_rpg),
      exact_ce_pref_(exact_ce_pref && task.has_conditional_effects()) {
    std::uint64_t ctor_ticks = 0;
    auto check_guard = [&]() {
        if (guard && (++ctor_ticks & 4095ULL) == 0ULL) {
            guard->check_periodic();
        }
    };
    if (guard) guard->check_periodic();

    if (task_.num_facts > 1000000) {
        use_goal_count_fallback_ = true;
        return;
    }

    const int n_base = std::max(0, task_.num_base_facts);
    const int nf = std::max(0, task_.num_facts);
    fact_to_neg_slot_.assign(static_cast<std::size_t>(nf), -1);

    std::vector<int> neg_derived_queue;
    auto mark_neg_fact = [&](int f) {
        if (f >= 0 && f < nf && fact_to_neg_slot_[static_cast<std::size_t>(f)] < 0) {
            fact_to_neg_slot_[static_cast<std::size_t>(f)] = num_neg_props_++;
            tracked_neg_facts_.push_back(f);
            neg_slot_incomplete_.push_back(0);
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
        check_guard();
        for (int nf_id : op.neg_pre) {
            mark_neg_fact(nf_id);
        }
        scan_cond_for_neg(scan_cond_for_neg, op.extra_cond);
        for (const auto& ce : op.cond_effects) {
            check_guard();
            for (int nf_id : ce.neg_cond) {
                mark_neg_fact(nf_id);
            }
            scan_cond_for_neg(scan_cond_for_neg, ce.extra_cond);
        }
    }
    for (const auto& stratum : task_.strata_axioms) {
        for (const auto& ax : stratum) {
            check_guard();
            for (int nf_id : ax.neg_cond) {
                mark_neg_fact(nf_id);
            }
            scan_cond_for_neg(scan_cond_for_neg, ax.extra_cond);
        }
    }

    // Stratified De Morgan compilation for negative derived predicates (ground-level Tarjan SCC +
    // common-guard factoring + unit-optimized hitting sets + cyclic SCC external entry rules).
    // Any incomplete negation is flagged so evaluate() falls back cleanly rather than ever
    // producing a false dead end.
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

        if (!use_v18_axioms) {
            for (std::size_t qi = 0; qi < neg_derived_queue.size(); ++qi) {
                check_guard();
                const int df = neg_derived_queue[qi];
                const int slot = fact_to_neg_slot_[static_cast<std::size_t>(df)];
                const std::size_t didx = static_cast<std::size_t>(df - n_base);
                const auto& rules = head_to_ax[didx];
                const bool is_recursive_df = (derived_is_recursive[didx] != 0);
                if (rules.empty()) {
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

                bool is_complete = false;
                if (!any_extra && has_empty_rem && emitted_any) {
                    is_complete = !is_recursive_df;
                } else if (!any_extra && !has_empty_rem && !rem_lits.empty() && rem_lits.size() <= 6) {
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
                        is_complete = !is_recursive_df;
                    }
                }

                if (!is_complete) {
                    if (!emitted_any) {
                        neg_derived_rules.push_back(NegDerivedRule{df, {}, {}});
                    } else {
                        neg_slot_incomplete_[static_cast<std::size_t>(slot)] = 1;
                        has_incomplete_neg_derived_ = true;
                    }
                }
            }
        } else {
            // Exact O(|V|+|E|) iterative ground-level Tarjan SCC within each recursive stratum
            std::vector<std::uint8_t> ground_is_cyclic(n_der_sz, 0);
            std::vector<int> derived_scc_id(n_der_sz, -1);
            std::vector<std::vector<int>> cyclic_scc_members;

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
                    check_guard();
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
                    check_guard();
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
                                    const int cid = static_cast<int>(cyclic_scc_members.size());
                                    std::vector<int> member_facts;
                                    member_facts.reserve(scc_buf.size());
                                    for (int m : scc_buf) {
                                        const int mf = local_to_fact[static_cast<std::size_t>(m)];
                                        const std::size_t mdidx = static_cast<std::size_t>(mf - n_base);
                                        ground_is_cyclic[mdidx] = 1;
                                        derived_scc_id[mdidx] = cid;
                                        member_facts.push_back(mf);
                                    }
                                    cyclic_scc_members.push_back(std::move(member_facts));
                                }
                            }
                        }
                    }
                }

                for (int mf : local_to_fact) {
                    fact_to_local[static_cast<std::size_t>(mf - n_base)] = -1;
                }
            }

            using RuleTemplate = std::pair<std::vector<int>, std::vector<int>>; // (pos_facts, neg_facts)
            auto in_scc = [&](int fact_id, int scc_id) -> bool {
                return scc_id >= 0 && fact_id >= n_base && fact_id < nf &&
                       derived_scc_id[static_cast<std::size_t>(fact_id - n_base)] == scc_id;
            };

            // Compiles exact De Morgan DNF (common guards + unit-optimized hitting sets) for a set
            // of axioms, optionally stripping positive literals belonging to `strip_scc` (sound
            // sufficient over-approximation for Heuristic Case B). Returns true iff exact DNF.
            auto compile_demorgan = [&](const std::vector<const Axiom*>& rule_set,
                                        int strip_scc,
                                        bool emit_common_on_incomplete,
                                        std::vector<RuleTemplate>& out_rules) -> bool {
                if (rule_set.empty()) return false;

                std::vector<int> common_pos;
                common_pos.reserve(rule_set[0]->pos_cond.size());
                for (int p : rule_set[0]->pos_cond) {
                    if (!in_scc(p, strip_scc)) common_pos.push_back(p);
                }
                if (!std::is_sorted(common_pos.begin(), common_pos.end())) {
                    std::sort(common_pos.begin(), common_pos.end());
                }
                common_pos.erase(std::unique(common_pos.begin(), common_pos.end()), common_pos.end());

                std::vector<int> common_neg = rule_set[0]->neg_cond;
                if (!std::is_sorted(common_neg.begin(), common_neg.end())) {
                    std::sort(common_neg.begin(), common_neg.end());
                }
                common_neg.erase(std::unique(common_neg.begin(), common_neg.end()), common_neg.end());

                bool any_extra = (rule_set[0]->extra_cond >= 0);
                std::vector<int> next_common;
                std::vector<int> sorted_buf;
                for (std::size_t ri = 1; ri < rule_set.size(); ++ri) {
                    if (rule_set[ri]->extra_cond >= 0) any_extra = true;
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

                auto emit_common = [&]() {
                    for (int p : common_pos) {
                        out_rules.push_back(RuleTemplate{{}, {p}});
                    }
                    for (int q : common_neg) {
                        out_rules.push_back(RuleTemplate{{q}, {}});
                    }
                };

                if (!any_extra) {
                    bool has_empty_rem = false;
                    std::vector<std::pair<int, bool>> unit_lits;
                    std::vector<std::vector<std::pair<int, bool>>> multi_lits;
                    for (const Axiom* ax : rule_set) {
                        std::vector<std::pair<int, bool>> lits;
                        for (int p : ax->pos_cond) {
                            if (!in_scc(p, strip_scc) &&
                                !std::binary_search(common_pos.begin(), common_pos.end(), p)) {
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
                        // Unit subsumption: drop any multi-literal clause already containing a unit lit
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
                    if (prod <= 16 && per_rule_lits <= 1024 && per_rule_lits * prod <= 2048) {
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
                        return true;
                    }
                }

                if (emit_common_on_incomplete) {
                    emit_common();
                }
                return false;
            };

            // Cache compiled external entry rules E(C) per small cyclic SCC (|C| <= 64)
            // state: 0=uncomputed, 1=truly_empty_no_extra, 2=compiled, 3=uncompilable
            std::vector<std::uint8_t> scc_ext_state(cyclic_scc_members.size(), 0);
            std::vector<std::vector<RuleTemplate>> scc_ext_cache(cyclic_scc_members.size());

            std::vector<RuleTemplate> templates_buf;
            std::vector<const Axiom*> base_rules_buf;
            std::vector<const Axiom*> ext_rules_buf;

            for (std::size_t qi = 0; qi < neg_derived_queue.size(); ++qi) {
                check_guard();
                const int df = neg_derived_queue[qi];
                const int slot = fact_to_neg_slot_[static_cast<std::size_t>(df)];
                const std::size_t didx = static_cast<std::size_t>(df - n_base);
                const auto& rules = head_to_ax[didx];
                if (rules.empty()) {
                    neg_derived_rules.push_back(NegDerivedRule{df, {}, {}});
                    continue;
                }

                bool emitted_any = false;
                auto emit_templates = [&](const std::vector<RuleTemplate>& tmpls) {
                    for (const auto& [pf, nfv] : tmpls) {
                        for (int p : nfv) mark_neg_fact(p);
                        neg_derived_rules.push_back(NegDerivedRule{df, pf, nfv});
                        emitted_any = true;
                    }
                };

                bool is_complete = false;
                if (!ground_is_cyclic[didx]) {
                    // Case A: df is acyclic at the ground level -> exact De Morgan is 100% sound
                    templates_buf.clear();
                    const bool exact = compile_demorgan(rules, -1, true, templates_buf);
                    emit_templates(templates_buf);
                    is_complete = exact && emitted_any;
                } else {
                    // Case B: df belongs to a cyclic ground SCC C.
                    const int my_scc = derived_scc_id[didx];
                    const std::size_t scc_idx = static_cast<std::size_t>(my_scc);

                    // B1+B2: Sufficient common guards (outside C) + over-approx hitting sets
                    templates_buf.clear();
                    compile_demorgan(rules, my_scc, true, templates_buf);
                    emit_templates(templates_buf);

                    // B3: For small cyclic SCCs (|C| <= 64), compile external entry rules E(C)
                    if (cyclic_scc_members[scc_idx].size() <= 64) {
                        if (scc_ext_state[scc_idx] == 0) {
                            ext_rules_buf.clear();
                            bool ext_has_extra = false;
                            for (int h : cyclic_scc_members[scc_idx]) {
                                for (const Axiom* ax : head_to_ax[static_cast<std::size_t>(h - n_base)]) {
                                    bool uses_scc = false;
                                    for (int p : ax->pos_cond) {
                                        if (in_scc(p, my_scc)) {
                                            uses_scc = true;
                                            break;
                                        }
                                    }
                                    if (uses_scc) continue;
                                    if (ax->extra_cond >= 0) {
                                        ext_has_extra = true;
                                    } else {
                                        ext_rules_buf.push_back(ax);
                                    }
                                }
                            }
                            if (!ext_has_extra && ext_rules_buf.empty()) {
                                scc_ext_state[scc_idx] = 1;
                            } else if (!ext_has_extra) {
                                compile_demorgan(ext_rules_buf, -1, true, scc_ext_cache[scc_idx]);
                                scc_ext_state[scc_idx] = scc_ext_cache[scc_idx].empty() ? 3 : 2;
                            } else {
                                scc_ext_state[scc_idx] = 3;
                            }
                        }

                        if (scc_ext_state[scc_idx] == 1) {
                            // Zero external entry rules into C -> C is unreachable in least fixpoint
                            neg_derived_rules.push_back(NegDerivedRule{df, {}, {}});
                            emitted_any = true;
                            is_complete = true;
                        } else if (scc_ext_state[scc_idx] == 2) {
                            emit_templates(scc_ext_cache[scc_idx]);
                        }
                    }

                    // B4: Fallback to sound necessary base_rules(df) when no sufficient rule emitted
                    if (!emitted_any) {
                        base_rules_buf.clear();
                        for (const Axiom* ax : rules) {
                            if (ax->extra_cond >= 0) continue;
                            bool uses_scc = false;
                            for (int p : ax->pos_cond) {
                                if (in_scc(p, my_scc)) {
                                    uses_scc = true;
                                    break;
                                }
                            }
                            if (!uses_scc) base_rules_buf.push_back(ax);
                        }
                        if (!base_rules_buf.empty()) {
                            templates_buf.clear();
                            compile_demorgan(base_rules_buf, -1, true, templates_buf);
                            emit_templates(templates_buf);
                            if (!emitted_any) {
                                std::vector<int> u_pos;
                                std::vector<int> u_neg;
                                for (const Axiom* ax : base_rules_buf) {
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
                                        emitted_any = true;
                                    }
                                }
                            }
                        }
                    }
                    // Keep is_complete = false for cyclic df (unless E(C) was truly empty) so pass-2
                    // relax_incomplete_neg_derived guarantees ZERO false DEAD_ENDs.
                }

                if (!is_complete) {
                    if (!emitted_any) {
                        neg_derived_rules.push_back(NegDerivedRule{df, {}, {}});
                    } else {
                        neg_slot_incomplete_[static_cast<std::size_t>(slot)] = 1;
                        has_incomplete_neg_derived_ = true;
                    }
                }
            }
        }
    }

    auto neg_prop_id = [&](int fact_id) -> int {
        if (fact_id < 0 || fact_id >= nf) return -1;
        const int slot = fact_to_neg_slot_[static_cast<std::size_t>(fact_id)];
        return (slot >= 0) ? (nf + slot) : -1;
    };

    num_props_ = std::max(0, task_.num_facts) + num_neg_props_;
    std::size_t np_sz = static_cast<std::size_t>(num_props_);

    const std::size_t nr_base_sz = static_cast<std::size_t>(n_base);
    is_non_replenishable_.assign(nr_base_sz, 0);
    nr_consumer_count_.assign(nr_base_sz, 0);
    {
        std::vector<std::uint8_t> has_adder(nr_base_sz, 0);
        std::vector<std::uint8_t> has_deleter(nr_base_sz, 0);
        for (const auto& op : task_.operators) {
            check_guard();
            for (int af : op.add_effects) {
                if (af >= 0 && af < n_base) {
                    has_adder[static_cast<std::size_t>(af)] = 1;
                }
            }
            for (int df : op.del_effects) {
                if (df >= 0 && df < n_base) {
                    has_deleter[static_cast<std::size_t>(df)] = 1;
                }
            }
            for (const auto& ce : op.cond_effects) {
                check_guard();
                for (int af : ce.adds) {
                    if (af >= 0 && af < n_base) {
                        has_adder[static_cast<std::size_t>(af)] = 1;
                    }
                }
                for (int df : ce.dels) {
                    if (df >= 0 && df < n_base) {
                        has_deleter[static_cast<std::size_t>(df)] = 1;
                    }
                }
            }
        }
        for (const auto& stratum : task_.strata_axioms) {
            for (const auto& ax : stratum) {
                check_guard();
                if (ax.head_fact_id >= 0 && ax.head_fact_id < n_base) {
                    has_adder[static_cast<std::size_t>(ax.head_fact_id)] = 1;
                }
            }
        }
        for (std::size_t f = 0; f < nr_base_sz; ++f) {
            if (!has_adder[f] && has_deleter[f]) {
                is_non_replenishable_[f] = 1;
            }
        }
    }

    constexpr std::size_t kMaxRops = 2500000;
    const std::size_t est_rops = std::min<std::size_t>(task_.operators.size(), kMaxRops);
    rop_parent_op_.reserve(est_rops);
    rop_ce_idx_.reserve(est_rops);
    rop_is_axiom_.reserve(est_rops);
    rop_extra_cond_.reserve(est_rops);
    rop_extra_cond2_.reserve(est_rops);
    rop_pre_offsets_.reserve(est_rops + 1);
    rop_adds_offsets_.reserve(est_rops + 1);
    rop_pre_offsets_.push_back(0);
    rop_adds_offsets_.push_back(0);
    rop_nr_scarcity_.reserve(est_rops);

    auto abort_to_fallback = [&]() {
        std::vector<int>().swap(rop_parent_op_);
        std::vector<int>().swap(rop_ce_idx_);
        std::vector<std::uint8_t>().swap(rop_is_axiom_);
        std::vector<int>().swap(rop_extra_cond_);
        std::vector<int>().swap(rop_extra_cond2_);
        std::vector<int>().swap(rop_pre_offsets_);
        std::vector<int>().swap(rop_pre_data_);
        std::vector<int>().swap(rop_adds_offsets_);
        std::vector<int>().swap(rop_adds_data_);
        std::vector<std::uint8_t>().swap(is_non_replenishable_);
        std::vector<int>().swap(nr_consumer_count_);
        std::vector<int>().swap(op_uncond_nr_del_offsets_);
        std::vector<int>().swap(op_uncond_nr_del_data_);
        std::vector<int>().swap(rop_ce_nr_del_offsets_);
        std::vector<int>().swap(rop_ce_nr_del_data_);
        std::vector<std::uint16_t>().swap(rop_nr_scarcity_);
        std::vector<int>().swap(fact_supporter_count_);
        std::vector<int>().swap(zero_pre_rops_);
        std::vector<int>().swap(zero_pre_complex_rops_);
        std::vector<int>().swap(fact_to_neg_slot_);
        std::vector<int>().swap(tracked_neg_facts_);
        std::vector<std::uint8_t>().swap(neg_slot_incomplete_);
        nr_sd_active_ = false;
        nr_sd_need_rpg_fixpoint_ = false;
        std::vector<NrPool>().swap(nr_pools_);
        has_incomplete_neg_derived_ = false;
        use_goal_count_fallback_ = true;
    };

    std::vector<char> op_adds_scratch(static_cast<std::size_t>(std::max(1, n_base)), 0);
    std::vector<char> ce_adds_scratch(static_cast<std::size_t>(std::max(1, n_base)), 0);

    // Precompute per-op unconditional non-replenishable deletes and per-fact consumer counts
    op_uncond_nr_del_offsets_.assign(task_.operators.size() + 1, 0);
    {
        std::vector<int> op_nr_stamp(nr_base_sz, -1);
        std::vector<int> uncond_nr_scratch;
        for (std::size_t op_idx = 0; op_idx < task_.operators.size(); ++op_idx) {
            check_guard();
            const auto& op = task_.operators[op_idx];
            for (int af : op.add_effects) {
                if (af >= 0 && af < n_base) {
                    op_adds_scratch[static_cast<std::size_t>(af)] = 1;
                }
            }
            uncond_nr_scratch.clear();
            for (int df : op.del_effects) {
                if (df >= 0 && df < n_base &&
                    is_non_replenishable_[static_cast<std::size_t>(df)] &&
                    !op_adds_scratch[static_cast<std::size_t>(df)]) {
                    uncond_nr_scratch.push_back(df);
                }
            }
            if (uncond_nr_scratch.size() > 1) {
                std::sort(uncond_nr_scratch.begin(), uncond_nr_scratch.end());
                uncond_nr_scratch.erase(
                    std::unique(uncond_nr_scratch.begin(), uncond_nr_scratch.end()),
                    uncond_nr_scratch.end());
            }
            op_uncond_nr_del_data_.insert(op_uncond_nr_del_data_.end(),
                                          uncond_nr_scratch.begin(),
                                          uncond_nr_scratch.end());
            op_uncond_nr_del_offsets_[op_idx + 1] =
                static_cast<int>(op_uncond_nr_del_data_.size());

            const int stamp = static_cast<int>(op_idx);
            for (int df : uncond_nr_scratch) {
                const std::size_t df_idx = static_cast<std::size_t>(df);
                if (op_nr_stamp[df_idx] != stamp) {
                    op_nr_stamp[df_idx] = stamp;
                    ++nr_consumer_count_[df_idx];
                }
            }
            for (const auto& ce : op.cond_effects) {
                check_guard();
                for (int af : ce.adds) {
                    if (af >= 0 && af < n_base) {
                        ce_adds_scratch[static_cast<std::size_t>(af)] = 1;
                    }
                }
                for (int df : ce.dels) {
                    if (df >= 0 && df < n_base &&
                        is_non_replenishable_[static_cast<std::size_t>(df)] &&
                        !op_adds_scratch[static_cast<std::size_t>(df)] &&
                        !ce_adds_scratch[static_cast<std::size_t>(df)]) {
                        const std::size_t df_idx = static_cast<std::size_t>(df);
                        if (op_nr_stamp[df_idx] != stamp) {
                            op_nr_stamp[df_idx] = stamp;
                            ++nr_consumer_count_[df_idx];
                        }
                    }
                }
                for (int af : ce.adds) {
                    if (af >= 0 && af < n_base) {
                        ce_adds_scratch[static_cast<std::size_t>(af)] = 0;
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

    std::vector<int> pre_scratch;
    std::vector<int> adds_scratch;
    std::vector<int> ce_nr_scratch;
    std::vector<int> merged_nr_scratch;
    std::vector<int> merged_nr_beg;
    std::vector<int> merged_nr_len;
    std::vector<int> merged_nr_data;
    std::vector<int> ce_nr_beg;
    std::vector<int> ce_nr_len;
    std::vector<int> ce_nr_data;
    merged_nr_beg.reserve(est_rops);
    merged_nr_len.reserve(est_rops);
    ce_nr_beg.reserve(est_rops);
    ce_nr_len.reserve(est_rops);

    auto compute_scarcity = [&](const int* nr_ptr, int nr_len) -> std::uint16_t {
        std::int64_t sum = 0;
        for (int i = 0; i < nr_len; ++i) {
            sum += nr_consumer_count_[static_cast<std::size_t>(nr_ptr[i])];
            if (sum >= 1023) return 1023;
        }
        return static_cast<std::uint16_t>(sum);
    };

    auto intersect_in_place = [](int* dst, int dst_len, const std::vector<int>& src) -> int {
        if (dst_len <= 0 || src.empty()) return 0;
        int out = 0;
        int i = 0;
        std::size_t j = 0;
        while (i < dst_len && j < src.size()) {
            if (dst[i] < src[j]) {
                ++i;
            } else if (src[j] < dst[i]) {
                ++j;
            } else {
                dst[out++] = dst[i];
                ++i;
                ++j;
            }
        }
        return out;
    };

    std::vector<int> prop_freq(np_sz, 0);
    std::unordered_map<std::uint64_t, int> dedup_head;
    dedup_head.reserve(std::min<std::size_t>(est_rops, 1ULL << 20));
    std::vector<int> dedup_next;
    dedup_next.reserve(est_rops);
    bool has_any_complex = false;

    auto push_rop = [&](int parent_op_id,
                        int ce_idx,
                        bool is_axiom,
                        int extra_cond,
                        int extra_cond2,
                        std::vector<int>& pre,
                        std::vector<int>& adds,
                        const std::vector<int>& ce_nr_del,
                        const std::vector<int>& merged_nr_del) -> bool {
        if (pre.size() > 1) {
            std::sort(pre.begin(), pre.end());
            pre.erase(std::unique(pre.begin(), pre.end()), pre.end());
        }
        if (adds.size() > 1) {
            std::sort(adds.begin(), adds.end());
            adds.erase(std::unique(adds.begin(), adds.end()), adds.end());
        }

        const std::uint8_t ax_flag = is_axiom ? 1 : 0;
        std::uint64_t h = splitmix64(ax_flag);
        h = splitmix64(h ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(extra_cond)));
        h = splitmix64(h ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(extra_cond2)));
        h = splitmix64(h ^ static_cast<std::uint64_t>(pre.size()));
        for (int p : pre) {
            h = splitmix64(h ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(p)));
        }
        h = splitmix64(h ^ static_cast<std::uint64_t>(adds.size()));
        for (int a : adds) {
            h = splitmix64(h ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(a)));
        }

        const int pre_sz = static_cast<int>(pre.size());
        const int adds_sz = static_cast<int>(adds.size());
        auto it = dedup_head.find(h);
        if (it != dedup_head.end()) {
            for (int existing_id = it->second; existing_id >= 0;
                 existing_id = dedup_next[static_cast<std::size_t>(existing_id)]) {
                const std::size_t ex = static_cast<std::size_t>(existing_id);
                if (rop_is_axiom_[ex] != ax_flag ||
                    rop_extra_cond_[ex] != extra_cond ||
                    rop_extra_cond2_[ex] != extra_cond2) {
                    continue;
                }
                const int pbeg = rop_pre_offsets_[ex];
                const int pend = rop_pre_offsets_[ex + 1];
                if (pend - pbeg != pre_sz) continue;
                const int abeg = rop_adds_offsets_[ex];
                const int aend = rop_adds_offsets_[ex + 1];
                if (aend - abeg != adds_sz) continue;
                if (!std::equal(pre.begin(), pre.end(), rop_pre_data_.begin() + pbeg)) {
                    continue;
                }
                if (!std::equal(adds.begin(), adds.end(), rop_adds_data_.begin() + abeg)) {
                    continue;
                }
                if (!is_axiom && parent_op_id >= 0 && rop_parent_op_[ex] >= 0) {
                    const double new_cost =
                        task_.operators[static_cast<std::size_t>(parent_op_id)].cost;
                    const double cur_cost =
                        task_.operators[static_cast<std::size_t>(rop_parent_op_[ex])].cost;
                    const bool better_cost = (new_cost < cur_cost);
                    const bool equal_cost_less_destructive =
                        (new_cost == cur_cost &&
                         static_cast<int>(merged_nr_del.size()) < merged_nr_len[ex]);
                    if (better_cost || equal_cost_less_destructive) {
                        rop_parent_op_[ex] = parent_op_id;
                        rop_ce_idx_[ex] = ce_idx;
                    }
                }
                if (ce_nr_len[ex] > 0) {
                    ce_nr_len[ex] = intersect_in_place(
                        ce_nr_data.data() + ce_nr_beg[ex], ce_nr_len[ex], ce_nr_del);
                }
                if (merged_nr_len[ex] > 0) {
                    merged_nr_len[ex] = intersect_in_place(
                        merged_nr_data.data() + merged_nr_beg[ex],
                        merged_nr_len[ex],
                        merged_nr_del);
                    rop_nr_scarcity_[ex] = compute_scarcity(
                        merged_nr_data.data() + merged_nr_beg[ex], merged_nr_len[ex]);
                }
                return true;
            }
        }

        if (rop_parent_op_.size() >= kMaxRops) {
            return false;
        }
        for (int p : pre) {
            if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                ++prop_freq[static_cast<std::size_t>(p)];
            }
        }

        const int rop_id = static_cast<int>(rop_parent_op_.size());
        rop_parent_op_.push_back(parent_op_id);
        rop_ce_idx_.push_back(ce_idx);
        rop_is_axiom_.push_back(ax_flag);
        rop_extra_cond_.push_back(extra_cond);
        rop_extra_cond2_.push_back(extra_cond2);
        if (extra_cond >= 0) has_any_complex = true;

        rop_pre_data_.insert(rop_pre_data_.end(), pre.begin(), pre.end());
        rop_pre_offsets_.push_back(static_cast<int>(rop_pre_data_.size()));

        rop_adds_data_.insert(rop_adds_data_.end(), adds.begin(), adds.end());
        rop_adds_offsets_.push_back(static_cast<int>(rop_adds_data_.size()));

        ce_nr_beg.push_back(static_cast<int>(ce_nr_data.size()));
        ce_nr_len.push_back(static_cast<int>(ce_nr_del.size()));
        if (!ce_nr_del.empty()) {
            ce_nr_data.insert(ce_nr_data.end(), ce_nr_del.begin(), ce_nr_del.end());
        }

        merged_nr_beg.push_back(static_cast<int>(merged_nr_data.size()));
        merged_nr_len.push_back(static_cast<int>(merged_nr_del.size()));
        if (!merged_nr_del.empty()) {
            merged_nr_data.insert(merged_nr_data.end(), merged_nr_del.begin(), merged_nr_del.end());
        }
        rop_nr_scarcity_.push_back(compute_scarcity(
            merged_nr_del.data(), static_cast<int>(merged_nr_del.size())));

        if (it != dedup_head.end()) {
            dedup_next.push_back(it->second);
            it->second = rop_id;
        } else {
            dedup_next.push_back(-1);
            dedup_head.emplace(h, rop_id);
        }

        if (pre.empty()) {
            if (extra_cond >= 0) {
                zero_pre_complex_rops_.push_back(rop_id);
            } else {
                zero_pre_rops_.push_back(rop_id);
            }
        }
        return true;
    };

    for (std::size_t op_idx = 0; op_idx < task_.operators.size(); ++op_idx) {
        check_guard();
        const auto& op = task_.operators[op_idx];
        const int ubeg = op_uncond_nr_del_offsets_[op_idx];
        const int uend = op_uncond_nr_del_offsets_[op_idx + 1];

        // Mark op.add_effects for del \ add check (both unconditional and CE)
        for (int af : op.add_effects) {
            if (af >= 0 && af < n_base) {
                op_adds_scratch[static_cast<std::size_t>(af)] = 1;
            }
        }

        // Unconditional relaxed op
        {
            adds_scratch = op.add_effects;
            for (int df : op.del_effects) {
                if (df >= 0 && df < n_base && !op_adds_scratch[static_cast<std::size_t>(df)]) {
                    const int np = neg_prop_id(df);
                    if (np >= 0) adds_scratch.push_back(np);
                }
            }

            if (!adds_scratch.empty()) {
                pre_scratch = op.pos_pre;
                for (int nf_id : op.neg_pre) {
                    const int np = neg_prop_id(nf_id);
                    if (np >= 0) pre_scratch.push_back(np);
                }
                ce_nr_scratch.clear();
                merged_nr_scratch.assign(op_uncond_nr_del_data_.begin() + ubeg,
                                         op_uncond_nr_del_data_.begin() + uend);
                if (!push_rop(static_cast<int>(op_idx), -1, false, op.extra_cond, -1,
                              pre_scratch, adds_scratch, ce_nr_scratch, merged_nr_scratch)) {
                    abort_to_fallback();
                    return;
                }
            }
        }

        // Conditional-effect relaxed ops
        for (int ce_i = 0; ce_i < static_cast<int>(op.cond_effects.size()); ++ce_i) {
            check_guard();
            const auto& ce = op.cond_effects[static_cast<std::size_t>(ce_i)];
            for (int af : ce.adds) {
                if (af >= 0 && af < n_base) {
                    ce_adds_scratch[static_cast<std::size_t>(af)] = 1;
                }
            }
            adds_scratch = ce.adds;
            ce_nr_scratch.clear();
            for (int df : ce.dels) {
                if (df >= 0 && df < n_base &&
                    !op_adds_scratch[static_cast<std::size_t>(df)] &&
                    !ce_adds_scratch[static_cast<std::size_t>(df)]) {
                    const int np = neg_prop_id(df);
                    if (np >= 0) adds_scratch.push_back(np);
                    if (is_non_replenishable_[static_cast<std::size_t>(df)] &&
                        !std::binary_search(op_uncond_nr_del_data_.begin() + ubeg,
                                            op_uncond_nr_del_data_.begin() + uend,
                                            df)) {
                        ce_nr_scratch.push_back(df);
                    }
                }
            }
            for (int af : ce.adds) {
                if (af >= 0 && af < n_base) {
                    ce_adds_scratch[static_cast<std::size_t>(af)] = 0;
                }
            }

            if (adds_scratch.empty()) continue;

            if (ce_nr_scratch.size() > 1) {
                std::sort(ce_nr_scratch.begin(), ce_nr_scratch.end());
                ce_nr_scratch.erase(
                    std::unique(ce_nr_scratch.begin(), ce_nr_scratch.end()),
                    ce_nr_scratch.end());
            }
            merged_nr_scratch.clear();
            std::set_union(op_uncond_nr_del_data_.begin() + ubeg,
                           op_uncond_nr_del_data_.begin() + uend,
                           ce_nr_scratch.begin(),
                           ce_nr_scratch.end(),
                           std::back_inserter(merged_nr_scratch));

            pre_scratch = op.pos_pre;
            pre_scratch.insert(pre_scratch.end(), ce.pos_cond.begin(), ce.pos_cond.end());
            for (int nf_id : op.neg_pre) {
                const int np = neg_prop_id(nf_id);
                if (np >= 0) pre_scratch.push_back(np);
            }
            for (int nf_id : ce.neg_cond) {
                const int np = neg_prop_id(nf_id);
                if (np >= 0) pre_scratch.push_back(np);
            }
            // Sound simplification: if op.extra_cond is a top-level Or containing a literal
            // already enforced by pre_scratch (e.g., CE pos_cond/neg_cond subsuming op's Or),
            // op.extra_cond is guaranteed satisfied whenever pre_scratch holds and can be dropped.
            auto extra_cond_subsumed = [&](int ec_idx) -> bool {
                if (ec_idx < 0 || static_cast<std::size_t>(ec_idx) >= task_.cond_nodes.size()) {
                    return false;
                }
                const auto& node = task_.cond_nodes[static_cast<std::size_t>(ec_idx)];
                if (node.kind == CondNode::Kind::True) return true;
                auto lit_in_pre = [&](int cid) -> bool {
                    if (cid < 0 || static_cast<std::size_t>(cid) >= task_.cond_nodes.size()) {
                        return false;
                    }
                    const auto& ch = task_.cond_nodes[static_cast<std::size_t>(cid)];
                    if (ch.kind == CondNode::Kind::Atom) {
                        return std::find(pre_scratch.begin(), pre_scratch.end(), ch.fact_id) !=
                               pre_scratch.end();
                    }
                    if (ch.kind == CondNode::Kind::Not && ch.children.size() == 1) {
                        const int sub = ch.children[0];
                        if (sub >= 0 && static_cast<std::size_t>(sub) < task_.cond_nodes.size() &&
                            task_.cond_nodes[static_cast<std::size_t>(sub)].kind == CondNode::Kind::Atom) {
                            const int np = neg_prop_id(
                                task_.cond_nodes[static_cast<std::size_t>(sub)].fact_id);
                            if (np >= 0) {
                                return std::find(pre_scratch.begin(), pre_scratch.end(), np) !=
                                       pre_scratch.end();
                            }
                        }
                    }
                    return false;
                };
                if (lit_in_pre(ec_idx)) return true;
                if (node.kind == CondNode::Kind::Or) {
                    for (int cid : node.children) {
                        if (lit_in_pre(cid)) return true;
                    }
                }
                return false;
            };
            const int op_ec = extra_cond_subsumed(op.extra_cond) ? -1 : op.extra_cond;
            const int ce_ec = extra_cond_subsumed(ce.extra_cond) ? -1 : ce.extra_cond;
            const int ec1 = (op_ec >= 0) ? op_ec : ce_ec;
            const int ec2 = (op_ec >= 0) ? ce_ec : -1;
            if (!push_rop(static_cast<int>(op_idx), ce_i, false, ec1, ec2,
                          pre_scratch, adds_scratch, ce_nr_scratch, merged_nr_scratch)) {
                abort_to_fallback();
                return;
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
            check_guard();
            if (ax.head_fact_id < 0) continue;
            pre_scratch = ax.pos_cond;
            for (int nf_id : ax.neg_cond) {
                const int np = neg_prop_id(nf_id);
                if (np >= 0) pre_scratch.push_back(np);
            }
            adds_scratch.clear();
            adds_scratch.push_back(ax.head_fact_id);
            ce_nr_scratch.clear();
            merged_nr_scratch.clear();
            if (!push_rop(-1, -1, true, ax.extra_cond, -1,
                          pre_scratch, adds_scratch, ce_nr_scratch, merged_nr_scratch)) {
                abort_to_fallback();
                return;
            }
        }
    }

    for (const auto& nr : neg_derived_rules) {
        check_guard();
        const int head_np = neg_prop_id(nr.head_fact);
        if (head_np < 0) continue;
        pre_scratch = nr.pos_facts;
        for (int nf_id : nr.neg_facts) {
            const int np = neg_prop_id(nf_id);
            if (np >= 0) pre_scratch.push_back(np);
        }
        adds_scratch.clear();
        adds_scratch.push_back(head_np);
        ce_nr_scratch.clear();
        merged_nr_scratch.clear();
        if (!push_rop(-1, -1, true, -1, -1,
                      pre_scratch, adds_scratch, ce_nr_scratch, merged_nr_scratch)) {
            abort_to_fallback();
            return;
        }
    }

    // Free dedup hash tables before optional dominance pruning
    decltype(dedup_head)().swap(dedup_head);
    std::vector<int>().swap(dedup_next);

    int num_rops = static_cast<int>(rop_parent_op_.size());

    // Pack rop_ce_nr_del CSR and free temporary construction buffers
    rop_ce_nr_del_offsets_.resize(static_cast<std::size_t>(num_rops) + 1);
    rop_ce_nr_del_offsets_[0] = 0;
    {
        std::size_t total_ce_nr = 0;
        for (int ri = 0; ri < num_rops; ++ri) {
            total_ce_nr += static_cast<std::size_t>(ce_nr_len[static_cast<std::size_t>(ri)]);
        }
        rop_ce_nr_del_data_.reserve(total_ce_nr);
        for (int ri = 0; ri < num_rops; ++ri) {
            check_guard();
            const std::size_t ridx = static_cast<std::size_t>(ri);
            const int beg = ce_nr_beg[ridx];
            const int len = ce_nr_len[ridx];
            if (len > 0) {
                rop_ce_nr_del_data_.insert(rop_ce_nr_del_data_.end(),
                                           ce_nr_data.begin() + beg,
                                           ce_nr_data.begin() + beg + len);
            }
            rop_ce_nr_del_offsets_[ridx + 1] =
                static_cast<int>(rop_ce_nr_del_data_.size());
        }
    }
    std::vector<int>().swap(merged_nr_beg);
    std::vector<int>().swap(merged_nr_len);
    std::vector<int>().swap(merged_nr_data);
    std::vector<int>().swap(ce_nr_beg);
    std::vector<int>().swap(ce_nr_len);
    std::vector<int>().swap(ce_nr_data);

    auto collect_cond_props = [&](auto& self, int node_idx, std::vector<int>& out) -> void {
        if (node_idx < 0) return;
        const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
        switch (n.kind) {
            case CondNode::Kind::True:
            case CondNode::Kind::False:
                break;
            case CondNode::Kind::Atom:
                if (n.fact_id >= 0 && n.fact_id < num_props_) {
                    out.push_back(n.fact_id);
                }
                break;
            case CondNode::Kind::Not: {
                const int np = cond_atom_prop(node_idx);
                if (np >= 0) out.push_back(np);
                break;
            }
            case CondNode::Kind::And:
            case CondNode::Kind::Or:
                for (int c : n.children) {
                    self(self, c, out);
                }
                break;
        }
    };

    // Track relaxed goal propositions (needed before backward goal-relevance pruning)
    is_goal_prop_.assign(np_sz, 0);
    is_goal_extra_prop_.assign(np_sz, 0);
    for (int g : task_.goal_pos) {
        if (g >= 0 && g < num_props_ && !is_goal_prop_[static_cast<std::size_t>(g)]) {
            is_goal_prop_[static_cast<std::size_t>(g)] = 1;
            goal_props_.push_back(g);
        }
    }
    for (int ng : task_.goal_neg) {
        const int np = neg_prop_id(ng);
        if (np >= 0 && !is_goal_prop_[static_cast<std::size_t>(np)]) {
            is_goal_prop_[static_cast<std::size_t>(np)] = 1;
            goal_props_.push_back(np);
        }
    }
    if (task_.goal_extra_cond >= 0) {
        std::vector<int> gcp;
        collect_cond_props(collect_cond_props, task_.goal_extra_cond, gcp);
        for (int p : gcp) {
            is_goal_extra_prop_[static_cast<std::size_t>(p)] = 1;
        }
    }

    // Exact backward goal-relevance pruning on delete-relaxed RPG:
    // Any rop that adds zero goal-relevant propositions can never support any goal or any
    // precondition of any rop supporting a goal (nor any nr_pools_ operator precondition,
    // since every nr_pools_ operator adds a goal in goal_props_). Preserves mathematically
    // identical h_add, h_FF, relaxed plans, preferred operators, and dead-end detection.
    if (use_v24_rpg && num_rops > 0 && (!goal_props_.empty() || task_.goal_extra_cond >= 0)) {
        std::vector<int> add_to_rop_off(np_sz + 1, 0);
        for (int ri = 0; ri < num_rops; ++ri) {
            check_guard();
            const int abeg = rop_adds_offsets_[static_cast<std::size_t>(ri)];
            const int aend = rop_adds_offsets_[static_cast<std::size_t>(ri + 1)];
            for (int idx = abeg; idx < aend; ++idx) {
                const int p = rop_adds_data_[static_cast<std::size_t>(idx)];
                if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                    ++add_to_rop_off[static_cast<std::size_t>(p) + 1];
                }
            }
        }
        for (std::size_t i = 1; i <= np_sz; ++i) {
            add_to_rop_off[i] += add_to_rop_off[i - 1];
        }
        std::vector<int> add_to_rop_dat(static_cast<std::size_t>(add_to_rop_off[np_sz]));
        {
            std::vector<int> wpos = add_to_rop_off;
            for (int ri = 0; ri < num_rops; ++ri) {
                check_guard();
                const int abeg = rop_adds_offsets_[static_cast<std::size_t>(ri)];
                const int aend = rop_adds_offsets_[static_cast<std::size_t>(ri + 1)];
                for (int idx = abeg; idx < aend; ++idx) {
                    const int p = rop_adds_data_[static_cast<std::size_t>(idx)];
                    if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                        add_to_rop_dat[static_cast<std::size_t>(wpos[static_cast<std::size_t>(p)]++)] = ri;
                    }
                }
            }
        }

        std::vector<std::uint8_t> prop_rel(np_sz, 0);
        std::vector<std::uint8_t> rop_rel(static_cast<std::size_t>(num_rops), 0);
        std::vector<int> rel_q;
        rel_q.reserve(std::min<std::size_t>(np_sz, 4096ULL));
        for (int g : goal_props_) {
            if (g >= 0 && static_cast<std::size_t>(g) < np_sz && !prop_rel[static_cast<std::size_t>(g)]) {
                prop_rel[static_cast<std::size_t>(g)] = 1;
                rel_q.push_back(g);
            }
        }
        if (task_.goal_extra_cond >= 0) {
            for (std::size_t p = 0; p < np_sz; ++p) {
                if (is_goal_extra_prop_[p] && !prop_rel[p]) {
                    prop_rel[p] = 1;
                    rel_q.push_back(static_cast<int>(p));
                }
            }
        }

        std::vector<int> cond_props_buf;
        int kept_rops = 0;
        for (std::size_t qi = 0; qi < rel_q.size(); ++qi) {
            check_guard();
            const int p = rel_q[qi];
            const int beg = add_to_rop_off[static_cast<std::size_t>(p)];
            const int end = add_to_rop_off[static_cast<std::size_t>(p + 1)];
            for (int idx = beg; idx < end; ++idx) {
                check_guard();
                const int ri = add_to_rop_dat[static_cast<std::size_t>(idx)];
                const std::size_t ridx = static_cast<std::size_t>(ri);
                if (rop_rel[ridx]) continue;
                rop_rel[ridx] = 1;
                ++kept_rops;
                const int pbeg = rop_pre_offsets_[ridx];
                const int pend = rop_pre_offsets_[ridx + 1];
                for (int pidx = pbeg; pidx < pend; ++pidx) {
                    const int q = rop_pre_data_[static_cast<std::size_t>(pidx)];
                    if (q >= 0 && static_cast<std::size_t>(q) < np_sz &&
                        !prop_rel[static_cast<std::size_t>(q)]) {
                        prop_rel[static_cast<std::size_t>(q)] = 1;
                        rel_q.push_back(q);
                    }
                }
                if (rop_extra_cond_[ridx] >= 0) {
                    cond_props_buf.clear();
                    collect_cond_props(collect_cond_props, rop_extra_cond_[ridx], cond_props_buf);
                    if (rop_extra_cond2_[ridx] >= 0) {
                        collect_cond_props(collect_cond_props, rop_extra_cond2_[ridx], cond_props_buf);
                    }
                    for (int q : cond_props_buf) {
                        if (q >= 0 && static_cast<std::size_t>(q) < np_sz &&
                            !prop_rel[static_cast<std::size_t>(q)]) {
                            prop_rel[static_cast<std::size_t>(q)] = 1;
                            rel_q.push_back(q);
                        }
                    }
                }
            }
        }

        std::vector<int>().swap(add_to_rop_off);
        std::vector<int>().swap(add_to_rop_dat);
        std::vector<int>().swap(rel_q);

        bool any_irrel_add = (kept_rops < num_rops);
        if (!any_irrel_add) {
            for (int p : rop_adds_data_) {
                if (p < 0 || static_cast<std::size_t>(p) >= np_sz || !prop_rel[static_cast<std::size_t>(p)]) {
                    any_irrel_add = true;
                    break;
                }
            }
        }

        if (any_irrel_add) {
            std::vector<int> new_parent_op;
            std::vector<int> new_ce_idx;
            std::vector<std::uint8_t> new_is_axiom;
            std::vector<int> new_extra_cond;
            std::vector<int> new_extra_cond2;
            std::vector<int> new_pre_offsets;
            std::vector<int> new_pre_data;
            std::vector<int> new_adds_offsets;
            std::vector<int> new_adds_data;
            std::vector<std::uint16_t> new_nr_scarcity;
            std::vector<int> new_ce_nr_offsets;
            std::vector<int> new_ce_nr_data;

            const std::size_t kr_sz = static_cast<std::size_t>(kept_rops);
            new_parent_op.reserve(kr_sz);
            new_ce_idx.reserve(kr_sz);
            new_is_axiom.reserve(kr_sz);
            new_extra_cond.reserve(kr_sz);
            new_extra_cond2.reserve(kr_sz);
            new_pre_offsets.reserve(kr_sz + 1);
            new_adds_offsets.reserve(kr_sz + 1);
            new_nr_scarcity.reserve(kr_sz);
            new_ce_nr_offsets.reserve(kr_sz + 1);

            new_pre_offsets.push_back(0);
            new_adds_offsets.push_back(0);
            new_ce_nr_offsets.push_back(0);
            zero_pre_rops_.clear();
            zero_pre_complex_rops_.clear();
            std::fill(prop_freq.begin(), prop_freq.end(), 0);
            has_any_complex = false;

            for (int ri = 0; ri < num_rops; ++ri) {
                check_guard();
                const std::size_t ridx = static_cast<std::size_t>(ri);
                if (!rop_rel[ridx]) continue;

                const int abeg = rop_adds_offsets_[ridx];
                const int aend = rop_adds_offsets_[ridx + 1];
                const std::size_t adds_start = new_adds_data.size();
                for (int idx = abeg; idx < aend; ++idx) {
                    const int e = rop_adds_data_[static_cast<std::size_t>(idx)];
                    if (e >= 0 && static_cast<std::size_t>(e) < np_sz && prop_rel[static_cast<std::size_t>(e)]) {
                        new_adds_data.push_back(e);
                    }
                }
                if (new_adds_data.size() == adds_start) continue;

                const int new_rid = static_cast<int>(new_parent_op.size());
                new_parent_op.push_back(rop_parent_op_[ridx]);
                new_ce_idx.push_back(rop_ce_idx_[ridx]);
                new_is_axiom.push_back(rop_is_axiom_[ridx]);
                new_extra_cond.push_back(rop_extra_cond_[ridx]);
                new_extra_cond2.push_back(rop_extra_cond2_[ridx]);
                new_nr_scarcity.push_back(rop_nr_scarcity_[ridx]);
                if (rop_extra_cond_[ridx] >= 0) has_any_complex = true;

                const int pbeg = rop_pre_offsets_[ridx];
                const int pend = rop_pre_offsets_[ridx + 1];
                if (pend > pbeg) {
                    new_pre_data.insert(new_pre_data.end(),
                                        rop_pre_data_.begin() + pbeg,
                                        rop_pre_data_.begin() + pend);
                    for (int idx = pbeg; idx < pend; ++idx) {
                        const int p = rop_pre_data_[static_cast<std::size_t>(idx)];
                        if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                            ++prop_freq[static_cast<std::size_t>(p)];
                        }
                    }
                } else {
                    if (rop_extra_cond_[ridx] >= 0) {
                        zero_pre_complex_rops_.push_back(new_rid);
                    } else {
                        zero_pre_rops_.push_back(new_rid);
                    }
                }
                new_pre_offsets.push_back(static_cast<int>(new_pre_data.size()));
                new_adds_offsets.push_back(static_cast<int>(new_adds_data.size()));

                const int cbeg = rop_ce_nr_del_offsets_[ridx];
                const int cend = rop_ce_nr_del_offsets_[ridx + 1];
                if (cend > cbeg) {
                    new_ce_nr_data.insert(new_ce_nr_data.end(),
                                          rop_ce_nr_del_data_.begin() + cbeg,
                                          rop_ce_nr_del_data_.begin() + cend);
                }
                new_ce_nr_offsets.push_back(static_cast<int>(new_ce_nr_data.size()));
            }

            rop_parent_op_.swap(new_parent_op);
            rop_ce_idx_.swap(new_ce_idx);
            rop_is_axiom_.swap(new_is_axiom);
            rop_extra_cond_.swap(new_extra_cond);
            rop_extra_cond2_.swap(new_extra_cond2);
            rop_pre_offsets_.swap(new_pre_offsets);
            rop_pre_data_.swap(new_pre_data);
            rop_adds_offsets_.swap(new_adds_offsets);
            rop_adds_data_.swap(new_adds_data);
            rop_nr_scarcity_.swap(new_nr_scarcity);
            rop_ce_nr_del_offsets_.swap(new_ce_nr_offsets);
            rop_ce_nr_del_data_.swap(new_ce_nr_data);
            num_rops = static_cast<int>(rop_parent_op_.size());
        }
    }

    // Exact per-effect RPG dominance pruning:
    // Prune an add effect e of simple non-axiom rop r2 (pre = P2, |P2| <= 10) whenever there
    // exists a simple unconditional non-axiom rop r1 (pre = P1, |P1| <= max_dom_pre) adding e
    // with P1 subset-of P2, cost(o1) <= cost(o2), and rop_nr_scarcity[r1] <= rop_nr_scarcity[r2]
    // (breaking P1 == P2 ties by strict total order (cost, scarcity, -|adds|, rop_id), with
    // unconditional r1 strictly dominating CE r2). Preserves exact RPG reachability, exact h_add
    // proposition costs, exact layered RPG layers/tie-costs, and nr_pools_ dead-end detection.
    if (use_v23_rpg_dom && num_rops >= 10000 &&
        static_cast<std::int64_t>(num_rops) > 9LL * static_cast<std::int64_t>(num_props_)) {
        struct PreKey4 {
            std::array<int, 4> p{-1, -1, -1, -1};
            std::uint8_t len = 0;

            bool operator==(const PreKey4& o) const noexcept {
                return len == o.len && p[0] == o.p[0] && p[1] == o.p[1] &&
                       p[2] == o.p[2] && p[3] == o.p[3];
            }
        };
        auto hash_pre_key4 = [](const PreKey4& k) noexcept -> std::uint64_t {
            std::uint64_t h = splitmix64(k.len);
            for (std::uint8_t i = 0; i < k.len; ++i) {
                h = splitmix64(h ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.p[i])));
            }
            return h;
        };
        struct DomEntry {
            int eff = -1;
            int rop_id = -1;
            double op_cost = 1.0;
            std::uint16_t scarcity = 0;
            int orig_adds_len = 0;
        };

        std::size_t cnt_le3 = 0;
        std::size_t cnt_le4 = 0;
        std::size_t adds_le3 = 0;
        std::size_t adds_le4 = 0;
        for (int ri = 0; ri < num_rops; ++ri) {
            check_guard();
            const std::size_t ridx = static_cast<std::size_t>(ri);
            if (rop_is_axiom_[ridx] != 0 || rop_ce_idx_[ridx] != -1 ||
                rop_extra_cond_[ridx] != -1 || rop_extra_cond2_[ridx] != -1 ||
                rop_parent_op_[ridx] < 0) {
                continue;
            }
            const int plen = rop_pre_offsets_[ridx + 1] - rop_pre_offsets_[ridx];
            if (plen > 4) continue;
            const int alen = rop_adds_offsets_[ridx + 1] - rop_adds_offsets_[ridx];
            if (alen <= 0) continue;
            ++cnt_le4;
            adds_le4 += static_cast<std::size_t>(alen);
            if (plen <= 3) {
                ++cnt_le3;
                adds_le3 += static_cast<std::size_t>(alen);
            }
        }

        const int max_dom_pre =
            (cnt_le4 <= 200000ULL && adds_le4 <= 1000000ULL) ? 4
            : ((cnt_le3 <= 200000ULL && adds_le3 <= 1000000ULL) ? 3 : 2);

        if (cnt_le4 > 0) {
            const std::size_t est_groups = std::min<std::size_t>(
                (max_dom_pre == 4) ? cnt_le4 : cnt_le3, 262144ULL);
            std::size_t table_cap = 64;
            while (table_cap < est_groups * 2ULL && table_cap < (1ULL << 20)) {
                table_cap <<= 1;
            }
            std::vector<int> dom_table(table_cap, -1);
            std::size_t dom_mask = table_cap - 1;
            std::vector<PreKey4> group_keys;
            std::vector<std::uint64_t> group_hashes;
            std::vector<int> group_counts;
            group_keys.reserve(std::min<std::size_t>(est_groups, 262144ULL));
            group_hashes.reserve(std::min<std::size_t>(est_groups, 262144ULL));
            group_counts.reserve(std::min<std::size_t>(est_groups, 262144ULL));

            auto rehash_dom = [&](std::size_t new_cap) {
                std::vector<int> nt(new_cap, -1);
                const std::size_t nm = new_cap - 1;
                for (std::size_t gid = 0; gid < group_hashes.size(); ++gid) {
                    std::size_t slot = static_cast<std::size_t>(group_hashes[gid]) & nm;
                    while (nt[slot] >= 0) slot = (slot + 1) & nm;
                    nt[slot] = static_cast<int>(gid);
                }
                dom_table.swap(nt);
                dom_mask = nm;
            };

            auto get_or_add_group = [&](const PreKey4& k) -> int {
                if ((group_keys.size() + 1ULL) * 10ULL >= dom_table.size() * 7ULL) {
                    rehash_dom(dom_table.size() * 2ULL);
                }
                const std::uint64_t h = hash_pre_key4(k);
                std::size_t slot = static_cast<std::size_t>(h) & dom_mask;
                while (true) {
                    const int gid = dom_table[slot];
                    if (gid < 0) {
                        const int ngid = static_cast<int>(group_keys.size());
                        group_keys.push_back(k);
                        group_hashes.push_back(h);
                        group_counts.push_back(0);
                        dom_table[slot] = ngid;
                        return ngid;
                    }
                    if (group_hashes[static_cast<std::size_t>(gid)] == h &&
                        group_keys[static_cast<std::size_t>(gid)] == k) {
                        return gid;
                    }
                    slot = (slot + 1) & dom_mask;
                }
            };

            auto lookup_group = [&](const PreKey4& k) noexcept -> int {
                const std::uint64_t h = hash_pre_key4(k);
                std::size_t slot = static_cast<std::size_t>(h) & dom_mask;
                while (true) {
                    const int gid = dom_table[slot];
                    if (gid < 0) return -1;
                    if (group_hashes[static_cast<std::size_t>(gid)] == h &&
                        group_keys[static_cast<std::size_t>(gid)] == k) {
                        return gid;
                    }
                    slot = (slot + 1) & dom_mask;
                }
            };

            std::array<bool, 5> has_dom_size{false, false, false, false, false};
            std::vector<int> rop_dom_group(static_cast<std::size_t>(num_rops), -1);
            std::size_t total_dom_entries = 0;

            for (int ri = 0; ri < num_rops; ++ri) {
                check_guard();
                const std::size_t ridx = static_cast<std::size_t>(ri);
                if (rop_is_axiom_[ridx] != 0 || rop_ce_idx_[ridx] != -1 ||
                    rop_extra_cond_[ridx] != -1 || rop_extra_cond2_[ridx] != -1 ||
                    rop_parent_op_[ridx] < 0) {
                    continue;
                }
                const int pbeg = rop_pre_offsets_[ridx];
                const int pend = rop_pre_offsets_[ridx + 1];
                const int plen = pend - pbeg;
                if (plen > max_dom_pre) continue;
                const int alen = rop_adds_offsets_[ridx + 1] - rop_adds_offsets_[ridx];
                if (alen <= 0) continue;

                PreKey4 key;
                key.len = static_cast<std::uint8_t>(plen);
                for (int i = 0; i < plen; ++i) {
                    key.p[static_cast<std::size_t>(i)] =
                        rop_pre_data_[static_cast<std::size_t>(pbeg + i)];
                }
                const int gid = get_or_add_group(key);
                rop_dom_group[ridx] = gid;
                group_counts[static_cast<std::size_t>(gid)] += alen;
                total_dom_entries += static_cast<std::size_t>(alen);
                has_dom_size[static_cast<std::size_t>(plen)] = true;
            }

            const std::size_t num_groups = group_keys.size();
            if (num_groups > 0 && total_dom_entries > 0) {
                std::vector<int> group_offsets(num_groups + 1, 0);
                for (std::size_t g = 0; g < num_groups; ++g) {
                    group_offsets[g + 1] = group_offsets[g] + group_counts[g];
                }
                std::vector<DomEntry> group_entries(total_dom_entries);
                std::vector<int> write_pos = group_offsets;

                for (int ri = 0; ri < num_rops; ++ri) {
                    check_guard();
                    const std::size_t ridx = static_cast<std::size_t>(ri);
                    const int gid = rop_dom_group[ridx];
                    if (gid < 0) continue;
                    const int abeg = rop_adds_offsets_[ridx];
                    const int aend = rop_adds_offsets_[ridx + 1];
                    const int alen = aend - abeg;
                    const double oc =
                        task_.operators[static_cast<std::size_t>(rop_parent_op_[ridx])].cost;
                    const std::uint16_t sc = rop_nr_scarcity_[ridx];
                    int& wp = write_pos[static_cast<std::size_t>(gid)];
                    for (int idx = abeg; idx < aend; ++idx) {
                        group_entries[static_cast<std::size_t>(wp++)] =
                            DomEntry{rop_adds_data_[static_cast<std::size_t>(idx)], ri, oc, sc, alen};
                    }
                }
                std::vector<int>().swap(write_pos);
                std::vector<int>().swap(group_counts);

                // Sort each group by (eff, op_cost, scarcity, -orig_adds_len, rop_id) and
                // keep only the exact Pareto frontier of (op_cost, scarcity) per (group, eff).
                std::vector<int> group_end(num_groups, 0);
                for (std::size_t g = 0; g < num_groups; ++g) {
                    const int beg = group_offsets[g];
                    const int end = group_offsets[g + 1];
                    if (end - beg <= 1) {
                        group_end[g] = end;
                        continue;
                    }
                    std::sort(group_entries.begin() + beg, group_entries.begin() + end,
                              [](const DomEntry& a, const DomEntry& b) noexcept {
                                  if (a.eff != b.eff) return a.eff < b.eff;
                                  if (a.op_cost != b.op_cost) return a.op_cost < b.op_cost;
                                  if (a.scarcity != b.scarcity) return a.scarcity < b.scarcity;
                                  if (a.orig_adds_len != b.orig_adds_len) {
                                      return a.orig_adds_len > b.orig_adds_len;
                                  }
                                  return a.rop_id < b.rop_id;
                              });
                    int wr = beg;
                    int idx = beg;
                    while (idx < end) {
                        const int cur_eff = group_entries[static_cast<std::size_t>(idx)].eff;
                        std::uint16_t min_sc =
                            group_entries[static_cast<std::size_t>(idx)].scarcity;
                        group_entries[static_cast<std::size_t>(wr++)] =
                            group_entries[static_cast<std::size_t>(idx++)];
                        while (idx < end &&
                               group_entries[static_cast<std::size_t>(idx)].eff == cur_eff) {
                            const auto& cand = group_entries[static_cast<std::size_t>(idx)];
                            if (cand.scarcity < min_sc) {
                                min_sc = cand.scarcity;
                                group_entries[static_cast<std::size_t>(wr++)] = cand;
                            }
                            ++idx;
                        }
                    }
                    group_end[g] = wr;
                }

                std::vector<std::uint8_t> add_pruned(rop_adds_data_.size(), 0);
                bool any_pruned = false;

                for (int ri = 0; ri < num_rops; ++ri) {
                    check_guard();
                    const std::size_t ridx = static_cast<std::size_t>(ri);
                    if (rop_is_axiom_[ridx] != 0 || rop_extra_cond_[ridx] != -1 ||
                        rop_extra_cond2_[ridx] != -1 || rop_parent_op_[ridx] < 0) {
                        continue;
                    }
                    const int pbeg = rop_pre_offsets_[ridx];
                    const int pend = rop_pre_offsets_[ridx + 1];
                    const int plen = pend - pbeg;
                    if (plen > 10) continue;
                    const int abeg = rop_adds_offsets_[ridx];
                    const int aend = rop_adds_offsets_[ridx + 1];
                    const int adds_len = aend - abeg;
                    if (adds_len <= 0) continue;

                    const bool is_ce2 = (rop_ce_idx_[ridx] >= 0);
                    const double c2 =
                        task_.operators[static_cast<std::size_t>(rop_parent_op_[ridx])].cost;
                    const std::uint16_t sc2 = rop_nr_scarcity_[ridx];
                    const int* pre_ptr = rop_pre_data_.data() + pbeg;
                    const int* adds_ptr = rop_adds_data_.data() + abeg;
                    int rem_adds = adds_len;

                    auto entry_dominates = [&](const DomEntry& d, bool is_same_pre) noexcept -> bool {
                        if (d.op_cost > c2 || d.scarcity > sc2) return false;
                        if (!is_same_pre) return true;
                        if (is_ce2) return true;
                        if (d.rop_id == ri) return false;
                        if (d.op_cost < c2) return true;
                        if (d.scarcity < sc2) return true;
                        if (d.orig_adds_len != adds_len) return d.orig_adds_len > adds_len;
                        return d.rop_id < ri;
                    };

                    auto check_group = [&](int gid, bool is_same_pre) {
                        const int gbeg = group_offsets[static_cast<std::size_t>(gid)];
                        const int gend = group_end[static_cast<std::size_t>(gid)];
                        const int glen = gend - gbeg;
                        if (glen <= 0 || rem_adds <= 0) return;

                        int gi = gbeg;
                        const bool use_bsearch = (glen > 4 * rem_adds);
                        for (int ai = 0; ai < adds_len && rem_adds > 0; ++ai) {
                            if (add_pruned[static_cast<std::size_t>(abeg + ai)]) continue;
                            const int e = adds_ptr[ai];
                            if (use_bsearch) {
                                auto it = std::lower_bound(
                                    group_entries.begin() + gi,
                                    group_entries.begin() + gend,
                                    e,
                                    [](const DomEntry& d, int target) noexcept {
                                        return d.eff < target;
                                    });
                                gi = static_cast<int>(it - group_entries.begin());
                            } else {
                                while (gi < gend &&
                                       group_entries[static_cast<std::size_t>(gi)].eff < e) {
                                    ++gi;
                                }
                            }
                            int gj = gi;
                            while (gj < gend &&
                                   group_entries[static_cast<std::size_t>(gj)].eff == e) {
                                if (entry_dominates(group_entries[static_cast<std::size_t>(gj)],
                                                    is_same_pre)) {
                                    add_pruned[static_cast<std::size_t>(abeg + ai)] = 1;
                                    --rem_adds;
                                    break;
                                }
                                ++gj;
                            }
                        }
                    };

                    constexpr int kMaxSubsets = 64;
                    int subsets_checked = 0;
                    PreKey4 skey;

                    if (plen >= 1 && has_dom_size[0] && rem_adds > 0 && subsets_checked < kMaxSubsets) {
                        skey.len = 0;
                        skey.p = {-1, -1, -1, -1};
                        const int gid = lookup_group(skey);
                        ++subsets_checked;
                        if (gid >= 0) check_group(gid, false);
                    }
                    if (plen >= 2 && max_dom_pre >= 1 && has_dom_size[1] && rem_adds > 0 &&
                        subsets_checked < kMaxSubsets) {
                        skey.len = 1;
                        skey.p[1] = skey.p[2] = skey.p[3] = -1;
                        for (int i0 = 0; i0 < plen && rem_adds > 0 && subsets_checked < kMaxSubsets; ++i0) {
                            skey.p[0] = pre_ptr[i0];
                            const int gid = lookup_group(skey);
                            ++subsets_checked;
                            if (gid >= 0) check_group(gid, false);
                        }
                    }
                    if (plen >= 3 && max_dom_pre >= 2 && has_dom_size[2] && rem_adds > 0 &&
                        subsets_checked < kMaxSubsets) {
                        skey.len = 2;
                        skey.p[2] = skey.p[3] = -1;
                        for (int i0 = 0; i0 < plen - 1 && rem_adds > 0 && subsets_checked < kMaxSubsets; ++i0) {
                            skey.p[0] = pre_ptr[i0];
                            for (int i1 = i0 + 1; i1 < plen && rem_adds > 0 && subsets_checked < kMaxSubsets; ++i1) {
                                skey.p[1] = pre_ptr[i1];
                                const int gid = lookup_group(skey);
                                ++subsets_checked;
                                if (gid >= 0) check_group(gid, false);
                            }
                        }
                    }
                    if (plen >= 4 && max_dom_pre >= 3 && has_dom_size[3] && rem_adds > 0 &&
                        subsets_checked < kMaxSubsets) {
                        skey.len = 3;
                        skey.p[3] = -1;
                        for (int i0 = 0; i0 < plen - 2 && rem_adds > 0 && subsets_checked < kMaxSubsets; ++i0) {
                            skey.p[0] = pre_ptr[i0];
                            for (int i1 = i0 + 1; i1 < plen - 1 && rem_adds > 0 && subsets_checked < kMaxSubsets; ++i1) {
                                skey.p[1] = pre_ptr[i1];
                                for (int i2 = i1 + 1; i2 < plen && rem_adds > 0 && subsets_checked < kMaxSubsets; ++i2) {
                                    skey.p[2] = pre_ptr[i2];
                                    const int gid = lookup_group(skey);
                                    ++subsets_checked;
                                    if (gid >= 0) check_group(gid, false);
                                }
                            }
                        }
                    }
                    if (plen >= 5 && max_dom_pre >= 4 && has_dom_size[4] && rem_adds > 0 &&
                        subsets_checked < kMaxSubsets) {
                        skey.len = 4;
                        for (int i0 = 0; i0 < plen - 3 && rem_adds > 0 && subsets_checked < kMaxSubsets; ++i0) {
                            skey.p[0] = pre_ptr[i0];
                            for (int i1 = i0 + 1; i1 < plen - 2 && rem_adds > 0 && subsets_checked < kMaxSubsets; ++i1) {
                                skey.p[1] = pre_ptr[i1];
                                for (int i2 = i1 + 1; i2 < plen - 1 && rem_adds > 0 && subsets_checked < kMaxSubsets; ++i2) {
                                    skey.p[2] = pre_ptr[i2];
                                    for (int i3 = i2 + 1; i3 < plen && rem_adds > 0 && subsets_checked < kMaxSubsets; ++i3) {
                                        skey.p[3] = pre_ptr[i3];
                                        const int gid = lookup_group(skey);
                                        ++subsets_checked;
                                        if (gid >= 0) check_group(gid, false);
                                    }
                                }
                            }
                        }
                    }

                    // Same-precondition dominance (P1 == P2)
                    if (rem_adds > 0 && plen <= max_dom_pre &&
                        has_dom_size[static_cast<std::size_t>(plen)]) {
                        int same_gid = rop_dom_group[ridx];
                        if (same_gid < 0) {
                            skey.len = static_cast<std::uint8_t>(plen);
                            skey.p = {-1, -1, -1, -1};
                            for (int i = 0; i < plen; ++i) {
                                skey.p[static_cast<std::size_t>(i)] = pre_ptr[i];
                            }
                            same_gid = lookup_group(skey);
                        }
                        if (same_gid >= 0) {
                            check_group(same_gid, true);
                        }
                    }

                    if (rem_adds > 0 && rem_adds < adds_len) {
                        // Whole-rop dominance: preserve all add effects on surviving multi-add
                        // rops so h_FF relaxed plan extraction keeps multi-effect sharing.
                        for (int ai = 0; ai < adds_len; ++ai) {
                            add_pruned[static_cast<std::size_t>(abeg + ai)] = 0;
                        }
                    } else if (rem_adds == 0) {
                        any_pruned = true;
                    }
                }

                if (any_pruned) {
                    std::vector<int> new_parent_op;
                    std::vector<int> new_ce_idx;
                    std::vector<std::uint8_t> new_is_axiom;
                    std::vector<int> new_extra_cond;
                    std::vector<int> new_extra_cond2;
                    std::vector<int> new_pre_offsets;
                    std::vector<int> new_pre_data;
                    std::vector<int> new_adds_offsets;
                    std::vector<int> new_adds_data;
                    std::vector<std::uint16_t> new_nr_scarcity;
                    std::vector<int> new_ce_nr_offsets;
                    std::vector<int> new_ce_nr_data;

                    new_pre_offsets.push_back(0);
                    new_adds_offsets.push_back(0);
                    new_ce_nr_offsets.push_back(0);
                    zero_pre_rops_.clear();
                    zero_pre_complex_rops_.clear();
                    std::fill(prop_freq.begin(), prop_freq.end(), 0);

                    for (int ri = 0; ri < num_rops; ++ri) {
                        check_guard();
                        const std::size_t ridx = static_cast<std::size_t>(ri);
                        const int abeg = rop_adds_offsets_[ridx];
                        const int aend = rop_adds_offsets_[ridx + 1];
                        const std::size_t adds_start = new_adds_data.size();
                        for (int idx = abeg; idx < aend; ++idx) {
                            if (!add_pruned[static_cast<std::size_t>(idx)]) {
                                new_adds_data.push_back(
                                    rop_adds_data_[static_cast<std::size_t>(idx)]);
                            }
                        }
                        if (new_adds_data.size() == adds_start) {
                            continue; // all add effects dominated -> drop rop completely
                        }

                        const int new_rid = static_cast<int>(new_parent_op.size());
                        new_parent_op.push_back(rop_parent_op_[ridx]);
                        new_ce_idx.push_back(rop_ce_idx_[ridx]);
                        new_is_axiom.push_back(rop_is_axiom_[ridx]);
                        new_extra_cond.push_back(rop_extra_cond_[ridx]);
                        new_extra_cond2.push_back(rop_extra_cond2_[ridx]);
                        new_nr_scarcity.push_back(rop_nr_scarcity_[ridx]);

                        const int pbeg = rop_pre_offsets_[ridx];
                        const int pend = rop_pre_offsets_[ridx + 1];
                        if (pend > pbeg) {
                            new_pre_data.insert(new_pre_data.end(),
                                                rop_pre_data_.begin() + pbeg,
                                                rop_pre_data_.begin() + pend);
                            for (int idx = pbeg; idx < pend; ++idx) {
                                const int p = rop_pre_data_[static_cast<std::size_t>(idx)];
                                if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                                    ++prop_freq[static_cast<std::size_t>(p)];
                                }
                            }
                        } else {
                            if (rop_extra_cond_[ridx] >= 0) {
                                zero_pre_complex_rops_.push_back(new_rid);
                            } else {
                                zero_pre_rops_.push_back(new_rid);
                            }
                        }
                        new_pre_offsets.push_back(static_cast<int>(new_pre_data.size()));
                        new_adds_offsets.push_back(static_cast<int>(new_adds_data.size()));

                        const int cbeg = rop_ce_nr_del_offsets_[ridx];
                        const int cend = rop_ce_nr_del_offsets_[ridx + 1];
                        if (cend > cbeg) {
                            new_ce_nr_data.insert(new_ce_nr_data.end(),
                                                  rop_ce_nr_del_data_.begin() + cbeg,
                                                  rop_ce_nr_del_data_.begin() + cend);
                        }
                        new_ce_nr_offsets.push_back(static_cast<int>(new_ce_nr_data.size()));
                    }

                    rop_parent_op_.swap(new_parent_op);
                    rop_ce_idx_.swap(new_ce_idx);
                    rop_is_axiom_.swap(new_is_axiom);
                    rop_extra_cond_.swap(new_extra_cond);
                    rop_extra_cond2_.swap(new_extra_cond2);
                    rop_pre_offsets_.swap(new_pre_offsets);
                    rop_pre_data_.swap(new_pre_data);
                    rop_adds_offsets_.swap(new_adds_offsets);
                    rop_adds_data_.swap(new_adds_data);
                    rop_nr_scarcity_.swap(new_nr_scarcity);
                    rop_ce_nr_del_offsets_.swap(new_ce_nr_offsets);
                    rop_ce_nr_del_data_.swap(new_ce_nr_data);
                    num_rops = static_cast<int>(rop_parent_op_.size());
                }
            }
        }
    }

    // High-arity exact whole-rop RPG dominance pruning (|P1| <= 8) for high ops-to-facts ratio
    // tasks (num_rops / max(1, num_props) > 15) under a strict 0.25s wall-clock cap.
    // Prunes simple non-axiom rop r2 iff an unconditional simple non-axiom rop r1 (|P1| <= 8)
    // satisfies P1 subset-of P2, A2 subset-of A1, cost(o1) <= cost(o2), scarcity(r1) <= scarcity(r2)
    // with strict anti-symmetric ordering (|P|, -|A|, cost, scarcity, is_ce, rop_id).
    if (use_v23_rpg_dom && num_rops >= 10000 &&
        static_cast<std::int64_t>(num_rops) >
            15LL * static_cast<std::int64_t>(std::max(1, num_props_))) {
        const auto dom8_t0 = std::chrono::steady_clock::now();
        bool dom8_timed_out = false;
        auto check_dom8_time = [&]() -> bool {
            if (dom8_timed_out) return true;
            check_guard();
            if (std::chrono::duration<double>(std::chrono::steady_clock::now() - dom8_t0).count() >=
                0.25) {
                dom8_timed_out = true;
            }
            return dom8_timed_out;
        };

        auto bloom_mask = [](const int* ptr, int len) noexcept -> std::uint64_t {
            std::uint64_t m = 0ULL;
            for (int i = 0; i < len; ++i) {
                const std::uint64_t h =
                    splitmix64(static_cast<std::uint64_t>(static_cast<std::uint32_t>(ptr[i])));
                m |= (1ULL << (h & 63ULL)) | (1ULL << ((h >> 6) & 63ULL));
            }
            return m;
        };

        const std::size_t nr_cur = static_cast<std::size_t>(num_rops);
        std::vector<std::uint64_t> pre_sig(nr_cur, 0ULL);
        std::vector<std::uint64_t> add_sig(nr_cur, 0ULL);
        std::vector<std::uint8_t> rop_pruned8(nr_cur, 0);
        bool any_pruned8 = false;

        std::size_t dom8_cands = 0;
        for (int ri = 0; ri < num_rops; ++ri) {
            if ((ri & 1023) == 0 && check_dom8_time()) break;
            const std::size_t ridx = static_cast<std::size_t>(ri);
            if (rop_is_axiom_[ridx] != 0 || rop_extra_cond_[ridx] != -1 ||
                rop_extra_cond2_[ridx] != -1 || rop_parent_op_[ridx] < 0) {
                continue;
            }
            const int pbeg = rop_pre_offsets_[ridx];
            const int pend = rop_pre_offsets_[ridx + 1];
            const int abeg = rop_adds_offsets_[ridx];
            const int aend = rop_adds_offsets_[ridx + 1];
            if (aend <= abeg) continue;
            pre_sig[ridx] = bloom_mask(rop_pre_data_.data() + pbeg, pend - pbeg);
            add_sig[ridx] = bloom_mask(rop_adds_data_.data() + abeg, aend - abeg);
            if (rop_ce_idx_[ridx] == -1 && (pend - pbeg) <= 8) {
                ++dom8_cands;
            }
        }

        // Sub-pass 1: Exact same-precondition (P1 == P2, |P| <= 8) whole-rop dominance.
        if (!dom8_timed_out && dom8_cands > 0) {
            struct PreKey8 {
                std::array<int, 8> p{-1, -1, -1, -1, -1, -1, -1, -1};
                std::uint8_t len = 0;
                bool operator==(const PreKey8& o) const noexcept {
                    if (len != o.len) return false;
                    for (std::uint8_t i = 0; i < len; ++i) {
                        if (p[i] != o.p[i]) return false;
                    }
                    return true;
                }
            };
            auto hash_pk8 = [](const PreKey8& k) noexcept -> std::uint64_t {
                std::uint64_t h = splitmix64(k.len);
                for (std::uint8_t i = 0; i < k.len; ++i) {
                    h = splitmix64(h ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.p[i])));
                }
                return h;
            };

            std::size_t tcap = 64;
            while (tcap < std::min<std::size_t>(nr_cur, 262144ULL) * 2ULL && tcap < (1ULL << 20)) {
                tcap <<= 1;
            }
            std::vector<int> htab(tcap, -1);
            std::size_t hmask = tcap - 1;
            std::vector<PreKey8> gkeys;
            std::vector<std::uint64_t> ghashes;
            std::vector<int> gcnts;
            std::vector<int> rop_sgid(nr_cur, -1);

            auto rehash8 = [&](std::size_t ncap) {
                std::vector<int> nt(ncap, -1);
                const std::size_t nm = ncap - 1;
                for (std::size_t g = 0; g < ghashes.size(); ++g) {
                    std::size_t s = static_cast<std::size_t>(ghashes[g]) & nm;
                    while (nt[s] >= 0) s = (s + 1) & nm;
                    nt[s] = static_cast<int>(g);
                }
                htab.swap(nt);
                hmask = nm;
            };
            auto get_or_add8 = [&](const PreKey8& k) -> int {
                if ((gkeys.size() + 1ULL) * 10ULL >= htab.size() * 7ULL) {
                    rehash8(htab.size() * 2ULL);
                }
                const std::uint64_t h = hash_pk8(k);
                std::size_t s = static_cast<std::size_t>(h) & hmask;
                while (true) {
                    const int g = htab[s];
                    if (g < 0) {
                        const int ng = static_cast<int>(gkeys.size());
                        gkeys.push_back(k);
                        ghashes.push_back(h);
                        gcnts.push_back(0);
                        htab[s] = ng;
                        return ng;
                    }
                    if (ghashes[static_cast<std::size_t>(g)] == h &&
                        gkeys[static_cast<std::size_t>(g)] == k) {
                        return g;
                    }
                    s = (s + 1) & hmask;
                }
            };

            std::size_t total_sp = 0;
            for (int ri = 0; ri < num_rops; ++ri) {
                if ((ri & 1023) == 0 && check_dom8_time()) break;
                const std::size_t ridx = static_cast<std::size_t>(ri);
                if (rop_is_axiom_[ridx] != 0 || rop_extra_cond_[ridx] != -1 ||
                    rop_extra_cond2_[ridx] != -1 || rop_parent_op_[ridx] < 0) {
                    continue;
                }
                const int pbeg = rop_pre_offsets_[ridx];
                const int pend = rop_pre_offsets_[ridx + 1];
                const int plen = pend - pbeg;
                if (plen > 8) continue;
                if (rop_adds_offsets_[ridx + 1] <= rop_adds_offsets_[ridx]) continue;

                PreKey8 k;
                k.len = static_cast<std::uint8_t>(plen);
                for (int i = 0; i < plen; ++i) {
                    k.p[static_cast<std::size_t>(i)] =
                        rop_pre_data_[static_cast<std::size_t>(pbeg + i)];
                }
                const int g = get_or_add8(k);
                rop_sgid[ridx] = g;
                ++gcnts[static_cast<std::size_t>(g)];
                ++total_sp;
            }

            if (!dom8_timed_out && !gcnts.empty()) {
                const std::size_t ng = gcnts.size();
                std::vector<int> goff(ng + 1ULL, 0);
                for (std::size_t g = 0; g < ng; ++g) goff[g + 1ULL] = goff[g] + gcnts[g];
                std::vector<int> gdat(total_sp);
                std::vector<int> wpos = goff;
                for (int ri = 0; ri < num_rops; ++ri) {
                    const int g = rop_sgid[static_cast<std::size_t>(ri)];
                    if (g >= 0) {
                        gdat[static_cast<std::size_t>(wpos[static_cast<std::size_t>(g)]++)] = ri;
                    }
                }
                std::vector<int> surv;
                for (std::size_t g = 0; g < ng; ++g) {
                    if ((g & 255ULL) == 0ULL && check_dom8_time()) break;
                    const int beg = goff[g];
                    const int end = goff[g + 1ULL];
                    if (end - beg <= 1) continue;
                    std::sort(gdat.begin() + beg, gdat.begin() + end,
                              [&](int a, int b) noexcept {
                                  const std::size_t ua = static_cast<std::size_t>(a);
                                  const std::size_t ub = static_cast<std::size_t>(b);
                                  const int aa = rop_adds_offsets_[ua + 1] - rop_adds_offsets_[ua];
                                  const int ab = rop_adds_offsets_[ub + 1] - rop_adds_offsets_[ub];
                                  if (aa != ab) return aa > ab;
                                  const double ca = task_.operators[static_cast<std::size_t>(rop_parent_op_[ua])].cost;
                                  const double cb = task_.operators[static_cast<std::size_t>(rop_parent_op_[ub])].cost;
                                  if (ca != cb) return ca < cb;
                                  if (rop_nr_scarcity_[ua] != rop_nr_scarcity_[ub]) {
                                      return rop_nr_scarcity_[ua] < rop_nr_scarcity_[ub];
                                  }
                                  const int cea = (rop_ce_idx_[ua] >= 0) ? 1 : 0;
                                  const int ceb = (rop_ce_idx_[ub] >= 0) ? 1 : 0;
                                  if (cea != ceb) return cea < ceb;
                                  return a < b;
                              });
                    surv.clear();
                    for (int idx = beg; idx < end; ++idx) {
                        const int r2 = gdat[static_cast<std::size_t>(idx)];
                        const std::size_t u2 = static_cast<std::size_t>(r2);
                        const int a2b = rop_adds_offsets_[u2];
                        const int a2e = rop_adds_offsets_[u2 + 1];
                        const int a2l = a2e - a2b;
                        const double c2 = task_.operators[static_cast<std::size_t>(rop_parent_op_[u2])].cost;
                        const std::uint16_t sc2 = rop_nr_scarcity_[u2];
                        const std::uint64_t as2 = add_sig[u2];
                        bool dom = false;
                        const std::size_t lim = std::min<std::size_t>(surv.size(), 64ULL);
                        for (std::size_t si = 0; si < lim; ++si) {
                            const int r1 = surv[si];
                            const std::size_t u1 = static_cast<std::size_t>(r1);
                            const int a1b = rop_adds_offsets_[u1];
                            const int a1e = rop_adds_offsets_[u1 + 1];
                            if (a1e - a1b < a2l) continue;
                            if (task_.operators[static_cast<std::size_t>(rop_parent_op_[u1])].cost > c2 ||
                                rop_nr_scarcity_[u1] > sc2) {
                                continue;
                            }
                            if ((as2 & ~add_sig[u1]) != 0ULL) continue;
                            if (std::includes(rop_adds_data_.begin() + a1b,
                                              rop_adds_data_.begin() + a1e,
                                              rop_adds_data_.begin() + a2b,
                                              rop_adds_data_.begin() + a2e)) {
                                dom = true;
                                break;
                            }
                        }
                        if (dom) {
                            rop_pruned8[u2] = 1;
                            any_pruned8 = true;
                        } else if (rop_ce_idx_[u2] == -1) {
                            surv.push_back(r2);
                        }
                    }
                }
            }
        }

        // Sub-pass 2: Proper-subset (P1 subset-of P2, |P1| <= 8, |P2| <= 24) via rarest-add CSR.
        if (!dom8_timed_out && dom8_cands > 0) {
            std::vector<int> dba_off(np_sz + 1ULL, 0);
            for (int ri = 0; ri < num_rops; ++ri) {
                const std::size_t ridx = static_cast<std::size_t>(ri);
                if (rop_pruned8[ridx] || rop_is_axiom_[ridx] != 0 || rop_ce_idx_[ridx] != -1 ||
                    rop_extra_cond_[ridx] != -1 || rop_extra_cond2_[ridx] != -1 ||
                    rop_parent_op_[ridx] < 0) {
                    continue;
                }
                const int plen = rop_pre_offsets_[ridx + 1] - rop_pre_offsets_[ridx];
                if (plen > 8) continue;
                const int abeg = rop_adds_offsets_[ridx];
                const int aend = rop_adds_offsets_[ridx + 1];
                for (int idx = abeg; idx < aend; ++idx) {
                    const int p = rop_adds_data_[static_cast<std::size_t>(idx)];
                    if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                        ++dba_off[static_cast<std::size_t>(p) + 1ULL];
                    }
                }
            }
            for (std::size_t p = 1; p <= np_sz; ++p) dba_off[p] += dba_off[p - 1];
            std::vector<int> dba_dat(static_cast<std::size_t>(dba_off[np_sz]));
            if (!dba_dat.empty()) {
                std::vector<int> wpos = dba_off;
                for (int ri = 0; ri < num_rops; ++ri) {
                    const std::size_t ridx = static_cast<std::size_t>(ri);
                    if (rop_pruned8[ridx] || rop_is_axiom_[ridx] != 0 || rop_ce_idx_[ridx] != -1 ||
                        rop_extra_cond_[ridx] != -1 || rop_extra_cond2_[ridx] != -1 ||
                        rop_parent_op_[ridx] < 0) {
                        continue;
                    }
                    const int plen = rop_pre_offsets_[ridx + 1] - rop_pre_offsets_[ridx];
                    if (plen > 8) continue;
                    const int abeg = rop_adds_offsets_[ridx];
                    const int aend = rop_adds_offsets_[ridx + 1];
                    for (int idx = abeg; idx < aend; ++idx) {
                        const int p = rop_adds_data_[static_cast<std::size_t>(idx)];
                        if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                            dba_dat[static_cast<std::size_t>(wpos[static_cast<std::size_t>(p)]++)] = ri;
                        }
                    }
                }

                for (std::size_t p = 0; p < np_sz; ++p) {
                    if ((p & 255ULL) == 0ULL && check_dom8_time()) break;
                    const int beg = dba_off[p];
                    const int end = dba_off[p + 1ULL];
                    if (end - beg <= 1) continue;
                    std::sort(dba_dat.begin() + beg, dba_dat.begin() + end,
                              [&](int a, int b) noexcept {
                                  const std::size_t ua = static_cast<std::size_t>(a);
                                  const std::size_t ub = static_cast<std::size_t>(b);
                                  const int pa = rop_pre_offsets_[ua + 1] - rop_pre_offsets_[ua];
                                  const int pb = rop_pre_offsets_[ub + 1] - rop_pre_offsets_[ub];
                                  if (pa != pb) return pa < pb;
                                  const int aa = rop_adds_offsets_[ua + 1] - rop_adds_offsets_[ua];
                                  const int ab = rop_adds_offsets_[ub + 1] - rop_adds_offsets_[ub];
                                  if (aa != ab) return aa > ab;
                                  const double ca = task_.operators[static_cast<std::size_t>(rop_parent_op_[ua])].cost;
                                  const double cb = task_.operators[static_cast<std::size_t>(rop_parent_op_[ub])].cost;
                                  if (ca != cb) return ca < cb;
                                  if (rop_nr_scarcity_[ua] != rop_nr_scarcity_[ub]) {
                                      return rop_nr_scarcity_[ua] < rop_nr_scarcity_[ub];
                                  }
                                  return a < b;
                              });
                }

                for (int r2 = 0; r2 < num_rops && !dom8_timed_out; ++r2) {
                    if ((r2 & 255) == 0 && check_dom8_time()) break;
                    const std::size_t u2 = static_cast<std::size_t>(r2);
                    if (rop_pruned8[u2] || rop_is_axiom_[u2] != 0 || rop_extra_cond_[u2] != -1 ||
                        rop_extra_cond2_[u2] != -1 || rop_parent_op_[u2] < 0) {
                        continue;
                    }
                    const int p2b = rop_pre_offsets_[u2];
                    const int p2e = rop_pre_offsets_[u2 + 1];
                    const int p2l = p2e - p2b;
                    if (p2l <= 0 || p2l > 24) continue;
                    const int a2b = rop_adds_offsets_[u2];
                    const int a2e = rop_adds_offsets_[u2 + 1];
                    const int a2l = a2e - a2b;
                    if (a2l <= 0) continue;

                    int best_e = -1;
                    int best_bsz = std::numeric_limits<int>::max();
                    for (int idx = a2b; idx < a2e; ++idx) {
                        const int e = rop_adds_data_[static_cast<std::size_t>(idx)];
                        if (e < 0 || static_cast<std::size_t>(e) >= np_sz) {
                            best_bsz = 0;
                            break;
                        }
                        const int bsz = dba_off[static_cast<std::size_t>(e) + 1ULL] -
                                        dba_off[static_cast<std::size_t>(e)];
                        if (bsz < best_bsz) {
                            best_bsz = bsz;
                            best_e = e;
                            if (bsz == 0) break;
                        }
                    }
                    if (best_e < 0 || best_bsz <= 0) continue;

                    const double c2 = task_.operators[static_cast<std::size_t>(rop_parent_op_[u2])].cost;
                    const std::uint16_t sc2 = rop_nr_scarcity_[u2];
                    const std::uint64_t ps2 = pre_sig[u2];
                    const std::uint64_t as2 = add_sig[u2];

                    const int dbeg = dba_off[static_cast<std::size_t>(best_e)];
                    const int dend = std::min(dba_off[static_cast<std::size_t>(best_e) + 1ULL],
                                              dbeg + 512);
                    for (int di = dbeg; di < dend; ++di) {
                        const int r1 = dba_dat[static_cast<std::size_t>(di)];
                        const std::size_t u1 = static_cast<std::size_t>(r1);
                        const int p1b = rop_pre_offsets_[u1];
                        const int p1e = rop_pre_offsets_[u1 + 1];
                        const int p1l = p1e - p1b;
                        if (p1l >= p2l) break; // Bucket sorted ascending by plen1.
                        const int a1b = rop_adds_offsets_[u1];
                        const int a1e = rop_adds_offsets_[u1 + 1];
                        if (a1e - a1b < a2l) continue;
                        if (task_.operators[static_cast<std::size_t>(rop_parent_op_[u1])].cost > c2 ||
                            rop_nr_scarcity_[u1] > sc2) {
                            continue;
                        }
                        if ((pre_sig[u1] & ~ps2) != 0ULL) continue;
                        if ((as2 & ~add_sig[u1]) != 0ULL) continue;
                        if (std::includes(rop_pre_data_.begin() + p2b,
                                          rop_pre_data_.begin() + p2e,
                                          rop_pre_data_.begin() + p1b,
                                          rop_pre_data_.begin() + p1e) &&
                            std::includes(rop_adds_data_.begin() + a1b,
                                          rop_adds_data_.begin() + a1e,
                                          rop_adds_data_.begin() + a2b,
                                          rop_adds_data_.begin() + a2e)) {
                            rop_pruned8[u2] = 1;
                            any_pruned8 = true;
                            break;
                        }
                    }
                }
            }
        }

        if (any_pruned8) {
            std::vector<int> new_parent_op;
            std::vector<int> new_ce_idx;
            std::vector<std::uint8_t> new_is_axiom;
            std::vector<int> new_extra_cond;
            std::vector<int> new_extra_cond2;
            std::vector<int> new_pre_offsets;
            std::vector<int> new_pre_data;
            std::vector<int> new_adds_offsets;
            std::vector<int> new_adds_data;
            std::vector<std::uint16_t> new_nr_scarcity;
            std::vector<int> new_ce_nr_offsets;
            std::vector<int> new_ce_nr_data;

            new_pre_offsets.push_back(0);
            new_adds_offsets.push_back(0);
            new_ce_nr_offsets.push_back(0);
            zero_pre_rops_.clear();
            zero_pre_complex_rops_.clear();
            std::fill(prop_freq.begin(), prop_freq.end(), 0);

            for (int ri = 0; ri < num_rops; ++ri) {
                check_guard();
                const std::size_t ridx = static_cast<std::size_t>(ri);
                if (rop_pruned8[ridx]) continue;

                const int new_rid = static_cast<int>(new_parent_op.size());
                new_parent_op.push_back(rop_parent_op_[ridx]);
                new_ce_idx.push_back(rop_ce_idx_[ridx]);
                new_is_axiom.push_back(rop_is_axiom_[ridx]);
                new_extra_cond.push_back(rop_extra_cond_[ridx]);
                new_extra_cond2.push_back(rop_extra_cond2_[ridx]);
                new_nr_scarcity.push_back(rop_nr_scarcity_[ridx]);

                const int abeg = rop_adds_offsets_[ridx];
                const int aend = rop_adds_offsets_[ridx + 1];
                new_adds_data.insert(new_adds_data.end(),
                                     rop_adds_data_.begin() + abeg,
                                     rop_adds_data_.begin() + aend);
                new_adds_offsets.push_back(static_cast<int>(new_adds_data.size()));

                const int pbeg = rop_pre_offsets_[ridx];
                const int pend = rop_pre_offsets_[ridx + 1];
                if (pend > pbeg) {
                    new_pre_data.insert(new_pre_data.end(),
                                        rop_pre_data_.begin() + pbeg,
                                        rop_pre_data_.begin() + pend);
                    for (int idx = pbeg; idx < pend; ++idx) {
                        const int p = rop_pre_data_[static_cast<std::size_t>(idx)];
                        if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                            ++prop_freq[static_cast<std::size_t>(p)];
                        }
                    }
                } else {
                    if (rop_extra_cond_[ridx] >= 0) {
                        zero_pre_complex_rops_.push_back(new_rid);
                    } else {
                        zero_pre_rops_.push_back(new_rid);
                    }
                }
                new_pre_offsets.push_back(static_cast<int>(new_pre_data.size()));

                const int cbeg = rop_ce_nr_del_offsets_[ridx];
                const int cend = rop_ce_nr_del_offsets_[ridx + 1];
                if (cend > cbeg) {
                    new_ce_nr_data.insert(new_ce_nr_data.end(),
                                          rop_ce_nr_del_data_.begin() + cbeg,
                                          rop_ce_nr_del_data_.begin() + cend);
                }
                new_ce_nr_offsets.push_back(static_cast<int>(new_ce_nr_data.size()));
            }

            rop_parent_op_.swap(new_parent_op);
            rop_ce_idx_.swap(new_ce_idx);
            rop_is_axiom_.swap(new_is_axiom);
            rop_extra_cond_.swap(new_extra_cond);
            rop_extra_cond2_.swap(new_extra_cond2);
            rop_pre_offsets_.swap(new_pre_offsets);
            rop_pre_data_.swap(new_pre_data);
            rop_adds_offsets_.swap(new_adds_offsets);
            rop_adds_data_.swap(new_adds_data);
            rop_nr_scarcity_.swap(new_nr_scarcity);
            rop_ce_nr_del_offsets_.swap(new_ce_nr_offsets);
            rop_ce_nr_del_data_.swap(new_ce_nr_data);
            num_rops = static_cast<int>(rop_parent_op_.size());
        }
    }

    const int base_num_props = num_props_;

    // Factored CE op_ready(op_id) gate proposition:
    // When an operator op_id has >= 3 relevant CE rops, >= 2 unconditional preconditions,
    // and no op.extra_cond, factor its duplicated unconditional preconditions into a single
    // synthetic zero-cost gate proposition p_gate supported by 1 zero-cost gate rop
    // (rop_parent_op = op_id, rop_ce_idx = -2, rop_is_axiom = 1). Preserves exact h_add
    // costs (since ce_cond is strictly set-differenced against op.pre, zero double-counting),
    // exact RPG layers, exact h_FF relaxed plans, and exact preferred operators.
    if (use_v24_rpg && task_.has_conditional_effects() && num_rops > 0 &&
        static_cast<std::size_t>(num_rops) < kMaxRops) {
        const std::size_t num_ops = task_.operators.size();
        std::vector<int> op_ce_rop_cnt(num_ops, 0);
        for (int ri = 0; ri < num_rops; ++ri) {
            check_guard();
            const std::size_t ridx = static_cast<std::size_t>(ri);
            if (rop_is_axiom_[ridx] == 0 && rop_ce_idx_[ridx] >= 0 && rop_parent_op_[ridx] >= 0) {
                ++op_ce_rop_cnt[static_cast<std::size_t>(rop_parent_op_[ridx])];
            }
        }

        std::vector<int> op_cand_idx(num_ops, -1);
        std::vector<int> cand_op_ids;
        std::vector<int> cand_pre_off;
        std::vector<int> cand_pre_dat;
        cand_pre_off.push_back(0);
        std::vector<int> tmp_u;

        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            check_guard();
            if (op_ce_rop_cnt[oi] < 3) continue;
            const auto& op = task_.operators[oi];
            if (op.extra_cond >= 0) continue;
            if (op.pos_pre.size() + op.neg_pre.size() < 2ULL) continue;
            tmp_u.clear();
            for (int f : op.pos_pre) {
                if (f >= 0 && f < num_props_) tmp_u.push_back(f);
            }
            for (int nf_id : op.neg_pre) {
                const int np = neg_prop_id(nf_id);
                if (np >= 0) tmp_u.push_back(np);
            }
            if (tmp_u.size() > 1ULL) {
                std::sort(tmp_u.begin(), tmp_u.end());
                tmp_u.erase(std::unique(tmp_u.begin(), tmp_u.end()), tmp_u.end());
            }
            if (tmp_u.size() < 2ULL) continue;
            op_cand_idx[oi] = static_cast<int>(cand_op_ids.size());
            cand_op_ids.push_back(static_cast<int>(oi));
            cand_pre_dat.insert(cand_pre_dat.end(), tmp_u.begin(), tmp_u.end());
            cand_pre_off.push_back(static_cast<int>(cand_pre_dat.size()));
        }

        if (!cand_op_ids.empty()) {
            const std::size_t n_cand = cand_op_ids.size();
            std::vector<int> cand_matched_ce(n_cand, 0);
            std::vector<std::uint8_t> rop_can_factor(static_cast<std::size_t>(num_rops), 0);

            for (int ri = 0; ri < num_rops; ++ri) {
                check_guard();
                const std::size_t ridx = static_cast<std::size_t>(ri);
                if (rop_is_axiom_[ridx] != 0 || rop_parent_op_[ridx] < 0) continue;
                const int ci = op_cand_idx[static_cast<std::size_t>(rop_parent_op_[ridx])];
                if (ci < 0) continue;
                if (rop_ce_idx_[ridx] < 0 &&
                    (rop_extra_cond_[ridx] >= 0 || rop_extra_cond2_[ridx] >= 0)) {
                    continue;
                }
                const int pbeg = rop_pre_offsets_[ridx];
                const int pend = rop_pre_offsets_[ridx + 1];
                const int ubeg = cand_pre_off[static_cast<std::size_t>(ci)];
                const int uend = cand_pre_off[static_cast<std::size_t>(ci + 1)];
                if (pend - pbeg >= uend - ubeg &&
                    std::includes(rop_pre_data_.begin() + pbeg,
                                  rop_pre_data_.begin() + pend,
                                  cand_pre_dat.begin() + ubeg,
                                  cand_pre_dat.begin() + uend)) {
                    rop_can_factor[ridx] = 1;
                    if (rop_ce_idx_[ridx] >= 0) {
                        ++cand_matched_ce[static_cast<std::size_t>(ci)];
                    }
                }
            }

            std::vector<int> cand_gate_prop(n_cand, -1);
            std::vector<int> factored_cands;
            factored_cands.reserve(n_cand);
            for (std::size_t ci = 0; ci < n_cand; ++ci) {
                if (cand_matched_ce[ci] >= 3 &&
                    static_cast<std::size_t>(num_rops) + factored_cands.size() < kMaxRops) {
                    cand_gate_prop[ci] = num_props_++;
                    factored_cands.push_back(static_cast<int>(ci));
                }
            }

            if (!factored_cands.empty()) {
                np_sz = static_cast<std::size_t>(num_props_);
                is_goal_prop_.resize(np_sz, 0);
                is_goal_extra_prop_.resize(np_sz, 0);

                std::vector<int> new_pre_offsets;
                std::vector<int> new_pre_data;
                new_pre_offsets.reserve(static_cast<std::size_t>(num_rops) + factored_cands.size() + 1ULL);
                new_pre_data.reserve(rop_pre_data_.size());
                new_pre_offsets.push_back(0);

                for (int ri = 0; ri < num_rops; ++ri) {
                    check_guard();
                    const std::size_t ridx = static_cast<std::size_t>(ri);
                    const int pbeg = rop_pre_offsets_[ridx];
                    const int pend = rop_pre_offsets_[ridx + 1];
                    if (rop_can_factor[ridx]) {
                        const int ci = op_cand_idx[static_cast<std::size_t>(rop_parent_op_[ridx])];
                        const int p_gate = cand_gate_prop[static_cast<std::size_t>(ci)];
                        if (p_gate >= 0) {
                            const int ubeg = cand_pre_off[static_cast<std::size_t>(ci)];
                            const int uend = cand_pre_off[static_cast<std::size_t>(ci + 1)];
                            int pi = pbeg;
                            int ui = ubeg;
                            while (pi < pend && ui < uend) {
                                const int pv = rop_pre_data_[static_cast<std::size_t>(pi)];
                                const int uv = cand_pre_dat[static_cast<std::size_t>(ui)];
                                if (pv < uv) {
                                    new_pre_data.push_back(pv);
                                    ++pi;
                                } else if (uv < pv) {
                                    ++ui;
                                } else {
                                    ++pi;
                                    ++ui;
                                }
                            }
                            while (pi < pend) {
                                new_pre_data.push_back(rop_pre_data_[static_cast<std::size_t>(pi++)]);
                            }
                            new_pre_data.push_back(p_gate);
                            new_pre_offsets.push_back(static_cast<int>(new_pre_data.size()));
                            continue;
                        }
                    }
                    new_pre_data.insert(new_pre_data.end(),
                                        rop_pre_data_.begin() + pbeg,
                                        rop_pre_data_.begin() + pend);
                    new_pre_offsets.push_back(static_cast<int>(new_pre_data.size()));
                }

                const std::size_t new_total_rops =
                    static_cast<std::size_t>(num_rops) + factored_cands.size();
                rop_parent_op_.reserve(new_total_rops);
                rop_ce_idx_.reserve(new_total_rops);
                rop_is_axiom_.reserve(new_total_rops);
                rop_extra_cond_.reserve(new_total_rops);
                rop_extra_cond2_.reserve(new_total_rops);
                rop_nr_scarcity_.reserve(new_total_rops);
                rop_adds_offsets_.reserve(new_total_rops + 1ULL);
                rop_adds_data_.reserve(rop_adds_data_.size() + factored_cands.size());
                rop_ce_nr_del_offsets_.reserve(new_total_rops + 1ULL);

                for (int ci : factored_cands) {
                    check_guard();
                    const std::size_t cidx = static_cast<std::size_t>(ci);
                    const int op_id = cand_op_ids[cidx];
                    const int p_gate = cand_gate_prop[cidx];
                    const int ubeg = cand_pre_off[cidx];
                    const int uend = cand_pre_off[cidx + 1];

                    rop_parent_op_.push_back(op_id);
                    rop_ce_idx_.push_back(-2);
                    rop_is_axiom_.push_back(1);
                    rop_extra_cond_.push_back(-1);
                    rop_extra_cond2_.push_back(-1);
                    rop_nr_scarcity_.push_back(0);
                    new_pre_data.insert(new_pre_data.end(),
                                        cand_pre_dat.begin() + ubeg,
                                        cand_pre_dat.begin() + uend);
                    new_pre_offsets.push_back(static_cast<int>(new_pre_data.size()));
                    rop_adds_data_.push_back(p_gate);
                    rop_adds_offsets_.push_back(static_cast<int>(rop_adds_data_.size()));
                    rop_ce_nr_del_offsets_.push_back(static_cast<int>(rop_ce_nr_del_data_.size()));
                }

                rop_pre_offsets_.swap(new_pre_offsets);
                rop_pre_data_.swap(new_pre_data);
                num_rops = static_cast<int>(rop_parent_op_.size());

                prop_freq.assign(np_sz, 0);
                for (int p : rop_pre_data_) {
                    if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                        ++prop_freq[static_cast<std::size_t>(p)];
                    }
                }
            }
        }
    }

    // Precompute per-fact supporter count (distinct rops adding p)
    fact_supporter_count_.assign(np_sz, 0);
    for (int ri = 0; ri < num_rops; ++ri) {
        check_guard();
        const int abeg = rop_adds_offsets_[static_cast<std::size_t>(ri)];
        const int aend = rop_adds_offsets_[static_cast<std::size_t>(ri + 1)];
        for (int idx = abeg; idx < aend; ++idx) {
            const int p = rop_adds_data_[static_cast<std::size_t>(idx)];
            if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                ++fact_supporter_count_[static_cast<std::size_t>(p)];
            }
        }
    }

    const std::size_t nr_sz = static_cast<std::size_t>(num_rops);

    // v25 Add-Group Skipping: group relaxed ops with identical sorted add-sets into add_group_id
    // strictly when high-fan-in add-groups are compact enough to stay L1-cache resident and save
    // far more rop scans than the prop->group decrements they maintain.
    use_add_groups_ = false;
    if (use_v24_rpg && num_rops >= 2048) {
        const std::size_t kMaxRawGroups = 65536ULL;
        const std::size_t kMaxActiveGroups = 4096ULL;
        const std::size_t kMaxGroupEdges = 16384ULL;

        std::size_t tcap = 1024;
        while (tcap < std::min<std::size_t>(nr_sz, kMaxRawGroups) * 2ULL && tcap < (1ULL << 20)) {
            tcap <<= 1;
        }
        std::vector<int> htab(tcap, -1);
        std::size_t hmask = tcap - 1;
        std::vector<int> rep_rop;
        std::vector<std::uint64_t> rep_hash;
        std::vector<int> raw_cnt;
        std::vector<int> raw_gid(nr_sz, -1);
        rep_rop.reserve(std::min<std::size_t>(nr_sz / 2ULL, kMaxRawGroups));
        rep_hash.reserve(std::min<std::size_t>(nr_sz / 2ULL, kMaxRawGroups));
        raw_cnt.reserve(std::min<std::size_t>(nr_sz / 2ULL, kMaxRawGroups));

        auto rehash_ag = [&](std::size_t ncap) {
            std::vector<int> nt(ncap, -1);
            const std::size_t nm = ncap - 1;
            for (std::size_t g = 0; g < rep_hash.size(); ++g) {
                std::size_t s = static_cast<std::size_t>(rep_hash[g]) & nm;
                while (nt[s] >= 0) s = (s + 1) & nm;
                nt[s] = static_cast<int>(g);
            }
            htab.swap(nt);
            hmask = nm;
        };

        auto adds_equal = [&](int r1, int r2) noexcept -> bool {
            const int b1 = rop_adds_offsets_[static_cast<std::size_t>(r1)];
            const int e1 = rop_adds_offsets_[static_cast<std::size_t>(r1 + 1)];
            const int b2 = rop_adds_offsets_[static_cast<std::size_t>(r2)];
            const int e2 = rop_adds_offsets_[static_cast<std::size_t>(r2 + 1)];
            const int len = e1 - b1;
            if (len != e2 - b2) return false;
            return std::equal(rop_adds_data_.data() + b1, rop_adds_data_.data() + e1,
                              rop_adds_data_.data() + b2);
        };

        for (int ri = 0; ri < num_rops; ++ri) {
            check_guard();
            const std::size_t ridx = static_cast<std::size_t>(ri);
            const int abeg = rop_adds_offsets_[ridx];
            const int aend = rop_adds_offsets_[ridx + 1];
            const int alen = aend - abeg;
            if (alen <= 0) continue;
            std::uint64_t h = splitmix64(static_cast<std::uint64_t>(alen));
            for (int idx = abeg; idx < aend; ++idx) {
                h = splitmix64(h ^ static_cast<std::uint64_t>(
                                       static_cast<std::uint32_t>(
                                           rop_adds_data_[static_cast<std::size_t>(idx)])));
            }
            if ((rep_rop.size() + 1ULL) * 10ULL >= htab.size() * 7ULL &&
                htab.size() < (1ULL << 20)) {
                rehash_ag(htab.size() * 2ULL);
            }
            std::size_t s = static_cast<std::size_t>(h) & hmask;
            int found = -1;
            while (true) {
                const int g = htab[s];
                if (g < 0) {
                    if (rep_rop.size() < kMaxRawGroups) {
                        found = static_cast<int>(rep_rop.size());
                        rep_rop.push_back(ri);
                        rep_hash.push_back(h);
                        raw_cnt.push_back(1);
                        htab[s] = found;
                    }
                    break;
                }
                if (rep_hash[static_cast<std::size_t>(g)] == h &&
                    adds_equal(rep_rop[static_cast<std::size_t>(g)], ri)) {
                    found = g;
                    ++raw_cnt[static_cast<std::size_t>(g)];
                    break;
                }
                s = (s + 1) & hmask;
            }
            raw_gid[ridx] = found;
        }

        std::vector<int> raw_to_dense(rep_rop.size(), -1);
        std::vector<int> dense_rep;
        std::size_t total_g_edges = 0;
        std::size_t grouped_rops = 0;
        for (std::size_t rg = 0; rg < rep_rop.size(); ++rg) {
            if (raw_cnt[rg] < 8) continue;
            const int r = rep_rop[rg];
            const int alen = rop_adds_offsets_[static_cast<std::size_t>(r) + 1ULL] -
                             rop_adds_offsets_[static_cast<std::size_t>(r)];
            if (dense_rep.size() >= kMaxActiveGroups ||
                total_g_edges + static_cast<std::size_t>(alen) > kMaxGroupEdges) {
                break;
            }
            raw_to_dense[rg] = static_cast<int>(dense_rep.size());
            dense_rep.push_back(r);
            group_adds_size_.push_back(alen);
            total_g_edges += static_cast<std::size_t>(alen);
            grouped_rops += static_cast<std::size_t>(raw_cnt[rg]);
        }

        if (!dense_rep.empty() && grouped_rops * 4ULL >= nr_sz &&
            grouped_rops >= 8ULL * total_g_edges) {
            const std::size_t ng = dense_rep.size();
            rop_add_group_.assign(nr_sz, -1);
            for (std::size_t ri = 0; ri < nr_sz; ++ri) {
                const int rg = raw_gid[ri];
                if (rg >= 0) rop_add_group_[ri] = raw_to_dense[static_cast<std::size_t>(rg)];
            }

            prop_to_add_groups_offsets_.assign(np_sz + 1ULL, 0);
            for (std::size_t g = 0; g < ng; ++g) {
                const int r = dense_rep[g];
                const int abeg = rop_adds_offsets_[static_cast<std::size_t>(r)];
                const int aend = rop_adds_offsets_[static_cast<std::size_t>(r) + 1ULL];
                for (int idx = abeg; idx < aend; ++idx) {
                    const int p = rop_adds_data_[static_cast<std::size_t>(idx)];
                    if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                        ++prop_to_add_groups_offsets_[static_cast<std::size_t>(p) + 1ULL];
                    }
                }
            }
            for (std::size_t p = 1; p <= np_sz; ++p) {
                prop_to_add_groups_offsets_[p] += prop_to_add_groups_offsets_[p - 1];
            }
            prop_to_add_groups_data_.resize(
                static_cast<std::size_t>(prop_to_add_groups_offsets_[np_sz]));
            std::vector<int> wpos = prop_to_add_groups_offsets_;
            for (std::size_t g = 0; g < ng; ++g) {
                const int r = dense_rep[g];
                const int abeg = rop_adds_offsets_[static_cast<std::size_t>(r)];
                const int aend = rop_adds_offsets_[static_cast<std::size_t>(r) + 1ULL];
                for (int idx = abeg; idx < aend; ++idx) {
                    const int p = rop_adds_data_[static_cast<std::size_t>(idx)];
                    if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                        prop_to_add_groups_data_[static_cast<std::size_t>(
                            wpos[static_cast<std::size_t>(p)]++)] = static_cast<int>(g);
                    }
                }
            }
            group_unreached_ = group_adds_size_;
            group_touched_.assign(ng, 0);
            dirty_groups_.reserve(std::min<std::size_t>(ng, 4096ULL));
            use_add_groups_ = true;
        } else {
            group_adds_size_.clear();
            group_adds_size_.shrink_to_fit();
        }
    }
    const std::size_t hadd_rop_cap = scale_h_add ? 200000ULL : 50000ULL;
    const int hadd_prop_cap = scale_h_add ? (use_v23_scale_hadd ? 80000 : 25000) : 20000;
    use_h_add_ = !force_layers && (nr_sz <= hadd_rop_cap && base_num_props <= hadd_prop_cap);
    hadd_dirty_reset_ =
        use_h_add_ && scale_h_add && (nr_sz > 50000ULL || num_props_ > 20000);
    hadd_stamped_ = use_v27_rpg_ && hadd_dirty_reset_;
    has_nr_scarcity_ = false;
    for (std::uint16_t sc : rop_nr_scarcity_) {
        if (sc > 0) {
            has_nr_scarcity_ = true;
            break;
        }
    }

    if (use_h_add_) {
        // Flat precondition-counter CSR and 8-byte per-op state for cache-friendly h_add Dijkstra.
        hadd_p2o_offsets_.assign(np_sz + 1, 0);
        hadd_op_state0_.resize(nr_sz);
        for (int ri = 0; ri < num_rops; ++ri) {
            check_guard();
            const std::size_t ridx = static_cast<std::size_t>(ri);
            const int pbeg = rop_pre_offsets_[ridx];
            const int pend = rop_pre_offsets_[ridx + 1];
            hadd_op_state0_[ridx].unsat = pend - pbeg;
            hadd_op_state0_[ridx].cost = rop_is_axiom_[ridx] ? 0 : 1;
            for (int idx = pbeg; idx < pend; ++idx) {
                const int p = rop_pre_data_[static_cast<std::size_t>(idx)];
                if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                    ++hadd_p2o_offsets_[static_cast<std::size_t>(p) + 1];
                }
            }
        }
        for (std::size_t i = 1; i <= np_sz; ++i) {
            hadd_p2o_offsets_[i] += hadd_p2o_offsets_[i - 1];
        }
        hadd_p2o_data_.resize(static_cast<std::size_t>(hadd_p2o_offsets_[np_sz]));
        std::vector<int> write_pos = hadd_p2o_offsets_;
        for (int ri = 0; ri < num_rops; ++ri) {
            check_guard();
            const std::size_t ridx = static_cast<std::size_t>(ri);
            const int pbeg = rop_pre_offsets_[ridx];
            const int pend = rop_pre_offsets_[ridx + 1];
            for (int idx = pbeg; idx < pend; ++idx) {
                const int p = rop_pre_data_[static_cast<std::size_t>(idx)];
                if (p >= 0 && static_cast<std::size_t>(p) < np_sz) {
                    const int pos = write_pos[static_cast<std::size_t>(p)]++;
                    hadd_p2o_data_[static_cast<std::size_t>(pos)] = ri;
                }
            }
        }
        hadd_op_state_ = hadd_op_state0_;
    } else {
        // Sort each rop's preconditions: positive/gate props before negative props, ascending prop_freq
        const int n_pos_facts = std::max(0, task_.num_facts);
        const int n_pos_and_neg = n_pos_facts + num_neg_props_;
        auto cmp_pre = [&](int a, int b) noexcept {
            const bool a_neg = (a >= n_pos_facts && a < n_pos_and_neg);
            const bool b_neg = (b >= n_pos_facts && b < n_pos_and_neg);
            if (a_neg != b_neg) return !a_neg;
            const int fa = (a >= 0 && static_cast<std::size_t>(a) < np_sz)
                               ? prop_freq[static_cast<std::size_t>(a)]
                               : 0;
            const int fb = (b >= 0 && static_cast<std::size_t>(b) < np_sz)
                               ? prop_freq[static_cast<std::size_t>(b)]
                               : 0;
            if (fa != fb) return fa < fb;
            return a < b;
        };

        init_watch_offsets_.assign(np_sz + 1, 0);
        for (int ri = 0; ri < num_rops; ++ri) {
            check_guard();
            const int pbeg = rop_pre_offsets_[static_cast<std::size_t>(ri)];
            const int pend = rop_pre_offsets_[static_cast<std::size_t>(ri + 1)];
            const int plen = pend - pbeg;
            if (plen == 2) {
                int& p0 = rop_pre_data_[static_cast<std::size_t>(pbeg)];
                int& p1 = rop_pre_data_[static_cast<std::size_t>(pbeg + 1)];
                if (cmp_pre(p1, p0)) {
                    std::swap(p0, p1);
                }
            } else if (plen > 2) {
                std::sort(rop_pre_data_.begin() + pbeg, rop_pre_data_.begin() + pend, cmp_pre);
            }
            if (pend > pbeg) {
                const int w0 = rop_pre_data_[static_cast<std::size_t>(pbeg)];
                if (w0 >= 0 && static_cast<std::size_t>(w0) < np_sz) {
                    ++init_watch_offsets_[static_cast<std::size_t>(w0) + 1];
                }
            }
        }
        for (std::size_t i = 1; i <= np_sz; ++i) {
            init_watch_offsets_[i] += init_watch_offsets_[i - 1];
        }
        init_watch_data_.resize(static_cast<std::size_t>(init_watch_offsets_[np_sz]));
        {
            std::vector<int> write_pos = init_watch_offsets_;
            for (int ri = 0; ri < num_rops; ++ri) {
                check_guard();
                const int pbeg = rop_pre_offsets_[static_cast<std::size_t>(ri)];
                const int pend = rop_pre_offsets_[static_cast<std::size_t>(ri + 1)];
                if (pend > pbeg) {
                    const int w0 = rop_pre_data_[static_cast<std::size_t>(pbeg)];
                    if (w0 >= 0 && static_cast<std::size_t>(w0) < np_sz) {
                        const int pos = write_pos[static_cast<std::size_t>(w0)]++;
                        init_watch_data_[static_cast<std::size_t>(pos)] = ri;
                    }
                }
            }
        }
    }

    // Build flat CSR prop -> complex rops (referencing prop in extra_cond / extra_cond2)
    prop_to_complex_offsets_.assign(np_sz + 1, 0);
    if (has_any_complex) {
        std::vector<int> cp_scratch;
        for (int ri = 0; ri < num_rops; ++ri) {
            check_guard();
            const std::size_t ridx = static_cast<std::size_t>(ri);
            if (rop_extra_cond_[ridx] < 0) continue;
            cp_scratch.clear();
            collect_cond_props(collect_cond_props, rop_extra_cond_[ridx], cp_scratch);
            if (rop_extra_cond2_[ridx] >= 0) {
                collect_cond_props(collect_cond_props, rop_extra_cond2_[ridx], cp_scratch);
            }
            if (!cp_scratch.empty()) {
                std::sort(cp_scratch.begin(), cp_scratch.end());
                cp_scratch.erase(std::unique(cp_scratch.begin(), cp_scratch.end()),
                                 cp_scratch.end());
                for (int p : cp_scratch) {
                    ++prop_to_complex_offsets_[static_cast<std::size_t>(p) + 1];
                }
            }
        }
        for (std::size_t i = 1; i <= np_sz; ++i) {
            prop_to_complex_offsets_[i] += prop_to_complex_offsets_[i - 1];
        }
        prop_to_complex_data_.resize(static_cast<std::size_t>(prop_to_complex_offsets_[np_sz]));
        std::vector<int> write_pos = prop_to_complex_offsets_;
        for (int ri = 0; ri < num_rops; ++ri) {
            check_guard();
            const std::size_t ridx = static_cast<std::size_t>(ri);
            if (rop_extra_cond_[ridx] < 0) continue;
            cp_scratch.clear();
            collect_cond_props(collect_cond_props, rop_extra_cond_[ridx], cp_scratch);
            if (rop_extra_cond2_[ridx] >= 0) {
                collect_cond_props(collect_cond_props, rop_extra_cond2_[ridx], cp_scratch);
            }
            if (!cp_scratch.empty()) {
                std::sort(cp_scratch.begin(), cp_scratch.end());
                cp_scratch.erase(std::unique(cp_scratch.begin(), cp_scratch.end()),
                                 cp_scratch.end());
                for (int p : cp_scratch) {
                    const int pos = write_pos[static_cast<std::size_t>(p)]++;
                    prop_to_complex_data_[static_cast<std::size_t>(pos)] = ri;
                }
            }
        }
    }

    if (goal_props_.size() > 1) {
        std::sort(goal_props_.begin(), goal_props_.end(), [&](int a, int b) {
            const int fa = fact_supporter_count_[static_cast<std::size_t>(a)];
            const int fb = fact_supporter_count_[static_cast<std::size_t>(b)];
            if (fa != fb) return fa < fb;
            return a < b;
        });
    }

    // Precompute sound irreversible-resource supply-demand pools (zero overhead when inactive).
    // Uses co-consumption conflict-graph independent-set partitioning so operators consuming
    // multiple resources (e.g. useable + loose) split cleanly into disjoint pools without
    // double-counting supply.
    if (!task_.has_axioms() && !task_.has_extra_conds() && n_base > 0 &&
        task_.operators.size() <= 200000ULL && task_.goal_pos.size() >= 2ULL) {
        const std::size_t num_ops = task_.operators.size();
        std::vector<std::vector<int>> op_strict_nr_cons(num_ops);
        bool any_strict_cons = false;
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            check_guard();
            const int ubeg = op_uncond_nr_del_offsets_[oi];
            const int uend = op_uncond_nr_del_offsets_[oi + 1];
            if (ubeg >= uend) continue;
            const auto& op = task_.operators[oi];
            for (int idx = ubeg; idx < uend; ++idx) {
                const int rf = op_uncond_nr_del_data_[static_cast<std::size_t>(idx)];
                if (std::find(op.pos_pre.begin(), op.pos_pre.end(), rf) != op.pos_pre.end()) {
                    op_strict_nr_cons[oi].push_back(rf);
                    any_strict_cons = true;
                }
            }
        }
        if (any_strict_cons) {
            std::vector<std::uint8_t> is_pos_goal(nr_base_sz, 0);
            std::vector<int> uniq_pos_goals;
            uniq_pos_goals.reserve(task_.goal_pos.size());
            for (int g : task_.goal_pos) {
                if (g >= 0 && g < n_base && !is_pos_goal[static_cast<std::size_t>(g)]) {
                    is_pos_goal[static_cast<std::size_t>(g)] = 1;
                    uniq_pos_goals.push_back(g);
                }
            }

            // Collect candidate resources appearing in goal-achieving operators, their goal
            // coverage counts, and co-consumption conflict edges between resources consumed
            // simultaneously by the same operator.
            std::vector<int> fact_to_cand(nr_base_sz, -1);
            std::vector<int> cand_facts;
            std::vector<int> cand_op_hits;
            std::vector<std::vector<int>> goal_achieving_ops_per_cand;
            std::vector<int> op_goal_marks(num_ops, 0);
            for (std::size_t oi = 0; oi < num_ops; ++oi) {
                check_guard();
                const auto& op = task_.operators[oi];
                bool adds_g = false;
                for (int af : op.add_effects) {
                    if (af >= 0 && af < n_base && is_pos_goal[static_cast<std::size_t>(af)]) {
                        adds_g = true;
                        break;
                    }
                }
                if (!adds_g) {
                    for (const auto& ce : op.cond_effects) {
                        for (int af : ce.adds) {
                            if (af >= 0 && af < n_base && is_pos_goal[static_cast<std::size_t>(af)]) {
                                adds_g = true;
                                break;
                            }
                        }
                        if (adds_g) break;
                    }
                }
                if (!adds_g) continue;
                op_goal_marks[oi] = 1;
                for (int rf : op_strict_nr_cons[oi]) {
                    int cid = fact_to_cand[static_cast<std::size_t>(rf)];
                    if (cid < 0) {
                        if (cand_facts.size() >= 4096ULL) continue;
                        cid = static_cast<int>(cand_facts.size());
                        fact_to_cand[static_cast<std::size_t>(rf)] = cid;
                        cand_facts.push_back(rf);
                        cand_op_hits.push_back(0);
                    }
                    ++cand_op_hits[static_cast<std::size_t>(cid)];
                }
            }

            const std::size_t n_cand = cand_facts.size();
            if (n_cand > 0 && n_cand <= 4096ULL) {
                std::vector<std::vector<int>> conflict_adj(n_cand);
                for (std::size_t oi = 0; oi < num_ops; ++oi) {
                    if (!op_goal_marks[oi] || op_strict_nr_cons[oi].size() < 2ULL) continue;
                    const auto& cs = op_strict_nr_cons[oi];
                    if (cs.size() > 8ULL) continue;
                    for (std::size_t i = 0; i < cs.size(); ++i) {
                        const int c1 = fact_to_cand[static_cast<std::size_t>(cs[i])];
                        if (c1 < 0) continue;
                        for (std::size_t j = i + 1; j < cs.size(); ++j) {
                            const int c2 = fact_to_cand[static_cast<std::size_t>(cs[j])];
                            if (c2 < 0 || c1 == c2) continue;
                            conflict_adj[static_cast<std::size_t>(c1)].push_back(c2);
                            conflict_adj[static_cast<std::size_t>(c2)].push_back(c1);
                        }
                    }
                }
                for (auto& adj : conflict_adj) {
                    std::sort(adj.begin(), adj.end());
                    adj.erase(std::unique(adj.begin(), adj.end()), adj.end());
                }

                // Greedy independent-set partitioning (higher op-hit resources first)
                std::vector<int> order(n_cand);
                for (std::size_t i = 0; i < n_cand; ++i) order[i] = static_cast<int>(i);
                std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
                    return cand_op_hits[static_cast<std::size_t>(a)] >
                           cand_op_hits[static_cast<std::size_t>(b)];
                });

                std::vector<std::uint8_t> assigned(n_cand, 0);
                std::vector<int> blocked_stamp(n_cand, 0);
                int cur_pstamp = 0;
                constexpr int kMaxPools = 4;
                std::size_t total_pool_entries = 0;

                for (int p_try = 0; p_try < kMaxPools; ++p_try) {
                    std::vector<int> pool_cands;
                    ++cur_pstamp;
                    for (int cid : order) {
                        const std::size_t cidx = static_cast<std::size_t>(cid);
                        if (assigned[cidx] || blocked_stamp[cidx] == cur_pstamp) continue;
                        pool_cands.push_back(cid);
                        assigned[cidx] = 1;
                        for (int nb_c : conflict_adj[cidx]) {
                            blocked_stamp[static_cast<std::size_t>(nb_c)] = cur_pstamp;
                        }
                    }
                    if (pool_cands.empty()) break;

                    std::vector<std::uint8_t> in_pool(nr_base_sz, 0);
                    for (int cid : pool_cands) {
                        in_pool[static_cast<std::size_t>(cand_facts[static_cast<std::size_t>(cid)])] = 1;
                    }

                    // Determine exact dependent goals G_P: every achiever (op or CE) of g must
                    // strictly consume at least one resource in in_pool.
                    std::vector<std::uint8_t> goal_has_any(nr_base_sz, 0);
                    std::vector<std::uint8_t> goal_has_free(nr_base_sz, 0);
                    for (std::size_t oi = 0; oi < num_ops; ++oi) {
                        check_guard();
                        if (!op_goal_marks[oi]) continue;
                        bool cons_pool = false;
                        for (int rf : op_strict_nr_cons[oi]) {
                            if (in_pool[static_cast<std::size_t>(rf)]) {
                                cons_pool = true;
                                break;
                            }
                        }
                        const auto& op = task_.operators[oi];
                        auto mark_g = [&](int af) {
                            if (af >= 0 && af < n_base && is_pos_goal[static_cast<std::size_t>(af)]) {
                                goal_has_any[static_cast<std::size_t>(af)] = 1;
                                if (!cons_pool) goal_has_free[static_cast<std::size_t>(af)] = 1;
                            }
                        };
                        for (int af : op.add_effects) mark_g(af);
                        for (const auto& ce : op.cond_effects) {
                            for (int af : ce.adds) mark_g(af);
                        }
                    }

                    NrPool pool;
                    std::vector<std::uint8_t> is_dep_g(nr_base_sz, 0);
                    for (int g : uniq_pos_goals) {
                        if (goal_has_any[static_cast<std::size_t>(g)] &&
                            !goal_has_free[static_cast<std::size_t>(g)]) {
                            is_dep_g[static_cast<std::size_t>(g)] = 1;
                            pool.dep_goals.push_back(g);
                        }
                    }
                    if (pool.dep_goals.size() < 2ULL) continue;

                    std::vector<int> res_to_idx(nr_base_sz, -1);
                    std::vector<std::vector<NrConsumerOp>> per_res_ops;
                    std::vector<std::vector<int>> per_res_cpre;
                    std::vector<std::uint8_t> per_res_cpre_init;
                    std::vector<int> tmp_g;
                    bool any_extra_pre = false;

                    for (std::size_t oi = 0; oi < num_ops; ++oi) {
                        check_guard();
                        if (!op_goal_marks[oi] || op_strict_nr_cons[oi].empty()) continue;
                        const auto& op = task_.operators[oi];
                        bool touches_pool = false;
                        for (int rf : op_strict_nr_cons[oi]) {
                            if (in_pool[static_cast<std::size_t>(rf)]) {
                                touches_pool = true;
                                break;
                            }
                        }
                        if (!touches_pool) continue;

                        tmp_g.clear();
                        for (int af : op.add_effects) {
                            if (af >= 0 && af < n_base && is_dep_g[static_cast<std::size_t>(af)]) {
                                tmp_g.push_back(af);
                            }
                        }
                        for (const auto& ce : op.cond_effects) {
                            for (int af : ce.adds) {
                                if (af >= 0 && af < n_base && is_dep_g[static_cast<std::size_t>(af)]) {
                                    tmp_g.push_back(af);
                                }
                            }
                        }
                        if (tmp_g.empty()) continue;
                        std::sort(tmp_g.begin(), tmp_g.end());
                        tmp_g.erase(std::unique(tmp_g.begin(), tmp_g.end()), tmp_g.end());

                        const int gbeg = static_cast<int>(pool.op_dep_goals_data.size());
                        pool.op_dep_goals_data.insert(pool.op_dep_goals_data.end(), tmp_g.begin(), tmp_g.end());
                        const int gend = static_cast<int>(pool.op_dep_goals_data.size());

                        if (op.pos_pre.size() > 1ULL || !op.neg_pre.empty()) {
                            any_extra_pre = true;
                        }
                        for (int rf : op_strict_nr_cons[oi]) {
                            if (!in_pool[static_cast<std::size_t>(rf)]) continue;
                            int ridx = res_to_idx[static_cast<std::size_t>(rf)];
                            if (ridx < 0) {
                                ridx = static_cast<int>(pool.resources.size());
                                res_to_idx[static_cast<std::size_t>(rf)] = ridx;
                                pool.resources.push_back(rf);
                                pool.res_wmax.push_back(0);
                                per_res_ops.emplace_back();
                                per_res_cpre.emplace_back();
                                per_res_cpre_init.push_back(0);
                            }
                            const std::size_t ru = static_cast<std::size_t>(ridx);
                            const int gw = gend - gbeg;
                            if (gw > pool.res_wmax[ru]) pool.res_wmax[ru] = gw;
                            per_res_ops[ru].push_back(NrConsumerOp{static_cast<int>(oi), gbeg, gend});
                            if (!per_res_cpre_init[ru]) {
                                per_res_cpre_init[ru] = 1;
                                for (int pf : op.pos_pre) {
                                    if (pf != rf) per_res_cpre[ru].push_back(pf);
                                }
                            } else if (!per_res_cpre[ru].empty()) {
                                std::vector<int> inter;
                                for (int pf : per_res_cpre[ru]) {
                                    if (std::find(op.pos_pre.begin(), op.pos_pre.end(), pf) != op.pos_pre.end()) {
                                        inter.push_back(pf);
                                    }
                                }
                                per_res_cpre[ru].swap(inter);
                            }
                        }
                    }

                    std::size_t pool_entries = 0;
                    for (const auto& v : per_res_ops) pool_entries += v.size();
                    if (pool.resources.empty() || total_pool_entries + pool_entries > 400000ULL) continue;
                    total_pool_entries += pool_entries;

                    pool.res_cpre_offsets.reserve(pool.resources.size() + 1ULL);
                    pool.res_cpre_offsets.push_back(0);
                    for (const auto& cp : per_res_cpre) {
                        pool.res_cpre_data.insert(pool.res_cpre_data.end(), cp.begin(), cp.end());
                        pool.res_cpre_offsets.push_back(static_cast<int>(pool.res_cpre_data.size()));
                    }
                    pool.res_ops_offsets.reserve(pool.resources.size() + 1ULL);
                    pool.res_ops_offsets.push_back(0);
                    pool.res_ops.reserve(pool_entries);
                    for (const auto& v : per_res_ops) {
                        pool.res_ops.insert(pool.res_ops.end(), v.begin(), v.end());
                        pool.res_ops_offsets.push_back(static_cast<int>(pool.res_ops.size()));
                    }
                    const int fixpoint_prop_cap = use_v27_rpg_ ? 8192 : 20000;
                    pool.need_rpg_fixpoint =
                        any_extra_pre && (nr_sz <= 200000ULL && num_props_ <= fixpoint_prop_cap);
                    if (pool.need_rpg_fixpoint) nr_sd_need_rpg_fixpoint_ = true;
                    nr_pools_.push_back(std::move(pool));
                }
                nr_sd_active_ = !nr_pools_.empty();
            }
        }
    }

    best_supporter_.assign(np_sz, -1);
    settled_.assign(np_sz, 0);

    fact_marked_.assign(np_sz, 0);
    rop_extracted_.assign(nr_sz, 0);
    op_used_.assign(task_.operators.size(), 0);
    if (exact_ce_pref_) {
        op_pref_marked_.assign(task_.operators.size(), 0);
    }
    nr_consumed_stamp_.assign(nr_base_sz, 0);
    op_nr_consumed_stamp_.assign(task_.operators.size(), 0);

    goal_queue_.reserve(goal_props_.size() + 64);
    witness_scratch_.reserve(32);

    if (use_h_add_) {
        fact_cost_.assign(np_sz, kInfCost32);
        buckets_.resize(kNumBuckets);
        bucket_mask_.assign(kBucketMaskWords, 0ULL);
        if (has_any_complex) {
            rop_fired_.assign(nr_sz, 0);
        }
        if (hadd_stamped_) {
            prop_eval_stamp_.assign(np_sz, 0);
            op_eval_stamp_.assign(nr_sz, 0);
        } else if (hadd_dirty_reset_) {
            rop_touched_.assign(nr_sz, 0);
            prop_touched_.assign(np_sz, 0);
            dirty_rops_.reserve(4096);
            dirty_props_.reserve(4096);
        }
    } else {
        dyn_head_.assign(np_sz, -1);
        dyn_next_.assign(nr_sz, -1);
        watch_pos_.assign(nr_sz, 0);
        rop_moved_.assign(nr_sz, 0);
        rop_fired_.assign(nr_sz, 0);
        rop_touched_.assign(nr_sz, 0);
        prop_touched_.assign(np_sz, 0);
        dirty_rops_.reserve(4096);
        dirty_props_.reserve(4096);
        ready_ops_.reserve(256);
        fact_layer_.assign(np_sz, -1);
        fact_tie_layer_.assign(np_sz, 0);
        prop_tie_cost_.assign(np_sz, 0);
        reached_stamp_.assign(np_sz, 0);
        cur_layer_.reserve(1024);
        next_layer_.reserve(1024);
    }
}

int Heuristic::cond_atom_prop(int node_idx) const {
    const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
    if (n.kind == CondNode::Kind::Atom) {
        return n.fact_id;
    }
    if (n.kind == CondNode::Kind::Not && n.children.size() == 1) {
        const CondNode& ch = task_.cond_nodes[static_cast<std::size_t>(n.children[0])];
        if (ch.kind == CondNode::Kind::Atom && ch.fact_id >= 0 &&
            ch.fact_id < task_.num_facts) {
            const int slot = fact_to_neg_slot_[static_cast<std::size_t>(ch.fact_id)];
            return (slot >= 0) ? (task_.num_facts + slot) : -1;
        }
    }
    return -1; // derived Not or malformed -> relaxed-true
}

bool Heuristic::eval_relaxed_cond(int node_idx) const {
    if (node_idx < 0) return true;
    const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
    switch (n.kind) {
        case CondNode::Kind::True:
            return true;
        case CondNode::Kind::False:
            return false;
        case CondNode::Kind::Atom:
            return settled_[static_cast<std::size_t>(n.fact_id)] == eval_id_;
        case CondNode::Kind::Not: {
            const int np = cond_atom_prop(node_idx);
            if (np < 0) return true; // Keep Not(Atom(derived_f)) relaxed-true
            return settled_[static_cast<std::size_t>(np)] == eval_id_;
        }
        case CondNode::Kind::And:
            for (int c : n.children) {
                if (!eval_relaxed_cond(c)) return false;
            }
            return true;
        case CondNode::Kind::Or:
            for (int c : n.children) {
                if (eval_relaxed_cond(c)) return true;
            }
            return false;
    }
    return false;
}

std::int64_t Heuristic::eval_relaxed_cond_cost(int node_idx) const {
    if (node_idx < 0) return 0;
    const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
    switch (n.kind) {
        case CondNode::Kind::True:
            return 0;
        case CondNode::Kind::False:
            return kInfCost;
        case CondNode::Kind::Atom:
            return (settled_[static_cast<std::size_t>(n.fact_id)] == eval_id_)
                       ? (use_h_add_ ? static_cast<std::int64_t>(
                                           fact_cost_[static_cast<std::size_t>(n.fact_id)])
                                     : static_cast<std::int64_t>(
                                           fact_layer_[static_cast<std::size_t>(n.fact_id)]))
                       : kInfCost;
        case CondNode::Kind::Not: {
            const int np = cond_atom_prop(node_idx);
            if (np < 0) return 0;
            return (settled_[static_cast<std::size_t>(np)] == eval_id_)
                       ? (use_h_add_ ? static_cast<std::int64_t>(
                                           fact_cost_[static_cast<std::size_t>(np)])
                                     : static_cast<std::int64_t>(
                                           fact_layer_[static_cast<std::size_t>(np)]))
                       : kInfCost;
        }
        case CondNode::Kind::And: {
            std::int64_t sum = 0;
            for (int c : n.children) {
                const std::int64_t cc = eval_relaxed_cond_cost(c);
                if (cc >= kInfCost) return kInfCost;
                sum = saturating_add(sum, cc, kInfCost);
            }
            return sum;
        }
        case CondNode::Kind::Or: {
            std::int64_t best = kInfCost;
            for (int c : n.children) {
                const std::int64_t cc = eval_relaxed_cond_cost(c);
                if (cc < best) best = cc;
                if (best == 0) break;
            }
            return best;
        }
    }
    return kInfCost;
}

void Heuristic::collect_relaxed_witnesses(int node_idx, std::vector<int>& out) const {
    if (node_idx < 0) return;
    const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
    switch (n.kind) {
        case CondNode::Kind::True:
        case CondNode::Kind::False:
            break;
        case CondNode::Kind::Atom:
            out.push_back(n.fact_id);
            break;
        case CondNode::Kind::Not: {
            const int np = cond_atom_prop(node_idx);
            if (np >= 0) out.push_back(np);
            break;
        }
        case CondNode::Kind::And:
            for (int c : n.children) {
                collect_relaxed_witnesses(c, out);
            }
            break;
        case CondNode::Kind::Or: {
            int chosen = -1;
            std::int64_t best_cost = kInfCost;
            for (int c : n.children) {
                const std::int64_t cc = eval_relaxed_cond_cost(c);
                if (cc < best_cost) {
                    best_cost = cc;
                    chosen = c;
                    if (best_cost == 0) break;
                }
            }
            if (chosen >= 0) {
                collect_relaxed_witnesses(chosen, out);
            }
            break;
        }
    }
}

int Heuristic::compute_rop_tie_cost(int ri) const {
    const std::size_t ridx = static_cast<std::size_t>(ri);
    std::int64_t cost = rop_is_axiom_[ridx] ? 0 : 1;
    const int pbeg = rop_pre_offsets_[ridx];
    const int pend = rop_pre_offsets_[ridx + 1];
    for (int idx = pbeg; idx < pend; ++idx) {
        const int p = rop_pre_data_[static_cast<std::size_t>(idx)];
        cost += static_cast<std::int64_t>(fact_tie_layer_[static_cast<std::size_t>(p)]);
    }
    const int ec1 = rop_extra_cond_[ridx];
    if (ec1 >= 0) {
        const std::int64_t c1 = eval_relaxed_cond_cost(ec1);
        if (c1 < kInfCost) cost = saturating_add(cost, c1, kInfCost);
        const int ec2 = rop_extra_cond2_[ridx];
        if (ec2 >= 0) {
            const std::int64_t c2 = eval_relaxed_cond_cost(ec2);
            if (c2 < kInfCost) cost = saturating_add(cost, c2, kInfCost);
        }
    }
    constexpr std::int64_t kMaxBaseForShift = 1000000LL;
    if (cost >= kMaxBaseForShift) {
        return clamp_tie_cost(1000000000LL);
    }
    const std::int64_t scarcity =
        std::min<std::int64_t>(rop_nr_scarcity_[ridx], 1023LL);
    return clamp_tie_cost((cost << 10) + scarcity);
}

double Heuristic::evaluate_goal_count(const WorkingState& ws) const {
    double h = 0.0;
    for (int f : task_.goal_pos) {
        if (!ws.test(f)) h += 1.0;
    }
    for (int f : task_.goal_neg) {
        if (ws.test(f)) h += 1.0;
    }
    if (task_.goal_extra_cond >= 0 && !task_.eval_cond_node(task_.goal_extra_cond, ws)) {
        h += 1.0;
    }
    return h;
}

double Heuristic::evaluate(const WorkingState& ws,
                           ResourceGuard& guard,
                           std::vector<int>& out_pref_ops,
                           std::vector<int>* out_rp_ops) {
    const double h = evaluate_impl(ws, guard, out_pref_ops, false, out_rp_ops);
    if (h == DEAD_END && has_incomplete_neg_derived_) {
        return evaluate_impl(ws, guard, out_pref_ops, true, out_rp_ops);
    }
    return h;
}

double Heuristic::evaluate_impl(const WorkingState& ws,
                                ResourceGuard& guard,
                                std::vector<int>& out_pref_ops,
                                bool relax_incomplete_neg_derived,
                                std::vector<int>* out_rp_ops) {
    out_pref_ops.clear();
    if (out_rp_ops) out_rp_ops->clear();
    guard.check_periodic();

    if (task_.is_goal(ws)) {
        return 0.0;
    }
    if (task_.goal_extra_cond >= 0 &&
        task_.cond_nodes[static_cast<std::size_t>(task_.goal_extra_cond)].kind ==
            CondNode::Kind::False) {
        return DEAD_END;
    }
    if (use_goal_count_fallback_) {
        return evaluate_goal_count(ws);
    }

    // Sound pre-RPG irreversible-resource supply-demand dead-end check across independent pools
    std::array<int, 4> pool_demands{0, 0, 0, 0};
    bool run_rpg_to_fixpoint = false;
    if (nr_sd_active_) {
        for (std::size_t pk = 0; pk < nr_pools_.size(); ++pk) {
            const auto& pool = nr_pools_[pk];
            int dem = 0;
            for (int g : pool.dep_goals) {
                if (!ws.test(g)) ++dem;
            }
            pool_demands[pk] = dem;
            if (dem > 0) {
                int static_supply = 0;
                for (std::size_t ri = 0; ri < pool.resources.size(); ++ri) {
                    if (ws.test(pool.resources[ri])) {
                        static_supply += pool.res_wmax[ri];
                        if (static_supply >= dem) break;
                    }
                }
                if (static_supply < dem) {
                    return DEAD_END;
                }
                if (pool.need_rpg_fixpoint) run_rpg_to_fixpoint = true;
            }
        }
    }

    // Clear reusable queue buffers (including after early DEAD_END returns)
    ready_ops_.clear();
    if (!use_h_add_) {
        cur_layer_.clear();
        next_layer_.clear();
    } else {
        for (std::size_t w = 0; w < kBucketMaskWords; ++w) {
            std::uint64_t m = bucket_mask_[w];
            if (m == 0ULL) continue;
            bucket_mask_[w] = 0ULL;
            const int base_b = static_cast<int>(w) << 6;
            while (m != 0ULL) {
                const int b = std::countr_zero(m);
                m &= (m - 1ULL);
                buckets_[static_cast<std::size_t>(base_b + b)].clear();
            }
        }
        while (!overflow_heap_.empty()) {
            overflow_heap_.pop();
        }
    }

    // Reset previous evaluation state
    const std::size_t num_rops = rop_parent_op_.size();
    int cur_eval_stamp = 0;
    if (use_h_add_) {
        if (hadd_stamped_) {
            if (eval_stamp_ >= (1 << 30)) {
                std::fill(prop_eval_stamp_.begin(), prop_eval_stamp_.end(), 0);
                std::fill(op_eval_stamp_.begin(), op_eval_stamp_.end(), 0);
                eval_stamp_ = 1;
            } else {
                ++eval_stamp_;
            }
            cur_eval_stamp = eval_stamp_;
        } else if (!hadd_dirty_reset_) {
            if (num_rops > 0) {
                std::memcpy(hadd_op_state_.data(),
                            hadd_op_state0_.data(),
                            num_rops * sizeof(HAddOpState));
            }
            std::fill(fact_cost_.begin(), fact_cost_.end(), kInfCost32);
            std::fill(best_supporter_.begin(), best_supporter_.end(), -1);
        } else {
            if (dirty_rops_.size() * 4 < num_rops) {
                for (int ri : dirty_rops_) {
                    hadd_op_state_[static_cast<std::size_t>(ri)] =
                        hadd_op_state0_[static_cast<std::size_t>(ri)];
                }
            } else if (num_rops > 0) {
                std::memcpy(hadd_op_state_.data(),
                            hadd_op_state0_.data(),
                            num_rops * sizeof(HAddOpState));
            }
            dirty_rops_.clear();
            if (dirty_props_.size() * 4 < static_cast<std::size_t>(num_props_)) {
                for (int p : dirty_props_) {
                    const std::size_t idx = static_cast<std::size_t>(p);
                    fact_cost_[idx] = kInfCost32;
                    best_supporter_[idx] = -1;
                }
            } else {
                std::fill(fact_cost_.begin(), fact_cost_.end(), kInfCost32);
                std::fill(best_supporter_.begin(), best_supporter_.end(), -1);
            }
            dirty_props_.clear();
        }
    } else {
        if (dirty_rops_.size() * 6 < num_rops) {
            for (int ri : dirty_rops_) {
                watch_pos_[static_cast<std::size_t>(ri)] = 0;
            }
        } else {
            std::fill(watch_pos_.begin(), watch_pos_.end(), 0);
        }
        dirty_rops_.clear();
        if (dirty_props_.size() * 6 < static_cast<std::size_t>(num_props_)) {
            for (int p : dirty_props_) {
                const std::size_t idx = static_cast<std::size_t>(p);
                dyn_head_[idx] = -1;
                fact_layer_[idx] = -1;
                fact_tie_layer_[idx] = 0;
                best_supporter_[idx] = -1;
            }
        } else {
            std::fill(dyn_head_.begin(), dyn_head_.end(), -1);
            std::fill(fact_layer_.begin(), fact_layer_.end(), -1);
            std::fill(fact_tie_layer_.begin(), fact_tie_layer_.end(), 0);
            std::fill(best_supporter_.begin(), best_supporter_.end(), -1);
        }
        dirty_props_.clear();
    }

    if (use_add_groups_) {
        const std::size_t ng = group_adds_size_.size();
        if (dirty_groups_.size() * 4ULL < ng) {
            for (int g : dirty_groups_) {
                const std::size_t gidx = static_cast<std::size_t>(g);
                group_unreached_[gidx] = group_adds_size_[gidx];
            }
        } else if (ng > 0) {
            std::memcpy(group_unreached_.data(), group_adds_size_.data(), ng * sizeof(int));
        }
        dirty_groups_.clear();
    }

    if (eval_id_ == std::numeric_limits<int>::max()) {
        std::fill(settled_.begin(), settled_.end(), 0);
        if (!use_h_add_) {
            std::fill(reached_stamp_.begin(), reached_stamp_.end(), 0);
        }
        if (use_add_groups_) {
            std::fill(group_touched_.begin(), group_touched_.end(), 0);
        }
        std::fill(rop_moved_.begin(), rop_moved_.end(), 0);
        std::fill(rop_fired_.begin(), rop_fired_.end(), 0);
        std::fill(rop_touched_.begin(), rop_touched_.end(), 0);
        std::fill(prop_touched_.begin(), prop_touched_.end(), 0);
        std::fill(fact_marked_.begin(), fact_marked_.end(), 0);
        std::fill(rop_extracted_.begin(), rop_extracted_.end(), 0);
        std::fill(op_used_.begin(), op_used_.end(), 0);
        if (exact_ce_pref_) {
            std::fill(op_pref_marked_.begin(), op_pref_marked_.end(), 0);
        }
        std::fill(nr_consumed_stamp_.begin(), nr_consumed_stamp_.end(), 0);
        std::fill(op_nr_consumed_stamp_.begin(), op_nr_consumed_stamp_.end(), 0);
        eval_id_ = 1;
    } else {
        ++eval_id_;
    }

    auto on_prop_settled = [&](int p) {
        if (!use_add_groups_) return;
        const std::size_t pidx = static_cast<std::size_t>(p);
        const int gbeg = prop_to_add_groups_offsets_[pidx];
        const int gend = prop_to_add_groups_offsets_[pidx + 1];
        for (int gi = gbeg; gi < gend; ++gi) {
            const int g = prop_to_add_groups_data_[static_cast<std::size_t>(gi)];
            const std::size_t gidx = static_cast<std::size_t>(g);
            if (group_touched_[gidx] != eval_id_) {
                group_touched_[gidx] = eval_id_;
                dirty_groups_.push_back(g);
            }
            --group_unreached_[gidx];
        }
    };

    auto is_rop_group_done = [&](std::size_t ridx) noexcept -> bool {
        if (!use_add_groups_) return false;
        const int g = rop_add_group_[ridx];
        return g >= 0 && group_unreached_[static_cast<std::size_t>(g)] == 0;
    };

    auto touch_prop = [&](int p) {
        const std::size_t idx = static_cast<std::size_t>(p);
        if (prop_touched_[idx] != eval_id_) {
            prop_touched_[idx] = eval_id_;
            dirty_props_.push_back(p);
        }
    };

    auto touch_rop = [&](int ri) {
        const std::size_t idx = static_cast<std::size_t>(ri);
        if (rop_touched_[idx] != eval_id_) {
            rop_touched_[idx] = eval_id_;
            dirty_rops_.push_back(ri);
        }
    };

    int remaining_goals = static_cast<int>(goal_props_.size());
    bool extra_goal_sat = (task_.goal_extra_cond < 0);
    const bool has_complex_rops = !prop_to_complex_data_.empty();

    if (use_h_add_) {
        auto push_prop = [&](std::int32_t c, int p) {
            if (c < kNumBuckets) {
                const int b = static_cast<int>(c);
                buckets_[static_cast<std::size_t>(b)].push_back(p);
                bucket_mask_[static_cast<std::size_t>(b) >> 6] |= (1ULL << (b & 63));
            } else {
                overflow_heap_.push(HeapEntry{c, p});
            }
        };

        const bool nr_scarcity = has_nr_scarcity_;
        const bool dirty_hadd = hadd_dirty_reset_ && !hadd_stamped_;
        const bool stamped_hadd = hadd_stamped_;
        auto fire_rop_h_add_cost = [&]<int ResetMode>(int ri, std::int32_t c32) {
            const std::size_t ridx = static_cast<std::size_t>(ri);
            if (is_rop_group_done(ridx)) return;
            if (has_complex_rops) {
                const int ec1 = rop_extra_cond_[ridx];
                if (ec1 >= 0) {
                    const std::int64_t cc1 = eval_relaxed_cond_cost(ec1);
                    if (cc1 >= kInfCost) return;
                    std::int64_t sum = static_cast<std::int64_t>(c32) + cc1;
                    const int ec2 = rop_extra_cond2_[ridx];
                    if (ec2 >= 0) {
                        const std::int64_t cc2 = eval_relaxed_cond_cost(ec2);
                        if (cc2 >= kInfCost) return;
                        sum += cc2;
                    }
                    c32 = (sum >= kMaxFiniteCost32) ? kMaxFiniteCost32 : static_cast<std::int32_t>(sum);
                }
            }
            if (c32 >= kInfCost32) return;

            const int abeg = rop_adds_offsets_[ridx];
            const int aend = rop_adds_offsets_[ridx + 1];
            const int* __restrict__ adds = rop_adds_data_.data();
            std::int32_t* __restrict__ fcost = fact_cost_.data();
            int* __restrict__ bsup = best_supporter_.data();
            int* __restrict__ pstamp = (ResetMode == 2) ? prop_eval_stamp_.data() : nullptr;
            if (!nr_scarcity) {
                for (int idx = abeg; idx < aend; ++idx) {
                    const int eff = adds[idx];
                    if constexpr (ResetMode == 2) {
                        const std::int32_t old_c =
                            (pstamp[eff] == cur_eval_stamp) ? fcost[eff] : kInfCost32;
                        if (c32 < old_c) {
                            pstamp[eff] = cur_eval_stamp;
                            fcost[eff] = c32;
                            bsup[eff] = ri;
                            push_prop(c32, eff);
                        }
                    } else {
                        if (c32 < fcost[eff]) {
                            if constexpr (ResetMode == 1) touch_prop(eff);
                            fcost[eff] = c32;
                            bsup[eff] = ri;
                            push_prop(c32, eff);
                        }
                    }
                }
            } else {
                const std::uint16_t my_sc = rop_nr_scarcity_[ridx];
                for (int idx = abeg; idx < aend; ++idx) {
                    const int eff = adds[idx];
                    const std::int32_t old_c =
                        (ResetMode == 2)
                            ? ((pstamp[eff] == cur_eval_stamp) ? fcost[eff] : kInfCost32)
                            : fcost[eff];
                    if (c32 < old_c) {
                        if constexpr (ResetMode == 2) {
                            pstamp[eff] = cur_eval_stamp;
                        } else if constexpr (ResetMode == 1) {
                            touch_prop(eff);
                        }
                        fcost[eff] = c32;
                        bsup[eff] = ri;
                        push_prop(c32, eff);
                    } else if (c32 == old_c &&
                               settled_[static_cast<std::size_t>(eff)] != eval_id_ &&
                               old_c > 0 &&
                               bsup[eff] >= 0 &&
                               my_sc < rop_nr_scarcity_[static_cast<std::size_t>(bsup[eff])]) {
                        bsup[eff] = ri;
                    }
                }
            }
        };

        // Initialize state facts at cost 0
        const int num_words = static_cast<int>(ws.words.size());
        for (int w = 0; w < num_words; ++w) {
            std::uint64_t bits = ws.words[static_cast<std::size_t>(w)];
            const int base_f = w << 6;
            while (bits != 0ULL) {
                const int b = std::countr_zero(bits);
                bits &= (bits - 1ULL);
                const int f = base_f + b;
                if (f >= task_.num_facts) break;
                const std::size_t fidx = static_cast<std::size_t>(f);
                if (stamped_hadd) {
                    prop_eval_stamp_[fidx] = cur_eval_stamp;
                } else if (dirty_hadd) {
                    touch_prop(f);
                }
                fact_cost_[fidx] = 0;
                best_supporter_[fidx] = -1;
                push_prop(0, f);
            }
        }

        // Initialize negative propositions for false base/derived facts at cost 0
        for (int slot = 0; slot < num_neg_props_; ++slot) {
            const int bf = tracked_neg_facts_[static_cast<std::size_t>(slot)];
            if (!ws.test(bf) ||
                (relax_incomplete_neg_derived && neg_slot_incomplete_[static_cast<std::size_t>(slot)])) {
                const int np = task_.num_facts + slot;
                const std::size_t npidx = static_cast<std::size_t>(np);
                if (stamped_hadd) {
                    prop_eval_stamp_[npidx] = cur_eval_stamp;
                } else if (dirty_hadd) {
                    touch_prop(np);
                }
                fact_cost_[npidx] = 0;
                best_supporter_[npidx] = -1;
                push_prop(0, np);
            }
        }

        // Trigger 0-precondition operators and axioms
        for (int ri : zero_pre_rops_) {
            const std::size_t ridx = static_cast<std::size_t>(ri);
            if (has_complex_rops) rop_fired_[ridx] = eval_id_;
            const std::int32_t c0 = hadd_op_state0_[ridx].cost;
            if (stamped_hadd) {
                fire_rop_h_add_cost.template operator()<2>(ri, c0);
            } else if (dirty_hadd) {
                fire_rop_h_add_cost.template operator()<1>(ri, c0);
            } else {
                fire_rop_h_add_cost.template operator()<0>(ri, c0);
            }
        }
        for (int ri : zero_pre_complex_rops_) {
            const std::size_t ridx = static_cast<std::size_t>(ri);
            if (eval_relaxed_cond(rop_extra_cond_[ridx]) &&
                (rop_extra_cond2_[ridx] < 0 || eval_relaxed_cond(rop_extra_cond2_[ridx]))) {
                rop_fired_[ridx] = eval_id_;
                const std::int32_t c0 = hadd_op_state0_[ridx].cost;
                if (stamped_hadd) {
                    fire_rop_h_add_cost.template operator()<2>(ri, c0);
                } else if (dirty_hadd) {
                    fire_rop_h_add_cost.template operator()<1>(ri, c0);
                } else {
                    fire_rop_h_add_cost.template operator()<0>(ri, c0);
                }
            }
        }

        if (remaining_goals == 0 && !extra_goal_sat) {
            extra_goal_sat = eval_relaxed_cond(task_.goal_extra_cond);
        }

        int cur_b = 0;
        auto pop_next = [&](std::int32_t& out_c, int& out_p) -> bool {
            while (cur_b < kNumBuckets) {
                std::size_t w = static_cast<std::size_t>(cur_b) >> 6;
                std::uint64_t m = bucket_mask_[w] & (~0ULL << (cur_b & 63));
                while (m == 0ULL) {
                    ++w;
                    if (w >= kBucketMaskWords) {
                        cur_b = kNumBuckets;
                        break;
                    }
                    m = bucket_mask_[w];
                }
                if (cur_b >= kNumBuckets) break;
                const int b = (static_cast<int>(w) << 6) + std::countr_zero(m);
                cur_b = b;
                auto& vec = buckets_[static_cast<std::size_t>(b)];
                out_p = vec.back();
                vec.pop_back();
                if (vec.empty()) {
                    bucket_mask_[w] &= ~(1ULL << (b & 63));
                }
                out_c = b;
                return true;
            }
            if (!overflow_heap_.empty()) {
                const HeapEntry e = overflow_heap_.top();
                overflow_heap_.pop();
                out_c = e.dist;
                out_p = e.prop;
                return true;
            }
            return false;
        };

        const int* __restrict__ p2o_off = hadd_p2o_offsets_.data();
        const int* __restrict__ p2o_dat = hadd_p2o_data_.data();
        const HAddOpState* __restrict__ ops_st0 = hadd_op_state0_.data();
        HAddOpState* __restrict__ ops_st = hadd_op_state_.data();
        int* __restrict__ ostamp = stamped_hadd ? op_eval_stamp_.data() : nullptr;

        unsigned int loop_iters = 0;
        while (run_rpg_to_fixpoint || !(remaining_goals == 0 && extra_goal_sat)) {
            if ((++loop_iters & 63U) == 0U) {
                guard.check_periodic();
            }

            std::int32_t c = 0;
            int p = -1;
            if (!pop_next(c, p)) {
                if (remaining_goals == 0 && extra_goal_sat) break;
                return DEAD_END;
            }

            const std::size_t pidx = static_cast<std::size_t>(p);
            if (c != fact_cost_[pidx] || settled_[pidx] == eval_id_) {
                continue;
            }
            settled_[pidx] = eval_id_;
            on_prop_settled(p);

            if (is_goal_prop_[pidx]) {
                if (--remaining_goals == 0 && !extra_goal_sat) {
                    extra_goal_sat = eval_relaxed_cond(task_.goal_extra_cond);
                }
            } else if (remaining_goals == 0 && !extra_goal_sat && is_goal_extra_prop_[pidx]) {
                extra_goal_sat = eval_relaxed_cond(task_.goal_extra_cond);
            }
            if (!run_rpg_to_fixpoint && remaining_goals == 0 && extra_goal_sat) {
                break;
            }

            const int pbeg_o = p2o_off[pidx];
            const int pend_o = p2o_off[pidx + 1];
            if (!has_complex_rops) {
                if (stamped_hadd) {
                    for (int idx = pbeg_o; idx < pend_o; ++idx) {
                        const int ri = p2o_dat[idx];
                        HAddOpState& st = ops_st[ri];
                        if (ostamp[ri] != cur_eval_stamp) {
                            ostamp[ri] = cur_eval_stamp;
                            st = ops_st0[ri];
                        }
                        const std::int32_t nc = st.cost + c;
                        st.cost = (nc > kMaxFiniteCost32) ? kMaxFiniteCost32 : nc;
                        if (--st.unsat == 0) {
                            fire_rop_h_add_cost.template operator()<2>(ri, st.cost);
                        }
                    }
                } else if (!dirty_hadd) {
                    for (int idx = pbeg_o; idx < pend_o; ++idx) {
                        const int ri = p2o_dat[idx];
                        HAddOpState& st = ops_st[ri];
                        const std::int32_t nc = st.cost + c;
                        st.cost = (nc > kMaxFiniteCost32) ? kMaxFiniteCost32 : nc;
                        if (--st.unsat == 0) {
                            fire_rop_h_add_cost.template operator()<0>(ri, st.cost);
                        }
                    }
                } else {
                    for (int idx = pbeg_o; idx < pend_o; ++idx) {
                        const int ri = p2o_dat[idx];
                        touch_rop(ri);
                        HAddOpState& st = ops_st[ri];
                        const std::int32_t nc = st.cost + c;
                        st.cost = (nc > kMaxFiniteCost32) ? kMaxFiniteCost32 : nc;
                        if (--st.unsat == 0) {
                            fire_rop_h_add_cost.template operator()<1>(ri, st.cost);
                        }
                    }
                }
            } else {
                for (int idx = pbeg_o; idx < pend_o; ++idx) {
                    const int ri = p2o_dat[idx];
                    HAddOpState& st = ops_st[ri];
                    if (stamped_hadd) {
                        if (ostamp[ri] != cur_eval_stamp) {
                            ostamp[ri] = cur_eval_stamp;
                            st = ops_st0[ri];
                        }
                    } else if (dirty_hadd) {
                        touch_rop(ri);
                    }
                    const std::int32_t nc = st.cost + c;
                    st.cost = (nc > kMaxFiniteCost32) ? kMaxFiniteCost32 : nc;
                    if (--st.unsat == 0) {
                        const std::size_t ridx = static_cast<std::size_t>(ri);
                        if (rop_extra_cond_[ridx] < 0 ||
                            (eval_relaxed_cond(rop_extra_cond_[ridx]) &&
                             (rop_extra_cond2_[ridx] < 0 ||
                              eval_relaxed_cond(rop_extra_cond2_[ridx])))) {
                            rop_fired_[ridx] = eval_id_;
                            if (stamped_hadd) {
                                fire_rop_h_add_cost.template operator()<2>(ri, st.cost);
                            } else if (dirty_hadd) {
                                fire_rop_h_add_cost.template operator()<1>(ri, st.cost);
                            } else {
                                fire_rop_h_add_cost.template operator()<0>(ri, st.cost);
                            }
                        }
                    }
                }
                const int cbeg = prop_to_complex_offsets_[pidx];
                const int cend = prop_to_complex_offsets_[pidx + 1];
                for (int idx = cbeg; idx < cend; ++idx) {
                    const int ri = prop_to_complex_data_[static_cast<std::size_t>(idx)];
                    const std::size_t ridx = static_cast<std::size_t>(ri);
                    if (rop_fired_[ridx] == eval_id_) continue;
                    const HAddOpState cur_st =
                        (stamped_hadd && ostamp[ri] != cur_eval_stamp) ? ops_st0[ri] : ops_st[ri];
                    if (cur_st.unsat > 0) continue;
                    if (eval_relaxed_cond(rop_extra_cond_[ridx]) &&
                        (rop_extra_cond2_[ridx] < 0 ||
                         eval_relaxed_cond(rop_extra_cond2_[ridx]))) {
                        rop_fired_[ridx] = eval_id_;
                        if (stamped_hadd) {
                            fire_rop_h_add_cost.template operator()<2>(ri, cur_st.cost);
                        } else if (dirty_hadd) {
                            fire_rop_h_add_cost.template operator()<1>(ri, cur_st.cost);
                        } else {
                            fire_rop_h_add_cost.template operator()<0>(ri, cur_st.cost);
                        }
                    }
                }
            }
        }
    } else {
        auto settle_prop_at_layer = [&](int p, int layer, int supporter, int tie_layer) {
            const std::size_t pidx = static_cast<std::size_t>(p);
            const bool newly_settled = (settled_[pidx] != eval_id_);
            touch_prop(p);
            settled_[pidx] = eval_id_;
            if (newly_settled) on_prop_settled(p);
            reached_stamp_[pidx] = eval_id_;
            fact_layer_[pidx] = layer;
            fact_tie_layer_[pidx] = tie_layer;
            best_supporter_[pidx] = supporter;
            cur_layer_.push_back(p);
            if (is_goal_prop_[pidx]) {
                if (--remaining_goals == 0 && !extra_goal_sat) {
                    extra_goal_sat = eval_relaxed_cond(task_.goal_extra_cond);
                }
            } else if (remaining_goals == 0 && !extra_goal_sat && is_goal_extra_prop_[pidx]) {
                extra_goal_sat = eval_relaxed_cond(task_.goal_extra_cond);
            }
        };

        auto fire_rop_at_layer = [&](int ri, int layer) {
            const std::size_t ridx = static_cast<std::size_t>(ri);
            if (is_rop_group_done(ridx)) return;
            const int abeg = rop_adds_offsets_[ridx];
            const int aend = rop_adds_offsets_[ridx + 1];
            if (rop_is_axiom_[ridx]) {
                int tie_layer = layer;
                if (rop_ce_idx_[ridx] == -2) {
                    std::int64_t sum = 0;
                    const int pbeg = rop_pre_offsets_[ridx];
                    const int pend = rop_pre_offsets_[ridx + 1];
                    for (int idx = pbeg; idx < pend; ++idx) {
                        const int q = rop_pre_data_[static_cast<std::size_t>(idx)];
                        sum += static_cast<std::int64_t>(fact_layer_[static_cast<std::size_t>(q)]);
                    }
                    tie_layer = static_cast<int>(std::min<std::int64_t>(sum, 1000000LL));
                }
                for (int idx = abeg; idx < aend; ++idx) {
                    const int eff = rop_adds_data_[static_cast<std::size_t>(idx)];
                    const std::size_t eidx = static_cast<std::size_t>(eff);
                    if (settled_[eidx] != eval_id_) {
                        settle_prop_at_layer(eff, layer, ri, tie_layer);
                    }
                }
            } else {
                const int next_l = layer + 1;
                int tie_cost = -1;
                for (int idx = abeg; idx < aend; ++idx) {
                    const int eff = rop_adds_data_[static_cast<std::size_t>(idx)];
                    const std::size_t eidx = static_cast<std::size_t>(eff);
                    if (reached_stamp_[eidx] != eval_id_) {
                        if (tie_cost < 0) tie_cost = compute_rop_tie_cost(ri);
                        touch_prop(eff);
                        reached_stamp_[eidx] = eval_id_;
                        fact_layer_[eidx] = next_l;
                        fact_tie_layer_[eidx] = next_l;
                        prop_tie_cost_[eidx] = tie_cost;
                        best_supporter_[eidx] = ri;
                        next_layer_.push_back(eff);
                    } else if (settled_[eidx] != eval_id_ && fact_layer_[eidx] == next_l) {
                        if (tie_cost < 0) tie_cost = compute_rop_tie_cost(ri);
                        if (tie_cost < prop_tie_cost_[eidx]) {
                            prop_tie_cost_[eidx] = tie_cost;
                            best_supporter_[eidx] = ri;
                        }
                    }
                }
            }
        };

        // Layer 0: settle initial state facts
        const int num_words = static_cast<int>(ws.words.size());
        for (int w = 0; w < num_words; ++w) {
            std::uint64_t bits = ws.words[static_cast<std::size_t>(w)];
            const int base_f = w << 6;
            while (bits != 0ULL) {
                const int b = std::countr_zero(bits);
                bits &= (bits - 1ULL);
                const int f = base_f + b;
                if (f >= task_.num_facts) break;
                settle_prop_at_layer(f, 0, -1, 0);
            }
        }

        // Layer 0: settle negative propositions for false base/derived facts
        for (int slot = 0; slot < num_neg_props_; ++slot) {
            const int bf = tracked_neg_facts_[static_cast<std::size_t>(slot)];
            if (!ws.test(bf) ||
                (relax_incomplete_neg_derived && neg_slot_incomplete_[static_cast<std::size_t>(slot)])) {
                settle_prop_at_layer(task_.num_facts + slot, 0, -1, 0);
            }
        }

        if (remaining_goals == 0 && !extra_goal_sat) {
            extra_goal_sat = eval_relaxed_cond(task_.goal_extra_cond);
        }

        if (run_rpg_to_fixpoint || !(remaining_goals == 0 && extra_goal_sat)) {
            // Trigger 0-precondition operators and axioms at layer 0
            for (int ri : zero_pre_rops_) {
                const std::size_t ridx = static_cast<std::size_t>(ri);
                if (is_rop_group_done(ridx)) continue;
                rop_fired_[ridx] = eval_id_;
                fire_rop_at_layer(ri, 0);
                if (!run_rpg_to_fixpoint && remaining_goals == 0 && extra_goal_sat) break;
            }
            if (run_rpg_to_fixpoint || !(remaining_goals == 0 && extra_goal_sat)) {
                for (int ri : zero_pre_complex_rops_) {
                    const std::size_t ridx = static_cast<std::size_t>(ri);
                    if (is_rop_group_done(ridx)) continue;
                    if (eval_relaxed_cond(rop_extra_cond_[ridx]) &&
                        (rop_extra_cond2_[ridx] < 0 || eval_relaxed_cond(rop_extra_cond2_[ridx]))) {
                        rop_fired_[ridx] = eval_id_;
                        fire_rop_at_layer(ri, 0);
                        if (!run_rpg_to_fixpoint && remaining_goals == 0 && extra_goal_sat) break;
                    }
                }
            }
        }

        int layer = 0;
        unsigned int loop_iters = 0;

        while (run_rpg_to_fixpoint || !(remaining_goals == 0 && extra_goal_sat)) {
            if (cur_layer_.empty()) {
                if (next_layer_.empty()) {
                    if (remaining_goals == 0 && extra_goal_sat) break;
                    return DEAD_END;
                }
                ++layer;
                cur_layer_.swap(next_layer_);
                next_layer_.clear();

                // Settle-on-pop: mark all layer-L propositions settled before advancing watches
                std::size_t write_ci = 0;
                for (std::size_t i = 0; i < cur_layer_.size(); ++i) {
                    const int p = cur_layer_[i];
                    const std::size_t pidx = static_cast<std::size_t>(p);
                    if (settled_[pidx] == eval_id_) continue;
                    settled_[pidx] = eval_id_;
                    on_prop_settled(p);
                    cur_layer_[write_ci++] = p;
                    if (is_goal_prop_[pidx]) {
                        --remaining_goals;
                    }
                }
                cur_layer_.resize(write_ci);
                if (remaining_goals == 0 && !extra_goal_sat) {
                    extra_goal_sat = eval_relaxed_cond(task_.goal_extra_cond);
                }
                if (!run_rpg_to_fixpoint && remaining_goals == 0 && extra_goal_sat) {
                    break;
                }
            }

            // Index-based loop: axioms firing at `layer` may append to `cur_layer_`
            for (std::size_t ci = 0; ci < cur_layer_.size(); ++ci) {
                if ((++loop_iters & 15U) == 0U) {
                    guard.check_periodic();
                }

                const int p = cur_layer_[ci];
                const std::size_t pidx = static_cast<std::size_t>(p);

                auto advance_watch = [&](int ri) {
                    const std::size_t ridx = static_cast<std::size_t>(ri);
                    const int pbeg = rop_pre_offsets_[ridx];
                    const int pend = rop_pre_offsets_[ridx + 1];
                    const int pre_len = pend - pbeg;
                    int wp = watch_pos_[ridx] + 1;
                    while (wp < pre_len) {
                        const int q = rop_pre_data_[static_cast<std::size_t>(pbeg + wp)];
                        if (settled_[static_cast<std::size_t>(q)] != eval_id_) break;
                        ++wp;
                    }
                    touch_rop(ri);
                    watch_pos_[ridx] = wp;
                    if (wp < pre_len) {
                        const int q = rop_pre_data_[static_cast<std::size_t>(pbeg + wp)];
                        const std::size_t qidx = static_cast<std::size_t>(q);
                        rop_moved_[ridx] = eval_id_;
                        touch_prop(q);
                        dyn_next_[ridx] = dyn_head_[qidx];
                        dyn_head_[qidx] = ri;
                    } else {
                        if (rop_extra_cond_[ridx] < 0 ||
                            (eval_relaxed_cond(rop_extra_cond_[ridx]) &&
                             (rop_extra_cond2_[ridx] < 0 ||
                              eval_relaxed_cond(rop_extra_cond2_[ridx])))) {
                            rop_fired_[ridx] = eval_id_;
                            ready_ops_.push_back(ri);
                        }
                    }
                };

                // 1. Immutable init_watch[p]
                const int ibeg = init_watch_offsets_[pidx];
                const int iend = init_watch_offsets_[pidx + 1];
                for (int idx = ibeg; idx < iend; ++idx) {
                    const int ri = init_watch_data_[static_cast<std::size_t>(idx)];
                    const std::size_t ridx = static_cast<std::size_t>(ri);
                    if (rop_moved_[ridx] == eval_id_ || rop_fired_[ridx] == eval_id_ ||
                        is_rop_group_done(ridx)) {
                        continue;
                    }
                    advance_watch(ri);
                }

                // 2. Dynamic watch list dyn_head_[p]
                {
                    int ri = dyn_head_[pidx];
                    while (ri >= 0) {
                        const std::size_t ridx = static_cast<std::size_t>(ri);
                        const int next_ri = dyn_next_[ridx];
                        if (rop_fired_[ridx] != eval_id_ && !is_rop_group_done(ridx)) {
                            advance_watch(ri);
                        }
                        ri = next_ri;
                    }
                }

                // 3. Complex extra_cond wakeups (only when flat preconditions are already satisfied)
                if (has_complex_rops) {
                    const int cbeg = prop_to_complex_offsets_[pidx];
                    const int cend = prop_to_complex_offsets_[pidx + 1];
                    for (int idx = cbeg; idx < cend; ++idx) {
                        const int ri = prop_to_complex_data_[static_cast<std::size_t>(idx)];
                        const std::size_t ridx = static_cast<std::size_t>(ri);
                        if (rop_fired_[ridx] == eval_id_ || is_rop_group_done(ridx)) continue;
                        const int pre_len = rop_pre_offsets_[ridx + 1] - rop_pre_offsets_[ridx];
                        if (watch_pos_[ridx] < pre_len) continue;
                        if (eval_relaxed_cond(rop_extra_cond_[ridx]) &&
                            (rop_extra_cond2_[ridx] < 0 ||
                             eval_relaxed_cond(rop_extra_cond2_[ridx]))) {
                            rop_fired_[ridx] = eval_id_;
                            ready_ops_.push_back(ri);
                        }
                    }
                }

                // Drain ready_ops_
                if (!ready_ops_.empty()) {
                    for (int ri : ready_ops_) {
                        fire_rop_at_layer(ri, layer);
                        if (!run_rpg_to_fixpoint && remaining_goals == 0 && extra_goal_sat) break;
                    }
                    ready_ops_.clear();
                    if (!run_rpg_to_fixpoint && remaining_goals == 0 && extra_goal_sat) break;
                }
            }
            cur_layer_.clear();
        }
    }

    // Sound post-fixpoint RPG-filtered irreversible-resource supply-demand dead-end check:
    // Every unsatisfied dependent goal in pool P_k requires an RPG-reachable operator that
    // unconditionally consumes (requires & deletes) a currently-true never-added fact r in P_k.
    if (run_rpg_to_fixpoint) {
        const int n_facts = task_.num_facts;
        for (std::size_t pk = 0; pk < nr_pools_.size(); ++pk) {
            const int dem = pool_demands[pk];
            const auto& pool = nr_pools_[pk];
            if (dem <= 0 || !pool.need_rpg_fixpoint) continue;
            int rpg_supply = 0;
            for (std::size_t ri = 0; ri < pool.resources.size(); ++ri) {
                if (!ws.test(pool.resources[ri])) continue;
                // O(1) common-precondition fast reject (e.g. carrying(bob, s) unreachable -> skip all ops!)
                bool cpre_ok = true;
                const int cbeg = pool.res_cpre_offsets[ri];
                const int cend = pool.res_cpre_offsets[ri + 1];
                for (int ci = cbeg; ci < cend; ++ci) {
                    if (settled_[static_cast<std::size_t>(pool.res_cpre_data[static_cast<std::size_t>(ci)])] != eval_id_) {
                        cpre_ok = false;
                        break;
                    }
                }
                if (!cpre_ok) continue;

                const int obeg = pool.res_ops_offsets[ri];
                const int oend = pool.res_ops_offsets[ri + 1];
                const int cap_w = pool.res_wmax[ri];
                int best_w = 0;
                for (int oi = obeg; oi < oend; ++oi) {
                    const auto& co = pool.res_ops[static_cast<std::size_t>(oi)];
                    const auto& op = task_.operators[static_cast<std::size_t>(co.op_id)];
                    bool reachable = true;
                    for (int pf : op.pos_pre) {
                        if (settled_[static_cast<std::size_t>(pf)] != eval_id_) {
                            reachable = false;
                            break;
                        }
                    }
                    if (!reachable) continue;
                    for (int nf : op.neg_pre) {
                        const int slot = fact_to_neg_slot_[static_cast<std::size_t>(nf)];
                        if (slot >= 0 && settled_[static_cast<std::size_t>(n_facts + slot)] != eval_id_) {
                            reachable = false;
                            break;
                        }
                    }
                    if (!reachable) continue;
                    int cnt = 0;
                    for (int gi = co.dep_goals_beg; gi < co.dep_goals_end; ++gi) {
                        if (!ws.test(pool.op_dep_goals_data[static_cast<std::size_t>(gi)])) ++cnt;
                    }
                    if (cnt > best_w) {
                        best_w = cnt;
                        if (best_w >= cap_w) break;
                    }
                }
                rpg_supply += best_w;
                if (rpg_supply >= dem) break;
            }
            if (rpg_supply < dem) {
                return DEAD_END;
            }
        }
    }

    // Backward relaxed-plan extraction (h_FF + preferred operators)
    goal_queue_.clear();
    auto enqueue_prop = [&](int p) {
        if (p < 0 || p >= num_props_) return;
        const std::size_t idx = static_cast<std::size_t>(p);
        if (fact_marked_[idx] != eval_id_) {
            fact_marked_[idx] = eval_id_;
            goal_queue_.push_back(p);
        }
    };

    for (int g : goal_props_) {
        enqueue_prop(g);
    }
    if (task_.goal_extra_cond >= 0) {
        witness_scratch_.clear();
        collect_relaxed_witnesses(task_.goal_extra_cond, witness_scratch_);
        for (int w : witness_scratch_) {
            enqueue_prop(w);
        }
        if (goal_queue_.size() > 1) {
            std::sort(goal_queue_.begin(), goal_queue_.end(), [&](int a, int b) {
                const int fa = fact_supporter_count_[static_cast<std::size_t>(a)];
                const int fb = fact_supporter_count_[static_cast<std::size_t>(b)];
                if (fa != fb) return fa < fb;
                return a < b;
            });
        }
    }

    int h_len = 0;
    int nr_conflicts = 0;
    if (out_rp_ops) rp_order_scratch_.clear();

    auto charge_nr_del = [&](int f) {
        const std::size_t fidx = static_cast<std::size_t>(f);
        if (nr_consumed_stamp_[fidx] == eval_id_) {
            ++nr_conflicts;
        } else {
            nr_consumed_stamp_[fidx] = eval_id_;
        }
    };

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

    for (std::size_t qi = 0; qi < goal_queue_.size(); ++qi) {
        const int p = goal_queue_[qi];
        const std::size_t pidx = static_cast<std::size_t>(p);
        if (use_h_add_ ? (fact_cost_[pidx] <= 0) : (fact_layer_[pidx] <= 0)) continue;

        const int rop_id = best_supporter_[pidx];
        if (rop_id < 0) continue;

        const std::size_t ridx = static_cast<std::size_t>(rop_id);
        if (!rop_is_axiom_[ridx]) {
            const int op_id = rop_parent_op_[ridx];
            const std::size_t oidx = static_cast<std::size_t>(op_id);
            const auto& op = task_.operators[oidx];
            if (!exact_ce_pref_) {
                if (op_used_[oidx] != eval_id_) {
                    op_used_[oidx] = eval_id_;
                    h_len += 1;

                    const bool is_app = task_.is_applicable(op, ws);
                    if (is_app) {
                        out_pref_ops.push_back(op_id);
                    }
                    if (out_rp_ops) {
                        const std::int64_t ord =
                            is_app ? 0LL : (use_h_add_ ? fact_cost_[pidx]
                                                       : static_cast<std::int64_t>(fact_layer_[pidx]));
                        rp_order_scratch_.emplace_back(ord, op_id);
                    }
                }
            } else {
                const bool first_op = (op_used_[oidx] != eval_id_);
                if (first_op) {
                    op_used_[oidx] = eval_id_;
                    h_len += 1;
                }
                const int ce_idx = rop_ce_idx_[ridx];
                bool fires_now = false;
                if (op_pref_marked_[oidx] != eval_id_) {
                    fires_now = task_.is_applicable(op, ws) &&
                                (ce_idx < 0 ||
                                 ce_cond_holds(op.cond_effects[static_cast<std::size_t>(ce_idx)]));
                    if (fires_now) {
                        op_pref_marked_[oidx] = eval_id_;
                        out_pref_ops.push_back(op_id);
                    }
                } else {
                    fires_now = true;
                }
                if (first_op && out_rp_ops) {
                    const std::int64_t ord =
                        fires_now ? 0LL : (use_h_add_ ? fact_cost_[pidx]
                                                      : static_cast<std::int64_t>(fact_layer_[pidx]));
                    rp_order_scratch_.emplace_back(ord, op_id);
                }
            }
        }

        if (rop_extracted_[ridx] != eval_id_) {
            rop_extracted_[ridx] = eval_id_;

            if (!rop_is_axiom_[ridx]) {
                const int op_id = rop_parent_op_[ridx];
                if (op_id >= 0) {
                    const std::size_t oidx = static_cast<std::size_t>(op_id);
                    if (op_nr_consumed_stamp_[oidx] != eval_id_) {
                        op_nr_consumed_stamp_[oidx] = eval_id_;
                        const int ubeg = op_uncond_nr_del_offsets_[oidx];
                        const int uend = op_uncond_nr_del_offsets_[oidx + 1];
                        for (int idx = ubeg; idx < uend; ++idx) {
                            charge_nr_del(
                                op_uncond_nr_del_data_[static_cast<std::size_t>(idx)]);
                        }
                    }
                }
                const int cbeg = rop_ce_nr_del_offsets_[ridx];
                const int cend = rop_ce_nr_del_offsets_[ridx + 1];
                for (int idx = cbeg; idx < cend; ++idx) {
                    charge_nr_del(rop_ce_nr_del_data_[static_cast<std::size_t>(idx)]);
                }
            }

            const int pbeg = rop_pre_offsets_[ridx];
            const int pend = rop_pre_offsets_[ridx + 1];
            for (int idx = pbeg; idx < pend; ++idx) {
                enqueue_prop(rop_pre_data_[static_cast<std::size_t>(idx)]);
            }
            if (rop_extra_cond_[ridx] >= 0) {
                witness_scratch_.clear();
                collect_relaxed_witnesses(rop_extra_cond_[ridx], witness_scratch_);
                if (rop_extra_cond2_[ridx] >= 0) {
                    collect_relaxed_witnesses(rop_extra_cond2_[ridx], witness_scratch_);
                }
                for (int w : witness_scratch_) {
                    enqueue_prop(w);
                }
            }
        }
    }

    if (out_rp_ops && !rp_order_scratch_.empty()) {
        std::sort(rp_order_scratch_.begin(), rp_order_scratch_.end());
        out_rp_ops->reserve(rp_order_scratch_.size());
        for (const auto& [_, op_id] : rp_order_scratch_) {
            out_rp_ops->push_back(op_id);
        }
    }

    if (h_len == 0 && nr_conflicts == 0) {
        return 1.0;
    }
    return static_cast<double>(
        static_cast<std::int64_t>(h_len) + 2LL * static_cast<std::int64_t>(nr_conflicts));
}

} // namespace autoplan
