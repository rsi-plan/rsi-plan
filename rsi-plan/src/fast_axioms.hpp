#pragma once

#include "task.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace autoplan {

// Watch-list / counter-based stratified fixpoint axiom evaluator (Thiébaux et al. 2005 /
// Fast Downward) with exact incremental DRed (Delete-and-Rederive, Gupta et al. 1993) maintenance
// for parent -> child transitions. Computes the exact same stratified least fixpoint as
// Task::evaluate_axioms(ws).
class FastAxiomEvaluator {
public:
    explicit FastAxiomEvaluator(const Task& task, bool enable_incremental = true)
        : task_(task) {
        if (!task_.has_axioms()) return;
        active_ = true;
        const int nf = std::max(0, task_.num_facts);
        const std::size_t nwords = static_cast<std::size_t>((nf + 63) / 64);
        const std::size_t nstrata = task_.strata_axioms.size();
        strata_.resize(nstrata);

        std::size_t total_axioms = 0;
        for (const auto& raw : task_.strata_axioms) total_axioms += raw.size();
        const bool build_inc =
            enable_incremental && nf > 0 && nf <= 100000 && total_axioms <= 200000;

        for (std::size_t s = 0; s < nstrata; ++s) {
            const auto& raw = task_.strata_axioms[s];
            auto& st = strata_[s];
            st.recursive =
                (s < task_.stratum_is_recursive.size()) ? task_.stratum_is_recursive[s] : false;

            bool has_extra = false;
            for (const Axiom& ax : raw) {
                if (ax.extra_cond >= 0) {
                    has_extra = true;
                    break;
                }
            }
            if (build_inc) {
                for (const Axiom& ax : raw) {
                    if (ax.head_fact_id >= 0 && ax.head_fact_id < nf) {
                        st.stratum_heads.push_back(ax.head_fact_id);
                    }
                }
                std::sort(st.stratum_heads.begin(), st.stratum_heads.end());
                st.stratum_heads.erase(std::unique(st.stratum_heads.begin(), st.stratum_heads.end()),
                                       st.stratum_heads.end());
            }
            if (has_extra || raw.size() <= 16) {
                st.use_fallback = true;
                continue;
            }

            st.watch_mask.assign(nwords, 0ULL);
            std::vector<int> deg(static_cast<std::size_t>(nf), 0);
            std::vector<std::vector<int>> dedup_pos(raw.size());

            for (std::size_t i = 0; i < raw.size(); ++i) {
                const Axiom& ax = raw[i];
                if (ax.head_fact_id < 0 || ax.head_fact_id >= nf) continue;
                if (ax.pos_cond.empty()) {
                    st.zero_pos_indices.push_back(static_cast<int>(i));
                    continue;
                }
                auto& dp = dedup_pos[i];
                dp = ax.pos_cond;
                if (dp.size() > 1) {
                    std::sort(dp.begin(), dp.end());
                    dp.erase(std::unique(dp.begin(), dp.end()), dp.end());
                }
                bool bad = false;
                for (int f : dp) {
                    if (f < 0 || f >= nf) {
                        bad = true;
                        break;
                    }
                }
                if (bad) {
                    dp.clear();
                    continue;
                }
                st.rule_head.push_back(ax.head_fact_id);
                st.rule_raw_idx.push_back(static_cast<int>(i));
                st.rule_pos_cnt.push_back(static_cast<int>(dp.size()));
                for (int f : dp) {
                    ++deg[static_cast<std::size_t>(f)];
                    st.watch_mask[static_cast<std::size_t>(f >> 6)] |= (1ULL << (f & 63));
                }
            }

            st.watch_off.assign(static_cast<std::size_t>(nf + 1), 0);
            for (int f = 0; f < nf; ++f) {
                st.watch_off[static_cast<std::size_t>(f + 1)] =
                    st.watch_off[static_cast<std::size_t>(f)] + deg[static_cast<std::size_t>(f)];
            }
            st.watch_dat.resize(static_cast<std::size_t>(st.watch_off.back()));
            std::vector<int> cur = st.watch_off;
            int rid = 0;
            for (std::size_t i = 0; i < raw.size(); ++i) {
                if (dedup_pos[i].empty()) continue;
                for (int f : dedup_pos[i]) {
                    st.watch_dat[static_cast<std::size_t>(cur[static_cast<std::size_t>(f)]++)] =
                        rid;
                }
                ++rid;
            }
            st.unsat = st.rule_pos_cnt;

            if (build_inc) {
                st.inc_ready = true;
                const int n_heads = static_cast<int>(st.stratum_heads.size());
                st.head_to_local.assign(static_cast<std::size_t>(nf), -1);
                for (int li = 0; li < n_heads; ++li) {
                    st.head_to_local[static_cast<std::size_t>(st.stratum_heads[static_cast<std::size_t>(li)])] = li;
                }

                // head -> raw axiom indices
                st.head_rules_off.assign(static_cast<std::size_t>(n_heads + 1), 0);
                for (std::size_t i = 0; i < raw.size(); ++i) {
                    const int h = raw[i].head_fact_id;
                    if (h < 0 || h >= nf) continue;
                    const int li = st.head_to_local[static_cast<std::size_t>(h)];
                    if (li >= 0) ++st.head_rules_off[static_cast<std::size_t>(li + 1)];
                }
                for (int li = 0; li < n_heads; ++li) {
                    st.head_rules_off[static_cast<std::size_t>(li + 1)] +=
                        st.head_rules_off[static_cast<std::size_t>(li)];
                }
                st.head_rules_dat.resize(static_cast<std::size_t>(st.head_rules_off.back()));
                {
                    std::vector<int> hc = st.head_rules_off;
                    for (std::size_t i = 0; i < raw.size(); ++i) {
                        const int h = raw[i].head_fact_id;
                        if (h < 0 || h >= nf) continue;
                        const int li = st.head_to_local[static_cast<std::size_t>(h)];
                        if (li >= 0) {
                            st.head_rules_dat[static_cast<std::size_t>(hc[static_cast<std::size_t>(li)]++)] =
                                static_cast<int>(i);
                        }
                    }
                }

                // fact -> unique dependent heads (pos and neg)
                std::vector<std::vector<int>> pos_dh(static_cast<std::size_t>(nf));
                std::vector<std::vector<int>> neg_dh(static_cast<std::size_t>(nf));
                std::vector<int> pos_w_deg(static_cast<std::size_t>(nf), 0);
                std::vector<int> neg_w_deg(static_cast<std::size_t>(nf), 0);

                for (std::size_t i = 0; i < raw.size(); ++i) {
                    const Axiom& ax = raw[i];
                    const int h = ax.head_fact_id;
                    if (h < 0 || h >= nf) continue;
                    for (int f : ax.pos_cond) {
                        if (f >= 0 && f < nf) {
                            pos_dh[static_cast<std::size_t>(f)].push_back(h);
                            ++pos_w_deg[static_cast<std::size_t>(f)];
                        }
                    }
                    for (int f : ax.neg_cond) {
                        if (f >= 0 && f < nf) {
                            neg_dh[static_cast<std::size_t>(f)].push_back(h);
                            ++neg_w_deg[static_cast<std::size_t>(f)];
                        }
                    }
                }

                auto pack_unique_csr = [&](std::vector<std::vector<int>>& vecs,
                                           std::vector<int>& off,
                                           std::vector<int>& dat) {
                    off.assign(static_cast<std::size_t>(nf + 1), 0);
                    for (int f = 0; f < nf; ++f) {
                        auto& v = vecs[static_cast<std::size_t>(f)];
                        if (v.size() > 1) {
                            std::sort(v.begin(), v.end());
                            v.erase(std::unique(v.begin(), v.end()), v.end());
                        }
                        off[static_cast<std::size_t>(f + 1)] =
                            off[static_cast<std::size_t>(f)] + static_cast<int>(v.size());
                    }
                    dat.reserve(static_cast<std::size_t>(off.back()));
                    for (int f = 0; f < nf; ++f) {
                        const auto& v = vecs[static_cast<std::size_t>(f)];
                        dat.insert(dat.end(), v.begin(), v.end());
                    }
                };
                pack_unique_csr(pos_dh, st.pos_dep_heads_off, st.pos_dep_heads_dat);
                pack_unique_csr(neg_dh, st.neg_dep_heads_off, st.neg_dep_heads_dat);

                if (st.recursive) {
                    st.pos_watch_rules_off.assign(static_cast<std::size_t>(nf + 1), 0);
                    st.neg_watch_rules_off.assign(static_cast<std::size_t>(nf + 1), 0);
                    for (int f = 0; f < nf; ++f) {
                        st.pos_watch_rules_off[static_cast<std::size_t>(f + 1)] =
                            st.pos_watch_rules_off[static_cast<std::size_t>(f)] +
                            pos_w_deg[static_cast<std::size_t>(f)];
                        st.neg_watch_rules_off[static_cast<std::size_t>(f + 1)] =
                            st.neg_watch_rules_off[static_cast<std::size_t>(f)] +
                            neg_w_deg[static_cast<std::size_t>(f)];
                    }
                    st.pos_watch_rules_dat.resize(
                        static_cast<std::size_t>(st.pos_watch_rules_off.back()));
                    st.neg_watch_rules_dat.resize(
                        static_cast<std::size_t>(st.neg_watch_rules_off.back()));
                    std::vector<int> pc = st.pos_watch_rules_off;
                    std::vector<int> nc = st.neg_watch_rules_off;
                    for (std::size_t i = 0; i < raw.size(); ++i) {
                        const Axiom& ax = raw[i];
                        if (ax.head_fact_id < 0 || ax.head_fact_id >= nf) continue;
                        for (int f : ax.pos_cond) {
                            if (f >= 0 && f < nf) {
                                st.pos_watch_rules_dat[static_cast<std::size_t>(
                                    pc[static_cast<std::size_t>(f)]++)] = static_cast<int>(i);
                            }
                        }
                        for (int f : ax.neg_cond) {
                            if (f >= 0 && f < nf) {
                                st.neg_watch_rules_dat[static_cast<std::size_t>(
                                    nc[static_cast<std::size_t>(f)]++)] = static_cast<int>(i);
                            }
                        }
                    }
                }
            }
        }

        if (build_inc) {
            inc_enabled_ = true;
            fact_stamp_.assign(static_cast<std::size_t>(nf), 0);
            head_stamp_.assign(static_cast<std::size_t>(nf), 0);
            del_stamp_.assign(static_cast<std::size_t>(nf), 0);
            delta_pos_.reserve(64);
            delta_neg_.reserve(64);
            dirty_heads_.reserve(64);
            del_list_.reserve(64);
            add_q_.reserve(64);
            newly_true_.reserve(64);
        }
        queue_.reserve(static_cast<std::size_t>(nf));
    }

