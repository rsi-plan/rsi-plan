#include "nogoods.hpp"

#include <algorithm>
#include <bit>
#include <chrono>
#include <limits>
#include <utility>

namespace autoplan {

namespace {

constexpr std::size_t kMaxBaseFacts = 250000;
constexpr std::size_t kMaxRpgOps = 700000;
constexpr int kMaxTotalAtoms = 400000;
constexpr std::size_t kMaxNogoods = 8192;
constexpr std::size_t kMaxNogoodLits = 24;
constexpr std::size_t kMaxInitialCutVars = 64;
constexpr std::size_t kMaxNogoodsPerVar = 384;
constexpr int kMaxAtomIdxDomain = 4096;
constexpr int kMaxTrigAtoms = 32768;

} // namespace

DeadEndNogoodDB::DeadEndNogoodDB(const Task& task,
                                 const FDREncoder& fdr,
                                 ResourceGuard& guard,
                                 bool allow_positive_axioms)
    : task_(task),
      fdr_(fdr),
      guard_(guard),
      num_vars_(fdr.num_vars()),
      words_per_state_(std::max(1, fdr.words_per_state())) {
    if (num_vars_ > 0) {
        var_to_nogoods_.resize(static_cast<std::size_t>(num_vars_));
        var_ds_cache_.resize(static_cast<std::size_t>(num_vars_), 1);
        for (int v = 0; v < num_vars_; ++v) {
            var_ds_cache_[static_cast<std::size_t>(v)] = std::max(1, fdr_.var_domain_size(v));
        }
        init_fast_layout();
    }
    if (task_.has_extra_conds() ||
        num_vars_ <= 0 || task_.num_base_facts <= 0 ||
        static_cast<std::size_t>(task_.num_facts) > kMaxBaseFacts ||
        task_.operators.empty()) {
        return;
    }

    const int n_base = task_.num_base_facts;
    if (task_.has_axioms()) {
        if (!allow_positive_axioms || task_.num_facts <= n_base) {
            return;
        }
        // Soundness gate for virtual-derived-atom RPG nogoods:
        //   - No extra_cond on any axiom (Task::has_extra_conds() checks goals/ops/CEs only).
        //   - Every axiom head is a derived fact in [n_base, num_facts).
        //   - No negated derived facts in axioms, operators, conditional effects, or goals.
        std::size_t total_axioms = 0;
        for (const auto& stratum : task_.strata_axioms) {
            total_axioms += stratum.size();
            for (const auto& ax : stratum) {
                if (ax.extra_cond >= 0) return;
                if (ax.head_fact_id < n_base || ax.head_fact_id >= task_.num_facts) return;
                for (int f : ax.pos_cond) {
                    if (f < 0 || f >= task_.num_facts) return;
                }
                for (int f : ax.neg_cond) {
                    if (f < 0 || f >= n_base) return;
                }
            }
        }
        for (const auto& op : task_.operators) {
            for (int f : op.neg_pre) {
                if (f < 0 || f >= n_base) return;
            }
            for (const auto& ce : op.cond_effects) {
                for (int f : ce.neg_cond) {
                    if (f < 0 || f >= n_base) return;
                }
            }
        }
        std::size_t est_rops = task_.operators.size() + total_axioms;
        for (const auto& op : task_.operators) est_rops += op.cond_effects.size();
        if (est_rops > kMaxRpgOps) return;

        for (int f : task_.goal_pos) {
            if (f < 0 || f >= task_.num_facts) return;
        }
        for (int f : task_.goal_neg) {
            if (f < 0 || f >= n_base) return;
            const int v = fdr_.fact_to_var(f);
            if (fdr_.var_domain_size(v) != 2) return;
        }
        if (task_.goal_pos.empty() && task_.goal_neg.empty()) return;

        has_positive_axioms_ = true;
        eligible_ = true;
        return;
    }

    std::size_t est_rops = task_.operators.size();
    for (const auto& op : task_.operators) est_rops += op.cond_effects.size();
    if (est_rops > kMaxRpgOps) return;

    // Require every goal literal to map cleanly to an FDR atom
    for (int f : task_.goal_pos) {
        if (f < 0 || f >= n_base) return;
    }
    for (int f : task_.goal_neg) {
        if (f < 0 || f >= n_base) return;
        const int v = fdr_.fact_to_var(f);
        if (fdr_.var_domain_size(v) != 2) return;
    }
    if (task_.goal_pos.empty() && task_.goal_neg.empty()) return;

    eligible_ = true;
}

void DeadEndNogoodDB::init_fast_layout() {
    fast_layout_ok_ = false;
    if (num_vars_ <= 0 || words_per_state_ <= 0) return;

    var_word_idx_.resize(static_cast<std::size_t>(num_vars_), 0);
    var_bit_shift_.resize(static_cast<std::size_t>(num_vars_), 0);
    var_bit_mask_.resize(static_cast<std::size_t>(num_vars_), 0ULL);

    int word_idx = 0;
    int bit_offset = 0;
    bool ok = true;
    for (int v = 0; v < num_vars_; ++v) {
        const std::uint64_t ds = static_cast<std::uint64_t>(var_ds_cache_[static_cast<std::size_t>(v)]);
        const int bw = std::max(1, static_cast<int>(std::bit_width(ds - 1ULL)));
        if (bw >= 31) {
            ok = false;
            break;
        }
        if (bit_offset + bw > 64) {
            ++word_idx;
            bit_offset = 0;
        }
        const std::size_t uv = static_cast<std::size_t>(v);
        const std::uint64_t m = (1ULL << bw) - 1ULL;
        var_word_idx_[uv] = word_idx;
        var_bit_shift_[uv] = static_cast<std::uint8_t>(bit_offset);
        var_bit_mask_[uv] = m;
        bit_offset += bw;
    }
    if (!ok || word_idx + 1 != words_per_state_) {
        var_word_idx_.clear();
        var_bit_shift_.clear();
        var_bit_mask_.clear();
        return;
    }

    // Runtime soundness verification against fdr_.read_var_packed() for every single variable.
    std::vector<std::uint64_t> probe(static_cast<std::size_t>(words_per_state_), 0ULL);
    for (int v = 0; v < num_vars_; ++v) {
        const std::size_t uv = static_cast<std::size_t>(v);
        const int wi = var_word_idx_[uv];
        const std::uint8_t sh = var_bit_shift_[uv];
        const std::uint64_t m = var_bit_mask_[uv];
        const std::uint64_t shifted = (m << sh);
        if (sh >= 64 || (shifted >> sh) != m) {
            ok = false;
            break;
        }
        probe[static_cast<std::size_t>(wi)] = shifted;
        if (fdr_.read_var_packed(probe.data(), v) != static_cast<int>(m)) {
            ok = false;
            break;
        }
        if (m > 1ULL) {
            probe[static_cast<std::size_t>(wi)] = (1ULL << sh);
            if (fdr_.read_var_packed(probe.data(), v) != 1) {
                ok = false;
                break;
            }
        }
        probe[static_cast<std::size_t>(wi)] = ~shifted;
        if (fdr_.read_var_packed(probe.data(), v) != 0) {
            ok = false;
            break;
        }
        probe[static_cast<std::size_t>(wi)] = 0ULL;
    }
    if (!ok) {
        var_word_idx_.clear();
        var_bit_shift_.clear();
        var_bit_mask_.clear();
        return;
    }
    fast_layout_ok_ = true;
}

void DeadEndNogoodDB::ensure_trigger_atom_map() {
    if (trig_map_built_) return;
    trig_map_built_ = true;
    trig_var_atom_off_.assign(static_cast<std::size_t>(num_vars_), -1);
    total_trig_atoms_ = 0;
    for (int v = 0; v < num_vars_; ++v) {
        const int ds = var_ds_cache_[static_cast<std::size_t>(v)];
        if (ds >= 2 && ds <= kMaxAtomIdxDomain && total_trig_atoms_ + ds <= kMaxTrigAtoms) {
            trig_var_atom_off_[static_cast<std::size_t>(v)] = total_trig_atoms_;
            total_trig_atoms_ += ds;
        }
    }
}

template <typename Fn>
void DeadEndNogoodDB::for_each_clause_bucket(const NogoodClause& cl, Fn&& fn) const {
    for (const auto& lit : cl.lits) {
        const int v = lit.var;
        const int base = (v >= 0 && v < static_cast<int>(trig_var_atom_off_.size()))
                             ? trig_var_atom_off_[static_cast<std::size_t>(v)]
                             : -1;
        if (base >= 0) {
            const int ds = var_ds_cache_[static_cast<std::size_t>(v)];
            if (lit.kind == LitKind::Mask64) {
                const int pc = std::popcount(lit.mask);
                if (pc >= 1 && pc <= 4) {
                    std::uint64_t m = lit.mask;
                    while (m != 0ULL) {
                        const int d = std::countr_zero(m);
                        m &= (m - 1ULL);
                        if (d < ds) fn(true, base + d);
                    }
                    continue;
                }
            } else if (lit.kind == LitKind::ExactVal) {
                const int d = lit.vals[0];
                if (d >= 0 && d < ds) {
                    fn(true, base + d);
                    continue;
                }
            } else if (lit.kind == LitKind::AllowSmall && lit.cnt >= 1 && lit.cnt <= 4) {
                bool all_ok = true;
                for (std::uint8_t i = 0; i < lit.cnt; ++i) {
                    if (lit.vals[i] < 0 || lit.vals[i] >= ds) {
                        all_ok = false;
                        break;
                    }
                }
                if (all_ok) {
                    for (std::uint8_t i = 0; i < lit.cnt; ++i) {
                        fn(true, base + lit.vals[i]);
                    }
                    continue;
                }
            }
        }
        fn(false, v);
    }
}

void DeadEndNogoodDB::register_compiled_clause(int ng_id, std::uint64_t epoch) {
    if (clause_epoch_ < kRecentEpochRingSize ||
        epoch > clause_epoch_ - kRecentEpochRingSize) {
        recent_epoch_ring_[static_cast<std::size_t>(epoch & (kRecentEpochRingSize - 1ULL))] = {
            epoch, static_cast<std::uint32_t>(ng_id)};
    }
    ensure_trigger_atom_map();
    const NogoodClause& cl = nogoods_[static_cast<std::size_t>(ng_id)];

    if (!fast_layout_ok_ || cl.lits.size() > kMaxNogoodLits) {
        // Safe fallback when layout verification didn't hold or clause exceeds stack scratch.
        CompiledClause cc;
        cc.mask0 = 0ULL;
        cc.exp0 = 0ULL;
        cc.epoch = epoch;
        cc.word0 = 0U;
        cc.ng_id = static_cast<std::uint32_t>(ng_id);
        cc.fallback_slow = 1U;
        const int comp_idx = static_cast<int>(compiled_clauses_.size());
        compiled_clauses_.push_back(cc);
        clause_tier_[static_cast<std::size_t>(ng_id)] = 2U;
        clause_tier_pos_[static_cast<std::size_t>(ng_id)] = comp_idx;
        if (epoch > max_gen_epoch_) max_gen_epoch_ = epoch;

        if (atom_gen_triggers_.size() < static_cast<std::size_t>(total_trig_atoms_)) {
            atom_gen_triggers_.resize(static_cast<std::size_t>(total_trig_atoms_));
            atom_gen_ng_ids_.resize(static_cast<std::size_t>(total_trig_atoms_));
        }
        if (var_wide_gen_triggers_.size() < static_cast<std::size_t>(num_vars_)) {
            var_wide_gen_triggers_.resize(static_cast<std::size_t>(num_vars_));
            var_wide_gen_ng_ids_.resize(static_cast<std::size_t>(num_vars_));
        }
        const GenTrigger trig{0ULL, 0ULL, 0U, static_cast<std::uint32_t>(comp_idx)};
        for_each_clause_bucket(cl, [&](bool is_atom, int idx) {
            if (is_atom) {
                atom_gen_triggers_[static_cast<std::size_t>(idx)].push_back(trig);
                atom_gen_ng_ids_[static_cast<std::size_t>(idx)].push_back(ng_id);
            } else {
                var_wide_gen_triggers_[static_cast<std::size_t>(idx)].push_back(trig);
                var_wide_gen_ng_ids_[static_cast<std::size_t>(idx)].push_back(ng_id);
            }
        });
        return;
    }

    // Partition literals into exact word checks, multi-value FastMaskLits, and large-domain lits.
    WordCheck wchecks[kMaxNogoodLits];
    int nw = 0;
    FastMaskLit mlits[kMaxNogoodLits];
    int nm = 0;
    NogoodLit llits[kMaxNogoodLits];
    int nl = 0;

    for (const auto& lit : cl.lits) {
        const std::size_t uv = static_cast<std::size_t>(lit.var);
        bool is_exact = false;
        int exact_val = -1;
        if (lit.kind == LitKind::Mask64) {
            if (std::popcount(lit.mask) == 1) {
                is_exact = true;
                exact_val = std::countr_zero(lit.mask);
            }
        } else if (lit.kind == LitKind::ExactVal) {
            is_exact = true;
            exact_val = lit.vals[0];
        } else if (lit.kind == LitKind::AllowSmall && lit.cnt == 1) {
            is_exact = true;
            exact_val = lit.vals[0];
        }

        if (is_exact && exact_val >= 0 &&
            static_cast<std::uint64_t>(exact_val) <= var_bit_mask_[uv]) {
            const std::uint32_t w = static_cast<std::uint32_t>(var_word_idx_[uv]);
            const std::uint8_t sh = var_bit_shift_[uv];
            const std::uint64_t bm = var_bit_mask_[uv] << sh;
            const std::uint64_t be = static_cast<std::uint64_t>(exact_val) << sh;
            int found = -1;
            for (int i = 0; i < nw; ++i) {
                if (wchecks[i].word == w) {
                    found = i;
                    break;
                }
            }
            if (found >= 0) {
                wchecks[found].mask |= bm;
                wchecks[found].exp |= be;
            } else if (nw < static_cast<int>(kMaxNogoodLits)) {
                wchecks[nw++] = WordCheck{bm, be, w};
            }
        } else if (lit.kind == LitKind::Mask64 && var_bit_mask_[uv] <= 63ULL &&
                   nm < static_cast<int>(kMaxNogoodLits)) {
            mlits[nm++] = FastMaskLit{
                lit.mask,
                static_cast<std::uint32_t>(var_word_idx_[uv]),
                var_bit_shift_[uv],
                static_cast<std::uint8_t>(var_bit_mask_[uv])};
        } else if (nl < static_cast<int>(kMaxNogoodLits)) {
            llits[nl++] = lit;
        }
    }

    // Tier 1A fast path: single word==0 exact-only clause -> 16-byte Word0Pair!
    if (nw == 1 && nm == 0 && nl == 0 && wchecks[0].word == 0U) {
        const Word0Pair wp{wchecks[0].mask, wchecks[0].exp};
        const int pos = static_cast<int>(word0_pairs_.size());
        word0_pairs_.push_back(wp);
        word0_epochs_.push_back(epoch);
        word0_ng_ids_.push_back(ng_id);
        clause_tier_[static_cast<std::size_t>(ng_id)] = 1U;
        clause_tier_pos_[static_cast<std::size_t>(ng_id)] = pos;
        if (epoch > max_word0_epoch_) max_word0_epoch_ = epoch;

        if (atom_word0_pairs_.size() < static_cast<std::size_t>(total_trig_atoms_)) {
            atom_word0_pairs_.resize(static_cast<std::size_t>(total_trig_atoms_));
            atom_word0_ng_ids_.resize(static_cast<std::size_t>(total_trig_atoms_));
        }
        if (var_wide_word0_pairs_.size() < static_cast<std::size_t>(num_vars_)) {
            var_wide_word0_pairs_.resize(static_cast<std::size_t>(num_vars_));
            var_wide_word0_ng_ids_.resize(static_cast<std::size_t>(num_vars_));
        }
        for_each_clause_bucket(cl, [&](bool is_atom, int idx) {
            if (is_atom) {
                atom_word0_pairs_[static_cast<std::size_t>(idx)].push_back(wp);
                atom_word0_ng_ids_[static_cast<std::size_t>(idx)].push_back(ng_id);
            } else {
                var_wide_word0_pairs_[static_cast<std::size_t>(idx)].push_back(wp);
                var_wide_word0_ng_ids_[static_cast<std::size_t>(idx)].push_back(ng_id);
            }
        });
        return;
    }

    // Tier 2: General CompiledClause with best inline prefilter
    CompiledClause cc;
    cc.epoch = epoch;
    cc.ng_id = static_cast<std::uint32_t>(ng_id);
    cc.extra_word_beg = static_cast<std::uint32_t>(extra_word_checks_.size());
    cc.mask_lit_beg = static_cast<std::uint32_t>(flat_mask_lits_.size());
    cc.large_lit_beg = static_cast<std::uint32_t>(flat_large_lits_.size());

    int skip_w = -1;
    int skip_m = -1;
    if (nw > 0) {
        // Pick the exact word check testing the most bits (highest selectivity) as inline prefilter
        int best_i = 0;
        int best_bits = std::popcount(wchecks[0].mask);
        for (int i = 1; i < nw; ++i) {
            const int b = std::popcount(wchecks[i].mask);
            if (b > best_bits) {
                best_bits = b;
                best_i = i;
            }
        }
        skip_w = best_i;
        cc.mask0 = wchecks[best_i].mask;
        cc.exp0 = wchecks[best_i].exp;
        cc.word0 = wchecks[best_i].word;
        cc.filter_is_mask = 0U;
    } else if (nm > 0) {
        // Pick the strictest Mask64 literal (fewest allowed values) as inline prefilter
        int best_i = 0;
        int best_pc = std::popcount(mlits[0].allowed_mask);
        for (int i = 1; i < nm; ++i) {
            const int pc = std::popcount(mlits[i].allowed_mask);
            if (pc < best_pc) {
                best_pc = pc;
                best_i = i;
            }
        }
        skip_m = best_i;
        cc.mask0 = mlits[best_i].allowed_mask;
        cc.exp0 = static_cast<std::uint64_t>(mlits[best_i].shift) |
                  (static_cast<std::uint64_t>(mlits[best_i].bit_mask) << 8U);
        cc.word0 = mlits[best_i].word;
        cc.filter_is_mask = 1U;
    } else {
        // Only large-domain lits: pass-through inline prefilter
        cc.mask0 = 0ULL;
        cc.exp0 = 0ULL;
        cc.word0 = 0U;
        cc.filter_is_mask = 0U;
    }

    for (int i = 0; i < nw; ++i) {
        if (i == skip_w) continue;
        extra_word_checks_.push_back(wchecks[i]);
    }
    cc.extra_word_cnt = static_cast<std::uint16_t>(
        extra_word_checks_.size() - static_cast<std::size_t>(cc.extra_word_beg));

    for (int i = 0; i < nm; ++i) {
        if (i == skip_m) continue;
        flat_mask_lits_.push_back(mlits[i]);
    }
    cc.mask_lit_cnt = static_cast<std::uint16_t>(
        flat_mask_lits_.size() - static_cast<std::size_t>(cc.mask_lit_beg));

    for (int i = 0; i < nl; ++i) {
        flat_large_lits_.push_back(llits[i]);
    }
    cc.large_lit_cnt = static_cast<std::uint8_t>(
        flat_large_lits_.size() - static_cast<std::size_t>(cc.large_lit_beg));

    const bool has_real_filter = (nw > 0 || nm > 0);
    cc.self_sufficient =
        (has_real_filter && cc.extra_word_cnt == 0U && cc.mask_lit_cnt == 0U && cc.large_lit_cnt == 0U)
            ? 1U
            : 0U;

    const int comp_idx = static_cast<int>(compiled_clauses_.size());
    compiled_clauses_.push_back(cc);
    clause_tier_[static_cast<std::size_t>(ng_id)] = 2U;
    clause_tier_pos_[static_cast<std::size_t>(ng_id)] = comp_idx;
    if (epoch > max_gen_epoch_) max_gen_epoch_ = epoch;

    if (atom_gen_triggers_.size() < static_cast<std::size_t>(total_trig_atoms_)) {
        atom_gen_triggers_.resize(static_cast<std::size_t>(total_trig_atoms_));
        atom_gen_ng_ids_.resize(static_cast<std::size_t>(total_trig_atoms_));
    }
    if (var_wide_gen_triggers_.size() < static_cast<std::size_t>(num_vars_)) {
        var_wide_gen_triggers_.resize(static_cast<std::size_t>(num_vars_));
        var_wide_gen_ng_ids_.resize(static_cast<std::size_t>(num_vars_));
    }

    const std::uint32_t tag =
        (cc.filter_is_mask ? kTagFilterIsMask : 0U) |
        (cc.self_sufficient ? kTagSelfSufficient : 0U) |
        (static_cast<std::uint32_t>(comp_idx) & kTagIdxMask);
    const GenTrigger trig{cc.mask0, cc.exp0, cc.word0, tag};

    for_each_clause_bucket(cl, [&](bool is_atom, int idx) {
        if (is_atom) {
            atom_gen_triggers_[static_cast<std::size_t>(idx)].push_back(trig);
            atom_gen_ng_ids_[static_cast<std::size_t>(idx)].push_back(ng_id);
        } else {
            var_wide_gen_triggers_[static_cast<std::size_t>(idx)].push_back(trig);
            var_wide_gen_ng_ids_[static_cast<std::size_t>(idx)].push_back(ng_id);
        }
    });
}

void DeadEndNogoodDB::unregister_compiled_clause(int ng_id) {
    const std::size_t uid = static_cast<std::size_t>(ng_id);
    if (uid >= clause_tier_.size()) return;
    const std::uint8_t tier = clause_tier_[uid];
    const int pos = clause_tier_pos_[uid];
    if (tier == 0U || pos < 0) return;

    const NogoodClause& cl = nogoods_[uid];
    if (tier == 1U) {
        for_each_clause_bucket(cl, [&](bool is_atom, int idx) {
            auto& pairs = is_atom ? atom_word0_pairs_[static_cast<std::size_t>(idx)]
                                  : var_wide_word0_pairs_[static_cast<std::size_t>(idx)];
            auto& ids = is_atom ? atom_word0_ng_ids_[static_cast<std::size_t>(idx)]
                                : var_wide_word0_ng_ids_[static_cast<std::size_t>(idx)];
            for (std::size_t i = 0; i < ids.size(); ++i) {
                if (ids[i] == ng_id) {
                    pairs[i] = pairs.back();
                    pairs.pop_back();
                    ids[i] = ids.back();
                    ids.pop_back();
                    break;
                }
            }
        });
        const int last_pos = static_cast<int>(word0_pairs_.size()) - 1;
        if (pos != last_pos) {
            const int last_ng = word0_ng_ids_[static_cast<std::size_t>(last_pos)];
            word0_pairs_[static_cast<std::size_t>(pos)] =
                word0_pairs_[static_cast<std::size_t>(last_pos)];
            word0_epochs_[static_cast<std::size_t>(pos)] =
                word0_epochs_[static_cast<std::size_t>(last_pos)];
            word0_ng_ids_[static_cast<std::size_t>(pos)] = last_ng;
            clause_tier_pos_[static_cast<std::size_t>(last_ng)] = pos;
        }
        word0_pairs_.pop_back();
        word0_epochs_.pop_back();
        word0_ng_ids_.pop_back();
    } else if (tier == 2U) {
        for_each_clause_bucket(cl, [&](bool is_atom, int idx) {
            auto& trigs = is_atom ? atom_gen_triggers_[static_cast<std::size_t>(idx)]
                                  : var_wide_gen_triggers_[static_cast<std::size_t>(idx)];
            auto& ids = is_atom ? atom_gen_ng_ids_[static_cast<std::size_t>(idx)]
                                : var_wide_gen_ng_ids_[static_cast<std::size_t>(idx)];
            for (std::size_t i = 0; i < ids.size(); ++i) {
                if (ids[i] == ng_id) {
                    trigs[i] = trigs.back();
                    trigs.pop_back();
                    ids[i] = ids.back();
                    ids.pop_back();
                    break;
                }
            }
        });
        const int last_pos = static_cast<int>(compiled_clauses_.size()) - 1;
        if (pos != last_pos) {
            const CompiledClause moved = compiled_clauses_[static_cast<std::size_t>(last_pos)];
            const int last_ng = static_cast<int>(moved.ng_id);
            compiled_clauses_[static_cast<std::size_t>(pos)] = moved;
            clause_tier_pos_[static_cast<std::size_t>(last_ng)] = pos;
            const std::uint32_t new_pos_u = static_cast<std::uint32_t>(pos) & kTagIdxMask;
            for_each_clause_bucket(nogoods_[static_cast<std::size_t>(last_ng)],
                                   [&](bool is_atom, int idx) {
                auto& trigs = is_atom ? atom_gen_triggers_[static_cast<std::size_t>(idx)]
                                      : var_wide_gen_triggers_[static_cast<std::size_t>(idx)];
                auto& ids = is_atom ? atom_gen_ng_ids_[static_cast<std::size_t>(idx)]
                                    : var_wide_gen_ng_ids_[static_cast<std::size_t>(idx)];
                for (std::size_t i = 0; i < ids.size(); ++i) {
                    if (ids[i] == last_ng) {
                        trigs[i].tag = (trigs[i].tag & ~kTagIdxMask) | new_pos_u;
                        break;
                    }
                }
            });
        }
        compiled_clauses_.pop_back();
    }

    clause_tier_[uid] = 0U;
    clause_tier_pos_[uid] = -1;
}

bool DeadEndNogoodDB::eval_compiled_tail(const std::uint64_t* packed,
                                         const CompiledClause& cc) const noexcept {
    if (cc.fallback_slow) {
        return eval_clause(packed, nogoods_[static_cast<std::size_t>(cc.ng_id)]);
    }
    const std::uint32_t wb = cc.extra_word_beg;
    const std::uint32_t we = wb + cc.extra_word_cnt;
    for (std::uint32_t i = wb; i < we; ++i) {
        const WordCheck& wc = extra_word_checks_[static_cast<std::size_t>(i)];
        if ((packed[wc.word] & wc.mask) != wc.exp) return false;
    }
    const std::uint32_t mb = cc.mask_lit_beg;
    const std::uint32_t me = mb + cc.mask_lit_cnt;
    for (std::uint32_t i = mb; i < me; ++i) {
        const FastMaskLit& fl = flat_mask_lits_[static_cast<std::size_t>(i)];
        const unsigned val = static_cast<unsigned>((packed[fl.word] >> fl.shift) & fl.bit_mask);
        if (((fl.allowed_mask >> val) & 1ULL) == 0ULL) return false;
    }
    const std::uint32_t lb = cc.large_lit_beg;
    const std::uint32_t le = lb + cc.large_lit_cnt;
    for (std::uint32_t i = lb; i < le; ++i) {
        const NogoodLit& nl = flat_large_lits_[static_cast<std::size_t>(i)];
        if (!nl.matches(read_var_fast(packed, nl.var))) return false;
    }
    return true;
}

bool DeadEndNogoodDB::eval_compiled_clause(const std::uint64_t* packed,
                                           const CompiledClause& cc) const noexcept {
    if (!cc.filter_is_mask) {
        if ((packed[cc.word0] & cc.mask0) != cc.exp0) return false;
    } else {
        const unsigned val = static_cast<unsigned>(
            (packed[cc.word0] >> (cc.exp0 & 63ULL)) & (cc.exp0 >> 8ULL));
        if (((cc.mask0 >> val) & 1ULL) == 0ULL) return false;
    }
    if (cc.self_sufficient) return true;
    return eval_compiled_tail(packed, cc);
}

void DeadEndNogoodDB::ensure_initialized() {
    if (initialized_ || init_failed_ || !eligible_) return;

    const auto t0 = std::chrono::steady_clock::now();
    const double budget_sec = 0.25;
    auto expired = [&]() -> bool {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() >= budget_sec;
    };

    const int n_base = task_.num_base_facts;
    const int n_der = has_positive_axioms_ ? std::max(0, task_.num_facts - n_base) : 0;
    var_atom_offset_.resize(static_cast<std::size_t>(num_vars_), 0);
    var_domain_size_.resize(static_cast<std::size_t>(num_vars_), 0);
    int off = 0;
    for (int v = 0; v < num_vars_; ++v) {
        const int ds = std::max(1, fdr_.var_domain_size(v));
        var_atom_offset_[static_cast<std::size_t>(v)] = off;
        var_domain_size_[static_cast<std::size_t>(v)] = ds;
        off += ds;
    }
    base_atoms_ = off;
    total_atoms_ = base_atoms_ + n_der;
    if (total_atoms_ <= 0 || total_atoms_ > kMaxTotalAtoms) {
        init_failed_ = true;
        return;
    }

    is_goal_atom_.assign(static_cast<std::size_t>(total_atoms_), 0);
    for (int f : task_.goal_pos) {
        int a = -1;
        if (f >= 0 && f < n_base) {
            const int v = fdr_.fact_to_var(f);
            a = var_atom_offset_[static_cast<std::size_t>(v)] + fdr_.fact_to_val(f);
        } else if (has_positive_axioms_ && f >= n_base && f < task_.num_facts) {
            a = base_atoms_ + (f - n_base);
        }
        if (a >= 0 && !is_goal_atom_[static_cast<std::size_t>(a)]) {
            is_goal_atom_[static_cast<std::size_t>(a)] = 1;
            goal_atoms_.push_back(a);
        }
    }
    for (int f : task_.goal_neg) {
        const int v = fdr_.fact_to_var(f);
        const int a = var_atom_offset_[static_cast<std::size_t>(v)] + (1 - fdr_.fact_to_val(f));
        if (!is_goal_atom_[static_cast<std::size_t>(a)]) {
            is_goal_atom_[static_cast<std::size_t>(a)] = 1;
            goal_atoms_.push_back(a);
        }
    }
    if (goal_atoms_.empty()) {
        init_failed_ = true;
        return;
    }

    rpg_pre_offsets_.push_back(0);
    rpg_add_offsets_.push_back(0);
    std::vector<int> pre_buf;
    std::vector<int> add_buf;
    std::vector<int> var_pre_stamp(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> var_pre_val(static_cast<std::size_t>(num_vars_), -1);
    std::vector<int> var_add_stamp(static_cast<std::size_t>(num_vars_), 0);
    int op_st = 0;

    auto push_rop = [&]() {
        std::sort(pre_buf.begin(), pre_buf.end());
        pre_buf.erase(std::unique(pre_buf.begin(), pre_buf.end()), pre_buf.end());
        std::sort(add_buf.begin(), add_buf.end());
        add_buf.erase(std::unique(add_buf.begin(), add_buf.end()), add_buf.end());
        if (add_buf.empty()) return;
        const int rid = static_cast<int>(rpg_pre_offsets_.size()) - 1;
        if (pre_buf.empty()) rpg_zero_pre_.push_back(rid);
        rpg_pre_atoms_.insert(rpg_pre_atoms_.end(), pre_buf.begin(), pre_buf.end());
        rpg_pre_offsets_.push_back(static_cast<int>(rpg_pre_atoms_.size()));
        rpg_add_atoms_.insert(rpg_add_atoms_.end(), add_buf.begin(), add_buf.end());
        rpg_add_offsets_.push_back(static_cast<int>(rpg_add_atoms_.size()));
    };

    const int num_ops = static_cast<int>(task_.operators.size());
    for (int op_id = 0; op_id < num_ops; ++op_id) {
        if ((op_id & 4095) == 0) {
            guard_.check_periodic();
            if (expired()) {
                init_failed_ = true;
                return;
            }
        }
        const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
        ++op_st;
        bool valid = true;
        pre_buf.clear();
        add_buf.clear();

        for (int f : op.pos_pre) {
            if (f >= 0 && f < n_base) {
                const int v = fdr_.fact_to_var(f);
                const int val = fdr_.fact_to_val(f);
                if (var_pre_stamp[static_cast<std::size_t>(v)] != op_st) {
                    var_pre_stamp[static_cast<std::size_t>(v)] = op_st;
                    var_pre_val[static_cast<std::size_t>(v)] = val;
                    pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + val);
                } else if (var_pre_val[static_cast<std::size_t>(v)] != val) {
                    valid = false;
                    break;
                }
            } else if (has_positive_axioms_ && f >= n_base && f < task_.num_facts) {
                pre_buf.push_back(base_atoms_ + (f - n_base));
            }
        }
        if (!valid) continue;

        for (int f : op.neg_pre) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            if (var_domain_size_[static_cast<std::size_t>(v)] == 2) {
                const int req = 1 - val;
                if (var_pre_stamp[static_cast<std::size_t>(v)] != op_st) {
                    var_pre_stamp[static_cast<std::size_t>(v)] = op_st;
                    var_pre_val[static_cast<std::size_t>(v)] = req;
                    pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + req);
                } else if (var_pre_val[static_cast<std::size_t>(v)] != req) {
                    valid = false;
                    break;
                }
            } else if (var_pre_stamp[static_cast<std::size_t>(v)] == op_st &&
                       var_pre_val[static_cast<std::size_t>(v)] == val) {
                valid = false;
                break;
            }
            // Note: omitting multi-valued neg_pre without pos_pre is a sound over-approximation!
        }
        if (!valid) continue;

