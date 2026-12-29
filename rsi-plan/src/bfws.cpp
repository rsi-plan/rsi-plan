#include "bfws.hpp"

#include "heuristic.hpp"
#include "orbit_symmetry.hpp"
#include "por_oneshot.hpp"
#include "state_arena.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstring>
#include <iostream>
#include <limits>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace autoplan {

namespace {

constexpr std::size_t kNov1Bits = 1ULL << 24; // 2 MiB
constexpr std::size_t kNov1Words = kNov1Bits / 64ULL;
constexpr std::uint64_t kNov1Mask = kNov1Bits - 1ULL;

constexpr std::size_t kNov2Bits = 1ULL << 26; // 8 MiB
constexpr std::size_t kNov2Words = kNov2Bits / 64ULL;

constexpr int kMaxRFacts = 256;
constexpr std::size_t kRMaskWords = 4; // 256 bits
constexpr std::size_t kMaxW2Vars = 256;
constexpr std::size_t kMaxStoredRPlans = 8192;
constexpr std::size_t kMaxStoredRPlansV27 = 32768;

constexpr std::uint32_t kBfwsLazyEdgeBit = (1U << 31);
constexpr std::uint32_t kBfwsLazyEdgeMask = kBfwsLazyEdgeBit - 1U;

struct BfwsLazyEdge {
    std::uint32_t parent_id = 0;
    std::int32_t op_id = -1;
    std::int32_t g_goals = 0;
    std::uint8_t flags = 0; // bit 0: lm_stale; bit 1: needs_pot_check (v0.29 deferred pure transfer)
    std::uint64_t ng_epoch = 0;
};
static_assert(sizeof(BfwsLazyEdge) == 24);

inline std::uint64_t splitmix64(std::uint64_t x) noexcept {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

inline std::uint64_t hash64_2(std::uint64_t a, std::uint64_t b) noexcept {
    return splitmix64(splitmix64(a) ^ (b + 0x9e3779b97f4a7c15ULL));
}

inline std::uint64_t hash64_3(std::uint64_t a, std::uint64_t b, std::uint64_t c) noexcept {
    return splitmix64(hash64_2(a, b) ^ c);
}

inline bool test_and_set_bit(std::vector<std::uint64_t>& bits, std::uint64_t idx) noexcept {
    const std::size_t word = static_cast<std::size_t>(idx >> 6);
    const std::uint64_t mask = 1ULL << (idx & 63ULL);
    const bool was_set = (bits[word] & mask) != 0ULL;
    bits[word] |= mask;
    return !was_set;
}

int count_unsat_goals_ws(const Task& task, const WorkingState& ws) {
    int unsat = 0;
    for (int f : task.goal_pos) {
        if (!ws.test(f)) ++unsat;
    }
    for (int f : task.goal_neg) {
        if (ws.test(f)) ++unsat;
    }
    if (task.goal_extra_cond >= 0 && !task.eval_cond_node(task.goal_extra_cond, ws)) {
        ++unsat;
    }
    return unsat;
}

std::vector<std::string> reconstruct_bfws_plan(const Task& task,
                                               const PagedVector<SearchNodeMeta>& metas,
                                               std::uint32_t goal_id,
                                               double& total_cost) {
    std::vector<std::string> plan;
    total_cost = 0.0;
    std::int32_t cur = static_cast<std::int32_t>(goal_id);
    while (cur >= 0) {
        const SearchNodeMeta& m = metas[static_cast<std::size_t>(cur)];
        if (m.op_id >= 0) {
            total_cost += task.operators[static_cast<std::size_t>(m.op_id)].cost;
            plan.emplace_back(task.op_name(m.op_id));
        }
        cur = m.parent_id;
    }
    std::reverse(plan.begin(), plan.end());
    return plan;
}

class BfwsLmArena {
public:
    static constexpr std::size_t kChunkBits = 16;
    static constexpr std::size_t kChunkWords = 1ULL << kChunkBits;
    static constexpr std::size_t kChunkMask = kChunkWords - 1ULL;

    void init(std::size_t lm_words) {
        lm_words_ = lm_words;
        chunks_.clear();
        cur_used_ = kChunkWords;
        total_words_ = 0;
    }

    std::uint32_t allocate() {
        if (chunks_.empty() || cur_used_ + lm_words_ > chunks_.back().size()) {
            const std::size_t cap = std::max(kChunkWords, lm_words_);
            chunks_.emplace_back(cap, 0ULL);
            cur_used_ = 0;
        }
        const std::size_t chunk_idx = chunks_.size() - 1;
        const std::size_t offset_in_chunk = cur_used_;
        cur_used_ += lm_words_;
        total_words_ += lm_words_;
        return static_cast<std::uint32_t>((chunk_idx << kChunkBits) | offset_in_chunk);
    }

    std::uint64_t* ptr(std::uint32_t offset) noexcept {
        return chunks_[static_cast<std::size_t>(offset >> kChunkBits)].data() +
               (static_cast<std::size_t>(offset) & kChunkMask);
    }

    const std::uint64_t* ptr(std::uint32_t offset) const noexcept {
        return chunks_[static_cast<std::size_t>(offset >> kChunkBits)].data() +
               (static_cast<std::size_t>(offset) & kChunkMask);
    }

    std::size_t bytes_used() const noexcept {
        return total_words_ * sizeof(std::uint64_t);
    }

private:
    std::size_t lm_words_ = 0;
    std::size_t cur_used_ = 0;
    std::size_t total_words_ = 0;
    std::vector<std::vector<std::uint64_t>> chunks_;
};

struct RPlanEntry {
    std::vector<int> facts; // <= 256 base facts
    std::array<std::uint64_t, kRMaskWords> init_mask{};
    int count = 0;
};

struct BfwsNodeExtra {
    std::uint32_t r_plan_id = 0;
    std::uint32_t r_mask_idx = 0;
    std::int32_t r_count = 0;
    std::int32_t h_count = 0;
    std::int32_t g_goals = 0;
    std::int32_t ancestor_h_count = 0;
    std::uint32_t ancestor_r_depth = 0;
    std::uint16_t flags = 0; // bit 0: lm_stale; bit 1: lm_committed (metas[u].lm_word_offset/h_lm valid)
    std::uint16_t h_dtg = 0; // v0.29 additive SAS+ DTG goal distance
    std::uint64_t part_key = 0;
    std::uint64_t ng_epoch = 0;
};
static_assert(sizeof(BfwsNodeExtra) == 48);

// Linear-hashing state set exposing single-probe find_with_hash + insert_known_absent_with_hash
// so pre-insert dead-end filtering avoids hashing and bucket-walking twice per novel child.
class BfwsStateHashSet {
public:
    static constexpr std::uint32_t EMPTY = UINT32_MAX;

    explicit BfwsStateHashSet(int words_per_state = 1, std::size_t initial_capacity = 1024)
        : words_per_state_(std::max(1, words_per_state)) {
        const std::size_t cap = std::bit_ceil(std::max<std::size_t>(16, initial_capacity));
        level_ = static_cast<unsigned>(std::countr_zero(cap));
        split_ptr_ = 0;
        mask_lo_ = cap - 1ULL;
        mask_hi_ = (cap << 1) - 1ULL;
        buckets_.resize(cap, EMPTY);
        max_load_ = std::max<std::size_t>(1, (cap * 80ULL) / 100ULL);
    }

    std::size_t size() const noexcept { return size_; }
    std::size_t bytes_used() const noexcept { return buckets_.bytes_used() + next_node_.bytes_used(); }

    std::uint64_t hash_state(const std::uint64_t* words) const noexcept {
        std::uint64_t h = 0x243f6a8885a308d3ULL ^ static_cast<std::uint64_t>(words_per_state_);
        for (int i = 0; i < words_per_state_; ++i) {
            h = splitmix64(h ^ splitmix64(words[i]));
        }
        return h;
    }

    std::uint32_t find_with_hash(const std::uint64_t* packed,
                                 std::uint64_t h,
                                 const StateArena& arena) const noexcept {
        const std::size_t b = bucket_index(h);
        for (std::uint32_t cur = buckets_[b]; cur != EMPTY; cur = next_node_[cur]) {
            if (equal_states(arena.get(cur), packed)) return cur;
        }
        return EMPTY;
    }

    std::uint32_t find(const std::uint64_t* packed, const StateArena& arena) const noexcept {
        return find_with_hash(packed, hash_state(packed), arena);
    }

    template <typename MetaContainer>
    std::uint32_t insert_known_absent_with_hash(const std::uint64_t* packed,
                                                std::uint64_t h,
                                                StateArena& arena,
                                                const SearchNodeMeta& init_meta,
                                                MetaContainer& metas) {
        while (size_ + 1 > max_load_) {
            split_next_bucket(arena);
        }
        const std::size_t b = bucket_index(h);
        const std::uint32_t new_id = arena.push_state(packed);
        metas.push_back(init_meta);
        if (new_id == next_node_.size()) {
            next_node_.push_back(buckets_[b]);
        } else {
            if (next_node_.size() <= new_id) {
                next_node_.resize(static_cast<std::size_t>(new_id) + 1ULL, EMPTY);
            }
            next_node_[new_id] = buckets_[b];
        }
        buckets_[b] = new_id;
        ++size_;
        return new_id;
    }

    template <typename MetaContainer>
    std::pair<std::uint32_t, bool> insert_if_absent(const std::uint64_t* packed,
                                                    StateArena& arena,
                                                    const SearchNodeMeta& init_meta,
                                                    MetaContainer& metas) {
        const std::uint64_t h = hash_state(packed);
        const std::uint32_t existing = find_with_hash(packed, h, arena);
        if (existing != EMPTY) return {existing, false};
        return {insert_known_absent_with_hash(packed, h, arena, init_meta, metas), true};
    }

private:
    bool equal_states(const std::uint64_t* a, const std::uint64_t* b) const noexcept {
        return std::memcmp(
                   a, b, static_cast<std::size_t>(words_per_state_) * sizeof(std::uint64_t)) == 0;
    }

    std::size_t bucket_index(std::uint64_t h) const noexcept {
        const std::size_t b = static_cast<std::size_t>(h) & mask_lo_;
        if (b < split_ptr_) {
            return static_cast<std::size_t>(h) & mask_hi_;
        }
        return b;
    }

    void split_next_bucket(const StateArena& arena) {
        const std::size_t old_bucket = split_ptr_;
        const std::size_t level_size = 1ULL << level_;
        const std::size_t new_bucket = old_bucket + level_size;
        buckets_.push_back(EMPTY);

        std::uint32_t cur = buckets_[old_bucket];
        buckets_[old_bucket] = EMPTY;
        std::uint32_t old_tail = EMPTY;
        std::uint32_t new_tail = EMPTY;

        while (cur != EMPTY) {
            const std::uint32_t nxt = next_node_[cur];
            next_node_[cur] = EMPTY;
            const std::uint64_t h = hash_state(arena.get(cur));
            if ((static_cast<std::size_t>(h) & level_size) == 0ULL) {
                if (old_tail == EMPTY) {
                    buckets_[old_bucket] = cur;
                } else {
                    next_node_[old_tail] = cur;
                }
                old_tail = cur;
            } else {
                if (new_tail == EMPTY) {
                    buckets_[new_bucket] = cur;
                } else {
                    next_node_[new_tail] = cur;
                }
                new_tail = cur;
            }
            cur = nxt;
        }

        ++split_ptr_;
        if (split_ptr_ == level_size) {
            ++level_;
            split_ptr_ = 0;
            mask_lo_ = (1ULL << level_) - 1ULL;
            mask_hi_ = (1ULL << (level_ + 1)) - 1ULL;
        }
        max_load_ = std::max<std::size_t>(1, (buckets_.size() * 80ULL) / 100ULL);
    }

    int words_per_state_ = 1;
    unsigned level_ = 0;
    std::size_t split_ptr_ = 0;
    std::size_t mask_lo_ = 0;
    std::size_t mask_hi_ = 0;
    PagedVector<std::uint32_t> buckets_;
    PagedVector<std::uint32_t> next_node_;
    std::size_t size_ = 0;
    std::size_t max_load_ = 1;
};

struct BfwsOpenEntry {
    std::uint8_t pref_rank = 1;
    std::uint16_t h_dtg = 0; // v0.29 additive SAS+ DTG tie-breaker (zero extra bytes: fits in padding)
    std::int32_t h_count = 0;
    std::int32_t r_count = 0;
    std::uint32_t g_depth = 0;
    std::uint32_t seq = 0;
    std::uint32_t node_id = 0;

    // Min-heap comparator inside each width queue (q_w1, q_rest, q_w3).
    // Lipovetzky & Geffner f_5: h_count (#l or #g), then #r (or h_FF), then pref, then h_dtg, then g_depth, then FIFO.
    bool operator>(const BfwsOpenEntry& o) const noexcept {
        if (h_count != o.h_count) return h_count > o.h_count;
        if (r_count != o.r_count) return r_count > o.r_count;
        if (pref_rank != o.pref_rank) return pref_rank > o.pref_rank;
        if (h_dtg != o.h_dtg) return h_dtg > o.h_dtg;
        if (g_depth != o.g_depth) return g_depth > o.g_depth;
        return seq > o.seq;
    }
};
static_assert(sizeof(BfwsOpenEntry) == 24);

struct ChangedAtom {
    int var = -1;
    std::uint64_t atom = 0;
};

} // namespace

BfwsEngine::BfwsEngine(const Task& task,
                       const FDREncoder& fdr,
                       SuccessorGenerator& sg,
                       TaskSymmetry* symmetry,
                       const LandmarkGraph& lm_graph,
                       ResourceGuard& guard,
                       DeadEndNogoodDB* nogoods,
                       bool enable_dred_axioms,
                       bool enable_axiom_rpg,
                       const PotentialDeadEndDetector* potentials,
                       const AcyclicOneShotDeadEndDetector* acyclic_deadends,
                       bool enable_v23_rpg_dom,
                       bool enable_v23_axioms,
                       bool enable_v24_rpg,
                       Heuristic* shared_heuristic,
                       const FreezeDeadEndDetector* freeze_deadends,
                       bool enable_v25_bfws,
                       const CommutativeOneShotPOR* por)
    : task_(task),
      fdr_(fdr),
      sg_(sg),
      symmetry_(symmetry),
      lm_graph_(lm_graph),
      guard_(guard),
      nogoods_(nogoods),
      potentials_(potentials),
      acyclic_deadends_(acyclic_deadends),
      freeze_deadends_(freeze_deadends),
      por_(por),
      enable_v23_rpg_dom_(enable_v23_rpg_dom),
      enable_v23_axioms_(enable_v23_axioms),
      enable_v24_rpg_(enable_v24_rpg),
      enable_v25_bfws_(enable_v25_bfws),
      num_vars_(fdr.num_vars()),
      shared_heuristic_(shared_heuristic),
      fast_axioms_(task, enable_dred_axioms) {
    // 1. Dense FDR atom numbering and active variable set for exact width-2 novelty
    var_atom_offset_.resize(static_cast<std::size_t>(std::max(0, num_vars_)), 0);
    int cur_off = 0;
    for (int v = 0; v < num_vars_; ++v) {
        var_atom_offset_[static_cast<std::size_t>(v)] = cur_off;
        cur_off += std::max(1, fdr_.var_domain_size(v));
    }
    total_atoms_ = cur_off;

    // 1b. Detect internal grounder-generated split-action transaction lock facts ("(__ap_tx_*").
    // Never inspects domain predicates — only AutoPlan's own grounder split-lock prefix.
    const int n_base_init = std::max(0, task_.num_base_facts);
    if (n_base_init > 0 && task_.fact_names.size() >= static_cast<std::size_t>(n_base_init)) {
        int found_lock_facts = 0;
        for (int f = 0; f < n_base_init; ++f) {
            const std::string& fn = task_.fact_names[static_cast<std::size_t>(f)];
            if (fn.rfind("(__ap_tx_", 0) == 0) {
                if (fact_is_split_tx_.empty()) {
                    fact_is_split_tx_.assign(static_cast<std::size_t>(n_base_init), 0U);
                }
                fact_is_split_tx_[static_cast<std::size_t>(f)] = 1U;
                if (fn.rfind("(__ap_tx_idle__", 0) == 0 && split_idle_fact_ < 0) {
                    split_idle_fact_ = f;
                } else {
                    ++found_lock_facts;
                }
            }
        }
        if (found_lock_facts > 0) {
            has_split_locks_ = true;
            if (split_idle_fact_ >= 0) {
                for (int gf : task_.goal_pos) {
                    if (gf == split_idle_fact_) {
                        split_idle_is_goal_ = true;
                        break;
                    }
                }
            }
            if (num_vars_ > 0) {
                atom_is_split_tx_.assign(static_cast<std::size_t>(std::max(0, total_atoms_)), 0U);
                var_is_split_tx_.assign(static_cast<std::size_t>(num_vars_), 0U);
                if (split_idle_fact_ >= 0) {
                    split_idle_var_ = fdr_.fact_to_var(split_idle_fact_);
                    split_idle_val_ = fdr_.fact_to_val(split_idle_fact_);
                }
                for (int v = 0; v < num_vars_; ++v) {
                    const int ds = std::max(1, fdr_.var_domain_size(v));
                    const int nv = fdr_.var_none_val(v);
                    bool any_real = false;
                    bool any_tx = false;
                    bool any_active_lock = false;
                    for (int val = 0; val < ds; ++val) {
                        const int f = fdr_.var_fact(v, val);
                        if (f >= 0 && f < n_base_init) {
                            if (fact_is_split_tx_[static_cast<std::size_t>(f)] != 0U) {
                                atom_is_split_tx_[static_cast<std::size_t>(
                                    var_atom_offset_[static_cast<std::size_t>(v)] + val)] = 1U;
                                any_tx = true;
                                if (f != split_idle_fact_) {
                                    any_active_lock = true;
                                }
                            } else {
                                any_real = true;
                            }
                        }
                    }
                    if (any_tx && !any_real) {
                        var_is_split_tx_[static_cast<std::size_t>(v)] = 1U;
                        if (nv >= 0 && nv < ds) {
                            atom_is_split_tx_[static_cast<std::size_t>(
                                var_atom_offset_[static_cast<std::size_t>(v)] + nv)] = 1U;
                        }
                    }
                    if (any_active_lock) {
                        split_lock_vars_.push_back(v);
                    }
                }
            }
        }
    }

    // 1c. v0.30 100% structural transaction-lock, transient-buffer, and pure-phase detector.
    //     Detects exact 1-of-k (or open-idle binary) acyclic DAG phase automata without ever
    //     inspecting domain/predicate/action names.
    if (num_vars_ > 0 && n_base_init > 0 && !task_.operators.empty() &&
        !task_.has_axioms() && !task_.has_extra_conds()) {
        const std::size_t n_ops_init = task_.operators.size();
        const std::size_t nf_sz = static_cast<std::size_t>(n_base_init);
        const int wps_init = fdr_.words_per_state();
        std::vector<std::uint64_t> init_pk(static_cast<std::size_t>(wps_init), 0ULL);
        fdr_.pack(task_.initial_state, init_pk.data());
        std::vector<int> init_val(static_cast<std::size_t>(num_vars_), 0);
        for (int v = 0; v < num_vars_; ++v) {
            init_val[static_cast<std::size_t>(v)] = fdr_.read_var_packed(init_pk.data(), v);
        }

        std::vector<std::uint8_t> is_goal_pos(nf_sz, 0U);
        std::vector<std::uint8_t> is_goal_neg(nf_sz, 0U);
        for (int gf : task_.goal_pos) {
            if (gf >= 0 && gf < n_base_init) is_goal_pos[static_cast<std::size_t>(gf)] = 1U;
        }
        for (int gf : task_.goal_neg) {
            if (gf >= 0 && gf < n_base_init) is_goal_neg[static_cast<std::size_t>(gf)] = 1U;
        }

        // Single O(|O|) syntactic pre-scan:
        //   - identify syntactically live ops & s0-applicable ops
        //   - intersect pos_pre across all s0-applicable ops (necessary condition for any positive idle fact)
        //   - track per-fact pre/add/del counts, CE modification, and whether ever prevailed in pos_pre
        std::vector<std::uint8_t> op_live(n_ops_init, 0U);
        std::vector<std::uint32_t> s0_pre_hits(nf_sz, 0U);
        std::vector<std::uint32_t> fact_pre_cnt(nf_sz, 0U);
        std::vector<std::uint32_t> fact_add_cnt(nf_sz, 0U);
        std::vector<std::uint32_t> fact_del_cnt(nf_sz, 0U);
        std::vector<std::uint8_t> fact_in_ce(nf_sz, 0U);
        std::vector<std::uint8_t> fact_pre_not_del(nf_sz, 0U);
        std::uint32_t s0_app_count = 0;
        int first_live_oi = -1;

        {
            std::vector<int> chk_v_stamp(static_cast<std::size_t>(num_vars_), 0);
            std::vector<int> chk_v_val(static_cast<std::size_t>(num_vars_), -1);
            std::vector<int> chk_add_stamp(nf_sz, 0);
            std::vector<int> chk_del_stamp(nf_sz, 0);
            std::vector<int> chk_pre_stamp(nf_sz, 0);
            int cur_st = 0;

            for (std::size_t oi = 0; oi < n_ops_init; ++oi) {
                if ((oi & 16383ULL) == 0ULL) guard_.check_periodic();
                const auto& op = task_.operators[oi];
                ++cur_st;
                bool dead = false;
                bool s0_app = true;
                for (int f : op.pos_pre) {
                    if (f < 0 || f >= n_base_init) {
                        s0_app = false;
                        continue;
                    }
                    const int v = fdr_.fact_to_var(f);
                    const int val = fdr_.fact_to_val(f);
                    if (chk_v_stamp[static_cast<std::size_t>(v)] == cur_st &&
                        chk_v_val[static_cast<std::size_t>(v)] != val) {
                        dead = true;
                        break;
                    }
                    chk_v_stamp[static_cast<std::size_t>(v)] = cur_st;
                    chk_v_val[static_cast<std::size_t>(v)] = val;
                    if (!task_.initial_state.test(f)) s0_app = false;
                }
                if (!dead) {
                    for (int f : op.neg_pre) {
                        if (f < 0 || f >= n_base_init) continue;
                        const int v = fdr_.fact_to_var(f);
                        const int val = fdr_.fact_to_val(f);
                        if (chk_v_stamp[static_cast<std::size_t>(v)] == cur_st &&
                            chk_v_val[static_cast<std::size_t>(v)] == val) {
                            dead = true;
                            break;
                        }
                        if (task_.initial_state.test(f)) s0_app = false;
                    }
                }
                if (dead) continue;

                op_live[oi] = 1U;
                if (first_live_oi < 0) first_live_oi = static_cast<int>(oi);

                for (int f : op.add_effects) {
                    if (f >= 0 && f < n_base_init) {
                        const std::size_t uf = static_cast<std::size_t>(f);
                        if (chk_add_stamp[uf] != cur_st) {
                            chk_add_stamp[uf] = cur_st;
                            ++fact_add_cnt[uf];
                        }
                    }
                }
                for (int f : op.del_effects) {
                    if (f >= 0 && f < n_base_init) {
                        const std::size_t uf = static_cast<std::size_t>(f);
                        if (chk_add_stamp[uf] != cur_st && chk_del_stamp[uf] != cur_st) {
                            chk_del_stamp[uf] = cur_st;
                            ++fact_del_cnt[uf];
                        }
                    }
                }
                for (const auto& ce : op.cond_effects) {
                    for (int f : ce.adds) {
                        if (f >= 0 && f < n_base_init) fact_in_ce[static_cast<std::size_t>(f)] = 1U;
                    }
                    for (int f : ce.dels) {
                        if (f >= 0 && f < n_base_init) fact_in_ce[static_cast<std::size_t>(f)] = 1U;
                    }
                }
                if (s0_app) ++s0_app_count;
                for (int f : op.pos_pre) {
                    if (f < 0 || f >= n_base_init) continue;
                    const std::size_t uf = static_cast<std::size_t>(f);
                    if (chk_pre_stamp[uf] == cur_st) continue;
                    chk_pre_stamp[uf] = cur_st;
                    ++fact_pre_cnt[uf];
                    if (s0_app) ++s0_pre_hits[uf];
                    if (chk_del_stamp[uf] != cur_st) {
                        fact_pre_not_del[uf] = 1U;
                    }
                }
            }
        }

        // Syntactic token arity (number of spaces inside fact name; 0 for 0-ary predicates).
        auto syntactic_fact_arity = [&](int f) noexcept -> int {
            if (f < 0 || static_cast<std::size_t>(f) >= task_.fact_names.size()) return 16;
            const std::string& nm = task_.fact_names[static_cast<std::size_t>(f)];
            int sp = 0;
            for (char c : nm) {
                if (c == ' ') ++sp;
            }
            return sp;
        };

        // Stage A: Fact-level exact 1-of-k phase automaton detection (works identically whether
        // FDREncoder grouped phases into 1 var, mixed them with buffers, or kept binary vars).
        std::vector<int> idle_cands;
        if (s0_app_count > 0U) {
            for (int f = 0; f < n_base_init; ++f) {
                const std::size_t uf = static_cast<std::size_t>(f);
                if (s0_pre_hits[uf] != s0_app_count) continue;
                if (!task_.initial_state.test(f)) continue;
                if (is_goal_neg[uf] != 0U || fact_in_ce[uf] != 0U) continue;
                if (fact_del_cnt[uf] == 0U || fact_add_cnt[uf] == 0U) continue;
                idle_cands.push_back(f);
            }
            if (idle_cands.size() > 16ULL) {
                std::sort(idle_cands.begin(), idle_cands.end(), [&](int a, int b) {
                    const int aa = syntactic_fact_arity(a);
                    const int ab = syntactic_fact_arity(b);
                    if (aa != ab) return aa < ab;
                    const std::uint32_t pa = fact_pre_cnt[static_cast<std::size_t>(a)];
                    const std::uint32_t pb = fact_pre_cnt[static_cast<std::size_t>(b)];
                    if (pa != pb) return pa > pb;
                    return a < b;
                });
                idle_cands.resize(16ULL);
            }
        }

        if (!idle_cands.empty()) {
            std::vector<std::uint8_t> cand_phase_base(nf_sz, 0U);
            std::vector<std::uint8_t> is_tracked_fact(nf_sz, 0U);
            for (int f = 0; f < n_base_init; ++f) {
                const std::size_t uf = static_cast<std::size_t>(f);
                if (!task_.initial_state.test(f) &&
                    is_goal_pos[uf] == 0U &&
                    fact_in_ce[uf] == 0U &&
                    fact_pre_not_del[uf] == 0U &&
                    fact_add_cnt[uf] > 0U) {
                    cand_phase_base[uf] = 1U;
                    if (fact_pre_cnt[uf] > 0U && fact_del_cnt[uf] > 0U) {
                        is_tracked_fact[uf] = 1U;
                    }
                }
            }
            for (int f0 : idle_cands) {
                is_tracked_fact[static_cast<std::size_t>(f0)] = 1U;
            }

            // Build CSR pre_del_ops ONLY for tracked facts (idle_cands U cand_phase_base).
            std::vector<std::uint32_t> pd_offsets(nf_sz + 1ULL, 0U);
            {
                std::vector<int> add_st(nf_sz, 0);
                std::vector<int> del_st(nf_sz, 0);
                int st = 0;
                for (std::size_t oi = 0; oi < n_ops_init; ++oi) {
                    if (op_live[oi] == 0U) continue;
                    if ((oi & 16383ULL) == 0ULL) guard_.check_periodic();
                    const auto& op = task_.operators[oi];
                    ++st;
                    for (int f : op.add_effects) {
                        if (f >= 0 && f < n_base_init) add_st[static_cast<std::size_t>(f)] = st;
                    }
                    bool any_tr = false;
                    for (int f : op.del_effects) {
                        if (f >= 0 && f < n_base_init) {
                            const std::size_t uf = static_cast<std::size_t>(f);
                            if (is_tracked_fact[uf] != 0U && add_st[uf] != st) {
                                del_st[uf] = st;
                                any_tr = true;
                            }
                        }
                    }
                    if (!any_tr) continue;
                    for (int f : op.pos_pre) {
                        if (f >= 0 && f < n_base_init) {
                            const std::size_t uf = static_cast<std::size_t>(f);
                            if (del_st[uf] == st) {
                                ++pd_offsets[uf + 1ULL];
                                del_st[uf] = 0; // deduplicate per op
                            }
                        }
                    }
                }
                for (std::size_t i = 0; i < nf_sz; ++i) pd_offsets[i + 1ULL] += pd_offsets[i];
            }

            std::vector<int> pd_ops(pd_offsets[nf_sz], 0);
            {
                std::vector<std::uint32_t> pd_cur = pd_offsets;
                std::vector<int> add_st(nf_sz, 0);
                std::vector<int> del_st(nf_sz, 0);
                int st = 0;
                for (std::size_t oi = 0; oi < n_ops_init; ++oi) {
                    if (op_live[oi] == 0U) continue;
                    if ((oi & 16383ULL) == 0ULL) guard_.check_periodic();
                    const auto& op = task_.operators[oi];
                    ++st;
                    for (int f : op.add_effects) {
                        if (f >= 0 && f < n_base_init) add_st[static_cast<std::size_t>(f)] = st;
                    }
                    bool any_tr = false;
                    for (int f : op.del_effects) {
                        if (f >= 0 && f < n_base_init) {
                            const std::size_t uf = static_cast<std::size_t>(f);
                            if (is_tracked_fact[uf] != 0U && add_st[uf] != st) {
                                del_st[uf] = st;
                                any_tr = true;
                            }
                        }
                    }
                    if (!any_tr) continue;
                    for (int f : op.pos_pre) {
                        if (f >= 0 && f < n_base_init) {
                            const std::size_t uf = static_cast<std::size_t>(f);
                            if (del_st[uf] == st) {
                                pd_ops[pd_cur[uf]++] = static_cast<int>(oi);
                                del_st[uf] = 0;
                            }
                        }
                    }
                }
            }

            // Cap structural transaction-lock phase automata at compact phase counts (K <= 64,
            // matching grounder.cpp's 2 <= K <= 64 bound). Large >64-phase compiled reaction
            // automata bypass w=1 novelty pruning across too many locked states and flood q_w1.
            constexpr int kMaxStructPhases = 64;
            std::vector<int> phase_stamp(nf_sz, 0);
            std::vector<int> fact_phase_id(nf_sz, -1);
            int cur_pstamp = 0;

            int best_f0 = -1;
            int best_pure_cnt = -1;
            int best_k = -1;
            std::vector<int> best_phase_facts;
            std::vector<std::uint8_t> best_is_buf_fact;
            std::vector<std::uint8_t> best_phase_pure;
            std::vector<std::int16_t> best_op_dest_phase;

            std::vector<int> phase_facts;
            std::vector<int> ambig_ops;
            std::vector<int> add_cands;
            std::vector<std::int16_t> op_pre_phase(n_ops_init, -1);
            std::vector<std::int16_t> op_dest_phase(n_ops_init, -1);

            for (int f0 : idle_cands) {
                ++cur_pstamp;
                phase_facts.clear();
                ambig_ops.clear();
                phase_facts.push_back(f0);
                phase_stamp[static_cast<std::size_t>(f0)] = cur_pstamp;
                fact_phase_id[static_cast<std::size_t>(f0)] = 0;

                bool grow_ok = true;
                std::size_t qi = 0;
                while (grow_ok) {
                    // Expand all uniquely determined transitions (|A_o| == 1) first.
                    while (qi < phase_facts.size() && grow_ok) {
                        const int pf = phase_facts[qi++];
                        const std::uint32_t beg = pd_offsets[static_cast<std::size_t>(pf)];
                        const std::uint32_t end = pd_offsets[static_cast<std::size_t>(pf) + 1ULL];
                        for (std::uint32_t idx = beg; idx < end; ++idx) {
                            const int oi = pd_ops[idx];
                            const auto& op = task_.operators[static_cast<std::size_t>(oi)];
                            bool adds_f0 = false;
                            int existing_in_p = -1;
                            int existing_cnt = 0;
                            add_cands.clear();
                            for (int af : op.add_effects) {
                                if (af < 0 || af >= n_base_init || af == pf) continue;
                                if (af == f0) {
                                    adds_f0 = true;
                                    continue;
                                }
                                const std::size_t uaf = static_cast<std::size_t>(af);
                                if (phase_stamp[uaf] == cur_pstamp) {
                                    if (af != existing_in_p) {
                                        existing_in_p = af;
                                        ++existing_cnt;
                                    }
                                    continue;
                                }
                                if (cand_phase_base[uaf] != 0U) {
                                    add_cands.push_back(af);
                                }
                            }
                            if (adds_f0) {
                                if (existing_cnt > 0) {
                                    grow_ok = false;
                                    break;
                                }
                                continue;
                            }
                            if (existing_cnt > 1) {
                                grow_ok = false;
                                break;
                            }
                            if (existing_cnt == 1) continue;
                            if (add_cands.empty()) {
                                grow_ok = false;
                                break;
                            }
                            if (add_cands.size() == 1ULL) {
                                const int qf = add_cands[0];
                                if (static_cast<int>(phase_facts.size()) >= kMaxStructPhases) {
                                    grow_ok = false;
                                    break;
                                }
                                phase_stamp[static_cast<std::size_t>(qf)] = cur_pstamp;
                                fact_phase_id[static_cast<std::size_t>(qf)] =
                                    static_cast<int>(phase_facts.size());
                                phase_facts.push_back(qf);
                            } else {
                                ambig_ops.push_back(oi);
                            }
                        }
                    }
                    if (!grow_ok) break;

                    // Resolve one unresolved ambiguous op (e.g., simultaneous phase + 1-hop buffer).
                    bool resolved_any = false;
                    for (std::size_t ai = 0; ai < ambig_ops.size(); ++ai) {
                        const int oi = ambig_ops[ai];
                        if (oi < 0) continue;
                        const auto& op = task_.operators[static_cast<std::size_t>(oi)];
                        int existing_cnt = 0;
                        int existing_f = -1;
                        add_cands.clear();
                        for (int af : op.add_effects) {
                            if (af < 0 || af >= n_base_init || af == f0) continue;
                            const std::size_t uaf = static_cast<std::size_t>(af);
                            if (phase_stamp[uaf] == cur_pstamp) {
                                if (af != existing_f) {
                                    existing_f = af;
                                    ++existing_cnt;
                                }
                            } else if (cand_phase_base[uaf] != 0U) {
                                add_cands.push_back(af);
                            }
                        }
                        if (existing_cnt >= 1) {
                            ambig_ops[ai] = -1;
                            if (existing_cnt > 1) {
                                grow_ok = false;
                                break;
                            }
                            continue;
                        }
                        if (add_cands.empty()) {
                            grow_ok = false;
                            break;
                        }
                        int best_q = add_cands[0];
                        int best_ar = syntactic_fact_arity(best_q);
                        std::uint32_t best_ac = fact_add_cnt[static_cast<std::size_t>(best_q)];
                        for (std::size_t j = 1; j < add_cands.size(); ++j) {
                            const int q = add_cands[j];
                            const int ar = syntactic_fact_arity(q);
                            const std::uint32_t ac = fact_add_cnt[static_cast<std::size_t>(q)];
                            if (ar < best_ar || (ar == best_ar && ac > best_ac) ||
                                (ar == best_ar && ac == best_ac && q < best_q)) {
                                best_q = q;
                                best_ar = ar;
                                best_ac = ac;
                            }
                        }
                        ambig_ops[ai] = -1;
                        if (static_cast<int>(phase_facts.size()) >= kMaxStructPhases) {
                            grow_ok = false;
                            break;
                        }
                        phase_stamp[static_cast<std::size_t>(best_q)] = cur_pstamp;
                        fact_phase_id[static_cast<std::size_t>(best_q)] =
                            static_cast<int>(phase_facts.size());
                        phase_facts.push_back(best_q);
                        resolved_any = true;
                        break; // Re-run deterministic wave before resolving more ambiguous ops.
                    }
                    if (!resolved_any) break;
                }

                const int K = static_cast<int>(phase_facts.size());
                if (!grow_ok || K < 2) continue;

                // Exact inductive 1-of-k verification pass over EVERY live operator.
                std::fill(op_pre_phase.begin(), op_pre_phase.end(), static_cast<std::int16_t>(-1));
                std::fill(op_dest_phase.begin(), op_dest_phase.end(), static_cast<std::int16_t>(-1));
                std::vector<std::vector<int>> adj(static_cast<std::size_t>(K));
                const std::size_t bits_sz =
                    (static_cast<std::size_t>(K) * static_cast<std::size_t>(K) + 63ULL) / 64ULL;
                std::vector<std::uint64_t> edge_bits(bits_sz, 0ULL);

                bool exact_ok = true;
                bool has_transition = false;
                for (std::size_t oi = 0; oi < n_ops_init; ++oi) {
                    if (op_live[oi] == 0U) continue;
                    if ((oi & 16383ULL) == 0ULL) guard_.check_periodic();
                    const auto& op = task_.operators[oi];

                    for (const auto& ce : op.cond_effects) {
                        for (int f : ce.adds) {
                            if (f >= 0 && f < n_base_init &&
                                phase_stamp[static_cast<std::size_t>(f)] == cur_pstamp) {
                                exact_ok = false;
                                break;
                            }
                        }
                        if (!exact_ok) break;
                        for (int f : ce.dels) {
                            if (f >= 0 && f < n_base_init &&
                                phase_stamp[static_cast<std::size_t>(f)] == cur_pstamp) {
                                exact_ok = false;
                                break;
                            }
                        }
                        if (!exact_ok) break;
                    }
                    if (!exact_ok) break;

                    int pre_p = -1;
                    bool multi_pre_p = false;
                    for (int f : op.pos_pre) {
                        if (f < 0 || f >= n_base_init) continue;
                        const std::size_t uf = static_cast<std::size_t>(f);
                        if (phase_stamp[uf] != cur_pstamp) continue;
                        const int pid = fact_phase_id[uf];
                        if (pre_p < 0) {
                            pre_p = pid;
                        } else if (pre_p != pid) {
                            multi_pre_p = true;
                            break;
                        }
                    }
                    if (multi_pre_p) continue; // Unreachable under exact 1-of-k invariant.
                    if (pre_p < 0) {
                        exact_ok = false;
                        break;
                    }

                    int add_p = -1;
                    int add_p_cnt = 0;
                    for (int f : op.add_effects) {
                        if (f < 0 || f >= n_base_init) continue;
                        const std::size_t uf = static_cast<std::size_t>(f);
                        if (phase_stamp[uf] != cur_pstamp) continue;
                        const int pid = fact_phase_id[uf];
                        if (pid != add_p) {
                            add_p = pid;
                            ++add_p_cnt;
                        }
                    }
                    if (add_p_cnt > 1) {
                        exact_ok = false;
                        break;
                    }

                    int del_p = -1;
                    int del_p_cnt = 0;
                    for (int f : op.del_effects) {
                        if (f < 0 || f >= n_base_init) continue;
                        const std::size_t uf = static_cast<std::size_t>(f);
                        if (phase_stamp[uf] != cur_pstamp) continue;
                        const int pid = fact_phase_id[uf];
                        if (pid == add_p) continue; // PDDL add overrides delete
                        if (pid != del_p) {
                            del_p = pid;
                            ++del_p_cnt;
                        }
                    }
                    if (del_p_cnt > 1) {
                        exact_ok = false;
                        break;
                    }

                    if (pre_p == 0 && del_p_cnt == 0 && (add_p_cnt == 0 || add_p == 0)) {
                        op_pre_phase[oi] = 0;
                        op_dest_phase[oi] = 0;
                    } else if (del_p_cnt == 1 && del_p == pre_p && add_p_cnt == 1 &&
                               add_p != pre_p) {
                        op_pre_phase[oi] = static_cast<std::int16_t>(pre_p);
                        op_dest_phase[oi] = static_cast<std::int16_t>(add_p);
                        has_transition = true;
                        const std::size_t bit_idx =
                            static_cast<std::size_t>(pre_p) * static_cast<std::size_t>(K) +
                            static_cast<std::size_t>(add_p);
                        const std::uint64_t mask = 1ULL << (bit_idx & 63ULL);
                        if ((edge_bits[bit_idx >> 6] & mask) == 0ULL) {
                            edge_bits[bit_idx >> 6] |= mask;
                            adj[static_cast<std::size_t>(pre_p)].push_back(add_p);
                        }
                    } else {
                        exact_ok = false;
                        break;
                    }
                }
                if (!exact_ok || !has_transition) continue;

                // Kahn topological sort on dom(P) \ {0} (rejects cyclic PCs!).
                std::vector<std::vector<int>> radj(static_cast<std::size_t>(K));
                std::vector<int> in_deg(static_cast<std::size_t>(K), 0);
                for (int p = 0; p < K; ++p) {
                    for (int q : adj[static_cast<std::size_t>(p)]) {
                        radj[static_cast<std::size_t>(q)].push_back(p);
                        if (p != 0 && q != 0) ++in_deg[static_cast<std::size_t>(q)];
                    }
                }
                std::vector<int> topo;
                topo.reserve(static_cast<std::size_t>(K));
                for (int x = 1; x < K; ++x) {
                    if (in_deg[static_cast<std::size_t>(x)] == 0) topo.push_back(x);
                }
                for (std::size_t tqi = 0; tqi < topo.size(); ++tqi) {
                    const int x = topo[tqi];
                    for (int y : adj[static_cast<std::size_t>(x)]) {
                        if (y == 0) continue;
                        if (--in_deg[static_cast<std::size_t>(y)] == 0) topo.push_back(y);
                    }
                }
                if (static_cast<int>(topo.size()) != K - 1) continue;

                // Forward reachability from idle (0) & reverse shortest distance to idle.
                constexpr int kMaxPhaseChainDepth = 160;
                std::vector<std::uint8_t> reach_fwd(static_cast<std::size_t>(K), 0U);
                std::vector<int> bfs_q;
                bfs_q.reserve(static_cast<std::size_t>(K));
                reach_fwd[0] = 1U;
                bfs_q.push_back(0);
                for (std::size_t bqi = 0; bqi < bfs_q.size(); ++bqi) {
                    const int x = bfs_q[bqi];
                    for (int y : adj[static_cast<std::size_t>(x)]) {
                        if (reach_fwd[static_cast<std::size_t>(y)] == 0U) {
                            reach_fwd[static_cast<std::size_t>(y)] = 1U;
                            bfs_q.push_back(y);
                        }
                    }
                }

                std::vector<int> dist_to_idle(static_cast<std::size_t>(K), -1);
                bfs_q.clear();
                dist_to_idle[0] = 0;
                bfs_q.push_back(0);
                for (std::size_t bqi = 0; bqi < bfs_q.size(); ++bqi) {
                    const int x = bfs_q[bqi];
                    const int d = dist_to_idle[static_cast<std::size_t>(x)];
                    if (d >= kMaxPhaseChainDepth) continue;
                    for (int p : radj[static_cast<std::size_t>(x)]) {
                        if (dist_to_idle[static_cast<std::size_t>(p)] < 0) {
                            dist_to_idle[static_cast<std::size_t>(p)] = d + 1;
                            bfs_q.push_back(p);
                        }
                    }
                }

                // Longest non-idle DAG path length from each phase (P \ {0} is already verified acyclic).
                std::vector<int> dag_rem_len(static_cast<std::size_t>(K), 0);
                for (int ti = static_cast<int>(topo.size()) - 1; ti >= 0; --ti) {
                    const int x = topo[static_cast<std::size_t>(ti)];
                    int best_len = 0;
                    for (int y : adj[static_cast<std::size_t>(x)]) {
                        if (y == 0) {
                            best_len = std::max(best_len, 1);
                        } else {
                            best_len = std::max(best_len, 1 + dag_rem_len[static_cast<std::size_t>(y)]);
                        }
                    }
                    dag_rem_len[static_cast<std::size_t>(x)] = best_len;
                }

                bool reach_ok = true;
                int return_to_idle_cnt = 0;
                int max_dist_to_idle = 0;
                for (int x = 1; x < K; ++x) {
                    if (reach_fwd[static_cast<std::size_t>(x)] == 0U) continue;
                    const int d = dist_to_idle[static_cast<std::size_t>(x)];
                    if (d > 0) {
                        if (d > kMaxPhaseChainDepth) {
                            reach_ok = false;
                            break;
                        }
                        ++return_to_idle_cnt;
                        if (d > max_dist_to_idle) max_dist_to_idle = d;
                    } else if (dag_rem_len[static_cast<std::size_t>(x)] > kMaxPhaseChainDepth) {
                        // Unreachable-to-idle DAG branch must also terminate within chain depth bound.
                        reach_ok = false;
                        break;
                    }
                }
                if (!reach_ok || return_to_idle_cnt == 0) continue;

                // Identify fact-level transient buffer facts B_tx:
                // initially false, non-goal, untouched by CEs/idle-prevail ops, never tested at idle,
                // never added on return-to-idle, added in a non-idle phase and cleared inside tx.
                std::vector<std::uint8_t> cand_buf(nf_sz, 0U);
                std::vector<std::uint8_t> buf_add_non_idle(nf_sz, 0U);
                std::vector<std::uint8_t> buf_del_tx(nf_sz, 0U);
                for (int f = 0; f < n_base_init; ++f) {
                    const std::size_t uf = static_cast<std::size_t>(f);
                    if (phase_stamp[uf] != cur_pstamp &&
                        !task_.initial_state.test(f) &&
                        is_goal_pos[uf] == 0U &&
                        fact_in_ce[uf] == 0U) {
                        cand_buf[uf] = 1U;
                    }
                }
                for (std::size_t oi = 0; oi < n_ops_init; ++oi) {
                    const int pre_p = static_cast<int>(op_pre_phase[oi]);
                    const int dst_p = static_cast<int>(op_dest_phase[oi]);
                    if (pre_p < 0 || dst_p < 0) continue;
                    if ((oi & 16383ULL) == 0ULL) guard_.check_periodic();
                    const auto& op = task_.operators[oi];
                    if (pre_p == 0) {
                        for (int f : op.pos_pre) {
                            if (f >= 0 && f < n_base_init) cand_buf[static_cast<std::size_t>(f)] = 0U;
                        }
                        for (int f : op.neg_pre) {
                            if (f >= 0 && f < n_base_init) cand_buf[static_cast<std::size_t>(f)] = 0U;
                        }
                        for (const auto& ce : op.cond_effects) {
                            for (int f : ce.pos_cond) {
                                if (f >= 0 && f < n_base_init) cand_buf[static_cast<std::size_t>(f)] = 0U;
                            }
                            for (int f : ce.neg_cond) {
                                if (f >= 0 && f < n_base_init) cand_buf[static_cast<std::size_t>(f)] = 0U;
                            }
                        }
                    }
                    if (pre_p == 0 && dst_p == 0) {
                        for (int f : op.add_effects) {
                            if (f >= 0 && f < n_base_init) cand_buf[static_cast<std::size_t>(f)] = 0U;
                        }
                        for (int f : op.del_effects) {
                            if (f >= 0 && f < n_base_init) cand_buf[static_cast<std::size_t>(f)] = 0U;
                        }
                    } else if (dst_p == 0) {
                        for (int f : op.add_effects) {
                            if (f >= 0 && f < n_base_init) cand_buf[static_cast<std::size_t>(f)] = 0U;
                        }
                        for (int f : op.del_effects) {
                            if (f >= 0 && f < n_base_init) buf_del_tx[static_cast<std::size_t>(f)] = 1U;
                        }
                    } else {
                        for (int f : op.add_effects) {
                            if (f >= 0 && f < n_base_init) {
                                buf_add_non_idle[static_cast<std::size_t>(f)] = 1U;
                            }
                        }
                        for (int f : op.del_effects) {
                            if (f >= 0 && f < n_base_init) buf_del_tx[static_cast<std::size_t>(f)] = 1U;
                        }
                    }
                }
                std::vector<std::uint8_t> is_buf_fact(nf_sz, 0U);
                {
                    // Group candidate buffer facts anonymously by predicate-head token so an
                    // ungrounded dead-end grounding of a buffer predicate (whose commit op was
                    // pruned by reachability) is recognized alongside its cleared siblings.
                    std::unordered_map<std::string_view, std::uint8_t> pred_has_del;
                    pred_has_del.reserve(64);
                    auto fact_pred_head = [&](std::size_t uf) noexcept -> std::string_view {
                        if (uf >= task_.fact_names.size()) return {};
                        std::string_view sv(task_.fact_names[uf]);
                        if (!sv.empty() && sv.front() == '(') sv.remove_prefix(1);
                        const std::size_t ep = sv.find_first_of(" )");
                        return (ep == std::string_view::npos) ? sv : sv.substr(0, ep);
                    };
                    for (std::size_t uf = 0; uf < nf_sz; ++uf) {
                        if (cand_buf[uf] != 0U && buf_add_non_idle[uf] != 0U &&
                            buf_del_tx[uf] != 0U) {
                            pred_has_del[fact_pred_head(uf)] = 1U;
                        }
                    }
                    for (std::size_t uf = 0; uf < nf_sz; ++uf) {
                        if (cand_buf[uf] == 0U || buf_add_non_idle[uf] == 0U) continue;
                        if (buf_del_tx[uf] != 0U) {
                            is_buf_fact[uf] = 1U;
                        } else {
                            auto it = pred_has_del.find(fact_pred_head(uf));
                            if (it != pred_has_del.end() && it->second != 0U) {
                                is_buf_fact[uf] = 1U;
                            }
                        }
                    }
                }

                // Identify pure-intermediate phases (all incoming ops from {0} U pure modify
                // ONLY P and B_tx, with no conditional effects).
                std::vector<std::uint8_t> has_in_op(static_cast<std::size_t>(K), 0U);
                std::vector<std::uint8_t> has_impure_in(static_cast<std::size_t>(K), 0U);
                for (std::size_t oi = 0; oi < n_ops_init; ++oi) {
                    const int dst_p = static_cast<int>(op_dest_phase[oi]);
                    if (dst_p <= 0) continue;
                    if ((oi & 16383ULL) == 0ULL) guard_.check_periodic();
                    has_in_op[static_cast<std::size_t>(dst_p)] = 1U;
                    if (has_impure_in[static_cast<std::size_t>(dst_p)] != 0U) continue;
                    const auto& op = task_.operators[oi];
                    bool pure_op = op.cond_effects.empty();
                    if (pure_op) {
                        for (int f : op.add_effects) {
                            if (f < 0 || f >= n_base_init) {
                                pure_op = false;
                                break;
                            }
                            const std::size_t uf = static_cast<std::size_t>(f);
                            if (phase_stamp[uf] != cur_pstamp && is_buf_fact[uf] == 0U) {
                                pure_op = false;
                                break;
                            }
                        }
                    }
                    if (pure_op) {
                        for (int f : op.del_effects) {
                            if (f < 0 || f >= n_base_init) {
                                pure_op = false;
                                break;
                            }
                            const std::size_t uf = static_cast<std::size_t>(f);
                            if (phase_stamp[uf] != cur_pstamp && is_buf_fact[uf] == 0U) {
                                pure_op = false;
                                break;
                            }
                        }
                    }
                    if (!pure_op) has_impure_in[static_cast<std::size_t>(dst_p)] = 1U;
                }

                std::vector<std::uint8_t> phase_pure(static_cast<std::size_t>(K), 0U);
                int pure_cnt = 0;
                for (int q : topo) {
                    if (reach_fwd[static_cast<std::size_t>(q)] == 0U ||
                        has_in_op[static_cast<std::size_t>(q)] == 0U ||
                        has_impure_in[static_cast<std::size_t>(q)] != 0U) {
                        continue;
                    }
                    bool all_src_pure = true;
                    for (int p : radj[static_cast<std::size_t>(q)]) {
                        if (p != 0 && phase_pure[static_cast<std::size_t>(p)] == 0U) {
                            all_src_pure = false;
                            break;
                        }
                    }
                    if (all_src_pure) {
                        phase_pure[static_cast<std::size_t>(q)] = 1U;
                        ++pure_cnt;
                    }
                }

                // Require either >= 1 pure-intermediate phase OR a multi-step DAG phase chain
                // (length >= 2) to exclude single-step world-modifying toggles.
                if (pure_cnt == 0 && max_dist_to_idle < 2) continue;

                if (best_f0 < 0 ||
                    pure_cnt > best_pure_cnt ||
                    (pure_cnt == best_pure_cnt && K > best_k) ||
                    (pure_cnt == best_pure_cnt && K == best_k && f0 < best_f0)) {
                    best_f0 = f0;
                    best_pure_cnt = pure_cnt;
                    best_k = K;
                    best_phase_facts = phase_facts;
                    best_is_buf_fact = std::move(is_buf_fact);
                    best_phase_pure = std::move(phase_pure);
                    best_op_dest_phase = op_dest_phase;
                }
            }

            if (best_f0 >= 0) {
                struct_has_split_locks_ = true;
                struct_idle_fact_ = best_f0;
                struct_idle_var_ = fdr_.fact_to_var(best_f0);
                struct_idle_val_ = fdr_.fact_to_val(best_f0);
                struct_idle_is_goal_ = (is_goal_pos[static_cast<std::size_t>(best_f0)] != 0U);
                struct_pure_phase_count_ = best_pure_cnt;
                struct_phase_is_pure_ = std::move(best_phase_pure);
                struct_op_dest_phase_ = std::move(best_op_dest_phase);
                struct_var_is_tx_.assign(static_cast<std::size_t>(num_vars_), 0U);
                struct_atom_is_tx_.assign(static_cast<std::size_t>(std::max(0, total_atoms_)), 0U);
                struct_fact_is_tx_.assign(nf_sz, 0U);

                for (int pf : best_phase_facts) {
                    if (pf >= 0 && pf < n_base_init) {
                        struct_fact_is_tx_[static_cast<std::size_t>(pf)] = 1U;
                    }
                }
                for (std::size_t uf = 0; uf < nf_sz; ++uf) {
                    if (best_is_buf_fact[uf] != 0U) struct_fact_is_tx_[uf] = 1U;
                }
                for (int v = 0; v < num_vars_; ++v) {
                    const int ds = std::max(1, fdr_.var_domain_size(v));
                    const int aoff = var_atom_offset_[static_cast<std::size_t>(v)];
                    bool has_real_fact = false;
                    bool all_real_tx = true;
                    for (int val = 0; val < ds; ++val) {
                        const int f = fdr_.var_fact(v, val);
                        if (f < 0 || f >= n_base_init) continue;
                        has_real_fact = true;
                        if (struct_fact_is_tx_[static_cast<std::size_t>(f)] == 0U) {
                            all_real_tx = false;
                        } else {
                            struct_atom_is_tx_[static_cast<std::size_t>(aoff + val)] = 1U;
                        }
                    }
                    if (has_real_fact && all_real_tx) {
                        struct_var_is_tx_[static_cast<std::size_t>(v)] = 1U;
                        for (int val = 0; val < ds; ++val) {
                            struct_atom_is_tx_[static_cast<std::size_t>(aoff + val)] = 1U;
                        }
                    }
                }
            }
        }

        // Stage B: Open-idle binary lock fallback (ds == 2, val_idle == none_val, i.e., neg_pre idle).
        if (!struct_has_split_locks_ && first_live_oi >= 0) {
            const auto& op0 = task_.operators[static_cast<std::size_t>(first_live_oi)];
            std::vector<int> bin_cands;
            for (int f : op0.neg_pre) {
                if (f < 0 || f >= n_base_init) continue;
                const int v = fdr_.fact_to_var(f);
                if (v < 0 || v >= num_vars_) continue;
                const int ds = fdr_.var_domain_size(v);
                const int nv = fdr_.var_none_val(v);
                if (ds != 2 || nv < 0 || init_val[static_cast<std::size_t>(v)] != nv) continue;
                if (is_goal_pos[static_cast<std::size_t>(f)] != 0U ||
                    fact_in_ce[static_cast<std::size_t>(f)] != 0U) {
                    continue;
                }
                if (std::find(bin_cands.begin(), bin_cands.end(), v) == bin_cands.end()) {
                    bin_cands.push_back(v);
                }
            }
            for (int v_lock : bin_cands) {
                const int idle = init_val[static_cast<std::size_t>(v_lock)];
                const int lock_val = 1 - idle;
                const int lock_f = fdr_.var_fact(v_lock, lock_val);
                if (lock_f < 0 || lock_f >= n_base_init) continue;
                bool ok = true;
                bool has_enter = false;
                bool has_exit = false;
                std::vector<std::int16_t> op_dst(n_ops_init, -1);
                for (std::size_t oi = 0; oi < n_ops_init && ok; ++oi) {
                    if (op_live[oi] == 0U) continue;
                    const auto& op = task_.operators[oi];
                    bool pos_l = false, neg_l = false, add_l = false, del_l = false;
                    for (int f : op.pos_pre) if (f == lock_f) pos_l = true;
                    for (int f : op.neg_pre) if (f == lock_f) neg_l = true;
                    for (int f : op.add_effects) if (f == lock_f) add_l = true;
                    for (int f : op.del_effects) if (f == lock_f) del_l = true;
                    if (add_l) del_l = false;
                    if (neg_l && !add_l && !del_l) {
                        op_dst[oi] = 0;
                    } else if (neg_l && add_l) {
                        op_dst[oi] = 1;
                        has_enter = true;
                    } else if (pos_l && del_l) {
                        op_dst[oi] = 0;
                        has_exit = true;
                    } else {
                        ok = false;
                    }
                }
                if (!ok || !has_enter || !has_exit) continue;
                // Check whether locked phase (1) is pure (all enter ops touch only lock_f + buffers).
                bool enter_pure = true;
                for (std::size_t oi = 0; oi < n_ops_init && enter_pure; ++oi) {
                    if (op_dst[oi] != 1) continue;
                    const auto& op = task_.operators[oi];
                    if (!op.cond_effects.empty()) {
                        enter_pure = false;
                        break;
                    }
                    for (int f : op.add_effects) {
                        if (f != lock_f) enter_pure = false;
                    }
                    for (int f : op.del_effects) {
                        if (f != lock_f) enter_pure = false;
                    }
                }
                if (!enter_pure) continue;
                struct_has_split_locks_ = true;
                struct_idle_var_ = v_lock;
                struct_idle_val_ = idle;
                struct_idle_fact_ = -1;
                struct_idle_is_goal_ = (is_goal_neg[static_cast<std::size_t>(lock_f)] != 0U);
                struct_pure_phase_count_ = 1;
                struct_phase_is_pure_ = {0U, 1U};
                struct_op_dest_phase_ = std::move(op_dst);
                struct_var_is_tx_.assign(static_cast<std::size_t>(num_vars_), 0U);
                struct_atom_is_tx_.assign(static_cast<std::size_t>(std::max(0, total_atoms_)), 0U);
                struct_fact_is_tx_.assign(nf_sz, 0U);
                struct_var_is_tx_[static_cast<std::size_t>(v_lock)] = 1U;
                struct_fact_is_tx_[static_cast<std::size_t>(lock_f)] = 1U;
                const int aoff = var_atom_offset_[static_cast<std::size_t>(v_lock)];
                struct_atom_is_tx_[static_cast<std::size_t>(aoff)] = 1U;
                struct_atom_is_tx_[static_cast<std::size_t>(aoff + 1)] = 1U;
                break;
            }
        }
    }

    // 1d. Anonymous per-schema operator grouping (v0.30 fanout-fair tie-breaking).
    //     Groups operators solely by their action-head token without inspecting any names.
    {
        const std::size_t n_ops = task_.operators.size();
        op_schema_id_.assign(n_ops, 0);
        std::unordered_map<std::string_view, std::int32_t> schema_map;
        schema_map.reserve(256);
        std::int32_t next_sid = 0;
        for (std::size_t oi = 0; oi < n_ops; ++oi) {
            if ((oi & 16383ULL) == 0ULL) guard_.check_periodic();
            std::string_view nm = task_.op_name(static_cast<int>(oi));
            if (!nm.empty() && nm.front() == '(') nm.remove_prefix(1);
            const std::size_t end_pos = nm.find_first_of(" )");
            const std::string_view head =
                (end_pos == std::string_view::npos) ? nm : nm.substr(0, end_pos);
            auto [it, ins] = schema_map.emplace(head, next_sid);
            if (ins) ++next_sid;
            op_schema_id_[oi] = it->second;
        }
        num_op_schemas_ = static_cast<int>(next_sid);
    }

    if (num_vars_ > 0) {
        if (static_cast<std::size_t>(num_vars_) <= kMaxW2Vars) {
            w2_vars_.resize(static_cast<std::size_t>(num_vars_));
            for (int v = 0; v < num_vars_; ++v) {
                w2_vars_[static_cast<std::size_t>(v)] = v;
            }
        } else {
            w2_vars_.reserve(kMaxW2Vars);
            std::vector<std::uint8_t> chosen(static_cast<std::size_t>(num_vars_), 0);
            for (int gv : fdr_.goal_vars()) {
                if (gv >= 0 && gv < num_vars_ && !chosen[static_cast<std::size_t>(gv)]) {
                    chosen[static_cast<std::size_t>(gv)] = 1;
                    w2_vars_.push_back(gv);
                    if (w2_vars_.size() >= kMaxW2Vars) break;
                }
            }
            if (w2_vars_.size() < kMaxW2Vars) {
                if (enable_v25_bfws_) {
                    // Tier 2: stratified quota for multi-valued (dom > 2) vs binary (dom == 2)
                    // non-goal variables so rare multi-valued object positions are always retained
                    // without crowding out binary state flags when hundreds of multi-valued vars exist.
                    std::vector<int> mv_rem;
                    std::vector<int> bin_rem;
                    mv_rem.reserve(static_cast<std::size_t>(num_vars_));
                    bin_rem.reserve(static_cast<std::size_t>(num_vars_));
                    for (int v = 0; v < num_vars_; ++v) {
                        if (chosen[static_cast<std::size_t>(v)]) continue;
                        if (fdr_.var_domain_size(v) > 2) {
                            mv_rem.push_back(v);
                        } else {
                            bin_rem.push_back(v);
                        }
                    }
                    std::sort(mv_rem.begin(), mv_rem.end(), [&](int a, int b) {
                        const int da = fdr_.var_domain_size(a);
                        const int db = fdr_.var_domain_size(b);
                        return (da != db) ? (da > db) : (a < b);
                    });
                    const std::size_t need_rem = kMaxW2Vars - w2_vars_.size();
                    const std::size_t bin_reserve =
                        std::min<std::size_t>(bin_rem.size(), need_rem / 2);
                    const std::size_t need_mv = need_rem - bin_reserve;
                    if (mv_rem.size() <= need_mv) {
                        for (int v : mv_rem) {
                            chosen[static_cast<std::size_t>(v)] = 1;
                            w2_vars_.push_back(v);
                        }
                    } else {
                        for (std::size_t i = 0; i < need_mv; ++i) {
                            const std::size_t idx = (i * mv_rem.size()) / need_mv;
                            const int v = mv_rem[idx];
                            chosen[static_cast<std::size_t>(v)] = 1;
                            w2_vars_.push_back(v);
                        }
                    }
                    // Tier 3: stride remaining binary variables to fill up to kMaxW2Vars.
                    if (w2_vars_.size() < kMaxW2Vars && !bin_rem.empty()) {
                        const std::size_t need_bin = kMaxW2Vars - w2_vars_.size();
                        for (std::size_t i = 0; i < need_bin && i < bin_rem.size(); ++i) {
                            const std::size_t idx =
                                (bin_rem.size() <= need_bin) ? i : (i * bin_rem.size()) / need_bin;
                            w2_vars_.push_back(bin_rem[idx]);
                        }
                    }
                } else {
                    std::vector<int> rem;
                    rem.reserve(static_cast<std::size_t>(num_vars_));
                    for (int v = 0; v < num_vars_; ++v) {
                        if (!chosen[static_cast<std::size_t>(v)]) rem.push_back(v);
                    }
                    const std::size_t need = kMaxW2Vars - w2_vars_.size();
                    for (std::size_t i = 0; i < need && i < rem.size(); ++i) {
                        const std::size_t idx = (rem.size() <= need) ? i : (i * rem.size()) / need;
                        w2_vars_.push_back(rem[idx]);
                    }
                }
            }
        }
    }

    // 2. Build lightweight native delete-relaxed RPG for fast R_G extraction
    const int n_base = std::max(0, task_.num_base_facts);
    const int n_facts = std::max(n_base, task_.num_facts);
    std::size_t total_ces = 0;
    for (const auto& op : task_.operators) total_ces += op.cond_effects.size();
    std::size_t total_axioms = 0;
    bool pos_axioms_ok = false;
    if (task_.has_axioms() && enable_axiom_rpg && !task_.has_extra_conds()) {
        pos_axioms_ok = true;
        for (int ng : task_.goal_neg) {
            if (ng >= n_base) {
                pos_axioms_ok = false;
                break;
            }
        }
        if (pos_axioms_ok) {
            for (const auto& op : task_.operators) {
                if (op.extra_cond >= 0) {
                    pos_axioms_ok = false;
                    break;
                }
                for (int nf : op.neg_pre) {
                    if (nf >= n_base) {
                        pos_axioms_ok = false;
                        break;
                    }
                }
                if (!pos_axioms_ok) break;
                for (const auto& ce : op.cond_effects) {
                    if (ce.extra_cond >= 0) {
                        pos_axioms_ok = false;
                        break;
                    }
                    for (int nf : ce.neg_cond) {
                        if (nf >= n_base) {
                            pos_axioms_ok = false;
                            break;
                        }
                    }
                    if (!pos_axioms_ok) break;
                }
                if (!pos_axioms_ok) break;
            }
        }
        if (pos_axioms_ok) {
            for (const auto& stratum : task_.strata_axioms) {
                total_axioms += stratum.size();
                for (const auto& ax : stratum) {
                    if (ax.extra_cond >= 0) {
                        pos_axioms_ok = false;
                        break;
                    }
                    for (int nf : ax.neg_cond) {
                        if (nf >= n_base) {
                            pos_axioms_ok = false;
                            break;
                        }
                    }
                    if (!pos_axioms_ok) break;
                }
                if (!pos_axioms_ok) break;
            }
        }
    }
    has_neg_derived_axioms_ = task_.has_axioms() && !pos_axioms_ok;
    has_neg_pre_ = !task_.goal_neg.empty();
    if (!has_neg_pre_) {
        for (const auto& op : task_.operators) {
            if (!op.neg_pre.empty()) {
                has_neg_pre_ = true;
                break;
            }
            for (const auto& ce : op.cond_effects) {
                if (!ce.neg_cond.empty()) {
                    has_neg_pre_ = true;
                    break;
                }
            }
            if (has_neg_pre_) break;
        }
    }
    if (!has_neg_pre_) {
        for (const auto& stratum : task_.strata_axioms) {
            for (const auto& ax : stratum) {
                if (!ax.neg_cond.empty()) {
                    has_neg_pre_ = true;
                    break;
                }
            }
            if (has_neg_pre_) break;
        }
    }
    if (!has_neg_pre_ && task_.has_extra_conds()) {
        for (const auto& cn : task_.cond_nodes) {
            if (cn.kind == CondNode::Kind::Not) {
                has_neg_pre_ = true;
                break;
            }
        }
    }

    const std::size_t est_rops = task_.operators.size() + total_ces + (pos_axioms_ok ? total_axioms : 0ULL);
    const std::size_t raw_rop_cap = enable_v24_rpg_ ? 4000000ULL : 1000000ULL;

    if ((!task_.has_axioms() || pos_axioms_ok) && !task_.has_extra_conds() &&
        n_base > 0 && n_facts <= 250000 && est_rops <= raw_rop_cap) {
        has_positive_axioms_ = pos_axioms_ok;
        n_pos_props_ = pos_axioms_ok ? n_facts : n_base;
        fact_to_neg_slot_.assign(static_cast<std::size_t>(n_base), -1);
        auto mark_neg = [&](int f) {
            if (f >= 0 && f < n_base && fact_to_neg_slot_[static_cast<std::size_t>(f)] < 0) {
                fact_to_neg_slot_[static_cast<std::size_t>(f)] = num_neg_props_++;
                tracked_neg_facts_.push_back(f);
            }
        };
        for (int ng : task_.goal_neg) mark_neg(ng);
        std::uint64_t build_ticks = 0;
        for (const auto& op : task_.operators) {
            if ((++build_ticks & 4095ULL) == 0ULL) guard_.check_periodic();
            for (int nf : op.neg_pre) mark_neg(nf);
            for (const auto& ce : op.cond_effects) {
                if ((++build_ticks & 4095ULL) == 0ULL) guard_.check_periodic();
                for (int nf : ce.neg_cond) mark_neg(nf);
            }
        }
        if (pos_axioms_ok) {
            for (const auto& stratum : task_.strata_axioms) {
                for (const auto& ax : stratum) {
                    if ((++build_ticks & 4095ULL) == 0ULL) guard_.check_periodic();
                    for (int nf : ax.neg_cond) mark_neg(nf);
                }
            }
        }

        num_props_ = n_pos_props_ + num_neg_props_;
        is_goal_prop_.assign(static_cast<std::size_t>(num_props_), 0);
        for (int g : task_.goal_pos) {
            if (g >= 0 && g < n_pos_props_ && !is_goal_prop_[static_cast<std::size_t>(g)]) {
                is_goal_prop_[static_cast<std::size_t>(g)] = 1;
                goal_props_.push_back(g);
            }
        }
        for (int ng : task_.goal_neg) {
            if (ng >= 0 && ng < n_base) {
                const int slot = fact_to_neg_slot_[static_cast<std::size_t>(ng)];
                if (slot >= 0) {
                    const int p = n_pos_props_ + slot;
                    if (!is_goal_prop_[static_cast<std::size_t>(p)]) {
                        is_goal_prop_[static_cast<std::size_t>(p)] = 1;
                        goal_props_.push_back(p);
                    }
                }
            }
        }

        std::vector<int> pre_buf;
        std::vector<int> add_buf;
        auto push_rop = [&](int parent_op) {
            std::sort(pre_buf.begin(), pre_buf.end());
            pre_buf.erase(std::unique(pre_buf.begin(), pre_buf.end()), pre_buf.end());
            std::sort(add_buf.begin(), add_buf.end());
            add_buf.erase(std::unique(add_buf.begin(), add_buf.end()), add_buf.end());
            if (add_buf.empty()) return;
            const int rop_id = static_cast<int>(rop_parent_op_.size());
            rop_parent_op_.push_back(parent_op);
            if (pre_buf.empty()) zero_pre_rops_.push_back(rop_id);
            rop_pre_data_.insert(rop_pre_data_.end(), pre_buf.begin(), pre_buf.end());
            rop_pre_offsets_.push_back(static_cast<int>(rop_pre_data_.size()));
            rop_adds_data_.insert(rop_adds_data_.end(), add_buf.begin(), add_buf.end());
            rop_adds_offsets_.push_back(static_cast<int>(rop_adds_data_.size()));
        };

        if (enable_v24_rpg_) {
            // Exact backward goal-relevance pruning BEFORE the 1,000,000 rop cap:
            // Keeps large CE tasks (e.g. 1.7M raw rops -> 189k goal-relevant rops) on ultra-fast
            // native_rpg_ with mathematically identical RPG layers, R_G facts, pref ops & dead ends.
            struct RawRopRef {
                int op_id = -1;   // >= 0 for operator/CE, -1 for axiom
                int sub_idx = -1; // -1 for uncond op, >= 0 for CE index or flat_axioms index
            };
            std::vector<const Axiom*> flat_axioms;
            if (pos_axioms_ok) {
                flat_axioms.reserve(total_axioms);
                for (const auto& stratum : task_.strata_axioms) {
                    for (const auto& ax : stratum) {
                        if (ax.head_fact_id >= 0 && ax.head_fact_id < n_pos_props_) {
                            flat_axioms.push_back(&ax);
                        }
                    }
                }
            }

            std::vector<RawRopRef> raw_refs;
            raw_refs.reserve(est_rops);
            std::vector<int> add_to_rop_off(static_cast<std::size_t>(num_props_) + 1ULL, 0);

            for (int op_id = 0; op_id < static_cast<int>(task_.operators.size()); ++op_id) {
                if ((++build_ticks & 4095ULL) == 0ULL) guard_.check_periodic();
                const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
                bool has_any_add = false;
                for (int f : op.add_effects) {
                    if (f >= 0 && f < n_base) {
                        ++add_to_rop_off[static_cast<std::size_t>(f) + 1ULL];
                        has_any_add = true;
                    }
                }
                for (int f : op.del_effects) {
                    if (f >= 0 && f < n_base) {
                        const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                        if (s >= 0) {
                            ++add_to_rop_off[static_cast<std::size_t>(n_pos_props_ + s) + 1ULL];
                            has_any_add = true;
                        }
                    }
                }
                if (has_any_add) {
                    raw_refs.push_back(RawRopRef{op_id, -1});
                }

                for (int ci = 0; ci < static_cast<int>(op.cond_effects.size()); ++ci) {
                    if ((++build_ticks & 4095ULL) == 0ULL) guard_.check_periodic();
                    const auto& ce = op.cond_effects[static_cast<std::size_t>(ci)];
                    bool ce_has_add = false;
                    for (int f : ce.adds) {
                        if (f >= 0 && f < n_base) {
                            ++add_to_rop_off[static_cast<std::size_t>(f) + 1ULL];
                            ce_has_add = true;
                        }
                    }
                    for (int f : ce.dels) {
                        if (f >= 0 && f < n_base) {
                            const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                            if (s >= 0) {
                                ++add_to_rop_off[static_cast<std::size_t>(n_pos_props_ + s) + 1ULL];
                                ce_has_add = true;
                            }
                        }
                    }
                    if (ce_has_add) {
                        raw_refs.push_back(RawRopRef{op_id, ci});
                    }
                }
            }
            for (int ai = 0; ai < static_cast<int>(flat_axioms.size()); ++ai) {
                if ((++build_ticks & 4095ULL) == 0ULL) guard_.check_periodic();
                ++add_to_rop_off[static_cast<std::size_t>(flat_axioms[static_cast<std::size_t>(ai)]->head_fact_id) + 1ULL];
                raw_refs.push_back(RawRopRef{-1, ai});
            }

            for (int p = 0; p < num_props_; ++p) {
                add_to_rop_off[static_cast<std::size_t>(p) + 1ULL] +=
                    add_to_rop_off[static_cast<std::size_t>(p)];
            }
            std::vector<int> add_to_rop_dat(static_cast<std::size_t>(add_to_rop_off.back()));
            {
                std::vector<int> wpos = add_to_rop_off;
                for (int rid = 0; rid < static_cast<int>(raw_refs.size()); ++rid) {
                    if ((++build_ticks & 4095ULL) == 0ULL) guard_.check_periodic();
                    const RawRopRef ref = raw_refs[static_cast<std::size_t>(rid)];
                    if (ref.op_id >= 0) {
                        const auto& op = task_.operators[static_cast<std::size_t>(ref.op_id)];
                        if (ref.sub_idx < 0) {
                            for (int f : op.add_effects) {
                                if (f >= 0 && f < n_base) {
                                    add_to_rop_dat[static_cast<std::size_t>(wpos[static_cast<std::size_t>(f)]++)] = rid;
                                }
                            }
                            for (int f : op.del_effects) {
                                if (f >= 0 && f < n_base) {
                                    const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                                    if (s >= 0) {
                                        add_to_rop_dat[static_cast<std::size_t>(wpos[static_cast<std::size_t>(n_pos_props_ + s)]++)] = rid;
                                    }
                                }
                            }
                        } else {
                            const auto& ce = op.cond_effects[static_cast<std::size_t>(ref.sub_idx)];
                            for (int f : ce.adds) {
                                if (f >= 0 && f < n_base) {
                                    add_to_rop_dat[static_cast<std::size_t>(wpos[static_cast<std::size_t>(f)]++)] = rid;
                                }
                            }
                            for (int f : ce.dels) {
                                if (f >= 0 && f < n_base) {
                                    const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                                    if (s >= 0) {
                                        add_to_rop_dat[static_cast<std::size_t>(wpos[static_cast<std::size_t>(n_pos_props_ + s)]++)] = rid;
                                    }
                                }
                            }
                        }
                    } else {
                        const int hf = flat_axioms[static_cast<std::size_t>(ref.sub_idx)]->head_fact_id;
                        add_to_rop_dat[static_cast<std::size_t>(wpos[static_cast<std::size_t>(hf)]++)] = rid;
                    }
                }
            }

            std::vector<std::uint8_t> prop_rel(static_cast<std::size_t>(num_props_), 0);
            std::vector<std::uint8_t> raw_rel(raw_refs.size(), 0);
            std::vector<int> rel_q;
            rel_q.reserve(std::min<std::size_t>(static_cast<std::size_t>(num_props_), 4096ULL));
            auto mark_rel_prop = [&](int p) {
                if (p >= 0 && p < num_props_ && !prop_rel[static_cast<std::size_t>(p)]) {
                    prop_rel[static_cast<std::size_t>(p)] = 1;
                    rel_q.push_back(p);
                }
            };
            for (int g : goal_props_) mark_rel_prop(g);

            std::size_t rel_rop_count = 0;
            for (std::size_t qi = 0; qi < rel_q.size(); ++qi) {
                if ((++build_ticks & 4095ULL) == 0ULL) guard_.check_periodic();
                const int p = rel_q[qi];
                const int beg = add_to_rop_off[static_cast<std::size_t>(p)];
                const int end = add_to_rop_off[static_cast<std::size_t>(p) + 1ULL];
                for (int idx = beg; idx < end; ++idx) {
                    if ((++build_ticks & 4095ULL) == 0ULL) guard_.check_periodic();
                    const int rid = add_to_rop_dat[static_cast<std::size_t>(idx)];
                    if (raw_rel[static_cast<std::size_t>(rid)]) continue;
                    raw_rel[static_cast<std::size_t>(rid)] = 1;
                    ++rel_rop_count;
                    const RawRopRef ref = raw_refs[static_cast<std::size_t>(rid)];
                    if (ref.op_id >= 0) {
                        const auto& op = task_.operators[static_cast<std::size_t>(ref.op_id)];
                        for (int f : op.pos_pre) {
                            if (f >= 0 && f < n_pos_props_) mark_rel_prop(f);
                        }
                        for (int f : op.neg_pre) {
                            if (f >= 0 && f < n_base) {
                                const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                                if (s >= 0) mark_rel_prop(n_pos_props_ + s);
                            }
                        }
                        if (ref.sub_idx >= 0) {
                            const auto& ce = op.cond_effects[static_cast<std::size_t>(ref.sub_idx)];
                            for (int f : ce.pos_cond) {
                                if (f >= 0 && f < n_pos_props_) mark_rel_prop(f);
                            }
                            for (int f : ce.neg_cond) {
                                if (f >= 0 && f < n_base) {
                                    const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                                    if (s >= 0) mark_rel_prop(n_pos_props_ + s);
                                }
                            }
                        }
                    } else {
                        const Axiom& ax = *flat_axioms[static_cast<std::size_t>(ref.sub_idx)];
                        for (int f : ax.pos_cond) {
                            if (f >= 0 && f < n_pos_props_) mark_rel_prop(f);
                        }
                        for (int f : ax.neg_cond) {
                            if (f >= 0 && f < n_base) {
                                const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                                if (s >= 0) mark_rel_prop(n_pos_props_ + s);
                            }
                        }
                    }
                }
            }

            std::vector<int>().swap(add_to_rop_off);
            std::vector<int>().swap(add_to_rop_dat);
            std::vector<int>().swap(rel_q);

            if (rel_rop_count <= 1000000ULL) {
                native_rpg_ = true;
                rop_parent_op_.reserve(rel_rop_count);
                rop_pre_offsets_.reserve(rel_rop_count + 1ULL);
                rop_adds_offsets_.reserve(rel_rop_count + 1ULL);
                rop_pre_offsets_.push_back(0);
                rop_adds_offsets_.push_back(0);

                for (std::size_t rid = 0; rid < raw_refs.size(); ++rid) {
                    if (!raw_rel[rid]) continue;
                    if ((++build_ticks & 4095ULL) == 0ULL) guard_.check_periodic();
                    const RawRopRef ref = raw_refs[rid];
                    pre_buf.clear();
                    add_buf.clear();
                    if (ref.op_id >= 0) {
                        const auto& op = task_.operators[static_cast<std::size_t>(ref.op_id)];
                        for (int f : op.pos_pre) {
                            if (f >= 0 && f < n_pos_props_) pre_buf.push_back(f);
                        }
                        for (int f : op.neg_pre) {
                            if (f >= 0 && f < n_base) {
                                const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                                if (s >= 0) pre_buf.push_back(n_pos_props_ + s);
                            }
                        }
                        if (ref.sub_idx < 0) {
                            for (int f : op.add_effects) {
                                if (f >= 0 && f < n_base && prop_rel[static_cast<std::size_t>(f)]) {
                                    add_buf.push_back(f);
                                }
                            }
                            for (int f : op.del_effects) {
                                if (f >= 0 && f < n_base) {
                                    const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                                    if (s >= 0 && prop_rel[static_cast<std::size_t>(n_pos_props_ + s)]) {
                                        add_buf.push_back(n_pos_props_ + s);
                                    }
                                }
                            }
                        } else {
                            const auto& ce = op.cond_effects[static_cast<std::size_t>(ref.sub_idx)];
                            for (int f : ce.pos_cond) {
                                if (f >= 0 && f < n_pos_props_) pre_buf.push_back(f);
                            }
                            for (int f : ce.neg_cond) {
                                if (f >= 0 && f < n_base) {
                                    const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                                    if (s >= 0) pre_buf.push_back(n_pos_props_ + s);
                                }
                            }
                            for (int f : ce.adds) {
                                if (f >= 0 && f < n_base && prop_rel[static_cast<std::size_t>(f)]) {
                                    add_buf.push_back(f);
                                }
                            }
                            for (int f : ce.dels) {
                                if (f >= 0 && f < n_base) {
                                    const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                                    if (s >= 0 && prop_rel[static_cast<std::size_t>(n_pos_props_ + s)]) {
                                        add_buf.push_back(n_pos_props_ + s);
                                    }
                                }
                            }
                        }
                        push_rop(ref.op_id);
                    } else {
                        const Axiom& ax = *flat_axioms[static_cast<std::size_t>(ref.sub_idx)];
                        for (int f : ax.pos_cond) {
                            if (f >= 0 && f < n_pos_props_) pre_buf.push_back(f);
                        }
                        for (int f : ax.neg_cond) {
                            if (f >= 0 && f < n_base) {
                                const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                                if (s >= 0) pre_buf.push_back(n_pos_props_ + s);
                            }
                        }
                        if (prop_rel[static_cast<std::size_t>(ax.head_fact_id)]) {
                            add_buf.push_back(ax.head_fact_id);
                        }
                        push_rop(-1);
                    }
                }
            } else {
                // Still > 1M relevant rops: fall back cleanly to shared/fallback Heuristic
                native_rpg_ = false;
                has_positive_axioms_ = false;
                n_pos_props_ = 0;
                num_neg_props_ = 0;
                num_props_ = 0;
                std::vector<int>().swap(fact_to_neg_slot_);
                std::vector<int>().swap(tracked_neg_facts_);
                std::vector<int>().swap(goal_props_);
                std::vector<std::uint8_t>().swap(is_goal_prop_);
            }
        } else {
            native_rpg_ = true;
            rop_parent_op_.reserve(est_rops);
            rop_pre_offsets_.reserve(est_rops + 1);
            rop_adds_offsets_.reserve(est_rops + 1);
            rop_pre_offsets_.push_back(0);
            rop_adds_offsets_.push_back(0);

            for (int op_id = 0; op_id < static_cast<int>(task_.operators.size()); ++op_id) {
                if ((op_id & 4095) == 0) guard_.check_periodic();
                const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
                pre_buf.clear();
                add_buf.clear();
                for (int f : op.pos_pre) {
                    if (f >= 0 && f < n_pos_props_) pre_buf.push_back(f);
                }
                for (int f : op.neg_pre) {
                    if (f >= 0 && f < n_base) {
                        const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                        if (s >= 0) pre_buf.push_back(n_pos_props_ + s);
                    }
                }
                for (int f : op.add_effects) {
                    if (f >= 0 && f < n_base) add_buf.push_back(f);
                }
                for (int f : op.del_effects) {
                    if (f >= 0 && f < n_base) {
                        const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                        if (s >= 0) add_buf.push_back(n_pos_props_ + s);
                    }
                }
                push_rop(op_id);

                for (const auto& ce : op.cond_effects) {
                    pre_buf.clear();
                    add_buf.clear();
                    for (int f : op.pos_pre) {
                        if (f >= 0 && f < n_pos_props_) pre_buf.push_back(f);
                    }
                    for (int f : op.neg_pre) {
                        if (f >= 0 && f < n_base) {
                            const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                            if (s >= 0) pre_buf.push_back(n_pos_props_ + s);
                        }
                    }
                    for (int f : ce.pos_cond) {
                        if (f >= 0 && f < n_pos_props_) pre_buf.push_back(f);
                    }
                    for (int f : ce.neg_cond) {
                        if (f >= 0 && f < n_base) {
                            const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                            if (s >= 0) pre_buf.push_back(n_pos_props_ + s);
                        }
                    }
                    for (int f : ce.adds) {
                        if (f >= 0 && f < n_base) add_buf.push_back(f);
                    }
                    for (int f : ce.dels) {
                        if (f >= 0 && f < n_base) {
                            const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                            if (s >= 0) add_buf.push_back(n_pos_props_ + s);
                        }
                    }
                    push_rop(op_id);
                }
            }
            if (pos_axioms_ok) {
                for (const auto& stratum : task_.strata_axioms) {
                    for (const auto& ax : stratum) {
                        if (ax.head_fact_id < 0 || ax.head_fact_id >= n_pos_props_) continue;
                        pre_buf.clear();
                        add_buf.clear();
                        for (int f : ax.pos_cond) {
                            if (f >= 0 && f < n_pos_props_) pre_buf.push_back(f);
                        }
                        for (int f : ax.neg_cond) {
                            if (f >= 0 && f < n_base) {
                                const int s = fact_to_neg_slot_[static_cast<std::size_t>(f)];
                                if (s >= 0) pre_buf.push_back(n_pos_props_ + s);
                            }
                        }
                        add_buf.push_back(ax.head_fact_id);
                        push_rop(-1);
                    }
                }
            }
        }

        if (native_rpg_) {
        int num_rops = static_cast<int>(rop_parent_op_.size());
        if ((enable_v23_rpg_dom_ || enable_v24_rpg_) && num_rops >= 10000 && num_rops > 9 * num_props_) {
            // Exact per-effect dominance pruning over simple unit-cost action rops:
            // If unit-cost action r_dom (0 <= |pre| <= 4) adds p and pre(r_dom) <= pre(r)
            // with (|pre(r_dom)| < |pre(r)|) or (|pre(r_dom)| == |pre(r)| && r_dom < r),
            // then p is strictly dominated in add(r) and can be removed with 100% exactness
            // for both reachability and minimum RPG layer.
            const auto dom_start = std::chrono::steady_clock::now();
            std::vector<std::uint8_t> prop_zero_dom(static_cast<std::size_t>(num_props_), 0);
            std::vector<std::uint8_t> prop_dom_mask(static_cast<std::size_t>(num_props_), 0);
            std::size_t dom_pair_count = 0;
            for (int r = 0; r < num_rops; ++r) {
                const int pb = rop_pre_offsets_[static_cast<std::size_t>(r)];
                const int pe = rop_pre_offsets_[static_cast<std::size_t>(r) + 1ULL];
                const int plen = pe - pb;
                const int ab = rop_adds_offsets_[static_cast<std::size_t>(r)];
                const int ae = rop_adds_offsets_[static_cast<std::size_t>(r) + 1ULL];
                if (plen == 0) {
                    // Zero-pre axioms (layer 0) and zero-pre actions (layer 1) dominate any action with |pre|>=1
                    for (int ai = ab; ai < ae; ++ai) {
                        prop_zero_dom[static_cast<std::size_t>(rop_adds_data_[static_cast<std::size_t>(ai)])] = 1;
                    }
                } else if (rop_parent_op_[static_cast<std::size_t>(r)] >= 0 && plen <= 4) {
                    dom_pair_count += static_cast<std::size_t>(ae - ab);
                }
            }

            struct DomEntry {
                std::uint64_t sig = 0;
                std::int32_t prop = -1;
                std::int32_t rop = -1;
            };
            auto hash_dom_k = [](int p, const int* q, int k) noexcept -> std::uint64_t {
                std::uint64_t h = splitmix64(
                    static_cast<std::uint64_t>(static_cast<std::uint32_t>(p)) |
                    (static_cast<std::uint64_t>(static_cast<std::uint32_t>(k)) << 32));
                for (int i = 0; i < k; ++i) {
                    h = splitmix64(h ^ (static_cast<std::uint64_t>(static_cast<std::uint32_t>(q[i])) +
                                        0x9e3779b97f4a7c15ULL));
                }
                return h;
            };

            const bool use_hash_dom = (dom_pair_count > 0 && dom_pair_count <= 2000000ULL);
            std::vector<DomEntry> dom_tbl;
            std::size_t dom_mask = 0;
            if (use_hash_dom) {
                const std::size_t cap = std::min<std::size_t>(
                    4194304ULL, std::bit_ceil(std::max<std::size_t>(1024ULL, dom_pair_count * 2ULL)));
                dom_tbl.resize(cap);
                dom_mask = cap - 1ULL;
                std::size_t inserted = 0;
                const std::size_t max_ins = (cap * 7ULL) / 10ULL;

                for (int r = 0; r < num_rops && inserted < max_ins; ++r) {
                    if ((r & 4095) == 0) guard_.check_periodic();
                    if (rop_parent_op_[static_cast<std::size_t>(r)] < 0) continue;
                    const int pb = rop_pre_offsets_[static_cast<std::size_t>(r)];
                    const int pe = rop_pre_offsets_[static_cast<std::size_t>(r) + 1ULL];
                    const int plen = pe - pb;
                    if (plen < 1 || plen > 4) continue;
                    const int* pr = rop_pre_data_.data() + pb;
                    const int ab = rop_adds_offsets_[static_cast<std::size_t>(r)];
                    const int ae = rop_adds_offsets_[static_cast<std::size_t>(r) + 1ULL];
                    for (int ai = ab; ai < ae && inserted < max_ins; ++ai) {
                        const int p = rop_adds_data_[static_cast<std::size_t>(ai)];
                        if (prop_zero_dom[static_cast<std::size_t>(p)]) continue;
                        const std::uint64_t sig = hash_dom_k(p, pr, plen);
                        std::size_t slot = static_cast<std::size_t>(sig) & dom_mask;
                        while (dom_tbl[slot].rop >= 0) {
                            if (dom_tbl[slot].sig == sig && dom_tbl[slot].prop == p) {
                                const int er = dom_tbl[slot].rop;
                                const int epb = rop_pre_offsets_[static_cast<std::size_t>(er)];
                                const int epe = rop_pre_offsets_[static_cast<std::size_t>(er) + 1ULL];
                                if (epe - epb == plen &&
                                    std::memcmp(rop_pre_data_.data() + epb, pr,
                                                static_cast<std::size_t>(plen) * sizeof(int)) == 0) {
                                    break; // Keep smaller rop index er already in table
                                }
                            }
                            slot = (slot + 1ULL) & dom_mask;
                        }
                        if (dom_tbl[slot].rop < 0) {
                            dom_tbl[slot] = DomEntry{sig, p, r};
                            prop_dom_mask[static_cast<std::size_t>(p)] |=
                                static_cast<std::uint8_t>(1U << plen);
                            ++inserted;
                        }
                    }
                }
            }

            auto has_dom = [&](int p, const int* sub, int k, int cur_r, int cur_plen) noexcept -> bool {
                const std::uint64_t sig = hash_dom_k(p, sub, k);
                std::size_t slot = static_cast<std::size_t>(sig) & dom_mask;
                while (dom_tbl[slot].rop >= 0) {
                    if (dom_tbl[slot].sig == sig && dom_tbl[slot].prop == p) {
                        const int er = dom_tbl[slot].rop;
                        if (er != cur_r && (k < cur_plen || er < cur_r)) {
                            const int epb = rop_pre_offsets_[static_cast<std::size_t>(er)];
                            const int epe = rop_pre_offsets_[static_cast<std::size_t>(er) + 1ULL];
                            if (epe - epb == k &&
                                std::memcmp(rop_pre_data_.data() + epb, sub,
                                            static_cast<std::size_t>(k) * sizeof(int)) == 0) {
                                return true;
                            }
                        }
                    }
                    slot = (slot + 1ULL) & dom_mask;
                }
                return false;
            };

            std::vector<std::uint8_t> add_dead(rop_adds_data_.size(), 0);
            std::size_t pruned_adds = 0;
            bool dom_timed_out = false;
            const double dom_budget_sec = enable_v24_rpg_ ? 0.35 : 0.15;
            int sub_buf[4];

            for (int r = 0; r < num_rops && !dom_timed_out; ++r) {
                if ((r & 4095) == 0) {
                    guard_.check_periodic();
                    if (std::chrono::duration<double>(std::chrono::steady_clock::now() - dom_start).count() >= dom_budget_sec) {
                        dom_timed_out = true;
                        break;
                    }
                }
                if (rop_parent_op_[static_cast<std::size_t>(r)] < 0) continue;
                const int pb = rop_pre_offsets_[static_cast<std::size_t>(r)];
                const int pe = rop_pre_offsets_[static_cast<std::size_t>(r) + 1ULL];
                const int plen = pe - pb;
                if (plen < 1 || plen > 10) continue;
                const int* pr = rop_pre_data_.data() + pb;
                const int ab = rop_adds_offsets_[static_cast<std::size_t>(r)];
                const int ae = rop_adds_offsets_[static_cast<std::size_t>(r) + 1ULL];

                for (int ai = ab; ai < ae; ++ai) {
                    const int p = rop_adds_data_[static_cast<std::size_t>(ai)];
                    if (prop_zero_dom[static_cast<std::size_t>(p)]) {
                        add_dead[static_cast<std::size_t>(ai)] = 1;
                        ++pruned_adds;
                        continue;
                    }
                    if (!use_hash_dom) continue;
                    const std::uint8_t pm = prop_dom_mask[static_cast<std::size_t>(p)];
                    if (pm == 0) continue;

                    bool dominated = false;
                    if (!dominated && (pm & (1U << 1))) {
                        for (int i = 0; i < plen; ++i) {
                            sub_buf[0] = pr[i];
                            if (has_dom(p, sub_buf, 1, r, plen)) {
                                dominated = true;
                                break;
                            }
                        }
                    }
                    if (!dominated && plen >= 2 && (pm & (1U << 2))) {
                        for (int i = 0; i < plen && !dominated; ++i) {
                            sub_buf[0] = pr[i];
                            for (int j = i + 1; j < plen; ++j) {
                                sub_buf[1] = pr[j];
                                if (has_dom(p, sub_buf, 2, r, plen)) {
                                    dominated = true;
                                    break;
                                }
                            }
                        }
                    }
                    if (!dominated && plen >= 3 && (pm & (1U << 3))) {
                        for (int i = 0; i < plen && !dominated; ++i) {
                            sub_buf[0] = pr[i];
                            for (int j = i + 1; j < plen && !dominated; ++j) {
                                sub_buf[1] = pr[j];
                                for (int l = j + 1; l < plen; ++l) {
                                    sub_buf[2] = pr[l];
                                    if (has_dom(p, sub_buf, 3, r, plen)) {
                                        dominated = true;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    if (!dominated && plen >= 4 && (pm & (1U << 4))) {
                        for (int i = 0; i < plen && !dominated; ++i) {
                            sub_buf[0] = pr[i];
                            for (int j = i + 1; j < plen && !dominated; ++j) {
                                sub_buf[1] = pr[j];
                                for (int l = j + 1; l < plen && !dominated; ++l) {
                                    sub_buf[2] = pr[l];
                                    for (int m = l + 1; m < plen; ++m) {
                                        sub_buf[3] = pr[m];
                                        if (has_dom(p, sub_buf, 4, r, plen)) {
                                            dominated = true;
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (dominated) {
                        add_dead[static_cast<std::size_t>(ai)] = 1;
                        ++pruned_adds;
                    }
                }
            }

            if (pruned_adds > 0) {
                std::vector<int> new_parent;
                std::vector<int> new_pre_off;
                std::vector<int> new_pre_dat;
                std::vector<int> new_add_off;
                std::vector<int> new_add_dat;
                std::vector<int> new_zero_pre;
                new_parent.reserve(rop_parent_op_.size());
                new_pre_off.reserve(rop_pre_offsets_.size());
                new_pre_dat.reserve(rop_pre_data_.size());
                new_add_off.reserve(rop_adds_offsets_.size());
                new_add_dat.reserve(rop_adds_data_.size() - pruned_adds);
                new_pre_off.push_back(0);
                new_add_off.push_back(0);

                for (int r = 0; r < num_rops; ++r) {
                    const int ab = rop_adds_offsets_[static_cast<std::size_t>(r)];
                    const int ae = rop_adds_offsets_[static_cast<std::size_t>(r) + 1ULL];
                    const std::size_t add_mark = new_add_dat.size();
                    for (int ai = ab; ai < ae; ++ai) {
                        if (!add_dead[static_cast<std::size_t>(ai)]) {
                            new_add_dat.push_back(rop_adds_data_[static_cast<std::size_t>(ai)]);
                        }
                    }
                    if (new_add_dat.size() == add_mark) continue; // All effects dominated -> drop rop!
                    const int new_r = static_cast<int>(new_parent.size());
                    new_parent.push_back(rop_parent_op_[static_cast<std::size_t>(r)]);
                    const int pb = rop_pre_offsets_[static_cast<std::size_t>(r)];
                    const int pe = rop_pre_offsets_[static_cast<std::size_t>(r) + 1ULL];
                    if (pb == pe) new_zero_pre.push_back(new_r);
                    new_pre_dat.insert(new_pre_dat.end(),
                                       rop_pre_data_.begin() + pb,
                                       rop_pre_data_.begin() + pe);
                    new_pre_off.push_back(static_cast<int>(new_pre_dat.size()));
                    new_add_off.push_back(static_cast<int>(new_add_dat.size()));
                }
                rop_parent_op_.swap(new_parent);
                rop_pre_offsets_.swap(new_pre_off);
                rop_pre_data_.swap(new_pre_dat);
                rop_adds_offsets_.swap(new_add_off);
                rop_adds_data_.swap(new_add_dat);
                zero_pre_rops_.swap(new_zero_pre);
                num_rops = static_cast<int>(rop_parent_op_.size());
            }
        }
        prop_to_rops_offsets_.assign(static_cast<std::size_t>(num_props_) + 1ULL, 0);
        for (int r = 0; r < num_rops; ++r) {
            for (int i = rop_pre_offsets_[static_cast<std::size_t>(r)];
                 i < rop_pre_offsets_[static_cast<std::size_t>(r) + 1ULL]; ++i) {
                ++prop_to_rops_offsets_[static_cast<std::size_t>(rop_pre_data_[static_cast<std::size_t>(i)]) + 1ULL];
            }
        }
        for (int p = 0; p < num_props_; ++p) {
            prop_to_rops_offsets_[static_cast<std::size_t>(p) + 1ULL] +=
                prop_to_rops_offsets_[static_cast<std::size_t>(p)];
        }
        prop_to_rops_data_.resize(static_cast<std::size_t>(prop_to_rops_offsets_.back()));
        std::vector<int> cursor = prop_to_rops_offsets_;
        for (int r = 0; r < num_rops; ++r) {
            for (int i = rop_pre_offsets_[static_cast<std::size_t>(r)];
                 i < rop_pre_offsets_[static_cast<std::size_t>(r) + 1ULL]; ++i) {
                const int p = rop_pre_data_[static_cast<std::size_t>(i)];
                prop_to_rops_data_[static_cast<std::size_t>(cursor[static_cast<std::size_t>(p)]++)] = r;
            }
        }

        prop_stamp_.assign(static_cast<std::size_t>(num_props_), 0);
        prop_layer_.assign(static_cast<std::size_t>(num_props_), 0);
        prop_supporter_.assign(static_cast<std::size_t>(num_props_), -1);
        rop_stamp_.assign(static_cast<std::size_t>(num_rops), 0);
        rop_rem_.assign(static_cast<std::size_t>(num_rops), 0);
        rop_layer_.assign(static_cast<std::size_t>(num_rops), 0);
        fact_marked_stamp_.assign(static_cast<std::size_t>(num_props_), 0);
        op_pref_marked_stamp_.assign(task_.operators.size(), 0);
        }
    }
}

BfwsEngine::~BfwsEngine() = default;

bool BfwsEngine::extract_relaxed_plan(const WorkingState& ws,
                                      std::vector<int>& out_r_facts,
                                      std::vector<int>& out_pref_ops,
                                      int* out_h_ff,
                                      bool include_base_dels) {
    out_r_facts.clear();
    out_pref_ops.clear();
    if (out_h_ff) *out_h_ff = 0;

    const int n_base = std::max(0, task_.num_base_facts);
    if (!native_rpg_) {
        // Persistent fallback for axioms / complex preconditions / huge tasks.
        // Reuse non-owning shared_heuristic_ when provided; never allocate fallback_heuristic_ then.
        Heuristic* fb = shared_heuristic_;
        if (!fb) {
            if (!fallback_heuristic_) {
                fallback_heuristic_ = std::make_unique<Heuristic>(
                    task_, !enable_v23_axioms_, true, true, true,
                    enable_v23_rpg_dom_, false, enable_v24_rpg_, &guard_);
            }
            fb = fallback_heuristic_.get();
        }
        fallback_rp_ops_.clear();
        const double hv = fb->evaluate(ws, guard_, out_pref_ops, &fallback_rp_ops_);
        if (hv == Heuristic::DEAD_END) return false;
        if (out_h_ff) *out_h_ff = static_cast<int>(std::min(hv, 1e8));
        const bool collect_dels = include_base_dels;
        std::vector<std::uint8_t> seen(static_cast<std::size_t>(n_base), 0);
        std::vector<std::uint8_t> seen_del;
        if (collect_dels) {
            seen_del.assign(static_cast<std::size_t>(n_base), 0);
        }
        for (int g : task_.goal_pos) {
            if (g >= 0 && g < n_base && !ws.test(g) && !seen[static_cast<std::size_t>(g)]) {
                seen[static_cast<std::size_t>(g)] = 1;
                out_r_facts.push_back(g);
                if (static_cast<int>(out_r_facts.size()) >= kMaxRFacts) break;
            }
        }
        if (collect_dels && static_cast<int>(out_r_facts.size()) < kMaxRFacts) {
            for (int g : task_.goal_neg) {
                if (g >= 0 && g < n_base && ws.test(g) && !seen_del[static_cast<std::size_t>(g)]) {
                    seen_del[static_cast<std::size_t>(g)] = 1;
                    out_r_facts.push_back(n_base + g);
                    if (static_cast<int>(out_r_facts.size()) >= kMaxRFacts) break;
                }
            }
        }
        const auto& src_ops = fallback_rp_ops_.empty() ? out_pref_ops : fallback_rp_ops_;
        for (int op_id : src_ops) {
            if (static_cast<int>(out_r_facts.size()) >= kMaxRFacts) break;
            const auto& op_ref = task_.operators[static_cast<std::size_t>(op_id)];
            for (int f : op_ref.add_effects) {
                if (f >= 0 && f < n_base && !ws.test(f) && !seen[static_cast<std::size_t>(f)]) {
                    seen[static_cast<std::size_t>(f)] = 1;
                    out_r_facts.push_back(f);
                    if (static_cast<int>(out_r_facts.size()) >= kMaxRFacts) break;
                }
            }
            if (collect_dels && static_cast<int>(out_r_facts.size()) < kMaxRFacts) {
                for (int f : op_ref.del_effects) {
                    if (f >= 0 && f < n_base && ws.test(f) && !seen_del[static_cast<std::size_t>(f)]) {
                        seen_del[static_cast<std::size_t>(f)] = 1;
                        out_r_facts.push_back(n_base + f);
                        if (static_cast<int>(out_r_facts.size()) >= kMaxRFacts) break;
                    }
                }
            }
            for (const auto& ce : op_ref.cond_effects) {
                if (static_cast<int>(out_r_facts.size()) >= kMaxRFacts) break;
                for (int f : ce.adds) {
                    if (f >= 0 && f < n_base && !ws.test(f) && !seen[static_cast<std::size_t>(f)]) {
                        seen[static_cast<std::size_t>(f)] = 1;
                        out_r_facts.push_back(f);
                        if (static_cast<int>(out_r_facts.size()) >= kMaxRFacts) break;
                    }
                }
                if (collect_dels && static_cast<int>(out_r_facts.size()) < kMaxRFacts) {
                    for (int f : ce.dels) {
                        if (f >= 0 && f < n_base && ws.test(f) && !seen_del[static_cast<std::size_t>(f)]) {
                            seen_del[static_cast<std::size_t>(f)] = 1;
                            out_r_facts.push_back(n_base + f);
                            if (static_cast<int>(out_r_facts.size()) >= kMaxRFacts) break;
                        }
                    }
                }
            }
        }
        return true;
    }

    if (rpg_eval_id_ >= std::numeric_limits<int>::max() - 4) {
        std::fill(prop_stamp_.begin(), prop_stamp_.end(), 0);
        std::fill(rop_stamp_.begin(), rop_stamp_.end(), 0);
        std::fill(fact_marked_stamp_.begin(), fact_marked_stamp_.end(), 0);
        std::fill(op_pref_marked_stamp_.begin(), op_pref_marked_stamp_.end(), 0);
        rpg_eval_id_ = 1;
    } else {
        ++rpg_eval_id_;
    }
    const int stamp = rpg_eval_id_;

    bfs_q_.clear();
    next_bfs_q_.clear();
    const int n_pos = n_pos_props_;
    int unreached_goals = 0;
    for (int g : goal_props_) {
        bool holds = (g < n_pos) ? ws.test(g)
                                 : !ws.test(tracked_neg_facts_[static_cast<std::size_t>(g - n_pos)]);
        if (!holds) ++unreached_goals;
    }

    auto mark_reached = [&](int p, int layer, int supporter, std::vector<int>& dst_q) {
        if (prop_stamp_[static_cast<std::size_t>(p)] == stamp) return;
        prop_stamp_[static_cast<std::size_t>(p)] = stamp;
        prop_layer_[static_cast<std::size_t>(p)] = layer;
        prop_supporter_[static_cast<std::size_t>(p)] = supporter;
        dst_q.push_back(p);
        if (layer > 0 && is_goal_prop_[static_cast<std::size_t>(p)]) {
            --unreached_goals;
        }
    };

    // Layer 0: true base (+ already true derived) facts + satisfied tracked negative props
    for (int w = 0; w * 64 < n_pos; ++w) {
        std::uint64_t word = ws.words[static_cast<std::size_t>(w)];
        while (word != 0ULL) {
            const int f = w * 64 + std::countr_zero(word);
            word &= (word - 1ULL);
            if (f >= n_pos) break;
            mark_reached(f, 0, -1, bfs_q_);
        }
    }
    for (int s = 0; s < num_neg_props_; ++s) {
        if (!ws.test(tracked_neg_facts_[static_cast<std::size_t>(s)])) {
            mark_reached(n_pos + s, 0, -1, bfs_q_);
        }
    }

    // Zero-precondition relaxed ops (axioms fire at layer 0, actions at layer 1)
    for (int r : zero_pre_rops_) {
        rop_stamp_[static_cast<std::size_t>(r)] = stamp;
        rop_rem_[static_cast<std::size_t>(r)] = 0;
        rop_layer_[static_cast<std::size_t>(r)] = 0;
        const bool is_ax = (rop_parent_op_[static_cast<std::size_t>(r)] < 0);
        const int target_layer = is_ax ? 0 : 1;
        auto& dst_q = is_ax ? bfs_q_ : next_bfs_q_;
        for (int i = rop_adds_offsets_[static_cast<std::size_t>(r)];
             i < rop_adds_offsets_[static_cast<std::size_t>(r) + 1ULL]; ++i) {
            mark_reached(rop_adds_data_[static_cast<std::size_t>(i)], target_layer, r, dst_q);
        }
    }

    if (!has_positive_axioms_) {
        // Fast single-queue BFS for non-axiom tasks (zero extra overhead)
        bfs_q_.insert(bfs_q_.end(), next_bfs_q_.begin(), next_bfs_q_.end());
        next_bfs_q_.clear();
        std::size_t q_head = 0;
        while (q_head < bfs_q_.size() && unreached_goals > 0) {
            if ((q_head & 255ULL) == 0ULL) guard_.check_periodic();
            const int p = bfs_q_[q_head++];
            const int d = prop_layer_[static_cast<std::size_t>(p)];
            const int beg = prop_to_rops_offsets_[static_cast<std::size_t>(p)];
            const int end = prop_to_rops_offsets_[static_cast<std::size_t>(p) + 1ULL];
            for (int idx = beg; idx < end; ++idx) {
                const int r = prop_to_rops_data_[static_cast<std::size_t>(idx)];
                if (rop_stamp_[static_cast<std::size_t>(r)] != stamp) {
                    rop_stamp_[static_cast<std::size_t>(r)] = stamp;
                    rop_rem_[static_cast<std::size_t>(r)] =
                        rop_pre_offsets_[static_cast<std::size_t>(r) + 1ULL] -
                        rop_pre_offsets_[static_cast<std::size_t>(r)];
                }
                if (--rop_rem_[static_cast<std::size_t>(r)] == 0) {
                    rop_layer_[static_cast<std::size_t>(r)] = d;
                    const int ab = rop_adds_offsets_[static_cast<std::size_t>(r)];
                    const int ae = rop_adds_offsets_[static_cast<std::size_t>(r) + 1ULL];
                    for (int ai = ab; ai < ae; ++ai) {
                        mark_reached(rop_adds_data_[static_cast<std::size_t>(ai)], d + 1, r, bfs_q_);
                    }
                }
            }
        }
    } else {
        // Exact 2-layer BFS for positive axioms (0-cost axioms stay in current layer `cur_layer`)
        int cur_layer = 0;
        std::size_t iters = 0;
        while (unreached_goals > 0) {
            if (bfs_q_.empty()) {
                if (next_bfs_q_.empty()) break;
                bfs_q_.swap(next_bfs_q_);
                next_bfs_q_.clear();
                ++cur_layer;
            }
            for (std::size_t q_head = 0; q_head < bfs_q_.size() && unreached_goals > 0; ++q_head) {
                if ((++iters & 255ULL) == 0ULL) guard_.check_periodic();
                const int p = bfs_q_[q_head];
                const int beg = prop_to_rops_offsets_[static_cast<std::size_t>(p)];
                const int end = prop_to_rops_offsets_[static_cast<std::size_t>(p) + 1ULL];
                for (int idx = beg; idx < end; ++idx) {
                    const int r = prop_to_rops_data_[static_cast<std::size_t>(idx)];
                    if (rop_stamp_[static_cast<std::size_t>(r)] != stamp) {
                        rop_stamp_[static_cast<std::size_t>(r)] = stamp;
                        rop_rem_[static_cast<std::size_t>(r)] =
                            rop_pre_offsets_[static_cast<std::size_t>(r) + 1ULL] -
                            rop_pre_offsets_[static_cast<std::size_t>(r)];
                    }
                    if (--rop_rem_[static_cast<std::size_t>(r)] == 0) {
                        rop_layer_[static_cast<std::size_t>(r)] = cur_layer;
                        const bool is_ax = (rop_parent_op_[static_cast<std::size_t>(r)] < 0);
                        const int target_layer = is_ax ? cur_layer : (cur_layer + 1);
                        auto& dst_q = is_ax ? bfs_q_ : next_bfs_q_;
                        const int ab = rop_adds_offsets_[static_cast<std::size_t>(r)];
                        const int ae = rop_adds_offsets_[static_cast<std::size_t>(r) + 1ULL];
                        for (int ai = ab; ai < ae; ++ai) {
                            mark_reached(rop_adds_data_[static_cast<std::size_t>(ai)], target_layer, r, dst_q);
                        }
                    }
                }
            }
            bfs_q_.clear();
        }
    }

    if (unreached_goals > 0) {
        return false; // Exact delete-relaxation dead end!
    }

    // Backward extraction of relaxed-plan base facts R(s) and layer-0 preferred operators
    back_q_.clear();
    std::vector<std::pair<int, int>> candidate_r_facts; // (layer, base_fact or n_base + del_fact)
    for (int g : goal_props_) {
        if (prop_layer_[static_cast<std::size_t>(g)] > 0 &&
            fact_marked_stamp_[static_cast<std::size_t>(g)] != stamp) {
            fact_marked_stamp_[static_cast<std::size_t>(g)] = stamp;
            back_q_.push_back(g);
            if (g < n_base) {
                candidate_r_facts.emplace_back(prop_layer_[static_cast<std::size_t>(g)], g);
            } else if (include_base_dels && g >= n_pos) {
                const int bf = tracked_neg_facts_[static_cast<std::size_t>(g - n_pos)];
                if (bf >= 0 && bf < n_base) {
                    candidate_r_facts.emplace_back(prop_layer_[static_cast<std::size_t>(g)], n_base + bf);
                }
            }
        }
    }

    int ff_count = 0;
    for (std::size_t bi = 0; bi < back_q_.size(); ++bi) {
        const int p = back_q_[bi];
        const int r = prop_supporter_[static_cast<std::size_t>(p)];
        if (r < 0) continue;
        const int op_id = rop_parent_op_[static_cast<std::size_t>(r)];
        if (op_id >= 0) {
            if (op_pref_marked_stamp_[static_cast<std::size_t>(op_id)] != stamp) {
                op_pref_marked_stamp_[static_cast<std::size_t>(op_id)] = stamp;
                ++ff_count;
                if (rop_layer_[static_cast<std::size_t>(r)] == 0) {
                    out_pref_ops.push_back(op_id);
                }
            } else if (rop_layer_[static_cast<std::size_t>(r)] == 0) {
                // Another relaxed sub-op of the same parent_op at layer 0
                if (std::find(out_pref_ops.begin(), out_pref_ops.end(), op_id) == out_pref_ops.end()) {
                    out_pref_ops.push_back(op_id);
                }
            }
        }
        // Mark preconditions of supporting rop
        const int pb = rop_pre_offsets_[static_cast<std::size_t>(r)];
        const int pe = rop_pre_offsets_[static_cast<std::size_t>(r) + 1ULL];
        for (int pi = pb; pi < pe; ++pi) {
            const int pre = rop_pre_data_[static_cast<std::size_t>(pi)];
            if (prop_layer_[static_cast<std::size_t>(pre)] > 0 &&
                fact_marked_stamp_[static_cast<std::size_t>(pre)] != stamp) {
                fact_marked_stamp_[static_cast<std::size_t>(pre)] = stamp;
                back_q_.push_back(pre);
                if (pre < n_base) {
                    candidate_r_facts.emplace_back(prop_layer_[static_cast<std::size_t>(pre)], pre);
                } else if (include_base_dels && pre >= n_pos) {
                    const int bf = tracked_neg_facts_[static_cast<std::size_t>(pre - n_pos)];
                    if (bf >= 0 && bf < n_base) {
                        candidate_r_facts.emplace_back(prop_layer_[static_cast<std::size_t>(pre)], n_base + bf);
                    }
                }
            }
        }
    }
    if (out_h_ff) *out_h_ff = ff_count;

    // Prioritize lowest-layer facts in R so early milestones are always tracked within 256 bits
    std::sort(candidate_r_facts.begin(), candidate_r_facts.end());
    out_r_facts.reserve(std::min<std::size_t>(candidate_r_facts.size(), kMaxRFacts));
    for (const auto& [layer, f] : candidate_r_facts) {
        (void)layer;
        out_r_facts.push_back(f);
        if (static_cast<int>(out_r_facts.size()) >= kMaxRFacts) break;
    }
    return true;
}

void BfwsEngine::ensure_dtg_distances() {
    if (dtg_dist_built_) return;
    dtg_dist_built_ = true;
    has_dtg_tiebreak_ = false;
    if (num_vars_ <= 0 || task_.goal_pos.empty()) return;

    const int n_base = std::max(0, task_.num_base_facts);
    std::vector<int> var_goal_val(static_cast<std::size_t>(num_vars_), -1);
    std::vector<std::uint8_t> var_multi_goal(static_cast<std::size_t>(num_vars_), 0U);
    for (int gf : task_.goal_pos) {
        if (gf < 0 || gf >= n_base) continue;
        if (!fact_is_split_tx_.empty() && fact_is_split_tx_[static_cast<std::size_t>(gf)] != 0U) {
            continue;
        }
        const int v = fdr_.fact_to_var(gf);
        const int val = fdr_.fact_to_val(gf);
        if (v < 0 || v >= num_vars_) continue;
        if (var_goal_val[static_cast<std::size_t>(v)] == -1) {
            var_goal_val[static_cast<std::size_t>(v)] = val;
        } else if (var_goal_val[static_cast<std::size_t>(v)] != val) {
            var_multi_goal[static_cast<std::size_t>(v)] = 1U;
        }
    }

    dtg_var_offset_.assign(static_cast<std::size_t>(num_vars_), -1);
    std::vector<std::vector<int>> rev_adj;
    std::vector<int> bfs_q;
    std::vector<int> dist;
    constexpr int kMaxDtgDom = 256;

    for (int v = 0; v < num_vars_; ++v) {
        const int gval = var_goal_val[static_cast<std::size_t>(v)];
        if (gval < 0 || var_multi_goal[static_cast<std::size_t>(v)] != 0U) continue;
        const int ds = fdr_.var_domain_size(v);
        if (ds < 3 || ds > kMaxDtgDom) continue;
        const auto& dtg = fdr_.var_dtg(v);
        if (static_cast<int>(dtg.size()) < ds) continue;

        rev_adj.assign(static_cast<std::size_t>(ds), {});
        int total_edges = 0;
        for (int u = 0; u < ds; ++u) {
            for (int w : dtg[static_cast<std::size_t>(u)]) {
                if (w >= 0 && w < ds && w != u) {
                    rev_adj[static_cast<std::size_t>(w)].push_back(u);
                    ++total_edges;
                }
            }
        }
        if (total_edges == 0) continue;

        dist.assign(static_cast<std::size_t>(ds), -1);
        bfs_q.clear();
        dist[static_cast<std::size_t>(gval)] = 0;
        bfs_q.push_back(gval);
        int max_d = 0;
        for (std::size_t head = 0; head < bfs_q.size(); ++head) {
            const int cur = bfs_q[head];
            const int nd = dist[static_cast<std::size_t>(cur)] + 1;
            for (int prev : rev_adj[static_cast<std::size_t>(cur)]) {
                if (dist[static_cast<std::size_t>(prev)] < 0) {
                    dist[static_cast<std::size_t>(prev)] = nd;
                    if (nd > max_d) max_d = nd;
                    bfs_q.push_back(prev);
                }
            }
        }
        if (max_d < 2) continue;

        dtg_var_offset_[static_cast<std::size_t>(v)] = static_cast<int>(dtg_dist_data_.size());
        dtg_dist_data_.reserve(dtg_dist_data_.size() + static_cast<std::size_t>(ds));
        const std::int16_t inf_cap = static_cast<std::int16_t>(std::min(ds, 256));
        for (int u = 0; u < ds; ++u) {
            const int d = dist[static_cast<std::size_t>(u)];
            dtg_dist_data_.push_back((d >= 0) ? static_cast<std::int16_t>(d) : inf_cap);
        }
        has_dtg_tiebreak_ = true;
    }
}

bool BfwsEngine::run(const WorkingState& ws0,
                     const BfwsOptions& opts,
                     SearchResult& out_res,
                     int* out_best_goals,
                     int* out_best_lm,
                     bool* out_exhausted) {
    last_arena_states_ = 0;
    last_nov2_words_ = 0;
    last_nov2_resets_ = 0;
    last_peak_lazy_edges_ = 0;
    last_lazy_edges_recycled_ = 0;
    last_tx_zero_succ_pruned_ = 0;
    last_tx_chains_collapsed_ = 0;
    if (out_exhausted) *out_exhausted = false;
    const bool pre_insert_w1 =
        opts.use_v27_mem_nov && opts.prune_above_width && opts.max_width == 1;
    const bool use_lazy_q_w2 =
        opts.use_v27_mem_nov && opts.prune_above_width && opts.max_width == 2;
    const std::size_t max_stored_r_plans =
        opts.use_v27_mem_nov ? kMaxStoredRPlansV27 : kMaxStoredRPlans;
    const std::size_t r_plateau_v22_cap =
        (opts.use_v27_mem_nov && opts.max_r_recomputes > 0)
            ? static_cast<std::size_t>(opts.max_r_recomputes)
            : 64ULL;
    const std::size_t r_plateau_v26_cap =
        (opts.use_v27_mem_nov && opts.max_r_recomputes > 0)
            ? static_cast<std::size_t>(opts.max_r_recomputes)
            : 128ULL;
    const bool has_axioms = task_.has_axioms();
    const bool fast_goal_path = (!has_axioms && task_.goal_extra_cond < 0);
    const int n_base = std::max(0, task_.num_base_facts);
    const int words_per_state = fdr_.words_per_state();

    const bool use_lm = opts.use_landmarks && lm_graph_.is_active();
    const std::size_t lm_words = use_lm ? lm_graph_.num_words() : 0ULL;

    const std::size_t mem_limit_bytes =
        (guard_.memory_limit_mb() > 0)
            ? (guard_.memory_limit_mb() * 1024ULL * 1024ULL)
            : (4096ULL * 1024ULL * 1024ULL);
    const std::size_t max_bytes =
        (opts.max_bytes > 0) ? opts.max_bytes : ((mem_limit_bytes * 35ULL) / 100ULL);

    // Check root goal (caller already checks, but stay self-contained)
    if (task_.is_goal(ws0)) {
        out_res.status = SearchStatus::Solved;
        out_res.plan.clear();
        out_res.plan_cost = 0.0;
        out_res.phase = opts.phase_name;
        return true;
    }

    std::vector<std::uint64_t> cur_packed(static_cast<std::size_t>(words_per_state), 0ULL);
    std::vector<std::uint64_t> next_packed(static_cast<std::size_t>(words_per_state), 0ULL);
    fdr_.pack(ws0, cur_packed.data());

    if (acyclic_deadends_ && acyclic_deadends_->is_active() &&
        acyclic_deadends_->is_dead_end(cur_packed.data())) {
        acyclic_deadends_->note_pruned();
        if (!opts.prune_above_width) {
            out_res.status = SearchStatus::Unsolvable;
            out_res.phase = opts.phase_name;
            return true;
        }
        return false;
    }
    if (freeze_deadends_ && freeze_deadends_->is_active() &&
        freeze_deadends_->is_dead_end(cur_packed.data(), /*full_matching=*/true)) {
        freeze_deadends_->note_pruned();
        if (!opts.prune_above_width) {
            out_res.status = SearchStatus::Unsolvable;
            out_res.phase = opts.phase_name;
            return true;
        }
        return false;
    }
    const bool use_por_filter = (por_ != nullptr && por_->is_active());
    if (use_por_filter && por_->is_dead_end(cur_packed.data())) {
        if (!opts.prune_above_width) {
            out_res.status = SearchStatus::Unsolvable;
            out_res.phase = opts.phase_name;
            return true;
        }
        return false;
    }

    const bool track_del_r =
        (opts.use_v23_axioms && enable_v23_axioms_ && has_neg_derived_axioms_);

    const int g_goals0 = fast_goal_path
                             ? fdr_.count_unsatisfied_goals_packed(cur_packed.data())
                             : count_unsat_goals_ws(task_, ws0);
    const bool v26_low_goal_task =
        opts.use_v26_heur && !opts.use_hff_partition &&
        (opts.max_width == 1 || !opts.prune_above_width) &&
        g_goals0 <= 2 &&
        (!use_lm || lm_graph_.num_landmarks() <= g_goals0 + 1);
    const bool v30_low_goal_2bfws =
        opts.use_v30_bfws && !opts.use_hff_partition &&
        opts.max_width == 2 && opts.prune_above_width &&
        !use_lm && g_goals0 <= 2;

    int h_ff0 = 0;
    std::vector<int> r_facts_buf;
    std::vector<int> pref_r_buf;
    const std::size_t num_task_goals =
        task_.goal_pos.size() + task_.goal_neg.size() + (task_.goal_extra_cond >= 0 ? 1ULL : 0ULL);
    const bool track_probe_r_cost =
        opts.use_v24_portfolio && opts.prune_above_width && !opts.use_hff_partition &&
        num_task_goals <= 2ULL && nogoods_ != nullptr && task_.operators.size() <= 15000ULL;
    const bool allow_v29_near_goal_de_probe =
        opts.use_v29_bfws && opts.max_width <= 2 &&
        !opts.use_hff_partition && g_goals0 >= 10;
    const bool track_r_cost =
        ((opts.use_v23_rpg_dom || enable_v24_rpg_) && task_.operators.size() > 50000ULL);
    const bool measure_r_cost =
        track_r_cost || track_probe_r_cost || v26_low_goal_task ||
        allow_v29_near_goal_de_probe || v30_low_goal_2bfws;
    const bool use_struct_tx = opts.use_v30_bfws && struct_has_split_locks_;
    const bool split_transparent =
        use_struct_tx || (opts.use_v29_bfws && has_split_locks_);
    const int eff_idle_var = use_struct_tx ? struct_idle_var_ : split_idle_var_;
    const int eff_idle_val = use_struct_tx ? struct_idle_val_ : split_idle_val_;
    const int eff_idle_fact = use_struct_tx ? struct_idle_fact_ : split_idle_fact_;
    const bool eff_idle_is_goal = use_struct_tx ? struct_idle_is_goal_ : split_idle_is_goal_;
    const std::vector<std::uint8_t>& eff_fact_is_tx =
        use_struct_tx ? struct_fact_is_tx_ : fact_is_split_tx_;
    const std::vector<std::uint8_t>& eff_atom_is_tx =
        use_struct_tx ? struct_atom_is_tx_ : atom_is_split_tx_;
    const std::vector<std::uint8_t>& eff_var_is_tx =
        use_struct_tx ? struct_var_is_tx_ : var_is_split_tx_;
    const int max_split_anc_hops = use_struct_tx ? 160 : 4;
    auto is_split_locked_packed = [&](const std::uint64_t* pk) noexcept -> bool {
        if (!split_transparent || num_vars_ <= 0) return false;
        if (eff_idle_var >= 0) {
            return fdr_.read_var_packed(pk, eff_idle_var) != eff_idle_val;
        }
        for (int v : split_lock_vars_) {
            const int val = fdr_.read_var_packed(pk, v);
            const int f = fdr_.var_fact(v, val);
            if (f >= 0 && f != eff_idle_fact &&
                static_cast<std::size_t>(f) < eff_fact_is_tx.size() &&
                eff_fact_is_tx[static_cast<std::size_t>(f)] != 0U) {
                return true;
            }
        }
        return false;
    };
    auto is_split_locked_ws = [&](const WorkingState& ws_chk) noexcept -> bool {
        if (!split_transparent) return false;
        if (eff_idle_fact >= 0) {
            return !ws_chk.test(eff_idle_fact);
        }
        for (int f = 0; f < n_base; ++f) {
            if (static_cast<std::size_t>(f) < eff_fact_is_tx.size() &&
                eff_fact_is_tx[static_cast<std::size_t>(f)] != 0U && ws_chk.test(f)) {
                return true;
            }
        }
        return false;
    };
    if (opts.use_v29_bfws && !opts.use_hff_partition) {
        ensure_dtg_distances();
    }
    const bool use_dtg_track =
        opts.use_v29_bfws && !opts.use_hff_partition &&
        has_dtg_tiebreak_ && num_vars_ > 0;
    auto eval_full_h_dtg = [&](const std::uint64_t* pk) noexcept -> std::uint16_t {
        if (!use_dtg_track) return 0U;
        int sum = 0;
        for (int v = 0; v < num_vars_; ++v) {
            if (use_struct_tx && eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) continue;
            const int off = dtg_var_offset_[static_cast<std::size_t>(v)];
            if (off < 0) continue;
            const int val = fdr_.read_var_packed(pk, v);
            sum += static_cast<int>(dtg_dist_data_[static_cast<std::size_t>(off + val)]);
        }
        return static_cast<std::uint16_t>(std::clamp(sum, 0, 65535));
    };
    double last_r_eval_sec = 0.0;
    {
        std::chrono::steady_clock::time_point r_t0;
        if (measure_r_cost) r_t0 = std::chrono::steady_clock::now();
        if (!extract_relaxed_plan(ws0, r_facts_buf, pref_r_buf, &h_ff0, track_del_r)) {
            if (!opts.prune_above_width) {
                out_res.status = SearchStatus::Unsolvable;
                out_res.phase = opts.phase_name;
                return true;
            }
            return false;
        }
        if (measure_r_cost) {
            last_r_eval_sec =
                std::chrono::duration<double>(std::chrono::steady_clock::now() - r_t0).count();
        }
    }

    const bool orbit_active =
        opts.use_v25_bfws && opts.orbit_sym != nullptr && opts.orbit_sym->is_active() &&
        opts.orbit_sym->words_per_state() == words_per_state;

    StateArena arena(words_per_state);
    StateArena canon_arena(orbit_active ? words_per_state : 1);
    PagedVector<SearchNodeMeta> metas;
    PagedVector<BfwsNodeExtra> extras;
    PagedVector<BfwsLazyEdge> lazy_edges;
    std::vector<std::uint32_t> free_lazy_edges;
    std::size_t lazy_edges_recycled = 0;
    const std::size_t lazy_thresh =
        (opts.lazy_mem_threshold_bytes > 0ULL)
            ? ((opts.lazy_mem_threshold_bytes == 1ULL) ? 0ULL : opts.lazy_mem_threshold_bytes)
            : ((max_bytes * 70ULL) / 100ULL);
    bool lazy_mode_active = (lazy_thresh == 0ULL);
    static constexpr std::size_t kLazyBloomWords = 1ULL << 18; // 2 MiB = 2^24 bits, allocated lazily
    static constexpr std::uint64_t kLazyBloomMask = (kLazyBloomWords * 64ULL) - 1ULL;
    std::vector<std::uint64_t> lazy_seen_bloom;
    std::size_t lazy_seen_bits_set = 0;
    BfwsStateHashSet visited(words_per_state, 4096);
    BfwsLmArena lm_arena;
    if (use_lm) lm_arena.init(lm_words);
    std::vector<std::uint64_t> canon_packed(
        orbit_active ? static_cast<std::size_t>(words_per_state) : 0ULL, 0ULL);

    auto visited_find_state = [&](const std::uint64_t* concrete_pk) -> std::uint32_t {
        if (!orbit_active) {
            return visited.find(concrete_pk, arena);
        }
        opts.orbit_sym->canonicalize_packed(concrete_pk, canon_packed.data());
        return visited.find(canon_packed.data(), canon_arena);
    };
    auto visited_hash_and_find = [&](const std::uint64_t* concrete_pk,
                                     std::uint64_t& out_hash) -> std::uint32_t {
        if (!orbit_active) {
            out_hash = visited.hash_state(concrete_pk);
            return visited.find_with_hash(concrete_pk, out_hash, arena);
        }
        opts.orbit_sym->canonicalize_packed(concrete_pk, canon_packed.data());
        out_hash = visited.hash_state(canon_packed.data());
        return visited.find_with_hash(canon_packed.data(), out_hash, canon_arena);
    };
    auto visited_insert_known_absent = [&](const std::uint64_t* concrete_pk,
                                           std::uint64_t h,
                                           const SearchNodeMeta& cm) -> std::uint32_t {
        if (!orbit_active) {
            return visited.insert_known_absent_with_hash(concrete_pk, h, arena, cm, metas);
        }
        const std::uint32_t id =
            visited.insert_known_absent_with_hash(canon_packed.data(), h, canon_arena, cm, metas);
        (void)arena.push_state(concrete_pk);
        return id;
    };
    auto visited_insert_if_absent = [&](const std::uint64_t* concrete_pk,
                                        const SearchNodeMeta& cm) -> std::pair<std::uint32_t, bool> {
        if (!orbit_active) {
            return visited.insert_if_absent(concrete_pk, arena, cm, metas);
        }
        opts.orbit_sym->canonicalize_packed(concrete_pk, canon_packed.data());
        auto ins = visited.insert_if_absent(canon_packed.data(), canon_arena, cm, metas);
        if (ins.second) {
            (void)arena.push_state(concrete_pk);
        }
        return ins;
    };

    std::vector<RPlanEntry> r_plans;
    r_plans.reserve(256);
    PagedVector<std::array<std::uint64_t, kRMaskWords>> r_masks;

    auto add_r_plan = [&](const std::vector<int>& facts) -> std::pair<std::uint32_t, std::uint32_t> {
        RPlanEntry entry;
        entry.facts = facts;
        entry.count = static_cast<int>(facts.size());
        entry.init_mask.fill(0ULL);
        for (int i = 0; i < entry.count; ++i) {
            entry.init_mask[static_cast<std::size_t>(i >> 6)] |= (1ULL << (i & 63));
        }
        const std::uint32_t pid = static_cast<std::uint32_t>(r_plans.size());
        r_plans.push_back(std::move(entry));
        const std::uint32_t midx = static_cast<std::uint32_t>(r_masks.size());
        r_masks.push_back(r_plans[pid].init_mask);
        return {pid, midx};
    };

    SearchNodeMeta root_meta;
    root_meta.parent_id = -1;
    root_meta.op_id = -1;
    root_meta.g_depth = 0;
    root_meta.flags = 0U;

    int h_count0 = g_goals0;
    if (use_lm) {
        root_meta.lm_word_offset = lm_arena.allocate();
        root_meta.h_lm = lm_graph_.evaluate_root_h(ws0, lm_arena.ptr(root_meta.lm_word_offset));
        h_count0 = std::max(g_goals0, root_meta.h_lm);
    }

    auto [r_pid0, r_midx0] = add_r_plan(r_facts_buf);
    const std::int32_t r_val0 =
        opts.use_hff_partition ? static_cast<std::int32_t>(h_ff0)
                               : static_cast<std::int32_t>(r_facts_buf.size());
    const std::uint64_t pk0 =
        hash64_2(static_cast<std::uint64_t>(h_count0), static_cast<std::uint64_t>(r_val0));

    const std::uint16_t h_dtg0 = eval_full_h_dtg(cur_packed.data());

    BfwsNodeExtra root_extra;
    root_extra.r_plan_id = r_pid0;
    root_extra.r_mask_idx = r_midx0;
    root_extra.r_count = r_val0;
    root_extra.h_count = h_count0;
    root_extra.g_goals = g_goals0;
    root_extra.ancestor_h_count = h_count0;
    root_extra.ancestor_r_depth = 0U;
    root_extra.flags = 0U;
    root_extra.h_dtg = h_dtg0;
    root_extra.part_key = pk0;
    root_extra.ng_epoch = nogoods_ ? nogoods_->clause_epoch() : 0ULL;

    auto [root_id, root_ins] = visited_insert_if_absent(cur_packed.data(), root_meta);
    (void)root_ins;
    extras.push_back(root_extra);
    ++out_res.generated;

    int best_goals = g_goals0;
    int best_lm = use_lm ? root_meta.h_lm : g_goals0;
    const int root_lm = best_lm;

    // Novelty tables: 2 MiB for w=1; keep 16 MiB nov2 for <= 150k-op tasks at >= 2 GiB
    // (preserving L3-cache-hot 8 MiB on >150k-op tasks under 160-worker concurrency at 4 GiB)
    // and 16 MiB for all tasks at >= 6 GiB or unlimited memory.
    const bool max_bytes_allows_wide =
        (opts.max_bytes == 0ULL || opts.max_bytes >= (128ULL << 20));
    const bool use_wide_nov2 =
        (opts.use_v27_mem_nov && guard_.memory_limit_mb() >= 6144ULL) ||
        ((opts.use_v30_bfws || opts.use_v29_bfws) && max_bytes_allows_wide &&
         (guard_.memory_limit_mb() == 0ULL ||
          (guard_.memory_limit_mb() >= 2048ULL && task_.operators.size() <= 150000ULL)));
    const std::size_t nov2_words = use_wide_nov2 ? (kNov2Words << 1) : kNov2Words;
    std::vector<std::uint64_t> nov1(kNov1Words, 0ULL);
    std::vector<std::uint64_t> nov2;
    if (opts.max_width >= 2) {
        nov2.assign(nov2_words, 0ULL);
    }
    const std::size_t nov2_bits = nov2.size() * 64ULL;
    const std::uint64_t nov2_mask = (nov2_bits > 0ULL) ? (nov2_bits - 1ULL) : 0ULL;
    const std::size_t nov2_reset_thresh = (nov2_bits * 40ULL) / 100ULL;
    constexpr std::size_t kNov1ResetThresh = (kNov1Bits * 40ULL) / 100ULL;
    std::size_t nov1_bits_set = 0;
    std::size_t nov2_bits_set = 0;
    std::size_t nov2_resets = 0;
    const std::size_t nov_bytes =
        nov1.size() * sizeof(std::uint64_t) + nov2.size() * sizeof(std::uint64_t);

    std::size_t local_expanded = 0;
    std::size_t dead_ends = 0;
    std::size_t tx_zero_succ_pruned = 0;
    std::size_t tx_chains_collapsed = 0;
    std::uint32_t best_frontier_node = root_id;
    int best_frontier_g = g_goals0;
    int best_frontier_lm = best_lm;
    last_best_prefix_.clear();
    last_best_packed_.clear();

    struct BfwsDiagGuard {
        BfwsEngine& self;
        const StateArena& arena_ref;
        const PagedVector<SearchNodeMeta>& metas_ref;
        const std::vector<std::uint64_t>& nov2_ref;
        const std::size_t& nov2_resets_ref;
        const PagedVector<BfwsLazyEdge>& lazy_edges_ref;
        const std::size_t& lazy_recycled_ref;
        const std::size_t& exp_ref;
        const std::size_t& dead_ref;
        const std::size_t& tx_zero_ref;
        const std::size_t& tx_coll_ref;
        const int& best_g_ref;
        const int& best_lm_ref;
        const std::uint32_t& best_node_ref;
        std::uint32_t root_id_val;
        int words_per_state_val;
        bool use_lm_val;
        bool save_frontier;
        ~BfwsDiagGuard() noexcept {
            self.last_arena_states_ = arena_ref.size();
            self.last_nov2_words_ = nov2_ref.size();
            self.last_nov2_resets_ = nov2_resets_ref;
            self.last_peak_lazy_edges_ = lazy_edges_ref.size();
            self.last_lazy_edges_recycled_ = lazy_recycled_ref;
            self.last_expanded_ = exp_ref;
            self.last_dead_ends_ = dead_ref;
            self.last_tx_zero_succ_pruned_ = tx_zero_ref;
            self.last_tx_chains_collapsed_ = tx_coll_ref;
            self.last_best_goals_ = best_g_ref;
            self.last_best_lm_ = use_lm_val ? best_lm_ref : -1;
            if (save_frontier && best_node_ref != root_id_val &&
                best_node_ref < arena_ref.size()) {
                try {
                    std::vector<int> pref;
                    std::int32_t cur = static_cast<std::int32_t>(best_node_ref);
                    constexpr std::size_t kMaxSavedPrefix = 20000ULL;
                    bool ok = true;
                    while (cur >= 0) {
                        if (pref.size() >= kMaxSavedPrefix) {
                            ok = false;
                            break;
                        }
                        const SearchNodeMeta& m = metas_ref[static_cast<std::size_t>(cur)];
                        if (m.op_id >= 0) pref.push_back(m.op_id);
                        cur = m.parent_id;
                    }
                    if (ok && !pref.empty()) {
                        std::reverse(pref.begin(), pref.end());
                        self.last_best_prefix_ = std::move(pref);
                        const std::uint64_t* pk = arena_ref.get(best_node_ref);
                        self.last_best_packed_.assign(
                            pk, pk + static_cast<std::size_t>(words_per_state_val));
                    }
                } catch (...) {
                    self.last_best_prefix_.clear();
                    self.last_best_packed_.clear();
                }
            }
        }
    } diag_guard{*this, arena, metas, nov2, nov2_resets, lazy_edges, lazy_edges_recycled,
                 local_expanded, dead_ends, tx_zero_succ_pruned, tx_chains_collapsed,
                 best_goals, best_lm, best_frontier_node,
                 root_id, words_per_state, use_lm, opts.use_v28_plateau};

    auto set_nov1 = [&](std::uint64_t idx) noexcept -> bool {
        if (test_and_set_bit(nov1, idx)) {
            ++nov1_bits_set;
            return true;
        }
        return false;
    };
    auto set_nov2 = [&](std::uint64_t idx) noexcept -> bool {
        if (test_and_set_bit(nov2, idx)) {
            ++nov2_bits_set;
            return true;
        }
        return false;
    };
    auto maybe_reset_nov2 = [&]() noexcept {
        if (opts.use_v27_mem_nov && !opts.prune_above_width &&
            nov2_bits > 0ULL && nov2_bits_set > nov2_reset_thresh) {
            std::fill(nov2.begin(), nov2.end(), 0ULL);
            nov2_bits_set = 0;
            ++nov2_resets;
        }
    };

    // Mark initial state atoms & pairs in novelty tables (canonicalized when orbit_active)
    const std::uint64_t* root_nov_packed =
        orbit_active ? canon_arena.get(root_id) : cur_packed.data();
    if (num_vars_ > 0) {
        for (int v = 0; v < num_vars_; ++v) {
            if (split_transparent && eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) continue;
            const std::uint64_t a =
                static_cast<std::uint64_t>(var_atom_offset_[static_cast<std::size_t>(v)] +
                                           fdr_.read_var_packed(root_nov_packed, v));
            if (split_transparent && eff_atom_is_tx[static_cast<std::size_t>(a)] != 0U) continue;
            set_nov1(hash64_2(pk0, a) & kNov1Mask);
        }
        if (opts.max_width >= 2) {
            std::vector<std::uint64_t> w2_atoms;
            w2_atoms.reserve(w2_vars_.size());
            for (std::size_t i = 0; i < w2_vars_.size(); ++i) {
                const int v = w2_vars_[i];
                if (split_transparent && eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) {
                    continue;
                }
                const std::uint64_t a = static_cast<std::uint64_t>(
                    var_atom_offset_[static_cast<std::size_t>(v)] +
                    fdr_.read_var_packed(root_nov_packed, v));
                if (split_transparent && eff_atom_is_tx[static_cast<std::size_t>(a)] != 0U) {
                    continue;
                }
                w2_atoms.push_back(a);
            }
            for (std::size_t i = 0; i < w2_atoms.size(); ++i) {
                for (std::size_t j = i + 1; j < w2_atoms.size(); ++j) {
                    const std::uint64_t a = std::min(w2_atoms[i], w2_atoms[j]);
                    const std::uint64_t b = std::max(w2_atoms[i], w2_atoms[j]);
                    set_nov2(hash64_3(pk0, a, b) & nov2_mask);
                }
            }
        }
    } else {
        for (int w = 0; w * 64 < n_base; ++w) {
            std::uint64_t word = ws0.words[static_cast<std::size_t>(w)];
            while (word != 0ULL) {
                const int f = w * 64 + std::countr_zero(word);
                word &= (word - 1ULL);
                if (f >= n_base) break;
                if (split_transparent && eff_fact_is_tx[static_cast<std::size_t>(f)] != 0U) {
                    continue;
                }
                set_nov1(hash64_2(pk0, static_cast<std::uint64_t>(f)) & kNov1Mask);
            }
        }
    }

    // 3-queue deferred-width architecture:
    //  q_w1:   confirmed w=1 states (always expanded first; zero nov2 work during generation!)
    //  q_rest: non-w1 states; nov2 is checked lazily on pop (best (h_count, r_count) first!)
    //  q_w3:   non-novel states (used only when !opts.prune_above_width)
    PagedMinHeap<BfwsOpenEntry> q_w1;
    PagedMinHeap<BfwsOpenEntry> q_rest;
    PagedMinHeap<BfwsOpenEntry> q_w3;
    std::uint32_t seq = 0;
    q_w1.push(BfwsOpenEntry{0, 0U, h_count0, r_val0, 0U, seq++, root_id});

    // Stamped per-plan R-fact lookup (rebuilt only when loaded_r_pid changes)
    const int r_fact_slots = track_del_r ? (2 * n_base) : n_base;
    std::vector<int> fact_rbit_stamp(static_cast<std::size_t>(r_fact_slots), 0);
    std::vector<std::uint8_t> fact_rbit_idx(static_cast<std::size_t>(r_fact_slots), 0);
    int rbit_cur_stamp = 0;
    std::uint32_t loaded_r_pid = UINT32_MAX;

    auto ensure_r_lookup = [&](std::uint32_t pid) {
        if (pid == loaded_r_pid) return;
        loaded_r_pid = pid;
        if (rbit_cur_stamp >= std::numeric_limits<int>::max() - 2) {
            std::fill(fact_rbit_stamp.begin(), fact_rbit_stamp.end(), 0);
            rbit_cur_stamp = 1;
        } else {
            ++rbit_cur_stamp;
        }
        const auto& facts = r_plans[pid].facts;
        for (std::size_t i = 0; i < facts.size(); ++i) {
            const int f = facts[i];
            if (f >= 0 && f < r_fact_slots) {
                fact_rbit_stamp[static_cast<std::size_t>(f)] = rbit_cur_stamp;
                fact_rbit_idx[static_cast<std::size_t>(f)] = static_cast<std::uint8_t>(i);
            }
        }
    };

    WorkingState cur_ws(task_.num_facts);
    WorkingState next_ws(task_.num_facts);
    std::vector<std::uint64_t> scratch_lm(lm_words, 0ULL);
    std::vector<int> candidate_ops;
    candidate_ops.reserve(256);
    std::vector<int> scratch_fired;
    scratch_fired.reserve(16);

    std::vector<std::uint64_t> op_pref_r_tag(task_.operators.size(), 0ULL);
    std::vector<std::uint64_t> op_pref_lm_tag(task_.operators.size(), 0ULL);
    std::vector<std::uint64_t> op_pref_dummy_tag(task_.operators.size(), 0ULL);
    std::uint64_t expand_id = 0;

    std::vector<ChangedAtom> changed_atoms;
    changed_atoms.reserve(16);
    std::vector<ChangedAtom> canon_changed_atoms;
    canon_changed_atoms.reserve(32);
    std::vector<int> acyc_forced_ops;
    acyc_forced_ops.reserve(32);
    std::vector<int> child_changed_vars;
    child_changed_vars.reserve(16);
    std::vector<int> changed_base_buf;
    changed_base_buf.reserve(32);
    std::vector<std::uint64_t> var_seen_stamp(static_cast<std::size_t>(std::max(0, num_vars_)), 0ULL);
    std::uint64_t nov_op_stamp = 0;

    // 16-slot parent WorkingState ring cache for incremental DRed axiom evaluation on pop
    const bool use_dred = has_axioms && fast_axioms_.is_incremental_enabled() && num_vars_ > 0;
    constexpr int kWsCacheSlots = 16;
    std::array<std::int32_t, kWsCacheSlots> ws_cache_id;
    ws_cache_id.fill(-1);
    std::vector<WorkingState> ws_cache_ws;
    int ws_cache_next = 0;
    if (use_dred) {
        ws_cache_ws.reserve(kWsCacheSlots);
        for (int i = 0; i < kWsCacheSlots; ++i) {
            ws_cache_ws.emplace_back(task_.num_facts);
        }
    }
    std::vector<std::uint64_t> w2_child_atoms(w2_vars_.size(), 0ULL);
    std::vector<int> nov_base_facts_buf;
    nov_base_facts_buf.reserve(64);

    std::vector<int> cur_pref_r = pref_r_buf;
    std::vector<int> cur_pref_lm;

    // Per-expansion exact nov1 partition-seed cache: when multiple children of the same parent
    // enter the same new partition key child_pk != parent_pk (e.g. 10,000+ applicable ops on
    // high-branching tasks), scan all vars up to 1024 ONCE for the first child c_1, then check
    // only changed_atoms + remaining unseeded c_1-changed parent vars on subsequent children.
    // Bit-for-bit identical to scanning all vars for every child, and up to 250x faster!
    struct SeededPkEntry {
        std::uint64_t pk = 0;
        std::vector<int> pending_parent_vars;
    };
    constexpr std::size_t kMaxSeededPks = 16;
    std::vector<SeededPkEntry> seeded_pks;
    seeded_pks.reserve(kMaxSeededPks);

    std::vector<ChangedAtom> split_full_changed_atoms;
    split_full_changed_atoms.reserve(32);
    std::vector<int> split_anc_ops;
    split_anc_ops.reserve(static_cast<std::size_t>(max_split_anc_hops));
    std::vector<std::uint64_t> split_seen_stamp(
        split_transparent ? static_cast<std::size_t>(std::max(0, num_vars_)) : 0ULL, 0ULL);
    std::uint64_t split_op_stamp = 0;

    // v0.30 per-schema fanout-fair tie-breaking & pure-tx collapse reusable scratch buffers
    const bool use_schema_fair = opts.use_v30_bfws && num_op_schemas_ > 1;
    std::vector<std::uint64_t> schema_w1_stamp(
        use_schema_fair ? static_cast<std::size_t>(num_op_schemas_) : 0ULL, 0ULL);
    std::vector<std::uint32_t> schema_w1_count(
        use_schema_fair ? static_cast<std::size_t>(num_op_schemas_) : 0ULL, 0U);

    const bool use_tx_collapse =
        use_struct_tx && struct_pure_phase_count_ > 0 && num_vars_ > 0 && fast_goal_path &&
        !task_.has_extra_conds();
    const bool use_tx_impure_zero_succ =
        opts.use_v30_bfws && use_struct_tx && num_vars_ > 0 && fast_goal_path &&
        !has_axioms && !task_.has_extra_conds() && !has_neg_pre_;
    const bool tx_needs_ws = has_neg_pre_;
    const bool tx_alloc_ws =
        use_tx_collapse && (tx_needs_ws || use_lm || task_.has_conditional_effects());
    WorkingState tx_ws(tx_alloc_ws ? task_.num_facts : 0);
    std::vector<int> tx_probe_ops;
    std::vector<int> tx_chain_ops;
    std::vector<int> tx_fired_buf;
    std::vector<std::uint64_t> tx_tmp_packed;
    std::vector<std::uint64_t> tx_step_packed_buf;
    if (use_tx_collapse || use_tx_impure_zero_succ) {
        tx_probe_ops.reserve(64);
    }
    if (use_tx_collapse) {
        tx_chain_ops.reserve(10);
        tx_fired_buf.reserve(16);
        tx_tmp_packed.assign(static_cast<std::size_t>(words_per_state), 0ULL);
        tx_step_packed_buf.reserve(static_cast<std::size_t>(words_per_state) * 8ULL);
    }

    // Fast generation-time w=1 test ONLY (O(|changed_vars|), ~30 ns! Uses canonical state when orbit_active)
    auto test_w1_gen = [&](std::uint64_t parent_pk,
                           std::uint64_t child_pk,
                           const std::uint64_t* p_nov_packed,
                           const std::uint64_t* c_nov_packed,
                           const GroundOperator& op,
                           const std::vector<int>& fired_ces,
                           const std::vector<ChangedAtom>* override_chg = nullptr,
                           const std::vector<int>* cur_diff_vars = nullptr) -> bool {
        bool is_w1 = false;
        if (num_vars_ > 0) {
            const std::vector<ChangedAtom>* active_chg =
                override_chg ? override_chg : &changed_atoms;
            if (orbit_active) {
                canon_changed_atoms.clear();
                ++nov_op_stamp;
                opts.orbit_sym->for_each_diff_var(
                    p_nov_packed, c_nov_packed, [&](int v, int nv) noexcept {
                        if (split_transparent &&
                            eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) {
                            return;
                        }
                        var_seen_stamp[static_cast<std::size_t>(v)] = nov_op_stamp;
                        const std::uint64_t a = static_cast<std::uint64_t>(
                            var_atom_offset_[static_cast<std::size_t>(v)] + nv);
                        if (split_transparent &&
                            eff_atom_is_tx[static_cast<std::size_t>(a)] != 0U) {
                            return;
                        }
                        canon_changed_atoms.push_back(ChangedAtom{v, a});
                    });
                active_chg = &canon_changed_atoms;
            }
            if (child_pk == parent_pk) {
                for (const auto& ca : *active_chg) {
                    if (split_transparent &&
                        eff_atom_is_tx[static_cast<std::size_t>(ca.atom)] != 0U) {
                        continue;
                    }
                    if (set_nov1(hash64_2(child_pk, ca.atom) & kNov1Mask)) {
                        is_w1 = true;
                    }
                }
            } else {
                const int scan_lim = std::min(num_vars_, 1024);
                SeededPkEntry* found = nullptr;
                if (!orbit_active || !override_chg) {
                    for (auto& se : seeded_pks) {
                        if (se.pk == child_pk) {
                            found = &se;
                            break;
                        }
                    }
                }
                if (found != nullptr) {
                    for (const auto& ca : *active_chg) {
                        if (split_transparent &&
                            eff_atom_is_tx[static_cast<std::size_t>(ca.atom)] != 0U) {
                            continue;
                        }
                        if (set_nov1(hash64_2(child_pk, ca.atom) & kNov1Mask)) {
                            is_w1 = true;
                        }
                    }
                    auto& pv = found->pending_parent_vars;
                    std::size_t i = 0;
                    while (i < pv.size()) {
                        const int v = pv[i];
                        if (split_transparent &&
                            eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) {
                            pv[i] = pv.back();
                            pv.pop_back();
                            continue;
                        }
                        if (var_seen_stamp[static_cast<std::size_t>(v)] == nov_op_stamp) {
                            // v is in this child's changed_atoms (already checked above); keep in pv
                            ++i;
                            continue;
                        }
                        const std::uint64_t a =
                            static_cast<std::uint64_t>(var_atom_offset_[static_cast<std::size_t>(v)] +
                                                       fdr_.read_var_packed(c_nov_packed, v));
                        if (!split_transparent ||
                            eff_atom_is_tx[static_cast<std::size_t>(a)] == 0U) {
                            if (set_nov1(hash64_2(child_pk, a) & kNov1Mask)) {
                                is_w1 = true;
                            }
                        }
                        // Parent value for v is now recorded in nov1 under child_pk: pop!
                        pv[i] = pv.back();
                        pv.pop_back();
                    }
                } else {
                    // Partition changed for the first time in this expansion: scan all vars up to 1024
                    for (int v = 0; v < scan_lim; ++v) {
                        if (split_transparent &&
                            eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) {
                            continue;
                        }
                        const std::uint64_t a =
                            static_cast<std::uint64_t>(var_atom_offset_[static_cast<std::size_t>(v)] +
                                                       fdr_.read_var_packed(c_nov_packed, v));
                        if (split_transparent &&
                            eff_atom_is_tx[static_cast<std::size_t>(a)] != 0U) {
                            continue;
                        }
                        if (set_nov1(hash64_2(child_pk, a) & kNov1Mask)) {
                            is_w1 = true;
                        }
                    }
                    if (scan_lim < num_vars_) {
                        for (const auto& ca : *active_chg) {
                            if (split_transparent &&
                                eff_atom_is_tx[static_cast<std::size_t>(ca.atom)] != 0U) {
                                continue;
                            }
                            if (ca.var >= scan_lim &&
                                set_nov1(hash64_2(child_pk, ca.atom) & kNov1Mask)) {
                                is_w1 = true;
                            }
                        }
                    }
                    if ((!orbit_active || !override_chg) && seeded_pks.size() < kMaxSeededPks) {
                        SeededPkEntry ne;
                        ne.pk = child_pk;
                        if (cur_diff_vars != nullptr) {
                            ne.pending_parent_vars.reserve(cur_diff_vars->size());
                            for (int v : *cur_diff_vars) {
                                if (v < scan_lim &&
                                    (!split_transparent ||
                                     eff_var_is_tx[static_cast<std::size_t>(v)] == 0U)) {
                                    ne.pending_parent_vars.push_back(v);
                                }
                            }
                        } else {
                            ne.pending_parent_vars.reserve(active_chg->size());
                            for (const auto& ca : *active_chg) {
                                if (ca.var < scan_lim &&
                                    (!split_transparent ||
                                     eff_var_is_tx[static_cast<std::size_t>(ca.var)] == 0U)) {
                                    ne.pending_parent_vars.push_back(ca.var);
                                }
                            }
                        }
                        seeded_pks.push_back(std::move(ne));
                    }
                }
            }
            return is_w1;
        }
        for (int f : op.add_effects) {
            if (f >= 0 && f < n_base &&
                (!split_transparent || eff_fact_is_tx[static_cast<std::size_t>(f)] == 0U) &&
                set_nov1(hash64_2(child_pk, static_cast<std::uint64_t>(f)) & kNov1Mask)) {
                is_w1 = true;
            }
        }
        for (int ci : fired_ces) {
            for (int f : op.cond_effects[static_cast<std::size_t>(ci)].adds) {
                if (f >= 0 && f < n_base &&
                    (!split_transparent || eff_fact_is_tx[static_cast<std::size_t>(f)] == 0U) &&
                    set_nov1(hash64_2(child_pk, static_cast<std::uint64_t>(f)) & kNov1Mask)) {
                    is_w1 = true;
                }
            }
        }
        return is_w1;
    };

    // Read-only w=1 test for same-partition pure-transfer early skip (zero nov1 mutation!).
    auto peek_w1_same_pk = [&](std::uint64_t pk,
                               const std::vector<ChangedAtom>& chg) noexcept -> bool {
        for (const auto& ca : chg) {
            if (split_transparent &&
                eff_atom_is_tx[static_cast<std::size_t>(ca.atom)] != 0U) {
                continue;
            }
            const std::uint64_t idx = hash64_2(pk, ca.atom) & kNov1Mask;
            const std::size_t word = static_cast<std::size_t>(idx >> 6);
            const std::uint64_t mask = 1ULL << (idx & 63ULL);
            if ((nov1[word] & mask) == 0ULL) return true;
        }
        return false;
    };

    // Lazy pop-time w=2 test & recording (runs ONCE per popped state instead of B times per expansion!)
    auto test_and_mark_w2_pop = [&](std::int32_t par,
                                    int op_id_arg,
                                    std::uint64_t pk,
                                    const std::uint64_t* n_packed,
                                    const std::uint64_t* n_nov_packed,
                                    const WorkingState& n_ws,
                                    bool also_check_w1) -> std::uint8_t {
        if (split_transparent &&
            ((num_vars_ > 0) ? is_split_locked_packed(n_packed) : is_split_locked_ws(n_ws))) {
            return 1;
        }
        std::uint8_t w = 3;
        if (num_vars_ > 0) {
            changed_atoms.clear();
            if (par >= 0) {
                std::int32_t eff_par = par;
                split_anc_ops.clear();
                if (op_id_arg >= 0) split_anc_ops.push_back(op_id_arg);
                if (split_transparent) {
                    int hops = 0;
                    while (eff_par >= 0 && hops < max_split_anc_hops &&
                           is_split_locked_packed(arena.get(static_cast<std::uint32_t>(eff_par)))) {
                        const auto& pm = metas[static_cast<std::size_t>(eff_par)];
                        if (pm.op_id >= 0) split_anc_ops.push_back(pm.op_id);
                        eff_par = pm.parent_id;
                        ++hops;
                    }
                    if (eff_par < 0) eff_par = par;
                }
                if (orbit_active) {
                    const std::uint64_t* p_nov_packed =
                        canon_arena.get(static_cast<std::uint32_t>(eff_par));
                    opts.orbit_sym->for_each_diff_var(
                        p_nov_packed, n_nov_packed, [&](int v, int nv) noexcept {
                            if (split_transparent &&
                                eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) {
                                return;
                            }
                            const std::uint64_t a = static_cast<std::uint64_t>(
                                var_atom_offset_[static_cast<std::size_t>(v)] + nv);
                            if (split_transparent &&
                                eff_atom_is_tx[static_cast<std::size_t>(a)] != 0U) {
                                return;
                            }
                            changed_atoms.push_back(ChangedAtom{v, a});
                        });
                } else {
                    const std::uint64_t* p_packed = arena.get(static_cast<std::uint32_t>(eff_par));
                    ++nov_op_stamp;
                    auto check_v = [&](int f) {
                        if (f < 0 || f >= n_base) return;
                        const int v = fdr_.fact_to_var(f);
                        if (split_transparent &&
                            eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) {
                            return;
                        }
                        if (var_seen_stamp[static_cast<std::size_t>(v)] == nov_op_stamp) return;
                        var_seen_stamp[static_cast<std::size_t>(v)] = nov_op_stamp;
                        const int ov = fdr_.read_var_packed(p_packed, v);
                        const int nv = fdr_.read_var_packed(n_packed, v);
                        if (nv != ov) {
                            const std::uint64_t a =
                                static_cast<std::uint64_t>(var_atom_offset_[static_cast<std::size_t>(v)] + nv);
                            if (split_transparent &&
                                eff_atom_is_tx[static_cast<std::size_t>(a)] != 0U) {
                                return;
                            }
                            changed_atoms.push_back(ChangedAtom{v, a});
                        }
                    };
                    for (int oid : split_anc_ops) {
                        const auto& op = task_.operators[static_cast<std::size_t>(oid)];
                        for (int f : op.add_effects) check_v(f);
                        for (int f : op.del_effects) check_v(f);
                        for (const auto& ce : op.cond_effects) {
                            for (int f : ce.adds) check_v(f);
                            for (int f : ce.dels) check_v(f);
                        }
                    }
                }
            }
            if (also_check_w1) {
                for (const auto& ca : changed_atoms) {
                    if (split_transparent &&
                        eff_atom_is_tx[static_cast<std::size_t>(ca.atom)] != 0U) {
                        continue;
                    }
                    if (set_nov1(hash64_2(pk, ca.atom) & kNov1Mask)) w = 1;
                }
            }
            if (opts.max_width >= 2 && !changed_atoms.empty()) {
                for (std::size_t i = 0; i < w2_vars_.size(); ++i) {
                    const int v = w2_vars_[i];
                    w2_child_atoms[i] = static_cast<std::uint64_t>(
                        var_atom_offset_[static_cast<std::size_t>(v)] +
                        fdr_.read_var_packed(n_nov_packed, v));
                }
                for (std::size_t ci = 0; ci < changed_atoms.size(); ++ci) {
                    const auto& ca = changed_atoms[ci];
                    for (std::size_t i = 0; i < w2_vars_.size(); ++i) {
                        if (w2_vars_[i] == ca.var) continue;
                        if (split_transparent &&
                            (eff_var_is_tx[static_cast<std::size_t>(w2_vars_[i])] != 0U ||
                             eff_atom_is_tx[static_cast<std::size_t>(w2_child_atoms[i])] != 0U)) {
                            continue;
                        }
                        const std::uint64_t a = std::min(ca.atom, w2_child_atoms[i]);
                        const std::uint64_t b = std::max(ca.atom, w2_child_atoms[i]);
                        if (set_nov2(hash64_3(pk, a, b) & nov2_mask)) {
                            if (w > 2) w = 2;
                        }
                    }
                    for (std::size_t cj = ci + 1; cj < changed_atoms.size(); ++cj) {
                        const std::uint64_t a = std::min(ca.atom, changed_atoms[cj].atom);
                        const std::uint64_t b = std::max(ca.atom, changed_atoms[cj].atom);
                        if (set_nov2(hash64_3(pk, a, b) & nov2_mask)) {
                            if (w > 2) w = 2;
                        }
                    }
                }
                maybe_reset_nov2();
            }
            return w;
        }
        // Zero-FDR fallback
        nov_base_facts_buf.clear();
        if (par >= 0 && op_id_arg >= 0) {
            const auto& op = task_.operators[static_cast<std::size_t>(op_id_arg)];
            for (int f : op.add_effects) {
                if (f >= 0 && f < n_base && n_ws.test(f) &&
                    (!split_transparent || eff_fact_is_tx[static_cast<std::size_t>(f)] == 0U)) {
                    nov_base_facts_buf.push_back(f);
                }
            }
        }
        if (also_check_w1) {
            for (int f : nov_base_facts_buf) {
                if (set_nov1(hash64_2(pk, static_cast<std::uint64_t>(f)) & kNov1Mask)) w = 1;
            }
        }
        if (opts.max_width >= 2 && !nov_base_facts_buf.empty()) {
            int sampled = 0;
            for (int wd = 0; wd * 64 < n_base && sampled < 64; ++wd) {
                std::uint64_t word = n_ws.words[static_cast<std::size_t>(wd)];
                while (word != 0ULL && sampled < 64) {
                    const int other = wd * 64 + std::countr_zero(word);
                    word &= (word - 1ULL);
                    if (other >= n_base) break;
                    if (split_transparent &&
                        eff_fact_is_tx[static_cast<std::size_t>(other)] != 0U) {
                        continue;
                    }
                    ++sampled;
                    for (int f : nov_base_facts_buf) {
                        if (f == other) continue;
                        const std::uint64_t a = static_cast<std::uint64_t>(std::min(f, other));
                        const std::uint64_t b = static_cast<std::uint64_t>(std::max(f, other));
                        if (set_nov2(hash64_3(pk, a, b) & nov2_mask)) {
                            if (w > 2) w = 2;
                        }
                    }
                }
            }
            maybe_reset_nov2();
        }
        return w;
    };

    std::size_t r_recomputes = 1;
    std::size_t last_r_recompute_exp = 0;
    std::size_t utrap_empty_calls = 0;
    std::size_t utrap_empty_learned = 0;
    std::size_t ng_empty_calls = 0;
    double ng_learn_sec = 0.0;
    std::size_t mem_check_counter = 0;
    const int r_stride =
        track_r_cost ? std::clamp(g_goals0 / 64, 2, 4) : 1;
    const double phase_start_sec = guard_.elapsed_sec();
    double last_progress_sec = phase_start_sec;
    double last_goal_progress_sec = last_progress_sec;
    std::size_t last_goal_progress_exp = 0;
    int best_hff = r_val0;
    double last_hff_progress_sec = phase_start_sec;
    std::size_t last_best_exp = 0;
    bool timed_or_stalled_out = false;

    auto effective_deadline = [&](double now_sec) noexcept -> double {
        const bool goal_exp_floor =
            best_goals < g_goals0 && (local_expanded - last_goal_progress_exp) < 2000ULL &&
            (opts.use_v30_bfws ||
             (opts.use_v28_plateau && opts.max_width == 1 && opts.prune_above_width));
        if (!opts.use_v22_bfws) {
            if (opts.extend_deadline_sec > opts.deadline_sec &&
                best_goals < g_goals0 &&
                now_sec < opts.extend_deadline_sec &&
                ((now_sec - last_goal_progress_sec) <= opts.progress_grace_sec ||
                 goal_exp_floor)) {
                return opts.extend_deadline_sec;
            }
            return opts.deadline_sec;
        }

        double eff_deadline = opts.deadline_sec;
        if (opts.use_v29_bfws && opts.max_width == 1 && opts.prune_above_width &&
            g_goals0 >= 100 && local_expanded < 15000ULL &&
            opts.extend_deadline_sec > eff_deadline) {
            const double rem_from_start =
                (guard_.time_limit_sec() > 0.0)
                    ? std::max(0.0, guard_.time_limit_sec() - phase_start_sec)
                    : 60.0;
            const double many_goal_cap =
                std::min(opts.extend_deadline_sec,
                         phase_start_sec + std::min(1.8, rem_from_start * 0.03));
            eff_deadline = std::max(eff_deadline, many_goal_cap);
        }
        const bool strong_goal_prog =
            (g_goals0 > 0 && best_goals < g_goals0 && best_goals <= g_goals0 / 2);
        const bool strong_lm_prog =
            (use_lm && root_lm > 0 && best_lm < root_lm && best_lm <= root_lm / 2);
        double eff_grace =
            (strong_goal_prog || strong_lm_prog)
                ? std::max(opts.progress_grace_sec, 1.5)
                : opts.progress_grace_sec;
        if (opts.use_v25_bfws && best_goals <= 1 && g_goals0 >= 2) {
            eff_grace = std::max(eff_grace, 2.0);
        }

        const bool goal_progress =
            (best_goals < g_goals0 &&
             ((now_sec - last_goal_progress_sec) <= eff_grace || goal_exp_floor));
        const bool lm_progress =
            (use_lm && best_lm < root_lm && (now_sec - last_progress_sec) <= eff_grace);
        const bool hff_progress =
            (opts.use_v26_heur && opts.use_hff_partition && best_hff < r_val0 &&
             (now_sec - last_hff_progress_sec) <= eff_grace);
        const double v26_ext_grace = std::max(eff_grace, 1.5);
        const bool v26_recent_prog = (now_sec - last_progress_sec) <= v26_ext_grace;
        const bool v26_ext_progress =
            opts.use_v26_budget && v26_recent_prog &&
            ((use_lm && opts.paused_lm > 0 && best_lm >= 0 && best_lm < opts.paused_lm) ||
             (opts.paused_goals > 0 && best_goals < opts.paused_goals) ||
             (best_goals <= 1 && (g_goals0 >= 2 || (use_lm && best_lm < root_lm))));

        if (opts.extend_deadline_sec > eff_deadline &&
            now_sec < opts.extend_deadline_sec &&
            (goal_progress || lm_progress || hff_progress || v26_ext_progress)) {
            eff_deadline = opts.extend_deadline_sec;
        }

        if (opts.win_deadline_sec > eff_deadline && now_sec < opts.win_deadline_sec) {
            const bool beating_paused_goals =
                (opts.paused_goals > 0 &&
                 (best_goals < opts.paused_goals ||
                  (opts.use_v29_bfws && g_goals0 >= 2 && best_goals == 1 &&
                   best_goals <= opts.paused_goals &&
                   (!opts.prune_above_width || dead_ends > 0ULL ||
                    (use_lm && best_lm < opts.paused_lm)))));
            const bool beating_paused_lm =
                use_lm && opts.paused_lm > 0 && best_lm >= 0 &&
                static_cast<std::int64_t>(best_lm) * 4 <=
                    static_cast<std::int64_t>(opts.paused_lm) * 3;
            const bool beating_paused = beating_paused_goals || beating_paused_lm;
            const double win_grace =
                opts.use_v24_portfolio
                    ? std::max(eff_grace, 3.5)
                    : std::max(eff_grace, 2.0);
            const bool recent_progress =
                (best_goals < g_goals0 &&
                 ((now_sec - last_goal_progress_sec) <= win_grace ||
                  (opts.use_v30_bfws && goal_exp_floor))) ||
                (use_lm && best_lm < root_lm && (now_sec - last_progress_sec) <= win_grace);
            if (beating_paused && recent_progress) {
                eff_deadline = opts.win_deadline_sec;
            }
        }
        return eff_deadline;
    };

    // Single-goal / stagnant-r_evals adaptive sampled RPG dead-end probing (use_v24_portfolio)
    const bool allow_sampled_de_probe =
        track_probe_r_cost && last_r_eval_sec < 0.0005;
    std::size_t de_probe_stride = 16ULL;
    std::size_t de_probe_pops = 0ULL;
    std::size_t de_probe_win_attempts = 0ULL;
    std::size_t de_probe_win_hits = 0ULL;
    bool de_probe_disabled = false;
    // Near-goal plateau dead-end probing (v0.29): probes dead-end g<=2 pockets on >=10-goal tasks.
    std::size_t ng_de_probe_stride = 16ULL;
    std::size_t ng_de_probe_pops = 0ULL;
    std::size_t ng_de_probe_win_attempts = 0ULL;
    std::size_t ng_de_probe_win_hits = 0ULL;
    double ng_de_probe_time_sec = 0.0;

    std::vector<std::uint64_t> chain_lm(lm_words, 0ULL);
    auto collect_changed_vars_fn = [&](const GroundOperator& op_ref) {
        changed_atoms.clear();
        child_changed_vars.clear();
        if (num_vars_ <= 0) return;
        ++nov_op_stamp;
        auto check_var = [&](int f) {
            if (f < 0 || f >= n_base) return;
            const int v = fdr_.fact_to_var(f);
            if (var_seen_stamp[static_cast<std::size_t>(v)] == nov_op_stamp) return;
            var_seen_stamp[static_cast<std::size_t>(v)] = nov_op_stamp;
            const int old_val = fdr_.read_var_packed(cur_packed.data(), v);
            const int new_val = fdr_.read_var_packed(next_packed.data(), v);
            if (new_val != old_val) {
                const std::uint64_t atom =
                    static_cast<std::uint64_t>(var_atom_offset_[static_cast<std::size_t>(v)] + new_val);
                changed_atoms.push_back(ChangedAtom{v, atom});
                child_changed_vars.push_back(v);
            }
        };
        for (int f : op_ref.add_effects) check_var(f);
        for (int f : op_ref.del_effects) check_var(f);
        for (int ci : scratch_fired) {
            const auto& ce = op_ref.cond_effects[static_cast<std::size_t>(ci)];
            for (int f : ce.adds) check_var(f);
            for (int f : ce.dels) check_var(f);
        }
    };

    auto update_next_ws_fn = [&](const GroundOperator& op_ref, bool& changed_collected) {
        if (num_vars_ > 0 && (!has_axioms || use_dred)) {
            if (!changed_collected) {
                collect_changed_vars_fn(op_ref);
                changed_collected = true;
            }
            std::memcpy(next_ws.words.data(),
                        cur_ws.words.data(),
                        cur_ws.words.size() * sizeof(std::uint64_t));
            changed_base_buf.clear();
            for (int v : child_changed_vars) {
                const int ov = fdr_.read_var_packed(cur_packed.data(), v);
                const int nv = fdr_.read_var_packed(next_packed.data(), v);
                const int fo = fdr_.var_fact(v, ov);
                const int fn = fdr_.var_fact(v, nv);
                if (fo >= 0) {
                    next_ws.clear(fo);
                    changed_base_buf.push_back(fo);
                }
                if (fn >= 0) {
                    next_ws.set(fn);
                    changed_base_buf.push_back(fn);
                }
            }
            if (has_axioms) {
                guard_.check_periodic(true);
                fast_axioms_.evaluate_incremental(cur_ws, next_ws, changed_base_buf);
            }
        } else {
            fdr_.unpack(next_packed.data(), next_ws);
            if (has_axioms) {
                guard_.check_periodic(true);
                fast_axioms_.evaluate(next_ws);
            }
        }
    };

    const std::size_t bfws_vsize_pct =
        opts.use_v29_bfws ? 86ULL
                          : (opts.use_v28_plateau ? 82ULL
                                                  : (opts.use_v27_mem_nov ? 92ULL : 78ULL));
    const std::size_t arena_chunk_bytes =
        arena.states_per_chunk() * static_cast<std::size_t>(words_per_state) *
        sizeof(std::uint64_t);
    auto compute_cur_bytes = [&]() noexcept -> std::size_t {
        return arena.bytes_used() + (orbit_active ? canon_arena.bytes_used() : 0ULL) +
               visited.bytes_used() + metas.bytes_used() +
               extras.bytes_used() + lm_arena.bytes_used() + r_masks.bytes_used() +
               lazy_edges.bytes_used() +
               free_lazy_edges.capacity() * sizeof(std::uint32_t) +
               lazy_seen_bloom.size() * sizeof(std::uint64_t) +
               q_w1.bytes_used() + q_rest.bytes_used() + q_w3.bytes_used() + nov_bytes;
    };
    double last_bfws_proc_mem_sec = -1.0;
    auto check_bfws_mem_limit = [&](std::size_t proc_headroom_bytes = 0ULL) noexcept -> bool {
        const std::size_t cur_bytes = compute_cur_bytes();
        if (!lazy_mode_active && (pre_insert_w1 || use_lazy_q_w2) && cur_bytes >= lazy_thresh) {
            lazy_mode_active = true;
        }
        if (cur_bytes >= max_bytes) {
            return true;
        }
        if (guard_.memory_limit_mb() > 0) {
            const double now_mem = guard_.elapsed_sec();
            const bool need_proc_read =
                (proc_headroom_bytes > 0ULL) || (last_bfws_proc_mem_sec < 0.0) ||
                ((now_mem - last_bfws_proc_mem_sec) >= 0.025);
            if (need_proc_read) {
                last_bfws_proc_mem_sec = now_mem;
                const bool proc_mem_hit =
                    (opts.use_v28_plateau || opts.use_v27_mem_nov || opts.use_v30_bfws)
                        ? (guard_.current_rss_bytes() + proc_headroom_bytes >=
                               (mem_limit_bytes * 78ULL) / 100ULL ||
                           guard_.current_vsize_bytes() + proc_headroom_bytes >=
                               (mem_limit_bytes * bfws_vsize_pct) / 100ULL)
                        : (guard_.current_vsize_bytes() + proc_headroom_bytes >=
                           (mem_limit_bytes * 78ULL) / 100ULL);
                if (proc_mem_hit) {
                    return true;
                }
            }
        }
        return false;
    };

    while (!q_w1.empty() || !q_rest.empty() || !q_w3.empty()) {
        ++mem_check_counter;
        if ((mem_check_counter & 15ULL) == 0ULL) {
            const double now_pop = guard_.elapsed_sec();
            if (now_pop >= effective_deadline(now_pop)) {
                timed_or_stalled_out = true;
                break;
            }
            if (opts.stall_sec > 0.0 && local_expanded >= 512 &&
                now_pop - last_progress_sec >= opts.stall_sec) {
                timed_or_stalled_out = true;
                break;
            }
        }
        if (opts.max_expansions > 0 && local_expanded >= opts.max_expansions) {
            const std::size_t dyn_max_exp =
                (opts.use_v29_bfws && opts.max_width == 1 && opts.prune_above_width &&
                 opts.max_expansions == 100000ULL &&
                 g_goals0 > 0 && best_goals * 2 <= g_goals0 &&
                 opts.extend_deadline_sec > 0.0 && guard_.elapsed_sec() < opts.extend_deadline_sec)
                    ? 250000ULL
                    : opts.max_expansions;
            if (local_expanded >= dyn_max_exp) {
                timed_or_stalled_out = true;
                break;
            }
        }
        if ((mem_check_counter & 63ULL) == 0ULL) {
            if (opts.use_v30_bfws && check_bfws_mem_limit()) {
                timed_or_stalled_out = true;
                break;
            }
            guard_.check_periodic();
            maybe_reset_nov2();
            if (opts.use_v27_mem_nov && !opts.prune_above_width &&
                nov1_bits_set > kNov1ResetThresh) {
                std::fill(nov1.begin(), nov1.end(), 0ULL);
                nov1_bits_set = 0;
            }
            if (lazy_seen_bits_set > ((kLazyBloomWords * 64ULL) * 40ULL) / 100ULL &&
                !lazy_seen_bloom.empty()) {
                std::fill(lazy_seen_bloom.begin(), lazy_seen_bloom.end(), 0ULL);
                lazy_seen_bits_set = 0;
            }
            if (!opts.use_v30_bfws && check_bfws_mem_limit()) {
                timed_or_stalled_out = true;
                break;
            }
        }

        int from_q = 0;
        BfwsOpenEntry entry;
        if (!q_w1.empty()) {
            from_q = 1;
            entry = q_w1.top();
            q_w1.pop();
        } else if (!q_rest.empty()) {
            from_q = 2;
            entry = q_rest.top();
            q_rest.pop();
        } else {
            from_q = 3;
            entry = q_w3.top();
            q_w3.pop();
        }

        const bool is_lazy_edge = (entry.node_id & kBfwsLazyEdgeBit) != 0U;
        std::uint32_t u = 0;
        std::int32_t cur_par_id = -1;
        int cur_op_id = -1;
        bool cur_is_root = false;
        bool ws_unpacked = false;
        bool lm_eval_done = false;
        int eval_h_lm_u = 0;
        std::uint32_t eval_par_lm_off = 0;
        const std::uint64_t* eval_par_lm_ptr = nullptr;

        auto ensure_unpacked = [&]() {
            if (ws_unpacked) return;
            ws_unpacked = true;
            if (cur_is_root && has_axioms) {
                std::memcpy(cur_ws.words.data(),
                            ws0.words.data(),
                            ws0.words.size() * sizeof(std::uint64_t));
            } else if (use_dred && cur_par_id >= 0 && cur_op_id >= 0) {
                const std::int32_t par = cur_par_id;
                int hit_slot = -1;
                for (int cs = 0; cs < kWsCacheSlots; ++cs) {
                    if (ws_cache_id[static_cast<std::size_t>(cs)] == par) {
                        hit_slot = cs;
                        break;
                    }
                }
                if (hit_slot >= 0) {
                    const WorkingState& pws = ws_cache_ws[static_cast<std::size_t>(hit_slot)];
                    const std::uint64_t* p_packed = arena.get(static_cast<std::uint32_t>(par));
                    std::memcpy(cur_ws.words.data(),
                                pws.words.data(),
                                pws.words.size() * sizeof(std::uint64_t));
                    changed_base_buf.clear();
                    ++nov_op_stamp;
                    const auto& pop_op = task_.operators[static_cast<std::size_t>(cur_op_id)];
                    auto apply_pop_var = [&](int f) {
                        if (f < 0 || f >= n_base) return;
                        const int v = fdr_.fact_to_var(f);
                        if (var_seen_stamp[static_cast<std::size_t>(v)] == nov_op_stamp) return;
                        var_seen_stamp[static_cast<std::size_t>(v)] = nov_op_stamp;
                        const int ov = fdr_.read_var_packed(p_packed, v);
                        const int nv = fdr_.read_var_packed(cur_packed.data(), v);
                        if (nv != ov) {
                            const int fo = fdr_.var_fact(v, ov);
                            const int fn = fdr_.var_fact(v, nv);
                            if (fo >= 0) {
                                cur_ws.clear(fo);
                                changed_base_buf.push_back(fo);
                            }
                            if (fn >= 0) {
                                cur_ws.set(fn);
                                changed_base_buf.push_back(fn);
                            }
                        }
                    };
                    for (int f : pop_op.add_effects) apply_pop_var(f);
                    for (int f : pop_op.del_effects) apply_pop_var(f);
                    for (const auto& ce : pop_op.cond_effects) {
                        for (int f : ce.adds) apply_pop_var(f);
                        for (int f : ce.dels) apply_pop_var(f);
                    }
                    guard_.check_periodic(true);
                    fast_axioms_.evaluate_incremental(pws, cur_ws, changed_base_buf);
                } else {
                    fdr_.unpack(cur_packed.data(), cur_ws);
                    guard_.check_periodic(true);
                    fast_axioms_.evaluate(cur_ws);
                }
            } else {
                fdr_.unpack(cur_packed.data(), cur_ws);
                if (has_axioms) {
                    guard_.check_periodic(true);
                    fast_axioms_.evaluate(cur_ws);
                }
            }
        };

        if (is_lazy_edge) {
            const std::uint32_t eid = entry.node_id & kBfwsLazyEdgeMask;
            const BfwsLazyEdge edge = lazy_edges[eid];
            lazy_edges[eid].op_id = -1;
            free_lazy_edges.push_back(eid);
            if (edge.op_id < 0) continue;

            const std::uint32_t par_u = edge.parent_id;
            const int edge_op_id = edge.op_id;
            cur_par_id = static_cast<std::int32_t>(par_u);
            cur_op_id = edge_op_id;
            cur_is_root = false;

            const auto& edge_op = task_.operators[static_cast<std::size_t>(edge_op_id)];
            const std::uint64_t* par_packed_ptr = arena.get(par_u);
            scratch_fired.clear();
            if (edge_op.cond_effects.empty()) {
                fdr_.apply_to_packed_strips(edge_op, par_packed_ptr, cur_packed.data());
            } else {
                bool par_ws_loaded = false;
                if (use_dred) {
                    for (int cs = 0; cs < kWsCacheSlots; ++cs) {
                        if (ws_cache_id[static_cast<std::size_t>(cs)] == cur_par_id) {
                            std::memcpy(next_ws.words.data(),
                                        ws_cache_ws[static_cast<std::size_t>(cs)].words.data(),
                                        next_ws.words.size() * sizeof(std::uint64_t));
                            par_ws_loaded = true;
                            break;
                        }
                    }
                }
                if (!par_ws_loaded) {
                    fdr_.unpack(par_packed_ptr, next_ws);
                    if (has_axioms) {
                        guard_.check_periodic(true);
                        fast_axioms_.evaluate(next_ws);
                    }
                }
                fdr_.apply_to_packed(edge_op, next_ws, par_packed_ptr, cur_packed.data(), scratch_fired);
            }

            std::uint64_t lazy_hash = 0;
            if (visited_hash_and_find(cur_packed.data(), lazy_hash) != BfwsStateHashSet::EMPTY) {
                continue;
            }

            if (opts.use_v23_bfws && nogoods_ && edge.ng_epoch < nogoods_->clause_epoch() &&
                nogoods_->matches_clauses_since(cur_packed.data(), edge.ng_epoch)) {
                ++dead_ends;
                nogoods_->note_pruned();
                continue;
            }
            if ((edge.flags & 2U) != 0U && potentials_ && potentials_->is_active() &&
                potentials_->matches_static(cur_packed.data())) {
                ++dead_ends;
                potentials_->note_pruned();
                continue;
            }

            int lazy_h_count = entry.h_count;
            const std::int32_t lazy_r_count = entry.r_count;
            std::uint64_t lazy_pk =
                hash64_2(static_cast<std::uint64_t>(lazy_h_count),
                         static_cast<std::uint64_t>(lazy_r_count));
            bool pk_changed_on_pop = false;
            if (opts.use_v23_bfws && use_lm && (edge.flags & 1U) != 0U) {
                ensure_unpacked();
                eval_par_lm_off = metas[static_cast<std::size_t>(par_u)].lm_word_offset;
                eval_par_lm_ptr = lm_arena.ptr(eval_par_lm_off);
                eval_h_lm_u = lm_graph_.evaluate_h(cur_ws, eval_par_lm_ptr, scratch_lm.data());
                lm_eval_done = true;
                const int exact_h_count = std::max(edge.g_goals, eval_h_lm_u);
                const std::uint64_t exact_pk =
                    hash64_2(static_cast<std::uint64_t>(exact_h_count),
                             static_cast<std::uint64_t>(lazy_r_count));
                pk_changed_on_pop = (exact_pk != lazy_pk);
                lazy_h_count = exact_h_count;
                lazy_pk = exact_pk;
                entry.h_count = exact_h_count;
            }
            if (num_vars_ == 0) {
                ensure_unpacked();
            }
            const std::uint64_t* lazy_nov_pk =
                orbit_active ? canon_packed.data() : cur_packed.data();
            const std::uint8_t pop_w =
                test_and_mark_w2_pop(cur_par_id, edge_op_id, lazy_pk,
                                     cur_packed.data(), lazy_nov_pk, cur_ws, pk_changed_on_pop);
            if (pop_w > 2) {
                continue;
            }

            // Lazy edge passed w <= 2: materialize into visited/arena/canon_arena/metas/extras/r_masks!
            SearchNodeMeta cm;
            cm.parent_id = cur_par_id;
            cm.op_id = edge_op_id;
            cm.g_depth = metas[static_cast<std::size_t>(par_u)].g_depth + 1U;
            cm.flags = 0U;
            u = visited_insert_known_absent(cur_packed.data(), lazy_hash, cm);
            ++out_res.generated;

            const std::uint32_t par_r_pid = extras[par_u].r_plan_id;
            std::uint32_t child_r_midx = extras[par_u].r_mask_idx;
            const std::int32_t par_r_count = extras[par_u].r_count;
            if (!opts.use_hff_partition && par_r_count > 0 && lazy_r_count < par_r_count) {
                ensure_r_lookup(par_r_pid);
                auto mat_r_mask = r_masks[child_r_midx];
                bool mat_cleared = false;
                auto clear_mat_slot = [&](int rf) {
                    if (rf >= 0 && rf < r_fact_slots &&
                        fact_rbit_stamp[static_cast<std::size_t>(rf)] == rbit_cur_stamp) {
                        const int bit = fact_rbit_idx[static_cast<std::size_t>(rf)];
                        const std::size_t wd = static_cast<std::size_t>(bit >> 6);
                        const std::uint64_t m = 1ULL << (bit & 63);
                        if (mat_r_mask[wd] & m) {
                            mat_r_mask[wd] &= ~m;
                            mat_cleared = true;
                        }
                    }
                };
                auto clear_mat_del = [&](int f) {
                    if (f >= 0 && f < n_base &&
                        fact_rbit_stamp[static_cast<std::size_t>(n_base + f)] == rbit_cur_stamp) {
                        if (num_vars_ > 0) {
                            const int v = fdr_.fact_to_var(f);
                            if (fdr_.read_var_packed(cur_packed.data(), v) == fdr_.fact_to_val(f)) {
                                return;
                            }
                        }
                        clear_mat_slot(n_base + f);
                    }
                };
                for (int f : edge_op.add_effects) clear_mat_slot(f);
                if (track_del_r) {
                    for (int f : edge_op.del_effects) clear_mat_del(f);
                }
                for (int ci : scratch_fired) {
                    for (int f : edge_op.cond_effects[static_cast<std::size_t>(ci)].adds) {
                        clear_mat_slot(f);
                    }
                    if (track_del_r) {
                        for (int f : edge_op.cond_effects[static_cast<std::size_t>(ci)].dels) {
                            clear_mat_del(f);
                        }
                    }
                }
                if (mat_cleared) {
                    child_r_midx = static_cast<std::uint32_t>(r_masks.size());
                    r_masks.push_back(mat_r_mask);
                }
            }

            BfwsNodeExtra cextra;
            cextra.r_plan_id = par_r_pid;
            cextra.r_mask_idx = child_r_midx;
            cextra.r_count = lazy_r_count;
            cextra.h_count = lazy_h_count;
            cextra.g_goals = edge.g_goals;
            cextra.ancestor_h_count = extras[par_u].ancestor_h_count;
            cextra.ancestor_r_depth = extras[par_u].ancestor_r_depth;
            cextra.flags = static_cast<std::uint16_t>(edge.flags & 1U);
            cextra.h_dtg = use_dtg_track ? eval_full_h_dtg(cur_packed.data()) : 0U;
            cextra.part_key = lazy_pk;
            cextra.ng_epoch = edge.ng_epoch;
            extras.push_back(cextra);
        } else {
            u = entry.node_id;
            if (metas[u].flags & 1U) continue;
            cur_par_id = metas[u].parent_id;
            cur_op_id = metas[u].op_id;
            cur_is_root = (u == root_id);

            std::memcpy(cur_packed.data(),
                        arena.get(u),
                        static_cast<std::size_t>(words_per_state) * sizeof(std::uint64_t));

            // Check sound learned nogoods BEFORE w=2 novelty pruning (cheap epoch-guarded check).
            if (opts.use_v23_bfws) {
                if (u != root_id && nogoods_ && extras[u].ng_epoch < nogoods_->clause_epoch() &&
                    nogoods_->matches_clauses_since(cur_packed.data(), extras[u].ng_epoch)) {
                    ++dead_ends;
                    nogoods_->note_pruned();
                    metas[u].flags |= 3U;
                    continue;
                }
            }

            // Lazy w=2 gate BEFORE unpacking/evaluating q_rest candidates!
            // Avoiding extract_relaxed_plan & lm_graph.evaluate on w=3 rejections yields a 5x-8x speedup.
            if (from_q == 2) {
                if (opts.max_width < 2) {
                    if (!opts.prune_above_width) q_w3.push(entry);
                    continue;
                }
                bool pk_changed_on_pop = false;
                if (opts.use_v23_bfws && use_lm && u != root_id && (extras[u].flags & 1U) != 0U) {
                    // lm_pref_flooding suppressed landmark decrement at generation time: evaluate
                    // exact h_lm and refresh part_key BEFORE w=2 novelty pruning!
                    ensure_unpacked();
                    const std::int32_t par = metas[u].parent_id;
                    eval_par_lm_off = metas[static_cast<std::size_t>(par)].lm_word_offset;
                    eval_par_lm_ptr = lm_arena.ptr(eval_par_lm_off);
                    eval_h_lm_u = lm_graph_.evaluate_h(cur_ws, eval_par_lm_ptr, scratch_lm.data());
                    lm_eval_done = true;
                    const int exact_h_count = std::max(extras[u].g_goals, eval_h_lm_u);
                    const std::uint64_t exact_pk =
                        hash64_2(static_cast<std::uint64_t>(exact_h_count),
                                 static_cast<std::uint64_t>(extras[u].r_count));
                    pk_changed_on_pop = (exact_pk != extras[u].part_key);
                    extras[u].h_count = exact_h_count;
                    extras[u].part_key = exact_pk;
                    entry.h_count = exact_h_count;
                }
                if (num_vars_ == 0) {
                    ensure_unpacked();
                }
                const std::uint64_t* u_nov_pk =
                    orbit_active ? canon_arena.get(u) : cur_packed.data();
                const std::uint8_t pop_w =
                    test_and_mark_w2_pop(cur_par_id, cur_op_id, extras[u].part_key,
                                         cur_packed.data(), u_nov_pk, cur_ws, pk_changed_on_pop);
                if (pop_w > 2) {
                    if (!opts.prune_above_width) q_w3.push(entry);
                    continue;
                }
            }
        }

        metas[u].flags |= 1U;
        if (!opts.use_v23_bfws) {
            if (u != root_id && nogoods_ && extras[u].ng_epoch < nogoods_->clause_epoch() &&
                nogoods_->matches_clauses_since(cur_packed.data(), extras[u].ng_epoch)) {
                ++dead_ends;
                nogoods_->note_pruned();
                metas[u].flags |= 2U;
                continue;
            }
        }
        acyc_forced_ops.clear();
        const bool use_acyc_filter =
            opts.use_v25_bfws && acyclic_deadends_ && acyclic_deadends_->is_active() &&
            !acyclic_deadends_->is_unproductive();
        if (!use_acyc_filter && acyclic_deadends_ && acyclic_deadends_->is_active() &&
            acyclic_deadends_->is_dead_end(cur_packed.data(), /*full_up=*/true)) {
            ++dead_ends;
            acyclic_deadends_->note_pruned();
            metas[u].flags |= 2U;
            continue;
        }
        if (freeze_deadends_ && freeze_deadends_->is_active() &&
            (metas[u].op_id < 0 || freeze_deadends_->op_relevant(metas[u].op_id)) &&
            freeze_deadends_->is_dead_end(cur_packed.data(), /*full_matching=*/true)) {
            ++dead_ends;
            freeze_deadends_->note_pruned();
            metas[u].flags |= 2U;
            continue;
        }

        ensure_unpacked();

        auto handle_empty_ops = [&]() {
            ++dead_ends;
            metas[u].flags |= 2U;
            const std::size_t ng_empty_op_cap = opts.use_v29_bfws ? 120000ULL : 50000ULL;
            if (opts.use_v25_bfws && opts.max_width <= 1 && nogoods_ &&
                task_.operators.size() <= ng_empty_op_cap &&
                ng_empty_calls < 32ULL && ng_learn_sec < 0.05 && nogoods_->size() < 64ULL) {
                ++ng_empty_calls;
                const double t_ng = guard_.elapsed_sec();
                nogoods_->learn_from_dead_end(cur_packed.data());
                ng_learn_sec += std::max(0.0, guard_.elapsed_sec() - t_ng);
            }
            if (nogoods_ &&
                (!opts.use_v22_hygiene ||
                 (utrap_empty_calls < 64ULL &&
                  (utrap_empty_calls < 16ULL || utrap_empty_learned > 0ULL)))) {
                ++utrap_empty_calls;
                if (nogoods_->try_learn_utrap(cur_packed.data())) {
                    ++utrap_empty_learned;
                }
            }
        };

        // 0-New-Successor / 1-Op Cycle Leaf Guard & Deterministic Forced-Chain Contraction
        // BEFORE extract_relaxed_plan & nov2 commit!
        const std::uint32_t pre_chain_u = u;
        const int pre_chain_h_count = extras[u].h_count;
        const std::int32_t pre_chain_r_count = extras[u].r_count;
        bool ops_generated = false;
        bool contracted_chain = false;
        const bool allow_bfws_chain = opts.use_v24_chains && (opts.max_width <= 1);
        if (opts.use_v23_axioms || allow_bfws_chain || use_acyc_filter || use_por_filter) {
            sg_.generate_applicable(cur_packed.data(), cur_ws, candidate_ops);
            ops_generated = true;
            if (candidate_ops.empty()) {
                handle_empty_ops();
                continue;
            }
            if (use_acyc_filter) {
                if (acyclic_deadends_->propagate_and_filter(
                        cur_packed.data(), &candidate_ops, &acyc_forced_ops) ||
                    candidate_ops.empty()) {
                    ++dead_ends;
                    acyclic_deadends_->note_pruned();
                    metas[u].flags |= 2U;
                    continue;
                }
            }
            if (use_por_filter) {
                if (por_->filter_applicable(cur_packed.data(), candidate_ops) ||
                    candidate_ops.empty()) {
                    ++dead_ends;
                    metas[u].flags |= 2U;
                    continue;
                }
            }
            if (allow_bfws_chain && candidate_ops.size() == 1ULL) {
                // Deterministic forced-chain contraction (|app(s)| == 1, cap 256):
                // Steps through forced corridors with zero RPG/novelty overhead, checking
                // goals, exact incremental landmarks, visited/cycle termination, and dead ends.
                bool chain_aborted_or_dead = false;
                if (use_lm) {
                    if (u == root_id) {
                        eval_par_lm_off = metas[root_id].lm_word_offset;
                        eval_par_lm_ptr = lm_arena.ptr(eval_par_lm_off);
                        std::memcpy(chain_lm.data(), eval_par_lm_ptr,
                                    lm_words * sizeof(std::uint64_t));
                        eval_h_lm_u = metas[root_id].h_lm;
                        lm_eval_done = true;
                    } else {
                        if (!lm_eval_done) {
                            if ((extras[u].flags & 2U) != 0U) {
                                eval_par_lm_off = metas[u].lm_word_offset;
                                eval_par_lm_ptr = lm_arena.ptr(eval_par_lm_off);
                                std::memcpy(scratch_lm.data(), eval_par_lm_ptr,
                                            lm_words * sizeof(std::uint64_t));
                                eval_h_lm_u = metas[u].h_lm;
                                lm_eval_done = true;
                            } else {
                                const std::int32_t par = metas[u].parent_id;
                                eval_par_lm_off = metas[static_cast<std::size_t>(par)].lm_word_offset;
                                eval_par_lm_ptr = lm_arena.ptr(eval_par_lm_off);
                                eval_h_lm_u = lm_graph_.evaluate_h(cur_ws, eval_par_lm_ptr, scratch_lm.data());
                                lm_eval_done = true;
                            }
                        }
                        std::memcpy(chain_lm.data(), scratch_lm.data(),
                                    lm_words * sizeof(std::uint64_t));
                    }
                }

                const std::uint32_t chain_r_pid = extras[u].r_plan_id;
                std::uint32_t chain_r_midx = extras[u].r_mask_idx;
                std::int32_t chain_r_count = extras[u].r_count;
                auto chain_r_mask = r_masks[chain_r_midx];
                bool chain_r_cleared = false;
                if (!opts.use_hff_partition && chain_r_count > 0) {
                    ensure_r_lookup(chain_r_pid);
                }
                const std::int32_t chain_anc_h = extras[u].ancestor_h_count;
                const std::uint32_t chain_anc_rd = extras[u].ancestor_r_depth;
                std::uint32_t chain_u = u;
                std::uint32_t chain_g_depth = metas[u].g_depth;
                const int chain_start_g_goals = extras[u].g_goals;
                int chain_g_goals = chain_start_g_goals;
                const int max_chain_steps = 256;
                bool chain_touched_freeze = false;

                for (int cstep = 1; cstep <= max_chain_steps; ++cstep) {
                    if ((cstep & 15) == 0) {
                        guard_.check_periodic(has_axioms);
                        const double now_ch = guard_.elapsed_sec();
                        if (now_ch >= effective_deadline(now_ch)) {
                            timed_or_stalled_out = true;
                            chain_aborted_or_dead = true;
                            break;
                        }
                    }

                    const int only_op_id = candidate_ops[0];
                    if (freeze_deadends_ && freeze_deadends_->op_relevant(only_op_id)) {
                        chain_touched_freeze = true;
                    }
                    const auto& only_op = task_.operators[static_cast<std::size_t>(only_op_id)];
                    scratch_fired.clear();
                    if (only_op.cond_effects.empty()) {
                        fdr_.apply_to_packed_strips(only_op, cur_packed.data(), next_packed.data());
                    } else {
                        fdr_.apply_to_packed(only_op, cur_ws, cur_packed.data(), next_packed.data(),
                                             scratch_fired);
                    }

                    std::uint64_t next_hash = 0;
                    if (visited_hash_and_find(next_packed.data(), next_hash) !=
                        BfwsStateHashSet::EMPTY) {
                        // On-chain cycle (provable dead end) or already-visited state: stop chain!
                        chain_aborted_or_dead = true;
                        break;
                    }

                    const bool has_active_ng_ch = (nogoods_ != nullptr && nogoods_->has_nogoods());
                    const bool has_active_acyc_ch =
                        (acyclic_deadends_ != nullptr && acyclic_deadends_->is_active() &&
                         !acyclic_deadends_->is_unproductive());
                    const bool has_active_freeze_ch =
                        (freeze_deadends_ != nullptr && freeze_deadends_->is_active() &&
                         !freeze_deadends_->is_unproductive());
                    bool changed_collected = false;
                    if (has_active_ng_ch || (potentials_ && potentials_->is_active()) ||
                        has_active_acyc_ch || has_active_freeze_ch) {
                        collect_changed_vars_fn(only_op);
                        changed_collected = true;
                    }
                    if (has_active_ng_ch &&
                        nogoods_->matches_changed(next_packed.data(), child_changed_vars)) {
                        ++dead_ends;
                        nogoods_->note_pruned();
                        metas[chain_u].flags |= 2U;
                        chain_aborted_or_dead = true;
                        break;
                    }
                    if (potentials_ && potentials_->is_active() &&
                        potentials_->matches_static_changed(next_packed.data(), child_changed_vars)) {
                        ++dead_ends;
                        potentials_->note_pruned();
                        metas[chain_u].flags |= 2U;
                        chain_aborted_or_dead = true;
                        break;
                    }
                    if (has_active_acyc_ch &&
                        acyclic_deadends_->touches_changed(child_changed_vars) &&
                        acyclic_deadends_->is_dead_end(next_packed.data(), /*full_up=*/false)) {
                        ++dead_ends;
                        acyclic_deadends_->note_pruned();
                        metas[chain_u].flags |= 2U;
                        chain_aborted_or_dead = true;
                        break;
                    }
                    if (has_active_freeze_ch &&
                        freeze_deadends_->touches_changed(child_changed_vars) &&
                        freeze_deadends_->is_dead_end(next_packed.data(), /*full_matching=*/false)) {
                        ++dead_ends;
                        freeze_deadends_->note_pruned();
                        metas[chain_u].flags |= 2U;
                        chain_aborted_or_dead = true;
                        break;
                    }
                    if (use_por_filter && por_->is_dead_end(next_packed.data())) {
                        ++dead_ends;
                        metas[chain_u].flags |= 2U;
                        chain_aborted_or_dead = true;
                        break;
                    }

                    update_next_ws_fn(only_op, changed_collected);
                    const bool step_is_goal =
                        fast_goal_path ? fdr_.is_goal_packed(next_packed.data())
                                       : task_.is_goal(next_ws);

                    SearchNodeMeta step_meta;
                    step_meta.parent_id = static_cast<std::int32_t>(chain_u);
                    step_meta.op_id = only_op_id;
                    step_meta.g_depth = chain_g_depth + 1U;
                    step_meta.flags = 1U;
                    const std::uint32_t step_id =
                        visited_insert_known_absent(next_packed.data(), next_hash, step_meta);
                    extras.push_back(BfwsNodeExtra{});
                    ++out_res.generated;

                    if (step_is_goal) {
                        out_res.status = SearchStatus::Solved;
                        out_res.plan = reconstruct_bfws_plan(task_, metas, step_id, out_res.plan_cost);
                        out_res.phase = opts.phase_name;
                        if (out_best_goals) *out_best_goals = 0;
                        if (out_best_lm) *out_best_lm = 0;
                        if (opts.trace) {
                            std::cerr << "bfws=" << opts.phase_name
                                      << " solved len=" << out_res.plan.size()
                                      << " exp=" << local_expanded
                                      << " r_evals=" << r_recomputes
                                      << " dead=" << dead_ends
                                      << " elapsed=" << guard_.elapsed_sec() << '\n';
                        }
                        return true;
                    }

                    chain_g_goals = fast_goal_path
                                        ? fdr_.count_unsatisfied_goals_packed(next_packed.data())
                                        : count_unsat_goals_ws(task_, next_ws);
                    if (use_lm) {
                        eval_h_lm_u = lm_graph_.evaluate_h(next_ws, chain_lm.data(), scratch_lm.data());
                        chain_lm.swap(scratch_lm);
                    }
                    if (!opts.use_hff_partition && chain_r_count > 0) {
                        bool step_cleared = false;
                        auto clear_ch_slot = [&](int rf) {
                            if (rf >= 0 && rf < r_fact_slots &&
                                fact_rbit_stamp[static_cast<std::size_t>(rf)] == rbit_cur_stamp) {
                                const int bit = fact_rbit_idx[static_cast<std::size_t>(rf)];
                                const std::size_t wd = static_cast<std::size_t>(bit >> 6);
                                const std::uint64_t m = 1ULL << (bit & 63);
                                if (chain_r_mask[wd] & m) {
                                    chain_r_mask[wd] &= ~m;
                                    step_cleared = true;
                                }
                            }
                        };
                        auto clear_ch_del = [&](int f) {
                            if (f >= 0 && f < n_base &&
                                fact_rbit_stamp[static_cast<std::size_t>(n_base + f)] == rbit_cur_stamp) {
                                if (num_vars_ > 0) {
                                    const int v = fdr_.fact_to_var(f);
                                    if (fdr_.read_var_packed(next_packed.data(), v) == fdr_.fact_to_val(f)) {
                                        return;
                                    }
                                }
                                clear_ch_slot(n_base + f);
                            }
                        };
                        for (int f : only_op.add_effects) clear_ch_slot(f);
                        if (track_del_r) {
                            for (int f : only_op.del_effects) clear_ch_del(f);
                        }
                        for (int ci : scratch_fired) {
                            for (int f : only_op.cond_effects[static_cast<std::size_t>(ci)].adds) {
                                clear_ch_slot(f);
                            }
                            if (track_del_r) {
                                for (int f : only_op.cond_effects[static_cast<std::size_t>(ci)].dels) {
                                    clear_ch_del(f);
                                }
                            }
                        }
                        if (step_cleared) {
                            chain_r_cleared = true;
                            int cnt = 0;
                            for (std::size_t wd = 0; wd < kRMaskWords; ++wd) {
                                cnt += std::popcount(chain_r_mask[wd]);
                            }
                            chain_r_count = cnt;
                        }
                    }

                    chain_u = step_id;
                    ++chain_g_depth;
                    cur_packed.swap(next_packed);
                    cur_ws.words.swap(next_ws.words);
                    contracted_chain = true;

                    sg_.generate_applicable(cur_packed.data(), cur_ws, candidate_ops);
                    if (candidate_ops.empty()) {
                        u = chain_u;
                        handle_empty_ops();
                        chain_aborted_or_dead = true;
                        break;
                    }
                    if (use_acyc_filter) {
                        acyc_forced_ops.clear();
                        if (acyclic_deadends_->propagate_and_filter(
                                cur_packed.data(), &candidate_ops, &acyc_forced_ops) ||
                            candidate_ops.empty()) {
                            ++dead_ends;
                            acyclic_deadends_->note_pruned();
                            metas[chain_u].flags |= 2U;
                            chain_aborted_or_dead = true;
                            break;
                        }
                    }
                    if (use_por_filter) {
                        if (por_->filter_applicable(cur_packed.data(), candidate_ops) ||
                            candidate_ops.empty()) {
                            ++dead_ends;
                            metas[chain_u].flags |= 2U;
                            chain_aborted_or_dead = true;
                            break;
                        }
                    }
                    if (candidate_ops.size() >= 2ULL || cstep == max_chain_steps) {
                        if (chain_r_cleared) {
                            chain_r_midx = static_cast<std::uint32_t>(r_masks.size());
                            r_masks.push_back(chain_r_mask);
                        }
                        const int end_h_count =
                            use_lm ? std::max(chain_g_goals, eval_h_lm_u) : chain_g_goals;
                        BfwsNodeExtra& e_end = extras[chain_u];
                        e_end.r_plan_id = chain_r_pid;
                        e_end.r_mask_idx = chain_r_midx;
                        e_end.r_count = chain_r_count;
                        e_end.h_count = end_h_count;
                        e_end.g_goals = chain_g_goals;
                        e_end.ancestor_h_count = chain_anc_h;
                        e_end.ancestor_r_depth = chain_anc_rd;
                        e_end.flags = 0U;
                        e_end.h_dtg = use_dtg_track ? eval_full_h_dtg(cur_packed.data()) : 0U;
                        e_end.part_key =
                            hash64_2(static_cast<std::uint64_t>(end_h_count),
                                     static_cast<std::uint64_t>(chain_r_count));
                        e_end.ng_epoch = nogoods_ ? nogoods_->clause_epoch() : 0ULL;
                        if (use_lm) {
                            std::memcpy(scratch_lm.data(), chain_lm.data(),
                                        lm_words * sizeof(std::uint64_t));
                        }
                        u = chain_u;
                        break;
                    }
                }
                if (timed_or_stalled_out) break;
                if (chain_aborted_or_dead) continue;
                if (contracted_chain && chain_touched_freeze && freeze_deadends_ &&
                    freeze_deadends_->is_active() &&
                    freeze_deadends_->is_dead_end(cur_packed.data(), /*full_matching=*/true)) {
                    ++dead_ends;
                    freeze_deadends_->note_pruned();
                    metas[u].flags |= 2U;
                    continue;
                }
            } else if (opts.use_v23_axioms && candidate_ops.size() == 1ULL) {
                const auto& only_op = task_.operators[static_cast<std::size_t>(candidate_ops[0])];
                scratch_fired.clear();
                if (only_op.cond_effects.empty()) {
                    fdr_.apply_to_packed_strips(only_op, cur_packed.data(), next_packed.data());
                } else {
                    fdr_.apply_to_packed(only_op, cur_ws, cur_packed.data(), next_packed.data(), scratch_fired);
                }
                if (visited_find_state(next_packed.data()) != BfwsStateHashSet::EMPTY) {
                    // 1-op visited back-edge leaf: produces zero new children, skip RPG & best updates!
                    continue;
                }
            }
        }

        const bool cur_is_locked =
            split_transparent &&
            ((num_vars_ > 0) ? is_split_locked_packed(cur_packed.data())
                             : is_split_locked_ws(cur_ws));
        const int cur_g_goals = extras[u].g_goals;
        int cur_h_count = extras[u].h_count;
        cur_pref_r.clear();
        cur_pref_lm.clear();
        bool hff_updated_pk = false;
        std::uint64_t hff_exact_pk = 0;

        if (u == root_id) {
            cur_pref_r = pref_r_buf;
        } else {
            if (use_lm) {
                if (!lm_eval_done) {
                    if ((extras[u].flags & 2U) != 0U) {
                        eval_par_lm_off = metas[u].lm_word_offset;
                        eval_par_lm_ptr = lm_arena.ptr(eval_par_lm_off);
                        std::memcpy(scratch_lm.data(), eval_par_lm_ptr,
                                    lm_words * sizeof(std::uint64_t));
                        eval_h_lm_u = metas[u].h_lm;
                        lm_eval_done = true;
                    } else {
                        const std::int32_t par = metas[u].parent_id;
                        eval_par_lm_off = metas[static_cast<std::size_t>(par)].lm_word_offset;
                        eval_par_lm_ptr = lm_arena.ptr(eval_par_lm_off);
                        eval_h_lm_u = lm_graph_.evaluate_h(cur_ws, eval_par_lm_ptr, scratch_lm.data());
                        lm_eval_done = true;
                    }
                }
                cur_h_count = std::max(cur_g_goals, eval_h_lm_u);
            } else {
                cur_h_count = cur_g_goals;
            }
            extras[u].h_count = cur_h_count;

            if (cur_is_locked) {
                // Split-locked intermediate state: skip redundant RPG evaluation & novelty pollution.
            } else if (opts.use_hff_partition) {
                if (opts.use_dynamic_potentials && potentials_ && potentials_->is_active()) {
                    const double phase_elapsed = guard_.elapsed_sec() - phase_start_sec;
                    if (potentials_->is_dead_end_dynamic(cur_packed.data(), phase_elapsed, 0.05, false)) {
                        ++dead_ends;
                        potentials_->note_pruned();
                        metas[u].flags |= 2U;
                        continue;
                    }
                }
                int h_ff_u = 0;
                ++r_recomputes;
                if (!extract_relaxed_plan(cur_ws, r_facts_buf, cur_pref_r, &h_ff_u, track_del_r)) {
                    ++dead_ends;
                    metas[u].flags |= 2U;
                    if (nogoods_) nogoods_->learn_from_dead_end(cur_packed.data());
                    continue;
                }
                extras[u].r_count = static_cast<std::int32_t>(h_ff_u);
                if (opts.use_v26_heur && h_ff_u < best_hff) {
                    best_hff = h_ff_u;
                    last_hff_progress_sec = guard_.elapsed_sec();
                    last_progress_sec = last_hff_progress_sec;
                }
                hff_exact_pk =
                    hash64_2(static_cast<std::uint64_t>(cur_h_count),
                             static_cast<std::uint64_t>(h_ff_u));
                extras[u].part_key = hff_exact_pk;
                hff_updated_pk = true;
            } else {
                // Lazy R_G rule: recompute R ONLY when h_count drops sufficiently below R-ancestor,
                // or (with depth backoff >= 4) if R was fully consumed without solving,
                // or on deep few-goal / zero-landmark plateaus.
                const int anc_h = extras[u].ancestor_h_count;
                const int anc_r_count = r_plans[extras[u].r_plan_id].count;
                const bool use_r_stride = track_r_cost && (last_r_eval_sec >= 0.015);
                const bool progress_for_r =
                    use_r_stride
                        ? (cur_h_count < anc_h &&
                           (cur_h_count <= anc_h - r_stride ||
                            extras[u].r_count == 0 ||
                            extras[u].r_count * 4 <= anc_r_count))
                        : (cur_h_count < anc_h);
                const bool r_exhausted =
                    (extras[u].r_count == 0 && cur_g_goals > 0 &&
                     metas[u].g_depth >= extras[u].ancestor_r_depth + 4U);
                const bool r_plateau_v22 =
                    opts.use_v22_bfws &&
                    use_lm &&
                    cur_g_goals > 0 &&
                    r_recomputes < r_plateau_v22_cap &&
                    local_expanded >= last_r_recompute_exp + 2048ULL &&
                    metas[u].g_depth >= extras[u].ancestor_r_depth + 16U;
                const bool r_plateau_v26 =
                    v26_low_goal_task &&
                    cur_g_goals > 0 &&
                    local_expanded >= last_r_recompute_exp + 48ULL &&
                    r_recomputes < r_plateau_v26_cap &&
                    last_r_eval_sec < 0.02 &&
                    metas[u].g_depth >= extras[u].ancestor_r_depth + 8U;
                const std::size_t r_plateau_v30_cap = std::min<std::size_t>(64ULL, r_plateau_v22_cap);
                const bool r_plateau_v30 =
                    v30_low_goal_2bfws &&
                    cur_g_goals > 0 &&
                    r_recomputes < r_plateau_v30_cap &&
                    local_expanded >= last_goal_progress_exp + 4096ULL &&
                    local_expanded >= last_r_recompute_exp + 4096ULL &&
                    last_r_eval_sec < 0.05 &&
                    metas[u].g_depth >= extras[u].ancestor_r_depth + 4U;
                const bool r_plateau_refresh = r_plateau_v22 || r_plateau_v26 || r_plateau_v30;
                const bool stalled_for_pot = (local_expanded >= last_best_exp + 256ULL);
                if (opts.use_dynamic_potentials && potentials_ && potentials_->is_active() &&
                    (progress_for_r || r_exhausted || r_plateau_refresh || stalled_for_pot)) {
                    const double phase_elapsed = guard_.elapsed_sec() - phase_start_sec;
                    if (potentials_->is_dead_end_dynamic(cur_packed.data(), phase_elapsed, 0.05, false)) {
                        ++dead_ends;
                        potentials_->note_pruned();
                        metas[u].flags |= 2U;
                        continue;
                    }
                }
                const bool v29_near_goal_probe_ready =
                    allow_v29_near_goal_de_probe &&
                    best_goals <= 2 && cur_g_goals == best_goals &&
                    last_r_eval_sec < 0.008 &&
                    ((local_expanded - last_goal_progress_exp) >= 128ULL ||
                     (guard_.elapsed_sec() - last_goal_progress_sec) > 0.25) &&
                    ng_de_probe_time_sec <=
                        std::max(0.08, (guard_.elapsed_sec() - phase_start_sec) * 0.18);
                if (progress_for_r || r_exhausted || r_plateau_refresh) {
                    ++r_recomputes;
                    last_r_recompute_exp = local_expanded;
                    std::chrono::steady_clock::time_point r_t0;
                    if (measure_r_cost) r_t0 = std::chrono::steady_clock::now();
                    const bool r_ok =
                        extract_relaxed_plan(cur_ws, r_facts_buf, cur_pref_r, nullptr, track_del_r);
                    if (measure_r_cost) {
                        last_r_eval_sec =
                            std::chrono::duration<double>(std::chrono::steady_clock::now() - r_t0).count();
                    }
                    if (!r_ok) {
                        ++dead_ends;
                        metas[u].flags |= 2U;
                        if (nogoods_) nogoods_->learn_from_dead_end(cur_packed.data());
                        continue;
                    }
                    if (r_plans.size() < max_stored_r_plans) {
                        auto [new_pid, new_midx] = add_r_plan(r_facts_buf);
                        extras[u].r_plan_id = new_pid;
                        extras[u].r_mask_idx = new_midx;
                        extras[u].r_count = static_cast<std::int32_t>(r_facts_buf.size());
                    }
                    extras[u].ancestor_h_count = cur_h_count;
                    extras[u].ancestor_r_depth = metas[u].g_depth;
                } else if (v29_near_goal_probe_ready &&
                           (++ng_de_probe_pops % ng_de_probe_stride) == 0ULL) {
                    // v0.29 near-goal plateau dead-end probing: prunes g<=2 dead-end pockets and
                    // feeds nogoods so 1-bfws/2-bfws backtracks out of traps cleanly.
                    ++ng_de_probe_win_attempts;
                    const auto probe_t0 = std::chrono::steady_clock::now();
                    const bool probe_ok =
                        extract_relaxed_plan(cur_ws, r_facts_buf, cur_pref_r, nullptr, track_del_r);
                    const double probe_dt =
                        std::chrono::duration<double>(std::chrono::steady_clock::now() - probe_t0).count();
                    last_r_eval_sec = probe_dt;
                    ng_de_probe_time_sec += probe_dt;
                    if (!probe_ok) {
                        ++ng_de_probe_win_hits;
                        ++dead_ends;
                        metas[u].flags |= 2U;
                        if (nogoods_) nogoods_->learn_from_dead_end(cur_packed.data());
                    }
                    if (ng_de_probe_win_attempts >= 8ULL) {
                        if (ng_de_probe_win_hits * 4ULL >= ng_de_probe_win_attempts) {
                            ng_de_probe_stride = 4ULL;
                        } else if (ng_de_probe_win_hits == 0ULL) {
                            ng_de_probe_stride = std::min<std::size_t>(64ULL, ng_de_probe_stride * 2ULL);
                        } else {
                            ng_de_probe_stride = 16ULL;
                        }
                        ng_de_probe_win_attempts = 0ULL;
                        ng_de_probe_win_hits = 0ULL;
                    }
                    if (!probe_ok) {
                        continue;
                    }
                } else if (allow_sampled_de_probe && !de_probe_disabled &&
                           local_expanded >= 512ULL && r_recomputes <= 2ULL &&
                           last_r_eval_sec < 0.0005 &&
                           (++de_probe_pops % de_probe_stride) == 0ULL) {
                    // Adaptive sampled RPG dead-end probing on single-goal / stagnant-r_evals runs:
                    // starts at 1-in-16 pops; tightens to 1-in-4 if hit rate >= 25%; backs off to
                    // 1-in-64 or disables if hit rate < 5%. Feeds every proved dead end into nogoods_.
                    ++de_probe_win_attempts;
                    std::chrono::steady_clock::time_point probe_t0;
                    if (measure_r_cost) probe_t0 = std::chrono::steady_clock::now();
                    const bool probe_ok =
                        extract_relaxed_plan(cur_ws, r_facts_buf, cur_pref_r, nullptr, track_del_r);
                    if (measure_r_cost) {
                        last_r_eval_sec =
                            std::chrono::duration<double>(std::chrono::steady_clock::now() - probe_t0).count();
                    }
                    if (!probe_ok) {
                        ++de_probe_win_hits;
                        ++dead_ends;
                        metas[u].flags |= 2U;
                        nogoods_->learn_from_dead_end(cur_packed.data());
                    }
                    if (de_probe_win_attempts >= 16ULL) {
                        if (de_probe_win_hits * 4ULL >= de_probe_win_attempts) {
                            de_probe_stride = 4ULL;
                        } else if (de_probe_win_hits * 20ULL < de_probe_win_attempts) {
                            if (de_probe_stride >= 64ULL) {
                                de_probe_disabled = true;
                            } else {
                                de_probe_stride = 64ULL;
                            }
                        } else {
                            de_probe_stride = 16ULL;
                        }
                        de_probe_win_attempts = 0ULL;
                        de_probe_win_hits = 0ULL;
                    }
                    if (!probe_ok) {
                        continue;
                    }
                }
            }

            const std::uint64_t upk =
                hff_updated_pk
                    ? hff_exact_pk
                    : hash64_2(static_cast<std::uint64_t>(cur_h_count),
                               static_cast<std::uint64_t>(extras[u].r_count));

            // Post-chain novelty enforcement: forced-chain contraction replaces pre-chain `u`
            // with `chain_u`, so update nov1 under `upk` and apply w=1/w=2 novelty checks on `chain_u`.
            bool chain_nov1_fresh = false;
            if (contracted_chain && !cur_is_locked) {
                if (num_vars_ > 0) {
                    const std::uint64_t* ch_nov_pk =
                        orbit_active ? canon_arena.get(u) : cur_packed.data();
                    const int scan_lim = std::min(num_vars_, 1024);
                    for (int v = 0; v < scan_lim; ++v) {
                        if (split_transparent &&
                            eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) {
                            continue;
                        }
                        const std::uint64_t a =
                            static_cast<std::uint64_t>(var_atom_offset_[static_cast<std::size_t>(v)] +
                                                       fdr_.read_var_packed(ch_nov_pk, v));
                        if (split_transparent &&
                            eff_atom_is_tx[static_cast<std::size_t>(a)] != 0U) {
                            continue;
                        }
                        if (set_nov1(hash64_2(upk, a) & kNov1Mask)) {
                            chain_nov1_fresh = true;
                        }
                    }
                    if (scan_lim < num_vars_) {
                        const std::uint64_t* pre_packed =
                            orbit_active ? canon_arena.get(pre_chain_u) : arena.get(pre_chain_u);
                        if (orbit_active) {
                            opts.orbit_sym->for_each_diff_var(
                                pre_packed, ch_nov_pk, [&](int v, int nv) noexcept {
                                    if (v >= scan_lim &&
                                        (!split_transparent ||
                                         eff_var_is_tx[static_cast<std::size_t>(v)] == 0U)) {
                                        const std::uint64_t a = static_cast<std::uint64_t>(
                                            var_atom_offset_[static_cast<std::size_t>(v)] + nv);
                                        if ((!split_transparent ||
                                             eff_atom_is_tx[static_cast<std::size_t>(a)] == 0U) &&
                                            set_nov1(hash64_2(upk, a) & kNov1Mask)) {
                                            chain_nov1_fresh = true;
                                        }
                                    }
                                });
                        } else {
                            for (int v = scan_lim; v < num_vars_; ++v) {
                                if (split_transparent &&
                                    eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) {
                                    continue;
                                }
                                const int nv = fdr_.read_var_packed(ch_nov_pk, v);
                                if (nv != fdr_.read_var_packed(pre_packed, v)) {
                                    const std::uint64_t a =
                                        static_cast<std::uint64_t>(
                                            var_atom_offset_[static_cast<std::size_t>(v)] + nv);
                                    if ((!split_transparent ||
                                         eff_atom_is_tx[static_cast<std::size_t>(a)] == 0U) &&
                                        set_nov1(hash64_2(upk, a) & kNov1Mask)) {
                                        chain_nov1_fresh = true;
                                    }
                                }
                            }
                        }
                    }
                } else {
                    for (int w = 0; w * 64 < n_base; ++w) {
                        std::uint64_t word = cur_ws.words[static_cast<std::size_t>(w)];
                        while (word != 0ULL) {
                            const int f = w * 64 + std::countr_zero(word);
                            word &= (word - 1ULL);
                            if (f >= n_base) break;
                            if (split_transparent &&
                                eff_fact_is_tx[static_cast<std::size_t>(f)] != 0U) {
                                continue;
                            }
                            if (set_nov1(
                                    hash64_2(upk, static_cast<std::uint64_t>(f)) & kNov1Mask)) {
                                chain_nov1_fresh = true;
                            }
                        }
                    }
                }
                if (from_q == 1 && opts.prune_above_width && opts.max_width == 1 &&
                    !chain_nov1_fresh &&
                    cur_h_count >= pre_chain_h_count &&
                    extras[u].r_count >= pre_chain_r_count) {
                    continue;
                }
                if (from_q == 2 && opts.max_width >= 2) {
                    const std::uint64_t* ch_u_nov =
                        orbit_active ? canon_arena.get(u) : cur_packed.data();
                    std::uint8_t pop_w =
                        test_and_mark_w2_pop(metas[u].parent_id, metas[u].op_id, upk,
                                             cur_packed.data(), ch_u_nov, cur_ws, true);
                    if (chain_nov1_fresh) pop_w = 1;
                    if (pop_w > 2) {
                        if (!opts.prune_above_width) {
                            if (use_lm) {
                                eval_par_lm_ptr = lm_arena.ptr(eval_par_lm_off);
                                if (std::memcmp(scratch_lm.data(), eval_par_lm_ptr,
                                                lm_words * sizeof(std::uint64_t)) == 0) {
                                    metas[u].lm_word_offset = eval_par_lm_off;
                                } else {
                                    const std::uint32_t new_off = lm_arena.allocate();
                                    std::memcpy(lm_arena.ptr(new_off), scratch_lm.data(),
                                                lm_words * sizeof(std::uint64_t));
                                    metas[u].lm_word_offset = new_off;
                                }
                                metas[u].h_lm = eval_h_lm_u;
                                extras[u].flags |= 2U;
                            }
                            metas[u].flags &= ~1U;
                            q_w3.push(BfwsOpenEntry{
                                entry.pref_rank,
                                0U,
                                cur_h_count,
                                extras[u].r_count,
                                metas[u].g_depth,
                                seq++,
                                u
                            });
                        }
                        continue;
                    }
                }
            }

            // State survived all dead-end & leaf checks: commit LM arena, best bounds, and nov2!
            if (use_lm) {
                eval_par_lm_ptr = lm_arena.ptr(eval_par_lm_off);
                if (std::memcmp(scratch_lm.data(), eval_par_lm_ptr, lm_words * sizeof(std::uint64_t)) == 0) {
                    metas[u].lm_word_offset = eval_par_lm_off;
                } else {
                    const std::uint32_t new_off = lm_arena.allocate();
                    std::memcpy(lm_arena.ptr(new_off), scratch_lm.data(), lm_words * sizeof(std::uint64_t));
                    metas[u].lm_word_offset = new_off;
                }
                metas[u].h_lm = eval_h_lm_u;
                if (!cur_is_locked && eval_h_lm_u < best_lm) {
                    best_lm = eval_h_lm_u;
                    last_progress_sec = guard_.elapsed_sec();
                    last_best_exp = local_expanded;
                }
            }
            if (!cur_is_locked && cur_g_goals < best_goals) {
                best_goals = cur_g_goals;
                last_progress_sec = guard_.elapsed_sec();
                last_goal_progress_sec = last_progress_sec;
                last_goal_progress_exp = local_expanded;
                last_best_exp = local_expanded;
            }
            if (!cur_is_locked && opts.use_v28_plateau &&
                (cur_g_goals < best_frontier_g ||
                 (cur_g_goals == best_frontier_g && use_lm && eval_h_lm_u < best_frontier_lm))) {
                best_frontier_g = cur_g_goals;
                if (use_lm) best_frontier_lm = eval_h_lm_u;
                best_frontier_node = u;
            }
            if (!cur_is_locked && from_q == 1 && opts.max_width >= 2) {
                const std::uint64_t* u_nov_pk =
                    orbit_active ? canon_arena.get(u) : cur_packed.data();
                if (hff_updated_pk) {
                    test_and_mark_w2_pop(metas[u].parent_id, metas[u].op_id, hff_exact_pk,
                                         cur_packed.data(), u_nov_pk, cur_ws, true);
                } else {
                    // Record expanded state's pairs once into nov2 under exact partition key
                    // without overwriting extras[u].part_key (so children entering a refreshed
                    // partition still run the full-state nov1 seed in test_w1_gen).
                    test_and_mark_w2_pop(metas[u].parent_id, metas[u].op_id, upk,
                                         cur_packed.data(), u_nov_pk, cur_ws, contracted_chain);
                }
            }
        }

        if (use_dred) {
            const int slot = ws_cache_next;
            ws_cache_next = (ws_cache_next + 1) % kWsCacheSlots;
            ws_cache_id[static_cast<std::size_t>(slot)] = static_cast<std::int32_t>(u);
            std::memcpy(ws_cache_ws[static_cast<std::size_t>(slot)].words.data(),
                        cur_ws.words.data(),
                        cur_ws.words.size() * sizeof(std::uint64_t));
        }

        ++local_expanded;
        ++out_res.expanded;

        const std::uint32_t cur_r_pid = extras[u].r_plan_id;
        const std::uint32_t cur_r_midx = extras[u].r_mask_idx;
        const std::int32_t cur_r_count = extras[u].r_count;
        const std::int32_t cur_anc_h = extras[u].ancestor_h_count;
        const std::uint32_t cur_anc_rd = extras[u].ancestor_r_depth;
        const std::uint32_t cur_g_depth = metas[u].g_depth;
        const auto cur_r_mask = r_masks[cur_r_midx];

        if (!opts.use_hff_partition) {
            ensure_r_lookup(cur_r_pid);
        }

        ++expand_id;
        seeded_pks.clear();
        if (!ops_generated) {
            sg_.generate_applicable(cur_packed.data(), cur_ws, candidate_ops);
            if (candidate_ops.empty()) {
                handle_empty_ops();
                continue;
            }
        }
        std::sort(candidate_ops.begin(), candidate_ops.end());
        if (use_lm) {
            lm_graph_.collect_preferred_ops(
                cur_ws, lm_arena.ptr(metas[u].lm_word_offset), &candidate_ops, cur_pref_lm);
        }
        for (int op_id : cur_pref_r) {
            op_pref_r_tag[static_cast<std::size_t>(op_id)] = expand_id;
        }
        for (int op_id : acyc_forced_ops) {
            op_pref_r_tag[static_cast<std::size_t>(op_id)] = expand_id;
        }
        for (int op_id : cur_pref_lm) {
            op_pref_lm_tag[static_cast<std::size_t>(op_id)] = expand_id;
        }
        if (symmetry_ && symmetry_->is_active()) {
            symmetry_->prune_applicable_ops(
                cur_ws, candidate_ops, op_pref_r_tag, op_pref_lm_tag, op_pref_dummy_tag, expand_id);
        }
        auto pref_it = std::stable_partition(candidate_ops.begin(), candidate_ops.end(), [&](int op_id) {
            return op_pref_lm_tag[static_cast<std::size_t>(op_id)] == expand_id ||
                   op_pref_r_tag[static_cast<std::size_t>(op_id)] == expand_id;
        });
        if (opts.use_v27_mem_nov && opts.op_seed != 0ULL) {
            const std::uint64_t h_rot = splitmix64(opts.op_seed ^ static_cast<std::uint64_t>(u));
            const std::size_t n_pref =
                static_cast<std::size_t>(pref_it - candidate_ops.begin());
            if (n_pref > 1ULL) {
                std::rotate(candidate_ops.begin(),
                            candidate_ops.begin() + static_cast<std::ptrdiff_t>(h_rot % n_pref),
                            pref_it);
            }
            const std::size_t n_non =
                static_cast<std::size_t>(candidate_ops.end() - pref_it);
            if (n_non > 1ULL) {
                std::rotate(pref_it,
                            pref_it + static_cast<std::ptrdiff_t>((h_rot >> 32) % n_non),
                            candidate_ops.end());
            }
        }

        const std::uint64_t parent_pk =
            hash64_2(static_cast<std::uint64_t>(cur_h_count), static_cast<std::uint64_t>(cur_r_count));

        const bool has_active_nogoods = (nogoods_ != nullptr && nogoods_->has_nogoods());
        const bool has_active_acyc =
            (opts.use_v25_bfws && acyclic_deadends_ != nullptr &&
             acyclic_deadends_->is_active() && !acyclic_deadends_->is_unproductive());
        const bool has_active_freeze =
            (freeze_deadends_ != nullptr && freeze_deadends_->is_active() &&
             !freeze_deadends_->is_unproductive());
        auto collect_changed_vars = [&](const GroundOperator& op_ref) {
            changed_atoms.clear();
            child_changed_vars.clear();
            if (num_vars_ <= 0) return;
            ++nov_op_stamp;
            auto check_var = [&](int f) {
                if (f < 0 || f >= n_base) return;
                const int v = fdr_.fact_to_var(f);
                if (var_seen_stamp[static_cast<std::size_t>(v)] == nov_op_stamp) return;
                var_seen_stamp[static_cast<std::size_t>(v)] = nov_op_stamp;
                const int old_val = fdr_.read_var_packed(cur_packed.data(), v);
                const int new_val = fdr_.read_var_packed(next_packed.data(), v);
                if (new_val != old_val) {
                    const std::uint64_t atom =
                        static_cast<std::uint64_t>(var_atom_offset_[static_cast<std::size_t>(v)] + new_val);
                    changed_atoms.push_back(ChangedAtom{v, atom});
                    child_changed_vars.push_back(v);
                }
            };
            for (int f : op_ref.add_effects) check_var(f);
            for (int f : op_ref.del_effects) check_var(f);
            for (int ci : scratch_fired) {
                const auto& ce = op_ref.cond_effects[static_cast<std::size_t>(ci)];
                for (int f : ce.adds) check_var(f);
                for (int f : ce.dels) check_var(f);
            }
        };

        auto eval_child_goals = [&](const GroundOperator& op_ref,
                                    bool& changed_collected,
                                    bool& out_is_goal,
                                    int& out_child_g_goals) {
            if (fast_goal_path) {
                out_is_goal = fdr_.is_goal_packed(next_packed.data());
                if (!out_is_goal) {
                    out_child_g_goals = fdr_.count_unsatisfied_goals_packed(next_packed.data());
                }
            } else {
                if (use_dred) {
                    if (!changed_collected) {
                        collect_changed_vars(op_ref);
                        changed_collected = true;
                    }
                    std::memcpy(next_ws.words.data(),
                                cur_ws.words.data(),
                                cur_ws.words.size() * sizeof(std::uint64_t));
                    changed_base_buf.clear();
                    for (int v : child_changed_vars) {
                        const int ov = fdr_.read_var_packed(cur_packed.data(), v);
                        const int nv = fdr_.read_var_packed(next_packed.data(), v);
                        const int fo = fdr_.var_fact(v, ov);
                        const int fn = fdr_.var_fact(v, nv);
                        if (fo >= 0) {
                            next_ws.clear(fo);
                            changed_base_buf.push_back(fo);
                        }
                        if (fn >= 0) {
                            next_ws.set(fn);
                            changed_base_buf.push_back(fn);
                        }
                    }
                    guard_.check_periodic(true);
                    fast_axioms_.evaluate_incremental(cur_ws, next_ws, changed_base_buf);
                } else {
                    fdr_.unpack(next_packed.data(), next_ws);
                    if (has_axioms) {
                        guard_.check_periodic(true);
                        fast_axioms_.evaluate(next_ws);
                    }
                }
                out_is_goal = task_.is_goal(next_ws);
                if (!out_is_goal) {
                    out_child_g_goals = count_unsat_goals_ws(task_, next_ws);
                }
            }
        };

        auto compute_child_counters = [&](int op_id_arg,
                                          const GroundOperator& op_ref,
                                          int child_g_goals,
                                          std::int32_t& out_r_count,
                                          std::array<std::uint64_t, kRMaskWords>& out_new_mask,
                                          bool& out_cleared_any,
                                          int& out_h_count,
                                          std::uint64_t& out_pk,
                                          bool& out_pref_lm,
                                          bool& out_pref_r,
                                          bool& out_lm_stale,
                                          const std::vector<int>* chain_ops_ptr = nullptr) {
            out_pref_lm = (op_pref_lm_tag[static_cast<std::size_t>(op_id_arg)] == expand_id);
            out_pref_r = (op_pref_r_tag[static_cast<std::size_t>(op_id_arg)] == expand_id);
            out_lm_stale = false;
            out_r_count = cur_r_count;
            out_cleared_any = false;
            if (opts.use_hff_partition) {
                out_r_count = std::max(0, cur_r_count - (out_pref_r ? 1 : 0));
            } else if (cur_r_count > 0) {
                out_new_mask = cur_r_mask;
                auto clear_r_slot = [&](int rf) {
                    if (rf >= 0 && rf < r_fact_slots &&
                        fact_rbit_stamp[static_cast<std::size_t>(rf)] == rbit_cur_stamp) {
                        const int bit = fact_rbit_idx[static_cast<std::size_t>(rf)];
                        const std::size_t wd = static_cast<std::size_t>(bit >> 6);
                        const std::uint64_t m = 1ULL << (bit & 63);
                        if (out_new_mask[wd] & m) {
                            out_new_mask[wd] &= ~m;
                            out_cleared_any = true;
                        }
                    }
                };
                auto clear_r_del = [&](int f) {
                    if (f >= 0 && f < n_base &&
                        fact_rbit_stamp[static_cast<std::size_t>(n_base + f)] == rbit_cur_stamp) {
                        if (num_vars_ > 0) {
                            const int v = fdr_.fact_to_var(f);
                            if (fdr_.read_var_packed(next_packed.data(), v) == fdr_.fact_to_val(f)) {
                                return; // Re-added by same op
                            }
                        }
                        clear_r_slot(n_base + f);
                    }
                };
                for (int f : op_ref.add_effects) clear_r_slot(f);
                if (track_del_r) {
                    for (int f : op_ref.del_effects) clear_r_del(f);
                }
                for (int ci : scratch_fired) {
                    for (int f : op_ref.cond_effects[static_cast<std::size_t>(ci)].adds) {
                        clear_r_slot(f);
                    }
                    if (track_del_r) {
                        for (int f : op_ref.cond_effects[static_cast<std::size_t>(ci)].dels) {
                            clear_r_del(f);
                        }
                    }
                }
                if (chain_ops_ptr != nullptr && chain_ops_ptr->size() > 1ULL) {
                    for (std::size_t k = 1ULL; k < chain_ops_ptr->size(); ++k) {
                        const auto& cop =
                            task_.operators[static_cast<std::size_t>((*chain_ops_ptr)[k])];
                        for (int f : cop.add_effects) clear_r_slot(f);
                        if (track_del_r) {
                            for (int f : cop.del_effects) clear_r_del(f);
                        }
                        for (const auto& ce : cop.cond_effects) {
                            for (int f : ce.adds) {
                                if (num_vars_ > 0 && f >= 0 && f < n_base) {
                                    const int v = fdr_.fact_to_var(f);
                                    if (fdr_.read_var_packed(next_packed.data(), v) ==
                                        fdr_.fact_to_val(f)) {
                                        clear_r_slot(f);
                                    }
                                }
                            }
                            if (track_del_r) {
                                for (int f : ce.dels) clear_r_del(f);
                            }
                        }
                    }
                }
                if (out_cleared_any) {
                    int cnt = 0;
                    for (std::size_t wd = 0; wd < kRMaskWords; ++wd) {
                        cnt += std::popcount(out_new_mask[wd]);
                    }
                    out_r_count = cnt;
                }
            }

            out_h_count = child_g_goals;
            if (use_lm) {
                if (opts.use_v22_bfws) {
                    const bool lm_pref_flooding = (cur_pref_lm.size() > 8ULL);
                    int est = cur_h_count;
                    if (!lm_pref_flooding) {
                        est = cur_h_count - (out_pref_lm ? 1 : 0);
                        if (child_g_goals > cur_g_goals) {
                            est += (child_g_goals - cur_g_goals);
                        }
                    } else {
                        if (child_g_goals > cur_g_goals) {
                            est += (child_g_goals - cur_g_goals);
                        } else if (child_g_goals < cur_g_goals) {
                            est = std::max(child_g_goals, cur_h_count - 1);
                        }
                        if (opts.use_v23_bfws && out_pref_lm) {
                            out_lm_stale = true;
                        }
                    }
                    out_h_count = std::max(child_g_goals, est);
                } else {
                    int est = cur_h_count - (out_pref_lm ? 1 : 0);
                    if (child_g_goals > cur_g_goals) {
                        est += (child_g_goals - cur_g_goals);
                    }
                    out_h_count = std::max(child_g_goals, est);
                }
            }
            out_pk = hash64_2(static_cast<std::uint64_t>(out_h_count),
                              static_cast<std::uint64_t>(out_r_count));
        };

        auto collect_changed_vars_chain = [&](const std::vector<int>& ops_chain) {
            changed_atoms.clear();
            child_changed_vars.clear();
            if (num_vars_ <= 0) return;
            ++nov_op_stamp;
            auto check_var = [&](int f) {
                if (f < 0 || f >= n_base) return;
                const int v = fdr_.fact_to_var(f);
                if (var_seen_stamp[static_cast<std::size_t>(v)] == nov_op_stamp) return;
                var_seen_stamp[static_cast<std::size_t>(v)] = nov_op_stamp;
                const int old_val = fdr_.read_var_packed(cur_packed.data(), v);
                const int new_val = fdr_.read_var_packed(next_packed.data(), v);
                if (new_val != old_val) {
                    const std::uint64_t atom =
                        static_cast<std::uint64_t>(var_atom_offset_[static_cast<std::size_t>(v)] + new_val);
                    changed_atoms.push_back(ChangedAtom{v, atom});
                    child_changed_vars.push_back(v);
                }
            };
            for (int oid : ops_chain) {
                const auto& cop = task_.operators[static_cast<std::size_t>(oid)];
                for (int f : cop.add_effects) check_var(f);
                for (int f : cop.del_effects) check_var(f);
                for (const auto& ce : cop.cond_effects) {
                    for (int f : ce.adds) check_var(f);
                    for (int f : ce.dels) check_var(f);
                }
            }
        };

        constexpr std::uint8_t kFlagInQW1 = 4U;
        auto next_entry_seq = [&](int op_mix) noexcept -> std::uint32_t {
            const std::uint32_t cur_s = seq++;
            if (opts.use_v27_mem_nov && opts.op_seed != 0ULL) {
                return static_cast<std::uint32_t>(splitmix64(
                    opts.op_seed ^
                    (static_cast<std::uint64_t>(cur_s) * 0x9e3779b97f4a7c15ULL) ^
                    static_cast<std::uint64_t>(static_cast<std::uint32_t>(op_mix))));
            }
            return cur_s;
        };
        auto compute_w1_entry_depth = [&](std::uint32_t base_g_depth,
                                          int op_id_for_schema,
                                          bool is_pref_child,
                                          bool is_w1_child) noexcept -> std::uint32_t {
            if (!use_schema_fair || !is_w1_child || is_pref_child ||
                candidate_ops.size() < 64ULL ||
                op_id_for_schema < 0 ||
                static_cast<std::size_t>(op_id_for_schema) >= op_schema_id_.size()) {
                return base_g_depth;
            }
            const std::size_t sid =
                static_cast<std::size_t>(op_schema_id_[static_cast<std::size_t>(op_id_for_schema)]);
            std::uint32_t m = 1U;
            if (schema_w1_stamp[sid] == expand_id) {
                m = ++schema_w1_count[sid];
            } else {
                schema_w1_stamp[sid] = expand_id;
                schema_w1_count[sid] = 1U;
            }
            // Only penalize genuine high-fanout single-schema floods (m >= 64) so normal
            // low-fanout domains retain exact BFS g_depth ordering.
            const std::uint32_t penalty =
                (m < 64U) ? 0U : static_cast<std::uint32_t>(std::bit_width(m >> 5U));
            return base_g_depth + penalty;
        };

        const bool wide_child_batch = opts.use_v30_bfws && candidate_ops.size() >= 2048ULL;
        if (wide_child_batch) {
            if (check_bfws_mem_limit(arena_chunk_bytes)) {
                timed_or_stalled_out = true;
                break;
            }
            if (!lazy_mode_active && (pre_insert_w1 || use_lazy_q_w2)) {
                const std::size_t est_batch_bytes =
                    candidate_ops.size() *
                    (static_cast<std::size_t>(words_per_state) * sizeof(std::uint64_t) + 96ULL);
                if (compute_cur_bytes() + est_batch_bytes >= lazy_thresh) {
                    lazy_mode_active = true;
                }
            }
        }
        bool pre_w1_now = pre_insert_w1 && lazy_mode_active;
        bool lazy_w2_now = use_lazy_q_w2 && lazy_mode_active;
        bool allow_eager_w1_promote =
            opts.use_v27_mem_nov && !lazy_w2_now && opts.prune_above_width && opts.max_width == 2;
        const int cur_h_dtg = static_cast<int>(extras[u].h_dtg);
        const bool use_dtg_now =
            use_dtg_track &&
            ((track_r_cost && last_r_eval_sec >= 0.005) || cur_r_count == 0);
        auto compute_child_h_dtg = [&](const GroundOperator& op_ref,
                                       bool chg_ready) noexcept -> std::uint16_t {
            if (!use_dtg_track) return 0U;
            int d = cur_h_dtg;
            if (chg_ready) {
                for (int v : child_changed_vars) {
                    if (use_struct_tx && eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) continue;
                    const int off = dtg_var_offset_[static_cast<std::size_t>(v)];
                    if (off < 0) continue;
                    const int ov = fdr_.read_var_packed(cur_packed.data(), v);
                    const int nv = fdr_.read_var_packed(next_packed.data(), v);
                    d += static_cast<int>(dtg_dist_data_[static_cast<std::size_t>(off + nv)]) -
                         static_cast<int>(dtg_dist_data_[static_cast<std::size_t>(off + ov)]);
                }
            } else {
                ++nov_op_stamp;
                auto upd_f = [&](int f) noexcept {
                    if (f < 0 || f >= n_base) return;
                    const int v = fdr_.fact_to_var(f);
                    if (use_struct_tx && eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) return;
                    const int off = dtg_var_offset_[static_cast<std::size_t>(v)];
                    if (off < 0) return;
                    if (var_seen_stamp[static_cast<std::size_t>(v)] == nov_op_stamp) return;
                    var_seen_stamp[static_cast<std::size_t>(v)] = nov_op_stamp;
                    const int ov = fdr_.read_var_packed(cur_packed.data(), v);
                    const int nv = fdr_.read_var_packed(next_packed.data(), v);
                    if (nv != ov) {
                        d += static_cast<int>(dtg_dist_data_[static_cast<std::size_t>(off + nv)]) -
                             static_cast<int>(dtg_dist_data_[static_cast<std::size_t>(off + ov)]);
                    }
                };
                for (int f : op_ref.add_effects) upd_f(f);
                for (int f : op_ref.del_effects) upd_f(f);
                for (int ci : scratch_fired) {
                    const auto& ce = op_ref.cond_effects[static_cast<std::size_t>(ci)];
                    for (int f : ce.adds) upd_f(f);
                    for (int f : ce.dels) upd_f(f);
                }
            }
            return static_cast<std::uint16_t>(std::clamp(d, 0, 65535));
        };

        std::uint32_t split_idle_anc = u;
        std::uint64_t split_anc_pk = parent_pk;
        split_anc_ops.clear();
        if (cur_is_locked && num_vars_ > 0) {
            std::int32_t anc = static_cast<std::int32_t>(u);
            int hops = 0;
            while (anc >= 0 && hops < max_split_anc_hops &&
                   is_split_locked_packed(arena.get(static_cast<std::uint32_t>(anc)))) {
                const auto& am = metas[static_cast<std::size_t>(anc)];
                if (am.op_id >= 0) split_anc_ops.push_back(am.op_id);
                anc = am.parent_id;
                ++hops;
            }
            if (anc >= 0) {
                split_idle_anc = static_cast<std::uint32_t>(anc);
                split_anc_pk = extras[split_idle_anc].part_key;
            }
        }
        auto collect_split_full_changed = [&](const GroundOperator& op_ref,
                                              const std::vector<int>* chain_ops_ptr = nullptr) {
            split_full_changed_atoms.clear();
            const std::uint64_t* anc_pk_ptr = arena.get(split_idle_anc);
            ++split_op_stamp;
            auto chk = [&](int f) {
                if (f < 0 || f >= n_base) return;
                const int v = fdr_.fact_to_var(f);
                if (eff_var_is_tx[static_cast<std::size_t>(v)] != 0U) return;
                if (split_seen_stamp[static_cast<std::size_t>(v)] == split_op_stamp) return;
                split_seen_stamp[static_cast<std::size_t>(v)] = split_op_stamp;
                const int av = fdr_.read_var_packed(anc_pk_ptr, v);
                const int nv = fdr_.read_var_packed(next_packed.data(), v);
                if (nv != av) {
                    const std::uint64_t a =
                        static_cast<std::uint64_t>(var_atom_offset_[static_cast<std::size_t>(v)] + nv);
                    if (eff_atom_is_tx[static_cast<std::size_t>(a)] == 0U) {
                        split_full_changed_atoms.push_back(ChangedAtom{v, a});
                    }
                }
            };
            for (int f : op_ref.add_effects) chk(f);
            for (int f : op_ref.del_effects) chk(f);
            for (int ci : scratch_fired) {
                const auto& ce = op_ref.cond_effects[static_cast<std::size_t>(ci)];
                for (int f : ce.adds) chk(f);
                for (int f : ce.dels) chk(f);
            }
            if (chain_ops_ptr != nullptr && chain_ops_ptr->size() > 1ULL) {
                for (std::size_t k = 1ULL; k < chain_ops_ptr->size(); ++k) {
                    const auto& cop =
                        task_.operators[static_cast<std::size_t>((*chain_ops_ptr)[k])];
                    for (int f : cop.add_effects) chk(f);
                    for (int f : cop.del_effects) chk(f);
                    for (const auto& ce : cop.cond_effects) {
                        for (int f : ce.adds) chk(f);
                        for (int f : ce.dels) chk(f);
                    }
                }
            }
            for (int oid : split_anc_ops) {
                const auto& aop = task_.operators[static_cast<std::size_t>(oid)];
                for (int f : aop.add_effects) chk(f);
                for (int f : aop.del_effects) chk(f);
                for (const auto& ce : aop.cond_effects) {
                    for (int f : ce.adds) chk(f);
                    for (int f : ce.dels) chk(f);
                }
            }
        };

        auto commit_tx_intermediates = [&](int init_op_id,
                                           bool is_collapsed,
                                           std::uint32_t& eff_par,
                                           int& eff_op,
                                           std::uint32_t& eff_depth) {
            eff_par = u;
            eff_op = init_op_id;
            eff_depth = cur_g_depth + 1U;
            if (!is_collapsed || tx_chain_ops.size() <= 1ULL) return;
            const std::size_t n_inter = tx_chain_ops.size() - 1ULL;
            std::uint32_t cur_lm_off = use_lm ? metas[u].lm_word_offset : UINT32_MAX;
            for (std::size_t si = 0; si < n_inter; ++si) {
                const std::uint64_t* spk =
                    tx_step_packed_buf.data() + si * static_cast<std::size_t>(words_per_state);
                SearchNodeMeta sm;
                sm.parent_id = static_cast<std::int32_t>(eff_par);
                sm.op_id = tx_chain_ops[si];
                sm.g_depth = cur_g_depth + 1U + static_cast<std::uint32_t>(si);
                sm.flags = 1U; // marked expanded; never pushed to open
                if (use_lm) {
                    fdr_.unpack(spk, tx_ws);
                    const int h_lm_s =
                        lm_graph_.evaluate_h(tx_ws, lm_arena.ptr(cur_lm_off), scratch_lm.data());
                    if (std::memcmp(scratch_lm.data(), lm_arena.ptr(cur_lm_off),
                                    lm_words * sizeof(std::uint64_t)) != 0) {
                        const std::uint32_t new_off = lm_arena.allocate();
                        std::memcpy(lm_arena.ptr(new_off), scratch_lm.data(),
                                    lm_words * sizeof(std::uint64_t));
                        cur_lm_off = new_off;
                    }
                    sm.lm_word_offset = cur_lm_off;
                    sm.h_lm = h_lm_s;
                }
                std::uint32_t sid = 0;
                if (!orbit_active) {
                    auto [ins_id, inserted] = visited.insert_if_absent(spk, arena, sm, metas);
                    if (inserted) {
                        sid = ins_id;
                    } else {
                        sid = arena.push_state(spk);
                        metas.push_back(sm);
                    }
                } else {
                    opts.orbit_sym->canonicalize_packed(spk, canon_packed.data());
                    auto [ins_id, inserted] =
                        visited.insert_if_absent(canon_packed.data(), canon_arena, sm, metas);
                    if (inserted) {
                        (void)arena.push_state(spk);
                        sid = ins_id;
                    } else {
                        (void)canon_arena.push_state(canon_packed.data());
                        sid = arena.push_state(spk);
                        metas.push_back(sm);
                    }
                }
                BfwsNodeExtra sextra;
                sextra.r_plan_id = cur_r_pid;
                sextra.r_mask_idx = cur_r_midx;
                sextra.r_count = cur_r_count;
                sextra.h_count = cur_h_count;
                sextra.g_goals = cur_g_goals;
                sextra.ancestor_h_count = cur_anc_h;
                sextra.ancestor_r_depth = cur_anc_rd;
                sextra.flags = use_lm ? 2U : 0U;
                sextra.h_dtg = static_cast<std::uint16_t>(cur_h_dtg);
                sextra.part_key = parent_pk;
                sextra.ng_epoch = nogoods_ ? nogoods_->clause_epoch() : 0ULL;
                extras.push_back(sextra);
                eff_par = sid;
            }
            eff_op = tx_chain_ops.back();
            eff_depth = cur_g_depth + static_cast<std::uint32_t>(tx_chain_ops.size());
        };

        std::size_t child_idx = 0;
        for (int op_id : candidate_ops) {
            if ((has_axioms && (child_idx & 7ULL) == 0ULL) || ((child_idx & 127ULL) == 0ULL)) {
                if (opts.use_v30_bfws && child_idx >= 128ULL && ((child_idx & 127ULL) == 0ULL)) {
                    if (check_bfws_mem_limit()) {
                        timed_or_stalled_out = true;
                        break;
                    }
                    pre_w1_now = pre_insert_w1 && lazy_mode_active;
                    lazy_w2_now = use_lazy_q_w2 && lazy_mode_active;
                    allow_eager_w1_promote =
                        opts.use_v27_mem_nov && !lazy_w2_now && opts.prune_above_width &&
                        opts.max_width == 2;
                }
                guard_.check_periodic(has_axioms);
                const double now_c = guard_.elapsed_sec();
                if (now_c >= effective_deadline(now_c)) {
                    timed_or_stalled_out = true;
                    break;
                }
            }
            ++child_idx;
            const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
            scratch_fired.clear();
            if (op.cond_effects.empty()) {
                fdr_.apply_to_packed_strips(op, cur_packed.data(), next_packed.data());
            } else {
                fdr_.apply_to_packed(op, cur_ws, cur_packed.data(), next_packed.data(), scratch_fired);
            }

            bool child_is_locked_packed =
                split_transparent && (num_vars_ > 0) && is_split_locked_packed(next_packed.data());

            std::uint64_t next_hash = 0;
            bool pre_checked_visited = false;
            if (opts.use_v23_bfws || pre_insert_w1 || use_lazy_q_w2) {
                // Single-probe duplicate check BEFORE nogoods, static potentials, and axioms:
                // hashes next_packed (or canon_packed) ONCE and reuses next_hash on insert!
                const std::uint32_t cid = visited_hash_and_find(next_packed.data(), next_hash);
                if (cid != BfwsStateHashSet::EMPTY) {
                    if (allow_eager_w1_promote &&
                        (metas[cid].flags & (1U | 2U | kFlagInQW1)) == 0U &&
                        extras[cid].g_goals < cur_g_goals &&
                        (!orbit_active ||
                         std::memcmp(arena.get(cid), next_packed.data(),
                                     static_cast<std::size_t>(words_per_state) *
                                         sizeof(std::uint64_t)) == 0)) {
                        // Unpolluted q_w1 promotion: cid is unexpanded in q_rest (so it cannot
                        // be an ancestor of expanded parent u). Promote to q_w1 if reaching cid
                        // via (u, op_id) achieves w=1 novelty in the new (h, r) partition.
                        const int child_g_goals = extras[cid].g_goals;
                        std::int32_t child_r_count = cur_r_count;
                        std::array<std::uint64_t, kRMaskWords> new_r_mask{};
                        bool cleared_any = false;
                        int child_h_count = child_g_goals;
                        std::uint64_t child_pk = 0;
                        bool is_pref_lm = false;
                        bool is_pref_r = false;
                        bool child_lm_stale = false;
                        compute_child_counters(op_id, op, child_g_goals, child_r_count,
                                               new_r_mask, cleared_any, child_h_count, child_pk,
                                               is_pref_lm, is_pref_r, child_lm_stale);

                        const bool is_pref = (is_pref_lm || is_pref_r);
                        const bool defer_pure_transfer =
                            opts.use_v23_potentials &&
                            potentials_ != nullptr &&
                            potentials_->is_active() &&
                            !is_pref &&
                            potentials_->is_pure_transfer_op(op_id) &&
                            potentials_->pure_transfer_dst_height(op_id, cur_packed.data()) > 0;

                        bool prom_w1 = false;
                        if (child_is_locked_packed) {
                            prom_w1 = true;
                        } else if (!defer_pure_transfer) {
                            if (!orbit_active) {
                                collect_changed_vars(op);
                            }
                            if (cur_is_locked && num_vars_ > 0) {
                                const std::uint64_t* p_nov_pk =
                                    orbit_active ? canon_arena.get(split_idle_anc)
                                                 : arena.get(split_idle_anc);
                                const std::uint64_t* c_nov_pk =
                                    orbit_active ? canon_packed.data() : next_packed.data();
                                if (!orbit_active) collect_split_full_changed(op);
                                prom_w1 = test_w1_gen(
                                    split_anc_pk, child_pk, p_nov_pk, c_nov_pk, op, scratch_fired,
                                    orbit_active ? nullptr : &split_full_changed_atoms,
                                    orbit_active ? nullptr : &child_changed_vars);
                            } else {
                                const std::uint64_t* p_nov_pk =
                                    orbit_active ? canon_arena.get(u) : cur_packed.data();
                                const std::uint64_t* c_nov_pk =
                                    orbit_active ? canon_packed.data() : next_packed.data();
                                prom_w1 = test_w1_gen(parent_pk, child_pk, p_nov_pk, c_nov_pk, op,
                                                      scratch_fired);
                            }
                        }
                        if (prom_w1) {
                            std::uint32_t child_r_midx = cur_r_midx;
                            if (cleared_any) {
                                child_r_midx = static_cast<std::uint32_t>(r_masks.size());
                                r_masks.push_back(new_r_mask);
                            }
                            metas[cid].parent_id = static_cast<std::int32_t>(u);
                            metas[cid].op_id = op_id;
                            metas[cid].g_depth = cur_g_depth + 1U;
                            metas[cid].flags |= kFlagInQW1;

                            BfwsNodeExtra& ce = extras[cid];
                            ce.r_plan_id = cur_r_pid;
                            ce.r_mask_idx = child_r_midx;
                            ce.r_count = child_r_count;
                            ce.h_count = child_h_count;
                            ce.ancestor_h_count = cur_anc_h;
                            ce.ancestor_r_depth = cur_anc_rd;
                            ce.flags = child_lm_stale ? 1U : 0U;
                            ce.part_key = child_pk;

                            const std::uint8_t pref_rank = is_pref ? 0 : 1;
                            const std::uint32_t prom_entry_depth =
                                compute_w1_entry_depth(cur_g_depth + 1U, op_id, is_pref, true);
                            q_w1.push(BfwsOpenEntry{
                                pref_rank,
                                static_cast<std::uint16_t>(use_dtg_now ? ce.h_dtg : 0U),
                                child_h_count, child_r_count,
                                prom_entry_depth, next_entry_seq(op_id), cid
                            });
                        }
                    }
                    continue;
                }
                pre_checked_visited = true;
            } else if (opts.use_v22_hygiene) {
                if (visited_find_state(next_packed.data()) != BfwsStateHashSet::EMPTY) {
                    continue;
                }
            }

            // v0.29 Pure-Transfer Ordering BEFORE Potential/Flow-LP Evaluation:
            // Pure transfers into non-zero recipients never decrease Phi or move cargos/carriers.
            // In 1-BFWS, deferred or non-novel pure transfers are dropped immediately without
            // spending Flow-LP/MSF time; in lazy 2-BFWS, their potential check defers to pop time.
            const bool op_is_pref_early =
                (op_pref_lm_tag[static_cast<std::size_t>(op_id)] == expand_id) ||
                (op_pref_r_tag[static_cast<std::size_t>(op_id)] == expand_id);
            const bool v29_pure_xfer_into_nz =
                opts.use_v29_bfws && opts.use_v23_potentials && !child_is_locked_packed &&
                potentials_ != nullptr && potentials_->is_active() &&
                potentials_->is_pure_transfer_op(op_id) &&
                potentials_->pure_transfer_dst_height(op_id, cur_packed.data()) > 0;
            const bool v29_defer_pure_xfer = v29_pure_xfer_into_nz && !op_is_pref_early;
            if (v29_defer_pure_xfer && opts.prune_above_width && opts.max_width == 1 &&
                fast_goal_path) {
                if (fdr_.is_goal_packed(next_packed.data())) {
                    ++out_res.generated;
                    out_res.status = SearchStatus::Solved;
                    out_res.plan = reconstruct_bfws_plan(task_, metas, u, out_res.plan_cost);
                    out_res.plan_cost += op.cost;
                    out_res.plan.emplace_back(task_.op_name(op_id));
                    out_res.phase = opts.phase_name;
                    if (out_best_goals) *out_best_goals = 0;
                    if (out_best_lm) *out_best_lm = 0;
                    return true;
                }
                continue;
            }

            bool changed_collected = false;
            if (has_active_nogoods || (potentials_ && potentials_->is_active()) ||
                has_active_acyc || has_active_freeze) {
                collect_changed_vars(op);
                changed_collected = true;
            }
            if (has_active_nogoods) {
                if (nogoods_->matches_changed(next_packed.data(), child_changed_vars)) {
                    nogoods_->note_pruned();
                    continue;
                }
            }
            if (v29_pure_xfer_into_nz && op_is_pref_early &&
                opts.prune_above_width && opts.max_width == 1 &&
                fast_goal_path && num_vars_ > 0 && !cur_is_locked && !orbit_active) {
                if (fdr_.is_goal_packed(next_packed.data())) {
                    ++out_res.generated;
                    out_res.status = SearchStatus::Solved;
                    out_res.plan = reconstruct_bfws_plan(task_, metas, u, out_res.plan_cost);
                    out_res.plan_cost += op.cost;
                    out_res.plan.emplace_back(task_.op_name(op_id));
                    out_res.phase = opts.phase_name;
                    if (out_best_goals) *out_best_goals = 0;
                    if (out_best_lm) *out_best_lm = 0;
                    return true;
                }
                const int px_g = fdr_.count_unsatisfied_goals_packed(next_packed.data());
                std::int32_t px_r = cur_r_count;
                std::array<std::uint64_t, kRMaskWords> px_mask{};
                bool px_clr = false;
                int px_h = px_g;
                std::uint64_t px_pk = 0;
                bool px_plm = false;
                bool px_pr = false;
                bool px_stale = false;
                compute_child_counters(op_id, op, px_g, px_r, px_mask, px_clr, px_h, px_pk,
                                       px_plm, px_pr, px_stale);
                if (px_pk == parent_pk && !peek_w1_same_pk(px_pk, changed_atoms)) {
                    continue;
                }
            }
            const bool v29_defer_pot_to_lazy_pop = v29_defer_pure_xfer && lazy_w2_now;
            if (!v29_defer_pot_to_lazy_pop && potentials_ && potentials_->is_active()) {
                if (potentials_->matches_static_changed(next_packed.data(), child_changed_vars)) {
                    ++dead_ends;
                    potentials_->note_pruned();
                    continue;
                }
            }
            if (has_active_acyc &&
                acyclic_deadends_->touches_changed(child_changed_vars) &&
                acyclic_deadends_->is_dead_end(next_packed.data(), /*full_up=*/false)) {
                ++dead_ends;
                acyclic_deadends_->note_pruned();
                continue;
            }
            if (has_active_freeze &&
                freeze_deadends_->touches_changed(child_changed_vars) &&
                freeze_deadends_->is_dead_end(next_packed.data(), /*full_matching=*/false)) {
                ++dead_ends;
                freeze_deadends_->note_pruned();
                continue;
            }
            if (use_por_filter && por_->is_dead_end(next_packed.data())) {
                ++dead_ends;
                continue;
            }

            // v0.30 Locked-State 0-Succ Discard (all verified structural non-idle phases) &
            // Forced-Step Collapse (pure-intermediate phases only):
            // Immediately prunes deadlocked tx branches (0 applicable ops -> zero arena/open bytes)
            // and contracts deterministic 1-successor pure-tx corridors (up to depth 8) while
            // discarding on-chain cycles and preserving 100% exact plan reconstruction.
            bool tx_collapsed = false;
            if (use_tx_collapse || use_tx_impure_zero_succ) {
                const int c_phase =
                    (static_cast<std::size_t>(op_id) < struct_op_dest_phase_.size())
                        ? static_cast<int>(struct_op_dest_phase_[static_cast<std::size_t>(op_id)])
                        : -1;
                const bool c_in_pure =
                    use_tx_collapse &&
                    c_phase > 0 &&
                    static_cast<std::size_t>(c_phase) < struct_phase_is_pure_.size() &&
                    struct_phase_is_pure_[static_cast<std::size_t>(c_phase)] != 0U;
                const bool c_impure_zero_probe =
                    !c_in_pure && use_tx_impure_zero_succ && c_phase > 0;
                if ((c_in_pure || c_impure_zero_probe) && !fdr_.is_goal_packed(next_packed.data())) {
                    if (c_in_pure && tx_needs_ws) fdr_.unpack(next_packed.data(), tx_ws);
                    sg_.generate_applicable(next_packed.data(), tx_ws, tx_probe_ops);
                    if (tx_probe_ops.empty()) {
                        ++dead_ends;
                        ++tx_zero_succ_pruned;
                        continue;
                    }
                    if (c_in_pure && tx_probe_ops.size() == 1ULL) {
                        tx_chain_ops.clear();
                        tx_chain_ops.push_back(op_id);
                        tx_step_packed_buf.clear();
                        bool tx_discard = false;
                        bool tx_solved = false;
                        int tx_steps = 0;
                        const std::size_t tx_state_bytes =
                            static_cast<std::size_t>(words_per_state) * sizeof(std::uint64_t);
                        while (tx_steps < 8 && tx_probe_ops.size() == 1ULL) {
                            const std::size_t old_sz = tx_step_packed_buf.size();
                            tx_step_packed_buf.resize(old_sz + static_cast<std::size_t>(words_per_state));
                            std::memcpy(
                                tx_step_packed_buf.data() + old_sz,
                                next_packed.data(),
                                tx_state_bytes);

                            const int fop_id = tx_probe_ops[0];
                            const auto& fop = task_.operators[static_cast<std::size_t>(fop_id)];
                            if (fop.cond_effects.empty()) {
                                fdr_.apply_to_packed_strips(fop, next_packed.data(),
                                                            tx_tmp_packed.data());
                            } else {
                                if (!tx_needs_ws) fdr_.unpack(next_packed.data(), tx_ws);
                                tx_fired_buf.clear();
                                fdr_.apply_to_packed(fop, tx_ws, next_packed.data(),
                                                     tx_tmp_packed.data(), tx_fired_buf);
                            }
                            next_packed.swap(tx_tmp_packed);
                            tx_chain_ops.push_back(fop_id);
                            ++tx_steps;
                            tx_collapsed = true;

                            if (fdr_.is_goal_packed(next_packed.data())) {
                                tx_solved = true;
                                break;
                            }
                            bool on_chain_cycle =
                                (std::memcmp(next_packed.data(), cur_packed.data(),
                                             tx_state_bytes) == 0);
                            if (!on_chain_cycle) {
                                const std::size_t n_prev =
                                    tx_step_packed_buf.size() /
                                    static_cast<std::size_t>(words_per_state);
                                for (std::size_t pi = 0; pi < n_prev; ++pi) {
                                    if (std::memcmp(
                                            next_packed.data(),
                                            tx_step_packed_buf.data() +
                                                pi * static_cast<std::size_t>(words_per_state),
                                            tx_state_bytes) == 0) {
                                        on_chain_cycle = true;
                                        break;
                                    }
                                }
                            }
                            if (on_chain_cycle) {
                                tx_discard = true;
                                break;
                            }
                            std::uint64_t nh = 0;
                            if (visited_hash_and_find(next_packed.data(), nh) !=
                                BfwsStateHashSet::EMPTY) {
                                tx_discard = true;
                                break;
                            }
                            next_hash = nh;
                            if (has_active_nogoods && nogoods_->matches_any(next_packed.data())) {
                                ++dead_ends;
                                nogoods_->note_pruned();
                                tx_discard = true;
                                break;
                            }
                            if (potentials_ && potentials_->is_active() &&
                                potentials_->matches_static(next_packed.data())) {
                                ++dead_ends;
                                potentials_->note_pruned();
                                tx_discard = true;
                                break;
                            }
                            if (has_active_acyc &&
                                acyclic_deadends_->is_dead_end(next_packed.data(), /*full_up=*/false)) {
                                ++dead_ends;
                                acyclic_deadends_->note_pruned();
                                tx_discard = true;
                                break;
                            }
                            if (has_active_freeze &&
                                freeze_deadends_->is_dead_end(next_packed.data(), /*full_matching=*/false)) {
                                ++dead_ends;
                                freeze_deadends_->note_pruned();
                                tx_discard = true;
                                break;
                            }
                            if (use_por_filter && por_->is_dead_end(next_packed.data())) {
                                ++dead_ends;
                                tx_discard = true;
                                break;
                            }

                            const int n_phase =
                                (static_cast<std::size_t>(fop_id) < struct_op_dest_phase_.size())
                                    ? static_cast<int>(
                                          struct_op_dest_phase_[static_cast<std::size_t>(fop_id)])
                                    : -1;
                            if (n_phase <= 0) {
                                break;
                            }
                            const bool n_in_pure =
                                static_cast<std::size_t>(n_phase) < struct_phase_is_pure_.size() &&
                                struct_phase_is_pure_[static_cast<std::size_t>(n_phase)] != 0U;
                            if (!n_in_pure) {
                                if (use_tx_impure_zero_succ) {
                                    sg_.generate_applicable(next_packed.data(), tx_ws, tx_probe_ops);
                                    if (tx_probe_ops.empty()) {
                                        ++dead_ends;
                                        ++tx_zero_succ_pruned;
                                        tx_discard = true;
                                    }
                                }
                                break;
                            }
                            if (tx_needs_ws) fdr_.unpack(next_packed.data(), tx_ws);
                            sg_.generate_applicable(next_packed.data(), tx_ws, tx_probe_ops);
                            if (tx_probe_ops.empty()) {
                                ++dead_ends;
                                ++tx_zero_succ_pruned;
                                tx_discard = true;
                                break;
                            }
                        }
                        if (tx_discard) {
                            continue;
                        }
                        if (tx_solved) {
                            ++out_res.generated;
                            ++tx_chains_collapsed;
                            out_res.status = SearchStatus::Solved;
                            out_res.plan =
                                reconstruct_bfws_plan(task_, metas, u, out_res.plan_cost);
                            for (int oid : tx_chain_ops) {
                                out_res.plan_cost +=
                                    task_.operators[static_cast<std::size_t>(oid)].cost;
                                out_res.plan.emplace_back(task_.op_name(oid));
                            }
                            out_res.phase = opts.phase_name;
                            if (out_best_goals) *out_best_goals = 0;
                            if (out_best_lm) *out_best_lm = 0;
                            if (opts.trace) {
                                std::cerr << "bfws=" << opts.phase_name
                                          << " solved len=" << out_res.plan.size()
                                          << " exp=" << local_expanded
                                          << " r_evals=" << r_recomputes
                                          << " dead=" << dead_ends
                                          << " elapsed=" << guard_.elapsed_sec() << '\n';
                            }
                            return true;
                        }
                        if (tx_collapsed) {
                            ++tx_chains_collapsed;
                            child_is_locked_packed = is_split_locked_packed(next_packed.data());
                            changed_collected = false;
                        }
                    }
                }
            }

            if (pre_w1_now || lazy_w2_now) {
                // v0.27 adaptive pre-insert goal check & w=1 novelty gate once cur_bytes >= lazy_thresh!
                bool is_goal = false;
                int child_g_goals = cur_g_goals;
                eval_child_goals(op, changed_collected, is_goal, child_g_goals);

                if (is_goal) {
                    ++out_res.generated;
                    out_res.status = SearchStatus::Solved;
                    out_res.plan = reconstruct_bfws_plan(task_, metas, u, out_res.plan_cost);
                    if (tx_collapsed) {
                        for (int oid : tx_chain_ops) {
                            out_res.plan_cost +=
                                task_.operators[static_cast<std::size_t>(oid)].cost;
                            out_res.plan.emplace_back(task_.op_name(oid));
                        }
                    } else {
                        out_res.plan_cost += op.cost;
                        out_res.plan.emplace_back(task_.op_name(op_id));
                    }
                    out_res.phase = opts.phase_name;
                    if (out_best_goals) *out_best_goals = 0;
                    if (out_best_lm) *out_best_lm = 0;
                    if (opts.trace) {
                        std::cerr << "bfws=" << opts.phase_name
                                  << " solved len=" << out_res.plan.size()
                                  << " exp=" << local_expanded
                                  << " r_evals=" << r_recomputes
                                  << " dead=" << dead_ends
                                  << " elapsed=" << guard_.elapsed_sec() << '\n';
                    }
                    return true;
                }

                const bool child_is_locked =
                    split_transparent &&
                    ((num_vars_ > 0) ? child_is_locked_packed : is_split_locked_ws(next_ws));
                if (child_is_locked && eff_idle_is_goal) {
                    child_g_goals = std::max(1, child_g_goals - 1);
                }

                std::int32_t child_r_count = cur_r_count;
                std::array<std::uint64_t, kRMaskWords> new_r_mask{};
                bool cleared_any = false;
                int child_h_count = child_g_goals;
                std::uint64_t child_pk = 0;
                bool is_pref_lm = false;
                bool is_pref_r = false;
                bool child_lm_stale = false;
                compute_child_counters(op_id, op, child_g_goals, child_r_count, new_r_mask,
                                       cleared_any, child_h_count, child_pk, is_pref_lm, is_pref_r,
                                       child_lm_stale, tx_collapsed ? &tx_chain_ops : nullptr);

                const bool is_pref = (is_pref_lm || is_pref_r);
                const bool defer_pure_transfer =
                    !tx_collapsed &&
                    opts.use_v23_potentials &&
                    potentials_ != nullptr &&
                    potentials_->is_active() &&
                    !is_pref &&
                    potentials_->is_pure_transfer_op(op_id) &&
                    potentials_->pure_transfer_dst_height(op_id, cur_packed.data()) > 0;

                bool is_w1 = false;
                if (child_is_locked) {
                    // v0.29/v0.30 split-lock transparent pass-through: never prune intermediate locked
                    // state or pollute nov1/nov2 with transaction lock facts!
                    is_w1 = true;
                } else if (!defer_pure_transfer) {
                    if (!orbit_active && !changed_collected) {
                        if (tx_collapsed) {
                            collect_changed_vars_chain(tx_chain_ops);
                        } else {
                            collect_changed_vars(op);
                        }
                        changed_collected = true;
                    }
                    if (cur_is_locked && num_vars_ > 0) {
                        const std::uint64_t* p_nov_pk =
                            orbit_active ? canon_arena.get(split_idle_anc)
                                         : arena.get(split_idle_anc);
                        const std::uint64_t* c_nov_pk =
                            orbit_active ? canon_packed.data() : next_packed.data();
                        if (!orbit_active) {
                            collect_split_full_changed(op, tx_collapsed ? &tx_chain_ops : nullptr);
                        }
                        is_w1 = test_w1_gen(
                            split_anc_pk, child_pk, p_nov_pk, c_nov_pk, op, scratch_fired,
                            orbit_active ? nullptr : &split_full_changed_atoms,
                            orbit_active ? nullptr : &child_changed_vars);
                    } else {
                        const std::uint64_t* p_nov_pk =
                            orbit_active ? canon_arena.get(u) : cur_packed.data();
                        const std::uint64_t* c_nov_pk =
                            orbit_active ? canon_packed.data() : next_packed.data();
                        is_w1 = test_w1_gen(parent_pk, child_pk, p_nov_pk, c_nov_pk, op,
                                            scratch_fired);
                    }
                }

                if (tx_collapsed && use_dtg_track && !changed_collected) {
                    collect_changed_vars_chain(tx_chain_ops);
                    changed_collected = true;
                }
                const std::uint16_t child_h_dtg = compute_child_h_dtg(op, changed_collected);
                const std::uint16_t entry_h_dtg = use_dtg_now ? child_h_dtg : 0U;

                if (!is_w1) {
                    if (pre_w1_now) {
                        // 1-BFWS under memory pressure: drop pruned !w1 child with ZERO arena/visited bytes!
                        continue;
                    }
                    if (lazy_w2_now &&
                        (!free_lazy_edges.empty() ||
                         lazy_edges.size() < static_cast<std::size_t>(kBfwsLazyEdgeBit))) {
                        // Deduplicate identical (state_hash, partition_key) lazy edges via 2 MiB Bloom filter.
                        if (lazy_seen_bloom.empty()) {
                            lazy_seen_bloom.assign(kLazyBloomWords, 0ULL);
                        }
                        const std::uint64_t lh1 = hash64_2(next_hash, child_pk);
                        const std::uint64_t lh2 = splitmix64(lh1 ^ 0x9e3779b97f4a7c15ULL);
                        const std::uint64_t b1 = lh1 & kLazyBloomMask;
                        const std::uint64_t b2 = lh2 & kLazyBloomMask;
                        const std::uint64_t m1 = 1ULL << (b1 & 63ULL);
                        const std::uint64_t m2 = 1ULL << (b2 & 63ULL);
                        std::uint64_t& w1_ref = lazy_seen_bloom[static_cast<std::size_t>(b1 >> 6)];
                        std::uint64_t& w2_ref = lazy_seen_bloom[static_cast<std::size_t>(b2 >> 6)];
                        const bool hit1 = (w1_ref & m1) != 0ULL;
                        const bool hit2 = (w2_ref & m2) != 0ULL;
                        if (hit1 && hit2) {
                            continue;
                        }
                        if (!hit1) {
                            w1_ref |= m1;
                            ++lazy_seen_bits_set;
                        }
                        if (!hit2) {
                            w2_ref |= m2;
                            ++lazy_seen_bits_set;
                        }
                        std::uint32_t eff_par = u;
                        int eff_op = op_id;
                        std::uint32_t eff_depth = cur_g_depth + 1U;
                        commit_tx_intermediates(op_id, tx_collapsed, eff_par, eff_op, eff_depth);
                        // 2-BFWS: defer !w1 child as a compact 24B recyclable lazy edge in q_rest!
                        const std::uint8_t le_flags =
                            static_cast<std::uint8_t>((child_lm_stale ? 1U : 0U) |
                                                      (v29_defer_pot_to_lazy_pop ? 2U : 0U));
                        const BfwsLazyEdge le{
                            eff_par,
                            eff_op,
                            child_g_goals,
                            le_flags,
                            nogoods_ ? nogoods_->clause_epoch() : 0ULL};
                        std::uint32_t eid = 0;
                        if (!free_lazy_edges.empty()) {
                            eid = free_lazy_edges.back();
                            free_lazy_edges.pop_back();
                            lazy_edges[eid] = le;
                            ++lazy_edges_recycled;
                        } else {
                            eid = static_cast<std::uint32_t>(lazy_edges.size());
                            lazy_edges.push_back(le);
                        }
                        const std::uint8_t pref_rank = is_pref ? 0 : 1;
                        q_rest.push(BfwsOpenEntry{
                            pref_rank, entry_h_dtg, child_h_count, child_r_count,
                            eff_depth, next_entry_seq(op_id), eid | kBfwsLazyEdgeBit});
                        continue;
                    }
                    if (v29_defer_pot_to_lazy_pop && potentials_ && potentials_->is_active() &&
                        potentials_->matches_static_changed(next_packed.data(), child_changed_vars)) {
                        ++dead_ends;
                        potentials_->note_pruned();
                        continue;
                    }
                }

                if (wide_child_batch &&
                    (static_cast<std::size_t>(arena.size()) & (arena.states_per_chunk() - 1ULL)) ==
                        0ULL &&
                    check_bfws_mem_limit(arena_chunk_bytes)) {
                    timed_or_stalled_out = true;
                    break;
                }

                std::uint32_t eff_par = u;
                int eff_op = op_id;
                std::uint32_t eff_depth = cur_g_depth + 1U;
                commit_tx_intermediates(op_id, tx_collapsed, eff_par, eff_op, eff_depth);

                SearchNodeMeta child_meta;
                child_meta.parent_id = static_cast<std::int32_t>(eff_par);
                child_meta.op_id = eff_op;
                child_meta.g_depth = eff_depth;
                child_meta.flags = 0U;
                std::uint32_t child_id = 0;
                if (!tx_collapsed) {
                    child_id = visited_insert_known_absent(next_packed.data(), next_hash, child_meta);
                } else {
                    auto [cid_ins, inserted] = visited_insert_if_absent(next_packed.data(), child_meta);
                    if (!inserted) continue;
                    child_id = cid_ins;
                }
                ++out_res.generated;

                std::uint32_t child_r_midx = cur_r_midx;
                if (cleared_any) {
                    child_r_midx = static_cast<std::uint32_t>(r_masks.size());
                    r_masks.push_back(new_r_mask);
                }

                BfwsNodeExtra cextra;
                cextra.r_plan_id = cur_r_pid;
                cextra.r_mask_idx = child_r_midx;
                cextra.r_count = child_r_count;
                cextra.h_count = child_h_count;
                cextra.g_goals = child_g_goals;
                cextra.ancestor_h_count = cur_anc_h;
                cextra.ancestor_r_depth = cur_anc_rd;
                cextra.flags = child_lm_stale ? 1U : 0U;
                cextra.h_dtg = child_h_dtg;
                cextra.part_key = child_pk;
                cextra.ng_epoch = nogoods_ ? nogoods_->clause_epoch() : 0ULL;
                extras.push_back(cextra);

                const std::uint8_t pref_rank = is_pref ? 0 : 1;
                const std::uint32_t entry_g_depth =
                    compute_w1_entry_depth(eff_depth, op_id, is_pref, is_w1);
                const BfwsOpenEntry c_entry{
                    pref_rank, entry_h_dtg, child_h_count, child_r_count,
                    entry_g_depth, next_entry_seq(op_id), child_id
                };
                if (is_w1) {
                    metas[child_id].flags |= kFlagInQW1;
                    q_w1.push(c_entry);
                } else {
                    q_rest.push(c_entry);
                }
                continue;
            }

            if (wide_child_batch &&
                (static_cast<std::size_t>(arena.size()) & (arena.states_per_chunk() - 1ULL)) ==
                    0ULL &&
                check_bfws_mem_limit(arena_chunk_bytes)) {
                timed_or_stalled_out = true;
                break;
            }

            std::uint32_t eff_par = u;
            int eff_op = op_id;
            std::uint32_t eff_depth = cur_g_depth + 1U;
            commit_tx_intermediates(op_id, tx_collapsed, eff_par, eff_op, eff_depth);

            SearchNodeMeta child_meta;
            child_meta.parent_id = static_cast<std::int32_t>(eff_par);
            child_meta.op_id = eff_op;
            child_meta.g_depth = eff_depth;
            child_meta.flags = 0U;

            std::uint32_t child_id = 0;
            if (!tx_collapsed && pre_checked_visited) {
                child_id = visited_insert_known_absent(next_packed.data(), next_hash, child_meta);
            } else {
                auto [cid, inserted] = visited_insert_if_absent(next_packed.data(), child_meta);
                if (!inserted) continue;
                child_id = cid;
            }
            ++out_res.generated;

            bool is_goal = false;
            int child_g_goals = cur_g_goals;
            eval_child_goals(op, changed_collected, is_goal, child_g_goals);

            if (is_goal) {
                out_res.status = SearchStatus::Solved;
                out_res.plan = reconstruct_bfws_plan(task_, metas, child_id, out_res.plan_cost);
                out_res.phase = opts.phase_name;
                if (out_best_goals) *out_best_goals = 0;
                if (out_best_lm) *out_best_lm = 0;
                if (opts.trace) {
                    std::cerr << "bfws=" << opts.phase_name
                              << " solved len=" << out_res.plan.size()
                              << " exp=" << local_expanded
                              << " r_evals=" << r_recomputes
                              << " dead=" << dead_ends
                              << " elapsed=" << guard_.elapsed_sec() << '\n';
                }
                return true;
            }

            const bool child_is_locked =
                split_transparent &&
                ((num_vars_ > 0) ? child_is_locked_packed : is_split_locked_ws(next_ws));
            if (child_is_locked && eff_idle_is_goal) {
                child_g_goals = std::max(1, child_g_goals - 1);
            }

            std::int32_t child_r_count = cur_r_count;
            std::array<std::uint64_t, kRMaskWords> new_r_mask{};
            bool cleared_any = false;
            int child_h_count = child_g_goals;
            std::uint64_t child_pk = 0;
            bool is_pref_lm = false;
            bool is_pref_r = false;
            bool child_lm_stale = false;
            compute_child_counters(op_id, op, child_g_goals, child_r_count, new_r_mask,
                                   cleared_any, child_h_count, child_pk, is_pref_lm, is_pref_r,
                                   child_lm_stale, tx_collapsed ? &tx_chain_ops : nullptr);

            std::uint32_t child_r_midx = cur_r_midx;
            if (cleared_any) {
                child_r_midx = static_cast<std::uint32_t>(r_masks.size());
                r_masks.push_back(new_r_mask);
            }

            const bool is_pref = (is_pref_lm || is_pref_r);
            const bool defer_pure_transfer =
                !tx_collapsed &&
                opts.use_v23_potentials &&
                potentials_ != nullptr &&
                potentials_->is_active() &&
                !is_pref &&
                potentials_->is_pure_transfer_op(op_id) &&
                potentials_->pure_transfer_dst_height(op_id, cur_packed.data()) > 0;

            bool is_w1 = false;
            if (child_is_locked) {
                // v0.29/v0.30 split-lock transparent pass-through: never prune intermediate locked
                // state or pollute nov1/nov2 with transaction lock facts!
                is_w1 = true;
            } else if (!defer_pure_transfer) {
                // Fast generation-time w=1 check (only collect changed vars on novel non-duplicate children
                // when not already collected for nogoods or incremental axioms!)
                if (!orbit_active && !changed_collected) {
                    if (tx_collapsed) {
                        collect_changed_vars_chain(tx_chain_ops);
                    } else {
                        collect_changed_vars(op);
                    }
                    changed_collected = true;
                }
                if (cur_is_locked && num_vars_ > 0) {
                    const std::uint64_t* p_nov_pk =
                        orbit_active ? canon_arena.get(split_idle_anc)
                                     : arena.get(split_idle_anc);
                    const std::uint64_t* c_nov_pk =
                        orbit_active ? canon_arena.get(child_id) : next_packed.data();
                    if (!orbit_active) {
                        collect_split_full_changed(op, tx_collapsed ? &tx_chain_ops : nullptr);
                    }
                    is_w1 = test_w1_gen(
                        split_anc_pk, child_pk, p_nov_pk, c_nov_pk, op, scratch_fired,
                        orbit_active ? nullptr : &split_full_changed_atoms,
                        orbit_active ? nullptr : &child_changed_vars);
                } else {
                    const std::uint64_t* p_nov_pk =
                        orbit_active ? canon_arena.get(u) : cur_packed.data();
                    const std::uint64_t* c_nov_pk =
                        orbit_active ? canon_arena.get(child_id) : next_packed.data();
                    is_w1 = test_w1_gen(parent_pk, child_pk, p_nov_pk, c_nov_pk, op,
                                        scratch_fired);
                }
            }

            if (tx_collapsed && use_dtg_track && !changed_collected) {
                collect_changed_vars_chain(tx_chain_ops);
                changed_collected = true;
            }
            const std::uint16_t child_h_dtg = compute_child_h_dtg(op, changed_collected);
            const std::uint16_t entry_h_dtg = use_dtg_now ? child_h_dtg : 0U;

            BfwsNodeExtra cextra;
            cextra.r_plan_id = cur_r_pid;
            cextra.r_mask_idx = child_r_midx;
            cextra.r_count = child_r_count;
            cextra.h_count = child_h_count;
            cextra.g_goals = child_g_goals;
            cextra.ancestor_h_count = cur_anc_h;
            cextra.ancestor_r_depth = cur_anc_rd;
            cextra.flags = child_lm_stale ? 1U : 0U;
            cextra.h_dtg = child_h_dtg;
            cextra.part_key = child_pk;
            cextra.ng_epoch = nogoods_ ? nogoods_->clause_epoch() : 0ULL;
            extras.push_back(cextra);

            const std::uint8_t pref_rank = is_pref ? 0 : 1;
            const std::uint32_t entry_g_depth =
                compute_w1_entry_depth(eff_depth, op_id, is_pref, is_w1);
            const BfwsOpenEntry c_entry{
                pref_rank, entry_h_dtg, child_h_count, child_r_count,
                entry_g_depth, next_entry_seq(op_id), child_id
            };
            if (is_w1) {
                metas[child_id].flags |= kFlagInQW1;
                q_w1.push(c_entry);
            } else if (!opts.prune_above_width || opts.max_width >= 2) {
                q_rest.push(c_entry);
            }
        }
        if (timed_or_stalled_out) break;
    }

    const bool exhausted = !timed_or_stalled_out && q_w1.empty() && q_rest.empty() && q_w3.empty();
    if (out_exhausted) *out_exhausted = exhausted;
    if (out_best_goals) *out_best_goals = best_goals;
    if (out_best_lm) *out_best_lm = use_lm ? best_lm : -1;
    if (opts.trace) {
        std::cerr << "bfws=" << opts.phase_name
                  << " stop empty=" << exhausted
                  << " exp=" << local_expanded
                  << " r_evals=" << r_recomputes
                  << " dead=" << dead_ends
                  << " best_g=" << best_goals
                  << " best_lm=" << best_lm
                  << " elapsed=" << guard_.elapsed_sec() << '\n';
    }

    if (exhausted && !opts.prune_above_width) {
        out_res.status = SearchStatus::Unsolvable;
        out_res.phase = opts.phase_name;
        return true;
    }
    return false;
}

} // namespace autoplan