    bool is_active() const noexcept { return active_; }
    bool is_incremental_enabled() const noexcept { return inc_enabled_; }

    void evaluate(WorkingState& ws) const {
        if (!active_) return;
        ws.clear_range(task_.num_base_facts, task_.num_facts);

        const int nf = task_.num_facts;
        const std::size_t nwords = ws.words.size();

        auto neg_holds = [&](const Axiom& ax) -> bool {
            for (int f : ax.neg_cond) {
                if (ws.test(f)) return false;
            }
            return true;
        };

        auto full_holds = [&](const Axiom& ax) -> bool {
            for (int f : ax.pos_cond) {
                if (!ws.test(f)) return false;
            }
            for (int f : ax.neg_cond) {
                if (ws.test(f)) return false;
            }
            if (ax.extra_cond >= 0 && !task_.eval_cond_node(ax.extra_cond, ws)) {
                return false;
            }
            return true;
        };

        for (std::size_t s = 0; s < strata_.size(); ++s) {
            const auto& raw = task_.strata_axioms[s];
            const auto& st = strata_[s];
            if (st.use_fallback) {
                if (!st.recursive) {
                    for (const Axiom& ax : raw) {
                        if (!ws.test(ax.head_fact_id) && full_holds(ax)) {
                            ws.set(ax.head_fact_id);
                        }
                    }
                } else {
                    bool changed = true;
                    while (changed) {
                        changed = false;
                        for (const Axiom& ax : raw) {
                            if (!ws.test(ax.head_fact_id) && full_holds(ax)) {
                                ws.set(ax.head_fact_id);
                                changed = true;
                            }
                        }
                    }
                }
                continue;
            }

            // 1. Evaluate zero-pos-cond rules first (neg_cond only references strictly lower strata).
            for (int idx : st.zero_pos_indices) {
                const Axiom& ax = raw[static_cast<std::size_t>(idx)];
                if (!ws.test(ax.head_fact_id) && neg_holds(ax)) {
                    ws.set(ax.head_fact_id);
                }
            }

            // 2. Seed queue once with every currently true fact watched in this stratum.
            queue_.clear();
            dirty_.clear();
            const std::size_t wm_sz = std::min(nwords, st.watch_mask.size());
            for (std::size_t w = 0; w < wm_sz; ++w) {
                std::uint64_t bits = ws.words[w] & st.watch_mask[w];
                const int base = static_cast<int>(w) << 6;
                while (bits != 0ULL) {
                    const int b = std::countr_zero(bits);
                    bits &= (bits - 1ULL);
                    const int f = base + b;
                    if (f < nf) queue_.push_back(f);
                }
            }

            // 3. Counter-driven fixpoint propagation.
            auto& unsat = st.unsat;
            std::size_t qhead = 0;
            while (qhead < queue_.size()) {
                const int f = queue_[qhead++];
                const int beg = st.watch_off[static_cast<std::size_t>(f)];
                const int end = st.watch_off[static_cast<std::size_t>(f + 1)];
                for (int k = beg; k < end; ++k) {
                    const int rid = st.watch_dat[static_cast<std::size_t>(k)];
                    const std::size_t ridx = static_cast<std::size_t>(rid);
                    const int h = st.rule_head[ridx];
                    if (ws.test(h)) continue;
                    int& u = unsat[ridx];
                    if (u == st.rule_pos_cnt[ridx]) dirty_.push_back(rid);
                    if (--u == 0) {
                        const Axiom& ax = raw[static_cast<std::size_t>(st.rule_raw_idx[ridx])];
                        if (neg_holds(ax)) {
                            ws.set(h);
                            if (st.watch_off[static_cast<std::size_t>(h + 1)] >
                                st.watch_off[static_cast<std::size_t>(h)]) {
                                queue_.push_back(h);
                            }
                        }
                    }
                }
            }

            for (int rid : dirty_) {
                const std::size_t ridx = static_cast<std::size_t>(rid);
                unsat[ridx] = st.rule_pos_cnt[ridx];
            }
        }
    }

