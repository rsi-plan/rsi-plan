#include "decoupled.hpp"

#include "potential_deadends.hpp"
#include "state_arena.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <iostream>
#include <limits>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace autoplan {

namespace {

constexpr int kMaxLeafDomain = 32768;
constexpr int kMaxTotalLeafWords = 512;
constexpr int kMaxDomLeafWords = 512;
constexpr int kMaxSimLeafDomain = 256;
constexpr int kMaxMonoVarDomain = 2048;
constexpr int kMaxMultiLeafVars = 4;
constexpr int kMaxMultiLeafStates = 256;
constexpr int kMaxHubEffSetFanout = 8;
constexpr std::size_t kMaxMultiCandsToCompile = 512;
constexpr std::size_t kMaxBfsWorkPerCand = 200000;
constexpr std::size_t kMaxTotalBfsWork = 4000000;
constexpr std::size_t kMaxCompressedRpgOps = 250000;
constexpr std::size_t kMaxDomBucketSize = 64;
constexpr std::size_t kMaxMonoDomBucketSize = 256;

struct VarTuple {
    std::array<int, kMaxMultiLeafVars> vars{-1, -1, -1, -1};
    int len = 0;

    bool operator==(const VarTuple& o) const noexcept {
        if (len != o.len) return false;
        for (int i = 0; i < len; ++i) {
            if (vars[static_cast<std::size_t>(i)] != o.vars[static_cast<std::size_t>(i)]) {
                return false;
            }
        }
        return true;
    }

    bool operator<(const VarTuple& o) const noexcept {
        if (len != o.len) return len < o.len;
        for (int i = 0; i < len; ++i) {
            if (vars[static_cast<std::size_t>(i)] != o.vars[static_cast<std::size_t>(i)]) {
                return vars[static_cast<std::size_t>(i)] < o.vars[static_cast<std::size_t>(i)];
            }
        }
        return false;
    }
};

struct VarTupleHash {
    std::size_t operator()(const VarTuple& t) const noexcept {
        std::uint64_t h = 0x9e3779b97f4a7c15ULL ^ static_cast<std::uint64_t>(t.len);
        for (int i = 0; i < t.len; ++i) {
            std::uint64_t x =
                static_cast<std::uint64_t>(static_cast<std::uint32_t>(t.vars[static_cast<std::size_t>(i)])) +
                0x9e3779b97f4a7c15ULL;
            x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
            x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
            h ^= x ^ (x >> 31);
            h = (h << 13) | (h >> 51);
        }
        return static_cast<std::size_t>(h);
    }
};

inline std::uint64_t pack_leaf_tuple(const std::array<int, kMaxMultiLeafVars>& vals, int len) noexcept {
    std::uint64_t k = 0ULL;
    for (int i = 0; i < len; ++i) {
        k |= (static_cast<std::uint64_t>(static_cast<std::uint16_t>(vals[static_cast<std::size_t>(i)]))
              << (i * 16));
    }
    return k;
}

inline int find_first_overlap(const std::uint64_t* a, const std::uint64_t* b, int nw) noexcept {
    for (int w = 0; w < nw; ++w) {
        const std::uint64_t m = a[w] & b[w];
        if (m != 0ULL) return (w << 6) + std::countr_zero(m);
    }
    return -1;
}

inline bool has_overlap(const std::uint64_t* a, const std::uint64_t* b, int nw) noexcept {
    for (int w = 0; w < nw; ++w) {
        if ((a[w] & b[w]) != 0ULL) return true;
    }
    return false;
}

inline int find_first_set_bit(const std::uint64_t* a, int nw) noexcept {
    for (int w = 0; w < nw; ++w) {
        if (a[w] != 0ULL) return (w << 6) + std::countr_zero(a[w]);
    }
    return -1;
}

inline std::uint64_t hash_center_words_masked(const std::uint64_t* w,
                                              const std::uint64_t* mask,
                                              int n) noexcept {
    std::uint64_t h = 0x9e3779b97f4a7c15ULL ^ static_cast<std::uint64_t>(n);
    for (int i = 0; i < n; ++i) {
        std::uint64_t x = (w[i] & mask[i]) + 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        h ^= x ^ (x >> 31);
        h = (h << 13) | (h >> 51);
    }
    return h;
}

inline std::uint64_t hash_exact_leaf_mono_key(const std::uint64_t* st,
                                              const std::uint64_t* cmask,
                                              int c_words,
                                              int total_leaf_words) noexcept {
    std::uint64_t h = hash_center_words_masked(st, cmask, c_words);
    for (int i = 0; i < total_leaf_words; ++i) {
        std::uint64_t x = st[c_words + i] + 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        h ^= x ^ (x >> 31);
        h = (h << 13) | (h >> 51);
    }
    return h;
}

constexpr std::size_t kDecNov1Bits = 1ULL << 23; // 1 MiB
constexpr std::size_t kDecNov1Words = kDecNov1Bits / 64ULL;
constexpr std::uint64_t kDecNov1Mask = kDecNov1Bits - 1ULL;
constexpr std::size_t kDecTypeBuckets = 16384ULL;
constexpr std::uint64_t kDecTypeMask = kDecTypeBuckets - 1ULL;

inline std::uint64_t dec_splitmix64(std::uint64_t x) noexcept {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

inline std::uint64_t dec_hash64_2(std::uint64_t a, std::uint64_t b) noexcept {
    return dec_splitmix64(dec_splitmix64(a) ^ (b + 0x9e3779b97f4a7c15ULL));
}

inline bool dec_test_and_set_bit(std::vector<std::uint64_t>& bits, std::uint64_t idx) noexcept {
    const std::size_t word = static_cast<std::size_t>(idx >> 6);
    const std::uint64_t mask = 1ULL << (idx & 63ULL);
    const bool was_set = (bits[word] & mask) != 0ULL;
    bits[word] |= mask;
    return !was_set;
}

struct LazyDecEdge {
    float h1 = 0.0f;
    float h2 = 0.0f;
    std::uint32_t seq = 0;
    std::uint32_t parent_id = 0;
    std::int32_t cop_idx = -1; // >= 0: lazy edge (parent_id, cop_idx); < 0: eager node_id = parent_id

    bool operator>(const LazyDecEdge& o) const noexcept {
        if (h1 != o.h1) return h1 > o.h1;
        if (h2 != o.h2) return h2 > o.h2;
        return seq > o.seq;
    }
};

struct LazyDecEdgeCmp {
    static inline thread_local std::uint32_t active_seq_mix = 0U;

    bool operator()(const LazyDecEdge& a, const LazyDecEdge& b) const noexcept {
        if (a.h1 != b.h1) return a.h1 > b.h1;
        if (a.h2 != b.h2) return a.h2 > b.h2;
        const std::uint32_t seq_mix = active_seq_mix;
        if (seq_mix == 0U) return a.seq > b.seq;
        const std::uint32_t ka = (a.seq ^ seq_mix) * 2654435761U;
        const std::uint32_t kb = (b.seq ^ seq_mix) * 2654435761U;
        return ka > kb;
    }
};

struct DecSeqMixScope {
    std::uint32_t prev;
    explicit DecSeqMixScope(std::uint32_t mix) noexcept
        : prev(LazyDecEdgeCmp::active_seq_mix) {
        LazyDecEdgeCmp::active_seq_mix = mix;
    }
    ~DecSeqMixScope() noexcept { LazyDecEdgeCmp::active_seq_mix = prev; }
};

struct DecNodeMeta {
    std::int32_t parent_id = -1;
    std::int32_t cop_idx = -1;
    std::uint32_t g_depth = 0;
    std::uint32_t lm_off = 0;
    std::int32_t res_lb = 0;
    std::int32_t min_slack = std::numeric_limits<int>::max();
    std::uint8_t flags = 0; // bit 0: expanded, bit 1: res_evaluated, bit 2: lm_evaluated
};

inline bool decoupled_timed_out(bool enable, const ResourceGuard& guard, double dl) noexcept {
    return enable && guard.elapsed_sec() >= dl;
}

} // namespace

DecoupledEngine::DecoupledEngine(const Task& task,
                                 const FDREncoder& fdr,
                                 const LandmarkGraph& lm_graph,
                                 ResourceGuard& guard,
                                 bool allow_multivar,
                                 const DeadEndNogoodDB* nogoods,
                                 const PotentialDeadEndDetector* potentials,
                                 bool use_v22_decoupled,
                                 bool use_v23_decoupled,
                                 bool use_v24_decoupled,
                                 bool enable_v25_dec,
                                 double ctor_budget_sec,
                                 bool enable_v26_dec,
                                 bool enable_v27_dec,
                                 bool enable_v28_dec,
                                 bool enable_v29_dec)
    : task_(task),
      fdr_(fdr),
      lm_graph_(lm_graph),
      guard_(guard),
      num_vars_(fdr.num_vars()),
      potentials_(potentials),
      use_v22_decoupled_(use_v22_decoupled),
      use_v23_decoupled_(use_v23_decoupled),
      use_v24_decoupled_(use_v24_decoupled),
      enable_v25_dec_(enable_v25_dec),
      enable_v26_dec_(enable_v26_dec),
      enable_v27_dec_(enable_v27_dec),
      enable_v28_dec_(enable_v28_dec),
      enable_v29_dec_(enable_v29_dec) {
    (void)nogoods; // Soundness-first: never query full-state leaf-dependent nogoods on decoupled partial states.

    double ctor_start_sec = 0.0;
    const bool normal_ctor_budget = (ctor_budget_sec <= 0.0 || ctor_budget_sec >= 0.25);
    if (enable_v26_dec_) {
        const double now = guard_.elapsed_sec();
        ctor_start_sec = now;
        double eff_budget = (ctor_budget_sec > 0.0) ? ctor_budget_sec : 3.0;
        if (normal_ctor_budget && task_.operators.size() >= 100000ULL &&
            !(enable_v28_dec_ && ctor_budget_sec > 0.0 && task_.operators.size() > 250000ULL)) {
            eff_budget = std::max(eff_budget, 3.0);
        }
        ctor_dl_ = now + eff_budget;
        if (guard_.time_limit_sec() > 0.0) {
            const double rem = std::max(0.0, guard_.time_limit_sec() - now);
            ctor_dl_ = std::min(ctor_dl_, now + std::max(0.3, rem * 0.15));
        }
    }
    auto ctor_timed_out = [&]() noexcept -> bool {
        return decoupled_timed_out(enable_v26_dec_, guard_, ctor_dl_);
    };

    // Release partially constructed heavy member buffers on any early exit where active_ remains false.
    struct CleanupOnInactive {
        DecoupledEngine* self;
        ~CleanupOnInactive() noexcept {
            if (self->active_) return;
            auto release = [](auto& v) noexcept {
                using T = std::decay_t<decltype(v)>;
                T().swap(v);
            };
            release(self->goal_val_);
            release(self->none_val_);
            release(self->var_is_live_);
            release(self->leaf_vars_);
            release(self->var_to_leaf_);
            release(self->var_leaf_pos_);
            release(self->leaf_dom_);
            release(self->leaf_word_off_);
            release(self->leaf_nwords_);
            release(self->leaf_has_goal_);
            release(self->leaf_goal_mask_);
            release(self->leaf_goal_sink_mask_);
            release(self->leaf_has_cpre_);
            release(self->leaf_has_partial_eff_);
            release(self->leaf_cpre_mask_);
            release(self->leaf_cpre_ancestors_);
            release(self->pure_fork_goal_);
            release(self->leaf_state_vals_);
            release(self->leaf_state_facts_);
            release(self->leaf_tuple_to_id_);
            release(self->cvar_to_dep_leaves_);
            release(self->center_vars_);
            release(self->center_goal_vars_);
            release(self->center_neg_goals_);
            release(self->cvar_widx_);
            release(self->cvar_shift_);
            release(self->cvar_mask_);
            release(self->non_mono_center_mask_);
            release(self->leaf_has_sim_);
            release(self->leaf_strict_dom_by_);
            release(self->leaf_strict_dominates_);
            release(self->leaf_sim_by_);
            release(self->mono_center_vars_);
            release(self->leaf_edges_);
            release(self->leaf_any_edges_);
            release(self->cops_);
            release(self->csg_nodes_);
            release(self->fact_to_neg_slot_);
            release(self->tracked_neg_facts_);
            release(self->rpg_rel_prop_);
            release(self->rpg_flat_op_id_);
            release(self->rpg_flat_pre_off_);
            release(self->rpg_flat_pre_dat_);
            release(self->rpg_flat_add_off_);
            release(self->rpg_flat_add_dat_);
            release(self->rpg_flat_p2o_off_);
            release(self->rpg_flat_p2o_dat_);
            release(self->rpg_flat_unsat0_);
            release(self->rpg_flat_unsat_);
            release(self->rpg_flat_zero_ops_);
            release(self->rpg_flat_o_fired_);
            release(self->rpg_flat_dirty_ops_);
            release(self->rpg_pg_pre_off_);
            release(self->rpg_pg_pre_dat_);
            release(self->rpg_pg_rules_off_);
            release(self->rpg_pg_rules_dat_);
            release(self->rpg_rule_pre_group_);
            release(self->rpg_rule_add_off_);
            release(self->rpg_rule_add_dat_);
            release(self->rpg_rule_cops_off_);
            release(self->rpg_rule_cops_dat_);
            release(self->rpg_init_watch_off_);
            release(self->rpg_init_watch_dat_);
            release(self->rpg_zero_pgs_);
            release(self->rpg_pg_watch_pos_);
            release(self->rpg_pg_moved_);
            release(self->rpg_pg_fired_);
            release(self->rpg_dyn_head_);
            release(self->rpg_dyn_next_);
            release(self->rpg_dirty_pgs_);
            release(self->rpg_dirty_props_);
            release(self->rpg_dirty_p_stamp_);
            release(self->rpg_layer_);
            release(self->rpg_supp_);
            release(self->rpg_p_reached_);
            release(self->rpg_p_settled_);
            release(self->rpg_p_mark_);
            release(self->rpg_rule_used_);
            release(self->rpg_q_cur_);
            release(self->rpg_q_next_);
            release(self->rpg_g_q_);
            release(self->rpg_goal_props_);
            release(self->rpg_is_goal_);
            release(self->center_rev_cg_);
            release(self->center_goal_dtg_dist_);
        }
    } cleanup_on_inactive{this};

    const int nb = std::max(0, task_.num_base_facts);
    if (num_vars_ <= 0 || nb <= 0) {
        return;
    }

    // Check for conflicting goal_pos / goal_neg on the same FDR variable first.
    // Because every FDR variable is a verified mutex group, two distinct values for the same
    // FDR variable in goal_pos (or a direct goal_pos/goal_neg contradiction) proves unsolvability.
    goal_val_.assign(static_cast<std::size_t>(num_vars_), -1);
    std::vector<std::uint8_t> var_has_goal(static_cast<std::size_t>(num_vars_), 0);
    std::vector<std::vector<int>> var_goal_neg(static_cast<std::size_t>(num_vars_));
    for (int f : task_.goal_pos) {
        if (f >= 0 && f < nb) {
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            if (v >= 0 && v < num_vars_) {
                if (goal_val_[static_cast<std::size_t>(v)] >= 0 &&
                    goal_val_[static_cast<std::size_t>(v)] != val) {
                    goal_conflict_ = true;
                    active_ = true;
                    return;
                }
                goal_val_[static_cast<std::size_t>(v)] = val;
                var_has_goal[static_cast<std::size_t>(v)] = 1;
            }
        }
    }
    for (int f : task_.goal_neg) {
        if (f >= 0 && f < nb) {
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            if (v >= 0 && v < num_vars_) {
                if (goal_val_[static_cast<std::size_t>(v)] == val) {
                    goal_conflict_ = true;
                    active_ = true;
                    return;
                }
                var_goal_neg[static_cast<std::size_t>(v)].push_back(val);
                var_has_goal[static_cast<std::size_t>(v)] = 1;
            }
        }
    }
    for (int v = 0; v < num_vars_; ++v) {
        auto& gn = var_goal_neg[static_cast<std::size_t>(v)];
        if (!gn.empty()) {
            std::sort(gn.begin(), gn.end());
            gn.erase(std::unique(gn.begin(), gn.end()), gn.end());
            if (static_cast<int>(gn.size()) >= fdr_.var_domain_size(v)) {
                goal_conflict_ = true;
                active_ = true;
                return;
            }
        }
    }

    if (task_.has_axioms() || task_.goal_extra_cond >= 0 || num_vars_ <= 1) {
        return;
    }
    if (task_.operators.empty() || task_.operators.size() > 1200000ULL) {
        return;
    }

    // Require no conditional effects or extra_cond formulas for clean star factoring
    for (const auto& op : task_.operators) {
        if (!op.cond_effects.empty() || op.extra_cond >= 0) {
            return;
        }
    }
    if (ctor_timed_out()) return;

    // Exact backward-relevance pruning (STRIPS + neg_pre, zero axioms/CEs):
    // Any operator adding no backward-relevant positive fact and deleting no backward-relevant
    // negative fact can never be needed in any plan; any FDR variable whose facts are all
    // dead (never tested by goal or any relevant op) can be projected out cleanly, and
    // operators with identical live preconditions & live effects deduplicate to min-cost.
    const std::size_t num_raw_ops = task_.operators.size();
    fact_to_neg_slot_.assign(static_cast<std::size_t>(nb), -1);
    tracked_neg_facts_.clear();
    num_neg_props_ = 0;
    auto mark_neg_ctor = [&](int f) {
        if (f >= 0 && f < nb && fact_to_neg_slot_[static_cast<std::size_t>(f)] < 0) {
            fact_to_neg_slot_[static_cast<std::size_t>(f)] = num_neg_props_++;
            tracked_neg_facts_.push_back(f);
        }
    };
    for (int f : task_.goal_neg) mark_neg_ctor(f);
    for (const auto& op : task_.operators) {
        for (int f : op.neg_pre) mark_neg_ctor(f);
    }
    num_rpg_props_ = nb + num_neg_props_;

    std::vector<std::uint8_t> op_pre_ok(num_raw_ops, 1);
    std::vector<int> pre_mark(static_cast<std::size_t>(num_vars_), -1);
    std::vector<int> add_mark(static_cast<std::size_t>(num_vars_), -1);
    std::vector<int> touched_p;
    touched_p.reserve(16);

    // Pre-check mutually contradictory pos_pre on the same FDR variable and build CSR producer lists
    std::vector<int> prod_deg(static_cast<std::size_t>(num_rpg_props_), 0);
    std::vector<std::uint8_t> fact_add_mark(static_cast<std::size_t>(nb), 0);
    for (std::size_t oi = 0; oi < num_raw_ops; ++oi) {
        if ((oi & 8191ULL) == 0ULL) {
            guard_.check_periodic();
            if (ctor_timed_out()) return;
        }
        const auto& op = task_.operators[oi];
        touched_p.clear();
        bool ok = true;
        for (int f : op.pos_pre) {
            if (f < 0 || f >= nb) continue;
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            if (v < 0 || v >= num_vars_) continue;
            if (pre_mark[static_cast<std::size_t>(v)] >= 0 &&
                pre_mark[static_cast<std::size_t>(v)] != val) {
                ok = false;
                break;
            }
            if (pre_mark[static_cast<std::size_t>(v)] < 0) {
                pre_mark[static_cast<std::size_t>(v)] = val;
                touched_p.push_back(v);
            }
        }
        for (int v : touched_p) pre_mark[static_cast<std::size_t>(v)] = -1;
        if (!ok) {
            op_pre_ok[oi] = 0;
            continue;
        }
        for (int f : op.add_effects) {
            if (f >= 0 && f < nb && !fact_add_mark[static_cast<std::size_t>(f)]) {
                fact_add_mark[static_cast<std::size_t>(f)] = 1;
                ++prod_deg[static_cast<std::size_t>(f)];
            }
        }
        for (int f : op.del_effects) {
            if (f >= 0 && f < nb && !fact_add_mark[static_cast<std::size_t>(f)]) {
                const int slot = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                if (slot >= 0) ++prod_deg[static_cast<std::size_t>(nb + slot)];
            }
        }
        for (int f : op.add_effects) {
            if (f >= 0 && f < nb) fact_add_mark[static_cast<std::size_t>(f)] = 0;
        }
    }

    std::vector<int> prod_off(static_cast<std::size_t>(num_rpg_props_ + 1), 0);
    for (int p = 0; p < num_rpg_props_; ++p) {
        prod_off[static_cast<std::size_t>(p + 1)] =
            prod_off[static_cast<std::size_t>(p)] + prod_deg[static_cast<std::size_t>(p)];
    }
    std::vector<int> prod_dat(static_cast<std::size_t>(prod_off.back()));
    {
        std::vector<int> cur = prod_off;
        for (std::size_t oi = 0; oi < num_raw_ops; ++oi) {
            if (!op_pre_ok[oi]) continue;
            const auto& op = task_.operators[oi];
            for (int f : op.add_effects) {
                if (f >= 0 && f < nb && !fact_add_mark[static_cast<std::size_t>(f)]) {
                    fact_add_mark[static_cast<std::size_t>(f)] = 1;
                    prod_dat[static_cast<std::size_t>(cur[static_cast<std::size_t>(f)]++)] =
                        static_cast<int>(oi);
                }
            }
            for (int f : op.del_effects) {
                if (f >= 0 && f < nb && !fact_add_mark[static_cast<std::size_t>(f)]) {
                    const int slot = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                    if (slot >= 0) {
                        const int np = nb + slot;
                        prod_dat[static_cast<std::size_t>(cur[static_cast<std::size_t>(np)]++)] =
                            static_cast<int>(oi);
                    }
                }
            }
            for (int f : op.add_effects) {
                if (f >= 0 && f < nb) fact_add_mark[static_cast<std::size_t>(f)] = 0;
            }
        }
    }

    std::vector<std::uint8_t> rel_prop(static_cast<std::size_t>(num_rpg_props_), 0);
    std::vector<std::uint8_t> rel_op(num_raw_ops, 0);
    {
        std::vector<int> rq;
        rq.reserve(static_cast<std::size_t>(std::min(num_rpg_props_, 4096)));
        for (int f : task_.goal_pos) {
            if (f >= 0 && f < nb && !rel_prop[static_cast<std::size_t>(f)]) {
                rel_prop[static_cast<std::size_t>(f)] = 1;
                rq.push_back(f);
            }
        }
        for (int f : task_.goal_neg) {
            if (f >= 0 && f < nb) {
                const int slot = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                if (slot >= 0) {
                    const int np = nb + slot;
                    if (!rel_prop[static_cast<std::size_t>(np)]) {
                        rel_prop[static_cast<std::size_t>(np)] = 1;
                        rq.push_back(np);
                    }
                }
            }
        }
        for (std::size_t qi = 0; qi < rq.size(); ++qi) {
            if ((qi & 255ULL) == 0ULL) guard_.check_periodic();
            const int p = rq[qi];
            const int beg = prod_off[static_cast<std::size_t>(p)];
            const int end = prod_off[static_cast<std::size_t>(p + 1)];
            for (int k = beg; k < end; ++k) {
                const int oi = prod_dat[static_cast<std::size_t>(k)];
                if (rel_op[static_cast<std::size_t>(oi)]) continue;
                rel_op[static_cast<std::size_t>(oi)] = 1;
                const auto& op = task_.operators[static_cast<std::size_t>(oi)];
                for (int f : op.pos_pre) {
                    if (f >= 0 && f < nb && !rel_prop[static_cast<std::size_t>(f)]) {
                        rel_prop[static_cast<std::size_t>(f)] = 1;
                        rq.push_back(f);
                    }
                }
                for (int f : op.neg_pre) {
                    if (f >= 0 && f < nb) {
                        const int slot = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                        if (slot >= 0) {
                            const int np = nb + slot;
                            if (!rel_prop[static_cast<std::size_t>(np)]) {
                                rel_prop[static_cast<std::size_t>(np)] = 1;
                                rq.push_back(np);
                            }
                        }
                    }
                }
            }
        }
    }
    std::vector<int>().swap(prod_off);
    std::vector<int>().swap(prod_dat);
    std::vector<int>().swap(prod_deg);

    // Live FDR variables: those with at least one backward-relevant positive or negative fact.
    var_is_live_.assign(static_cast<std::size_t>(num_vars_), 0);
    int num_live_vars = 0;
    for (int f = 0; f < nb; ++f) {
        const std::size_t uf = static_cast<std::size_t>(f);
        const int slot = fact_to_neg_slot_[uf];
        if (rel_prop[uf] || (slot >= 0 && rel_prop[static_cast<std::size_t>(nb + slot)])) {
            const int v = fdr_.fact_to_var(f);
            if (v >= 0 && v < num_vars_ && !var_is_live_[static_cast<std::size_t>(v)]) {
                var_is_live_[static_cast<std::size_t>(v)] = 1;
                ++num_live_vars;
            }
        }
    }
    if (num_live_vars <= 1) {
        return;
    }

    // Deduplicate relevant operators that have identical (pos_pre, neg_pre, live_adds, live_dels),
    // retaining the lowest-cost representative op_id for concrete plan soundness & quality.
    // On huge uncompressed tasks (> 250k relevant ops), skip the 4-vector hash map to avoid
    // multi-million heap allocations in the constructor.
    std::size_t num_rel_ops = 0;
    for (std::uint8_t r : rel_op) num_rel_ops += r;
    std::vector<std::uint8_t> op_keep(num_raw_ops, 0);
    std::size_t num_live_dedup_ops = 0;
    const std::size_t max_comp_rpg_ops =
        use_v24_decoupled_ ? 600000ULL : kMaxCompressedRpgOps;
    if (num_rel_ops > max_comp_rpg_ops) {
        op_keep = rel_op;
        num_live_dedup_ops = num_rel_ops;
    } else {
        struct LiveOpKey {
            std::vector<int> pp;
            std::vector<int> np;
            std::vector<int> ae;
            std::vector<int> de;
            bool operator==(const LiveOpKey& o) const noexcept {
                return pp == o.pp && np == o.np && ae == o.ae && de == o.de;
            }
        };
        struct LiveOpKeyHash {
            std::size_t operator()(const LiveOpKey& k) const noexcept {
                std::uint64_t h = 0x9e3779b97f4a7c15ULL;
                auto mix_vec = [&](const std::vector<int>& v, std::uint64_t sep) {
                    h ^= sep;
                    for (int x : v) {
                        std::uint64_t z =
                            static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) +
                            0x9e3779b97f4a7c15ULL;
                        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
                        h ^= z ^ (z >> 31);
                        h = (h << 13) | (h >> 51);
                    }
                };
                mix_vec(k.pp, 1ULL);
                mix_vec(k.np, 2ULL);
                mix_vec(k.ae, 3ULL);
                mix_vec(k.de, 4ULL);
                return static_cast<std::size_t>(h);
            }
        };
        std::unordered_map<LiveOpKey, int, LiveOpKeyHash> seen_live_ops;
        seen_live_ops.reserve(std::min<std::size_t>(num_raw_ops, 131072ULL));
        LiveOpKey key;
        for (std::size_t oi = 0; oi < num_raw_ops; ++oi) {
            if ((oi & 8191ULL) == 0ULL) {
                guard_.check_periodic();
                if (ctor_timed_out()) return;
            }
            if (!rel_op[oi]) continue;
            const auto& op = task_.operators[oi];
            key.pp.clear();
            key.np.clear();
            key.ae.clear();
            key.de.clear();
            for (int f : op.pos_pre) if (f >= 0 && f < nb) key.pp.push_back(f);
            for (int f : op.neg_pre) if (f >= 0 && f < nb) key.np.push_back(f);
            for (int f : op.add_effects) {
                if (f >= 0 && f < nb) {
                    fact_add_mark[static_cast<std::size_t>(f)] = 1;
                    const int v = fdr_.fact_to_var(f);
                    if (v >= 0 && v < num_vars_ && var_is_live_[static_cast<std::size_t>(v)]) {
                        key.ae.push_back(f);
                    }
                }
            }
            for (int f : op.del_effects) {
                if (f >= 0 && f < nb && !fact_add_mark[static_cast<std::size_t>(f)]) {
                    const int v = fdr_.fact_to_var(f);
                    if (v >= 0 && v < num_vars_ && var_is_live_[static_cast<std::size_t>(v)]) {
                        key.de.push_back(f);
                    }
                }
            }
            for (int f : op.add_effects) {
                if (f >= 0 && f < nb) fact_add_mark[static_cast<std::size_t>(f)] = 0;
            }
            auto norm = [](std::vector<int>& v) {
                if (v.size() > 1) {
                    std::sort(v.begin(), v.end());
                    v.erase(std::unique(v.begin(), v.end()), v.end());
                }
            };
            norm(key.pp);
            norm(key.np);
            norm(key.ae);
            norm(key.de);
            auto [it, ins] = seen_live_ops.emplace(key, static_cast<int>(oi));
            if (ins) {
                op_keep[oi] = 1;
                ++num_live_dedup_ops;
            } else {
                const int prev_oi = it->second;
                if (op.cost < task_.operators[static_cast<std::size_t>(prev_oi)].cost) {
                    op_keep[static_cast<std::size_t>(prev_oi)] = 0;
                    op_keep[oi] = 1;
                    it->second = static_cast<int>(oi);
                }
            }
        }
    }
    if (num_live_dedup_ops == 0) {
        return;
    }

    std::vector<std::uint8_t> banned(static_cast<std::size_t>(num_vars_), 0);
    std::vector<std::uint8_t> banned_1var(static_cast<std::size_t>(num_vars_), 0);

    none_val_.assign(static_cast<std::size_t>(num_vars_), -1);
    for (int v = 0; v < num_vars_; ++v) {
        const std::size_t vi = static_cast<std::size_t>(v);
        const int D = fdr_.var_domain_size(v);
        if (!var_is_live_[vi] || D < 2 || D > kMaxLeafDomain) {
            banned[vi] = 1;
        }
        for (int dv = 0; dv < D; ++dv) {
            if (fdr_.var_fact(v, dv) < 0) {
                none_val_[vi] = dv;
            }
        }
    }

    struct ParsedOp {
        bool valid = false;
        bool has_neg_pre = false;
        bool has_bad_del = false;
        std::vector<VarVal> pres;
        std::vector<VarVal> effs;
        std::vector<VarVal> unpre_dels;
        std::vector<int> all_eff_vars;
    };
    std::vector<ParsedOp> pops(num_raw_ops);
    std::vector<int> single_eff_count(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> total_eff_count(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> total_touch_count(static_cast<std::size_t>(num_vars_), 0);
    std::vector<std::vector<int>> single_eff_ops(static_cast<std::size_t>(num_vars_));
    std::vector<std::vector<int>> var_touch_eff_ops;
    if (allow_multivar) {
        var_touch_eff_ops.resize(static_cast<std::size_t>(num_vars_));
    }

    std::vector<std::uint8_t> eff_var_mark(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> touched_a;
    std::vector<int> touched_all_e;
    touched_a.reserve(16);
    touched_all_e.reserve(16);

    for (std::size_t oi = 0; oi < num_raw_ops; ++oi) {
        if ((oi & 8191ULL) == 0ULL) {
            guard_.check_periodic();
            if (ctor_timed_out()) return;
        }
        if (!op_keep[oi]) continue;
        const auto& op = task_.operators[oi];
        auto& po = pops[oi];
        auto is_self_toggle_bin_neg = [&](int f) noexcept -> bool {
            if (!enable_v29_dec_ || f < 0 || f >= nb) return false;
            const int v = fdr_.fact_to_var(f);
            if (v < 0 || v >= num_vars_ || !var_is_live_[static_cast<std::size_t>(v)] ||
                fdr_.var_domain_size(v) != 2) {
                return false;
            }
            for (int af : op.add_effects) {
                if (af >= 0 && af < nb && fdr_.fact_to_var(af) == v) return true;
            }
            return false;
        };
        po.valid = true;
        po.has_neg_pre = false;
        for (int f : op.neg_pre) {
            if (is_self_toggle_bin_neg(f)) {
                continue; // Exact binary toggle equivalence: (not f) -> add f <=> (v == 1 - val(f))
            }
            po.has_neg_pre = true;
            if (f >= 0 && f < nb) {
                const int v = fdr_.fact_to_var(f);
                if (v >= 0 && v < num_vars_) banned[static_cast<std::size_t>(v)] = 1;
            }
        }
        touched_p.clear();
        touched_a.clear();
        touched_all_e.clear();
        for (int f : op.pos_pre) {
            if (f < 0 || f >= nb) continue;
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            if (v < 0 || v >= num_vars_) continue;
            if (pre_mark[static_cast<std::size_t>(v)] >= 0 &&
                pre_mark[static_cast<std::size_t>(v)] != val) {
                po.valid = false;
                break;
            }
            if (pre_mark[static_cast<std::size_t>(v)] < 0) {
                pre_mark[static_cast<std::size_t>(v)] = val;
                touched_p.push_back(v);
            }
        }
        if (po.valid && enable_v29_dec_) {
            for (int f : op.neg_pre) {
                if (!is_self_toggle_bin_neg(f)) continue;
                const int v = fdr_.fact_to_var(f);
                const int val = 1 - fdr_.fact_to_val(f);
                if (pre_mark[static_cast<std::size_t>(v)] >= 0 &&
                    pre_mark[static_cast<std::size_t>(v)] != val) {
                    po.valid = false;
                    break;
                }
                if (pre_mark[static_cast<std::size_t>(v)] < 0) {
                    pre_mark[static_cast<std::size_t>(v)] = val;
                    touched_p.push_back(v);
                }
            }
        }
        if (po.valid) {
            for (int f : op.add_effects) {
                if (f < 0 || f >= nb) continue;
                const int v = fdr_.fact_to_var(f);
                const int val = fdr_.fact_to_val(f);
                if (v < 0 || v >= num_vars_ || !var_is_live_[static_cast<std::size_t>(v)]) continue;
                if (add_mark[static_cast<std::size_t>(v)] >= 0 &&
                    add_mark[static_cast<std::size_t>(v)] != val) {
                    banned[static_cast<std::size_t>(v)] = 1;
                }
                if (add_mark[static_cast<std::size_t>(v)] < 0) {
                    add_mark[static_cast<std::size_t>(v)] = val;
                    touched_a.push_back(v);
                    if (!eff_var_mark[static_cast<std::size_t>(v)]) {
                        eff_var_mark[static_cast<std::size_t>(v)] = 1;
                        touched_all_e.push_back(v);
                    }
                }
            }
            for (int f : op.del_effects) {
                if (f < 0 || f >= nb) continue;
                const int v = fdr_.fact_to_var(f);
                const int val = fdr_.fact_to_val(f);
                if (v < 0 || v >= num_vars_ || !var_is_live_[static_cast<std::size_t>(v)]) continue;
                if (add_mark[static_cast<std::size_t>(v)] >= 0) continue;
                if (enable_v29_dec_ && pre_mark[static_cast<std::size_t>(v)] >= 0 &&
                    pre_mark[static_cast<std::size_t>(v)] != val) {
                    continue; // Fact is already guaranteed false by mutex precondition.
                }
                if (pre_mark[static_cast<std::size_t>(v)] == val &&
                    none_val_[static_cast<std::size_t>(v)] >= 0) {
                    add_mark[static_cast<std::size_t>(v)] = none_val_[static_cast<std::size_t>(v)];
                    touched_a.push_back(v);
                    if (!eff_var_mark[static_cast<std::size_t>(v)]) {
                        eff_var_mark[static_cast<std::size_t>(v)] = 1;
                        touched_all_e.push_back(v);
                    }
                } else if (none_val_[static_cast<std::size_t>(v)] >= 0) {
                    // Unpreconditioned delete: disallowed on 1-var leaves, handled exactly on multi-var tuples & center.
                    banned_1var[static_cast<std::size_t>(v)] = 1;
                    po.unpre_dels.push_back({v, val});
                    if (!eff_var_mark[static_cast<std::size_t>(v)]) {
                        eff_var_mark[static_cast<std::size_t>(v)] = 1;
                        touched_all_e.push_back(v);
                    }
                } else {
                    banned[static_cast<std::size_t>(v)] = 1;
                    po.has_bad_del = true;
                }
            }
            std::sort(touched_all_e.begin(), touched_all_e.end());
            po.pres.reserve(touched_p.size());
            po.effs.reserve(touched_a.size());
            po.all_eff_vars = touched_all_e;
            for (int v : touched_p) po.pres.push_back({v, pre_mark[static_cast<std::size_t>(v)]});
            for (int v : touched_a) po.effs.push_back({v, add_mark[static_cast<std::size_t>(v)]});

            for (int v : touched_all_e) {
                const std::size_t vi = static_cast<std::size_t>(v);
                ++total_eff_count[vi];
                ++total_touch_count[vi];
                if (allow_multivar) {
                    var_touch_eff_ops[vi].push_back(static_cast<int>(oi));
                }
            }
            for (int v : touched_p) {
                const std::size_t vi = static_cast<std::size_t>(v);
                if (!eff_var_mark[vi]) {
                    ++total_touch_count[vi];
                }
            }
            if (po.effs.size() == 1 && po.unpre_dels.empty() && !po.has_neg_pre && !po.has_bad_del) {
                const int ev = po.effs[0].var;
                ++single_eff_count[static_cast<std::size_t>(ev)];
                single_eff_ops[static_cast<std::size_t>(ev)].push_back(static_cast<int>(oi));
            }
        }
        for (int v : touched_p) pre_mark[static_cast<std::size_t>(v)] = -1;
        for (int v : touched_a) add_mark[static_cast<std::size_t>(v)] = -1;
        for (int v : touched_all_e) eff_var_mark[static_cast<std::size_t>(v)] = 0;
    }

    // Extract initial FDR variable values (used for center-relaxed forward BFS on multi-var leaves)
    std::vector<int> init_vals(static_cast<std::size_t>(num_vars_), 0);
    {
        std::vector<std::uint64_t> init_pk(static_cast<std::size_t>(fdr_.words_per_state()), 0ULL);
        fdr_.pack(task_.initial_state, init_pk.data());
        for (int v = 0; v < num_vars_; ++v) {
            init_vals[static_cast<std::size_t>(v)] = fdr_.read_var_packed(init_pk.data(), v);
        }
    }

    // Unified candidate structure (1-var and compiled 2..4-var candidates)
    struct LeafCand {
        VarTuple vt;
        int num_states = 0;
        int nwords = 0;
        int leaf_op_count = 0;
        int total_eff_ops = 0;
        int total_touch_ops = 0; // exact for 1-var; computed on demand for multi-var if needed
        int extra_lops_over_1var = 0;
        bool has_goal = false;
        bool is_prevail_buf = false;
        std::vector<int> req_center;
        // Populated only for multi-var candidates (vt.len > 1)
        std::vector<std::array<int, kMaxMultiLeafVars>> states;
    };

    std::vector<LeafCand> cands;
    cands.reserve(static_cast<std::size_t>(num_vars_));

    // 1. Build all valid 1-var candidates
    std::vector<std::uint8_t> seen_v(static_cast<std::size_t>(num_vars_), 0);
    for (int v = 0; v < num_vars_; ++v) {
        const std::size_t vi = static_cast<std::size_t>(v);
        if (banned[vi] || banned_1var[vi] || single_eff_ops[vi].empty()) continue;
        LeafCand c;
        c.vt.vars[0] = v;
        c.vt.len = 1;
        c.num_states = fdr_.var_domain_size(v);
        c.nwords = (c.num_states + 63) / 64;
        c.leaf_op_count = single_eff_count[vi];
        c.total_eff_ops = total_eff_count[vi];
        c.total_touch_ops = total_touch_count[vi];
        c.extra_lops_over_1var = 0;
        c.has_goal = (var_has_goal[vi] != 0);
        for (int oi : single_eff_ops[vi]) {
            for (const auto& pv : pops[static_cast<std::size_t>(oi)].pres) {
                if (pv.var != v && !seen_v[static_cast<std::size_t>(pv.var)]) {
                    seen_v[static_cast<std::size_t>(pv.var)] = 1;
                    c.req_center.push_back(pv.var);
                }
            }
        }
        for (int u : c.req_center) seen_v[static_cast<std::size_t>(u)] = 0;
        std::sort(c.req_center.begin(), c.req_center.end());
        cands.push_back(std::move(c));
    }

    const std::size_t num_1var_cands = cands.size();

    // Helper: project an operator onto a multi-var tuple L (ignoring preconditions outside L)
    struct ProjOp {
        std::array<int, kMaxMultiLeafVars> pre_val{-1, -1, -1, -1};
        std::array<int, kMaxMultiLeafVars> add_val{-1, -1, -1, -1};
        std::vector<std::pair<int, int>> dels; // (local_pos, del_val) where add_val[pos] < 0
        bool operator==(const ProjOp& o) const noexcept {
            return pre_val == o.pre_val && add_val == o.add_val && dels == o.dels;
        }
    };
    struct ProjOpHash {
        std::size_t operator()(const ProjOp& p) const noexcept {
            std::uint64_t h = 0x9e3779b97f4a7c15ULL;
            auto mix = [&](std::uint64_t x) {
                x += 0x9e3779b97f4a7c15ULL;
                x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
                h ^= x ^ (x >> 31);
                h = (h << 13) | (h >> 51);
            };
            for (int v : p.pre_val) mix(static_cast<std::uint32_t>(v));
            for (int v : p.add_val) mix(static_cast<std::uint32_t>(v));
            for (const auto& [k, dv] : p.dels) {
                mix((static_cast<std::uint64_t>(static_cast<std::uint32_t>(k)) << 32) |
                    static_cast<std::uint32_t>(dv));
            }
            return static_cast<std::size_t>(h);
        }
    };

    auto build_proj_op = [&](int oi, const VarTuple& vt, ProjOp& proj) {
        proj.pre_val = {-1, -1, -1, -1};
        proj.add_val = {-1, -1, -1, -1};
        proj.dels.clear();
        const auto& op = task_.operators[static_cast<std::size_t>(oi)];
        auto find_pos = [&](int v) noexcept -> int {
            for (int k = 0; k < vt.len; ++k) {
                if (vt.vars[static_cast<std::size_t>(k)] == v) return k;
            }
            return -1;
        };
        for (int f : op.pos_pre) {
            if (f < 0 || f >= nb) continue;
            const int k = find_pos(fdr_.fact_to_var(f));
            if (k >= 0) proj.pre_val[static_cast<std::size_t>(k)] = fdr_.fact_to_val(f);
        }
        for (int f : op.add_effects) {
            if (f < 0 || f >= nb) continue;
            const int k = find_pos(fdr_.fact_to_var(f));
            if (k >= 0) proj.add_val[static_cast<std::size_t>(k)] = fdr_.fact_to_val(f);
        }
        if (enable_v29_dec_) {
            for (int f : op.neg_pre) {
                if (f < 0 || f >= nb) continue;
                const int v = fdr_.fact_to_var(f);
                if (v < 0 || v >= num_vars_ || fdr_.var_domain_size(v) != 2) continue;
                const int k = find_pos(v);
                if (k >= 0 && proj.add_val[static_cast<std::size_t>(k)] >= 0) {
                    const int req = 1 - fdr_.fact_to_val(f);
                    const std::size_t ks = static_cast<std::size_t>(k);
                    if (proj.pre_val[ks] >= 0 && proj.pre_val[ks] != req) {
                        proj.pre_val[ks] = -2; // contradictory precondition
                    } else if (proj.pre_val[ks] != -2) {
                        proj.pre_val[ks] = req;
                    }
                }
            }
        }
        for (int f : op.del_effects) {
            if (f < 0 || f >= nb) continue;
            const int v = fdr_.fact_to_var(f);
            const int k = find_pos(v);
            if (k >= 0 && proj.add_val[static_cast<std::size_t>(k)] < 0 &&
                none_val_[static_cast<std::size_t>(v)] >= 0) {
                const int dv = fdr_.fact_to_val(f);
                if (enable_v29_dec_ && proj.pre_val[static_cast<std::size_t>(k)] >= 0 &&
                    proj.pre_val[static_cast<std::size_t>(k)] != dv) {
                    continue;
                }
                proj.dels.emplace_back(k, dv);
            }
        }
    };

    auto eval_proj_op = [&](const ProjOp& proj,
                            const VarTuple& vt,
                            const std::array<int, kMaxMultiLeafVars>& cur,
                            std::array<int, kMaxMultiLeafVars>& out) -> bool {
        for (int k = 0; k < vt.len; ++k) {
            const std::size_t ks = static_cast<std::size_t>(k);
            if (proj.pre_val[ks] == -2) return false;
            if (proj.pre_val[ks] >= 0 && cur[ks] != proj.pre_val[ks]) return false;
        }
        out = cur;
        for (const auto& [k, dv] : proj.dels) {
            const std::size_t ks = static_cast<std::size_t>(k);
            if (cur[ks] == dv) {
                out[ks] = none_val_[static_cast<std::size_t>(vt.vars[ks])];
            }
        }
        for (int k = 0; k < vt.len; ++k) {
            const std::size_t ks = static_cast<std::size_t>(k);
            if (proj.add_val[ks] >= 0) out[ks] = proj.add_val[ks];
        }
        // Discard any tuple containing a verified mutex pair
        for (int a = 0; a < vt.len; ++a) {
            const int fa = fdr_.var_fact(vt.vars[static_cast<std::size_t>(a)],
                                         out[static_cast<std::size_t>(a)]);
            if (fa < 0) continue;
            for (int b = a + 1; b < vt.len; ++b) {
                const int fb = fdr_.var_fact(vt.vars[static_cast<std::size_t>(b)],
                                             out[static_cast<std::size_t>(b)]);
                if (fb >= 0 && fdr_.are_facts_mutex(fa, fb)) return false;
            }
        }
        return true;
    };

    // 2. Discover and compile multi-variable candidates (2 <= |L| <= 4, |S_L| <= 256)
    if (allow_multivar) {
        std::unordered_map<VarTuple, int, VarTupleHash> eff_set_counts;
        for (std::size_t oi = 0; oi < pops.size(); ++oi) {
            if ((oi & 8191ULL) == 0ULL) guard_.check_periodic();
            const auto& po = pops[oi];
            if (!po.valid || po.has_neg_pre || po.has_bad_del) continue;
            const std::size_t esz = po.all_eff_vars.size();
            if (esz < 2 || esz > static_cast<std::size_t>(kMaxMultiLeafVars)) continue;
            bool ok = true;
            VarTuple vt;
            vt.len = static_cast<int>(esz);
            for (std::size_t k = 0; k < esz; ++k) {
                const int v = po.all_eff_vars[k];
                if (banned[static_cast<std::size_t>(v)]) {
                    ok = false;
                    break;
                }
                vt.vars[k] = v;
            }
            if (!ok) continue;
            ++eff_set_counts[vt];
        }

        if (!eff_set_counts.empty() || enable_v29_dec_) {
            std::vector<VarTuple> distinct_E;
            distinct_E.reserve(eff_set_counts.size());
            for (const auto& [vt, cnt] : eff_set_counts) {
                (void)cnt;
                distinct_E.push_back(vt);
            }
            std::sort(distinct_E.begin(), distinct_E.end());

            // Count distinct multi-var effect set fanout per variable to detect high-fanout hubs
            std::vector<int> var_fanout(static_cast<std::size_t>(num_vars_), 0);
            for (const auto& vt : distinct_E) {
                for (int k = 0; k < vt.len; ++k) {
                    ++var_fanout[static_cast<std::size_t>(vt.vars[static_cast<std::size_t>(k)])];
                }
            }
            auto has_hub_var = [&](const VarTuple& vt) noexcept -> bool {
                for (int k = 0; k < vt.len; ++k) {
                    if (var_fanout[static_cast<std::size_t>(vt.vars[static_cast<std::size_t>(k)])] >
                        kMaxHubEffSetFanout) {
                        return true;
                    }
                }
                return false;
            };

            std::unordered_set<VarTuple, VarTupleHash> raw_cand_set;
            std::unordered_map<VarTuple, int, VarTupleHash> prevail_buf_base_lops;
            std::vector<VarTuple> raw_cands;
            auto add_raw_cand = [&](const VarTuple& vt) {
                if (vt.len < 2 || vt.len > kMaxMultiLeafVars) return;
                if (raw_cand_set.insert(vt).second) {
                    raw_cands.push_back(vt);
                }
            };

            // (a) Individual E(o) sets
            for (const auto& vt : distinct_E) {
                add_raw_cand(vt);
            }

            // (a2) v0.29 Prevail-coupled leaf-buffer candidates {L, v}:
            // Merge a mobility/agent leaf L (4 <= dom(L) <= 128) with a small-domain buffer/slot
            // variable v (2 <= dom(v) <= 4, dom(L)*dom(v) <= kMaxMultiLeafStates) whose single-effect
            // ops have L as their sole external prevail precondition and whose center co-effect ops
            // cleanly determine (L, v) after execution (full_overwrite_dst >= 0).
            if (enable_v29_dec_ && num_1var_cands > 0) {
                for (std::size_t ci = 0; ci < num_1var_cands; ++ci) {
                    const auto& cL = cands[ci];
                    const int L = cL.vt.vars[0];
                    if (cL.num_states < 4 || cL.num_states > 128) continue;
                    const std::size_t uL = static_cast<std::size_t>(L);
                    if (var_touch_eff_ops[uL].size() > kMaxBfsWorkPerCand) continue;
                    for (int v = 0; v < num_vars_; ++v) {
                        if (v == L) continue;
                        const std::size_t uv = static_cast<std::size_t>(v);
                        if (banned[uv] || banned_1var[uv]) continue;
                        const int dv = fdr_.var_domain_size(v);
                        if (dv < 2 || dv > 4) continue;
                        if (cL.num_states * dv > kMaxMultiLeafStates) continue;
                        if (single_eff_ops[uv].empty()) continue;
                        // Must genuinely interact with center vars (never swallow pure-fork leaves).
                        if (total_eff_count[uv] <= single_eff_count[uv]) continue;
                        if (var_touch_eff_ops[uv].size() > kMaxBfsWorkPerCand) continue;

                        bool has_L_pre = false;
                        bool single_ok = true;
                        for (int oi : single_eff_ops[uv]) {
                            const auto& po = pops[static_cast<std::size_t>(oi)];
                            if (!po.valid || po.has_neg_pre || po.has_bad_del) {
                                single_ok = false;
                                break;
                            }
                            for (const auto& pv : po.pres) {
                                if (pv.var == v) continue;
                                if (pv.var == L) {
                                    has_L_pre = true;
                                } else {
                                    single_ok = false;
                                    break;
                                }
                            }
                            if (!single_ok) break;
                        }
                        if (!single_ok || !has_L_pre) continue;

                        // Check that every CenterOp modifying L or v uniquely determines both L and v
                        // (ensuring full_overwrite_dst >= 0 and leaf_has_partial_eff_ == 0).
                        auto check_clean_overwrite = [&](const std::vector<int>& ops_vec) -> bool {
                            for (int oi : ops_vec) {
                                const auto& po = pops[static_cast<std::size_t>(oi)];
                                if (!po.valid) continue;
                                bool all_in_Lv = true;
                                for (int ev : po.all_eff_vars) {
                                    if (ev != L && ev != v) {
                                        all_in_Lv = false;
                                        break;
                                    }
                                }
                                if (all_in_Lv) continue;
                                if (po.has_bad_del) return false;
                                for (const auto& ud : po.unpre_dels) {
                                    if (ud.var == L || ud.var == v) return false;
                                }
                                bool det_L = false;
                                bool det_v = false;
                                for (const auto& ev : po.effs) {
                                    if (ev.var == L) det_L = true;
                                    if (ev.var == v) det_v = true;
                                }
                                if (!det_L || !det_v) {
                                    for (const auto& pv : po.pres) {
                                        if (pv.var == L) det_L = true;
                                        if (pv.var == v) det_v = true;
                                    }
                                }
                                if (!det_L || !det_v) return false;
                            }
                            return true;
                        };
                        if (!check_clean_overwrite(var_touch_eff_ops[uv]) ||
                            !check_clean_overwrite(var_touch_eff_ops[uL])) {
                            continue;
                        }

                        VarTuple vt;
                        vt.len = 2;
                        vt.vars[0] = std::min(L, v);
                        vt.vars[1] = std::max(L, v);
                        add_raw_cand(vt);
                        const int base_lops = std::max(single_eff_count[uL], single_eff_count[uv]);
                        auto it = prevail_buf_base_lops.find(vt);
                        if (it == prevail_buf_base_lops.end() || base_lops < it->second) {
                            prevail_buf_base_lops[vt] = base_lops;
                        }
                    }
                }
            }

            // (b) Local connected merges of overlapping small E(o) sets (excluding hub vars)
            std::vector<int> nonhub_idxs;
            std::vector<std::vector<int>> var_to_nonhub_sets(static_cast<std::size_t>(num_vars_));
            for (std::size_t i = 0; i < distinct_E.size(); ++i) {
                if (has_hub_var(distinct_E[i])) continue;
                const int idx = static_cast<int>(nonhub_idxs.size());
                nonhub_idxs.push_back(static_cast<int>(i));
                for (int k = 0; k < distinct_E[i].len; ++k) {
                    var_to_nonhub_sets[static_cast<std::size_t>(
                                           distinct_E[i].vars[static_cast<std::size_t>(k)])]
                        .push_back(idx);
                }
            }

            auto merge_tuples = [](const VarTuple& a, const VarTuple& b, VarTuple& out) noexcept -> bool {
                int tmp[8];
                int n = 0;
                int i = 0;
                int j = 0;
                while (i < a.len && j < b.len) {
                    const int va = a.vars[static_cast<std::size_t>(i)];
                    const int vb = b.vars[static_cast<std::size_t>(j)];
                    if (va == vb) {
                        tmp[n++] = va;
                        ++i;
                        ++j;
                    } else if (va < vb) {
                        tmp[n++] = va;
                        ++i;
                    } else {
                        tmp[n++] = vb;
                        ++j;
                    }
                    if (n > kMaxMultiLeafVars) return false;
                }
                while (i < a.len) {
                    if (n >= kMaxMultiLeafVars) return false;
                    tmp[n++] = a.vars[static_cast<std::size_t>(i++)];
                }
                while (j < b.len) {
                    if (n >= kMaxMultiLeafVars) return false;
                    tmp[n++] = b.vars[static_cast<std::size_t>(j++)];
                }
                out.len = n;
                out.vars = {-1, -1, -1, -1};
                for (int k = 0; k < n; ++k) out.vars[static_cast<std::size_t>(k)] = tmp[k];
                return true;
            };

            std::vector<std::uint8_t> comp_vis(nonhub_idxs.size(), 0);
            std::vector<int> cq;
            for (std::size_t s = 0; s < nonhub_idxs.size(); ++s) {
                if (comp_vis[s]) continue;
                cq.clear();
                cq.push_back(static_cast<int>(s));
                comp_vis[s] = 1;
                std::vector<int> comp_vars;
                for (std::size_t qi = 0; qi < cq.size(); ++qi) {
                    const auto& vt = distinct_E[static_cast<std::size_t>(nonhub_idxs[static_cast<std::size_t>(cq[qi])])];
                    for (int k = 0; k < vt.len; ++k) {
                        const int v = vt.vars[static_cast<std::size_t>(k)];
                        comp_vars.push_back(v);
                        for (int nb_idx : var_to_nonhub_sets[static_cast<std::size_t>(v)]) {
                            if (!comp_vis[static_cast<std::size_t>(nb_idx)]) {
                                comp_vis[static_cast<std::size_t>(nb_idx)] = 1;
                                cq.push_back(nb_idx);
                            }
                        }
                    }
                }
                std::sort(comp_vars.begin(), comp_vars.end());
                comp_vars.erase(std::unique(comp_vars.begin(), comp_vars.end()), comp_vars.end());
                if (comp_vars.size() >= 2 && comp_vars.size() <= static_cast<std::size_t>(kMaxMultiLeafVars)) {
                    VarTuple merged;
                    merged.len = static_cast<int>(comp_vars.size());
                    for (int k = 0; k < merged.len; ++k) {
                        merged.vars[static_cast<std::size_t>(k)] = comp_vars[static_cast<std::size_t>(k)];
                    }
                    add_raw_cand(merged);
                } else if (comp_vars.size() > static_cast<std::size_t>(kMaxMultiLeafVars)) {
                    // Local bounded greedy merges within an oversized component
                    for (int idx_a : cq) {
                        VarTuple cur = distinct_E[static_cast<std::size_t>(nonhub_idxs[static_cast<std::size_t>(idx_a)])];
                        bool grew = true;
                        while (grew && cur.len < kMaxMultiLeafVars) {
                            grew = false;
                            for (int k = 0; k < cur.len && !grew; ++k) {
                                const int v = cur.vars[static_cast<std::size_t>(k)];
                                for (int idx_b : var_to_nonhub_sets[static_cast<std::size_t>(v)]) {
                                    const auto& vb =
                                        distinct_E[static_cast<std::size_t>(nonhub_idxs[static_cast<std::size_t>(idx_b)])];
                                    VarTuple m;
                                    if (merge_tuples(cur, vb, m) && m.len > cur.len) {
                                        cur = m;
                                        add_raw_cand(cur);
                                        grew = true;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Deterministic prioritization if there are many raw candidates
            std::sort(raw_cands.begin(), raw_cands.end(), [&](const VarTuple& a, const VarTuple& b) {
                const bool pa = (prevail_buf_base_lops.find(a) != prevail_buf_base_lops.end());
                const bool pb = (prevail_buf_base_lops.find(b) != prevail_buf_base_lops.end());
                if (pa != pb) return pa > pb;
                const bool ha = has_hub_var(a);
                const bool hb = has_hub_var(b);
                if (ha != hb) return ha < hb;
                bool ga = false;
                bool gb = false;
                for (int k = 0; k < a.len; ++k) {
                    if (var_has_goal[static_cast<std::size_t>(a.vars[static_cast<std::size_t>(k)])]) ga = true;
                }
                for (int k = 0; k < b.len; ++k) {
                    if (var_has_goal[static_cast<std::size_t>(b.vars[static_cast<std::size_t>(k)])]) gb = true;
                }
                if (ga != gb) return ga > gb;
                if (a.len != b.len) return a.len > b.len;
                return a < b;
            });
            if (raw_cands.size() > kMaxMultiCandsToCompile) {
                raw_cands.resize(kMaxMultiCandsToCompile);
            }

            // Reusable scratch for center-relaxed forward BFS compilation
            std::vector<int> op_seen_stamp(pops.size(), 0);
            int cur_op_stamp = 0;
            std::vector<int> touching_ops;
            std::vector<int> lops_buf;
            std::vector<ProjOp> proj_ops;
            std::size_t total_bfs_work = 0;

            for (const auto& vt : raw_cands) {
                guard_.check_periodic();
                if (ctor_timed_out()) return;
                if (total_bfs_work >= kMaxTotalBfsWork) break;

                // Skip candidates containing a huge-fanin global hub variable (impossible to
                // compile within kMaxBfsWorkPerCand, e.g., >200k touching ops).
                bool has_huge_hub = false;
                for (int k = 0; k < vt.len; ++k) {
                    if (var_touch_eff_ops[static_cast<std::size_t>(
                                              vt.vars[static_cast<std::size_t>(k)])]
                            .size() > kMaxBfsWorkPerCand) {
                        has_huge_hub = true;
                        break;
                    }
                }
                if (has_huge_hub) continue;

                // Collect unique valid operators touching any v in vt via effects
                if (cur_op_stamp >= std::numeric_limits<int>::max() - 2) {
                    std::fill(op_seen_stamp.begin(), op_seen_stamp.end(), 0);
                    cur_op_stamp = 0;
                }
                const int stp = ++cur_op_stamp;
                touching_ops.clear();
                bool too_many_touch = false;
                for (int k = 0; k < vt.len && !too_many_touch; ++k) {
                    const int v = vt.vars[static_cast<std::size_t>(k)];
                    for (int oi : var_touch_eff_ops[static_cast<std::size_t>(v)]) {
                        if (op_seen_stamp[static_cast<std::size_t>(oi)] != stp) {
                            op_seen_stamp[static_cast<std::size_t>(oi)] = stp;
                            touching_ops.push_back(oi);
                            if (touching_ops.size() > kMaxBfsWorkPerCand) {
                                too_many_touch = true;
                                break;
                            }
                        }
                    }
                }
                if (too_many_touch || touching_ops.empty()) continue;

                auto in_vt = [&](int v) noexcept -> bool {
                    for (int k = 0; k < vt.len; ++k) {
                        if (vt.vars[static_cast<std::size_t>(k)] == v) return true;
                    }
                    return false;
                };

                // Identify leaf_ops(L) = { o : ∅ != E(o) <= L && !has_neg_pre && !has_bad_del }
                lops_buf.clear();
                int multi_or_unpre_lops = 0;
                for (int oi : touching_ops) {
                    const auto& po = pops[static_cast<std::size_t>(oi)];
                    if (!po.valid || po.has_neg_pre || po.has_bad_del || po.all_eff_vars.empty()) continue;
                    bool subset = true;
                    for (int ev : po.all_eff_vars) {
                        if (!in_vt(ev)) {
                            subset = false;
                            break;
                        }
                    }
                    if (subset) {
                        lops_buf.push_back(oi);
                        if (po.all_eff_vars.size() >= 2 || !po.unpre_dels.empty()) {
                            ++multi_or_unpre_lops;
                        }
                    }
                }
                const auto pbuf_it = prevail_buf_base_lops.find(vt);
                const bool is_pbuf = enable_v29_dec_ && (pbuf_it != prevail_buf_base_lops.end());
                if (lops_buf.empty() || (!is_pbuf && multi_or_unpre_lops == 0)) continue;

                int extra_lops = 0;
                if (is_pbuf) {
                    extra_lops = static_cast<int>(lops_buf.size()) - pbuf_it->second;
                } else {
                    int sum_1var = 0;
                    for (int k = 0; k < vt.len; ++k) {
                        const std::size_t vi = static_cast<std::size_t>(vt.vars[static_cast<std::size_t>(k)]);
                        if (!banned_1var[vi]) sum_1var += single_eff_count[vi];
                    }
                    extra_lops = static_cast<int>(lops_buf.size()) - sum_1var;
                }
                if (extra_lops <= 0) continue;

                total_bfs_work += touching_ops.size();
                if (total_bfs_work >= kMaxTotalBfsWork) break;

                // Pre-project all touching operators onto vt
                proj_ops.resize(touching_ops.size());
                for (std::size_t i = 0; i < touching_ops.size(); ++i) {
                    build_proj_op(touching_ops[i], vt, proj_ops[i]);
                }

                // v0.29: Deduplicate projected operators & bucket by largest-domain var so
                // high-op mobility-buffer candidates (e.g. 10x10 grids) compile in microseconds.
                int idx_k = 0;
                int idx_dom = 0;
                std::vector<std::vector<std::size_t>> proj_by_val;
                std::vector<std::size_t> proj_wild;
                const bool use_indexed_proj = enable_v29_dec_ && proj_ops.size() > 64ULL;
                if (use_indexed_proj) {
                    std::unordered_set<ProjOp, ProjOpHash> uniq_proj;
                    uniq_proj.reserve(std::min<std::size_t>(proj_ops.size(), 2048ULL));
                    std::size_t wr = 0;
                    for (std::size_t i = 0; i < proj_ops.size(); ++i) {
                        if (uniq_proj.insert(proj_ops[i]).second) {
                            if (wr != i) proj_ops[wr] = std::move(proj_ops[i]);
                            ++wr;
                        }
                    }
                    proj_ops.resize(wr);
                    for (int k = 0; k < vt.len; ++k) {
                        const int dk = fdr_.var_domain_size(vt.vars[static_cast<std::size_t>(k)]);
                        if (dk > idx_dom) {
                            idx_dom = dk;
                            idx_k = k;
                        }
                    }
                    proj_by_val.assign(static_cast<std::size_t>(std::max(1, idx_dom)), {});
                    proj_wild.clear();
                    for (std::size_t pi = 0; pi < proj_ops.size(); ++pi) {
                        const int pv = proj_ops[pi].pre_val[static_cast<std::size_t>(idx_k)];
                        if (pv == -2) continue;
                        if (pv >= 0 && pv < idx_dom) {
                            proj_by_val[static_cast<std::size_t>(pv)].push_back(pi);
                        } else {
                            proj_wild.push_back(pi);
                        }
                    }
                }

                // Center-relaxed forward BFS from initial tuple
                std::array<int, kMaxMultiLeafVars> t0{0, 0, 0, 0};
                for (int k = 0; k < vt.len; ++k) {
                    t0[static_cast<std::size_t>(k)] = init_vals[static_cast<std::size_t>(vt.vars[static_cast<std::size_t>(k)])];
                }

                std::vector<std::array<int, kMaxMultiLeafVars>> states;
                states.reserve(64);
                std::unordered_map<std::uint64_t, int> state_map;
                state_map.reserve(128);
                states.push_back(t0);
                state_map.emplace(pack_leaf_tuple(t0, vt.len), 0);

                bool rejected = false;
                std::size_t cand_work = 0;
                std::array<int, kMaxMultiLeafVars> nxt{};
                auto try_proj_idx = [&](const std::array<int, kMaxMultiLeafVars>& cur,
                                        std::size_t pi) -> bool {
                    ++cand_work;
                    ++total_bfs_work;
                    if ((cand_work & 4095ULL) == 0ULL) {
                        guard_.check_periodic();
                        if (ctor_timed_out()) {
                            rejected = true;
                            return false;
                        }
                    }
                    if (cand_work > kMaxBfsWorkPerCand || total_bfs_work > kMaxTotalBfsWork) {
                        rejected = true;
                        return false;
                    }
                    if (!eval_proj_op(proj_ops[pi], vt, cur, nxt)) return true;
                    const std::uint64_t key = pack_leaf_tuple(nxt, vt.len);
                    if (state_map.find(key) == state_map.end()) {
                        if (static_cast<int>(states.size()) >= kMaxMultiLeafStates) {
                            rejected = true;
                            return false;
                        }
                        const int nid = static_cast<int>(states.size());
                        states.push_back(nxt);
                        state_map.emplace(key, nid);
                    }
                    return true;
                };
                for (std::size_t qi = 0; qi < states.size() && !rejected; ++qi) {
                    const auto cur = states[qi];
                    if (use_indexed_proj) {
                        const int cv = cur[static_cast<std::size_t>(idx_k)];
                        if (cv >= 0 && cv < idx_dom) {
                            for (std::size_t pi : proj_by_val[static_cast<std::size_t>(cv)]) {
                                if (!try_proj_idx(cur, pi)) break;
                            }
                        }
                        if (!rejected) {
                            for (std::size_t pi : proj_wild) {
                                if (!try_proj_idx(cur, pi)) break;
                            }
                        }
                    } else {
                        for (std::size_t pi = 0; pi < proj_ops.size(); ++pi) {
                            if (!try_proj_idx(cur, pi)) break;
                        }
                    }
                    if (ctor_timed_out()) return;
                }
                if (rejected || states.size() < 2) continue;

                LeafCand c;
                c.vt = vt;
                c.num_states = static_cast<int>(states.size());
                c.nwords = (c.num_states + 63) / 64;
                c.leaf_op_count = static_cast<int>(lops_buf.size());
                c.total_eff_ops = static_cast<int>(touching_ops.size());
                c.total_touch_ops = -1; // computed lazily if chosen as leaves==1
                c.extra_lops_over_1var = extra_lops;
                c.is_prevail_buf = is_pbuf;
                for (int k = 0; k < vt.len; ++k) {
                    if (var_has_goal[static_cast<std::size_t>(vt.vars[static_cast<std::size_t>(k)])]) {
                        c.has_goal = true;
                        break;
                    }
                }
                for (int oi : lops_buf) {
                    for (const auto& pv : pops[static_cast<std::size_t>(oi)].pres) {
                        if (!in_vt(pv.var) && !seen_v[static_cast<std::size_t>(pv.var)]) {
                            seen_v[static_cast<std::size_t>(pv.var)] = 1;
                            c.req_center.push_back(pv.var);
                        }
                    }
                }
                for (int u : c.req_center) seen_v[static_cast<std::size_t>(u)] = 0;
                std::sort(c.req_center.begin(), c.req_center.end());
                c.states = std::move(states);
                cands.push_back(std::move(c));
            }
        }
    }

    if (cands.empty()) {
        return;
    }

    const bool has_multi_cands = (cands.size() > num_1var_cands);

    // Precompute which candidates block at least one disjoint candidate by swallowing
    // a variable that the disjoint candidate requires in its center preconditions.
    std::vector<std::uint8_t> blocks_disjoint_cand(cands.size(), 0);
    if (has_multi_cands) {
        std::vector<std::vector<std::size_t>> req_by_cands(static_cast<std::size_t>(num_vars_));
        for (std::size_t ci = 0; ci < cands.size(); ++ci) {
            for (int u : cands[ci].req_center) {
                auto& vec = req_by_cands[static_cast<std::size_t>(u)];
                if (vec.size() < 16) vec.push_back(ci);
            }
        }
        auto tuples_disjoint = [](const VarTuple& a, const VarTuple& b) noexcept -> bool {
            for (int i = 0; i < a.len; ++i) {
                const int va = a.vars[static_cast<std::size_t>(i)];
                for (int j = 0; j < b.len; ++j) {
                    if (va == b.vars[static_cast<std::size_t>(j)]) return false;
                }
            }
            return true;
        };
        for (std::size_t ci = 0; ci < cands.size(); ++ci) {
            const auto& c = cands[ci];
            bool blocks = false;
            for (int k = 0; k < c.vt.len && !blocks; ++k) {
                const int v = c.vt.vars[static_cast<std::size_t>(k)];
                for (std::size_t other : req_by_cands[static_cast<std::size_t>(v)]) {
                    if (other != ci && tuples_disjoint(c.vt, cands[other].vt)) {
                        blocks = true;
                        break;
                    }
                }
            }
            if (blocks) blocks_disjoint_cand[ci] = 1;
        }
    }

    // Helper: compute exact touching_ops_on_leaf0 for a multi-var candidate when leaves == 1
    auto compute_exact_touch_ops = [&](std::size_t ci) -> int {
        auto& c = cands[ci];
        if (c.total_touch_ops >= 0) return c.total_touch_ops;
        int cnt = 0;
        for (const auto& po : pops) {
            if (!po.valid) continue;
            bool touched = false;
            for (int ev : po.all_eff_vars) {
                for (int k = 0; k < c.vt.len; ++k) {
                    if (c.vt.vars[static_cast<std::size_t>(k)] == ev) {
                        touched = true;
                        break;
                    }
                }
                if (touched) break;
            }
            if (!touched) {
                for (const auto& pv : po.pres) {
                    for (int k = 0; k < c.vt.len; ++k) {
                        if (c.vt.vars[static_cast<std::size_t>(k)] == pv.var) {
                            touched = true;
                            break;
                        }
                    }
                    if (touched) break;
                }
            }
            if (touched) ++cnt;
        }
        c.total_touch_ops = cnt;
        return cnt;
    };

    // Disjoint greedy selection across profiles:
    //   strat 0: 1-var Fork (exact classic fork profile)
    //   strat 1: 1-var Mobility (exact classic mobility profile)
    //   strat 2: Multi+1-var Goal-Fork (goal-bearing & multi-var components prioritized)
    //   strat 3: Multi+1-var Mobility (highest operator compression across 1-var & multi-var)
    auto build_profile = [&](int strat, bool keep_pot_in_center = false) -> std::vector<std::size_t> {
        std::vector<std::size_t> order;
        const std::size_t lim = (strat < 2) ? num_1var_cands : cands.size();
        order.reserve(lim);
        for (std::size_t i = 0; i < lim; ++i) {
            const auto& c = cands[i];
            if (strat == 0 && c.leaf_op_count * 2 < c.total_eff_ops) continue;
            if (strat == 2 && c.vt.len == 1 && c.leaf_op_count * 2 < c.total_eff_ops) continue;
            order.push_back(i);
        }
        if (strat == 0) {
            std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
                const auto& ca = cands[a];
                const auto& cb = cands[b];
                if (ca.req_center.size() != cb.req_center.size()) {
                    return ca.req_center.size() < cb.req_center.size();
                }
                if (ca.has_goal != cb.has_goal) return ca.has_goal > cb.has_goal;
                if (ca.num_states != cb.num_states) return ca.num_states > cb.num_states;
                return ca.vt < cb.vt;
            });
        } else if (strat == 1) {
            std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
                const auto& ca = cands[a];
                const auto& cb = cands[b];
                const long long da = (ca.num_states > 2) ? ca.num_states : 1;
                const long long db = (cb.num_states > 2) ? cb.num_states : 1;
                const long long sa = static_cast<long long>(ca.leaf_op_count) * da;
                const long long sb = static_cast<long long>(cb.leaf_op_count) * db;
                if (sa != sb) return sa > sb;
                if (ca.leaf_op_count != cb.leaf_op_count) return ca.leaf_op_count > cb.leaf_op_count;
                return ca.vt < cb.vt;
            });
        } else if (strat == 2) {
            std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
                // Zero-conflict leaves first so candidates swallowing shared center vars do not block N leaves
                if (blocks_disjoint_cand[a] != blocks_disjoint_cand[b]) {
                    return blocks_disjoint_cand[a] < blocks_disjoint_cand[b];
                }
                const auto& ca = cands[a];
                const auto& cb = cands[b];
                // Goal-bearing leaves first so non-goal center groups do not steal shared center vars
                if (ca.has_goal != cb.has_goal) return ca.has_goal > cb.has_goal;
                const bool fa = (ca.leaf_op_count * 2 >= ca.total_eff_ops);
                const bool fb = (cb.leaf_op_count * 2 >= cb.total_eff_ops);
                if (fa != fb) return fa > fb;
                // Prefer multi-var components when they strictly increase leaf_ops over 1-var subsets
                const bool ma = (ca.vt.len > 1 && ca.extra_lops_over_1var > 0);
                const bool mb = (cb.vt.len > 1 && cb.extra_lops_over_1var > 0);
                if (ma != mb) return ma > mb;
                if (ca.req_center.size() != cb.req_center.size()) {
                    return ca.req_center.size() < cb.req_center.size();
                }
                if (ca.leaf_op_count != cb.leaf_op_count) return ca.leaf_op_count > cb.leaf_op_count;
                if (ca.num_states != cb.num_states) return ca.num_states > cb.num_states;
                return ca.vt < cb.vt;
            });
        } else {
            std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
                const auto& ca = cands[a];
                const auto& cb = cands[b];
                const long long da = (ca.num_states > 2) ? ca.num_states : 1;
                const long long db = (cb.num_states > 2) ? cb.num_states : 1;
                const long long sa = static_cast<long long>(ca.leaf_op_count) * da;
                const long long sb = static_cast<long long>(cb.leaf_op_count) * db;
                if (sa != sb) return sa > sb;
                if (ca.extra_lops_over_1var != cb.extra_lops_over_1var) {
                    return ca.extra_lops_over_1var > cb.extra_lops_over_1var;
                }
                if (ca.leaf_op_count != cb.leaf_op_count) return ca.leaf_op_count > cb.leaf_op_count;
                return ca.vt < cb.vt;
            });
        }

        std::vector<int> role(static_cast<std::size_t>(num_vars_), 0); // 1=leaf, 2=center
        if (keep_pot_in_center && potentials_ != nullptr && potentials_->is_active()) {
            for (int v = 0; v < num_vars_; ++v) {
                if (potentials_->is_global_potential_var(v)) {
                    role[static_cast<std::size_t>(v)] = 2;
                }
            }
        }
        std::vector<std::size_t> chosen;
        int lwords = 0;
        for (std::size_t ci : order) {
            const auto& c = cands[ci];
            if (lwords + c.nwords > kMaxTotalLeafWords) continue;
            bool ok = true;
            for (int k = 0; k < c.vt.len; ++k) {
                if (role[static_cast<std::size_t>(c.vt.vars[static_cast<std::size_t>(k)])] != 0) {
                    ok = false;
                    break;
                }
            }
            if (!ok) continue;
            for (int u : c.req_center) {
                if (role[static_cast<std::size_t>(u)] == 1) {
                    ok = false;
                    break;
                }
            }
            if (!ok) continue;
            for (int k = 0; k < c.vt.len; ++k) {
                role[static_cast<std::size_t>(c.vt.vars[static_cast<std::size_t>(k)])] = 1;
            }
            for (int u : c.req_center) role[static_cast<std::size_t>(u)] = 2;
            chosen.push_back(ci);
            lwords += c.nwords;
        }
        return chosen;
    };

    // Estimate the number of monotone (acyclic/irreversible) center variables unlocked by a
    // candidate factoring profile (strictly domain-independent, mirroring build_monotone_center_vars).
    auto estimate_mono_center_vars = [&](const std::vector<std::size_t>& chosen) -> int {
        const std::size_t max_mono_cops = use_v24_decoupled_ ? 750000ULL : 150000ULL;
        if (chosen.empty()) return 0;

        std::vector<int> v2l(static_cast<std::size_t>(num_vars_), -1);
        std::vector<int> l_len(chosen.size(), 1);
        for (std::size_t li = 0; li < chosen.size(); ++li) {
            const auto& c = cands[chosen[li]];
            l_len[li] = c.vt.len;
            for (int k = 0; k < c.vt.len; ++k) {
                v2l[static_cast<std::size_t>(c.vt.vars[static_cast<std::size_t>(k)])] =
                    static_cast<int>(li);
            }
        }

        std::vector<std::uint8_t> inelig(static_cast<std::size_t>(num_vars_), 1);
        int cand_cnt = 0;
        for (int v = 0; v < num_vars_; ++v) {
            const std::size_t vi = static_cast<std::size_t>(v);
            if (!var_is_live_[vi] || v2l[vi] >= 0) continue;
            if (goal_val_[vi] >= 0 || !var_goal_neg[vi].empty()) continue;
            const int D = fdr_.var_domain_size(v);
            if (D < 3 || D > kMaxMonoVarDomain) continue;
            inelig[vi] = 0;
            ++cand_cnt;
        }
        if (cand_cnt == 0) return 0;

        std::vector<std::vector<std::pair<int, int>>> var_edges(static_cast<std::size_t>(num_vars_));
        std::size_t cop_cnt = 0;
        for (std::size_t oi = 0; oi < pops.size(); ++oi) {
            if ((oi & 8191ULL) == 0ULL) {
                guard_.check_periodic();
                if (ctor_timed_out()) return 0;
            }
            const auto& po = pops[oi];
            if (!po.valid) continue;

            int target_leaf = -1;
            bool is_leaf_op = (!po.has_neg_pre && !po.has_bad_del && !po.all_eff_vars.empty());
            if (is_leaf_op) {
                target_leaf = v2l[static_cast<std::size_t>(po.all_eff_vars[0])];
                if (target_leaf < 0) {
                    is_leaf_op = false;
                } else {
                    for (int ev : po.all_eff_vars) {
                        if (v2l[static_cast<std::size_t>(ev)] != target_leaf) {
                            is_leaf_op = false;
                            break;
                        }
                    }
                }
                if (is_leaf_op && l_len[static_cast<std::size_t>(target_leaf)] == 1 &&
                    !po.unpre_dels.empty()) {
                    is_leaf_op = false;
                }
                if (is_leaf_op) {
                    for (const auto& pv : po.pres) {
                        const int pli = v2l[static_cast<std::size_t>(pv.var)];
                        if (pli >= 0 && pli != target_leaf) {
                            is_leaf_op = false;
                            break;
                        }
                    }
                }
            }
            if (is_leaf_op) continue;

            ++cop_cnt;
            if (cop_cnt > max_mono_cops) return 0;

            if (po.has_neg_pre) {
                for (int f : task_.operators[oi].neg_pre) {
                    if (f >= 0 && f < nb) {
                        const int v = fdr_.fact_to_var(f);
                        if (v >= 0 && v < num_vars_) inelig[static_cast<std::size_t>(v)] = 1;
                    }
                }
            }
            if (!po.unpre_dels.empty() || po.has_bad_del) {
                for (const auto& pv : po.pres) {
                    if (v2l[static_cast<std::size_t>(pv.var)] < 0) {
                        inelig[static_cast<std::size_t>(pv.var)] = 1;
                    }
                }
                for (const auto& ev : po.effs) {
                    if (v2l[static_cast<std::size_t>(ev.var)] < 0) {
                        inelig[static_cast<std::size_t>(ev.var)] = 1;
                    }
                }
                for (int f : task_.operators[oi].del_effects) {
                    if (f >= 0 && f < nb) {
                        const int v = fdr_.fact_to_var(f);
                        if (v >= 0 && v < num_vars_) inelig[static_cast<std::size_t>(v)] = 1;
                    }
                }
                continue;
            }
            for (const auto& ce : po.effs) {
                const std::size_t vi = static_cast<std::size_t>(ce.var);
                if (inelig[vi]) continue;
                int pre_v = -1;
                for (const auto& cp : po.pres) {
                    if (cp.var == ce.var) {
                        pre_v = cp.val;
                        break;
                    }
                }
                if (pre_v < 0) {
                    inelig[vi] = 1;
                } else if (pre_v != ce.val) {
                    var_edges[vi].emplace_back(pre_v, ce.val);
                }
            }
        }

        int mono_cnt = 0;
        std::vector<std::vector<int>> adj;
        std::vector<int> indeg;
        std::vector<int> kq;
        for (int v = 0; v < num_vars_; ++v) {
            const std::size_t vi = static_cast<std::size_t>(v);
            if (inelig[vi] || var_edges[vi].empty()) continue;
            const int D = fdr_.var_domain_size(v);
            auto& ev = var_edges[vi];
            std::sort(ev.begin(), ev.end());
            ev.erase(std::unique(ev.begin(), ev.end()), ev.end());
            adj.assign(static_cast<std::size_t>(D), {});
            indeg.assign(static_cast<std::size_t>(D), 0);
            for (const auto& [u, w] : ev) {
                if (u >= 0 && u < D && w >= 0 && w < D) {
                    adj[static_cast<std::size_t>(u)].push_back(w);
                    ++indeg[static_cast<std::size_t>(w)];
                }
            }
            kq.clear();
            for (int u = 0; u < D; ++u) {
                if (indeg[static_cast<std::size_t>(u)] == 0) kq.push_back(u);
            }
            for (std::size_t qi = 0; qi < kq.size(); ++qi) {
                for (int w : adj[static_cast<std::size_t>(kq[qi])]) {
                    if (--indeg[static_cast<std::size_t>(w)] == 0) kq.push_back(w);
                }
            }
            if (static_cast<int>(kq.size()) == D) {
                ++mono_cnt;
            }
        }
        return mono_cnt;
    };

    auto score_profile = [&](const std::vector<std::size_t>& chosen) -> double {
        if (chosen.empty()) return -1.0;
        int lops = 0;
        int g_leaves = 0;
        int pf_est = 0;
        int mv_lops = 0;
        double log_dom = 0.0;
        for (std::size_t ci : chosen) {
            const auto& c = cands[ci];
            lops += c.leaf_op_count;
            if (c.has_goal) {
                ++g_leaves;
                if (c.leaf_op_count == c.total_eff_ops) ++pf_est;
            }
            if (c.num_states >= 4) {
                mv_lops += c.leaf_op_count;
            }
            log_dom += std::log2(static_cast<double>(std::max(2, c.num_states)));
        }
        const double op_frac =
            static_cast<double>(lops) / static_cast<double>(std::max<std::size_t>(1, num_live_dedup_ops));
        if (enable_v26_dec_ && pf_est < 2 &&
            num_live_dedup_ops >= static_cast<std::size_t>(lops) + 100000ULL &&
            static_cast<std::size_t>(lops) * 100ULL <
                (num_live_dedup_ops - static_cast<std::size_t>(lops))) {
            return -1.0;
        }

        int mono_est = 0;
        if (chosen.size() == 1) {
            // Single-leaf gate: allow high op-compression OR a large pure inverted-fork
            // mobility graph whose transitions are 100% pure leaf ops (only read by CenterOps).
            const auto& c0 = cands[chosen[0]];
            const int touch0 = compute_exact_touch_ops(chosen[0]);
            const bool strong_op_comp =
                (op_frac >= 0.20 && c0.num_states >= 4 && c0.leaf_op_count * 2 >= touch0);
            const bool pure_mobility_graph =
                (c0.vt.len == 1 && c0.num_states >= 16 && c0.leaf_op_count >= 200 &&
                 c0.leaf_op_count == c0.total_eff_ops && op_frac >= 0.03);
            const bool prevail_buf_mobility =
                (enable_v29_dec_ && c0.is_prevail_buf && c0.num_states >= 8 &&
                 c0.leaf_op_count >= 200 && op_frac >= 0.03);
            if (!strong_op_comp && !pure_mobility_graph && !prevail_buf_mobility) {
                return -1.0;
            }
        } else {
            // Multi-leaf factoring gate: require >= 2 goal/pure-fork leaves, genuine op compression,
            // or (under v25) monotone center variables that unlock center dominance pruning.
            const bool base_pass =
                (g_leaves >= 2 || pf_est >= 2 || op_frac >= 0.05 ||
                 (mv_lops >= 200 && op_frac >= 0.03));
            if (enable_v25_dec_) {
                mono_est = estimate_mono_center_vars(chosen);
            }
            if (!base_pass && !(enable_v25_dec_ && mono_est >= 2)) {
                return -1.0;
            }
        }

        double sc = 100.0 * op_frac + 12.0 * static_cast<double>(g_leaves) +
                    6.0 * static_cast<double>(pf_est) +
                    0.02 * static_cast<double>(std::min(mv_lops, 5000)) + 0.5 * log_dom;
        if (enable_v29_dec_ && chosen.size() == 1 && cands[chosen[0]].is_prevail_buf) {
            sc += 2.0; // Strictly prefer merged mobility+buffer leaf over unmerged 1-var leaf.
        }
        if (chosen.size() >= 2 && g_leaves >= 2) {
            // Strong multi-leaf goal factoring always outranks single-leaf non-goal mobility
            sc += 100.0;
        } else if (chosen.size() >= 2) {
            sc += 10.0;
        }
        if (enable_v25_dec_ && chosen.size() >= 2 && mono_est > 0) {
            // Monotone center variables unlock exponential center dominance pruning.
            sc += 6.0 * static_cast<double>(std::min(mono_est, 40));
        }
        return sc;
    };

    auto profile_pf_est = [&](const std::vector<std::size_t>& chosen) -> int {
        int pf = 0;
        for (std::size_t ci : chosen) {
            const auto& c = cands[ci];
            if (c.has_goal && c.leaf_op_count == c.total_eff_ops) ++pf;
        }
        return pf;
    };
    auto profile_swallows_global_pot = [&](const std::vector<std::size_t>& chosen) -> bool {
        if (potentials_ == nullptr || !potentials_->is_active()) return false;
        for (std::size_t ci : chosen) {
            const auto& c = cands[ci];
            for (int k = 0; k < c.vt.len; ++k) {
                if (potentials_->is_global_potential_var(c.vt.vars[static_cast<std::size_t>(k)])) {
                    return true;
                }
            }
        }
        return false;
    };

    const int num_strats = has_multi_cands ? 4 : 2;
    std::vector<std::size_t> best_chosen;
    double best_score = -1.0;
    int best_strat = -1;
    for (int st = 0; st < num_strats; ++st) {
        if (ctor_timed_out()) return;
        auto prof = build_profile(st, false);
        double sc = -1.0;
        bool sc_ready = false;
        if (use_v22_decoupled_ && potentials_ != nullptr && potentials_->is_active() &&
            profile_pf_est(prof) == 0 && profile_swallows_global_pot(prof)) {
            auto pot_safe_prof = build_profile(st, true);
            const double pot_sc = score_profile(pot_safe_prof);
            if (pot_sc > 0.0) {
                prof = std::move(pot_safe_prof);
                sc = pot_sc;
                sc_ready = true;
            } else if (st >= 2) {
                // In multi-var strategies with pf_est == 0, keep global-potential vars in center
                // rather than pulling them into multi-var leaves and disabling pot_dec_active.
                prof.clear();
                sc = -1.0;
                sc_ready = true;
            }
        }
        if (!sc_ready) {
            sc = score_profile(prof);
        }
        if (sc > best_score) {
            best_score = sc;
            best_chosen = std::move(prof);
            best_strat = st;
        }
    }
    if (best_score <= 0.0 || best_chosen.empty()) {
        return;
    }

    chosen_strat_ = best_strat;
    num_leaves_ = static_cast<int>(best_chosen.size());
    num_multivar_leaves_ = 0;
    leaf_vars_.resize(static_cast<std::size_t>(num_leaves_));
    var_to_leaf_.assign(static_cast<std::size_t>(num_vars_), -1);
    var_leaf_pos_.assign(static_cast<std::size_t>(num_vars_), -1);
    leaf_dom_.resize(static_cast<std::size_t>(num_leaves_));
    leaf_word_off_.resize(static_cast<std::size_t>(num_leaves_));
    leaf_nwords_.resize(static_cast<std::size_t>(num_leaves_));
    leaf_state_vals_.resize(static_cast<std::size_t>(num_leaves_));
    leaf_state_facts_.resize(static_cast<std::size_t>(num_leaves_));
    leaf_tuple_to_id_.resize(static_cast<std::size_t>(num_leaves_));
    leaf_has_goal_.assign(static_cast<std::size_t>(num_leaves_), 0);
    leaf_goal_mask_.resize(static_cast<std::size_t>(num_leaves_));
    leaf_has_cpre_.assign(static_cast<std::size_t>(num_leaves_), 0);
    leaf_has_partial_eff_.assign(static_cast<std::size_t>(num_leaves_), 0);
    leaf_cpre_mask_.resize(static_cast<std::size_t>(num_leaves_));
    leaf_cpre_ancestors_.resize(static_cast<std::size_t>(num_leaves_));

    total_leaf_words_ = 0;
    for (int i = 0; i < num_leaves_; ++i) {
        const std::size_t li = static_cast<std::size_t>(i);
        auto& cand = cands[best_chosen[li]];
        leaf_vars_[li].resize(static_cast<std::size_t>(cand.vt.len));
        for (int k = 0; k < cand.vt.len; ++k) {
            const int v = cand.vt.vars[static_cast<std::size_t>(k)];
            leaf_vars_[li][static_cast<std::size_t>(k)] = v;
            var_to_leaf_[static_cast<std::size_t>(v)] = i;
            var_leaf_pos_[static_cast<std::size_t>(v)] = k;
        }
        leaf_dom_[li] = cand.num_states;
        leaf_nwords_[li] = cand.nwords;
        leaf_word_off_[li] = total_leaf_words_;
        total_leaf_words_ += leaf_nwords_[li];

        if (cand.vt.len > 1) {
            ++num_multivar_leaves_;
            leaf_state_vals_[li] = std::move(cand.states);
            const std::size_t ns = leaf_state_vals_[li].size();
            leaf_state_facts_[li].resize(ns);
            leaf_tuple_to_id_[li].reserve(ns * 2);
            for (std::size_t s = 0; s < ns; ++s) {
                const auto& tup = leaf_state_vals_[li][s];
                leaf_tuple_to_id_[li].emplace(pack_leaf_tuple(tup, cand.vt.len), static_cast<int>(s));
                leaf_state_facts_[li][s] = {-1, -1, -1, -1};
                for (int k = 0; k < cand.vt.len; ++k) {
                    const std::size_t ks = static_cast<std::size_t>(k);
                    leaf_state_facts_[li][s][ks] = fdr_.var_fact(leaf_vars_[li][ks], tup[ks]);
                }
            }
        }

        // Build leaf_goal_mask_[li] (exact bitset satisfying ALL goal_pos and goal_neg on L_i)
        leaf_has_goal_[li] = cand.has_goal ? 1 : 0;
        leaf_cpre_mask_[li].assign(static_cast<std::size_t>(leaf_nwords_[li]), 0ULL);
        leaf_cpre_ancestors_[li].assign(static_cast<std::size_t>(leaf_nwords_[li]), 0ULL);
        if (leaf_has_goal_[li]) {
            leaf_goal_mask_[li].assign(static_cast<std::size_t>(leaf_nwords_[li]), 0ULL);
            const int D = leaf_dom_[li];
            if (leaf_vars_[li].size() == 1) {
                const int v = leaf_vars_[li][0];
                const int gv = goal_val_[static_cast<std::size_t>(v)];
                const auto& gneg = var_goal_neg[static_cast<std::size_t>(v)];
                for (int d = 0; d < D; ++d) {
                    if (gv >= 0 && d != gv) continue;
                    bool bad = false;
                    for (int nv : gneg) {
                        if (d == nv) {
                            bad = true;
                            break;
                        }
                    }
                    if (!bad) {
                        leaf_goal_mask_[li][static_cast<std::size_t>(d >> 6)] |= (1ULL << (d & 63));
                    }
                }
            } else {
                const int m = static_cast<int>(leaf_vars_[li].size());
                for (int s = 0; s < D; ++s) {
                    const auto& tup = leaf_state_vals_[li][static_cast<std::size_t>(s)];
                    bool ok = true;
                    for (int k = 0; k < m && ok; ++k) {
                        const int v = leaf_vars_[li][static_cast<std::size_t>(k)];
                        const int val = tup[static_cast<std::size_t>(k)];
                        const int gv = goal_val_[static_cast<std::size_t>(v)];
                        if (gv >= 0 && val != gv) {
                            ok = false;
                            break;
                        }
                        for (int nv : var_goal_neg[static_cast<std::size_t>(v)]) {
                            if (val == nv) {
                                ok = false;
                                break;
                            }
                        }
                    }
                    if (ok) {
                        leaf_goal_mask_[li][static_cast<std::size_t>(s >> 6)] |= (1ULL << (s & 63));
                    }
                }
            }
        }
    }

    // Partition operators into leaf edges vs center operators
    leaf_edges_.resize(static_cast<std::size_t>(num_leaves_));
    leaf_any_edges_.resize(static_cast<std::size_t>(num_leaves_));
    for (int i = 0; i < num_leaves_; ++i) {
        leaf_edges_[static_cast<std::size_t>(i)].resize(
            static_cast<std::size_t>(leaf_dom_[static_cast<std::size_t>(i)]));
    }
    num_leaf_ops_ = 0;

    std::vector<int> touched_multi_leaves;
    std::vector<std::uint8_t> ml_seen(static_cast<std::size_t>(num_leaves_), 0);
    std::vector<std::uint8_t> ml_has_eff(static_cast<std::size_t>(num_leaves_), 0);
    ProjOp proj_tmp;
    std::array<int, kMaxMultiLeafVars> nxt_tmp{};

    for (std::size_t oi = 0; oi < task_.operators.size(); ++oi) {
        if ((oi & 8191ULL) == 0ULL) {
            guard_.check_periodic();
            if (ctor_timed_out()) return;
        }
        const auto& po = pops[oi];
        if (!po.valid) continue;

        // Check if oi is a pure leaf operator of a single leaf li
        int target_leaf = -1;
        bool is_leaf_op = (!po.has_neg_pre && !po.has_bad_del && !po.all_eff_vars.empty());
        if (is_leaf_op) {
            target_leaf = var_to_leaf_[static_cast<std::size_t>(po.all_eff_vars[0])];
            if (target_leaf < 0) {
                is_leaf_op = false;
            } else {
                for (int ev : po.all_eff_vars) {
                    if (var_to_leaf_[static_cast<std::size_t>(ev)] != target_leaf) {
                        is_leaf_op = false;
                        break;
                    }
                }
            }
            if (is_leaf_op && leaf_vars_[static_cast<std::size_t>(target_leaf)].size() == 1 &&
                !po.unpre_dels.empty()) {
                is_leaf_op = false;
            }
        }

        if (is_leaf_op) {
            const std::size_t lidx = static_cast<std::size_t>(target_leaf);
            bool other_leaf_pre = false;
            std::vector<VarVal> cpres;
            for (const auto& pv : po.pres) {
                const int pli = var_to_leaf_[static_cast<std::size_t>(pv.var)];
                if (pli < 0) {
                    cpres.push_back(pv);
                } else if (pli != target_leaf) {
                    other_leaf_pre = true;
                    break;
                }
            }
            if (!other_leaf_pre) {
                if (leaf_vars_[lidx].size() == 1) {
                    const int lv = leaf_vars_[lidx][0];
                    int from_val = -1;
                    for (const auto& pv : po.pres) {
                        if (pv.var == lv) {
                            from_val = pv.val;
                            break;
                        }
                    }
                    LeafEdge e{po.effs[0].val, static_cast<int>(oi), std::move(cpres)};
                    if (from_val >= 0) {
                        leaf_edges_[lidx][static_cast<std::size_t>(from_val)].push_back(std::move(e));
                    } else {
                        leaf_any_edges_[lidx].push_back(std::move(e));
                    }
                } else {
                    // Multi-var leaf operator: compile exact transitions over all dense states
                    VarTuple vt;
                    vt.len = static_cast<int>(leaf_vars_[lidx].size());
                    for (int k = 0; k < vt.len; ++k) {
                        vt.vars[static_cast<std::size_t>(k)] = leaf_vars_[lidx][static_cast<std::size_t>(k)];
                    }
                    build_proj_op(static_cast<int>(oi), vt, proj_tmp);
                    const int D = leaf_dom_[lidx];
                    for (int s = 0; s < D; ++s) {
                        const auto& cur = leaf_state_vals_[lidx][static_cast<std::size_t>(s)];
                        if (!eval_proj_op(proj_tmp, vt, cur, nxt_tmp)) continue;
                        auto it = leaf_tuple_to_id_[lidx].find(pack_leaf_tuple(nxt_tmp, vt.len));
                        if (it == leaf_tuple_to_id_[lidx].end()) continue;
                        const int dst = it->second;
                        if (dst != s) {
                            leaf_edges_[lidx][static_cast<std::size_t>(s)].push_back(
                                LeafEdge{dst, static_cast<int>(oi), cpres});
                        }
                    }
                }
                ++num_leaf_ops_;
                continue;
            }
        }

        // Otherwise, CenterOp
        CenterOpInfo co;
        co.op_id = static_cast<int>(oi);
        co.has_unprecond_del = (!po.unpre_dels.empty() || po.has_bad_del);
        if (enable_v29_dec_) {
            const auto& raw_op = task_.operators[oi];
            for (int f : raw_op.neg_pre) {
                if (f >= 0 && f < nb) {
                    const int v = fdr_.fact_to_var(f);
                    if (v >= 0 && v < num_vars_ && var_is_live_[static_cast<std::size_t>(v)] &&
                        fdr_.var_domain_size(v) == 2) {
                        bool adds_v = false;
                        for (int af : raw_op.add_effects) {
                            if (af >= 0 && af < nb && fdr_.fact_to_var(af) == v) {
                                adds_v = true;
                                break;
                            }
                        }
                        if (adds_v) continue; // Already encoded in pres/touches
                    }
                }
                co.neg_center_facts.push_back(f);
            }
        } else {
            co.neg_center_facts = task_.operators[oi].neg_pre;
        }

        touched_multi_leaves.clear();
        for (const auto& pv : po.pres) {
            const int li = var_to_leaf_[static_cast<std::size_t>(pv.var)];
            if (li < 0) {
                co.center_pres.push_back(pv);
            } else if (leaf_vars_[static_cast<std::size_t>(li)].size() == 1) {
                co.leaf_pres.push_back({li, pv.val});
            } else {
                const std::size_t lidx = static_cast<std::size_t>(li);
                if (!ml_seen[lidx]) {
                    ml_seen[lidx] = 1;
                    ml_has_eff[lidx] = 0;
                    touched_multi_leaves.push_back(li);
                }
            }
        }
        for (const auto& ev : po.effs) {
            const int li = var_to_leaf_[static_cast<std::size_t>(ev.var)];
            if (li < 0) {
                co.center_effs.push_back(ev);
            } else if (leaf_vars_[static_cast<std::size_t>(li)].size() == 1) {
                co.leaf_effs.push_back({li, ev.val});
            } else {
                const std::size_t lidx = static_cast<std::size_t>(li);
                if (!ml_seen[lidx]) {
                    ml_seen[lidx] = 1;
                    touched_multi_leaves.push_back(li);
                }
                ml_has_eff[lidx] = 1;
            }
        }
        for (const auto& ud : po.unpre_dels) {
            const int li = var_to_leaf_[static_cast<std::size_t>(ud.var)];
            if (li >= 0 && leaf_vars_[static_cast<std::size_t>(li)].size() > 1) {
                const std::size_t lidx = static_cast<std::size_t>(li);
                if (!ml_seen[lidx]) {
                    ml_seen[lidx] = 1;
                    touched_multi_leaves.push_back(li);
                }
                ml_has_eff[lidx] = 1;
            }
        }

        // Compile exact MultiLeafTouch for each multi-var leaf touched by co
        bool cop_reachable = true;
        if (!touched_multi_leaves.empty()) {
            std::sort(touched_multi_leaves.begin(), touched_multi_leaves.end());
            co.multi_leaf_touches.reserve(touched_multi_leaves.size());
            for (int li : touched_multi_leaves) {
                const std::size_t lidx = static_cast<std::size_t>(li);
                const int D = leaf_dom_[lidx];
                const bool has_eff = (ml_has_eff[lidx] != 0);

                VarTuple vt;
                vt.len = static_cast<int>(leaf_vars_[lidx].size());
                for (int k = 0; k < vt.len; ++k) {
                    vt.vars[static_cast<std::size_t>(k)] = leaf_vars_[lidx][static_cast<std::size_t>(k)];
                }
                build_proj_op(static_cast<int>(oi), vt, proj_tmp);

                MultiLeafTouch mt;
                mt.leaf = li;
                mt.has_eff = has_eff;
                mt.pre_mask = {0ULL, 0ULL, 0ULL, 0ULL};
                std::vector<std::int16_t> tmp_map;
                if (has_eff) tmp_map.assign(static_cast<std::size_t>(D), -1);

                int valid_cnt = 0;
                int unique_dst = -2; // -2 = none yet, -1 = multiple distinct dsts, >=0 = single common dst
                for (int s = 0; s < D; ++s) {
                    const auto& cur = leaf_state_vals_[lidx][static_cast<std::size_t>(s)];
                    if (!eval_proj_op(proj_tmp, vt, cur, nxt_tmp)) continue;
                    int dst = s;
                    if (has_eff) {
                        auto it = leaf_tuple_to_id_[lidx].find(pack_leaf_tuple(nxt_tmp, vt.len));
                        if (it == leaf_tuple_to_id_[lidx].end()) continue;
                        dst = it->second;
                        tmp_map[static_cast<std::size_t>(s)] = static_cast<std::int16_t>(dst);
                        if (unique_dst == -2) unique_dst = dst;
                        else if (unique_dst != dst) unique_dst = -1;
                    }
                    mt.pre_mask[static_cast<std::size_t>(s >> 6)] |= (1ULL << (s & 63));
                    ++valid_cnt;
                }

                if (valid_cnt == 0) {
                    // No reachable tuple of L_i can ever satisfy co -> co is provably dead
                    cop_reachable = false;
                    break;
                }
                mt.has_pre = (valid_cnt < D);
                if (has_eff) {
                    if (unique_dst >= 0) {
                        mt.full_overwrite_dst = unique_dst;
                    } else {
                        mt.full_overwrite_dst = -1;
                        mt.eff_map = std::move(tmp_map);
                    }
                }
                co.multi_leaf_touches.push_back(std::move(mt));
            }
            for (int li : touched_multi_leaves) {
                ml_seen[static_cast<std::size_t>(li)] = 0;
                ml_has_eff[static_cast<std::size_t>(li)] = 0;
            }
        }
        if (!cop_reachable) continue;

        // Update leaf_cpre_mask_ and leaf_has_partial_eff_ for all leaves touched by this reachable CenterOp.
        // Keep leaf_cpre_mask_ as the exact union of non-trivial pre_mask (do NOT force all-1s on partial eff,
        // so CenterOp-aware simulation and closed goal-sink canonicalization can analyze partial effects).
        for (const auto& lp : co.leaf_pres) {
            const std::size_t lidx = static_cast<std::size_t>(lp.var);
            leaf_has_cpre_[lidx] = 1;
            leaf_cpre_mask_[lidx][static_cast<std::size_t>(lp.val >> 6)] |= (1ULL << (lp.val & 63));
        }
        for (const auto& mt : co.multi_leaf_touches) {
            const std::size_t lidx = static_cast<std::size_t>(mt.leaf);
            const int nw = leaf_nwords_[lidx];
            if (mt.has_pre) {
                leaf_has_cpre_[lidx] = 1;
                for (int w = 0; w < nw; ++w) {
                    leaf_cpre_mask_[lidx][static_cast<std::size_t>(w)] |=
                        mt.pre_mask[static_cast<std::size_t>(w)];
                }
            }
            if (mt.has_eff && mt.full_overwrite_dst < 0) {
                leaf_has_partial_eff_[lidx] = 1;
            }
        }

        cops_.push_back(std::move(co));
    }

    if (num_leaf_ops_ == 0) {
        return;
    }
    int pf_goal_ub = 0;
    for (int li = 0; li < num_leaves_; ++li) {
        const std::size_t lidx = static_cast<std::size_t>(li);
        if (leaf_has_goal_[lidx] && !leaf_has_cpre_[lidx]) {
            ++pf_goal_ub;
        }
    }
    if (enable_v26_dec_ && pf_goal_ub < 2 && cops_.size() >= 100000ULL &&
        static_cast<std::size_t>(num_leaf_ops_) * 100ULL < cops_.size()) {
        return;
    }
    if (ctor_timed_out()) return;

    // Compact bit-packing for LIVE center variables only (dead write-only FDR vars omitted)
    cvar_widx_.assign(static_cast<std::size_t>(num_vars_), 0);
    cvar_shift_.assign(static_cast<std::size_t>(num_vars_), 0);
    cvar_mask_.assign(static_cast<std::size_t>(num_vars_), 0ULL);
    int cur_w = 0;
    int cur_b = 0;
    for (int v = 0; v < num_vars_; ++v) {
        const std::size_t vi = static_cast<std::size_t>(v);
        if (!var_is_live_[vi] || var_to_leaf_[vi] >= 0) continue;
        center_vars_.push_back(v);
        const int D = fdr_.var_domain_size(v);
        const int bits = (D <= 1) ? 1 : static_cast<int>(std::bit_width(static_cast<unsigned>(D - 1)));
        if (cur_b + bits > 64) {
            ++cur_w;
            cur_b = 0;
        }
        cvar_widx_[vi] = cur_w;
        cvar_shift_[vi] = static_cast<std::uint8_t>(cur_b);
        cvar_mask_[vi] = (bits >= 64) ? ~0ULL : ((1ULL << bits) - 1ULL);
        cur_b += bits;
        if (goal_val_[vi] >= 0) {
            center_goal_vars_.push_back(VarVal{v, goal_val_[vi]});
        }
    }
    for (int f : task_.goal_neg) {
        if (f >= 0 && f < nb) {
            const int v = fdr_.fact_to_var(f);
            if (v >= 0 && v < num_vars_ && var_is_live_[static_cast<std::size_t>(v)] &&
                var_to_leaf_[static_cast<std::size_t>(v)] < 0) {
                center_neg_goals_.push_back(VarVal{v, fdr_.fact_to_val(f)});
            }
        }
    }
    c_words_ = cur_w + 1;
    dec_words_ = c_words_ + total_leaf_words_;

    build_leaf_simulation();
    if (ctor_timed_out()) return;
    if (enable_v26_dec_ && num_pf_goals_ < 2 && cops_.size() >= 100000ULL &&
        static_cast<std::size_t>(num_leaf_ops_) * 100ULL < cops_.size()) {
        return;
    }
    build_cvar_dep_leaves();
    if (enable_v26_dec_ && normal_ctor_budget && num_pf_goals_ >= 2 && center_vars_.size() <= 4) {
        const double now = guard_.elapsed_sec();
        double pf_dl = std::max(ctor_dl_, std::max(ctor_start_sec + 3.0, now + 2.0));
        if (guard_.time_limit_sec() > 0.0) {
            const double rem0 = std::max(0.0, guard_.time_limit_sec() - ctor_start_sec);
            pf_dl = std::min(pf_dl, ctor_start_sec + std::max(0.3, rem0 * 0.20));
        }
        ctor_dl_ = std::max(ctor_dl_, pf_dl);
    }
    build_monotone_center_vars();
    if (ctor_timed_out()) return;
    if (use_v23_decoupled_ && num_pf_goals_ == 0 && mono_center_vars_.empty() &&
        num_leaves_ > 16 && leaf_op_compression_ratio() < 0.25) {
        return;
    }
    build_center_sg();
    if (ctor_timed_out()) return;
    build_flat_rpg(op_keep, rel_prop);
    if (ctor_timed_out()) return;
    if (enable_v29_dec_) {
        detect_v29_structure(init_vals);
    }

    bfs_q_.reserve(512);
    csg_stk_.reserve(128);
    active_ = true;
}

void DecoupledEngine::build_leaf_simulation() {
    leaf_has_sim_.assign(static_cast<std::size_t>(num_leaves_), 0);
    leaf_strict_dom_by_.resize(static_cast<std::size_t>(num_leaves_));
    leaf_strict_dominates_.resize(static_cast<std::size_t>(num_leaves_));
    leaf_sim_by_.resize(static_cast<std::size_t>(num_leaves_));
    leaf_goal_sink_mask_.resize(static_cast<std::size_t>(num_leaves_));
    pure_fork_goal_.assign(static_cast<std::size_t>(num_leaves_), 0);
    num_pf_goals_ = 0;
    num_sim_leaves_ = 0;

    // Collect deduplicated MultiLeafTouch behaviors per multi-var leaf so CenterOp-aware
    // simulation & goal-sink closure stay O(|unique touches| * D) even on 100k+ op tasks.
    struct MtKey {
        bool has_pre = false;
        bool has_eff = false;
        int full_ow = -1;
        std::array<std::uint64_t, 4> pre_mask{};
        std::vector<std::int16_t> eff_map;
        bool operator==(const MtKey& o) const noexcept {
            return has_pre == o.has_pre && has_eff == o.has_eff && full_ow == o.full_ow &&
                   pre_mask == o.pre_mask && eff_map == o.eff_map;
        }
    };
    struct MtKeyHash {
        std::size_t operator()(const MtKey& m) const noexcept {
            std::uint64_t h = (m.has_pre ? 1ULL : 0ULL) | (m.has_eff ? 2ULL : 0ULL) |
                              (static_cast<std::uint64_t>(static_cast<std::uint32_t>(m.full_ow)) << 8);
            auto mix = [&](std::uint64_t x) {
                x += 0x9e3779b97f4a7c15ULL;
                x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
                h ^= x ^ (x >> 31);
                h = (h << 13) | (h >> 51);
            };
            for (std::uint64_t w : m.pre_mask) mix(w);
            for (std::int16_t d : m.eff_map) mix(static_cast<std::uint16_t>(d));
            return static_cast<std::size_t>(h);
        }
    };
    std::vector<std::vector<const MultiLeafTouch*>> uniq_mts(static_cast<std::size_t>(num_leaves_));
    if (num_multivar_leaves_ > 0) {
        std::vector<std::unordered_set<MtKey, MtKeyHash>> seen_mt(static_cast<std::size_t>(num_leaves_));
        for (std::size_t ci = 0; ci < cops_.size(); ++ci) {
            if ((ci & 4095ULL) == 0ULL) {
                guard_.check_periodic();
                if (decoupled_timed_out(enable_v26_dec_, guard_, ctor_dl_)) return;
            }
            const auto& co = cops_[ci];
            for (const auto& mt : co.multi_leaf_touches) {
                const std::size_t lidx = static_cast<std::size_t>(mt.leaf);
                MtKey k{mt.has_pre, mt.has_eff, mt.full_overwrite_dst, mt.pre_mask, mt.eff_map};
                if (seen_mt[lidx].insert(std::move(k)).second) {
                    uniq_mts[lidx].push_back(&mt);
                }
            }
        }
    }

    auto cpre_less = [](const VarVal& a, const VarVal& b) noexcept {
        return (a.var != b.var) ? (a.var < b.var) : (a.val < b.val);
    };
    auto cpre_eq = [](const std::vector<VarVal>& a, const std::vector<VarVal>& b) noexcept {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i) {
            if (a[i].var != b[i].var || a[i].val != b[i].val) return false;
        }
        return true;
    };
    auto is_cpre_subset = [](const std::vector<VarVal>& sub, const std::vector<VarVal>& sup) noexcept {
        if (sub.size() > sup.size()) return false;
        std::size_t i = 0;
        std::size_t j = 0;
        while (i < sub.size() && j < sup.size()) {
            if (sub[i].var == sup[j].var && sub[i].val == sup[j].val) {
                ++i;
                ++j;
            } else if (sup[j].var < sub[i].var ||
                       (sup[j].var == sub[i].var && sup[j].val < sub[i].val)) {
                ++j;
            } else {
                return false;
            }
        }
        return i == sub.size();
    };

    for (int li = 0; li < num_leaves_; ++li) {
        guard_.check_periodic();
        if (decoupled_timed_out(enable_v26_dec_, guard_, ctor_dl_)) return;
        const std::size_t lidx = static_cast<std::size_t>(li);
        const int D = leaf_dom_[lidx];
        const int nw = leaf_nwords_[lidx];
        const bool is_multi = (leaf_vars_[lidx].size() > 1);
        const auto& lmts = uniq_mts[lidx];

        auto is_goal_state = [&](int s) noexcept -> bool {
            if (!leaf_has_goal_[lidx]) return false;
            return ((leaf_goal_mask_[lidx][static_cast<std::size_t>(s >> 6)] >> (s & 63)) & 1ULL) != 0ULL;
        };
        auto is_cpre_state = [&](int s) noexcept -> bool {
            if (!leaf_has_cpre_[lidx]) return false;
            return ((leaf_cpre_mask_[lidx][static_cast<std::size_t>(s >> 6)] >> (s & 63)) & 1ULL) != 0ULL;
        };

        // Deduplicate parallel edges on multi-var leaves (identical to_val & center_pres, keeping min cost)
        if (is_multi) {
            for (int u = 0; u < D; ++u) {
                auto& edges = leaf_edges_[lidx][static_cast<std::size_t>(u)];
                if (edges.size() <= 1) continue;
                for (auto& e : edges) {
                    if (e.center_pres.size() > 1) {
                        std::sort(e.center_pres.begin(), e.center_pres.end(), cpre_less);
                    }
                }
                std::sort(edges.begin(), edges.end(), [&](const LeafEdge& a, const LeafEdge& b) {
                    if (a.to_val != b.to_val) return a.to_val < b.to_val;
                    if (a.center_pres.size() != b.center_pres.size()) {
                        return a.center_pres.size() < b.center_pres.size();
                    }
                    for (std::size_t k = 0; k < a.center_pres.size(); ++k) {
                        if (a.center_pres[k].var != b.center_pres[k].var) {
                            return a.center_pres[k].var < b.center_pres[k].var;
                        }
                        if (a.center_pres[k].val != b.center_pres[k].val) {
                            return a.center_pres[k].val < b.center_pres[k].val;
                        }
                    }
                    const double ca = task_.operators[static_cast<std::size_t>(a.op_id)].cost;
                    const double cb = task_.operators[static_cast<std::size_t>(b.op_id)].cost;
                    if (ca != cb) return ca < cb;
                    return a.op_id < b.op_id;
                });
                std::size_t wr = 0;
                for (std::size_t i = 0; i < edges.size(); ++i) {
                    if (wr > 0 && edges[i].to_val == edges[wr - 1].to_val &&
                        cpre_eq(edges[i].center_pres, edges[wr - 1].center_pres)) {
                        continue;
                    }
                    if (wr != i) edges[wr] = std::move(edges[i]);
                    ++wr;
                }
                edges.resize(wr);
            }
        }

        // Compute closed goal sink leaf_goal_sink_mask_[li] <= leaf_goal_mask_[li]:
        // greatest subset of goal states closed under all applicable partial-effect CenterOps.
        if (leaf_has_goal_[lidx]) {
            leaf_goal_sink_mask_[lidx] = leaf_goal_mask_[lidx];
            if (leaf_has_partial_eff_[lidx]) {
                bool sink_changed = true;
                while (sink_changed) {
                    sink_changed = false;
                    for (int s = 0; s < D; ++s) {
                        if (!((leaf_goal_sink_mask_[lidx][static_cast<std::size_t>(s >> 6)] >> (s & 63)) &
                              1ULL)) {
                            continue;
                        }
                        for (const MultiLeafTouch* mt : lmts) {
                            if (!mt->has_eff || mt->full_overwrite_dst >= 0) continue;
                            if (!((mt->pre_mask[static_cast<std::size_t>(s >> 6)] >> (s & 63)) & 1ULL)) {
                                continue;
                            }
                            const int dst = mt->eff_map[static_cast<std::size_t>(s)];
                            if (dst < 0 ||
                                !((leaf_goal_sink_mask_[lidx][static_cast<std::size_t>(dst >> 6)] >>
                                   (dst & 63)) &
                                  1ULL)) {
                                leaf_goal_sink_mask_[lidx][static_cast<std::size_t>(s >> 6)] &=
                                    ~(1ULL << (s & 63));
                                sink_changed = true;
                                break;
                            }
                        }
                    }
                }
            }
            if (!leaf_has_cpre_[lidx] &&
                find_first_set_bit(leaf_goal_sink_mask_[lidx].data(), nw) >= 0) {
                pure_fork_goal_[lidx] = 1;
                ++num_pf_goals_;
            }
        }

        // Build reverse graph & exact cpre-ancestor mask (including precondition-free partial-effect
        // CenterOp transitions so (R & leaf_cpre_ancestors_) == 0 is 100% sound for goal canonicalization).
        std::vector<std::vector<int>> rev;
        if (leaf_any_edges_[lidx].empty()) {
            rev.resize(static_cast<std::size_t>(D));
            for (int u = 0; u < D; ++u) {
                for (const auto& e : leaf_edges_[lidx][static_cast<std::size_t>(u)]) {
                    rev[static_cast<std::size_t>(e.to_val)].push_back(u);
                }
            }
        }

        if (leaf_has_cpre_[lidx] && !leaf_any_edges_[lidx].empty()) {
            for (int w = 0; w < nw; ++w) leaf_cpre_ancestors_[lidx][static_cast<std::size_t>(w)] = ~0ULL;
            if ((D & 63) != 0) {
                leaf_cpre_ancestors_[lidx][static_cast<std::size_t>(nw - 1)] = (1ULL << (D & 63)) - 1ULL;
            }
        } else if (leaf_has_cpre_[lidx]) {
            std::vector<std::vector<int>> rev_cpre = rev;
            if (leaf_has_partial_eff_[lidx]) {
                for (const MultiLeafTouch* mt : lmts) {
                    if (mt->has_pre || !mt->has_eff || mt->full_overwrite_dst >= 0) continue;
                    for (int s = 0; s < D; ++s) {
                        const int dst = mt->eff_map[static_cast<std::size_t>(s)];
                        if (dst >= 0 && dst != s) {
                            rev_cpre[static_cast<std::size_t>(dst)].push_back(s);
                        }
                    }
                }
            }
            std::vector<std::uint8_t> anc(static_cast<std::size_t>(D), 0);
            std::vector<int> aq;
            for (int s = 0; s < D; ++s) {
                if (is_cpre_state(s)) {
                    anc[static_cast<std::size_t>(s)] = 1;
                    aq.push_back(s);
                }
            }
            for (std::size_t qi = 0; qi < aq.size(); ++qi) {
                const int w = aq[qi];
                leaf_cpre_ancestors_[lidx][static_cast<std::size_t>(w >> 6)] |= (1ULL << (w & 63));
                for (int u : rev_cpre[static_cast<std::size_t>(w)]) {
                    if (!anc[static_cast<std::size_t>(u)]) {
                        anc[static_cast<std::size_t>(u)] = 1;
                        aq.push_back(u);
                    }
                }
            }
        }

        // 1. Exact backward irrelevance pruning on leaf transitions when no any-from edges or partial effs exist.
        if (leaf_any_edges_[lidx].empty() && !leaf_has_partial_eff_[lidx]) {
            std::vector<std::uint8_t> relevant(static_cast<std::size_t>(D), 0);
            std::vector<int> rq;
            for (int v = 0; v < D; ++v) {
                if (is_goal_state(v) || is_cpre_state(v)) {
                    relevant[static_cast<std::size_t>(v)] = 1;
                    rq.push_back(v);
                }
            }
            for (std::size_t qi = 0; qi < rq.size(); ++qi) {
                const int w = rq[qi];
                for (int u : rev[static_cast<std::size_t>(w)]) {
                    if (!relevant[static_cast<std::size_t>(u)]) {
                        relevant[static_cast<std::size_t>(u)] = 1;
                        rq.push_back(u);
                    }
                }
            }
            for (int u = 0; u < D; ++u) {
                auto& edges = leaf_edges_[lidx][static_cast<std::size_t>(u)];
                std::size_t wr = 0;
                for (std::size_t i = 0; i < edges.size(); ++i) {
                    if (relevant[static_cast<std::size_t>(edges[i].to_val)]) {
                        if (wr != i) edges[wr] = std::move(edges[i]);
                        ++wr;
                    }
                }
                edges.resize(wr);
            }
        }

        // 2. Exact CenterOp-aware leaf value simulation preorder sim[v][u] (v <= u: u simulates v).
        // Supports both 1-var (dynamic leaf_nwords_, up to 512 under v24) and multi-var leaves (<= 256
        // due to fixed 4-word MultiLeafTouch::pre_mask), including partial-effect CenterOps.
        const int max_sim_dom =
            (use_v24_decoupled_ && !is_multi) ? 512 : kMaxSimLeafDomain;
        if (D < 2 || D > max_sim_dom || !leaf_any_edges_[lidx].empty()) {
            continue;
        }
        for (int u = 0; u < D; ++u) {
            for (auto& e : leaf_edges_[lidx][static_cast<std::size_t>(u)]) {
                if (e.center_pres.size() > 1) {
                    std::sort(e.center_pres.begin(), e.center_pres.end(), cpre_less);
                }
            }
        }

        std::vector<const MultiLeafTouch*> partial_mts;
        if (is_multi && leaf_has_partial_eff_[lidx]) {
            for (const MultiLeafTouch* mt : lmts) {
                if (mt->has_eff && mt->full_overwrite_dst < 0) {
                    partial_mts.push_back(mt);
                }
            }
        }

        std::vector<std::uint8_t> sim(static_cast<std::size_t>(D) * static_cast<std::size_t>(D), 1);
        for (int v = 0; v < D; ++v) {
            const bool gv = is_goal_state(v);
            const bool cv_1var = (!is_multi && is_cpre_state(v));
            for (int u = 0; u < D; ++u) {
                if (v == u) continue;
                if ((gv && !is_goal_state(u)) || cv_1var) {
                    sim[static_cast<std::size_t>(v) * static_cast<std::size_t>(D) + static_cast<std::size_t>(u)] = 0;
                }
            }
        }
        // Condition (2) for multi-var leaves: for every CenterOp touch mt with mt.has_pre,
        // v in pre_mask(mt) => u in pre_mask(mt).
        if (is_multi && leaf_has_cpre_[lidx]) {
            for (const MultiLeafTouch* mt : lmts) {
                if (!mt->has_pre) continue;
                for (int v = 0; v < D; ++v) {
                    if (!((mt->pre_mask[static_cast<std::size_t>(v >> 6)] >> (v & 63)) & 1ULL)) continue;
                    const std::size_t v_row = static_cast<std::size_t>(v) * static_cast<std::size_t>(D);
                    for (int u = 0; u < D; ++u) {
                        if (v == u || !sim[v_row + static_cast<std::size_t>(u)]) continue;
                        if (!((mt->pre_mask[static_cast<std::size_t>(u >> 6)] >> (u & 63)) & 1ULL)) {
                            sim[v_row + static_cast<std::size_t>(u)] = 0;
                        }
                    }
                }
            }
        }

        const bool check_partial = !partial_mts.empty();
        bool converged = false;
        std::uint64_t sim_ticks = 0;
        for (int iter = 0; iter < 64; ++iter) {
            guard_.check_periodic();
            if (decoupled_timed_out(enable_v26_dec_, guard_, ctor_dl_)) return;
            bool changed = false;
            for (int v = 0; v < D; ++v) {
                if ((v & 63) == 0) {
                    guard_.check_periodic();
                    if (decoupled_timed_out(enable_v26_dec_, guard_, ctor_dl_)) return;
                }
                const auto& ve = leaf_edges_[lidx][static_cast<std::size_t>(v)];
                if (ve.empty() && !check_partial) continue;
                const std::size_t v_row = static_cast<std::size_t>(v) * static_cast<std::size_t>(D);
                for (int u = 0; u < D; ++u) {
                    if ((++sim_ticks & 4095ULL) == 0ULL) {
                        guard_.check_periodic();
                        if (decoupled_timed_out(enable_v26_dec_, guard_, ctor_dl_)) return;
                    }
                    if (v == u || !sim[v_row + static_cast<std::size_t>(u)]) continue;
                    bool all_matched = true;
                    // Condition (3): partial-effect CenterOp preservation
                    if (check_partial) {
                        for (const MultiLeafTouch* mt : partial_mts) {
                            if (!((mt->pre_mask[static_cast<std::size_t>(v >> 6)] >> (v & 63)) & 1ULL)) {
                                continue;
                            }
                            const int vp = mt->eff_map[static_cast<std::size_t>(v)];
                            const int up = mt->eff_map[static_cast<std::size_t>(u)];
                            if (vp >= 0 &&
                                (up < 0 ||
                                 !sim[static_cast<std::size_t>(vp) * static_cast<std::size_t>(D) +
                                      static_cast<std::size_t>(up)])) {
                                all_matched = false;
                                break;
                            }
                        }
                    }
                    // Condition (4): leaf transition preservation
                    if (all_matched && !ve.empty()) {
                        const auto& ue = leaf_edges_[lidx][static_cast<std::size_t>(u)];
                        for (const auto& e1 : ve) {
                            const std::size_t vp_row =
                                static_cast<std::size_t>(e1.to_val) * static_cast<std::size_t>(D);
                            if (sim[vp_row + static_cast<std::size_t>(u)]) continue;
                            bool found = false;
                            for (const auto& e2 : ue) {
                                if (sim[vp_row + static_cast<std::size_t>(e2.to_val)] &&
                                    is_cpre_subset(e2.center_pres, e1.center_pres)) {
                                    found = true;
                                    break;
                                }
                            }
                            if (!found) {
                                all_matched = false;
                                break;
                            }
                        }
                    }
                    if (!all_matched) {
                        sim[v_row + static_cast<std::size_t>(u)] = 0;
                        changed = true;
                    }
                }
            }
            if (!changed) {
                converged = true;
                break;
            }
        }
        if (!converged) continue;

        bool any_nontrivial = false;
        leaf_strict_dom_by_[lidx].assign(static_cast<std::size_t>(D) * static_cast<std::size_t>(nw), 0ULL);
        leaf_strict_dominates_[lidx].assign(static_cast<std::size_t>(D) * static_cast<std::size_t>(nw), 0ULL);
        leaf_sim_by_[lidx].assign(static_cast<std::size_t>(D) * static_cast<std::size_t>(nw), 0ULL);

        for (int v = 0; v < D; ++v) {
            const std::size_t v_off = static_cast<std::size_t>(v) * static_cast<std::size_t>(nw);
            for (int u = 0; u < D; ++u) {
                const bool vu = sim[static_cast<std::size_t>(v) * static_cast<std::size_t>(D) +
                                    static_cast<std::size_t>(u)] != 0;
                if (!vu) continue;
                leaf_sim_by_[lidx][v_off + static_cast<std::size_t>(u >> 6)] |= (1ULL << (u & 63));
                if (v == u) continue;
                const bool uv = sim[static_cast<std::size_t>(u) * static_cast<std::size_t>(D) +
                                    static_cast<std::size_t>(v)] != 0;
                // Break mutual-simulation ties deterministically (u < v) so strict dominance is a DAG.
                if (!uv || u < v) {
                    any_nontrivial = true;
                    leaf_strict_dom_by_[lidx][v_off + static_cast<std::size_t>(u >> 6)] |=
                        (1ULL << (u & 63));
                    const std::size_t u_off = static_cast<std::size_t>(u) * static_cast<std::size_t>(nw);
                    leaf_strict_dominates_[lidx][u_off + static_cast<std::size_t>(v >> 6)] |=
                        (1ULL << (v & 63));
                }
            }
        }
        if (any_nontrivial) {
            leaf_has_sim_[lidx] = 1;
            ++num_sim_leaves_;
        } else {
            std::vector<std::uint64_t>().swap(leaf_strict_dom_by_[lidx]);
            std::vector<std::uint64_t>().swap(leaf_strict_dominates_[lidx]);
            std::vector<std::uint64_t>().swap(leaf_sim_by_[lidx]);
        }
    }
}

void DecoupledEngine::build_cvar_dep_leaves() {
    cvar_to_dep_leaves_.assign(static_cast<std::size_t>(num_vars_), {});
    for (int li = 0; li < num_leaves_; ++li) {
        const std::size_t lidx = static_cast<std::size_t>(li);
        for (const auto& edges : leaf_edges_[lidx]) {
            for (const auto& e : edges) {
                for (const auto& cp : e.center_pres) {
                    if (cp.var >= 0 && cp.var < num_vars_) {
                        cvar_to_dep_leaves_[static_cast<std::size_t>(cp.var)].push_back(li);
                    }
                }
            }
        }
        for (const auto& e : leaf_any_edges_[lidx]) {
            for (const auto& cp : e.center_pres) {
                if (cp.var >= 0 && cp.var < num_vars_) {
                    cvar_to_dep_leaves_[static_cast<std::size_t>(cp.var)].push_back(li);
                }
            }
        }
    }
    for (auto& vec : cvar_to_dep_leaves_) {
        std::sort(vec.begin(), vec.end());
        vec.erase(std::unique(vec.begin(), vec.end()), vec.end());
    }
}

void DecoupledEngine::detect_v29_structure(const std::vector<int>& init_vals) {
    symmetric_mobility_ = false;
    all_leaves_sym_nodom_ = false;
    has_rev_pres_goals_ = false;
    center_rev_cg_.clear();

    if (!enable_v29_dec_ || num_leaves_ <= 0) return;

    auto vv_less = [](const VarVal& a, const VarVal& b) noexcept {
        return (a.var != b.var) ? (a.var < b.var) : (a.val < b.val);
    };
    auto vv_eq = [](const std::vector<VarVal>& a, const std::vector<VarVal>& b) noexcept {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i) {
            if (a[i].var != b[i].var || a[i].val != b[i].val) return false;
        }
        return true;
    };

    // 2A. Detect symmetric (undirected/reversible) mobility leaves and single-component invariance.
    std::vector<std::uint8_t> leaf_is_sym(static_cast<std::size_t>(num_leaves_), 0);
    std::vector<std::uint8_t> leaf_single_comp(static_cast<std::size_t>(num_leaves_), 0);
    const int nb = std::max(0, task_.num_base_facts);

    struct SymEdgeKey {
        int u = -1;
        int v = -1;
        std::vector<VarVal> cpres;
        bool operator==(const SymEdgeKey& o) const noexcept {
            if (u != o.u || v != o.v || cpres.size() != o.cpres.size()) return false;
            for (std::size_t i = 0; i < cpres.size(); ++i) {
                if (cpres[i].var != o.cpres[i].var || cpres[i].val != o.cpres[i].val) return false;
            }
            return true;
        }
    };
    struct SymEdgeKeyHash {
        std::size_t operator()(const SymEdgeKey& k) const noexcept {
            std::uint64_t h = dec_hash64_2(static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.u)),
                                           static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.v)));
            for (const auto& cp : k.cpres) {
                const std::uint64_t x =
                    (static_cast<std::uint64_t>(static_cast<std::uint32_t>(cp.var)) << 32) |
                    static_cast<std::uint32_t>(cp.val);
                h = dec_hash64_2(h, x);
            }
            return static_cast<std::size_t>(h);
        }
    };

    for (int li = 0; li < num_leaves_; ++li) {
        const std::size_t lidx = static_cast<std::size_t>(li);
        if (!leaf_any_edges_[lidx].empty()) continue;
        const int D = leaf_dom_[lidx];
        if (D < 2) continue;

        bool any_edge = false;
        std::size_t max_deg = 0;
        std::size_t total_edges = 0;
        for (int u = 0; u < D; ++u) {
            auto& edges = leaf_edges_[lidx][static_cast<std::size_t>(u)];
            if (edges.size() > max_deg) max_deg = edges.size();
            total_edges += edges.size();
            for (auto& e : edges) {
                if (e.to_val != u) any_edge = true;
                if (e.center_pres.size() > 1 &&
                    !std::is_sorted(e.center_pres.begin(), e.center_pres.end(), vv_less)) {
                    std::sort(e.center_pres.begin(), e.center_pres.end(), vv_less);
                }
            }
        }
        if (!any_edge) continue;

        bool sym_ok = true;
        if (max_deg > 128ULL) {
            std::unordered_set<SymEdgeKey, SymEdgeKeyHash> edge_set;
            edge_set.reserve(std::min<std::size_t>(total_edges * 2ULL, 262144ULL));
            for (int u = 0; u < D; ++u) {
                for (const auto& e : leaf_edges_[lidx][static_cast<std::size_t>(u)]) {
                    if (e.to_val == u) continue;
                    edge_set.insert(SymEdgeKey{u, e.to_val, e.center_pres});
                }
            }
            for (int u = 0; u < D && sym_ok; ++u) {
                for (const auto& e : leaf_edges_[lidx][static_cast<std::size_t>(u)]) {
                    if (e.to_val == u) continue;
                    if (edge_set.find(SymEdgeKey{e.to_val, u, e.center_pres}) == edge_set.end()) {
                        sym_ok = false;
                        break;
                    }
                }
            }
        } else {
            for (int u = 0; u < D && sym_ok; ++u) {
                for (const auto& e : leaf_edges_[lidx][static_cast<std::size_t>(u)]) {
                    if (e.to_val == u) continue;
                    const int v = e.to_val;
                    if (v < 0 || v >= D) {
                        sym_ok = false;
                        break;
                    }
                    bool found_rev = false;
                    for (const auto& re : leaf_edges_[lidx][static_cast<std::size_t>(v)]) {
                        if (re.to_val == u && vv_eq(re.center_pres, e.center_pres)) {
                            found_rev = true;
                            break;
                        }
                    }
                    if (!found_rev) {
                        sym_ok = false;
                        break;
                    }
                }
            }
        }
        if (!sym_ok) continue;
        leaf_is_sym[lidx] = 1;

        // Check lossless single-component invariant for skipping center_buckets dominance hashing:
        // Under symmetric transitions with no partial effects or pure-fork canon:
        // (a) If leaf_has_sim_[li] == 0 and every CenterOp either resets leaf li to a singleton or
        //     neither touches li nor alters any cvar in li's preconditions, R_li is always a single
        //     connected component -> R_li <= R_li' iff R_li == R_li' (already caught by visited.find).
        // (b) If leaf_edges_[li] has zero center preconditions and forms a single connected component
        //     over all D states, close_leaf always yields the identical maximal antichain regardless
        //     of simulation -> R_li is constant across all decoupled states!
        if (!leaf_has_partial_eff_[lidx] && !pure_fork_goal_[lidx]) {
            bool has_any_cpre_on_edges = false;
            for (int u = 0; u < D && !has_any_cpre_on_edges; ++u) {
                for (const auto& e : leaf_edges_[lidx][static_cast<std::size_t>(u)]) {
                    if (!e.center_pres.empty()) {
                        has_any_cpre_on_edges = true;
                        break;
                    }
                }
            }
            bool static_single_cc = false;
            if (!has_any_cpre_on_edges) {
                std::vector<std::uint8_t> vis(static_cast<std::size_t>(D), 0);
                std::vector<int> sq;
                sq.reserve(static_cast<std::size_t>(D));
                vis[0] = 1;
                sq.push_back(0);
                for (std::size_t qi = 0; qi < sq.size(); ++qi) {
                    for (const auto& e : leaf_edges_[lidx][static_cast<std::size_t>(sq[qi])]) {
                        if (e.to_val >= 0 && e.to_val < D && !vis[static_cast<std::size_t>(e.to_val)]) {
                            vis[static_cast<std::size_t>(e.to_val)] = 1;
                            sq.push_back(e.to_val);
                        }
                    }
                }
                static_single_cc = (static_cast<int>(sq.size()) == D);
            }
            if (static_single_cc) {
                leaf_single_comp[lidx] = 1;
            } else if (!leaf_has_sim_[lidx]) {
                std::vector<std::uint8_t> cvar_dep(static_cast<std::size_t>(num_vars_), 0);
                for (int v : center_vars_) {
                    for (int dli : cvar_to_dep_leaves_[static_cast<std::size_t>(v)]) {
                        if (dli == li) {
                            cvar_dep[static_cast<std::size_t>(v)] = 1;
                            break;
                        }
                    }
                }
                const bool is_multi = (leaf_vars_[lidx].size() > 1);
                bool sc_ok = true;
                for (const auto& co : cops_) {
                    bool singleton_reset = false;
                    bool touched_li = false;
                    if (!is_multi) {
                        for (const auto& lp : co.leaf_pres) {
                            if (lp.var == li) {
                                singleton_reset = true;
                                touched_li = true;
                                break;
                            }
                        }
                        if (!singleton_reset) {
                            for (const auto& le : co.leaf_effs) {
                                if (le.var == li) {
                                    singleton_reset = true;
                                    touched_li = true;
                                    break;
                                }
                            }
                        }
                    } else {
                        for (const auto& mt : co.multi_leaf_touches) {
                            if (mt.leaf != li) continue;
                            touched_li = true;
                            if (mt.has_eff) {
                                if (mt.full_overwrite_dst >= 0) singleton_reset = true;
                            } else if (mt.has_pre) {
                                int pc = 0;
                                for (int w = 0; w < leaf_nwords_[lidx]; ++w) {
                                    pc += std::popcount(mt.pre_mask[static_cast<std::size_t>(w)]);
                                }
                                if (pc == 1) singleton_reset = true;
                            }
                            break;
                        }
                    }
                    if (singleton_reset) continue;
                    if (touched_li) {
                        sc_ok = false;
                        break;
                    }
                    for (const auto& ce : co.center_effs) {
                        if (ce.var >= 0 && ce.var < num_vars_ &&
                            cvar_dep[static_cast<std::size_t>(ce.var)]) {
                            sc_ok = false;
                            break;
                        }
                    }
                    if (!sc_ok) break;
                    if (co.has_unprecond_del) {
                        const auto& raw_op = task_.operators[static_cast<std::size_t>(co.op_id)];
                        for (int df : raw_op.del_effects) {
                            if (df >= 0 && df < nb) {
                                const int dv = fdr_.fact_to_var(df);
                                if (dv >= 0 && dv < num_vars_ &&
                                    cvar_dep[static_cast<std::size_t>(dv)]) {
                                    sc_ok = false;
                                    break;
                                }
                            }
                        }
                        if (!sc_ok) break;
                    }
                }
                if (sc_ok) leaf_single_comp[lidx] = 1;
            }
        }
    }

    symmetric_mobility_ = (num_leaves_ == 1 && leaf_is_sym[0] != 0);
    bool all_sc = true;
    for (int li = 0; li < num_leaves_; ++li) {
        if (!leaf_single_comp[static_cast<std::size_t>(li)]) {
            all_sc = false;
            break;
        }
    }
    all_leaves_sym_nodom_ = all_sc;

    // 2C. Reversible-Preservation-Goal (G_init_c -> G_new_c) purely SAS+ structural detection.
    if (num_pf_goals_ > 0 || center_goal_vars_.size() < 5 || cops_.empty()) return;
    for (const auto& ng : center_neg_goals_) {
        if (ng.var < 0 || ng.var >= num_vars_ || fdr_.var_domain_size(ng.var) != 2) {
            return;
        }
    }

    std::vector<VarVal> g_init;
    std::vector<VarVal> g_new;
    std::vector<int> g_init_slot(static_cast<std::size_t>(num_vars_), -1);
    for (const auto& gv : center_goal_vars_) {
        const std::size_t vi = static_cast<std::size_t>(gv.var);
        if (init_vals[vi] == gv.val) {
            g_init_slot[vi] = static_cast<int>(g_init.size());
            g_init.push_back(gv);
        } else {
            g_new.push_back(gv);
        }
    }
    if (g_init.size() < 4 || g_new.empty()) return;

    // Build center-op DTG for each variable in G_init_c to verify every reachable value
    // has a directed path back to its initial/goal value.
    const std::size_t n_gi = g_init.size();
    std::vector<std::vector<std::vector<int>>> dtg_fwd(n_gi);
    std::vector<std::vector<std::vector<int>>> dtg_bwd(n_gi);
    std::vector<std::vector<std::uint8_t>> dtg_wild_to(n_gi);
    for (std::size_t i = 0; i < n_gi; ++i) {
        const int D = fdr_.var_domain_size(g_init[i].var);
        if (D < 2 || D > 1024) return;
        dtg_fwd[i].resize(static_cast<std::size_t>(D));
        dtg_bwd[i].resize(static_cast<std::size_t>(D));
        dtg_wild_to[i].assign(static_cast<std::size_t>(D), 0);
    }

    for (const auto& co : cops_) {
        if (co.has_unprecond_del) {
            const auto& raw_op = task_.operators[static_cast<std::size_t>(co.op_id)];
            for (int df : raw_op.del_effects) {
                if (df < 0 || df >= nb) continue;
                const int v = fdr_.fact_to_var(df);
                if (v < 0 || v >= num_vars_) continue;
                const int sl = g_init_slot[static_cast<std::size_t>(v)];
                if (sl < 0) continue;
                const int nv = none_val_[static_cast<std::size_t>(v)];
                if (nv < 0) return;
                const int dv = fdr_.fact_to_val(df);
                if (dv != nv) {
                    dtg_fwd[static_cast<std::size_t>(sl)][static_cast<std::size_t>(dv)].push_back(nv);
                    dtg_bwd[static_cast<std::size_t>(sl)][static_cast<std::size_t>(nv)].push_back(dv);
                }
            }
        }
        for (const auto& ce : co.center_effs) {
            const int sl = g_init_slot[static_cast<std::size_t>(ce.var)];
            if (sl < 0) continue;
            const std::size_t usl = static_cast<std::size_t>(sl);
            int pre_v = -1;
            for (const auto& cp : co.center_pres) {
                if (cp.var == ce.var) {
                    pre_v = cp.val;
                    break;
                }
            }
            if (pre_v >= 0) {
                if (pre_v != ce.val) {
                    dtg_fwd[usl][static_cast<std::size_t>(pre_v)].push_back(ce.val);
                    dtg_bwd[usl][static_cast<std::size_t>(ce.val)].push_back(pre_v);
                }
            } else {
                dtg_wild_to[usl][static_cast<std::size_t>(ce.val)] = 1;
            }
        }
    }

    std::vector<std::uint8_t> g_init_movable(n_gi, 0);
    int movable_rev_cnt = 0;
    std::vector<std::uint8_t> vis_fwd;
    std::vector<std::uint8_t> vis_bwd;
    std::vector<int> q;
    for (std::size_t i = 0; i < n_gi; ++i) {
        const int v = g_init[i].var;
        const int gval = g_init[i].val;
        const int D = fdr_.var_domain_size(v);
        vis_fwd.assign(static_cast<std::size_t>(D), 0);
        vis_bwd.assign(static_cast<std::size_t>(D), 0);

        q.clear();
        vis_fwd[static_cast<std::size_t>(gval)] = 1;
        q.push_back(gval);
        for (int d = 0; d < D; ++d) {
            if (dtg_wild_to[i][static_cast<std::size_t>(d)] && !vis_fwd[static_cast<std::size_t>(d)]) {
                vis_fwd[static_cast<std::size_t>(d)] = 1;
                q.push_back(d);
            }
        }
        for (std::size_t qi = 0; qi < q.size(); ++qi) {
            const int u = q[qi];
            for (int w : dtg_fwd[i][static_cast<std::size_t>(u)]) {
                if (!vis_fwd[static_cast<std::size_t>(w)]) {
                    vis_fwd[static_cast<std::size_t>(w)] = 1;
                    q.push_back(w);
                }
            }
        }
        const int n_fwd = static_cast<int>(q.size());

        q.clear();
        vis_bwd[static_cast<std::size_t>(gval)] = 1;
        q.push_back(gval);
        for (std::size_t qi = 0; qi < q.size(); ++qi) {
            const int u = q[qi];
            if (dtg_wild_to[i][static_cast<std::size_t>(u)]) {
                for (int w = 0; w < D; ++w) {
                    if (!vis_bwd[static_cast<std::size_t>(w)]) {
                        vis_bwd[static_cast<std::size_t>(w)] = 1;
                        q.push_back(w);
                    }
                }
            }
            for (int w : dtg_bwd[i][static_cast<std::size_t>(u)]) {
                if (!vis_bwd[static_cast<std::size_t>(w)]) {
                    vis_bwd[static_cast<std::size_t>(w)] = 1;
                    q.push_back(w);
                }
            }
        }

        for (int d = 0; d < D; ++d) {
            if (vis_fwd[static_cast<std::size_t>(d)] && !vis_bwd[static_cast<std::size_t>(d)]) {
                return; // Irreversible G_init_c variable -> do not trigger 2-stage relaxation.
            }
        }
        if (n_fwd >= 2) {
            g_init_movable[i] = 1;
            ++movable_rev_cnt;
        }
    }
    if (movable_rev_cnt < 4) return;

    // Build reverse center-op causal graph and verify at least one movable G_init_c variable
    // causally supports G_new_c (or its causal ancestors).
    std::vector<std::vector<int>> rev_cg(static_cast<std::size_t>(num_vars_));
    for (const auto& co : cops_) {
        for (const auto& ce : co.center_effs) {
            if (ce.var < 0 || ce.var >= num_vars_) continue;
            auto& adj = rev_cg[static_cast<std::size_t>(ce.var)];
            for (const auto& cp : co.center_pres) {
                if (cp.var >= 0 && cp.var < num_vars_ && cp.var != ce.var) {
                    adj.push_back(cp.var);
                }
            }
        }
    }
    for (auto& adj : rev_cg) {
        if (adj.size() > 1) {
            std::sort(adj.begin(), adj.end());
            adj.erase(std::unique(adj.begin(), adj.end()), adj.end());
        }
    }

    std::vector<std::uint8_t> cg_vis(static_cast<std::size_t>(num_vars_), 0);
    q.clear();
    for (const auto& gv : g_new) {
        if (!cg_vis[static_cast<std::size_t>(gv.var)]) {
            cg_vis[static_cast<std::size_t>(gv.var)] = 1;
            q.push_back(gv.var);
        }
    }
    bool supports_g_new = false;
    for (std::size_t qi = 0; qi < q.size(); ++qi) {
        const int w = q[qi];
        const int sl = g_init_slot[static_cast<std::size_t>(w)];
        if (sl >= 0 && g_init_movable[static_cast<std::size_t>(sl)]) {
            supports_g_new = true;
        }
        for (int u : rev_cg[static_cast<std::size_t>(w)]) {
            if (!cg_vis[static_cast<std::size_t>(u)]) {
                cg_vis[static_cast<std::size_t>(u)] = 1;
                q.push_back(u);
            }
        }
    }
    if (!supports_g_new) return;

    center_rev_cg_ = std::move(rev_cg);

    // Precompute exact DTG distances from every value to goal_val_[v] for all center goal vars
    // (used for domain-independent top-down convex DTG peeling in Stage 2).
    center_goal_dtg_dist_.assign(static_cast<std::size_t>(num_vars_), {});
    std::vector<std::vector<std::vector<int>>> all_g_bwd(static_cast<std::size_t>(num_vars_));
    std::vector<std::vector<std::uint8_t>> all_g_wild(static_cast<std::size_t>(num_vars_));
    for (const auto& gv : center_goal_vars_) {
        const std::size_t vi = static_cast<std::size_t>(gv.var);
        const int D = fdr_.var_domain_size(gv.var);
        if (D >= 2 && D <= 1024) {
            all_g_bwd[vi].resize(static_cast<std::size_t>(D));
            all_g_wild[vi].assign(static_cast<std::size_t>(D), 0);
        }
    }
    for (const auto& co : cops_) {
        if (co.has_unprecond_del) {
            const auto& raw_op = task_.operators[static_cast<std::size_t>(co.op_id)];
            for (int df : raw_op.del_effects) {
                if (df < 0 || df >= nb) continue;
                const int v = fdr_.fact_to_var(df);
                if (v < 0 || v >= num_vars_ || all_g_bwd[static_cast<std::size_t>(v)].empty()) continue;
                const int nv = none_val_[static_cast<std::size_t>(v)];
                const int dv = fdr_.fact_to_val(df);
                if (nv >= 0 && dv != nv) {
                    all_g_bwd[static_cast<std::size_t>(v)][static_cast<std::size_t>(nv)].push_back(dv);
                }
            }
        }
        for (const auto& ce : co.center_effs) {
            const std::size_t vi = static_cast<std::size_t>(ce.var);
            if (all_g_bwd[vi].empty()) continue;
            int pre_v = -1;
            for (const auto& cp : co.center_pres) {
                if (cp.var == ce.var) {
                    pre_v = cp.val;
                    break;
                }
            }
            if (pre_v >= 0) {
                if (pre_v != ce.val) {
                    all_g_bwd[vi][static_cast<std::size_t>(ce.val)].push_back(pre_v);
                }
            } else {
                all_g_wild[vi][static_cast<std::size_t>(ce.val)] = 1;
            }
        }
    }
    for (const auto& gv : center_goal_vars_) {
        const std::size_t vi = static_cast<std::size_t>(gv.var);
        if (all_g_bwd[vi].empty()) continue;
        const int D = static_cast<int>(all_g_bwd[vi].size());
        auto& dist = center_goal_dtg_dist_[vi];
        dist.assign(static_cast<std::size_t>(D), D);
        q.clear();
        dist[static_cast<std::size_t>(gv.val)] = 0;
        q.push_back(gv.val);
        for (std::size_t qi = 0; qi < q.size(); ++qi) {
            const int u = q[qi];
            const int nd = dist[static_cast<std::size_t>(u)] + 1;
            if (all_g_wild[vi][static_cast<std::size_t>(u)]) {
                for (int w = 0; w < D; ++w) {
                    if (dist[static_cast<std::size_t>(w)] > nd) {
                        dist[static_cast<std::size_t>(w)] = nd;
                        q.push_back(w);
                    }
                }
            }
            for (int w : all_g_bwd[vi][static_cast<std::size_t>(u)]) {
                if (dist[static_cast<std::size_t>(w)] > nd) {
                    dist[static_cast<std::size_t>(w)] = nd;
                    q.push_back(w);
                }
            }
        }
    }
    has_rev_pres_goals_ = true;
}

void DecoupledEngine::build_monotone_center_vars() {
    mono_center_vars_.clear();
    non_mono_center_mask_.assign(static_cast<std::size_t>(c_words_), ~0ULL);
    const std::size_t max_mono_cops = use_v24_decoupled_ ? 750000ULL : 150000ULL;
    if (center_vars_.empty() || cops_.empty() || cops_.size() > max_mono_cops) return;
    const bool pf_small_center = (num_pf_goals_ >= 2 && center_vars_.size() <= 4);
    const double mono_slice = pf_small_center ? 1.50 : 0.35;
    const double mono_dl =
        enable_v26_dec_ ? std::min(ctor_dl_, guard_.elapsed_sec() + mono_slice) : 1e18;
    auto mono_timed_out = [&]() noexcept -> bool {
        return decoupled_timed_out(enable_v26_dec_, guard_, mono_dl);
    };
    if (mono_timed_out()) return;

    const int nb = std::max(0, task_.num_base_facts);
    std::vector<std::uint8_t> ineligible(static_cast<std::size_t>(num_vars_), 0);
    for (int v : center_vars_) {
        const std::size_t vi = static_cast<std::size_t>(v);
        const int D = fdr_.var_domain_size(v);
        if (goal_val_[vi] >= 0 || D < 3 || D > kMaxMonoVarDomain) {
            ineligible[vi] = 1;
        }
    }
    for (int f : task_.goal_neg) {
        if (f >= 0 && f < nb) {
            const int v = fdr_.fact_to_var(f);
            if (v >= 0 && v < num_vars_) ineligible[static_cast<std::size_t>(v)] = 1;
        }
    }
    for (std::size_t ci = 0; ci < cops_.size(); ++ci) {
        if ((ci & 4095ULL) == 0ULL) {
            guard_.check_periodic();
            if (mono_timed_out()) return;
        }
        const auto& co = cops_[ci];
        for (int f : co.neg_center_facts) {
            if (f >= 0 && f < nb) {
                const int v = fdr_.fact_to_var(f);
                if (v >= 0 && v < num_vars_) ineligible[static_cast<std::size_t>(v)] = 1;
            }
        }
        if (co.has_unprecond_del) {
            const auto& raw_op = task_.operators[static_cast<std::size_t>(co.op_id)];
            for (int f : raw_op.del_effects) {
                if (f >= 0 && f < nb) {
                    const int v = fdr_.fact_to_var(f);
                    if (v >= 0 && v < num_vars_) ineligible[static_cast<std::size_t>(v)] = 1;
                }
            }
            for (const auto& cp : co.center_pres) ineligible[static_cast<std::size_t>(cp.var)] = 1;
            for (const auto& ce : co.center_effs) ineligible[static_cast<std::size_t>(ce.var)] = 1;
        }
        for (const auto& ce : co.center_effs) {
            if (ineligible[static_cast<std::size_t>(ce.var)]) continue;
            bool has_pre = false;
            for (const auto& cp : co.center_pres) {
                if (cp.var == ce.var) {
                    has_pre = true;
                    break;
                }
            }
            if (!has_pre) ineligible[static_cast<std::size_t>(ce.var)] = 1;
        }
    }
    // Build inverted index cvar -> leaf edges mentioning cvar in center_pres (so center vars
    // read by leaf edges can still be proved monotone when dominating values enable a superset
    // of identical-residual-signature leaf transitions!).
    struct LeafEdgeRef {
        int li = -1;
        int from_val = -1; // -1 for leaf_any_edges_
        int eidx = -1;
    };
    std::vector<std::vector<LeafEdgeRef>> cvar_to_leaf_edges(static_cast<std::size_t>(num_vars_));
    for (int li = 0; li < num_leaves_; ++li) {
        const std::size_t lidx = static_cast<std::size_t>(li);
        for (int from = 0; from < leaf_dom_[lidx]; ++from) {
            const auto& vec = leaf_edges_[lidx][static_cast<std::size_t>(from)];
            for (std::size_t ei = 0; ei < vec.size(); ++ei) {
                for (const auto& cp : vec[ei].center_pres) {
                    if (cp.var >= 0 && cp.var < num_vars_ && !ineligible[static_cast<std::size_t>(cp.var)]) {
                        cvar_to_leaf_edges[static_cast<std::size_t>(cp.var)].push_back(
                            LeafEdgeRef{li, from, static_cast<int>(ei)});
                    }
                }
            }
        }
        const auto& avec = leaf_any_edges_[lidx];
        for (std::size_t ei = 0; ei < avec.size(); ++ei) {
            for (const auto& cp : avec[ei].center_pres) {
                if (cp.var >= 0 && cp.var < num_vars_ && !ineligible[static_cast<std::size_t>(cp.var)]) {
                    cvar_to_leaf_edges[static_cast<std::size_t>(cp.var)].push_back(
                        LeafEdgeRef{li, -1, static_cast<int>(ei)});
                }
            }
        }
    }

    struct LeafResSig {
        int li = -1;
        int from_val = -1;
        int to_val = -1;
        std::vector<VarVal> cpre;
        bool operator==(const LeafResSig& o) const noexcept {
            if (li != o.li || from_val != o.from_val || to_val != o.to_val ||
                cpre.size() != o.cpre.size()) {
                return false;
            }
            for (std::size_t i = 0; i < cpre.size(); ++i) {
                if (cpre[i].var != o.cpre[i].var || cpre[i].val != o.cpre[i].val) return false;
            }
            return true;
        }
    };
    struct LeafResSigHash {
        std::size_t operator()(const LeafResSig& s) const noexcept {
            std::uint64_t h = 0x9e3779b97f4a7c15ULL;
            auto mix = [&](std::uint64_t x) {
                x += 0x9e3779b97f4a7c15ULL;
                x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
                h ^= x ^ (x >> 31);
                h = (h << 13) | (h >> 51);
            };
            mix(static_cast<std::uint32_t>(s.li));
            mix(static_cast<std::uint32_t>(s.from_val));
            mix(static_cast<std::uint32_t>(s.to_val));
            for (const auto& x : s.cpre) {
                mix((static_cast<std::uint64_t>(x.var) << 32) | static_cast<std::uint32_t>(x.val));
            }
            return static_cast<std::size_t>(h);
        }
    };

    struct ResSig {
        std::vector<VarVal> cpre;
        std::vector<VarVal> lpre;
        std::vector<VarVal> ceff;
        std::vector<VarVal> leff;
        std::vector<MultiLeafTouch> ml;
        std::vector<int> neg;

        bool operator==(const ResSig& o) const noexcept {
            if (cpre.size() != o.cpre.size() || lpre.size() != o.lpre.size() ||
                ceff.size() != o.ceff.size() || leff.size() != o.leff.size() ||
                ml.size() != o.ml.size() || neg != o.neg) {
                return false;
            }
            for (std::size_t i = 0; i < cpre.size(); ++i)
                if (cpre[i].var != o.cpre[i].var || cpre[i].val != o.cpre[i].val) return false;
            for (std::size_t i = 0; i < lpre.size(); ++i)
                if (lpre[i].var != o.lpre[i].var || lpre[i].val != o.lpre[i].val) return false;
            for (std::size_t i = 0; i < ceff.size(); ++i)
                if (ceff[i].var != o.ceff[i].var || ceff[i].val != o.ceff[i].val) return false;
            for (std::size_t i = 0; i < leff.size(); ++i)
                if (leff[i].var != o.leff[i].var || leff[i].val != o.leff[i].val) return false;
            for (std::size_t i = 0; i < ml.size(); ++i) {
                if (ml[i].leaf != o.ml[i].leaf || ml[i].has_pre != o.ml[i].has_pre ||
                    ml[i].has_eff != o.ml[i].has_eff ||
                    ml[i].full_overwrite_dst != o.ml[i].full_overwrite_dst ||
                    ml[i].pre_mask != o.ml[i].pre_mask || ml[i].eff_map != o.ml[i].eff_map) {
                    return false;
                }
            }
            return true;
        }
    };
    struct ResSigHash {
        std::size_t operator()(const ResSig& s) const noexcept {
            std::uint64_t h = 0x9e3779b97f4a7c15ULL;
            auto mix = [&](std::uint64_t x) {
                x += 0x9e3779b97f4a7c15ULL;
                x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
                h ^= x ^ (x >> 31);
                h = (h << 13) | (h >> 51);
            };
            for (const auto& x : s.cpre) mix((static_cast<std::uint64_t>(x.var) << 32) | static_cast<std::uint32_t>(x.val));
            mix(1);
            for (const auto& x : s.lpre) mix((static_cast<std::uint64_t>(x.var) << 32) | static_cast<std::uint32_t>(x.val));
            mix(2);
            for (const auto& x : s.ceff) mix((static_cast<std::uint64_t>(x.var) << 32) | static_cast<std::uint32_t>(x.val));
            mix(3);
            for (const auto& x : s.leff) mix((static_cast<std::uint64_t>(x.var) << 32) | static_cast<std::uint32_t>(x.val));
            mix(4);
            for (const auto& m : s.ml) {
                mix(static_cast<std::uint32_t>(m.leaf));
                mix((m.has_pre ? 1ULL : 0ULL) | (m.has_eff ? 2ULL : 0ULL) |
                    (static_cast<std::uint64_t>(static_cast<std::uint32_t>(m.full_overwrite_dst)) << 8));
                for (std::uint64_t w : m.pre_mask) mix(w);
                for (std::int16_t d : m.eff_map) mix(static_cast<std::uint16_t>(d));
            }
            mix(5);
            for (int x : s.neg) mix(static_cast<std::uint32_t>(x));
            return static_cast<std::size_t>(h);
        }
    };

    auto vv_less = [](const VarVal& a, const VarVal& b) noexcept {
        return (a.var != b.var) ? (a.var < b.var) : (a.val < b.val);
    };

    struct Hash128 {
        std::uint64_t h1 = 0ULL;
        std::uint64_t h2 = 0ULL;
        bool operator<(const Hash128& o) const noexcept {
            return (h1 != o.h1) ? (h1 < o.h1) : (h2 < o.h2);
        }
        bool operator==(const Hash128& o) const noexcept {
            return h1 == o.h1 && h2 == o.h2;
        }
    };
    auto mix128 = [](Hash128& h, std::uint64_t x) noexcept {
        std::uint64_t a = x + 0x9e3779b97f4a7c15ULL;
        a = (a ^ (a >> 30)) * 0xbf58476d1ce4e5b9ULL;
        a ^= (a >> 31);
        h.h1 ^= a + 0x9e3779b97f4a7c15ULL + (h.h1 << 6) + (h.h1 >> 2);

        std::uint64_t b = (x ^ 0x517cc1b727220a95ULL) + 0x94d049bb133111ebULL;
        b = (b ^ (b >> 27)) * 0x94d049bb133111ebULL;
        b ^= (b >> 31);
        h.h2 ^= b + 0x517cc1b727220a95ULL + (h.h2 << 13) + (h.h2 >> 7);
    };
    auto vv_eq_skip_v = [](const std::vector<VarVal>& va, const std::vector<VarVal>& vb,
                           int skip_v) noexcept -> bool {
        std::size_t ia = 0;
        std::size_t ib = 0;
        const std::size_t na = va.size();
        const std::size_t nb = vb.size();
        while (true) {
            while (ia < na && va[ia].var == skip_v) ++ia;
            while (ib < nb && vb[ib].var == skip_v) ++ib;
            if (ia == na || ib == nb) return ia == na && ib == nb;
            if (va[ia].var != vb[ib].var || va[ia].val != vb[ib].val) return false;
            ++ia;
            ++ib;
        }
    };
    auto vv_eq = [](const std::vector<VarVal>& va, const std::vector<VarVal>& vb) noexcept -> bool {
        if (va.size() != vb.size()) return false;
        for (std::size_t i = 0; i < va.size(); ++i) {
            if (va[i].var != vb[i].var || va[i].val != vb[i].val) return false;
        }
        return true;
    };
    auto hash_cop_skip_v = [&](const CenterOpInfo& co, int skip_v) noexcept -> Hash128 {
        Hash128 h{0x9e3779b97f4a7c15ULL, 0x517cc1b727220a95ULL};
        std::uint64_t cnt = 0;
        for (const auto& x : co.center_pres) {
            if (x.var == skip_v) continue;
            mix128(h, (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x.var)) << 32) |
                          static_cast<std::uint32_t>(x.val));
            ++cnt;
        }
        mix128(h, (cnt << 4) | 1ULL);
        for (const auto& x : co.leaf_pres) {
            mix128(h, (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x.var)) << 32) |
                          static_cast<std::uint32_t>(x.val));
        }
        mix128(h, (static_cast<std::uint64_t>(co.leaf_pres.size()) << 4) | 2ULL);
        cnt = 0;
        for (const auto& x : co.center_effs) {
            if (x.var == skip_v) continue;
            mix128(h, (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x.var)) << 32) |
                          static_cast<std::uint32_t>(x.val));
            ++cnt;
        }
        mix128(h, (cnt << 4) | 3ULL);
        for (const auto& x : co.leaf_effs) {
            mix128(h, (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x.var)) << 32) |
                          static_cast<std::uint32_t>(x.val));
        }
        mix128(h, (static_cast<std::uint64_t>(co.leaf_effs.size()) << 4) | 4ULL);
        for (const auto& m : co.multi_leaf_touches) {
            mix128(h, static_cast<std::uint32_t>(m.leaf));
            mix128(h, (m.has_pre ? 1ULL : 0ULL) | (m.has_eff ? 2ULL : 0ULL) |
                          (static_cast<std::uint64_t>(static_cast<std::uint32_t>(m.full_overwrite_dst)) << 8));
            for (std::uint64_t w : m.pre_mask) mix128(h, w);
            mix128(h, static_cast<std::uint64_t>(m.eff_map.size()));
            for (std::int16_t d : m.eff_map) mix128(h, static_cast<std::uint16_t>(d));
        }
        mix128(h, (static_cast<std::uint64_t>(co.multi_leaf_touches.size()) << 4) | 5ULL);
        for (int x : co.neg_center_facts) mix128(h, static_cast<std::uint32_t>(x));
        mix128(h, (static_cast<std::uint64_t>(co.neg_center_facts.size()) << 4) | 6ULL);
        return h;
    };
    auto eq_cop_skip_v = [&](const CenterOpInfo& a, const CenterOpInfo& b, int skip_v) noexcept -> bool {
        if (!vv_eq(a.leaf_pres, b.leaf_pres) || !vv_eq(a.leaf_effs, b.leaf_effs) ||
            a.multi_leaf_touches.size() != b.multi_leaf_touches.size() ||
            a.neg_center_facts != b.neg_center_facts) {
            return false;
        }
        if (!vv_eq_skip_v(a.center_pres, b.center_pres, skip_v) ||
            !vv_eq_skip_v(a.center_effs, b.center_effs, skip_v)) {
            return false;
        }
        for (std::size_t i = 0; i < a.multi_leaf_touches.size(); ++i) {
            const auto& ma = a.multi_leaf_touches[i];
            const auto& mb = b.multi_leaf_touches[i];
            if (ma.leaf != mb.leaf || ma.has_pre != mb.has_pre || ma.has_eff != mb.has_eff ||
                ma.full_overwrite_dst != mb.full_overwrite_dst ||
                ma.pre_mask != mb.pre_mask || ma.eff_map != mb.eff_map) {
                return false;
            }
        }
        return true;
    };

    // v0.27: Canonicalize VarVal order once upfront so in-place hashing & comparison are zero-alloc.
    if (enable_v27_dec_) {
        auto ensure_sorted = [&](std::vector<VarVal>& vec) {
            if (vec.size() > 1ULL && !std::is_sorted(vec.begin(), vec.end(), vv_less)) {
                std::sort(vec.begin(), vec.end(), vv_less);
            }
        };
        for (std::size_t ci = 0; ci < cops_.size(); ++ci) {
            if ((ci & 4095ULL) == 0ULL) {
                guard_.check_periodic();
                if (mono_timed_out()) return;
            }
            auto& co = cops_[ci];
            ensure_sorted(co.center_pres);
            ensure_sorted(co.leaf_pres);
            ensure_sorted(co.center_effs);
            ensure_sorted(co.leaf_effs);
        }
        for (int li = 0; li < num_leaves_; ++li) {
            const std::size_t lidx = static_cast<std::size_t>(li);
            for (int from = 0; from < leaf_dom_[lidx]; ++from) {
                for (auto& e : leaf_edges_[lidx][static_cast<std::size_t>(from)]) {
                    ensure_sorted(e.center_pres);
                }
            }
            for (auto& e : leaf_any_edges_[lidx]) {
                ensure_sorted(e.center_pres);
            }
        }
    }

    struct LeafHashed {
        Hash128 h;
        int li_idx = -1;
        int pre_v = -1;
        bool operator<(const LeafHashed& o) const noexcept {
            return (h == o.h) ? (li_idx < o.li_idx) : (h < o.h);
        }
    };
    std::vector<std::pair<Hash128, int>> cop_hashed;
    std::vector<std::pair<int, int>> cop_bucket_reps;
    std::vector<LeafHashed> leaf_hashed;
    std::vector<std::pair<int, int>> leaf_bucket_reps;

    // Build inverted index cvar -> cops mentioning cvar in center_pres (avoids O(|cvars| * |cops|))
    std::vector<std::vector<int>> cvar_to_cops(static_cast<std::size_t>(num_vars_));
    for (std::size_t ci = 0; ci < cops_.size(); ++ci) {
        if ((ci & 4095ULL) == 0ULL) {
            guard_.check_periodic();
            if (mono_timed_out()) return;
        }
        for (const auto& cp : cops_[ci].center_pres) {
            if (cp.var >= 0 && cp.var < num_vars_ && !ineligible[static_cast<std::size_t>(cp.var)]) {
                cvar_to_cops[static_cast<std::size_t>(cp.var)].push_back(static_cast<int>(ci));
            }
        }
    }

    const std::size_t mono_cvar_cop_cap = pf_small_center ? 750000ULL : 50000ULL;
    const std::size_t mono_sig_cap = pf_small_center ? 65536ULL : 8192ULL;
    const std::size_t mono_dsig_cap = pf_small_center ? 135000000ULL : 4000000ULL;
    const std::size_t mono_dbtr_cap = pf_small_center ? 240000000ULL : 4000000ULL;

    for (int v : center_vars_) {
        guard_.check_periodic();
        if (mono_timed_out()) break;
        const std::size_t vi = static_cast<std::size_t>(v);
        if (ineligible[vi] || cvar_to_cops[vi].empty()) continue;
        if (enable_v26_dec_ && cvar_to_cops[vi].size() > mono_cvar_cop_cap) continue;
        const int D = fdr_.var_domain_size(v);

        std::vector<std::vector<int>> adj(static_cast<std::size_t>(D));
        std::vector<int> indeg(static_cast<std::size_t>(D), 0);
        struct OpTrans {
            int from = -1;
            int to = -1;
            int ci = -1;
        };
        std::vector<OpTrans> trans;
        trans.reserve(cvar_to_cops[vi].size());
        int n_edges = 0;

        bool trans_timed_out = false;
        const auto& vcops = cvar_to_cops[vi];
        for (std::size_t idx = 0; idx < vcops.size(); ++idx) {
            if ((idx & 4095ULL) == 0ULL) {
                guard_.check_periodic();
                if (mono_timed_out()) {
                    trans_timed_out = true;
                    break;
                }
            }
            const int ci = vcops[idx];
            const auto& co = cops_[static_cast<std::size_t>(ci)];
            int pre_v = -1;
            int eff_v = -1;
            for (const auto& cp : co.center_pres) if (cp.var == v) { pre_v = cp.val; break; }
            for (const auto& ce : co.center_effs) if (ce.var == v) { eff_v = ce.val; break; }
            if (pre_v < 0) continue;
            const int to_v = (eff_v >= 0) ? eff_v : pre_v;
            trans.push_back(OpTrans{pre_v, to_v, ci});
            if (to_v != pre_v) {
                adj[static_cast<std::size_t>(pre_v)].push_back(to_v);
                ++n_edges;
            }
        }
        if (trans_timed_out) break;
        if (n_edges == 0) continue;

        for (int u = 0; u < D; ++u) {
            auto& vec = adj[static_cast<std::size_t>(u)];
            std::sort(vec.begin(), vec.end());
            vec.erase(std::unique(vec.begin(), vec.end()), vec.end());
            for (int w : vec) ++indeg[static_cast<std::size_t>(w)];
        }
        std::vector<int> q;
        for (int u = 0; u < D; ++u) if (indeg[static_cast<std::size_t>(u)] == 0) q.push_back(u);
        for (std::size_t qi = 0; qi < q.size(); ++qi) {
            for (int w : adj[static_cast<std::size_t>(q[qi])]) {
                if (--indeg[static_cast<std::size_t>(w)] == 0) q.push_back(w);
            }
        }
        if (static_cast<int>(q.size()) != D) continue;

        if (enable_v26_dec_ && trans.size() > mono_cvar_cop_cap) continue;
        std::vector<std::vector<std::pair<int, int>>> val_trans(static_cast<std::size_t>(D));
        int n_sigs = 0;
        bool skip_v = false;
        if (enable_v27_dec_) {
            cop_hashed.clear();
            cop_hashed.reserve(trans.size());
            for (std::size_t ti = 0; ti < trans.size(); ++ti) {
                if ((ti & 4095ULL) == 0ULL) {
                    guard_.check_periodic();
                    if (mono_timed_out()) {
                        skip_v = true;
                        break;
                    }
                }
                const int ci = trans[ti].ci;
                cop_hashed.emplace_back(hash_cop_skip_v(cops_[static_cast<std::size_t>(ci)], v),
                                        static_cast<int>(ti));
            }
            if (!skip_v) {
                std::sort(cop_hashed.begin(), cop_hashed.end(),
                          [](const auto& a, const auto& b) noexcept {
                              if (!(a.first == b.first)) return a.first < b.first;
                              return a.second < b.second;
                          });
                std::size_t idx = 0;
                const std::size_t nh = cop_hashed.size();
                while (idx < nh && !skip_v) {
                    if ((idx & 4095ULL) == 0ULL) {
                        guard_.check_periodic();
                        if (mono_timed_out()) {
                            skip_v = true;
                            break;
                        }
                    }
                    const Hash128 cur_h = cop_hashed[idx].first;
                    std::size_t end = idx + 1ULL;
                    while (end < nh && cop_hashed[end].first == cur_h) ++end;

                    cop_bucket_reps.clear();
                    for (std::size_t k = idx; k < end; ++k) {
                        const auto& tr = trans[static_cast<std::size_t>(cop_hashed[k].second)];
                        const auto& co = cops_[static_cast<std::size_t>(tr.ci)];
                        int sig_id = -1;
                        for (const auto& [rep_ci, rep_sid] : cop_bucket_reps) {
                            if (eq_cop_skip_v(co, cops_[static_cast<std::size_t>(rep_ci)], v)) {
                                sig_id = rep_sid;
                                break;
                            }
                        }
                        if (sig_id < 0) {
                            sig_id = n_sigs++;
                            cop_bucket_reps.emplace_back(tr.ci, sig_id);
                            if (enable_v26_dec_ &&
                                (static_cast<std::size_t>(n_sigs) > mono_sig_cap ||
                                 static_cast<std::size_t>(D) * static_cast<std::size_t>(n_sigs) >
                                     mono_dsig_cap)) {
                                skip_v = true;
                                break;
                            }
                        }
                        val_trans[static_cast<std::size_t>(tr.from)].emplace_back(sig_id, tr.to);
                    }
                    idx = end;
                }
            }
        } else {
            std::unordered_map<ResSig, int, ResSigHash> sig_map;
            ResSig sig;
            for (std::size_t ti = 0; ti < trans.size(); ++ti) {
                if ((ti & 4095ULL) == 0ULL) {
                    guard_.check_periodic();
                    if (mono_timed_out()) {
                        skip_v = true;
                        break;
                    }
                }
                const auto& tr = trans[ti];
                const auto& co = cops_[static_cast<std::size_t>(tr.ci)];
                sig.cpre.clear();
                for (const auto& x : co.center_pres) if (x.var != v) sig.cpre.push_back(x);
                sig.lpre.assign(co.leaf_pres.begin(), co.leaf_pres.end());
                sig.ceff.clear();
                for (const auto& x : co.center_effs) if (x.var != v) sig.ceff.push_back(x);
                sig.leff.assign(co.leaf_effs.begin(), co.leaf_effs.end());
                sig.ml.assign(co.multi_leaf_touches.begin(), co.multi_leaf_touches.end());
                sig.neg.assign(co.neg_center_facts.begin(), co.neg_center_facts.end());
                if (sig.cpre.size() > 1) std::sort(sig.cpre.begin(), sig.cpre.end(), vv_less);
                if (sig.lpre.size() > 1) std::sort(sig.lpre.begin(), sig.lpre.end(), vv_less);
                if (sig.ceff.size() > 1) std::sort(sig.ceff.begin(), sig.ceff.end(), vv_less);
                if (sig.leff.size() > 1) std::sort(sig.leff.begin(), sig.leff.end(), vv_less);
                int sig_id = -1;
                auto it = sig_map.find(sig);
                if (it == sig_map.end()) {
                    sig_id = static_cast<int>(sig_map.size());
                    sig_map.emplace(sig, sig_id);
                    if (enable_v26_dec_ &&
                        (sig_map.size() > mono_sig_cap ||
                         static_cast<std::size_t>(D) * sig_map.size() > mono_dsig_cap)) {
                        skip_v = true;
                        break;
                    }
                } else {
                    sig_id = it->second;
                }
                val_trans[static_cast<std::size_t>(tr.from)].emplace_back(sig_id, tr.to);
            }
            n_sigs = static_cast<int>(sig_map.size());
        }
        if (skip_v) continue;
        std::size_t total_btr = 0;
        bool sort_timed_out = false;
        for (int u = 0; u < D; ++u) {
            if ((u & 31) == 0) {
                guard_.check_periodic();
                if (mono_timed_out()) {
                    sort_timed_out = true;
                    break;
                }
            }
            auto& vt = val_trans[static_cast<std::size_t>(u)];
            std::sort(vt.begin(), vt.end());
            vt.erase(std::unique(vt.begin(), vt.end()), vt.end());
            total_btr += vt.size();
        }
        if (sort_timed_out) break;
        if (enable_v26_dec_ && static_cast<std::size_t>(D) * total_btr > mono_dbtr_cap) {
            continue;
        }

        const int nwords = (D + 63) / 64;
        std::vector<std::uint64_t> dom_bits(static_cast<std::size_t>(D) * static_cast<std::size_t>(nwords), 0ULL);
        for (int a = 0; a < D; ++a) {
            const std::size_t row = static_cast<std::size_t>(a) * static_cast<std::size_t>(nwords);
            for (int w = 0; w < nwords; ++w) dom_bits[row + static_cast<std::size_t>(w)] = ~0ULL;
            if ((D & 63) != 0) {
                dom_bits[row + static_cast<std::size_t>(nwords - 1)] = (1ULL << (D & 63)) - 1ULL;
            }
        }
        auto get_dom = [&](int a, int b) noexcept -> bool {
            return ((dom_bits[static_cast<std::size_t>(a) * static_cast<std::size_t>(nwords) +
                              static_cast<std::size_t>(b >> 6)] >> (b & 63)) & 1ULL) != 0ULL;
        };
        auto clear_dom = [&](int a, int b) noexcept {
            dom_bits[static_cast<std::size_t>(a) * static_cast<std::size_t>(nwords) +
                     static_cast<std::size_t>(b >> 6)] &= ~(1ULL << (b & 63));
        };

        std::vector<std::uint64_t> sig_holders(
            static_cast<std::size_t>(n_sigs) * static_cast<std::size_t>(nwords), 0ULL);
        for (int a = 0; a < D; ++a) {
            const std::size_t aw = static_cast<std::size_t>(a >> 6);
            const std::uint64_t abit = 1ULL << (a & 63);
            for (const auto& [asig, ato] : val_trans[static_cast<std::size_t>(a)]) {
                (void)ato;
                sig_holders[static_cast<std::size_t>(asig) * static_cast<std::size_t>(nwords) + aw] |=
                    abit;
            }
        }
        std::vector<std::uint64_t> row_mask(static_cast<std::size_t>(nwords), 0ULL);
        std::uint64_t base_ticks = 0;
        bool base_timed_out = false;
        for (int b = 0; b < D && !base_timed_out; ++b) {
            const auto& btr = val_trans[static_cast<std::size_t>(b)];
            if (btr.empty()) continue;
            for (int w = 0; w < nwords; ++w) row_mask[static_cast<std::size_t>(w)] = ~0ULL;
            if ((D & 63) != 0) row_mask[static_cast<std::size_t>(nwords - 1)] = (1ULL << (D & 63)) - 1ULL;
            int prev_sig = -1;
            for (const auto& [bsig, bto] : btr) {
                (void)bto;
                if ((++base_ticks & 4095ULL) == 0ULL) {
                    guard_.check_periodic();
                    if (mono_timed_out()) {
                        base_timed_out = true;
                        break;
                    }
                }
                if (bsig == prev_sig) continue;
                prev_sig = bsig;
                const std::uint64_t* sh =
                    sig_holders.data() +
                    static_cast<std::size_t>(bsig) * static_cast<std::size_t>(nwords);
                for (int w = 0; w < nwords; ++w) {
                    row_mask[static_cast<std::size_t>(w)] &= sh[w];
                }
            }
            if (base_timed_out) break;
            for (int a = 0; a < D; ++a) {
                if (a != b && !((row_mask[static_cast<std::size_t>(a >> 6)] >> (a & 63)) & 1ULL)) {
                    clear_dom(a, b);
                }
            }
        }
        if (base_timed_out) break;

        // Exact leaf-edge monotonicity base constraint: if any leaf edge requires (v, b),
        // value a can only dominate b if (v, a) enables an edge on the same (li, from, to)
        // with identical residual center preconditions (cpre \ {v}).
        if (!cvar_to_leaf_edges[vi].empty()) {
            std::vector<std::vector<int>> val_lsigs(static_cast<std::size_t>(D));
            int n_lsigs = 0;
            bool lsig_timed_out = false;
            const auto& vledges = cvar_to_leaf_edges[vi];
            auto get_leaf_edge = [&](const LeafEdgeRef& ref) -> const LeafEdge& {
                return (ref.from_val >= 0)
                           ? leaf_edges_[static_cast<std::size_t>(ref.li)]
                                        [static_cast<std::size_t>(ref.from_val)]
                                        [static_cast<std::size_t>(ref.eidx)]
                           : leaf_any_edges_[static_cast<std::size_t>(ref.li)]
                                            [static_cast<std::size_t>(ref.eidx)];
            };
            if (enable_v27_dec_) {
                leaf_hashed.clear();
                leaf_hashed.reserve(vledges.size());
                for (std::size_t li_idx = 0; li_idx < vledges.size(); ++li_idx) {
                    if ((li_idx & 4095ULL) == 0ULL) {
                        guard_.check_periodic();
                        if (mono_timed_out()) {
                            lsig_timed_out = true;
                            break;
                        }
                    }
                    const auto& ref = vledges[li_idx];
                    const LeafEdge& e = get_leaf_edge(ref);
                    int pre_v = -1;
                    Hash128 h{0x9e3779b97f4a7c15ULL, 0x517cc1b727220a95ULL};
                    mix128(h, static_cast<std::uint32_t>(ref.li));
                    mix128(h, static_cast<std::uint32_t>(ref.from_val));
                    mix128(h, static_cast<std::uint32_t>(e.to_val));
                    std::uint64_t cnt = 0;
                    for (const auto& cp : e.center_pres) {
                        if (cp.var == v) {
                            pre_v = cp.val;
                        } else {
                            mix128(h, (static_cast<std::uint64_t>(
                                           static_cast<std::uint32_t>(cp.var))
                                       << 32) |
                                          static_cast<std::uint32_t>(cp.val));
                            ++cnt;
                        }
                    }
                    if (pre_v < 0 || pre_v >= D) continue;
                    mix128(h, cnt);
                    leaf_hashed.push_back(LeafHashed{h, static_cast<int>(li_idx), pre_v});
                }
                if (!lsig_timed_out) {
                    std::sort(leaf_hashed.begin(), leaf_hashed.end());
                    std::size_t idx = 0;
                    const std::size_t nh = leaf_hashed.size();
                    while (idx < nh) {
                        if ((idx & 4095ULL) == 0ULL) {
                            guard_.check_periodic();
                            if (mono_timed_out()) {
                                lsig_timed_out = true;
                                break;
                            }
                        }
                        const Hash128 cur_h = leaf_hashed[idx].h;
                        std::size_t end = idx + 1ULL;
                        while (end < nh && leaf_hashed[end].h == cur_h) ++end;
                        leaf_bucket_reps.clear();
                        for (std::size_t k = idx; k < end; ++k) {
                            const int li_idx = leaf_hashed[k].li_idx;
                            const auto& ref = vledges[static_cast<std::size_t>(li_idx)];
                            const LeafEdge& e = get_leaf_edge(ref);
                            int lid = -1;
                            for (const auto& [rep_idx, rep_lid] : leaf_bucket_reps) {
                                const auto& rref = vledges[static_cast<std::size_t>(rep_idx)];
                                if (ref.li != rref.li || ref.from_val != rref.from_val) continue;
                                const LeafEdge& re = get_leaf_edge(rref);
                                if (e.to_val != re.to_val) continue;
                                if (vv_eq_skip_v(e.center_pres, re.center_pres, v)) {
                                    lid = rep_lid;
                                    break;
                                }
                            }
                            if (lid < 0) {
                                lid = n_lsigs++;
                                leaf_bucket_reps.emplace_back(li_idx, lid);
                            }
                            val_lsigs[static_cast<std::size_t>(leaf_hashed[k].pre_v)].push_back(lid);
                        }
                        idx = end;
                    }
                }
            } else {
                std::unordered_map<LeafResSig, int, LeafResSigHash> lsig_map;
                LeafResSig lsig;
                for (std::size_t li_idx = 0; li_idx < vledges.size(); ++li_idx) {
                    if ((li_idx & 4095ULL) == 0ULL) {
                        guard_.check_periodic();
                        if (mono_timed_out()) {
                            lsig_timed_out = true;
                            break;
                        }
                    }
                    const auto& ref = vledges[li_idx];
                    const LeafEdge& e = get_leaf_edge(ref);
                    int pre_v = -1;
                    lsig.li = ref.li;
                    lsig.from_val = ref.from_val;
                    lsig.to_val = e.to_val;
                    lsig.cpre.clear();
                    for (const auto& cp : e.center_pres) {
                        if (cp.var == v) pre_v = cp.val;
                        else lsig.cpre.push_back(cp);
                    }
                    if (pre_v < 0 || pre_v >= D) continue;
                    if (lsig.cpre.size() > 1) {
                        std::sort(lsig.cpre.begin(), lsig.cpre.end(), vv_less);
                    }
                    int lid = -1;
                    auto lit = lsig_map.find(lsig);
                    if (lit == lsig_map.end()) {
                        lid = static_cast<int>(lsig_map.size());
                        lsig_map.emplace(lsig, lid);
                    } else {
                        lid = lit->second;
                    }
                    val_lsigs[static_cast<std::size_t>(pre_v)].push_back(lid);
                }
                n_lsigs = static_cast<int>(lsig_map.size());
            }
            if (lsig_timed_out) break;
            std::vector<std::uint64_t> lsig_holders(
                static_cast<std::size_t>(n_lsigs) * static_cast<std::size_t>(nwords), 0ULL);
            for (int a = 0; a < D; ++a) {
                auto& vl = val_lsigs[static_cast<std::size_t>(a)];
                if (vl.empty()) continue;
                if (vl.size() > 1) {
                    std::sort(vl.begin(), vl.end());
                    vl.erase(std::unique(vl.begin(), vl.end()), vl.end());
                }
                const std::size_t aw = static_cast<std::size_t>(a >> 6);
                const std::uint64_t abit = 1ULL << (a & 63);
                for (int lid : vl) {
                    lsig_holders[static_cast<std::size_t>(lid) * static_cast<std::size_t>(nwords) +
                                 aw] |= abit;
                }
            }
            for (int b = 0; b < D; ++b) {
                const auto& vl = val_lsigs[static_cast<std::size_t>(b)];
                if (vl.empty()) continue;
                for (int w = 0; w < nwords; ++w) row_mask[static_cast<std::size_t>(w)] = ~0ULL;
                if ((D & 63) != 0) row_mask[static_cast<std::size_t>(nwords - 1)] = (1ULL << (D & 63)) - 1ULL;
                for (int lid : vl) {
                    const std::uint64_t* lh =
                        lsig_holders.data() +
                        static_cast<std::size_t>(lid) * static_cast<std::size_t>(nwords);
                    for (int w = 0; w < nwords; ++w) {
                        row_mask[static_cast<std::size_t>(w)] &= lh[w];
                    }
                }
                for (int a = 0; a < D; ++a) {
                    if (a != b && !((row_mask[static_cast<std::size_t>(a >> 6)] >> (a & 63)) & 1ULL)) {
                        clear_dom(a, b);
                    }
                }
            }
        }

        bool converged = false;
        bool timed_out_v = false;
        std::uint64_t dom_ticks = 0;
        for (int iter = 0; iter < 16 && !timed_out_v; ++iter) {
            guard_.check_periodic();
            if (mono_timed_out()) {
                timed_out_v = true;
                break;
            }
            bool changed = false;
            for (int qi = D - 1; qi >= 0 && !timed_out_v; --qi) {
                const int b = q[static_cast<std::size_t>(qi)];
                const auto& btr = val_trans[static_cast<std::size_t>(b)];
                if (btr.empty()) continue;
                for (int a = 0; a < D; ++a) {
                    if ((++dom_ticks & 4095ULL) == 0ULL) {
                        guard_.check_periodic();
                        if (mono_timed_out()) {
                            timed_out_v = true;
                            break;
                        }
                    }
                    if (a == b || !get_dom(a, b)) continue;
                    const auto& atr = val_trans[static_cast<std::size_t>(a)];
                    bool ok = true;
                    std::size_t ai = 0;
                    for (const auto& [bsig, bto] : btr) {
                        if ((++dom_ticks & 4095ULL) == 0ULL) {
                            guard_.check_periodic();
                            if (mono_timed_out()) {
                                timed_out_v = true;
                                break;
                            }
                        }
                        while (ai < atr.size() && atr[ai].first < bsig) ++ai;
                        bool matched = false;
                        for (std::size_t aj = ai; aj < atr.size() && atr[aj].first == bsig; ++aj) {
                            if (get_dom(atr[aj].second, bto)) {
                                matched = true;
                                break;
                            }
                        }
                        if (!matched) {
                            ok = false;
                            break;
                        }
                    }
                    if (timed_out_v) break;
                    if (!ok) {
                        clear_dom(a, b);
                        changed = true;
                    }
                }
            }
            if (!timed_out_v && !changed) {
                converged = true;
                break;
            }
        }
        if (timed_out_v || !converged) continue;

        bool any_pair = false;
        for (int a = 0; a < D && !any_pair; ++a) {
            for (int w = 0; w < nwords; ++w) {
                std::uint64_t bits = dom_bits[static_cast<std::size_t>(a) * static_cast<std::size_t>(nwords) +
                                              static_cast<std::size_t>(w)];
                if ((a >> 6) == w) bits &= ~(1ULL << (a & 63));
                if (bits != 0ULL) {
                    any_pair = true;
                    break;
                }
            }
        }
        if (!any_pair) continue;

        mono_center_vars_.push_back(MonoCenterVar{v, D, nwords, std::move(dom_bits)});
        const int wi = cvar_widx_[vi];
        const std::uint8_t sh = cvar_shift_[vi];
        const std::uint64_t m = cvar_mask_[vi];
        non_mono_center_mask_[static_cast<std::size_t>(wi)] &= ~(m << sh);
    }
}

void DecoupledEngine::build_center_sg() {
    csg_nodes_.clear();
    if (cops_.empty()) return;
    std::vector<int> all(cops_.size());
    for (std::size_t i = 0; i < cops_.size(); ++i) all[i] = static_cast<int>(i);
    std::vector<std::uint8_t> used(static_cast<std::size_t>(num_vars_), 0);
    build_center_sg_rec(all, used);
}

int DecoupledEngine::build_center_sg_rec(const std::vector<int>& idxs,
                                         std::vector<std::uint8_t>& used) {
    if (idxs.size() > 1024) guard_.check_periodic();
    const int nid = static_cast<int>(csg_nodes_.size());
    csg_nodes_.emplace_back();
    if (decoupled_timed_out(enable_v26_dec_, guard_, ctor_dl_)) {
        return nid;
    }
    if (idxs.size() <= 8) {
        csg_nodes_[static_cast<std::size_t>(nid)].op_indices = idxs;
        return nid;
    }
    std::unordered_map<int, int> cnt;
    for (int ci : idxs) {
        for (const auto& vv : cops_[static_cast<std::size_t>(ci)].center_pres) {
            if (!used[static_cast<std::size_t>(vv.var)]) ++cnt[vv.var];
        }
    }
    // Break count ties deterministically on variable ID v
    int best_v = -1;
    int best_c = 0;
    for (const auto& [v, c] : cnt) {
        if (c > best_c || (c == best_c && (best_v < 0 || v < best_v))) {
            best_c = c;
            best_v = v;
        }
    }
    if (best_v < 0 || best_c == 0) {
        csg_nodes_[static_cast<std::size_t>(nid)].op_indices = idxs;
        return nid;
    }
    csg_nodes_[static_cast<std::size_t>(nid)].var = best_v;
    std::unordered_map<int, std::vector<int>> buckets;
    std::vector<int> def_ops;
    for (int ci : idxs) {
        int req = -1;
        for (const auto& vv : cops_[static_cast<std::size_t>(ci)].center_pres) {
            if (vv.var == best_v) {
                req = vv.val;
                break;
            }
        }
        if (req < 0) {
            def_ops.push_back(ci);
        } else {
            buckets[req].push_back(ci);
        }
    }
    used[static_cast<std::size_t>(best_v)] = 1;
    if (!def_ops.empty()) {
        const int ch = build_center_sg_rec(def_ops, used);
        csg_nodes_[static_cast<std::size_t>(nid)].default_child = ch;
    }
    // Sort bucket keys before recursing so csg_nodes_ layout is fully deterministic
    std::vector<int> bvals;
    bvals.reserve(buckets.size());
    for (const auto& [val, vec] : buckets) {
        (void)vec;
        bvals.push_back(val);
    }
    std::sort(bvals.begin(), bvals.end());
    std::vector<std::pair<int, int>> vc;
    vc.reserve(bvals.size());
    for (int val : bvals) {
        const int ch = build_center_sg_rec(buckets[val], used);
        vc.emplace_back(val, ch);
    }
    csg_nodes_[static_cast<std::size_t>(nid)].val_children = std::move(vc);
    used[static_cast<std::size_t>(best_v)] = 0;
    return nid;
}

void DecoupledEngine::generate_center_ops(const std::uint64_t* dec_st,
                                          std::vector<int>& out) const {
    out.clear();
    if (csg_nodes_.empty()) return;
    csg_stk_.clear();
    csg_stk_.push_back(0);
    while (!csg_stk_.empty()) {
        const int nid = csg_stk_.back();
        csg_stk_.pop_back();
        const auto& nd = csg_nodes_[static_cast<std::size_t>(nid)];
        if (nd.var < 0) {
            out.insert(out.end(), nd.op_indices.begin(), nd.op_indices.end());
            continue;
        }
        if (nd.default_child >= 0) csg_stk_.push_back(nd.default_child);
        const int v = read_cv(dec_st, nd.var);
        auto it = std::lower_bound(nd.val_children.begin(),
                                   nd.val_children.end(),
                                   std::make_pair(v, -1));
        if (it != nd.val_children.end() && it->first == v) {
            csg_stk_.push_back(it->second);
        }
    }
}

void DecoupledEngine::build_flat_rpg(const std::vector<std::uint8_t>& op_keep,
                                     const std::vector<std::uint8_t>& rel_prop) {
    const int nb = std::max(0, task_.num_base_facts);
    rpg_rel_prop_ = rel_prop;
    auto neg_prop = [&](int f) -> int {
        if (f < 0 || f >= nb) return -1;
        const int slot = fact_to_neg_slot_[static_cast<std::size_t>(f)];
        return (slot >= 0) ? (nb + slot) : -1;
    };

    const std::size_t no = task_.operators.size();
    std::size_t num_keep = 0;
    for (std::uint8_t k : op_keep) num_keep += k;

    rpg_is_goal_.assign(static_cast<std::size_t>(num_rpg_props_), 0);
    rpg_goal_props_.clear();
    for (int f : task_.goal_pos) {
        if (f >= 0 && f < nb && !rpg_is_goal_[static_cast<std::size_t>(f)]) {
            rpg_is_goal_[static_cast<std::size_t>(f)] = 1;
            rpg_goal_props_.push_back(f);
        }
    }
    for (int f : task_.goal_neg) {
        const int np = neg_prop(f);
        if (np >= 0 && !rpg_is_goal_[static_cast<std::size_t>(np)]) {
            rpg_is_goal_[static_cast<std::size_t>(np)] = 1;
            rpg_goal_props_.push_back(np);
        }
    }

    const std::size_t max_comp_rpg_ops =
        use_v24_decoupled_ ? 600000ULL : kMaxCompressedRpgOps;
    rpg_flat_mode_ = (num_keep > max_comp_rpg_ops);
    if (rpg_flat_mode_) {
        // Zero-hash-map flat CSR counter RPG for huge (>250k live ops) tasks:
        // avoids multi-million heap allocs in ctor and keeps hot evaluation arrays L3-compact.
        rpg_flat_op_id_.clear();
        rpg_flat_pre_off_.clear();
        rpg_flat_pre_dat_.clear();
        rpg_flat_add_off_.clear();
        rpg_flat_add_dat_.clear();
        rpg_flat_unsat0_.clear();
        rpg_flat_zero_ops_.clear();
        rpg_flat_op_id_.reserve(num_keep);
        rpg_flat_pre_off_.reserve(num_keep + 1);
        rpg_flat_add_off_.reserve(num_keep + 1);
        rpg_flat_unsat0_.reserve(num_keep);
        rpg_flat_pre_off_.push_back(0);
        rpg_flat_add_off_.push_back(0);

        std::vector<int> deg(static_cast<std::size_t>(num_rpg_props_), 0);
        std::vector<std::uint8_t> add_mark(static_cast<std::size_t>(nb), 0);

        for (std::size_t oi = 0; oi < no; ++oi) {
            if ((oi & 8191ULL) == 0ULL) {
                guard_.check_periodic();
                if (decoupled_timed_out(enable_v26_dec_, guard_, ctor_dl_)) return;
            }
            if (!op_keep[oi]) continue;
            const auto& op = task_.operators[oi];
            const std::size_t add_start = rpg_flat_add_dat_.size();
            for (int f : op.add_effects) {
                if (f >= 0 && f < nb) {
                    add_mark[static_cast<std::size_t>(f)] = 1;
                    if (rpg_rel_prop_[static_cast<std::size_t>(f)]) {
                        rpg_flat_add_dat_.push_back(f);
                    }
                }
            }
            for (int f : op.del_effects) {
                if (f >= 0 && f < nb && !add_mark[static_cast<std::size_t>(f)]) {
                    const int np = neg_prop(f);
                    if (np >= 0 && rpg_rel_prop_[static_cast<std::size_t>(np)]) {
                        rpg_flat_add_dat_.push_back(np);
                    }
                }
            }
            for (int f : op.add_effects) {
                if (f >= 0 && f < nb) add_mark[static_cast<std::size_t>(f)] = 0;
            }
            if (rpg_flat_add_dat_.size() == add_start) continue;

            const int ri = static_cast<int>(rpg_flat_op_id_.size());
            rpg_flat_op_id_.push_back(static_cast<int>(oi));
            for (int f : op.pos_pre) {
                if (f >= 0 && f < nb) {
                    rpg_flat_pre_dat_.push_back(f);
                    ++deg[static_cast<std::size_t>(f)];
                }
            }
            for (int f : op.neg_pre) {
                const int np = neg_prop(f);
                if (np >= 0) {
                    rpg_flat_pre_dat_.push_back(np);
                    ++deg[static_cast<std::size_t>(np)];
                }
            }
            rpg_flat_pre_off_.push_back(static_cast<int>(rpg_flat_pre_dat_.size()));
            rpg_flat_add_off_.push_back(static_cast<int>(rpg_flat_add_dat_.size()));
            const int u0 = rpg_flat_pre_off_[static_cast<std::size_t>(ri + 1)] -
                           rpg_flat_pre_off_[static_cast<std::size_t>(ri)];
            rpg_flat_unsat0_.push_back(u0);
            if (u0 == 0) rpg_flat_zero_ops_.push_back(ri);
        }

        num_rpg_rules_ = static_cast<int>(rpg_flat_op_id_.size());
        num_rpg_pgs_ = 0;

        rpg_flat_p2o_off_.assign(static_cast<std::size_t>(num_rpg_props_ + 1), 0);
        for (int p = 0; p < num_rpg_props_; ++p) {
            rpg_flat_p2o_off_[static_cast<std::size_t>(p + 1)] =
                rpg_flat_p2o_off_[static_cast<std::size_t>(p)] + deg[static_cast<std::size_t>(p)];
        }
        rpg_flat_p2o_dat_.resize(static_cast<std::size_t>(rpg_flat_p2o_off_.back()));
        std::vector<int> cur = rpg_flat_p2o_off_;
        for (int ri = 0; ri < num_rpg_rules_; ++ri) {
            if ((ri & 8191) == 0) {
                guard_.check_periodic();
                if (decoupled_timed_out(enable_v26_dec_, guard_, ctor_dl_)) return;
            }
            const int pbeg = rpg_flat_pre_off_[static_cast<std::size_t>(ri)];
            const int pend = rpg_flat_pre_off_[static_cast<std::size_t>(ri + 1)];
            for (int k = pbeg; k < pend; ++k) {
                const int p = rpg_flat_pre_dat_[static_cast<std::size_t>(k)];
                rpg_flat_p2o_dat_[static_cast<std::size_t>(cur[static_cast<std::size_t>(p)]++)] = ri;
            }
        }

        rpg_flat_unsat_ = rpg_flat_unsat0_;
        rpg_flat_o_fired_.assign(static_cast<std::size_t>(num_rpg_rules_), 0);
        rpg_layer_.assign(static_cast<std::size_t>(num_rpg_props_), -1);
        rpg_supp_.assign(static_cast<std::size_t>(num_rpg_props_), -1);
        rpg_p_reached_.assign(static_cast<std::size_t>(num_rpg_props_), 0);
        rpg_p_mark_.assign(static_cast<std::size_t>(num_rpg_props_), 0);
        rpg_rule_used_.assign(static_cast<std::size_t>(num_rpg_rules_), 0);
        return;
    }

    // Identify CenterOp original op_ids so compressed RPG rules only store CenterOps for out_pref
    std::vector<std::uint8_t> is_cop_op(no, 0);
    for (const auto& co : cops_) {
        if (co.op_id >= 0 && static_cast<std::size_t>(co.op_id) < no) {
            is_cop_op[static_cast<std::size_t>(co.op_id)] = 1;
        }
    }

    struct IntVecHash {
        std::size_t operator()(const std::vector<int>& v) const noexcept {
            std::uint64_t h = static_cast<std::uint64_t>(v.size()) * 0x9e3779b97f4a7c15ULL;
            for (int x : v) {
                std::uint64_t z =
                    static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) + 0x9e3779b97f4a7c15ULL;
                z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
                h ^= z ^ (z >> 31);
                h = (h << 13) | (h >> 51);
            }
            return static_cast<std::size_t>(h);
        }
    };
    struct RuleKey {
        int pg = -1;
        std::vector<int> adds;
        bool operator==(const RuleKey& o) const noexcept { return pg == o.pg && adds == o.adds; }
    };
    struct RuleKeyHash {
        std::size_t operator()(const RuleKey& k) const noexcept {
            std::uint64_t h =
                static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.pg)) * 0xbf58476d1ce4e5b9ULL;
            for (int x : k.adds) {
                std::uint64_t z =
                    static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) + 0x9e3779b97f4a7c15ULL;
                z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
                h ^= z ^ (z >> 31);
                h = (h << 13) | (h >> 51);
            }
            return static_cast<std::size_t>(h);
        }
    };

    std::unordered_map<std::vector<int>, int, IntVecHash> pg_map;
    std::unordered_map<RuleKey, int, RuleKeyHash> rule_map;
    pg_map.reserve(std::min<std::size_t>(no, 65536ULL));
    rule_map.reserve(std::min<std::size_t>(no, 65536ULL));

    rpg_pg_pre_off_.clear();
    rpg_pg_pre_dat_.clear();
    rpg_pg_pre_off_.push_back(0);
    rpg_rule_add_off_.clear();
    rpg_rule_add_dat_.clear();
    rpg_rule_add_off_.push_back(0);
    rpg_rule_pre_group_.clear();
    rpg_zero_pgs_.clear();

    std::vector<std::vector<int>> pg_to_rules;
    std::vector<std::vector<int>> rule_to_cops;
    std::vector<int> prop_freq(static_cast<std::size_t>(num_rpg_props_), 0);
    std::vector<std::uint8_t> add_mark(static_cast<std::size_t>(nb), 0);
    std::vector<int> pre_buf;
    std::vector<int> add_buf;
    pre_buf.reserve(16);
    add_buf.reserve(16);

    for (std::size_t oi = 0; oi < no; ++oi) {
        if ((oi & 8191ULL) == 0ULL) {
            guard_.check_periodic();
            if (decoupled_timed_out(enable_v26_dec_, guard_, ctor_dl_)) return;
        }
        if (!op_keep[oi]) continue;
        const auto& op = task_.operators[oi];

        pre_buf.clear();
        for (int f : op.pos_pre) {
            if (f >= 0 && f < nb) pre_buf.push_back(f);
        }
        for (int f : op.neg_pre) {
            const int np = neg_prop(f);
            if (np >= 0) pre_buf.push_back(np);
        }
        if (pre_buf.size() > 1) {
            std::sort(pre_buf.begin(), pre_buf.end());
            pre_buf.erase(std::unique(pre_buf.begin(), pre_buf.end()), pre_buf.end());
        }

        add_buf.clear();
        for (int f : op.add_effects) {
            if (f >= 0 && f < nb) {
                add_mark[static_cast<std::size_t>(f)] = 1;
                if (rpg_rel_prop_[static_cast<std::size_t>(f)] &&
                    !std::binary_search(pre_buf.begin(), pre_buf.end(), f)) {
                    add_buf.push_back(f);
                }
            }
        }
        for (int f : op.del_effects) {
            if (f >= 0 && f < nb && !add_mark[static_cast<std::size_t>(f)]) {
                const int np = neg_prop(f);
                if (np >= 0 && rpg_rel_prop_[static_cast<std::size_t>(np)] &&
                    !std::binary_search(pre_buf.begin(), pre_buf.end(), np)) {
                    add_buf.push_back(np);
                }
            }
        }
        for (int f : op.add_effects) {
            if (f >= 0 && f < nb) add_mark[static_cast<std::size_t>(f)] = 0;
        }
        if (add_buf.empty()) continue;
        if (add_buf.size() > 1) {
            std::sort(add_buf.begin(), add_buf.end());
            add_buf.erase(std::unique(add_buf.begin(), add_buf.end()), add_buf.end());
        }

        auto [pit, pins] = pg_map.emplace(pre_buf, static_cast<int>(pg_to_rules.size()));
        const int pg = pit->second;
        if (pins) {
            pg_to_rules.emplace_back();
            for (int p : pre_buf) {
                rpg_pg_pre_dat_.push_back(p);
                ++prop_freq[static_cast<std::size_t>(p)];
            }
            rpg_pg_pre_off_.push_back(static_cast<int>(rpg_pg_pre_dat_.size()));
            if (pre_buf.empty()) rpg_zero_pgs_.push_back(pg);
        }

        RuleKey rk{pg, add_buf};
        auto [rit, rins] = rule_map.emplace(std::move(rk), static_cast<int>(rpg_rule_pre_group_.size()));
        const int ri = rit->second;
        if (rins) {
            rpg_rule_pre_group_.push_back(pg);
            rpg_rule_add_dat_.insert(rpg_rule_add_dat_.end(), add_buf.begin(), add_buf.end());
            rpg_rule_add_off_.push_back(static_cast<int>(rpg_rule_add_dat_.size()));
            pg_to_rules[static_cast<std::size_t>(pg)].push_back(ri);
            rule_to_cops.emplace_back();
        }
        if (is_cop_op[oi]) {
            rule_to_cops[static_cast<std::size_t>(ri)].push_back(static_cast<int>(oi));
        }
    }

    num_rpg_pgs_ = static_cast<int>(pg_to_rules.size());
    num_rpg_rules_ = static_cast<int>(rpg_rule_pre_group_.size());

    // Flatten pg -> rules CSR
    rpg_pg_rules_off_.assign(static_cast<std::size_t>(num_rpg_pgs_ + 1), 0);
    for (int pg = 0; pg < num_rpg_pgs_; ++pg) {
        rpg_pg_rules_off_[static_cast<std::size_t>(pg + 1)] =
            rpg_pg_rules_off_[static_cast<std::size_t>(pg)] +
            static_cast<int>(pg_to_rules[static_cast<std::size_t>(pg)].size());
    }
    rpg_pg_rules_dat_.clear();
    rpg_pg_rules_dat_.reserve(static_cast<std::size_t>(rpg_pg_rules_off_.back()));
    for (int pg = 0; pg < num_rpg_pgs_; ++pg) {
        const auto& v = pg_to_rules[static_cast<std::size_t>(pg)];
        rpg_pg_rules_dat_.insert(rpg_pg_rules_dat_.end(), v.begin(), v.end());
    }

    // Flatten rule -> center op_ids CSR (for preferred operators)
    rpg_rule_cops_off_.assign(static_cast<std::size_t>(num_rpg_rules_ + 1), 0);
    for (int ri = 0; ri < num_rpg_rules_; ++ri) {
        rpg_rule_cops_off_[static_cast<std::size_t>(ri + 1)] =
            rpg_rule_cops_off_[static_cast<std::size_t>(ri)] +
            static_cast<int>(rule_to_cops[static_cast<std::size_t>(ri)].size());
    }
    rpg_rule_cops_dat_.clear();
    rpg_rule_cops_dat_.reserve(static_cast<std::size_t>(rpg_rule_cops_off_.back()));
    for (int ri = 0; ri < num_rpg_rules_; ++ri) {
        const auto& v = rule_to_cops[static_cast<std::size_t>(ri)];
        rpg_rule_cops_dat_.insert(rpg_rule_cops_dat_.end(), v.begin(), v.end());
    }

    // Order preconditions inside each precondition group:
    //   1. FALSE in initial_state FIRST (keeps layer-0 wakeups tiny!)
    //   2. positive props before negative props
    //   3. rarest prop_freq FIRST
    //   4. deterministic prop ID tie-break
    std::vector<std::uint8_t> prop_in_init(static_cast<std::size_t>(num_rpg_props_), 0);
    for (int f = 0; f < nb; ++f) {
        if (task_.initial_state.test(f)) prop_in_init[static_cast<std::size_t>(f)] = 1;
    }
    for (int slot = 0; slot < num_neg_props_; ++slot) {
        const int bf = tracked_neg_facts_[static_cast<std::size_t>(slot)];
        if (!task_.initial_state.test(bf)) {
            prop_in_init[static_cast<std::size_t>(nb + slot)] = 1;
        }
    }
    auto cmp_pre = [&](int a, int b) noexcept {
        const std::uint8_t ia = prop_in_init[static_cast<std::size_t>(a)];
        const std::uint8_t ib = prop_in_init[static_cast<std::size_t>(b)];
        if (ia != ib) return ia < ib;
        const bool na = (a >= nb);
        const bool nb_flag = (b >= nb);
        if (na != nb_flag) return !na;
        const int fa = prop_freq[static_cast<std::size_t>(a)];
        const int fb = prop_freq[static_cast<std::size_t>(b)];
        if (fa != fb) return fa < fb;
        return a < b;
    };

    // Build immutable initial 1-watch CSR (each non-empty pg watches its pre[0])
    rpg_init_watch_off_.assign(static_cast<std::size_t>(num_rpg_props_ + 1), 0);
    for (int pg = 0; pg < num_rpg_pgs_; ++pg) {
        const int pbeg = rpg_pg_pre_off_[static_cast<std::size_t>(pg)];
        const int pend = rpg_pg_pre_off_[static_cast<std::size_t>(pg + 1)];
        const int plen = pend - pbeg;
        if (plen == 2) {
            int& p0 = rpg_pg_pre_dat_[static_cast<std::size_t>(pbeg)];
            int& p1 = rpg_pg_pre_dat_[static_cast<std::size_t>(pbeg + 1)];
            if (cmp_pre(p1, p0)) std::swap(p0, p1);
        } else if (plen > 2) {
            std::sort(rpg_pg_pre_dat_.begin() + pbeg, rpg_pg_pre_dat_.begin() + pend, cmp_pre);
        }
        if (plen > 0) {
            const int w0 = rpg_pg_pre_dat_[static_cast<std::size_t>(pbeg)];
            ++rpg_init_watch_off_[static_cast<std::size_t>(w0) + 1];
        }
    }
    for (int p = 0; p < num_rpg_props_; ++p) {
        rpg_init_watch_off_[static_cast<std::size_t>(p + 1)] +=
            rpg_init_watch_off_[static_cast<std::size_t>(p)];
    }
    rpg_init_watch_dat_.resize(static_cast<std::size_t>(rpg_init_watch_off_.back()));
    {
        std::vector<int> cur = rpg_init_watch_off_;
        for (int pg = 0; pg < num_rpg_pgs_; ++pg) {
            const int pbeg = rpg_pg_pre_off_[static_cast<std::size_t>(pg)];
            const int pend = rpg_pg_pre_off_[static_cast<std::size_t>(pg + 1)];
            if (pend > pbeg) {
                const int w0 = rpg_pg_pre_dat_[static_cast<std::size_t>(pbeg)];
                rpg_init_watch_dat_[static_cast<std::size_t>(cur[static_cast<std::size_t>(w0)]++)] = pg;
            }
        }
    }

    rpg_pg_watch_pos_.assign(static_cast<std::size_t>(num_rpg_pgs_), 0);
    rpg_pg_moved_.assign(static_cast<std::size_t>(num_rpg_pgs_), 0);
    rpg_pg_fired_.assign(static_cast<std::size_t>(num_rpg_pgs_), 0);
    rpg_dyn_head_.assign(static_cast<std::size_t>(num_rpg_props_), -1);
    rpg_dyn_next_.assign(static_cast<std::size_t>(num_rpg_pgs_), -1);
    rpg_dirty_p_stamp_.assign(static_cast<std::size_t>(num_rpg_props_), 0);
    rpg_layer_.assign(static_cast<std::size_t>(num_rpg_props_), -1);
    rpg_supp_.assign(static_cast<std::size_t>(num_rpg_props_), -1);
    rpg_p_reached_.assign(static_cast<std::size_t>(num_rpg_props_), 0);
    rpg_p_settled_.assign(static_cast<std::size_t>(num_rpg_props_), 0);
    rpg_p_mark_.assign(static_cast<std::size_t>(num_rpg_props_), 0);
    rpg_rule_used_.assign(static_cast<std::size_t>(num_rpg_rules_), 0);
}

int DecoupledEngine::eval_decoupled_ff(const WorkingState& ws,
                                       const std::uint64_t* dec_st,
                                       std::vector<int>& out_pref,
                                       std::vector<std::pair<int, int>>* out_rplan,
                                       const std::vector<int>* custom_goals,
                                       const std::vector<std::uint8_t>* custom_is_goal,
                                       bool allow_learn_cut) {
    out_pref.clear();
    if (out_rplan != nullptr) out_rplan->clear();
    if (rpg_eval_id_ >= std::numeric_limits<int>::max() - 2) {
        std::fill(rpg_p_reached_.begin(), rpg_p_reached_.end(), 0);
        std::fill(rpg_p_mark_.begin(), rpg_p_mark_.end(), 0);
        std::fill(rpg_rule_used_.begin(), rpg_rule_used_.end(), 0);
        if (rpg_flat_mode_) {
            std::fill(rpg_flat_o_fired_.begin(), rpg_flat_o_fired_.end(), 0);
        } else {
            std::fill(rpg_p_settled_.begin(), rpg_p_settled_.end(), 0);
            std::fill(rpg_dirty_p_stamp_.begin(), rpg_dirty_p_stamp_.end(), 0);
            std::fill(rpg_pg_moved_.begin(), rpg_pg_moved_.end(), 0);
            std::fill(rpg_pg_fired_.begin(), rpg_pg_fired_.end(), 0);
        }
        rpg_eval_id_ = 0;
    }
    const int eid = ++rpg_eval_id_;
    const int nb = std::max(0, task_.num_base_facts);

    const std::vector<int>& goal_props =
        (custom_goals != nullptr) ? *custom_goals : rpg_goal_props_;
    const std::vector<std::uint8_t>& is_goal_prop =
        (custom_is_goal != nullptr) ? *custom_is_goal : rpg_is_goal_;
    int rem_g = static_cast<int>(goal_props.size());

    rpg_q_cur_.clear();
    rpg_q_next_.clear();

    auto settle0 = [&](int p) {
        const std::size_t pi = static_cast<std::size_t>(p);
        if (!rpg_rel_prop_[pi] || rpg_p_reached_[pi] == eid) return;
        rpg_p_reached_[pi] = eid;
        if (!rpg_flat_mode_) rpg_p_settled_[pi] = eid;
        rpg_layer_[pi] = 0;
        rpg_supp_[pi] = -1;
        rpg_q_cur_.push_back(p);
        if (is_goal_prop[pi]) --rem_g;
    };

    auto reach_next = [&](int p, int next_l, int ri) {
        const std::size_t pi = static_cast<std::size_t>(p);
        if (rpg_p_reached_[pi] == eid) return;
        rpg_p_reached_[pi] = eid;
        rpg_layer_[pi] = next_l;
        rpg_supp_[pi] = ri;
        rpg_q_next_.push_back(p);
        if (is_goal_prop[pi]) --rem_g;
    };

    for (std::size_t w = 0; w < ws.words.size(); ++w) {
        std::uint64_t b = ws.words[w];
        const int base = static_cast<int>(w) << 6;
        while (b != 0ULL) {
            const int bit = std::countr_zero(b);
            b &= (b - 1ULL);
            const int f = base + bit;
            if (f < nb) settle0(f);
        }
    }
    for (int slot = 0; slot < num_neg_props_; ++slot) {
        const int np = nb + slot;
        if (!rpg_rel_prop_[static_cast<std::size_t>(np)]) continue;
        const int bf = tracked_neg_facts_[static_cast<std::size_t>(slot)];
        const int v = fdr_.fact_to_var(bf);
        const int li = (v >= 0 && v < num_vars_) ? var_to_leaf_[static_cast<std::size_t>(v)] : -1;
        if (li < 0 || dec_st == nullptr) {
            if (!ws.test(bf)) {
                settle0(np);
            }
        } else {
            // Soundness for negative goals on leaf variables: (not bf) is reachable at layer 0
            // iff at least one reached leaf state in R_li does not have fact bf.
            const std::size_t lidx = static_cast<std::size_t>(li);
            const std::uint64_t* rp = dec_st + c_words_ + leaf_word_off_[lidx];
            const int nw = leaf_nwords_[lidx];
            const int val = fdr_.fact_to_val(bf);
            bool has_without = false;
            if (leaf_vars_[lidx].size() == 1) {
                const int vw = val >> 6;
                const std::uint64_t vm = 1ULL << (val & 63);
                for (int w = 0; w < nw; ++w) {
                    const std::uint64_t bits = (w == vw) ? (rp[w] & ~vm) : rp[w];
                    if (bits != 0ULL) {
                        has_without = true;
                        break;
                    }
                }
            } else {
                const int pos = var_leaf_pos_[static_cast<std::size_t>(v)];
                const int D = leaf_dom_[lidx];
                for (int w = 0; w < nw && !has_without; ++w) {
                    std::uint64_t bits = rp[w];
                    while (bits != 0ULL) {
                        const int b = std::countr_zero(bits);
                        bits &= (bits - 1ULL);
                        const int s = (w << 6) + b;
                        if (s < D &&
                            leaf_state_vals_[lidx][static_cast<std::size_t>(s)][static_cast<std::size_t>(pos)] != val) {
                            has_without = true;
                            break;
                        }
                    }
                }
            }
            if (has_without) {
                settle0(np);
            }
        }
    }

    if (rpg_flat_mode_) {
        rpg_flat_dirty_ops_.clear();
        auto fire_flat = [&](int ri, int cur_l) {
            const std::size_t ridx = static_cast<std::size_t>(ri);
            rpg_flat_o_fired_[ridx] = eid;
            const int abeg = rpg_flat_add_off_[ridx];
            const int aend = rpg_flat_add_off_[ridx + 1];
            const int next_l = cur_l + 1;
            for (int k = abeg; k < aend; ++k) {
                reach_next(rpg_flat_add_dat_[static_cast<std::size_t>(k)], next_l, ri);
            }
        };

        for (int ri : rpg_flat_zero_ops_) {
            fire_flat(ri, 0);
        }

        int l = 0;
        while (rem_g > 0) {
            if (rpg_q_cur_.empty()) {
                if (rpg_q_next_.empty()) break;
                rpg_q_cur_.swap(rpg_q_next_);
                rpg_q_next_.clear();
                ++l;
            }
            for (int p : rpg_q_cur_) {
                const int beg = rpg_flat_p2o_off_[static_cast<std::size_t>(p)];
                const int end = rpg_flat_p2o_off_[static_cast<std::size_t>(p + 1)];
                for (int k = beg; k < end; ++k) {
                    const int ri = rpg_flat_p2o_dat_[static_cast<std::size_t>(k)];
                    const std::size_t ridx = static_cast<std::size_t>(ri);
                    if (rpg_flat_o_fired_[ridx] == eid) continue;
                    if (rpg_flat_unsat_[ridx] == rpg_flat_unsat0_[ridx]) {
                        rpg_flat_dirty_ops_.push_back(ri);
                    }
                    if (--rpg_flat_unsat_[ridx] == 0) fire_flat(ri, l);
                }
            }
            rpg_q_cur_.clear();
        }

        for (int ri : rpg_flat_dirty_ops_) {
            const std::size_t ridx = static_cast<std::size_t>(ri);
            rpg_flat_unsat_[ridx] = rpg_flat_unsat0_[ridx];
        }

        if (rem_g > 0) return -1;

        rpg_g_q_.clear();
        for (int gp : goal_props) {
            if (rpg_p_mark_[static_cast<std::size_t>(gp)] != eid) {
                rpg_p_mark_[static_cast<std::size_t>(gp)] = eid;
                rpg_g_q_.push_back(gp);
            }
        }

        int h = 0;
        for (std::size_t i = 0; i < rpg_g_q_.size(); ++i) {
            const int p = rpg_g_q_[i];
            const std::size_t pi = static_cast<std::size_t>(p);
            if (rpg_layer_[pi] <= 0) continue;
            const int ri = rpg_supp_[pi];
            if (ri < 0) continue;
            const std::size_t ridx = static_cast<std::size_t>(ri);
            if (rpg_rule_used_[ridx] == eid) continue;
            rpg_rule_used_[ridx] = eid;
            ++h;
            if (rpg_layer_[pi] == 1) out_pref.push_back(rpg_flat_op_id_[ridx]);
            const int pbeg = rpg_flat_pre_off_[ridx];
            const int pend = rpg_flat_pre_off_[ridx + 1];
            for (int k = pbeg; k < pend; ++k) {
                const int pf = rpg_flat_pre_dat_[static_cast<std::size_t>(k)];
                if (rpg_p_mark_[static_cast<std::size_t>(pf)] != eid) {
                    rpg_p_mark_[static_cast<std::size_t>(pf)] = eid;
                    rpg_g_q_.push_back(pf);
                }
            }
        }
        return h;
    }

    rpg_dirty_pgs_.clear();
    rpg_dirty_props_.clear();

    auto fire_pg = [&](int pg, int cur_l) {
        const std::size_t pgidx = static_cast<std::size_t>(pg);
        rpg_pg_fired_[pgidx] = eid;
        const int rbeg = rpg_pg_rules_off_[pgidx];
        const int rend = rpg_pg_rules_off_[pgidx + 1];
        const int next_l = cur_l + 1;
        for (int rk = rbeg; rk < rend; ++rk) {
            const int ri = rpg_pg_rules_dat_[static_cast<std::size_t>(rk)];
            const int abeg = rpg_rule_add_off_[static_cast<std::size_t>(ri)];
            const int aend = rpg_rule_add_off_[static_cast<std::size_t>(ri + 1)];
            for (int ak = abeg; ak < aend; ++ak) {
                reach_next(rpg_rule_add_dat_[static_cast<std::size_t>(ak)], next_l, ri);
            }
            if (rem_g <= 0) break;
        }
    };

    auto advance_watch = [&](int pg, int cur_l) {
        const std::size_t pgidx = static_cast<std::size_t>(pg);
        const int pbeg = rpg_pg_pre_off_[pgidx];
        const int pend = rpg_pg_pre_off_[pgidx + 1];
        const int plen = pend - pbeg;
        int wp = rpg_pg_watch_pos_[pgidx] + 1;
        while (wp < plen) {
            const int q = rpg_pg_pre_dat_[static_cast<std::size_t>(pbeg + wp)];
            if (rpg_p_settled_[static_cast<std::size_t>(q)] != eid) break;
            ++wp;
        }
        if (rpg_pg_moved_[pgidx] != eid) {
            rpg_pg_moved_[pgidx] = eid;
            rpg_dirty_pgs_.push_back(pg);
        }
        rpg_pg_watch_pos_[pgidx] = wp;
        if (wp < plen) {
            const int q = rpg_pg_pre_dat_[static_cast<std::size_t>(pbeg + wp)];
            const std::size_t qidx = static_cast<std::size_t>(q);
            if (rpg_dirty_p_stamp_[qidx] != eid) {
                rpg_dirty_p_stamp_[qidx] = eid;
                rpg_dirty_props_.push_back(q);
            }
            rpg_dyn_next_[pgidx] = rpg_dyn_head_[qidx];
            rpg_dyn_head_[qidx] = pg;
        } else {
            fire_pg(pg, cur_l);
        }
    };

    for (int pg : rpg_zero_pgs_) {
        if (rem_g <= 0) break;
        fire_pg(pg, 0);
    }

    int l = 0;
    while (rem_g > 0) {
        if (rpg_q_cur_.empty()) {
            if (rpg_q_next_.empty()) break;
            rpg_q_cur_.swap(rpg_q_next_);
            rpg_q_next_.clear();
            ++l;
            for (int p : rpg_q_cur_) {
                rpg_p_settled_[static_cast<std::size_t>(p)] = eid;
            }
        }
        for (int p : rpg_q_cur_) {
            if (rem_g <= 0) break;
            const std::size_t pidx = static_cast<std::size_t>(p);
            // 1. Immutable init_watch[p]
            const int ibeg = rpg_init_watch_off_[pidx];
            const int iend = rpg_init_watch_off_[pidx + 1];
            for (int idx = ibeg; idx < iend; ++idx) {
                const int pg = rpg_init_watch_dat_[static_cast<std::size_t>(idx)];
                const std::size_t pgidx = static_cast<std::size_t>(pg);
                if (rpg_pg_moved_[pgidx] == eid || rpg_pg_fired_[pgidx] == eid) continue;
                advance_watch(pg, l);
                if (rem_g <= 0) break;
            }
            if (rem_g <= 0) break;
            // 2. Dynamic watch list dyn_head[p]
            int pg = rpg_dyn_head_[pidx];
            while (pg >= 0) {
                const std::size_t pgidx = static_cast<std::size_t>(pg);
                const int next_pg = rpg_dyn_next_[pgidx];
                if (rpg_pg_fired_[pgidx] != eid) {
                    advance_watch(pg, l);
                    if (rem_g <= 0) break;
                }
                pg = next_pg;
            }
        }
        rpg_q_cur_.clear();
    }

    for (int pg : rpg_dirty_pgs_) rpg_pg_watch_pos_[static_cast<std::size_t>(pg)] = 0;
    for (int p : rpg_dirty_props_) rpg_dyn_head_[static_cast<std::size_t>(p)] = -1;

    if (rem_g > 0) {
        if (allow_learn_cut) learn_dec_cut(eid);
        return -1;
    }

    rpg_g_q_.clear();
    for (int gp : goal_props) {
        if (rpg_p_mark_[static_cast<std::size_t>(gp)] != eid) {
            rpg_p_mark_[static_cast<std::size_t>(gp)] = eid;
            rpg_g_q_.push_back(gp);
        }
    }

    int h = 0;
    for (std::size_t i = 0; i < rpg_g_q_.size(); ++i) {
        const int p = rpg_g_q_[i];
        const std::size_t pi = static_cast<std::size_t>(p);
        if (rpg_layer_[pi] <= 0) continue;
        const int ri = rpg_supp_[pi];
        if (ri < 0) continue;
        const std::size_t ridx = static_cast<std::size_t>(ri);
        if (rpg_rule_used_[ridx] == eid) continue;
        rpg_rule_used_[ridx] = eid;
        ++h;
        if (rpg_layer_[pi] == 1) {
            const int cbeg = rpg_rule_cops_off_[ridx];
            const int cend = rpg_rule_cops_off_[ridx + 1];
            for (int k = cbeg; k < cend; ++k) {
                out_pref.push_back(rpg_rule_cops_dat_[static_cast<std::size_t>(k)]);
            }
        }
        if (out_rplan != nullptr) {
            const int cbeg = rpg_rule_cops_off_[ridx];
            const int cend = rpg_rule_cops_off_[ridx + 1];
            if (cbeg < cend) {
                out_rplan->emplace_back(rpg_layer_[pi], ri);
            }
        }
        const int pg = rpg_rule_pre_group_[ridx];
        const int pbeg = rpg_pg_pre_off_[static_cast<std::size_t>(pg)];
        const int pend = rpg_pg_pre_off_[static_cast<std::size_t>(pg + 1)];
        for (int k = pbeg; k < pend; ++k) {
            const int pf = rpg_pg_pre_dat_[static_cast<std::size_t>(k)];
            if (rpg_p_mark_[static_cast<std::size_t>(pf)] != eid) {
                rpg_p_mark_[static_cast<std::size_t>(pf)] = eid;
                rpg_g_q_.push_back(pf);
            }
        }
    }
    return h;
}

bool DecoupledEngine::cut_lit_holds(const DecCutLit& lit,
                                    const std::uint64_t* dec_st) const noexcept {
    switch (lit.kind) {
        case 0:
            return read_cv(dec_st, lit.id) == lit.val;
        case 1:
            return read_cv(dec_st, lit.id) != lit.val;
        case 2: {
            const std::uint64_t* rp = dec_st + c_words_ + leaf_word_off_[static_cast<std::size_t>(lit.id)];
            return ((rp[lit.val >> 6] >> (lit.val & 63)) & 1ULL) != 0ULL;
        }
        case 3: {
            const std::uint64_t* rp = dec_st + c_words_ + leaf_word_off_[static_cast<std::size_t>(lit.id)];
            return has_overlap(rp, lit.mask.data(), lit.val);
        }
        case 4: {
            const std::size_t lidx = static_cast<std::size_t>(lit.id);
            const std::uint64_t* rp = dec_st + c_words_ + leaf_word_off_[lidx];
            const int nw = leaf_nwords_[lidx];
            const int vw = lit.val >> 6;
            const std::uint64_t vm = 1ULL << (lit.val & 63);
            for (int w = 0; w < nw; ++w) {
                if (((w == vw) ? (rp[w] & ~vm) : rp[w]) != 0ULL) return true;
            }
            return false;
        }
        default:
            return true;
    }
}

void DecoupledEngine::ensure_rpg_prods() {
    if (rpg_prods_built_) return;
    rpg_prods_built_ = true;
    rpg_prop_prods_off_.assign(static_cast<std::size_t>(num_rpg_props_ + 1), 0);
    for (int ri = 0; ri < num_rpg_rules_; ++ri) {
        const int abeg = rpg_rule_add_off_[static_cast<std::size_t>(ri)];
        const int aend = rpg_rule_add_off_[static_cast<std::size_t>(ri + 1)];
        for (int k = abeg; k < aend; ++k) {
            const int p = rpg_rule_add_dat_[static_cast<std::size_t>(k)];
            ++rpg_prop_prods_off_[static_cast<std::size_t>(p) + 1];
        }
    }
    for (int p = 0; p < num_rpg_props_; ++p) {
        rpg_prop_prods_off_[static_cast<std::size_t>(p + 1)] +=
            rpg_prop_prods_off_[static_cast<std::size_t>(p)];
    }
    rpg_prop_prods_dat_.resize(static_cast<std::size_t>(rpg_prop_prods_off_.back()));
    std::vector<int> cur = rpg_prop_prods_off_;
    for (int ri = 0; ri < num_rpg_rules_; ++ri) {
        const int abeg = rpg_rule_add_off_[static_cast<std::size_t>(ri)];
        const int aend = rpg_rule_add_off_[static_cast<std::size_t>(ri + 1)];
        for (int k = abeg; k < aend; ++k) {
            const int p = rpg_rule_add_dat_[static_cast<std::size_t>(k)];
            rpg_prop_prods_dat_[static_cast<std::size_t>(cur[static_cast<std::size_t>(p)]++)] = ri;
        }
    }
    cut_stamp_.assign(static_cast<std::size_t>(num_rpg_props_), 0);
}

void DecoupledEngine::learn_dec_cut(int eid) {
    constexpr std::size_t kMaxDecCuts = 512;
    constexpr std::size_t kMaxCutSize = 128;
    if (dec_cuts_.size() >= kMaxDecCuts) return;
    ensure_rpg_prods();

    // Pick the unreached goal with smallest producer fanin to produce a minimal cut.
    int best_g = -1;
    int best_deg = std::numeric_limits<int>::max();
    for (int g : rpg_goal_props_) {
        const std::size_t gi = static_cast<std::size_t>(g);
        if (rpg_p_reached_[gi] != eid) {
            const int deg = rpg_prop_prods_off_[gi + 1] - rpg_prop_prods_off_[gi];
            if (deg < best_deg) {
                best_deg = deg;
                best_g = g;
            }
        }
    }
    if (best_g < 0) return;

    if (cut_id_ >= std::numeric_limits<int>::max() - 2) {
        std::fill(cut_stamp_.begin(), cut_stamp_.end(), 0);
        cut_id_ = 0;
    }
    const int cid = ++cut_id_;

    std::vector<int> cut_props;
    cut_props.reserve(kMaxCutSize + 1);
    cut_stamp_[static_cast<std::size_t>(best_g)] = cid;
    cut_props.push_back(best_g);

    for (std::size_t qi = 0; qi < cut_props.size(); ++qi) {
        const int p = cut_props[qi];
        const int beg = rpg_prop_prods_off_[static_cast<std::size_t>(p)];
        const int end = rpg_prop_prods_off_[static_cast<std::size_t>(p + 1)];
        for (int k = beg; k < end; ++k) {
            const int ri = rpg_prop_prods_dat_[static_cast<std::size_t>(k)];
            const int pg = rpg_rule_pre_group_[static_cast<std::size_t>(ri)];
            const int pbeg = rpg_pg_pre_off_[static_cast<std::size_t>(pg)];
            const int pend = rpg_pg_pre_off_[static_cast<std::size_t>(pg + 1)];
            bool already_blocked = false;
            int best_q = -1;
            int best_q_deg = std::numeric_limits<int>::max();
            for (int pk = pbeg; pk < pend; ++pk) {
                const int q = rpg_pg_pre_dat_[static_cast<std::size_t>(pk)];
                const std::size_t qidx = static_cast<std::size_t>(q);
                if (cut_stamp_[qidx] == cid) {
                    already_blocked = true;
                    break;
                }
                if (rpg_p_reached_[qidx] != eid) {
                    const int qdeg = rpg_prop_prods_off_[qidx + 1] - rpg_prop_prods_off_[qidx];
                    if (qdeg < best_q_deg) {
                        best_q_deg = qdeg;
                        best_q = q;
                        if (qdeg == 0) break;
                    }
                }
            }
            if (already_blocked) continue;
            if (best_q < 0) return; // Defensive soundness guard
            cut_stamp_[static_cast<std::size_t>(best_q)] = cid;
            cut_props.push_back(best_q);
            if (cut_props.size() > kMaxCutSize) return;
        }
    }

    // Canonical hash for deduplication
    std::vector<int> sorted_props = cut_props;
    std::sort(sorted_props.begin(), sorted_props.end());
    std::uint64_t h = 0x9e3779b97f4a7c15ULL ^ static_cast<std::uint64_t>(sorted_props.size());
    for (int p : sorted_props) {
        std::uint64_t z =
            static_cast<std::uint64_t>(static_cast<std::uint32_t>(p)) + 0x9e3779b97f4a7c15ULL;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        h ^= z ^ (z >> 31);
        h = (h << 13) | (h >> 51);
    }
    for (std::uint64_t eh : dec_cut_hashes_) {
        if (eh == h) return;
    }

    // Compile each cut proposition into a direct O(1) literal on packed dec_st
    const int nb = std::max(0, task_.num_base_facts);
    DecCut cut;
    cut.lits.reserve(cut_props.size());
    for (int p : cut_props) {
        const bool is_neg = (p >= nb);
        const int bf = is_neg ? tracked_neg_facts_[static_cast<std::size_t>(p - nb)] : p;
        if (bf < 0 || bf >= nb) return;
        const int v = fdr_.fact_to_var(bf);
        const int val = fdr_.fact_to_val(bf);
        if (v < 0 || v >= num_vars_ || !var_is_live_[static_cast<std::size_t>(v)]) return;
        const int li = var_to_leaf_[static_cast<std::size_t>(v)];
        DecCutLit lit;
        if (li < 0) {
            lit.kind = is_neg ? 1U : 0U;
            lit.id = v;
            lit.val = val;
        } else {
            const std::size_t lidx = static_cast<std::size_t>(li);
            if (leaf_vars_[lidx].size() == 1) {
                lit.kind = is_neg ? 4U : 2U;
                lit.id = li;
                lit.val = val;
            } else {
                const int nw = leaf_nwords_[lidx];
                if (nw <= 0 || nw > 4) return;
                lit.kind = 3U;
                lit.id = li;
                lit.val = nw;
                lit.mask = {0ULL, 0ULL, 0ULL, 0ULL};
                const int pos = var_leaf_pos_[static_cast<std::size_t>(v)];
                const int D = leaf_dom_[lidx];
                for (int s = 0; s < D; ++s) {
                    const bool match =
                        (leaf_state_vals_[lidx][static_cast<std::size_t>(s)][static_cast<std::size_t>(pos)] == val);
                    if (match != is_neg) {
                        lit.mask[static_cast<std::size_t>(s >> 6)] |= (1ULL << (s & 63));
                    }
                }
            }
        }
        cut.lits.push_back(lit);
    }
    if (cut.lits.empty()) return;
    dec_cut_hashes_.push_back(h);
    dec_cuts_.push_back(std::move(cut));
}

bool DecoupledEngine::matches_dec_cut(const std::uint64_t* dec_st) {
    for (std::size_t ci = 0; ci < dec_cuts_.size(); ++ci) {
        auto& lits = dec_cuts_[ci].lits;
        if (cut_lit_holds(lits[0], dec_st)) continue;
        bool satisfied = false;
        for (std::size_t i = 1; i < lits.size(); ++i) {
            if (cut_lit_holds(lits[i], dec_st)) {
                std::swap(lits[0], lits[i]);
                satisfied = true;
                break;
            }
        }
        if (!satisfied) {
            // Promote hot matching cut toward front for O(1) dead-end hits
            if (ci > 0) {
                std::swap(dec_cuts_[ci], dec_cuts_[ci >> 1]);
                std::swap(dec_cut_hashes_[ci], dec_cut_hashes_[ci >> 1]);
            }
            return true;
        }
    }
    return false;
}

void DecoupledEngine::close_leaf(int li,
                                 const std::uint64_t* dec_st,
                                 std::uint64_t* r_ptr,
                                 bool allow_canonicalize,
                                 std::vector<int>* pval,
                                 std::vector<int>* pop) const {
    const std::size_t lidx = static_cast<std::size_t>(li);
    const int nw = leaf_nwords_[lidx];
    const int D = leaf_dom_[lidx];
    if (allow_canonicalize && pure_fork_goal_[lidx]) {
        const int g = find_first_overlap(r_ptr, leaf_goal_sink_mask_[lidx].data(), nw);
        if (g >= 0) {
            std::memset(r_ptr, 0, static_cast<std::size_t>(nw) * sizeof(std::uint64_t));
            r_ptr[g >> 6] |= (1ULL << (g & 63));
            return;
        }
    }
    bfs_q_.clear();
    for (int w = 0; w < nw; ++w) {
        std::uint64_t bits = r_ptr[w];
        while (bits != 0ULL) {
            const int b = std::countr_zero(bits);
            bits &= (bits - 1ULL);
            const int d = (w << 6) + b;
            if (d < D) bfs_q_.push_back(d);
        }
    }
    for (const auto& e : leaf_any_edges_[lidx]) {
        if ((r_ptr[e.to_val >> 6] >> (e.to_val & 63)) & 1ULL) continue;
        bool ok = true;
        for (const auto& cp : e.center_pres) {
            if (read_cv(dec_st, cp.var) != cp.val) {
                ok = false;
                break;
            }
        }
        if (ok) {
            r_ptr[e.to_val >> 6] |= (1ULL << (e.to_val & 63));
            bfs_q_.push_back(e.to_val);
            if (pval) {
                (*pval)[static_cast<std::size_t>(e.to_val)] = -2;
                (*pop)[static_cast<std::size_t>(e.to_val)] = e.op_id;
            }
        }
    }
    const bool use_sim_prune = allow_canonicalize && (leaf_has_sim_[lidx] != 0);
    const std::uint64_t* strict_dom_by =
        use_sim_prune ? leaf_strict_dom_by_[lidx].data() : nullptr;

    auto is_strictly_dom_in_r = [&](int val) noexcept -> bool {
        const std::uint64_t* dmask = strict_dom_by + static_cast<std::size_t>(val) * static_cast<std::size_t>(nw);
        for (int w = 0; w < nw; ++w) {
            if ((r_ptr[w] & dmask[w]) != 0ULL) return true;
        }
        return false;
    };

    for (std::size_t qi = 0; qi < bfs_q_.size(); ++qi) {
        const int u = bfs_q_[qi];
        for (const auto& e : leaf_edges_[lidx][static_cast<std::size_t>(u)]) {
            if ((r_ptr[e.to_val >> 6] >> (e.to_val & 63)) & 1ULL) continue;
            if (use_sim_prune && is_strictly_dom_in_r(e.to_val)) continue;
            bool ok = true;
            for (const auto& cp : e.center_pres) {
                if (read_cv(dec_st, cp.var) != cp.val) {
                    ok = false;
                    break;
                }
            }
            if (ok) {
                r_ptr[e.to_val >> 6] |= (1ULL << (e.to_val & 63));
                bfs_q_.push_back(e.to_val);
                if (pval) {
                    (*pval)[static_cast<std::size_t>(e.to_val)] = u;
                    (*pop)[static_cast<std::size_t>(e.to_val)] = e.op_id;
                }
            }
        }
    }
    if (allow_canonicalize && leaf_has_goal_[lidx]) {
        const int g = find_first_overlap(r_ptr, leaf_goal_sink_mask_[lidx].data(), nw);
        if (g >= 0 &&
            (pure_fork_goal_[lidx] ||
             !has_overlap(r_ptr, leaf_cpre_ancestors_[lidx].data(), nw))) {
            std::memset(r_ptr, 0, static_cast<std::size_t>(nw) * sizeof(std::uint64_t));
            r_ptr[g >> 6] |= (1ULL << (g & 63));
            return;
        }
    }
    if (use_sim_prune) {
        // Reduce reachable leaf set to its maximal antichain under exact strict simulation.
        const std::uint64_t* strict_doms = leaf_strict_dominates_[lidx].data();
        for (int w = 0; w < nw; ++w) {
            std::uint64_t bits = r_ptr[w];
            while (bits != 0ULL) {
                const int b = std::countr_zero(bits);
                bits &= (bits - 1ULL);
                const int u = (w << 6) + b;
                if (u >= D) break;
                if (!((r_ptr[w] >> b) & 1ULL)) continue;
                const std::uint64_t* kill = strict_doms + static_cast<std::size_t>(u) * static_cast<std::size_t>(nw);
                for (int kw = 0; kw < nw; ++kw) {
                    r_ptr[kw] &= ~kill[kw];
                }
            }
        }
    }
}

bool DecoupledEngine::run(const WorkingState& ws0,
                          const DecoupledOptions& opts,
                          SearchResult& res) {
    if (goal_conflict_) {
        res.status = SearchStatus::Unsolvable;
        return true;
    }
    if (!active_) return false;
    last_used_two_stage_ = false;
    if (opts.use_v29_dec && has_rev_pres_goals_ && !in_stage2_ && !task_.is_goal(ws0)) {
        if (run_two_stage_rev_goals(ws0, opts, res)) {
            last_used_two_stage_ = true;
            return true;
        }
    }
    return run_core(ws0, opts, res, nullptr);
}

bool DecoupledEngine::run_core(const WorkingState& ws0,
                               const DecoupledOptions& opts,
                               SearchResult& res,
                               std::vector<int>* out_plan_ids,
                               WorkingState* out_best_peel_ws,
                               std::vector<int>* out_best_peel_plan,
                               int* out_best_peel_sq) {
    if (goal_conflict_) {
        res.status = SearchStatus::Unsolvable;
        return true;
    }
    if (!active_) return false;
    last_dom_pruned_ = 0;
    last_peak_cur_bytes_ = 0;
    last_best_goals_ = -1;
    last_best_lm_ = -1;
    last_beat_paused_ = false;
    last_hit_vsize_guard_ = false;
    last_used_paged_heap_ = true;
    last_used_dom_ = false;
    guard_.check_periodic(true);
    const double start_sec = guard_.elapsed_sec();
    if (opts.deadline_sec > 0.0 && start_sec >= opts.deadline_sec) return false;
    if (opts.use_v28_mem && guard_.memory_limit_mb() > 0) {
        const std::size_t pre_mem_lim = guard_.memory_limit_mb() * 1024ULL * 1024ULL;
        if (guard_.current_rss_bytes() >= (pre_mem_lim * 78ULL) / 100ULL ||
            guard_.current_vsize_bytes() >= (pre_mem_lim * 82ULL) / 100ULL) {
            last_hit_vsize_guard_ =
                guard_.current_vsize_bytes() >= (pre_mem_lim * 82ULL) / 100ULL;
            return false;
        }
    }

    const int nb = std::max(0, task_.num_base_facts);
    // Pure-fork tasks run cleaner with pure FF unless fork landmarks are explicitly enabled;
    // mobility/non-fork tasks benefit from dual FF+LM guidance.
    const bool lm_active = opts.use_landmarks && lm_graph_.is_active() &&
                           (opts.allow_fork_landmarks || num_pf_goals_ < 2);
    const std::size_t lmw = lm_active ? lm_graph_.num_words() : 0ULL;

    // Precompute zero-allocation lookup tables for sound static conservation-potential pruning.
    std::vector<std::uint8_t> pot_is_center_var(static_cast<std::size_t>(num_vars_), 0);
    for (int v : center_vars_) {
        if (v >= 0 && v < num_vars_) {
            pot_is_center_var[static_cast<std::size_t>(v)] = 1;
        }
    }
    const bool pot_dec_active = (opts.use_v21_decoupled || opts.use_v22_decoupled) &&
                                potentials_ != nullptr &&
                                potentials_->has_decoupled_static(pot_is_center_var);
    std::vector<int> pot_center_vals;
    std::vector<const std::uint64_t*> pot_leaf_bits;
    std::vector<int> pot_leaf_words;
    std::vector<std::pair<int, int>> pot_single_var_leaves; // (fdr_var, leaf_idx)
    struct PotMvVarSlot {
        int fdr_var = -1;
        int pos_in_leaf = 0;
        int nwords = 0;
        int dom = 0;
        std::size_t buf_off = 0;
    };
    struct PotMvLeafInfo {
        int leaf_idx = -1;
        std::size_t slot_beg = 0;
        std::size_t slot_end = 0;
    };
    std::vector<std::uint64_t> mv_leaf_var_bits_buf;
    std::vector<PotMvVarSlot> pot_mv_var_slots;
    std::vector<PotMvLeafInfo> pot_mv_leaves;
    if (pot_dec_active) {
        pot_center_vals.assign(static_cast<std::size_t>(num_vars_), -1);
        pot_leaf_bits.assign(static_cast<std::size_t>(num_vars_), nullptr);
        pot_leaf_words.assign(static_cast<std::size_t>(num_vars_), 0);
        std::size_t total_mv_words = 0;
        for (int i = 0; i < num_leaves_; ++i) {
            const std::size_t li = static_cast<std::size_t>(i);
            if (leaf_vars_[li].size() == 1) {
                const int lv = leaf_vars_[li][0];
                if (lv >= 0 && lv < num_vars_) {
                    pot_leaf_words[static_cast<std::size_t>(lv)] = leaf_nwords_[li];
                    pot_single_var_leaves.emplace_back(lv, i);
                }
            } else if (opts.use_v23_potentials && leaf_vars_[li].size() > 1 &&
                       leaf_dom_[li] <= kMaxMultiLeafStates) {
                const std::size_t sbeg = pot_mv_var_slots.size();
                for (std::size_t p = 0; p < leaf_vars_[li].size(); ++p) {
                    const int lv = leaf_vars_[li][p];
                    if (lv < 0 || lv >= num_vars_) continue;
                    const int d = std::max(1, fdr_.var_domain_size(lv));
                    const int nw = (d + 63) / 64;
                    pot_mv_var_slots.push_back(
                        PotMvVarSlot{lv, static_cast<int>(p), nw, d, total_mv_words});
                    pot_leaf_words[static_cast<std::size_t>(lv)] = nw;
                    total_mv_words += static_cast<std::size_t>(nw);
                }
                const std::size_t send = pot_mv_var_slots.size();
                if (send > sbeg) {
                    pot_mv_leaves.push_back(PotMvLeafInfo{i, sbeg, send});
                }
            }
        }
        if (total_mv_words > 0) {
            mv_leaf_var_bits_buf.assign(total_mv_words, 0ULL);
            for (const auto& sl : pot_mv_var_slots) {
                pot_leaf_bits[static_cast<std::size_t>(sl.fdr_var)] =
                    mv_leaf_var_bits_buf.data() + sl.buf_off;
            }
        }
    }
    auto fill_pot_state = [&](const std::uint64_t* dec_st) {
        for (int v : center_vars_) {
            pot_center_vals[static_cast<std::size_t>(v)] = read_cv(dec_st, v);
        }
        for (const auto& [lv, li] : pot_single_var_leaves) {
            pot_leaf_bits[static_cast<std::size_t>(lv)] =
                dec_st + c_words_ + leaf_word_off_[static_cast<std::size_t>(li)];
        }
        if (!pot_mv_leaves.empty()) {
            std::fill(mv_leaf_var_bits_buf.begin(), mv_leaf_var_bits_buf.end(), 0ULL);
            for (const auto& mli : pot_mv_leaves) {
                const std::size_t li = static_cast<std::size_t>(mli.leaf_idx);
                const std::uint64_t* rp = dec_st + c_words_ + leaf_word_off_[li];
                const int nw = leaf_nwords_[li];
                const int D = leaf_dom_[li];
                const auto& st_vals = leaf_state_vals_[li];
                for (int w = 0; w < nw; ++w) {
                    std::uint64_t bits = rp[w];
                    while (bits != 0ULL) {
                        const int b = std::countr_zero(bits);
                        bits &= (bits - 1ULL);
                        const int ds_id = (w << 6) + b;
                        if (ds_id >= D) break;
                        const auto& tup = st_vals[static_cast<std::size_t>(ds_id)];
                        for (std::size_t si = mli.slot_beg; si < mli.slot_end; ++si) {
                            const auto& sl = pot_mv_var_slots[si];
                            const int val = tup[static_cast<std::size_t>(sl.pos_in_leaf)];
                            if (val >= 0 && val < sl.dom) {
                                mv_leaf_var_bits_buf[sl.buf_off + static_cast<std::size_t>(val >> 6)] |=
                                    (1ULL << (val & 63));
                            }
                        }
                    }
                }
            }
        }
    };
    auto eval_dec_potentials = [&](const std::uint64_t* dec_st,
                                   int* out_min_slack = nullptr) -> int {
        if (!pot_dec_active) return 0;
        fill_pot_state(dec_st);
        if (opts.use_v22_decoupled) {
            return potentials_->eval_decoupled_resource_lb(
                pot_center_vals.data(), pot_leaf_bits.data(), pot_leaf_words.data(),
                pot_is_center_var, out_min_slack);
        }
        return potentials_->is_decoupled_dead_end(
                   pot_center_vals.data(), pot_leaf_bits.data(), pot_leaf_words.data(),
                   pot_is_center_var)
                   ? -1
                   : 0;
    };

    std::vector<std::uint64_t> fdr_pk0(static_cast<std::size_t>(fdr_.words_per_state()), 0ULL);
    fdr_.pack(ws0, fdr_pk0.data());

    auto lookup_init_leaf_state = [&](int li) -> int {
        const std::size_t lidx = static_cast<std::size_t>(li);
        if (leaf_vars_[lidx].size() == 1) {
            return fdr_.read_var_packed(fdr_pk0.data(), leaf_vars_[lidx][0]);
        }
        std::array<int, kMaxMultiLeafVars> tup{0, 0, 0, 0};
        const int m = static_cast<int>(leaf_vars_[lidx].size());
        for (int k = 0; k < m; ++k) {
            tup[static_cast<std::size_t>(k)] =
                fdr_.read_var_packed(fdr_pk0.data(), leaf_vars_[lidx][static_cast<std::size_t>(k)]);
        }
        auto it = leaf_tuple_to_id_[lidx].find(pack_leaf_tuple(tup, m));
        return (it != leaf_tuple_to_id_[lidx].end()) ? it->second : -1;
    };

    std::vector<std::uint64_t> st0(static_cast<std::size_t>(dec_words_), 0ULL);
    std::vector<std::uint64_t> next_st(static_cast<std::size_t>(dec_words_), 0ULL);

    for (int v : center_vars_) {
        const int val = fdr_.read_var_packed(fdr_pk0.data(), v);
        write_cv(st0.data(), v, val);
    }
    for (int i = 0; i < num_leaves_; ++i) {
        const std::size_t li = static_cast<std::size_t>(i);
        const int init_s = lookup_init_leaf_state(i);
        if (init_s < 0 || init_s >= leaf_dom_[li]) return false;
        std::uint64_t* rp = st0.data() + c_words_ + leaf_word_off_[li];
        rp[init_s >> 6] |= (1ULL << (init_s & 63));
        close_leaf(i, st0.data(), rp, true);
    }

    auto is_dec_goal = [&](const std::uint64_t* dec_st) -> bool {
        for (const auto& gv : center_goal_vars_) {
            if (read_cv(dec_st, gv.var) != gv.val) return false;
        }
        for (const auto& ng : center_neg_goals_) {
            if (read_cv(dec_st, ng.var) == ng.val) return false;
        }
        for (int i = 0; i < num_leaves_; ++i) {
            const std::size_t li = static_cast<std::size_t>(i);
            if (!leaf_has_goal_[li]) continue;
            const std::uint64_t* rp = dec_st + c_words_ + leaf_word_off_[li];
            if (!has_overlap(rp, leaf_goal_mask_[li].data(), leaf_nwords_[li])) {
                return false;
            }
        }
        return true;
    };

    auto count_dec_unsat_goals = [&](const std::uint64_t* dec_st) -> int {
        int unsat = 0;
        for (const auto& gv : center_goal_vars_) {
            if (read_cv(dec_st, gv.var) != gv.val) ++unsat;
        }
        for (const auto& ng : center_neg_goals_) {
            if (read_cv(dec_st, ng.var) == ng.val) ++unsat;
        }
        for (int i = 0; i < num_leaves_; ++i) {
            const std::size_t li = static_cast<std::size_t>(i);
            if (!leaf_has_goal_[li]) continue;
            const std::uint64_t* rp = dec_st + c_words_ + leaf_word_off_[li];
            if (!has_overlap(rp, leaf_goal_mask_[li].data(), leaf_nwords_[li])) {
                ++unsat;
            }
        }
        return unsat;
    };

    auto fill_ws_dec = [&](const std::uint64_t* dec_st, WorkingState& ws) {
        std::fill(ws.words.begin(), ws.words.end(), 0ULL);
        for (int v : center_vars_) {
            const int f = fdr_.var_fact(v, read_cv(dec_st, v));
            if (f >= 0) ws.set(f);
        }
        for (int i = 0; i < num_leaves_; ++i) {
            const std::size_t li = static_cast<std::size_t>(i);
            const std::uint64_t* rp = dec_st + c_words_ + leaf_word_off_[li];
            const int nw = leaf_nwords_[li];
            const int D = leaf_dom_[li];
            if (leaf_vars_[li].size() == 1) {
                const int lv = leaf_vars_[li][0];
                for (int w = 0; w < nw; ++w) {
                    std::uint64_t bits = rp[w];
                    while (bits != 0ULL) {
                        const int b = std::countr_zero(bits);
                        bits &= (bits - 1ULL);
                        const int d = (w << 6) + b;
                        if (d < D) {
                            const int f = fdr_.var_fact(lv, d);
                            if (f >= 0) ws.set(f);
                        }
                    }
                }
            } else {
                const int m = static_cast<int>(leaf_vars_[li].size());
                for (int w = 0; w < nw; ++w) {
                    std::uint64_t bits = rp[w];
                    while (bits != 0ULL) {
                        const int b = std::countr_zero(bits);
                        bits &= (bits - 1ULL);
                        const int s = (w << 6) + b;
                        if (s < D) {
                            const auto& facts = leaf_state_facts_[li][static_cast<std::size_t>(s)];
                            for (int k = 0; k < m; ++k) {
                                const int f = facts[static_cast<std::size_t>(k)];
                                if (f >= 0) ws.set(f);
                            }
                        }
                    }
                }
            }
        }
    };

    StateArena arena(dec_words_);
    PagedVector<SearchNodeMeta> dummy_metas;
    FlatStateHashSet visited(dec_words_, 4096);
    PagedVector<DecNodeMeta> dmetas;
    PagedVector<std::uint64_t> lma;
    std::vector<std::uint64_t> lm_buf(lmw, 0ULL);
    std::vector<std::uint64_t> lm_pbuf(lmw, 0ULL);

    auto lm_alloc = [&]() -> std::uint32_t {
        const std::uint32_t off = static_cast<std::uint32_t>(lma.size());
        for (std::size_t i = 0; i < lmw; ++i) lma.push_back(0ULL);
        return off;
    };

    const bool has_mono = !mono_center_vars_.empty();
    const bool use_dom =
        (total_leaf_words_ <= kMaxDomLeafWords) &&
        !(opts.use_v29_dec && all_leaves_sym_nodom_ && !has_mono);
    bool dom_buckets_active = use_dom;
    last_used_dom_ = use_dom;
    const std::size_t init_bucket_sz =
        opts.use_v22_decoupled
            ? (has_mono ? static_cast<std::size_t>(256) : static_cast<std::size_t>(128))
            : (opts.use_v21_decoupled
                   ? (has_mono ? static_cast<std::size_t>(512) : static_cast<std::size_t>(256))
                   : (has_mono ? kMaxMonoDomBucketSize : kMaxDomBucketSize));
    std::unordered_map<std::uint64_t, std::vector<std::uint32_t>> center_buckets;
    std::unordered_map<std::uint64_t, std::vector<std::uint32_t>> mono_exact_buckets;
    std::size_t center_bucket_entries = 0;
    std::size_t mono_bucket_entries = 0;
    std::size_t dom_pruned = 0;

    auto center_dominated = [&](const std::uint64_t* st, const std::uint64_t* ost) -> bool {
        for (int w = 0; w < c_words_; ++w) {
            if (((st[w] ^ ost[w]) & non_mono_center_mask_[static_cast<std::size_t>(w)]) != 0ULL) {
                return false;
            }
        }
        if (has_mono) {
            for (const auto& mv : mono_center_vars_) {
                const int a = read_cv(ost, mv.var);
                const int b = read_cv(st, mv.var);
                if (a != b && !mv.dominates(a, b)) {
                    return false;
                }
            }
        }
        return true;
    };

    auto leaf_dominated = [&](const std::uint64_t* st, const std::uint64_t* ost) -> bool {
        if (num_pf_goals_ == 0 && num_sim_leaves_ == 0) {
            for (int w = 0; w < total_leaf_words_; ++w) {
                if ((st[c_words_ + w] & ~ost[c_words_ + w]) != 0ULL) return false;
            }
            return true;
        }
        for (int i = 0; i < num_leaves_; ++i) {
            const std::size_t li = static_cast<std::size_t>(i);
            const std::uint64_t* sr = st + c_words_ + leaf_word_off_[li];
            const std::uint64_t* orp = ost + c_words_ + leaf_word_off_[li];
            const int nw = leaf_nwords_[li];
            if (pure_fork_goal_[li]) {
                const std::uint64_t* gm = leaf_goal_sink_mask_[li].data();
                if (has_overlap(orp, gm, nw)) continue;
                if (has_overlap(sr, gm, nw)) return false;
            }
            bool exact_sub = true;
            for (int w = 0; w < nw; ++w) {
                if ((sr[w] & ~orp[w]) != 0ULL) {
                    exact_sub = false;
                    break;
                }
            }
            if (exact_sub) continue;
            if (!leaf_has_sim_[li]) return false;
            const std::uint64_t* sim_by = leaf_sim_by_[li].data();
            const int D = leaf_dom_[li];
            for (int w = 0; w < nw; ++w) {
                std::uint64_t extra = sr[w] & ~orp[w];
                while (extra != 0ULL) {
                    const int b = std::countr_zero(extra);
                    extra &= (extra - 1ULL);
                    const int v = (w << 6) + b;
                    if (v >= D) break;
                    const std::uint64_t* sm =
                        sim_by + static_cast<std::size_t>(v) * static_cast<std::size_t>(nw);
                    bool covered = false;
                    for (int kw = 0; kw < nw; ++kw) {
                        if ((orp[kw] & sm[kw]) != 0ULL) {
                            covered = true;
                            break;
                        }
                    }
                    if (!covered) return false;
                }
            }
        }
        return true;
    };

    auto insert_with_dom = [&](const std::uint64_t* st,
                               const DecNodeMeta& dm,
                               bool check_visited = true)
        -> std::pair<std::uint32_t, bool> {
        // O(1) exact-duplicate check BEFORE scanning dominance buckets
        if (check_visited) {
            const std::uint32_t existing = visited.find(st, arena);
            if (existing != FlatStateHashSet::EMPTY) {
                return {existing, false};
            }
        }
        std::uint64_t ch = 0;
        std::uint64_t eh = 0;
        if (has_mono) {
            eh = hash_exact_leaf_mono_key(st, non_mono_center_mask_.data(), c_words_, total_leaf_words_);
            auto eit = mono_exact_buckets.find(eh);
            if (eit != mono_exact_buckets.end()) {
                for (std::uint32_t old_id : eit->second) {
                    const std::uint64_t* ost = arena.get(old_id);
                    if (std::memcmp(st + c_words_, ost + c_words_,
                                    static_cast<std::size_t>(total_leaf_words_) * sizeof(std::uint64_t)) == 0 &&
                        center_dominated(st, ost)) {
                        ++dom_pruned;
                        return {old_id, false};
                    }
                }
            }
        }
        if (dom_buckets_active) {
            ch = hash_center_words_masked(st, non_mono_center_mask_.data(), c_words_);
            auto it = center_buckets.find(ch);
            if (it != center_buckets.end()) {
                for (std::uint32_t old_id : it->second) {
                    const std::uint64_t* ost = arena.get(old_id);
                    if (center_dominated(st, ost) && leaf_dominated(st, ost)) {
                        ++dom_pruned;
                        return {old_id, false};
                    }
                }
            }
        }
        SearchNodeMeta sm;
        auto [id, ins] = visited.insert_if_absent(st, arena, sm, dummy_metas);
        if (ins) {
            dmetas.push_back(dm);
            if (has_mono) {
                auto& evec = mono_exact_buckets[eh];
                const std::size_t old_sz = evec.size();
                std::size_t ewr = 0;
                for (std::size_t j = 0; j < old_sz; ++j) {
                    const std::uint64_t* ost = arena.get(evec[j]);
                    if (std::memcmp(st + c_words_, ost + c_words_,
                                    static_cast<std::size_t>(total_leaf_words_) * sizeof(std::uint64_t)) == 0 &&
                        center_dominated(ost, st)) {
                        continue;
                    }
                    evec[ewr++] = evec[j];
                }
                evec.resize(ewr);
                if (evec.size() < 16) evec.push_back(id);
                mono_bucket_entries = mono_bucket_entries - old_sz + evec.size();
            }
            if (dom_buckets_active) {
                auto& vec = center_buckets[ch];
                const std::size_t old_sz = vec.size();
                std::size_t wr = 0;
                for (std::size_t j = 0; j < old_sz; ++j) {
                    const std::uint64_t* ost = arena.get(vec[j]);
                    if (center_dominated(ost, st) && leaf_dominated(ost, st)) {
                        continue;
                    }
                    vec[wr++] = vec[j];
                }
                vec.resize(wr);
                const std::size_t cur_max_bucket_sz =
                    (opts.use_v22_decoupled && dom_pruned > 0)
                        ? (has_mono ? static_cast<std::size_t>(512) : static_cast<std::size_t>(256))
                        : init_bucket_sz;
                if (vec.size() < cur_max_bucket_sz) {
                    vec.push_back(id);
                } else if (has_mono && !vec.empty()) {
                    vec[static_cast<std::size_t>(id) % vec.size()] = id;
                }
                center_bucket_entries = center_bucket_entries - old_sz + vec.size();
                if (opts.use_v28_mem && !has_mono && dom_pruned == 0ULL &&
                    center_buckets.size() >= 65536ULL) {
                    std::unordered_map<std::uint64_t, std::vector<std::uint32_t>>().swap(
                        center_buckets);
                    center_bucket_entries = 0ULL;
                    dom_buckets_active = false;
                }
            }
        }
        return {id, ins};
    };

    auto reconstruct_and_verify = [&](std::uint32_t goal_id,
                                      double& out_cost,
                                      bool require_goal = true,
                                      WorkingState* out_end_ws = nullptr) -> std::vector<int> {
        std::vector<std::uint32_t> state_ids;
        std::vector<int> spine_cops;
        for (std::int32_t u = static_cast<std::int32_t>(goal_id);
             u >= 0;
             u = dmetas[static_cast<std::size_t>(u)].parent_id) {
            state_ids.push_back(static_cast<std::uint32_t>(u));
            const int ci = dmetas[static_cast<std::size_t>(u)].cop_idx;
            if (ci >= 0) spine_cops.push_back(ci);
        }
        std::reverse(state_ids.begin(), state_ids.end());
        std::reverse(spine_cops.begin(), spine_cops.end());
        const int T = static_cast<int>(spine_cops.size());

        std::vector<std::vector<int>> step_leaf_ops(static_cast<std::size_t>(T + 1));

        for (int li = 0; li < num_leaves_; ++li) {
            const std::size_t lidx = static_cast<std::size_t>(li);
            const int D = leaf_dom_[lidx];
            const int nw = leaf_nwords_[lidx];
            const bool is_multi = (leaf_vars_[lidx].size() > 1);
            std::vector<std::vector<int>> pval(static_cast<std::size_t>(T + 1),
                                               std::vector<int>(static_cast<std::size_t>(D), -1));
            std::vector<std::vector<int>> pop(static_cast<std::size_t>(T + 1),
                                              std::vector<int>(static_cast<std::size_t>(D), -1));
            std::vector<std::vector<int>> inter_parent;
            std::vector<int> any_valid_pre;
            if (is_multi) {
                inter_parent.assign(static_cast<std::size_t>(T + 1),
                                    std::vector<int>(static_cast<std::size_t>(D), -1));
                any_valid_pre.assign(static_cast<std::size_t>(T + 1), -1);
            }
            std::vector<std::uint64_t> R(static_cast<std::size_t>(nw), 0ULL);

            const int init_s = lookup_init_leaf_state(li);
            if (init_s < 0 || init_s >= D) return {};
            R[static_cast<std::size_t>(init_s >> 6)] |= (1ULL << (init_s & 63));
            close_leaf(li, arena.get(state_ids[0]), R.data(), false, &pval[0], &pop[0]);

            for (int t = 1; t <= T; ++t) {
                const std::size_t ti = static_cast<std::size_t>(t);
                const auto& co = cops_[static_cast<std::size_t>(spine_cops[ti - 1])];
                if (!is_multi) {
                    int req = -1;
                    int eff = -1;
                    for (const auto& lp : co.leaf_pres) if (lp.var == li) req = lp.val;
                    for (const auto& le : co.leaf_effs) if (le.var == li) eff = le.val;
                    if (eff >= 0) {
                        std::fill(R.begin(), R.end(), 0ULL);
                        R[static_cast<std::size_t>(eff >> 6)] |= (1ULL << (eff & 63));
                    } else if (req >= 0) {
                        std::fill(R.begin(), R.end(), 0ULL);
                        R[static_cast<std::size_t>(req >> 6)] |= (1ULL << (req & 63));
                    }
                } else {
                    const MultiLeafTouch* mt = nullptr;
                    for (const auto& m : co.multi_leaf_touches) {
                        if (m.leaf == li) {
                            mt = &m;
                            break;
                        }
                    }
                    if (mt != nullptr) {
                        if (mt->has_eff) {
                            if (mt->full_overwrite_dst >= 0) {
                                const int src0 = find_first_overlap(R.data(), mt->pre_mask.data(), nw);
                                if (src0 < 0) return {};
                                any_valid_pre[ti] = src0;
                                inter_parent[ti][static_cast<std::size_t>(mt->full_overwrite_dst)] = src0;
                                std::fill(R.begin(), R.end(), 0ULL);
                                R[static_cast<std::size_t>(mt->full_overwrite_dst >> 6)] |=
                                    (1ULL << (mt->full_overwrite_dst & 63));
                            } else {
                                std::uint64_t rnext[4] = {0ULL, 0ULL, 0ULL, 0ULL};
                                for (int w = 0; w < nw; ++w) {
                                    std::uint64_t bits =
                                        R[static_cast<std::size_t>(w)] &
                                        mt->pre_mask[static_cast<std::size_t>(w)];
                                    while (bits != 0ULL) {
                                        const int b = std::countr_zero(bits);
                                        bits &= (bits - 1ULL);
                                        const int s = (w << 6) + b;
                                        if (any_valid_pre[ti] < 0) any_valid_pre[ti] = s;
                                        const int dst = mt->eff_map[static_cast<std::size_t>(s)];
                                        if (dst >= 0 && !((rnext[dst >> 6] >> (dst & 63)) & 1ULL)) {
                                            rnext[dst >> 6] |= (1ULL << (dst & 63));
                                            inter_parent[ti][static_cast<std::size_t>(dst)] = s;
                                        }
                                    }
                                }
                                if (find_first_set_bit(rnext, nw) < 0) return {};
                                for (int w = 0; w < nw; ++w) R[static_cast<std::size_t>(w)] = rnext[w];
                            }
                        } else {
                            // Precondition-only touch
                            for (int w = 0; w < nw; ++w) {
                                R[static_cast<std::size_t>(w)] &= mt->pre_mask[static_cast<std::size_t>(w)];
                            }
                            const int src0 = find_first_set_bit(R.data(), nw);
                            if (src0 < 0) return {};
                            any_valid_pre[ti] = src0;
                            for (int w = 0; w < nw; ++w) {
                                std::uint64_t bits = R[static_cast<std::size_t>(w)];
                                while (bits != 0ULL) {
                                    const int b = std::countr_zero(bits);
                                    bits &= (bits - 1ULL);
                                    const int s = (w << 6) + b;
                                    inter_parent[ti][static_cast<std::size_t>(s)] = s;
                                }
                            }
                        }
                    }
                }
                close_leaf(li, arena.get(state_ids[ti]), R.data(), false, &pval[ti], &pop[ti]);
            }

            int need = -1;
            if (require_goal && leaf_has_goal_[lidx]) {
                need = find_first_overlap(R.data(), leaf_goal_mask_[lidx].data(), nw);
                if (need < 0) return {};
            }

            for (int t = T; t >= 0; --t) {
                const std::size_t ti = static_cast<std::size_t>(t);
                if (need >= 0) {
                    std::vector<int> seg;
                    while (need >= 0 && pop[ti][static_cast<std::size_t>(need)] >= 0) {
                        seg.push_back(pop[ti][static_cast<std::size_t>(need)]);
                        const int prev = pval[ti][static_cast<std::size_t>(need)];
                        if (prev == -2) {
                            need = -1;
                            break;
                        }
                        need = prev;
                    }
                    std::reverse(seg.begin(), seg.end());
                    step_leaf_ops[ti].insert(step_leaf_ops[ti].end(), seg.begin(), seg.end());
                }
                if (t > 0) {
                    const auto& co = cops_[static_cast<std::size_t>(spine_cops[ti - 1])];
                    if (!is_multi) {
                        int req = -1;
                        int eff = -1;
                        for (const auto& lp : co.leaf_pres) if (lp.var == li) req = lp.val;
                        for (const auto& le : co.leaf_effs) if (le.var == li) eff = le.val;
                        if (req >= 0) need = req;
                        else if (eff >= 0) need = -1;
                    } else {
                        const MultiLeafTouch* mt = nullptr;
                        for (const auto& m : co.multi_leaf_touches) {
                            if (m.leaf == li) {
                                mt = &m;
                                break;
                            }
                        }
                        if (mt != nullptr) {
                            const int entry = need;
                            if (mt->has_eff) {
                                if (entry >= 0) {
                                    if (!mt->has_pre && mt->full_overwrite_dst >= 0) {
                                        need = -1;
                                    } else {
                                        need = inter_parent[ti][static_cast<std::size_t>(entry)];
                                    }
                                } else {
                                    // Critical soundness case: need < 0, but o_t still has a leaf_pre on li
                                    need = mt->has_pre ? any_valid_pre[ti] : -1;
                                }
                            } else if (mt->has_pre) {
                                // Precondition-only touch: satisfy pre_mask even when need < 0
                                need = (entry >= 0) ? entry : any_valid_pre[ti];
                            }
                        }
                    }
                }
            }
        }

        std::vector<int> plan;
        out_cost = 0.0;
        for (int t = 0; t <= T; ++t) {
            for (int o : step_leaf_ops[static_cast<std::size_t>(t)]) {
                plan.push_back(o);
                out_cost += task_.operators[static_cast<std::size_t>(o)].cost;
            }
            if (t < T) {
                const int co_id =
                    cops_[static_cast<std::size_t>(spine_cops[static_cast<std::size_t>(t)])].op_id;
                plan.push_back(co_id);
                out_cost += task_.operators[static_cast<std::size_t>(co_id)].cost;
            }
        }

        // Mandatory soundness self-verification on concrete initial state
        WorkingState ws_chk = ws0;
        WorkingState ws_nxt(task_.num_facts);
        std::vector<int> fired;
        for (int o : plan) {
            const auto& op = task_.operators[static_cast<std::size_t>(o)];
            if (!task_.is_applicable(op, ws_chk)) return {};
            task_.apply(op, ws_chk, ws_nxt, fired);
            ws_chk.words.swap(ws_nxt.words);
        }
        if (require_goal && !task_.is_goal(ws_chk)) return {};
        if (out_end_ws != nullptr) *out_end_ws = std::move(ws_chk);
        return plan;
    };

    DecNodeMeta rm;
    rm.flags = 1U; // root is immediately expanded
    if (lm_active) rm.lm_off = lm_alloc();
    auto [rid, root_ins] = insert_with_dom(st0.data(), rm);
    (void)root_ins;

    if (is_dec_goal(st0.data())) {
        double cost = 0.0;
        auto plan_ids = reconstruct_and_verify(rid, cost);
        if (!plan_ids.empty() || task_.is_goal(ws0)) {
            res.status = SearchStatus::Solved;
            if (out_plan_ids != nullptr) *out_plan_ids = plan_ids;
            res.plan.clear();
            res.plan.reserve(plan_ids.size());
            for (int o : plan_ids) res.plan.emplace_back(task_.op_name(o));
            res.plan_cost = cost;
            res.phase = "decoupled";
            if (opts.trace) {
                std::cerr << "dec=" << opts.phase_name << " solved(root) len=" << res.plan.size()
                          << " leaves=" << num_leaves_ << "(mv=" << num_multivar_leaves_ << ")"
                          << " elapsed=" << guard_.elapsed_sec() << '\n';
            }
            return true;
        }
        return false;
    }

    WorkingState ws_dec(task_.num_facts);
    std::vector<int> pff;
    std::vector<int> plm;
    std::vector<int> cand_cops;
    std::vector<int> app_cops;
    std::vector<int> app_op_ids;
    std::vector<std::uint32_t> op_pref_tag(task_.operators.size(), 0U);
    std::uint32_t exp_tag = 0;

    int root_min_slack = std::numeric_limits<int>::max();
    const int root_res_lb = eval_dec_potentials(st0.data(), &root_min_slack);
    if (root_res_lb < 0) {
        potentials_->note_pruned();
        res.status = SearchStatus::Unsolvable;
        return true;
    }
    std::vector<std::pair<int, int>> rplan;
    fill_ws_dec(st0.data(), ws_dec);
    const int hv0 = eval_decoupled_ff(ws_dec, st0.data(), pff,
                                      opts.use_v25_decoupled ? &rplan : nullptr);
    if (hv0 < 0) {
        res.status = SearchStatus::Unsolvable;
        return true;
    }
    const bool res_queue_active =
        opts.use_v22_decoupled && pot_dec_active && (root_res_lb > 0) &&
        (!opts.use_v25_decoupled ||
         static_cast<std::int64_t>(root_res_lb) * 20 >= static_cast<std::int64_t>(hv0));
    constexpr int Q_NOV = 6;
    constexpr int Q_TYPE = 7;
    constexpr int kMaxDecQ = 8;
    const int num_q = opts.use_v23_decoupled ? kMaxDecQ : (res_queue_active ? 6 : 4);
    int hlm0 = 0;
    if (lm_active) {
        hlm0 = lm_graph_.evaluate_root_h(ws_dec, lm_buf.data());
        for (std::size_t i = 0; i < lmw; ++i) {
            lma[static_cast<std::size_t>(dmetas[rid].lm_off) + i] = lm_buf[i];
        }
        dmetas[rid].flags |= 4U;
    }

    const std::uint32_t dec_seq_mix = [&]() noexcept -> std::uint32_t {
        if (!opts.use_v27_dec || opts.op_seed == 0ULL) return 0U;
        const std::uint32_t m = static_cast<std::uint32_t>(dec_splitmix64(opts.op_seed));
        return (m != 0U) ? m : 0x9e3779b9U;
    }();
    DecSeqMixScope dec_seq_mix_scope(dec_seq_mix);
    using PQ = PagedMinHeap<LazyDecEdge, LazyDecEdgeCmp>;
    PQ q[kMaxDecQ];
    std::int64_t prio[kMaxDecQ] = {0, 0, 0, 0, 0, 0, 0, 0};
    std::uint32_t seq = 0;
    std::uint32_t eager_seq = 0;
    PagedVector<std::uint8_t> edge_popped;
    const bool peel_active =
        in_stage2_ && opts.use_v29_dec && !lm_active && !center_goal_dtg_dist_.empty();
    std::vector<int> peel_var_weight;
    if (peel_active) {
        peel_var_weight.assign(static_cast<std::size_t>(num_vars_), 1);
        std::vector<std::uint64_t> task_pk0(static_cast<std::size_t>(fdr_.words_per_state()), 0ULL);
        fdr_.pack(task_.initial_state, task_pk0.data());
        for (const auto& gv : center_goal_vars_) {
            if (fdr_.read_var_packed(task_pk0.data(), gv.var) != gv.val) {
                // Protect already-achieved G_new_c goals strongly while top-down peeling G_init_c.
                peel_var_weight[static_cast<std::size_t>(gv.var)] = 64;
            }
        }
    }
    auto eval_peel_sq = [&](const std::uint64_t* dec_st) noexcept -> int {
        int s = 0;
        for (const auto& gv : center_goal_vars_) {
            const std::size_t vi = static_cast<std::size_t>(gv.var);
            const auto& dist = center_goal_dtg_dist_[vi];
            if (dist.empty()) continue;
            const int d = dist[static_cast<std::size_t>(read_cv(dec_st, gv.var))];
            s += peel_var_weight[vi] * d * d;
        }
        return s;
    };
    auto eval_cop_peel_delta = [&](const std::uint64_t* up, int ci) noexcept -> int {
        const auto& co = cops_[static_cast<std::size_t>(ci)];
        int delta = 0;
        for (const auto& ce : co.center_effs) {
            const std::size_t vi = static_cast<std::size_t>(ce.var);
            const auto& dist = center_goal_dtg_dist_[vi];
            if (dist.empty()) continue;
            const int d_old = dist[static_cast<std::size_t>(read_cv(up, ce.var))];
            const int d_new = dist[static_cast<std::size_t>(ce.val)];
            delta += peel_var_weight[vi] * (d_new * d_new - d_old * d_old);
        }
        if (co.has_unprecond_del) {
            const auto& raw_op = task_.operators[static_cast<std::size_t>(co.op_id)];
            for (int df : raw_op.del_effects) {
                if (df >= 0 && df < nb) {
                    const int v = fdr_.fact_to_var(df);
                    const std::size_t vi = static_cast<std::size_t>(v);
                    if (var_is_live_[vi] && var_to_leaf_[vi] < 0 &&
                        !center_goal_dtg_dist_[vi].empty() &&
                        read_cv(up, v) == fdr_.fact_to_val(df) && none_val_[vi] >= 0) {
                        const int d_old = center_goal_dtg_dist_[vi][static_cast<std::size_t>(read_cv(up, v))];
                        const int d_new = center_goal_dtg_dist_[vi][static_cast<std::size_t>(none_val_[vi])];
                        delta += peel_var_weight[vi] * (d_new * d_new - d_old * d_old);
                    }
                }
            }
        }
        return delta;
    };

    int best_ff = hv0;
    int best_lm = hlm0;
    int best_peel_sq = peel_active ? eval_peel_sq(st0.data()) : 0;
    std::uint32_t best_peel_id = rid;
    std::size_t peel_exp_since_improve = 0;
    double last_peel_improve_sec = start_sec;
    int best_dec_goals = count_dec_unsat_goals(st0.data());
    std::vector<int> s2_cdist;
    std::vector<int> s2_cg_q;
    if (peel_active) {
        s2_cdist.assign(static_cast<std::size_t>(num_vars_), 999);
        s2_cg_q.reserve(center_vars_.size());
    }
    auto compute_s2_cdist = [&](const std::uint64_t* dec_st) {
        std::fill(s2_cdist.begin(), s2_cdist.end(), 999);
        s2_cg_q.clear();
        for (const auto& gv : center_goal_vars_) {
            if (read_cv(dec_st, gv.var) != gv.val &&
                s2_cdist[static_cast<std::size_t>(gv.var)] > 0) {
                s2_cdist[static_cast<std::size_t>(gv.var)] = 0;
                s2_cg_q.push_back(gv.var);
            }
        }
        for (std::size_t qi = 0; qi < s2_cg_q.size(); ++qi) {
            const int w = s2_cg_q[qi];
            const int nd = s2_cdist[static_cast<std::size_t>(w)] + 1;
            if (w < 0 || static_cast<std::size_t>(w) >= center_rev_cg_.size()) continue;
            for (int u : center_rev_cg_[static_cast<std::size_t>(w)]) {
                if (s2_cdist[static_cast<std::size_t>(u)] > nd) {
                    s2_cdist[static_cast<std::size_t>(u)] = nd;
                    s2_cg_q.push_back(u);
                }
            }
        }
    };
    int best_res_lb = root_res_lb;
    std::size_t local_expanded = 0;
    std::size_t local_pops = 0;
    std::size_t dead_ends = 0;
    std::size_t exp_since_improve = 0;
    std::size_t plateau_hits = 0;
    std::size_t last_cur_bytes = 0;
    std::size_t peak_cur_bytes = 0;
    bool dropped_edges = false;
    bool beat_paused_flag = false;
    bool hit_vsize_guard_flag = false;
    const bool is_degenerate_1leaf =
        is_mobility_only() && num_pf_goals_ == 0 &&
        mono_center_vars_.empty() && num_sim_leaves_ == 0 &&
        (!opts.use_v29_dec || leaf_op_compression_ratio() < 0.15);

    struct DecDiagGuard {
        DecoupledEngine& self;
        const std::size_t& dom_ref;
        const std::size_t& peak_bytes_ref;
        const int& best_g_ref;
        const int& best_lm_ref;
        const bool& beat_paused_ref;
        const bool& hit_vsize_ref;
        bool lm_on;
        ~DecDiagGuard() noexcept {
            self.last_dom_pruned_ = dom_ref;
            self.last_peak_cur_bytes_ = peak_bytes_ref;
            self.last_best_goals_ = best_g_ref;
            self.last_best_lm_ = lm_on ? best_lm_ref : -1;
            self.last_beat_paused_ = beat_paused_ref;
            self.last_hit_vsize_guard_ = hit_vsize_ref;
        }
    } dec_diag_guard{*this, dom_pruned, peak_cur_bytes, best_dec_goals, best_lm,
                     beat_paused_flag, hit_vsize_guard_flag, lm_active};

    // Lightweight center-state width-1 novelty (Q_NOV) + type-based bucket counts (Q_TYPE)
    constexpr std::size_t kDecNov1ResetBits = (kDecNov1Bits * 40ULL) / 100ULL;
    std::vector<std::uint64_t> dec_nov1;
    std::size_t dec_nov1_set_bits = 0;
    auto mark_dec_nov1 = [&](std::uint64_t idx) noexcept -> bool {
        if (dec_test_and_set_bit(dec_nov1, idx)) {
            ++dec_nov1_set_bits;
            return true;
        }
        return false;
    };
    std::vector<int> cvar_atom_off;
    std::vector<std::uint32_t> type_bucket_cnt;
    if (opts.use_v23_decoupled) {
        dec_nov1.assign(kDecNov1Words, 0ULL);
        cvar_atom_off.assign(static_cast<std::size_t>(num_vars_), 0);
        int coff = 0;
        for (int v : center_vars_) {
            cvar_atom_off[static_cast<std::size_t>(v)] = coff;
            coff += std::max(1, fdr_.var_domain_size(v));
        }
        const std::uint64_t pk0 =
            dec_hash64_2(static_cast<std::uint64_t>(best_dec_goals),
                         lm_active ? static_cast<std::uint64_t>(best_lm) : 0ULL);
        for (int v : center_vars_) {
            const std::uint64_t a =
                static_cast<std::uint64_t>(cvar_atom_off[static_cast<std::size_t>(v)] +
                                           read_cv(st0.data(), v));
            mark_dec_nov1(dec_hash64_2(pk0, a) & kDecNov1Mask);
        }
        type_bucket_cnt.assign(kDecTypeBuckets, 0U);
    }
    const std::size_t esc_bytes =
        dec_nov1.size() * sizeof(std::uint64_t) + type_bucket_cnt.size() * sizeof(std::uint32_t);

    std::vector<std::uint64_t> pot_fdr_packed;
    if (opts.use_v23_potentials && res_queue_active && potentials_ != nullptr) {
        pot_fdr_packed.assign(static_cast<std::size_t>(fdr_.words_per_state()), 0ULL);
    }

    // Scratch for incremental dependent-leaf closure
    std::vector<std::uint32_t> leaf_dirty(static_cast<std::size_t>(num_leaves_), 0U);
    std::uint32_t dirty_tag = 0;
    std::vector<int> dirty_leaves;
    dirty_leaves.reserve(static_cast<std::size_t>(num_leaves_));
    std::vector<int> touched_cvars;
    touched_cvars.reserve(16);

    // Scratch for pre-closure heuristic-only resource scoring and memory throttling
    struct ScoredDecEdge {
        float h1 = 0.0f;
        float h2 = 0.0f;
        int ci = -1;
        bool is_pref = false;
    };
    std::vector<std::pair<int, int>> saved_cvars;
    saved_cvars.reserve(16);
    std::vector<ScoredDecEdge> scored_edges;
    scored_edges.reserve(64);

    double effective_deadline = opts.deadline_sec;
    bool extended = false;
    double last_progress_sec = guard_.elapsed_sec();
    const std::size_t mem_limit_bytes =
        (guard_.memory_limit_mb() > 0) ? (guard_.memory_limit_mb() * 1024ULL * 1024ULL) : (4096ULL << 20);

    auto make_res_key = [](int r_lb, int r_slack, float ff_val) noexcept -> std::pair<float, float> {
        if (r_lb < 0) {
            return {1e9f, ff_val};
        }
        if (r_slack < std::numeric_limits<int>::max() / 2) {
            return {static_cast<float>(r_lb) - 0.5f * static_cast<float>(r_slack),
                    static_cast<float>(r_lb) + 0.001f * ff_val};
        }
        return {static_cast<float>(r_lb), ff_val};
    };

    // Exact decoupled transition + dependent-leaf closure (shared identically by eager & lazy paths)
    auto apply_cop_and_close = [&](const std::uint64_t* up, int cop_idx, std::uint64_t* out_st) {
        const auto& co = cops_[static_cast<std::size_t>(cop_idx)];
        std::memcpy(out_st, up, static_cast<std::size_t>(dec_words_) * sizeof(std::uint64_t));

        if (dirty_tag == std::numeric_limits<std::uint32_t>::max()) {
            std::fill(leaf_dirty.begin(), leaf_dirty.end(), 0U);
            dirty_tag = 0;
        }
        ++dirty_tag;
        dirty_leaves.clear();
        auto mark_leaf_dirty = [&](int li) {
            const std::size_t uli = static_cast<std::size_t>(li);
            if (leaf_dirty[uli] != dirty_tag) {
                leaf_dirty[uli] = dirty_tag;
                dirty_leaves.push_back(li);
            }
        };

        touched_cvars.clear();
        const auto& raw_op = task_.operators[static_cast<std::size_t>(co.op_id)];
        for (int df : raw_op.del_effects) {
            if (df >= 0 && df < nb) {
                const int v = fdr_.fact_to_var(df);
                const std::size_t vi = static_cast<std::size_t>(v);
                if (var_is_live_[vi] && var_to_leaf_[vi] < 0 &&
                    read_cv(up, v) == fdr_.fact_to_val(df) && none_val_[vi] >= 0) {
                    write_cv(out_st, v, none_val_[vi]);
                    touched_cvars.push_back(v);
                }
            }
        }
        for (int af : raw_op.add_effects) {
            if (af >= 0 && af < nb) {
                const int v = fdr_.fact_to_var(af);
                const std::size_t vi = static_cast<std::size_t>(v);
                if (var_is_live_[vi] && var_to_leaf_[vi] < 0) {
                    write_cv(out_st, v, fdr_.fact_to_val(af));
                    touched_cvars.push_back(v);
                }
            }
        }
        for (int v : touched_cvars) {
            const std::size_t vi = static_cast<std::size_t>(v);
            if (read_cv(out_st, v) != read_cv(up, v)) {
                for (int li : cvar_to_dep_leaves_[vi]) {
                    mark_leaf_dirty(li);
                }
            }
        }
        for (const auto& lp : co.leaf_pres) {
            const std::size_t li = static_cast<std::size_t>(lp.var);
            std::uint64_t* rp = out_st + c_words_ + leaf_word_off_[li];
            std::memset(rp, 0, static_cast<std::size_t>(leaf_nwords_[li]) * sizeof(std::uint64_t));
            rp[lp.val >> 6] |= (1ULL << (lp.val & 63));
            mark_leaf_dirty(lp.var);
        }
        for (const auto& le : co.leaf_effs) {
            const std::size_t li = static_cast<std::size_t>(le.var);
            std::uint64_t* rp = out_st + c_words_ + leaf_word_off_[li];
            std::memset(rp, 0, static_cast<std::size_t>(leaf_nwords_[li]) * sizeof(std::uint64_t));
            rp[le.val >> 6] |= (1ULL << (le.val & 63));
            mark_leaf_dirty(le.var);
        }
        for (const auto& mt : co.multi_leaf_touches) {
            const std::size_t li = static_cast<std::size_t>(mt.leaf);
            const int nw = leaf_nwords_[li];
            std::uint64_t* rp = out_st + c_words_ + leaf_word_off_[li];
            if (mt.has_eff) {
                if (mt.full_overwrite_dst >= 0) {
                    std::memset(rp, 0, static_cast<std::size_t>(nw) * sizeof(std::uint64_t));
                    rp[mt.full_overwrite_dst >> 6] |= (1ULL << (mt.full_overwrite_dst & 63));
                } else {
                    std::uint64_t dst_bits[4] = {0ULL, 0ULL, 0ULL, 0ULL};
                    for (int w = 0; w < nw; ++w) {
                        std::uint64_t bits = rp[w] & mt.pre_mask[static_cast<std::size_t>(w)];
                        while (bits != 0ULL) {
                            const int b = std::countr_zero(bits);
                            bits &= (bits - 1ULL);
                            const int s = (w << 6) + b;
                            const int dst = mt.eff_map[static_cast<std::size_t>(s)];
                            if (dst >= 0) {
                                dst_bits[dst >> 6] |= (1ULL << (dst & 63));
                            }
                        }
                    }
                    for (int w = 0; w < nw; ++w) rp[w] = dst_bits[w];
                }
            } else {
                for (int w = 0; w < nw; ++w) rp[w] &= mt.pre_mask[static_cast<std::size_t>(w)];
            }
            mark_leaf_dirty(mt.leaf);
        }
        for (int li : dirty_leaves) {
            close_leaf(li,
                       out_st,
                       out_st + c_words_ + leaf_word_off_[static_cast<std::size_t>(li)],
                       true);
        }
    };

    auto is_cop_applicable = [&](const std::uint64_t* st, int ci) noexcept -> bool {
        const auto& co = cops_[static_cast<std::size_t>(ci)];
        for (const auto& cp : co.center_pres) {
            if (read_cv(st, cp.var) != cp.val) return false;
        }
        for (int nf : co.neg_center_facts) {
            if (nf >= 0 && nf < nb) {
                const int nv_idx = fdr_.fact_to_var(nf);
                if (nv_idx >= 0 && read_cv(st, nv_idx) == fdr_.fact_to_val(nf)) return false;
            }
        }
        for (const auto& lp : co.leaf_pres) {
            const std::uint64_t* rp = st + c_words_ + leaf_word_off_[static_cast<std::size_t>(lp.var)];
            if (!((rp[lp.val >> 6] >> (lp.val & 63)) & 1ULL)) return false;
        }
        for (const auto& mt : co.multi_leaf_touches) {
            if (!mt.has_pre) continue;
            const std::size_t li = static_cast<std::size_t>(mt.leaf);
            const std::uint64_t* rp = st + c_words_ + leaf_word_off_[li];
            if (!has_overlap(rp, mt.pre_mask.data(), leaf_nwords_[li])) return false;
        }
        return true;
    };

    // Helper: returns 0 to continue search, 1 if solved, -1 if plan self-verification failed
    auto expand_lazy = [&](std::uint32_t u,
                           int cur_ff,
                           int cur_lm,
                           int cur_dec_g_u,
                           int cur_res_lb,
                           int cur_min_slack) -> int {
        ++local_expanded;
        ++res.expanded;
        const std::uint64_t* up = arena.get(u);
        generate_center_ops(up, cand_cops);
        app_cops.clear();
        app_op_ids.clear();

        for (int ci : cand_cops) {
            if (!is_cop_applicable(up, ci)) continue;
            app_cops.push_back(ci);
            app_op_ids.push_back(cops_[static_cast<std::size_t>(ci)].op_id);
        }

        ++exp_tag;
        for (int o : pff) op_pref_tag[static_cast<std::size_t>(o)] = exp_tag;
        if (opts.use_v27_dec && opts.use_v23_decoupled &&
            dec_nov1_set_bits > kDecNov1ResetBits) {
            std::fill(dec_nov1.begin(), dec_nov1.end(), 0ULL);
            dec_nov1_set_bits = 0;
        }
        if (lm_active) {
            const std::uint32_t uoff = dmetas[static_cast<std::size_t>(u)].lm_off;
            for (std::size_t i = 0; i < lmw; ++i) {
                lm_pbuf[i] = lma[static_cast<std::size_t>(uoff) + i];
            }
            lm_graph_.collect_preferred_ops(ws_dec, lm_pbuf.data(), &app_op_ids, plm);
            for (int o : plm) op_pref_tag[static_cast<std::size_t>(o)] = exp_tag;
        }
        if (opts.use_v27_dec && opts.op_seed != 0ULL && app_cops.size() > 1ULL) {
            const std::size_t rot = static_cast<std::size_t>(
                dec_hash64_2(opts.op_seed, static_cast<std::uint64_t>(u)) % app_cops.size());
            if (rot != 0ULL) {
                std::rotate(app_cops.begin(),
                            app_cops.begin() + static_cast<std::ptrdiff_t>(rot),
                            app_cops.end());
            }
        }

        const float f_ff = static_cast<float>(cur_ff);
        const float f_lm = static_cast<float>(cur_lm);
        const std::uint32_t child_depth = dmetas[static_cast<std::size_t>(u)].g_depth + 1U;
        const std::uint64_t lm_pk = lm_active ? static_cast<std::uint64_t>(cur_lm) : 0ULL;

        const bool mem_pressure =
            opts.use_v22_decoupled && opts.max_bytes > 0 &&
            last_cur_bytes > (opts.max_bytes * 6ULL) / 10ULL;
        const bool heavy_mem_pressure =
            opts.use_v22_decoupled && opts.max_bytes > 0 &&
            last_cur_bytes > (opts.max_bytes * 8ULL) / 10ULL;

        // Eager low-branching deduplication (v0.23): when app_cops.size() <= 24 and memory < 60%,
        // construct next_st eagerly, deduplicate via visited + dominance + cuts + potentials BEFORE
        // pushing to open lists, and push the concrete deduplicated node_id (cop_idx = -1).
        const bool use_eager =
            opts.use_v23_decoupled &&
            app_cops.size() <= 24ULL &&
            (opts.max_bytes == 0 || last_cur_bytes < (opts.max_bytes * 6ULL) / 10ULL);

        if (use_eager) {
            for (int ci : app_cops) {
                const auto& co = cops_[static_cast<std::size_t>(ci)];
                const bool is_pref = (op_pref_tag[static_cast<std::size_t>(co.op_id)] == exp_tag);
                apply_cop_and_close(arena.get(u), ci, next_st.data());

                if (visited.find(next_st.data(), arena) != FlatStateHashSet::EMPTY) {
                    continue;
                }
                if (!dec_cuts_.empty() && matches_dec_cut(next_st.data())) {
                    ++dead_ends;
                    continue;
                }
                int child_min_slack = std::numeric_limits<int>::max();
                const int child_res_lb = eval_dec_potentials(next_st.data(), &child_min_slack);
                if (child_res_lb < 0) {
                    ++dead_ends;
                    potentials_->note_pruned();
                    continue;
                }

                DecNodeMeta cm;
                cm.parent_id = static_cast<std::int32_t>(u);
                cm.cop_idx = ci;
                cm.g_depth = child_depth;
                cm.res_lb = child_res_lb;
                cm.min_slack = child_min_slack;
                cm.flags = 2U; // res_evaluated, not yet expanded
                auto [cid, ins] = insert_with_dom(next_st.data(), cm, false);
                if (!ins) continue;
                ++res.generated;

                if (is_dec_goal(next_st.data())) {
                    double cost = 0.0;
                    auto plan_ids = reconstruct_and_verify(cid, cost);
                    if (!plan_ids.empty()) {
                        res.status = SearchStatus::Solved;
                        if (out_plan_ids != nullptr) *out_plan_ids = plan_ids;
                        res.plan.clear();
                        res.plan.reserve(plan_ids.size());
                        for (int o : plan_ids) res.plan.emplace_back(task_.op_name(o));
                        res.plan_cost = cost;
                        res.phase = "decoupled";
                        if (opts.trace) {
                            std::cerr << "dec=" << opts.phase_name << " solved strat=" << chosen_strat_
                                      << " leaves=" << num_leaves_ << "(mv=" << num_multivar_leaves_
                                      << ",pf=" << num_pf_goals_
                                      << ",sim=" << num_sim_leaves_ << ",mono=" << mono_center_vars_.size() << ")"
                                      << " csteps=" << cm.g_depth << " len=" << res.plan.size()
                                      << " exp=" << local_expanded << " dom=" << dom_pruned
                                      << " dead=" << dead_ends << " elapsed=" << guard_.elapsed_sec() << '\n';
                        }
                        return 1;
                    }
                    return -1;
                }

                const std::uint32_t s = eager_seq++;
                q[0].push(LazyDecEdge{f_ff, f_lm, s, cid, -1});
                if (is_pref) q[1].push(LazyDecEdge{f_ff, f_lm, s, cid, -1});
                if (lm_active) {
                    q[2].push(LazyDecEdge{f_lm, f_ff, s, cid, -1});
                    if (is_pref) q[3].push(LazyDecEdge{f_lm, f_ff, s, cid, -1});
                } else if (peel_active) {
                    const float f_peel = static_cast<float>(eval_peel_sq(next_st.data()));
                    q[2].push(LazyDecEdge{f_peel, f_ff, s, cid, -1});
                    if (is_pref) q[3].push(LazyDecEdge{f_peel, f_ff, s, cid, -1});
                }
                if (res_queue_active) {
                    const auto rk = make_res_key(child_res_lb, child_min_slack, f_ff);
                    q[4].push(LazyDecEdge{rk.first, rk.second, s, cid, -1});
                    if (is_pref) q[5].push(LazyDecEdge{rk.first, rk.second, s, cid, -1});
                }

                // Q_NOV: center-state width-1 novelty partitioned by (dec_goals, h_lm)
                const int child_dec_g = count_dec_unsat_goals(next_st.data());
                const std::uint64_t npk =
                    dec_hash64_2(static_cast<std::uint64_t>(child_dec_g), lm_pk);
                bool w1 = false;
                if (child_dec_g != cur_dec_g_u) {
                    const std::size_t scan_lim = std::min<std::size_t>(center_vars_.size(), 512ULL);
                    for (std::size_t vi = 0; vi < scan_lim; ++vi) {
                        const int v = center_vars_[vi];
                        const std::uint64_t a =
                            static_cast<std::uint64_t>(cvar_atom_off[static_cast<std::size_t>(v)] +
                                                       read_cv(next_st.data(), v));
                        if (mark_dec_nov1(dec_hash64_2(npk, a) & kDecNov1Mask)) {
                            w1 = true;
                        }
                    }
                } else {
                    const std::uint64_t* par_p = arena.get(u);
                    for (int v : touched_cvars) {
                        const int nv = read_cv(next_st.data(), v);
                        if (nv != read_cv(par_p, v)) {
                            const std::uint64_t a =
                                static_cast<std::uint64_t>(cvar_atom_off[static_cast<std::size_t>(v)] + nv);
                            if (mark_dec_nov1(dec_hash64_2(npk, a) & kDecNov1Mask)) {
                                w1 = true;
                            }
                        }
                    }
                }
                if (w1) {
                    q[Q_NOV].push(LazyDecEdge{static_cast<float>(child_dec_g), f_ff + f_lm, s, cid, -1});
                }

                // Q_TYPE: uniform type-based exploration over (h_ff, g_depth)
                const std::size_t tb = static_cast<std::size_t>(
                    dec_hash64_2(static_cast<std::uint64_t>(cur_ff),
                                 static_cast<std::uint64_t>(child_depth)) &
                    kDecTypeMask);
                const std::uint32_t b_cnt = type_bucket_cnt[tb]++;
                q[Q_TYPE].push(LazyDecEdge{
                    static_cast<float>(b_cnt),
                    f_ff + 0.01f * static_cast<float>(child_depth),
                    s, cid, -1});
            }
            return 0;
        }

        const bool has_alt_q =
            !q[0].empty() || !q[1].empty() || (lm_active && !q[3].empty()) ||
            (res_queue_active && (!q[4].empty() || !q[5].empty()));
        const bool throttle_non_pref = mem_pressure && app_cops.size() > 32ULL && has_alt_q;
        const std::size_t non_pref_cap = heavy_mem_pressure ? 8ULL : 32ULL;

        if (peel_active) {
            compute_s2_cdist(up);
        }
        auto push_lazy_escape = [&](int ci, std::uint32_t s) {
            if (!opts.use_v23_decoupled) return;
            const auto& co = cops_[static_cast<std::size_t>(ci)];
            const std::uint64_t npk =
                peel_active
                    ? dec_hash64_2(static_cast<std::uint64_t>(cur_dec_g_u),
                                   static_cast<std::uint64_t>(cur_ff))
                    : dec_hash64_2(static_cast<std::uint64_t>(cur_dec_g_u), lm_pk);
            bool w1 = false;
            int min_cd = 999;
            for (const auto& ce : co.center_effs) {
                if (ce.val != read_cv(up, ce.var)) {
                    if (peel_active) {
                        const int cd = s2_cdist[static_cast<std::size_t>(ce.var)];
                        if (cd < min_cd) min_cd = cd;
                    }
                    const std::uint64_t a =
                        static_cast<std::uint64_t>(cvar_atom_off[static_cast<std::size_t>(ce.var)] + ce.val);
                    if (mark_dec_nov1(dec_hash64_2(npk, a) & kDecNov1Mask)) {
                        w1 = true;
                    }
                }
            }
            if (co.has_unprecond_del) {
                const auto& raw_op = task_.operators[static_cast<std::size_t>(co.op_id)];
                for (int df : raw_op.del_effects) {
                    if (df >= 0 && df < nb) {
                        const int v = fdr_.fact_to_var(df);
                        const std::size_t vi = static_cast<std::size_t>(v);
                        if (var_is_live_[vi] && var_to_leaf_[vi] < 0 &&
                            read_cv(up, v) == fdr_.fact_to_val(df) && none_val_[vi] >= 0) {
                            if (peel_active && s2_cdist[vi] < min_cd) min_cd = s2_cdist[vi];
                            const std::uint64_t a =
                                static_cast<std::uint64_t>(cvar_atom_off[vi] + none_val_[vi]);
                            if (mark_dec_nov1(dec_hash64_2(npk, a) & kDecNov1Mask)) {
                                w1 = true;
                            }
                        }
                    }
                }
            }
            if (w1) {
                if (peel_active) {
                    const float h2_s2 = static_cast<float>(min_cd) +
                                        0.001f * static_cast<float>(std::min<std::uint32_t>(child_depth, 50000U));
                    q[Q_NOV].push(LazyDecEdge{f_ff, h2_s2, s, u, ci});
                } else {
                    q[Q_NOV].push(LazyDecEdge{static_cast<float>(cur_dec_g_u), f_ff + f_lm, s, u, ci});
                }
            }
            const std::size_t tb = static_cast<std::size_t>(
                dec_hash64_2(static_cast<std::uint64_t>(cur_ff),
                             static_cast<std::uint64_t>(child_depth)) &
                kDecTypeMask);
            const std::uint32_t b_cnt = type_bucket_cnt[tb]++;
            if (!mem_pressure || b_cnt < 4U) {
                q[Q_TYPE].push(LazyDecEdge{
                    static_cast<float>(b_cnt),
                    f_ff + 0.01f * static_cast<float>(child_depth),
                    s, u, ci});
            }
        };

        if (res_queue_active) {
            fill_pot_state(up);
            const auto par_key = make_res_key(cur_res_lb, cur_min_slack, f_ff);
            const bool filter_pure_transfer =
                opts.use_v23_potentials && potentials_ != nullptr && app_cops.size() > 64ULL;
            if (filter_pure_transfer) {
                fdr_.pack(ws_dec, pot_fdr_packed.data());
            }
            auto is_deferrable_pt = [&](int op_id, bool is_pref) noexcept -> bool {
                if (!filter_pure_transfer || is_pref) return false;
                if (!potentials_->is_pure_transfer_op(op_id)) return false;
                const int dv = potentials_->pure_transfer_dst_var(op_id);
                if (dv < 0 || dv >= num_vars_ || !pot_is_center_var[static_cast<std::size_t>(dv)]) {
                    return false;
                }
                return potentials_->pure_transfer_dst_height(op_id, pot_fdr_packed.data()) > 0;
            };
            std::size_t eff_app_cops = app_cops.size();
            if (filter_pure_transfer) {
                eff_app_cops = 0;
                for (int ci : app_cops) {
                    const int oid = cops_[static_cast<std::size_t>(ci)].op_id;
                    const bool is_pref = (op_pref_tag[static_cast<std::size_t>(oid)] == exp_tag);
                    if (!is_deferrable_pt(oid, is_pref)) {
                        ++eff_app_cops;
                    }
                }
            }
            const bool eval_all_edges = (eff_app_cops <= 512ULL);
            scored_edges.clear();
            scored_edges.reserve(app_cops.size());

            for (int ci : app_cops) {
                const auto& co = cops_[static_cast<std::size_t>(ci)];
                const bool is_pref = (op_pref_tag[static_cast<std::size_t>(co.op_id)] == exp_tag);
                const bool skip_pt = is_deferrable_pt(co.op_id, is_pref);
                std::pair<float, float> rk = par_key;
                if (!skip_pt && (eval_all_edges || is_pref)) {
                    // Pre-closure heuristic-only evaluation (NEVER prune here, since close_leaf
                    // may satisfy leaf goals/deadlines after center transition!).
                    saved_cvars.clear();
                    if (co.has_unprecond_del) {
                        const auto& raw_op = task_.operators[static_cast<std::size_t>(co.op_id)];
                        for (int df : raw_op.del_effects) {
                            if (df >= 0 && df < nb) {
                                const int v = fdr_.fact_to_var(df);
                                const std::size_t vi = static_cast<std::size_t>(v);
                                if (var_is_live_[vi] && var_to_leaf_[vi] < 0 &&
                                    pot_center_vals[vi] == fdr_.fact_to_val(df) && none_val_[vi] >= 0) {
                                    saved_cvars.emplace_back(v, pot_center_vals[vi]);
                                    pot_center_vals[vi] = none_val_[vi];
                                }
                            }
                        }
                    }
                    for (const auto& ce : co.center_effs) {
                        const std::size_t vi = static_cast<std::size_t>(ce.var);
                        saved_cvars.emplace_back(ce.var, pot_center_vals[vi]);
                        pot_center_vals[vi] = ce.val;
                    }
                    int e_slack = std::numeric_limits<int>::max();
                    const int e_lb = potentials_->eval_decoupled_resource_lb(
                        pot_center_vals.data(), pot_leaf_bits.data(), pot_leaf_words.data(),
                        pot_is_center_var, &e_slack);
                    for (int k = static_cast<int>(saved_cvars.size()) - 1; k >= 0; --k) {
                        const auto& sv = saved_cvars[static_cast<std::size_t>(k)];
                        pot_center_vals[static_cast<std::size_t>(sv.first)] = sv.second;
                    }
                    rk = make_res_key(e_lb, e_slack, f_ff);
                }
                scored_edges.push_back(ScoredDecEdge{rk.first, rk.second, ci, is_pref});
            }

            if (throttle_non_pref) {
                auto mid = std::partition(scored_edges.begin(), scored_edges.end(),
                                          [](const ScoredDecEdge& se) { return se.is_pref; });
                const std::size_t np_cnt = static_cast<std::size_t>(scored_edges.end() - mid);
                if (np_cnt > non_pref_cap) {
                    auto cut = mid + static_cast<std::ptrdiff_t>(non_pref_cap);
                    std::nth_element(mid, cut, scored_edges.end(),
                                     [](const ScoredDecEdge& a, const ScoredDecEdge& b) {
                                         if (a.h1 != b.h1) return a.h1 < b.h1;
                                         return a.h2 < b.h2;
                                     });
                    scored_edges.erase(cut, scored_edges.end());
                    dropped_edges = true;
                }
            }

            std::size_t emitted_in_exp = 0;
            for (const auto& se : scored_edges) {
                if (opts.use_v28_mem && guard_.memory_limit_mb() > 0 &&
                    ((++emitted_in_exp) & 255ULL) == 0ULL &&
                    (guard_.current_rss_bytes() >= (mem_limit_bytes * 78ULL) / 100ULL ||
                     guard_.current_vsize_bytes() >= (mem_limit_bytes * 82ULL) / 100ULL)) {
                    dropped_edges = true;
                    hit_vsize_guard_flag =
                        guard_.current_vsize_bytes() >= (mem_limit_bytes * 82ULL) / 100ULL;
                    return -1;
                }
                const std::uint32_t s = seq++;
                edge_popped.push_back(0U);
                if (!heavy_mem_pressure || se.is_pref || q[0].empty()) {
                    q[0].push(LazyDecEdge{f_ff, f_lm, s, u, se.ci});
                }
                if (se.is_pref) q[1].push(LazyDecEdge{f_ff, f_lm, s, u, se.ci});
                if (lm_active) {
                    if (!mem_pressure || se.is_pref) {
                        q[2].push(LazyDecEdge{f_lm, f_ff, s, u, se.ci});
                    }
                    if (se.is_pref) q[3].push(LazyDecEdge{f_lm, f_ff, s, u, se.ci});
                }
                q[4].push(LazyDecEdge{se.h1, se.h2, s, u, se.ci});
                if (se.is_pref) q[5].push(LazyDecEdge{se.h1, se.h2, s, u, se.ci});
                push_lazy_escape(se.ci, s);
            }
            return 0;
        }

        const int cur_peel_sq_u = peel_active ? eval_peel_sq(up) : 0;
        std::size_t non_pref_emitted = 0;
        std::size_t emitted_in_exp = 0;
        for (int ci : app_cops) {
            const auto& co = cops_[static_cast<std::size_t>(ci)];
            const bool is_pref = (op_pref_tag[static_cast<std::size_t>(co.op_id)] == exp_tag);
            if (!is_pref && throttle_non_pref) {
                if (non_pref_emitted >= non_pref_cap) {
                    dropped_edges = true;
                    continue;
                }
                ++non_pref_emitted;
            }
            if (opts.use_v28_mem && guard_.memory_limit_mb() > 0 &&
                ((++emitted_in_exp) & 255ULL) == 0ULL &&
                (guard_.current_rss_bytes() >= (mem_limit_bytes * 78ULL) / 100ULL ||
                 guard_.current_vsize_bytes() >= (mem_limit_bytes * 82ULL) / 100ULL)) {
                dropped_edges = true;
                hit_vsize_guard_flag =
                    guard_.current_vsize_bytes() >= (mem_limit_bytes * 82ULL) / 100ULL;
                return -1;
            }
            const std::uint32_t s = seq++;
            edge_popped.push_back(0U);
            q[0].push(LazyDecEdge{f_ff, f_lm, s, u, ci});
            if (is_pref) q[1].push(LazyDecEdge{f_ff, f_lm, s, u, ci});
            if (lm_active) {
                if (!mem_pressure || is_pref) {
                    q[2].push(LazyDecEdge{f_lm, f_ff, s, u, ci});
                }
                if (is_pref) q[3].push(LazyDecEdge{f_lm, f_ff, s, u, ci});
            } else if (peel_active) {
                const float f_peel =
                    static_cast<float>(cur_peel_sq_u + eval_cop_peel_delta(up, ci));
                if (!mem_pressure || is_pref) {
                    q[2].push(LazyDecEdge{f_peel, f_ff, s, u, ci});
                }
                if (is_pref) q[3].push(LazyDecEdge{f_peel, f_ff, s, u, ci});
            }
            push_lazy_escape(ci, s);
        }
        return 0;
    };

    // Buffered YAHSP-style Decoupled Relaxed-Plan Lookahead (v25):
    // Extracts multi-layer center ops from the relaxed plan, greedily simulates up to 16 steps
    // using exact apply_cop_and_close with zero intermediate RPG calls, evaluates the endpoint
    // once, discards dead-end or non-improving trajectories cleanly without polluting visited/queues,
    // gates off on conservation-potential or dead-end-rich landscapes, and commits verified
    // improving trajectories without stealing best_ff/best_lm preferred-queue boosts.
    std::vector<int> op_to_cop;
    WorkingState la_ws(opts.use_v25_decoupled ? task_.num_facts : 0);
    std::vector<std::uint64_t> la_cur_st;
    std::vector<std::uint64_t> la_cand_st;
    std::vector<std::pair<int, int>> la_rplan;
    std::vector<std::uint8_t> la_used;
    std::vector<int> la_trace_cops;
    std::vector<int> la_trace_res_lb;
    std::vector<int> la_trace_slack;
    std::vector<std::uint64_t> la_trace_states;
    std::vector<int> la_cand_pff;
    std::vector<std::uint64_t> la_trace_lm_words;
    std::vector<int> la_trace_hlm;
    std::size_t la_stride = 8;
    std::size_t la_exp_since = 0;
    std::size_t la_stall_streak = 0;
    std::size_t la_jumps = 0;
    std::size_t la_steps_total = 0;
    if (opts.use_v25_decoupled && !cops_.empty()) {
        op_to_cop.assign(task_.operators.size(), -1);
        for (int ci = 0; ci < static_cast<int>(cops_.size()); ++ci) {
            const int oid = cops_[static_cast<std::size_t>(ci)].op_id;
            if (oid >= 0 && static_cast<std::size_t>(oid) < op_to_cop.size()) {
                op_to_cop[static_cast<std::size_t>(oid)] = ci;
            }
        }
        la_cur_st.assign(static_cast<std::size_t>(dec_words_), 0ULL);
        la_cand_st.assign(static_cast<std::size_t>(dec_words_), 0ULL);
        la_trace_cops.reserve(16);
        la_trace_res_lb.reserve(16);
        la_trace_slack.reserve(16);
        la_trace_states.reserve(static_cast<std::size_t>(dec_words_) * 16ULL);
        if (lm_active) {
            la_trace_lm_words.reserve(lmw * 16ULL);
            la_trace_hlm.reserve(16);
        }
    }

    auto la_landscape_safe = [&]() noexcept -> bool {
        if (!opts.use_v25_decoupled || pot_dec_active) return false;
        if (dead_ends > 0 && dead_ends * 10ULL > local_expanded + 16ULL) return false;
        return true;
    };

    auto try_dec_lookahead = [&](std::uint32_t start_id,
                                 int start_ff,
                                 int start_lm,
                                 int start_dec_g,
                                 const std::vector<std::pair<int, int>>& start_rplan) -> int {
        if (!la_landscape_safe() || op_to_cop.empty() || start_rplan.empty()) return 0;
        constexpr int kMaxLaSteps = 16;
        const std::size_t max_plan_rules = peel_active ? 128ULL : 64ULL;
        const std::size_t scan_window = peel_active ? 128ULL : 32ULL;

        la_rplan = start_rplan;
        const std::size_t n_la = std::min<std::size_t>(la_rplan.size(), max_plan_rules);
        auto rp_less = [](const std::pair<int, int>& a, const std::pair<int, int>& b) noexcept {
            return (a.first != b.first) ? (a.first < b.first) : (a.second < b.second);
        };
        if (la_rplan.size() > n_la) {
            std::partial_sort(la_rplan.begin(),
                              la_rplan.begin() + static_cast<std::ptrdiff_t>(n_la),
                              la_rplan.end(), rp_less);
            la_rplan.resize(n_la);
        } else {
            std::sort(la_rplan.begin(), la_rplan.end(), rp_less);
        }

        la_used.assign(n_la, 0U);
        la_trace_cops.clear();
        la_trace_res_lb.clear();
        la_trace_slack.clear();
        la_trace_states.clear();

        const std::size_t st_bytes =
            static_cast<std::size_t>(dec_words_) * sizeof(std::uint64_t);
        std::memcpy(la_cur_st.data(), arena.get(start_id), st_bytes);
        const int start_peel_sq = peel_active ? eval_peel_sq(la_cur_st.data()) : 0;

        int steps = 0;
        std::size_t scan_start = 0;
        bool hit_dead_end = false;

        while (steps < kMaxLaSteps && scan_start < n_la) {
            if ((steps & 3) == 0) {
                guard_.check_periodic();
                if (opts.deadline_sec > 0.0 && guard_.elapsed_sec() >= effective_deadline) break;
                const std::size_t la_bytes =
                    arena.bytes_used() + visited.bytes_used() + dmetas.bytes_used() +
                    lma.bytes_used() + esc_bytes;
                if ((opts.max_bytes > 0 && la_bytes >= (opts.max_bytes * 85ULL) / 100ULL) ||
                    (guard_.memory_limit_mb() > 0 &&
                     guard_.current_vsize_bytes() >= (mem_limit_bytes * 78ULL) / 100ULL)) {
                    break;
                }
            }
            while (scan_start < n_la && la_used[scan_start]) ++scan_start;
            if (scan_start >= n_la) break;

            int chosen_idx = -1;
            int chosen_ci = -1;
            int best_peel_delta = 0; // Under peel_active, only take strictly peeling steps (pd < 0).
            const std::size_t scan_lim = std::min<std::size_t>(n_la, scan_start + scan_window);
            for (std::size_t i = scan_start; i < scan_lim; ++i) {
                if (la_used[i]) continue;
                const std::size_t ridx = static_cast<std::size_t>(la_rplan[i].second);
                const int cbeg = rpg_rule_cops_off_[ridx];
                const int cend = std::min(rpg_rule_cops_off_[ridx + 1], cbeg + 4);
                for (int k = cbeg; k < cend; ++k) {
                    const int op_id = rpg_rule_cops_dat_[static_cast<std::size_t>(k)];
                    if (op_id < 0 || static_cast<std::size_t>(op_id) >= op_to_cop.size()) continue;
                    const int ci = op_to_cop[static_cast<std::size_t>(op_id)];
                    if (ci >= 0 && is_cop_applicable(la_cur_st.data(), ci)) {
                        if (peel_active) {
                            const int pd = eval_cop_peel_delta(la_cur_st.data(), ci);
                            if (pd < best_peel_delta) {
                                best_peel_delta = pd;
                                chosen_idx = static_cast<int>(i);
                                chosen_ci = ci;
                            }
                        } else {
                            chosen_idx = static_cast<int>(i);
                            chosen_ci = ci;
                            break;
                        }
                    }
                }
                if (!peel_active && chosen_idx >= 0) break;
            }
            if (chosen_idx < 0) break;

            la_used[static_cast<std::size_t>(chosen_idx)] = 1U;
            apply_cop_and_close(la_cur_st.data(), chosen_ci, la_cand_st.data());

            if (!dec_cuts_.empty() && matches_dec_cut(la_cand_st.data())) {
                ++dead_ends;
                hit_dead_end = true;
                break;
            }
            int cand_slack = std::numeric_limits<int>::max();
            const int cand_res_lb = eval_dec_potentials(la_cand_st.data(), &cand_slack);
            if (cand_res_lb < 0) {
                ++dead_ends;
                potentials_->note_pruned();
                hit_dead_end = true;
                break;
            }

            if (is_dec_goal(la_cand_st.data())) {
                std::uint32_t cur_parent = start_id;
                std::uint32_t cur_depth = dmetas[static_cast<std::size_t>(start_id)].g_depth;
                for (int si = 0; si < steps; ++si) {
                    DecNodeMeta im;
                    im.parent_id = static_cast<std::int32_t>(cur_parent);
                    im.cop_idx = la_trace_cops[static_cast<std::size_t>(si)];
                    im.g_depth = cur_depth + 1U;
                    im.res_lb = la_trace_res_lb[static_cast<std::size_t>(si)];
                    im.min_slack = la_trace_slack[static_cast<std::size_t>(si)];
                    im.flags = 2U;
                    const std::uint64_t* sp =
                        la_trace_states.data() +
                        static_cast<std::size_t>(si) * static_cast<std::size_t>(dec_words_);
                    cur_parent = arena.push_state(sp);
                    dmetas.push_back(im);
                    ++cur_depth;
                    ++res.generated;
                }
                DecNodeMeta gm;
                gm.parent_id = static_cast<std::int32_t>(cur_parent);
                gm.cop_idx = chosen_ci;
                gm.g_depth = cur_depth + 1U;
                gm.res_lb = cand_res_lb;
                gm.min_slack = cand_slack;
                gm.flags = 2U;
                const std::uint32_t goal_cid = arena.push_state(la_cand_st.data());
                dmetas.push_back(gm);
                ++res.generated;
                double cost = 0.0;
                auto plan_ids = reconstruct_and_verify(goal_cid, cost);
                if (!plan_ids.empty()) {
                    res.status = SearchStatus::Solved;
                    if (out_plan_ids != nullptr) *out_plan_ids = plan_ids;
                    res.plan.clear();
                    res.plan.reserve(plan_ids.size());
                    for (int o : plan_ids) res.plan.emplace_back(task_.op_name(o));
                    res.plan_cost = cost;
                    res.phase = "decoupled";
                    if (opts.trace) {
                        std::cerr << "dec=" << opts.phase_name << " solved(la) strat=" << chosen_strat_
                                  << " leaves=" << num_leaves_ << "(mv=" << num_multivar_leaves_
                                  << ",pf=" << num_pf_goals_
                                  << ",sim=" << num_sim_leaves_ << ",mono=" << mono_center_vars_.size() << ")"
                                  << " csteps=" << gm.g_depth << " len=" << res.plan.size()
                                  << " exp=" << local_expanded << " dom=" << dom_pruned
                                  << " dead=" << dead_ends << " la_jumps=" << (la_jumps + 1)
                                  << " la_steps=" << (la_steps_total + static_cast<std::size_t>(steps + 1))
                                  << " elapsed=" << guard_.elapsed_sec() << '\n';
                    }
                    return 1;
                }
                return -1;
            }

            if (visited.find(la_cand_st.data(), arena) != FlatStateHashSet::EMPTY) {
                break;
            }
            bool in_trace = (std::memcmp(la_cand_st.data(), arena.get(start_id), st_bytes) == 0);
            for (int ti = 0; ti < steps && !in_trace; ++ti) {
                const std::uint64_t* tp =
                    la_trace_states.data() +
                    static_cast<std::size_t>(ti) * static_cast<std::size_t>(dec_words_);
                if (std::memcmp(la_cand_st.data(), tp, st_bytes) == 0) {
                    in_trace = true;
                }
            }
            if (in_trace) break;

            la_trace_cops.push_back(chosen_ci);
            la_trace_res_lb.push_back(cand_res_lb);
            la_trace_slack.push_back(cand_slack);
            la_trace_states.insert(la_trace_states.end(),
                                   la_cand_st.data(),
                                   la_cand_st.data() + dec_words_);
            la_cur_st.swap(la_cand_st);
            ++steps;
        }

        auto note_la_stall = [&]() {
            ++la_stall_streak;
            if (la_stall_streak >= 4 && la_stride < 128ULL) {
                la_stride = std::min<std::size_t>(128ULL, la_stride * 2ULL);
            }
        };

        if (steps < 2 || hit_dead_end) {
            note_la_stall();
            return 0;
        }

        // Evaluate endpoint once before committing anything
        fill_ws_dec(la_cur_st.data(), la_ws);
        const int end_ff = eval_decoupled_ff(la_ws, la_cur_st.data(), la_cand_pff, nullptr);
        if (end_ff < 0) {
            ++dead_ends;
            note_la_stall();
            return 0;
        }
        const int end_dec_g = count_dec_unsat_goals(la_cur_st.data());
        const int end_peel_sq = peel_active ? eval_peel_sq(la_cur_st.data()) : 0;
        const bool imp_peel_e = peel_active && (end_peel_sq < start_peel_sq);
        if (end_ff > start_ff && end_dec_g >= start_dec_g && !imp_peel_e) {
            note_la_stall();
            return 0;
        }
        if (!lm_active && end_ff >= start_ff && end_dec_g >= start_dec_g && !imp_peel_e) {
            note_la_stall();
            return 0;
        }

        int end_lm = 0;
        if (lm_active) {
            la_trace_lm_words.resize(static_cast<std::size_t>(steps) * lmw);
            la_trace_hlm.resize(static_cast<std::size_t>(steps));
            const std::uint32_t root_lm_off = dmetas[static_cast<std::size_t>(start_id)].lm_off;
            for (int si = 0; si < steps; ++si) {
                const std::uint64_t* sp =
                    la_trace_states.data() +
                    static_cast<std::size_t>(si) * static_cast<std::size_t>(dec_words_);
                const std::uint64_t* par_lm_ptr =
                    (si == 0)
                        ? &lma[static_cast<std::size_t>(root_lm_off)]
                        : &la_trace_lm_words[static_cast<std::size_t>(si - 1) * lmw];
                std::uint64_t* cur_lm_ptr =
                    &la_trace_lm_words[static_cast<std::size_t>(si) * lmw];
                fill_ws_dec(sp, la_ws);
                la_trace_hlm[static_cast<std::size_t>(si)] =
                    lm_graph_.evaluate_h(la_ws, par_lm_ptr, cur_lm_ptr);
            }
            end_lm = la_trace_hlm[static_cast<std::size_t>(steps - 1)];
            if (end_ff >= start_ff && end_dec_g >= start_dec_g && end_lm >= start_lm) {
                note_la_stall();
                return 0;
            }
        }

        const bool imp_ff_e = (end_ff < start_ff) || (end_dec_g < start_dec_g);
        const bool imp_lm_e = lm_active && ((end_lm < start_lm) || (end_dec_g < start_dec_g));

        // Commit verified strictly-improving trace cleanly into visited/arena/open queues
        std::uint32_t cur_parent = start_id;
        std::uint32_t cur_depth = dmetas[static_cast<std::size_t>(start_id)].g_depth;
        const float inter_ff = static_cast<float>(start_ff) + 1.0f;
        const float inter_lm = static_cast<float>(start_lm);
        bool committed_endpoint = false;

        for (int si = 0; si < steps; ++si) {
            const bool is_end = (si + 1 == steps);
            const std::uint64_t* sp =
                la_trace_states.data() +
                static_cast<std::size_t>(si) * static_cast<std::size_t>(dec_words_);
            DecNodeMeta cm;
            cm.parent_id = static_cast<std::int32_t>(cur_parent);
            cm.cop_idx = la_trace_cops[static_cast<std::size_t>(si)];
            cm.g_depth = cur_depth + 1U;
            cm.res_lb = la_trace_res_lb[static_cast<std::size_t>(si)];
            cm.min_slack = la_trace_slack[static_cast<std::size_t>(si)];
            cm.flags = static_cast<std::uint8_t>(2U | (lm_active ? 4U : 0U));
            auto [new_cid, ins] = insert_with_dom(sp, cm, false);
            if (!ins) break;
            ++res.generated;

            if (lm_active) {
                const std::uint32_t poff = dmetas[static_cast<std::size_t>(cur_parent)].lm_off;
                const std::uint64_t* cur_lm_ptr =
                    &la_trace_lm_words[static_cast<std::size_t>(si) * lmw];
                bool same_lm = true;
                for (std::size_t w = 0; w < lmw; ++w) {
                    if (cur_lm_ptr[w] != lma[static_cast<std::size_t>(poff) + w]) {
                        same_lm = false;
                        break;
                    }
                }
                if (same_lm) {
                    dmetas[static_cast<std::size_t>(new_cid)].lm_off = poff;
                } else {
                    const std::uint32_t off = lm_alloc();
                    for (std::size_t w = 0; w < lmw; ++w) {
                        lma[static_cast<std::size_t>(off) + w] = cur_lm_ptr[w];
                    }
                    dmetas[static_cast<std::size_t>(new_cid)].lm_off = off;
                }
            }

            const std::uint32_t s = eager_seq++;
            if (!is_end) {
                q[0].push(LazyDecEdge{inter_ff, inter_lm, s, new_cid, -1});
            } else {
                committed_endpoint = true;
                const float f_ff_e = static_cast<float>(end_ff);
                const float f_lm_e = static_cast<float>(end_lm);
                q[0].push(LazyDecEdge{f_ff_e, f_lm_e, s, new_cid, -1});
                if (imp_ff_e) q[1].push(LazyDecEdge{f_ff_e, f_lm_e, s, new_cid, -1});
                if (lm_active) {
                    q[2].push(LazyDecEdge{f_lm_e, f_ff_e, s, new_cid, -1});
                    if (imp_lm_e) q[3].push(LazyDecEdge{f_lm_e, f_ff_e, s, new_cid, -1});
                } else if (peel_active) {
                    const float f_peel_e = static_cast<float>(end_peel_sq);
                    q[2].push(LazyDecEdge{f_peel_e, f_ff_e, s, new_cid, -1});
                    if (imp_peel_e) q[3].push(LazyDecEdge{f_peel_e, f_ff_e, s, new_cid, -1});
                    if (end_peel_sq < best_peel_sq) {
                        best_peel_sq = end_peel_sq;
                        best_peel_id = new_cid;
                        peel_exp_since_improve = 0;
                        last_peel_improve_sec = guard_.elapsed_sec();
                    }
                }
                if (res_queue_active) {
                    const auto rk = make_res_key(cm.res_lb, cm.min_slack, f_ff_e);
                    q[4].push(LazyDecEdge{rk.first, rk.second, s, new_cid, -1});
                    if (imp_ff_e) q[5].push(LazyDecEdge{rk.first, rk.second, s, new_cid, -1});
                }
            }
            cur_parent = new_cid;
            ++cur_depth;
        }

        if (committed_endpoint) {
            ++la_jumps;
            la_steps_total += static_cast<std::size_t>(steps);
            la_stall_streak = 0;
            la_stride = 8;
        } else {
            note_la_stall();
        }
        return 0;
    };

    {
        if (la_landscape_safe() && !rplan.empty()) {
            const int root_la_rc = try_dec_lookahead(rid, hv0, hlm0, best_dec_goals, rplan);
            if (root_la_rc > 0) return true;
            if (root_la_rc < 0) return false;
        }
        const int root_exp_rc = expand_lazy(rid, hv0, hlm0, count_dec_unsat_goals(st0.data()),
                                            root_res_lb, root_min_slack);
        if (root_exp_rc > 0) return true;
        if (root_exp_rc < 0) return false;
    }

    while (true) {
        const std::uint64_t poll_mask =
            (opts.use_v28_mem &&
             ((opts.max_bytes > 0 && last_cur_bytes > (opts.max_bytes * 6ULL) / 10ULL) ||
              (guard_.memory_limit_mb() > 0 && guard_.memory_limit_mb() <= 512ULL)))
                ? 7ULL
                : 31ULL;
        if ((local_pops & poll_mask) == 0ULL) {
            guard_.check_periodic();
            const double now = guard_.elapsed_sec();
            const bool beat_paused_strict =
                (opts.paused_goals > 0 && best_dec_goals < opts.paused_goals) ||
                (lm_active && opts.paused_lm > 0 && best_lm >= 0 && best_lm < opts.paused_lm);
            if (beat_paused_strict) beat_paused_flag = true;
            if (opts.use_v28_mem && is_degenerate_1leaf && opts.stall_sec > 0.0 &&
                dom_pruned == 0ULL && !beat_paused_strict &&
                local_expanded >= 256ULL && (now - start_sec) >= 12.0) {
                break;
            }
            const int cmp_metric =
                (opts.use_v21_decoupled || opts.use_v22_decoupled) ? best_dec_goals : best_ff;
            const bool lm_ratio_ok = opts.use_v24_decoupled
                ? (best_lm < opts.paused_lm &&
                   (static_cast<std::int64_t>(best_lm) * 5 <=
                        static_cast<std::int64_t>(opts.paused_lm) * 4 ||
                    opts.paused_lm <= 6))
                : (static_cast<std::int64_t>(best_lm) * 5 <=
                       static_cast<std::int64_t>(opts.paused_lm) * 3);
            const bool few_goal_lm_win =
                opts.use_v23_decoupled &&
                opts.paused_goals > 0 && opts.paused_goals <= 4 &&
                best_dec_goals <= opts.paused_goals &&
                lm_active && opts.paused_lm > 0 && best_lm >= 0 &&
                lm_ratio_ok;
            const bool mob_lm_win =
                opts.use_v25_decoupled &&
                is_mobility_only() &&
                lm_active && opts.paused_lm > 0 && best_lm >= 0 &&
                static_cast<std::int64_t>(best_lm) * 4 <=
                    static_cast<std::int64_t>(opts.paused_lm) * 3;
            const bool winning_vs_paused = [&]() {
                if (opts.paused_goals <= 0) return mob_lm_win;
                if (opts.use_v22_decoupled) {
                    const bool dec_g_win =
                        (best_dec_goals < opts.paused_goals &&
                         (best_dec_goals <= 12 || best_dec_goals * 2 <= opts.paused_goals));
                    const bool ff_confirms = (best_ff < opts.paused_goals);
                    const bool lm_confirms =
                        (lm_active && opts.paused_lm > 0 && best_lm >= 0 &&
                         static_cast<std::int64_t>(best_lm) * 4 <=
                             static_cast<std::int64_t>(opts.paused_lm) * 3);
                    const bool ff_half = (best_ff * 2 <= opts.paused_goals);
                    return (dec_g_win && (ff_confirms || lm_confirms)) || ff_half ||
                           few_goal_lm_win || mob_lm_win;
                }
                return (cmp_metric < opts.paused_goals &&
                        (cmp_metric <= 12 || cmp_metric * 2 <= opts.paused_goals)) ||
                       few_goal_lm_win || mob_lm_win;
            }();
            if (opts.deadline_sec > 0.0 && now >= effective_deadline) {
                if (winning_vs_paused && opts.win_deadline_sec > effective_deadline) {
                    effective_deadline = opts.win_deadline_sec;
                    extended = true;
                } else if (!extended && opts.extend_deadline_sec > effective_deadline &&
                           (now - last_progress_sec) < 2.0) {
                    effective_deadline = opts.extend_deadline_sec;
                    extended = true;
                } else {
                    break;
                }
            }
            double eff_stall = opts.stall_sec;
            if (winning_vs_paused &&
                ((cmp_metric <= 12 && cmp_metric * 2 <= opts.paused_goals) ||
                 (opts.use_v22_decoupled && best_ff <= 12 && best_ff * 2 <= opts.paused_goals))) {
                eff_stall = 0.0;
            } else if (few_goal_lm_win && eff_stall > 0.0) {
                if (opts.use_v24_decoupled) {
                    if (opts.win_deadline_sec > now &&
                        static_cast<std::int64_t>(best_lm) * 2 <=
                            static_cast<std::int64_t>(opts.paused_lm)) {
                        eff_stall = 0.0;
                    } else {
                        const double rem_win = std::max(0.0, opts.win_deadline_sec - last_progress_sec);
                        eff_stall = std::max(eff_stall, std::min(18.0, std::max(6.0, rem_win * 0.65)));
                    }
                } else {
                    eff_stall = std::max(eff_stall, 6.0);
                }
            } else if (mob_lm_win && eff_stall > 0.0) {
                if (opts.use_v25_decoupled && opts.win_deadline_sec > now &&
                    static_cast<std::int64_t>(best_lm) * 2 <=
                        static_cast<std::int64_t>(opts.paused_lm)) {
                    eff_stall = 0.0;
                } else {
                    const double rem_win = std::max(0.0, opts.win_deadline_sec - last_progress_sec);
                    eff_stall = std::max(eff_stall, std::min(14.0, std::max(6.0, rem_win * 0.5)));
                }
            }
            if (eff_stall > 0.0 && local_expanded >= 256 &&
                (now - last_progress_sec) >= eff_stall) {
                break;
            }
            if (peel_active && out_best_peel_ws != nullptr && local_expanded >= 256ULL &&
                (peel_exp_since_improve >= 1500ULL || (now - last_peel_improve_sec) >= 1.2)) {
                break;
            }
            if (opts.max_expansions > 0 && local_expanded >= opts.max_expansions) {
                break;
            }
            std::size_t q_bytes = 0;
            for (int k = 0; k < kMaxDecQ; ++k) q_bytes += q[k].bytes_used();
            const std::size_t bucket_node_overhead = opts.use_v28_mem ? 64ULL : 32ULL;
            const std::size_t bucket_entry_mult = opts.use_v28_mem ? 2ULL : 1ULL;
            const std::size_t dom_bytes =
                center_buckets.bucket_count() * sizeof(void*) +
                center_buckets.size() *
                    (sizeof(std::uint64_t) + sizeof(std::vector<std::uint32_t>) +
                     bucket_node_overhead) +
                center_bucket_entries * sizeof(std::uint32_t) * bucket_entry_mult +
                mono_exact_buckets.bucket_count() * sizeof(void*) +
                mono_exact_buckets.size() *
                    (sizeof(std::uint64_t) + sizeof(std::vector<std::uint32_t>) +
                     bucket_node_overhead) +
                mono_bucket_entries * sizeof(std::uint32_t) * bucket_entry_mult +
                edge_popped.bytes_used();
            const std::size_t cur_bytes =
                arena.bytes_used() + visited.bytes_used() + dmetas.bytes_used() +
                (opts.use_v28_mem ? dummy_metas.bytes_used() : 0ULL) +
                lma.bytes_used() + q_bytes + dom_bytes + esc_bytes;
            last_cur_bytes = cur_bytes;
            if (cur_bytes > peak_cur_bytes) peak_cur_bytes = cur_bytes;
            const bool rss_hit =
                (guard_.memory_limit_mb() > 0) &&
                (guard_.current_rss_bytes() >= (mem_limit_bytes * 78ULL) / 100ULL);
            const std::size_t vsize_pct =
                opts.use_v28_mem ? 82ULL : (opts.use_v27_dec ? 92ULL : 78ULL);
            const bool vsize_hit =
                (guard_.memory_limit_mb() > 0) &&
                (guard_.current_vsize_bytes() >= (mem_limit_bytes * vsize_pct) / 100ULL);
            const bool proc_mem_hit =
                (guard_.memory_limit_mb() > 0) &&
                ((opts.use_v28_mem || opts.use_v27_dec) ? (rss_hit || vsize_hit) : vsize_hit);
            if (vsize_hit) hit_vsize_guard_flag = true;
            if (cur_bytes >= opts.max_bytes || proc_mem_hit) {
                break;
            }
        }

        int best_k = -1;
        std::int64_t bp = std::numeric_limits<std::int64_t>::max();
        for (int k = 0; k < num_q; ++k) {
            if (!q[k].empty() && prio[k] < bp) {
                bp = prio[k];
                best_k = k;
            }
        }
        if (best_k < 0) {
            if (!dropped_edges) {
                // Exhausted entire decoupled state space without finding a goal
                res.status = SearchStatus::Unsolvable;
                return true;
            }
            break;
        }
        if (opts.use_v23_decoupled) {
            if (q[Q_NOV].empty() && prio[Q_NOV] < bp) prio[Q_NOV] = bp;
            if (q[Q_TYPE].empty() && prio[Q_TYPE] < bp) prio[Q_TYPE] = bp;
        }

        const LazyDecEdge e = q[best_k].top();
        q[best_k].pop();
        ++local_pops;

        std::uint32_t cid = 0;
        std::uint32_t par_for_lm = 0;
        int child_min_slack = std::numeric_limits<int>::max();
        int child_res_lb = 0;

        if (e.cop_idx < 0) {
            // Concrete eager deduplicated node
            cid = e.parent_id;
            if (dmetas[static_cast<std::size_t>(cid)].flags & 1U) continue;
            dmetas[static_cast<std::size_t>(cid)].flags |= 1U;
            prio[best_k] += (best_k >= Q_NOV) ? (peel_active && best_k == Q_NOV ? 2 : 16) : 1;

            std::memcpy(next_st.data(),
                        arena.get(cid),
                        static_cast<std::size_t>(dec_words_) * sizeof(std::uint64_t));
            if (!dec_cuts_.empty() && matches_dec_cut(next_st.data())) {
                ++dead_ends;
                continue;
            }
            child_res_lb = dmetas[static_cast<std::size_t>(cid)].res_lb;
            child_min_slack = dmetas[static_cast<std::size_t>(cid)].min_slack;
            par_for_lm = static_cast<std::uint32_t>(dmetas[static_cast<std::size_t>(cid)].parent_id);
        } else {
            if (edge_popped[static_cast<std::size_t>(e.seq)]) continue;
            edge_popped[static_cast<std::size_t>(e.seq)] = 1U;
            prio[best_k] += (best_k >= Q_NOV) ? (peel_active && best_k == Q_NOV ? 2 : 16) : 1;

            apply_cop_and_close(arena.get(e.parent_id), e.cop_idx, next_st.data());

            // Fast exact-duplicate and learned unreached-cut dead-end filter BEFORE inserting
            // into arena / dominance buckets (evaluated directly on packed next_st with zero unpack!).
            if (visited.find(next_st.data(), arena) != FlatStateHashSet::EMPTY) {
                continue;
            }
            if (!dec_cuts_.empty() && matches_dec_cut(next_st.data())) {
                ++dead_ends;
                continue;
            }
            child_res_lb = eval_dec_potentials(next_st.data(), &child_min_slack);
            if (child_res_lb < 0) {
                ++dead_ends;
                potentials_->note_pruned();
                continue;
            }

            DecNodeMeta cm;
            cm.parent_id = static_cast<std::int32_t>(e.parent_id);
            cm.cop_idx = e.cop_idx;
            cm.g_depth = dmetas[static_cast<std::size_t>(e.parent_id)].g_depth + 1U;
            cm.res_lb = child_res_lb;
            cm.min_slack = child_min_slack;
            cm.flags = 3U; // expanded + res_evaluated
            auto [new_cid, ins] = insert_with_dom(next_st.data(), cm, false);
            if (!ins) continue;
            ++res.generated;
            cid = new_cid;
            par_for_lm = e.parent_id;

            if (is_dec_goal(next_st.data())) {
                double cost = 0.0;
                auto plan_ids = reconstruct_and_verify(cid, cost);
                if (!plan_ids.empty()) {
                    res.status = SearchStatus::Solved;
                    if (out_plan_ids != nullptr) *out_plan_ids = plan_ids;
                    res.plan.clear();
                    res.plan.reserve(plan_ids.size());
                    for (int o : plan_ids) res.plan.emplace_back(task_.op_name(o));
                    res.plan_cost = cost;
                    res.phase = "decoupled";
                    if (opts.trace) {
                        std::cerr << "dec=" << opts.phase_name << " solved strat=" << chosen_strat_
                                  << " leaves=" << num_leaves_ << "(mv=" << num_multivar_leaves_
                                  << ",pf=" << num_pf_goals_
                                  << ",sim=" << num_sim_leaves_ << ",mono=" << mono_center_vars_.size() << ")"
                                  << " csteps=" << cm.g_depth << " len=" << res.plan.size()
                                  << " exp=" << local_expanded << " dom=" << dom_pruned
                                  << " dead=" << dead_ends << " elapsed=" << guard_.elapsed_sec() << '\n';
                    }
                    return true;
                }
                // Self-verification failed — abort decoupled phase safely without corrupting result
                return false;
            }
        }

        const int cur_dec_g = count_dec_unsat_goals(next_st.data());
        fill_ws_dec(next_st.data(), ws_dec);
        const int hv = eval_decoupled_ff(ws_dec, next_st.data(), pff,
                                         opts.use_v25_decoupled ? &rplan : nullptr);
        if (hv < 0) {
            ++dead_ends;
            continue;
        }
        int hlm = 0;
        if (lm_active) {
            const std::uint32_t poff = dmetas[static_cast<std::size_t>(par_for_lm)].lm_off;
            for (std::size_t i = 0; i < lmw; ++i) lm_pbuf[i] = lma[static_cast<std::size_t>(poff) + i];
            hlm = lm_graph_.evaluate_h(ws_dec, lm_pbuf.data(), lm_buf.data());
            if ((dmetas[static_cast<std::size_t>(cid)].flags & 4U) == 0U) {
                if (lm_buf == lm_pbuf) {
                    dmetas[static_cast<std::size_t>(cid)].lm_off = poff;
                } else {
                    const std::uint32_t off = lm_alloc();
                    for (std::size_t i = 0; i < lmw; ++i) {
                        lma[static_cast<std::size_t>(off) + i] = lm_buf[i];
                    }
                    dmetas[static_cast<std::size_t>(cid)].lm_off = off;
                }
                dmetas[static_cast<std::size_t>(cid)].flags |= 4U;
            }
        }

        const int cur_peel_sq = peel_active ? eval_peel_sq(next_st.data()) : 0;
        const bool imp_peel = peel_active && (cur_peel_sq < best_peel_sq);
        const bool imp_ff_or_lm = (hv < best_ff) || (lm_active && hlm < best_lm) || imp_peel;
        const bool imp_res = res_queue_active && (child_res_lb < best_res_lb);
        const bool imp = imp_ff_or_lm ||
                         ((opts.use_v21_decoupled || opts.use_v22_decoupled) && cur_dec_g < best_dec_goals) ||
                         imp_res;
        if (cur_dec_g < best_dec_goals) best_dec_goals = cur_dec_g;
        if (hv < best_ff) best_ff = hv;
        if (lm_active && hlm < best_lm) best_lm = hlm;
        if (imp_peel) {
            best_peel_sq = cur_peel_sq;
            best_peel_id = cid;
            peel_exp_since_improve = 0;
            last_peel_improve_sec = guard_.elapsed_sec();
        } else if (peel_active) {
            ++peel_exp_since_improve;
        }
        if (imp_res) best_res_lb = child_res_lb;
        if (imp) {
            last_progress_sec = guard_.elapsed_sec();
            exp_since_improve = 0;
            if (peel_active) {
                prio[2] = std::min(prio[2], bp) - 16;
                prio[3] = std::min(prio[3], bp) - 16;
            } else {
                prio[1] = std::max(prio[1] - 1000, bp - 2000);
                if (lm_active) prio[3] = std::max(prio[3] - 1000, bp - 2000);
            }
            if (res_queue_active) {
                prio[4] = std::max(prio[4] - 1000, bp - 2000);
                prio[5] = std::max(prio[5] - 1000, bp - 2000);
            }
            if (opts.use_v23_decoupled) {
                prio[Q_NOV] = std::max(prio[Q_NOV], bp);
                prio[Q_TYPE] = std::max(prio[Q_TYPE], bp);
            }
        } else if (opts.use_v23_decoupled && ++exp_since_improve >= (peel_active ? 128ULL : 1024ULL)) {
            exp_since_improve = 0;
            if (peel_active) {
                prio[Q_NOV] = std::min(prio[Q_NOV], bp) - 32;
            } else {
                std::int64_t min_p = bp;
                for (int k = 0; k < num_q; ++k) {
                    if (!q[k].empty()) min_p = std::min(min_p, prio[k]);
                }
                const int boost_q = ((plateau_hits++ & 1ULL) == 0ULL) ? Q_NOV : Q_TYPE;
                prio[boost_q] = std::min(prio[boost_q], min_p) - 64;
                const std::int64_t ref_min = std::min(min_p, prio[boost_q]);
                if (ref_min < -100000) {
                    for (int k = 0; k < num_q; ++k) prio[k] -= ref_min;
                }
            }
        } else if (opts.use_v21_decoupled && !opts.use_v22_decoupled) {
            if (q[1].empty() && prio[1] < bp) prio[1] = bp;
            if (lm_active && q[3].empty() && prio[3] < bp) prio[3] = bp;
        }

        if (la_landscape_safe() && !rplan.empty() &&
            (opts.max_bytes == 0 || last_cur_bytes < (opts.max_bytes * 75ULL) / 100ULL)) {
            const bool run_la =
                (imp_ff_or_lm && la_stall_streak < 32ULL) || (++la_exp_since >= la_stride);
            if (run_la) {
                la_exp_since = 0;
                const int la_rc = try_dec_lookahead(cid, hv, hlm, cur_dec_g, rplan);
                if (la_rc > 0) return true;
                if (la_rc < 0) return false;
            }
        }

        const int exp_rc = expand_lazy(cid, hv, hlm, cur_dec_g, child_res_lb, child_min_slack);
        if (exp_rc > 0) return true;
        if (exp_rc < 0) return false;
    }

    if (peel_active && out_best_peel_ws != nullptr) {
        if (out_best_peel_sq != nullptr) *out_best_peel_sq = best_peel_sq;
        bool exported = false;
        if (best_peel_id != rid) {
            double dummy_cost = 0.0;
            WorkingState end_ws;
            auto pfx = reconstruct_and_verify(best_peel_id, dummy_cost, false, &end_ws);
            if (!pfx.empty()) {
                *out_best_peel_ws = std::move(end_ws);
                if (out_best_peel_plan != nullptr) *out_best_peel_plan = std::move(pfx);
                exported = true;
            }
        }
        if (!exported) {
            *out_best_peel_ws = ws0;
            if (out_best_peel_plan != nullptr) out_best_peel_plan->clear();
        }
    }

    if (opts.trace) {
        std::cerr << "dec=" << opts.phase_name << " stop strat=" << chosen_strat_
                  << " leaves=" << num_leaves_ << "(mv=" << num_multivar_leaves_
                  << ",pf=" << num_pf_goals_
                  << ",sim=" << num_sim_leaves_ << ",mono=" << mono_center_vars_.size() << ")"
                  << " exp=" << local_expanded << " pops=" << local_pops
                  << " la_jumps=" << la_jumps << " la_steps=" << la_steps_total
                  << " dom=" << dom_pruned << " dead=" << dead_ends
                  << " best_ff=" << best_ff << " best_lm=" << best_lm
                  << " elapsed=" << guard_.elapsed_sec() << '\n';
    }
    return false;
}

bool DecoupledEngine::run_two_stage_rev_goals(const WorkingState& ws0,
                                              const DecoupledOptions& opts,
                                              SearchResult& res) {
    if (!active_ || !has_rev_pres_goals_ || in_stage2_) return false;
    guard_.check_periodic(true);
    const double start_sec = guard_.elapsed_sec();
    if (opts.deadline_sec > 0.0 && start_sec >= opts.deadline_sec) return false;
    const std::size_t mem_limit_bytes =
        (guard_.memory_limit_mb() > 0) ? (guard_.memory_limit_mb() * 1024ULL * 1024ULL) : (4096ULL << 20);
    if (opts.use_v28_mem && guard_.memory_limit_mb() > 0) {
        if (guard_.current_rss_bytes() >= (mem_limit_bytes * 78ULL) / 100ULL ||
            guard_.current_vsize_bytes() >= (mem_limit_bytes * 82ULL) / 100ULL) {
            return false;
        }
    }

    double rem_total = 30.0;
    if (opts.deadline_sec > 0.0 && opts.deadline_sec < 1e15) {
        rem_total = std::max(0.0, opts.deadline_sec - start_sec);
    } else if (guard_.time_limit_sec() > 0.0) {
        rem_total = std::max(0.0, guard_.time_limit_sec() - start_sec);
    }
    if (rem_total < 0.25) return false;
    const double s1_budget = std::min(25.0, std::max(0.5, rem_total * 0.55));
    const double s1_deadline = start_sec + s1_budget;
    const double s1_stall = std::min(6.0, std::max(2.0, s1_budget * 0.50));

    const int nb = std::max(0, task_.num_base_facts);
    std::vector<std::uint64_t> fdr_pk0(static_cast<std::size_t>(fdr_.words_per_state()), 0ULL);
    fdr_.pack(ws0, fdr_pk0.data());

    // Partition center_goal_vars_ against ws0 into G_init_c (already true) vs G_new_c.
    std::vector<int> ws0_vals(static_cast<std::size_t>(num_vars_), 0);
    for (int v : center_vars_) {
        ws0_vals[static_cast<std::size_t>(v)] = fdr_.read_var_packed(fdr_pk0.data(), v);
    }
    std::vector<VarVal> g_init;
    std::vector<VarVal> g_new;
    for (const auto& gv : center_goal_vars_) {
        if (ws0_vals[static_cast<std::size_t>(gv.var)] == gv.val) {
            g_init.push_back(gv);
        } else {
            g_new.push_back(gv);
        }
    }
    if (g_new.empty() || g_init.size() < 4ULL) return false;

    for (const auto& gv : g_new) {
        const int f = fdr_.var_fact(gv.var, gv.val);
        if (f < 0 || f >= nb || !rpg_rel_prop_[static_cast<std::size_t>(f)]) return false;
    }

    auto lookup_leaf_state_pk = [&](int li, const std::uint64_t* pk) -> int {
        const std::size_t lidx = static_cast<std::size_t>(li);
        if (leaf_vars_[lidx].size() == 1) {
            return fdr_.read_var_packed(pk, leaf_vars_[lidx][0]);
        }
        std::array<int, kMaxMultiLeafVars> tup{0, 0, 0, 0};
        const int m = static_cast<int>(leaf_vars_[lidx].size());
        for (int k = 0; k < m; ++k) {
            tup[static_cast<std::size_t>(k)] =
                fdr_.read_var_packed(pk, leaf_vars_[lidx][static_cast<std::size_t>(k)]);
        }
        auto it = leaf_tuple_to_id_[lidx].find(pack_leaf_tuple(tup, m));
        return (it != leaf_tuple_to_id_[lidx].end()) ? it->second : -1;
    };

    auto fill_ws_dec = [&](const std::uint64_t* dec_st, WorkingState& ws) {
        std::fill(ws.words.begin(), ws.words.end(), 0ULL);
        for (int v : center_vars_) {
            const int f = fdr_.var_fact(v, read_cv(dec_st, v));
            if (f >= 0) ws.set(f);
        }
        for (int i = 0; i < num_leaves_; ++i) {
            const std::size_t li = static_cast<std::size_t>(i);
            const std::uint64_t* rp = dec_st + c_words_ + leaf_word_off_[li];
            const int nw = leaf_nwords_[li];
            const int D = leaf_dom_[li];
            if (leaf_vars_[li].size() == 1) {
                const int lv = leaf_vars_[li][0];
                for (int w = 0; w < nw; ++w) {
                    std::uint64_t bits = rp[w];
                    while (bits != 0ULL) {
                        const int b = std::countr_zero(bits);
                        bits &= (bits - 1ULL);
                        const int d = (w << 6) + b;
                        if (d < D) {
                            const int f = fdr_.var_fact(lv, d);
                            if (f >= 0) ws.set(f);
                        }
                    }
                }
            } else {
                const int m = static_cast<int>(leaf_vars_[li].size());
                for (int w = 0; w < nw; ++w) {
                    std::uint64_t bits = rp[w];
                    while (bits != 0ULL) {
                        const int b = std::countr_zero(bits);
                        bits &= (bits - 1ULL);
                        const int s = (w << 6) + b;
                        if (s < D) {
                            const auto& facts = leaf_state_facts_[li][static_cast<std::size_t>(s)];
                            for (int k = 0; k < m; ++k) {
                                const int f = facts[static_cast<std::size_t>(k)];
                                if (f >= 0) ws.set(f);
                            }
                        }
                    }
                }
            }
        }
    };

    // Lightweight conservation-potential check for mid-state soundness filter
    std::vector<std::uint8_t> pot_is_center_var(static_cast<std::size_t>(num_vars_), 0);
    for (int v : center_vars_) {
        if (v >= 0 && v < num_vars_) pot_is_center_var[static_cast<std::size_t>(v)] = 1;
    }
    const bool pot_dec_active = (opts.use_v21_decoupled || opts.use_v22_decoupled) &&
                                potentials_ != nullptr &&
                                potentials_->has_decoupled_static(pot_is_center_var);

    std::vector<int> cvar_atom_off(static_cast<std::size_t>(num_vars_), 0);
    {
        int coff = 0;
        for (int v : center_vars_) {
            cvar_atom_off[static_cast<std::size_t>(v)] = coff;
            coff += std::max(1, fdr_.var_domain_size(v));
        }
    }
    std::vector<int> op_to_cop;
    if (opts.use_v25_decoupled && !cops_.empty()) {
        op_to_cop.assign(task_.operators.size(), -1);
        for (int ci = 0; ci < static_cast<int>(cops_.size()); ++ci) {
            const int oid = cops_[static_cast<std::size_t>(ci)].op_id;
            if (oid >= 0 && static_cast<std::size_t>(oid) < op_to_cop.size()) {
                op_to_cop[static_cast<std::size_t>(oid)] = ci;
            }
        }
    }

    std::vector<std::uint32_t> leaf_dirty(static_cast<std::size_t>(num_leaves_), 0U);
    std::uint32_t dirty_tag = 0;
    std::vector<int> dirty_leaves;
    dirty_leaves.reserve(static_cast<std::size_t>(num_leaves_));
    std::vector<int> touched_cvars;
    touched_cvars.reserve(16);

    auto apply_cop_and_close = [&](const std::uint64_t* up, int cop_idx, std::uint64_t* out_st) {
        const auto& co = cops_[static_cast<std::size_t>(cop_idx)];
        std::memcpy(out_st, up, static_cast<std::size_t>(dec_words_) * sizeof(std::uint64_t));
        if (dirty_tag == std::numeric_limits<std::uint32_t>::max()) {
            std::fill(leaf_dirty.begin(), leaf_dirty.end(), 0U);
            dirty_tag = 0;
        }
        ++dirty_tag;
        dirty_leaves.clear();
        auto mark_leaf_dirty = [&](int li) {
            const std::size_t uli = static_cast<std::size_t>(li);
            if (leaf_dirty[uli] != dirty_tag) {
                leaf_dirty[uli] = dirty_tag;
                dirty_leaves.push_back(li);
            }
        };
        touched_cvars.clear();
        const auto& raw_op = task_.operators[static_cast<std::size_t>(co.op_id)];
        for (int df : raw_op.del_effects) {
            if (df >= 0 && df < nb) {
                const int v = fdr_.fact_to_var(df);
                const std::size_t vi = static_cast<std::size_t>(v);
                if (var_is_live_[vi] && var_to_leaf_[vi] < 0 &&
                    read_cv(up, v) == fdr_.fact_to_val(df) && none_val_[vi] >= 0) {
                    write_cv(out_st, v, none_val_[vi]);
                    touched_cvars.push_back(v);
                }
            }
        }
        for (int af : raw_op.add_effects) {
            if (af >= 0 && af < nb) {
                const int v = fdr_.fact_to_var(af);
                const std::size_t vi = static_cast<std::size_t>(v);
                if (var_is_live_[vi] && var_to_leaf_[vi] < 0) {
                    write_cv(out_st, v, fdr_.fact_to_val(af));
                    touched_cvars.push_back(v);
                }
            }
        }
        for (int v : touched_cvars) {
            const std::size_t vi = static_cast<std::size_t>(v);
            if (read_cv(out_st, v) != read_cv(up, v)) {
                for (int li : cvar_to_dep_leaves_[vi]) mark_leaf_dirty(li);
            }
        }
        for (const auto& lp : co.leaf_pres) {
            const std::size_t li = static_cast<std::size_t>(lp.var);
            std::uint64_t* rp = out_st + c_words_ + leaf_word_off_[li];
            std::memset(rp, 0, static_cast<std::size_t>(leaf_nwords_[li]) * sizeof(std::uint64_t));
            rp[lp.val >> 6] |= (1ULL << (lp.val & 63));
            mark_leaf_dirty(lp.var);
        }
        for (const auto& le : co.leaf_effs) {
            const std::size_t li = static_cast<std::size_t>(le.var);
            std::uint64_t* rp = out_st + c_words_ + leaf_word_off_[li];
            std::memset(rp, 0, static_cast<std::size_t>(leaf_nwords_[li]) * sizeof(std::uint64_t));
            rp[le.val >> 6] |= (1ULL << (le.val & 63));
            mark_leaf_dirty(le.var);
        }
        for (const auto& mt : co.multi_leaf_touches) {
            const std::size_t li = static_cast<std::size_t>(mt.leaf);
            const int nw = leaf_nwords_[li];
            std::uint64_t* rp = out_st + c_words_ + leaf_word_off_[li];
            if (mt.has_eff) {
                if (mt.full_overwrite_dst >= 0) {
                    std::memset(rp, 0, static_cast<std::size_t>(nw) * sizeof(std::uint64_t));
                    rp[mt.full_overwrite_dst >> 6] |= (1ULL << (mt.full_overwrite_dst & 63));
                } else {
                    std::uint64_t dst_bits[4] = {0ULL, 0ULL, 0ULL, 0ULL};
                    for (int w = 0; w < nw; ++w) {
                        std::uint64_t bits = rp[w] & mt.pre_mask[static_cast<std::size_t>(w)];
                        while (bits != 0ULL) {
                            const int b = std::countr_zero(bits);
                            bits &= (bits - 1ULL);
                            const int s = (w << 6) + b;
                            const int dst = mt.eff_map[static_cast<std::size_t>(s)];
                            if (dst >= 0) dst_bits[dst >> 6] |= (1ULL << (dst & 63));
                        }
                    }
                    for (int w = 0; w < nw; ++w) rp[w] = dst_bits[w];
                }
            } else {
                for (int w = 0; w < nw; ++w) rp[w] &= mt.pre_mask[static_cast<std::size_t>(w)];
            }
            mark_leaf_dirty(mt.leaf);
        }
        for (int li : dirty_leaves) {
            close_leaf(li,
                       out_st,
                       out_st + c_words_ + leaf_word_off_[static_cast<std::size_t>(li)],
                       true);
        }
    };

    auto is_cop_applicable = [&](const std::uint64_t* st, int ci) noexcept -> bool {
        const auto& co = cops_[static_cast<std::size_t>(ci)];
        for (const auto& cp : co.center_pres) {
            if (read_cv(st, cp.var) != cp.val) return false;
        }
        for (int nf : co.neg_center_facts) {
            if (nf >= 0 && nf < nb) {
                const int nv_idx = fdr_.fact_to_var(nf);
                if (nv_idx >= 0 && read_cv(st, nv_idx) == fdr_.fact_to_val(nf)) return false;
            }
        }
        for (const auto& lp : co.leaf_pres) {
            const std::uint64_t* rp = st + c_words_ + leaf_word_off_[static_cast<std::size_t>(lp.var)];
            if (!((rp[lp.val >> 6] >> (lp.val & 63)) & 1ULL)) return false;
        }
        for (const auto& mt : co.multi_leaf_touches) {
            if (!mt.has_pre) continue;
            const std::size_t li = static_cast<std::size_t>(mt.leaf);
            const std::uint64_t* rp = st + c_words_ + leaf_word_off_[li];
            if (!has_overlap(rp, mt.pre_mask.data(), leaf_nwords_[li])) return false;
        }
        return true;
    };

    WorkingState ws_dec(task_.num_facts);

    auto commit_full_plan = [&](const std::vector<int>& full_ids,
                                std::size_t p1_len,
                                std::size_t total_s1_exp,
                                std::size_t total_s2_exp,
                                std::size_t total_s2_gen) -> bool {
        WorkingState ws_chk = ws0;
        WorkingState ws_nxt(task_.num_facts);
        std::vector<int> fired;
        double total_cost = 0.0;
        for (int o : full_ids) {
            const auto& op = task_.operators[static_cast<std::size_t>(o)];
            if (!task_.is_applicable(op, ws_chk)) return false;
            task_.apply(op, ws_chk, ws_nxt, fired);
            ws_chk.words.swap(ws_nxt.words);
            total_cost += op.cost;
        }
        if (!task_.is_goal(ws_chk)) return false;
        res.status = SearchStatus::Solved;
        res.plan.clear();
        res.plan.reserve(full_ids.size());
        for (int o : full_ids) res.plan.emplace_back(task_.op_name(o));
        res.plan_cost = total_cost;
        res.expanded += total_s1_exp + total_s2_exp;
        res.generated += total_s2_gen;
        res.phase = "decoupled";
        if (opts.trace) {
            std::cerr << "dec=" << opts.phase_name << " solved(2stage) strat=" << chosen_strat_
                      << " leaves=" << num_leaves_ << "(mv=" << num_multivar_leaves_ << ")"
                      << " len=" << res.plan.size()
                      << " p1=" << p1_len
                      << " p2=" << (full_ids.size() - p1_len)
                      << " s1_exp=" << total_s1_exp << " s2_exp=" << total_s2_exp
                      << " elapsed=" << guard_.elapsed_sec() << '\n';
        }
        return true;
    };

    // Fast full-G reachability check on a concrete mid-state (rejects provable dead-ends).
    auto is_full_g_reachable = [&](const WorkingState& ws_cand) -> bool {
        if (task_.is_goal(ws_cand)) return true;
        std::vector<std::uint64_t> mid_pk(static_cast<std::size_t>(fdr_.words_per_state()), 0ULL);
        fdr_.pack(ws_cand, mid_pk.data());
        if (pot_dec_active && potentials_ != nullptr && potentials_->is_dead_end(mid_pk.data())) {
            return false;
        }
        std::vector<std::uint64_t> mid_dec(static_cast<std::size_t>(dec_words_), 0ULL);
        for (int v : center_vars_) {
            write_cv(mid_dec.data(), v, fdr_.read_var_packed(mid_pk.data(), v));
        }
        for (int i = 0; i < num_leaves_; ++i) {
            const std::size_t li = static_cast<std::size_t>(i);
            const int ls = lookup_leaf_state_pk(i, mid_pk.data());
            if (ls < 0 || ls >= leaf_dom_[li]) return false;
            std::uint64_t* rp = mid_dec.data() + c_words_ + leaf_word_off_[li];
            rp[ls >> 6] |= (1ULL << (ls & 63));
            close_leaf(i, mid_dec.data(), rp, true);
        }
        fill_ws_dec(mid_dec.data(), ws_dec);
        std::vector<int> chk_pref;
        return eval_decoupled_ff(ws_dec, mid_dec.data(), chk_pref, nullptr, nullptr, nullptr, false) >= 0;
    };

    // Reusable relaxed center-goal solver used for both Stage-1 (descending-D_0 tiers / G_new_c)
    // and Stage-2 iterative reversible-preservation unstranding (G_new_c U {v_peak == goal[v_peak]}).
    auto run_s1_target = [&](const WorkingState& ws_start,
                             const std::vector<VarVal>& target_goals,
                             double sub_deadline,
                             double sub_stall,
                             WorkingState& out_ws_end,
                             std::vector<int>& out_plan_seg,
                             std::size_t& out_exp,
                             const char* tag_name) -> bool {
        out_plan_seg.clear();
        out_exp = 0;
        if (target_goals.empty()) {
            out_ws_end = ws_start;
            return true;
        }

        std::vector<std::uint64_t> fdr_pk_s(static_cast<std::size_t>(fdr_.words_per_state()), 0ULL);
        fdr_.pack(ws_start, fdr_pk_s.data());

        std::vector<int> g_new_target(static_cast<std::size_t>(num_vars_), -1);
        std::vector<int> s1_goal_props;
        std::vector<std::uint8_t> s1_is_goal(static_cast<std::size_t>(num_rpg_props_), 0);
        for (const auto& gv : target_goals) {
            g_new_target[static_cast<std::size_t>(gv.var)] = gv.val;
            const int f = fdr_.var_fact(gv.var, gv.val);
            if (f < 0 || f >= nb || !rpg_rel_prop_[static_cast<std::size_t>(f)]) return false;
            if (!s1_is_goal[static_cast<std::size_t>(f)]) {
                s1_is_goal[static_cast<std::size_t>(f)] = 1;
                s1_goal_props.push_back(f);
            }
        }
        if (s1_goal_props.empty()) return false;

        std::vector<std::uint64_t> st0(static_cast<std::size_t>(dec_words_), 0ULL);
        std::vector<std::uint64_t> next_st(static_cast<std::size_t>(dec_words_), 0ULL);
        for (int v : center_vars_) {
            write_cv(st0.data(), v, fdr_.read_var_packed(fdr_pk_s.data(), v));
        }
        for (int i = 0; i < num_leaves_; ++i) {
            const std::size_t li = static_cast<std::size_t>(i);
            const int init_s = lookup_leaf_state_pk(i, fdr_pk_s.data());
            if (init_s < 0 || init_s >= leaf_dom_[li]) return false;
            std::uint64_t* rp = st0.data() + c_words_ + leaf_word_off_[li];
            rp[init_s >> 6] |= (1ULL << (init_s & 63));
            close_leaf(i, st0.data(), rp, true);
        }

        auto count_s1_unsat = [&](const std::uint64_t* dec_st) noexcept -> int {
            int unsat = 0;
            for (const auto& gv : target_goals) {
                if (read_cv(dec_st, gv.var) != gv.val) ++unsat;
            }
            return unsat;
        };
        auto is_s1_goal = [&](const std::uint64_t* dec_st) noexcept -> bool {
            for (const auto& gv : target_goals) {
                if (read_cv(dec_st, gv.var) != gv.val) return false;
            }
            return true;
        };
        if (is_s1_goal(st0.data())) {
            out_ws_end = ws_start;
            return true;
        }

        std::vector<int> cdist(static_cast<std::size_t>(num_vars_), 999);
        std::vector<int> cg_q;
        cg_q.reserve(center_vars_.size());
        auto compute_cdist = [&](const std::uint64_t* dec_st) {
            std::fill(cdist.begin(), cdist.end(), 999);
            cg_q.clear();
            for (const auto& gv : target_goals) {
                if (read_cv(dec_st, gv.var) != gv.val && cdist[static_cast<std::size_t>(gv.var)] > 0) {
                    cdist[static_cast<std::size_t>(gv.var)] = 0;
                    cg_q.push_back(gv.var);
                }
            }
            for (std::size_t qi = 0; qi < cg_q.size(); ++qi) {
                const int w = cg_q[qi];
                const int nd = cdist[static_cast<std::size_t>(w)] + 1;
                if (w < 0 || static_cast<std::size_t>(w) >= center_rev_cg_.size()) continue;
                for (int u : center_rev_cg_[static_cast<std::size_t>(w)]) {
                    if (cdist[static_cast<std::size_t>(u)] > nd) {
                        cdist[static_cast<std::size_t>(u)] = nd;
                        cg_q.push_back(u);
                    }
                }
            }
        };

        StateArena arena(dec_words_);
        PagedVector<SearchNodeMeta> dummy_metas;
        FlatStateHashSet visited(dec_words_, 4096);
        PagedVector<DecNodeMeta> dmetas;

        // Reconstruct concrete prefix plan from ws_start to concrete state satisfying target_goals.
        auto reconstruct_s1 = [&](std::uint32_t mid_id,
                                  WorkingState& out_ws_mid,
                                  std::vector<int>& out_plan1) -> bool {
            out_plan1.clear();
            std::vector<std::uint32_t> state_ids;
            std::vector<int> spine_cops;
            for (std::int32_t u = static_cast<std::int32_t>(mid_id);
                 u >= 0;
                 u = dmetas[static_cast<std::size_t>(u)].parent_id) {
                state_ids.push_back(static_cast<std::uint32_t>(u));
                const int ci = dmetas[static_cast<std::size_t>(u)].cop_idx;
                if (ci >= 0) spine_cops.push_back(ci);
            }
            std::reverse(state_ids.begin(), state_ids.end());
            std::reverse(spine_cops.begin(), spine_cops.end());
            const int T = static_cast<int>(spine_cops.size());
            std::vector<std::vector<int>> step_leaf_ops(static_cast<std::size_t>(T + 1));

            for (int li = 0; li < num_leaves_; ++li) {
                const std::size_t lidx = static_cast<std::size_t>(li);
                const int D = leaf_dom_[lidx];
                const int nw = leaf_nwords_[lidx];
                const bool is_multi = (leaf_vars_[lidx].size() > 1);
                std::vector<std::vector<int>> pval(static_cast<std::size_t>(T + 1),
                                                   std::vector<int>(static_cast<std::size_t>(D), -1));
                std::vector<std::vector<int>> pop(static_cast<std::size_t>(T + 1),
                                                  std::vector<int>(static_cast<std::size_t>(D), -1));
                std::vector<std::vector<int>> inter_parent;
                std::vector<int> any_valid_pre;
                if (is_multi) {
                    inter_parent.assign(static_cast<std::size_t>(T + 1),
                                        std::vector<int>(static_cast<std::size_t>(D), -1));
                    any_valid_pre.assign(static_cast<std::size_t>(T + 1), -1);
                }
                std::vector<std::uint64_t> R(static_cast<std::size_t>(nw), 0ULL);

                const int init_s = lookup_leaf_state_pk(li, fdr_pk_s.data());
                if (init_s < 0 || init_s >= D) return false;
                R[static_cast<std::size_t>(init_s >> 6)] |= (1ULL << (init_s & 63));
                close_leaf(li, arena.get(state_ids[0]), R.data(), false, &pval[0], &pop[0]);

                for (int t = 1; t <= T; ++t) {
                    const std::size_t ti = static_cast<std::size_t>(t);
                    const auto& co = cops_[static_cast<std::size_t>(spine_cops[ti - 1])];
                    if (!is_multi) {
                        int req = -1;
                        int eff = -1;
                        for (const auto& lp : co.leaf_pres) if (lp.var == li) req = lp.val;
                        for (const auto& le : co.leaf_effs) if (le.var == li) eff = le.val;
                        if (eff >= 0) {
                            std::fill(R.begin(), R.end(), 0ULL);
                            R[static_cast<std::size_t>(eff >> 6)] |= (1ULL << (eff & 63));
                        } else if (req >= 0) {
                            std::fill(R.begin(), R.end(), 0ULL);
                            R[static_cast<std::size_t>(req >> 6)] |= (1ULL << (req & 63));
                        }
                    } else {
                        const MultiLeafTouch* mt = nullptr;
                        for (const auto& m : co.multi_leaf_touches) {
                            if (m.leaf == li) {
                                mt = &m;
                                break;
                            }
                        }
                        if (mt != nullptr) {
                            if (mt->has_eff) {
                                if (mt->full_overwrite_dst >= 0) {
                                    const int src0 = find_first_overlap(R.data(), mt->pre_mask.data(), nw);
                                    if (src0 < 0) return false;
                                    any_valid_pre[ti] = src0;
                                    inter_parent[ti][static_cast<std::size_t>(mt->full_overwrite_dst)] = src0;
                                    std::fill(R.begin(), R.end(), 0ULL);
                                    R[static_cast<std::size_t>(mt->full_overwrite_dst >> 6)] |=
                                        (1ULL << (mt->full_overwrite_dst & 63));
                                } else {
                                    std::uint64_t rnext[4] = {0ULL, 0ULL, 0ULL, 0ULL};
                                    for (int w = 0; w < nw; ++w) {
                                        std::uint64_t bits =
                                            R[static_cast<std::size_t>(w)] &
                                            mt->pre_mask[static_cast<std::size_t>(w)];
                                        while (bits != 0ULL) {
                                            const int b = std::countr_zero(bits);
                                            bits &= (bits - 1ULL);
                                            const int s = (w << 6) + b;
                                            if (any_valid_pre[ti] < 0) any_valid_pre[ti] = s;
                                            const int dst = mt->eff_map[static_cast<std::size_t>(s)];
                                            if (dst >= 0 && !((rnext[dst >> 6] >> (dst & 63)) & 1ULL)) {
                                                rnext[dst >> 6] |= (1ULL << (dst & 63));
                                                inter_parent[ti][static_cast<std::size_t>(dst)] = s;
                                            }
                                        }
                                    }
                                    if (find_first_set_bit(rnext, nw) < 0) return false;
                                    for (int w = 0; w < nw; ++w) R[static_cast<std::size_t>(w)] = rnext[w];
                                }
                            } else {
                                for (int w = 0; w < nw; ++w) {
                                    R[static_cast<std::size_t>(w)] &= mt->pre_mask[static_cast<std::size_t>(w)];
                                }
                                const int src0 = find_first_set_bit(R.data(), nw);
                                if (src0 < 0) return false;
                                any_valid_pre[ti] = src0;
                                for (int w = 0; w < nw; ++w) {
                                    std::uint64_t bits = R[static_cast<std::size_t>(w)];
                                    while (bits != 0ULL) {
                                        const int b = std::countr_zero(bits);
                                        bits &= (bits - 1ULL);
                                        const int s = (w << 6) + b;
                                        inter_parent[ti][static_cast<std::size_t>(s)] = s;
                                    }
                                }
                            }
                        }
                    }
                    close_leaf(li, arena.get(state_ids[ti]), R.data(), false, &pval[ti], &pop[ti]);
                }

                int need = -1;
                for (int t = T; t >= 0; --t) {
                    const std::size_t ti = static_cast<std::size_t>(t);
                    if (need >= 0) {
                        std::vector<int> seg;
                        while (need >= 0 && pop[ti][static_cast<std::size_t>(need)] >= 0) {
                            seg.push_back(pop[ti][static_cast<std::size_t>(need)]);
                            const int prev = pval[ti][static_cast<std::size_t>(need)];
                            if (prev == -2) {
                                need = -1;
                                break;
                            }
                            need = prev;
                        }
                        std::reverse(seg.begin(), seg.end());
                        step_leaf_ops[ti].insert(step_leaf_ops[ti].end(), seg.begin(), seg.end());
                    }
                    if (t > 0) {
                        const auto& co = cops_[static_cast<std::size_t>(spine_cops[ti - 1])];
                        if (!is_multi) {
                            int req = -1;
                            int eff = -1;
                            for (const auto& lp : co.leaf_pres) if (lp.var == li) req = lp.val;
                            for (const auto& le : co.leaf_effs) if (le.var == li) eff = le.val;
                            if (req >= 0) need = req;
                            else if (eff >= 0) need = -1;
                        } else {
                            const MultiLeafTouch* mt = nullptr;
                            for (const auto& m : co.multi_leaf_touches) {
                                if (m.leaf == li) {
                                    mt = &m;
                                    break;
                                }
                            }
                            if (mt != nullptr) {
                                const int entry = need;
                                if (mt->has_eff) {
                                    if (entry >= 0) {
                                        if (!mt->has_pre && mt->full_overwrite_dst >= 0) {
                                            need = -1;
                                        } else {
                                            need = inter_parent[ti][static_cast<std::size_t>(entry)];
                                        }
                                    } else {
                                        need = mt->has_pre ? any_valid_pre[ti] : -1;
                                    }
                                } else if (mt->has_pre) {
                                    need = (entry >= 0) ? entry : any_valid_pre[ti];
                                }
                            }
                        }
                    }
                }
            }

            for (int t = 0; t <= T; ++t) {
                for (int o : step_leaf_ops[static_cast<std::size_t>(t)]) out_plan1.push_back(o);
                if (t < T) {
                    out_plan1.push_back(
                        cops_[static_cast<std::size_t>(spine_cops[static_cast<std::size_t>(t)])].op_id);
                }
            }

            out_ws_mid = ws_start;
            WorkingState ws_nxt(task_.num_facts);
            std::vector<int> fired;
            for (int o : out_plan1) {
                const auto& op = task_.operators[static_cast<std::size_t>(o)];
                if (!task_.is_applicable(op, out_ws_mid)) return false;
                task_.apply(op, out_ws_mid, ws_nxt, fired);
                out_ws_mid.words.swap(ws_nxt.words);
            }
            for (int gp : s1_goal_props) {
                if (!out_ws_mid.test(gp)) return false;
            }
            return true;
        };

        std::vector<int> pff;
        std::vector<std::pair<int, int>> rplan;
        std::vector<int> cand_cops;
        std::vector<int> app_cops;
        std::vector<std::uint32_t> op_pref_tag(task_.operators.size(), 0U);
        std::uint32_t exp_tag = 0;

        std::size_t s1_expanded = 0;
        std::size_t s1_pops = 0;
        int dead_mid_cnt = 0;
        constexpr int kMaxDeadMid = 3;

        auto accept_s1_goal = [&](std::uint32_t mid_id) -> bool {
            WorkingState cand_ws;
            std::vector<int> cand_plan;
            if (!reconstruct_s1(mid_id, cand_ws, cand_plan)) {
                ++dead_mid_cnt;
                return false;
            }
            if (!is_full_g_reachable(cand_ws)) {
                ++dead_mid_cnt;
                return false;
            }
            out_ws_end = std::move(cand_ws);
            out_plan_seg = std::move(cand_plan);
            out_exp = s1_expanded;
            return true;
        };

        DecNodeMeta rm;
        rm.flags = 1U;
        SearchNodeMeta sm0;
        auto [rid, root_ins] = visited.insert_if_absent(st0.data(), arena, sm0, dummy_metas);
        (void)root_ins;
        dmetas.push_back(rm);

        fill_ws_dec(st0.data(), ws_dec);
        const int hv0 = eval_decoupled_ff(ws_dec, st0.data(), pff,
                                          opts.use_v25_decoupled ? &rplan : nullptr,
                                          &s1_goal_props, &s1_is_goal, false);
        if (hv0 < 0) return false;

        const std::uint32_t dec_seq_mix = [&]() noexcept -> std::uint32_t {
            if (!opts.use_v27_dec || opts.op_seed == 0ULL) return 0U;
            const std::uint32_t m = static_cast<std::uint32_t>(dec_splitmix64(opts.op_seed));
            return (m != 0U) ? m : 0x9e3779b9U;
        }();
        DecSeqMixScope dec_seq_mix_scope(dec_seq_mix);

        constexpr int kNumS1Q = 4;
        using PQ = PagedMinHeap<LazyDecEdge, LazyDecEdgeCmp>;
        PQ q[kNumS1Q];
        std::int64_t prio[kNumS1Q] = {0, 0, 0, 0};
        std::uint32_t seq = 0;
        std::uint32_t eager_seq = 0;
        PagedVector<std::uint8_t> edge_popped;

        constexpr std::size_t kS1Nov1ResetBits = (kDecNov1Bits * 40ULL) / 100ULL;
        std::vector<std::uint64_t> s1_nov1(kDecNov1Words, 0ULL);
        std::size_t s1_nov1_set_bits = 0;
        auto mark_s1_nov1 = [&](std::uint64_t idx) noexcept -> bool {
            if (dec_test_and_set_bit(s1_nov1, idx)) {
                ++s1_nov1_set_bits;
                return true;
            }
            return false;
        };

        int best_g_new = count_s1_unsat(st0.data());
        int best_ff = hv0;
        double last_progress_sec = guard_.elapsed_sec();
        std::size_t exp_since_improve = 0;

        {
            const std::uint64_t pk0 =
                dec_hash64_2(static_cast<std::uint64_t>(best_g_new),
                             static_cast<std::uint64_t>(best_ff));
            for (int v : center_vars_) {
                const std::uint64_t a =
                    static_cast<std::uint64_t>(cvar_atom_off[static_cast<std::size_t>(v)] +
                                               read_cv(st0.data(), v));
                mark_s1_nov1(dec_hash64_2(pk0, a) & kDecNov1Mask);
            }
        }

        WorkingState la_ws(opts.use_v25_decoupled ? task_.num_facts : 0);
        std::vector<std::uint64_t> la_cur_st;
        std::vector<std::uint64_t> la_cand_st;
        std::vector<std::pair<int, int>> la_rplan;
        std::vector<std::uint8_t> la_used;
        std::vector<int> la_trace_cops;
        std::vector<std::uint64_t> la_trace_states;
        std::vector<int> la_cand_pff;
        std::size_t la_stride = 8;
        std::size_t la_exp_since = 0;
        std::size_t la_stall_streak = 0;
        if (opts.use_v25_decoupled && !op_to_cop.empty()) {
            la_cur_st.assign(static_cast<std::size_t>(dec_words_), 0ULL);
            la_cand_st.assign(static_cast<std::size_t>(dec_words_), 0ULL);
            la_trace_cops.reserve(16);
            la_trace_states.reserve(static_cast<std::size_t>(dec_words_) * 16ULL);
        }

    auto try_la_s1 = [&](std::uint32_t start_id,
                         int start_ff,
                         int start_g_new,
                         const std::vector<std::pair<int, int>>& start_rplan) -> int {
        if (!opts.use_v25_decoupled || op_to_cop.empty() || start_rplan.empty()) return 0;
        constexpr int kMaxLaSteps = 16;
        constexpr std::size_t kMaxPlanRules = 64ULL;
        constexpr std::size_t kScanWindow = 32ULL;

        la_rplan = start_rplan;
        const std::size_t n_la = std::min<std::size_t>(la_rplan.size(), kMaxPlanRules);
        auto rp_less = [](const std::pair<int, int>& a, const std::pair<int, int>& b) noexcept {
            return (a.first != b.first) ? (a.first < b.first) : (a.second < b.second);
        };
        if (la_rplan.size() > n_la) {
            std::partial_sort(la_rplan.begin(),
                              la_rplan.begin() + static_cast<std::ptrdiff_t>(n_la),
                              la_rplan.end(), rp_less);
            la_rplan.resize(n_la);
        } else {
            std::sort(la_rplan.begin(), la_rplan.end(), rp_less);
        }

        la_used.assign(n_la, 0U);
        la_trace_cops.clear();
        la_trace_states.clear();
        const std::size_t st_bytes = static_cast<std::size_t>(dec_words_) * sizeof(std::uint64_t);
        std::memcpy(la_cur_st.data(), arena.get(start_id), st_bytes);

        int steps = 0;
        std::size_t scan_start = 0;
        while (steps < kMaxLaSteps && scan_start < n_la) {
            if ((steps & 3) == 0) {
                guard_.check_periodic();
                if (guard_.elapsed_sec() >= sub_deadline) break;
            }
            while (scan_start < n_la && la_used[scan_start]) ++scan_start;
            if (scan_start >= n_la) break;

            int chosen_idx = -1;
            int chosen_ci = -1;
            const std::size_t scan_lim = std::min<std::size_t>(n_la, scan_start + kScanWindow);
            for (std::size_t i = scan_start; i < scan_lim; ++i) {
                if (la_used[i]) continue;
                const std::size_t ridx = static_cast<std::size_t>(la_rplan[i].second);
                const int cbeg = rpg_rule_cops_off_[ridx];
                const int cend = std::min(rpg_rule_cops_off_[ridx + 1], cbeg + 4);
                for (int k = cbeg; k < cend; ++k) {
                    const int op_id = rpg_rule_cops_dat_[static_cast<std::size_t>(k)];
                    if (op_id < 0 || static_cast<std::size_t>(op_id) >= op_to_cop.size()) continue;
                    const int ci = op_to_cop[static_cast<std::size_t>(op_id)];
                    if (ci >= 0 && is_cop_applicable(la_cur_st.data(), ci)) {
                        chosen_idx = static_cast<int>(i);
                        chosen_ci = ci;
                        break;
                    }
                }
                if (chosen_idx >= 0) break;
            }
            if (chosen_idx < 0) break;

            la_used[static_cast<std::size_t>(chosen_idx)] = 1U;
            apply_cop_and_close(la_cur_st.data(), chosen_ci, la_cand_st.data());

            if (is_s1_goal(la_cand_st.data())) {
                std::uint32_t cur_parent = start_id;
                std::uint32_t cur_depth = dmetas[static_cast<std::size_t>(start_id)].g_depth;
                for (int si = 0; si < steps; ++si) {
                    DecNodeMeta im;
                    im.parent_id = static_cast<std::int32_t>(cur_parent);
                    im.cop_idx = la_trace_cops[static_cast<std::size_t>(si)];
                    im.g_depth = cur_depth + 1U;
                    const std::uint64_t* sp =
                        la_trace_states.data() +
                        static_cast<std::size_t>(si) * static_cast<std::size_t>(dec_words_);
                    cur_parent = arena.push_state(sp);
                    dmetas.push_back(im);
                    ++cur_depth;
                }
                DecNodeMeta gm;
                gm.parent_id = static_cast<std::int32_t>(cur_parent);
                gm.cop_idx = chosen_ci;
                gm.g_depth = cur_depth + 1U;
                const std::uint32_t goal_cid = arena.push_state(la_cand_st.data());
                dmetas.push_back(gm);
                if (accept_s1_goal(goal_cid)) return 1;
                if (dead_mid_cnt >= kMaxDeadMid) return -1;
                return 0;
            }

            if (visited.find(la_cand_st.data(), arena) != FlatStateHashSet::EMPTY) break;
            bool in_trace = (std::memcmp(la_cand_st.data(), arena.get(start_id), st_bytes) == 0);
            for (int ti = 0; ti < steps && !in_trace; ++ti) {
                const std::uint64_t* tp =
                    la_trace_states.data() +
                    static_cast<std::size_t>(ti) * static_cast<std::size_t>(dec_words_);
                if (std::memcmp(la_cand_st.data(), tp, st_bytes) == 0) in_trace = true;
            }
            if (in_trace) break;

            la_trace_cops.push_back(chosen_ci);
            la_trace_states.insert(la_trace_states.end(),
                                   la_cand_st.data(),
                                   la_cand_st.data() + dec_words_);
            la_cur_st.swap(la_cand_st);
            ++steps;
        }

        auto note_stall = [&]() {
            ++la_stall_streak;
            if (la_stall_streak >= 4 && la_stride < 128ULL) {
                la_stride = std::min<std::size_t>(128ULL, la_stride * 2ULL);
            }
        };
        if (steps < 2) {
            note_stall();
            return 0;
        }

        fill_ws_dec(la_cur_st.data(), la_ws);
        const int end_ff = eval_decoupled_ff(la_ws, la_cur_st.data(), la_cand_pff, nullptr,
                                             &s1_goal_props, &s1_is_goal, false);
        if (end_ff < 0) {
            note_stall();
            return 0;
        }
        const int end_g_new = count_s1_unsat(la_cur_st.data());
        if (end_ff >= start_ff && end_g_new >= start_g_new) {
            note_stall();
            return 0;
        }

        std::uint32_t cur_parent = start_id;
        std::uint32_t cur_depth = dmetas[static_cast<std::size_t>(start_id)].g_depth;
        bool committed = false;
        for (int si = 0; si < steps; ++si) {
            const bool is_end = (si + 1 == steps);
            const std::uint64_t* sp =
                la_trace_states.data() +
                static_cast<std::size_t>(si) * static_cast<std::size_t>(dec_words_);
            SearchNodeMeta sm;
            auto [new_cid, ins] = visited.insert_if_absent(sp, arena, sm, dummy_metas);
            if (!ins) break;
            DecNodeMeta cm;
            cm.parent_id = static_cast<std::int32_t>(cur_parent);
            cm.cop_idx = la_trace_cops[static_cast<std::size_t>(si)];
            cm.g_depth = cur_depth + 1U;
            dmetas.push_back(cm);
            const std::uint32_t s = eager_seq++;
            if (is_end) {
                committed = true;
                const float f_ff = static_cast<float>(end_ff);
                const float f_gn = static_cast<float>(end_g_new);
                q[0].push(LazyDecEdge{f_ff, f_gn, s, new_cid, -1});
                q[1].push(LazyDecEdge{f_ff, f_gn, s, new_cid, -1});
                const float nov_h1 =
                    static_cast<float>(end_g_new * 8192 + std::min(end_ff, 8191));
                q[2].push(LazyDecEdge{nov_h1, 0.0f, s, new_cid, -1});
            } else {
                q[0].push(LazyDecEdge{static_cast<float>(start_ff) + 1.0f,
                                      static_cast<float>(start_g_new), s, new_cid, -1});
            }
            cur_parent = new_cid;
            ++cur_depth;
        }
        if (committed) {
            la_stall_streak = 0;
            la_stride = 8;
        } else {
            note_stall();
        }
        return 0;
    };

    auto expand_s1 = [&](std::uint32_t u, int cur_ff, int cur_g_new) -> int {
        ++s1_expanded;
        const std::uint64_t* up = arena.get(u);
        generate_center_ops(up, cand_cops);
        app_cops.clear();
        for (int ci : cand_cops) {
            if (is_cop_applicable(up, ci)) app_cops.push_back(ci);
        }

        ++exp_tag;
        for (int o : pff) op_pref_tag[static_cast<std::size_t>(o)] = exp_tag;
        if (s1_nov1_set_bits > kS1Nov1ResetBits) {
            std::fill(s1_nov1.begin(), s1_nov1.end(), 0ULL);
            s1_nov1_set_bits = 0;
        }
        if (opts.use_v27_dec && opts.op_seed != 0ULL && app_cops.size() > 1ULL) {
            const std::size_t rot = static_cast<std::size_t>(
                dec_hash64_2(opts.op_seed, static_cast<std::uint64_t>(u)) % app_cops.size());
            if (rot != 0ULL) {
                std::rotate(app_cops.begin(),
                            app_cops.begin() + static_cast<std::ptrdiff_t>(rot),
                            app_cops.end());
            }
        }

        compute_cdist(up);
        const std::uint32_t child_depth = dmetas[static_cast<std::size_t>(u)].g_depth + 1U;
        const float f_ff = static_cast<float>(cur_ff);

        for (int ci : app_cops) {
            const auto& co = cops_[static_cast<std::size_t>(ci)];
            const bool is_pref = (op_pref_tag[static_cast<std::size_t>(co.op_id)] == exp_tag);

            // Compute exact child_g_new delta & minimum causal distance in O(|center_effs|).
            int child_g_new = cur_g_new;
            int min_cd = 999;
            for (const auto& ce : co.center_effs) {
                const int old_v = read_cv(up, ce.var);
                if (old_v == ce.val) continue;
                const int cd = cdist[static_cast<std::size_t>(ce.var)];
                if (cd < min_cd) min_cd = cd;
                const int tgt = g_new_target[static_cast<std::size_t>(ce.var)];
                if (tgt >= 0) {
                    if (old_v == tgt && ce.val != tgt) ++child_g_new;
                    else if (old_v != tgt && ce.val == tgt) --child_g_new;
                }
            }
            if (co.has_unprecond_del) {
                const auto& raw_op = task_.operators[static_cast<std::size_t>(co.op_id)];
                for (int df : raw_op.del_effects) {
                    if (df >= 0 && df < nb) {
                        const int v = fdr_.fact_to_var(df);
                        const std::size_t vi = static_cast<std::size_t>(v);
                        if (var_is_live_[vi] && var_to_leaf_[vi] < 0 &&
                            read_cv(up, v) == fdr_.fact_to_val(df) && none_val_[vi] >= 0) {
                            const int nv = none_val_[vi];
                            const int cd = cdist[vi];
                            if (cd < min_cd) min_cd = cd;
                            const int tgt = g_new_target[vi];
                            if (tgt >= 0) {
                                if (read_cv(up, v) == tgt && nv != tgt) ++child_g_new;
                                else if (read_cv(up, v) != tgt && nv == tgt) --child_g_new;
                            }
                        }
                    }
                }
            }

            const std::uint32_t s = seq++;
            edge_popped.push_back(0U);
            const float f_cgn = static_cast<float>(child_g_new);
            q[0].push(LazyDecEdge{f_ff, f_cgn, s, u, ci});
            if (is_pref) {
                q[1].push(LazyDecEdge{f_ff, f_cgn, s, u, ci});
            }

            // Width-1 novelty partitioned by (#unsat(G_new_c), h_FF(G_new_c)):
            // Separate constructive atoms (val != ws0_val[v] or achieving a G_new_c goal)
            // from regressive atoms (val == ws0_val[v]) so ramp construction has zero interference.
            const std::uint64_t npk =
                dec_hash64_2(static_cast<std::uint64_t>(child_g_new),
                             static_cast<std::uint64_t>(cur_ff));
            bool w1_constructive = false;
            bool w1_regressive = false;
            auto is_constructive_val = [&](int var, int old_val, int new_val) noexcept -> bool {
                const std::size_t vi = static_cast<std::size_t>(var);
                const int tgt = g_new_target[vi];
                if (new_val != ws0_vals[vi] || new_val == tgt) return true;
                if (tgt >= 0 && vi < center_goal_dtg_dist_.size() && !center_goal_dtg_dist_[vi].empty()) {
                    const auto& dist = center_goal_dtg_dist_[vi];
                    if (old_val >= 0 && static_cast<std::size_t>(old_val) < dist.size() &&
                        new_val >= 0 && static_cast<std::size_t>(new_val) < dist.size() &&
                        dist[static_cast<std::size_t>(new_val)] < dist[static_cast<std::size_t>(old_val)]) {
                        return true;
                    }
                }
                return false;
            };
            for (const auto& ce : co.center_effs) {
                const int old_v = read_cv(up, ce.var);
                if (ce.val == old_v) continue;
                const std::uint64_t a =
                    static_cast<std::uint64_t>(cvar_atom_off[static_cast<std::size_t>(ce.var)] + ce.val);
                if (mark_s1_nov1(dec_hash64_2(npk, a) & kDecNov1Mask)) {
                    if (is_constructive_val(ce.var, old_v, ce.val)) {
                        w1_constructive = true;
                    } else {
                        w1_regressive = true;
                    }
                }
            }
            if (co.has_unprecond_del) {
                const auto& raw_op = task_.operators[static_cast<std::size_t>(co.op_id)];
                for (int df : raw_op.del_effects) {
                    if (df >= 0 && df < nb) {
                        const int v = fdr_.fact_to_var(df);
                        const std::size_t vi = static_cast<std::size_t>(v);
                        const int old_v = read_cv(up, v);
                        if (var_is_live_[vi] && var_to_leaf_[vi] < 0 &&
                            old_v == fdr_.fact_to_val(df) && none_val_[vi] >= 0) {
                            const int nv = none_val_[vi];
                            const std::uint64_t a =
                                static_cast<std::uint64_t>(cvar_atom_off[vi] + nv);
                            if (mark_s1_nov1(dec_hash64_2(npk, a) & kDecNov1Mask)) {
                                if (is_constructive_val(v, old_v, nv)) {
                                    w1_constructive = true;
                                } else {
                                    w1_regressive = true;
                                }
                            }
                        }
                    }
                }
            }
            const float nov_h1 =
                static_cast<float>(child_g_new * 8192 + std::min(cur_ff, 8191));
            const float nov_h2 =
                (is_pref ? 0.0f : 1024.0f) + static_cast<float>(min_cd) +
                0.001f * static_cast<float>(std::min<std::uint32_t>(child_depth, 50000U));
            if (w1_constructive) {
                q[2].push(LazyDecEdge{nov_h1, nov_h2, s, u, ci});
            } else if (w1_regressive) {
                q[3].push(LazyDecEdge{nov_h1, nov_h2, s, u, ci});
            }
        }
        return 0;
    };

    {
        if (opts.use_v25_decoupled && !rplan.empty()) {
            const int rc = try_la_s1(rid, hv0, best_g_new, rplan);
            if (rc > 0) return true;
            if (rc < 0) return false;
        }
        expand_s1(rid, hv0, best_g_new);
    }

    const std::size_t s1_nov_bytes = s1_nov1.size() * sizeof(std::uint64_t);
    while (true) {
        if ((s1_pops & 31ULL) == 0ULL) {
            guard_.check_periodic();
            const double now = guard_.elapsed_sec();
            if (now >= sub_deadline) break;
            if (s1_expanded >= 256ULL && (now - last_progress_sec) >= sub_stall) break;
            if (opts.max_expansions > 0 && s1_expanded >= opts.max_expansions) break;

            std::size_t q_bytes = 0;
            for (int k = 0; k < kNumS1Q; ++k) q_bytes += q[k].bytes_used();
            const std::size_t cur_bytes =
                arena.bytes_used() + visited.bytes_used() + dmetas.bytes_used() +
                dummy_metas.bytes_used() + q_bytes + edge_popped.bytes_used() + s1_nov_bytes;
            const std::size_t s1_byte_cap =
                (opts.max_bytes > 0) ? ((opts.max_bytes * 70ULL) / 100ULL) : (256ULL << 20);
            const bool rss_hit =
                (guard_.memory_limit_mb() > 0) &&
                (guard_.current_rss_bytes() >= (mem_limit_bytes * 72ULL) / 100ULL);
            const bool vsize_hit =
                (guard_.memory_limit_mb() > 0) &&
                (guard_.current_vsize_bytes() >= (mem_limit_bytes * 76ULL) / 100ULL);
            if (cur_bytes >= s1_byte_cap || rss_hit || vsize_hit) break;
        }

        int best_k = -1;
        std::int64_t bp = std::numeric_limits<std::int64_t>::max();
        for (int k = 0; k < kNumS1Q; ++k) {
            if (!q[k].empty() && prio[k] < bp) {
                bp = prio[k];
                best_k = k;
            }
        }
        if (best_k < 0) break; // Never return Unsolvable from Stage 1 — fall back to full G!
        for (int k = 0; k < kNumS1Q; ++k) {
            if (q[k].empty() && prio[k] < bp) prio[k] = bp;
        }

        const LazyDecEdge e = q[best_k].top();
        q[best_k].pop();
        ++s1_pops;

        std::uint32_t cid = 0;
        if (e.cop_idx < 0) {
            cid = e.parent_id;
            if (dmetas[static_cast<std::size_t>(cid)].flags & 1U) continue;
            dmetas[static_cast<std::size_t>(cid)].flags |= 1U;
            std::memcpy(next_st.data(),
                        arena.get(cid),
                        static_cast<std::size_t>(dec_words_) * sizeof(std::uint64_t));
        } else {
            if (edge_popped[static_cast<std::size_t>(e.seq)]) continue;
            edge_popped[static_cast<std::size_t>(e.seq)] = 1U;
            apply_cop_and_close(arena.get(e.parent_id), e.cop_idx, next_st.data());
            if (visited.find(next_st.data(), arena) != FlatStateHashSet::EMPTY) continue;

            SearchNodeMeta sm;
            auto [new_cid, ins] = visited.insert_if_absent(next_st.data(), arena, sm, dummy_metas);
            if (!ins) continue;
            DecNodeMeta cm;
            cm.parent_id = static_cast<std::int32_t>(e.parent_id);
            cm.cop_idx = e.cop_idx;
            cm.g_depth = dmetas[static_cast<std::size_t>(e.parent_id)].g_depth + 1U;
            cm.flags = 1U;
            dmetas.push_back(cm);
            cid = new_cid;

            if (is_s1_goal(next_st.data())) {
                if (accept_s1_goal(cid)) return true;
                if (dead_mid_cnt >= kMaxDeadMid) break;
                continue;
            }
        }

        static constexpr std::int64_t kQStep[kNumS1Q] = {2, 1, 1, 4};
        prio[best_k] += kQStep[best_k];

        const int cur_g_new = count_s1_unsat(next_st.data());
        fill_ws_dec(next_st.data(), ws_dec);
        const int hv = eval_decoupled_ff(ws_dec, next_st.data(), pff,
                                         opts.use_v25_decoupled ? &rplan : nullptr,
                                         &s1_goal_props, &s1_is_goal, false);
        if (hv < 0) continue;

        const bool imp = (hv < best_ff) || (cur_g_new < best_g_new);
        if (cur_g_new < best_g_new) best_g_new = cur_g_new;
        if (hv < best_ff) best_ff = hv;
        if (imp) {
            last_progress_sec = guard_.elapsed_sec();
            exp_since_improve = 0;
            prio[1] = std::min(prio[1], bp) - 8;
        } else {
            if (best_k == 1 && prio[1] < bp) {
                // Non-improving preferred pop: yield immediately to Q_NOV_CONSTRUCTIVE.
                prio[1] = bp;
            }
            if (++exp_since_improve >= 256ULL) {
                exp_since_improve = 0;
                prio[2] = std::min(prio[2], bp) - 16;
            }
        }

        if (opts.use_v25_decoupled && !rplan.empty()) {
            const bool run_la = (imp && la_stall_streak < 32ULL) || (++la_exp_since >= la_stride);
            if (run_la) {
                la_exp_since = 0;
                const int la_rc = try_la_s1(cid, hv, cur_g_new, rplan);
                if (la_rc > 0) return true;
                if (la_rc < 0) break;
            }
        }

        expand_s1(cid, hv, cur_g_new);
    }

        out_exp = s1_expanded;
        if (opts.trace) {
            std::cerr << "dec=" << opts.phase_name << " " << tag_name << "-stop exp=" << s1_expanded
                      << " pops=" << s1_pops << " best_g_new=" << best_g_new
                      << " best_ff=" << best_ff << " dead_mid=" << dead_mid_cnt
                      << " elapsed=" << guard_.elapsed_sec() << '\n';
        }
        return false;
    };

    // Stage 2: Top-Down Convex DTG Peeling (sum d^2) + Iterative Reversible-Preservation Unstranding.
    // Whenever top-down peeling stalls on a stranded high-DTG-distance G_init_c variable v_peak,
    // relax already-restored G_init_c variables and run a fast width-1 unstranding pass targeting
    // G_new_c U {v_peak == goal[v_peak]}, then resume top-down peeling on full G.
    auto run_stage2_with_unstranding = [&](const WorkingState& ws_mid,
                                           const std::vector<int>& plan1,
                                           std::size_t total_s1_exp) -> bool {
        WorkingState ws_cur = ws_mid;
        std::vector<int> plan_acc = plan1;
        std::size_t total_s2_exp = 0;
        std::size_t total_s2_gen = 0;
        int last_unstrand_var = -1;
        std::unordered_set<std::uint64_t> seen_round_hashes;
        constexpr int kMaxUnstrandRounds = 24;

        for (int round = 0; round < kMaxUnstrandRounds; ++round) {
            if (task_.is_goal(ws_cur)) {
                return commit_full_plan(plan_acc, plan1.size(), total_s1_exp, total_s2_exp, total_s2_gen);
            }
            {
                std::uint64_t rh = 0x9e3779b97f4a7c15ULL;
                for (std::uint64_t w : ws_cur.words) rh = dec_hash64_2(rh, w);
                if (!seen_round_hashes.insert(rh).second) break;
            }
            const double now_s2 = guard_.elapsed_sec();
            double rem_s2 = 30.0;
            if (opts.deadline_sec > 0.0 && opts.deadline_sec < 1e15) {
                rem_s2 = std::max(0.0, opts.deadline_sec - now_s2);
            } else if (guard_.time_limit_sec() > 0.0) {
                rem_s2 = std::max(0.0, guard_.time_limit_sec() - now_s2);
            }
            if (rem_s2 < 0.15) break;
            const double s2_budget =
                (round == 0) ? std::min(rem_s2 * 0.80, std::max(2.0, rem_s2 - 0.3))
                             : std::min(rem_s2 * 0.70, std::max(1.5, rem_s2 - 0.2));

            DecoupledOptions s2_opts = opts;
            s2_opts.use_landmarks = false;
            s2_opts.deadline_sec = now_s2 + s2_budget;
            s2_opts.extend_deadline_sec = 0.0;
            s2_opts.win_deadline_sec = 0.0;
            s2_opts.stall_sec = std::min(4.0, std::max(1.5, s2_budget * 0.45));
            s2_opts.phase_name = opts.phase_name + "-s2";

            SearchResult res2;
            std::vector<int> plan2_ids;
            WorkingState ws_stuck;
            std::vector<int> peel_pfx;
            int stuck_peel_sq = 0;
            bool ok2 = false;
            {
                struct Stage2Guard {
                    bool& flag;
                    explicit Stage2Guard(bool& f) noexcept : flag(f) { flag = true; }
                    ~Stage2Guard() noexcept { flag = false; }
                } s2_guard(in_stage2_);
                ok2 = run_core(ws_cur, s2_opts, res2, &plan2_ids, &ws_stuck, &peel_pfx, &stuck_peel_sq);
            }
            total_s2_exp += res2.expanded;
            total_s2_gen += res2.generated;

            if (ok2 && res2.status == SearchStatus::Solved) {
                plan_acc.insert(plan_acc.end(), plan2_ids.begin(), plan2_ids.end());
                return commit_full_plan(plan_acc, plan1.size(), total_s1_exp, total_s2_exp, total_s2_gen);
            }
            if (ok2 && res2.status == SearchStatus::Unsolvable) {
                return false;
            }
            if (!peel_pfx.empty()) {
                plan_acc.insert(plan_acc.end(), peel_pfx.begin(), peel_pfx.end());
                ws_cur = std::move(ws_stuck);
                if (task_.is_goal(ws_cur)) {
                    return commit_full_plan(plan_acc, plan1.size(), total_s1_exp, total_s2_exp,
                                            total_s2_gen);
                }
            }

            // Identify unsatisfied G_init_c peaks (or perturbed G_new_c goals) to unstrand.
            std::vector<std::uint64_t> pk_cur(static_cast<std::size_t>(fdr_.words_per_state()), 0ULL);
            fdr_.pack(ws_cur, pk_cur.data());
            std::vector<std::pair<int, VarVal>> unsat_init;
            for (const auto& gv : g_init) {
                const int cur_v = fdr_.read_var_packed(pk_cur.data(), gv.var);
                if (cur_v != gv.val) {
                    int dist = 1;
                    const std::size_t vi = static_cast<std::size_t>(gv.var);
                    if (vi < center_goal_dtg_dist_.size() &&
                        static_cast<std::size_t>(cur_v) < center_goal_dtg_dist_[vi].size()) {
                        dist = center_goal_dtg_dist_[vi][static_cast<std::size_t>(cur_v)];
                    }
                    unsat_init.emplace_back(dist, gv);
                }
            }
            int unsat_new_cnt = 0;
            for (const auto& gv : g_new) {
                if (fdr_.read_var_packed(pk_cur.data(), gv.var) != gv.val) ++unsat_new_cnt;
            }

            auto rem_time_now = [&]() -> double {
                const double now_t = guard_.elapsed_sec();
                if (opts.deadline_sec > 0.0 && opts.deadline_sec < 1e15) {
                    return std::max(0.0, opts.deadline_sec - now_t);
                }
                if (guard_.time_limit_sec() > 0.0) {
                    return std::max(0.0, guard_.time_limit_sec() - now_t);
                }
                return 30.0;
            };

            // Case 1: All G_init_c restored, but Stage 2 perturbed a G_new_c goal while peeling.
            if (unsat_init.empty()) {
                if (unsat_new_cnt == 0) break;
                const double rem_u = rem_time_now();
                if (rem_u < 0.25) break;
                const double now_u = guard_.elapsed_sec();
                const double u_budget = std::min(2.0, rem_u * 0.35);
                WorkingState ws_restored;
                std::vector<int> r_plan;
                std::size_t r_exp = 0;
                const bool r_ok = run_s1_target(ws_cur, g_new, now_u + u_budget,
                                                std::min(1.2, u_budget * 0.70),
                                                ws_restored, r_plan, r_exp, "restore-gnew");
                total_s2_exp += r_exp;
                if (!r_ok) break;
                plan_acc.insert(plan_acc.end(), r_plan.begin(), r_plan.end());
                ws_cur = std::move(ws_restored);
                continue;
            }

            std::sort(unsat_init.begin(), unsat_init.end(),
                      [](const auto& a, const auto& b) {
                          if (a.first != b.first) return a.first > b.first;
                          return a.second.var < b.second.var;
                      });

            // Case 2: Try up to 2 highest-DTG-distance stranded G_init_c peaks.
            // If direct unstranding (locking all G_new_c) stalls because v_peak is trapped behind
            // causal-neighbor G_new_c goals, apply pure SAS+ Causal-Neighbor Relaxation:
            //   Sub-step A: clear v_peak while relaxing N_cg(v_peak) \cap G_new_c
            //   Sub-step B: rebuild N_cg(v_peak) \cap G_new_c while keeping v_peak == goal[v_peak] locked!
            std::vector<std::size_t> cand_order;
            for (std::size_t i = 0; i < unsat_init.size() && cand_order.size() < 2ULL; ++i) {
                if (unsat_init.size() >= 2ULL && peel_pfx.empty() &&
                    unsat_init[i].second.var == last_unstrand_var) {
                    continue;
                }
                cand_order.push_back(i);
            }
            if (cand_order.empty()) cand_order.push_back(0);

            bool unstranded_any = false;
            for (std::size_t ci_idx : cand_order) {
                const VarVal v_peak = unsat_init[ci_idx].second;
                const int peak_d = unsat_init[ci_idx].first;
                const double rem_u = rem_time_now();
                if (rem_u < 0.25) break;

                std::vector<VarVal> unstrand_goals = g_new;
                unstrand_goals.push_back(v_peak);

                const double now_u = guard_.elapsed_sec();
                const double u_budget = std::min(2.2, rem_u * 0.35);
                WorkingState ws_unstranded;
                std::vector<int> u_plan;
                std::size_t u_exp = 0;
                const bool u_ok = run_s1_target(ws_cur, unstrand_goals, now_u + u_budget,
                                                std::min(1.4, u_budget * 0.70),
                                                ws_unstranded, u_plan, u_exp, "unstrand");
                total_s2_exp += u_exp;
                if (u_ok) {
                    if (opts.trace) {
                        std::cerr << "dec=" << opts.phase_name << " unstrand r=" << round
                                  << " peak_d=" << peak_d << " peel_sq=" << stuck_peel_sq
                                  << " u_exp=" << u_exp << " u_len=" << u_plan.size()
                                  << " elapsed=" << guard_.elapsed_sec() << '\n';
                    }
                    last_unstrand_var = v_peak.var;
                    plan_acc.insert(plan_acc.end(), u_plan.begin(), u_plan.end());
                    ws_cur = std::move(ws_unstranded);
                    unstranded_any = true;
                    break;
                }

                // Direct unstranding stalled -> Causal-Neighbor Relaxation (1-hop, fallback 2-hop).
                std::vector<std::uint8_t> is_rel_nbr(static_cast<std::size_t>(num_vars_), 0);
                auto collect_cg_nbrs = [&](int max_hops) -> int {
                    std::fill(is_rel_nbr.begin(), is_rel_nbr.end(), 0);
                    std::vector<int> dist_cg(static_cast<std::size_t>(num_vars_), 999);
                    std::vector<int> q_cg;
                    dist_cg[static_cast<std::size_t>(v_peak.var)] = 0;
                    q_cg.push_back(v_peak.var);
                    for (std::size_t qi = 0; qi < q_cg.size(); ++qi) {
                        const int w = q_cg[qi];
                        const int nd = dist_cg[static_cast<std::size_t>(w)] + 1;
                        if (nd > max_hops) continue;
                        if (w >= 0 && static_cast<std::size_t>(w) < center_rev_cg_.size()) {
                            for (int u : center_rev_cg_[static_cast<std::size_t>(w)]) {
                                if (dist_cg[static_cast<std::size_t>(u)] > nd) {
                                    dist_cg[static_cast<std::size_t>(u)] = nd;
                                    q_cg.push_back(u);
                                }
                            }
                        }
                    }
                    int cnt = 0;
                    for (const auto& gv : g_new) {
                        if (dist_cg[static_cast<std::size_t>(gv.var)] <= max_hops) {
                            is_rel_nbr[static_cast<std::size_t>(gv.var)] = 1;
                            ++cnt;
                        }
                    }
                    return cnt;
                };

                int prev_n_rel = 0;
                for (int max_hops = 1; max_hops <= 2 && !unstranded_any; ++max_hops) {
                    const int n_rel = collect_cg_nbrs(max_hops);
                    if (n_rel <= prev_n_rel) continue;
                    prev_n_rel = n_rel;

                    const double rem_ab = rem_time_now();
                    if (rem_ab < 0.4) break;

                    std::vector<VarVal> goals_a;
                    goals_a.reserve(g_new.size() + 1ULL);
                    for (const auto& gv : g_new) {
                        if (!is_rel_nbr[static_cast<std::size_t>(gv.var)]) goals_a.push_back(gv);
                    }
                    goals_a.push_back(v_peak);

                    const double now_a = guard_.elapsed_sec();
                    const double a_budget = std::min(1.6, rem_ab * 0.30);
                    WorkingState ws_a;
                    std::vector<int> plan_a;
                    std::size_t a_exp = 0;
                    const bool ok_a = run_s1_target(ws_cur, goals_a, now_a + a_budget,
                                                    std::min(1.0, a_budget * 0.70),
                                                    ws_a, plan_a, a_exp, "unstrand-A");
                    total_s2_exp += a_exp;
                    if (!ok_a) continue;

                    const double rem_b = rem_time_now();
                    if (rem_b < 0.25) break;
                    const double now_b = guard_.elapsed_sec();
                    const double b_budget = std::min(2.2, rem_b * 0.40);
                    WorkingState ws_b;
                    std::vector<int> plan_b;
                    std::size_t b_exp = 0;
                    const bool ok_b = run_s1_target(ws_a, unstrand_goals, now_b + b_budget,
                                                    std::min(1.4, b_budget * 0.70),
                                                    ws_b, plan_b, b_exp, "unstrand-B");
                    total_s2_exp += b_exp;
                    if (ok_b) {
                        if (opts.trace) {
                            std::cerr << "dec=" << opts.phase_name << " unstrand-cg r=" << round
                                      << " hops=" << max_hops << " peak_d=" << peak_d
                                      << " n_rel=" << n_rel << " a_exp=" << a_exp
                                      << " b_exp=" << b_exp
                                      << " elapsed=" << guard_.elapsed_sec() << '\n';
                        }
                        last_unstrand_var = v_peak.var;
                        plan_acc.insert(plan_acc.end(), plan_a.begin(), plan_a.end());
                        plan_acc.insert(plan_acc.end(), plan_b.begin(), plan_b.end());
                        ws_cur = std::move(ws_b);
                        unstranded_any = true;
                        break;
                    }
                }
                if (unstranded_any) break;
            }
            if (!unstranded_any) break;
        }
        return false;
    };

    // Build descending initial-DTG-distance (D_0) cumulative curriculum for multi-tier G_new_c:
    // solving highest-D_0 goals first on an uncluttered board prevents easy low-D_0 goals from
    // walling off high-D_0 targets, while reusing ramps across descending tiers.
    std::vector<int> g_new_d0(g_new.size(), 1);
    std::vector<int> distinct_d0;
    int max_d0 = 1;
    for (std::size_t i = 0; i < g_new.size(); ++i) {
        const std::size_t vi = static_cast<std::size_t>(g_new[i].var);
        const int v0 = ws0_vals[vi];
        int d0 = 1;
        if (vi < center_goal_dtg_dist_.size() &&
            v0 >= 0 && static_cast<std::size_t>(v0) < center_goal_dtg_dist_[vi].size()) {
            const int dv = center_goal_dtg_dist_[vi][static_cast<std::size_t>(v0)];
            if (dv > 0 && dv < 1000000) d0 = dv;
        }
        g_new_d0[i] = d0;
        if (d0 > max_d0) max_d0 = d0;
        distinct_d0.push_back(d0);
    }
    std::sort(distinct_d0.begin(), distinct_d0.end(), std::greater<int>());
    distinct_d0.erase(std::unique(distinct_d0.begin(), distinct_d0.end()), distinct_d0.end());

    std::vector<std::vector<VarVal>> tiers;
    if (g_new.size() >= 6ULL && max_d0 >= 3 && distinct_d0.size() >= 2ULL) {
        for (int d_th : distinct_d0) {
            if (d_th < 3) break;
            std::vector<VarVal> tier;
            for (std::size_t i = 0; i < g_new.size(); ++i) {
                if (g_new_d0[i] >= d_th) tier.push_back(g_new[i]);
            }
            if (!tier.empty() && (tiers.empty() || tier.size() > tiers.back().size())) {
                tiers.push_back(std::move(tier));
            }
        }
        if (tiers.empty() || tiers.back().size() < g_new.size()) {
            tiers.push_back(g_new);
        }
    } else {
        tiers.push_back(g_new);
    }

    std::size_t total_s1_exp = 0;
    {
        WorkingState ws_cur = ws0;
        std::vector<int> plan1_acc;
        bool tiers_ok = true;
        for (std::size_t ti = 0; ti < tiers.size(); ++ti) {
            const double now_t = guard_.elapsed_sec();
            if (now_t >= s1_deadline) {
                tiers_ok = false;
                break;
            }
            const double rem_t = s1_deadline - now_t;
            const std::size_t rem_cnt = tiers.size() - ti;
            const double t_stall =
                (tiers.size() == 1ULL)
                    ? s1_stall
                    : std::min(4.0, std::max(1.5, rem_t / static_cast<double>(rem_cnt)));
            WorkingState ws_nxt_tier;
            std::vector<int> seg_plan;
            std::size_t seg_exp = 0;
            const bool ok_t = run_s1_target(ws_cur, tiers[ti], s1_deadline, t_stall,
                                            ws_nxt_tier, seg_plan, seg_exp,
                                            (tiers.size() == 1ULL) ? "s1" : "tier");
            total_s1_exp += seg_exp;
            if (!ok_t) {
                tiers_ok = false;
                break;
            }
            plan1_acc.insert(plan1_acc.end(), seg_plan.begin(), seg_plan.end());
            ws_cur = std::move(ws_nxt_tier);
        }
        if (tiers_ok) {
            if (run_stage2_with_unstranding(ws_cur, plan1_acc, total_s1_exp)) return true;
        }
    }

    // If multi-tier curriculum stalled early and Stage-1 budget remains, attempt single-shot G_new_c.
    if (tiers.size() > 1ULL && guard_.elapsed_sec() + 0.5 < s1_deadline) {
        WorkingState ws_mid;
        std::vector<int> plan1_single;
        std::size_t single_exp = 0;
        if (run_s1_target(ws0, g_new, s1_deadline, s1_stall, ws_mid, plan1_single, single_exp, "s1")) {
            total_s1_exp += single_exp;
            if (run_stage2_with_unstranding(ws_mid, plan1_single, total_s1_exp)) return true;
        }
    }

    return false;
}

struct DecoupledV28Diag {
    static std::size_t dom_pruned(const DecoupledEngine& e) noexcept { return e.last_dom_pruned_; }
    static std::size_t peak_cur_bytes(const DecoupledEngine& e) noexcept {
        return e.last_peak_cur_bytes_;
    }
    static int best_goals(const DecoupledEngine& e) noexcept { return e.last_best_goals_; }
    static int best_lm(const DecoupledEngine& e) noexcept { return e.last_best_lm_; }
    static bool beat_paused(const DecoupledEngine& e) noexcept { return e.last_beat_paused_; }
    static bool hit_vsize_guard(const DecoupledEngine& e) noexcept {
        return e.last_hit_vsize_guard_;
    }
    static bool used_paged_heap(const DecoupledEngine& e) noexcept {
        return e.last_used_paged_heap_;
    }
};

namespace v28_dec_detail {

std::size_t last_dom_pruned(const DecoupledEngine& e) noexcept {
    return DecoupledV28Diag::dom_pruned(e);
}
std::size_t last_peak_cur_bytes(const DecoupledEngine& e) noexcept {
    return DecoupledV28Diag::peak_cur_bytes(e);
}
int last_best_goals(const DecoupledEngine& e) noexcept { return DecoupledV28Diag::best_goals(e); }
int last_best_lm(const DecoupledEngine& e) noexcept { return DecoupledV28Diag::best_lm(e); }
bool last_beat_paused(const DecoupledEngine& e) noexcept {
    return DecoupledV28Diag::beat_paused(e);
}
bool last_hit_vsize_guard(const DecoupledEngine& e) noexcept {
    return DecoupledV28Diag::hit_vsize_guard(e);
}
bool last_used_paged_heap(const DecoupledEngine& e) noexcept {
    return DecoupledV28Diag::used_paged_heap(e);
}

} // namespace v28_dec_detail

struct DecoupledV29Diag {
    static bool used_dom(const DecoupledEngine& e) noexcept { return e.last_used_dom_; }
    static bool used_two_stage(const DecoupledEngine& e) noexcept { return e.last_used_two_stage_; }
};

namespace v29_dec_detail {

bool last_used_dom(const DecoupledEngine& e) noexcept {
    return DecoupledV29Diag::used_dom(e);
}
bool last_used_two_stage(const DecoupledEngine& e) noexcept {
    return DecoupledV29Diag::used_two_stage(e);
}

} // namespace v29_dec_detail

} // namespace autoplan