        const std::vector<int> base_pre = pre_buf;
        for (int f : op.add_effects) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            var_add_stamp[static_cast<std::size_t>(v)] = op_st;
            add_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + fdr_.fact_to_val(f));
        }
        for (int f : op.del_effects) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            if (var_add_stamp[static_cast<std::size_t>(v)] == op_st) continue;
            const int nv = fdr_.var_none_val(v);
            if (var_domain_size_[static_cast<std::size_t>(v)] == 2) {
                add_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + (1 - fdr_.fact_to_val(f)));
            } else if (nv >= 0) {
                add_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + nv);
            }
        }
        push_rop();

        for (const auto& ce : op.cond_effects) {
            pre_buf = base_pre;
            add_buf.clear();
            for (int f : ce.pos_cond) {
                if (f >= 0 && f < n_base) {
                    const int v = fdr_.fact_to_var(f);
                    pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + fdr_.fact_to_val(f));
                } else if (has_positive_axioms_ && f >= n_base && f < task_.num_facts) {
                    pre_buf.push_back(base_atoms_ + (f - n_base));
                }
            }
            for (int f : ce.neg_cond) {
                if (f >= 0 && f < n_base) {
                    const int v = fdr_.fact_to_var(f);
                    if (var_domain_size_[static_cast<std::size_t>(v)] == 2) {
                        pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + (1 - fdr_.fact_to_val(f)));
                    }
                }
            }
            for (int f : ce.adds) {
                if (f >= 0 && f < n_base) {
                    const int v = fdr_.fact_to_var(f);
                    add_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + fdr_.fact_to_val(f));
                }
            }
            for (int f : ce.dels) {
                if (f >= 0 && f < n_base) {
                    const int v = fdr_.fact_to_var(f);
                    const int nv = fdr_.var_none_val(v);
                    if (var_domain_size_[static_cast<std::size_t>(v)] == 2) {
                        add_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + (1 - fdr_.fact_to_val(f)));
                    } else if (nv >= 0) {
                        add_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + nv);
                    }
                }
            }
            push_rop();
        }
    }

    if (has_positive_axioms_) {
        std::size_t ax_seen = 0;
        for (const auto& stratum : task_.strata_axioms) {
            for (const auto& ax : stratum) {
                if ((++ax_seen & 4095ULL) == 0ULL) {
                    guard_.check_periodic();
                    if (expired()) {
                        init_failed_ = true;
                        return;
                    }
                }
                if (ax.head_fact_id < n_base || ax.head_fact_id >= task_.num_facts) continue;
                ++op_st;
                bool valid = true;
                pre_buf.clear();
                add_buf.clear();
                for (int f : ax.pos_cond) {
                    if (f >= 0 && f < n_base) {
                        const int v = fdr_.fact_to_var(f);
                        const int val = fdr_.fact_to_val(f);
                        if (var_pre_stamp[static_cast<std::size_t>(v)] != op_st) {
                            var_pre_stamp[static_cast<std::size_t>(v)] = op_st;
                            var_pre_val[static_cast<std::size_t>(v)] = val;
                            pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + val);
                        } else if (var_pre_val[static_cast<std::size_t>(v)] != val) {
                            valid = false;
                            break;
                        }
                    } else if (f >= n_base && f < task_.num_facts) {
                        pre_buf.push_back(base_atoms_ + (f - n_base));
                    }
                }
                if (!valid) continue;
                for (int f : ax.neg_cond) {
                    if (f < 0 || f >= n_base) continue;
                    const int v = fdr_.fact_to_var(f);
                    const int val = fdr_.fact_to_val(f);
                    if (var_domain_size_[static_cast<std::size_t>(v)] == 2) {
                        const int req = 1 - val;
                        if (var_pre_stamp[static_cast<std::size_t>(v)] != op_st) {
                            var_pre_stamp[static_cast<std::size_t>(v)] = op_st;
                            var_pre_val[static_cast<std::size_t>(v)] = req;
                            pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + req);
                        } else if (var_pre_val[static_cast<std::size_t>(v)] != req) {
                            valid = false;
                            break;
                        }
                    } else if (var_pre_stamp[static_cast<std::size_t>(v)] == op_st &&
                               var_pre_val[static_cast<std::size_t>(v)] == val) {
                        valid = false;
                        break;
                    }
                }
                if (!valid) continue;
                add_buf.push_back(base_atoms_ + (ax.head_fact_id - n_base));
                push_rop();
            }
        }
    }

    const int num_rops = static_cast<int>(rpg_pre_offsets_.size()) - 1;
    atom_to_rpg_offsets_.assign(static_cast<std::size_t>(total_atoms_) + 1, 0);
    atom_add_rpg_offsets_.assign(static_cast<std::size_t>(total_atoms_) + 1, 0);
    for (int r = 0; r < num_rops; ++r) {
        for (int i = rpg_pre_offsets_[static_cast<std::size_t>(r)];
             i < rpg_pre_offsets_[static_cast<std::size_t>(r) + 1]; ++i) {
            ++atom_to_rpg_offsets_[static_cast<std::size_t>(rpg_pre_atoms_[static_cast<std::size_t>(i)]) + 1];
        }
        for (int i = rpg_add_offsets_[static_cast<std::size_t>(r)];
             i < rpg_add_offsets_[static_cast<std::size_t>(r) + 1]; ++i) {
            ++atom_add_rpg_offsets_[static_cast<std::size_t>(rpg_add_atoms_[static_cast<std::size_t>(i)]) + 1];
        }
    }
    for (int a = 0; a < total_atoms_; ++a) {
        atom_to_rpg_offsets_[static_cast<std::size_t>(a) + 1] +=
            atom_to_rpg_offsets_[static_cast<std::size_t>(a)];
        atom_add_rpg_offsets_[static_cast<std::size_t>(a) + 1] +=
            atom_add_rpg_offsets_[static_cast<std::size_t>(a)];
    }
    atom_to_rpg_data_.resize(static_cast<std::size_t>(atom_to_rpg_offsets_.back()));
    atom_add_rpg_data_.resize(static_cast<std::size_t>(atom_add_rpg_offsets_.back()));
    std::vector<int> pre_cur = atom_to_rpg_offsets_;
    std::vector<int> add_cur = atom_add_rpg_offsets_;
    for (int r = 0; r < num_rops; ++r) {
        for (int i = rpg_pre_offsets_[static_cast<std::size_t>(r)];
             i < rpg_pre_offsets_[static_cast<std::size_t>(r) + 1]; ++i) {
            const int a = rpg_pre_atoms_[static_cast<std::size_t>(i)];
            atom_to_rpg_data_[static_cast<std::size_t>(pre_cur[static_cast<std::size_t>(a)]++)] = r;
        }
        for (int i = rpg_add_offsets_[static_cast<std::size_t>(r)];
             i < rpg_add_offsets_[static_cast<std::size_t>(r) + 1]; ++i) {
            const int a = rpg_add_atoms_[static_cast<std::size_t>(i)];
            atom_add_rpg_data_[static_cast<std::size_t>(add_cur[static_cast<std::size_t>(a)]++)] = r;
        }
    }

    atom_rpg_stamp_.assign(static_cast<std::size_t>(total_atoms_), 0);
    rop_rpg_stamp_.assign(static_cast<std::size_t>(num_rops), 0);
    rop_rpg_rem_.assign(static_cast<std::size_t>(num_rops), 0);
    rpg_bfs_q_.reserve(static_cast<std::size_t>(total_atoms_));

    cut_stamp_.assign(static_cast<std::size_t>(total_atoms_), 0);
    cut_q_.reserve(256);
    cut_var_stamp_.assign(static_cast<std::size_t>(num_vars_), 0);
    cut_var_in_count_.assign(static_cast<std::size_t>(num_vars_), 0);
    cut_vars_buf_.reserve(64);

    mus_in_u_stamp_.assign(static_cast<std::size_t>(total_atoms_), 0);
    mus_rop_fired_stamp_.assign(static_cast<std::size_t>(num_rops), 0);
    mus_removed_q_.reserve(256);
    mus_active_atoms_.reserve(256);

    if (var_to_nogoods_.size() < static_cast<std::size_t>(num_vars_)) {
        var_to_nogoods_.resize(static_cast<std::size_t>(num_vars_));
    }

    initialized_ = true;
}

int DeadEndNogoodDB::atom_to_var(int a) const noexcept {
    if (a < 0 || a >= base_atoms_) return -1;
    auto it = std::upper_bound(var_atom_offset_.begin(), var_atom_offset_.end(), a);
    return static_cast<int>(it - var_atom_offset_.begin()) - 1;
}

bool DeadEndNogoodDB::eval_clause(const std::uint64_t* packed,
                                  const NogoodClause& cl) const noexcept {
    if (cl.dead) return false;
    for (const auto& lit : cl.lits) {
        if (!lit.matches(fdr_.read_var_packed(packed, lit.var))) {
            return false;
        }
    }
    return true;
}

bool DeadEndNogoodDB::lit_implies(const NogoodLit& narrow, const NogoodLit& wide) noexcept {
    if (narrow.var != wide.var) return false;
    if (narrow.kind == LitKind::Mask64 && wide.kind == LitKind::Mask64) {
        return (narrow.mask & ~wide.mask) == 0ULL;
    }
    if (narrow.kind == LitKind::ExactVal) {
        return wide.matches(narrow.vals[0]);
    }
    if (narrow.kind == LitKind::AllowSmall) {
        for (std::uint8_t i = 0; i < narrow.cnt; ++i) {
            if (!wide.matches(narrow.vals[i])) return false;
        }
        return true;
    }
    if (narrow.kind == LitKind::ForbidSmall && wide.kind == LitKind::ForbidSmall) {
        for (std::uint8_t i = 0; i < wide.cnt; ++i) {
            bool found = false;
            for (std::uint8_t j = 0; j < narrow.cnt; ++j) {
                if (narrow.vals[j] == wide.vals[i]) {
                    found = true;
                    break;
                }
            }
            if (!found) return false;
        }
        return true;
    }
    // ForbidSmall on ds > 64 allows >= 61 values while AllowSmall/ExactVal allows <= 4.
    return false;
}

bool DeadEndNogoodDB::clause_subsumes(const NogoodClause& a, const NogoodClause& b) noexcept {
    if (a.lits.size() > b.lits.size()) return false;
    for (const auto& la : a.lits) {
        bool matched = false;
        for (const auto& lb : b.lits) {
            if (lb.var == la.var) {
                if (lit_implies(lb, la)) {
                    matched = true;
                }
                break;
            }
        }
        if (!matched) return false;
    }
    return true;
}

void DeadEndNogoodDB::deactivate_clause(int ng_id) {
    NogoodClause& cl = nogoods_[static_cast<std::size_t>(ng_id)];
    if (cl.dead) return;
    unregister_compiled_clause(ng_id);
    cl.dead = true;
    for (const auto& lit : cl.lits) {
        auto& vec = var_to_nogoods_[static_cast<std::size_t>(lit.var)];
        for (std::size_t i = 0; i < vec.size(); ++i) {
            if (vec[i] == ng_id) {
                vec[i] = vec.back();
                vec.pop_back();
                break;
            }
        }
    }
    const int pos = clause_active_pos_[static_cast<std::size_t>(ng_id)];
    if (pos >= 0) {
        const int last_id = active_clause_ids_.back();
        active_clause_ids_[static_cast<std::size_t>(pos)] = last_id;
        clause_active_pos_[static_cast<std::size_t>(last_id)] = pos;
        active_clause_ids_.pop_back();
        clause_active_pos_[static_cast<std::size_t>(ng_id)] = -1;
    }
}

void DeadEndNogoodDB::reset_round_throttle() noexcept {
    if (!v27_mem_nov_) return;
    consecutive_learn_fails_ = 0;
    consecutive_utrap_fails_ = 0;
}

std::size_t DeadEndNogoodDB::effective_max_nogoods() const noexcept {
    if (v27_mem_nov_ && guard_.memory_limit_mb() >= 6144ULL) {
        return 16384ULL;
    }
    return kMaxNogoods;
}

bool DeadEndNogoodDB::ensure_capacity_for_insert() {
    const std::size_t max_ng = effective_max_nogoods();
    const std::size_t max_slots = max_ng * 4ULL;
    if (active_clause_ids_.size() < max_ng && nogoods_.size() < max_slots) {
        return true;
    }
    if (!v27_mem_nov_) {
        return false;
    }
    ++compact_attempt_counter_;
    if (maybe_compact_clauses()) {
        return active_clause_ids_.size() < max_ng && nogoods_.size() < max_slots;
    }
    return false;
}