    // Exact incremental DRed (Delete-and-Rederive) maintenance given:
    //  - parent_ws: exact evaluated state (base + derived facts)
    //  - child_ws:  base facts ALREADY updated to the child state, and derived facts [num_base, num_facts)
    //               initialized identically to parent_ws!
    //  - changed_base_facts: superset of base fact IDs that differ between parent_ws and child_ws.
    void evaluate_incremental(const WorkingState& parent_ws,
                              WorkingState& child_ws,
                              const std::vector<int>& changed_base_facts) const {
        if (!active_) return;
        const int n_base = task_.num_base_facts;
        if (!inc_enabled_ ||
            changed_base_facts.size() * 4ULL >= static_cast<std::size_t>(std::max(1, n_base))) {
            evaluate(child_ws);
            return;
        }

        const int nf = task_.num_facts;
        if (fact_stamp_id_ >= std::numeric_limits<int>::max() - 4) {
            std::fill(fact_stamp_.begin(), fact_stamp_.end(), 0);
            fact_stamp_id_ = 1;
        } else {
            ++fact_stamp_id_;
        }
        const int fstamp = fact_stamp_id_;

        delta_pos_.clear();
        delta_neg_.clear();
        for (int f : changed_base_facts) {
            if (f < 0 || f >= n_base) continue;
            const std::size_t uf = static_cast<std::size_t>(f);
            if (fact_stamp_[uf] == fstamp) continue;
            fact_stamp_[uf] = fstamp;
            const bool old_v = parent_ws.test(f);
            const bool new_v = child_ws.test(f);
            if (new_v != old_v) {
                if (new_v) delta_pos_.push_back(f);
                else delta_neg_.push_back(f);
            }
        }
        if (delta_pos_.empty() && delta_neg_.empty()) {
            return;
        }

        auto rule_holds_plain = [&](const Axiom& ax) -> bool {
            for (int f : ax.pos_cond) {
                if (!child_ws.test(f)) return false;
            }
            for (int f : ax.neg_cond) {
                if (child_ws.test(f)) return false;
            }
            return true;
        };

        auto rule_holds_full = [&](const Axiom& ax) -> bool {
            for (int f : ax.pos_cond) {
                if (!child_ws.test(f)) return false;
            }
            for (int f : ax.neg_cond) {
                if (child_ws.test(f)) return false;
            }
            if (ax.extra_cond >= 0 && !task_.eval_cond_node(ax.extra_cond, child_ws)) {
                return false;
            }
            return true;
        };

        for (std::size_t s = 0; s < strata_.size(); ++s) {
            const auto& raw = task_.strata_axioms[s];
            const auto& st = strata_[s];

            if (st.use_fallback || !st.inc_ready) {
                for (int h : st.stratum_heads) {
                    child_ws.clear(h);
                }
                if (!st.recursive) {
                    for (const Axiom& ax : raw) {
                        if (!child_ws.test(ax.head_fact_id) && rule_holds_full(ax)) {
                            child_ws.set(ax.head_fact_id);
                        }
                    }
                } else {
                    bool changed = true;
                    while (changed) {
                        changed = false;
                        for (const Axiom& ax : raw) {
                            if (!child_ws.test(ax.head_fact_id) && rule_holds_full(ax)) {
                                child_ws.set(ax.head_fact_id);
                                changed = true;
                            }
                        }
                    }
                }
                for (int h : st.stratum_heads) {
                    const bool old_v = parent_ws.test(h);
                    const bool new_v = child_ws.test(h);
                    if (new_v != old_v) {
                        if (new_v) delta_pos_.push_back(h);
                        else delta_neg_.push_back(h);
                    }
                }
                continue;
            }

            if (!st.recursive) {
                // Non-recursive stratum: re-evaluate only heads whose body facts changed in the
                // direction that could flip the head's truth value.
                if (head_stamp_id_ >= std::numeric_limits<int>::max() - 4) {
                    std::fill(head_stamp_.begin(), head_stamp_.end(), 0);
                    head_stamp_id_ = 1;
                } else {
                    ++head_stamp_id_;
                }
                const int hstamp = head_stamp_id_;
                dirty_heads_.clear();

                for (int f : delta_pos_) {
                    const std::size_t uf = static_cast<std::size_t>(f);
                    for (int k = st.pos_dep_heads_off[uf]; k < st.pos_dep_heads_off[uf + 1]; ++k) {
                        const int h = st.pos_dep_heads_dat[static_cast<std::size_t>(k)];
                        if (!child_ws.test(h) && head_stamp_[static_cast<std::size_t>(h)] != hstamp) {
                            head_stamp_[static_cast<std::size_t>(h)] = hstamp;
                            dirty_heads_.push_back(h);
                        }
                    }
                    for (int k = st.neg_dep_heads_off[uf]; k < st.neg_dep_heads_off[uf + 1]; ++k) {
                        const int h = st.neg_dep_heads_dat[static_cast<std::size_t>(k)];
                        if (child_ws.test(h) && head_stamp_[static_cast<std::size_t>(h)] != hstamp) {
                            head_stamp_[static_cast<std::size_t>(h)] = hstamp;
                            dirty_heads_.push_back(h);
                        }
                    }
                }
                for (int f : delta_neg_) {
                    const std::size_t uf = static_cast<std::size_t>(f);
                    for (int k = st.pos_dep_heads_off[uf]; k < st.pos_dep_heads_off[uf + 1]; ++k) {
                        const int h = st.pos_dep_heads_dat[static_cast<std::size_t>(k)];
                        if (child_ws.test(h) && head_stamp_[static_cast<std::size_t>(h)] != hstamp) {
                            head_stamp_[static_cast<std::size_t>(h)] = hstamp;
                            dirty_heads_.push_back(h);
                        }
                    }
                    for (int k = st.neg_dep_heads_off[uf]; k < st.neg_dep_heads_off[uf + 1]; ++k) {
                        const int h = st.neg_dep_heads_dat[static_cast<std::size_t>(k)];
                        if (!child_ws.test(h) && head_stamp_[static_cast<std::size_t>(h)] != hstamp) {
                            head_stamp_[static_cast<std::size_t>(h)] = hstamp;
                            dirty_heads_.push_back(h);
                        }
                    }
                }

                for (int h : dirty_heads_) {
                    const int li = st.head_to_local[static_cast<std::size_t>(h)];
                    bool new_v = false;
                    if (li >= 0) {
                        const int beg = st.head_rules_off[static_cast<std::size_t>(li)];
                        const int end = st.head_rules_off[static_cast<std::size_t>(li + 1)];
                        for (int k = beg; k < end; ++k) {
                            const int ri = st.head_rules_dat[static_cast<std::size_t>(k)];
                            if (rule_holds_plain(raw[static_cast<std::size_t>(ri)])) {
                                new_v = true;
                                break;
                            }
                        }
                    }
                    const bool old_v = parent_ws.test(h);
                    if (new_v != old_v) {
                        if (new_v) {
                            child_ws.set(h);
                            delta_pos_.push_back(h);
                        } else {
                            child_ws.clear(h);
                            delta_neg_.push_back(h);
                        }
                    }
                }
                continue;
            }

            // Recursive stratum: exact DRed (Delete-and-Rederive).
            if (del_stamp_id_ >= std::numeric_limits<int>::max() - 4) {
                std::fill(del_stamp_.begin(), del_stamp_.end(), 0);
                del_stamp_id_ = 1;
            } else {
                ++del_stamp_id_;
            }
            const int dstamp = del_stamp_id_;
            del_list_.clear();

            // Phase 1: Over-delete all currently-true heads transitively reachable from invalidated
            // body literals (delta_neg in pos_cond, or delta_pos in neg_cond).
            for (int f : delta_neg_) {
                const std::size_t uf = static_cast<std::size_t>(f);
                for (int k = st.pos_dep_heads_off[uf]; k < st.pos_dep_heads_off[uf + 1]; ++k) {
                    const int h = st.pos_dep_heads_dat[static_cast<std::size_t>(k)];
                    if (child_ws.test(h) && del_stamp_[static_cast<std::size_t>(h)] != dstamp) {
                        del_stamp_[static_cast<std::size_t>(h)] = dstamp;
                        child_ws.clear(h);
                        del_list_.push_back(h);
                    }
                }
            }
            for (int f : delta_pos_) {
                const std::size_t uf = static_cast<std::size_t>(f);
                for (int k = st.neg_dep_heads_off[uf]; k < st.neg_dep_heads_off[uf + 1]; ++k) {
                    const int h = st.neg_dep_heads_dat[static_cast<std::size_t>(k)];
                    if (child_ws.test(h) && del_stamp_[static_cast<std::size_t>(h)] != dstamp) {
                        del_stamp_[static_cast<std::size_t>(h)] = dstamp;
                        child_ws.clear(h);
                        del_list_.push_back(h);
                    }
                }
            }
            for (std::size_t di = 0; di < del_list_.size(); ++di) {
                const int u = del_list_[di];
                const std::size_t uu = static_cast<std::size_t>(u);
                for (int k = st.pos_dep_heads_off[uu]; k < st.pos_dep_heads_off[uu + 1]; ++k) {
                    const int v = st.pos_dep_heads_dat[static_cast<std::size_t>(k)];
                    if (child_ws.test(v) && del_stamp_[static_cast<std::size_t>(v)] != dstamp) {
                        del_stamp_[static_cast<std::size_t>(v)] = dstamp;
                        child_ws.clear(v);
                        del_list_.push_back(v);
                    }
                }
            }

            // Phase 2: Seed rederivation from alternative proofs of del_list_ + newly enabled rules.
            add_q_.clear();
            newly_true_.clear();
            auto mark_derived = [&](int h) {
                child_ws.set(h);
                add_q_.push_back(h);
                if (!parent_ws.test(h)) {
                    newly_true_.push_back(h);
                }
            };

            for (int h : del_list_) {
                if (child_ws.test(h)) continue;
                const int li = st.head_to_local[static_cast<std::size_t>(h)];
                if (li < 0) continue;
                const int beg = st.head_rules_off[static_cast<std::size_t>(li)];
                const int end = st.head_rules_off[static_cast<std::size_t>(li + 1)];
                for (int k = beg; k < end; ++k) {
                    const int ri = st.head_rules_dat[static_cast<std::size_t>(k)];
                    if (rule_holds_plain(raw[static_cast<std::size_t>(ri)])) {
                        mark_derived(h);
                        break;
                    }
                }
            }
            for (int f : delta_pos_) {
                const std::size_t uf = static_cast<std::size_t>(f);
                for (int k = st.pos_watch_rules_off[uf]; k < st.pos_watch_rules_off[uf + 1]; ++k) {
                    const int ri = st.pos_watch_rules_dat[static_cast<std::size_t>(k)];
                    const Axiom& ax = raw[static_cast<std::size_t>(ri)];
                    if (!child_ws.test(ax.head_fact_id) && rule_holds_plain(ax)) {
                        mark_derived(ax.head_fact_id);
                    }
                }
            }
            for (int f : delta_neg_) {
                const std::size_t uf = static_cast<std::size_t>(f);
                for (int k = st.neg_watch_rules_off[uf]; k < st.neg_watch_rules_off[uf + 1]; ++k) {
                    const int ri = st.neg_watch_rules_dat[static_cast<std::size_t>(k)];
                    const Axiom& ax = raw[static_cast<std::size_t>(ri)];
                    if (!child_ws.test(ax.head_fact_id) && rule_holds_plain(ax)) {
                        mark_derived(ax.head_fact_id);
                    }
                }
            }

            // Phase 3: Forward least-fixpoint propagation from rederived and newly derived heads.
            for (std::size_t ai = 0; ai < add_q_.size(); ++ai) {
                const int u = add_q_[ai];
                const std::size_t uu = static_cast<std::size_t>(u);
                for (int k = st.pos_watch_rules_off[uu]; k < st.pos_watch_rules_off[uu + 1]; ++k) {
                    const int ri = st.pos_watch_rules_dat[static_cast<std::size_t>(k)];
                    const Axiom& ax = raw[static_cast<std::size_t>(ri)];
                    if (!child_ws.test(ax.head_fact_id) && rule_holds_plain(ax)) {
                        mark_derived(ax.head_fact_id);
                    }
                }
            }

            // Phase 4: Append net changes in stratum s to delta_pos_ / delta_neg_ for higher strata.
            for (int h : del_list_) {
                if (!child_ws.test(h)) {
                    delta_neg_.push_back(h);
                }
            }
            for (int h : newly_true_) {
                delta_pos_.push_back(h);
            }
        }
        (void)nf;
    }

private:
    struct StratumIndex {
        bool recursive = false;
        bool use_fallback = false;
        bool inc_ready = false;
        std::vector<int> stratum_heads;
        std::vector<int> zero_pos_indices;
        std::vector<int> rule_head;
        std::vector<int> rule_raw_idx;
        std::vector<int> rule_pos_cnt;
        std::vector<int> watch_off;
        std::vector<int> watch_dat;
        std::vector<std::uint64_t> watch_mask;
        mutable std::vector<int> unsat;