bool DeadEndNogoodDB::maybe_compact_clauses() {
    if (!v27_mem_nov_) return false;
    constexpr std::size_t kCompactCooldown = 4096ULL;
    if (has_compacted_ && (compact_attempt_counter_ - last_compact_attempt_) < kCompactCooldown) {
        return false;
    }
    has_compacted_ = true;
    last_compact_attempt_ = compact_attempt_counter_;

    // Partition active clauses: preserve ALL unit/binary/ternary clauses (lits.size() <= 3),
    // and collect long clauses (lits.size() >= 4) as CDCL eviction candidates.
    std::vector<int> long_ids;
    long_ids.reserve(active_clause_ids_.size());
    for (int ng_id : active_clause_ids_) {
        const std::size_t uid = static_cast<std::size_t>(ng_id);
        if (uid >= nogoods_.size() || nogoods_[uid].dead) continue;
        if (nogoods_[uid].lits.size() >= 4ULL) {
            long_ids.push_back(ng_id);
        }
    }

    const std::size_t dead_slots = nogoods_.size() - active_clause_ids_.size();
    std::size_t evicted = 0;
    if (long_ids.size() >= 2ULL) {
        std::sort(long_ids.begin(), long_ids.end(), [&](int a, int b) noexcept {
            const std::size_t ua = static_cast<std::size_t>(a);
            const std::size_t ub = static_cast<std::size_t>(b);
            const std::uint32_t ha = (ua < clause_hits_.size()) ? clause_hits_[ua] : 0U;
            const std::uint32_t hb = (ub < clause_hits_.size()) ? clause_hits_[ub] : 0U;
            if (ha != hb) return ha < hb;
            const std::size_t la = nogoods_[ua].lits.size();
            const std::size_t lb = nogoods_[ub].lits.size();
            if (la != lb) return la > lb;
            return nogoods_[ua].epoch < nogoods_[ub].epoch;
        });

        const std::size_t evict_target = long_ids.size() / 2ULL;
        constexpr std::uint32_t kHighHitFloor = 4U;
        for (std::size_t i = 0; i < evict_target; ++i) {
            const std::size_t uid = static_cast<std::size_t>(long_ids[i]);
            const std::uint32_t hits = (uid < clause_hits_.size()) ? clause_hits_[uid] : 0U;
            if (hits >= kHighHitFloor) {
                break;
            }
            nogoods_[uid].dead = true;
            ++evicted;
        }
    }

    if (evicted == 0ULL && dead_slots == 0ULL) {
        for (std::uint32_t& h : clause_hits_) {
            h >>= 1U;
        }
        return false;
    }

    rebuild_compiled_structures();
    ++compaction_count_;
    return true;
}

void DeadEndNogoodDB::rebuild_compiled_structures() {
    std::vector<int> survivors;
    survivors.reserve(active_clause_ids_.size());
    for (int ng_id : active_clause_ids_) {
        const std::size_t uid = static_cast<std::size_t>(ng_id);
        if (uid < nogoods_.size() && !nogoods_[uid].dead) {
            survivors.push_back(ng_id);
        }
    }
    std::sort(survivors.begin(), survivors.end(), [&](int a, int b) noexcept {
        return nogoods_[static_cast<std::size_t>(a)].epoch <
               nogoods_[static_cast<std::size_t>(b)].epoch;
    });

    std::vector<NogoodClause> new_nogoods;
    std::vector<std::uint32_t> new_hits;
    new_nogoods.reserve(survivors.size());
    new_hits.reserve(survivors.size());
    for (int old_id : survivors) {
        const std::size_t uold = static_cast<std::size_t>(old_id);
        new_nogoods.push_back(std::move(nogoods_[uold]));
        const std::uint32_t h = (uold < clause_hits_.size()) ? clause_hits_[uold] : 0U;
        new_hits.push_back((h > 0U) ? std::max<std::uint32_t>(1U, h >> 1U) : 0U);
    }
    nogoods_.swap(new_nogoods);
    clause_hits_.swap(new_hits);

    const std::size_t n_live = nogoods_.size();
    active_clause_ids_.clear();
    active_clause_ids_.reserve(n_live);
    clause_active_pos_.assign(n_live, -1);
    clause_tier_.assign(n_live, 0U);
    clause_tier_pos_.assign(n_live, -1);
    for (auto& vec : var_to_nogoods_) vec.clear();

    word0_pairs_.clear();
    word0_epochs_.clear();
    word0_ng_ids_.clear();
    compiled_clauses_.clear();
    extra_word_checks_.clear();
    flat_mask_lits_.clear();
    flat_large_lits_.clear();
    for (auto& v : atom_word0_pairs_) v.clear();
    for (auto& v : atom_word0_ng_ids_) v.clear();
    for (auto& v : var_wide_word0_pairs_) v.clear();
    for (auto& v : var_wide_word0_ng_ids_) v.clear();
    for (auto& v : atom_gen_triggers_) v.clear();
    for (auto& v : atom_gen_ng_ids_) v.clear();
    for (auto& v : var_wide_gen_triggers_) v.clear();
    for (auto& v : var_wide_gen_ng_ids_) v.clear();

    recent_epoch_ring_.fill({0ULL, 0U});
    epoch_clause_log_.clear();
    epoch_clause_log_.reserve(n_live);
    max_word0_epoch_ = 0ULL;
    max_gen_epoch_ = 0ULL;

    for (std::size_t i = 0; i < n_live; ++i) {
        const int nid = static_cast<int>(i);
        clause_active_pos_[i] = static_cast<int>(active_clause_ids_.size());
        active_clause_ids_.push_back(nid);
        for (const auto& lit : nogoods_[i].lits) {
            var_to_nogoods_[static_cast<std::size_t>(lit.var)].push_back(nid);
        }
        const std::uint64_t ep = nogoods_[i].epoch;
        epoch_clause_log_.emplace_back(ep, static_cast<std::uint32_t>(nid));
        register_compiled_clause(nid, ep);
    }
}

bool DeadEndNogoodDB::insert_clause(NogoodClause&& cl) {
    if (cl.lits.empty() || num_vars_ <= 0) return false;
    if (!ensure_capacity_for_insert()) {
        return false;
    }
    ++compact_attempt_counter_;
    if (var_to_nogoods_.size() < static_cast<std::size_t>(num_vars_)) {
        var_to_nogoods_.resize(static_cast<std::size_t>(num_vars_));
    }

    for (const auto& lit : cl.lits) {
        if (lit.var < 0 || lit.var >= num_vars_) return false;
        if (lit.kind == LitKind::Mask64 && lit.mask == 0ULL) return false;
    }

    // 1. Backward subsumption check: skip if any existing shorter/equal clause subsumes `cl`.
    for (const auto& lit : cl.lits) {
        for (int old_id : var_to_nogoods_[static_cast<std::size_t>(lit.var)]) {
            const NogoodClause& old = nogoods_[static_cast<std::size_t>(old_id)];
            if (old.dead || old.lits.size() > cl.lits.size()) continue;
            if (old.lits[0].var != lit.var) continue; // check each existing clause at most once
            if (clause_subsumes(old, cl)) {
                return false;
            }
        }
    }

    // 2. Forward subsumption check: find existing longer/equal clauses subsumed by `cl`.
    int pivot_v = cl.lits[0].var;
    std::size_t best_deg = var_to_nogoods_[static_cast<std::size_t>(pivot_v)].size();
    for (std::size_t i = 1; i < cl.lits.size(); ++i) {
        const int v = cl.lits[i].var;
        const std::size_t deg = var_to_nogoods_[static_cast<std::size_t>(v)].size();
        if (deg < best_deg) {
            best_deg = deg;
            pivot_v = v;
        }
    }

    scratch_to_kill_.clear();
    for (int old_id : var_to_nogoods_[static_cast<std::size_t>(pivot_v)]) {
        const NogoodClause& old = nogoods_[static_cast<std::size_t>(old_id)];
        if (old.dead || old.lits.size() < cl.lits.size()) continue;
        if (clause_subsumes(cl, old)) {
            scratch_to_kill_.push_back(old_id);
        }
    }

    if (scratch_to_kill_.empty()) {
        for (const auto& lit : cl.lits) {
            if (var_to_nogoods_[static_cast<std::size_t>(lit.var)].size() >= kMaxNogoodsPerVar) {
                return false;
            }
        }
    } else {
        for (int old_id : scratch_to_kill_) {
            deactivate_clause(old_id);
        }
    }

    const int ng_id = static_cast<int>(nogoods_.size());
    for (const auto& lit : cl.lits) {
        var_to_nogoods_[static_cast<std::size_t>(lit.var)].push_back(ng_id);
    }
    ++clause_epoch_;
    cl.epoch = clause_epoch_;
    clause_active_pos_.push_back(static_cast<int>(active_clause_ids_.size()));
    active_clause_ids_.push_back(ng_id);
    clause_tier_.push_back(0U);
    clause_tier_pos_.push_back(-1);
    clause_hits_.push_back(0U);
    nogoods_.push_back(std::move(cl));
    epoch_clause_log_.emplace_back(clause_epoch_, static_cast<std::uint32_t>(ng_id));
    if (epoch_clause_log_.size() > active_clause_ids_.size() * 4ULL + 1024ULL) {
        std::size_t w = 0;
        for (std::size_t i = 0; i < epoch_clause_log_.size(); ++i) {
            const std::uint32_t uid = epoch_clause_log_[i].second;
            if (uid < nogoods_.size() && !nogoods_[uid].dead) {
                epoch_clause_log_[w++] = epoch_clause_log_[i];
            }
        }
        epoch_clause_log_.resize(w);
    }

    register_compiled_clause(ng_id, clause_epoch_);
    return true;
}

bool DeadEndNogoodDB::add_external_clause(const std::vector<ExternalLit>& lits) {
    if (num_vars_ <= 0 || lits.empty() || lits.size() > 12ULL) return false;
    if (!ensure_capacity_for_insert()) {
        return false;
    }

    std::vector<ExternalLit> sorted = lits;
    for (const auto& el : sorted) {
        if (el.var < 0 || el.var >= num_vars_) return false;
        const int ds = (static_cast<std::size_t>(el.var) < var_ds_cache_.size())
                           ? var_ds_cache_[static_cast<std::size_t>(el.var)]
                           : fdr_.var_domain_size(el.var);
        if (ds <= 0 || el.val < 0 || el.val >= ds) return false;
    }
    std::sort(sorted.begin(), sorted.end(), [](const ExternalLit& a, const ExternalLit& b) {
        if (a.var != b.var) return a.var < b.var;
        if (a.is_eq != b.is_eq) return a.is_eq > b.is_eq;
        return a.val < b.val;
    });

    NogoodClause cl;
    cl.lits.reserve(sorted.size());
    std::size_t i = 0;
    while (i < sorted.size()) {
        const int v = sorted[i].var;
        std::size_t j = i + 1;
        while (j < sorted.size() && sorted[j].var == v) ++j;

        const int ds = (static_cast<std::size_t>(v) < var_ds_cache_.size())
                           ? var_ds_cache_[static_cast<std::size_t>(v)]
                           : fdr_.var_domain_size(v);
        if (ds <= 64) {
            const std::uint64_t all_bits = (ds == 64) ? ~0ULL : ((1ULL << ds) - 1ULL);
            std::uint64_t mask = all_bits;
            for (std::size_t k = i; k < j; ++k) {
                if (sorted[k].is_eq) {
                    mask &= (1ULL << sorted[k].val);
                } else {
                    mask &= ~(1ULL << sorted[k].val);
                }
            }
            if (mask == 0ULL) return false; // Contradictory literal -> dead/unsat clause
            if (mask != all_bits) {
                NogoodLit nl;
                nl.var = v;
                nl.kind = LitKind::Mask64;
                nl.cnt = 0;
                nl.mask = mask;
                cl.lits.push_back(nl);
            }
        } else {
            int eq_val = -1;
            std::array<int, 4> forbids{};
            std::uint8_t n_forbid = 0;
            for (std::size_t k = i; k < j; ++k) {
                if (sorted[k].is_eq) {
                    if (eq_val >= 0 && eq_val != sorted[k].val) return false;
                    eq_val = sorted[k].val;
                } else {
                    bool dup = false;
                    for (std::uint8_t f = 0; f < n_forbid; ++f) {
                        if (forbids[f] == sorted[k].val) {
                            dup = true;
                            break;
                        }
                    }
                    if (!dup) {
                        if (n_forbid >= 4U) return false;
                        forbids[n_forbid++] = sorted[k].val;
                    }
                }
            }
            if (eq_val >= 0) {
                for (std::uint8_t f = 0; f < n_forbid; ++f) {
                    if (forbids[f] == eq_val) return false;
                }
                NogoodLit nl;
                nl.var = v;
                nl.kind = LitKind::ExactVal;
                nl.cnt = 1;
                nl.vals[0] = eq_val;
                cl.lits.push_back(nl);
            } else if (n_forbid > 0U) {
                NogoodLit nl;
                nl.var = v;
                nl.kind = LitKind::ForbidSmall;
                nl.cnt = n_forbid;
                nl.vals = forbids;
                cl.lits.push_back(nl);
            }
        }
        i = j;
    }

    if (cl.lits.empty() || cl.lits.size() > 12ULL) return false;
    return insert_clause(std::move(cl));
}

void DeadEndNogoodDB::seed_h2_dead_end_pairs(const H2Result& h2) {
    has_h2_pairs_ = false;
    has_h2_neq_ = false;
    h2_pair_count_ = 0;
    h2_var_has_pair_.clear();
    h2_var_atom_off_.clear();
    h2_pair_off_.clear();
    h2_pair_partners_.clear();
    h2_var_neq_off_.clear();
    h2_var_neq_entries_.clear();
    h2_active_vars_.clear();

    has_ctrl_forb_ = false;
    ctrl_var_ = -1;
    ctrl_domain_size_ = 0;
    ctrl_dead_val_.clear();
    ctrl_forb_off_.clear();
    ctrl_forb_atoms_.clear();
    ctrl_forb_var_mask_.clear();

    if (!h2.computed ||
        (h2.dead_end_pairs.empty() && h2.dead_end_units.empty() &&
         h2.ctrl_pivot_facts.empty() && h2.ctrl_dead_facts.empty()) ||
        num_vars_ <= 0 || task_.num_base_facts <= 0) {
        return;
    }

    const int n_base = task_.num_base_facts;

    // 0. Non-truncating control-pivoted backward-h^2 oracle (v0.30):
    //    Keyed solely by ctrl_var_ with zero 256/384 truncation.
    //    Soundness: require every pivot fact to map cleanly to distinct non-none_of_those
    //    positive values of a single FDR variable `cvar` (var_fact(cvar, val) == cf), and skip
    //    any forbidden fact that does not map cleanly to a positive (var, val) with var != cvar.
    if ((!h2.ctrl_pivot_facts.empty() &&
         h2.ctrl_forbidden_facts.size() == h2.ctrl_pivot_facts.size()) ||
        (h2.ctrl_pivot_facts.empty() && !h2.ctrl_dead_facts.empty())) {
        int cvar = -1;
        int cds = 0;
        int cnone = -1;
        bool ctrl_ok = true;

        auto check_ctrl_fact = [&](int cf, int& out_val) -> bool {
            if (cf < 0 || cf >= n_base) return false;
            const int v = fdr_.fact_to_var(cf);
            if (v < 0 || v >= num_vars_) return false;
            if (cvar < 0) {
                cvar = v;
                cds = fdr_.var_domain_size(cvar);
                cnone = fdr_.var_none_val(cvar);
                if (cds < 2) return false;
            } else if (v != cvar) {
                return false;
            }
            const int val = fdr_.fact_to_val(cf);
            if (val < 0 || val >= cds || val == cnone) return false;
            if (fdr_.var_fact(cvar, val) != cf) return false;
            out_val = val;
            return true;
        };

        std::vector<std::uint8_t> seen_cval;
        std::vector<int> pivot_vals;
        pivot_vals.reserve(h2.ctrl_pivot_facts.size());
        for (int cf : h2.ctrl_pivot_facts) {
            int val = -1;
            if (!check_ctrl_fact(cf, val)) {
                ctrl_ok = false;
                break;
            }
            if (seen_cval.empty()) seen_cval.assign(static_cast<std::size_t>(cds), 0);
            if (seen_cval[static_cast<std::size_t>(val)]) {
                ctrl_ok = false;
                break;
            }
            seen_cval[static_cast<std::size_t>(val)] = 1;
            pivot_vals.push_back(val);
        }

        std::vector<int> dead_vals;
        if (ctrl_ok) {
            dead_vals.reserve(h2.ctrl_dead_facts.size());
            for (int df : h2.ctrl_dead_facts) {
                int val = -1;
                if (!check_ctrl_fact(df, val)) {
                    // If ctrl_pivot_facts was empty, require all dead facts to agree on cvar;
                    // otherwise skip any dead fact not cleanly mapped to cvar.
                    if (h2.ctrl_pivot_facts.empty()) {
                        ctrl_ok = false;
                        break;
                    }
                    continue;
                }
                dead_vals.push_back(val);
            }
        }

        if (ctrl_ok && cvar >= 0 && cds >= 2) {
            std::vector<std::uint8_t> dead_bm(static_cast<std::size_t>(cds), 0);
            std::size_t dead_cnt = 0;
            for (int dval : dead_vals) {
                if (!dead_bm[static_cast<std::size_t>(dval)]) {
                    dead_bm[static_cast<std::size_t>(dval)] = 1;
                    ++dead_cnt;
                }
            }

            std::vector<std::vector<CtrlForbAtom>> per_c(static_cast<std::size_t>(cds));
            for (std::size_t ci = 0; ci < h2.ctrl_pivot_facts.size(); ++ci) {
                const int cval = pivot_vals[ci];
                if (dead_bm[static_cast<std::size_t>(cval)]) continue;
                auto& dst = per_c[static_cast<std::size_t>(cval)];
                const auto& flist = h2.ctrl_forbidden_facts[ci];
                dst.reserve(flist.size());
                for (int f : flist) {
                    if (f < 0 || f >= n_base) continue;
                    const int fv = fdr_.fact_to_var(f);
                    if (fv < 0 || fv >= num_vars_ || fv == cvar) continue;
                    const int fds = fdr_.var_domain_size(fv);
                    const int fval = fdr_.fact_to_val(f);
                    if (fval < 0 || fval >= fds || fval == fdr_.var_none_val(fv)) continue;
                    if (fdr_.var_fact(fv, fval) != f) continue;
                    dst.push_back(CtrlForbAtom{fv, fval});
                }
                if (dst.size() > 1ULL) {
                    std::sort(dst.begin(), dst.end(),
                              [](const CtrlForbAtom& a, const CtrlForbAtom& b) noexcept {
                                  if (a.var != b.var) return a.var < b.var;
                                  return a.val < b.val;
                              });
                    dst.erase(
                        std::unique(dst.begin(), dst.end(),
                                    [](const CtrlForbAtom& a, const CtrlForbAtom& b) noexcept {
                                        return a.var == b.var && a.val == b.val;
                                    }),
                        dst.end());
                }
            }

            std::vector<int> off(static_cast<std::size_t>(cds) + 1ULL, 0);
            for (int c = 0; c < cds; ++c) {
                off[static_cast<std::size_t>(c + 1)] =
                    off[static_cast<std::size_t>(c)] +
                    static_cast<int>(per_c[static_cast<std::size_t>(c)].size());
            }
            const int total_forb = off.back();
            if (dead_cnt > 0ULL || total_forb > 0) {
                ctrl_forb_atoms_.reserve(static_cast<std::size_t>(total_forb));
                ctrl_forb_var_mask_.assign(static_cast<std::size_t>(num_vars_), 0);
                ctrl_forb_var_mask_[static_cast<std::size_t>(cvar)] = 1;
                for (int c = 0; c < cds; ++c) {
                    for (const CtrlForbAtom& a : per_c[static_cast<std::size_t>(c)]) {
                        ctrl_forb_atoms_.push_back(a);
                        ctrl_forb_var_mask_[static_cast<std::size_t>(a.var)] = 1;
                    }
                }
                ctrl_var_ = cvar;
                ctrl_domain_size_ = cds;
                ctrl_dead_val_ = std::move(dead_bm);
                ctrl_forb_off_ = std::move(off);
                has_ctrl_forb_ = true;
                h2_pair_count_ += static_cast<std::size_t>(total_forb) + dead_cnt;
            }
        }
    }

    auto lit_to_fdr = [&](int lit, int& out_v, int& out_val, std::uint8_t& out_neq) -> bool {
        if (lit >= 0 && lit < n_base) {
            out_v = fdr_.fact_to_var(lit);
            out_val = fdr_.fact_to_val(lit);
            out_neq = 0;
            return out_v >= 0 && out_v < num_vars_ && out_val >= 0 &&
                   out_val < fdr_.var_domain_size(out_v);
        }
        if (lit >= n_base && lit < 2 * n_base) {
            const int f = lit - n_base;
            out_v = fdr_.fact_to_var(f);
            if (out_v < 0 || out_v >= num_vars_) return false;
            const int ds = fdr_.var_domain_size(out_v);
            const int fval = fdr_.fact_to_val(f);
            if (fval < 0 || fval >= ds) return false;
            if (ds == 2) {
                out_val = 1 - fval;
                out_neq = 0;
                return out_val == 0 || out_val == 1;
            }
            if (ds > 2) {
                out_val = fval;
                out_neq = 1;
                return true;
            }
        }
        return false;
    };

    // 1. Seed unit dead ends (both positive and negative, including multi-valued neq) as 1-literal clauses.
    //    Skip unreachable positive unit dead ends (val != init_val and indegree 0 in var_dtg(v)) so
    //    dead-end-free or CE-h^2-cleaned tasks do not flip has_nogoods() on unproducible values.
    if (!h2.dead_end_units.empty()) {
        std::vector<std::uint64_t> init_packed(static_cast<std::size_t>(words_per_state_), 0ULL);
        fdr_.pack(task_.initial_state, init_packed.data());
        for (int u_lit : h2.dead_end_units) {
            int v = -1, val = -1;
            std::uint8_t neq = 0;
            if (!lit_to_fdr(u_lit, v, val, neq)) continue;
            const int ds = fdr_.var_domain_size(v);
            if (ds < 2) continue;
            if (!neq) {
                const int init_val = read_var_fast(init_packed.data(), v);
                if (val != init_val) {
                    const auto& dtg = fdr_.var_dtg(v);
                    bool has_in = false;
                    for (int u = 0; u < ds && !has_in; ++u) {
                        for (int w : dtg[static_cast<std::size_t>(u)]) {
                            if (w == val) {
                                has_in = true;
                                break;
                            }
                        }
                    }
                    if (!has_in) continue;
                }
            }
            NogoodLit nl;
            nl.var = v;
            if (!neq) {
                if (ds <= 64) {
                    nl.kind = LitKind::Mask64;
                    nl.mask = (1ULL << val);
                } else {
                    nl.kind = LitKind::ExactVal;
                    nl.cnt = 1;
                    nl.vals[0] = val;
                }
            } else {
                if (ds <= 64) {
                    const std::uint64_t all_bits = (ds == 64) ? ~0ULL : ((1ULL << ds) - 1ULL);
                    nl.kind = LitKind::Mask64;
                    nl.mask = all_bits & ~(1ULL << val);
                } else {
                    nl.kind = LitKind::ForbidSmall;
                    nl.cnt = 1;
                    nl.vals[0] = val;
                }
            }
            NogoodClause cl;
            cl.lits.push_back(nl);
            insert_clause(std::move(cl));
        }
    }

    if (h2.dead_end_pairs.empty()) return;

    h2_var_atom_off_.resize(static_cast<std::size_t>(num_vars_), 0);
    int total_a = 0;
    for (int v = 0; v < num_vars_; ++v) {
        h2_var_atom_off_[static_cast<std::size_t>(v)] = total_a;
        total_a += std::max(1, fdr_.var_domain_size(v));
    }
    if (total_a <= 0 || total_a > kMaxTotalAtoms) {
        h2_var_atom_off_.clear();
        return;
    }

    constexpr std::size_t kMaxPartnersPerAtom = 256;
    std::vector<std::vector<H2Partner>> adj(static_cast<std::size_t>(total_a));
    std::vector<std::vector<H2NeqEntry>> neq_adj(static_cast<std::size_t>(num_vars_));
    std::vector<std::uint8_t> var_has_pair(static_cast<std::size_t>(num_vars_), 0);
    std::size_t inserted_pairs = 0;

    for (const auto& [l1, l2] : h2.dead_end_pairs) {
        int v1 = -1, val1 = -1, v2 = -1, val2 = -1;
        std::uint8_t neq1 = 0, neq2 = 0;
        if (!lit_to_fdr(l1, v1, val1, neq1) || !lit_to_fdr(l2, v2, val2, neq2)) continue;
        if (v1 == v2) {
            // Same multi-valued variable with two negated facts: v != val1 && v != val2 -> 1-lit clause!
            if (neq1 && neq2 && val1 != val2) {
                const int ds = fdr_.var_domain_size(v1);
                if (ds >= 3) {
                    NogoodLit nl;
                    nl.var = v1;
                    if (ds <= 64) {
                        const std::uint64_t all_bits = (ds == 64) ? ~0ULL : ((1ULL << ds) - 1ULL);
                        nl.kind = LitKind::Mask64;
                        nl.mask = all_bits & ~(1ULL << val1) & ~(1ULL << val2);
                    } else {
                        nl.kind = LitKind::ForbidSmall;
                        nl.cnt = 2;
                        nl.vals[0] = std::min(val1, val2);
                        nl.vals[1] = std::max(val1, val2);
                    }
                    NogoodClause cl;
                    cl.lits.push_back(nl);
                    insert_clause(std::move(cl));
                }
            }
            continue;
        }

        if (!neq1 && !neq2) {
            if (has_ctrl_forb_) {
                auto covered_by_ctrl = [&](int cv, int cval, int fv, int fval) noexcept -> bool {
                    if (cv != ctrl_var_ ||
                        static_cast<unsigned>(cval) >= static_cast<unsigned>(ctrl_domain_size_)) {
                        return false;
                    }
                    if (ctrl_dead_val_[static_cast<std::size_t>(cval)]) return true;
                    const int beg = ctrl_forb_off_[static_cast<std::size_t>(cval)];
                    const int end = ctrl_forb_off_[static_cast<std::size_t>(cval + 1)];
                    auto it = std::lower_bound(
                        ctrl_forb_atoms_.begin() + beg,
                        ctrl_forb_atoms_.begin() + end,
                        CtrlForbAtom{fv, fval},
                        [](const CtrlForbAtom& a, const CtrlForbAtom& b) noexcept {
                            if (a.var != b.var) return a.var < b.var;
                            return a.val < b.val;
                        });
                    return it != ctrl_forb_atoms_.begin() + end &&
                           it->var == fv && it->val == fval;
                };
                if (covered_by_ctrl(v1, val1, v2, val2) ||
                    covered_by_ctrl(v2, val2, v1, val1)) {
                    continue;
                }
            }
            const int a1 = h2_var_atom_off_[static_cast<std::size_t>(v1)] + val1;
            const int a2 = h2_var_atom_off_[static_cast<std::size_t>(v2)] + val2;
            auto& lst1 = adj[static_cast<std::size_t>(a1)];
            auto& lst2 = adj[static_cast<std::size_t>(a2)];
            if (lst1.size() >= kMaxPartnersPerAtom || lst2.size() >= kMaxPartnersPerAtom) continue;
            bool dup = false;
            for (const auto& p : lst1) {
                if (p.var == v2 && p.val == val2 && p.neq == 0) {
                    dup = true;
                    break;
                }
            }
            if (dup) continue;
            lst1.push_back(H2Partner{v2, val2, 0});
            lst2.push_back(H2Partner{v1, val1, 0});
            var_has_pair[static_cast<std::size_t>(v1)] = 1;
            var_has_pair[static_cast<std::size_t>(v2)] = 1;
            ++inserted_pairs;
        } else if (!neq1 || !neq2) {
            // One eq side (ve, vale), one neq side (vn, valn)
            const int ve = (!neq1) ? v1 : v2;
            const int vale = (!neq1) ? val1 : val2;
            const int vn = (!neq1) ? v2 : v1;
            const int valn = (!neq1) ? val2 : val1;
            const int ae = h2_var_atom_off_[static_cast<std::size_t>(ve)] + vale;
            auto& lste = adj[static_cast<std::size_t>(ae)];
            auto& lstn = neq_adj[static_cast<std::size_t>(vn)];
            if (lste.size() >= kMaxPartnersPerAtom || lstn.size() >= kMaxPartnersPerAtom) continue;
            bool dup = false;
            for (const auto& p : lste) {
                if (p.var == vn && p.val == valn && p.neq == 1) {
                    dup = true;
                    break;
                }
            }
            if (dup) continue;
            lste.push_back(H2Partner{vn, valn, 1});
            lstn.push_back(H2NeqEntry{valn, H2Partner{ve, vale, 0}});
            var_has_pair[static_cast<std::size_t>(ve)] = 1;
            var_has_pair[static_cast<std::size_t>(vn)] = 1;
            ++inserted_pairs;
        } else {
            // Both sides are negated multi-valued literals: v1 != val1 && v2 != val2
            auto& lst1 = neq_adj[static_cast<std::size_t>(v1)];
            auto& lst2 = neq_adj[static_cast<std::size_t>(v2)];
            if (lst1.size() >= kMaxPartnersPerAtom || lst2.size() >= kMaxPartnersPerAtom) continue;
            bool dup = false;
            for (const auto& e : lst1) {
                if (e.self_forbid_val == val1 && e.partner.var == v2 &&
                    e.partner.val == val2 && e.partner.neq == 1) {
                    dup = true;
                    break;
                }
            }
            if (dup) continue;
            lst1.push_back(H2NeqEntry{val1, H2Partner{v2, val2, 1}});
            lst2.push_back(H2NeqEntry{val2, H2Partner{v1, val1, 1}});
            var_has_pair[static_cast<std::size_t>(v1)] = 1;
            var_has_pair[static_cast<std::size_t>(v2)] = 1;
            ++inserted_pairs;
        }
    }

    if (inserted_pairs == 0) {
        h2_var_atom_off_.clear();
        return;
    }

    h2_pair_off_.assign(static_cast<std::size_t>(total_a + 1), 0);
    for (int a = 0; a < total_a; ++a) {
        h2_pair_off_[static_cast<std::size_t>(a + 1)] =
            h2_pair_off_[static_cast<std::size_t>(a)] +
            static_cast<int>(adj[static_cast<std::size_t>(a)].size());
    }
    h2_pair_partners_.reserve(static_cast<std::size_t>(h2_pair_off_.back()));
    for (int a = 0; a < total_a; ++a) {
        auto& lst = adj[static_cast<std::size_t>(a)];
        std::sort(lst.begin(), lst.end(), [](const H2Partner& x, const H2Partner& y) {
            if (x.var != y.var) return x.var < y.var;
            if (x.val != y.val) return x.val < y.val;
            return x.neq < y.neq;
        });
        for (const auto& p : lst) h2_pair_partners_.push_back(p);
    }

    h2_var_neq_off_.assign(static_cast<std::size_t>(num_vars_ + 1), 0);
    for (int v = 0; v < num_vars_; ++v) {
        h2_var_neq_off_[static_cast<std::size_t>(v + 1)] =
            h2_var_neq_off_[static_cast<std::size_t>(v)] +
            static_cast<int>(neq_adj[static_cast<std::size_t>(v)].size());
    }
    h2_var_neq_entries_.reserve(static_cast<std::size_t>(h2_var_neq_off_.back()));
    for (int v = 0; v < num_vars_; ++v) {
        auto& lst = neq_adj[static_cast<std::size_t>(v)];
        std::sort(lst.begin(), lst.end(), [](const H2NeqEntry& x, const H2NeqEntry& y) {
            if (x.partner.var != y.partner.var) return x.partner.var < y.partner.var;
            if (x.self_forbid_val != y.self_forbid_val) return x.self_forbid_val < y.self_forbid_val;
            if (x.partner.val != y.partner.val) return x.partner.val < y.partner.val;
            return x.partner.neq < y.partner.neq;
        });
        for (const auto& e : lst) h2_var_neq_entries_.push_back(e);
    }

    for (int v = 0; v < num_vars_; ++v) {
        if (var_has_pair[static_cast<std::size_t>(v)]) h2_active_vars_.push_back(v);
    }
    h2_var_has_pair_ = std::move(var_has_pair);
    has_h2_pairs_ = true;
    has_h2_neq_ = !h2_var_neq_entries_.empty();
    h2_pair_count_ += inserted_pairs;
}

bool DeadEndNogoodDB::are_facts_fmutex(int f1, int f2) const noexcept {
    const int n_base = task_.num_base_facts;
    if (f1 == f2 || f1 < 0 || f2 < 0 || f1 >= n_base || f2 >= n_base) return false;
    if (fdr_.fact_to_var(f1) == fdr_.fact_to_var(f2)) return true;
    if (fact_to_fmg_off_.empty()) return false;
    int i1 = fact_to_fmg_off_[static_cast<std::size_t>(f1)];
    const int e1 = fact_to_fmg_off_[static_cast<std::size_t>(f1 + 1)];
    int i2 = fact_to_fmg_off_[static_cast<std::size_t>(f2)];
    const int e2 = fact_to_fmg_off_[static_cast<std::size_t>(f2 + 1)];
    while (i1 < e1 && i2 < e2) {
        const int g1 = fact_to_fmg_dat_[static_cast<std::size_t>(i1)];
        const int g2 = fact_to_fmg_dat_[static_cast<std::size_t>(i2)];
        if (g1 == g2) return true;
        if (g1 < g2) ++i1;
        else ++i2;
    }
    return false;
}

void DeadEndNogoodDB::ensure_utrap_index(const H2Result* h2) {
    if (utrap_index_built_ || utrap_index_failed_) return;
    if (task_.has_axioms() || task_.has_extra_conds() ||
        num_vars_ <= 0 || num_vars_ > 4096 ||
        task_.num_base_facts <= 0 || task_.operators.size() > 120000ULL) {
        utrap_index_failed_ = true;
        return;
    }

    const int n_base = task_.num_base_facts;
    utrap_var_atom_off_.resize(static_cast<std::size_t>(num_vars_), 0);
    int total_a = 0;
    for (int v = 0; v < num_vars_; ++v) {
        utrap_var_atom_off_[static_cast<std::size_t>(v)] = total_a;
        total_a += std::max(1, fdr_.var_domain_size(v));
    }
    if (total_a <= 0 || total_a > kMaxTotalAtoms) {
        utrap_index_failed_ = true;
        return;
    }

    // 1. Collect forward-sound mutex groups strictly from fdr_.mutex_groups() + unconstrained h2->mutex_groups.
    //    NEVER include backward-h^2 dead-end pairs here!
    fmutex_groups_.clear();
    constexpr std::size_t kMaxFMutexEntries = 400000;
    std::size_t fm_entries = 0;
    auto add_fmg = [&](const std::vector<int>& raw) {
        if (raw.size() < 2 || fm_entries + raw.size() > kMaxFMutexEntries) return;
        std::vector<int> g;
        g.reserve(raw.size());
        for (int f : raw) {
            if (f >= 0 && f < n_base) g.push_back(f);
        }
        if (g.size() < 2) return;
        std::sort(g.begin(), g.end());
        g.erase(std::unique(g.begin(), g.end()), g.end());
        if (g.size() < 2) return;
        fm_entries += g.size();
        fmutex_groups_.push_back(std::move(g));
    };
    for (const auto& mg : fdr_.mutex_groups()) add_fmg(mg);
    if (h2 != nullptr && h2->computed) {
        for (const auto& mg : h2->mutex_groups) add_fmg(mg);
    } else if (!saved_h2_mutex_groups_.empty()) {
        for (const auto& mg : saved_h2_mutex_groups_) add_fmg(mg);
    }
    std::vector<std::vector<int>>().swap(saved_h2_mutex_groups_);
    if (!fmutex_groups_.empty()) {
        std::sort(fmutex_groups_.begin(), fmutex_groups_.end());
        fmutex_groups_.erase(std::unique(fmutex_groups_.begin(), fmutex_groups_.end()),
                             fmutex_groups_.end());
        fact_to_fmg_off_.assign(static_cast<std::size_t>(n_base + 1), 0);
        for (const auto& mg : fmutex_groups_) {
            for (int f : mg) ++fact_to_fmg_off_[static_cast<std::size_t>(f + 1)];
        }
        for (int f = 0; f < n_base; ++f) {
            fact_to_fmg_off_[static_cast<std::size_t>(f + 1)] +=
                fact_to_fmg_off_[static_cast<std::size_t>(f)];
        }
        fact_to_fmg_dat_.resize(static_cast<std::size_t>(fact_to_fmg_off_.back()));
        std::vector<int> cur = fact_to_fmg_off_;
        for (int gid = 0; gid < static_cast<int>(fmutex_groups_.size()); ++gid) {
            for (int f : fmutex_groups_[static_cast<std::size_t>(gid)]) {
                fact_to_fmg_dat_[static_cast<std::size_t>(cur[static_cast<std::size_t>(f)]++)] = gid;
            }
        }
    }

    // 2. Collect goal literal specs for seeding unsatisfied goal vars.
    goal_lit_specs_.clear();
    for (int f : task_.goal_pos) {
        if (f >= 0 && f < n_base) {
            goal_lit_specs_.push_back(GoalLitSpec{fdr_.fact_to_var(f), fdr_.fact_to_val(f), 0});
        }
    }
    for (int f : task_.goal_neg) {
        if (f >= 0 && f < n_base) {
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            if (fdr_.var_domain_size(v) == 2) {
                goal_lit_specs_.push_back(GoalLitSpec{v, 1 - val, 0});
            } else {
                goal_lit_specs_.push_back(GoalLitSpec{v, val, 1});
            }
        }
    }

    // 3. Build exact linear-size outgoing transition breaker index (atom_breakers_ + var_uncond_breakers_).
    std::vector<std::vector<UTrapBreaker>> ab_tmp(static_cast<std::size_t>(total_a));
    std::vector<std::vector<UTrapUncondBreaker>> vb_tmp(static_cast<std::size_t>(num_vars_));

    std::vector<int> pre_st(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> pre_val(static_cast<std::size_t>(num_vars_), -1);
    std::vector<int> add_st(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> uncond_add_st(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> touched_vars;
    std::vector<std::vector<int>> var_adds(static_cast<std::size_t>(num_vars_));
    std::vector<std::vector<int>> var_dels(static_cast<std::size_t>(num_vars_));
    int t_stamp = 0;

    auto index_transition = [&](int op_id,
                                int ce_idx,
                                const std::vector<int>& pos_p1,
                                const std::vector<int>* pos_p2,
                                const std::vector<int>& neg_p1,
                                const std::vector<int>* neg_p2,
                                const std::vector<int>& adds,
                                const std::vector<int>& dels,
                                int uncond_op_st) {
        ++t_stamp;
        bool valid = true;
        auto mark_pos = [&](int f) {
            if (f < 0 || f >= n_base) return;
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            if (pre_st[static_cast<std::size_t>(v)] != t_stamp) {
                pre_st[static_cast<std::size_t>(v)] = t_stamp;
                pre_val[static_cast<std::size_t>(v)] = val;
            } else if (pre_val[static_cast<std::size_t>(v)] != val) {
                valid = false;
            }
        };
        for (int f : pos_p1) {
            mark_pos(f);
            if (!valid) return;
        }
        if (pos_p2) {
            for (int f : *pos_p2) {
                mark_pos(f);
                if (!valid) return;
            }
        }
        auto check_neg = [&](int f) {
            if (f < 0 || f >= n_base) return;
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            if (pre_st[static_cast<std::size_t>(v)] == t_stamp &&
                pre_val[static_cast<std::size_t>(v)] == val) {
                valid = false;
            } else if (fdr_.var_domain_size(v) == 2) {
                const int req = 1 - val;
                if (pre_st[static_cast<std::size_t>(v)] != t_stamp) {
                    pre_st[static_cast<std::size_t>(v)] = t_stamp;
                    pre_val[static_cast<std::size_t>(v)] = req;
                } else if (pre_val[static_cast<std::size_t>(v)] != req) {
                    valid = false;
                }
            }
        };
        for (int f : neg_p1) {
            check_neg(f);
            if (!valid) return;
        }
        if (neg_p2) {
            for (int f : *neg_p2) {
                check_neg(f);
                if (!valid) return;
            }
        }

        touched_vars.clear();
        for (int f : adds) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            if (add_st[static_cast<std::size_t>(v)] != t_stamp) {
                add_st[static_cast<std::size_t>(v)] = t_stamp;
                var_adds[static_cast<std::size_t>(v)].clear();
                var_dels[static_cast<std::size_t>(v)].clear();
                touched_vars.push_back(v);
            }
            var_adds[static_cast<std::size_t>(v)].push_back(fdr_.fact_to_val(f));
        }
        for (int f : dels) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            if (add_st[static_cast<std::size_t>(v)] != t_stamp) {
                add_st[static_cast<std::size_t>(v)] = t_stamp;
                var_adds[static_cast<std::size_t>(v)].clear();
                var_dels[static_cast<std::size_t>(v)].clear();
                touched_vars.push_back(v);
            }
            var_dels[static_cast<std::size_t>(v)].push_back(fdr_.fact_to_val(f));
        }

        for (int v : touched_vars) {
            auto& va = var_adds[static_cast<std::size_t>(v)];
            auto& vd = var_dels[static_cast<std::size_t>(v)];
            std::sort(va.begin(), va.end());
            va.erase(std::unique(va.begin(), va.end()), va.end());
            std::sort(vd.begin(), vd.end());
            vd.erase(std::unique(vd.begin(), vd.end()), vd.end());

            const bool has_req = (pre_st[static_cast<std::size_t>(v)] == t_stamp);
            const int req = has_req ? pre_val[static_cast<std::size_t>(v)] : -1;

            if (!va.empty()) {
                if (has_req) {
                    bool changes = false;
                    for (int w : va) {
                        if (w != req) {
                            changes = true;
                            break;
                        }
                    }
                    if (changes) {
                        const int a = utrap_var_atom_off_[static_cast<std::size_t>(v)] + req;
                        ab_tmp[static_cast<std::size_t>(a)].push_back(UTrapBreaker{op_id, ce_idx});
                    }
                } else {
                    for (int w : va) {
                        vb_tmp[static_cast<std::size_t>(v)].push_back(
                            UTrapUncondBreaker{op_id, ce_idx, w});
                    }
                }
            } else {
                // Delete-only on v (and if CE, only changes v when op itself has no unconditional add on v)
                if (ce_idx >= 0 && uncond_add_st[static_cast<std::size_t>(v)] == uncond_op_st) {
                    continue;
                }
                const int nv = fdr_.var_none_val(v);
                if (nv < 0) continue;
                for (int dv : vd) {
                    if (dv == nv) continue;
                    if (has_req && req != dv) continue;
                    const int a = utrap_var_atom_off_[static_cast<std::size_t>(v)] + dv;
                    ab_tmp[static_cast<std::size_t>(a)].push_back(UTrapBreaker{op_id, ce_idx});
                }
            }
        }
    };

    const int num_ops = static_cast<int>(task_.operators.size());
    for (int op_id = 0; op_id < num_ops; ++op_id) {
        if ((op_id & 4095) == 0) guard_.check_periodic();
        const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
        const int u_st = op_id + 1;
        for (int f : op.add_effects) {
            if (f >= 0 && f < n_base) {
                uncond_add_st[static_cast<std::size_t>(fdr_.fact_to_var(f))] = u_st;
            }
        }
        index_transition(op_id, -1, op.pos_pre, nullptr, op.neg_pre, nullptr,
                         op.add_effects, op.del_effects, u_st);
        for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
            const auto& ce = op.cond_effects[ci];
            index_transition(op_id, static_cast<int>(ci), op.pos_pre, &ce.pos_cond,
                             op.neg_pre, &ce.neg_cond, ce.adds, ce.dels, u_st);
        }
    }

    atom_breaker_off_.assign(static_cast<std::size_t>(total_a + 1), 0);
    for (int a = 0; a < total_a; ++a) {
        atom_breaker_off_[static_cast<std::size_t>(a + 1)] =
            atom_breaker_off_[static_cast<std::size_t>(a)] +
            static_cast<int>(ab_tmp[static_cast<std::size_t>(a)].size());
    }
    atom_breakers_.reserve(static_cast<std::size_t>(atom_breaker_off_.back()));
    for (int a = 0; a < total_a; ++a) {
        for (const auto& b : ab_tmp[static_cast<std::size_t>(a)]) atom_breakers_.push_back(b);
    }

    var_uncond_breaker_off_.assign(static_cast<std::size_t>(num_vars_ + 1), 0);
    for (int v = 0; v < num_vars_; ++v) {
        var_uncond_breaker_off_[static_cast<std::size_t>(v + 1)] =
            var_uncond_breaker_off_[static_cast<std::size_t>(v)] +
            static_cast<int>(vb_tmp[static_cast<std::size_t>(v)].size());
    }
    var_uncond_breakers_.reserve(static_cast<std::size_t>(var_uncond_breaker_off_.back()));
    for (int v = 0; v < num_vars_; ++v) {
        for (const auto& b : vb_tmp[static_cast<std::size_t>(v)]) var_uncond_breakers_.push_back(b);
    }

    utrap_in_m_stamp_.assign(static_cast<std::size_t>(num_vars_), 0);
    utrap_m_val_.assign(static_cast<std::size_t>(num_vars_), -1);
    utrap_m_mask_.assign(static_cast<std::size_t>(num_vars_), 0ULL);
    utrap_index_built_ = true;
}