        // Incremental DRed CSRs
        std::vector<int> head_to_local;
        std::vector<int> head_rules_off;
        std::vector<int> head_rules_dat;
        std::vector<int> pos_dep_heads_off;
        std::vector<int> pos_dep_heads_dat;
        std::vector<int> neg_dep_heads_off;
        std::vector<int> neg_dep_heads_dat;
        std::vector<int> pos_watch_rules_off;
        std::vector<int> pos_watch_rules_dat;
        std::vector<int> neg_watch_rules_off;
        std::vector<int> neg_watch_rules_dat;
    };

    const Task& task_;
    bool active_ = false;
    bool inc_enabled_ = false;
    std::vector<StratumIndex> strata_;
    mutable std::vector<int> queue_;
    mutable std::vector<int> dirty_;

    // Reusable DRed scratch
    mutable int fact_stamp_id_ = 0;
    mutable int head_stamp_id_ = 0;
    mutable int del_stamp_id_ = 0;
    mutable std::vector<int> fact_stamp_;
    mutable std::vector<int> head_stamp_;
    mutable std::vector<int> del_stamp_;
    mutable std::vector<int> delta_pos_;
    mutable std::vector<int> delta_neg_;
    mutable std::vector<int> dirty_heads_;
    mutable std::vector<int> del_list_;
    mutable std::vector<int> add_q_;
    mutable std::vector<int> newly_true_;
};

} // namespace autoplan