void DeadEndNogoodDB::build_resource_pools() {
    nr_pools_.clear();
    var_to_nr_pools_.clear();
    dag_counters_.clear();
    var_to_dag_counters_.clear();

    if (task_.has_axioms() || task_.has_extra_conds() ||
        num_vars_ <= 0 || task_.num_base_facts <= 0 ||
        task_.operators.empty() || task_.operators.size() > 200000ULL) {
        return;
    }

    const int n_base = task_.num_base_facts;
    const std::size_t nr_base_sz = static_cast<std::size_t>(n_base);
    const std::size_t num_ops = task_.operators.size();

    // Unique positive base goals
    std::vector<std::uint8_t> is_pos_goal(nr_base_sz, 0);
    std::vector<int> uniq_pos_goals;
    uniq_pos_goals.reserve(task_.goal_pos.size());
    for (int g : task_.goal_pos) {
        if (g >= 0 && g < n_base && !is_pos_goal[static_cast<std::size_t>(g)]) {
            is_pos_goal[static_cast<std::size_t>(g)] = 1;
            uniq_pos_goals.push_back(g);
        }
    }

    // (a) Sound non-replenishable binary NrPool supply-demand pools (co-consumption independent sets)
    if (uniq_pos_goals.size() >= 2ULL) {
        std::vector<std::uint8_t> has_adder(nr_base_sz, 0);
        std::vector<std::uint8_t> has_deleter(nr_base_sz, 0);
        for (const auto& op : task_.operators) {
            for (int af : op.add_effects) {
                if (af >= 0 && af < n_base) has_adder[static_cast<std::size_t>(af)] = 1;
            }
            for (int df : op.del_effects) {
                if (df >= 0 && df < n_base) has_deleter[static_cast<std::size_t>(df)] = 1;
            }
            for (const auto& ce : op.cond_effects) {
                for (int af : ce.adds) {
                    if (af >= 0 && af < n_base) has_adder[static_cast<std::size_t>(af)] = 1;
                }
                for (int df : ce.dels) {
                    if (df >= 0 && df < n_base) has_deleter[static_cast<std::size_t>(df)] = 1;
                }
            }
        }
        std::vector<std::uint8_t> is_nr(nr_base_sz, 0);
        for (std::size_t f = 0; f < nr_base_sz; ++f) {
            if (!has_adder[f] && has_deleter[f]) is_nr[f] = 1;
        }

        std::vector<std::vector<int>> op_strict_nr_cons(num_ops);
        std::vector<std::uint8_t> op_goal_marks(num_ops, 0);
        bool any_strict_cons = false;
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            const auto& op = task_.operators[oi];
            for (int df : op.del_effects) {
                if (df >= 0 && df < n_base && is_nr[static_cast<std::size_t>(df)] &&
                    std::find(op.pos_pre.begin(), op.pos_pre.end(), df) != op.pos_pre.end()) {
                    op_strict_nr_cons[oi].push_back(df);
                    any_strict_cons = true;
                }
            }
            if (op_strict_nr_cons[oi].size() > 1ULL) {
                std::sort(op_strict_nr_cons[oi].begin(), op_strict_nr_cons[oi].end());
                op_strict_nr_cons[oi].erase(
                    std::unique(op_strict_nr_cons[oi].begin(), op_strict_nr_cons[oi].end()),
                    op_strict_nr_cons[oi].end());
            }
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
            if (adds_g) op_goal_marks[oi] = 1;
        }

        if (any_strict_cons) {
            std::vector<int> fact_to_cand(nr_base_sz, -1);
            std::vector<int> cand_facts;
            std::vector<int> cand_op_hits;
            for (std::size_t oi = 0; oi < num_ops; ++oi) {
                if (!op_goal_marks[oi]) continue;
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
                    if (cs.size() > 16ULL) continue;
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

                    std::vector<std::uint8_t> goal_has_any(nr_base_sz, 0);
                    std::vector<std::uint8_t> goal_has_free(nr_base_sz, 0);
                    for (std::size_t oi = 0; oi < num_ops; ++oi) {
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

                    std::vector<std::uint8_t> is_dep_g(nr_base_sz, 0);
                    std::vector<int> dep_goal_facts;
                    for (int g : uniq_pos_goals) {
                        if (goal_has_any[static_cast<std::size_t>(g)] &&
                            !goal_has_free[static_cast<std::size_t>(g)]) {
                            is_dep_g[static_cast<std::size_t>(g)] = 1;
                            dep_goal_facts.push_back(g);
                        }
                    }
                    if (dep_goal_facts.size() < 2ULL) continue;

                    std::vector<int> res_to_idx(nr_base_sz, -1);
                    std::vector<int> pool_res_facts;
                    std::vector<int> pool_res_wmax;
                    std::vector<int> tmp_g;

                    for (std::size_t oi = 0; oi < num_ops; ++oi) {
                        if (!op_goal_marks[oi] || op_strict_nr_cons[oi].empty()) continue;
                        bool touches_pool = false;
                        for (int rf : op_strict_nr_cons[oi]) {
                            if (in_pool[static_cast<std::size_t>(rf)]) {
                                touches_pool = true;
                                break;
                            }
                        }
                        if (!touches_pool) continue;

                        const auto& op = task_.operators[oi];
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
                        const int gw = static_cast<int>(tmp_g.size());

                        for (int rf : op_strict_nr_cons[oi]) {
                            if (!in_pool[static_cast<std::size_t>(rf)]) continue;
                            int ridx = res_to_idx[static_cast<std::size_t>(rf)];
                            if (ridx < 0) {
                                ridx = static_cast<int>(pool_res_facts.size());
                                res_to_idx[static_cast<std::size_t>(rf)] = ridx;
                                pool_res_facts.push_back(rf);
                                pool_res_wmax.push_back(0);
                            }
                            if (gw > pool_res_wmax[static_cast<std::size_t>(ridx)]) {
                                pool_res_wmax[static_cast<std::size_t>(ridx)] = gw;
                            }
                        }
                    }

                    if (pool_res_facts.empty()) continue;
                    NrPool pool;
                    pool.dep_goals.reserve(dep_goal_facts.size());
                    for (int g : dep_goal_facts) {
                        pool.dep_goals.push_back(NrGoalEntry{fdr_.fact_to_var(g), fdr_.fact_to_val(g)});
                    }
                    pool.resources.reserve(pool_res_facts.size());
                    for (std::size_t i = 0; i < pool_res_facts.size(); ++i) {
                        const int rf = pool_res_facts[i];
                        pool.resources.push_back(NrResourceEntry{
                            fdr_.fact_to_var(rf), fdr_.fact_to_val(rf), pool_res_wmax[i]});
                    }
                    nr_pools_.push_back(std::move(pool));
                }
            }
        }
    }

    if (!nr_pools_.empty()) {
        var_to_nr_pools_.resize(static_cast<std::size_t>(num_vars_));
        for (int pk = 0; pk < static_cast<int>(nr_pools_.size()); ++pk) {
            for (const auto& g : nr_pools_[static_cast<std::size_t>(pk)].dep_goals) {
                var_to_nr_pools_[static_cast<std::size_t>(g.var)].push_back(pk);
            }
            for (const auto& r : nr_pools_[static_cast<std::size_t>(pk)].resources) {
                var_to_nr_pools_[static_cast<std::size_t>(r.var)].push_back(pk);
            }
        }
        for (auto& lst : var_to_nr_pools_) {
            if (lst.size() > 1ULL) {
                std::sort(lst.begin(), lst.end());
                lst.erase(std::unique(lst.begin(), lst.end()), lst.end());
            }
        }
    }

    // (b) Sound DAG-DTG monotone resource variables (non-goal FDR vars with acyclic DTG & clean accounting)
    if (num_vars_ <= 4096 && num_ops <= 120000ULL && !uniq_pos_goals.empty()) {
        std::vector<std::uint8_t> is_goal_var(static_cast<std::size_t>(num_vars_), 0);
        for (int gv : fdr_.goal_vars()) {
            if (gv >= 0 && gv < num_vars_) is_goal_var[static_cast<std::size_t>(gv)] = 1;
        }
        std::vector<std::uint8_t> var_touched_by_ce(static_cast<std::size_t>(num_vars_), 0);
        for (const auto& op : task_.operators) {
            for (const auto& ce : op.cond_effects) {
                for (int f : ce.adds) {
                    if (f >= 0 && f < n_base) {
                        var_touched_by_ce[static_cast<std::size_t>(fdr_.fact_to_var(f))] = 1;
                    }
                }
                for (int f : ce.dels) {
                    if (f >= 0 && f < n_base) {
                        var_touched_by_ce[static_cast<std::size_t>(fdr_.fact_to_var(f))] = 1;
                    }
                }
            }
        }

        struct DagCand {
            int var = -1;
            int max_len = 0;
            std::vector<int> longest_rem;
        };
        std::vector<DagCand> dag_cands;
        for (int v = 0; v < num_vars_; ++v) {
            if (is_goal_var[static_cast<std::size_t>(v)] ||
                var_touched_by_ce[static_cast<std::size_t>(v)]) {
                continue;
            }
            const int ds = fdr_.var_domain_size(v);
            if (ds < 3 || ds > 4096) continue;
            const auto& dtg = fdr_.var_dtg(v);
            std::vector<int> indeg(static_cast<std::size_t>(ds), 0);
            int total_e = 0;
            for (int u = 0; u < ds; ++u) {
                for (int w : dtg[static_cast<std::size_t>(u)]) {
                    if (w == u) {
                        total_e = -1;
                        break;
                    }
                    ++indeg[static_cast<std::size_t>(w)];
                    ++total_e;
                }
                if (total_e < 0) break;
            }
            if (total_e <= 0) continue;

            std::vector<int> topo;
            topo.reserve(static_cast<std::size_t>(ds));
            for (int u = 0; u < ds; ++u) {
                if (indeg[static_cast<std::size_t>(u)] == 0) topo.push_back(u);
            }
            for (std::size_t qi = 0; qi < topo.size(); ++qi) {
                const int u = topo[qi];
                for (int w : dtg[static_cast<std::size_t>(u)]) {
                    if (--indeg[static_cast<std::size_t>(w)] == 0) topo.push_back(w);
                }
            }
            if (static_cast<int>(topo.size()) != ds) continue; // Cycle in DTG -> not a DAG

            std::vector<int> longest(static_cast<std::size_t>(ds), 0);
            int max_l = 0;
            for (int i = ds - 1; i >= 0; --i) {
                const int u = topo[static_cast<std::size_t>(i)];
                int best = 0;
                for (int w : dtg[static_cast<std::size_t>(u)]) {
                    best = std::max(best, 1 + longest[static_cast<std::size_t>(w)]);
                }
                longest[static_cast<std::size_t>(u)] = best;
                max_l = std::max(max_l, best);
            }
            if (max_l >= 1) {
                dag_cands.push_back(DagCand{v, max_l, std::move(longest)});
            }
        }

        if (!dag_cands.empty()) {
            std::sort(dag_cands.begin(), dag_cands.end(), [](const DagCand& a, const DagCand& b) {
                if (a.max_len != b.max_len) return a.max_len > b.max_len;
                return a.var < b.var;
            });
            if (dag_cands.size() > 16ULL) dag_cands.resize(16ULL);

            // Precompute which operators are consistent (no conflicting pos_pre / neg_pre)
            std::vector<std::uint8_t> op_ok(num_ops, 1);
            std::vector<int> vp_st(static_cast<std::size_t>(num_vars_), 0);
            std::vector<int> vp_val(static_cast<std::size_t>(num_vars_), -1);
            for (std::size_t oi = 0; oi < num_ops; ++oi) {
                const int st = static_cast<int>(oi) + 1;
                const auto& op = task_.operators[oi];
                for (int f : op.pos_pre) {
                    if (f < 0 || f >= n_base) continue;
                    const int v = fdr_.fact_to_var(f);
                    const int val = fdr_.fact_to_val(f);
                    if (vp_st[static_cast<std::size_t>(v)] != st) {
                        vp_st[static_cast<std::size_t>(v)] = st;
                        vp_val[static_cast<std::size_t>(v)] = val;
                    } else if (vp_val[static_cast<std::size_t>(v)] != val) {
                        op_ok[oi] = 0;
                        break;
                    }
                }
                if (!op_ok[oi]) continue;
                for (int f : op.neg_pre) {
                    if (f < 0 || f >= n_base) continue;
                    const int v = fdr_.fact_to_var(f);
                    const int val = fdr_.fact_to_val(f);
                    if (vp_st[static_cast<std::size_t>(v)] == st &&
                        vp_val[static_cast<std::size_t>(v)] == val) {
                        op_ok[oi] = 0;
                        break;
                    }
                }
            }

            std::vector<int> op_drop(num_ops, 0);
            for (const auto& cand : dag_cands) {
                if (dag_counters_.size() >= 8ULL) break;
                const int rv = cand.var;
                const int nv_rv = fdr_.var_none_val(rv);
                std::fill(op_drop.begin(), op_drop.end(), 0);
                bool any_drop_op = false;

                for (std::size_t oi = 0; oi < num_ops; ++oi) {
                    if (!op_ok[oi]) continue;
                    const auto& op = task_.operators[oi];
                    int src = -1;
                    for (int f : op.pos_pre) {
                        if (f >= 0 && f < n_base && fdr_.fact_to_var(f) == rv) {
                            src = fdr_.fact_to_val(f);
                            break;
                        }
                    }
                    if (src < 0) continue;
                    int dst = -1;
                    int add_cnt = 0;
                    for (int f : op.add_effects) {
                        if (f >= 0 && f < n_base && fdr_.fact_to_var(f) == rv) {
                            const int val = fdr_.fact_to_val(f);
                            if (add_cnt == 0 || val != dst) {
                                dst = val;
                                ++add_cnt;
                            }
                        }
                    }
                    if (add_cnt > 1) continue;
                    if (add_cnt == 0 && nv_rv >= 0 && src != nv_rv) {
                        for (int f : op.del_effects) {
                            if (f >= 0 && f < n_base && fdr_.fact_to_var(f) == rv &&
                                fdr_.fact_to_val(f) == src) {
                                dst = nv_rv;
                                break;
                            }
                        }
                    }
                    if (dst >= 0 && dst != src) {
                        const int drop = cand.longest_rem[static_cast<std::size_t>(src)] -
                                         cand.longest_rem[static_cast<std::size_t>(dst)];
                        if (drop >= 1) {
                            op_drop[oi] = drop;
                            any_drop_op = true;
                        }
                    }
                }
                if (!any_drop_op) continue;

                // Mechanism 1: Direct Goal Consumption (every achiever of g strictly drops rv)
                {
                    std::vector<std::uint8_t> g_has_any(nr_base_sz, 0);
                    std::vector<std::uint8_t> g_has_free(nr_base_sz, 0);
                    for (std::size_t oi = 0; oi < num_ops; ++oi) {
                        if (!op_ok[oi]) continue;
                        const bool drops = (op_drop[oi] >= 1);
                        const auto& op = task_.operators[oi];
                        auto mark_g = [&](int af) {
                            if (af >= 0 && af < n_base && is_pos_goal[static_cast<std::size_t>(af)]) {
                                g_has_any[static_cast<std::size_t>(af)] = 1;
                                if (!drops) g_has_free[static_cast<std::size_t>(af)] = 1;
                            }
                        };
                        for (int af : op.add_effects) mark_g(af);
                        for (const auto& ce : op.cond_effects) {
                            for (int af : ce.adds) mark_g(af);
                        }
                    }
                    std::vector<std::uint8_t> is_dep_g(nr_base_sz, 0);
                    std::vector<int> dep_gs;
                    for (int g : uniq_pos_goals) {
                        if (g_has_any[static_cast<std::size_t>(g)] &&
                            !g_has_free[static_cast<std::size_t>(g)]) {
                            is_dep_g[static_cast<std::size_t>(g)] = 1;
                            dep_gs.push_back(g);
                        }
                    }
                    if (!dep_gs.empty()) {
                        int min_d = std::numeric_limits<int>::max();
                        int max_gps = 1;
                        std::vector<int> tmp_g;
                        for (std::size_t oi = 0; oi < num_ops; ++oi) {
                            if (!op_ok[oi] || op_drop[oi] <= 0) continue;
                            const auto& op = task_.operators[oi];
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
                            min_d = std::min(min_d, op_drop[oi]);
                            max_gps = std::max(max_gps, static_cast<int>(tmp_g.size()));
                        }
                        if (min_d < std::numeric_limits<int>::max() && min_d >= 1) {
                            DagCounterPool pool;
                            pool.res_var = rv;
                            pool.carrier_var = -1;
                            pool.min_drop = min_d;
                            pool.max_goals_per_step = max_gps;
                            pool.longest_rem = cand.longest_rem;
                            pool.dep_goals.reserve(dep_gs.size());
                            for (int g : dep_gs) {
                                pool.dep_goals.push_back(
                                    DagGoalEntry{fdr_.fact_to_var(g), fdr_.fact_to_val(g), -1});
                            }
                            dag_counters_.push_back(std::move(pool));
                        }
                    }
                }

                // Mechanism 2: Carrier-Coupled Consumption (every op touching carrier c strictly drops rv)
                if (dag_counters_.size() < 8ULL) {
                    std::vector<std::uint8_t> c_touched(static_cast<std::size_t>(num_vars_), 0);
                    std::vector<std::uint8_t> c_free(static_cast<std::size_t>(num_vars_), 0);
                    std::vector<int> c_min_drop(static_cast<std::size_t>(num_vars_),
                                                std::numeric_limits<int>::max());
                    for (std::size_t oi = 0; oi < num_ops; ++oi) {
                        if (!op_ok[oi]) continue;
                        const auto& op = task_.operators[oi];
                        const int d = op_drop[oi];
                        auto touch_c = [&](int f) {
                            if (f < 0 || f >= n_base) return;
                            const int cv = fdr_.fact_to_var(f);
                            if (cv == rv) return;
                            c_touched[static_cast<std::size_t>(cv)] = 1;
                            if (d <= 0) {
                                c_free[static_cast<std::size_t>(cv)] = 1;
                            } else {
                                c_min_drop[static_cast<std::size_t>(cv)] =
                                    std::min(c_min_drop[static_cast<std::size_t>(cv)], d);
                            }
                        };
                        for (int f : op.add_effects) touch_c(f);
                        for (int f : op.del_effects) touch_c(f);
                        for (const auto& ce : op.cond_effects) {
                            for (int f : ce.adds) touch_c(f);
                            for (int f : ce.dels) touch_c(f);
                        }
                    }

                    for (int cv = 0; cv < num_vars_ && dag_counters_.size() < 8ULL; ++cv) {
                        if (cv == rv || !c_touched[static_cast<std::size_t>(cv)] ||
                            c_free[static_cast<std::size_t>(cv)]) {
                            continue;
                        }
                        if (fdr_.var_domain_size(cv) < 2 ||
                            c_min_drop[static_cast<std::size_t>(cv)] <= 0 ||
                            c_min_drop[static_cast<std::size_t>(cv)] >= std::numeric_limits<int>::max()) {
                            continue;
                        }

                        // Map each positive goal g to a unique required value of carrier cv (if every achiever requires it)
                        std::vector<int> g_req_c(nr_base_sz, -2); // -2: unseen, -1: conflicting/none, >=0: unique req val
                        for (std::size_t oi = 0; oi < num_ops; ++oi) {
                            if (!op_ok[oi]) continue;
                            const auto& op = task_.operators[oi];
                            int op_c_val = -1;
                            for (int f : op.pos_pre) {
                                if (f >= 0 && f < n_base && fdr_.fact_to_var(f) == cv) {
                                    op_c_val = fdr_.fact_to_val(f);
                                    break;
                                }
                            }
                            auto note_ach = [&](int af, int req_val) {
                                if (af < 0 || af >= n_base || !is_pos_goal[static_cast<std::size_t>(af)]) return;
                                int& slot = g_req_c[static_cast<std::size_t>(af)];
                                if (req_val < 0) {
                                    slot = -1;
                                } else if (slot == -2) {
                                    slot = req_val;
                                } else if (slot != req_val) {
                                    slot = -1;
                                }
                            };
                            for (int af : op.add_effects) note_ach(af, op_c_val);
                            for (const auto& ce : op.cond_effects) {
                                int ce_c_val = op_c_val;
                                bool ce_bad = false;
                                for (int f : ce.pos_cond) {
                                    if (f >= 0 && f < n_base && fdr_.fact_to_var(f) == cv) {
                                        const int val = fdr_.fact_to_val(f);
                                        if (ce_c_val < 0) ce_c_val = val;
                                        else if (ce_c_val != val) {
                                            ce_bad = true;
                                            break;
                                        }
                                    }
                                }
                                if (ce_bad) continue;
                                for (int af : ce.adds) note_ach(af, ce_c_val);
                            }
                        }

                        DagCounterPool pool;
                        pool.res_var = rv;
                        pool.carrier_var = cv;
                        pool.min_drop = c_min_drop[static_cast<std::size_t>(cv)];
                        pool.max_goals_per_step = 1;
                        pool.longest_rem = cand.longest_rem;

                        std::vector<int> distinct_reqs;
                        for (int g : uniq_pos_goals) {
                            const int gv = fdr_.fact_to_var(g);
                            const int gval = fdr_.fact_to_val(g);
                            int req = (gv == cv) ? gval : g_req_c[static_cast<std::size_t>(g)];
                            if (req >= 0) {
                                pool.dep_goals.push_back(DagGoalEntry{gv, gval, req});
                                distinct_reqs.push_back(req);
                            }
                        }
                        std::sort(distinct_reqs.begin(), distinct_reqs.end());
                        distinct_reqs.erase(std::unique(distinct_reqs.begin(), distinct_reqs.end()),
                                            distinct_reqs.end());
                        if (!distinct_reqs.empty()) {
                            dag_counters_.push_back(std::move(pool));
                        }
                    }
                }
            }
        }
    }

    if (!dag_counters_.empty()) {
        var_to_dag_counters_.resize(static_cast<std::size_t>(num_vars_));
        for (int dk = 0; dk < static_cast<int>(dag_counters_.size()); ++dk) {
            const auto& pool = dag_counters_[static_cast<std::size_t>(dk)];
            var_to_dag_counters_[static_cast<std::size_t>(pool.res_var)].push_back(dk);
            if (pool.carrier_var >= 0) {
                var_to_dag_counters_[static_cast<std::size_t>(pool.carrier_var)].push_back(dk);
            }
            for (const auto& g : pool.dep_goals) {
                var_to_dag_counters_[static_cast<std::size_t>(g.goal_var)].push_back(dk);
            }
        }
        for (auto& lst : var_to_dag_counters_) {
            if (lst.size() > 1ULL) {
                std::sort(lst.begin(), lst.end());
                lst.erase(std::unique(lst.begin(), lst.end()), lst.end());
            }
        }
    }
}

void DeadEndNogoodDB::seed_structural_dead_ends(const H2Result* h2) {
    if (structural_seeded_) return;
    structural_seeded_ = true;

    if (task_.has_axioms() || task_.has_extra_conds() ||
        num_vars_ <= 0 || task_.num_base_facts <= 0) {
        return;
    }

    const int n_base = task_.num_base_facts;

    // 1. O(|V|+|O|) DTG Sink-Trap Prepass (works even when h2 == nullptr!).
    //    For every goal variable v, run forward BFS from init_val and reverse BFS from all
    //    goal-compatible values on v's exact over-approximating DTG; any forward-reachable value d
    //    that cannot reach a goal value is a 100% sound reachable unit dead end!
    if (utraps_enabled_) {
        std::vector<std::uint64_t> init_packed(static_cast<std::size_t>(words_per_state_), 0ULL);
        fdr_.pack(task_.initial_state, init_packed.data());

        std::vector<std::vector<int>> var_goal_pos(static_cast<std::size_t>(num_vars_));
        std::vector<std::vector<int>> var_goal_neg(static_cast<std::size_t>(num_vars_));
        for (int f : task_.goal_pos) {
            if (f >= 0 && f < n_base) {
                var_goal_pos[static_cast<std::size_t>(fdr_.fact_to_var(f))].push_back(fdr_.fact_to_val(f));
            }
        }
        for (int f : task_.goal_neg) {
            if (f >= 0 && f < n_base) {
                var_goal_neg[static_cast<std::size_t>(fdr_.fact_to_var(f))].push_back(fdr_.fact_to_val(f));
            }
        }

        std::vector<std::uint8_t> allowed;
        std::vector<std::uint8_t> fwd_reach;
        std::vector<std::uint8_t> can_reach;
        std::vector<std::vector<int>> rev_dtg;
        std::vector<int> bfs_q;

        for (int v : fdr_.goal_vars()) {
            if (v < 0 || v >= num_vars_) continue;
            const int ds = fdr_.var_domain_size(v);
            if (ds < 2 || ds > 16384) continue;

            allowed.assign(static_cast<std::size_t>(ds), 1);
            for (int req : var_goal_pos[static_cast<std::size_t>(v)]) {
                for (int d = 0; d < ds; ++d) {
                    if (d != req) allowed[static_cast<std::size_t>(d)] = 0;
                }
            }
            for (int forbid : var_goal_neg[static_cast<std::size_t>(v)]) {
                if (forbid >= 0 && forbid < ds) allowed[static_cast<std::size_t>(forbid)] = 0;
            }

            const auto& dtg = fdr_.var_dtg(v);

            // Forward BFS from init_val on dtg so unreachable values (e.g. already pruned by h^2)
            // never activate has_nogoods() with zero prunings.
            const int init_val = read_var_fast(init_packed.data(), v);
            fwd_reach.assign(static_cast<std::size_t>(ds), 0);
            bfs_q.clear();
            if (init_val >= 0 && init_val < ds) {
                fwd_reach[static_cast<std::size_t>(init_val)] = 1;
                bfs_q.push_back(init_val);
            }
            for (std::size_t qi = 0; qi < bfs_q.size(); ++qi) {
                const int u = bfs_q[qi];
                for (int w : dtg[static_cast<std::size_t>(u)]) {
                    if (w >= 0 && w < ds && !fwd_reach[static_cast<std::size_t>(w)]) {
                        fwd_reach[static_cast<std::size_t>(w)] = 1;
                        bfs_q.push_back(w);
                    }
                }
            }

            rev_dtg.assign(static_cast<std::size_t>(ds), {});
            for (int u = 0; u < ds; ++u) {
                for (int w : dtg[static_cast<std::size_t>(u)]) {
                    if (w >= 0 && w < ds) rev_dtg[static_cast<std::size_t>(w)].push_back(u);
                }
            }

            can_reach.assign(static_cast<std::size_t>(ds), 0);
            bfs_q.clear();
            for (int d = 0; d < ds; ++d) {
                if (allowed[static_cast<std::size_t>(d)]) {
                    can_reach[static_cast<std::size_t>(d)] = 1;
                    bfs_q.push_back(d);
                }
            }
            for (std::size_t qi = 0; qi < bfs_q.size(); ++qi) {
                const int w = bfs_q[qi];
                for (int u : rev_dtg[static_cast<std::size_t>(w)]) {
                    if (!can_reach[static_cast<std::size_t>(u)]) {
                        can_reach[static_cast<std::size_t>(u)] = 1;
                        bfs_q.push_back(u);
                    }
                }
            }

            int sink_cnt = 0;
            int goal_reach_cnt = 0;
            for (int d = 0; d < ds; ++d) {
                if (can_reach[static_cast<std::size_t>(d)]) {
                    ++goal_reach_cnt;
                } else if (fwd_reach[static_cast<std::size_t>(d)]) {
                    ++sink_cnt;
                }
            }
            if (sink_cnt == 0) continue;

            if (ds <= 64) {
                std::uint64_t mask = 0ULL;
                for (int d = 0; d < ds; ++d) {
                    if (fwd_reach[static_cast<std::size_t>(d)] &&
                        !can_reach[static_cast<std::size_t>(d)]) {
                        mask |= (1ULL << d);
                    }
                }
                NogoodLit nl;
                nl.var = v;
                nl.kind = LitKind::Mask64;
                nl.mask = mask;
                NogoodClause cl;
                cl.lits.push_back(nl);
                if (insert_clause(std::move(cl))) ++sink_trap_count_;
            } else if (sink_cnt <= 4) {
                NogoodLit nl;
                nl.var = v;
                nl.kind = LitKind::AllowSmall;
                nl.cnt = 0;
                for (int d = 0; d < ds; ++d) {
                    if (fwd_reach[static_cast<std::size_t>(d)] &&
                        !can_reach[static_cast<std::size_t>(d)]) {
                        nl.vals[nl.cnt++] = d;
                    }
                }
                NogoodClause cl;
                cl.lits.push_back(nl);
                if (insert_clause(std::move(cl))) ++sink_trap_count_;
            } else if (goal_reach_cnt <= 4) {
                NogoodLit nl;
                nl.var = v;
                nl.kind = LitKind::ForbidSmall;
                nl.cnt = 0;
                for (int d = 0; d < ds; ++d) {
                    if (can_reach[static_cast<std::size_t>(d)]) nl.vals[nl.cnt++] = d;
                }
                NogoodClause cl;
                cl.lits.push_back(nl);
                if (insert_clause(std::move(cl))) ++sink_trap_count_;
            } else {
                int added = 0;
                for (int d = 0; d < ds && added < 32; ++d) {
                    if (fwd_reach[static_cast<std::size_t>(d)] &&
                        !can_reach[static_cast<std::size_t>(d)]) {
                        NogoodLit nl;
                        nl.var = v;
                        nl.kind = LitKind::ExactVal;
                        nl.cnt = 1;
                        nl.vals[0] = d;
                        NogoodClause cl;
                        cl.lits.push_back(nl);
                        if (insert_clause(std::move(cl))) {
                            ++sink_trap_count_;
                            ++added;
                        }
                    }
                }
            }
        }
    }

    // 2. Save forward-sound h^2 mutex groups for lazy u-trap index construction on first dead end.
    if (utraps_enabled_ && h2 != nullptr && h2->computed && !h2->mutex_groups.empty()) {
        constexpr std::size_t kMaxSavedFMutexEntries = 400000;
        std::size_t entries = 0;
        saved_h2_mutex_groups_.clear();
        saved_h2_mutex_groups_.reserve(h2->mutex_groups.size());
        for (const auto& mg : h2->mutex_groups) {
            if (mg.size() < 2) continue;
            if (entries + mg.size() > kMaxSavedFMutexEntries) break;
            saved_h2_mutex_groups_.push_back(mg);
            entries += mg.size();
        }
    }

    // 3. Build unified resource-sufficiency pools (NrPool + DAG-DTG monotone counters).
    build_resource_pools();
}

bool DeadEndNogoodDB::eval_nr_pool(const std::uint64_t* packed,
                                   const NrPool& pool) const noexcept {
    int dem = 0;
    for (const auto& g : pool.dep_goals) {
        if (read_var_fast(packed, g.var) != g.val) ++dem;
    }
    if (dem == 0) return false;
    int static_supply = 0;
    for (const auto& r : pool.resources) {
        if (read_var_fast(packed, r.var) == r.val) {
            static_supply += r.wmax;
            if (static_supply >= dem) return false;
        }
    }
    return static_supply < dem;
}

bool DeadEndNogoodDB::eval_dag_counter(const std::uint64_t* packed,
                                       const DagCounterPool& pool) const noexcept {
    const int cur_v = read_var_fast(packed, pool.res_var);
    if (cur_v < 0 || cur_v >= static_cast<int>(pool.longest_rem.size())) return false;
    const int budget = pool.longest_rem[static_cast<std::size_t>(cur_v)];

    if (pool.carrier_var < 0) {
        // Direct mode
        const int max_possible_unsat = static_cast<int>(pool.dep_goals.size());
        const int max_needed_steps =
            (max_possible_unsat + pool.max_goals_per_step - 1) / pool.max_goals_per_step;
        if (budget >= max_needed_steps * pool.min_drop) return false;

        int unsat = 0;
        for (const auto& g : pool.dep_goals) {
            if (read_var_fast(packed, g.goal_var) != g.goal_val) ++unsat;
        }
        if (unsat == 0) return false;
        const int req_steps = (unsat + pool.max_goals_per_step - 1) / pool.max_goals_per_step;
        return budget < req_steps * pool.min_drop;
    } else {
        // Carrier-coupled mode
        if (budget >= static_cast<int>(pool.dep_goals.size()) * pool.min_drop) return false;
        const int cur_c = read_var_fast(packed, pool.carrier_var);
        constexpr int kMaxSeen = 256;
        int seen[kMaxSeen];
        int seen_cnt = 0;
        for (const auto& g : pool.dep_goals) {
            if (read_var_fast(packed, g.goal_var) == g.goal_val) continue;
            const int rc = g.req_carrier_val;
            if (rc == cur_c) continue;
            bool dup = false;
            for (int i = 0; i < seen_cnt; ++i) {
                if (seen[i] == rc) {
                    dup = true;
                    break;
                }
            }
            if (!dup) {
                if (seen_cnt < kMaxSeen) {
                    seen[seen_cnt++] = rc;
                } else {
                    // Conservative cap: never risk false dead end if >256 distinct targets
                    return false;
                }
                if (budget < seen_cnt * pool.min_drop) {
                    return true;
                }
            }
        }
        return false;
    }
}

bool DeadEndNogoodDB::matches_resource_pools_any(const std::uint64_t* packed) const noexcept {
    for (const auto& pool : nr_pools_) {
        if (eval_nr_pool(packed, pool)) return true;
    }
    for (const auto& pool : dag_counters_) {
        if (eval_dag_counter(packed, pool)) return true;
    }
    return false;
}

bool DeadEndNogoodDB::matches_ctrl_forb(const std::uint64_t* packed) const noexcept {
    const int cval = read_var_fast(packed, ctrl_var_);
    if (static_cast<unsigned>(cval) >= static_cast<unsigned>(ctrl_domain_size_)) {
        return false;
    }
    if (ctrl_dead_val_[static_cast<std::size_t>(cval)]) {
        return true;
    }
    const int beg = ctrl_forb_off_[static_cast<std::size_t>(cval)];
    const int end = ctrl_forb_off_[static_cast<std::size_t>(cval + 1)];
    for (int i = beg; i < end; ++i) {
        const CtrlForbAtom& a = ctrl_forb_atoms_[static_cast<std::size_t>(i)];
        if (read_var_fast(packed, a.var) == a.val) {
            return true;
        }
    }
    return false;
}

bool DeadEndNogoodDB::matches_changed(const std::uint64_t* packed,
                                      const std::vector<int>& changed_vars) const noexcept {
    if (changed_vars.empty()) return false;

    if (has_ctrl_forb_) {
        bool ctrl_relevant = false;
        for (int v : changed_vars) {
            if (v >= 0 && v < num_vars_ &&
                ctrl_forb_var_mask_[static_cast<std::size_t>(v)]) {
                ctrl_relevant = true;
                break;
            }
        }
        if (ctrl_relevant && matches_ctrl_forb(packed)) {
            return true;
        }
    }

    if (has_h2_pairs_) {
        for (int v : changed_vars) {
            if (v < 0 || v >= num_vars_) continue;
            if (!h2_var_has_pair_[static_cast<std::size_t>(v)]) continue;
            const int val = read_var_fast(packed, v);
            const int a = h2_var_atom_off_[static_cast<std::size_t>(v)] + val;
            const int beg = h2_pair_off_[static_cast<std::size_t>(a)];
            const int end = h2_pair_off_[static_cast<std::size_t>(a + 1)];
            for (int i = beg; i < end; ++i) {
                const H2Partner& p = h2_pair_partners_[static_cast<std::size_t>(i)];
                const int pv = read_var_fast(packed, p.var);
                if (p.neq ? (pv != p.val) : (pv == p.val)) {
                    return true;
                }
            }
            if (has_h2_neq_) {
                const int nb = h2_var_neq_off_[static_cast<std::size_t>(v)];
                const int ne = h2_var_neq_off_[static_cast<std::size_t>(v + 1)];
                for (int i = nb; i < ne; ++i) {
                    const H2NeqEntry& e = h2_var_neq_entries_[static_cast<std::size_t>(i)];
                    if (val == e.self_forbid_val) continue;
                    const int pv = read_var_fast(packed, e.partner.var);
                    if (e.partner.neq ? (pv != e.partner.val) : (pv == e.partner.val)) {
                        return true;
                    }
                }
            }
        }
    }

    if (!word0_pairs_.empty()) {
        const std::uint64_t w0 = packed[0];
        const std::size_t n_w0 = word0_pairs_.size();
        bool scan_all = false;
        if (changed_vars.size() > 1ULL) {
            std::size_t est_work = 0;
            for (int v : changed_vars) {
                if (v < 0 || v >= num_vars_) continue;
                const int base = trig_var_atom_off_[static_cast<std::size_t>(v)];
                if (base >= 0) {
                    const int val = read_var_fast(packed, v);
                    if (static_cast<unsigned>(val) <
                        static_cast<unsigned>(var_ds_cache_[static_cast<std::size_t>(v)])) {
                        est_work += atom_word0_pairs_[static_cast<std::size_t>(base + val)].size();
                    }
                } else {
                    est_work += var_wide_word0_pairs_[static_cast<std::size_t>(v)].size();
                }
                if (est_work >= n_w0) {
                    scan_all = true;
                    break;
                }
            }
        }
        if (scan_all) {
            const Word0Pair* ptr = word0_pairs_.data();
            const int* ids = word0_ng_ids_.data();
            for (std::size_t i = 0; i < n_w0; ++i) {
                if ((w0 & ptr[i].mask) == ptr[i].exp) {
                    note_clause_hit(static_cast<std::size_t>(ids[i]));
                    return true;
                }
            }
        } else {
            for (int v : changed_vars) {
                if (v < 0 || v >= num_vars_) continue;
                const int base = trig_var_atom_off_[static_cast<std::size_t>(v)];
                if (base >= 0) {
                    const int val = read_var_fast(packed, v);
                    if (static_cast<unsigned>(val) <
                        static_cast<unsigned>(var_ds_cache_[static_cast<std::size_t>(v)])) {
                        const auto& bucket =
                            atom_word0_pairs_[static_cast<std::size_t>(base + val)];
                        const auto& ids =
                            atom_word0_ng_ids_[static_cast<std::size_t>(base + val)];
                        const Word0Pair* ptr = bucket.data();
                        const std::size_t sz = bucket.size();
                        for (std::size_t i = 0; i < sz; ++i) {
                            if ((w0 & ptr[i].mask) == ptr[i].exp) {
                                note_clause_hit(static_cast<std::size_t>(ids[i]));
                                return true;
                            }
                        }
                    }
                } else {
                    const auto& bucket = var_wide_word0_pairs_[static_cast<std::size_t>(v)];
                    const auto& ids = var_wide_word0_ng_ids_[static_cast<std::size_t>(v)];
                    const Word0Pair* ptr = bucket.data();
                    const std::size_t sz = bucket.size();
                    for (std::size_t i = 0; i < sz; ++i) {
                        if ((w0 & ptr[i].mask) == ptr[i].exp) {
                            note_clause_hit(static_cast<std::size_t>(ids[i]));
                            return true;
                        }
                    }
                }
            }
        }
    }

    if (!compiled_clauses_.empty()) {
        const std::size_t n_cc = compiled_clauses_.size();
        bool scan_all = false;
        if (changed_vars.size() > 1ULL) {
            std::size_t est_work = 0;
            for (int v : changed_vars) {
                if (v < 0 || v >= num_vars_) continue;
                const int base = trig_var_atom_off_[static_cast<std::size_t>(v)];
                if (base >= 0) {
                    const int val = read_var_fast(packed, v);
                    if (static_cast<unsigned>(val) <
                        static_cast<unsigned>(var_ds_cache_[static_cast<std::size_t>(v)])) {
                        est_work += atom_gen_triggers_[static_cast<std::size_t>(base + val)].size();
                    }
                }
                est_work += var_wide_gen_triggers_[static_cast<std::size_t>(v)].size();
                if (est_work >= n_cc) {
                    scan_all = true;
                    break;
                }
            }
        }
        if (scan_all) {
            const CompiledClause* ptr = compiled_clauses_.data();
            for (std::size_t i = 0; i < n_cc; ++i) {
                if (eval_compiled_clause(packed, ptr[i])) {
                    note_clause_hit(static_cast<std::size_t>(ptr[i].ng_id));
                    return true;
                }
            }
        } else {
            auto scan_gen_bucket = [&](const std::vector<GenTrigger>& bucket) noexcept -> bool {
                const GenTrigger* ptr = bucket.data();
                const std::size_t sz = bucket.size();
                for (std::size_t i = 0; i < sz; ++i) {
                    const GenTrigger& t = ptr[i];
                    const std::uint32_t tag = t.tag;
                    if ((tag & kTagFilterIsMask) == 0U) {
                        if ((packed[t.word0] & t.mask0) != t.exp0) continue;
                    } else {
                        const unsigned val = static_cast<unsigned>(
                            (packed[t.word0] >> (t.exp0 & 63ULL)) & (t.exp0 >> 8ULL));
                        if (((t.mask0 >> val) & 1ULL) == 0ULL) continue;
                    }
                    const CompiledClause& cc =
                        compiled_clauses_[static_cast<std::size_t>(tag & kTagIdxMask)];
                    if ((tag & kTagSelfSufficient) != 0U) {
                        note_clause_hit(static_cast<std::size_t>(cc.ng_id));
                        return true;
                    }
                    if (eval_compiled_tail(packed, cc)) {
                        note_clause_hit(static_cast<std::size_t>(cc.ng_id));
                        return true;
                    }
                }
                return false;
            };
            for (int v : changed_vars) {
                if (v < 0 || v >= num_vars_) continue;
                const int base = trig_var_atom_off_[static_cast<std::size_t>(v)];
                if (base >= 0) {
                    const int val = read_var_fast(packed, v);
                    if (static_cast<unsigned>(val) <
                        static_cast<unsigned>(var_ds_cache_[static_cast<std::size_t>(v)])) {
                        const auto& ab = atom_gen_triggers_[static_cast<std::size_t>(base + val)];
                        if (!ab.empty() && scan_gen_bucket(ab)) return true;
                    }
                }
                const auto& wb = var_wide_gen_triggers_[static_cast<std::size_t>(v)];
                if (!wb.empty() && scan_gen_bucket(wb)) return true;
            }
        }
    }

    if (!nr_pools_.empty()) {
        std::uint64_t checked_mask = 0ULL;
        for (int v : changed_vars) {
            if (v < 0 || v >= num_vars_) continue;
            for (int pk : var_to_nr_pools_[static_cast<std::size_t>(v)]) {
                const std::uint64_t bit = 1ULL << static_cast<unsigned>(pk);
                if (checked_mask & bit) continue;
                checked_mask |= bit;
                if (eval_nr_pool(packed, nr_pools_[static_cast<std::size_t>(pk)])) {
                    return true;
                }
            }
        }
    }
    if (!dag_counters_.empty()) {
        std::uint64_t checked_mask = 0ULL;
        for (int v : changed_vars) {
            if (v < 0 || v >= num_vars_) continue;
            for (int dk : var_to_dag_counters_[static_cast<std::size_t>(v)]) {
                const std::uint64_t bit = 1ULL << static_cast<unsigned>(dk);
                if (checked_mask & bit) continue;
                checked_mask |= bit;
                if (eval_dag_counter(packed, dag_counters_[static_cast<std::size_t>(dk)])) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool DeadEndNogoodDB::matches_clauses_only(const std::uint64_t* packed) const noexcept {
    if (!word0_pairs_.empty()) {
        const std::uint64_t w0 = packed[0];
        const Word0Pair* ptr = word0_pairs_.data();
        const int* ids = word0_ng_ids_.data();
        const std::size_t n = word0_pairs_.size();
        for (std::size_t i = 0; i < n; ++i) {
            if ((w0 & ptr[i].mask) == ptr[i].exp) {
                note_clause_hit(static_cast<std::size_t>(ids[i]));
                return true;
            }
        }
    }
    if (!compiled_clauses_.empty()) {
        const CompiledClause* ptr = compiled_clauses_.data();
        const std::size_t n = compiled_clauses_.size();
        for (std::size_t i = 0; i < n; ++i) {
            if (eval_compiled_clause(packed, ptr[i])) {
                note_clause_hit(static_cast<std::size_t>(ptr[i].ng_id));
                return true;
            }
        }
    }
    return false;
}

bool DeadEndNogoodDB::matches_clauses_since(const std::uint64_t* packed,
                                            std::uint64_t since_epoch) const noexcept {
    if (since_epoch >= clause_epoch_) return false;
    const std::uint64_t delta = clause_epoch_ - since_epoch;
    if (delta <= kRecentEpochRingSize) {
        const std::uint64_t w0 = packed[0];
        for (std::uint64_t e = since_epoch + 1ULL; e <= clause_epoch_; ++e) {
            const auto& [entry_ep, ng_id_u] =
                recent_epoch_ring_[static_cast<std::size_t>(e & (kRecentEpochRingSize - 1ULL))];
            if (entry_ep <= since_epoch) continue;
            const std::size_t uid = static_cast<std::size_t>(ng_id_u);
            if (uid >= nogoods_.size() || nogoods_[uid].dead) continue;
            const std::uint8_t tier = clause_tier_[uid];
            const int pos = clause_tier_pos_[uid];
            if (tier == 1U && pos >= 0) {
                const Word0Pair& wp = word0_pairs_[static_cast<std::size_t>(pos)];
                if ((w0 & wp.mask) == wp.exp) {
                    note_clause_hit(uid);
                    return true;
                }
            } else if (tier == 2U && pos >= 0) {
                if (eval_compiled_clause(packed, compiled_clauses_[static_cast<std::size_t>(pos)])) {
                    note_clause_hit(uid);
                    return true;
                }
            } else if (eval_clause(packed, nogoods_[uid])) {
                note_clause_hit(uid);
                return true;
            }
        }
        return false;
    }
    if (v27_mem_nov_ && !epoch_clause_log_.empty()) {
        auto it = std::upper_bound(
            epoch_clause_log_.begin(), epoch_clause_log_.end(), since_epoch,
            [](std::uint64_t ep, const std::pair<std::uint64_t, std::uint32_t>& entry) noexcept {
                return ep < entry.first;
            });
        const std::size_t suffix_len =
            static_cast<std::size_t>(epoch_clause_log_.end() - it);
        if (suffix_len == 0ULL) return false;
        const std::size_t full_scan_work = word0_pairs_.size() + compiled_clauses_.size();
        if (suffix_len < full_scan_work / 2ULL || full_scan_work == 0ULL) {
            const std::uint64_t w0 = packed[0];
            for (; it != epoch_clause_log_.end(); ++it) {
                const std::size_t uid = static_cast<std::size_t>(it->second);
                if (uid >= nogoods_.size() || nogoods_[uid].dead) continue;
                const std::uint8_t tier = clause_tier_[uid];
                const int pos = clause_tier_pos_[uid];
                if (tier == 1U && pos >= 0) {
                    const Word0Pair& wp = word0_pairs_[static_cast<std::size_t>(pos)];
                    if ((w0 & wp.mask) == wp.exp) {
                        note_clause_hit(uid);
                        return true;
                    }
                } else if (tier == 2U && pos >= 0) {
                    if (eval_compiled_clause(
                            packed, compiled_clauses_[static_cast<std::size_t>(pos)])) {
                        note_clause_hit(uid);
                        return true;
                    }
                } else if (eval_clause(packed, nogoods_[uid])) {
                    note_clause_hit(uid);
                    return true;
                }
            }
            return false;
        }
    }
    if (!word0_pairs_.empty() && since_epoch < max_word0_epoch_) {
        const std::uint64_t w0 = packed[0];
        const Word0Pair* ptr = word0_pairs_.data();
        const std::uint64_t* ep = word0_epochs_.data();
        const int* ids = word0_ng_ids_.data();
        const std::size_t n = word0_pairs_.size();
        for (std::size_t i = 0; i < n; ++i) {
            if (ep[i] > since_epoch && (w0 & ptr[i].mask) == ptr[i].exp) {
                note_clause_hit(static_cast<std::size_t>(ids[i]));
                return true;
            }
        }
    }
    if (!compiled_clauses_.empty() && since_epoch < max_gen_epoch_) {
        const CompiledClause* ptr = compiled_clauses_.data();
        const std::size_t n = compiled_clauses_.size();
        for (std::size_t i = 0; i < n; ++i) {
            if (ptr[i].epoch > since_epoch && eval_compiled_clause(packed, ptr[i])) {
                note_clause_hit(static_cast<std::size_t>(ptr[i].ng_id));
                return true;
            }
        }
    }
    return false;
}

bool DeadEndNogoodDB::matches_any(const std::uint64_t* packed) const noexcept {
    if (has_ctrl_forb_ && matches_ctrl_forb(packed)) {
        return true;
    }
    if (has_h2_pairs_) {
        for (int v : h2_active_vars_) {
            const int val = read_var_fast(packed, v);
            const int a = h2_var_atom_off_[static_cast<std::size_t>(v)] + val;
            const int beg = h2_pair_off_[static_cast<std::size_t>(a)];
            const int end = h2_pair_off_[static_cast<std::size_t>(a + 1)];
            for (int i = beg; i < end; ++i) {
                const H2Partner& p = h2_pair_partners_[static_cast<std::size_t>(i)];
                if (!p.neq && p.var <= v) continue;
                const int pv = read_var_fast(packed, p.var);
                if (p.neq ? (pv != p.val) : (pv == p.val)) {
                    return true;
                }
            }
            if (has_h2_neq_) {
                const int nb = h2_var_neq_off_[static_cast<std::size_t>(v)];
                const int ne = h2_var_neq_off_[static_cast<std::size_t>(v + 1)];
                for (int i = nb; i < ne; ++i) {
                    const H2NeqEntry& e = h2_var_neq_entries_[static_cast<std::size_t>(i)];
                    if (!e.partner.neq || e.partner.var <= v) continue;
                    if (val == e.self_forbid_val) continue;
                    if (read_var_fast(packed, e.partner.var) != e.partner.val) {
                        return true;
                    }
                }
            }
        }
    }
    if (matches_clauses_only(packed)) return true;
    if (matches_resource_pools_any(packed)) return true;
    return false;
}

bool DeadEndNogoodDB::try_learn_utrap(const std::uint64_t* packed) {
    if (!utraps_enabled_ || task_.has_axioms() || !ensure_capacity_for_insert()) return false;
    ++utrap_calls_;
    if (consecutive_utrap_fails_ >= 32ULL) {
        const std::uint64_t mask = (consecutive_utrap_fails_ >= 512ULL)
                                       ? 63ULL
                                       : ((consecutive_utrap_fails_ >= 128ULL) ? 15ULL : 3ULL);
        if ((utrap_calls_ & mask) != 0ULL) return false;
    }
    if (!utrap_index_built_) {
        ensure_utrap_index();
        if (!utrap_index_built_) return false;
    }
    if (goal_lit_specs_.empty()) return false;
    if (!active_clause_ids_.empty() && matches_clauses_only(packed)) return false;

    const int n_base = task_.num_base_facts;
    constexpr std::size_t kMaxTrapSize = 10;
    constexpr int kMaxSubsetSize = 8;
    constexpr int kMaxSeedDeg = 64;
    constexpr std::size_t kMaxBreakerChecks = 1024;
    constexpr int kMaxFixpointPasses = 12;
    constexpr std::size_t kMaxGroupScan = 256;

    auto count_breakers = [&](int u, int val_u) -> int {
        const int a = utrap_var_atom_off_[static_cast<std::size_t>(u)] + val_u;
        int deg = atom_breaker_off_[static_cast<std::size_t>(a + 1)] -
                  atom_breaker_off_[static_cast<std::size_t>(a)];
        if (deg > kMaxSeedDeg) return deg;
        const int vb = var_uncond_breaker_off_[static_cast<std::size_t>(u)];
        const int ve = var_uncond_breaker_off_[static_cast<std::size_t>(u + 1)];
        for (int i = vb; i < ve; ++i) {
            if (var_uncond_breakers_[static_cast<std::size_t>(i)].dst_val != val_u) {
                ++deg;
                if (deg > kMaxSeedDeg) return deg;
            }
        }
        return deg;
    };

    // Collect unsatisfied goal variables with low outgoing breaker degree.
    auto& seeds = scratch_utrap_seeds_;
    seeds.clear();
    for (const auto& gs : goal_lit_specs_) {
        const int cur_val = read_var_fast(packed, gs.var);
        const bool violated = gs.neg ? (cur_val == gs.val) : (cur_val != gs.val);
        if (!violated) continue;
        bool dup = false;
        for (const auto& sc : seeds) {
            if (sc.var == gs.var) {
                dup = true;
                break;
            }
        }
        if (dup) continue;
        const int deg = count_breakers(gs.var, cur_val);
        if (deg <= kMaxSeedDeg) {
            seeds.push_back(UTrapSeedCand{deg, gs.var, cur_val, gs.val, gs.neg});
        }
    }
    if (seeds.empty()) {
        ++consecutive_utrap_fails_;
        return false;
    }
    std::sort(seeds.begin(), seeds.end(), [](const UTrapSeedCand& a, const UTrapSeedCand& b) {
        if (a.deg != b.deg) return a.deg < b.deg;
        return a.var < b.var;
    });

    const std::size_t max_seed_tries = std::min<std::size_t>(seeds.size(), 4ULL);
    auto& M_vars = scratch_utrap_m_vars_;
    M_vars.reserve(kMaxTrapSize);

    for (std::size_t si = 0; si < max_seed_tries; ++si) {
        if (utrap_m_stamp_ >= std::numeric_limits<int>::max() - 4) {
            std::fill(utrap_in_m_stamp_.begin(), utrap_in_m_stamp_.end(), 0);
            utrap_m_stamp_ = 1;
        } else {
            ++utrap_m_stamp_;
        }
        const int mst = utrap_m_stamp_;
        const int seed_var = seeds[si].var;
        const int seed_goal_val = seeds[si].goal_val;
        const std::uint8_t seed_goal_neg = seeds[si].goal_neg;

        M_vars.clear();
        auto add_to_M = [&](int v, int val) {
            const std::size_t uv = static_cast<std::size_t>(v);
            utrap_in_m_stamp_[uv] = mst;
            utrap_m_val_[uv] = val;
            utrap_m_mask_[uv] = (var_ds_cache_[uv] <= 64 && val >= 0 && val < 64)
                                    ? (1ULL << val)
                                    : 0ULL;
            M_vars.push_back(v);
        };
        add_to_M(seed_var, seeds[si].cur_val);

        auto is_val_in_Sv = [&](int v, int val) noexcept -> bool {
            const std::size_t uv = static_cast<std::size_t>(v);
            if (var_ds_cache_[uv] <= 64) {
                return (val >= 0 && val < 64) && (((utrap_m_mask_[uv] >> val) & 1ULL) != 0ULL);
            }
            return val == utrap_m_val_[uv];
        };

        // Returns true iff EVERY state in prod_{v' in M} S_{v'} provably falsifies at least
        // one precondition/condition of (op_id, ce_idx).
        auto is_cond_blocked_by_M = [&](int op_id, int ce_idx) -> bool {
            const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
            auto pos_blocked = [&](int f) -> bool {
                if (f < 0 || f >= n_base) return false;
                const int fv = fdr_.fact_to_var(f);
                const int fval = fdr_.fact_to_val(f);
                // Way 1: same FDR variable and fval is NOT in S_{fv}
                if (utrap_in_m_stamp_[static_cast<std::size_t>(fv)] == mst &&
                    !is_val_in_Sv(fv, fval)) {
                    return true;
                }
                // Way 2: forward-sound cross-variable mutex with EVERY value d in S_{mu}
                for (int mu : M_vars) {
                    const std::size_t umu = static_cast<std::size_t>(mu);
                    if (var_ds_cache_[umu] <= 64) {
                        std::uint64_t m = utrap_m_mask_[umu];
                        if (m == 0ULL) continue;
                        bool all_mutex = true;
                        while (m != 0ULL) {
                            const int d = std::countr_zero(m);
                            m &= (m - 1ULL);
                            const int mf = fdr_.var_fact(mu, d);
                            if (mf < 0 || !are_facts_fmutex(f, mf)) {
                                all_mutex = false;
                                break;
                            }
                        }
                        if (all_mutex) return true;
                    } else {
                        const int mf = fdr_.var_fact(mu, utrap_m_val_[umu]);
                        if (mf >= 0 && are_facts_fmutex(f, mf)) return true;
                    }
                }
                return false;
            };
            auto neg_blocked = [&](int f) -> bool {
                if (f < 0 || f >= n_base) return false;
                const int fv = fdr_.fact_to_var(f);
                const int fval = fdr_.fact_to_val(f);
                // Way 3: neg_pre / neg_cond contradicted by singleton S_{fv} == {fval}
                const std::size_t ufv = static_cast<std::size_t>(fv);
                if (utrap_in_m_stamp_[ufv] != mst) return false;
                if (var_ds_cache_[ufv] <= 64) {
                    return (fval >= 0 && fval < 64) && (utrap_m_mask_[ufv] == (1ULL << fval));
                }
                return utrap_m_val_[ufv] == fval;
            };

            for (int f : op.pos_pre) {
                if (pos_blocked(f)) return true;
            }
            for (int f : op.neg_pre) {
                if (neg_blocked(f)) return true;
            }
            if (ce_idx >= 0) {
                const auto& ce = op.cond_effects[static_cast<std::size_t>(ce_idx)];
                for (int f : ce.pos_cond) {
                    if (pos_blocked(f)) return true;
                }
                for (int f : ce.neg_cond) {
                    if (neg_blocked(f)) return true;
                }
            }
            return false;
        };

        // Collect all destination values w of v outside S_v reachable from u via (op_id, ce_idx).
        auto collect_leaving_vals = [&](int v, int u, int op_id, int ce_idx, int out_vals[8],
                                        int& out_cnt, bool& out_overflow) -> bool {
            out_cnt = 0;
            out_overflow = false;
            const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
            const auto& adds =
                (ce_idx < 0) ? op.add_effects : op.cond_effects[static_cast<std::size_t>(ce_idx)].adds;
            const auto& dels =
                (ce_idx < 0) ? op.del_effects : op.cond_effects[static_cast<std::size_t>(ce_idx)].dels;
            bool any_add_on_v = false;
            for (int f : adds) {
                if (f < 0 || f >= n_base || fdr_.fact_to_var(f) != v) continue;
                any_add_on_v = true;
                const int w = fdr_.fact_to_val(f);
                if (!is_val_in_Sv(v, w)) {
                    bool dup = false;
                    for (int k = 0; k < out_cnt; ++k) {
                        if (out_vals[k] == w) {
                            dup = true;
                            break;
                        }
                    }
                    if (!dup) {
                        if (out_cnt < 8) out_vals[out_cnt++] = w;
                        else out_overflow = true;
                    }
                }
            }
            if (!any_add_on_v) {
                bool uncond_adds_v = false;
                if (ce_idx >= 0) {
                    for (int f : op.add_effects) {
                        if (f >= 0 && f < n_base && fdr_.fact_to_var(f) == v) {
                            uncond_adds_v = true;
                            break;
                        }
                    }
                }
                if (!uncond_adds_v) {
                    const int nv = fdr_.var_none_val(v);
                    if (nv >= 0 && !is_val_in_Sv(v, nv)) {
                        for (int f : dels) {
                            if (f >= 0 && f < n_base && fdr_.fact_to_var(f) == v &&
                                fdr_.fact_to_val(f) == u) {
                                out_vals[out_cnt++] = nv;
                                break;
                            }
                        }
                    }
                }
            }
            return out_cnt > 0 || out_overflow;
        };

        auto find_best_blocker = [&](int op_id, int ce_idx, int& out_w, int& out_val) -> bool {
            const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
            int best_w = -1;
            int best_val = -1;
            int best_deg = std::numeric_limits<int>::max();

            auto consider = [&](int w, int cur_w) {
                if (w < 0 || w >= num_vars_ || utrap_in_m_stamp_[static_cast<std::size_t>(w)] == mst) {
                    return;
                }
                const int d = count_breakers(w, cur_w);
                if (d < best_deg || (d == best_deg && w < best_w)) {
                    best_deg = d;
                    best_w = w;
                    best_val = cur_w;
                }
            };

            auto scan_pos = [&](int f) {
                if (f < 0 || f >= n_base) return;
                const int fv = fdr_.fact_to_var(f);
                const int fval = fdr_.fact_to_val(f);
                const int cur_fv = read_var_fast(packed, fv);
                // Way 1: same FDR variable currently holds a different value
                if (cur_fv != fval) {
                    consider(fv, cur_fv);
                    if (best_deg == 0) return;
                }
                // Way 2: cross-variable forward-sound mutex partner currently true in `packed`
                if (!fact_to_fmg_off_.empty()) {
                    const int gb = fact_to_fmg_off_[static_cast<std::size_t>(f)];
                    const int ge = fact_to_fmg_off_[static_cast<std::size_t>(f + 1)];
                    for (int gi = gb; gi < ge && best_deg > 0; ++gi) {
                        const auto& mg = fmutex_groups_[static_cast<std::size_t>(
                            fact_to_fmg_dat_[static_cast<std::size_t>(gi)])];
                        const std::size_t lim = std::min(mg.size(), kMaxGroupScan);
                        for (std::size_t mi = 0; mi < lim; ++mi) {
                            const int f2 = mg[mi];
                            if (f2 == f) continue;
                            const int w = fdr_.fact_to_var(f2);
                            const int val2 = fdr_.fact_to_val(f2);
                            if (read_var_fast(packed, w) == val2) {
                                consider(w, val2);
                                if (best_deg == 0) return;
                            }
                        }
                    }
                }
            };
            auto scan_neg = [&](int f) {
                if (f < 0 || f >= n_base) return;
                const int fv = fdr_.fact_to_var(f);
                const int fval = fdr_.fact_to_val(f);
                // Way 3: neg_pre / neg_cond directly falsified because f is currently true
                if (read_var_fast(packed, fv) == fval) {
                    consider(fv, fval);
                }
            };

            for (int f : op.pos_pre) {
                scan_pos(f);
                if (best_deg == 0) break;
            }
            if (best_deg > 0) {
                for (int f : op.neg_pre) {
                    scan_neg(f);
                    if (best_deg == 0) break;
                }
            }
            if (ce_idx >= 0 && best_deg > 0) {
                const auto& ce = op.cond_effects[static_cast<std::size_t>(ce_idx)];
                for (int f : ce.pos_cond) {
                    scan_pos(f);
                    if (best_deg == 0) break;
                }
                if (best_deg > 0) {
                    for (int f : ce.neg_cond) {
                        scan_neg(f);
                        if (best_deg == 0) break;
                    }
                }
            }
            if (best_w < 0) return false;
            out_w = best_w;
            out_val = best_val;
            return true;
        };

        std::size_t work = 0;
        bool aborted = false;
        bool pass_mask_expanded = false;

        auto process_leaving_breaker = [&](int v, int op_id, int ce_idx, const int* out_vals,
                                           int out_cnt, bool out_overflow) -> bool {
            if (++work > kMaxBreakerChecks) {
                aborted = true;
                return false;
            }
            if (is_cond_blocked_by_M(op_id, ce_idx)) return true;

            // First try blocking via another variable outside M (keeps singleton traps compact)
            if (M_vars.size() < kMaxTrapSize) {
                int bw = -1, bval = -1;
                if (find_best_blocker(op_id, ce_idx, bw, bval)) {
                    add_to_M(bw, bval);
                    return true;
                }
            }

            // No external blocker (e.g. op is currently applicable in `packed`):
            // try bounded value-subset absorption (|S_v| <= 8) for ds <= 64!
            const std::size_t uv = static_cast<std::size_t>(v);
            if (!subset_utraps_enabled_ || out_overflow || out_cnt <= 0 ||
                var_ds_cache_[uv] > 64) {
                aborted = true;
                return false;
            }
            if (v == seed_var && seed_goal_neg != 0) {
                // Negative goal on seed_var requires singleton {seed_goal_val}
                aborted = true;
                return false;
            }
            std::uint64_t new_mask = utrap_m_mask_[uv];
            for (int k = 0; k < out_cnt; ++k) {
                const int w = out_vals[k];
                if (w < 0 || w >= 64) {
                    aborted = true;
                    return false;
                }
                if (v == seed_var && seed_goal_neg == 0 && w == seed_goal_val) {
                    aborted = true;
                    return false;
                }
                new_mask |= (1ULL << w);
            }
            if (std::popcount(new_mask) > kMaxSubsetSize) {
                aborted = true;
                return false;
            }
            if (new_mask != utrap_m_mask_[uv]) {
                utrap_m_mask_[uv] = new_mask;
                pass_mask_expanded = true;
            }
            return true;
        };

        // Fixpoint closure loop:
        // - If no mask expands, finishes in a single linear pass over M_vars (zero overhead).
        // - If any S_v expands, re-scans all v in M_vars so any newly-unblocked breaker is handled.
        std::size_t scan_start = 0;
        for (int pass = 0; pass < kMaxFixpointPasses && !aborted; ++pass) {
            pass_mask_expanded = false;
            for (std::size_t mi = scan_start; mi < M_vars.size() && !aborted; ++mi) {
                const int v = M_vars[mi];
                const std::size_t uv = static_cast<std::size_t>(v);
                if (var_ds_cache_[uv] <= 64) {
                    std::uint64_t vm = utrap_m_mask_[uv];
                    while (vm != 0ULL && !aborted) {
                        const int u = std::countr_zero(vm);
                        vm &= (vm - 1ULL);
                        const int a = utrap_var_atom_off_[uv] + u;
                        const int ab = atom_breaker_off_[static_cast<std::size_t>(a)];
                        const int ae = atom_breaker_off_[static_cast<std::size_t>(a + 1)];
                        for (int i = ab; i < ae && !aborted; ++i) {
                            const auto& br = atom_breakers_[static_cast<std::size_t>(i)];
                            int out_vals[8];
                            int out_cnt = 0;
                            bool out_ov = false;
                            if (!collect_leaving_vals(v, u, br.op_id, br.ce_idx, out_vals, out_cnt,
                                                      out_ov)) {
                                continue;
                            }
                            process_leaving_breaker(v, br.op_id, br.ce_idx, out_vals, out_cnt,
                                                    out_ov);
                        }
                    }
                } else {
                    const int u = utrap_m_val_[uv];
                    const int a = utrap_var_atom_off_[uv] + u;
                    const int ab = atom_breaker_off_[static_cast<std::size_t>(a)];
                    const int ae = atom_breaker_off_[static_cast<std::size_t>(a + 1)];
                    for (int i = ab; i < ae && !aborted; ++i) {
                        const auto& br = atom_breakers_[static_cast<std::size_t>(i)];
                        int out_vals[8];
                        int out_cnt = 0;
                        bool out_ov = false;
                        if (!collect_leaving_vals(v, u, br.op_id, br.ce_idx, out_vals, out_cnt,
                                                  out_ov)) {
                            continue;
                        }
                        process_leaving_breaker(v, br.op_id, br.ce_idx, out_vals, out_cnt, out_ov);
                    }
                }
                if (aborted) break;

                const int vb = var_uncond_breaker_off_[uv];
                const int ve = var_uncond_breaker_off_[uv + 1];
                for (int i = vb; i < ve && !aborted; ++i) {
                    const auto& ub = var_uncond_breakers_[static_cast<std::size_t>(i)];
                    if (is_val_in_Sv(v, ub.dst_val)) continue;
                    const int w = ub.dst_val;
                    process_leaving_breaker(v, ub.op_id, ub.ce_idx, &w, 1, false);
                }
            }
            if (!pass_mask_expanded) break;
            scan_start = 0;
            if (pass + 1 == kMaxFixpointPasses) aborted = true;
        }

        // Strict independent read-only final verification pass (100% airtight soundness invariant!):
        // Verify:
        //  1. seed_var in M and EVERY value in S_{seed_var} violates the seed goal literal.
        //  2. Concrete state `packed` lies in prod_{v in M} S_v.
        //  3. EVERY breaker of EVERY v in M, EVERY u in S_v that can leave S_v is provably blocked
        //     across ALL combinations in prod_{v' in M} S_{v'}.
        if (!aborted && !M_vars.empty()) {
            bool verified = (utrap_in_m_stamp_[static_cast<std::size_t>(seed_var)] == mst);
            if (verified) {
                if (seed_goal_neg == 0) {
                    if (is_val_in_Sv(seed_var, seed_goal_val)) verified = false;
                } else {
                    const std::size_t usv = static_cast<std::size_t>(seed_var);
                    if (var_ds_cache_[usv] <= 64) {
                        if (utrap_m_mask_[usv] != (1ULL << seed_goal_val)) verified = false;
                    } else if (utrap_m_val_[usv] != seed_goal_val) {
                        verified = false;
                    }
                }
            }
            for (std::size_t mi = 0; mi < M_vars.size() && verified; ++mi) {
                const int v = M_vars[mi];
                const std::size_t uv = static_cast<std::size_t>(v);
                if (!is_val_in_Sv(v, read_var_fast(packed, v))) {
                    verified = false;
                    break;
                }
                if (var_ds_cache_[uv] <= 64) {
                    std::uint64_t vm = utrap_m_mask_[uv];
                    if (vm == 0ULL || std::popcount(vm) > kMaxSubsetSize) {
                        verified = false;
                        break;
                    }
                    while (vm != 0ULL && verified) {
                        const int u = std::countr_zero(vm);
                        vm &= (vm - 1ULL);
                        const int a = utrap_var_atom_off_[uv] + u;
                        const int ab = atom_breaker_off_[static_cast<std::size_t>(a)];
                        const int ae = atom_breaker_off_[static_cast<std::size_t>(a + 1)];
                        for (int i = ab; i < ae; ++i) {
                            const auto& br = atom_breakers_[static_cast<std::size_t>(i)];
                            int out_vals[8];
                            int out_cnt = 0;
                            bool out_ov = false;
                            if (collect_leaving_vals(v, u, br.op_id, br.ce_idx, out_vals, out_cnt,
                                                     out_ov) &&
                                !is_cond_blocked_by_M(br.op_id, br.ce_idx)) {
                                verified = false;
                                break;
                            }
                        }
                    }
                } else {
                    const int u = utrap_m_val_[uv];
                    const int a = utrap_var_atom_off_[uv] + u;
                    const int ab = atom_breaker_off_[static_cast<std::size_t>(a)];
                    const int ae = atom_breaker_off_[static_cast<std::size_t>(a + 1)];
                    for (int i = ab; i < ae; ++i) {
                        const auto& br = atom_breakers_[static_cast<std::size_t>(i)];
                        int out_vals[8];
                        int out_cnt = 0;
                        bool out_ov = false;
                        if (collect_leaving_vals(v, u, br.op_id, br.ce_idx, out_vals, out_cnt,
                                                 out_ov) &&
                            !is_cond_blocked_by_M(br.op_id, br.ce_idx)) {
                            verified = false;
                            break;
                        }
                    }
                }
                if (!verified) break;
                const int vb = var_uncond_breaker_off_[uv];
                const int ve = var_uncond_breaker_off_[uv + 1];
                for (int i = vb; i < ve; ++i) {
                    const auto& ub = var_uncond_breakers_[static_cast<std::size_t>(i)];
                    if (!is_val_in_Sv(v, ub.dst_val) && !is_cond_blocked_by_M(ub.op_id, ub.ce_idx)) {
                        verified = false;
                        break;
                    }
                }
            }

            if (verified) {
                std::sort(M_vars.begin(), M_vars.end());
                NogoodClause cl;
                cl.lits.reserve(M_vars.size());
                for (int v : M_vars) {
                    const std::size_t uv = static_cast<std::size_t>(v);
                    const int ds = var_ds_cache_[uv];
                    NogoodLit nl;
                    nl.var = v;
                    if (ds <= 64) {
                        nl.kind = LitKind::Mask64;
                        nl.mask = utrap_m_mask_[uv];
                    } else {
                        nl.kind = LitKind::ExactVal;
                        nl.cnt = 1;
                        nl.vals[0] = utrap_m_val_[uv];
                    }
                    cl.lits.push_back(nl);
                }
                if (insert_clause(std::move(cl))) {
                    consecutive_utrap_fails_ = 0;
                    ++utrap_count_;
                    ++learned_clause_count_;
                    return true;
                }
            }
        }
    }
    ++consecutive_utrap_fails_;
    return false;
}

bool DeadEndNogoodDB::learn_from_dead_end(const std::uint64_t* packed) {
    if (!learning_enabled_) {
        return utraps_enabled_ ? try_learn_utrap(packed) : false;
    }
    if (!eligible_ || init_failed_) {
        return utraps_enabled_ ? try_learn_utrap(packed) : false;
    }
    if (!ensure_capacity_for_insert()) {
        return false;
    }
    ++learn_calls_;
    // Streak-based adaptive throttling when repeated dead ends yield no new clauses
    // (e.g., oversized cuts, saturated variable caps, or un-compressible regions).
    if (consecutive_learn_fails_ >= 32ULL) {
        const std::uint64_t mask = (consecutive_learn_fails_ >= 512ULL)
                                       ? 63ULL
                                       : ((consecutive_learn_fails_ >= 128ULL) ? 15ULL : 3ULL);
        if ((learn_calls_ & mask) != 0ULL) return false;
    }
    if (!initialized_) {
        ensure_initialized();
        if (!initialized_) {
            return utraps_enabled_ ? try_learn_utrap(packed) : false;
        }
    }
    if (!active_clause_ids_.empty() && matches_clauses_only(packed)) {
        return false; // Already covered by an existing nogood clause
    }

    // 1. Run exact forward delete-relaxation RPG from `packed`
    if (rpg_stamp_ >= std::numeric_limits<int>::max() - 4) {
        std::fill(atom_rpg_stamp_.begin(), atom_rpg_stamp_.end(), 0);
        std::fill(rop_rpg_stamp_.begin(), rop_rpg_stamp_.end(), 0);
        rpg_stamp_ = 1;
    } else {
        ++rpg_stamp_;
    }
    const int st = rpg_stamp_;

    rpg_bfs_q_.clear();
    int unreached_goals = static_cast<int>(goal_atoms_.size());
    auto reach_atom = [&](int a) {
        if (atom_rpg_stamp_[static_cast<std::size_t>(a)] == st) return;
        atom_rpg_stamp_[static_cast<std::size_t>(a)] = st;
        rpg_bfs_q_.push_back(a);
        if (is_goal_atom_[static_cast<std::size_t>(a)]) --unreached_goals;
    };

    for (int v = 0; v < num_vars_; ++v) {
        reach_atom(var_atom_offset_[static_cast<std::size_t>(v)] + read_var_fast(packed, v));
    }
    for (int r : rpg_zero_pre_) {
        rop_rpg_stamp_[static_cast<std::size_t>(r)] = st;
        rop_rpg_rem_[static_cast<std::size_t>(r)] = 0;
        for (int i = rpg_add_offsets_[static_cast<std::size_t>(r)];
             i < rpg_add_offsets_[static_cast<std::size_t>(r) + 1]; ++i) {
            reach_atom(rpg_add_atoms_[static_cast<std::size_t>(i)]);
        }
    }
    for (std::size_t head = 0; head < rpg_bfs_q_.size() && unreached_goals > 0; ++head) {
        if ((head & 255ULL) == 0ULL) guard_.check_periodic();
        const int a = rpg_bfs_q_[head];
        const int beg = atom_to_rpg_offsets_[static_cast<std::size_t>(a)];
        const int end = atom_to_rpg_offsets_[static_cast<std::size_t>(a) + 1];
        for (int idx = beg; idx < end; ++idx) {
            const int r = atom_to_rpg_data_[static_cast<std::size_t>(idx)];
            if (rop_rpg_stamp_[static_cast<std::size_t>(r)] != st) {
                rop_rpg_stamp_[static_cast<std::size_t>(r)] = st;
                rop_rpg_rem_[static_cast<std::size_t>(r)] =
                    rpg_pre_offsets_[static_cast<std::size_t>(r) + 1] -
                    rpg_pre_offsets_[static_cast<std::size_t>(r)];
            }
            if (--rop_rpg_rem_[static_cast<std::size_t>(r)] == 0) {
                for (int ai = rpg_add_offsets_[static_cast<std::size_t>(r)];
                     ai < rpg_add_offsets_[static_cast<std::size_t>(r) + 1]; ++ai) {
                    reach_atom(rpg_add_atoms_[static_cast<std::size_t>(ai)]);
                }
            }
        }
    }

    if (unreached_goals <= 0) {
        // Plain RPG reached all goals -> attempt conflict-driven mutex-closed u-trap learning!
        if (utraps_enabled_ && try_learn_utrap(packed)) {
            consecutive_learn_fails_ = 0;
            return true;
        }
        ++consecutive_learn_fails_;
        return false;
    }

    // 2. Collect unreached goals sorted by fewest producers; retry up to 4 goals if cut > 24 vars.
    auto& goal_cands = scratch_goal_cands_;
    goal_cands.clear();
    goal_cands.reserve(static_cast<std::size_t>(unreached_goals));
    for (int ga : goal_atoms_) {
        if (atom_rpg_stamp_[static_cast<std::size_t>(ga)] != st) {
            const int prods =
                atom_add_rpg_offsets_[static_cast<std::size_t>(ga) + 1] -
                atom_add_rpg_offsets_[static_cast<std::size_t>(ga)];
            goal_cands.emplace_back(prods, ga);
        }
    }
    if (goal_cands.empty()) {
        ++consecutive_learn_fails_;
        return false;
    }
    std::sort(goal_cands.begin(), goal_cands.end());

    const std::size_t max_goal_tries = std::min<std::size_t>(goal_cands.size(), 4ULL);
    int chosen_seed_goal = -1;
    int active_cid = 0;

    for (std::size_t gi = 0; gi < max_goal_tries; ++gi) {
        const int seed_goal = goal_cands[gi].second;
        if (cut_id_ >= std::numeric_limits<int>::max() - 4) {
            std::fill(cut_stamp_.begin(), cut_stamp_.end(), 0);
            std::fill(cut_var_stamp_.begin(), cut_var_stamp_.end(), 0);
            cut_id_ = 1;
        } else {
            ++cut_id_;
        }
        const int cid = cut_id_;
        cut_q_.clear();
        cut_vars_buf_.clear();

        bool oversized = false;
        const std::size_t pre_mus_cut_cap = mus_enabled_ ? kMaxInitialCutVars : kMaxNogoodLits;
        auto add_to_cut = [&](int a) -> bool {
            if (cut_stamp_[static_cast<std::size_t>(a)] == cid) return true;
            const int v = atom_to_var(a);
            if (v >= 0) {
                if (cut_var_stamp_[static_cast<std::size_t>(v)] != cid) {
                    if (cut_vars_buf_.size() >= pre_mus_cut_cap) {
                        oversized = true;
                        return false;
                    }
                    cut_var_stamp_[static_cast<std::size_t>(v)] = cid;
                    cut_var_in_count_[static_cast<std::size_t>(v)] = 0;
                    cut_vars_buf_.push_back(v);
                }
                ++cut_var_in_count_[static_cast<std::size_t>(v)];
            } else if (cut_q_.size() >= 1024ULL) {
                oversized = true;
                return false;
            }
            cut_stamp_[static_cast<std::size_t>(a)] = cid;
            cut_q_.push_back(a);
            return true;
        };

        if (!add_to_cut(seed_goal)) continue;

        for (std::size_t qi = 0; qi < cut_q_.size() && !oversized; ++qi) {
            if ((qi & 255ULL) == 0ULL) guard_.check_periodic();
            const int e = cut_q_[qi];
            const int ab = atom_add_rpg_offsets_[static_cast<std::size_t>(e)];
            const int ae = atom_add_rpg_offsets_[static_cast<std::size_t>(e) + 1];
            for (int idx = ab; idx < ae && !oversized; ++idx) {
                const int r = atom_add_rpg_data_[static_cast<std::size_t>(idx)];
                const int pb = rpg_pre_offsets_[static_cast<std::size_t>(r)];
                const int pe = rpg_pre_offsets_[static_cast<std::size_t>(r) + 1];
                int chosen_p = -1;
                int chosen_rank = std::numeric_limits<int>::max();
                bool already_blocked = false;
                for (int pi = pb; pi < pe; ++pi) {
                    const int p = rpg_pre_atoms_[static_cast<std::size_t>(pi)];
                    if (atom_rpg_stamp_[static_cast<std::size_t>(p)] == st) continue;
                    if (cut_stamp_[static_cast<std::size_t>(p)] == cid) {
                        already_blocked = true;
                        break;
                    }
                    const int pv = atom_to_var(p);
                    const bool same_var = (pv >= 0 && cut_var_stamp_[static_cast<std::size_t>(pv)] == cid);
                    const int prods =
                        atom_add_rpg_offsets_[static_cast<std::size_t>(p) + 1] -
                        atom_add_rpg_offsets_[static_cast<std::size_t>(p)];
                    const int rank = (same_var ? 0 : 1000000) + std::min(prods, 999999);
                    if (rank < chosen_rank) {
                        chosen_rank = rank;
                        chosen_p = p;
                    }
                }
                if (already_blocked) continue;
                if (chosen_p < 0) {
                    oversized = true;
                    break;
                }
                if (!add_to_cut(chosen_p)) break;
            }
        }
        if (!oversized && !cut_vars_buf_.empty()) {
            chosen_seed_goal = seed_goal;
            active_cid = cid;
            break;
        }
    }
    if (chosen_seed_goal < 0 || cut_vars_buf_.empty()) {
        if (utraps_enabled_ && try_learn_utrap(packed)) {
            consecutive_learn_fails_ = 0;
            return true;
        }
        ++consecutive_learn_fails_;
        return false;
    }

    // 3b. Irreducible Nogood Minimization (MUS): iteratively test dropping each variable v
    //     from the cut via exact O(|B| * deg) complement RPG elimination (100% sound!).
    if (mus_enabled_ && cut_vars_buf_.size() >= 2ULL) {
        const int seed_var = atom_to_var(chosen_seed_goal);
        mus_active_atoms_ = cut_q_;
        constexpr std::size_t kMusPerVarCap = 4096;
        const std::size_t mus_total_cap =
            (cut_vars_buf_.size() > kMaxNogoodLits) ? 32768ULL : 16384ULL;
        std::size_t total_work = 0;

        // Test dropping variables in reverse BFS order (furthest from seed_goal first).
        auto& try_order = scratch_try_order_;
        try_order.assign(cut_vars_buf_.rbegin(), cut_vars_buf_.rend());
        bool any_dropped = false;

        for (int v_drop : try_order) {
            if (v_drop == seed_var || total_work >= mus_total_cap) continue;
            // Check if v_drop still has any atoms in mus_active_atoms_
            bool present = false;
            for (int a : mus_active_atoms_) {
                if (atom_to_var(a) == v_drop) {
                    present = true;
                    break;
                }
            }
            if (!present) continue;

            if (mus_stamp_ >= std::numeric_limits<int>::max() - 4) {
                std::fill(mus_in_u_stamp_.begin(), mus_in_u_stamp_.end(), 0);
                std::fill(mus_rop_fired_stamp_.begin(), mus_rop_fired_stamp_.end(), 0);
                mus_stamp_ = 1;
            } else {
                ++mus_stamp_;
            }
            const int mst = mus_stamp_;

            mus_removed_q_.clear();
            for (int a : mus_active_atoms_) {
                if (atom_to_var(a) == v_drop) {
                    mus_removed_q_.push_back(a);
                } else {
                    mus_in_u_stamp_[static_cast<std::size_t>(a)] = mst;
                }
            }

            std::size_t var_work = 0;
            bool goal_reached = false;
            bool cap_hit = false;

            for (std::size_t qi = 0; qi < mus_removed_q_.size() && !goal_reached && !cap_hit; ++qi) {
                const int p = mus_removed_q_[qi];
                const int beg = atom_to_rpg_offsets_[static_cast<std::size_t>(p)];
                const int end = atom_to_rpg_offsets_[static_cast<std::size_t>(p) + 1];
                for (int idx = beg; idx < end; ++idx) {
                    if (++var_work > kMusPerVarCap || ++total_work > mus_total_cap) {
                        cap_hit = true;
                        break;
                    }
                    const int r = atom_to_rpg_data_[static_cast<std::size_t>(idx)];
                    if (mus_rop_fired_stamp_[static_cast<std::size_t>(r)] == mst) continue;

                    // Only care if r adds at least one atom currently in U.
                    const int ab = rpg_add_offsets_[static_cast<std::size_t>(r)];
                    const int ae = rpg_add_offsets_[static_cast<std::size_t>(r) + 1];
                    bool adds_u = false;
                    for (int ai = ab; ai < ae; ++ai) {
                        if (mus_in_u_stamp_[static_cast<std::size_t>(
                                rpg_add_atoms_[static_cast<std::size_t>(ai)])] == mst) {
                            adds_u = true;
                            break;
                        }
                    }
                    if (!adds_u) continue;

                    // Check if r still has any precondition inside U.
                    const int pb = rpg_pre_offsets_[static_cast<std::size_t>(r)];
                    const int pe = rpg_pre_offsets_[static_cast<std::size_t>(r) + 1];
                    bool blocked_by_u = false;
                    for (int pi = pb; pi < pe; ++pi) {
                        if (mus_in_u_stamp_[static_cast<std::size_t>(
                                rpg_pre_atoms_[static_cast<std::size_t>(pi)])] == mst) {
                            blocked_by_u = true;
                            break;
                        }
                    }
                    if (blocked_by_u) continue;

                    // r fires! Remove all its added atoms from U.
                    mus_rop_fired_stamp_[static_cast<std::size_t>(r)] = mst;
                    for (int ai = ab; ai < ae; ++ai) {
                        const int e = rpg_add_atoms_[static_cast<std::size_t>(ai)];
                        if (mus_in_u_stamp_[static_cast<std::size_t>(e)] == mst) {
                            mus_in_u_stamp_[static_cast<std::size_t>(e)] = 0;
                            if (e == chosen_seed_goal) {
                                goal_reached = true;
                                break;
                            }
                            mus_removed_q_.push_back(e);
                        }
                    }
                    if (goal_reached) break;
                }
            }

            // ONLY drop v_drop when the fixpoint completed without hitting cap AND seed_goal stayed in U!
            if (!goal_reached && !cap_hit &&
                mus_in_u_stamp_[static_cast<std::size_t>(chosen_seed_goal)] == mst) {
                std::size_t w = 0;
                for (int a : mus_active_atoms_) {
                    if (mus_in_u_stamp_[static_cast<std::size_t>(a)] == mst) {
                        mus_active_atoms_[w++] = a;
                    }
                }
                mus_active_atoms_.resize(w);
                any_dropped = true;
            }
        }

        if (any_dropped && !mus_active_atoms_.empty()) {
            if (cut_id_ >= std::numeric_limits<int>::max() - 4) {
                std::fill(cut_stamp_.begin(), cut_stamp_.end(), 0);
                std::fill(cut_var_stamp_.begin(), cut_var_stamp_.end(), 0);
                cut_id_ = 1;
            } else {
                ++cut_id_;
            }
            active_cid = cut_id_;
            cut_vars_buf_.clear();
            for (int a : mus_active_atoms_) {
                cut_stamp_[static_cast<std::size_t>(a)] = active_cid;
                const int v = atom_to_var(a);
                if (v < 0) continue;
                if (cut_var_stamp_[static_cast<std::size_t>(v)] != active_cid) {
                    cut_var_stamp_[static_cast<std::size_t>(v)] = active_cid;
                    cut_var_in_count_[static_cast<std::size_t>(v)] = 0;
                    cut_vars_buf_.push_back(v);
                }
                ++cut_var_in_count_[static_cast<std::size_t>(v)];
            }
        }
    }

    if (cut_vars_buf_.empty() || cut_vars_buf_.size() > kMaxNogoodLits) {
        if (utraps_enabled_ && try_learn_utrap(packed)) {
            consecutive_learn_fails_ = 0;
            return true;
        }
        ++consecutive_learn_fails_;
        return false;
    }

    // 4. Build general domain-size-unrestricted NogoodClause (100% sound for all ds >= 2)
    struct ScoredLit {
        int selectivity = 0; // smaller = stricter (checked first for fastest fail-fast)
        NogoodLit lit;
    };
    std::vector<ScoredLit> scored;
    scored.reserve(cut_vars_buf_.size());

    for (int v : cut_vars_buf_) {
        const int ds = var_domain_size_[static_cast<std::size_t>(v)];
        const int base = var_atom_offset_[static_cast<std::size_t>(v)];
        const int cur_val = fdr_.read_var_packed(packed, v);
        if (cut_stamp_[static_cast<std::size_t>(base + cur_val)] == active_cid) {
            return false; // Defensive soundness check
        }
        const int in_cnt = cut_var_in_count_[static_cast<std::size_t>(v)];
        const int out_cnt = ds - in_cnt;
        if (out_cnt <= 0) return false;

        NogoodLit lit;
        lit.var = v;
        int sel = out_cnt;
        if (ds <= 64) {
            lit.kind = LitKind::Mask64;
            std::uint64_t m = 0ULL;
            for (int d = 0; d < ds; ++d) {
                if (cut_stamp_[static_cast<std::size_t>(base + d)] != active_cid) {
                    m |= (1ULL << d);
                }
            }
            if (m == 0ULL || (((m >> cur_val) & 1ULL) == 0ULL)) return false;
            lit.mask = m;
            sel = std::popcount(m);
        } else if (out_cnt <= 4) {
            lit.kind = LitKind::AllowSmall;
            lit.cnt = 0;
            for (int d = 0; d < ds; ++d) {
                if (cut_stamp_[static_cast<std::size_t>(base + d)] != active_cid) {
                    lit.vals[lit.cnt++] = d;
                }
            }
            sel = lit.cnt;
        } else if (in_cnt <= 4) {
            lit.kind = LitKind::ForbidSmall;
            lit.cnt = 0;
            for (int d = 0; d < ds; ++d) {
                if (cut_stamp_[static_cast<std::size_t>(base + d)] == active_cid) {
                    lit.vals[lit.cnt++] = d;
                }
            }
            sel = ds - lit.cnt;
        } else {
            // Sound specialization: require exact cur_val (guaranteed not in B)
            lit.kind = LitKind::ExactVal;
            lit.cnt = 1;
            lit.vals[0] = cur_val;
            sel = 1;
        }
        scored.push_back(ScoredLit{sel, lit});
    }

    // Order literals by (selectivity ascending, var ascending) for fast fail-first evaluation
    std::sort(scored.begin(), scored.end(), [](const ScoredLit& a, const ScoredLit& b) {
        if (a.selectivity != b.selectivity) return a.selectivity < b.selectivity;
        return a.lit.var < b.lit.var;
    });

    NogoodClause cl;
    cl.lits.reserve(scored.size());
    for (const auto& sl : scored) {
        cl.lits.push_back(sl.lit);
    }

    if (insert_clause(std::move(cl))) {
        consecutive_learn_fails_ = 0;
        ++learned_clause_count_;
        return true;
    }
    ++consecutive_learn_fails_;
    return false;
}

} // namespace autoplan
