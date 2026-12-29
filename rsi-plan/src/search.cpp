#include "search.hpp"
#include "acyclic_deadends.hpp"
#include "bfws.hpp"
#include "continuation.hpp"
#include "decoupled.hpp"
#include "fast_axioms.hpp"
#include "freeze_deadends.hpp"
#include "nogoods.hpp"
#include "orbit_symmetry.hpp"
#include "por_oneshot.hpp"
#include "potential_deadends.hpp"
#include "red_black.hpp"
#include "restart.hpp"

#include "cea_heuristic.hpp"
#include "fdr.hpp"
#include "h2_mutexes.hpp"
#include "heuristic.hpp"
#include "landmarks.hpp"
#include "state_arena.hpp"
#include "successor_generator.hpp"
#include "symmetry.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#if defined(__GLIBC__)
#include <malloc.h>
#endif

namespace autoplan {

namespace v28_dec_detail {
std::size_t last_dom_pruned(const DecoupledEngine& e) noexcept;
std::size_t last_peak_cur_bytes(const DecoupledEngine& e) noexcept;
int last_best_goals(const DecoupledEngine& e) noexcept;
int last_best_lm(const DecoupledEngine& e) noexcept;
bool last_beat_paused(const DecoupledEngine& e) noexcept;
bool last_hit_vsize_guard(const DecoupledEngine& e) noexcept;
bool last_used_paged_heap(const DecoupledEngine& e) noexcept;
} // namespace v28_dec_detail

namespace {

enum OpenQueueIdx : int {
    Q_FF = 0,
    Q_FF_PREF = 1,
    Q_LM = 2,
    Q_LM_PREF = 3,
    Q_CEA = 4,
    Q_CEA_PREF = 5,
    Q_NOV = 6,
    Q_RES = 7,
    Q_RES_PREF = 8,
    Q_TYPE = 9
};
constexpr int kNumHeapQueues = 9;
constexpr int kNumQueues = 10;

constexpr std::uint32_t kIsEdgeBit = (1U << 31);
constexpr std::uint32_t kRefMask = kIsEdgeBit - 1U;

struct OpenEntry {
    float h = 0.0f;
    float tie_h = 0.0f;
    std::uint32_t seq = 0;
    std::uint32_t packed_ref = 0; // bit 31: 1 = edge_id (lazy), 0 = node_id (eager)

    bool is_edge() const noexcept { return (packed_ref & kIsEdgeBit) != 0U; }
    std::uint32_t ref_id() const noexcept { return packed_ref & kRefMask; }
    static bool is_edge_ref(std::uint32_t pref) noexcept { return (pref & kIsEdgeBit) != 0U; }
    static std::uint32_t unpack_ref_id(std::uint32_t pref) noexcept { return pref & kRefMask; }

    bool operator>(const OpenEntry& other) const noexcept {
        if (h != other.h) return h > other.h;
        if (tie_h != other.tie_h) return tie_h > other.tie_h;
        return seq > other.seq;
    }
};
static_assert(sizeof(OpenEntry) == 16);

constexpr std::size_t kNov1Words = 1ULL << 18; // 262,144 uint64_t = 2 MiB (2^24 bits)
constexpr std::size_t kNov1Bits = kNov1Words * 64ULL;
constexpr std::uint64_t kNov1Mask = kNov1Bits - 1ULL;
constexpr std::size_t kNov1EpochSize = 1ULL << 20; // 1,048,576 uint16_t = 2 MiB (O(1) epoch reset)
constexpr std::uint64_t kNov1EpochMask = kNov1EpochSize - 1ULL;
constexpr std::size_t kNov2Words = 1ULL << 19; // 524,288 uint64_t = 4 MiB (2^25 bits)
constexpr std::size_t kNov2Bits = kNov2Words * 64ULL;
constexpr std::uint64_t kNov2Mask = kNov2Bits - 1ULL;
constexpr std::size_t kMaxNoveltySample = 32;
constexpr std::size_t kPlateauInterval = 512;
constexpr std::size_t kEagerBranchingThreshold = 16;

// O(1) strided popcount fill-factor probe for Bloom novelty tables (64 words = 4,096 bits;
// ~50 ns per check, called periodically every 4,096 expansions for zero hot-loop overhead).
inline bool sampled_bitset_saturated(const std::vector<std::uint64_t>& bits) noexcept {
    if (bits.empty()) return false;
    constexpr std::size_t kSamples = 64ULL;
    const std::size_t n = bits.size();
    const std::size_t count = std::min(n, kSamples);
    const std::size_t stride = n / count;
    std::size_t set_bits = 0ULL;
    for (std::size_t i = 0; i < count; ++i) {
        set_bits += static_cast<std::size_t>(std::popcount(bits[i * stride]));
    }
    return set_bits > ((count * 64ULL) * 40ULL) / 100ULL;
}

inline bool sampled_epoch_saturated(const std::vector<std::uint16_t>& tbl,
                                    std::uint16_t cur_epoch) noexcept {
    if (tbl.empty()) return false;
    constexpr std::size_t kSamples = 256ULL;
    const std::size_t n = tbl.size();
    const std::size_t count = std::min(n, kSamples);
    const std::size_t stride = n / count;
    std::size_t set_slots = 0ULL;
    for (std::size_t i = 0; i < count; ++i) {
        if (tbl[i * stride] == cur_epoch) ++set_slots;
    }
    return set_slots > (count * 40ULL) / 100ULL;
}

inline std::uint64_t splitmix64(std::uint64_t x) noexcept {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

// Type-Based Exploration Open List (Xie, Muller & Holte, AAAI 2014):
// partitions open entries into uniform-sampling buckets keyed by (int(h_FF), g_depth).
// Deterministic O(1) push/pop using a flat open-addressing bucket table (~2-4 MiB cap).
class TypeBasedOpenList {
public:
    static constexpr std::size_t kMaxEntries = 500000;
    static constexpr std::size_t kMaxBuckets = 16384;

    bool empty() const noexcept { return active_buckets_.empty(); }
    std::size_t size() const noexcept { return total_entries_; }

    std::size_t bytes_used() const noexcept {
        return total_entries_ * sizeof(std::uint32_t) +
               buckets_.size() * sizeof(Bucket) +
               table_.capacity() * sizeof(Slot) +
               active_buckets_.capacity() * sizeof(std::uint32_t);
    }

    void seed(std::uint64_t s) noexcept {
        if (s != 0ULL) {
            rng_state_ ^= splitmix64(s);
        }
    }

    void clear() {
        table_.clear();
        buckets_.clear();
        active_buckets_.clear();
        total_entries_ = 0;
    }

    template <typename Fn>
    void clear_and_release(Fn&& on_ref) {
        for (const auto& b : buckets_) {
            for (std::uint32_t ref : b.entries) {
                on_ref(ref);
            }
        }
        clear();
    }

    bool push(int h_int, std::uint32_t g_depth, std::uint32_t packed_ref,
              bool* out_evicted = nullptr, std::uint32_t* out_evicted_ref = nullptr) {
        if (out_evicted) *out_evicted = false;
        const std::uint64_t key =
            (static_cast<std::uint64_t>(static_cast<std::uint32_t>(std::max(0, h_int))) << 32) |
            static_cast<std::uint64_t>(g_depth);
        std::uint32_t bid = find_or_insert_bucket(key);
        if (bid == kInactive) return false;
        Bucket& b = buckets_[bid];
        if (total_entries_ >= kMaxEntries) {
            if (!b.entries.empty()) {
                const std::size_t idx = next_rand(b.entries.size());
                if (out_evicted) *out_evicted = true;
                if (out_evicted_ref) *out_evicted_ref = b.entries[idx];
                b.entries[idx] = packed_ref;
                return true;
            }
        }
        if (b.entries.empty()) {
            b.active_pos = static_cast<std::uint32_t>(active_buckets_.size());
            active_buckets_.push_back(bid);
        }
        b.entries.push_back(packed_ref);
        ++total_entries_;
        return true;
    }

    std::uint32_t pop() {
        const std::size_t a_idx = next_rand(active_buckets_.size());
        const std::uint32_t bid = active_buckets_[a_idx];
        Bucket& b = buckets_[bid];
        const std::size_t e_idx = next_rand(b.entries.size());
        const std::uint32_t ref = b.entries[e_idx];
        b.entries[e_idx] = b.entries.back();
        b.entries.pop_back();
        --total_entries_;
        if (b.entries.empty()) {
            const std::uint32_t last_bid = active_buckets_.back();
            active_buckets_[a_idx] = last_bid;
            buckets_[last_bid].active_pos = static_cast<std::uint32_t>(a_idx);
            active_buckets_.pop_back();
            b.active_pos = kInactive;
        }
        return ref;
    }

private:
    static constexpr std::uint32_t kInactive = std::numeric_limits<std::uint32_t>::max();
    struct Bucket {
        std::vector<std::uint32_t> entries;
        std::uint32_t active_pos = kInactive;
    };
    struct Slot {
        std::uint64_t key = 0;
        std::uint32_t bid = kInactive;
    };

    void rehash(std::size_t new_cap) {
        std::vector<Slot> nt(new_cap);
        const std::size_t mask = new_cap - 1ULL;
        for (const Slot& s : table_) {
            if (s.bid == kInactive) continue;
            std::size_t pos = static_cast<std::size_t>(splitmix64(s.key)) & mask;
            while (nt[pos].bid != kInactive) pos = (pos + 1ULL) & mask;
            nt[pos] = s;
        }
        table_.swap(nt);
    }

    std::uint32_t find_or_insert_bucket(std::uint64_t key) {
        if (table_.empty()) {
            table_.resize(256);
        } else if (buckets_.size() * 2ULL >= table_.size()) {
            rehash(table_.size() * 2ULL);
        }
        const std::size_t mask = table_.size() - 1ULL;
        std::size_t pos = static_cast<std::size_t>(splitmix64(key)) & mask;
        while (table_[pos].bid != kInactive) {
            if (table_[pos].key == key) return table_[pos].bid;
            pos = (pos + 1ULL) & mask;
        }
        if (buckets_.size() >= kMaxBuckets) return kInactive;
        const std::uint32_t bid = static_cast<std::uint32_t>(buckets_.size());
        buckets_.emplace_back();
        table_[pos] = Slot{key, bid};
        return bid;
    }

    std::size_t next_rand(std::size_t n) noexcept {
        rng_state_ += 0x9e3779b97f4a7c15ULL;
        const std::uint64_t r = splitmix64(rng_state_);
        return static_cast<std::size_t>(r % static_cast<std::uint64_t>(n));
    }

    std::vector<Slot> table_;
    std::vector<Bucket> buckets_;
    std::vector<std::uint32_t> active_buckets_;
    std::size_t total_entries_ = 0;
    std::uint64_t rng_state_ = 0x243f6a8885a308d3ULL;
};

inline std::uint64_t hash64_2(std::uint64_t a, std::uint64_t b) noexcept {
    return splitmix64(splitmix64(a) ^ (b + 0x9e3779b97f4a7c15ULL));
}

inline std::uint64_t hash64_3(std::uint64_t a, std::uint64_t b, std::uint64_t c) noexcept {
    return splitmix64(hash64_2(a, b) ^ c);
}

inline std::uint64_t fdr_atom_tag(int var, int val) noexcept {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(var)) << 32) |
           static_cast<std::uint64_t>(static_cast<std::uint32_t>(val));
}

inline std::uint32_t pack_edge_ref(std::size_t edge_id) {
    if (edge_id >= static_cast<std::size_t>(kIsEdgeBit)) {
        throw ResourceLimitException("open-list edge_id exceeds 31-bit limit");
    }
    return static_cast<std::uint32_t>(edge_id) | kIsEdgeBit;
}

inline std::uint32_t pack_node_ref(std::uint32_t node_id) {
    if (node_id >= kIsEdgeBit) {
        throw ResourceLimitException("open-list node_id exceeds 31-bit limit");
    }
    return node_id;
}

inline bool test_and_set_bit(std::vector<std::uint64_t>& bits, std::uint64_t idx) noexcept {
    const std::size_t word = static_cast<std::size_t>(idx >> 6);
    const std::uint64_t mask = 1ULL << (idx & 63ULL);
    const bool was_set = (bits[word] & mask) != 0ULL;
    bits[word] |= mask;
    return !was_set;
}

template<class Visit>
void for_each_base_fact(const WorkingState& ws, int count, Visit visit) {
    for (int w = 0; w * 64 < count; ++w) {
        auto word = ws.words[w];
        while (word) {
            int f = w * 64 + std::countr_zero(word);
            if (f >= count || !visit(f)) return;
            word &= word - 1;
        }
    }
}

int count_unsat_goals(const Task& task, const WorkingState& ws) {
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

std::vector<std::string> reconstruct_plan(const Task& task,
                                          const PagedVector<SearchNodeMeta>& metas,
                                          std::uint32_t goal_id,
                                          double& total_cost) {
    std::vector<std::string> plan;
    total_cost = 0.0;
    const std::size_t max_steps = metas.size();
    std::int32_t cur = static_cast<std::int32_t>(goal_id);
    while (cur >= 0) {
        if (plan.size() > max_steps) {
            throw std::runtime_error("Internal error: cycle detected during plan reconstruction");
        }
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

std::size_t count_total_ces(const Task& t) {
    std::size_t total = 0;
    for (const auto& op : t.operators) {
        total += op.cond_effects.size();
    }
    return total;
}

bool can_run_h2_within_budget(const Task& task,
                              const ResourceGuard& guard,
                              bool fast_v19,
                              bool scale_v20,
                              bool v21_h2,
                              bool v22_hygiene = true,
                              bool v26_h2 = true,
                              bool v30_h2 = false) {
    const bool use_v21 = fast_v19 && v21_h2;
    const bool use_scale = fast_v19 && scale_v20;
    const int max_facts = use_v21 ? 25000 : (use_scale ? 20000 : (fast_v19 ? 12500 : 3200));
    if (use_v21 && v30_h2 && is_eligible_for_v30_root_h2(task)) {
        if (guard.memory_limit_mb() > 0) {
            const std::size_t limit_bytes = guard.memory_limit_mb() * 1024ULL * 1024ULL;
            const std::size_t num_ops = task.operators.size();
            const std::size_t total_ces = count_total_ces(task);
            const std::size_t est_task_copy_bytes =
                task.op_name_pool.size() +
                num_ops * 192ULL +
                total_ces * 128ULL +
                task.fact_names.size() * 40ULL;
            const std::size_t cur_mem =
                std::max(guard.current_vsize_bytes(), guard.current_rss_bytes());
            const std::size_t soft_limit = (limit_bytes * 75ULL) / 100ULL;
            if (cur_mem + est_task_copy_bytes + (96ULL << 20) >= soft_limit) {
                return false;
            }
        }
        return true;
    }
    const std::size_t nf_chk =
        (task.num_base_facts > 0) ? static_cast<std::size_t>(task.num_base_facts) : 0ULL;
    const std::size_t max_ops =
        (use_v21 && v26_h2)
            ? (nf_chk <= 1024ULL ? 400000ULL : (nf_chk <= 4096ULL ? 240000ULL : 160000ULL))
            : (use_v21 ? 160000ULL : (use_scale ? 140000ULL : 100000ULL));
    if (task.has_axioms() || task.has_extra_conds() ||
        task.num_base_facts <= 0 || task.num_base_facts > max_facts ||
        task.operators.size() > max_ops) {
        return false;
    }
    const std::size_t max_h2_bytes =
        use_scale ? (512ULL * 1024ULL * 1024ULL)
                  : (fast_v19 ? (256ULL * 1024ULL * 1024ULL) : (128ULL * 1024ULL * 1024ULL));
    const std::size_t num_ops = task.operators.size();

    const std::size_t nf = static_cast<std::size_t>(task.num_base_facts);
    const std::size_t L = use_v21 ? (nf + nf / 2ULL) : (2ULL * nf);
    const std::size_t W = (L + 63ULL) / 64ULL;
    if (use_v21 && v26_h2 && num_ops > 160000ULL && num_ops * W > 25000000ULL) {
        return false;
    }
    const std::size_t total_ces = count_total_ces(task);
    if (v22_hygiene && total_ces > 0ULL) {
        std::size_t total_ce_pairs = 0;
        for (const auto& op : task.operators) {
            const std::size_t nce = op.cond_effects.size();
            if (nce > 6325ULL) return false; // single op alone exceeds 20M cross-CE pairs
            total_ce_pairs += (nce * (nce > 0ULL ? (nce - 1ULL) : 0ULL)) / 2ULL;
            if (total_ce_pairs > 20000000ULL) return false;
        }
    }
    const bool has_ce = (total_ces > 0);
    // v0.21 supports exact compressed L and 1-matrix forward-only fallback inside run_h2_pruning_v21.
    const std::size_t matrix_bytes =
        (use_v21 ? 1ULL : 2ULL) * L * W * sizeof(std::uint64_t);
    const std::size_t per_op_bytes =
        use_v21 ? 96ULL
                : (fast_v19 ? 288ULL : (352ULL + (has_ce ? 1ULL : 3ULL) * W * sizeof(std::uint64_t)));
    const std::size_t per_ce_bytes =
        use_v21 ? 48ULL : (fast_v19 ? 128ULL : (128ULL + W * sizeof(std::uint64_t)));
    const std::size_t est_h2_bytes =
        (fast_v19 ? matrix_bytes : 0ULL) + num_ops * per_op_bytes + total_ces * per_ce_bytes;

    std::size_t allowed_h2_bytes = max_h2_bytes;
    if (guard.memory_limit_mb() > 0) {
        const std::size_t limit_bytes = guard.memory_limit_mb() * 1024ULL * 1024ULL;
        allowed_h2_bytes =
            std::min<std::size_t>(allowed_h2_bytes, limit_bytes / static_cast<std::size_t>(4));
        const std::size_t headroom =
            (guard.memory_limit_mb() > 256) ? (64ULL * 1024ULL * 1024ULL) : (limit_bytes / 10ULL);
        const std::size_t soft_limit =
            (limit_bytes > headroom) ? (limit_bytes - headroom) : limit_bytes;
        const std::size_t est_task_copy_bytes =
            task.op_name_pool.size() +
            num_ops * 192ULL +
            total_ces * 128ULL +
            task.fact_names.size() * 40ULL;
        const std::size_t cur_mem =
            std::max(guard.current_vsize_bytes(), guard.current_rss_bytes());
        if (cur_mem + est_task_copy_bytes + est_h2_bytes + (32ULL * 1024ULL * 1024ULL) >=
            soft_limit) {
            return false;
        }
    }
    return est_h2_bytes <= allowed_h2_bytes;
}

class LmArena {
public:
    static constexpr std::size_t kChunkBits = 16;
    static constexpr std::size_t kChunkWords = 1ULL << kChunkBits; // 65,536 uint64_t = 512 KiB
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

} // namespace

std::string format_plan_cost(double cost) {
    std::ostringstream oss;
    if (std::isfinite(cost) && std::abs(cost - std::round(cost)) < 1e-9 &&
        std::abs(cost) < 1e15) {
        oss << static_cast<long long>(std::llround(cost));
    } else {
        oss << std::setprecision(15) << cost;
    }
    return oss.str();
}

bool verify_grounded_plan(const Task& task, const SearchResult& result) {
    if (result.status != SearchStatus::Solved) return true;

    std::unordered_map<std::string_view, std::vector<int>> name_to_ops;
    name_to_ops.reserve(result.plan.size() * 2 + 8);
    for (const std::string& step : result.plan) {
        name_to_ops[std::string_view(step)];
    }
    if (!name_to_ops.empty()) {
        for (int op_id = 0; op_id < static_cast<int>(task.operators.size()); ++op_id) {
            auto it = name_to_ops.find(task.op_name(op_id));
            if (it != name_to_ops.end()) {
                it->second.push_back(op_id);
            }
        }
    }

    const bool has_axioms = task.has_axioms();
    std::optional<FastAxiomEvaluator> fast_axioms;
    if (has_axioms) fast_axioms.emplace(task);

    WorkingState cur_ws = task.initial_state;
    WorkingState next_ws(task.num_facts);
    if (has_axioms) fast_axioms->evaluate(cur_ws);

    std::vector<int> scratch_fired;
    for (const std::string& step : result.plan) {
        auto it = name_to_ops.find(std::string_view(step));
        if (it == name_to_ops.end() || it->second.empty()) {
            return false;
        }
        int chosen_op = -1;
        for (int op_id : it->second) {
            if (task.is_applicable(task.operators[static_cast<std::size_t>(op_id)], cur_ws)) {
                chosen_op = op_id;
                break;
            }
        }
        if (chosen_op < 0) return false;
        task.apply(task.operators[static_cast<std::size_t>(chosen_op)],
                   cur_ws, next_ws, scratch_fired);
        if (has_axioms) fast_axioms->evaluate(next_ws);
        cur_ws.words.swap(next_ws.words);
    }
    return task.is_goal(cur_ws);
}

namespace {

// Strictly domain-independent, exact-simulation-verified post-solve plan compaction for
// derived-predicate plans:
//   Pass 1: Net-effect monotone shortcutting (drop net-canceling pure-add/pure-delete
//           reversals in any CE-free suffix and test delete-first / add-second execution).
//   Pass 2: Snapshot-accelerated backward single-action redundancy elimination using exact
//           incremental DRed axiom evaluation.
//   Pass 3: Full from-scratch verify_grounded_plan() gate before committing.
void compact_derived_plan(const Task& task,
                          SearchResult& res,
                          ResourceGuard& guard,
                          bool trace) {
    if (res.status != SearchStatus::Solved || !task.has_axioms() || task.has_extra_conds()) {
        return;
    }
    const std::size_t orig_len = res.plan.size();
    if (orig_len < 20ULL || orig_len > 1500ULL) return;

    const double now0 = guard.elapsed_sec();
    const double rem0 =
        (guard.time_limit_sec() > 0.0) ? std::max(0.0, guard.time_limit_sec() - now0) : 60.0;
    if (rem0 < 1.5) return;
    const double deadline = now0 + std::min(3.0, rem0 * 0.20);

    // Resolve concrete op_ids from original plan names via exact simulation.
    std::unordered_map<std::string_view, std::vector<int>> name_to_ops;
    name_to_ops.reserve(orig_len * 2ULL + 8ULL);
    for (const std::string& step : res.plan) {
        name_to_ops[std::string_view(step)];
    }
    for (int op_id = 0; op_id < static_cast<int>(task.operators.size()); ++op_id) {
        auto it = name_to_ops.find(task.op_name(op_id));
        if (it != name_to_ops.end()) {
            it->second.push_back(op_id);
        }
    }

    FastAxiomEvaluator fast_axioms(task, /*enable_incremental=*/true);
    std::vector<int> changed_base;
    std::vector<int> fired_ces;
    auto step_state = [&](const WorkingState& cur_ws, int op_id, WorkingState& next_ws) -> bool {
        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_id)];
        if (!task.is_applicable(op, cur_ws)) return false;
        fired_ces.clear();
        task.apply(op, cur_ws, next_ws, fired_ces);
        changed_base.clear();
        for (int f : op.del_effects) changed_base.push_back(f);
        for (int f : op.add_effects) changed_base.push_back(f);
        if (!op.cond_effects.empty()) {
            for (int ci : fired_ces) {
                const CondEffect& ce = op.cond_effects[static_cast<std::size_t>(ci)];
                for (int f : ce.dels) changed_base.push_back(f);
                for (int f : ce.adds) changed_base.push_back(f);
            }
        }
        fast_axioms.evaluate_incremental(cur_ws, next_ws, changed_base);
        return true;
    };

    WorkingState init_ws = task.initial_state;
    fast_axioms.evaluate(init_ws);

    std::vector<int> best_ops;
    best_ops.reserve(orig_len);
    double best_cost = 0.0;
    {
        WorkingState cur_ws = init_ws;
        WorkingState next_ws(task.num_facts);
        for (const std::string& step : res.plan) {
            auto it = name_to_ops.find(std::string_view(step));
            if (it == name_to_ops.end() || it->second.empty()) return;
            int chosen = -1;
            for (int oi : it->second) {
                if (task.is_applicable(task.operators[static_cast<std::size_t>(oi)], cur_ws)) {
                    chosen = oi;
                    break;
                }
            }
            if (chosen < 0) return;
            if (!step_state(cur_ws, chosen, next_ws)) return;
            cur_ws.words.swap(next_ws.words);
            best_ops.push_back(chosen);
            best_cost += task.operators[static_cast<std::size_t>(chosen)].cost;
        }
        if (!task.is_goal(cur_ws)) return;
    }

    // Pass 1: Net-effect monotone shortcutting on CE-free suffixes, ordering D_net by
    // descending derived-fact reduction and A_net by ascending derived-fact growth
    // (weighting recursive-stratum facts when recursive axioms exist, since recursive
    // fixpoints dominate derived-state evaluation cost).
    bool reordered_derived = false;
    {
        const int nb_cnt = task.num_base_facts;
        const int nf_cnt = task.num_facts;
        const std::size_t nwords_cnt = init_ws.words.size();
        std::vector<std::uint64_t> derived_weight_mask(nwords_cnt, 0ULL);
        bool has_rec_mask = false;
        for (std::size_t s = 0; s < task.strata_axioms.size(); ++s) {
            if (s < task.stratum_is_recursive.size() && task.stratum_is_recursive[s]) {
                for (const Axiom& ax : task.strata_axioms[s]) {
                    const int f = ax.head_fact_id;
                    if (f >= nb_cnt && f < nf_cnt) {
                        derived_weight_mask[static_cast<std::size_t>(f / 64)] |=
                            (1ULL << static_cast<unsigned int>(f % 64));
                        has_rec_mask = true;
                    }
                }
            }
        }
        if (!has_rec_mask && nf_cnt > nb_cnt) {
            const std::size_t w0 = static_cast<std::size_t>(nb_cnt / 64);
            const unsigned int bit0 = static_cast<unsigned int>(nb_cnt % 64);
            if (w0 < nwords_cnt) {
                derived_weight_mask[w0] = (~0ULL) << bit0;
                for (std::size_t w = w0 + 1ULL; w < nwords_cnt; ++w) {
                    derived_weight_mask[w] = ~0ULL;
                }
            }
        }
        const std::size_t w_start =
            (nb_cnt >= 0) ? static_cast<std::size_t>(nb_cnt / 64) : 0ULL;
        auto count_derived = [&](const WorkingState& ws) noexcept -> int {
            int total = 0;
            const std::size_t lim = std::min(ws.words.size(), derived_weight_mask.size());
            for (std::size_t w = w_start; w < lim; ++w) {
                total += std::popcount(ws.words[w] & derived_weight_mask[w]);
            }
            return total;
        };

        std::vector<std::size_t> split_cands;
        split_cands.push_back(0ULL);
        if (best_ops.size() >= 2ULL) split_cands.push_back(1ULL);
        std::size_t last_ce_after = 0ULL;
        for (std::size_t k = 0; k < best_ops.size(); ++k) {
            if (!task.operators[static_cast<std::size_t>(best_ops[k])].cond_effects.empty()) {
                last_ce_after = k + 1ULL;
            }
        }
        if (last_ce_after > 1ULL && last_ce_after < best_ops.size()) {
            split_cands.push_back(last_ce_after);
        }

        // Compute s_G once.
        WorkingState final_ws = init_ws;
        WorkingState tmp_ws(task.num_facts);
        std::vector<WorkingState> prefix_states;
        prefix_states.reserve(split_cands.size());
        std::size_t next_save = 0ULL;
        for (std::size_t k = 0; k < best_ops.size(); ++k) {
            while (next_save < split_cands.size() && split_cands[next_save] == k) {
                prefix_states.push_back(final_ws);
                ++next_save;
            }
            if (!step_state(final_ws, best_ops[k], tmp_ws)) break;
            final_ws.words.swap(tmp_ws.words);
        }

        const int nb = task.num_base_facts;
        for (std::size_t si = 0; si < prefix_states.size() && guard.elapsed_sec() < deadline; ++si) {
            const std::size_t p = split_cands[si];
            if (p >= best_ops.size()) continue;
            const WorkingState& s_p = prefix_states[si];

            bool all_monotone = true;
            std::vector<int> d_net;
            std::vector<int> a_net;
            std::unordered_set<int> seen_op;
            for (std::size_t k = p; k < best_ops.size(); ++k) {
                const int oi = best_ops[k];
                const GroundOperator& op = task.operators[static_cast<std::size_t>(oi)];
                if (!op.cond_effects.empty() || op.cost < 0.0) {
                    all_monotone = false;
                    break;
                }
                const bool has_add = !op.add_effects.empty();
                const bool has_del = !op.del_effects.empty();
                if (has_add && has_del) {
                    all_monotone = false;
                    break;
                }
                if (!has_add && !has_del) continue;
                if (!seen_op.insert(oi).second) continue;

                if (has_del) {
                    bool any_needed = false;
                    bool all_safe = true;
                    for (int f : op.del_effects) {
                        if (f < 0 || f >= nb) continue;
                        if (final_ws.test(f)) {
                            all_safe = false;
                            break;
                        }
                        if (s_p.test(f) && !final_ws.test(f)) any_needed = true;
                    }
                    if (all_safe && any_needed) d_net.push_back(oi);
                } else {
                    bool any_needed = false;
                    bool all_safe = true;
                    for (int f : op.add_effects) {
                        if (f < 0 || f >= nb) continue;
                        if (!final_ws.test(f)) {
                            all_safe = false;
                            break;
                        }
                        if (!s_p.test(f) && final_ws.test(f)) any_needed = true;
                    }
                    if (all_safe && any_needed) a_net.push_back(oi);
                }
            }
            if (!all_monotone) continue;
            const std::size_t cand_len = p + d_net.size() + a_net.size();
            const bool want_reorder = (cand_len == best_ops.size() && best_ops.size() >= 40ULL);
            if (cand_len > best_ops.size() || (cand_len == best_ops.size() && !want_reorder)) {
                continue;
            }

            // Order D_net and A_net to minimize cumulative recursive-derived closure volume
            // across intermediate states. Extract the domain-independent base-fact coupling
            // graph G_rec of recursive strata (edge (u, v) whenever an inductive recursive
            // rule relays a derivation from base fact v to base fact u), then greedily pick
            // D_net actions maximizing the reduction in sum_C |C|^2 (shattering large active
            // transitive components first) and A_net actions minimizing the growth in
            // sum_C |C|^2 (deferring component-merging bridges until last). Falls back to
            // incremental derived-closure sensitivity if G_rec has no edges.
            std::vector<int> d_ord = d_net;
            std::vector<int> a_ord = a_net;
            if ((d_ord.size() >= 2ULL || a_ord.size() >= 2ULL) &&
                d_ord.size() + a_ord.size() >= 16ULL && guard.elapsed_sec() < deadline) {
                std::vector<std::vector<int>> g_adj(static_cast<std::size_t>(std::max(0, nb)));
                bool has_g_edges = false;
                {
                    std::vector<std::uint8_t> in_stratum(static_cast<std::size_t>(nf_cnt), 0);
                    std::vector<int> guard_a(static_cast<std::size_t>(nf_cnt), -2);
                    std::vector<int> guard_b(static_cast<std::size_t>(nf_cnt), -2);
                    std::vector<int> touched_derived;
                    std::vector<std::pair<int, int>> head_base_pairs;
                    std::vector<std::pair<int, int>> raw_edges;
                    for (std::size_t s = 0; s < task.strata_axioms.size(); ++s) {
                        if (s >= task.stratum_is_recursive.size() || !task.stratum_is_recursive[s]) {
                            continue;
                        }
                        const auto& raw = task.strata_axioms[s];
                        touched_derived.clear();
                        head_base_pairs.clear();
                        for (const Axiom& ax : raw) {
                            const int h = ax.head_fact_id;
                            if (h < nb || h >= nf_cnt) continue;
                            if (!in_stratum[static_cast<std::size_t>(h)]) {
                                in_stratum[static_cast<std::size_t>(h)] = 1;
                                touched_derived.push_back(h);
                            }
                            int b0 = -1;
                            int b1 = -1;
                            int nb_rule = 0;
                            for (int f : ax.pos_cond) {
                                if (f >= 0 && f < nb) {
                                    if (nb_rule == 0) b0 = f;
                                    else if (nb_rule == 1 && f != b0) b1 = f;
                                    ++nb_rule;
                                }
                            }
                            int& ga = guard_a[static_cast<std::size_t>(h)];
                            int& gb = guard_b[static_cast<std::size_t>(h)];
                            if (ga == -2) {
                                ga = (nb_rule <= 2) ? b0 : -1;
                                gb = (nb_rule <= 2) ? b1 : -1;
                            } else {
                                if (ga >= 0) {
                                    bool found = false;
                                    for (int f : ax.pos_cond) {
                                        if (f == ga) { found = true; break; }
                                    }
                                    if (!found) ga = -1;
                                }
                                if (gb >= 0) {
                                    bool found = false;
                                    for (int f : ax.pos_cond) {
                                        if (f == gb) { found = true; break; }
                                    }
                                    if (!found) gb = -1;
                                }
                            }
                        }
                        // Collect non-inherited local base facts producing each derived head.
                        for (const Axiom& ax : raw) {
                            const int h = ax.head_fact_id;
                            if (h < nb || h >= nf_cnt) continue;
                            int body_rec = -1;
                            for (int f : ax.pos_cond) {
                                if (f >= nb && f < nf_cnt && in_stratum[static_cast<std::size_t>(f)]) {
                                    body_rec = f;
                                    break;
                                }
                            }
                            const int dga = (body_rec >= 0) ? guard_a[static_cast<std::size_t>(body_rec)] : -1;
                            const int dgb = (body_rec >= 0) ? guard_b[static_cast<std::size_t>(body_rec)] : -1;
                            for (int f : ax.pos_cond) {
                                if (f >= 0 && f < nb && f != dga && f != dgb) {
                                    head_base_pairs.emplace_back(h, f);
                                }
                            }
                        }
                        std::sort(head_base_pairs.begin(), head_base_pairs.end());
                        head_base_pairs.erase(std::unique(head_base_pairs.begin(), head_base_pairs.end()),
                                              head_base_pairs.end());
                        // Build direct CSR over touched derived facts in [nb, nf_cnt).
                        std::vector<int> hb_off(static_cast<std::size_t>(nf_cnt - nb + 1), 0);
                        for (const auto& [h, f] : head_base_pairs) {
                            (void)f;
                            ++hb_off[static_cast<std::size_t>(h - nb + 1)];
                        }
                        for (std::size_t i = 1; i < hb_off.size(); ++i) {
                            hb_off[i] += hb_off[i - 1];
                        }
                        std::vector<int> hb_vals(head_base_pairs.size(), -1);
                        {
                            std::vector<int> cur_off = hb_off;
                            for (const auto& [h, f] : head_base_pairs) {
                                hb_vals[static_cast<std::size_t>(cur_off[static_cast<std::size_t>(h - nb)]++)] = f;
                            }
                        }
                        // Add coupling edges (u, v) for inductive rules relaying v -> u.
                        for (const Axiom& ax : raw) {
                            const int h = ax.head_fact_id;
                            if (h < nb || h >= nf_cnt) continue;
                            int body_rec = -1;
                            for (int f : ax.pos_cond) {
                                if (f >= nb && f < nf_cnt && in_stratum[static_cast<std::size_t>(f)]) {
                                    body_rec = f;
                                    break;
                                }
                            }
                            if (body_rec < 0) continue;
                            const int dga = guard_a[static_cast<std::size_t>(body_rec)];
                            const int dgb = guard_b[static_cast<std::size_t>(body_rec)];
                            const int vb = hb_off[static_cast<std::size_t>(body_rec - nb)];
                            const int ve = hb_off[static_cast<std::size_t>(body_rec - nb + 1)];
                            if (ve - vb > 16) continue;
                            for (int u : ax.pos_cond) {
                                if (u < 0 || u >= nb || u == dga || u == dgb) continue;
                                for (int vi = vb; vi < ve; ++vi) {
                                    const int v = hb_vals[static_cast<std::size_t>(vi)];
                                    if (v != u) {
                                        raw_edges.emplace_back(u, v);
                                        raw_edges.emplace_back(v, u);
                                    }
                                }
                            }
                        }
                        for (int h : touched_derived) {
                            in_stratum[static_cast<std::size_t>(h)] = 0;
                            guard_a[static_cast<std::size_t>(h)] = -2;
                            guard_b[static_cast<std::size_t>(h)] = -2;
                        }
                    }
                    if (!raw_edges.empty()) {
                        std::sort(raw_edges.begin(), raw_edges.end());
                        raw_edges.erase(std::unique(raw_edges.begin(), raw_edges.end()), raw_edges.end());
                        for (const auto& [u, v] : raw_edges) {
                            g_adj[static_cast<std::size_t>(u)].push_back(v);
                        }
                        has_g_edges = true;
                    }
                }

                if (has_g_edges) {
                    std::vector<int> graph_verts;
                    for (int v = 0; v < nb; ++v) {
                        if (!g_adj[static_cast<std::size_t>(v)].empty()) {
                            graph_verts.push_back(v);
                        }
                    }
                    std::vector<std::uint8_t> active(static_cast<std::size_t>(nb), 0);
                    std::vector<int> comp_id(static_cast<std::size_t>(nb), -1);
                    std::vector<int> comp_sz;
                    std::vector<int> bfs_q;
                    bfs_q.reserve(graph_verts.size());
                    std::vector<int> visit_mark(static_cast<std::size_t>(nb), 0);
                    int visit_epoch = 0;

                    auto build_components = [&]() {
                        comp_sz.clear();
                        for (int v : graph_verts) comp_id[static_cast<std::size_t>(v)] = -1;
                        for (int v : graph_verts) {
                            if (!active[static_cast<std::size_t>(v)] ||
                                comp_id[static_cast<std::size_t>(v)] >= 0) {
                                continue;
                            }
                            const int cid = static_cast<int>(comp_sz.size());
                            bfs_q.clear();
                            bfs_q.push_back(v);
                            comp_id[static_cast<std::size_t>(v)] = cid;
                            for (std::size_t qi = 0; qi < bfs_q.size(); ++qi) {
                                const int u = bfs_q[qi];
                                for (int w : g_adj[static_cast<std::size_t>(u)]) {
                                    if (active[static_cast<std::size_t>(w)] &&
                                        comp_id[static_cast<std::size_t>(w)] < 0) {
                                        comp_id[static_cast<std::size_t>(w)] = cid;
                                        bfs_q.push_back(w);
                                    }
                                }
                            }
                            comp_sz.push_back(static_cast<int>(bfs_q.size()));
                        }
                    };

                    if (d_ord.size() >= 2ULL && d_ord.size() <= 512ULL &&
                        graph_verts.size() <= 8192ULL) {
                        std::fill(active.begin(), active.end(), 0);
                        for (int v : graph_verts) {
                            if (s_p.test(v)) active[static_cast<std::size_t>(v)] = 1;
                        }
                        std::vector<std::uint8_t> used(d_net.size(), 0);
                        std::vector<int> greedy_d;
                        greedy_d.reserve(d_net.size());
                        std::vector<int> affected_cids;
                        std::vector<int> seed_nbrs;
                        for (std::size_t step = 0; step < d_net.size(); ++step) {
                            if (guard.elapsed_sec() >= deadline) break;
                            build_components();
                            std::size_t best_idx = d_net.size();
                            std::int64_t best_drop = -1;
                            for (std::size_t i = 0; i < d_net.size(); ++i) {
                                if (used[i]) continue;
                                const auto& op = task.operators[static_cast<std::size_t>(d_net[i])];
                                affected_cids.clear();
                                for (int f : op.del_effects) {
                                    if (f >= 0 && f < nb && active[static_cast<std::size_t>(f)]) {
                                        const int cid = comp_id[static_cast<std::size_t>(f)];
                                        if (cid >= 0) {
                                            bool seen = false;
                                            for (int c : affected_cids) {
                                                if (c == cid) { seen = true; break; }
                                            }
                                            if (!seen) affected_cids.push_back(cid);
                                        }
                                    }
                                }
                                std::int64_t drop = 0;
                                if (!affected_cids.empty()) {
                                    std::int64_t old_sq = 0;
                                    for (int c : affected_cids) {
                                        const std::int64_t sz = comp_sz[static_cast<std::size_t>(c)];
                                        old_sq += sz * sz;
                                    }
                                    // Temporarily deactivate deleted facts and re-measure affected components.
                                    std::vector<int> cleared_now;
                                    for (int f : op.del_effects) {
                                        if (f >= 0 && f < nb && active[static_cast<std::size_t>(f)]) {
                                            active[static_cast<std::size_t>(f)] = 0;
                                            cleared_now.push_back(f);
                                        }
                                    }
                                    ++visit_epoch;
                                    seed_nbrs.clear();
                                    for (int f : cleared_now) {
                                        for (int w : g_adj[static_cast<std::size_t>(f)]) {
                                            if (active[static_cast<std::size_t>(w)]) {
                                                seed_nbrs.push_back(w);
                                            }
                                        }
                                    }
                                    std::int64_t new_sq = 0;
                                    for (int s_v : seed_nbrs) {
                                        if (visit_mark[static_cast<std::size_t>(s_v)] == visit_epoch) {
                                            continue;
                                        }
                                        bfs_q.clear();
                                        bfs_q.push_back(s_v);
                                        visit_mark[static_cast<std::size_t>(s_v)] = visit_epoch;
                                        for (std::size_t qi = 0; qi < bfs_q.size(); ++qi) {
                                            const int u = bfs_q[qi];
                                            for (int w : g_adj[static_cast<std::size_t>(u)]) {
                                                if (active[static_cast<std::size_t>(w)] &&
                                                    visit_mark[static_cast<std::size_t>(w)] != visit_epoch) {
                                                    visit_mark[static_cast<std::size_t>(w)] = visit_epoch;
                                                    bfs_q.push_back(w);
                                                }
                                            }
                                        }
                                        const std::int64_t sub = static_cast<std::int64_t>(bfs_q.size());
                                        new_sq += sub * sub;
                                    }
                                    for (int f : cleared_now) {
                                        active[static_cast<std::size_t>(f)] = 1;
                                    }
                                    drop = old_sq - new_sq;
                                }
                                if (drop > best_drop) {
                                    best_drop = drop;
                                    best_idx = i;
                                }
                            }
                            if (best_idx >= d_net.size()) break;
                            used[best_idx] = 1;
                            greedy_d.push_back(d_net[best_idx]);
                            const auto& chosen = task.operators[static_cast<std::size_t>(d_net[best_idx])];
                            for (int f : chosen.del_effects) {
                                if (f >= 0 && f < nb) active[static_cast<std::size_t>(f)] = 0;
                            }
                        }
                        if (greedy_d.size() == d_net.size()) {
                            d_ord = std::move(greedy_d);
                        }
                    }

                    if (a_ord.size() >= 2ULL && a_ord.size() <= 512ULL &&
                        graph_verts.size() <= 8192ULL && guard.elapsed_sec() < deadline) {
                        // Start from mid_ws = s_p minus all D_net deletions.
                        std::fill(active.begin(), active.end(), 0);
                        for (int v : graph_verts) {
                            if (s_p.test(v)) active[static_cast<std::size_t>(v)] = 1;
                        }
                        for (int oi : d_net) {
                            for (int f : task.operators[static_cast<std::size_t>(oi)].del_effects) {
                                if (f >= 0 && f < nb) active[static_cast<std::size_t>(f)] = 0;
                            }
                        }
                        std::vector<std::uint8_t> used(a_net.size(), 0);
                        std::vector<int> greedy_a;
                        greedy_a.reserve(a_net.size());
                        std::vector<int> touched_cids;
                        for (std::size_t step = 0; step < a_net.size(); ++step) {
                            if (guard.elapsed_sec() >= deadline) break;
                            build_components();
                            std::size_t best_idx = a_net.size();
                            std::int64_t best_gain = std::numeric_limits<std::int64_t>::max();
                            int best_deg = std::numeric_limits<int>::max();
                            for (std::size_t i = 0; i < a_net.size(); ++i) {
                                if (used[i]) continue;
                                const auto& op = task.operators[static_cast<std::size_t>(a_net[i])];
                                touched_cids.clear();
                                std::int64_t added_nodes = 0;
                                int deg_sum = 0;
                                for (int f : op.add_effects) {
                                    if (f >= 0 && f < nb && !active[static_cast<std::size_t>(f)] &&
                                        !g_adj[static_cast<std::size_t>(f)].empty()) {
                                        ++added_nodes;
                                        deg_sum += static_cast<int>(g_adj[static_cast<std::size_t>(f)].size());
                                        for (int w : g_adj[static_cast<std::size_t>(f)]) {
                                            if (active[static_cast<std::size_t>(w)]) {
                                                const int cid = comp_id[static_cast<std::size_t>(w)];
                                                if (cid >= 0) {
                                                    bool seen = false;
                                                    for (int c : touched_cids) {
                                                        if (c == cid) { seen = true; break; }
                                                    }
                                                    if (!seen) touched_cids.push_back(cid);
                                                }
                                            }
                                        }
                                    }
                                }
                                std::int64_t merged_sz = added_nodes;
                                std::int64_t old_sq = 0;
                                for (int c : touched_cids) {
                                    const std::int64_t sz = comp_sz[static_cast<std::size_t>(c)];
                                    merged_sz += sz;
                                    old_sq += sz * sz;
                                }
                                const std::int64_t gain = merged_sz * merged_sz - old_sq;
                                if (gain < best_gain || (gain == best_gain && deg_sum < best_deg)) {
                                    best_gain = gain;
                                    best_deg = deg_sum;
                                    best_idx = i;
                                }
                            }
                            if (best_idx >= a_net.size()) break;
                            used[best_idx] = 1;
                            greedy_a.push_back(a_net[best_idx]);
                            const auto& chosen = task.operators[static_cast<std::size_t>(a_net[best_idx])];
                            for (int f : chosen.add_effects) {
                                if (f >= 0 && f < nb) active[static_cast<std::size_t>(f)] = 1;
                            }
                        }
                        if (greedy_a.size() == a_net.size()) {
                            a_ord = std::move(greedy_a);
                        }
                    }
                } else {
                    WorkingState probe_ws(task.num_facts);
                    auto closure_drop_from = [&](const WorkingState& base_ws, int base_der,
                                                 const std::vector<int>& facts_to_clear) -> int {
                        probe_ws = base_ws;
                        changed_base.clear();
                        for (int f : facts_to_clear) {
                            if (f >= 0 && f < nb && probe_ws.test(f)) {
                                probe_ws.clear(f);
                                changed_base.push_back(f);
                            }
                        }
                        if (changed_base.empty()) return 0;
                        fast_axioms.evaluate_incremental(base_ws, probe_ws, changed_base);
                        return base_der - count_derived(probe_ws);
                    };
                    if (d_ord.size() >= 2ULL) {
                        const int sp_der = count_derived(s_p);
                        std::vector<std::pair<int, std::size_t>> scored;
                        scored.reserve(d_ord.size());
                        for (std::size_t di = 0; di < d_ord.size(); ++di) {
                            const auto& op = task.operators[static_cast<std::size_t>(d_ord[di])];
                            scored.emplace_back(closure_drop_from(s_p, sp_der, op.del_effects), di);
                        }
                        std::stable_sort(scored.begin(), scored.end(),
                                         [](const auto& a, const auto& b) { return a.first > b.first; });
                        d_ord.clear();
                        for (const auto& [sc, di] : scored) {
                            (void)sc;
                            d_ord.push_back(d_net[di]);
                        }
                    }
                    if (a_ord.size() >= 2ULL && guard.elapsed_sec() < deadline) {
                        const int fin_der = count_derived(final_ws);
                        std::vector<std::pair<int, std::size_t>> scored;
                        scored.reserve(a_ord.size());
                        for (std::size_t ai = 0; ai < a_ord.size(); ++ai) {
                            const auto& op = task.operators[static_cast<std::size_t>(a_ord[ai])];
                            scored.emplace_back(closure_drop_from(final_ws, fin_der, op.add_effects), ai);
                        }
                        std::stable_sort(scored.begin(), scored.end(),
                                         [](const auto& a, const auto& b) { return a.first < b.first; });
                        a_ord.clear();
                        for (const auto& [sc, ai] : scored) {
                            (void)sc;
                            a_ord.push_back(a_net[ai]);
                        }
                    }
                }
            }

            for (int order = 0; order < 2 && guard.elapsed_sec() < deadline; ++order) {
                if (order == 1 && cand_len >= best_ops.size()) break;
                std::vector<int> cand_suffix;
                cand_suffix.reserve(d_net.size() + a_net.size());
                if (order == 0) {
                    cand_suffix.insert(cand_suffix.end(), d_ord.begin(), d_ord.end());
                    cand_suffix.insert(cand_suffix.end(), a_ord.begin(), a_ord.end());
                } else {
                    cand_suffix.insert(cand_suffix.end(), a_net.begin(), a_net.end());
                    cand_suffix.insert(cand_suffix.end(), d_net.begin(), d_net.end());
                }
                double cand_cost = 0.0;
                for (std::size_t k = 0; k < p; ++k) {
                    cand_cost += task.operators[static_cast<std::size_t>(best_ops[k])].cost;
                }
                for (int oi : cand_suffix) {
                    cand_cost += task.operators[static_cast<std::size_t>(oi)].cost;
                }
                if (cand_cost > best_cost + 1e-9) continue;

                WorkingState cur_ws = s_p;
                WorkingState next_ws(task.num_facts);
                bool ok = true;
                for (int oi : cand_suffix) {
                    if (!step_state(cur_ws, oi, next_ws)) {
                        ok = false;
                        break;
                    }
                    cur_ws.words.swap(next_ws.words);
                }
                if (ok && task.is_goal(cur_ws)) {
                    std::vector<int> new_ops;
                    new_ops.reserve(cand_len);
                    new_ops.insert(new_ops.end(), best_ops.begin(),
                                   best_ops.begin() + static_cast<std::ptrdiff_t>(p));
                    new_ops.insert(new_ops.end(), cand_suffix.begin(), cand_suffix.end());
                    if (new_ops != best_ops) {
                        best_ops = std::move(new_ops);
                        best_cost = cand_cost;
                        if (order == 0) reordered_derived = true;
                    }
                    break;
                }
            }
        }
    }

    // Pass 2: Snapshot-accelerated backward single-action redundancy elimination.
    const std::size_t ws_bytes = init_ws.words.size() * sizeof(std::uint64_t);
    if (guard.elapsed_sec() < deadline &&
        (best_ops.size() + 1ULL) * ws_bytes <= (32ULL << 20)) {
        std::vector<WorkingState> snaps;
        snaps.reserve(best_ops.size() + 1ULL);
        auto rebuild_snaps_from = [&](std::size_t from_idx) {
            snaps.resize(best_ops.size() + 1ULL, WorkingState(task.num_facts));
            if (from_idx == 0ULL) snaps[0] = init_ws;
            for (std::size_t k = from_idx; k < best_ops.size(); ++k) {
                step_state(snaps[k], best_ops[k], snaps[k + 1ULL]);
            }
        };
        rebuild_snaps_from(0ULL);

        WorkingState cur_ws(task.num_facts);
        WorkingState next_ws(task.num_facts);
        for (int pass = 0; pass < 2 && guard.elapsed_sec() < deadline; ++pass) {
            bool removed_any = false;
            for (std::size_t i = best_ops.size(); i-- > 0ULL;) {
                if (guard.elapsed_sec() >= deadline) break;
                const double op_cost = task.operators[static_cast<std::size_t>(best_ops[i])].cost;
                if (op_cost < -1e-9) continue; // Don't drop negative-cost actions.

                cur_ws = snaps[i];
                bool ok = true;
                for (std::size_t k = i + 1ULL; k < best_ops.size(); ++k) {
                    if (!step_state(cur_ws, best_ops[k], next_ws)) {
                        ok = false;
                        break;
                    }
                    cur_ws.words.swap(next_ws.words);
                }
                if (ok && task.is_goal(cur_ws)) {
                    best_ops.erase(best_ops.begin() + static_cast<std::ptrdiff_t>(i));
                    best_cost -= op_cost;
                    rebuild_snaps_from(i);
                    removed_any = true;
                }
            }
            if (!removed_any) break;
        }
    }

    if (best_ops.size() >= orig_len && !reordered_derived) return;

    // Pass 3: Zero-trust full verification from scratch before committing.
    SearchResult cand_res = res;
    cand_res.plan.clear();
    cand_res.plan.reserve(best_ops.size());
    double exact_cost = 0.0;
    for (int oi : best_ops) {
        cand_res.plan.emplace_back(task.op_name(oi));
        exact_cost += task.operators[static_cast<std::size_t>(oi)].cost;
    }
    cand_res.plan_cost = exact_cost;
    if (verify_grounded_plan(task, cand_res)) {
        if (trace) {
            std::cerr << "compact_derived_plan len=" << orig_len << "->" << cand_res.plan.size()
                      << " cost=" << res.plan_cost << "->" << cand_res.plan_cost
                      << " dt=" << (guard.elapsed_sec() - now0) << '\n';
        }
        res.plan = std::move(cand_res.plan);
        res.plan_cost = cand_res.plan_cost;
    }
}

// Keep preprocessing across attempts, but never share a closed list, parent
// links, landmark histories or novelty tables between different orderings.
struct SearchContext {
    const Task& active_task;
    ResourceGuard& guard;
    const WorkingState& ws0;
    FDREncoder& fdr;
    SuccessorGenerator& sg;
    std::optional<TaskSymmetry>& symmetry;
    const OrbitSymmetry* orbit_sym;
    LandmarkGraph& lm_graph;
    DeadEndNogoodDB* nogoods;
    const PotentialDeadEndDetector* potentials;
    const AcyclicOneShotDeadEndDetector* acyclic_deadends;
    const FreezeDeadEndDetector* freeze_deadends;
    const CommutativeOneShotPOR* por_oneshot;
    std::optional<BfwsEngine>& bfws_engine;
    std::optional<RedBlackEngine>& rb_engine;
    std::optional<DecoupledEngine>& dec_engine;
    std::optional<Heuristic>& shared_heuristic;
    bool bfws1_exhausted;
    int bfws1_best_goals;
    std::size_t ng_after_early_bfws;
    bool allow_restarts;
    bool retain_frontier;
    bool start_with_facts;
    bool was_rerooted;
    int root_g_count;
    ProbeOptions probes;
    Progress paused{-1, -1};
    std::optional<CEAHeuristic> shared_cea{};
    bool shared_cea_attempted = false;
    bool shared_cea_attempted_long = false;
    bool dec_ctor_tried_long = false;
    bool dec_known_inactive = false;
    bool rb_known_inactive = false;
    bool round1_done = false;
    double last_root_eval_dt = -1.0;
    bool last_initial_slow_rpg = false;

    enum LongPhaseId : int {
        LP_INITIAL = 0,
        LP_BFWS = 1,
        LP_DECOUPLED = 2,
        LP_REDBLACK = 3,
        LP_TYPE_LA = 4,
        LP_LM_FREE = 5,
        LP_WEIGHTED_G = 6,
        LP_STOCHASTIC = 7,
        LP_LAMA_RESTART = 8,
        LP_FRONTIER_ESCAPE = 9,
        LP_COUNT = 10
    };

    struct SavedFrontierState {
        int goals = std::numeric_limits<int>::max();
        int lm = std::numeric_limits<int>::max();
        float ff = std::numeric_limits<float>::infinity();
        std::uint64_t state_hash = 0ULL;
        std::vector<std::uint64_t> packed;
        std::vector<int> prefix_ops;
    };

    bool dec_degenerate_skip_long = false;
    int suspended_phase_depth = 0;
    bool bfws2_exhausted_cached = false;
    std::size_t bfws2_exhausted_ng_count = 0ULL;
    bool bfws2_lm_exhausted_cached = false;
    std::size_t bfws2_lm_exhausted_ng_count = 0ULL;
    int champ_best_goals = std::numeric_limits<int>::max();
    int champ_best_lm = std::numeric_limits<int>::max();
    float champ_best_ff = std::numeric_limits<float>::infinity();
    int champion_phase = LP_INITIAL;
    std::vector<SavedFrontierState> best_frontier_states{};
    int frontier_escape_cursor = 0;
    int suspended_long_round = 1;
    int bfws1_best_lm = -1;
    bool bfws1_hit_exp_cap = false;
    bool h2_r2_just_completed = false;
    bool deep_horizon_complete_ran = false;
    std::array<int, LP_COUNT> phase_best_goals = [] {
        std::array<int, LP_COUNT> a{};
        a.fill(std::numeric_limits<int>::max());
        return a;
    }();

    std::size_t current_ng_count() const noexcept {
        if (!nogoods) return 0ULL;
        return std::max(nogoods->size(), static_cast<std::size_t>(nogoods->clause_epoch()));
    }

    static bool is_better_triple(int g_a, int lm_a, float ff_a,
                                 int g_b, int lm_b, float ff_b,
                                 bool use_lm) noexcept {
        const int ga = (g_a >= 0) ? g_a : std::numeric_limits<int>::max();
        const int gb = (g_b >= 0) ? g_b : std::numeric_limits<int>::max();
        if (ga != gb) return ga < gb;
        if (use_lm) {
            const int la = (lm_a >= 0) ? lm_a : std::numeric_limits<int>::max();
            const int lb = (lm_b >= 0) ? lm_b : std::numeric_limits<int>::max();
            if (la != lb) return la < lb;
        }
        return ff_a < ff_b;
    }

    void record_phase_progress(int phase_id, int g, int lm, float ff) noexcept {
        if (g < 0 && lm < 0 && !std::isfinite(ff)) return;
        if (phase_id >= 0 && phase_id < LP_COUNT && g >= 0 &&
            g < phase_best_goals[static_cast<std::size_t>(phase_id)]) {
            phase_best_goals[static_cast<std::size_t>(phase_id)] = g;
        }
        const bool use_lm = lm_graph.is_active();
        if (is_better_triple(g, lm, ff, champ_best_goals, champ_best_lm, champ_best_ff, use_lm)) {
            if (g >= 0) champ_best_goals = g;
            if (use_lm && lm >= 0) champ_best_lm = lm;
            if (std::isfinite(ff)) champ_best_ff = ff;
            champion_phase = phase_id;
        }
    }

    void record_saved_frontier(int g, int lm, float ff,
                               const std::uint64_t* packed_ptr, int words,
                               const std::vector<int>& prefix_ops) {
        if (!probes.v28_plateau_mem || packed_ptr == nullptr || words <= 0 ||
            prefix_ops.empty() || prefix_ops.size() > 20000ULL) {
            return;
        }
        std::uint64_t h = 0x243f6a8885a308d3ULL ^ static_cast<std::uint64_t>(words);
        for (int i = 0; i < words; ++i) {
            h = splitmix64(h ^ splitmix64(packed_ptr[i]));
        }
        const bool use_lm = lm_graph.is_active();
        for (auto& existing : best_frontier_states) {
            if (existing.state_hash == h &&
                existing.packed.size() == static_cast<std::size_t>(words) &&
                std::memcmp(existing.packed.data(), packed_ptr,
                            static_cast<std::size_t>(words) * sizeof(std::uint64_t)) == 0) {
                if (is_better_triple(g, lm, ff, existing.goals, existing.lm, existing.ff, use_lm) ||
                    prefix_ops.size() < existing.prefix_ops.size()) {
                    if (g >= 0) existing.goals = g;
                    if (lm >= 0) existing.lm = lm;
                    if (std::isfinite(ff)) existing.ff = ff;
                    if (prefix_ops.size() < existing.prefix_ops.size()) {
                        existing.prefix_ops = prefix_ops;
                    }
                }
                return;
            }
        }
        SavedFrontierState entry;
        entry.goals = (g >= 0) ? g : std::numeric_limits<int>::max();
        entry.lm = (lm >= 0) ? lm : std::numeric_limits<int>::max();
        entry.ff = ff;
        entry.state_hash = h;
        entry.packed.assign(packed_ptr, packed_ptr + static_cast<std::size_t>(words));
        entry.prefix_ops = prefix_ops;
        best_frontier_states.push_back(std::move(entry));
        std::sort(best_frontier_states.begin(), best_frontier_states.end(),
                  [use_lm](const SavedFrontierState& a, const SavedFrontierState& b) {
                      return is_better_triple(a.goals, a.lm, a.ff, b.goals, b.lm, b.ff, use_lm);
                  });
        if (best_frontier_states.size() > 4ULL) {
            best_frontier_states.resize(4ULL);
        }
    }

    bool alternatives(SearchResult& res, double return_by = 0, int round = 1);
    bool alternatives_long_round(SearchResult& res, int round, double mult, std::uint64_t rseed,
                                 double round_end_override = 0.0);

    bool run_lm_only_axiom_probe(SearchResult& res,
                                 double deadline_sec,
                                 double extend_deadline_sec,
                                 std::size_t max_bytes,
                                 int* out_best_lm = nullptr);

    // False means the frontier was abandoned, never a proof of unsolvability.
    bool run_phase(SearchPhase phase, bool fact_novelty,
                   std::chrono::steady_clock::time_point search_start, SearchResult& res,
                   double return_by = 0, double patience_override_arg = 0.0,
                   double max_extend_sec = -1.0, int round = 1,
                   std::uint64_t round_seed = 0, bool deep_complete_phase = false);
};

// Domain-independent DNF precondition normalization for small disjunctive (Or) extra_cond
// formulas on operators without conditional effects. Equivalent flat STRIPS/neg-pre operators
// unlock disjunctive RHW landmarks and fast native delete-relaxed RPGs without changing semantics.
struct DnfBranch {
    std::vector<int> pos;
    std::vector<int> neg;
};

bool expand_small_dnf(const Task& task, int node_idx, int max_branches,
                      std::vector<DnfBranch>& out) {
    out.clear();
    if (node_idx < 0) {
        out.emplace_back();
        return true;
    }
    const int nb = std::max(0, task.num_base_facts);
    const CondNode& n = task.cond_nodes[static_cast<std::size_t>(node_idx)];
    switch (n.kind) {
        case CondNode::Kind::True:
            out.emplace_back();
            return true;
        case CondNode::Kind::False:
            return true; // 0 branches (unsatisfiable)
        case CondNode::Kind::Atom:
            if (n.fact_id < 0 || n.fact_id >= nb) return false;
            out.push_back(DnfBranch{{n.fact_id}, {}});
            return true;
        case CondNode::Kind::Not: {
            if (n.children.size() != 1) return false;
            const CondNode& ch = task.cond_nodes[static_cast<std::size_t>(n.children[0])];
            if (ch.kind != CondNode::Kind::Atom || ch.fact_id < 0 || ch.fact_id >= nb) return false;
            out.push_back(DnfBranch{{}, {ch.fact_id}});
            return true;
        }
        case CondNode::Kind::Or: {
            for (int c : n.children) {
                std::vector<DnfBranch> sub;
                if (!expand_small_dnf(task, c, max_branches, sub)) return false;
                if (static_cast<int>(out.size() + sub.size()) > max_branches) return false;
                for (auto& b : sub) out.push_back(std::move(b));
            }
            return true;
        }
        case CondNode::Kind::And: {
            out.emplace_back();
            for (int c : n.children) {
                std::vector<DnfBranch> sub;
                if (!expand_small_dnf(task, c, max_branches, sub)) return false;
                if (sub.empty()) {
                    out.clear();
                    return true;
                }
                if (static_cast<long long>(out.size()) * static_cast<long long>(sub.size()) > max_branches) {
                    return false;
                }
                std::vector<DnfBranch> next;
                next.reserve(out.size() * sub.size());
                for (const auto& a : out) {
                    for (const auto& b : sub) {
                        DnfBranch m = a;
                        m.pos.insert(m.pos.end(), b.pos.begin(), b.pos.end());
                        m.neg.insert(m.neg.end(), b.neg.begin(), b.neg.end());
                        next.push_back(std::move(m));
                    }
                }
                out.swap(next);
            }
            return true;
        }
    }
    return false;
}

bool normalize_small_or_preconditions(const Task& src, Task& out) {
    bool any_cand = false;
    for (const auto& op : src.operators) {
        if (op.extra_cond >= 0 && op.cond_effects.empty()) {
            any_cand = true;
            break;
        }
    }
    if (!any_cand) return false;

    constexpr int kMaxBranchesPerOp = 8;
    constexpr std::size_t kMaxAddedOps = 4096;
    std::size_t added_ops = 0;
    std::vector<GroundOperator> new_ops;
    new_ops.reserve(src.operators.size() + 64);
    std::vector<DnfBranch> branches;
    bool changed = false;

    for (const auto& op : src.operators) {
        if (op.extra_cond >= 0 && op.cond_effects.empty() && added_ops < kMaxAddedOps &&
            expand_small_dnf(src, op.extra_cond, kMaxBranchesPerOp, branches)) {
            if (branches.empty()) {
                changed = true;
                continue; // unsatisfiable precondition -> drop operator
            }
            if (added_ops + branches.size() - 1 <= kMaxAddedOps) {
                changed = true;
                added_ops += (branches.size() > 0 ? branches.size() - 1 : 0);
                for (const auto& br : branches) {
                    GroundOperator copy = op;
                    copy.extra_cond = -1;
                    copy.pos_pre.insert(copy.pos_pre.end(), br.pos.begin(), br.pos.end());
                    copy.neg_pre.insert(copy.neg_pre.end(), br.neg.begin(), br.neg.end());
                    std::sort(copy.pos_pre.begin(), copy.pos_pre.end());
                    copy.pos_pre.erase(std::unique(copy.pos_pre.begin(), copy.pos_pre.end()),
                                       copy.pos_pre.end());
                    std::sort(copy.neg_pre.begin(), copy.neg_pre.end());
                    copy.neg_pre.erase(std::unique(copy.neg_pre.begin(), copy.neg_pre.end()),
                                       copy.neg_pre.end());
                    bool conflict = false;
                    for (int pf : copy.pos_pre) {
                        if (std::binary_search(copy.neg_pre.begin(), copy.neg_pre.end(), pf)) {
                            conflict = true;
                            break;
                        }
                    }
                    if (!conflict) {
                        new_ops.push_back(std::move(copy));
                    }
                }
                continue;
            }
        }
        new_ops.push_back(op);
    }

    if (!changed) return false;
    out = src;
    out.operators = std::move(new_ops);
    return true;
}

} // namespace

namespace {

SearchResult run_gbfs_core(const Task& task,
                           const WorkingState& init_ws,
                           ResourceGuard& guard,
                           bool allow_restarts,
                           bool retain_frontier,
                           ProbeOptions probes,
                           bool was_rerooted) {
    const auto search_start = std::chrono::steady_clock::now();
    SearchResult res;
    WorkingState ws0 = init_ws;

    // Optional small-OR precondition normalization before h^2 / FDR / landmarks
    Task norm_task;
    const Task* base_task_ptr = &task;
    if (normalize_small_or_preconditions(task, norm_task)) {
        base_task_ptr = &norm_task;
    }

    // Optional h^2 pruning on a local copy only for non-axiom, non-extra-cond, medium-sized tasks.
    Task pruned_task;
    H2Result h2_res;
    const Task* active_task_ptr = base_task_ptr;
    const H2Result* h2_ptr = nullptr;

    const bool std_h2_ok = can_run_h2_within_budget(
        *base_task_ptr, guard, probes.v19_fast_h2, probes.v20_h2_scale, probes.v21_h2,
        probes.v22_hygiene, probes.v26_heur_deadends, /*v30_h2=*/false);
    const bool v30_root_h2_ok =
        probes.v30_ground_h2 &&
        (std_h2_ok ? is_eligible_for_v30_root_h2(*base_task_ptr)
                   : can_run_h2_within_budget(*base_task_ptr, guard, probes.v19_fast_h2,
                                              probes.v20_h2_scale, probes.v21_h2,
                                              probes.v22_hygiene, probes.v26_heur_deadends,
                                              /*v30_h2=*/true));
    if (std_h2_ok || v30_root_h2_ok) {
        guard.check_periodic(true);
        const std::size_t orig_total_ces = count_total_ces(*base_task_ptr);
        pruned_task = *base_task_ptr;
        double h2_budget = 0.35;
        if (probes.v19_fast_h2) {
            const int nf = base_task_ptr->num_base_facts;
            const std::size_t nops = base_task_ptr->operators.size();
            const double rem = (guard.time_limit_sec() > 0.0)
                                   ? std::max(0.0, guard.time_limit_sec() - guard.elapsed_sec())
                                   : 60.0;
            double base_b = 0.50;
            double rem_frac = 0.12;
            if ((probes.v20_h2_scale || probes.v21_h2) && nf > 12500) {
                if (probes.v29_search_sched && nf <= 22000) {
                    base_b = (rem >= 300.0) ? 15.0 : 7.5;
                    rem_frac = 0.15;
                } else if (probes.v26_heur_deadends) {
                    base_b = 4.50;
                    rem_frac = 0.12;
                } else {
                    base_b = probes.v20_h2_scale ? 9.00 : 6.00;
                    rem_frac = 0.15;
                }
            } else if (nf > 4500) {
                base_b = 4.50;
            } else if (nf > 3200) {
                base_b = 2.50;
            }
            const int v29_h2_nf_cap = probes.v30_bfws_sched ? 512 : 2048;
            if (probes.v29_search_sched && nf <= v29_h2_nf_cap && nops >= 50000ULL) {
                base_b = std::max(base_b, std::min(2.5, 0.50 + static_cast<double>(nops) / 80000.0));
            }
            if (probes.v25_bfws_portfolio) {
                const double total_lim_h2 =
                    (guard.time_limit_sec() > 0.0) ? guard.time_limit_sec() : 60.0;
                h2_budget = std::min(std::min(base_b, total_lim_h2 * rem_frac), rem * 0.40);
                if (probes.v29_search_sched && nf <= v29_h2_nf_cap && nops >= 50000ULL) {
                    h2_budget = std::min(h2_budget, rem * 0.12);
                }
            } else {
                h2_budget = std::min(base_b, rem * rem_frac);
            }
            if (v30_root_h2_ok) {
                const double v30_b = std::min(4.0, rem * 0.08);
                h2_budget = std_h2_ok ? std::max(h2_budget, v30_b) : v30_b;
            }
        }
        h2_res = run_h2_pruning(pruned_task, guard, h2_budget, probes.ce_h2, probes.v19_fast_h2,
                                probes.v20_h2_scale, probes.v21_h2, probes.v22_hygiene,
                                probes.v24_portfolio, probes.v26_heur_deadends,
                                probes.v28_split_ground, probes.v29_pot_cover,
                                probes.v30_ground_h2);
        if (h2_res.proved_unsolvable) {
            res.status = SearchStatus::Unsolvable;
            return res;
        }
        if (!h2_res.computed) {
            Task tmp;
            std::swap(pruned_task, tmp);
            active_task_ptr = base_task_ptr;
            h2_ptr = nullptr;
        } else {
            const bool pruned_anything =
                (pruned_task.num_base_facts != base_task_ptr->num_base_facts ||
                 pruned_task.num_facts != base_task_ptr->num_facts ||
                 pruned_task.operators.size() != base_task_ptr->operators.size() ||
                 (orig_total_ces > 0 && count_total_ces(pruned_task) != orig_total_ces));
            if (!pruned_anything) {
                Task tmp;
                std::swap(pruned_task, tmp);
                active_task_ptr = base_task_ptr;
                h2_ptr = &h2_res;
            } else {
                active_task_ptr = &pruned_task;
                h2_ptr = &h2_res;
                ws0 = pruned_task.initial_state;
                if (pruned_task.is_goal(ws0)) {
                    res.status = SearchStatus::Solved;
                    res.plan_cost = 0.0;
                    return res;
                }
            }
        }
    }

    const Task& active_task = *active_task_ptr;
    bool h2_completed = (h2_ptr != nullptr);

    // Build FDR encoder, SuccessorGenerator, LandmarkGraph, optional CEAHeuristic, and Heuristic.
    FDREncoder fdr(active_task, guard, h2_ptr, probes.v22_hygiene, probes.v24_rb_ce,
                   probes.v25_bfws_portfolio);
    SuccessorGenerator sg(active_task, fdr);
    const bool has_cond_effects = std::any_of(
        active_task.operators.begin(),
        active_task.operators.end(),
        [](const GroundOperator& op) { return !op.cond_effects.empty(); });
    std::optional<TaskSymmetry> symmetry;
    if (probes.v25_bfws_portfolio) {
        if (!active_task.has_axioms() && !active_task.has_extra_conds()) {
            symmetry.emplace(active_task, guard, 0.15, 2);
        }
    } else if (!has_cond_effects) {
        symmetry.emplace(active_task, guard, 0.15, 3);
    }
    std::optional<OrbitSymmetry> orbit_sym;
    if (probes.v25_bfws_portfolio && !active_task.has_axioms() && !active_task.has_extra_conds()) {
        if (symmetry.has_value()) {
            orbit_sym.emplace(active_task, fdr, *symmetry, guard);
        } else {
            TaskSymmetry empty_sym(active_task, guard, 0.0, 999999);
            orbit_sym.emplace(active_task, fdr, empty_sym, guard);
        }
    }
    const OrbitSymmetry* orbit_sym_ptr =
        (orbit_sym && orbit_sym->is_active()) ? &(*orbit_sym) : nullptr;
    std::optional<PotentialDeadEndDetector> potentials_db;
    if (probes.v21_potentials || probes.v20_potentials) {
        potentials_db.emplace(active_task, fdr, guard, probes.v22_potentials, probes.v23_potentials,
                              probes.v24_deadends, probes.v25_deadends,
                              probes.v26_heur_deadends, probes.v26_budget_inv,
                              probes.v27_heur_deadends, probes.v28_pot_flow,
                              probes.v29_pot_cover, probes.v30_pot_cover);
    }
    const PotentialDeadEndDetector* potentials_ptr =
        (potentials_db && potentials_db->is_active()) ? &(*potentials_db) : nullptr;
    const std::vector<std::vector<int>>* cover_lms_ptr =
        ((probes.v29_pot_cover || probes.v30_pot_cover) && potentials_ptr &&
         !potentials_ptr->cover_disjunctive_landmarks().empty())
            ? &potentials_ptr->cover_disjunctive_landmarks()
            : nullptr;
    LandmarkGraph lm_graph(active_task, guard, &fdr, h2_ptr, probes.v18_landmarks,
                           probes.v20_ce_pref, probes.v21_landmarks, probes.v22_axioms,
                           probes.v23_goal_order, probes.v26_budget_inv, cover_lms_ptr,
                           probes.v30_pot_cover);
    std::optional<DeadEndNogoodDB> nogoods_db;
    if (probes.nogoods || probes.h2_nogoods || probes.utraps) {
        nogoods_db.emplace(active_task, fdr, guard, probes.v19_axiom_nogoods);
        nogoods_db->set_learning_enabled(probes.nogoods);
        nogoods_db->set_mus_enabled(probes.mus_nogoods);
        nogoods_db->set_utraps_enabled(probes.utraps);
        nogoods_db->set_subset_utraps_enabled(probes.v21_utraps);
        nogoods_db->set_v27_mem_nov(probes.v27_mem_nov);
        if (probes.h2_nogoods && h2_ptr) {
            nogoods_db->seed_h2_dead_end_pairs(*h2_ptr);
        }
        if (probes.utraps || probes.nogoods) {
            nogoods_db->seed_structural_dead_ends(h2_ptr);
        }
    }
    DeadEndNogoodDB* nogoods_ptr = (nogoods_db && nogoods_db->is_eligible()) ? &(*nogoods_db) : nullptr;
    std::optional<AcyclicOneShotDeadEndDetector> acyclic_db;
    if (probes.v23_oneshot) {
        acyclic_db.emplace(active_task, fdr, guard, probes.v24_deadends, probes.v25_deadends,
                           probes.v26_heur_deadends, probes.nogoods ? nogoods_ptr : nullptr,
                           probes.v27_heur_deadends, probes.v29_pot_cover);
    }
    const AcyclicOneShotDeadEndDetector* acyclic_ptr =
        (acyclic_db && acyclic_db->is_active()) ? &(*acyclic_db) : nullptr;
    std::optional<FreezeDeadEndDetector> freeze_db;
    if (probes.v25_deadends) {
        freeze_db.emplace(active_task, fdr, guard, probes.v25_deadends, probes.v26_heur_deadends);
    }
    const FreezeDeadEndDetector* freeze_ptr =
        (freeze_db && freeze_db->is_active()) ? &(*freeze_db) : nullptr;
    std::optional<CommutativeOneShotPOR> por_db;
    if (probes.v26_por_mem) {
        por_db.emplace(active_task, fdr, guard, probes.v26_por_mem);
    }
    const CommutativeOneShotPOR* por_ptr =
        (por_db && por_db->is_active()) ? &(*por_db) : nullptr;
    const bool use_dynamic_potentials = probes.v21_potentials_dynamic || probes.v20_potentials;
    if (potentials_ptr || acyclic_ptr || freeze_ptr || por_ptr) {
        std::vector<std::uint64_t> root_pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(ws0, root_pk.data());
        if (potentials_ptr) {
            const bool root_dead = use_dynamic_potentials
                                       ? potentials_ptr->is_dead_end(root_pk.data())
                                       : potentials_ptr->matches_static(root_pk.data());
            if (root_dead) {
                potentials_ptr->note_pruned();
                res.status = SearchStatus::Unsolvable;
                return res;
            }
        }
        if (acyclic_ptr && acyclic_ptr->is_dead_end(root_pk.data())) {
            acyclic_ptr->note_pruned();
            res.status = SearchStatus::Unsolvable;
            return res;
        }
        if (freeze_ptr && freeze_ptr->is_dead_end(root_pk.data(), /*full_matching=*/true)) {
            freeze_ptr->note_pruned();
            res.status = SearchStatus::Unsolvable;
            return res;
        }
        if (por_ptr && por_ptr->is_active() && por_ptr->is_dead_end(root_pk.data())) {
            res.status = SearchStatus::Unsolvable;
            return res;
        }
    }
    auto apply_v23_bfws_opts = [&](BfwsOptions& o) {
        o.use_v22_hygiene = probes.v22_hygiene;
        o.use_v22_bfws = probes.v22_portfolio;
        o.use_v23_bfws = probes.v23_bfws_rb_dec;
        o.use_v23_axioms = probes.v23_axioms;
        o.use_v23_rpg_dom = probes.v23_rpg_dom;
        o.use_v23_potentials = probes.v23_potentials;
        o.use_v23_hygiene = probes.v23_hygiene;
        o.use_v24_chains = probes.v24_chains_rpg;
        o.use_v24_axioms = probes.v24_axioms;
        o.use_v24_portfolio = probes.v24_portfolio;
        o.use_v25_bfws = probes.v25_bfws_portfolio;
        o.use_v26_heur = probes.v26_heur_deadends;
        o.use_v26_budget = probes.v26_budget_inv;
        o.use_v27_mem_nov = probes.v27_mem_nov;
        o.use_v28_plateau = probes.v28_plateau_mem;
        o.use_v29_bfws = probes.v29_search_sched;
        o.use_v30_bfws = probes.v30_bfws_sched;
        o.orbit_sym = orbit_sym_ptr;
    };
    std::optional<Heuristic> shared_heuristic;
    auto ensure_shared_heuristic = [&]() -> Heuristic* {
        if (!probes.v24_chains_rpg) return nullptr;
        if (!shared_heuristic) {
            shared_heuristic.emplace(active_task, false, probes.v18_landmarks,
                                     probes.v20_ce_pref, probes.v20_hadd_scale,
                                     probes.v23_rpg_dom, probes.v23_goal_order,
                                     probes.v24_chains_rpg, &guard,
                                     probes.v27_heur_deadends);
        }
        return &(*shared_heuristic);
    };
    bool prebuild_shared_h_for_bfws = false;
    if (probes.v24_chains_rpg) {
        const int nb_bfws = std::max(0, active_task.num_base_facts);
        std::size_t total_axioms_bfws = 0;
        bool pos_ax_ok = false;
        if (active_task.has_axioms() && probes.v20_bfws_axiom_rpg &&
            !active_task.has_extra_conds()) {
            pos_ax_ok = true;
            for (int ng : active_task.goal_neg) {
                if (ng >= nb_bfws) {
                    pos_ax_ok = false;
                    break;
                }
            }
            if (pos_ax_ok) {
                for (const auto& op : active_task.operators) {
                    if (op.extra_cond >= 0) {
                        pos_ax_ok = false;
                        break;
                    }
                    for (int nf : op.neg_pre) {
                        if (nf >= nb_bfws) {
                            pos_ax_ok = false;
                            break;
                        }
                    }
                    if (!pos_ax_ok) break;
                    for (const auto& ce : op.cond_effects) {
                        if (ce.extra_cond >= 0) {
                            pos_ax_ok = false;
                            break;
                        }
                        for (int nf : ce.neg_cond) {
                            if (nf >= nb_bfws) {
                                pos_ax_ok = false;
                                break;
                            }
                        }
                        if (!pos_ax_ok) break;
                    }
                    if (!pos_ax_ok) break;
                }
            }
            if (pos_ax_ok) {
                for (const auto& stratum : active_task.strata_axioms) {
                    total_axioms_bfws += stratum.size();
                    for (const auto& ax : stratum) {
                        if (ax.extra_cond >= 0) {
                            pos_ax_ok = false;
                            break;
                        }
                        for (int nf : ax.neg_cond) {
                            if (nf >= nb_bfws) {
                                pos_ax_ok = false;
                                break;
                            }
                        }
                        if (!pos_ax_ok) break;
                    }
                    if (!pos_ax_ok) break;
                }
            }
        }
        const bool has_neg_derived_axioms = active_task.has_axioms() && !pos_ax_ok;
        const std::size_t est_rops =
            active_task.operators.size() + count_total_ces(active_task) +
            (pos_ax_ok ? total_axioms_bfws : 0ULL);
        prebuild_shared_h_for_bfws =
            active_task.has_extra_conds() || has_neg_derived_axioms ||
            nb_bfws <= 0 || active_task.num_facts > 250000 || est_rops > 4000000ULL;
    }
    std::optional<BfwsEngine> bfws_engine;
    auto ensure_bfws = [&]() -> BfwsEngine& {
        if (!bfws_engine) {
            TaskSymmetry* sym_ptr = (symmetry && symmetry->is_active()) ? &(*symmetry) : nullptr;
            Heuristic* sh_ptr = prebuild_shared_h_for_bfws ? ensure_shared_heuristic() : nullptr;
            bfws_engine.emplace(active_task, fdr, sg, sym_ptr, lm_graph, guard, nogoods_ptr,
                                probes.v20_dred_axioms, probes.v20_bfws_axiom_rpg, potentials_ptr,
                                acyclic_ptr, probes.v23_rpg_dom, probes.v23_axioms,
                                probes.v24_chains_rpg, sh_ptr, freeze_ptr,
                                probes.v25_bfws_portfolio, por_ptr);
        }
        return *bfws_engine;
    };
    std::optional<RedBlackEngine> rb_engine;
    auto ensure_rb = [&]() -> RedBlackEngine& {
        if (!rb_engine) {
            TaskSymmetry* sym_ptr = (symmetry && symmetry->is_active()) ? &(*symmetry) : nullptr;
            rb_engine.emplace(active_task, fdr, sg, sym_ptr, lm_graph, guard, nogoods_ptr,
                              probes.rb_v18, potentials_ptr, acyclic_ptr, probes.v23_bfws_rb_dec,
                              probes.v24_rb_ce, probes.v25_rb_ce, por_ptr,
                              probes.v26_heur_deadends, probes.v26_budget_inv,
                              probes.v28_plateau_mem, probes.v29_search_sched,
                              probes.v30_bfws_sched);
        }
        return *rb_engine;
    };
    std::optional<DecoupledEngine> dec_engine;
    auto ensure_dec = [&]() -> DecoupledEngine& {
        if (!dec_engine) {
            const double dec_rem =
                (guard.time_limit_sec() > 0.0)
                    ? std::max(0.0, guard.time_limit_sec() - guard.elapsed_sec())
                    : 60.0;
            double dec_ctor_budget =
                probes.v26_por_mem ? std::min(1.2, std::max(0.3, dec_rem * 0.12)) : 0.0;
            if (!probes.decoupled_only && probes.v28_plateau_mem &&
                active_task.operators.size() > 250000ULL) {
                dec_ctor_budget = std::min(dec_ctor_budget > 0.0 ? dec_ctor_budget : 0.35, 0.35);
            }
            dec_engine.emplace(active_task, fdr, lm_graph, guard, probes.multivar_decoupled,
                               nogoods_ptr, potentials_ptr, probes.v22_decoupled,
                               probes.v23_bfws_rb_dec, probes.v24_portfolio,
                               probes.v25_bfws_portfolio, dec_ctor_budget, probes.v26_por_mem,
                               probes.v27_heur_deadends, probes.v28_plateau_mem,
                               probes.v29_decoupled_rev);
        }
        return *dec_engine;
    };

    if (probes.decoupled_only) {
        auto& de = ensure_dec();
        if (de.is_active()) {
            const double total_lim = (guard.time_limit_sec() > 0.0) ? guard.time_limit_sec() : 60.0;
            const std::size_t mem_lim =
                (guard.memory_limit_mb() > 0) ? (guard.memory_limit_mb() * 1024ULL * 1024ULL) : (4096ULL << 20);
            DecoupledOptions dopt;
            dopt.use_landmarks = !probes.decoupled_no_lm;
            dopt.allow_fork_landmarks = probes.v21_decoupled_fork_lm;
            dopt.use_v21_decoupled = probes.v21_decoupled;
            dopt.use_v22_decoupled = probes.v22_decoupled;
            dopt.use_v23_decoupled = probes.v23_bfws_rb_dec;
            dopt.use_v23_potentials = probes.v23_potentials;
            dopt.use_v24_decoupled = probes.v24_portfolio;
            dopt.use_v25_decoupled = probes.v25_bfws_portfolio;
            dopt.use_v27_dec = probes.v27_heur_deadends;
            dopt.use_v28_mem = probes.v28_plateau_mem;
            dopt.use_v29_dec = probes.v29_decoupled_rev;
            dopt.deadline_sec = (guard.time_limit_sec() > 0.0) ? total_lim : 1e18;
            dopt.max_bytes = (mem_lim * 55ULL) / 100ULL;
            dopt.trace = probes.trace;
            dopt.phase_name = "decoupled";
            if (de.run(ws0, dopt, res)) return res;
        }
        res.status = SearchStatus::ResourceLimit;
        return res;
    }

    if (probes.rb_only) {
        auto& rbe = ensure_rb();
        if (rbe.is_active()) {
            const double total_lim = (guard.time_limit_sec() > 0.0) ? guard.time_limit_sec() : 60.0;
            const std::size_t mem_lim =
                (guard.memory_limit_mb() > 0) ? (guard.memory_limit_mb() * 1024ULL * 1024ULL) : (4096ULL << 20);
            RedBlackOptions ro;
            ro.use_landmarks = !probes.rb_no_lm;
            ro.use_lookahead = probes.rb_lookahead;
            ro.use_dynamic_potentials = use_dynamic_potentials;
            ro.use_v22_rb = probes.v22_portfolio;
            ro.use_v23_rb = probes.v23_bfws_rb_dec;
            ro.use_v24_rb = probes.v24_rb_ce;
            ro.use_v24_chains = probes.v24_chains_rpg;
            ro.use_v25_rb = probes.v25_rb_ce;
            ro.use_v26_por_mem = probes.v26_por_mem;
            ro.use_v26_heur = probes.v26_heur_deadends;
            ro.use_v27_mem_nov = probes.v27_mem_nov;
            ro.use_v28_rb = probes.v28_plateau_mem;
            ro.use_v29_rb = probes.v29_search_sched;
            ro.use_v30_rb = probes.v30_bfws_sched;
            ro.orbit_sym = orbit_sym_ptr;
            ro.deadline_sec = (guard.time_limit_sec() > 0.0) ? total_lim : 1e18;
            ro.max_bytes = (mem_lim * 55ULL) / 100ULL;
            ro.trace = probes.trace;
            ro.phase_name = "rb-gbfs";
            if (rbe.run(ws0, ro, res)) return res;
        }
        res.status = SearchStatus::ResourceLimit;
        return res;
    }

    if (probes.bfws_only) {
        auto& eng = ensure_bfws();
        const double total_lim = (guard.time_limit_sec() > 0.0) ? guard.time_limit_sec() : 60.0;
        const double now0 = guard.elapsed_sec();
        const double rem0 = std::max(0.5, total_lim - now0);
        const std::size_t mem_lim =
            (guard.memory_limit_mb() > 0) ? (guard.memory_limit_mb() * 1024ULL * 1024ULL) : (4096ULL << 20);
        if (probes.bfws_f5) {
            BfwsOptions o;
            o.max_width = 2;
            o.prune_above_width = false;
            o.use_landmarks = !probes.bfws_no_lm;
            o.use_hff_partition = true;
            apply_v23_bfws_opts(o);
            o.deadline_sec = (guard.time_limit_sec() > 0.0) ? total_lim : 1e18;
            o.max_bytes = (mem_lim * 55ULL) / 100ULL;
            o.trace = probes.trace;
            o.phase_name = "f5-bfws";
            if (eng.run(ws0, o, res)) return res;
            res.status = SearchStatus::ResourceLimit;
            return res;
        }
        // 1-BFWS -> 2-BFWS -> complete BFWS(f5)
        {
            BfwsOptions o;
            o.max_width = 1;
            o.prune_above_width = true;
            o.use_landmarks = !probes.bfws_no_lm;
            apply_v23_bfws_opts(o);
            o.deadline_sec = now0 + std::min(3.0, rem0 * 0.15);
            o.max_bytes = (mem_lim * 30ULL) / 100ULL;
            o.trace = probes.trace;
            o.phase_name = "1-bfws";
            if (eng.run(ws0, o, res)) return res;
        }
        {
            const double now1 = guard.elapsed_sec();
            const double rem1 = std::max(0.0, total_lim - now1);
            if (rem1 > 0.05) {
                BfwsOptions o;
                o.max_width = 2;
                o.prune_above_width = true;
                o.use_landmarks = !probes.bfws_no_lm;
                apply_v23_bfws_opts(o);
                o.deadline_sec = now1 + rem1 * 0.55;
                o.max_bytes = (mem_lim * 45ULL) / 100ULL;
                o.trace = probes.trace;
                o.phase_name = "2-bfws";
                if (eng.run(ws0, o, res)) return res;
            }
        }
        {
            const double now2 = guard.elapsed_sec();
            if (guard.time_limit_sec() < 0.0 || now2 < total_lim) {
                BfwsOptions o;
                o.max_width = 2;
                o.prune_above_width = false;
                o.use_landmarks = !probes.bfws_no_lm;
                apply_v23_bfws_opts(o);
                o.deadline_sec = (guard.time_limit_sec() > 0.0) ? total_lim : 1e18;
                o.max_bytes = (mem_lim * 55ULL) / 100ULL;
                o.trace = probes.trace;
                o.phase_name = "dual-bfws";
                if (eng.run(ws0, o, res)) return res;
            }
        }
        res.status = SearchStatus::ResourceLimit;
        return res;
    }

    const int root_g_count = count_unsat_goals(active_task, ws0);
    const bool small_goal_many_lm =
        probes.v24_portfolio && !probes.bfws_no_lm && lm_graph.is_active() &&
        root_g_count <= 4 && lm_graph.num_landmarks() >= 8 * std::max(1, root_g_count);
    bool has_recursive_axioms_core = false;
    for (bool rec : active_task.stratum_is_recursive) {
        if (rec) {
            has_recursive_axioms_core = true;
            break;
        }
    }

    // Fast polynomial 1-BFWS(R_G) burst before heavy search.
    // Exhausts in milliseconds on small tasks and solves wide width-1 tasks in < 0.8s.
    bool bfws1_exhausted = false;
    bool bfws1_hit_exp_cap = false;
    int bfws1_best_goals = -1;
    int bfws1_best_lm = -1;
    std::size_t bfws1_exp = 0;
    std::size_t bfws1_dead = 0;
    std::vector<int> bfws1_best_prefix;
    std::vector<std::uint64_t> bfws1_best_packed;
    const bool skip_early_bfws_axioms =
        active_task.has_axioms() && active_task.num_facts > 10000 &&
        (!probes.v22_axioms || active_task.operators.size() > 2000ULL);
    if (probes.bfws && probes.bfws_early && !skip_early_bfws_axioms) {
        const double pre_now = guard.elapsed_sec();
        const double pre_rem = (guard.time_limit_sec() > 0.0)
                                   ? std::max(0.0, guard.time_limit_sec() - pre_now)
                                   : 60.0;
        if (std::min(0.8, pre_rem * 0.02) > 0.05) {
            auto& eng = ensure_bfws();
            const double now = probes.v24_chains_rpg ? guard.elapsed_sec() : pre_now;
            const double rem = (guard.time_limit_sec() > 0.0)
                                   ? std::max(0.0, guard.time_limit_sec() - now)
                                   : 60.0;
            const double cap = std::min(0.8, rem * 0.02);
            if (cap > 0.05) {
                const std::size_t mem_lim =
                    (guard.memory_limit_mb() > 0) ? (guard.memory_limit_mb() * 1024ULL * 1024ULL) : (4096ULL << 20);
                BfwsOptions o;
                o.max_width = 1;
                o.prune_above_width = true;
                o.use_landmarks = small_goal_many_lm;
                if (probes.v26_heur_deadends && root_g_count <= 2 &&
                    (!lm_graph.is_active() || lm_graph.num_landmarks() <= root_g_count + 1) &&
                    !has_recursive_axioms_core && active_task.operators.size() <= 150000ULL) {
                    o.use_hff_partition = true;
                }
                o.deadline_sec = now + cap;
                if (probes.v19_bfws_extend) {
                    if (probes.v23_hygiene) {
                        const double early_ext_frac = probes.v26_budget_inv ? 0.35 : 0.18;
                        o.extend_deadline_sec = now + std::min(10.0, rem * early_ext_frac);
                        o.max_expansions = 100000;
                        o.progress_grace_sec = 0.65;
                    } else {
                        o.extend_deadline_sec = now + std::min(5.0, rem * 0.10);
                        o.max_expansions = 60000;
                    }
                } else {
                    o.max_expansions = 25000;
                }
                if (probes.v22_axioms && active_task.has_axioms()) {
                    o.progress_grace_sec = 1.25;
                    const double ax_ext_frac = probes.v26_budget_inv ? 0.35 : 0.20;
                    o.extend_deadline_sec =
                        std::max(o.extend_deadline_sec, now + std::min(10.0, rem * ax_ext_frac));
                }
                if (probes.v24_axioms && has_recursive_axioms_core &&
                    active_task.num_facts > 5000) {
                    o.deadline_sec = std::min(o.deadline_sec, now + 1.5);
                    if (o.extend_deadline_sec > 0.0) {
                        o.extend_deadline_sec = std::min(o.extend_deadline_sec, now + 1.5);
                    }
                }
                o.max_bytes = (mem_lim * 15ULL) / 100ULL;
                o.use_dynamic_potentials = use_dynamic_potentials;
                apply_v23_bfws_opts(o);
                o.use_v22_bfws = probes.v22_portfolio || (probes.v22_axioms && active_task.has_axioms());
                o.trace = probes.trace;
                o.phase_name = "1-bfws";
                if (eng.run(ws0, o, res, &bfws1_best_goals, &bfws1_best_lm, &bfws1_exhausted)) {
                    return res;
                }
                bfws1_exp = eng.last_expanded();
                bfws1_dead = eng.last_dead_ends();
                bfws1_hit_exp_cap =
                    (!bfws1_exhausted && o.max_expansions > 0 && bfws1_exp >= o.max_expansions);
                if (probes.v28_plateau_mem && !eng.last_best_prefix().empty()) {
                    bfws1_best_prefix = eng.last_best_prefix();
                    bfws1_best_packed = eng.last_best_packed();
                }
            }
        }
    }

    // Early strong-fork decoupled burst (v24_portfolio):
    // When a task has a strong pure-fork factoring coupled with a monotone center variable
    // or global conservation potential (detected in ~1-5ms on <=120k ops), run a brief
    // decoupled burst before initial GBFS so fork-dominated tasks solve in <0.5s instead of 15-22s.
    if (probes.v24_portfolio && probes.decoupled && !active_task.has_axioms() &&
        !has_cond_effects && active_task.operators.size() <= 120000ULL) {
        const double now_d = guard.elapsed_sec();
        const double rem_d = (guard.time_limit_sec() > 0.0)
                                 ? std::max(0.0, guard.time_limit_sec() - now_d)
                                 : 60.0;
        if (rem_d >= 6.0) {
            auto& de = ensure_dec();
            if (de.is_strong_factoring() && de.num_pure_fork_goals() >= 2 &&
                (de.num_monotone_center_vars() >= 1 ||
                 (potentials_ptr && potentials_ptr->is_active()))) {
                const std::size_t mem_lim =
                    (guard.memory_limit_mb() > 0) ? (guard.memory_limit_mb() * 1024ULL * 1024ULL) : (4096ULL << 20);
                const double t0 = guard.elapsed_sec();
                const double rem0 = (guard.time_limit_sec() > 0.0)
                                        ? std::max(0.0, guard.time_limit_sec() - t0)
                                        : 60.0;
                DecoupledOptions dopt;
                dopt.use_landmarks = !probes.decoupled_no_lm;
                dopt.allow_fork_landmarks = probes.v21_decoupled_fork_lm;
                dopt.use_v21_decoupled = probes.v21_decoupled;
                dopt.use_v22_decoupled = probes.v22_decoupled;
                dopt.use_v23_decoupled = probes.v23_bfws_rb_dec;
                dopt.use_v23_potentials = probes.v23_potentials;
                dopt.use_v24_decoupled = probes.v24_portfolio;
                dopt.use_v25_decoupled = probes.v25_bfws_portfolio;
                dopt.use_v27_dec = probes.v27_heur_deadends;
                dopt.use_v28_mem = probes.v28_plateau_mem;
                dopt.use_v29_dec = probes.v29_decoupled_rev;
                dopt.deadline_sec = t0 + std::min(2.0, rem0 * 0.05);
                dopt.extend_deadline_sec = t0 + std::min(6.0, rem0 * 0.14);
                dopt.stall_sec = 1.5;
                dopt.max_bytes = (mem_lim * 20ULL) / 100ULL;
                dopt.trace = probes.trace;
                dopt.phase_name = "decoupled-early";
                if (de.run(ws0, dopt, res)) return res;
            }
        }
    }

    // Optional short early Red-Black GBFS + Lookahead burst (or adaptive v24_portfolio / v28 burst
    // when polynomial 1-BFWS exhausted quickly or hit high dead-end rate with poor goal progress).
    const bool v28_rb_early_deadend =
        probes.v28_plateau_mem && probes.v24_portfolio && probes.red_black &&
        !active_task.has_axioms() &&
        (bfws1_exhausted || bfws1_exp < 10000ULL) &&
        bfws1_dead > bfws1_exp && bfws1_dead >= 500ULL &&
        (bfws1_best_goals < 0 || root_g_count <= 0 ||
         bfws1_best_goals * 2 > root_g_count) &&
        active_task.operators.size() <= 450000ULL;
    const bool auto_rb_early =
        (probes.v24_portfolio && probes.red_black && !active_task.has_axioms() &&
         bfws1_exhausted &&
         (bfws1_best_goals < 0 || root_g_count <= 0 ||
          bfws1_best_goals * 4 >= root_g_count * 3) &&
         active_task.operators.size() <= 160000ULL) ||
        v28_rb_early_deadend;
    int early_rb_best_g = -1;
    int early_rb_best_lm = -1;
    if (probes.red_black && (probes.rb_early || auto_rb_early)) {
        const double now = guard.elapsed_sec();
        const double rem = (guard.time_limit_sec() > 0.0)
                               ? std::max(0.0, guard.time_limit_sec() - now)
                               : 60.0;
        const double cap = probes.rb_early
                               ? std::min(0.8, rem * 0.02)
                               : (v28_rb_early_deadend ? std::min(1.5, rem * 0.04)
                                                       : std::min(0.35, rem * 0.01));
        if (cap > 0.05 && rem >= 6.0) {
            auto& rbe = ensure_rb();
            if (rbe.is_active()) {
                const double t0 = guard.elapsed_sec();
                const double rem0 = (guard.time_limit_sec() > 0.0)
                                        ? std::max(0.0, guard.time_limit_sec() - t0)
                                        : 60.0;
                const std::size_t mem_lim =
                    (guard.memory_limit_mb() > 0) ? (guard.memory_limit_mb() * 1024ULL * 1024ULL) : (4096ULL << 20);
                RedBlackOptions ro;
                ro.use_landmarks = !probes.rb_no_lm;
                ro.use_lookahead = probes.rb_lookahead;
                ro.use_dynamic_potentials = use_dynamic_potentials;
                ro.use_v22_rb = probes.v22_portfolio;
                ro.use_v23_rb = probes.v23_bfws_rb_dec;
                ro.use_v24_rb = probes.v24_rb_ce;
                ro.use_v24_chains = probes.v24_chains_rpg;
                ro.use_v25_rb = probes.v25_rb_ce;
                ro.use_v26_por_mem = probes.v26_por_mem;
                ro.use_v26_heur = probes.v26_heur_deadends;
                ro.use_v27_mem_nov = probes.v27_mem_nov;
                ro.use_v28_rb = probes.v28_plateau_mem;
                ro.use_v29_rb = probes.v29_search_sched;
                ro.use_v30_rb = probes.v30_bfws_sched;
                ro.orbit_sym = orbit_sym_ptr;
                ro.deadline_sec = t0 + cap;
                if (v28_rb_early_deadend && !probes.rb_early) {
                    ro.paused_goals = bfws1_best_goals;
                    ro.paused_lm = bfws1_best_lm;
                    ro.extend_deadline_sec = t0 + std::min(8.0, rem0 * 0.16);
                    ro.win_deadline_sec = t0 + std::min(16.0, rem0 * 0.30);
                    ro.stall_sec = 0.8;
                    ro.max_expansions = probes.v29_search_sched ? 80000 : 40000;
                } else if (probes.v24_portfolio) {
                    ro.extend_deadline_sec = t0 + std::min(1.25, rem0 * 0.03);
                    ro.stall_sec = 0.35;
                    ro.max_expansions = 40000;
                } else {
                    ro.max_expansions = 2000;
                }
                ro.max_bytes = (mem_lim * 15ULL) / 100ULL;
                ro.trace = probes.trace;
                ro.phase_name = "rb-early";
                if (rbe.run(ws0, ro, res, &early_rb_best_g, &early_rb_best_lm)) return res;
                if (probes.v29_search_sched && rb_engine.has_value()) {
                    if (guard.current_rss_bytes() >= (mem_lim * 30ULL) / 100ULL ||
                        active_task.operators.size() > 200000ULL) {
                        rb_engine.reset();
#if defined(__GLIBC__)
                        malloc_trim(0);
#endif
                    }
                }
            }
        }
    }

    const std::size_t ng_after_early_bfws = nogoods_ptr ? nogoods_ptr->size() : 0ULL;

    const bool start_with_facts = lm_graph.is_active() && lm_graph.num_words() > 12 &&
                                  fdr.num_vars() > 2000;
    SearchContext context{active_task, guard, ws0, fdr, sg, symmetry, orbit_sym_ptr, lm_graph, nogoods_ptr,
                          potentials_ptr, acyclic_ptr, freeze_ptr, por_ptr, bfws_engine, rb_engine,
                          dec_engine, shared_heuristic,
                          bfws1_exhausted, bfws1_best_goals, ng_after_early_bfws, allow_restarts,
                          retain_frontier, start_with_facts, was_rerooted, root_g_count, probes};
    context.bfws1_best_lm = bfws1_best_lm;
    context.bfws1_hit_exp_cap = bfws1_hit_exp_cap;
    if (probes.v28_plateau_mem) {
        if (bfws1_best_goals >= 0) {
            context.record_phase_progress(SearchContext::LP_BFWS, bfws1_best_goals, bfws1_best_lm,
                                          std::numeric_limits<float>::infinity());
        }
        if (!bfws1_best_prefix.empty() && !bfws1_best_packed.empty()) {
            context.record_saved_frontier(bfws1_best_goals, bfws1_best_lm,
                                          std::numeric_limits<float>::infinity(),
                                          bfws1_best_packed.data(),
                                          static_cast<int>(bfws1_best_packed.size()),
                                          bfws1_best_prefix);
        }
        if (early_rb_best_g >= 0) {
            context.record_phase_progress(SearchContext::LP_REDBLACK, early_rb_best_g,
                                          early_rb_best_lm,
                                          std::numeric_limits<float>::infinity());
        }
    }

    if (!context.run_phase(SearchPhase::Default, start_with_facts, search_start, res)) {
        // Under memory pressure or post-Round-1 unwind, free heavy engines before the next round.
        if (probes.v27_portfolio) {
            bfws_engine.reset();
            rb_engine.reset();
            dec_engine.reset();
#if defined(__GLIBC__)
            malloc_trim(0);
#endif
            if (!context.round1_done) {
                if (context.alternatives(res, 0.0, 1)) return res;
            }
            const bool has_time_lim = (guard.time_limit_sec() > 0.0);
            const double tl_loop = has_time_lim ? guard.time_limit_sec() : 60.0;
            const double hard_end_loop =
                (tl_loop > 8.0) ? (tl_loop - 2.0) : (tl_loop * 0.85);
            int empty_rounds = 0;
            bool h2_r2_attempted = false;
            const int start_round =
                probes.v28_plateau_mem ? std::max(2, context.suspended_long_round + 1) : 2;
            for (int round = start_round;
                 allow_restarts &&
                 (has_time_lim ? (guard.elapsed_sec() < hard_end_loop - 2.0) : (round <= 2));
                 ++round) {
                guard.check_periodic(true, true);
                bfws_engine.reset();
                rb_engine.reset();
                dec_engine.reset();
#if defined(__GLIBC__)
                malloc_trim(0);
#endif
                if (nogoods_ptr) {
                    nogoods_ptr->reset_round_throttle();
                }

                // One-time Round-2 preprocessing escalation: run scaled h^2 and seed sound
                // backward-h^2 dead-end pairs into DeadEndNogoodDB (without rebuilding fdr/sg).
                if ((!h2_r2_attempted && (probes.v28_plateau_mem || round == 2)) &&
                    !h2_completed && has_time_lim &&
                    (hard_end_loop - guard.elapsed_sec()) >= 180.0 &&
                    probes.h2_nogoods && nogoods_db.has_value() &&
                    !active_task.has_axioms() && !active_task.has_extra_conds() &&
                    active_task.num_base_facts > 0 && active_task.num_base_facts <= 40000 &&
                    active_task.operators.size() <= 500000ULL) {
                    h2_r2_attempted = true;
                    const int old_n = active_task.num_base_facts;
                    std::unordered_map<std::string_view, int> name_to_old_f;
                    bool names_unique =
                        (active_task.fact_names.size() >= static_cast<std::size_t>(old_n));
                    if (names_unique) {
                        name_to_old_f.reserve(static_cast<std::size_t>(old_n) * 2ULL + 8ULL);
                        for (int f = 0; f < old_n; ++f) {
                            auto [it, ins] = name_to_old_f.emplace(
                                std::string_view(active_task.fact_names[static_cast<std::size_t>(f)]),
                                f);
                            if (!ins) {
                                names_unique = false;
                                break;
                            }
                        }
                    }
                    const std::size_t mem_lim_h2 =
                        (guard.memory_limit_mb() > 0)
                            ? (guard.memory_limit_mb() * 1024ULL * 1024ULL)
                            : (4096ULL << 20);
                    const std::size_t cur_mem_h2 =
                        std::max(guard.current_rss_bytes(), guard.current_vsize_bytes());
                    const std::size_t h2_mem_budget =
                        std::min<std::size_t>(1024ULL << 20, (mem_lim_h2 * 20ULL) / 100ULL);
                    const std::size_t est_copy_bytes =
                        active_task.op_name_pool.size() +
                        active_task.operators.size() * 192ULL +
                        count_total_ces(active_task) * 128ULL +
                        active_task.fact_names.size() * 40ULL;
                    const std::size_t cur_rss_mb =
                        (guard.current_rss_bytes() + (1ULL << 20) - 1ULL) >> 20;
                    const std::size_t h2_guard_mem_mb =
                        (guard.memory_limit_mb() > 0)
                            ? std::min<std::size_t>(
                                  (guard.memory_limit_mb() * 72ULL) / 100ULL,
                                  cur_rss_mb + (h2_mem_budget >> 20))
                            : 0ULL;
                    const bool h2_mem_ok =
                        names_unique &&
                        h2_mem_budget >= (64ULL << 20) &&
                        cur_mem_h2 + est_copy_bytes + (64ULL << 20) <
                            (mem_lim_h2 * 70ULL) / 100ULL &&
                        (guard.memory_limit_mb() == 0 || h2_guard_mem_mb > cur_rss_mb + 32ULL);
                    if (h2_mem_ok) {
                        const double rem_h2 = std::max(0.0, hard_end_loop - guard.elapsed_sec());
                        const double h2_budget = std::min(20.0, rem_h2 * 0.03);
                        try {
                            ResourceGuard h2_guard(h2_budget + 1.0, h2_guard_mem_mb);
                            Task h2_copy = active_task;
                            H2Result h2_r2 = run_h2_pruning(
                                h2_copy, h2_guard, h2_budget, probes.ce_h2,
                                probes.v19_fast_h2, /*scale_v20=*/true,
                                probes.v21_h2, probes.v22_hygiene,
                                probes.v24_portfolio, probes.v26_heur_deadends,
                                probes.v28_split_ground, probes.v29_pot_cover,
                                probes.v30_ground_h2);
                            if (h2_r2.proved_unsolvable) {
                                res.status = SearchStatus::Unsolvable;
                                return res;
                            }
                            if (h2_r2.computed) {
                                h2_completed = true;
                                context.h2_r2_just_completed = true;
                                const int new_n = h2_copy.num_base_facts;
                                bool map_ok = (new_n > 0 && new_n <= old_n &&
                                               h2_copy.fact_names.size() >=
                                                   static_cast<std::size_t>(new_n));
                                std::vector<int> new_to_old(
                                    static_cast<std::size_t>(std::max(0, new_n)), -1);
                                std::vector<std::uint8_t> kept(static_cast<std::size_t>(old_n), 0);
                                int prev_old = -1;
                                for (int ni = 0; map_ok && ni < new_n; ++ni) {
                                    auto it = name_to_old_f.find(std::string_view(
                                        h2_copy.fact_names[static_cast<std::size_t>(ni)]));
                                    if (it == name_to_old_f.end() || it->second <= prev_old) {
                                        map_ok = false;
                                        break;
                                    }
                                    new_to_old[static_cast<std::size_t>(ni)] = it->second;
                                    kept[static_cast<std::size_t>(it->second)] = 1;
                                    prev_old = it->second;
                                }
                                if (map_ok) {
                                    H2Result h2_remapped;
                                    h2_remapped.computed = true;
                                    auto remap_lit = [&](int lit) -> int {
                                        if (lit >= 0 && lit < new_n) {
                                            return new_to_old[static_cast<std::size_t>(lit)];
                                        }
                                        if (lit >= new_n && lit < 2 * new_n) {
                                            return old_n + new_to_old[static_cast<std::size_t>(lit - new_n)];
                                        }
                                        return -1;
                                    };
                                    for (int f = 0; f < old_n; ++f) {
                                        if (!kept[static_cast<std::size_t>(f)]) {
                                            h2_remapped.dead_end_units.push_back(f);
                                        }
                                    }
                                    for (int u_lit : h2_r2.dead_end_units) {
                                        const int rl = remap_lit(u_lit);
                                        if (rl >= 0) h2_remapped.dead_end_units.push_back(rl);
                                    }
                                    h2_remapped.dead_end_pairs.reserve(h2_r2.dead_end_pairs.size());
                                    for (const auto& [l1, l2] : h2_r2.dead_end_pairs) {
                                        const int r1 = remap_lit(l1);
                                        const int r2 = remap_lit(l2);
                                        if (r1 >= 0 && r2 >= 0) {
                                            h2_remapped.dead_end_pairs.emplace_back(r1, r2);
                                        }
                                    }
                                    nogoods_db->seed_h2_dead_end_pairs(h2_remapped);
                                    nogoods_ptr = nogoods_db->is_eligible() ? &(*nogoods_db) : nullptr;
                                    context.nogoods = nogoods_ptr;
                                    if (nogoods_ptr && nogoods_ptr->has_nogoods()) {
                                        std::vector<std::uint64_t> root_pk(
                                            static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
                                        fdr.pack(ws0, root_pk.data());
                                        if (nogoods_ptr->matches_any(root_pk.data())) {
                                            nogoods_ptr->note_pruned();
                                            res.status = SearchStatus::Unsolvable;
                                            return res;
                                        }
                                    }
                                }
                            }
                        } catch (const ResourceLimitException&) {
                            guard.check_periodic(true, true);
                        } catch (const std::bad_alloc&) {
                            guard.check_periodic(true, true);
                        }
#if defined(__GLIBC__)
                        malloc_trim(0);
#endif
                    }
                }

                const double t_round_start = guard.elapsed_sec();
                if (has_time_lim && t_round_start >= hard_end_loop - 2.0) break;
                const double mult = std::min(8.0, std::pow(1.8, static_cast<double>(round - 2)));
                const std::uint64_t rseed =
                    splitmix64(0x9e3779b97f4a7c15ULL * static_cast<std::uint64_t>(round));
                if (context.alternatives_long_round(res, round, mult, rseed)) {
                    return res;
                }
                if (guard.elapsed_sec() - t_round_start < 0.05) {
                    if (++empty_rounds >= 2) break;
                } else {
                    empty_rounds = 0;
                }
            }
        } else if (probes.v26_budget_inv) {
            if (!context.round1_done) {
                if (context.alternatives(res, 0.0, 1)) return res;
            }
            const double tl = guard.time_limit_sec();
            if (tl > 120.0 && guard.elapsed_sec() < tl - 10.0) {
                context.alternatives(res, 0.0, 2);
            }
        } else {
            context.alternatives(res);
        }
    }
    return res;
}

} // namespace

SearchResult run_gbfs(const Task& task, ResourceGuard& guard, bool allow_restarts,
                      bool retain_frontier, ProbeOptions probes) {
    SearchResult res;

    // Step 1: Evaluate initial state (with axioms if present) and check goal.
    WorkingState ws0 = task.initial_state;
    if (task.has_axioms()) {
        task.evaluate_axioms(ws0);
    }
    if (task.is_goal(ws0)) {
        res.status = SearchStatus::Solved;
        res.plan_cost = 0.0;
        return res;
    }

    if (probes.agenda && try_agenda(task, guard, res, probes.v23_goal_order,
                                    probes.v24_agenda_lifted, probes.v26_budget_inv,
                                    probes.v27_heur_deadends, probes.v28_agenda_wave,
                                    probes.v29_agenda_graph, probes.v30_agenda_tier)) return res;

    // Sound Forced-Prefix Re-Rooting (v23_axioms / v24_axioms):
    // Before preprocessing (h^2, FDR, landmarks, BFWS, search), follow any deterministic
    // forced prefix s_0 -> s_1 -> ... -> s_k where each non-goal s_i has a unique applicable
    // operator a_i. Every valid plan from s_0 must start with [a_0, ..., a_{k-1}].
    std::vector<int> forced_prefix_ops;
    double forced_prefix_cost = 0.0;
    Task rooted_task;
    const Task* search_task_ptr = &task;
    WorkingState search_ws0 = ws0;
    if ((probes.v23_axioms || probes.v24_axioms) &&
        (task.has_axioms() ||
         (probes.v23_axioms && task.operators.size() <= 25000ULL &&
          task.has_conditional_effects()))) {
        std::vector<WorkingState> seen_prefix_states;
        WorkingState cur_pws = ws0;
        WorkingState next_pws(task.num_facts);
        std::vector<int> fired_scratch;
        seen_prefix_states.push_back(cur_pws);
        for (int step = 0; step < 64; ++step) {
            guard.check_periodic(true);
            int only_op = -1;
            int app_cnt = 0;
            const std::size_t nops = task.operators.size();
            for (std::size_t oi = 0; oi < nops; ++oi) {
                if (task.is_applicable(task.operators[oi], cur_pws)) {
                    only_op = static_cast<int>(oi);
                    if (++app_cnt >= 2) break;
                }
            }
            if (app_cnt == 0) {
                res.status = SearchStatus::Unsolvable;
                return res;
            }
            if (app_cnt >= 2) break;
            task.apply(task.operators[static_cast<std::size_t>(only_op)], cur_pws, next_pws,
                       fired_scratch);
            if (task.has_axioms()) {
                task.evaluate_axioms(next_pws);
            }
            forced_prefix_ops.push_back(only_op);
            forced_prefix_cost += task.operators[static_cast<std::size_t>(only_op)].cost;
            if (task.is_goal(next_pws)) {
                res.status = SearchStatus::Solved;
                res.plan.reserve(forced_prefix_ops.size());
                for (int oi : forced_prefix_ops) {
                    res.plan.emplace_back(task.op_name(oi));
                }
                res.plan_cost = forced_prefix_cost;
                res.phase = "forced-prefix";
                return res;
            }
            bool cycle = false;
            for (const auto& prev : seen_prefix_states) {
                if (prev == next_pws) {
                    cycle = true;
                    break;
                }
            }
            if (cycle) {
                res.status = SearchStatus::Unsolvable;
                return res;
            }
            cur_pws = next_pws;
            seen_prefix_states.push_back(cur_pws);
        }
        if (!forced_prefix_ops.empty()) {
            rooted_task = task;
            rooted_task.initial_state = cur_pws;
            if (rooted_task.has_axioms()) {
                rooted_task.initial_state.clear_range(rooted_task.num_base_facts,
                                                      rooted_task.num_facts);
            }
            search_task_ptr = &rooted_task;
            search_ws0 = std::move(cur_pws);
            if (probes.trace) {
                std::cerr << "forced_prefix_reroot len=" << forced_prefix_ops.size()
                          << " cost=" << forced_prefix_cost << '\n';
            }
        }
    }

    res = run_gbfs_core(*search_task_ptr, search_ws0, guard, allow_restarts, retain_frontier,
                        probes, !forced_prefix_ops.empty());
    if (res.status == SearchStatus::Solved && !forced_prefix_ops.empty()) {
        std::vector<std::string> full_plan;
        full_plan.reserve(forced_prefix_ops.size() + res.plan.size());
        for (int oi : forced_prefix_ops) {
            full_plan.emplace_back(task.op_name(oi));
        }
        for (auto& s : res.plan) {
            full_plan.push_back(std::move(s));
        }
        res.plan = std::move(full_plan);
        res.plan_cost += forced_prefix_cost;
    }
    if (probes.v25_axioms_mem && res.status == SearchStatus::Solved && task.has_axioms()) {
        compact_derived_plan(task, res, guard, probes.trace);
    }
    return res;
}

bool SearchContext::run_lm_only_axiom_probe(SearchResult& res,
                                            double deadline_sec,
                                            double extend_deadline_sec,
                                            std::size_t max_bytes,
                                            int* out_best_lm) {
    if (!lm_graph.is_active()) return false;
    const int words_per_state = fdr.words_per_state();
    const int num_fdr_vars = fdr.num_vars();
    StateArena arena(words_per_state);
    PagedVector<SearchNodeMeta> metas;
    FlatStateHashSet visited(words_per_state, 4096);
    LmArena lm_arena;
    const std::size_t lm_words = lm_graph.num_words();
    lm_arena.init(lm_words);
    std::vector<std::uint64_t> scratch_lm(lm_words, 0ULL);

    FastAxiomEvaluator fast_axioms(active_task, probes.v20_dred_axioms);
    std::vector<std::uint64_t> cur_pk(static_cast<std::size_t>(words_per_state), 0ULL);
    std::vector<std::uint64_t> next_pk(static_cast<std::size_t>(words_per_state), 0ULL);
    fdr.pack(ws0, cur_pk.data());

    SearchNodeMeta root_meta;
    root_meta.parent_id = -1;
    root_meta.op_id = -1;
    root_meta.g_depth = 0;
    root_meta.flags = 1U;
    root_meta.lm_word_offset = lm_arena.allocate();
    root_meta.h_lm = lm_graph.evaluate_root_h(ws0, lm_arena.ptr(root_meta.lm_word_offset));

    auto [root_id, root_ins] = visited.insert_if_absent(cur_pk.data(), arena, root_meta, metas);
    (void)root_ins;
    ++res.generated;

    // 16-slot evaluated WorkingState ring cache for exact incremental DRed axiom maintenance.
    const bool use_dred =
        active_task.has_axioms() && fast_axioms.is_incremental_enabled() && num_fdr_vars > 0;
    constexpr int kWsCacheSlots = 16;
    std::array<std::int32_t, kWsCacheSlots> ws_cache_id;
    ws_cache_id.fill(-1);
    std::vector<WorkingState> ws_cache_ws;
    int ws_cache_next = 0;
    std::vector<int> dred_changed_base;
    std::vector<std::uint64_t> dred_var_stamp;
    std::uint64_t dred_stamp_id = 0;
    if (use_dred) {
        ws_cache_ws.reserve(kWsCacheSlots);
        for (int cs = 0; cs < kWsCacheSlots; ++cs) {
            ws_cache_ws.emplace_back(active_task.num_facts);
        }
        dred_changed_base.reserve(32);
        dred_var_stamp.assign(static_cast<std::size_t>(num_fdr_vars), 0ULL);
        ws_cache_id[0] = static_cast<std::int32_t>(root_id);
        std::memcpy(ws_cache_ws[0].words.data(),
                    ws0.words.data(),
                    ws0.words.size() * sizeof(std::uint64_t));
        ws_cache_next = 1;
    }

    auto find_ws_cache = [&](std::int32_t nid) noexcept -> int {
        if (!use_dred || nid < 0) return -1;
        for (int cs = 0; cs < kWsCacheSlots; ++cs) {
            if (ws_cache_id[static_cast<std::size_t>(cs)] == nid) return cs;
        }
        return -1;
    };

    auto store_ws_cache = [&](std::uint32_t nid, const WorkingState& ws,
                              std::int32_t protect_id = -1) noexcept {
        if (!use_dred) return;
        const std::int32_t id = static_cast<std::int32_t>(nid);
        for (int cs = 0; cs < kWsCacheSlots; ++cs) {
            if (ws_cache_id[static_cast<std::size_t>(cs)] == id) return;
        }
        int slot = ws_cache_next;
        if (protect_id >= 0 && ws_cache_id[static_cast<std::size_t>(slot)] == protect_id) {
            slot = (slot + 1) % kWsCacheSlots;
        }
        ws_cache_next = (slot + 1) % kWsCacheSlots;
        ws_cache_id[static_cast<std::size_t>(slot)] = id;
        std::memcpy(ws_cache_ws[static_cast<std::size_t>(slot)].words.data(),
                    ws.words.data(),
                    ws.words.size() * sizeof(std::uint64_t));
    };

    auto eval_axioms_from_parent = [&](const WorkingState& pws,
                                       const std::uint64_t* par_packed,
                                       const std::uint64_t* child_packed,
                                       const GroundOperator& op,
                                       const std::vector<int>* fired_ces,
                                       WorkingState& out_ws) {
        std::memcpy(out_ws.words.data(),
                    pws.words.data(),
                    pws.words.size() * sizeof(std::uint64_t));
        dred_changed_base.clear();
        ++dred_stamp_id;
        const int nb = active_task.num_base_facts;
        auto apply_chg_var = [&](int f) {
            if (f < 0 || f >= nb) return;
            const int v = fdr.fact_to_var(f);
            if (dred_var_stamp[static_cast<std::size_t>(v)] == dred_stamp_id) return;
            dred_var_stamp[static_cast<std::size_t>(v)] = dred_stamp_id;
            const int ov = fdr.read_var_packed(par_packed, v);
            const int nv = fdr.read_var_packed(child_packed, v);
            if (nv != ov) {
                const int fo = fdr.var_fact(v, ov);
                const int fn = fdr.var_fact(v, nv);
                if (fo >= 0) {
                    out_ws.clear(fo);
                    dred_changed_base.push_back(fo);
                }
                if (fn >= 0) {
                    out_ws.set(fn);
                    dred_changed_base.push_back(fn);
                }
            }
        };
        for (int f : op.add_effects) apply_chg_var(f);
        for (int f : op.del_effects) apply_chg_var(f);
        if (fired_ces) {
            for (int ci : *fired_ces) {
                const CondEffect& ce = op.cond_effects[static_cast<std::size_t>(ci)];
                for (int f : ce.adds) apply_chg_var(f);
                for (int f : ce.dels) apply_chg_var(f);
            }
        } else {
            for (const CondEffect& ce : op.cond_effects) {
                for (int f : ce.adds) apply_chg_var(f);
                for (int f : ce.dels) apply_chg_var(f);
            }
        }
        guard.check_periodic(true);
        fast_axioms.evaluate_incremental(pws, out_ws, dred_changed_base);
    };

    const std::size_t mem_lim =
        (guard.memory_limit_mb() > 0) ? (guard.memory_limit_mb() * 1024ULL * 1024ULL) : (4096ULL << 20);

    // Compact paged FIFO queue (32 KiB fixed-size pages) eliminating 2x vector realloc spikes
    // and immediately reclaiming consumed pages.
    struct PagedEdgeQueue {
        enum : std::size_t { kPageCap = 4096ULL }; // 4096 * 8B = 32 KiB
        std::deque<std::unique_ptr<SearchEdge[]>> pages;
        std::size_t head_idx = 0;
        std::size_t tail_idx = 0;
        std::size_t count = 0;

        bool empty() const noexcept { return count == 0ULL; }
        std::size_t size() const noexcept { return count; }
        void push_back(SearchEdge e) {
            if (pages.empty() || tail_idx == kPageCap) {
                pages.push_back(std::make_unique<SearchEdge[]>(kPageCap));
                tail_idx = 0;
            }
            pages.back()[tail_idx++] = e;
            ++count;
        }
        const SearchEdge& front() const noexcept { return pages.front()[head_idx]; }
        void pop_front() {
            ++head_idx;
            --count;
            if (head_idx == kPageCap) {
                pages.pop_front();
                head_idx = 0;
                if (count == 0ULL) {
                    tail_idx = 0;
                }
            } else if (count == 0ULL) {
                head_idx = 0;
                tail_idx = 0;
            }
        }
        void clear_and_free() {
            pages.clear();
            pages.shrink_to_fit();
            head_idx = 0;
            tail_idx = 0;
            count = 0;
        }
        std::size_t bytes_used() const noexcept {
            return pages.size() * (kPageCap * sizeof(SearchEdge));
        }
    };

    const int max_lm = std::max(1, lm_graph.num_landmarks()) + 16;
    std::vector<PagedEdgeQueue> pref_buckets(static_cast<std::size_t>(max_lm + 1));
    std::vector<PagedEdgeQueue> causal_buckets(static_cast<std::size_t>(max_lm + 1));
    std::vector<PagedEdgeQueue> reg_buckets(static_cast<std::size_t>(max_lm + 1));
    std::size_t queued_edges = 0;
    int min_b = max_lm + 1;
    int shed_above_b = max_lm;
    bool shed_buckets = false;

    auto push_edge = [&](int b, SearchEdge e, int tier) {
        if (b < 0) b = 0;
        if (b > max_lm) b = max_lm;
        if (b > shed_above_b) {
            shed_buckets = true;
            return;
        }
        if (tier == 0) {
            pref_buckets[static_cast<std::size_t>(b)].push_back(e);
        } else if (tier == 1) {
            causal_buckets[static_cast<std::size_t>(b)].push_back(e);
        } else {
            reg_buckets[static_cast<std::size_t>(b)].push_back(e);
        }
        ++queued_edges;
        if (b < min_b) min_b = b;
    };

    // Active-Axiom Causal-Interference Precomputation (v25_axioms_mem):
    // Identifies base facts actively supporting violated (or newly triggered) negative derived
    // goals/preconditions so delete ops cutting that derivation are promoted ahead of blind FIFO.
    const int nb_ax = std::max(0, active_task.num_base_facts);
    const int nf_ax = std::max(nb_ax, active_task.num_facts);
    const int nd_ax = nf_ax - nb_ax;
    std::vector<const Axiom*> flat_axioms;
    std::vector<int> d2ax_off;
    std::vector<int> d2ax_dat;
    std::vector<int> neg_derived_targets;
    std::vector<int> pos_derived_goals;
    std::vector<std::uint64_t> base_pos_goal_mask;
    std::vector<std::uint8_t> base_has_del_op;
    bool use_causal_trace = false;

    if (probes.v25_axioms_mem && active_task.has_axioms() && nd_ax > 0 && nb_ax > 0) {
        auto collect_top_cond_goals = [&](int node_idx, bool neg_ctx, auto& self) -> void {
            if (node_idx < 0 || static_cast<std::size_t>(node_idx) >= active_task.cond_nodes.size()) {
                return;
            }
            const CondNode& cn = active_task.cond_nodes[static_cast<std::size_t>(node_idx)];
            if (cn.kind == CondNode::Kind::And && !neg_ctx) {
                for (int ch : cn.children) self(ch, false, self);
            } else if (cn.kind == CondNode::Kind::Not && !neg_ctx && cn.children.size() == 1ULL) {
                self(cn.children[0], true, self);
            } else if (cn.kind == CondNode::Kind::Atom) {
                if (cn.fact_id >= nb_ax && cn.fact_id < nf_ax) {
                    if (neg_ctx) {
                        neg_derived_targets.push_back(cn.fact_id);
                    } else {
                        pos_derived_goals.push_back(cn.fact_id);
                    }
                }
            }
        };
        for (int f : active_task.goal_neg) {
            if (f >= nb_ax && f < nf_ax) neg_derived_targets.push_back(f);
        }
        for (int f : active_task.goal_pos) {
            if (f >= nb_ax && f < nf_ax) pos_derived_goals.push_back(f);
        }
        if (active_task.goal_extra_cond >= 0) {
            collect_top_cond_goals(active_task.goal_extra_cond, false, collect_top_cond_goals);
        }
        std::sort(neg_derived_targets.begin(), neg_derived_targets.end());
        neg_derived_targets.erase(
            std::unique(neg_derived_targets.begin(), neg_derived_targets.end()),
            neg_derived_targets.end());
        std::sort(pos_derived_goals.begin(), pos_derived_goals.end());
        pos_derived_goals.erase(
            std::unique(pos_derived_goals.begin(), pos_derived_goals.end()),
            pos_derived_goals.end());

        // Fallback when no negative derived goals exist: collect frequently occurring negative
        // derived preconditions on operators.
        if (neg_derived_targets.empty()) {
            std::vector<int> neg_pre_cnt(static_cast<std::size_t>(nd_ax), 0);
            for (const auto& op : active_task.operators) {
                for (int f : op.neg_pre) {
                    if (f >= nb_ax && f < nf_ax) {
                        ++neg_pre_cnt[static_cast<std::size_t>(f - nb_ax)];
                    }
                }
            }
            std::vector<std::pair<int, int>> ranked_neg;
            for (int di = 0; di < nd_ax; ++di) {
                if (neg_pre_cnt[static_cast<std::size_t>(di)] > 0) {
                    ranked_neg.emplace_back(-neg_pre_cnt[static_cast<std::size_t>(di)], nb_ax + di);
                }
            }
            std::sort(ranked_neg.begin(), ranked_neg.end());
            const std::size_t keep = std::min<std::size_t>(ranked_neg.size(), 512ULL);
            neg_derived_targets.reserve(keep);
            for (std::size_t i = 0; i < keep; ++i) {
                neg_derived_targets.push_back(ranked_neg[i].second);
            }
        }

        if (!neg_derived_targets.empty()) {
            std::size_t total_ax = 0;
            for (const auto& st : active_task.strata_axioms) total_ax += st.size();
            flat_axioms.reserve(total_ax);
            d2ax_off.assign(static_cast<std::size_t>(nd_ax) + 1ULL, 0);
            for (const auto& st : active_task.strata_axioms) {
                for (const auto& ax : st) {
                    const int hd = ax.head_fact_id;
                    if (hd >= nb_ax && hd < nf_ax) {
                        flat_axioms.push_back(&ax);
                        ++d2ax_off[static_cast<std::size_t>(hd - nb_ax) + 1ULL];
                    }
                }
            }
            for (int di = 0; di < nd_ax; ++di) {
                d2ax_off[static_cast<std::size_t>(di) + 1ULL] +=
                    d2ax_off[static_cast<std::size_t>(di)];
            }
            d2ax_dat.assign(flat_axioms.size(), 0);
            std::vector<int> write_off = d2ax_off;
            for (std::size_t ai = 0; ai < flat_axioms.size(); ++ai) {
                const int di = flat_axioms[ai]->head_fact_id - nb_ax;
                d2ax_dat[static_cast<std::size_t>(write_off[static_cast<std::size_t>(di)]++)] =
                    static_cast<int>(ai);
            }

            // Static backward cone from positive derived goals to base facts (bounded O(|axioms|)).
            base_has_del_op.assign(static_cast<std::size_t>(nb_ax), 0);
            for (const auto& op : active_task.operators) {
                for (int df : op.del_effects) {
                    if (df >= 0 && df < nb_ax) {
                        base_has_del_op[static_cast<std::size_t>(df)] = 1;
                    }
                }
            }
            base_pos_goal_mask.assign(static_cast<std::size_t>(nb_ax), 0ULL);
            if (!pos_derived_goals.empty()) {
                std::vector<std::uint64_t> derived_gmask(static_cast<std::size_t>(nd_ax), 0ULL);
                std::vector<std::uint8_t> in_cone_q(static_cast<std::size_t>(nd_ax), 0);
                std::vector<int> cone_q;
                cone_q.reserve(std::min<std::size_t>(static_cast<std::size_t>(nd_ax), 4096ULL));
                for (std::size_t gi = 0; gi < pos_derived_goals.size(); ++gi) {
                    const int di = pos_derived_goals[gi] - nb_ax;
                    const std::uint64_t bit = 1ULL << (gi & 63ULL);
                    if ((derived_gmask[static_cast<std::size_t>(di)] & bit) == 0ULL) {
                        derived_gmask[static_cast<std::size_t>(di)] |= bit;
                        if (!in_cone_q[static_cast<std::size_t>(di)]) {
                            in_cone_q[static_cast<std::size_t>(di)] = 1;
                            cone_q.push_back(di);
                        }
                    }
                }
                const std::size_t cone_pop_cap =
                    std::max<std::size_t>(flat_axioms.size() * 3ULL, 65536ULL);
                std::size_t cone_head = 0;
                while (cone_head < cone_q.size() && cone_head < cone_pop_cap) {
                    if ((cone_head & 4095ULL) == 0ULL) guard.check_periodic();
                    const int di = cone_q[cone_head++];
                    in_cone_q[static_cast<std::size_t>(di)] = 0;
                    const std::uint64_t m = derived_gmask[static_cast<std::size_t>(di)];
                    const int beg = d2ax_off[static_cast<std::size_t>(di)];
                    const int end = d2ax_off[static_cast<std::size_t>(di) + 1ULL];
                    for (int idx = beg; idx < end; ++idx) {
                        const Axiom* ax =
                            flat_axioms[static_cast<std::size_t>(d2ax_dat[static_cast<std::size_t>(idx)])];
                        for (int pf : ax->pos_cond) {
                            if (pf < 0 || pf >= nf_ax) continue;
                            if (pf < nb_ax) {
                                base_pos_goal_mask[static_cast<std::size_t>(pf)] |= m;
                            } else {
                                const int pdi = pf - nb_ax;
                                const std::uint64_t next_m =
                                    derived_gmask[static_cast<std::size_t>(pdi)] | m;
                                if (next_m != derived_gmask[static_cast<std::size_t>(pdi)]) {
                                    derived_gmask[static_cast<std::size_t>(pdi)] = next_m;
                                    if (!in_cone_q[static_cast<std::size_t>(pdi)]) {
                                        in_cone_q[static_cast<std::size_t>(pdi)] = 1;
                                        cone_q.push_back(pdi);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            use_causal_trace = !flat_axioms.empty();
        }
    }

    // Zero-allocation stamped scratch buffers for active-axiom causal-interference tracing.
    std::vector<int> culprit_stamp;
    std::vector<int> culprit_dist;
    int cur_culprit_stamp = 0;
    std::vector<int> bfs_vis_stamp;
    int cur_bfs_stamp = 0;
    std::vector<std::pair<int, int>> active_bfs_q;
    std::vector<int> probe_add_ops;
    std::vector<int> safe_cone_ops;
    std::vector<int> triggered_negs;
    std::vector<std::pair<int, int>> causal_ops_buf;
    std::vector<std::uint64_t> probe_pk;
    std::vector<int> probe_fired;
    WorkingState probe_ws;
    std::size_t consec_zero_culprits = 0;
    bool causal_throttled = false;
    std::size_t last_prog_exp = 0;
    bool plateau_probed = false;
    int plateau_culprits_found = 0;
    int cur_best_lm_ref = root_meta.h_lm;
    if (use_causal_trace) {
        culprit_stamp.assign(static_cast<std::size_t>(nb_ax), 0);
        culprit_dist.assign(static_cast<std::size_t>(nb_ax), 0);
        bfs_vis_stamp.assign(static_cast<std::size_t>(nd_ax), 0);
        active_bfs_q.reserve(256);
        probe_add_ops.reserve(16);
        safe_cone_ops.reserve(16);
        triggered_negs.reserve(32);
        causal_ops_buf.reserve(64);
        probe_pk.assign(static_cast<std::size_t>(words_per_state), 0ULL);
        probe_fired.reserve(16);
        probe_ws = WorkingState(active_task.num_facts);
    }

    // Conflict-Free Stratified-Axiom Proof-and-Cut Relaxation + Concrete Lookahead (v25_axioms_mem):
    // Builds compact fact->axiom reverse CSR once (bounded <= 4M edges) so plateaus on large
    // stratified-axiom domains with negative derived constraints compute minimal-missing-base
    // Horn-clause proofs, iteratively cut external base culprits activating forbidden derived facts,
    // re-route around unavoidable conflicts, and execute verified concrete multi-step lookahead.
    bool use_proof_and_cut = false;
    std::vector<std::uint8_t> base_has_add_op;
    std::vector<int> fact_to_ax_off;
    std::vector<int> fact_to_ax_dat;
    std::vector<int> pnc_dist;
    std::vector<int> pnc_dist_stamp;
    std::vector<int> pnc_sup_ax;
    std::vector<int> pnc_ax_stamp;
    std::vector<int> pnc_ax_rem;
    std::vector<int> pnc_ax_sum;
    std::vector<int> pnc_target_stamp;
    std::vector<int> pnc_failed_target_stamp;
    std::vector<int> pnc_proof_vis_stamp;
    std::vector<int> pnc_blocked_stamp;
    std::vector<int> pnc_keep_stamp;
    std::vector<int> pnc_sadd_stamp;
    std::vector<int> pnc_sdel_stamp;
    std::vector<int> pnc_cadd_stamp;
    std::vector<int> pnc_cadd_dist;
    std::vector<int> pnc_cand_add_op;
    std::vector<int> pnc_cand_del_op;
    std::vector<int> pnc_cand_add_cost;
    std::vector<int> pnc_cand_del_cost;
    int pnc_dijk_stamp = 0;
    int pnc_target_cur = 0;
    int pnc_failed_target_cur = 0;
    int pnc_proof_vis_cur = 0;
    int pnc_blocked_cur = 0;
    int pnc_keep_cur = 0;
    int pnc_sadd_cur = 0;
    int pnc_sdel_cur = 0;
    int pnc_cadd_cur = 0;
    std::vector<int> pnc_unsat_targets;
    std::vector<int> pnc_s_add;
    std::vector<int> pnc_s_del;
    std::vector<int> pnc_s_keep;
    std::vector<int> pnc_cur_culprits;
    std::vector<int> pnc_conflict_adds;
    std::vector<int> pnc_back_q;
    std::vector<int> pnc_spec_changed;
    std::vector<int> pnc_la_cands;
    std::vector<int> pnc_la_fired;
    std::vector<std::uint32_t> pnc_la_trace_ids;
    WorkingState pnc_spec_ws;
    WorkingState pnc_la_ws;
    WorkingState pnc_la_next_ws;
    std::vector<std::uint64_t> pnc_la_pk;
    std::vector<std::uint64_t> pnc_la_next_pk;
    std::array<std::vector<int>, 64> pnc_dijk_buckets;
    std::size_t cut_backoff = 64ULL;
    std::size_t cut_next_try_exp = 64ULL;

    if (probes.v25_axioms_mem && use_causal_trace && !pos_derived_goals.empty() &&
        flat_axioms.size() <= 1000000ULL && active_task.operators.size() <= 50000ULL) {
        std::size_t total_pos_conds = 0;
        for (const Axiom* ax : flat_axioms) {
            total_pos_conds += ax->pos_cond.size();
        }
        if (total_pos_conds > 0ULL && total_pos_conds <= 4000000ULL) {
            base_has_add_op.assign(static_cast<std::size_t>(nb_ax), 0);
            for (const auto& op : active_task.operators) {
                for (int af : op.add_effects) {
                    if (af >= 0 && af < nb_ax) {
                        base_has_add_op[static_cast<std::size_t>(af)] = 1;
                    }
                }
            }
            fact_to_ax_off.assign(static_cast<std::size_t>(nf_ax) + 1ULL, 0);
            for (const Axiom* ax : flat_axioms) {
                for (int pf : ax->pos_cond) {
                    if (pf >= 0 && pf < nf_ax) {
                        ++fact_to_ax_off[static_cast<std::size_t>(pf) + 1ULL];
                    }
                }
            }
            for (int f = 0; f < nf_ax; ++f) {
                fact_to_ax_off[static_cast<std::size_t>(f) + 1ULL] +=
                    fact_to_ax_off[static_cast<std::size_t>(f)];
            }
            fact_to_ax_dat.assign(static_cast<std::size_t>(fact_to_ax_off.back()), 0);
            std::vector<int> f2a_w = fact_to_ax_off;
            for (std::size_t ai = 0; ai < flat_axioms.size(); ++ai) {
                for (int pf : flat_axioms[ai]->pos_cond) {
                    if (pf >= 0 && pf < nf_ax) {
                        fact_to_ax_dat[static_cast<std::size_t>(
                            f2a_w[static_cast<std::size_t>(pf)]++)] = static_cast<int>(ai);
                    }
                }
            }
            pnc_dist.assign(static_cast<std::size_t>(nf_ax), 0);
            pnc_dist_stamp.assign(static_cast<std::size_t>(nf_ax), 0);
            pnc_sup_ax.assign(static_cast<std::size_t>(nf_ax), -1);
            pnc_ax_stamp.assign(flat_axioms.size(), 0);
            pnc_ax_rem.assign(flat_axioms.size(), 0);
            pnc_ax_sum.assign(flat_axioms.size(), 0);
            pnc_target_stamp.assign(static_cast<std::size_t>(nd_ax), 0);
            pnc_failed_target_stamp.assign(static_cast<std::size_t>(nd_ax), 0);
            pnc_proof_vis_stamp.assign(static_cast<std::size_t>(nf_ax), 0);
            pnc_blocked_stamp.assign(static_cast<std::size_t>(nb_ax), 0);
            pnc_keep_stamp.assign(static_cast<std::size_t>(nb_ax), 0);
            pnc_sadd_stamp.assign(static_cast<std::size_t>(nb_ax), 0);
            pnc_sdel_stamp.assign(static_cast<std::size_t>(nb_ax), 0);
            pnc_cadd_stamp.assign(static_cast<std::size_t>(nb_ax), 0);
            pnc_cadd_dist.assign(static_cast<std::size_t>(nb_ax), 0);
            pnc_cand_add_op.assign(static_cast<std::size_t>(nb_ax), -1);
            pnc_cand_del_op.assign(static_cast<std::size_t>(nb_ax), -1);
            pnc_cand_add_cost.assign(static_cast<std::size_t>(nb_ax), 0);
            pnc_cand_del_cost.assign(static_cast<std::size_t>(nb_ax), 0);
            pnc_unsat_targets.reserve(pos_derived_goals.size());
            pnc_s_add.reserve(32);
            pnc_s_del.reserve(32);
            pnc_s_keep.reserve(64);
            pnc_cur_culprits.reserve(64);
            pnc_conflict_adds.reserve(32);
            pnc_back_q.reserve(256);
            pnc_spec_changed.reserve(64);
            pnc_la_cands.reserve(256);
            pnc_la_fired.reserve(16);
            pnc_la_trace_ids.reserve(64);
            pnc_spec_ws = WorkingState(active_task.num_facts);
            pnc_la_ws = WorkingState(active_task.num_facts);
            pnc_la_next_ws = WorkingState(active_task.num_facts);
            pnc_la_pk.assign(static_cast<std::size_t>(words_per_state), 0ULL);
            pnc_la_next_pk.assign(static_cast<std::size_t>(words_per_state), 0ULL);
            use_proof_and_cut = true;
        }
    }

    std::vector<int> cands;
    cands.reserve(256);
    std::vector<int> pref_ops;
    pref_ops.reserve(64);
    std::vector<std::uint64_t> op_pref_stamp(active_task.operators.size(), 0ULL);
    std::uint64_t pref_stamp_id = 0;
    std::vector<int> scratch_fired;
    scratch_fired.reserve(16);
    WorkingState par_ws(active_task.num_facts);
    WorkingState cur_ws(active_task.num_facts);
    WorkingState next_ws(active_task.num_facts);
    std::size_t local_exp = 1;

    auto enqueue_children = [&](std::uint32_t parent_node_id,
                                const WorkingState& parent_ws,
                                const std::uint64_t* parent_pk,
                                int parent_h_lm) {
        std::sort(cands.begin(), cands.end());
        lm_graph.collect_preferred_ops(parent_ws, &cands, pref_ops);
        ++pref_stamp_id;
        for (int pop_id : pref_ops) {
            if (pop_id >= 0 && static_cast<std::size_t>(pop_id) < op_pref_stamp.size()) {
                op_pref_stamp[static_cast<std::size_t>(pop_id)] = pref_stamp_id;
            }
        }

        int culprits_found = 0;
        auto trace_active_axioms_into = [&](const WorkingState& eval_ws,
                                            const WorkingState& base_ws,
                                            const std::vector<int>* exclude_adds) -> int {
            int added = 0;
            ++cur_bfs_stamp;
            active_bfs_q.clear();
            for (int dn : triggered_negs) {
                const int di = dn - nb_ax;
                if (di >= 0 && di < nd_ax &&
                    bfs_vis_stamp[static_cast<std::size_t>(di)] != cur_bfs_stamp &&
                    active_bfs_q.size() < 256ULL) {
                    bfs_vis_stamp[static_cast<std::size_t>(di)] = cur_bfs_stamp;
                    active_bfs_q.emplace_back(dn, 0);
                }
            }
            for (std::size_t qh = 0; qh < active_bfs_q.size(); ++qh) {
                const int d = active_bfs_q[qh].first;
                const int dist = active_bfs_q[qh].second;
                const int di = d - nb_ax;
                const int beg = d2ax_off[static_cast<std::size_t>(di)];
                const int end = d2ax_off[static_cast<std::size_t>(di) + 1ULL];
                for (int idx = beg; idx < end; ++idx) {
                    const Axiom* ax =
                        flat_axioms[static_cast<std::size_t>(d2ax_dat[static_cast<std::size_t>(idx)])];
                    bool ax_active = true;
                    for (int pf : ax->pos_cond) {
                        if (!eval_ws.test(pf)) {
                            ax_active = false;
                            break;
                        }
                    }
                    if (!ax_active) continue;
                    for (int nf : ax->neg_cond) {
                        if (eval_ws.test(nf)) {
                            ax_active = false;
                            break;
                        }
                    }
                    if (!ax_active) continue;
                    if (ax->extra_cond >= 0 &&
                        !active_task.eval_cond_node(ax->extra_cond, eval_ws)) {
                        continue;
                    }
                    for (int pf : ax->pos_cond) {
                        if (pf >= 0 && pf < nb_ax) {
                            const std::size_t upf = static_cast<std::size_t>(pf);
                            if (!base_has_del_op[upf] || !base_ws.test(pf)) continue;
                            if (exclude_adds &&
                                std::find(exclude_adds->begin(), exclude_adds->end(), pf) !=
                                    exclude_adds->end()) {
                                continue;
                            }
                            if (culprit_stamp[upf] != cur_culprit_stamp) {
                                culprit_stamp[upf] = cur_culprit_stamp;
                                culprit_dist[upf] = dist + 1;
                                ++added;
                            } else if (dist + 1 < culprit_dist[upf]) {
                                culprit_dist[upf] = dist + 1;
                            }
                        } else if (pf >= nb_ax && pf < nf_ax) {
                            const int pdi = pf - nb_ax;
                            if (bfs_vis_stamp[static_cast<std::size_t>(pdi)] != cur_bfs_stamp &&
                                active_bfs_q.size() < 256ULL) {
                                bfs_vis_stamp[static_cast<std::size_t>(pdi)] = cur_bfs_stamp;
                                active_bfs_q.emplace_back(pf, dist + 1);
                            }
                        }
                    }
                }
            }
            return added;
        };

        // Zero-overhead plateau-cached causal interference:
        // Only activate on deep genuine plateaus (>= 100k expansions without best_lm progress)
        // so normal high-throughput progress runs at full native 100k+ exp/s speed.
        const bool run_speculative_probe =
            use_causal_trace && cands.size() >= 2ULL && !causal_throttled &&
            parent_h_lm <= cur_best_lm_ref && !plateau_probed && plateau_culprits_found == 0 &&
            (local_exp >= last_prog_exp + 100000ULL);
        if (run_speculative_probe) {
            plateau_probed = true;
            safe_cone_ops.clear();
            triggered_negs.clear();
            for (int dn : neg_derived_targets) {
                if (parent_ws.test(dn)) triggered_negs.push_back(dn);
            }
            if (!triggered_negs.empty()) {
                ++cur_culprit_stamp;
                plateau_culprits_found = trace_active_axioms_into(parent_ws, parent_ws, nullptr);
            } else {
                std::uint64_t unsat_pos_mask = 0ULL;
                for (std::size_t gi = 0; gi < pos_derived_goals.size(); ++gi) {
                    if (!parent_ws.test(pos_derived_goals[gi])) {
                        unsat_pos_mask |= (1ULL << (gi & 63ULL));
                    }
                }
                probe_add_ops.clear();
                auto adds_new_base = [&](const GroundOperator& op_ref, bool require_cone) -> bool {
                    if (op_ref.add_effects.empty() && op_ref.cond_effects.empty()) return false;
                    for (int af : op_ref.add_effects) {
                        if (af >= 0 && af < nb_ax && !parent_ws.test(af)) {
                            if (!require_cone ||
                                (base_pos_goal_mask[static_cast<std::size_t>(af)] & unsat_pos_mask) !=
                                    0ULL) {
                                return true;
                            }
                        }
                    }
                    if (!require_cone && !op_ref.cond_effects.empty()) return true;
                    return false;
                };
                constexpr std::size_t kMaxProbeAddOps = 8ULL;
                if (unsat_pos_mask != 0ULL) {
                    for (int cand_op : cands) {
                        if (op_pref_stamp[static_cast<std::size_t>(cand_op)] != pref_stamp_id) {
                            continue;
                        }
                        const auto& op_ref =
                            active_task.operators[static_cast<std::size_t>(cand_op)];
                        if (adds_new_base(op_ref, true)) {
                            probe_add_ops.push_back(cand_op);
                            if (probe_add_ops.size() >= kMaxProbeAddOps) break;
                        }
                    }
                }
                if (probe_add_ops.size() < kMaxProbeAddOps && unsat_pos_mask != 0ULL) {
                    for (int cand_op : cands) {
                        if (op_pref_stamp[static_cast<std::size_t>(cand_op)] == pref_stamp_id) {
                            continue;
                        }
                        const auto& op_ref =
                            active_task.operators[static_cast<std::size_t>(cand_op)];
                        if (adds_new_base(op_ref, true)) {
                            probe_add_ops.push_back(cand_op);
                            if (probe_add_ops.size() >= kMaxProbeAddOps) break;
                        }
                    }
                }
                const std::size_t cone_probe_count = probe_add_ops.size();
                if (probe_add_ops.size() < kMaxProbeAddOps) {
                    for (int cand_op : cands) {
                        if (std::find(probe_add_ops.begin(), probe_add_ops.end(), cand_op) !=
                            probe_add_ops.end()) {
                            continue;
                        }
                        const auto& op_ref =
                            active_task.operators[static_cast<std::size_t>(cand_op)];
                        if (adds_new_base(op_ref, false)) {
                            probe_add_ops.push_back(cand_op);
                            if (probe_add_ops.size() >= kMaxProbeAddOps) break;
                        }
                    }
                }
                bool bumped_culprit = false;
                for (std::size_t pi = 0; pi < probe_add_ops.size(); ++pi) {
                    const int op_plus_id = probe_add_ops[pi];
                    const GroundOperator& op_plus =
                        active_task.operators[static_cast<std::size_t>(op_plus_id)];
                    probe_fired.clear();
                    if (op_plus.cond_effects.empty()) {
                        fdr.apply_to_packed_strips(op_plus, parent_pk, probe_pk.data());
                    } else {
                        fdr.apply_to_packed(op_plus, parent_ws, parent_pk, probe_pk.data(),
                                            probe_fired);
                    }
                    if (use_dred) {
                        eval_axioms_from_parent(parent_ws, parent_pk, probe_pk.data(), op_plus,
                                                &probe_fired, probe_ws);
                    } else {
                        fdr.unpack(probe_pk.data(), probe_ws);
                        guard.check_periodic(true);
                        fast_axioms.evaluate(probe_ws);
                    }
                    triggered_negs.clear();
                    for (int dn : neg_derived_targets) {
                        if (probe_ws.test(dn)) triggered_negs.push_back(dn);
                    }
                    if (!triggered_negs.empty()) {
                        if (plateau_culprits_found < 24) {
                            if (!bumped_culprit) {
                                ++cur_culprit_stamp;
                                bumped_culprit = true;
                            }
                            plateau_culprits_found +=
                                trace_active_axioms_into(probe_ws, parent_ws, &op_plus.add_effects);
                        }
                        if (plateau_culprits_found >= 24 && pi + 1ULL >= cone_probe_count) break;
                    } else if (pi < cone_probe_count) {
                        safe_cone_ops.push_back(op_plus_id);
                    }
                }
            }
            if (plateau_culprits_found > 0) {
                consec_zero_culprits = 0;
            } else {
                ++consec_zero_culprits;
            }
        }
        culprits_found = plateau_culprits_found;

        auto is_safe_cone_op = [&](int op_id_arg) noexcept -> bool {
            for (int sid : safe_cone_ops) {
                if (sid == op_id_arg) return true;
            }
            return false;
        };

        if (culprits_found > 0) {
            std::uint64_t unsat_pos_mask = 0ULL;
            if (!base_pos_goal_mask.empty()) {
                for (std::size_t gi = 0; gi < pos_derived_goals.size(); ++gi) {
                    if (!parent_ws.test(pos_derived_goals[gi])) {
                        unsat_pos_mask |= (1ULL << (gi & 63ULL));
                    }
                }
            }
            causal_ops_buf.clear();
            for (int next_op : cands) {
                const bool is_pref =
                    (op_pref_stamp[static_cast<std::size_t>(next_op)] == pref_stamp_id) ||
                    is_safe_cone_op(next_op);
                if (is_pref) {
                    push_edge(parent_h_lm, SearchEdge{parent_node_id, next_op}, 0);
                    continue;
                }
                const GroundOperator& op_ref =
                    active_task.operators[static_cast<std::size_t>(next_op)];
                int best_cdist = std::numeric_limits<int>::max();
                for (int df : op_ref.del_effects) {
                    if (df >= 0 && df < nb_ax &&
                        culprit_stamp[static_cast<std::size_t>(df)] == cur_culprit_stamp) {
                        const int cd = culprit_dist[static_cast<std::size_t>(df)];
                        if (cd < best_cdist) best_cdist = cd;
                    }
                }
                if (best_cdist == std::numeric_limits<int>::max() && unsat_pos_mask != 0ULL) {
                    for (int af : op_ref.add_effects) {
                        if (af >= 0 && af < nb_ax && !parent_ws.test(af) &&
                            (base_pos_goal_mask[static_cast<std::size_t>(af)] & unsat_pos_mask) !=
                                0ULL) {
                            best_cdist = 1;
                            break;
                        }
                    }
                }
                if (best_cdist < std::numeric_limits<int>::max()) {
                    causal_ops_buf.emplace_back(best_cdist, next_op);
                } else {
                    push_edge(parent_h_lm, SearchEdge{parent_node_id, next_op}, 2);
                }
            }
            if (!causal_ops_buf.empty()) {
                std::sort(causal_ops_buf.begin(), causal_ops_buf.end());
                for (const auto& [cdist, cop] : causal_ops_buf) {
                    (void)cdist;
                    push_edge(parent_h_lm, SearchEdge{parent_node_id, cop}, 1);
                }
            }
        } else {
            for (int next_op : cands) {
                const bool is_pref =
                    (op_pref_stamp[static_cast<std::size_t>(next_op)] == pref_stamp_id) ||
                    is_safe_cone_op(next_op);
                push_edge(parent_h_lm, SearchEdge{parent_node_id, next_op}, is_pref ? 0 : 2);
            }
        }
    };

    sg.generate_applicable(cur_pk.data(), ws0, cands);
    if (cands.empty()) {
        res.status = SearchStatus::Unsolvable;
        return true;
    }
    enqueue_children(root_id, ws0, cur_pk.data(), root_meta.h_lm);

    int best_lm = root_meta.h_lm;
    int best_goals = count_unsat_goals(active_task, ws0);
    double last_prog_sec = guard.elapsed_sec();
    const double start_sec = last_prog_sec;
    std::size_t pops = 0;
    std::int32_t prev_miss_parent_id = -1;
    bool causal_turn = true;

    while (queued_edges > 0) {
        guard.check_periodic(true);
        if ((++pops & 255ULL) == 0ULL) {
            const double now = guard.elapsed_sec();
            const bool winning_vs_paused =
                (paused.goals > 0 && best_goals < paused.goals) ||
                (paused.landmarks > 0 && best_lm < paused.landmarks);
            const double stall_lim = winning_vs_paused ? 15.0 : 5.0;
            const double eff_dl =
                (extend_deadline_sec > deadline_sec && (now - last_prog_sec) <= stall_lim)
                    ? extend_deadline_sec
                    : deadline_sec;
            if (now >= eff_dl) break;
            auto calc_total_b = [&]() noexcept {
                std::size_t q_bytes = queued_edges * sizeof(SearchEdge);
                if (probes.v25_axioms_mem) {
                    q_bytes = 0;
                    for (int b = 0; b <= max_lm; ++b) {
                        const std::size_t ub = static_cast<std::size_t>(b);
                        q_bytes += pref_buckets[ub].bytes_used() +
                                   causal_buckets[ub].bytes_used() +
                                   reg_buckets[ub].bytes_used();
                    }
                }
                return arena.bytes_used() + visited.bytes_used() + metas.bytes_used() +
                       lm_arena.bytes_used() + q_bytes;
            };
            const auto sample_os_mem_lm = [&]() noexcept -> std::size_t {
                return (guard.memory_limit_mb() > 0)
                           ? std::max(guard.current_rss_bytes(), guard.current_vsize_bytes())
                           : guard.current_rss_bytes();
            };
            const bool over_tracked = (calc_total_b() >= max_bytes);
            const bool over_rss =
                probes.v25_axioms_mem &&
                (sample_os_mem_lm() >= (mem_lim * 76ULL) / 100ULL);
            if (over_tracked || over_rss) {
                const int keep_b = std::min(max_lm, std::max(min_b, best_lm) + 2);
                for (int b = max_lm; b > keep_b; --b) {
                    auto& rb = reg_buckets[static_cast<std::size_t>(b)];
                    if (!rb.empty()) {
                        queued_edges -= rb.size();
                        shed_buckets = true;
                    }
                    rb.clear_and_free();
                    auto& cb = causal_buckets[static_cast<std::size_t>(b)];
                    if (!cb.empty()) {
                        queued_edges -= cb.size();
                        shed_buckets = true;
                    }
                    cb.clear_and_free();
                    auto& pb = pref_buckets[static_cast<std::size_t>(b)];
                    if (!pb.empty()) {
                        queued_edges -= pb.size();
                        shed_buckets = true;
                    }
                    pb.clear_and_free();
                }
                if (keep_b < shed_above_b) shed_above_b = keep_b;
#if defined(__GLIBC__)
                if (probes.v25_axioms_mem) {
                    malloc_trim(0);
                }
#endif
                if (calc_total_b() >= max_bytes) break;
                if (probes.v25_axioms_mem &&
                    sample_os_mem_lm() >= (mem_lim * 79ULL) / 100ULL) {
                    break;
                }
            }
        }

        while (min_b <= max_lm &&
               pref_buckets[static_cast<std::size_t>(min_b)].empty() &&
               causal_buckets[static_cast<std::size_t>(min_b)].empty() &&
               reg_buckets[static_cast<std::size_t>(min_b)].empty()) {
            pref_buckets[static_cast<std::size_t>(min_b)].clear_and_free();
            causal_buckets[static_cast<std::size_t>(min_b)].clear_and_free();
            reg_buckets[static_cast<std::size_t>(min_b)].clear_and_free();
            ++min_b;
        }
        if (min_b > max_lm) break;

        SearchEdge e;
        auto& pb = pref_buckets[static_cast<std::size_t>(min_b)];
        auto& cb = causal_buckets[static_cast<std::size_t>(min_b)];
        auto& rb = reg_buckets[static_cast<std::size_t>(min_b)];
        if (!pb.empty()) {
            e = pb.front();
            pb.pop_front();
        } else if (!cb.empty() && !rb.empty()) {
            if (causal_turn) {
                e = cb.front();
                cb.pop_front();
            } else {
                e = rb.front();
                rb.pop_front();
            }
            causal_turn = !causal_turn;
        } else if (!cb.empty()) {
            e = cb.front();
            cb.pop_front();
        } else {
            e = rb.front();
            rb.pop_front();
        }
        --queued_edges;

        const GroundOperator& op = active_task.operators[static_cast<std::size_t>(e.op_id)];
        const std::uint64_t* par_pk = arena.get(e.parent_id);
        const int par_slot = find_ws_cache(static_cast<std::int32_t>(e.parent_id));
        const WorkingState* par_ws_ptr =
            (par_slot >= 0) ? &ws_cache_ws[static_cast<std::size_t>(par_slot)] : nullptr;
        scratch_fired.clear();
        if (op.cond_effects.empty()) {
            fdr.apply_to_packed_strips(op, par_pk, next_pk.data());
        } else {
            if (par_ws_ptr) {
                fdr.apply_to_packed(op, *par_ws_ptr, par_pk, next_pk.data(), scratch_fired);
            } else {
                fdr.unpack(par_pk, par_ws);
                fast_axioms.evaluate(par_ws);
                if (use_dred) {
                    store_ws_cache(e.parent_id, par_ws);
                    par_ws_ptr = &par_ws;
                }
                fdr.apply_to_packed(op, par_ws, par_pk, next_pk.data(), scratch_fired);
            }
        }

        SearchNodeMeta cm;
        cm.parent_id = static_cast<std::int32_t>(e.parent_id);
        cm.op_id = e.op_id;
        cm.g_depth = metas[static_cast<std::size_t>(e.parent_id)].g_depth + 1U;
        cm.flags = 1U;

        auto [new_id, inserted] = visited.insert_if_absent(next_pk.data(), arena, cm, metas);
        if (!inserted) continue;
        ++res.generated;

        par_pk = arena.get(e.parent_id);
        if (use_dred && !par_ws_ptr &&
            static_cast<std::int32_t>(e.parent_id) == prev_miss_parent_id) {
            fdr.unpack(par_pk, par_ws);
            fast_axioms.evaluate(par_ws);
            store_ws_cache(e.parent_id, par_ws);
            par_ws_ptr = &par_ws;
        }
        if (use_dred && par_ws_ptr) {
            eval_axioms_from_parent(*par_ws_ptr, par_pk, next_pk.data(), op, &scratch_fired,
                                    cur_ws);
        } else {
            if (use_dred) prev_miss_parent_id = static_cast<std::int32_t>(e.parent_id);
            fdr.unpack(next_pk.data(), cur_ws);
            fast_axioms.evaluate(cur_ws);
        }
        if (active_task.is_goal(cur_ws)) {
            res.status = SearchStatus::Solved;
            res.phase = "lm-only";
            res.plan = reconstruct_plan(active_task, metas, new_id, res.plan_cost);
            if (out_best_lm) *out_best_lm = 0;
            return true;
        }

        std::uint32_t cur_id = new_id;
        std::uint32_t cur_par_lm_off =
            metas[static_cast<std::size_t>(e.parent_id)].lm_word_offset;
        cur_pk.swap(next_pk);

        sg.generate_applicable(cur_pk.data(), cur_ws, cands);
        if (cands.empty()) continue;

        if (probes.v24_chains_rpg && cands.size() == 1ULL) {
            bool chain_pruned = false;
            for (int chain_step = 0; chain_step < 64 && cands.size() == 1ULL; ++chain_step) {
                guard.check_periodic(true);
                const int only_op_id = cands[0];
                const GroundOperator& only_op =
                    active_task.operators[static_cast<std::size_t>(only_op_id)];
                scratch_fired.clear();
                if (only_op.cond_effects.empty()) {
                    fdr.apply_to_packed_strips(only_op, cur_pk.data(), next_pk.data());
                } else {
                    fdr.apply_to_packed(only_op, cur_ws, cur_pk.data(), next_pk.data(),
                                        scratch_fired);
                }
                if (visited.find(next_pk.data(), arena) != FlatStateHashSet::EMPTY) {
                    chain_pruned = true;
                    break;
                }
                const std::uint64_t* step_par_lm_ptr = lm_arena.ptr(cur_par_lm_off);
                const int ch_lm =
                    lm_graph.evaluate_h(cur_ws, step_par_lm_ptr, scratch_lm.data());
                std::uint32_t cur_lm_off = cur_par_lm_off;
                if (std::memcmp(scratch_lm.data(), step_par_lm_ptr,
                                lm_words * sizeof(std::uint64_t)) != 0) {
                    cur_lm_off = lm_arena.allocate();
                    std::memcpy(lm_arena.ptr(cur_lm_off), scratch_lm.data(),
                                lm_words * sizeof(std::uint64_t));
                }
                metas[static_cast<std::size_t>(cur_id)].lm_word_offset = cur_lm_off;
                metas[static_cast<std::size_t>(cur_id)].h_lm = ch_lm;

                SearchNodeMeta step_cm;
                step_cm.parent_id = static_cast<std::int32_t>(cur_id);
                step_cm.op_id = only_op_id;
                step_cm.g_depth = metas[static_cast<std::size_t>(cur_id)].g_depth + 1U;
                step_cm.flags = 1U;
                auto [next_id, ins] =
                    visited.insert_if_absent(next_pk.data(), arena, step_cm, metas);
                if (!ins) {
                    chain_pruned = true;
                    break;
                }
                ++res.generated;
                ++local_exp;
                ++res.expanded;
                if (use_dred) {
                    eval_axioms_from_parent(cur_ws, cur_pk.data(), next_pk.data(), only_op,
                                            &scratch_fired, next_ws);
                } else {
                    fdr.unpack(next_pk.data(), next_ws);
                    fast_axioms.evaluate(next_ws);
                }
                if (active_task.is_goal(next_ws)) {
                    res.status = SearchStatus::Solved;
                    res.phase = "lm-only";
                    res.plan = reconstruct_plan(active_task, metas, next_id, res.plan_cost);
                    if (out_best_lm) *out_best_lm = 0;
                    return true;
                }
                cur_ws.words.swap(next_ws.words);
                cur_pk.swap(next_pk);
                cur_id = next_id;
                cur_par_lm_off = cur_lm_off;
                sg.generate_applicable(cur_pk.data(), cur_ws, cands);
                if (cands.empty()) {
                    chain_pruned = true;
                    break;
                }
            }
            if (chain_pruned) continue;
        }

        if (use_dred) store_ws_cache(cur_id, cur_ws, static_cast<std::int32_t>(e.parent_id));

        const std::uint64_t* par_lm_ptr = lm_arena.ptr(cur_par_lm_off);
        const int h_lm = lm_graph.evaluate_h(cur_ws, par_lm_ptr, scratch_lm.data());
        if (std::memcmp(scratch_lm.data(), par_lm_ptr, lm_words * sizeof(std::uint64_t)) == 0) {
            metas[static_cast<std::size_t>(cur_id)].lm_word_offset = cur_par_lm_off;
        } else {
            const std::uint32_t cur_lm_off = lm_arena.allocate();
            std::memcpy(lm_arena.ptr(cur_lm_off), scratch_lm.data(),
                        lm_words * sizeof(std::uint64_t));
            metas[static_cast<std::size_t>(cur_id)].lm_word_offset = cur_lm_off;
        }
        metas[static_cast<std::size_t>(cur_id)].h_lm = h_lm;

        ++local_exp;
        ++res.expanded;
        if (h_lm < best_lm) {
            best_lm = h_lm;
            cur_best_lm_ref = h_lm;
            last_prog_sec = guard.elapsed_sec();
            last_prog_exp = local_exp;
            const int g = count_unsat_goals(active_task, cur_ws);
            if (g < best_goals) best_goals = g;
            if (probes.v25_axioms_mem) {
                consec_zero_culprits = 0;
                causal_throttled = false;
                plateau_probed = false;
                plateau_culprits_found = 0;
                safe_cone_ops.clear();
                cut_backoff = 64ULL;
                cut_next_try_exp = local_exp + cut_backoff;
            }
        } else if (probes.v25_axioms_mem) {
            const int g = count_unsat_goals(active_task, cur_ws);
            if (g < best_goals) {
                best_goals = g;
                last_prog_sec = guard.elapsed_sec();
                last_prog_exp = local_exp;
                consec_zero_culprits = 0;
                causal_throttled = false;
                plateau_probed = false;
                plateau_culprits_found = 0;
                safe_cone_ops.clear();
                cut_backoff = 64ULL;
                cut_next_try_exp = local_exp + cut_backoff;
            }
        }

        enqueue_children(cur_id, cur_ws, cur_pk.data(), h_lm);

        // Trigger Conflict-Free Stratified-Axiom Proof-and-Cut Relaxation + Concrete Lookahead
        // on plateaus at the best landmark frontier (zero overhead during fast progress).
        if (use_proof_and_cut && h_lm <= best_lm && local_exp >= cut_next_try_exp) {
            bool any_pnc_progress = false;
            std::uint32_t la_id = cur_id;
            std::memcpy(pnc_la_ws.words.data(), cur_ws.words.data(),
                        cur_ws.words.size() * sizeof(std::uint64_t));
            std::memcpy(pnc_la_pk.data(), cur_pk.data(),
                        static_cast<std::size_t>(words_per_state) * sizeof(std::uint64_t));
            const double pnc_dl =
                (extend_deadline_sec > deadline_sec) ? extend_deadline_sec : deadline_sec;

            for (int chain_goal = 0; chain_goal < 64; ++chain_goal) {
                guard.check_periodic(true);
                if (guard.elapsed_sec() >= pnc_dl) break;

                // Skip if a forbidden derived target is already active in la_ws.
                bool active_forb = false;
                for (int dn : neg_derived_targets) {
                    if (pnc_la_ws.test(dn)) {
                        active_forb = true;
                        break;
                    }
                }
                if (active_forb) break;

                pnc_unsat_targets.clear();
                std::uint64_t sat_pos_mask = 0ULL;
                for (std::size_t gi = 0; gi < pos_derived_goals.size(); ++gi) {
                    const int gf = pos_derived_goals[gi];
                    if (pnc_la_ws.test(gf)) {
                        sat_pos_mask |= (1ULL << (gi & 63ULL));
                    } else {
                        pnc_unsat_targets.push_back(gf);
                    }
                }
                if (pnc_unsat_targets.empty()) break;

                sg.generate_applicable(pnc_la_pk.data(), pnc_la_ws, pnc_la_cands);
                if (pnc_la_cands.empty()) break;

                // Index currently applicable single-fact add/del ops (preferring minimal side effects).
                std::fill(pnc_cand_add_op.begin(), pnc_cand_add_op.end(), -1);
                std::fill(pnc_cand_del_op.begin(), pnc_cand_del_op.end(), -1);
                for (int cid : pnc_la_cands) {
                    const GroundOperator& cop = active_task.operators[static_cast<std::size_t>(cid)];
                    if (!cop.cond_effects.empty()) continue;
                    const int side_cost = static_cast<int>(cop.add_effects.size() + cop.del_effects.size());
                    for (int af : cop.add_effects) {
                        if (af >= 0 && af < nb_ax && !pnc_la_ws.test(af)) {
                            const std::size_t uaf = static_cast<std::size_t>(af);
                            if (pnc_cand_add_op[uaf] < 0 || side_cost < pnc_cand_add_cost[uaf]) {
                                pnc_cand_add_op[uaf] = cid;
                                pnc_cand_add_cost[uaf] = side_cost;
                            }
                        }
                    }
                    for (int df : cop.del_effects) {
                        if (df >= 0 && df < nb_ax && pnc_la_ws.test(df)) {
                            const std::size_t udf = static_cast<std::size_t>(df);
                            if (pnc_cand_del_op[udf] < 0 || side_cost < pnc_cand_del_cost[udf]) {
                                pnc_cand_del_op[udf] = cid;
                                pnc_cand_del_cost[udf] = side_cost;
                            }
                        }
                    }
                }

                // Phase 1: Dial's-bucket Knuth Horn-clause Dijkstra for min-missing-base proof.
                auto run_horn_dijkstra = [&](int specific_target, int blocked_st,
                                             int skip_fail_st) -> int {
                    ++pnc_dijk_stamp;
                    const int dst = pnc_dijk_stamp;
                    ++pnc_target_cur;
                    const int tst = pnc_target_cur;
                    if (specific_target >= nb_ax && specific_target < nf_ax) {
                        pnc_target_stamp[static_cast<std::size_t>(specific_target - nb_ax)] = tst;
                    } else {
                        int n_avail = 0;
                        for (int tf : pnc_unsat_targets) {
                            const std::size_t udi = static_cast<std::size_t>(tf - nb_ax);
                            if (skip_fail_st > 0 && pnc_failed_target_stamp[udi] == skip_fail_st) {
                                continue;
                            }
                            pnc_target_stamp[udi] = tst;
                            ++n_avail;
                        }
                        if (n_avail == 0) return -1;
                    }
                    for (auto& bk : pnc_dijk_buckets) bk.clear();

                    auto init_axiom_if_needed = [&](int ai) noexcept -> bool {
                        const std::size_t uai = static_cast<std::size_t>(ai);
                        if (pnc_ax_stamp[uai] == dst) {
                            return pnc_ax_rem[uai] > 0;
                        }
                        pnc_ax_stamp[uai] = dst;
                        const Axiom* ax = flat_axioms[uai];
                        for (int nf : ax->neg_cond) {
                            if (pnc_la_ws.test(nf)) {
                                pnc_ax_rem[uai] = -1;
                                return false;
                            }
                        }
                        if (ax->extra_cond >= 0 &&
                            !active_task.eval_cond_node(ax->extra_cond, pnc_la_ws)) {
                            pnc_ax_rem[uai] = -1;
                            return false;
                        }
                        pnc_ax_rem[uai] = static_cast<int>(ax->pos_cond.size());
                        pnc_ax_sum[uai] = 0;
                        return pnc_ax_rem[uai] > 0;
                    };

                    // Zero-cost acyclic BFS from currently-TRUE base facts through currently-TRUE
                    // derived facts so every active derived fact gets an exact cycle-free sup_ax!
                    auto& bk0 = pnc_dijk_buckets[0];
                    for (int b = 0; b < nb_ax; ++b) {
                        if (pnc_la_ws.test(b)) {
                            const std::size_t ub = static_cast<std::size_t>(b);
                            pnc_dist_stamp[ub] = dst;
                            pnc_dist[ub] = 0;
                            pnc_sup_ax[ub] = -1;
                            bk0.push_back(b);
                        }
                    }
                    // Also seed any 0-pos-cond active axioms whose head is true in pnc_la_ws.
                    for (std::size_t bi = 0; bi < bk0.size(); ++bi) {
                        if ((bi & 4095ULL) == 0ULL) guard.check_periodic(true);
                        const int f = bk0[bi];
                        const std::size_t uf = static_cast<std::size_t>(f);
                        const int beg = fact_to_ax_off[uf];
                        const int end = fact_to_ax_off[uf + 1ULL];
                        for (int idx = beg; idx < end; ++idx) {
                            const int ai = fact_to_ax_dat[static_cast<std::size_t>(idx)];
                            if (!init_axiom_if_needed(ai)) continue;
                            const std::size_t uai = static_cast<std::size_t>(ai);
                            if (--pnc_ax_rem[uai] == 0) {
                                const int hd = flat_axioms[uai]->head_fact_id;
                                if (hd >= nb_ax && hd < nf_ax && pnc_la_ws.test(hd)) {
                                    const std::size_t uhd = static_cast<std::size_t>(hd);
                                    if (pnc_dist_stamp[uhd] != dst) {
                                        pnc_dist_stamp[uhd] = dst;
                                        pnc_dist[uhd] = 0;
                                        pnc_sup_ax[uhd] = ai;
                                        bk0.push_back(hd);
                                    }
                                }
                            }
                        }
                    }
                    // Catch any remaining true derived facts (e.g. from 0-pos-cond axioms) cleanly.
                    const std::size_t nwords = pnc_la_ws.words.size();
                    for (std::size_t w = 0; w < nwords; ++w) {
                        std::uint64_t wd = pnc_la_ws.words[w];
                        while (wd != 0ULL) {
                            const int f = static_cast<int>(w * 64ULL) + std::countr_zero(wd);
                            wd &= (wd - 1ULL);
                            if (f >= nf_ax) break;
                            const std::size_t uf = static_cast<std::size_t>(f);
                            if (pnc_dist_stamp[uf] == dst) continue;
                            pnc_dist_stamp[uf] = dst;
                            pnc_dist[uf] = 0;
                            pnc_sup_ax[uf] = -1;
                            const int beg = fact_to_ax_off[uf];
                            const int end = fact_to_ax_off[uf + 1ULL];
                            for (int idx = beg; idx < end; ++idx) {
                                const int ai = fact_to_ax_dat[static_cast<std::size_t>(idx)];
                                if (!init_axiom_if_needed(ai)) continue;
                                --pnc_ax_rem[static_cast<std::size_t>(ai)];
                            }
                        }
                    }

                    // Seed false addable base facts at cost 1 (immediately applicable) or 4.
                    for (int b = 0; b < nb_ax; ++b) {
                        const std::size_t ub = static_cast<std::size_t>(b);
                        if (pnc_la_ws.test(b) || !base_has_add_op[ub]) continue;
                        if (blocked_st > 0 && pnc_blocked_stamp[ub] == blocked_st) continue;
                        const int c = (pnc_cand_add_op[ub] >= 0) ? 1 : 4;
                        pnc_dist_stamp[ub] = dst;
                        pnc_dist[ub] = c;
                        pnc_sup_ax[ub] = -1;
                        pnc_dijk_buckets[static_cast<std::size_t>(c)].push_back(b);
                    }

                    constexpr std::size_t kMaxDijkPops = 131072ULL;
                    std::size_t dijk_pops = 0;
                    for (int d = 1; d < 64 && dijk_pops < kMaxDijkPops; ++d) {
                        auto& bk = pnc_dijk_buckets[static_cast<std::size_t>(d)];
                        for (std::size_t bi = 0; bi < bk.size() && dijk_pops < kMaxDijkPops; ++bi) {
                            if ((dijk_pops & 4095ULL) == 0ULL) guard.check_periodic(true);
                            const int f = bk[bi];
                            const std::size_t uf = static_cast<std::size_t>(f);
                            if (pnc_dist_stamp[uf] != dst || pnc_dist[uf] < d) continue;
                            ++dijk_pops;
                            if (f >= nb_ax &&
                                pnc_target_stamp[static_cast<std::size_t>(f - nb_ax)] == tst) {
                                return f;
                            }
                            const int beg = fact_to_ax_off[uf];
                            const int end = fact_to_ax_off[uf + 1ULL];
                            for (int idx = beg; idx < end; ++idx) {
                                const int ai = fact_to_ax_dat[static_cast<std::size_t>(idx)];
                                if (!init_axiom_if_needed(ai)) continue;
                                const std::size_t uai = static_cast<std::size_t>(ai);
                                pnc_ax_sum[uai] = std::min(1024, pnc_ax_sum[uai] + d);
                                if (--pnc_ax_rem[uai] == 0) {
                                    const int hd = flat_axioms[uai]->head_fact_id;
                                    const int nc = pnc_ax_sum[uai];
                                    if (nc >= 1 && nc < 64 && hd >= nb_ax && hd < nf_ax) {
                                        const std::size_t uhd = static_cast<std::size_t>(hd);
                                        if (pnc_dist_stamp[uhd] != dst || nc < pnc_dist[uhd]) {
                                            pnc_dist_stamp[uhd] = dst;
                                            pnc_dist[uhd] = nc;
                                            pnc_sup_ax[uhd] = ai;
                                            pnc_dijk_buckets[static_cast<std::size_t>(nc)].push_back(hd);
                                        }
                                    }
                                }
                            }
                        }
                    }
                    return -1;
                };

                // Phase 2: Multi-target speculative apply + active conflict-cut + smart re-proof.
                ++pnc_failed_target_cur;
                const int cur_fail_t_st = pnc_failed_target_cur;
                int chosen_t = -1;
                bool conflict_free = false;
                for (int target_try = 0; target_try < 8 && !conflict_free; ++target_try) {
                    ++pnc_blocked_cur;
                    const int cur_blk_st = pnc_blocked_cur;
                    chosen_t = -1;
                    std::vector<int> prev_conflict_cands;
                    std::size_t prev_blk_idx = 0;
                    int last_blk = -1;
                    for (int reproof = 0; reproof < 10 && !conflict_free; ++reproof) {
                        int found_t = run_horn_dijkstra((reproof == 0) ? -1 : chosen_t,
                                                        (reproof == 0) ? 0 : cur_blk_st,
                                                        cur_fail_t_st);
                        while (found_t < 0 && reproof > 0 && last_blk >= 0 &&
                               prev_blk_idx < prev_conflict_cands.size()) {
                            // Unblock bottleneck base fact that killed all proofs; try next candidate.
                            pnc_blocked_stamp[static_cast<std::size_t>(last_blk)] = 0;
                            last_blk = prev_conflict_cands[prev_blk_idx++];
                            pnc_blocked_stamp[static_cast<std::size_t>(last_blk)] = cur_blk_st;
                            found_t = run_horn_dijkstra(chosen_t, cur_blk_st, cur_fail_t_st);
                        }
                        if (found_t < 0) break;
                        if (reproof == 0) chosen_t = found_t;

                        // Extract minimal base proof sets S_add (false) and S_keep (currently true).
                        pnc_s_add.clear();
                        pnc_s_keep.clear();
                        pnc_back_q.clear();
                        ++pnc_proof_vis_cur;
                        ++pnc_keep_cur;
                        ++pnc_sadd_cur;
                        const int pvst = pnc_proof_vis_cur;
                        const int kst = pnc_keep_cur;
                        const int ast = pnc_sadd_cur;
                        pnc_proof_vis_stamp[static_cast<std::size_t>(chosen_t)] = pvst;
                        pnc_back_q.push_back(chosen_t);
                        for (std::size_t qh = 0; qh < pnc_back_q.size(); ++qh) {
                            const int f = pnc_back_q[qh];
                            if (f < nb_ax) {
                                const std::size_t uf = static_cast<std::size_t>(f);
                                if (pnc_la_ws.test(f)) {
                                    if (pnc_keep_stamp[uf] != kst) {
                                        pnc_keep_stamp[uf] = kst;
                                        pnc_s_keep.push_back(f);
                                    }
                                } else {
                                    if (pnc_sadd_stamp[uf] != ast) {
                                        pnc_sadd_stamp[uf] = ast;
                                        pnc_s_add.push_back(f);
                                    }
                                }
                                continue;
                            }
                            const int sup = pnc_sup_ax[static_cast<std::size_t>(f)];
                            if (sup < 0) continue;
                            for (int pf : flat_axioms[static_cast<std::size_t>(sup)]->pos_cond) {
                                if (pf >= 0 && pf < nf_ax &&
                                    pnc_proof_vis_stamp[static_cast<std::size_t>(pf)] != pvst) {
                                    pnc_proof_vis_stamp[static_cast<std::size_t>(pf)] = pvst;
                                    pnc_back_q.push_back(pf);
                                }
                            }
                        }
                        if (pnc_s_add.empty() || pnc_s_add.size() > 24ULL) break;

                        pnc_s_del.clear();
                        ++pnc_sdel_cur;
                        const int delst = pnc_sdel_cur;
                        for (int cut_it = 0; cut_it < 48; ++cut_it) {
                            guard.check_periodic(true);
                            std::memcpy(pnc_spec_ws.words.data(), pnc_la_ws.words.data(),
                                        pnc_la_ws.words.size() * sizeof(std::uint64_t));
                            pnc_spec_changed.clear();
                            for (int b : pnc_s_del) {
                                if (pnc_spec_ws.test(b)) {
                                    pnc_spec_ws.clear(b);
                                    pnc_spec_changed.push_back(b);
                                }
                            }
                            for (int b : pnc_s_add) {
                                if (!pnc_spec_ws.test(b)) {
                                    pnc_spec_ws.set(b);
                                    pnc_spec_changed.push_back(b);
                                }
                            }
                            if (use_dred) {
                                fast_axioms.evaluate_incremental(pnc_la_ws, pnc_spec_ws,
                                                                 pnc_spec_changed);
                            } else {
                                fast_axioms.evaluate(pnc_spec_ws);
                            }

                            if (!pnc_spec_ws.test(chosen_t)) {
                                // Last cut broke chosen_t (dynamic dependency): undo cut, protect it!
                                if (!pnc_s_del.empty()) {
                                    const int bad_cut = pnc_s_del.back();
                                    pnc_s_del.pop_back();
                                    pnc_sdel_stamp[static_cast<std::size_t>(bad_cut)] = 0;
                                    pnc_keep_stamp[static_cast<std::size_t>(bad_cut)] = kst;
                                    continue;
                                }
                                break;
                            }

                            triggered_negs.clear();
                            for (int dn : neg_derived_targets) {
                                if (pnc_spec_ws.test(dn)) triggered_negs.push_back(dn);
                            }
                            if (triggered_negs.empty()) {
                                conflict_free = true;
                                break;
                            }

                            // Backward active-axiom trace in pnc_spec_ws from triggered forbidden facts.
                            ++cur_culprit_stamp;
                            ++cur_bfs_stamp;
                            ++pnc_cadd_cur;
                            const int cadst = pnc_cadd_cur;
                            active_bfs_q.clear();
                            pnc_cur_culprits.clear();
                            pnc_conflict_adds.clear();
                            for (int dn : triggered_negs) {
                                const int di = dn - nb_ax;
                                if (di >= 0 && di < nd_ax &&
                                    bfs_vis_stamp[static_cast<std::size_t>(di)] != cur_bfs_stamp &&
                                    active_bfs_q.size() < 4096ULL) {
                                    bfs_vis_stamp[static_cast<std::size_t>(di)] = cur_bfs_stamp;
                                    active_bfs_q.emplace_back(dn, 0);
                                }
                            }
                            for (std::size_t qh = 0; qh < active_bfs_q.size(); ++qh) {
                                const int d = active_bfs_q[qh].first;
                                const int dist = active_bfs_q[qh].second;
                                const int di = d - nb_ax;
                                const int beg = d2ax_off[static_cast<std::size_t>(di)];
                                const int end = d2ax_off[static_cast<std::size_t>(di) + 1ULL];
                                for (int idx = beg; idx < end; ++idx) {
                                    const Axiom* ax = flat_axioms[static_cast<std::size_t>(
                                        d2ax_dat[static_cast<std::size_t>(idx)])];
                                    bool ax_ok = true;
                                    for (int pf : ax->pos_cond) {
                                        if (!pnc_spec_ws.test(pf)) {
                                            ax_ok = false;
                                            break;
                                        }
                                    }
                                    if (!ax_ok) continue;
                                    for (int nf : ax->neg_cond) {
                                        if (pnc_spec_ws.test(nf)) {
                                            ax_ok = false;
                                            break;
                                        }
                                    }
                                    if (!ax_ok) continue;
                                    if (ax->extra_cond >= 0 &&
                                        !active_task.eval_cond_node(ax->extra_cond, pnc_spec_ws)) {
                                        continue;
                                    }
                                    for (int pf : ax->pos_cond) {
                                        if (pf >= 0 && pf < nb_ax) {
                                            const std::size_t upf = static_cast<std::size_t>(pf);
                                            if (pnc_sadd_stamp[upf] == ast) {
                                                if (pnc_cadd_stamp[upf] != cadst) {
                                                    pnc_cadd_stamp[upf] = cadst;
                                                    pnc_cadd_dist[upf] = dist + 1;
                                                    pnc_conflict_adds.push_back(pf);
                                                } else if (dist + 1 < pnc_cadd_dist[upf]) {
                                                    pnc_cadd_dist[upf] = dist + 1;
                                                }
                                                continue;
                                            }
                                            if (!base_has_del_op[upf] || !pnc_la_ws.test(pf)) continue;
                                            if (pnc_sdel_stamp[upf] == delst) continue;
                                            if (culprit_stamp[upf] != cur_culprit_stamp) {
                                                culprit_stamp[upf] = cur_culprit_stamp;
                                                culprit_dist[upf] = dist + 1;
                                                pnc_cur_culprits.push_back(pf);
                                            } else if (dist + 1 < culprit_dist[upf]) {
                                                culprit_dist[upf] = dist + 1;
                                            }
                                        } else if (pf >= nb_ax && pf < nf_ax) {
                                            const int pdi = pf - nb_ax;
                                            if (bfs_vis_stamp[static_cast<std::size_t>(pdi)] !=
                                                    cur_bfs_stamp &&
                                                active_bfs_q.size() < 4096ULL) {
                                                bfs_vis_stamp[static_cast<std::size_t>(pdi)] =
                                                    cur_bfs_stamp;
                                                active_bfs_q.emplace_back(pf, dist + 1);
                                            }
                                        }
                                    }
                                }
                            }

                            // Select best external cuttable base culprit (not in S_keep):
                            // prefer immediately deletable, minimal satisfied-goal overlap, deepest leaf.
                            int best_cut = -1;
                            int best_del_app = -1;
                            int best_sat_ov = std::numeric_limits<int>::max();
                            int best_cdist = -1;
                            for (int b : pnc_cur_culprits) {
                                const std::size_t ub = static_cast<std::size_t>(b);
                                if (pnc_keep_stamp[ub] == kst) continue;
                                const int app_ok = (pnc_cand_del_op[ub] >= 0) ? 1 : 0;
                                const int sat_ov =
                                    std::popcount(base_pos_goal_mask[ub] & sat_pos_mask);
                                const int cdist = culprit_dist[ub];
                                if (best_cut < 0 || app_ok > best_del_app ||
                                    (app_ok == best_del_app &&
                                     (sat_ov < best_sat_ov ||
                                      (sat_ov == best_sat_ov && cdist > best_cdist)))) {
                                    best_cut = b;
                                    best_del_app = app_ok;
                                    best_sat_ov = sat_ov;
                                    best_cdist = cdist;
                                }
                            }

                            if (best_cut >= 0) {
                                pnc_sdel_stamp[static_cast<std::size_t>(best_cut)] = delst;
                                pnc_s_del.push_back(best_cut);
                            } else {
                                // Unavoidable conflict inside S_add: sort candidates by closest to
                                // forbidden root first, block one, and re-prove chosen_t!
                                prev_conflict_cands =
                                    !pnc_conflict_adds.empty() ? pnc_conflict_adds : pnc_s_add;
                                std::sort(prev_conflict_cands.begin(), prev_conflict_cands.end(),
                                          [&](int a, int b) {
                                              const int da =
                                                  (pnc_cadd_stamp[static_cast<std::size_t>(a)] == cadst)
                                                      ? pnc_cadd_dist[static_cast<std::size_t>(a)]
                                                      : 999999;
                                              const int db =
                                                  (pnc_cadd_stamp[static_cast<std::size_t>(b)] == cadst)
                                                      ? pnc_cadd_dist[static_cast<std::size_t>(b)]
                                                      : 999999;
                                              return (da != db) ? (da < db) : (a < b);
                                          });
                                last_blk = prev_conflict_cands[0];
                                prev_blk_idx = 1;
                                pnc_blocked_stamp[static_cast<std::size_t>(last_blk)] = cur_blk_st;
                                break;
                            }
                        }
                    }
                    if (!conflict_free) {
                        if (chosen_t < nb_ax || chosen_t >= nf_ax) break;
                        pnc_failed_target_stamp[static_cast<std::size_t>(chosen_t - nb_ax)] =
                            cur_fail_t_st;
                    }
                }

                if (!conflict_free || pnc_s_add.empty() ||
                    pnc_s_del.size() + pnc_s_add.size() > 64ULL) {
                    if (probes.trace && chain_goal == 0) {
                        std::cerr << "pnc=fail exp=" << local_exp << " best_g=" << best_goals
                                  << " unsat=" << pnc_unsat_targets.size()
                                  << " cf=" << conflict_free
                                  << " sadd=" << pnc_s_add.size()
                                  << " sdel=" << pnc_s_del.size() << '\n';
                    }
                    break;
                }

                // Phase 3: Concrete verified multi-step lookahead (S_del first, then S_add).
                pnc_la_trace_ids.clear();
                pnc_la_trace_ids.push_back(la_id);
                bool exec_ok = true;
                auto exec_concrete_targets = [&](const std::vector<int>& targets,
                                                 bool is_del_phase) -> int {
                    // Returns: 1 = Solved, 0 = OK, -1 = Stopped/failed
                    for (int target_b : targets) {
                        if (is_del_phase ? !pnc_la_ws.test(target_b) : pnc_la_ws.test(target_b)) {
                            continue;
                        }
                        sg.generate_applicable(pnc_la_pk.data(), pnc_la_ws, pnc_la_cands);
                        int chosen_op = -1;
                        int chosen_pen = std::numeric_limits<int>::max();
                        for (int cid : pnc_la_cands) {
                            const GroundOperator& op_ref =
                                active_task.operators[static_cast<std::size_t>(cid)];
                            bool achieves = false;
                            if (is_del_phase) {
                                for (int df : op_ref.del_effects) {
                                    if (df == target_b) {
                                        achieves = true;
                                        break;
                                    }
                                }
                            } else {
                                for (int af : op_ref.add_effects) {
                                    if (af == target_b) {
                                        achieves = true;
                                        break;
                                    }
                                }
                            }
                            if (!achieves) continue;
                            int pen = static_cast<int>(op_ref.add_effects.size() +
                                                       op_ref.del_effects.size() +
                                                       op_ref.cond_effects.size() * 4ULL);
                            for (int df : op_ref.del_effects) {
                                if (df >= 0 && df < nb_ax &&
                                    (pnc_keep_stamp[static_cast<std::size_t>(df)] == pnc_keep_cur ||
                                     pnc_sadd_stamp[static_cast<std::size_t>(df)] == pnc_sadd_cur)) {
                                    pen += 100;
                                }
                            }
                            if (pen < chosen_pen) {
                                chosen_pen = pen;
                                chosen_op = cid;
                            }
                        }
                        if (chosen_op < 0) return -1;

                        const GroundOperator& op_ref =
                            active_task.operators[static_cast<std::size_t>(chosen_op)];
                        pnc_la_fired.clear();
                        if (op_ref.cond_effects.empty()) {
                            fdr.apply_to_packed_strips(op_ref, pnc_la_pk.data(),
                                                       pnc_la_next_pk.data());
                        } else {
                            fdr.apply_to_packed(op_ref, pnc_la_ws, pnc_la_pk.data(),
                                                pnc_la_next_pk.data(), pnc_la_fired);
                        }
                        if (use_dred) {
                            eval_axioms_from_parent(pnc_la_ws, pnc_la_pk.data(),
                                                    pnc_la_next_pk.data(), op_ref, &pnc_la_fired,
                                                    pnc_la_next_ws);
                        } else {
                            fdr.unpack(pnc_la_next_pk.data(), pnc_la_next_ws);
                            fast_axioms.evaluate(pnc_la_next_ws);
                        }
                        for (int dn : neg_derived_targets) {
                            if (pnc_la_next_ws.test(dn)) return -1;
                        }

                        SearchNodeMeta step_m;
                        step_m.parent_id = static_cast<std::int32_t>(la_id);
                        step_m.op_id = chosen_op;
                        step_m.g_depth = metas[static_cast<std::size_t>(la_id)].g_depth + 1U;
                        step_m.flags = 1U;
                        auto [step_id, step_ins] =
                            visited.insert_if_absent(pnc_la_next_pk.data(), arena, step_m, metas);
                        if (step_ins) {
                            ++res.generated;
                            if (active_task.is_goal(pnc_la_next_ws)) {
                                res.status = SearchStatus::Solved;
                                res.phase = "lm-only";
                                res.plan =
                                    reconstruct_plan(active_task, metas, step_id, res.plan_cost);
                                if (out_best_lm) *out_best_lm = 0;
                                return 1;
                            }
                            const std::uint32_t par_lm_o =
                                metas[static_cast<std::size_t>(la_id)].lm_word_offset;
                            const std::uint64_t* par_lm_p = lm_arena.ptr(par_lm_o);
                            const int step_h_lm = lm_graph.evaluate_h(
                                pnc_la_next_ws, par_lm_p, scratch_lm.data());
                            if (std::memcmp(scratch_lm.data(), par_lm_p,
                                            lm_words * sizeof(std::uint64_t)) == 0) {
                                metas[static_cast<std::size_t>(step_id)].lm_word_offset = par_lm_o;
                            } else {
                                const std::uint32_t new_lm_o = lm_arena.allocate();
                                std::memcpy(lm_arena.ptr(new_lm_o), scratch_lm.data(),
                                            lm_words * sizeof(std::uint64_t));
                                metas[static_cast<std::size_t>(step_id)].lm_word_offset = new_lm_o;
                            }
                            metas[static_cast<std::size_t>(step_id)].h_lm = step_h_lm;
                            if (use_dred) {
                                store_ws_cache(step_id, pnc_la_next_ws,
                                               static_cast<std::int32_t>(la_id));
                            }
                            ++local_exp;
                            ++res.expanded;
                            const int step_g = count_unsat_goals(active_task, pnc_la_next_ws);
                            if (step_h_lm < best_lm) {
                                best_lm = step_h_lm;
                                cur_best_lm_ref = step_h_lm;
                                last_prog_sec = guard.elapsed_sec();
                                last_prog_exp = local_exp;
                                any_pnc_progress = true;
                            }
                            if (step_g < best_goals) {
                                best_goals = step_g;
                                last_prog_sec = guard.elapsed_sec();
                                last_prog_exp = local_exp;
                                any_pnc_progress = true;
                            }
                            // Preserve 100% completeness: enqueue all applicable children of step_id.
                            sg.generate_applicable(pnc_la_next_pk.data(), pnc_la_next_ws, cands);
                            if (!cands.empty()) {
                                enqueue_children(step_id, pnc_la_next_ws, pnc_la_next_pk.data(),
                                                 step_h_lm);
                            }
                        } else {
                            if (std::find(pnc_la_trace_ids.begin(), pnc_la_trace_ids.end(),
                                          step_id) != pnc_la_trace_ids.end()) {
                                return -1;
                            }
                        }
                        pnc_la_trace_ids.push_back(step_id);
                        la_id = step_id;
                        pnc_la_ws.words.swap(pnc_la_next_ws.words);
                        pnc_la_pk.swap(pnc_la_next_pk);
                    }
                    return 0;
                };

                const int del_rc = exec_concrete_targets(pnc_s_del, true);
                if (del_rc == 1) return true;
                if (del_rc < 0) exec_ok = false;
                if (exec_ok) {
                    const int add_rc = exec_concrete_targets(pnc_s_add, false);
                    if (add_rc == 1) return true;
                    if (add_rc < 0) exec_ok = false;
                }
                if (!exec_ok || !pnc_la_ws.test(chosen_t)) break;
            }

            if (any_pnc_progress) {
                cut_backoff = 64ULL;
                cut_next_try_exp = local_exp + cut_backoff;
            } else {
                cut_backoff = std::min<std::size_t>(cut_backoff * 2ULL, 4096ULL);
                cut_next_try_exp = local_exp + cut_backoff;
            }
        }
    }

    if (out_best_lm) *out_best_lm = best_lm;
    if (probes.trace) {
        std::cerr << "phase=lm-only elapsed=" << guard.elapsed_sec()
                  << " dt=" << (guard.elapsed_sec() - start_sec)
                  << " exp=" << local_exp << " best_lm=" << best_lm
                  << " best_g=" << best_goals << '\n';
    }
    if (queued_edges == 0 && !shed_buckets) {
        res.status = SearchStatus::Unsolvable;
        res.phase = "lm-only";
        return true;
    }
    return false;
}

namespace {
std::size_t compute_probe_mem_cap_impl(std::size_t mem_lim,
                                       std::size_t rss,
                                       std::size_t vsize,
                                       bool has_mem_lim,
                                       bool v29_sched,
                                       bool v28_plateau,
                                       bool is_long_round) noexcept {
    if (v29_sched) {
        const std::size_t safe_ceil = (mem_lim * 76ULL) / 100ULL;
        std::size_t avail_mem = (safe_ceil > rss) ? (safe_ceil - rss) : 0ULL;
        if (has_mem_lim) {
            const std::size_t vsize_soft = (mem_lim * 86ULL) / 100ULL;
            if (vsize > vsize_soft) {
                const std::size_t vsize_hard = (mem_lim * 92ULL) / 100ULL;
                const std::size_t vs_rem = (vsize_hard > vsize) ? (vsize_hard - vsize) : 0ULL;
                avail_mem = std::min(avail_mem, vs_rem);
            }
        }
        const std::size_t cap_hi = (mem_lim * 64ULL) / 100ULL;
        const std::size_t floor_cap = std::min<std::size_t>(avail_mem, 64ULL << 20);
        return std::max(floor_cap, std::min(avail_mem, cap_hi));
    }
    const std::size_t used_mem = (v28_plateau && has_mem_lim) ? std::max(rss, vsize) : rss;
    const std::size_t safe_ceil = (mem_lim * 72ULL) / 100ULL;
    const std::size_t avail_mem = (safe_ceil > used_mem) ? (safe_ceil - used_mem) : 0ULL;
    const std::size_t cap_hi =
        is_long_round
            ? (v28_plateau ? ((mem_lim * 58ULL) / 100ULL) : ((mem_lim * 65ULL) / 100ULL))
            : ((mem_lim * 55ULL) / 100ULL);
    const std::size_t floor_cap = std::min<std::size_t>(avail_mem, 64ULL << 20);
    return std::max(floor_cap, std::min(avail_mem, cap_hi));
}
} // namespace

bool SearchContext::alternatives(SearchResult& res, double return_by, int round) {
    const bool use_v26_r1 = (probes.v26_budget_inv && round == 1);
    const double total_lim = (guard.time_limit_sec() > 0.0) ? guard.time_limit_sec() : 60.0;
    const double hard_end = (total_lim > 8.0) ? (total_lim - 2.0) : (total_lim * 0.85);
    const std::size_t mem_lim =
        (guard.memory_limit_mb() > 0) ? (guard.memory_limit_mb() * 1024ULL * 1024ULL) : (4096ULL << 20);
    std::size_t probe_mem_cap = (return_by > 0.0)
                                    ? ((mem_lim * 28ULL) / 100ULL)
                                    : ((mem_lim * 48ULL) / 100ULL);
    if (probes.v25_axioms_mem) {
#if defined(__GLIBC__)
        malloc_trim(0);
#endif
        probe_mem_cap = compute_probe_mem_cap_impl(
            mem_lim, guard.current_rss_bytes(), guard.current_vsize_bytes(),
            guard.memory_limit_mb() > 0, probes.v29_search_sched, probes.v28_plateau_mem, false);
    } else if (probes.v24_portfolio && return_by > 0.0) {
        const std::size_t cur_rss = guard.current_rss_bytes();
        const std::size_t safe_ceil = (mem_lim * 72ULL) / 100ULL;
        const std::size_t avail_rss = (safe_ceil > cur_rss) ? (safe_ceil - cur_rss) : 0ULL;
        probe_mem_cap = std::clamp<std::size_t>(avail_rss,
                                                (mem_lim * 28ULL) / 100ULL,
                                                (mem_lim * 55ULL) / 100ULL);
    }
    const double avail_start = guard.elapsed_sec();
    const double avail_end =
        use_v26_r1 ? hard_end : ((return_by > 0.0) ? std::min(return_by, total_lim) : total_lim);
    const double total_probe_budget = std::max(0.0, avail_end - avail_start);

    const bool has_paused = (paused.goals >= 0);
    const int eff_paused_goals = (return_by > 0.0 || (probes.v24_portfolio && has_paused))
                                     ? paused.goals
                                     : -1;
    const int eff_paused_lm = ((return_by > 0.0 || (probes.v24_portfolio && has_paused)) &&
                               lm_graph.is_active())
                                  ? paused.landmarks
                                  : -1;
    const bool small_goal_many_lm =
        probes.v24_portfolio && !probes.bfws_no_lm && lm_graph.is_active() &&
        root_g_count <= 4 && lm_graph.num_landmarks() >= 8 * std::max(1, root_g_count);

    bool has_rec_ax_alt = false;
    for (bool rec : active_task.stratum_is_recursive) {
        if (rec) {
            has_rec_ax_alt = true;
            break;
        }
    }
    // Fast compact 8B/edge FIFO h_LM-only probe on large recursive-axiom tasks (v24_axioms):
    // runs inside alternatives() after initial suspends, giving 30k+ exp/s without slowing fast solves.
    if (probes.v24_axioms && has_rec_ax_alt && lm_graph.is_active() &&
        (active_task.num_facts > 5000 || (probes.v25_axioms_mem && active_task.num_facts > 500)) &&
        total_probe_budget > 1.0) {
        const double t_ax = guard.elapsed_sec();
        const double rem_ax_probe = std::max(0.0, avail_end - t_ax);
        if (rem_ax_probe > 1.0) {
            ++res.restarts;
            const double base_dl =
                use_v26_r1 ? std::min(hard_end, t_ax + 6.0)
                           : (t_ax + std::min(6.0, rem_ax_probe * 0.55));
            const double ext_dl =
                use_v26_r1
                    ? std::max(base_dl, std::min(hard_end - 4.0, t_ax + 36.0))
                    : (probes.v25_axioms_mem
                           ? std::min(total_lim - 4.0,
                                      t_ax + std::min(std::max(36.0, total_lim * 0.15),
                                                      (total_lim - t_ax) * 0.85))
                           : std::min(total_lim - 4.0, t_ax + std::min(36.0, (total_lim - t_ax) * 0.85)));
            if (run_lm_only_axiom_probe(res, base_dl, ext_dl, probe_mem_cap)) {
                return true;
            }
        }
    }

    // Light check for Star-Topology Decoupling eligibility (~1-5ms on moderate tasks;
    // v24_portfolio raises cap to 550k ops for non-CE tasks with <=5000 FDR vars so
    // strong-fork/mobility tasks detect decoupling before Stage 1 BFWS).
    bool dec_active = false;
    bool dec_strong = false;
    bool dec_mobility = false;
    const bool use_dyn_pot = probes.v21_potentials_dynamic || probes.v20_potentials;
    const bool has_ce_task = active_task.has_conditional_effects();
    const std::size_t dec_upfront_op_cap =
        (probes.v24_portfolio && !has_ce_task && !active_task.has_axioms() &&
         fdr.num_vars() <= 5000)
            ? (probes.v28_plateau_mem ? 250000ULL : 550000ULL)
            : (probes.v23_hygiene ? 100000ULL : 50000ULL);
    auto make_dec_ctor_budget = [&]() -> double {
        if (!probes.v26_por_mem) return 0.0;
        if (probes.v28_plateau_mem && active_task.operators.size() > 250000ULL) {
            return 0.35;
        }
        const double d_rem =
            (guard.time_limit_sec() > 0.0)
                ? std::max(0.0, guard.time_limit_sec() - guard.elapsed_sec())
                : 60.0;
        return std::min(1.2, std::max(0.3, d_rem * 0.12));
    };
    if (probes.decoupled && total_probe_budget > 0.5 &&
        (dec_engine || active_task.operators.size() <= dec_upfront_op_cap)) {
        guard.check_periodic(true, true);
        if (!dec_engine) {
            dec_engine.emplace(active_task, fdr, lm_graph, guard, probes.multivar_decoupled,
                               nogoods, potentials, probes.v22_decoupled, probes.v23_bfws_rb_dec,
                               probes.v24_portfolio, probes.v25_bfws_portfolio,
                               make_dec_ctor_budget(), probes.v26_por_mem,
                               probes.v27_heur_deadends, probes.v28_plateau_mem,
                               probes.v29_decoupled_rev);
        }
        dec_active = dec_engine->is_active();
        dec_strong = dec_engine->is_strong_factoring();
        dec_mobility = dec_engine->is_mobility_only();
    }

    auto apply_v23_bfws_opts = [&](BfwsOptions& o) {
        o.use_v22_hygiene = probes.v22_hygiene;
        o.use_v22_bfws = probes.v22_portfolio;
        o.use_v23_bfws = probes.v23_bfws_rb_dec;
        o.use_v23_axioms = probes.v23_axioms;
        o.use_v23_rpg_dom = probes.v23_rpg_dom;
        o.use_v23_potentials = probes.v23_potentials;
        o.use_v23_hygiene = probes.v23_hygiene;
        o.use_v24_chains = probes.v24_chains_rpg;
        o.use_v24_axioms = probes.v24_axioms;
        o.use_v24_portfolio = probes.v24_portfolio;
        o.use_v25_bfws = probes.v25_bfws_portfolio;
        o.use_v26_heur = probes.v26_heur_deadends;
        o.use_v26_budget = probes.v26_budget_inv;
        o.use_v27_mem_nov = probes.v27_mem_nov;
        o.use_v28_plateau = probes.v28_plateau_mem;
        o.use_v29_bfws = probes.v29_search_sched;
        o.use_v30_bfws = probes.v30_bfws_sched;
        o.orbit_sym = orbit_sym;
    };

    auto ensure_bfws_alt = [&]() -> BfwsEngine& {
        if (!bfws_engine) {
            TaskSymmetry* sym_ptr = (symmetry && symmetry->is_active()) ? &(*symmetry) : nullptr;
            Heuristic* sh_ptr = (probes.v24_chains_rpg && shared_heuristic) ? &(*shared_heuristic) : nullptr;
            bfws_engine.emplace(active_task, fdr, sg, sym_ptr, lm_graph, guard, nogoods,
                                probes.v20_dred_axioms, probes.v20_bfws_axiom_rpg, potentials,
                                acyclic_deadends, probes.v23_rpg_dom, probes.v23_axioms,
                                probes.v24_chains_rpg, sh_ptr, freeze_deadends,
                                probes.v25_bfws_portfolio, por_oneshot);
        }
        return *bfws_engine;
    };

    // Budget-invariant fixed downstream minimum reserves for Round 1 (v0.26).
    // Bit-for-bit identical whenever r1_avail >= 44s (e.g., 60s and 1800s limits when initial
    // suspends within ~14s); smoothly scales when less time remains so no stage is clamped to 0s.
    const bool run_b2_lm_global = probes.bfws2_lm && !probes.bfws_no_lm && lm_graph.is_active();
    const double r1_avail = std::max(0.0, hard_end - avail_start);
    const double r1_scale = std::clamp(r1_avail / 44.0, 0.0, 1.0);
    const double r1_tail_base =
        (return_by > 0.0)
            ? ((eff_paused_goals >= 0 && root_g_count > 0 && eff_paused_goals < root_g_count)
                   ? ((eff_paused_goals * 2 <= root_g_count) ? 9.5 : 8.5)
                   : 6.0)
            : 0.0;
    const double r1_tail = r1_tail_base * r1_scale;
    const double r1_classic = (return_by > 0.0) ? (3.5 * r1_scale) : 0.0;
    const double r1_type = (probes.type_based || probes.lookahead) ? (4.0 * r1_scale) : 0.0;
    const double r1_rb = probes.red_black ? (2.5 * r1_scale) : 0.0;
    const double r1_c = probes.bfws ? (6.5 * r1_scale) : 0.0;
    const double r1_dec = dec_active ? (5.0 * r1_scale) : 0.0;
    const double r1_b2 = run_b2_lm_global ? (4.5 * r1_scale) : 0.0;
    const double r1_b1_res = 8.5 * r1_scale;
    const double r1_win_ceil = std::max(avail_start, hard_end - r1_tail);
    const double r1_bfws_win_ceil =
        std::max(avail_start, hard_end - (r1_dec + r1_rb + r1_type + r1_classic + r1_tail));

    // Reserve dedicated slices for TypeLookahead, Red-Black, Decoupled, and classic probes so EVERY
    // engine gets its fair budget without Stage-1 BFWS win extensions starving downstream engines.
    const double min_res_budget = probes.v24_portfolio ? 6.0 : 10.0;
    const double classic_reserve =
        (return_by > 0.0 && total_probe_budget >= (probes.v24_portfolio ? 6.0 : 8.0))
            ? std::min(2.5, total_probe_budget * 0.08)
            : 0.0;
    const double type_la_reserve =
        ((probes.type_based || probes.lookahead) && return_by > 0.0 &&
         total_probe_budget >= min_res_budget)
            ? std::min(4.5, total_probe_budget * 0.14)
            : 0.0;
    const double rb_reserve =
        (probes.red_black && return_by > 0.0 && total_probe_budget >= min_res_budget)
            ? std::min(2.5, total_probe_budget * 0.08)
            : 0.0;
    const double min_dec_budget = probes.v25_bfws_portfolio ? 6.0 : 10.0;
    double dec_reserve = 0.0;
    if (probes.v25_bfws_portfolio) {
        if (probes.v24_portfolio && probes.decoupled && dec_active &&
            total_probe_budget >= min_dec_budget) {
            dec_reserve = dec_strong
                              ? std::min(5.0, total_probe_budget * 0.18)
                              : std::min(3.5, total_probe_budget * 0.12);
        }
    } else if (probes.v24_portfolio && probes.decoupled && (dec_active || !dec_engine) &&
               total_probe_budget >= min_dec_budget) {
        dec_reserve = std::min(5.0, total_probe_budget * 0.18);
    }
    const double structured_end =
        std::max(avail_start, avail_end - classic_reserve - type_la_reserve - rb_reserve);
    const double bfws_end =
        (probes.v25_bfws_portfolio && dec_active)
            ? std::max(avail_start, structured_end - dec_reserve)
            : structured_end;
    const double bfws_win_ceiling =
        probes.v24_portfolio
            ? std::max(avail_start,
                       avail_end - classic_reserve - type_la_reserve - rb_reserve - dec_reserve)
            : (total_lim - 4.0);

    // 1. Dual-BFWS Stage A (1-BFWS), Stage A2 (1-BFWS-LM), Stage B1 (2-BFWS #g), & Stage B2 (2-BFWS #g,#lm)
    bool bfws2_exhausted = false;
    bool bfws2_lm_exhausted = false;
    double bfws2_dur = 1e9;
    double bfws2_lm_dur = 1e9;
    int bfws2_best_g = -1;
    int bfws2_lm_best_g = -1;
    int bfws2_lm_best_lm = -1;
    bool dec_ran_r1 = false;
    auto run_decoupled_r1 = [&](bool generous_v29) -> bool {
        if (!dec_active || dec_ran_r1) return false;
        guard.check_periodic(true, true);
        const double td = guard.elapsed_sec();
        const double eff_dec_rb_res =
            (probes.v21_decoupled && !(probes.v22_decoupled && dec_strong)) ? rb_reserve : 0.0;
        const double dec_c_res = (dec_strong || generous_v29) ? 0.0 : (r1_c * 0.5);
        const double d_ceil =
            use_v26_r1 ? std::max(td, hard_end - (dec_c_res + r1_rb + r1_type + r1_classic + r1_tail))
                       : (avail_end - classic_reserve - type_la_reserve - eff_dec_rb_res);
        const double rem_d = d_ceil - td;
        if (rem_d <= 0.3) return false;
        dec_ran_r1 = true;
        ++res.restarts;
        const bool is_degen_1leaf =
            dec_mobility &&
            (!probes.v29_decoupled_rev ||
             (dec_engine->leaf_op_compression_ratio() < 0.15 &&
              !dec_engine->has_reversible_pres_goals() &&
              !dec_engine->is_symmetric_mobility())) &&
            dec_engine->num_pure_fork_goals() == 0 &&
            dec_engine->num_monotone_center_vars() == 0 &&
            dec_engine->num_sim_leaves() == 0;
        DecoupledOptions dopt;
        dopt.use_landmarks = !probes.decoupled_no_lm;
        dopt.allow_fork_landmarks = probes.v21_decoupled_fork_lm;
        dopt.use_v21_decoupled = probes.v21_decoupled;
        dopt.use_v22_decoupled = probes.v22_decoupled;
        dopt.use_v23_decoupled = probes.v23_bfws_rb_dec;
        dopt.use_v23_potentials = probes.v23_potentials;
        dopt.use_v24_decoupled = probes.v24_portfolio;
        dopt.use_v25_decoupled = probes.v25_bfws_portfolio;
        dopt.use_v27_dec = probes.v27_heur_deadends;
        dopt.use_v28_mem = probes.v28_plateau_mem;
        dopt.use_v29_dec = probes.v29_decoupled_rev;
        dopt.paused_lm = eff_paused_lm;
        if (use_v26_r1) {
            const double dec_win_ceil = std::max(td, r1_win_ceil - r1_rb);
            dopt.deadline_sec = std::min(d_ceil, td + (generous_v29 ? 10.0 : 8.0));
            dopt.extend_deadline_sec = std::min(d_ceil, td + (generous_v29 ? 16.0 : 11.0));
            dopt.paused_goals = eff_paused_goals;
            dopt.win_deadline_sec =
                (eff_paused_goals >= 0) ? std::min(dec_win_ceil, td + (generous_v29 ? 28.0 : 22.0))
                                        : dopt.extend_deadline_sec;
            dopt.stall_sec = generous_v29 ? 4.5 : (dec_mobility ? 3.5 : 4.0);
        } else {
            const double dec_win_cap =
                (probes.v22_decoupled && probes.red_black)
                    ? (total_lim - 4.0 - rb_reserve)
                    : (total_lim - 4.0);
            if (dec_mobility && !generous_v29) {
                const double mob_base = (return_by > 0.0)
                                            ? std::min(4.5, rem_d * 0.45)
                                            : std::min(6.0, rem_d * 0.35);
                const double mob_ext = (return_by > 0.0)
                                           ? std::min(14.0, rem_d * 0.90)
                                           : std::min(22.0, rem_d * 0.72);
                dopt.deadline_sec = td + mob_base;
                dopt.extend_deadline_sec = td + mob_ext;
                dopt.paused_goals = eff_paused_goals;
                dopt.win_deadline_sec =
                    (eff_paused_goals >= 0)
                        ? std::min(dec_win_cap, td + std::min(44.0, (total_lim - td) * 0.85))
                        : dopt.extend_deadline_sec;
                dopt.stall_sec = 3.5;
            } else {
                const double dec_base = (return_by > 0.0)
                                            ? std::min(10.0, rem_d * (probes.bfws ? 0.72 : 0.88))
                                            : std::min(18.0, rem_d * 0.60);
                const double dec_ext = (return_by > 0.0)
                                           ? std::min(14.0, rem_d * 0.90)
                                           : std::min(25.0, rem_d * 0.78);
                dopt.deadline_sec = td + dec_base;
                dopt.extend_deadline_sec = td + dec_ext;
                dopt.paused_goals = eff_paused_goals;
                dopt.win_deadline_sec =
                    (eff_paused_goals >= 0 && (dec_strong || generous_v29))
                        ? std::min(dec_win_cap, td + std::min(44.0, (total_lim - td) * 0.85))
                        : dopt.extend_deadline_sec;
                dopt.stall_sec = (return_by > 0.0) ? 4.0 : 5.5;
            }
        }
        dopt.max_bytes = probe_mem_cap;
        dopt.trace = probes.trace;
        dopt.phase_name = "decoupled";
        if (dec_engine->run(ws0, dopt, res)) return true;
        if (probes.v28_plateau_mem) {
            record_phase_progress(LP_DECOUPLED,
                                  v28_dec_detail::last_best_goals(*dec_engine),
                                  v28_dec_detail::last_best_lm(*dec_engine),
                                  std::numeric_limits<float>::infinity());
            if (is_degen_1leaf &&
                v28_dec_detail::last_dom_pruned(*dec_engine) == 0ULL &&
                !v28_dec_detail::last_beat_paused(*dec_engine)) {
                dec_degenerate_skip_long = true;
            }
        }
        return false;
    };
    const bool dec_v29_priority =
        probes.v29_decoupled_rev && dec_active &&
        (dec_engine->has_reversible_pres_goals() ||
         (dec_engine->is_symmetric_mobility() &&
          dec_engine->leaf_op_compression_ratio() >= 0.40));
    if (probes.bfws) {
        guard.check_periodic(true, true);
        const double now = guard.elapsed_sec();
        if ((use_v26_r1 ? r1_bfws_win_ceil : bfws_end) > now + 0.2) {
            auto& bfws_ref = ensure_bfws_alt();
            const double bfws_span =
                probes.v25_bfws_portfolio
                    ? std::max(0.0, bfws_end - now)
                    : std::max(0.0, structured_end - now - dec_reserve);

            // Stage A: Polynomial 1-BFWS(R_G) if early burst did not exhaust w=1 OR
            // if DeadEndNogoodDB learned new dead-end clauses since early 1-BFWS ran!
            const bool new_nogoods = (nogoods && nogoods->size() > ng_after_early_bfws);
            const bool bfws1_beat_paused =
                (eff_paused_goals >= 0 && bfws1_best_goals >= 0 && bfws1_best_goals < eff_paused_goals);
            const bool run_stage_a =
                probes.v25_bfws_portfolio
                    ? (new_nogoods || bfws1_best_goals < 0 || (!bfws1_exhausted && bfws1_beat_paused))
                    : (probes.v22_portfolio
                           ? (new_nogoods || bfws1_best_goals < 0 || bfws1_beat_paused)
                           : (!bfws1_exhausted || new_nogoods));
            if (run_stage_a) {
                const double t1 = guard.elapsed_sec();
                double a_ceil =
                    use_v26_r1
                        ? std::max(t1, hard_end - (r1_b1_res + r1_b2 + r1_dec + r1_c + r1_rb + r1_type + r1_classic + r1_tail))
                        : bfws_end;
                if (use_v26_r1 && hard_end - r1_tail > t1 + 2.5) {
                    a_ceil = std::max(a_ceil, std::min(r1_bfws_win_ceil, t1 + 2.0));
                }
                if (t1 + 0.1 < a_ceil) {
                    ++res.restarts;
                    BfwsOptions o;
                    o.max_width = 1;
                    o.prune_above_width = true;
                    o.use_landmarks = small_goal_many_lm;
                    if (probes.v26_heur_deadends && root_g_count <= 2 &&
                        (!lm_graph.is_active() || lm_graph.num_landmarks() <= root_g_count + 1) &&
                        !has_rec_ax_alt && active_task.operators.size() <= 150000ULL &&
                        (last_root_eval_dt < 0.0 || last_root_eval_dt < 0.005)) {
                        o.use_hff_partition = true;
                    }
                    if (use_v26_r1) {
                        o.deadline_sec = std::min(a_ceil, t1 + 2.0);
                        o.extend_deadline_sec = std::min(a_ceil, t1 + 5.0);
                        o.progress_grace_sec = 0.85;
                        if (eff_paused_goals >= 0) {
                            o.paused_goals = eff_paused_goals;
                            o.paused_lm = eff_paused_lm;
                            o.win_deadline_sec = std::min(r1_bfws_win_ceil, t1 + 12.0);
                        }
                    } else {
                        o.deadline_sec = std::min(bfws_end, t1 + std::min(2.0, std::max(0.5, bfws_span * 0.12)));
                        if (probes.v19_bfws_extend) {
                            o.extend_deadline_sec =
                                std::min(bfws_end, t1 + std::min(8.0, std::max(1.5, bfws_span * 0.35)));
                        }
                        if (probes.v22_portfolio && eff_paused_goals >= 0) {
                            o.paused_goals = eff_paused_goals;
                            o.paused_lm = eff_paused_lm;
                            const double raw_win =
                                std::min(total_lim - 4.0, t1 + std::min(22.0, (total_lim - t1) * 0.55));
                            o.win_deadline_sec =
                                (probes.v24_portfolio && !has_rec_ax_alt)
                                    ? std::min(raw_win, bfws_win_ceiling)
                                    : raw_win;
                            o.progress_grace_sec = 0.85;
                        }
                    }
                    o.max_bytes = probe_mem_cap;
                    o.use_dynamic_potentials = use_dyn_pot;
                    apply_v23_bfws_opts(o);
                    o.trace = probes.trace;
                    o.phase_name = "1-bfws";
                    int stage_a_bg = -1, stage_a_blm = -1;
                    if (bfws_ref.run(ws0, o, res, &stage_a_bg, &stage_a_blm, &bfws1_exhausted)) {
                        return true;
                    }
                    if (probes.v28_plateau_mem || probes.v29_search_sched) {
                        if (stage_a_bg >= 0 && (bfws1_best_goals < 0 || stage_a_bg < bfws1_best_goals)) {
                            bfws1_best_goals = stage_a_bg;
                        }
                        record_phase_progress(LP_BFWS, stage_a_bg, stage_a_blm,
                                              std::numeric_limits<float>::infinity());
                    }
                }
            }

            // v0.29: Run decoupled EARLY in Round 1 (right after 1-bfws / before 2-bfws-lm)
            // when reversible-pres goals or high-compression symmetric mobility is detected!
            if (dec_v29_priority && !dec_ran_r1) {
                if (run_decoupled_r1(/*generous_v29=*/true)) return true;
            }

            // Stage B1: Polynomial 2-BFWS(R_G, #g)
            const bool run_b2_lm = run_b2_lm_global;
            const bool skip_b1_single_goal =
                probes.v27_portfolio && root_g_count == 1 && run_b2_lm &&
                lm_graph.num_landmarks() >= 8;
            if (!skip_b1_single_goal) {
                const double t2 = guard.elapsed_sec();
                const double b1_downstream =
                    r1_b2 + r1_dec + r1_c + r1_rb + r1_type + r1_classic + r1_tail;
                const double raw_b1_ceil =
                    use_v26_r1 ? std::max(t2, hard_end - b1_downstream) : bfws_end;
                const double rem_hard_t2 = std::max(0.0, hard_end - t2);
                const double b1_floor_end =
                    (probes.v28_plateau_mem && use_v26_r1)
                        ? std::min(std::max(t2, hard_end - r1_tail),
                                   t2 + std::min(10.0, rem_hard_t2 * 0.40))
                        : raw_b1_ceil;
                const double b1_ceil = std::max(raw_b1_ceil, b1_floor_end);
                const double rem2 = b1_ceil - t2;
                if (rem2 > 0.15) {
                    ++res.restarts;
                    BfwsOptions o;
                    o.max_width = 2;
                    o.prune_above_width = true;
                    o.use_landmarks = false;
                    if (use_v26_r1) {
                        const bool paused_zero_goal_slow_rpg =
                            probes.v27_portfolio &&
                            eff_paused_goals >= 0 && eff_paused_goals == root_g_count &&
                            last_initial_slow_rpg;
                        const bool v30_high_ce_slow_rpg =
                            probes.v30_bfws_sched && last_initial_slow_rpg &&
                            count_total_ces(active_task) >= 100000ULL;
                        const double b1_base =
                            dec_active ? 8.5 : (paused_zero_goal_slow_rpg ? 13.5 : 10.0);
                        const double b1_ext =
                            dec_active ? 11.5 : (paused_zero_goal_slow_rpg ? 16.0 : 12.5);
                        o.deadline_sec = std::min(b1_ceil, t2 + b1_base);
                        o.extend_deadline_sec = std::min(b1_ceil, t2 + b1_ext);
                        o.progress_grace_sec = 0.65;
                        if (eff_paused_goals >= 0) {
                            o.paused_goals =
                                (v30_high_ce_slow_rpg && eff_paused_goals >= 3)
                                    ? (eff_paused_goals - 1)
                                    : eff_paused_goals;
                            o.paused_lm = eff_paused_lm;
                            o.win_deadline_sec =
                                v30_high_ce_slow_rpg
                                    ? std::max(o.extend_deadline_sec,
                                               std::min(r1_win_ceil, t2 + 25.0))
                                    : std::max(o.extend_deadline_sec,
                                               std::min(r1_bfws_win_ceil, t2 + 15.0));
                        }
                    } else {
                        const double cap2 =
                            run_b2_lm
                                ? (dec_strong ? std::min(4.5, rem2 * 0.30) : std::min(8.5, rem2 * 0.40))
                                : (dec_strong ? std::min(6.5, rem2 * 0.42) : std::min(9.0, rem2 * 0.54));
                        o.deadline_sec = std::min(bfws_end, t2 + cap2);
                        if (probes.v20_bfws2_extend) {
                            o.extend_deadline_sec =
                                std::min(bfws_end, t2 + std::min(18.0, rem2 * 0.78));
                            o.progress_grace_sec = 0.65;
                        }
                        if (probes.v22_portfolio && eff_paused_goals >= 0) {
                            o.paused_goals = eff_paused_goals;
                            o.paused_lm = eff_paused_lm;
                            const double raw_win =
                                std::min(total_lim - 4.0, t2 + std::min(22.0, (total_lim - t2) * 0.55));
                            // Protect downstream reserved slices unconditionally so Stage-B BFWS
                            // never starves rb-gbfs when dec_active is false.
                            o.win_deadline_sec =
                                (probes.v25_bfws_portfolio || (probes.v24_portfolio && (dec_active || !dec_engine)))
                                    ? std::min(raw_win, bfws_win_ceiling)
                                    : raw_win;
                        }
                    }
                    o.max_bytes = probe_mem_cap;
                    o.use_dynamic_potentials = use_dyn_pot;
                    apply_v23_bfws_opts(o);
                    o.trace = probes.trace;
                    o.phase_name = "2-bfws";
                    int bfws2_best_lm_r1 = -1;
                    if (bfws_ref.run(ws0, o, res, &bfws2_best_g, &bfws2_best_lm_r1,
                                     &bfws2_exhausted)) {
                        return true;
                    }
                    bfws2_dur = guard.elapsed_sec() - t2;
                    if (probes.v28_plateau_mem) {
                        if (bfws2_exhausted) {
                            bfws2_exhausted_cached = true;
                            bfws2_exhausted_ng_count = current_ng_count();
                        }
                        record_phase_progress(LP_BFWS, bfws2_best_g, bfws2_best_lm_r1,
                                              std::numeric_limits<float>::infinity());
                        if (!bfws_ref.last_best_prefix().empty() &&
                            !bfws_ref.last_best_packed().empty()) {
                            record_saved_frontier(
                                bfws2_best_g, bfws2_best_lm_r1,
                                std::numeric_limits<float>::infinity(),
                                bfws_ref.last_best_packed().data(),
                                static_cast<int>(bfws_ref.last_best_packed().size()),
                                bfws_ref.last_best_prefix());
                        }
                    }
                }
            }

            // Stage B2: Polynomial 2-BFWS(R_G, #g, #lm) (landmark-partitioned width-2 search;
            // solves deep prerequisite-chain tasks where #g alone plateaus).
            if (run_b2_lm) {
                const double t2b = guard.elapsed_sec();
                const double b2_downstream =
                    r1_dec + r1_c + r1_rb + r1_type + r1_classic + r1_tail;
                const double b2_ceil =
                    use_v26_r1 ? std::max(t2b, hard_end - b2_downstream) : bfws_end;
                const double rem2b = b2_ceil - t2b;
                if (rem2b > 0.15) {
                    ++res.restarts;
                    BfwsOptions o;
                    o.max_width = 2;
                    o.prune_above_width = true;
                    o.use_landmarks = true;
                    if (use_v26_r1) {
                        const bool v29_boost_b2_lm =
                            probes.v29_search_sched && bfws1_exhausted && !bfws2_exhausted &&
                            root_g_count > 0 && bfws2_best_g >= root_g_count;
                        const double b2_base =
                            (v29_boost_b2_lm ? 8.5 : 4.5) + (skip_b1_single_goal ? 4.0 : 0.0);
                        const double b2_ext =
                            (v29_boost_b2_lm ? 12.0 : 7.5) + (skip_b1_single_goal ? 5.0 : 0.0);
                        o.deadline_sec = std::min(b2_ceil, t2b + b2_base);
                        o.extend_deadline_sec = std::min(b2_ceil, t2b + b2_ext);
                        o.progress_grace_sec = 0.85;
                        if (eff_paused_goals >= 0) {
                            o.paused_goals = eff_paused_goals;
                            o.paused_lm = eff_paused_lm;
                            const double b2_win =
                                11.0 + (skip_b1_single_goal ? 6.0 : 0.0);
                            o.win_deadline_sec = std::min(r1_bfws_win_ceil, t2b + b2_win);
                        }
                    } else {
                        const double cap2b_base =
                            dec_strong ? std::min(3.5, rem2b * 0.36) : std::min(5.5, rem2b * 0.42);
                        const double cap2b =
                            skip_b1_single_goal ? std::min(rem2b, cap2b_base + 4.0) : cap2b_base;
                        o.deadline_sec = std::min(bfws_end, t2b + cap2b);
                        if (probes.v22_portfolio) {
                            const double ext_cap =
                                probes.v25_bfws_portfolio
                                    ? bfws_end
                                    : ((probes.v24_portfolio && (dec_active || !dec_engine))
                                           ? std::max(t2b + cap2b, structured_end - dec_reserve)
                                           : structured_end);
                            const double ext_dur =
                                std::min(11.0 + (skip_b1_single_goal ? 5.0 : 0.0), rem2b * 0.70);
                            o.extend_deadline_sec = std::min(ext_cap, t2b + ext_dur);
                            o.progress_grace_sec = 0.85;
                            if (eff_paused_goals >= 0) {
                                o.paused_goals = eff_paused_goals;
                                o.paused_lm = eff_paused_lm;
                                const double raw_win =
                                    std::min(total_lim - 4.0, t2b + std::min(22.0, (total_lim - t2b) * 0.55));
                                o.win_deadline_sec =
                                    (probes.v25_bfws_portfolio || (probes.v24_portfolio && (dec_active || !dec_engine)))
                                        ? std::min(raw_win, bfws_win_ceiling)
                                        : raw_win;
                            }
                        }
                    }
                    o.max_bytes = probe_mem_cap;
                    o.use_dynamic_potentials = use_dyn_pot;
                    apply_v23_bfws_opts(o);
                    o.trace = probes.trace;
                    o.phase_name = "2-bfws-lm";
                    int bfws2_lm_bg = -1;
                    int bfws2_lm_blm = -1;
                    if (bfws_ref.run(ws0, o, res, &bfws2_lm_bg, &bfws2_lm_blm,
                                     &bfws2_lm_exhausted)) {
                        return true;
                    }
                    bfws2_lm_best_g = bfws2_lm_bg;
                    bfws2_lm_best_lm = bfws2_lm_blm;
                    bfws2_lm_dur = guard.elapsed_sec() - t2b;
                    if (probes.v28_plateau_mem) {
                        if (bfws2_lm_exhausted) {
                            bfws2_lm_exhausted_cached = true;
                            bfws2_lm_exhausted_ng_count = current_ng_count();
                        }
                        record_phase_progress(LP_BFWS, bfws2_lm_bg, bfws2_lm_blm,
                                              std::numeric_limits<float>::infinity());
                        if (!bfws_ref.last_best_prefix().empty() &&
                            !bfws_ref.last_best_packed().empty()) {
                            record_saved_frontier(
                                bfws2_lm_bg, bfws2_lm_blm,
                                std::numeric_limits<float>::infinity(),
                                bfws_ref.last_best_packed().data(),
                                static_cast<int>(bfws_ref.last_best_packed().size()),
                                bfws_ref.last_best_prefix());
                        }
                    }
                }
            }
        }
    }

    // 2. Generalized Star-Topology Decoupled Search (1-var + multi-var leaves).
    //    Strong factorings (>=2 leaves with pf>=2, 1-var leaves, or rich multi-var star)
    //    receive full budget; 1-leaf mobility factorings start with a stall-guarded burst.
    const double dec_rb_res = (probes.v21_decoupled && !(probes.v22_decoupled && dec_strong))
                                  ? rb_reserve
                                  : 0.0;
    if (probes.decoupled && !dec_engine && !dec_ran_r1 && total_probe_budget > 0.5) {
        guard.check_periodic(true, true);
        const double td_init = guard.elapsed_sec();
        const double dec_init_ceil =
            use_v26_r1 ? (hard_end - (r1_rb + r1_type + r1_classic + r1_tail))
                       : (avail_end - classic_reserve - type_la_reserve - dec_rb_res);
        if (dec_init_ceil - td_init > 0.5) {
            dec_engine.emplace(active_task, fdr, lm_graph, guard, probes.multivar_decoupled,
                               nogoods, potentials, probes.v22_decoupled, probes.v23_bfws_rb_dec,
                               probes.v24_portfolio, probes.v25_bfws_portfolio,
                               make_dec_ctor_budget(), probes.v26_por_mem,
                               probes.v27_heur_deadends, probes.v28_plateau_mem,
                               probes.v29_decoupled_rev);
            dec_active = dec_engine->is_active();
            dec_strong = dec_engine->is_strong_factoring();
            dec_mobility = dec_engine->is_mobility_only();
        }
    }
    const bool bfws2_lm_beat_paused =
        (eff_paused_goals > 0 && bfws2_lm_best_g >= 0 && bfws2_lm_best_g < eff_paused_goals) ||
        (lm_graph.is_active() && eff_paused_lm > 0 && bfws2_lm_best_lm >= 0 &&
         bfws2_lm_best_lm * 4 <= eff_paused_lm * 3);
    const bool defer_weak_dec_after_dual =
        probes.v30_bfws_sched && dec_active && !dec_ran_r1 &&
        dec_mobility && dec_engine->num_pure_fork_goals() == 0 &&
        !dec_v29_priority && bfws2_lm_beat_paused;
    if (dec_active && !dec_ran_r1 && !defer_weak_dec_after_dual) {
        if (run_decoupled_r1(/*generous_v29=*/false)) return true;
    }

    // Helper for Round-1 Red-Black GBFS (promoted ahead of dual-bfws/f5-bfws under v0.29
    // when 1-bfws hit its expansion cap at root_g_count, initial stalled at root_g_count,
    // and RB has non-invertible black variables!).
    bool rb_ran_r1 = false;
    auto run_rb_r1 = [&](bool promoted_v29) -> bool {
        if (!probes.red_black || rb_ran_r1) return false;
        guard.check_periodic(true, true);
        const double now_rb = guard.elapsed_sec();
        const double rb_max_end =
            use_v26_r1 ? std::max(now_rb, hard_end - (r1_type + r1_classic + r1_tail))
                       : (avail_end - classic_reserve - type_la_reserve);
        const double rem_rb = rb_max_end - now_rb;
        const double rem_rb_entry =
            (!use_v26_r1 && probes.v22_portfolio && dec_strong && return_by > 0.0)
                ? std::max(rem_rb, std::min(2.5, avail_end - classic_reserve - now_rb))
                : rem_rb;
        const double min_rb_entry =
            (probes.v24_rb_ce && active_task.operators.size() > 100000ULL) ? 1.0 : 0.3;
        if (rem_rb_entry <= min_rb_entry) return false;
        if (!rb_engine) {
            TaskSymmetry* sym_ptr = (symmetry && symmetry->is_active()) ? &(*symmetry) : nullptr;
            rb_engine.emplace(active_task, fdr, sg, sym_ptr, lm_graph, guard, nogoods,
                              probes.rb_v18, potentials, acyclic_deadends,
                              probes.v23_bfws_rb_dec, probes.v24_rb_ce, probes.v25_rb_ce,
                              por_oneshot, probes.v26_heur_deadends, probes.v26_budget_inv,
                              probes.v28_plateau_mem, probes.v29_search_sched,
                              probes.v30_bfws_sched);
        }
        if (!rb_engine->is_active()) {
            rb_known_inactive = true;
            return false;
        }
        if (promoted_v29 && rb_engine->num_non_inv_black_vars() <= 0) {
            return false;
        }
        rb_ran_r1 = true;
        ++res.restarts;
        RedBlackOptions ro;
        ro.use_landmarks = !probes.rb_no_lm;
        ro.use_lookahead = probes.rb_lookahead;
        ro.use_dynamic_potentials = use_dyn_pot;
        ro.use_v22_rb = probes.v22_portfolio;
        ro.use_v23_rb = probes.v23_bfws_rb_dec;
        ro.use_v24_rb = probes.v24_rb_ce;
        ro.use_v24_chains = probes.v24_chains_rpg;
        ro.use_v25_rb = probes.v25_rb_ce;
        ro.use_v26_por_mem = probes.v26_por_mem;
        ro.use_v26_heur = probes.v26_heur_deadends;
        ro.use_v27_mem_nov = probes.v27_mem_nov;
        ro.use_v28_rb = probes.v28_plateau_mem;
        ro.use_v29_rb = probes.v29_search_sched;
        ro.use_v30_rb = probes.v30_bfws_sched;
        ro.orbit_sym = orbit_sym;
        if (promoted_v29) {
            ro.deadline_sec = std::min(rb_max_end, now_rb + 6.0);
            ro.extend_deadline_sec = std::min(rb_max_end, now_rb + 12.0);
            ro.win_deadline_sec =
                (eff_paused_goals >= 0) ? std::min(r1_win_ceil, now_rb + 22.0)
                                        : ro.extend_deadline_sec;
            ro.stall_sec = 2.5;
        } else if (use_v26_r1) {
            ro.deadline_sec = std::min(rb_max_end, now_rb + 2.5);
            ro.extend_deadline_sec = std::min(rb_max_end, now_rb + 5.5);
            ro.win_deadline_sec =
                (eff_paused_goals >= 0) ? std::min(r1_win_ceil, now_rb + 18.0)
                                        : ro.extend_deadline_sec;
            ro.stall_sec = 1.8;
        } else {
            const double rb_base =
                (return_by > 0.0)
                    ? std::min(2.5,
                               probes.v22_portfolio
                                   ? std::max(rem_rb, std::min(2.5, avail_end - classic_reserve - now_rb))
                                   : rem_rb)
                    : std::min(10.0, rem_rb * 0.45);
            const double rb_ext_cap =
                (probes.v22_portfolio && rem_rb >= 2.0) ? rem_rb : (avail_end - classic_reserve - now_rb);
            const double rb_ext = (return_by > 0.0)
                                      ? std::min(5.0, probes.v22_portfolio ? rb_ext_cap : (avail_end - now_rb))
                                      : std::min(14.0, rem_rb * 0.65);
            ro.deadline_sec = now_rb + rb_base;
            ro.extend_deadline_sec = now_rb + rb_ext;
            ro.win_deadline_sec =
                (probes.v22_portfolio && eff_paused_goals >= 0)
                    ? std::min(total_lim - 4.0, now_rb + std::min(32.0, (total_lim - now_rb) * 0.72))
                    : ro.extend_deadline_sec;
            ro.stall_sec = (return_by > 0.0) ? std::min(1.8, rb_base * 0.65) : 4.0;
        }
        ro.paused_goals = eff_paused_goals;
        ro.paused_lm = eff_paused_lm;
        ro.max_bytes = probe_mem_cap;
        ro.trace = probes.trace;
        ro.phase_name = "rb-gbfs";
        int rb_bg = -1, rb_blm = -1;
        if (rb_engine->run(ws0, ro, res, &rb_bg, &rb_blm)) return true;
        if (probes.v28_plateau_mem) {
            record_phase_progress(LP_REDBLACK, rb_bg, rb_blm,
                                  std::numeric_limits<float>::infinity());
        }
        return false;
    };

    if (probes.v29_search_sched && probes.red_black && !rb_known_inactive &&
        bfws1_hit_exp_cap && root_g_count > 0 &&
        bfws1_best_goals == root_g_count && eff_paused_goals == root_g_count &&
        active_task.operators.size() <= 450000ULL) {
        if (run_rb_r1(/*promoted_v29=*/true)) return true;
    }

    // 3. Dual-BFWS Stage C: Complete Dual-BFWS (when w=2 exhausted)
    //    & Informed BFWS(f_5) with progress/win extensions.
    if (probes.bfws) {
        guard.check_periodic(true, true);
        const double t3 = guard.elapsed_sec();
        const double rb_tail = (probes.red_black && return_by <= 0.0)
                                   ? std::min(8.0, std::max(0.0, (avail_end - t3) * 0.25))
                                   : rb_reserve;
        const double tl_tail = ((probes.type_based || probes.lookahead) && return_by <= 0.0)
                                   ? std::min(8.0, std::max(0.0, (avail_end - t3) * 0.20))
                                   : type_la_reserve;
        const double f5_cap =
            use_v26_r1 ? std::max(t3, hard_end - (r1_rb + r1_type + r1_classic + r1_tail))
                       : (avail_end - classic_reserve - tl_tail - rb_tail);
        const double f5_end =
            use_v26_r1 ? std::min(f5_cap, t3 + 6.5)
                       : std::min(f5_cap, t3 + (dec_strong ? 4.5 : 8.5));
        if (f5_end > t3 + 0.15) {
            auto& bfws_ref = ensure_bfws_alt();
            const bool bfws2_near_goal =
                probes.v25_bfws_portfolio && bfws2_best_g > 0 && bfws2_best_g < root_g_count &&
                bfws2_best_g <= 2 && bfws2_best_g * 4 <= root_g_count;
            const bool std_dual_trigger =
                bfws2_exhausted || bfws2_lm_exhausted || bfws2_near_goal;
            const bool v26_low_goal_dual =
                probes.v26_heur_deadends && root_g_count <= 2 &&
                (!lm_graph.is_active() || lm_graph.num_landmarks() <= root_g_count + 1) &&
                !bfws2_exhausted;
            const bool dual_low_goal_only = v26_low_goal_dual && !std_dual_trigger;
            const bool large_op_low_goal_dual =
                dual_low_goal_only && active_task.operators.size() > 100000ULL;
            bool dual_ran = false;
            if (probes.v23_bfws_rb_dec && (std_dual_trigger || v26_low_goal_dual)) {
                const bool both_w2_exhausted = bfws2_exhausted && bfws2_lm_exhausted;
                const bool fast_both_w2_exhausted =
                    probes.v29_search_sched && both_w2_exhausted &&
                    bfws2_dur < 5.0 && bfws2_lm_dur < 5.0 &&
                    eff_paused_goals >= root_g_count &&
                    (bfws2_best_g < 0 || bfws2_best_g >= root_g_count);
                const double dual_base_v26 =
                    fast_both_w2_exhausted
                        ? 16.0
                        : (large_op_low_goal_dual ? 8.0 : (dual_low_goal_only ? 5.0 : 4.5));
                const double dual_ext_v26 =
                    fast_both_w2_exhausted
                        ? 20.0
                        : (large_op_low_goal_dual ? 13.0 : (dual_low_goal_only ? 8.5 : 7.5));
                const double dual_win_v26 =
                    fast_both_w2_exhausted ? 24.0 : (large_op_low_goal_dual ? 15.0 : 12.0);
                const double dual_ceil_v26 =
                    fast_both_w2_exhausted ? std::max(f5_cap, r1_bfws_win_ceil) : f5_cap;
                const double dual_base_ceil =
                    probes.v30_bfws_sched
                        ? std::max(t3, dual_ceil_v26 - 3.5 * r1_scale)
                        : dual_ceil_v26;
                const double dual_end =
                    use_v26_r1
                        ? std::min(dual_base_ceil, t3 + dual_base_v26)
                        : (fast_both_w2_exhausted
                               ? std::min(dual_ceil_v26, t3 + 16.0)
                               : (dual_low_goal_only
                                      ? std::min(f5_cap,
                                                 t3 + (large_op_low_goal_dual
                                                           ? 8.0
                                                           : std::min(5.0, (f5_end - t3) * 0.55)))
                                      : (bfws2_near_goal
                                             ? (t3 + std::min(7.5, (f5_end - t3) * 0.65))
                                             : ((probes.v24_portfolio && both_w2_exhausted)
                                                    ? (t3 + std::min(6.5, (f5_end - t3) * 0.65))
                                                    : (t3 + std::min(4.0, (f5_end - t3) * 0.45))))));
                if (dual_end > t3 + 0.15) {
                    dual_ran = true;
                    ++res.restarts;
                    BfwsOptions o;
                    o.max_width = 2;
                    o.prune_above_width = false;
                    o.use_landmarks = !probes.bfws_no_lm;
                    o.use_hff_partition = false;
                    o.deadline_sec = dual_end;
                    if (use_v26_r1) {
                        o.extend_deadline_sec = std::min(dual_base_ceil, t3 + dual_ext_v26);
                        o.progress_grace_sec = 0.85;
                        if (eff_paused_goals >= 0) {
                            o.paused_goals = eff_paused_goals;
                            o.paused_lm = eff_paused_lm;
                            const double dual_win_cap =
                                probes.v30_bfws_sched ? std::max(dual_ceil_v26, r1_win_ceil)
                                                      : dual_ceil_v26;
                            const double dual_win_dur =
                                probes.v30_bfws_sched ? std::max(dual_win_v26, 18.0) : dual_win_v26;
                            o.win_deadline_sec = std::min(dual_win_cap, t3 + dual_win_dur);
                        }
                    } else if (probes.v24_portfolio && eff_paused_goals >= 0) {
                        o.extend_deadline_sec =
                            std::min(f5_cap, t3 + (large_op_low_goal_dual ? 13.0 : 10.0));
                        o.paused_goals = eff_paused_goals;
                        o.paused_lm = eff_paused_lm;
                        o.win_deadline_sec =
                            std::min(f5_cap, t3 + std::min(18.0, (total_lim - t3) * 0.45));
                        o.progress_grace_sec = 0.85;
                    } else if (bfws2_near_goal || dual_low_goal_only) {
                        o.extend_deadline_sec =
                            std::min(f5_cap, t3 + (large_op_low_goal_dual ? 13.0 : 10.0));
                        o.progress_grace_sec = 0.85;
                    }
                    o.max_bytes = probe_mem_cap;
                    o.use_dynamic_potentials = use_dyn_pot;
                    apply_v23_bfws_opts(o);
                    o.trace = probes.trace;
                    o.phase_name = "dual-bfws";
                    int dual_bg = -1, dual_blm = -1;
                    if (bfws_ref.run(ws0, o, res, &dual_bg, &dual_blm)) return true;
                    if (probes.v28_plateau_mem) {
                        record_phase_progress(LP_BFWS, dual_bg, dual_blm,
                                              std::numeric_limits<float>::infinity());
                        if (!bfws_ref.last_best_prefix().empty() &&
                            !bfws_ref.last_best_packed().empty()) {
                            record_saved_frontier(
                                dual_bg, dual_blm, std::numeric_limits<float>::infinity(),
                                bfws_ref.last_best_packed().data(),
                                static_cast<int>(bfws_ref.last_best_packed().size()),
                                bfws_ref.last_best_prefix());
                        }
                    }
                }
            }
            const double t3b = guard.elapsed_sec();
            const double f5_end_eff =
                use_v26_r1
                    ? (probes.v30_bfws_sched
                           ? std::min(f5_cap, t3b + (dual_ran ? 4.5 : 6.5))
                           : (dual_ran ? std::min({f5_cap, t3 + 8.0, t3b + 6.5})
                                       : std::min(f5_cap, t3b + 6.5)))
                    : (probes.v27_portfolio
                           ? std::min(f5_cap, t3b + (dec_strong ? 4.5 : 8.5))
                           : f5_end);
            if (f5_end_eff > t3b + 0.15) {
                ++res.restarts;
                BfwsOptions o;
                o.max_width = 2;
                o.prune_above_width = false;
                o.use_landmarks = !probes.bfws_no_lm;
                o.use_hff_partition = true;
                o.deadline_sec = f5_end_eff;
                if (use_v26_r1) {
                    o.extend_deadline_sec =
                        probes.v30_bfws_sched
                            ? std::min(f5_cap, t3b + (dual_ran ? 7.5 : 10.0))
                            : (dual_ran ? std::min({f5_cap, t3 + 11.5, t3b + 10.0})
                                        : std::min(f5_cap, t3b + 10.0));
                    o.progress_grace_sec = 0.85;
                    if (eff_paused_goals >= 0) {
                        o.paused_goals = eff_paused_goals;
                        o.paused_lm = eff_paused_lm;
                        o.win_deadline_sec =
                            probes.v30_bfws_sched
                                ? std::min(std::max(f5_cap, r1_win_ceil), t3b + 18.0)
                                : (dual_ran ? std::min(f5_cap, t3 + 15.0)
                                            : std::min(f5_cap, t3b + 16.0));
                    }
                } else if (probes.v24_portfolio && eff_paused_goals >= 0) {
                    o.extend_deadline_sec = std::min(f5_cap, t3b + 12.0);
                    o.paused_goals = eff_paused_goals;
                    o.paused_lm = eff_paused_lm;
                    o.win_deadline_sec =
                        std::min(f5_cap, t3b + std::min(20.0, (total_lim - t3b) * 0.50));
                    o.progress_grace_sec = 0.85;
                }
                o.max_bytes = probe_mem_cap;
                o.use_dynamic_potentials = use_dyn_pot;
                apply_v23_bfws_opts(o);
                o.trace = probes.trace;
                o.phase_name = "f5-bfws";
                int f5_bg = -1, f5_blm = -1;
                if (bfws_ref.run(ws0, o, res, &f5_bg, &f5_blm)) return true;
                if (probes.v28_plateau_mem) {
                    record_phase_progress(LP_BFWS, f5_bg, f5_blm,
                                          std::numeric_limits<float>::infinity());
                    if (!bfws_ref.last_best_prefix().empty() &&
                        !bfws_ref.last_best_packed().empty()) {
                        record_saved_frontier(
                            f5_bg, f5_blm, std::numeric_limits<float>::infinity(),
                            bfws_ref.last_best_packed().data(),
                            static_cast<int>(bfws_ref.last_best_packed().size()),
                            bfws_ref.last_best_prefix());
                    }
                }
            }
        }
    }

    // Deferred weak mobility decoupled run (when 2-bfws-lm already beat paused under v0.30)
    if (defer_weak_dec_after_dual && dec_active && !dec_ran_r1) {
        if (run_decoupled_r1(/*generous_v29=*/false)) return true;
    }

    // 4. Mercury-style Red-Black Partial Delete-Relaxation GBFS + Concrete Lookahead
    if (probes.red_black && !rb_ran_r1) {
        if (run_rb_r1(/*promoted_v29=*/false)) return true;
    }

    // 5. Dedicated Maidu-style Type-Based ([h_FF, g]) + Progress-Reset Novelty + YAHSP Lookahead probe
    bool type_la_overran = false;
    if (probes.type_based || probes.lookahead) {
        guard.check_periodic(true, true);
        const double t_tl = guard.elapsed_sec();
        if (use_v26_r1) {
            const double tl_ceil = std::max(t_tl, hard_end - (r1_classic + r1_tail));
            if (tl_ceil > t_tl + 0.25) {
                ++res.restarts;
                const double tl_base_end = std::min(tl_ceil, t_tl + 5.0);
                const double tl_pat = 6.0;
                const double tl_ext = std::min(3.5, std::max(0.0, tl_ceil - tl_base_end));
                if (run_phase(SearchPhase::TypeLookahead, false, std::chrono::steady_clock::now(),
                              res, tl_base_end, tl_pat, tl_ext)) {
                    return true;
                }
            }
        } else {
            const double tl_end = (return_by > 0.0) ? (avail_end - classic_reserve) : avail_end;
            if (tl_end > t_tl + 0.25) {
                ++res.restarts;
                const double r2_pat =
                    probes.v26_budget_inv
                        ? std::min(30.0, std::max(8.0, (tl_end - t_tl) * 0.15))
                        : 0.0;
                if (run_phase(SearchPhase::TypeLookahead, false, std::chrono::steady_clock::now(),
                              res, return_by > 0.0 ? tl_end : 0.0, r2_pat)) {
                    return true;
                }
                type_la_overran = (return_by > 0.0 && guard.elapsed_sec() >= return_by);
            }
        }
    }

    for (auto phase : {SearchPhase::FactNovelty, SearchPhase::Layered,
                       SearchPhase::LmFreeDiverse, SearchPhase::Diversified}) {
        if (phase == SearchPhase::LmFreeDiverse &&
            (!probes.v27_portfolio || !lm_graph.is_active())) {
            continue;
        }
        if (phase == SearchPhase::Diversified && (!probes.diversify || (!use_v26_r1 && return_by <= 0))) {
            break;
        }
        if (start_with_facts && phase == SearchPhase::FactNovelty) continue;
        guard.check_periodic(true, true);
        const bool use_fact_nov =
            (phase != SearchPhase::Diversified && phase != SearchPhase::LmFreeDiverse);
        if (use_v26_r1) {
            const double now_c = guard.elapsed_sec();
            const double stage6_ceil =
                (return_by > 0.0) ? std::max(avail_start, hard_end - r1_tail) : (hard_end - 1.0);
            if (now_c >= stage6_ceil) break;
            const double s6_rem = std::max(0.0, stage6_ceil - now_c);
            if (phase == SearchPhase::LmFreeDiverse && s6_rem < 1.5) continue;
            const double remaining_phases_reserve =
                (phase == SearchPhase::FactNovelty)
                    ? std::min(1.5, s6_rem * 0.45)
                    : ((probes.v27_portfolio && phase == SearchPhase::Layered &&
                        lm_graph.is_active() && s6_rem >= 3.0)
                           ? 1.5
                           : 0.0);
            const double phase_ceil = std::max(now_c, stage6_ceil - remaining_phases_reserve);
            const double phase_return_by = std::min(phase_ceil, now_c + 2.5);
            if (phase_return_by <= now_c + 0.25) continue;
            const double phase_pat = 4.5;
            const double phase_ext = std::min(2.5, std::max(0.0, phase_ceil - phase_return_by));
            ++res.restarts;
            if (run_phase(phase, use_fact_nov,
                          std::chrono::steady_clock::now(), res, phase_return_by,
                          phase_pat, phase_ext, round, 0ULL)) {
                return true;
            }
        } else {
            double phase_return_by = return_by;
            if (return_by > 0 && guard.elapsed_sec() >= return_by) {
                const double now_c = guard.elapsed_sec();
                if (phase == SearchPhase::Layered &&
                    type_la_overran && classic_reserve > 0.25 &&
                    now_c + classic_reserve < total_lim - 6.0) {
                    phase_return_by = now_c + classic_reserve;
                } else {
                    continue;
                }
            }
            const double r2_pat =
                probes.v26_budget_inv
                    ? std::min(20.0, std::max(5.0, (avail_end - guard.elapsed_sec()) * 0.12))
                    : 0.0;
            ++res.restarts;
            if (run_phase(phase, use_fact_nov,
                          std::chrono::steady_clock::now(), res, phase_return_by, r2_pat,
                          -1.0, round, 0ULL)) {
                return true;
            }
        }
    }
    if (round == 1) round1_done = true;
    return false;
}

bool SearchContext::alternatives_long_round(SearchResult& res,
                                            int round,
                                            double mult,
                                            std::uint64_t rseed,
                                            double round_end_override) {
    const double total_lim = (guard.time_limit_sec() > 0.0) ? guard.time_limit_sec() : 60.0;
    const double raw_hard_end = (total_lim > 8.0) ? (total_lim - 2.0) : (total_lim * 0.85);
    const double hard_end =
        (round_end_override > 0.0) ? std::min(raw_hard_end, round_end_override) : raw_hard_end;
    const std::size_t mem_lim =
        (guard.memory_limit_mb() > 0) ? (guard.memory_limit_mb() * 1024ULL * 1024ULL) : (4096ULL << 20);

    auto compute_probe_mem_cap = [&]() -> std::size_t {
#if defined(__GLIBC__)
        malloc_trim(0);
#endif
        return compute_probe_mem_cap_impl(
            mem_lim, guard.current_rss_bytes(), guard.current_vsize_bytes(),
            guard.memory_limit_mb() > 0, probes.v29_search_sched, probes.v28_plateau_mem, true);
    };

    const bool v28_long_horizon = probes.v28_plateau_mem && total_lim > 120.0;
    auto compute_v28_slice = [&](int lp_id, double rem, double legacy_frac,
                                 double legacy_base) -> double {
        if (!v28_long_horizon) {
            return std::min(rem * legacy_frac, legacy_base * mult);
        }
        if (rem <= 0.5) return 0.0;
        const double esc_base =
            (round <= 2) ? 35.0 : ((round == 3) ? 75.0 : ((round == 4) ? 150.0 : 225.0));
        const bool is_champ = (lp_id == champion_phase);
        const double raw = is_champ ? (esc_base * 2.0) : esc_base;
        const double max_cap = is_champ ? 450.0 : 225.0;
        const double share_cap = is_champ ? std::max(75.0, rem * 0.45) : std::max(35.0, rem * 0.30);
        return std::min({rem, max_cap, std::min(raw, share_cap)});
    };

    const bool has_paused = (paused.goals >= 0);
    const int eff_paused_goals = has_paused ? paused.goals : -1;
    const int eff_paused_lm = (has_paused && lm_graph.is_active()) ? paused.landmarks : -1;
    const bool run_b2_lm_global = probes.bfws2_lm && !probes.bfws_no_lm && lm_graph.is_active();
    const bool skip_b1_single_goal =
        root_g_count == 1 && run_b2_lm_global && lm_graph.num_landmarks() >= 8;

    bool has_rec_ax_alt = false;
    for (bool rec : active_task.stratum_is_recursive) {
        if (rec) {
            has_rec_ax_alt = true;
            break;
        }
    }

    if (probes.trace) {
        std::cerr << "v27_long_round=" << round << " mult=" << mult
                  << " champ=" << champion_phase
                  << " saved_f=" << best_frontier_states.size()
                  << " elapsed=" << guard.elapsed_sec()
                  << " rem=" << std::max(0.0, hard_end - guard.elapsed_sec()) << '\n';
    }

    // 1. Recursive-axiom compact LM-only probe with geometrically scaled slice.
    if (probes.v24_axioms && has_rec_ax_alt && lm_graph.is_active() &&
        (active_task.num_facts > 5000 || (probes.v25_axioms_mem && active_task.num_facts > 500))) {
        guard.check_periodic(true, true);
        const double t_ax = guard.elapsed_sec();
        const double rem = std::max(0.0, hard_end - t_ax);
        if (rem > 1.0) {
            const double slice = std::min(rem * 0.35, 30.0 * mult);
            const double base_dl = std::min(hard_end, t_ax + slice);
            const double ext_dl = std::min(hard_end, t_ax + std::min(rem * 0.65, slice * 2.0));
            ++res.restarts;
            if (run_lm_only_axiom_probe(res, base_dl, ext_dl, compute_probe_mem_cap())) {
                return true;
            }
#if defined(__GLIBC__)
            malloc_trim(0);
#endif
        }
    }

    // 1b. v28 Deep-Horizon Complete Phase for small-fact (<1000 facts) or Round 3+ / >35% elapsed:
    //     grants a generous patience-free slice so unsolvable spaces (e.g. miconic-fulladl)
    //     can actually exhaust and deep basins can complete without being wiped every 120s!
    //     v0.29: run at most ONCE across the entire search, and NEVER ahead of a superior BFWS/RB
    //     champion or when 2-bfws already exhausted (where complete dual-bfws exhausts 9x faster!).
    const int init_best_g_1b =
        (phase_best_goals[LP_INITIAL] < std::numeric_limits<int>::max())
            ? phase_best_goals[LP_INITIAL]
            : ((eff_paused_goals >= 0) ? eff_paused_goals : root_g_count);
    const int bfws_best_g_1b = phase_best_goals[LP_BFWS];
    const bool init_lags_bfws_1b =
        (bfws_best_g_1b < std::numeric_limits<int>::max() &&
         init_best_g_1b > 0 && bfws_best_g_1b * 2 <= init_best_g_1b);
    const bool allow_bfws2_exh_skip_1b =
        !probes.v30_bfws_sched ||
        (active_task.num_base_facts <= 2000 && active_task.operators.size() <= 100000ULL);
    const bool v29_skip_1b =
        probes.v29_search_sched &&
        (deep_horizon_complete_ran ||
         init_lags_bfws_1b ||
         champion_phase == LP_REDBLACK ||
         (allow_bfws2_exh_skip_1b &&
          (bfws2_exhausted_cached || bfws2_lm_exhausted_cached)));
    if (!v29_skip_1b && v28_long_horizon && round_end_override <= 0.0 &&
        ((active_task.num_base_facts > 0 && active_task.num_base_facts < 1000 && round >= 2) ||
         round >= 3 || guard.elapsed_sec() > 0.35 * total_lim)) {
        guard.check_periodic(true, true);
        const double t_dh = guard.elapsed_sec();
        const double rem_dh = std::max(0.0, hard_end - t_dh);
        if (rem_dh > 20.0) {
            const bool small_fact_complete =
                (active_task.num_base_facts > 0 && active_task.num_base_facts < 1000);
            const double dh_frac = small_fact_complete ? 0.55 : 0.45;
            const double dh_slice = std::min(rem_dh * dh_frac, 450.0);
            if (dh_slice >= 20.0) {
                deep_horizon_complete_ran = true;
                ++res.restarts;
                const double dh_end = std::min(hard_end, t_dh + dh_slice);
                if (run_phase(SearchPhase::Default, start_with_facts,
                              std::chrono::steady_clock::now(), res, dh_end,
                              /*patience_override_arg=*/1e9, /*max_extend_sec=*/0.0,
                              round, /*round_seed=*/0ULL, /*deep_complete_phase=*/true)) {
                    return true;
                }
#if defined(__GLIBC__)
                malloc_trim(0);
#endif
            }
        }
    }

    // 2. Width-Based Family (2-bfws, 2-bfws-lm, complete dual-bfws, f5-bfws),
    //    with progress/win extensions enabled, dynamic potentials, and round-seeded diversification.
    if (probes.bfws && guard.elapsed_sec() < hard_end - 1.0) {
        guard.check_periodic(true, true);
        if (!bfws_engine) {
            TaskSymmetry* sym_ptr = (symmetry && symmetry->is_active()) ? &(*symmetry) : nullptr;
            Heuristic* sh_ptr =
                (probes.v24_chains_rpg && shared_heuristic) ? &(*shared_heuristic) : nullptr;
            bfws_engine.emplace(active_task, fdr, sg, sym_ptr, lm_graph, guard, nogoods,
                                probes.v20_dred_axioms, probes.v20_bfws_axiom_rpg, potentials,
                                acyclic_deadends, probes.v23_rpg_dom, probes.v23_axioms,
                                probes.v24_chains_rpg, sh_ptr, freeze_deadends,
                                probes.v25_bfws_portfolio, por_oneshot);
        }
        auto& bfws_ref = *bfws_engine;
        const std::size_t bfws_mem_cap = compute_probe_mem_cap();
        auto make_bfws_opts = [&](const char* pname, double now_t, double base_dur) -> BfwsOptions {
            BfwsOptions o;
            o.use_v22_hygiene = probes.v22_hygiene;
            o.use_v22_bfws = probes.v22_portfolio;
            o.use_v23_bfws = probes.v23_bfws_rb_dec;
            o.use_v23_axioms = probes.v23_axioms;
            o.use_v23_rpg_dom = probes.v23_rpg_dom;
            o.use_v23_potentials = probes.v23_potentials;
            o.use_v23_hygiene = probes.v23_hygiene;
            o.use_v24_chains = probes.v24_chains_rpg;
            o.use_v24_axioms = probes.v24_axioms;
            o.use_v24_portfolio = probes.v24_portfolio;
            o.use_v25_bfws = probes.v25_bfws_portfolio;
            o.use_v26_heur = probes.v26_heur_deadends;
            o.use_v26_budget = probes.v26_budget_inv;
            o.use_v27_mem_nov = probes.v27_mem_nov;
            o.use_v28_plateau = probes.v28_plateau_mem;
            o.use_v29_bfws = probes.v29_search_sched;
            o.use_v30_bfws = probes.v30_bfws_sched;
            o.op_seed = (round >= 3) ? rseed : 0ULL;
            o.max_r_recomputes = std::min(2048, static_cast<int>(256.0 * mult));
            o.use_dynamic_potentials = (round >= 2);
            o.orbit_sym = orbit_sym;
            o.deadline_sec = std::min(hard_end, now_t + base_dur);
            o.extend_deadline_sec = std::min(hard_end, now_t + base_dur * 2.0);
            if (eff_paused_goals >= 0) {
                o.paused_goals = eff_paused_goals;
                o.paused_lm = eff_paused_lm;
                o.win_deadline_sec = std::min(hard_end, now_t + base_dur * 2.5);
            } else {
                o.win_deadline_sec = o.extend_deadline_sec;
            }
            o.progress_grace_sec = std::min(12.0, 2.0 * mult);
            o.max_bytes = bfws_mem_cap;
            o.trace = probes.trace;
            o.phase_name = pname;
            return o;
        };
        auto note_bfws_run = [&](int bg, int blm) {
            if (!probes.v28_plateau_mem) return;
            record_phase_progress(LP_BFWS, bg, blm, std::numeric_limits<float>::infinity());
            if (!bfws_ref.last_best_prefix().empty() && !bfws_ref.last_best_packed().empty()) {
                record_saved_frontier(bg, blm, std::numeric_limits<float>::infinity(),
                                      bfws_ref.last_best_packed().data(),
                                      static_cast<int>(bfws_ref.last_best_packed().size()),
                                      bfws_ref.last_best_prefix());
            }
        };

        // 2.0. Bounded Round-2+ 1-bfws burst whenever Round-2 h^2 just completed OR
        //      1-bfws stopped near-goal (<= 2 goals left) without exhausting.
        const bool run_r2_bfws1 =
            probes.v29_search_sched &&
            (h2_r2_just_completed ||
             (!bfws1_exhausted && bfws1_best_goals >= 0 && bfws1_best_goals <= 2));
        if (run_r2_bfws1) {
            const bool was_h2_r2 = h2_r2_just_completed;
            h2_r2_just_completed = false;
            guard.check_periodic(true, true);
            const double now = guard.elapsed_sec();
            const double rem = std::max(0.0, hard_end - now);
            const double base = std::min(rem * 0.12, was_h2_r2 ? 12.0 : 8.0);
            if (base > 0.25) {
                ++res.restarts;
                BfwsOptions o = make_bfws_opts("1-bfws", now, base);
                o.max_width = 1;
                o.prune_above_width = true;
                o.use_landmarks =
                    probes.v24_portfolio && !probes.bfws_no_lm && lm_graph.is_active() &&
                    root_g_count <= 4 && lm_graph.num_landmarks() >= 8 * std::max(1, root_g_count);
                o.use_hff_partition = false;
                o.extend_deadline_sec = std::min(hard_end, now + base * 1.8);
                o.win_deadline_sec = std::min(hard_end, now + base * 2.2);
                int bg = -1, blm = -1;
                bool ex = false;
                if (bfws_ref.run(ws0, o, res, &bg, &blm, &ex)) return true;
                if (ex) bfws1_exhausted = true;
                if (bg >= 0 && (bfws1_best_goals < 0 || bg < bfws1_best_goals)) {
                    bfws1_best_goals = bg;
                }
                note_bfws_run(bg, blm);
            }
        }

        // 2a. 2-bfws (skip when single-goal with rich landmarks OR exhausted with no new nogoods)
        const bool skip_b1_exhausted_cached =
            probes.v28_plateau_mem && bfws2_exhausted_cached &&
            (current_ng_count() <= bfws2_exhausted_ng_count);
        if (!skip_b1_single_goal && !skip_b1_exhausted_cached) {
            guard.check_periodic(true, true);
            const double now = guard.elapsed_sec();
            const double rem = std::max(0.0, hard_end - now);
            const double base =
                v28_long_horizon ? (compute_v28_slice(LP_BFWS, rem, 0.16, 18.0) * 0.5)
                                 : std::min(rem * 0.16, 18.0 * mult);
            if (base > 0.25) {
                ++res.restarts;
                BfwsOptions o = make_bfws_opts("2-bfws", now, base);
                o.max_width = 2;
                o.prune_above_width = true;
                o.use_landmarks = false;
                o.use_hff_partition = false;
                int bg = -1, blm = -1;
                bool ex = false;
                if (bfws_ref.run(ws0, o, res, &bg, &blm, &ex)) return true;
                if (probes.v28_plateau_mem) {
                    if (ex) {
                        bfws2_exhausted_cached = true;
                        bfws2_exhausted_ng_count = current_ng_count();
                    } else {
                        bfws2_exhausted_cached = false;
                    }
                    note_bfws_run(bg, blm);
                }
            }
        }
        // 2b. 2-bfws-lm (skip if exhausted with no new nogoods)
        const bool skip_b2_exhausted_cached =
            probes.v28_plateau_mem && bfws2_lm_exhausted_cached &&
            (current_ng_count() <= bfws2_lm_exhausted_ng_count);
        if (run_b2_lm_global && !skip_b2_exhausted_cached) {
            guard.check_periodic(true, true);
            const double now = guard.elapsed_sec();
            const double rem = std::max(0.0, hard_end - now);
            const double base =
                v28_long_horizon ? (compute_v28_slice(LP_BFWS, rem, 0.16, 18.0) * 0.5)
                                 : std::min(rem * 0.16, 18.0 * mult);
            if (base > 0.25) {
                ++res.restarts;
                BfwsOptions o = make_bfws_opts("2-bfws-lm", now, base);
                o.max_width = 2;
                o.prune_above_width = true;
                o.use_landmarks = true;
                o.use_hff_partition = false;
                int bg = -1, blm = -1;
                bool ex = false;
                if (bfws_ref.run(ws0, o, res, &bg, &blm, &ex)) return true;
                if (probes.v28_plateau_mem) {
                    if (ex) {
                        bfws2_lm_exhausted_cached = true;
                        bfws2_lm_exhausted_ng_count = current_ng_count();
                    } else {
                        bfws2_lm_exhausted_cached = false;
                    }
                    note_bfws_run(bg, blm);
                }
            }
        }
        // 2c. Complete dual-bfws
        {
            guard.check_periodic(true, true);
            const double now = guard.elapsed_sec();
            const double rem = std::max(0.0, hard_end - now);
            const double base =
                v28_long_horizon ? (compute_v28_slice(LP_BFWS, rem, 0.16, 18.0) * 0.55)
                                 : std::min(rem * 0.16, 18.0 * mult);
            if (base > 0.25) {
                ++res.restarts;
                BfwsOptions o = make_bfws_opts("dual-bfws", now, base);
                o.max_width = 2;
                o.prune_above_width = false;
                o.use_landmarks = !probes.bfws_no_lm;
                o.use_hff_partition = false;
                int bg = -1, blm = -1;
                if (bfws_ref.run(ws0, o, res, &bg, &blm)) return true;
                note_bfws_run(bg, blm);
            }
        }
        // 2d. Informed f5-bfws (timestamp sampled fresh AFTER dual-bfws!)
        {
            guard.check_periodic(true, true);
            const double t3b = guard.elapsed_sec();
            const double rem = std::max(0.0, hard_end - t3b);
            const double base =
                v28_long_horizon ? (compute_v28_slice(LP_BFWS, rem, 0.16, 18.0) * 0.55)
                                 : std::min(rem * 0.16, 18.0 * mult);
            if (base > 0.25) {
                ++res.restarts;
                BfwsOptions o = make_bfws_opts("f5-bfws", t3b, base);
                o.max_width = 2;
                o.prune_above_width = false;
                o.use_landmarks = !probes.bfws_no_lm;
                o.use_hff_partition = true;
                int bg = -1, blm = -1;
                if (bfws_ref.run(ws0, o, res, &bg, &blm)) return true;
                note_bfws_run(bg, blm);
            }
        }
        bfws_engine.reset();
#if defined(__GLIBC__)
        malloc_trim(0);
#endif
    }

    // 3. Star-Topology Decoupled Search (with Round-2 escalated ctor budget if needed).
    if (probes.decoupled && !dec_known_inactive &&
        !(probes.v28_plateau_mem && dec_degenerate_skip_long) &&
        guard.elapsed_sec() < hard_end - 1.0) {
        guard.check_periodic(true, true);
        const double td0 = guard.elapsed_sec();
        const double rem_d0 = std::max(0.0, hard_end - td0);
        if (rem_d0 > 1.0) {
            if (!dec_engine) {
                const double ctor_b =
                    (!dec_ctor_tried_long)
                        ? std::min(6.0, rem_d0 * 0.02)
                        : (probes.v26_por_mem ? std::min(3.0, std::max(0.5, rem_d0 * 0.02)) : 0.0);
                dec_ctor_tried_long = true;
                dec_engine.emplace(active_task, fdr, lm_graph, guard, probes.multivar_decoupled,
                                   nogoods, potentials, probes.v22_decoupled, probes.v23_bfws_rb_dec,
                                   probes.v24_portfolio, probes.v25_bfws_portfolio,
                                   ctor_b, probes.v26_por_mem, probes.v27_heur_deadends,
                                   probes.v28_plateau_mem, probes.v29_decoupled_rev);
            }
            if (!dec_engine->is_active()) {
                dec_known_inactive = true;
            } else {
                const bool is_degen_1leaf =
                    dec_engine->is_mobility_only() &&
                    (!probes.v29_decoupled_rev ||
                     (dec_engine->leaf_op_compression_ratio() < 0.15 &&
                      !dec_engine->has_reversible_pres_goals() &&
                      !dec_engine->is_symmetric_mobility())) &&
                    dec_engine->num_pure_fork_goals() == 0 &&
                    dec_engine->num_monotone_center_vars() == 0 &&
                    dec_engine->num_sim_leaves() == 0;
                const double td = guard.elapsed_sec();
                const double rem_d = std::max(0.0, hard_end - td);
                double base = compute_v28_slice(LP_DECOUPLED, rem_d, 0.20, 25.0);
                if (probes.v28_plateau_mem && is_degen_1leaf) {
                    base = std::min(base, 8.0);
                }
                if (base > 0.3) {
                    ++res.restarts;
                    DecoupledOptions dopt;
                    dopt.use_landmarks = !probes.decoupled_no_lm;
                    dopt.allow_fork_landmarks =
                        ((round % 2) != 0) ? !probes.v21_decoupled_fork_lm
                                           : probes.v21_decoupled_fork_lm;
                    dopt.use_v21_decoupled = probes.v21_decoupled;
                    dopt.use_v22_decoupled = probes.v22_decoupled;
                    dopt.use_v23_decoupled = probes.v23_bfws_rb_dec;
                    dopt.use_v23_potentials = probes.v23_potentials;
                    dopt.use_v24_decoupled = probes.v24_portfolio;
                    dopt.use_v25_decoupled = probes.v25_bfws_portfolio;
                    dopt.use_v27_dec = probes.v27_heur_deadends;
                    dopt.use_v28_mem = probes.v28_plateau_mem;
                    dopt.use_v29_dec = probes.v29_decoupled_rev;
                    dopt.op_seed = (round >= 3) ? (rseed ^ 0x1111ULL) : 0ULL;
                    dopt.deadline_sec = std::min(hard_end, td + base);
                    dopt.extend_deadline_sec =
                        (probes.v28_plateau_mem && is_degen_1leaf)
                            ? std::min(hard_end, td + 10.0)
                            : std::min(hard_end, td + base * 2.0);
                    dopt.paused_goals = eff_paused_goals;
                    dopt.paused_lm = eff_paused_lm;
                    dopt.win_deadline_sec =
                        (probes.v28_plateau_mem && is_degen_1leaf)
                            ? std::min(hard_end, td + 12.0)
                            : ((eff_paused_goals >= 0) ? std::min(hard_end, td + base * 2.5)
                                                       : dopt.extend_deadline_sec);
                    dopt.stall_sec =
                        (probes.v28_plateau_mem && is_degen_1leaf)
                            ? 4.0
                            : (v28_long_horizon ? std::max(30.0, base * 0.65)
                                                : std::min(45.0, 8.0 * mult));
                    dopt.max_bytes = compute_probe_mem_cap();
                    dopt.trace = probes.trace;
                    dopt.phase_name = "decoupled";
                    if (dec_engine->run(ws0, dopt, res)) return true;
                    if (probes.v28_plateau_mem) {
                        record_phase_progress(LP_DECOUPLED,
                                              v28_dec_detail::last_best_goals(*dec_engine),
                                              v28_dec_detail::last_best_lm(*dec_engine),
                                              std::numeric_limits<float>::infinity());
                        if (is_degen_1leaf &&
                            v28_dec_detail::last_dom_pruned(*dec_engine) == 0ULL &&
                            !v28_dec_detail::last_beat_paused(*dec_engine)) {
                            dec_degenerate_skip_long = true;
                        }
                    }
                }
            }
            dec_engine.reset();
#if defined(__GLIBC__)
            malloc_trim(0);
#endif
        }
    }

    // 4. Red-Black Partial Delete-Relaxation GBFS.
    if (probes.red_black && !rb_known_inactive && guard.elapsed_sec() < hard_end - 1.0) {
        guard.check_periodic(true, true);
        const double tr0 = guard.elapsed_sec();
        const double rem_r0 = std::max(0.0, hard_end - tr0);
        if (rem_r0 > 1.0) {
            if (!rb_engine) {
                TaskSymmetry* sym_ptr = (symmetry && symmetry->is_active()) ? &(*symmetry) : nullptr;
                rb_engine.emplace(active_task, fdr, sg, sym_ptr, lm_graph, guard, nogoods,
                                  probes.rb_v18, potentials, acyclic_deadends,
                                  probes.v23_bfws_rb_dec, probes.v24_rb_ce, probes.v25_rb_ce,
                                  por_oneshot, probes.v26_heur_deadends, probes.v26_budget_inv,
                                  probes.v28_plateau_mem, probes.v29_search_sched,
                                  probes.v30_bfws_sched);
            }
            if (!rb_engine->is_active()) {
                rb_known_inactive = true;
            } else {
                const double tr = guard.elapsed_sec();
                const double rem_r = std::max(0.0, hard_end - tr);
                const double base = compute_v28_slice(LP_REDBLACK, rem_r, 0.18, 22.0);
                if (base > 0.3) {
                    ++res.restarts;
                    RedBlackOptions ro;
                    ro.use_landmarks =
                        (round >= 3) ? ((round % 2 == 0) && !probes.rb_no_lm) : !probes.rb_no_lm;
                    ro.use_lookahead = probes.rb_lookahead;
                    ro.use_dynamic_potentials = true;
                    ro.use_v22_rb = probes.v22_portfolio;
                    ro.use_v23_rb = probes.v23_bfws_rb_dec;
                    ro.use_v24_rb = probes.v24_rb_ce;
                    ro.use_v24_chains = probes.v24_chains_rpg;
                    ro.use_v25_rb = probes.v25_rb_ce;
                    ro.use_v26_por_mem = probes.v26_por_mem;
                    ro.use_v26_heur = probes.v26_heur_deadends;
                    ro.use_v27_mem_nov = probes.v27_mem_nov;
                    ro.use_v28_rb = probes.v28_plateau_mem;
                    ro.use_v29_rb = probes.v29_search_sched;
                    ro.use_v30_rb = probes.v30_bfws_sched;
                    ro.op_seed = (round >= 3) ? (rseed ^ 0x2222ULL) : 0ULL;
                    ro.orbit_sym = orbit_sym;
                    ro.deadline_sec = std::min(hard_end, tr + base);
                    ro.extend_deadline_sec = std::min(hard_end, tr + base * 1.8);
                    ro.paused_goals = eff_paused_goals;
                    ro.paused_lm = eff_paused_lm;
                    ro.win_deadline_sec =
                        (eff_paused_goals >= 0) ? std::min(hard_end, tr + base * 2.2)
                                                : ro.extend_deadline_sec;
                    ro.stall_sec =
                        v28_long_horizon ? std::max(30.0, base * 0.65)
                                         : std::min(40.0, 7.0 * mult);
                    ro.max_bytes = compute_probe_mem_cap();
                    ro.trace = probes.trace;
                    ro.phase_name = "rb-gbfs";
                    int rb_bg = -1, rb_blm = -1;
                    if (rb_engine->run(ws0, ro, res, &rb_bg, &rb_blm)) return true;
                    if (probes.v28_plateau_mem) {
                        record_phase_progress(LP_REDBLACK, rb_bg, rb_blm,
                                              std::numeric_limits<float>::infinity());
                    }
                }
            }
            rb_engine.reset();
#if defined(__GLIBC__)
            malloc_trim(0);
#endif
        }
    }

    // 5. Heuristic-Diverse GBFS Phases (FrontierEscape, TypeLookahead, LmFreeDiverse,
    //    WeightedG, StochasticRestart, LAMA Restart).
    struct LongGbfsSpec {
        SearchPhase phase;
        int lp_id;
        std::uint64_t seed_mix;
        bool active;
    };
    const LongGbfsSpec gbfs_specs[] = {
        {SearchPhase::FrontierEscape, LP_FRONTIER_ESCAPE, 0x8888ULL,
         probes.v28_plateau_mem && !best_frontier_states.empty()},
        {SearchPhase::TypeLookahead, LP_TYPE_LA, 0x7777ULL, probes.type_based || probes.lookahead},
        {SearchPhase::LmFreeDiverse, LP_LM_FREE, 0x3333ULL, lm_graph.is_active()},
        {SearchPhase::WeightedG, LP_WEIGHTED_G, 0x4444ULL, true},
        {SearchPhase::StochasticRestart, LP_STOCHASTIC, 0x5555ULL, true},
        {SearchPhase::Default, LP_LAMA_RESTART, 0x6666ULL, true},
    };
    for (const auto& sp : gbfs_specs) {
        if (!sp.active) continue;
        guard.check_periodic(true, true);
        const double now = guard.elapsed_sec();
        const double rem = std::max(0.0, hard_end - now);
        if (rem <= 0.5) break;
        const double phase_budget = compute_v28_slice(sp.lp_id, rem, 0.18, 25.0);
        if (phase_budget <= 0.25) continue;
        const double patience =
            v28_long_horizon
                ? std::max(35.0, phase_budget * 0.80)
                : std::min(phase_budget * 0.7, 15.0 * mult);
        const double return_by_p = std::min(hard_end, now + phase_budget);
        const double max_ext = std::min(phase_budget, std::max(0.0, hard_end - return_by_p));
        ++res.restarts;
        if (run_phase(sp.phase, start_with_facts, std::chrono::steady_clock::now(), res,
                      return_by_p, patience, max_ext, round, rseed ^ sp.seed_mix, false)) {
            return true;
        }
#if defined(__GLIBC__)
        malloc_trim(0);
#endif
    }

    return false;
}

bool SearchContext::run_phase(SearchPhase phase, bool fact_novelty,
                              std::chrono::steady_clock::time_point search_start,
                              SearchResult& res, double return_by,
                              double patience_override_arg, double max_extend_sec,
                              int round, std::uint64_t round_seed,
                              bool deep_complete_phase) {
    const bool phase_lm_free = (phase == SearchPhase::LmFreeDiverse);
    const bool phase_weighted_g = (phase == SearchPhase::WeightedG);
    const bool phase_stochastic = (phase == SearchPhase::StochasticRestart);
    const bool phase_frontier_escape = (phase == SearchPhase::FrontierEscape);
    const bool phase_incomplete = phase_frontier_escape;
    const bool phase_lama_restart =
        (probes.v27_portfolio && phase == SearchPhase::Default && round >= 2);
    const float wg_weight = (round % 3 == 2) ? 5.0f : ((round % 3 == 0) ? 3.0f : 2.0f);
    res.phase = phase == SearchPhase::Default ? (phase_lama_restart ? "lama-restart" : "initial") :
                phase == SearchPhase::TypeLookahead ? "type-la" :
                phase == SearchPhase::FactNovelty ? "facts" :
                phase == SearchPhase::Layered ? "layers" :
                phase == SearchPhase::LmFreeDiverse ? "lm-free" :
                phase == SearchPhase::WeightedG ? "weighted-g" :
                phase == SearchPhase::StochasticRestart ? "stochastic" :
                phase == SearchPhase::FrontierEscape ? "frontier-esc" : "diversified";
    const bool phase_type_based =
        probes.type_based &&
        (phase == SearchPhase::TypeLookahead || phase_lm_free || phase_stochastic ||
         phase_lama_restart || phase_frontier_escape);
    const bool phase_full_lookahead =
        probes.lookahead &&
        (phase == SearchPhase::TypeLookahead || phase_lm_free || phase_stochastic ||
         phase_frontier_escape);
    const bool phase_slow_lookahead = probes.lookahead && (phase == SearchPhase::Default);
    const bool phase_any_lookahead = phase_full_lookahead || phase_slow_lookahead;
    const bool use_utraps_now =
        (probes.v21_utraps || (probes.v27_portfolio && round >= 2)) && probes.utraps && nogoods;
    const bool has_axioms = active_task.has_axioms();
    bool has_recursive_axioms = false;
    for (bool rec : active_task.stratum_is_recursive) {
        if (rec) {
            has_recursive_axioms = true;
            break;
        }
    }
    FastAxiomEvaluator fast_axioms(active_task, probes.v20_dred_axioms);

    // Optional concrete best-frontier seeding for SearchPhase::FrontierEscape (100% sound prefix replay).
    std::vector<int> seed_prefix_ops;
    double seed_prefix_cost = 0.0;
    WorkingState seed_ws_storage(active_task.num_facts);
    const WorkingState* start_ws_ptr = &ws0;
    if (phase_frontier_escape && !best_frontier_states.empty()) {
        const std::size_t pick_idx =
            static_cast<std::size_t>(frontier_escape_cursor++) % best_frontier_states.size();
        const auto& seed = best_frontier_states[pick_idx];
        if (!seed.prefix_ops.empty()) {
            WorkingState replay_cur = ws0;
            WorkingState replay_nxt(active_task.num_facts);
            std::vector<int> replay_fired;
            bool replay_ok = true;
            double pcost = 0.0;
            for (int op_id : seed.prefix_ops) {
                if (op_id < 0 || static_cast<std::size_t>(op_id) >= active_task.operators.size()) {
                    replay_ok = false;
                    break;
                }
                const auto& op = active_task.operators[static_cast<std::size_t>(op_id)];
                if (!active_task.is_applicable(op, replay_cur)) {
                    replay_ok = false;
                    break;
                }
                active_task.apply(op, replay_cur, replay_nxt, replay_fired);
                if (has_axioms) fast_axioms.evaluate(replay_nxt);
                replay_cur.words.swap(replay_nxt.words);
                pcost += op.cost;
            }
            if (replay_ok) {
                seed_ws_storage.words.swap(replay_cur.words);
                seed_prefix_ops = seed.prefix_ops;
                seed_prefix_cost = pcost;
                start_ws_ptr = &seed_ws_storage;
                if (active_task.is_goal(*start_ws_ptr)) {
                    SearchResult chk_res = res;
                    chk_res.status = SearchStatus::Solved;
                    chk_res.plan.clear();
                    chk_res.plan.reserve(seed_prefix_ops.size());
                    for (int oid : seed_prefix_ops) {
                        chk_res.plan.emplace_back(active_task.op_name(oid));
                    }
                    chk_res.plan_cost = seed_prefix_cost;
                    if (verify_grounded_plan(active_task, chk_res)) {
                        res = std::move(chk_res);
                        return true;
                    }
                }
            }
        }
    }
    const WorkingState& start_ws = *start_ws_ptr;
    auto finalize_solved_plan = [&](std::vector<std::string> suffix_plan,
                                    double suffix_cost) -> bool {
        if (seed_prefix_ops.empty()) {
            res.status = SearchStatus::Solved;
            res.plan = std::move(suffix_plan);
            res.plan_cost = suffix_cost;
            return true;
        }
        std::vector<std::string> full_plan;
        full_plan.reserve(seed_prefix_ops.size() + suffix_plan.size());
        for (int oid : seed_prefix_ops) {
            full_plan.emplace_back(active_task.op_name(oid));
        }
        for (auto& s : suffix_plan) {
            full_plan.push_back(std::move(s));
        }
        SearchResult chk_res = res;
        chk_res.status = SearchStatus::Solved;
        chk_res.plan = std::move(full_plan);
        chk_res.plan_cost = seed_prefix_cost + suffix_cost;
        if (!verify_grounded_plan(active_task, chk_res)) {
            res.status = SearchStatus::ResourceLimit;
            return false;
        }
        res = std::move(chk_res);
        return true;
    };

    std::optional<CEAHeuristic> local_cea;
    CEAHeuristic* cea_ptr = nullptr;
    const bool v27_wide_cea =
        probes.v27_portfolio && (phase == SearchPhase::LmFreeDiverse || round >= 2);
    const double cea_ctor_budget = v27_wide_cea ? ((round >= 2) ? 1.5 : 0.4) : 0.25;
    const int cea_lm_free_max_vars =
        (probes.v28_plateau_mem && phase_lm_free) ? 1024 : 512;
    const bool cea_eligible =
        fdr.num_vars() > 0 &&
        ((fdr.num_vars() <= 128 && active_task.operators.size() <= 100000ULL) ||
         (v27_wide_cea && fdr.num_vars() <= cea_lm_free_max_vars &&
          active_task.operators.size() <= 500000ULL) ||
         (phase_lm_free && fdr.num_vars() <= cea_lm_free_max_vars &&
          active_task.operators.size() <= 50000ULL) ||
         (probes.v22_axioms && fdr.num_vars() <= 512 && active_task.operators.size() <= 15000ULL));
    const bool cea_uses_shared = probes.v22_axioms || phase_lm_free || v27_wide_cea;
    if (cea_eligible) {
        if (cea_uses_shared) {
            const bool allow_long_retry =
                v27_wide_cea && round >= 2 && !shared_cea_attempted_long && !shared_cea.has_value();
            if (!shared_cea_attempted || allow_long_retry) {
                shared_cea_attempted = true;
                if (round >= 2 && v27_wide_cea) shared_cea_attempted_long = true;
                shared_cea.emplace(active_task, fdr, guard, cea_ctor_budget);
                if (!shared_cea->is_active()) {
                    shared_cea.reset();
                }
            }
            if (shared_cea.has_value() && shared_cea->is_active()) {
                cea_ptr = &(*shared_cea);
            }
        } else {
            local_cea.emplace(active_task, fdr, guard, cea_ctor_budget);
            if (local_cea->is_active()) {
                cea_ptr = &(*local_cea);
            }
        }
    }
    bool cea_runtime_active = (cea_ptr != nullptr && cea_ptr->is_active());
    std::size_t cea_evals = 0;
    double cea_total_sec = 0.0;
    std::size_t cea_eval_stride = 1ULL;
    std::size_t cea_call_counter = 0ULL;
    std::optional<Heuristic> local_heuristic;
    Heuristic* heuristic_ptr = nullptr;
    if (probes.v24_chains_rpg && phase != SearchPhase::Layered) {
        if (!shared_heuristic) {
            shared_heuristic.emplace(active_task, false, probes.v18_landmarks,
                                     probes.v20_ce_pref, probes.v20_hadd_scale,
                                     probes.v23_rpg_dom, probes.v23_goal_order,
                                     probes.v24_chains_rpg, &guard,
                                     probes.v27_heur_deadends);
        }
        heuristic_ptr = &(*shared_heuristic);
    } else {
        local_heuristic.emplace(active_task, phase == SearchPhase::Layered, probes.v18_landmarks,
                                probes.v20_ce_pref, probes.v20_hadd_scale,
                                probes.v23_rpg_dom, probes.v23_goal_order,
                                probes.v24_chains_rpg, &guard,
                                probes.v27_heur_deadends);
        heuristic_ptr = &(*local_heuristic);
    }
    Heuristic& heuristic = *heuristic_ptr;

    // Step 2: Evaluate initial state heuristic & landmarks, insert root node 0.
    std::vector<int> root_pref_ff;
    std::vector<int> root_rp_ops;
    const auto root_eval_t0 = std::chrono::steady_clock::now();
    const double h_ff0 = heuristic.evaluate(
        start_ws, guard, root_pref_ff, phase_any_lookahead ? &root_rp_ops : nullptr);
    const double root_eval_dt =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - root_eval_t0).count();
    bool initial_slow_rpg = (root_eval_dt >= 0.008);
    if (phase == SearchPhase::Default) {
        last_root_eval_dt = root_eval_dt;
        last_initial_slow_rpg = initial_slow_rpg;
    }
    if (h_ff0 == Heuristic::DEAD_END) {
        if (phase_incomplete) {
            res.status = SearchStatus::ResourceLimit;
            return false;
        }
        res.status = SearchStatus::Unsolvable;
        return true;
    }

    const int words_per_state = fdr.words_per_state();
    const bool orbit_active =
        probes.v25_bfws_portfolio && orbit_sym != nullptr && orbit_sym->is_active() &&
        orbit_sym->words_per_state() == words_per_state;
    const bool use_edge_recycling = probes.v27_mem_nov;
    StateArena arena(words_per_state);
    StateArena canon_arena(orbit_active ? words_per_state : 1);
    PagedVector<SearchNodeMeta> metas;
    PagedVector<std::uint64_t> node_ng_epoch;
    PagedVector<SearchEdge> edges_;
    PagedVector<std::uint8_t> edge_refcnt_;
    std::vector<std::uint32_t> free_edges_;
    if (use_edge_recycling) {
        free_edges_.reserve(4096);
    }
    FlatStateHashSet visited(words_per_state, 4096);
    LmArena lm_arena;

    std::vector<std::uint64_t> cur_packed_buf(static_cast<std::size_t>(words_per_state), 0ULL);
    std::vector<std::uint64_t> next_packed_buf(static_cast<std::size_t>(words_per_state), 0ULL);
    std::vector<std::uint64_t> canon_packed_buf(
        orbit_active ? static_cast<std::size_t>(words_per_state) : 0ULL, 0ULL);
    auto visited_insert_state = [&](const std::uint64_t* concrete_pk,
                                    const SearchNodeMeta& cm) -> std::pair<std::uint32_t, bool> {
        if (!orbit_active) {
            return visited.insert_if_absent(concrete_pk, arena, cm, metas);
        }
        orbit_sym->canonicalize_packed(concrete_pk, canon_packed_buf.data());
        auto ins = visited.insert_if_absent(canon_packed_buf.data(), canon_arena, cm, metas);
        if (ins.second) {
            (void)arena.push_state(concrete_pk);
        }
        return ins;
    };
    fdr.pack(start_ws, cur_packed_buf.data());
    if (nogoods && nogoods->has_nogoods() && nogoods->matches_any(cur_packed_buf.data())) {
        nogoods->note_pruned();
        if (phase_incomplete) {
            res.status = SearchStatus::ResourceLimit;
            return false;
        }
        res.status = SearchStatus::Unsolvable;
        return true;
    }
    if (acyclic_deadends && acyclic_deadends->is_dead_end(cur_packed_buf.data())) {
        acyclic_deadends->note_pruned();
        if (phase_incomplete) {
            res.status = SearchStatus::ResourceLimit;
            return false;
        }
        res.status = SearchStatus::Unsolvable;
        return true;
    }
    if (freeze_deadends && freeze_deadends->is_dead_end(cur_packed_buf.data(), /*full_matching=*/true)) {
        freeze_deadends->note_pruned();
        if (phase_incomplete) {
            res.status = SearchStatus::ResourceLimit;
            return false;
        }
        res.status = SearchStatus::Unsolvable;
        return true;
    }
    int root_res_slack = std::numeric_limits<int>::max();
    double root_res_frac = 0.0;
    int root_res_lb = 0;
    if (probes.v23_potentials && potentials && potentials->is_active()) {
        root_res_lb = potentials->eval_concrete_resource_lb(
            cur_packed_buf.data(), &root_res_slack, &root_res_frac);
        if (root_res_lb < 0) {
            potentials->note_pruned();
            if (phase_incomplete) {
                res.status = SearchStatus::ResourceLimit;
                return false;
            }
            res.status = SearchStatus::Unsolvable;
            return true;
        }
    }
    const bool v29_q_res_tight_ok =
        !probes.v29_search_sched ||
        (potentials != nullptr &&
         (potentials->has_fleet_or_staged_cut() || potentials->has_resettable_lock_cover())) ||
        (root_res_slack <= std::max(2, root_res_lb / 3));
    const bool use_q_res =
        (probes.v23_potentials && root_res_lb > 0 &&
         root_res_slack < std::numeric_limits<int>::max() / 2 &&
         v29_q_res_tight_ok);
    const int init_res_slack = root_res_slack;
    double best_res_frac = root_res_frac;
    float best_res_score = static_cast<float>(root_res_frac);
    const float root_res_score_f = static_cast<float>(root_res_frac);

    const float h_ff0_f = static_cast<float>(h_ff0);
    SearchNodeMeta root_meta;
    root_meta.parent_id = -1;
    root_meta.op_id = -1;
    root_meta.g_depth = 0;
    root_meta.h_ff = h_ff0_f;
    root_meta.flags = 1U;

    std::vector<int> root_pref_lm;
    std::vector<int> root_pref_cea;
    const bool lm_active = !phase_lm_free && lm_graph.is_active();
    const std::size_t lm_words = lm_active ? lm_graph.num_words() : 0ULL;
    std::vector<std::uint64_t> scratch_lm_reached_(lm_words, 0ULL);
    float best_h_ff = h_ff0_f;
    int best_h_lm = std::numeric_limits<int>::max();
    float best_h_cea = std::numeric_limits<float>::infinity();

    if (lm_active) {
        lm_arena.init(lm_words);
        root_meta.lm_word_offset = lm_arena.allocate();
        if (seed_prefix_ops.empty()) {
            root_meta.h_lm = lm_graph.evaluate_root_h(start_ws, lm_arena.ptr(root_meta.lm_word_offset));
        } else {
            // Replay exact path-dependent landmark status along seed_prefix_ops from ws0.
            std::vector<std::uint64_t> lm_cur(lm_words, 0ULL);
            std::vector<std::uint64_t> lm_nxt(lm_words, 0ULL);
            int lm_h_step = lm_graph.evaluate_root_h(ws0, lm_cur.data());
            WorkingState lm_ws_cur = ws0;
            WorkingState lm_ws_nxt(active_task.num_facts);
            std::vector<int> lm_fired;
            for (int op_id : seed_prefix_ops) {
                const auto& op = active_task.operators[static_cast<std::size_t>(op_id)];
                active_task.apply(op, lm_ws_cur, lm_ws_nxt, lm_fired);
                if (has_axioms) fast_axioms.evaluate(lm_ws_nxt);
                lm_h_step = lm_graph.evaluate_h(lm_ws_nxt, lm_cur.data(), lm_nxt.data());
                lm_cur.swap(lm_nxt);
                lm_ws_cur.words.swap(lm_ws_nxt.words);
            }
            std::memcpy(lm_arena.ptr(root_meta.lm_word_offset), lm_cur.data(),
                        lm_words * sizeof(std::uint64_t));
            root_meta.h_lm = lm_h_step;
        }
        best_h_lm = root_meta.h_lm;
    }

    float root_h_cea_f = 0.0f;
    bool root_cea_finite = false;
    auto eval_cea_timed = [&](const WorkingState& ws,
                              const std::uint64_t* packed_state,
                              std::vector<int>& out_prefs,
                              float& out_h_f) -> bool {
        CEAHeuristic* live_cea =
            cea_uses_shared ? (shared_cea.has_value() ? &(*shared_cea) : nullptr)
                            : (local_cea.has_value() ? &(*local_cea) : nullptr);
        if (!cea_runtime_active || !live_cea) {
            cea_runtime_active = false;
            cea_ptr = nullptr;
            return false;
        }
        cea_ptr = live_cea;
        const auto t0 = std::chrono::steady_clock::now();
        const double raw = live_cea->evaluate(ws, packed_state, guard, out_prefs);
        const auto t1 = std::chrono::steady_clock::now();
        cea_total_sec += std::chrono::duration<double>(t1 - t0).count();
        ++cea_evals;
        const double search_elapsed_sec =
            std::chrono::duration<double>(t1 - search_start).count();
        const double avg_cea = cea_total_sec / static_cast<double>(cea_evals);
        bool kill_cea = false;
        if (v27_wide_cea) {
            const double avg_cap = (probes.v28_plateau_mem && phase_lm_free) ? 0.060 : 0.025;
            const double frac_cap = (probes.v28_plateau_mem && phase_lm_free) ? 0.65 : 0.45;
            if (!live_cea->is_active() ||
                (cea_evals >= 2 && avg_cea > avg_cap) ||
                (cea_evals >= 8 && cea_total_sec > frac_cap * search_elapsed_sec)) {
                kill_cea = true;
            } else if (cea_evals >= 4 && avg_cea > 0.0005 && avg_cea <= 0.015) {
                while (cea_eval_stride < 32ULL &&
                       avg_cea > 0.0005 * static_cast<double>(cea_eval_stride)) {
                    cea_eval_stride *= 2ULL;
                }
            } else if (cea_evals >= 4 && avg_cea > 0.015) {
                cea_eval_stride = 32ULL;
            }
        } else {
            const double cea_avg_cap = phase_lm_free ? 0.008 : 0.0004;
            const double cea_frac_cap = phase_lm_free ? 0.45 : 0.15;
            if (!live_cea->is_active() ||
                (cea_evals >= 2 && avg_cea > (phase_lm_free ? 0.020 : 0.004)) ||
                (cea_evals >= 8 && avg_cea > cea_avg_cap) ||
                (cea_evals >= 8 && cea_total_sec > cea_frac_cap * search_elapsed_sec)) {
                kill_cea = true;
            }
        }
        if (kill_cea) {
            cea_runtime_active = false;
            out_prefs.clear();
            if (cea_uses_shared) {
                if (suspended_phase_depth == 0) {
                    shared_cea.reset();
                }
            } else {
                local_cea.reset();
            }
            cea_ptr = nullptr;
            return false;
        }
        if (std::isfinite(raw)) {
            out_h_f = static_cast<float>(raw);
            return true;
        }
        return false;
    };

    if (cea_runtime_active) {
        if (eval_cea_timed(start_ws, cur_packed_buf.data(), root_pref_cea, root_h_cea_f)) {
            root_cea_finite = true;
            best_h_cea = root_h_cea_f;
        }
    }

    auto [root_id, root_inserted] = visited_insert_state(cur_packed_buf.data(), root_meta);
    (void)root_inserted;
    if (nogoods) node_ng_epoch.push_back(nogoods->clause_epoch());
    ++res.generated;

    const int num_fdr_vars = fdr.num_vars();

    std::vector<int> sampled_vars;
    if (!fact_novelty && num_fdr_vars > 0) {
        sampled_vars.reserve(kMaxNoveltySample);
        std::vector<std::uint8_t> is_goal_var(static_cast<std::size_t>(num_fdr_vars), 0);
        for (int gv : fdr.goal_vars()) {
            if (gv >= 0 && gv < num_fdr_vars && !is_goal_var[static_cast<std::size_t>(gv)]) {
                is_goal_var[static_cast<std::size_t>(gv)] = 1;
                sampled_vars.push_back(gv);
                if (sampled_vars.size() >= kMaxNoveltySample) break;
            }
        }
        if (sampled_vars.size() < kMaxNoveltySample) {
            if (probes.v25_bfws_portfolio) {
                std::vector<int> mv_vars;
                std::vector<int> bin_vars;
                mv_vars.reserve(static_cast<std::size_t>(num_fdr_vars));
                bin_vars.reserve(static_cast<std::size_t>(num_fdr_vars));
                for (int v = 0; v < num_fdr_vars; ++v) {
                    if (is_goal_var[static_cast<std::size_t>(v)]) continue;
                    if (fdr.var_domain_size(v) > 2) {
                        mv_vars.push_back(v);
                    } else {
                        bin_vars.push_back(v);
                    }
                }
                std::sort(mv_vars.begin(), mv_vars.end(), [&](int a, int b) {
                    const int da = fdr.var_domain_size(a);
                    const int db = fdr.var_domain_size(b);
                    return (da != db) ? (da > db) : (a < b);
                });
                const std::size_t need_rem = kMaxNoveltySample - sampled_vars.size();
                const std::size_t bin_reserve =
                    std::min<std::size_t>(bin_vars.size(), need_rem / 2);
                const std::size_t need_mv = need_rem - bin_reserve;
                if (mv_vars.size() <= need_mv) {
                    sampled_vars.insert(sampled_vars.end(), mv_vars.begin(), mv_vars.end());
                } else {
                    for (std::size_t i = 0; i < need_mv; ++i) {
                        const std::size_t idx = (i * mv_vars.size()) / need_mv;
                        sampled_vars.push_back(mv_vars[idx]);
                    }
                }
                if (sampled_vars.size() < kMaxNoveltySample && !bin_vars.empty()) {
                    const std::size_t need_bin = kMaxNoveltySample - sampled_vars.size();
                    if (bin_vars.size() <= need_bin) {
                        sampled_vars.insert(sampled_vars.end(), bin_vars.begin(), bin_vars.end());
                    } else {
                        for (std::size_t i = 0; i < need_bin; ++i) {
                            const std::size_t idx = (i * bin_vars.size()) / need_bin;
                            sampled_vars.push_back(bin_vars[idx]);
                        }
                    }
                }
            } else {
                std::vector<int> rem_vars;
                rem_vars.reserve(static_cast<std::size_t>(num_fdr_vars));
                for (int v = 0; v < num_fdr_vars; ++v) {
                    if (!is_goal_var[static_cast<std::size_t>(v)]) {
                        rem_vars.push_back(v);
                    }
                }
                const std::size_t need = kMaxNoveltySample - sampled_vars.size();
                if (rem_vars.size() <= need) {
                    sampled_vars.insert(sampled_vars.end(), rem_vars.begin(), rem_vars.end());
                } else {
                    for (std::size_t i = 0; i < need; ++i) {
                        const std::size_t idx = (i * rem_vars.size()) / need;
                        sampled_vars.push_back(rem_vars[idx]);
                    }
                }
            }
        }
    }

    // Adaptive novelty tables:
    // - !fact_novelty: FDR (g, h_lm) novelty (2 MiB 1-tuple + 4 MiB 2-tuple).
    // - fact_novelty: plateau-focused (g_count)-partitioned base-fact novelty (2 MiB + 2 MiB).
    // When probes.nov_reset is enabled, use a 2 MiB 16-bit epoch table for O(1) progress resets.
    // Use progress-reset-clear novelty inside the dedicated TypeLookahead exploration probe,
    // preserving v0.16's cumulative novelty memory inside initial LAMA and classic probes.
    const bool use_nov_reset =
        probes.nov_reset &&
        (phase == SearchPhase::TypeLookahead || phase_lm_free || phase_stochastic ||
         phase_lama_restart || phase_frontier_escape);
    std::vector<std::uint64_t> nov1;
    std::vector<std::uint16_t> nov1_epoch;
    std::uint16_t cur_nov_epoch = 1;
    if (use_nov_reset) {
        nov1_epoch.assign(kNov1EpochSize, 0);
    } else {
        nov1.assign(kNov1Words, 0ULL);
    }
    std::vector<std::uint64_t> nov2(fact_novelty ? kNov1Words : kNov2Words, 0ULL);
    bool nov2_touched = false;
    auto reset_nov1 = [&]() noexcept {
        if (use_nov_reset) {
            if (cur_nov_epoch == std::numeric_limits<std::uint16_t>::max()) {
                std::fill(nov1_epoch.begin(), nov1_epoch.end(), static_cast<std::uint16_t>(0));
                cur_nov_epoch = 1;
            } else {
                ++cur_nov_epoch;
            }
        } else {
            std::fill(nov1.begin(), nov1.end(), 0ULL);
        }
    };
    auto reset_nov2 = [&]() noexcept {
        std::fill(nov2.begin(), nov2.end(), 0ULL);
        nov2_touched = false;
    };
    auto mark_nov1 = [&](std::uint64_t hash) noexcept -> bool {
        if (use_nov_reset) {
            const std::size_t idx = static_cast<std::size_t>(hash & kNov1EpochMask);
            if (nov1_epoch[idx] == cur_nov_epoch) return false;
            nov1_epoch[idx] = cur_nov_epoch;
            return true;
        }
        return test_and_set_bit(nov1, hash & kNov1Mask);
    };
    auto mark_nov2 = [&](std::uint64_t idx) noexcept -> bool {
        return test_and_set_bit(nov2, idx);
    };
    bool in_plateau = false;
    std::vector<int> nov2_sample;
    if (fact_novelty) {
        nov2_sample.reserve(kMaxNoveltySample);
    }
    struct NovSampleTag {
        int var = -1;
        std::uint64_t tag = 0;
    };
    std::vector<NovSampleTag> nov2_sample_tags;
    if (!fact_novelty) {
        nov2_sample_tags.reserve(kMaxNoveltySample);
    }

    const bool fast_goal_path = (!has_axioms && active_task.goal_extra_cond < 0);
    const int g_count0 = fast_goal_path
                             ? fdr.count_unsatisfied_goals_packed(cur_packed_buf.data())
                             : count_unsat_goals(active_task, start_ws);
    int best_goals = g_count0;
    std::uint32_t best_local_node = root_id;
    int best_local_g = g_count0;
    int best_local_lm = lm_active ? root_meta.h_lm : -1;
    float best_local_ff = h_ff0_f;
    const int my_lp_id =
        (phase == SearchPhase::Default)
            ? (phase_lama_restart ? LP_LAMA_RESTART : LP_INITIAL)
            : (phase == SearchPhase::TypeLookahead
                   ? LP_TYPE_LA
                   : (phase == SearchPhase::LmFreeDiverse
                          ? LP_LM_FREE
                          : (phase == SearchPhase::WeightedG
                                 ? LP_WEIGHTED_G
                                 : (phase == SearchPhase::StochasticRestart
                                        ? LP_STOCHASTIC
                                        : (phase == SearchPhase::FrontierEscape
                                               ? LP_FRONTIER_ESCAPE
                                               : LP_LAMA_RESTART)))));
    struct PhaseProgressGuard {
        SearchContext& ctx;
        const StateArena& arena_ref;
        const PagedVector<SearchNodeMeta>& metas_ref;
        const std::vector<int>& seed_pref;
        const SearchResult& res_ref;
        const int& bg_ref;
        const int& blm_ref;
        const float& bff_ref;
        const std::uint32_t& bnode_ref;
        const int& bnode_g_ref;
        const int& bnode_lm_ref;
        const float& bnode_ff_ref;
        std::uint32_t root_id_v;
        int words_v;
        int lp_id_v;
        bool lm_on;
        ~PhaseProgressGuard() noexcept {
            if (!ctx.probes.v28_plateau_mem) return;
            if (res_ref.status == SearchStatus::Solved) return;
            ctx.record_phase_progress(lp_id_v, bg_ref, lm_on ? blm_ref : -1, bff_ref);
            if (bnode_ref != root_id_v && bnode_ref < arena_ref.size()) {
                try {
                    std::vector<int> suf;
                    std::int32_t cur = static_cast<std::int32_t>(bnode_ref);
                    constexpr std::size_t kMaxPrefix = 20000ULL;
                    bool ok = true;
                    while (cur >= 0) {
                        if (seed_pref.size() + suf.size() >= kMaxPrefix) {
                            ok = false;
                            break;
                        }
                        const SearchNodeMeta& m = metas_ref[static_cast<std::size_t>(cur)];
                        if (m.op_id >= 0) suf.push_back(m.op_id);
                        cur = m.parent_id;
                    }
                    if (ok && (!suf.empty() || !seed_pref.empty())) {
                        std::reverse(suf.begin(), suf.end());
                        std::vector<int> full;
                        full.reserve(seed_pref.size() + suf.size());
                        full.insert(full.end(), seed_pref.begin(), seed_pref.end());
                        full.insert(full.end(), suf.begin(), suf.end());
                        ctx.record_saved_frontier(bnode_g_ref, lm_on ? bnode_lm_ref : -1,
                                                  bnode_ff_ref, arena_ref.get(bnode_ref),
                                                  words_v, full);
                    }
                } catch (...) {
                }
            }
        }
    } phase_progress_guard{*this, arena, metas, seed_prefix_ops, res, best_goals, best_h_lm,
                           best_h_ff, best_local_node, best_local_g, best_local_lm,
                           best_local_ff, root_id, words_per_state, my_lp_id, lm_active};

    const bool use_fact_freq =
        probes.v28_plateau_mem &&
        (phase_frontier_escape || (phase_stochastic && round >= 2));
    std::vector<std::uint32_t> fact_visit_freq(use_fact_freq ? 4096ULL : 0ULL, 0U);
    auto update_and_eval_freq_h = [&](const WorkingState& ws_eval,
                                      const std::uint64_t* pk_eval,
                                      float raw_h_ff) noexcept -> float {
        if (!use_fact_freq) return raw_h_ff;
        double log_sum = 0.0;
        int sampled = 0;
        if (num_fdr_vars > 0) {
            if (!sampled_vars.empty()) {
                for (int v : sampled_vars) {
                    const std::size_t slot = static_cast<std::size_t>(
                        fdr_atom_tag(v, fdr.read_var_packed(pk_eval, v)) & 4095ULL);
                    const std::uint32_t c = ++fact_visit_freq[slot];
                    log_sum += static_cast<double>(31 - std::countl_zero(c | 1U));
                    if (++sampled >= 64) break;
                }
            } else {
                const int lim = std::min(num_fdr_vars, 64);
                for (int v = 0; v < lim; ++v) {
                    const std::size_t slot = static_cast<std::size_t>(
                        fdr_atom_tag(v, fdr.read_var_packed(pk_eval, v)) & 4095ULL);
                    const std::uint32_t c = ++fact_visit_freq[slot];
                    log_sum += static_cast<double>(31 - std::countl_zero(c | 1U));
                    ++sampled;
                }
            }
        } else {
            for_each_base_fact(ws_eval, active_task.num_base_facts, [&](int f) {
                const std::size_t slot = static_cast<std::size_t>(f) & 4095ULL;
                const std::uint32_t c = ++fact_visit_freq[slot];
                log_sum += static_cast<double>(31 - std::countl_zero(c | 1U));
                return ++sampled < 64;
            });
        }
        if (sampled <= 0) return raw_h_ff;
        const float alpha = phase_frontier_escape ? 0.75f : 0.35f;
        return raw_h_ff + alpha * static_cast<float>(log_sum / static_cast<double>(sampled));
    };

    const auto root_key = fact_novelty ? static_cast<std::uint64_t>(g_count0)
        : hash64_2(g_count0, lm_active ? metas[root_id].h_lm : 0);
    if (!fact_novelty && num_fdr_vars > 0) {
        const std::uint64_t* root_nov_pk =
            orbit_active ? canon_arena.get(root_id) : cur_packed_buf.data();
        auto root_tag = [&](int v) { return fdr_atom_tag(v, fdr.read_var_packed(root_nov_pk, v)); };
        for (int v = 0; v < num_fdr_vars; ++v) {
            mark_nov1(hash64_2(root_key, root_tag(v)));
        }
        if (sampled_vars.size() >= 2ULL) {
            nov2_touched = true;
        }
        for (std::size_t i = 0; i < sampled_vars.size(); ++i) {
            const auto a = root_tag(sampled_vars[i]);
            for (std::size_t j = i + 1; j < sampled_vars.size(); ++j) {
                const auto b = root_tag(sampled_vars[j]);
                mark_nov2(hash64_3(root_key, std::min(a, b), std::max(a, b)) & kNov2Mask);
            }
        }
    } else {
        for_each_base_fact(start_ws, active_task.num_base_facts, [&](int f) {
            const auto tag = f | (fact_novelty ? 0ULL : 1ULL << 63);
            mark_nov1(hash64_2(root_key, tag));
            return true;
        });
    }

    const std::size_t mem_limit_bytes =
        (guard.memory_limit_mb() > 0)
            ? (guard.memory_limit_mb() * 1024ULL * 1024ULL)
            : (4096ULL * 1024ULL * 1024ULL);
    const std::size_t soft_open_budget =
        (probes.v24_axioms && has_recursive_axioms)
            ? std::min<std::size_t>(1536ULL * 1024ULL * 1024ULL,
                                    (mem_limit_bytes * 32ULL) / 100ULL)
            : std::min<std::size_t>(512ULL * 1024ULL * 1024ULL,
                                    (mem_limit_bytes * 20ULL) / 100ULL);
    const std::size_t soft_total_budget = (mem_limit_bytes * 45ULL) / 100ULL;
    const std::size_t high_total_budget = (mem_limit_bytes * 72ULL) / 100ULL;
    const std::size_t eager_rss_budget = (mem_limit_bytes * 55ULL) / 100ULL;
    const std::size_t high_rss_budget =
        probes.v25_axioms_mem ? ((mem_limit_bytes * 74ULL) / 100ULL)
                              : ((mem_limit_bytes * 75ULL) / 100ULL);
    auto sample_os_mem = [&]() noexcept -> std::size_t {
        return (guard.memory_limit_mb() > 0)
                   ? std::max(guard.current_rss_bytes(), guard.current_vsize_bytes())
                   : guard.current_rss_bytes();
    };
    const std::size_t critical_mem_budget = (mem_limit_bytes * 78ULL) / 100ULL;
    const std::size_t q_nov_rss_cap = (mem_limit_bytes * 65ULL) / 100ULL;
    const std::size_t emergency_mem_budget = (mem_limit_bytes * 84ULL) / 100ULL;
    const std::size_t hard_stop_mem_budget = (mem_limit_bytes * 89ULL) / 100ULL;
    const std::size_t abort_mem_budget = (mem_limit_bytes * 91ULL) / 100ULL;
    std::size_t last_rss_bytes = sample_os_mem();
    std::size_t next_rss_sample_exp = 16;
    double last_rss_sample_sec = guard.elapsed_sec();
    bool high_mem_mode = false;
    bool q_nov_mem_cleared = false;
    bool critical_mem_mode = false;
    bool emergency_mem_mode = false;
    bool hard_stop_mem_mode = false;
    bool dropped_non_pref_edges = false;
    bool dropped_under_mem = false;
    double ng_zero_succ_sec = 0.0;
    std::size_t ng_zero_succ_calls = 0ULL;

    // 8-queue LAMA + CEA + Novelty + Type-Based AlternationOpenList (adaptive eager/lazy deferred eval).
    using MinHeap = PagedMinHeap<OpenEntry>;
    MinHeap queues[kNumHeapQueues];
    TypeBasedOpenList type_queue;
    if (probes.v27_portfolio && round_seed != 0ULL) {
        type_queue.seed(round_seed);
    }
    std::int64_t prio[kNumQueues] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    bool boost_active[kNumQueues] = {false, false, false, false, false, false, false, false, false, false};
    int next_q = 0;
    std::uint32_t seq = 0;
    std::size_t expansions_since_improvement = 0;
    std::size_t expansions_since_nov_reset = 0;
    std::size_t cea_no_improve_expansions = 0;
    std::size_t ff_lm_improve_since_cea_improve = 0;
    std::size_t res_boost_streak = 0;
    double last_shed_sec = -1e9;
    std::size_t last_shed_exp = 0ULL;
    PagedVector<OpenEntry> shed_buf;

    auto alloc_edge = [&](std::uint32_t parent_id, std::int32_t op_id) -> std::uint32_t {
        if (use_edge_recycling && !free_edges_.empty()) {
            const std::uint32_t id = free_edges_.back();
            free_edges_.pop_back();
            edges_[static_cast<std::size_t>(id)] = SearchEdge{parent_id, op_id};
            edge_refcnt_[static_cast<std::size_t>(id)] = 0U;
            return id;
        }
        const std::size_t id_sz = edges_.size();
        if (id_sz >= static_cast<std::size_t>(kIsEdgeBit)) {
            throw ResourceLimitException("open-list edge_id exceeds 31-bit limit");
        }
        edges_.push_back(SearchEdge{parent_id, op_id});
        if (use_edge_recycling) {
            edge_refcnt_.push_back(0U);
        }
        return static_cast<std::uint32_t>(id_sz);
    };

    auto inc_edge_ref = [&](std::uint32_t eid) noexcept {
        if (!use_edge_recycling) return;
        ++edge_refcnt_[static_cast<std::size_t>(eid)];
    };

    auto release_edge_ref = [&](std::uint32_t eid) {
        if (!use_edge_recycling) return;
        std::uint8_t& rc = edge_refcnt_[static_cast<std::size_t>(eid)];
        if (rc > 0U && --rc == 0U) {
            edges_[static_cast<std::size_t>(eid)].op_id = -1;
            free_edges_.push_back(eid);
        }
    };

    auto clear_heap_queue = [&](int q) {
        if (use_edge_recycling) {
            while (!queues[q].empty()) {
                const OpenEntry top_e = queues[q].top();
                queues[q].pop();
                if (top_e.is_edge()) {
                    release_edge_ref(top_e.ref_id());
                }
            }
        }
        queues[q].clear();
    };

    auto total_heap_entries = [&]() noexcept -> std::size_t {
        std::size_t tot = 0ULL;
        for (int q = 0; q < kNumHeapQueues; ++q) {
            tot += queues[q].size();
        }
        return tot;
    };

    auto shed_open_queues = [&]() {
        last_shed_sec = guard.elapsed_sec();
        last_shed_exp = res.expanded;
        bool dropped_any_live = false;
        for (int q = 0; q < kNumHeapQueues; ++q) {
            const std::size_t orig_sz = queues[q].size();
            if (orig_sz <= 64ULL) continue;
            const std::size_t keep = orig_sz / 2ULL;
            shed_buf.clear();
            while (!queues[q].empty()) {
                const OpenEntry e = queues[q].top();
                queues[q].pop();
                if (e.is_edge()) {
                    const std::uint32_t eid = e.ref_id();
                    if (use_edge_recycling && edges_[static_cast<std::size_t>(eid)].op_id < 0) {
                        release_edge_ref(eid);
                        continue;
                    }
                } else {
                    if ((metas[static_cast<std::size_t>(e.ref_id())].flags & 3U) != 0U) {
                        continue;
                    }
                }
                if (shed_buf.size() < keep) {
                    shed_buf.push_back(e);
                } else {
                    if (e.is_edge()) {
                        release_edge_ref(e.ref_id());
                    }
                    dropped_any_live = true;
                }
            }
            queues[q].clear();
            for (std::size_t si = 0; si < shed_buf.size(); ++si) {
                queues[q].push(shed_buf[si]);
            }
            shed_buf.clear();
            if (queues[q].empty()) {
                boost_active[q] = false;
            }
        }
        shed_buf.clear();
        if (dropped_any_live) {
            dropped_under_mem = true;
        }
#if defined(__GLIBC__)
        malloc_trim(0);
#endif
        last_rss_bytes = sample_os_mem();
    };

    auto queue_empty = [&](int q) noexcept -> bool {
        return (q == Q_TYPE) ? type_queue.empty() : queues[q].empty();
    };

    auto disable_cea_and_clear = [&]() {
        cea_runtime_active = false;
        if (cea_uses_shared) {
            if (suspended_phase_depth == 0) {
                shared_cea.reset();
            }
        } else {
            local_cea.reset();
        }
        cea_ptr = nullptr;
        clear_heap_queue(Q_CEA);
        clear_heap_queue(Q_CEA_PREF);
        boost_active[Q_CEA] = false;
        boost_active[Q_CEA_PREF] = false;
    };

    auto enter_high_mem_mode = [&]() {
        if (!high_mem_mode) {
            high_mem_mode = true;
            disable_cea_and_clear();
            if (!probes.v28_plateau_mem ||
                (probes.v29_search_sched && guard.current_rss_bytes() >= q_nov_rss_cap)) {
                clear_heap_queue(Q_NOV);
                boost_active[Q_NOV] = false;
                if (probes.v29_search_sched) q_nov_mem_cleared = true;
            }
            clear_heap_queue(Q_RES);
            clear_heap_queue(Q_RES_PREF);
            boost_active[Q_RES] = false;
            boost_active[Q_RES_PREF] = false;
            if (use_edge_recycling) {
                type_queue.clear_and_release([&](std::uint32_t r) {
                    if (OpenEntry::is_edge_ref(r)) {
                        release_edge_ref(OpenEntry::unpack_ref_id(r));
                    }
                });
            } else {
                type_queue.clear();
            }
            boost_active[Q_TYPE] = false;
#if defined(__GLIBC__)
            if (probes.v25_axioms_mem) {
                malloc_trim(0);
                last_rss_bytes = sample_os_mem();
            }
#endif
        }
    };

    auto update_mem_status = [&](std::size_t& out_open_and_edge_bytes,
                                 std::size_t& out_total_search_bytes) {
        const double now_mem_sec = guard.elapsed_sec();
        const std::size_t rss_stride = (probes.v25_axioms_mem && high_mem_mode) ? 4ULL : 16ULL;
        const double rss_dt = (probes.v25_axioms_mem && high_mem_mode) ? 0.05 : 0.10;
        if (res.expanded >= next_rss_sample_exp || (now_mem_sec - last_rss_sample_sec) >= rss_dt) {
            last_rss_bytes = sample_os_mem();
            if (probes.v29_search_sched && !q_nov_mem_cleared &&
                guard.current_rss_bytes() >= q_nov_rss_cap) {
                q_nov_mem_cleared = true;
            }
            next_rss_sample_exp = res.expanded + rss_stride;
            last_rss_sample_sec = now_mem_sec;
        }
        auto recompute_tracked_bytes = [&]() noexcept {
            out_open_and_edge_bytes =
                edges_.bytes_used() +
                edge_refcnt_.bytes_used() +
                free_edges_.capacity() * sizeof(std::uint32_t) +
                type_queue.bytes_used();
            for (int k = 0; k < kNumHeapQueues; ++k) {
                out_open_and_edge_bytes += queues[k].bytes_used();
            }
            out_total_search_bytes =
                arena.bytes_used() + (orbit_active ? canon_arena.bytes_used() : 0ULL) +
                visited.bytes_used() + metas.bytes_used() +
                node_ng_epoch.bytes_used() + lm_arena.bytes_used() + out_open_and_edge_bytes;
        };
        recompute_tracked_bytes();
        if (probes.v29_search_sched && q_nov_mem_cleared &&
            (!queues[Q_NOV].empty() || boost_active[Q_NOV])) {
            clear_heap_queue(Q_NOV);
            boost_active[Q_NOV] = false;
            recompute_tracked_bytes();
        }
        if (!high_mem_mode &&
            (out_total_search_bytes > high_total_budget || last_rss_bytes > high_rss_budget)) {
            enter_high_mem_mode();
            recompute_tracked_bytes();
        }
        if (probes.v25_axioms_mem) {
            if (!critical_mem_mode &&
                (out_total_search_bytes >= critical_mem_budget ||
                 last_rss_bytes >= critical_mem_budget)) {
                critical_mem_mode = true;
                enter_high_mem_mode();
#if defined(__GLIBC__)
                malloc_trim(0);
                last_rss_bytes = sample_os_mem();
#endif
                recompute_tracked_bytes();
            }
            if (!emergency_mem_mode && last_rss_bytes >= emergency_mem_budget) {
                emergency_mem_mode = true;
                critical_mem_mode = true;
                enter_high_mem_mode();
                if (probes.v28_plateau_mem) {
                    clear_heap_queue(Q_NOV);
                    boost_active[Q_NOV] = false;
                }
#if defined(__GLIBC__)
                malloc_trim(0);
                last_rss_bytes = sample_os_mem();
#endif
                recompute_tracked_bytes();
            }
            if (probes.v27_mem_nov && critical_mem_mode &&
                total_heap_entries() > 4096ULL &&
                ((now_mem_sec - last_shed_sec) >= 2.0 || res.expanded >= last_shed_exp + 50000ULL)) {
                shed_open_queues();
                recompute_tracked_bytes();
            }
            hard_stop_mem_mode = (last_rss_bytes >= hard_stop_mem_budget);
        }
    };

    const int active_num_q = phase_type_based ? kNumQueues : kNumHeapQueues;
    const int nov_stride =
        (probes.v24_portfolio &&
         !(probes.v25_bfws_portfolio && phase == SearchPhase::TypeLookahead))
            ? (7 + (phase_type_based ? 1 : 0) + (use_q_res ? 2 : 0))
            : active_num_q;
    constexpr auto no_priority = std::numeric_limits<std::int64_t>::max();
    auto queue_min = [&](bool active_only, int skip = -1) {
        auto best = no_priority;
        for (int q = 0; q < active_num_q; ++q) {
            if (probes.v24_portfolio && !use_q_res && (q == Q_RES || q == Q_RES_PREF)) continue;
            if (q != skip && (!active_only || !queue_empty(q))) best = std::min(best, prio[q]);
        }
        return best;
    };
    auto min_active_prio = [&]() {
        const auto best = queue_min(true);
        return best == no_priority ? queue_min(false) : best;
    };
    auto min_main_prio = [&]() {
        auto best = no_priority;
        for (int q : {Q_FF, Q_LM, Q_CEA, Q_NOV, Q_RES, Q_TYPE}) {
            if (q < active_num_q && !queue_empty(q)) best = std::min(best, prio[q]);
        }
        return best == no_priority ? min_active_prio() : best;
    };

    auto normalize_prios_if_needed = [&](std::int64_t ref_min) {
        if (ref_min < -100000) {
            for (int k = 0; k < active_num_q; ++k) {
                prio[k] -= ref_min;
            }
        }
    };

    auto push_queue = [&](int q, const OpenEntry& entry) {
        if (queues[q].empty()) {
            const auto mp = queue_min(true);
            if (mp != no_priority) {
                const auto boost = boost_active[q] ? (q == Q_NOV ? 256 : 2000) : 0;
                prio[q] = std::max(prio[q], mp - boost);
            }
            boost_active[q] = false;
        }
        if (entry.is_edge()) {
            inc_edge_ref(entry.ref_id());
        }
        queues[q].push(entry);
    };

    auto push_type = [&](int h_int, std::uint32_t g_depth, std::uint32_t packed_ref) {
        if (type_queue.empty()) {
            const auto mp = queue_min(true);
            if (mp != no_priority) {
                const auto boost = boost_active[Q_TYPE] ? 256 : 0;
                prio[Q_TYPE] = std::max(prio[Q_TYPE], mp - boost);
            }
            boost_active[Q_TYPE] = false;
        }
        bool evicted = false;
        std::uint32_t evicted_ref = 0U;
        const bool stored = type_queue.push(h_int, g_depth, packed_ref, &evicted, &evicted_ref);
        if (stored && OpenEntry::is_edge_ref(packed_ref)) {
            inc_edge_ref(OpenEntry::unpack_ref_id(packed_ref));
        }
        if (evicted && OpenEntry::is_edge_ref(evicted_ref)) {
            release_edge_ref(OpenEntry::unpack_ref_id(evicted_ref));
        }
    };

    WorkingState parent_ws(active_task.num_facts);
    WorkingState cur_ws(active_task.num_facts);
    WorkingState next_ws(active_task.num_facts);
    WorkingState la_ws(active_task.num_facts);
    std::vector<std::uint64_t> la_packed(static_cast<std::size_t>(words_per_state), 0ULL);
    std::vector<std::uint8_t> rp_used;
    std::vector<int> rp_ops;
    std::size_t la_attempts = 0;
    std::size_t la_good = 0;
    std::size_t la_dead = 0;
    std::size_t plateau_count = 0;
    std::vector<int> pref_ff;
    std::vector<int> pref_lm;
    std::vector<int> pref_cea;
    std::vector<std::uint64_t> op_pref_ff_tag(active_task.operators.size(), 0ULL);
    std::vector<std::uint64_t> op_pref_lm_tag(active_task.operators.size(), 0ULL);
    std::vector<std::uint64_t> op_pref_cea_tag(active_task.operators.size(), 0ULL);
    std::uint64_t expand_id = 0;

    std::vector<int> candidate_ops;
    candidate_ops.reserve(256);
    std::vector<int> acyc_forced_ops;
    acyc_forced_ops.reserve(32);
    std::vector<int> scratch_fired;
    scratch_fired.reserve(16);

    struct ChangedVar {
        int var = 0;
        std::uint64_t tag = 0;
    };
    std::vector<ChangedVar> changed_vars;
    std::vector<int> ng_changed_vars;
    ng_changed_vars.reserve(16);
    std::vector<std::uint64_t> ng_var_seen_stamp(
        static_cast<std::size_t>(std::max(0, num_fdr_vars)), 0ULL);
    std::uint64_t ng_stamp_id = 0;
    const bool use_dyn_pot_phase =
        probes.v21_potentials_dynamic || probes.v20_potentials ||
        (probes.v27_portfolio && round >= 2);
    const double phase_wall_start = guard.elapsed_sec();
    std::vector<std::uint64_t> var_seen_stamp;
    if (!fact_novelty) {
        changed_vars.reserve(16);
        var_seen_stamp.assign(static_cast<std::size_t>(std::max(0, num_fdr_vars)), 0ULL);
    }
    std::uint64_t nov_op_stamp = 0;

    // 16-slot evaluated WorkingState ring cache for exact incremental DRed axiom maintenance.
    const bool use_dred =
        has_axioms && fast_axioms.is_incremental_enabled() && num_fdr_vars > 0;
    constexpr int kWsCacheSlots = 16;
    std::array<std::int32_t, kWsCacheSlots> ws_cache_id;
    ws_cache_id.fill(-1);
    std::vector<WorkingState> ws_cache_ws;
    int ws_cache_next = 0;
    std::vector<int> dred_changed_base;
    std::vector<std::uint64_t> dred_var_stamp;
    std::uint64_t dred_stamp_id = 0;
    if (use_dred) {
        ws_cache_ws.reserve(kWsCacheSlots);
        for (int cs = 0; cs < kWsCacheSlots; ++cs) {
            ws_cache_ws.emplace_back(active_task.num_facts);
        }
        dred_changed_base.reserve(32);
        dred_var_stamp.assign(static_cast<std::size_t>(num_fdr_vars), 0ULL);
        ws_cache_id[0] = static_cast<std::int32_t>(root_id);
        std::memcpy(ws_cache_ws[0].words.data(),
                    ws0.words.data(),
                    ws0.words.size() * sizeof(std::uint64_t));
        ws_cache_next = 1;
    }

    auto find_ws_cache = [&](std::int32_t nid) noexcept -> int {
        if (!use_dred || nid < 0) return -1;
        for (int cs = 0; cs < kWsCacheSlots; ++cs) {
            if (ws_cache_id[static_cast<std::size_t>(cs)] == nid) return cs;
        }
        return -1;
    };

    auto store_ws_cache = [&](std::uint32_t nid, const WorkingState& ws,
                              std::int32_t protect_id = -1) noexcept {
        if (!use_dred) return;
        const std::int32_t id = static_cast<std::int32_t>(nid);
        for (int cs = 0; cs < kWsCacheSlots; ++cs) {
            if (ws_cache_id[static_cast<std::size_t>(cs)] == id) return;
        }
        int slot = ws_cache_next;
        if (protect_id >= 0 && ws_cache_id[static_cast<std::size_t>(slot)] == protect_id) {
            slot = (slot + 1) % kWsCacheSlots;
        }
        ws_cache_next = (slot + 1) % kWsCacheSlots;
        ws_cache_id[static_cast<std::size_t>(slot)] = id;
        std::memcpy(ws_cache_ws[static_cast<std::size_t>(slot)].words.data(),
                    ws.words.data(),
                    ws.words.size() * sizeof(std::uint64_t));
    };

    auto eval_axioms_from_parent = [&](const WorkingState& pws,
                                       const std::uint64_t* par_packed,
                                       const std::uint64_t* child_packed,
                                       const GroundOperator& op,
                                       const std::vector<int>* fired_ces,
                                       WorkingState& out_ws) {
        std::memcpy(out_ws.words.data(),
                    pws.words.data(),
                    pws.words.size() * sizeof(std::uint64_t));
        dred_changed_base.clear();
        ++dred_stamp_id;
        const int nb = active_task.num_base_facts;
        auto apply_chg_var = [&](int f) {
            if (f < 0 || f >= nb) return;
            const int v = fdr.fact_to_var(f);
            if (dred_var_stamp[static_cast<std::size_t>(v)] == dred_stamp_id) return;
            dred_var_stamp[static_cast<std::size_t>(v)] = dred_stamp_id;
            const int ov = fdr.read_var_packed(par_packed, v);
            const int nv = fdr.read_var_packed(child_packed, v);
            if (nv != ov) {
                const int fo = fdr.var_fact(v, ov);
                const int fn = fdr.var_fact(v, nv);
                if (fo >= 0) {
                    out_ws.clear(fo);
                    dred_changed_base.push_back(fo);
                }
                if (fn >= 0) {
                    out_ws.set(fn);
                    dred_changed_base.push_back(fn);
                }
            }
        };
        for (int f : op.add_effects) apply_chg_var(f);
        for (int f : op.del_effects) apply_chg_var(f);
        if (fired_ces) {
            for (int ci : *fired_ces) {
                const CondEffect& ce = op.cond_effects[static_cast<std::size_t>(ci)];
                for (int f : ce.adds) apply_chg_var(f);
                for (int f : ce.dels) apply_chg_var(f);
            }
        } else {
            for (const CondEffect& ce : op.cond_effects) {
                for (int f : ce.adds) apply_chg_var(f);
                for (int f : ce.dels) apply_chg_var(f);
            }
        }
        guard.check_periodic(true);
        fast_axioms.evaluate_incremental(pws, out_ws, dred_changed_base);
    };

    // Eager and lazy children use the same goal semantics. Only materialize
    // the working state here when the packed representation isn't enough.
    auto solved_child = [&](std::uint32_t id,
                            WorkingState& ws,
                            const WorkingState* par_ws_opt = nullptr,
                            const std::uint64_t* par_packed_opt = nullptr,
                            const GroundOperator* op_opt = nullptr,
                            const std::vector<int>* fired_opt = nullptr) {
        if (fast_goal_path) {
            if (!fdr.is_goal_packed(next_packed_buf.data())) return false;
        } else {
            if (use_dred && par_ws_opt && par_packed_opt && op_opt) {
                eval_axioms_from_parent(*par_ws_opt, par_packed_opt, next_packed_buf.data(),
                                        *op_opt, fired_opt, ws);
            } else {
                fdr.unpack(next_packed_buf.data(), ws);
                if (has_axioms) {
                    guard.check_periodic(true);
                    fast_axioms.evaluate(ws);
                }
            }
            if (!active_task.is_goal(ws)) return false;
        }
        double suffix_cost = 0.0;
        auto suffix_plan = reconstruct_plan(active_task, metas, id, suffix_cost);
        return finalize_solved_plan(std::move(suffix_plan), suffix_cost);
    };

    std::size_t last_expand_raw_cands = 0;

    auto expand_state = [&](std::uint32_t node_id,
                            const WorkingState& ws,
                            const std::uint64_t* packed,
                            float cur_h_ff,
                            std::int32_t cur_h_lm_i32,
                            float cur_h_cea_f,
                            bool cur_cea_finite,
                            float cur_res_score_f,
                            bool cur_res_active,
                            std::uint32_t cur_g_depth,
                            const std::vector<int>& cur_pref_ff,
                            std::vector<int>* cur_pref_lm,
                            const std::vector<int>* cur_pref_cea,
                            bool cands_pregenerated = false,
                            bool cur_improved = true,
                            float q_ff_prio_override = -1.0f) -> bool {
        ++expand_id;
        // Generate applicable operators first so high-fanin landmark preferred-op extraction
        // can intersect stamped frontier slots against already-applicable operators in O(|app|).
        if (!cands_pregenerated) {
            sg.generate_applicable(packed, ws, candidate_ops);
            acyc_forced_ops.clear();
            if (probes.v25_deadends && acyclic_deadends && acyclic_deadends->is_active() &&
                !acyclic_deadends->is_unproductive() && !candidate_ops.empty()) {
                if (acyclic_deadends->propagate_and_filter(
                        packed, &candidate_ops, &acyc_forced_ops) ||
                    candidate_ops.empty()) {
                    acyclic_deadends->note_pruned();
                    metas[static_cast<std::size_t>(node_id)].flags |= 2U;
                    return false;
                }
            }
            if (por_oneshot && por_oneshot->is_active() && !candidate_ops.empty()) {
                if (por_oneshot->filter_applicable(packed, candidate_ops, &cur_pref_ff) ||
                    candidate_ops.empty()) {
                    metas[static_cast<std::size_t>(node_id)].flags |= 2U;
                    return false;
                }
            }
        }
        last_expand_raw_cands = candidate_ops.size();
        if (candidate_ops.empty()) {
            if (use_utraps_now) {
                nogoods->try_learn_utrap(packed);
            }
            return false;
        }
        std::sort(candidate_ops.begin(), candidate_ops.end());
        for (int op_id : cur_pref_ff) {
            op_pref_ff_tag[static_cast<std::size_t>(op_id)] = expand_id;
        }
        for (int op_id : acyc_forced_ops) {
            op_pref_ff_tag[static_cast<std::size_t>(op_id)] = expand_id;
            op_pref_lm_tag[static_cast<std::size_t>(op_id)] = expand_id;
        }
        // Fast Downward LAMA-first discipline (Richter & Westphal JAIR 2010, pref=false on
        // h_lm): use globally coherent FF preferred operators for both Q_FF_PREF and Q_LM_PREF,
        // avoiding myopic single-landmark preferred-op flooding (e.g. handempty stacks in
        // Blocksworld or 10k-op floods in Hiking/Woodworking). Only compute landmark preferred
        // operators when cur_pref_ff is empty, when --lama-pref-union is requested, or when
        // v22_axioms derived-predicate landmarks are active (so derived frontier landmarks
        // contribute base fault-isolation preferred operators to Q_LM_PREF).
        const bool use_derived_lm_prefs =
            probes.v22_axioms && lm_active && lm_graph.has_derived_landmarks();
        bool cur_pref_lm_empty = true;
        if (lm_active && cur_pref_lm &&
            (cur_pref_ff.empty() || probes.lama_pref_union || use_derived_lm_prefs)) {
            lm_graph.collect_preferred_ops(ws, &candidate_ops, *cur_pref_lm);
            cur_pref_lm_empty = cur_pref_lm->empty();
            for (int op_id : *cur_pref_lm) {
                op_pref_lm_tag[static_cast<std::size_t>(op_id)] = expand_id;
            }
        }
        if (cea_runtime_active && cur_cea_finite && cur_pref_cea) {
            for (int op_id : *cur_pref_cea) {
                op_pref_cea_tag[static_cast<std::size_t>(op_id)] = expand_id;
            }
        }

        // Apply verified object symmetry pruning, and partition preferred operators (pref_ff) first.
        if (symmetry && symmetry->is_active()) {
            symmetry->prune_applicable_ops(
                ws, candidate_ops, op_pref_ff_tag, op_pref_lm_tag, op_pref_cea_tag, expand_id);
        }
        // Diversify equal-priority ties even when the default heuristic
        // already uses relaxed graph layers on a large task.
        if (phase == SearchPhase::Layered) {
            std::reverse(candidate_ops.begin(), candidate_ops.end());
        }
        if (!probes.v19_no_pref_sort) {
            std::stable_partition(candidate_ops.begin(), candidate_ops.end(), [&](int op_id) {
                return op_pref_ff_tag[static_cast<std::size_t>(op_id)] == expand_id;
            });
        }

        std::size_t open_and_edge_bytes = 0;
        std::size_t total_search_bytes = 0;
        update_mem_status(open_and_edge_bytes, total_search_bytes);
        if (probes.v25_axioms_mem && hard_stop_mem_mode && !cur_improved) {
            dropped_under_mem = true;
            return false;
        }
        if (probes.v25_axioms_mem && critical_mem_mode) {
            std::stable_partition(candidate_ops.begin(), candidate_ops.end(), [&](int op_id) {
                return op_pref_ff_tag[static_cast<std::size_t>(op_id)] == expand_id ||
                       op_pref_lm_tag[static_cast<std::size_t>(op_id)] == expand_id;
            });
        }
        // Never flip to eager on high-branching states (> 32 applicable ops): eager state
        // allocation explodes arena + hash memory on domains like schedule/woodworking,
        // whereas 8-byte lazy edges stay compact.
        const bool high_branching = (candidate_ops.size() > 32);
        bool use_eager =
            !has_recursive_axioms &&
            ((!fact_novelty && candidate_ops.size() <= kEagerBranchingThreshold) ||
             (!high_branching &&
              ((open_and_edge_bytes > soft_open_budget) ||
               (total_search_bytes > soft_total_budget) ||
               (last_rss_bytes > eager_rss_budget))));
        if (probes.v28_plateau_mem &&
            (last_rss_bytes >= (mem_limit_bytes * 45ULL) / 100ULL ||
             total_search_bytes >= soft_total_budget)) {
            use_eager = false;
        }
        if (probes.v25_axioms_mem && critical_mem_mode && candidate_ops.size() > 16ULL) {
            use_eager = false;
        }
        const bool shed_aux_queues =
            high_branching &&
            (open_and_edge_bytes > soft_open_budget || total_search_bytes > soft_total_budget);
        const bool any_pref_in_state =
            !cur_pref_ff.empty() || !cur_pref_lm_empty;
        // Under high memory pressure on very high-branching states (> 64 applicable ops),
        // avoid allocating thousands of non-preferred SearchEdges per expansion when preferred
        // operators are available (preserving earlier non-preferred entries already in Q_FF).
        // When no preferred operators exist (e.g. goal-count fallback on >1M-op tasks), cap
        // non-preferred edge fanout above 78% RSS so the frontier never blows RLIMIT_AS.
        const bool pref_only_edges_under_mem =
            high_mem_mode && candidate_ops.size() > 64 && any_pref_in_state &&
            !queues[Q_FF].empty();
        const std::size_t non_pref_edge_cap =
            (probes.v25_axioms_mem && critical_mem_mode)
                ? 8ULL
                : ((high_mem_mode && candidate_ops.size() > 64 && !queues[Q_FF].empty() &&
                    last_rss_bytes > (mem_limit_bytes * 78ULL) / 100ULL)
                       ? ((last_rss_bytes > (mem_limit_bytes * 85ULL) / 100ULL) ? 4ULL : 32ULL)
                       : std::numeric_limits<std::size_t>::max());
        const std::size_t pref_edge_cap =
            (probes.v25_axioms_mem && critical_mem_mode)
                ? (hard_stop_mem_mode ? 4ULL
                                      : (emergency_mem_mode ? 8ULL
                                                            : (has_recursive_axioms ? 16ULL : 32ULL)))
                : std::numeric_limits<std::size_t>::max();
        const std::size_t total_emerg_cap =
            (probes.v25_axioms_mem && emergency_mem_mode)
                ? (hard_stop_mem_mode ? 4ULL : 8ULL)
                : std::numeric_limits<std::size_t>::max();
        const std::size_t eager_new_cap =
            (probes.v25_axioms_mem && critical_mem_mode)
                ? (hard_stop_mem_mode ? 4ULL : (emergency_mem_mode ? 8ULL : 16ULL))
                : std::numeric_limits<std::size_t>::max();
        const bool near_best_h =
            (cur_h_ff <= best_h_ff + 4.0f) || (lm_active && cur_h_lm_i32 <= best_h_lm + 4);
        std::size_t non_pref_emitted = 0;
        std::size_t pref_emitted = 0;
        std::size_t pure_del_emitted = 0;
        std::size_t total_emitted = 0;
        std::size_t eager_new_inserted = 0;

        const int cur_g_count = fast_goal_path
                                    ? fdr.count_unsatisfied_goals_packed(packed)
                                    : count_unsat_goals(active_task, ws);
        if (cur_g_count < best_goals) {
            best_goals = cur_g_count;
            res_boost_streak = 0;
        }
        const std::uint64_t cur_g_u64 = static_cast<std::uint64_t>(cur_g_count);
        const int n_base = active_task.num_base_facts;

        const float child_g_f = static_cast<float>(cur_g_depth + 1U);
        const float cur_h_lm_f = lm_active ? static_cast<float>(cur_h_lm_i32) : 0.0f;
        const std::uint64_t lm_part_key =
            lm_active ? static_cast<std::uint64_t>(cur_h_lm_i32) : 0ULL;
        const float tie_for_ff = phase_weighted_g ? cur_h_ff : 0.0f;
        const bool use_lm_fifo =
            probes.lm_fifo ||
            (probes.v19_lm_fifo_axioms && has_recursive_axioms &&
             !(probes.v23_axioms && (was_rerooted || best_h_ff > 1.5f)));
        const float tie_for_lm = use_lm_fifo ? 0.0f : cur_h_ff;
        const float base_tie_nov =
            cur_h_ff + (lm_active ? cur_h_lm_f : 0.0f) +
            ((cea_runtime_active && cur_cea_finite) ? cur_h_cea_f : 0.0f);
        const float tie_nov =
            phase_weighted_g ? (child_g_f + wg_weight * base_tie_nov) : base_tie_nov;

        nov2_sample.clear();
        nov2_sample_tags.clear();
        if (in_plateau && !high_mem_mode && (fact_novelty || !use_eager)) {
            if (fact_novelty || num_fdr_vars == 0) {
                for_each_base_fact(ws, n_base, [&](int f) {
                    if (fact_novelty) nov2_sample.push_back(f);
                    else nov2_sample_tags.push_back({-1, f | (1ULL << 63)});
                    return nov2_sample.size() + nov2_sample_tags.size() < kMaxNoveltySample;
                });
            } else {
                for (int v : sampled_vars) {
                    nov2_sample_tags.push_back({v, fdr_atom_tag(v, fdr.read_var_packed(packed, v))});
                }
            }
        }

        const auto lazy_part_key = hash64_2(cur_g_u64, lm_part_key);
        for (int op_id : candidate_ops) {
            guard.check_periodic();
            const bool is_pref_ff =
                (op_pref_ff_tag[static_cast<std::size_t>(op_id)] == expand_id);
            const bool is_pref_lm =
                (op_pref_lm_tag[static_cast<std::size_t>(op_id)] == expand_id);
            const auto& op = active_task.operators[static_cast<std::size_t>(op_id)];
            const bool keep_pure_del_rec_ax =
                probes.v24_axioms && has_recursive_axioms &&
                op.add_effects.empty() && op.cond_effects.empty();
            if (probes.v25_axioms_mem && critical_mem_mode) {
                if (total_emitted >= total_emerg_cap) {
                    dropped_under_mem = true;
                    break;
                }
                if (is_pref_ff || is_pref_lm) {
                    if (pref_emitted >= pref_edge_cap) {
                        dropped_under_mem = true;
                        continue;
                    }
                    ++pref_emitted;
                } else {
                    if (hard_stop_mem_mode || (emergency_mem_mode && !near_best_h)) {
                        dropped_under_mem = true;
                        continue;
                    }
                    if (keep_pure_del_rec_ax) {
                        if (pure_del_emitted >= 16ULL) {
                            dropped_under_mem = true;
                            continue;
                        }
                        ++pure_del_emitted;
                    } else {
                        if (pref_only_edges_under_mem || non_pref_emitted >= non_pref_edge_cap) {
                            dropped_non_pref_edges = true;
                            dropped_under_mem = true;
                            continue;
                        }
                        ++non_pref_emitted;
                    }
                }
            } else if (!is_pref_ff && !is_pref_lm && !keep_pure_del_rec_ax) {
                if (pref_only_edges_under_mem || non_pref_emitted >= non_pref_edge_cap) {
                    dropped_non_pref_edges = true;
                    continue;
                }
                ++non_pref_emitted;
            }
            const bool is_pref_cea =
                (op_pref_cea_tag[static_cast<std::size_t>(op_id)] == expand_id);

            const bool push_ff_pref = probes.lama_pref_union ? (is_pref_ff || is_pref_lm) : is_pref_ff;
            const bool push_lm_pref =
                probes.lama_pref_union
                    ? (is_pref_ff || is_pref_lm)
                    : (use_derived_lm_prefs
                           ? (is_pref_lm || (cur_pref_lm_empty && is_pref_ff))
                           : (is_pref_ff || (cur_pref_ff.empty() && is_pref_lm)));

            std::uint32_t ref;
            int next_g_count = cur_g_count;
            bool newly_inserted_eager = false;
            bool enq_ff = true;
            bool enq_ff_pref = push_ff_pref;
            bool enq_lm = lm_active;
            bool enq_lm_pref = (lm_active && push_lm_pref);
            bool enq_cea = (cea_runtime_active && cur_cea_finite);
            bool enq_cea_pref = (enq_cea && is_pref_cea);
            scratch_fired.clear();
            std::uint32_t lazy_eid = UINT32_MAX;
            if (!use_eager) {
                ++total_emitted;
                lazy_eid = alloc_edge(node_id, op_id);
                ref = pack_edge_ref(lazy_eid);
            } else {
                if (probes.v25_axioms_mem && critical_mem_mode &&
                    eager_new_inserted >= eager_new_cap) {
                    dropped_under_mem = true;
                    break;
                }
                if (op.cond_effects.empty()) {
                    fdr.apply_to_packed_strips(op, packed, next_packed_buf.data());
                } else {
                    fdr.apply_to_packed(op, ws, packed, next_packed_buf.data(), scratch_fired);
                }

                const bool need_ng_or_pot =
                    ((nogoods && nogoods->has_nogoods()) || (potentials && potentials->is_active()) ||
                     (acyclic_deadends && acyclic_deadends->is_active() &&
                      !acyclic_deadends->is_unproductive()) ||
                     (freeze_deadends && freeze_deadends->is_active() &&
                      !freeze_deadends->is_unproductive())) &&
                    num_fdr_vars > 0;
                if (need_ng_or_pot) {
                    ng_changed_vars.clear();
                    ++ng_stamp_id;
                    auto rec_ng = [&](int f) {
                        if (f < 0 || f >= n_base) return;
                        const int v = fdr.fact_to_var(f);
                        if (ng_var_seen_stamp[static_cast<std::size_t>(v)] == ng_stamp_id) return;
                        ng_var_seen_stamp[static_cast<std::size_t>(v)] = ng_stamp_id;
                        if (fdr.read_var_packed(next_packed_buf.data(), v) != fdr.read_var_packed(packed, v)) {
                            ng_changed_vars.push_back(v);
                        }
                    };
                    for (int f : op.add_effects) rec_ng(f);
                    for (int f : op.del_effects) rec_ng(f);
                    for (int ci : scratch_fired) {
                        for (int f : op.cond_effects[static_cast<std::size_t>(ci)].adds) rec_ng(f);
                        for (int f : op.cond_effects[static_cast<std::size_t>(ci)].dels) rec_ng(f);
                    }
                    if (nogoods && nogoods->has_nogoods() &&
                        nogoods->matches_changed(next_packed_buf.data(), ng_changed_vars)) {
                        nogoods->note_pruned();
                        continue;
                    }
                    if (potentials && potentials->is_active() &&
                        potentials->matches_static_changed(next_packed_buf.data(), ng_changed_vars)) {
                        potentials->note_pruned();
                        continue;
                    }
                    if (acyclic_deadends && acyclic_deadends->touches_changed(ng_changed_vars) &&
                        acyclic_deadends->is_dead_end(next_packed_buf.data(), /*full_up=*/false)) {
                        acyclic_deadends->note_pruned();
                        continue;
                    }
                    if (freeze_deadends && freeze_deadends->touches_changed(ng_changed_vars) &&
                        freeze_deadends->is_dead_end(next_packed_buf.data(), /*full_matching=*/false)) {
                        freeze_deadends->note_pruned();
                        continue;
                    }
                }
                if (por_oneshot && por_oneshot->is_active() &&
                    por_oneshot->is_dead_end(next_packed_buf.data())) {
                    continue;
                }

                SearchNodeMeta child_meta;
                child_meta.parent_id = static_cast<std::int32_t>(node_id);
                child_meta.op_id = op_id;
                child_meta.g_depth = cur_g_depth + 1U;
                child_meta.h_ff = cur_h_ff;
                child_meta.h_lm = cur_h_lm_i32;
                child_meta.flags = static_cast<std::uint8_t>(
                    ((push_ff_pref || push_lm_pref) ? 4U : 0U) | (enq_cea_pref ? 8U : 0U));

                auto [new_id, inserted] = visited_insert_state(next_packed_buf.data(), child_meta);
                newly_inserted_eager = inserted;
                if (!inserted) {
                    auto& ex_meta = metas[static_cast<std::size_t>(new_id)];
                    // Already expanded (closed) or dead-end: skip!
                    if (ex_meta.flags & 3U) {
                        continue;
                    }
                    // Unexpanded deferred-evaluation node: re-enqueue ONLY into queues whose
                    // priority strictly improves or that gain first-time preferred status.
                    const bool better_ff = phase_weighted_g
                        ? ((child_g_f + wg_weight * cur_h_ff) <
                           (static_cast<float>(ex_meta.g_depth) + wg_weight * ex_meta.h_ff))
                        : (cur_h_ff < ex_meta.h_ff);
                    const bool better_lm = lm_active && (phase_weighted_g
                        ? ((child_g_f + wg_weight * cur_h_lm_f) <
                           (static_cast<float>(ex_meta.g_depth) +
                            wg_weight * static_cast<float>(ex_meta.h_lm)))
                        : (cur_h_lm_i32 < ex_meta.h_lm));
                    const bool first_pref = !(ex_meta.flags & 4U);
                    enq_ff = better_ff;
                    enq_ff_pref = push_ff_pref && (better_ff || first_pref);
                    enq_lm = better_lm;
                    enq_lm_pref = lm_active && push_lm_pref && (better_lm || first_pref);
                    enq_cea = false;
                    enq_cea_pref = enq_cea_pref && !(ex_meta.flags & 8U);
                    if (!enq_ff && !enq_ff_pref && !enq_lm && !enq_lm_pref && !enq_cea_pref) {
                        continue;
                    }
                    // Never reparent a node that already has a lookahead child (flag 32U),
                    // or when OrbitSymmetry collided onto a distinct symmetric concrete state!
                    const bool exact_concrete_match =
                        !orbit_active ||
                        (std::memcmp(arena.get(new_id), next_packed_buf.data(),
                                     static_cast<std::size_t>(words_per_state) *
                                         sizeof(std::uint64_t)) == 0);
                    if (exact_concrete_match && (ex_meta.flags & 32U) == 0U &&
                        (better_lm || (!lm_active && better_ff) ||
                         (lm_active && cur_h_lm_i32 == ex_meta.h_lm && better_ff))) {
                        ex_meta.parent_id = static_cast<std::int32_t>(node_id);
                        ex_meta.op_id = op_id;
                        ex_meta.g_depth = cur_g_depth + 1U;
                    }
                    if (better_ff) ex_meta.h_ff = cur_h_ff;
                    if (better_lm) ex_meta.h_lm = cur_h_lm_i32;
                    if (enq_ff_pref || enq_lm_pref) ex_meta.flags |= 4U;
                    if (enq_cea_pref) ex_meta.flags |= 8U;
                } else {
                    ++eager_new_inserted;
                    ++total_emitted;
                    if (nogoods) node_ng_epoch.push_back(nogoods->clause_epoch());
                    ++res.generated;
                    if (solved_child(new_id, next_ws, &ws, packed, &op, &scratch_fired)) return true;
                    if (!high_mem_mode) {
                        next_g_count = fast_goal_path
                            ? fdr.count_unsatisfied_goals_packed(next_packed_buf.data())
                            : count_unsat_goals(active_task, next_ws);
                    }
                }
                ref = pack_node_ref(new_id);
            }

            // In the spare trial (or LM-free / stochastic / round-seeded phases) randomize only
            // the final tie-break, preserving heuristic priorities and preferred memberships.
            const bool rand_op_seq =
                (phase == SearchPhase::Diversified || phase_lm_free || phase_stochastic ||
                 phase_frontier_escape || (probes.v27_portfolio && round_seed != 0ULL));
            const auto op_seq = rand_op_seq
                ? static_cast<std::uint32_t>(
                      splitmix64(static_cast<std::uint64_t>(seq++) ^ round_seed))
                : seq++;

            // Defer non-preferred pure-transfer operators into non-depleted recipients on high-fanout
            // states: keep in Q_FF (100% complete; penalized +2 under v24_deadends so real load/move
            // ops expand before transfer siblings) while avoiding flooding aux queues.
            const bool defer_pure_xfer =
                probes.v23_potentials && !is_pref_ff && !is_pref_lm &&
                candidate_ops.size() > 64 && potentials && potentials->is_active() &&
                potentials->is_pure_transfer_op(op_id) &&
                potentials->pure_transfer_dst_height(op_id, packed) > 0;

            const float eff_qff_h =
                (q_ff_prio_override >= 0.0f) ? q_ff_prio_override : cur_h_ff;
            if (enq_ff) {
                const float base_qff_h =
                    (probes.v24_deadends && defer_pure_xfer) ? (eff_qff_h + 2.0f) : eff_qff_h;
                const float qff_h =
                    phase_weighted_g ? (child_g_f + wg_weight * base_qff_h) : base_qff_h;
                push_queue(Q_FF, OpenEntry{qff_h, tie_for_ff, op_seq, ref});
            }
            if (enq_ff_pref) {
                const float pref_base_h =
                    (q_ff_prio_override >= 0.0f) ? (0.5f * (cur_h_ff + q_ff_prio_override)) : cur_h_ff;
                const float qffp_h =
                    phase_weighted_g ? (child_g_f + wg_weight * pref_base_h) : pref_base_h;
                push_queue(Q_FF_PREF, OpenEntry{qffp_h, tie_for_ff, op_seq, ref});
            }
            auto recycle_if_unused_edge = [&]() {
                if (!use_eager && use_edge_recycling &&
                    edge_refcnt_[static_cast<std::size_t>(lazy_eid)] == 0U) {
                    edges_[static_cast<std::size_t>(lazy_eid)].op_id = -1;
                    free_edges_.push_back(lazy_eid);
                }
            };
            if (defer_pure_xfer) {
                recycle_if_unused_edge();
                continue;
            }
            if (lm_active) {
                const float qlm_h =
                    phase_weighted_g ? (child_g_f + wg_weight * cur_h_lm_f) : cur_h_lm_f;
                if (enq_lm && !high_mem_mode &&
                    (!shed_aux_queues || (probes.v24_axioms && has_recursive_axioms))) {
                    push_queue(Q_LM, OpenEntry{qlm_h, tie_for_lm, op_seq, ref});
                }
                if (enq_lm_pref) {
                    push_queue(Q_LM_PREF, OpenEntry{qlm_h, tie_for_lm, op_seq, ref});
                }
            }
            if (!high_mem_mode && !shed_aux_queues && cea_runtime_active && cur_cea_finite) {
                if (enq_cea) {
                    push_queue(Q_CEA, OpenEntry{cur_h_cea_f, cur_h_ff, op_seq, ref});
                }
                if (enq_cea_pref) {
                    push_queue(Q_CEA_PREF, OpenEntry{cur_h_cea_f, cur_h_ff, op_seq, ref});
                }
            }
            if (!high_mem_mode && !shed_aux_queues && cur_res_active) {
                if (enq_ff) {
                    push_queue(Q_RES, OpenEntry{cur_res_score_f, cur_h_ff, op_seq, ref});
                }
                if (enq_ff_pref || enq_lm_pref) {
                    push_queue(Q_RES_PREF, OpenEntry{cur_res_score_f, cur_h_ff, op_seq, ref});
                }
            }

            const bool q_nov_rss_blocked =
                probes.v29_search_sched && q_nov_mem_cleared;
            const bool keep_nov_in_high_mem =
                probes.v28_plateau_mem && high_mem_mode && !emergency_mem_mode &&
                !shed_aux_queues && !q_nov_rss_blocked;
            if ((high_mem_mode && !keep_nov_in_high_mem) || shed_aux_queues) {
                recycle_if_unused_edge();
                continue;
            }
            if (use_eager && !newly_inserted_eager) continue;
            if (phase_type_based && !high_mem_mode) {
                push_type(static_cast<int>(cur_h_ff), cur_g_depth + 1U, ref);
            }
            if (q_nov_rss_blocked) {
                recycle_if_unused_edge();
                continue;
            }
            if (use_eager && !fact_novelty) {
                changed_vars.clear();
                const std::uint64_t* child_nov_pk =
                    orbit_active ? canon_packed_buf.data() : next_packed_buf.data();
                if (num_fdr_vars > 0) {
                    if (orbit_active) {
                        const std::uint64_t* parent_nov_pk = canon_arena.get(node_id);
                        orbit_sym->for_each_diff_var(
                            parent_nov_pk, child_nov_pk, [&](int v, int nv) noexcept {
                                changed_vars.push_back(ChangedVar{v, fdr_atom_tag(v, nv)});
                            });
                    } else {
                        ++nov_op_stamp;
                        auto check_fact_var = [&](int f) {
                            if (f < 0 || f >= n_base) return;
                            const int v = fdr.fact_to_var(f);
                            if (var_seen_stamp[static_cast<std::size_t>(v)] == nov_op_stamp) {
                                return;
                            }
                            var_seen_stamp[static_cast<std::size_t>(v)] = nov_op_stamp;
                            const int old_val = fdr.read_var_packed(packed, v);
                            const int new_val = fdr.read_var_packed(next_packed_buf.data(), v);
                            if (new_val != old_val) {
                                changed_vars.push_back(ChangedVar{v, fdr_atom_tag(v, new_val)});
                            }
                        };
                        for (int f : op.add_effects) check_fact_var(f);
                        for (int f : op.del_effects) check_fact_var(f);
                        for (int ce_idx : scratch_fired) {
                            const CondEffect& ce =
                                op.cond_effects[static_cast<std::size_t>(ce_idx)];
                            for (int f : ce.adds) check_fact_var(f);
                            for (int f : ce.dels) check_fact_var(f);
                        }
                    }
                }

                const std::uint64_t part_key =
                    hash64_2(static_cast<std::uint64_t>(next_g_count), lm_part_key);
                int novelty = 3;
                if (!changed_vars.empty()) {
                    for (const auto& cv : changed_vars) {
                        if (mark_nov1(hash64_2(part_key, cv.tag))) novelty = 1;
                    }
                    if (novelty != 1 && in_plateau) {
                        auto mark_pair = [&](std::uint64_t a, std::uint64_t b) {
                            const auto key = hash64_3(part_key, std::min(a, b), std::max(a, b));
                            if (mark_nov2(key & kNov2Mask)) novelty = 2;
                        };
                        for (std::size_t i = 0; i < changed_vars.size(); ++i) {
                            const auto& cv = changed_vars[i];
                            for (int v : sampled_vars) {
                                if (cv.var == v) continue;
                                const int value = fdr.read_var_packed(child_nov_pk, v);
                                mark_pair(cv.tag, fdr_atom_tag(v, value));
                            }
                            for (std::size_t j = i + 1; j < changed_vars.size(); ++j) {
                                mark_pair(cv.tag, changed_vars[j].tag);
                            }
                        }
                    }
                } else {
                    if (num_fdr_vars <= 0) {
                        for (int f : op.add_effects) {
                            if (f >= 0 && f < active_task.num_facts && !ws.test(f)) {
                                const std::uint64_t tag =
                                    static_cast<std::uint64_t>(f) | (1ULL << 63);
                                if (mark_nov1(hash64_2(part_key, tag))) {
                                    novelty = 1;
                                }
                            }
                        }
                    }
                    if (novelty != 1 && next_g_count < cur_g_count) {
                        novelty = 1;
                    }
                }
                push_queue(Q_NOV,
                           OpenEntry{static_cast<float>(novelty), tie_nov, op_seq, ref});
                continue;
            }

            // Lazy edges use only unconditional adds. Eager fact novelty also
            // sees conditional adds triggered in the parent state.
            auto added_facts = [&](auto visit) {
                for (int f : op.add_effects) if (f >= 0 && f < active_task.num_facts && !ws.test(f)) visit(f);
                for (int index : scratch_fired) {
                    for (int f : op.cond_effects[index].adds) if (f >= 0 && f < active_task.num_facts && !ws.test(f)) visit(f);
                }
            };
            auto atom = [&](int f) -> NovSampleTag {
                if (f < n_base && num_fdr_vars > 0) {
                    int v = fdr.fact_to_var(f);
                    return {v, fdr_atom_tag(v, fdr.fact_to_val(f))};
                }
                return {-1, f | (1ULL << 63)};
            };
            const auto key = fact_novelty ? cur_g_u64 : lazy_part_key;
            bool fresh = next_g_count < cur_g_count;
            added_facts([&](int f) {
                const auto tag = fact_novelty ? static_cast<std::uint64_t>(f) : atom(f).tag;
                fresh |= mark_nov1(hash64_2(key, tag));
            });
            const bool pure_del_nov =
                probes.v24_axioms && has_recursive_axioms &&
                op.add_effects.empty() && scratch_fired.empty();
            auto pure_del_atoms = [&](auto visit) {
                if (!pure_del_nov || num_fdr_vars <= 0) return;
                for (int f : op.del_effects) {
                    if (f >= 0 && f < n_base && ws.test(f)) {
                        const int v = fdr.fact_to_var(f);
                        const int nv = fdr.var_none_val(v);
                        if (nv >= 0) {
                            visit(NovSampleTag{v, fdr_atom_tag(v, nv)});
                        }
                    }
                }
            };
            pure_del_atoms([&](const NovSampleTag& a) {
                const auto tag = fact_novelty ? (a.tag | (1ULL << 62)) : a.tag;
                fresh |= mark_nov1(hash64_2(key, tag));
            });
            if (fresh) {
                push_queue(Q_NOV, OpenEntry{1.0f, tie_nov, op_seq, ref});
            } else if (in_plateau && !high_mem_mode) {
                added_facts([&](int f) {
                    if (fact_novelty) {
                        for (int other : nov2_sample) {
                            const auto salt = std::min(f, other) * 0x9e3779b97f4a7c15ULL;
                            const auto hash = hash64_2(key ^ salt, std::max(f, other));
                            fresh |= mark_nov2(hash & kNov1Mask);
                        }
                    } else {
                        const auto a = atom(f);
                        for (const auto& b : nov2_sample_tags) {
                            if (a.var >= 0 && a.var == b.var) continue;
                            const auto hash = hash64_3(key, std::min(a.tag, b.tag), std::max(a.tag, b.tag));
                            fresh |= mark_nov2(hash & kNov2Mask);
                        }
                    }
                });
                pure_del_atoms([&](const NovSampleTag& a) {
                    if (fact_novelty) {
                        const auto dtag = a.tag | (1ULL << 62);
                        for (int other : nov2_sample) {
                            const auto hash =
                                hash64_3(key, dtag, static_cast<std::uint64_t>(other));
                            fresh |= mark_nov2(hash & kNov1Mask);
                        }
                    } else {
                        for (const auto& b : nov2_sample_tags) {
                            if (a.var >= 0 && a.var == b.var) continue;
                            const auto hash =
                                hash64_3(key, std::min(a.tag, b.tag), std::max(a.tag, b.tag));
                            fresh |= mark_nov2(hash & kNov2Mask);
                        }
                    }
                });
                if (fresh) push_queue(Q_NOV, OpenEntry{2.0f, tie_nov, op_seq, ref});
            }
            recycle_if_unused_edge();
        }
        return false;
    };

    // YAHSP Concrete Relaxed-Plan Lookahead (Vidal, ICAPS 2004):
    // greedily executes applicable prefix operators from the already-extracted h_FF relaxed plan,
    // advancing up to 64 concrete steps per RPG evaluation while maintaining exact visited,
    // landmark, nogood, and completeness invariants.
    auto run_lookahead = [&](std::uint32_t start_id,
                             const WorkingState& start_ws,
                             const std::uint64_t* start_packed,
                             float start_h_ff,
                             int start_h_lm,
                             std::uint32_t start_g_depth,
                             const std::vector<int>& plan_ops) -> bool {
        if (!probes.lookahead || high_mem_mode || has_recursive_axioms || plan_ops.size() < 2) {
            return false;
        }
        constexpr int kMaxLookaheadSteps = 64;
        constexpr std::size_t kMaxLookaheadScan = 256;
        const std::size_t scan_len = std::min<std::size_t>(plan_ops.size(), kMaxLookaheadScan);
        rp_used.assign(scan_len, 0);
        la_ws = start_ws;
        std::memcpy(la_packed.data(),
                    start_packed,
                    static_cast<std::size_t>(words_per_state) * sizeof(std::uint64_t));

        std::uint32_t cur_id = start_id;
        std::uint32_t cur_g = start_g_depth;
        std::uint32_t cur_lm_off =
            lm_active ? metas[static_cast<std::size_t>(start_id)].lm_word_offset : 0U;
        int cur_h_lm = start_h_lm;
        int cur_la_goals = fast_goal_path
                               ? fdr.count_unsatisfied_goals_packed(la_packed.data())
                               : -1;
        int steps_taken = 0;
        std::size_t first_unused = 0;
        const int nb = active_task.num_base_facts;

        while (steps_taken < kMaxLookaheadSteps) {
            guard.check_periodic();
            while (first_unused < scan_len && rp_used[first_unused]) {
                ++first_unused;
            }
            if (first_unused >= scan_len) break;

            bool advanced = false;
            for (std::size_t idx = first_unused; idx < scan_len; ++idx) {
                if (rp_used[idx]) continue;
                const int op_id = plan_ops[idx];
                const GroundOperator& op = active_task.operators[static_cast<std::size_t>(op_id)];
                if (!active_task.is_applicable(op, la_ws)) continue;

                rp_used[idx] = 1;
                scratch_fired.clear();
                if (op.cond_effects.empty()) {
                    fdr.apply_to_packed_strips(op, la_packed.data(), next_packed_buf.data());
                } else {
                    fdr.apply_to_packed(op, la_ws, la_packed.data(), next_packed_buf.data(),
                                        scratch_fired);
                }

                const bool need_la_ng_or_pot =
                    ((nogoods && nogoods->has_nogoods()) || (potentials && potentials->is_active())) &&
                    num_fdr_vars > 0;
                if (need_la_ng_or_pot) {
                    ng_changed_vars.clear();
                    ++ng_stamp_id;
                    auto rec_la_ng = [&](int f) {
                        if (f < 0 || f >= nb) return;
                        const int v = fdr.fact_to_var(f);
                        if (ng_var_seen_stamp[static_cast<std::size_t>(v)] == ng_stamp_id) return;
                        ng_var_seen_stamp[static_cast<std::size_t>(v)] = ng_stamp_id;
                        if (fdr.read_var_packed(next_packed_buf.data(), v) !=
                            fdr.read_var_packed(la_packed.data(), v)) {
                            ng_changed_vars.push_back(v);
                        }
                    };
                    for (int f : op.add_effects) rec_la_ng(f);
                    for (int f : op.del_effects) rec_la_ng(f);
                    for (int ci : scratch_fired) {
                        for (int f : op.cond_effects[static_cast<std::size_t>(ci)].adds) rec_la_ng(f);
                        for (int f : op.cond_effects[static_cast<std::size_t>(ci)].dels) rec_la_ng(f);
                    }
                    if (nogoods && nogoods->has_nogoods() &&
                        nogoods->matches_changed(next_packed_buf.data(), ng_changed_vars)) {
                        nogoods->note_pruned();
                        continue;
                    }
                    if (potentials && potentials->is_active() &&
                        potentials->matches_static_changed(next_packed_buf.data(), ng_changed_vars)) {
                        potentials->note_pruned();
                        continue;
                    }
                }
                if (acyclic_deadends &&
                    acyclic_deadends->is_dead_end(next_packed_buf.data(), /*full_up=*/false)) {
                    acyclic_deadends->note_pruned();
                    continue;
                }
                if (freeze_deadends && freeze_deadends->is_active() &&
                    !freeze_deadends->is_unproductive() &&
                    freeze_deadends->is_dead_end(next_packed_buf.data(), /*full_matching=*/false)) {
                    freeze_deadends->note_pruned();
                    continue;
                }

                // Non-destructive guard: do not let delete-relaxed lookahead clobber an already
                // achieved goal or landmark (skip destructive step BEFORE inserting into visited).
                int next_la_goals = cur_la_goals;
                bool is_goal_step = false;
                if (fast_goal_path) {
                    next_la_goals = fdr.count_unsatisfied_goals_packed(next_packed_buf.data());
                    is_goal_step = (next_la_goals == 0);
                    if (!is_goal_step && next_la_goals > cur_la_goals) {
                        continue;
                    }
                }
                int step_h_lm = cur_h_lm;
                bool unpacked_next_ws = false;
                if (!is_goal_step && (!fast_goal_path || lm_active)) {
                    if (use_dred) {
                        eval_axioms_from_parent(la_ws, la_packed.data(), next_packed_buf.data(),
                                                op, &scratch_fired, next_ws);
                    } else {
                        fdr.unpack(next_packed_buf.data(), next_ws);
                        if (has_axioms) {
                            guard.check_periodic(true);
                            fast_axioms.evaluate(next_ws);
                        }
                    }
                    unpacked_next_ws = true;
                    if (!fast_goal_path) {
                        is_goal_step = active_task.is_goal(next_ws);
                    }
                    if (!is_goal_step && lm_active) {
                        const std::uint64_t* parent_lm_ptr = lm_arena.ptr(cur_lm_off);
                        step_h_lm =
                            lm_graph.evaluate_h(next_ws, parent_lm_ptr, scratch_lm_reached_.data());
                        if (step_h_lm > cur_h_lm) {
                            continue;
                        }
                    }
                }

                SearchNodeMeta la_meta;
                la_meta.parent_id = static_cast<std::int32_t>(cur_id);
                la_meta.op_id = op_id;
                la_meta.g_depth = cur_g + 1U;
                la_meta.h_ff = start_h_ff;
                la_meta.h_lm = step_h_lm;
                la_meta.flags = (steps_taken == 0) ? 4U : 0U;

                auto [new_id, inserted] = visited_insert_state(next_packed_buf.data(), la_meta);
                if (!inserted) {
                    continue;
                }
                if (nogoods) node_ng_epoch.push_back(nogoods->clause_epoch());
                metas[static_cast<std::size_t>(cur_id)].flags |= 32U;
                ++res.generated;

                if (is_goal_step) {
                    double suffix_cost = 0.0;
                    auto suffix_plan = reconstruct_plan(active_task, metas, new_id, suffix_cost);
                    return finalize_solved_plan(std::move(suffix_plan), suffix_cost);
                }

                if (unpacked_next_ws) {
                    la_ws.words.swap(next_ws.words);
                } else {
                    fdr.unpack(next_packed_buf.data(), la_ws);
                }

                if (lm_active) {
                    const std::uint64_t* parent_lm_ptr = lm_arena.ptr(cur_lm_off);
                    if (std::memcmp(scratch_lm_reached_.data(),
                                    parent_lm_ptr,
                                    lm_words * sizeof(std::uint64_t)) == 0) {
                        metas[static_cast<std::size_t>(new_id)].lm_word_offset = cur_lm_off;
                    } else {
                        const std::uint32_t next_lm_off = lm_arena.allocate();
                        std::memcpy(lm_arena.ptr(next_lm_off),
                                    scratch_lm_reached_.data(),
                                    lm_words * sizeof(std::uint64_t));
                        metas[static_cast<std::size_t>(new_id)].lm_word_offset = next_lm_off;
                        cur_lm_off = next_lm_off;
                    }
                    metas[static_cast<std::size_t>(new_id)].h_lm = step_h_lm;
                    cur_h_lm = step_h_lm;
                }

                // Enqueue every newly inserted lookahead state into Q_FF (100% completeness).
                // For step 1 (direct preferred child of start_id), ALSO enqueue into Q_FF_PREF and
                // Q_LM_PREF so lazy expand_state never drops the #1 preferred operator on duplicate!
                const bool rand_la_seq =
                    (phase == SearchPhase::Diversified || phase_lm_free || phase_stochastic ||
                     (probes.v27_portfolio && round_seed != 0ULL));
                const auto step_seq = rand_la_seq
                                          ? static_cast<std::uint32_t>(splitmix64(
                                                static_cast<std::uint64_t>(seq++) ^ round_seed))
                                          : seq++;
                const std::uint32_t step_ref = pack_node_ref(new_id);
                const float la_step_g = static_cast<float>(cur_g + 1U);
                const float la_step_ff =
                    phase_weighted_g ? (la_step_g + wg_weight * start_h_ff) : start_h_ff;
                const float la_step_ff_tie = phase_weighted_g ? start_h_ff : 0.0f;
                push_queue(Q_FF, OpenEntry{la_step_ff, la_step_ff_tie, step_seq, step_ref});
                if (steps_taken == 0) {
                    push_queue(Q_FF_PREF, OpenEntry{la_step_ff, la_step_ff_tie, step_seq, step_ref});
                    if (lm_active) {
                        const float la_step_lm =
                            phase_weighted_g
                                ? (la_step_g + wg_weight * static_cast<float>(start_h_lm))
                                : static_cast<float>(start_h_lm);
                        push_queue(Q_LM_PREF,
                                   OpenEntry{la_step_lm,
                                             probes.lm_fifo ? 0.0f : start_h_ff,
                                             step_seq,
                                             step_ref});
                    }
                }

                la_packed.swap(next_packed_buf);
                cur_la_goals = next_la_goals;
                cur_id = new_id;
                ++cur_g;
                ++steps_taken;
                advanced = true;
                break;
            }
            if (!advanced) break;
        }

        if (steps_taken >= 2) {
            const float la_h_hint = std::max(0.0f, start_h_ff - 1.0f);
            auto& end_meta = metas[static_cast<std::size_t>(cur_id)];
            end_meta.h_ff = la_h_hint;
            end_meta.flags |= static_cast<std::uint8_t>(4U | 16U);
            ++la_attempts;
            const bool rand_end_seq =
                (phase == SearchPhase::Diversified || phase_lm_free || phase_stochastic ||
                 (probes.v27_portfolio && round_seed != 0ULL));
            const auto la_seq = rand_end_seq
                                    ? static_cast<std::uint32_t>(splitmix64(
                                          static_cast<std::uint64_t>(seq++) ^ round_seed))
                                    : seq++;
            const std::uint32_t la_ref = pack_node_ref(cur_id);
            const float la_end_g = static_cast<float>(cur_g);
            const float la_end_ff =
                phase_weighted_g ? (la_end_g + wg_weight * la_h_hint) : la_h_hint;
            const float la_end_ff_tie = phase_weighted_g ? la_h_hint : 0.0f;
            push_queue(Q_FF_PREF, OpenEntry{la_end_ff, la_end_ff_tie, la_seq, la_ref});
            if (lm_active) {
                const float la_end_lm =
                    phase_weighted_g
                        ? (la_end_g + wg_weight * static_cast<float>(cur_h_lm))
                        : static_cast<float>(cur_h_lm);
                push_queue(Q_LM_PREF,
                           OpenEntry{la_end_lm,
                                     probes.lm_fifo ? 0.0f : la_h_hint,
                                     la_seq,
                                     la_ref});
            }
            if (phase_type_based && !high_mem_mode) {
                push_type(static_cast<int>(la_h_hint), cur_g, la_ref);
            }
        }
        return false;
    };

    // Zero-side-effect direct root relaxed-plan execution check: solves low-interaction tasks
    // on root expansion without inserting any non-goal states into visited or perturbing initial LAMA.
    auto try_root_rp_solve = [&]() -> bool {
        if (!phase_any_lookahead || has_recursive_axioms || root_rp_ops.size() < 2) return false;
        const std::size_t scan_len = std::min<std::size_t>(root_rp_ops.size(), 256);
        rp_used.assign(scan_len, 0);
        la_ws = start_ws;
        std::vector<int> direct_ops;
        direct_ops.reserve(scan_len);
        std::size_t first_unused = 0;
        for (int step = 0; step < 64; ++step) {
            guard.check_periodic();
            while (first_unused < scan_len && rp_used[first_unused]) ++first_unused;
            if (first_unused >= scan_len) break;
            bool advanced = false;
            for (std::size_t idx = first_unused; idx < scan_len; ++idx) {
                if (rp_used[idx]) continue;
                const int op_id = root_rp_ops[idx];
                const GroundOperator& op = active_task.operators[static_cast<std::size_t>(op_id)];
                if (!active_task.is_applicable(op, la_ws)) continue;
                rp_used[idx] = 1;
                active_task.apply(op, la_ws, next_ws, scratch_fired);
                if (has_axioms) fast_axioms.evaluate(next_ws);
                la_ws.words.swap(next_ws.words);
                direct_ops.push_back(op_id);
                if (active_task.is_goal(la_ws)) {
                    std::vector<std::string> suffix_plan;
                    suffix_plan.reserve(direct_ops.size());
                    double suffix_cost = 0.0;
                    for (int oid : direct_ops) {
                        suffix_plan.emplace_back(active_task.op_name(oid));
                        suffix_cost += active_task.operators[static_cast<std::size_t>(oid)].cost;
                    }
                    return finalize_solved_plan(std::move(suffix_plan), suffix_cost);
                }
                advanced = true;
                break;
            }
            if (!advanced) break;
        }
        return false;
    };

    // Randomized Monte-Carlo / novelty-first plateau escape bursts (v28_plateau_mem):
    // Launches up to 16 short probes (length 8..32) from a plateau state, inserting concrete
    // states with exact (parent_id, op_id) links and evaluating endpoints into Q_FF/Q_NOV/Q_LM.
    std::uint64_t mc_rng = splitmix64(0x9e3779b97f4a7c15ULL ^ round_seed ^
                                      static_cast<std::uint64_t>(round));
    const bool allow_mc_burst =
        probes.v28_plateau_mem && !has_recursive_axioms &&
        (phase_frontier_escape || (phase_stochastic && round >= 2));
    std::size_t last_mc_burst_exp = 0;
    double last_mc_burst_sec = -1e9;
    std::vector<int> mc_cands;
    std::vector<int> mc_pref_tmp;
    std::vector<std::uint64_t> mc_packed(static_cast<std::size_t>(words_per_state), 0ULL);
    WorkingState mc_ws(active_task.num_facts);
    auto run_mc_escape_burst = [&](std::uint32_t start_id,
                                   const WorkingState& start_w,
                                   const std::uint64_t* start_pk,
                                   std::uint32_t start_g_depth,
                                   const std::vector<int>& start_pref_ff) -> bool {
        if (!allow_mc_burst || high_mem_mode || emergency_mem_mode) return false;
        const double burst_start = guard.elapsed_sec();
        if (return_by > 0.0 && burst_start >= return_by - 0.15) return false;
        last_mc_burst_exp = res.expanded;
        last_mc_burst_sec = burst_start;
        constexpr int kNumProbes = 16;
        for (int p = 0; p < kNumProbes; ++p) {
            guard.check_periodic();
            if (return_by > 0.0 && guard.elapsed_sec() >= return_by - 0.1) break;
            if (guard.elapsed_sec() - burst_start >= 0.35) break;
            mc_rng = splitmix64(mc_rng);
            const int walk_len = 8 + static_cast<int>(mc_rng % 25ULL); // 8..32
            std::uint32_t cur_id = start_id;
            std::uint32_t cur_g = start_g_depth;
            std::uint32_t cur_lm_off =
                lm_active ? metas[static_cast<std::size_t>(start_id)].lm_word_offset : UINT32_MAX;
            std::int32_t cur_lm_val =
                lm_active ? metas[static_cast<std::size_t>(start_id)].h_lm : 0;
            mc_ws = start_w;
            std::memcpy(mc_packed.data(), start_pk,
                        static_cast<std::size_t>(words_per_state) * sizeof(std::uint64_t));
            int steps_done = 0;
            bool endpoint_new = false;
            for (int st = 0; st < walk_len; ++st) {
                mc_cands.clear();
                sg.generate_applicable(mc_packed.data(), mc_ws, mc_cands);
                if (por_oneshot && por_oneshot->is_active() && !mc_cands.empty()) {
                    if (por_oneshot->filter_applicable(mc_packed.data(), mc_cands) ||
                        mc_cands.empty()) {
                        break;
                    }
                }
                if (mc_cands.empty()) break;
                int chosen_op = -1;
                mc_rng = splitmix64(mc_rng);
                if (st == 0 && !start_pref_ff.empty() && (mc_rng % 100ULL) < 60ULL) {
                    mc_rng = splitmix64(mc_rng);
                    const int pref_cand =
                        start_pref_ff[static_cast<std::size_t>(mc_rng % start_pref_ff.size())];
                    if (std::find(mc_cands.begin(), mc_cands.end(), pref_cand) != mc_cands.end()) {
                        chosen_op = pref_cand;
                    }
                }
                if (chosen_op < 0) {
                    // Pick lowest-frequency or random applicable op (65% novelty-guided, 35% uniform)
                    if (use_fact_freq && (mc_rng % 100ULL) < 65ULL && mc_cands.size() > 1ULL) {
                        std::uint32_t best_freq = std::numeric_limits<std::uint32_t>::max();
                        const std::size_t trials = std::min<std::size_t>(mc_cands.size(), 6ULL);
                        for (std::size_t ti = 0; ti < trials; ++ti) {
                            mc_rng = splitmix64(mc_rng);
                            const int cand_op =
                                mc_cands[static_cast<std::size_t>(mc_rng % mc_cands.size())];
                            const auto& op_c = active_task.operators[static_cast<std::size_t>(cand_op)];
                            std::uint32_t f_score = 0U;
                            for (int af : op_c.add_effects) {
                                if (af >= 0 && af < active_task.num_base_facts) {
                                    const std::size_t slot =
                                        (num_fdr_vars > 0)
                                            ? static_cast<std::size_t>(
                                                  fdr_atom_tag(fdr.fact_to_var(af),
                                                               fdr.fact_to_val(af)) &
                                                  4095ULL)
                                            : (static_cast<std::size_t>(af) & 4095ULL);
                                    f_score += fact_visit_freq[slot];
                                }
                            }
                            if (f_score < best_freq) {
                                best_freq = f_score;
                                chosen_op = cand_op;
                            }
                        }
                    }
                    if (chosen_op < 0) {
                        mc_rng = splitmix64(mc_rng);
                        chosen_op = mc_cands[static_cast<std::size_t>(mc_rng % mc_cands.size())];
                    }
                }
                const auto& op = active_task.operators[static_cast<std::size_t>(chosen_op)];
                scratch_fired.clear();
                if (op.cond_effects.empty()) {
                    fdr.apply_to_packed_strips(op, mc_packed.data(), next_packed_buf.data());
                } else {
                    fdr.apply_to_packed(op, mc_ws, mc_packed.data(), next_packed_buf.data(),
                                        scratch_fired);
                }
                if (nogoods && nogoods->has_nogoods() &&
                    nogoods->matches_any(next_packed_buf.data())) {
                    break;
                }
                if (potentials && potentials->is_active() &&
                    potentials->matches_static(next_packed_buf.data())) {
                    break;
                }
                if (acyclic_deadends && acyclic_deadends->is_active() &&
                    !acyclic_deadends->is_unproductive() &&
                    acyclic_deadends->is_dead_end(next_packed_buf.data(), /*full_up=*/false)) {
                    break;
                }
                if (freeze_deadends && freeze_deadends->is_active() &&
                    !freeze_deadends->is_unproductive() &&
                    freeze_deadends->is_dead_end(next_packed_buf.data(), /*full_matching=*/false)) {
                    break;
                }
                fdr.unpack(next_packed_buf.data(), next_ws);
                if (has_axioms) fast_axioms.evaluate(next_ws);
                if (lm_active) {
                    const std::uint64_t* par_lm_ptr = lm_arena.ptr(cur_lm_off);
                    cur_lm_val = lm_graph.evaluate_h(next_ws, par_lm_ptr,
                                                     scratch_lm_reached_.data());
                }
                SearchNodeMeta step_meta;
                step_meta.parent_id = static_cast<std::int32_t>(cur_id);
                step_meta.op_id = chosen_op;
                step_meta.g_depth = cur_g + 1U;
                step_meta.h_ff = best_h_ff;
                step_meta.h_lm = cur_lm_val;
                step_meta.flags = 0U;
                auto [nid, ins] = visited_insert_state(next_packed_buf.data(), step_meta);
                if (ins) {
                    if (nogoods) node_ng_epoch.push_back(nogoods->clause_epoch());
                    metas[static_cast<std::size_t>(cur_id)].flags |= 32U;
                    ++res.generated;
                    if (lm_active) {
                        const std::uint64_t* par_lm_ptr = lm_arena.ptr(cur_lm_off);
                        if (std::memcmp(scratch_lm_reached_.data(), par_lm_ptr,
                                        lm_words * sizeof(std::uint64_t)) == 0) {
                            metas[static_cast<std::size_t>(nid)].lm_word_offset = cur_lm_off;
                        } else {
                            const std::uint32_t next_off = lm_arena.allocate();
                            std::memcpy(lm_arena.ptr(next_off), scratch_lm_reached_.data(),
                                        lm_words * sizeof(std::uint64_t));
                            metas[static_cast<std::size_t>(nid)].lm_word_offset = next_off;
                            cur_lm_off = next_off;
                        }
                    }
                    if (solved_child(nid, next_ws, &mc_ws, mc_packed.data(), &op, &scratch_fired)) {
                        return true;
                    }
                    // Keep visited 100% complete: enqueue every newly inserted MC walk state into Q_FF.
                    const std::uint32_t mref = pack_node_ref(nid);
                    const std::uint32_t mseq = static_cast<std::uint32_t>(
                        splitmix64(static_cast<std::uint64_t>(seq++) ^ round_seed));
                    const float mc_step_h =
                        phase_weighted_g
                            ? (static_cast<float>(cur_g + 1U) + wg_weight * best_h_ff)
                            : best_h_ff;
                    push_queue(Q_FF, OpenEntry{mc_step_h, phase_weighted_g ? best_h_ff : 0.0f, mseq, mref});
                    endpoint_new = true;
                } else {
                    if ((metas[static_cast<std::size_t>(nid)].flags & 2U) != 0U) break;
                    if (orbit_active &&
                        std::memcmp(arena.get(nid), next_packed_buf.data(),
                                    static_cast<std::size_t>(words_per_state) *
                                        sizeof(std::uint64_t)) != 0) {
                        break;
                    }
                    if (lm_active) {
                        if (metas[static_cast<std::size_t>(nid)].lm_word_offset == UINT32_MAX) {
                            break;
                        }
                        cur_lm_off = metas[static_cast<std::size_t>(nid)].lm_word_offset;
                    }
                    endpoint_new = false;
                }
                mc_ws.words.swap(next_ws.words);
                mc_packed.swap(next_packed_buf);
                cur_id = nid;
                ++cur_g;
                ++steps_done;
            }
            if (steps_done > 0 && endpoint_new &&
                (metas[static_cast<std::size_t>(cur_id)].flags & 3U) == 0U) {
                mc_pref_tmp.clear();
                const double eh = heuristic.evaluate(mc_ws, guard, mc_pref_tmp, nullptr);
                if (eh != Heuristic::DEAD_END) {
                    const float eh_f = static_cast<float>(eh);
                    const float eff_eh = update_and_eval_freq_h(mc_ws, mc_packed.data(), eh_f);
                    metas[static_cast<std::size_t>(cur_id)].h_ff = eh_f;
                    const std::uint32_t eref = pack_node_ref(cur_id);
                    const std::uint32_t eseq =
                        static_cast<std::uint32_t>(splitmix64(static_cast<std::uint64_t>(seq++) ^ round_seed));
                    push_queue(Q_FF, OpenEntry{eff_eh, 0.0f, eseq, eref});
                    push_queue(Q_NOV, OpenEntry{1.0f, eh_f, eseq, eref});
                    if (lm_active) {
                        push_queue(Q_LM, OpenEntry{static_cast<float>(cur_lm_val), eh_f, eseq, eref});
                    }
                } else {
                    metas[static_cast<std::size_t>(cur_id)].flags |= 2U;
                }
            }
        }
        return false;
    };

    ++res.expanded;
    if (try_root_rp_solve()) {
        return true;
    }
    if ((phase_full_lookahead || (phase_slow_lookahead && root_eval_dt >= 0.008)) &&
        run_lookahead(root_id,
                      start_ws,
                      cur_packed_buf.data(),
                      h_ff0_f,
                      lm_active ? metas[root_id].h_lm : 0,
                      0U,
                      root_rp_ops)) {
        return true;
    }
    if (phase_frontier_escape &&
        run_mc_escape_burst(root_id, start_ws, cur_packed_buf.data(), 0U, root_pref_ff)) {
        return true;
    }
    const float root_freq_h = update_and_eval_freq_h(start_ws, cur_packed_buf.data(), h_ff0_f);
    if (expand_state(root_id,
                     start_ws,
                     cur_packed_buf.data(),
                     h_ff0_f,
                     lm_active ? metas[root_id].h_lm : 0,
                     root_h_cea_f,
                     root_cea_finite,
                     root_res_score_f,
                     use_q_res,
                     0U,
                     root_pref_ff,
                     lm_active ? &root_pref_lm : nullptr,
                     root_cea_finite ? &root_pref_cea : nullptr,
                     false,
                     true,
                     root_freq_h)) {
        return true;
    }

    const bool is_round1_default =
        (phase == SearchPhase::Default && round == 1 && return_by <= 0.0);
    bool in_forced_prefix = ((probes.v20_forced_root || probes.v22_axioms) &&
                             is_round1_default &&
                             la_attempts == 0 && last_expand_raw_cands == 1);
    std::int32_t forced_prefix_parent = static_cast<std::int32_t>(root_id);
    int forced_prefix_len = 0;

    const double policy_now = guard.elapsed_sec();
    const double total_lim_pol = guard.time_limit_sec();
    double initial_probe_at = 0.0;
    double patience_override = patience_override_arg;
    if (probes.v26_budget_inv) {
        double target_checkpoint = 0.0;
        if (is_round1_default && (probes.bfws || probes.red_black || probes.decoupled) &&
            allow_restarts && total_lim_pol > 0.0 && total_lim_pol - policy_now >= 4.0) {
            const double target =
                (probes.v25_axioms_mem && has_recursive_axioms && active_task.num_facts > 5000)
                    ? 5.0
                    : ((probes.v25_bfws_portfolio && initial_slow_rpg && root_eval_dt >= 0.015)
                           ? 6.0
                           : 10.5);
            initial_probe_at =
                RestartPolicy::compute_initial_checkpoint(policy_now, total_lim_pol, target);
            target_checkpoint = initial_probe_at - policy_now;
        }
        if (patience_override <= 0.0 && is_round1_default &&
            total_lim_pol > policy_now) {
            patience_override = RestartPolicy::compute_initial_patience(
                policy_now, total_lim_pol, target_checkpoint);
        }
    } else {
        if (is_round1_default && (probes.bfws || probes.red_black || probes.decoupled) &&
            allow_restarts && total_lim_pol > 0.0 && total_lim_pol - policy_now >= 4.0) {
            const double rem = total_lim_pol - policy_now;
            if (probes.v25_axioms_mem && has_recursive_axioms && active_task.num_facts > 5000) {
                initial_probe_at = policy_now + std::clamp(rem * 0.10, 2.5, 5.0);
            } else if (probes.v25_bfws_portfolio && initial_slow_rpg && root_eval_dt >= 0.015) {
                initial_probe_at = policy_now + std::clamp(rem * 0.12, 3.0, 6.0);
            } else {
                initial_probe_at = policy_now + std::clamp(rem * 0.17, 3.5, 10.5);
            }
        }
        if (patience_override <= 0.0 && probes.v25_bfws_portfolio && total_lim_pol > 120.0 &&
            total_lim_pol > policy_now) {
            patience_override = std::max(1.0, std::min(30.0, (total_lim_pol - policy_now) / 10.0));
        }
    }
    RestartPolicy policy(phase, policy_now, total_lim_pol, allow_restarts, return_by,
                         initial_probe_at, patience_override, max_extend_sec);
    int true_best_goals = best_goals;
    float true_best_h_ff = best_h_ff;
    int true_best_h_lm = lm_active ? best_h_lm : std::numeric_limits<int>::max();
    float true_best_h_cea = best_h_cea;
    double true_last_progress_sec = policy_now;
    double round2_due_at = 0.0;
    std::size_t pops = 0;
    std::uint64_t stoch_rng = splitmix64(0x517cc1b727220a95ULL ^ round_seed);
    const bool allow_continuation = is_round1_default && probes.v19_continuation && probes.adaptive &&
                                    retain_frontier && policy.enabled();
    auto should_unwind_mem = [&]() noexcept -> bool {
        if (!probes.v27_portfolio) return false;
        if (!hard_stop_mem_mode && last_rss_bytes < abort_mem_budget) return false;
        if (round >= 2) return true;
        if (is_round1_default && allow_restarts && total_lim_pol > 90.0 &&
            (total_lim_pol - guard.elapsed_sec()) > 20.0) {
            return true;
        }
        return false;
    };
    const bool v27_fast_suspend_elig =
        probes.v27_portfolio && is_round1_default &&
        (probes.bfws || probes.red_black || probes.decoupled) &&
        allow_restarts && total_lim_pol > 0.0 && total_lim_pol - policy_now >= 4.0 &&
        !(probes.v24_axioms && has_recursive_axioms && active_task.num_facts > 5000);
    const double v27_fast_probe_at =
        v27_fast_suspend_elig
            ? (probes.v26_budget_inv
                   ? RestartPolicy::compute_initial_checkpoint(policy_now, total_lim_pol, 4.5)
                   : (policy_now + std::clamp((total_lim_pol - policy_now) * 0.10, 2.5, 4.5)))
            : 0.0;
    const bool v27_bfws1_halved =
        (bfws1_best_goals >= 0 && g_count0 >= 4 && bfws1_best_goals * 2 <= g_count0);

    const auto base_expanded = res.expanded;
    InitialContinuation continuation(policy_now,
                                     (allow_continuation || probes.trace) ? initial_probe_at : 0.0,
                                     guard.time_limit_sec(),
                                     {g_count0, lm_active ? root_meta.h_lm : -1, h_ff0},
                                     probes.v19_cont_reserve,
                                     probes.v19_cont_grants,
                                     false);
    int cont_prev_grants = 0;
    int cont_win_start_goals = g_count0;
    int cont_win_start_lm = lm_active ? root_meta.h_lm : -1;
    const bool bfws1_strong_early_lead =
        (probes.v22_portfolio && phase == SearchPhase::Default &&
         allow_continuation && bfws1_best_goals >= 0 && g_count0 > 0 &&
         bfws1_best_goals * 2 <= g_count0 && bfws1_best_goals < g_count0 &&
         !(probes.v24_axioms && has_recursive_axioms && active_task.num_facts > 5000));

    // Only the first uninterrupted slice can earn time. A stall before the
    // scheduled checkpoint still starts probes immediately. With tracing and
    // the feature disabled we report the same records without delaying a pop.
    auto pause_due = [&]() {
        const double now = guard.elapsed_sec();
        const double idle_for_pause =
            probes.v29_search_sched
                ? std::max(0.0, now - true_last_progress_sec)
                : policy.time_since_progress(now);
        const bool v28_bfws1_far_ahead =
            probes.v28_plateau_mem &&
            idle_for_pause >= 1.5 &&
            (probes.v29_search_sched
                 ? ((bfws1_best_goals > 0 && bfws1_best_goals * 2 <= g_count0 &&
                     best_goals >= bfws1_best_goals * 2 && best_goals >= bfws1_best_goals + 3) ||
                    (lm_active && bfws1_best_lm > 0 && best_h_lm >= bfws1_best_lm * 3))
                 : (bfws1_best_goals > 0 && bfws1_best_goals * 2 <= g_count0 &&
                    best_goals * 2 > g_count0 &&
                    best_goals > bfws1_best_goals * 2 && best_goals >= bfws1_best_goals + 4));
        if (v27_fast_probe_at > 0.0 && now >= v27_fast_probe_at &&
            ((best_goals >= g_count0 &&
              ((initial_slow_rpg && root_eval_dt >= 0.015) || v27_bfws1_halved)) ||
             v28_bfws1_far_ahead) &&
            total_lim_pol - now >= std::min(policy.patience(), 2.0)) {
            return true;
        }
        const bool due = policy.should_restart(now, high_mem_mode && !deep_complete_phase);
        if (!continuation.active()) return due;

        const bool pressure = high_mem_mode || last_rss_bytes > eager_rss_budget;
        const bool boundary = now >= continuation.next_boundary();
        if (bfws1_strong_early_lead && boundary && now >= continuation.until()) {
            const auto cur_b = continuation.best();
            if (cur_b.goals < 0 || cur_b.goals > bfws1_best_goals) {
                continuation.set_max_grants(0);
            }
        }
        if (probes.v25_bfws_portfolio && phase == SearchPhase::Default &&
            !has_recursive_axioms && initial_slow_rpg && boundary &&
            policy.time_since_progress(now) >= 2.0) {
            continuation.set_max_grants(0);
        }
        if (probes.v27_portfolio && allow_continuation && probes.v19_cont_grants == 1 &&
            boundary && now >= continuation.until() &&
            continuation.grants() == 1 && continuation.max_grants() == 1 && !high_mem_mode) {
            const auto cur_b = continuation.best();
            const int goals_dropped_in_window =
                (cont_win_start_goals >= 0 && cur_b.goals >= 0)
                    ? (cont_win_start_goals - cur_b.goals)
                    : 0;
            const int lm_dropped_in_window =
                (lm_active && cont_win_start_lm >= 0 && cur_b.landmarks >= 0)
                    ? (cont_win_start_lm - cur_b.landmarks)
                    : 0;
            const int root_lm_val = lm_active ? root_meta.h_lm : 0;
            if (goals_dropped_in_window >= 2 ||
                (lm_active && lm_dropped_in_window >= std::max(3, root_lm_val / 10))) {
                continuation.set_max_grants(2);
            }
        }
        const bool eligible =
            continuation.poll(now, pressure, probes.v30_bfws_sched ? 4000ULL : 0ULL);
        if (continuation.grants() != cont_prev_grants) {
            cont_prev_grants = continuation.grants();
            const auto snap = continuation.best();
            cont_win_start_goals = snap.goals;
            cont_win_start_lm = snap.landmarks;
        }
        const bool keep = due && allow_continuation && eligible;
        if (probes.trace && (boundary || pressure || (due && !keep))) {
            const auto best = continuation.best();
            std::cerr << "continuation=initial elapsed=" << now
                      << " active_sec=" << now - policy_now
                      << " expanded=" << res.expanded - base_expanded
                      << " goals=" << best.goals << " landmarks=" << best.landmarks
                      << " ff=" << best.ff << " memory_pressure=" << pressure
                      << " eligible=" << eligible
                      << " grant_sec=" << (keep ? std::max(0.0, continuation.until() - now) : 0.0)
                      << " reserve_sec=" << continuation.reserve() << '\n';
        }
        if (keep) res.extended = true;
        return due && !keep;
    };

    // Step 3: Main adaptive eager/lazy search loop.
    while (true) {
        guard.check_periodic(has_axioms || active_task.num_facts > 50000);
        if (should_unwind_mem()) {
            if (is_round1_default) {
                paused = Progress{best_goals, lm_active ? best_h_lm : paused.landmarks};
            }
            dropped_under_mem = true;
            return false;
        }

        int select_q = -1;
        std::int64_t best_prio = std::numeric_limits<std::int64_t>::max();
        int non_empty_qs[kNumQueues];
        int num_non_empty = 0;
        for (int offset = 0; offset < active_num_q; ++offset) {
            const int q = (next_q + offset) % active_num_q;
            if (probes.v24_portfolio && !use_q_res && (q == Q_RES || q == Q_RES_PREF)) continue;
            if (!queue_empty(q)) {
                if (phase_stochastic) {
                    non_empty_qs[num_non_empty++] = q;
                }
                if (prio[q] < best_prio) {
                    best_prio = prio[q];
                    select_q = q;
                }
            }
        }
        if (select_q < 0) {
            break;
        }
        if (phase_stochastic && num_non_empty >= 2) {
            stoch_rng = splitmix64(stoch_rng);
            if ((stoch_rng % 100ULL) < 15ULL) {
                stoch_rng = splitmix64(stoch_rng);
                select_q = non_empty_qs[static_cast<int>(
                    stoch_rng % static_cast<std::uint64_t>(num_non_empty))];
            }
        }
        // Poll on pops so duplicate edges and dead ends cannot starve the clock.
        const std::size_t pop_poll_stride =
            high_mem_mode ? 16ULL : ((probes.v27_portfolio && initial_slow_rpg) ? 4ULL : 64ULL);
        if (policy.enabled() && (++pops % pop_poll_stride == 0) && pause_due()) {
            const auto now = guard.elapsed_sec();
            const Progress current{best_goals, lm_active ? best_h_lm : paused.landmarks};
            const bool extend = probes.adaptive && policy.extend(now, high_mem_mode, current, paused);
            const double mem_ext_cutoff =
                (guard.time_limit_sec() <= 0.0)
                    ? 1e18
                    : (probes.v26_budget_inv
                           ? std::min(guard.time_limit_sec() - 2.0,
                                      std::max(45.0, guard.time_limit_sec() * 0.55))
                           : (guard.time_limit_sec() * 0.55));
            const bool progress_mem_extend =
                !extend && probes.adaptive && is_round1_default && high_mem_mode &&
                !(probes.v25_axioms_mem && critical_mem_mode) &&
                policy.time_since_progress(now) < 1.5 && current.goals < g_count0 &&
                guard.current_rss_bytes() < (mem_limit_bytes * 78ULL) / 100ULL &&
                now < mem_ext_cutoff;
            if (probes.trace) {
                std::cerr << "phase=" << res.phase << " elapsed=" << now
                          << " goals=" << current.goals << " landmarks=" << current.landmarks
                          << " memory_pressure=" << high_mem_mode
                          << " extend=" << (extend || progress_mem_extend) << '\n';
            }
            if (extend || progress_mem_extend) {
                res.extended = true;
                continue;
            }
            if (is_round1_default) {
                paused = current;
            }
            if (!is_round1_default || !retain_frontier || high_mem_mode ||
                guard.current_rss_bytes() > (mem_limit_bytes * 55ULL) / 100ULL) {
                return false;
            }
            // Only the initial phase can suspend. Its queues, arena and parent
            // links stay on this stack while one bounded probe runs at a time.
            // Poll before popping so even the selected entry survives a pause.
            const bool init_stalled_slow =
                probes.v25_bfws_portfolio && !has_recursive_axioms &&
                initial_slow_rpg && root_eval_dt >= 0.005 &&
                (paused.goals >= g_count0 || policy.time_since_progress(now) >= 2.5);
            const double probe_frac =
                (has_recursive_axioms && probes.v19_rec_ax_probe)
                    ? ((probes.v25_axioms_mem && active_task.num_facts > 500) ? 0.50 : 0.25)
                    : (init_stalled_slow
                           ? 0.80
                           : ((probes.bfws && (probes.red_black || probes.decoupled)) ? 0.64
                              : (probes.bfws || probes.red_black || probes.decoupled) ? 0.52
                              : 0.50));
            const double resume_by =
                probes.v26_budget_inv
                    ? ((total_lim_pol > 8.0) ? (total_lim_pol - 2.0) : (total_lim_pol * 0.85))
                    : (now + (guard.time_limit_sec() - now) * probe_frac);
            if (probes.trace) {
                std::cerr << "suspend=initial elapsed=" << now << " probe_sec=" << resume_by - now
                          << " resume_by=" << resume_by << '\n';
            }
            {
                struct SuspendDepthGuard {
                    int& d;
                    explicit SuspendDepthGuard(int& depth) : d(depth) { ++d; }
                    ~SuspendDepthGuard() { --d; }
                } sdg(suspended_phase_depth);
                if (alternatives(res, resume_by, 1)) return true;
            }
            // Free probe engines once alternatives() finishes before resuming initial LAMA so
            // huge ADL/decoupled tasks return freed probe arenas cleanly and never hit RLIMIT_AS.
            bfws_engine.reset();
            rb_engine.reset();
            dec_engine.reset();
#if defined(__GLIBC__)
            malloc_trim(0);
#endif
            const double resume_now = guard.elapsed_sec();
            if (probes.v29_search_sched && resume_now > now) {
                true_last_progress_sec += (resume_now - now);
            }
            if (probes.trace) std::cerr << "resume=initial elapsed=" << resume_now << '\n';
            policy.finish_probes();
            if (probes.v28_plateau_mem && probes.v27_portfolio) {
                if (allow_restarts && total_lim_pol > 90.0 && total_lim_pol - resume_now > 30.0) {
                    round2_due_at = resume_now + 45.0;
                }
            } else if (probes.v27_portfolio) {
                if (allow_restarts && total_lim_pol > 90.0 && total_lim_pol - resume_now > 30.0) {
                    round2_due_at = resume_now + 35.0;
                }
            } else if (probes.v26_budget_inv && total_lim_pol > 120.0 &&
                       total_lim_pol - resume_now > 60.0) {
                round2_due_at = resume_now + 45.0;
            }
            res.resumed = true;
            res.phase = "initial";
            guard.check_periodic(true, true);
            last_rss_bytes = sample_os_mem();
            last_rss_sample_sec = guard.elapsed_sec();
            continue;
        } else if (round2_due_at > 0.0 &&
                   (++pops & ((probes.v27_portfolio && initial_slow_rpg) ? 3ULL : 63ULL)) == 0ULL) {
            const double now = guard.elapsed_sec();
            if (probes.v28_plateau_mem && probes.v27_portfolio) {
                const bool mem_above_60 =
                    (last_rss_bytes >= (mem_limit_bytes * 60ULL) / 100ULL || high_mem_mode) &&
                    total_lim_pol > 0.0 && (total_lim_pol - now) > 20.0;
                if (mem_above_60) {
                    round2_due_at = 0.0;
                    paused = Progress{best_goals, lm_active ? best_h_lm : paused.landmarks};
                    if (probes.trace) {
                        std::cerr << "unwind=initial elapsed=" << now
                                  << " mem_unwind=1\n";
                    }
                    return false;
                }
                if (now >= round2_due_at) {
                    const double idle_sec =
                        probes.v29_search_sched
                            ? std::max(0.0, now - true_last_progress_sec)
                            : policy.time_since_progress(now);
                    const bool actively_descending = (idle_sec < 35.0);
                    if (actively_descending) {
                        // Do NOT forcibly unwind an actively descending initial frontier!
                        // When RAM is well below 40% on a long horizon and we have run >= 180s
                        // since the last portfolio window, suspend initial on stack for one
                        // bounded long-round window and resume its intact deep frontier!
                        const double rem_now =
                            (total_lim_pol > 0.0) ? std::max(0.0, total_lim_pol - now) : 0.0;
                        const bool can_suspend_window =
                            retain_frontier && total_lim_pol > 300.0 && rem_now > 120.0 &&
                            mem_limit_bytes >= (512ULL << 20) &&
                            last_rss_bytes < (mem_limit_bytes * 40ULL) / 100ULL &&
                            now >= 180.0 * static_cast<double>(suspended_long_round);
                        if (can_suspend_window) {
                            paused = Progress{best_goals, lm_active ? best_h_lm : paused.landmarks};
                            record_phase_progress(LP_INITIAL, best_goals,
                                                  lm_active ? best_h_lm : -1, best_h_ff);
                            ++suspended_long_round;
                            const double win_slice = std::min(rem_now * 0.25, 180.0);
                            const double win_end = now + win_slice;
                            const double w_mult = std::min(
                                8.0, std::pow(1.8, static_cast<double>(suspended_long_round - 2)));
                            const std::uint64_t w_seed = splitmix64(
                                0x9e3779b97f4a7c15ULL *
                                static_cast<std::uint64_t>(suspended_long_round));
                            if (probes.trace) {
                                std::cerr << "suspend=initial_long elapsed=" << now
                                          << " round=" << suspended_long_round
                                          << " slice=" << win_slice << '\n';
                            }
                            {
                                struct SuspendDepthGuard {
                                    int& d;
                                    explicit SuspendDepthGuard(int& depth) : d(depth) { ++d; }
                                    ~SuspendDepthGuard() { --d; }
                                } sdg(suspended_phase_depth);
                                if (alternatives_long_round(res, suspended_long_round, w_mult,
                                                            w_seed, win_end)) {
                                    return true;
                                }
                            }
                            bfws_engine.reset();
                            rb_engine.reset();
                            dec_engine.reset();
#if defined(__GLIBC__)
                            malloc_trim(0);
#endif
                            const double rnow = guard.elapsed_sec();
                            if (probes.v29_search_sched) {
                                if (rnow > now) {
                                    true_last_progress_sec += (rnow - now);
                                }
                            } else {
                                policy.progress(rnow);
                            }
                            round2_due_at = rnow + 60.0;
                            res.resumed = true;
                            res.phase = "initial";
                            guard.check_periodic(true, true);
                            last_rss_bytes = sample_os_mem();
                            last_rss_sample_sec = rnow;
                            if (probes.trace) {
                                std::cerr << "resume=initial_long elapsed=" << rnow
                                          << " next_due=" << round2_due_at << '\n';
                            }
                        } else {
                            round2_due_at = now + 45.0;
                            if (probes.trace) {
                                std::cerr << "defer_unwind=initial elapsed=" << now
                                          << " idle=" << idle_sec
                                          << " next_due=" << round2_due_at << '\n';
                            }
                        }
                    } else if (idle_sec < 45.0) {
                        round2_due_at = now + (45.0 - idle_sec);
                    } else {
                        round2_due_at = 0.0;
                        paused = Progress{best_goals, lm_active ? best_h_lm : paused.landmarks};
                        if (probes.trace) {
                            std::cerr << "unwind=initial elapsed=" << now
                                      << " mem_unwind=0 idle=" << idle_sec << '\n';
                        }
                        return false;
                    }
                }
            } else if (probes.v27_portfolio) {
                const bool mem_unwind_r1 =
                    (high_mem_mode || last_rss_bytes >= abort_mem_budget) &&
                    total_lim_pol > 0.0 && (total_lim_pol - now) > 20.0;
                if (mem_unwind_r1) {
                    round2_due_at = 0.0;
                    paused = Progress{best_goals, lm_active ? best_h_lm : paused.landmarks};
                    if (probes.trace) {
                        std::cerr << "unwind=initial elapsed=" << now
                                  << " mem_unwind=1\n";
                    }
                    return false;
                }
                if (now >= round2_due_at) {
                    if (!high_mem_mode && policy.time_since_progress(now) < 15.0 &&
                        total_lim_pol > 0.0 && now < total_lim_pol * 0.25) {
                        round2_due_at = now + 20.0;
                        if (probes.trace) {
                            std::cerr << "defer_unwind=initial elapsed=" << now
                                      << " next_due=" << round2_due_at << '\n';
                        }
                    } else {
                        round2_due_at = 0.0;
                        paused = Progress{best_goals, lm_active ? best_h_lm : paused.landmarks};
                        if (probes.trace) {
                            std::cerr << "unwind=initial elapsed=" << now
                                      << " mem_unwind=0\n";
                        }
                        return false;
                    }
                }
            } else if (now >= round2_due_at) {
                round2_due_at = 0.0;
                paused = Progress{best_goals, lm_active ? best_h_lm : paused.landmarks};
                if (!retain_frontier || high_mem_mode ||
                    guard.current_rss_bytes() > (mem_limit_bytes * 55ULL) / 100ULL) {
                    return false;
                }
                const double probe_frac =
                    (has_recursive_axioms && probes.v19_rec_ax_probe)
                        ? ((probes.v25_axioms_mem && active_task.num_facts > 500) ? 0.50 : 0.25)
                        : ((probes.bfws && (probes.red_black || probes.decoupled)) ? 0.64
                           : (probes.bfws || probes.red_black || probes.decoupled) ? 0.52
                           : 0.50);
                const double resume_by_r2 = now + (total_lim_pol - now) * probe_frac;
                if (probes.trace) {
                    std::cerr << "suspend=initial_r2 elapsed=" << now
                              << " probe_sec=" << (resume_by_r2 - now)
                              << " resume_by=" << resume_by_r2 << '\n';
                }
                if (alternatives(res, resume_by_r2, 2)) return true;
                bfws_engine.reset();
                rb_engine.reset();
                dec_engine.reset();
#if defined(__GLIBC__)
                malloc_trim(0);
#endif
                if (probes.trace) {
                    std::cerr << "resume=initial_r2 elapsed=" << guard.elapsed_sec() << '\n';
                }
                res.resumed = true;
                res.phase = "initial";
                guard.check_periodic(true, true);
                last_rss_bytes = sample_os_mem();
                last_rss_sample_sec = guard.elapsed_sec();
                continue;
            }
        }
        if (select_q == Q_NOV) {
            prio[select_q] += nov_stride;
        } else if (select_q == Q_TYPE) {
            prio[select_q] += 2;
        } else if (select_q == Q_CEA || select_q == Q_CEA_PREF) {
            prio[select_q] += (phase_lm_free ? 1 : 3);
        } else {
            prio[select_q] += 1;
        }
        next_q = (select_q + 1) % active_num_q;

        OpenEntry cur_entry;
        if (select_q == Q_TYPE) {
            cur_entry.packed_ref = type_queue.pop();
        } else {
            cur_entry = queues[select_q].top();
            queues[select_q].pop();
        }
        if (queue_empty(select_q)) {
            auto mp = queue_min(true);
            if (mp == no_priority) mp = queue_min(false, select_q);
            boost_active[select_q] = (prio[select_q] < mp);
        }

        std::uint32_t eval_node_id = 0;
        if (!cur_entry.is_edge()) {
            eval_node_id = cur_entry.ref_id();
            if (metas[static_cast<std::size_t>(eval_node_id)].flags & 1U) {
                continue;
            }
            metas[static_cast<std::size_t>(eval_node_id)].flags |= 1U;
            std::memcpy(cur_packed_buf.data(),
                        arena.get(eval_node_id),
                        static_cast<std::size_t>(words_per_state) * sizeof(std::uint64_t));
            if (nogoods &&
                static_cast<std::size_t>(eval_node_id) < node_ng_epoch.size() &&
                node_ng_epoch[static_cast<std::size_t>(eval_node_id)] < nogoods->clause_epoch() &&
                nogoods->matches_clauses_since(
                    cur_packed_buf.data(),
                    node_ng_epoch[static_cast<std::size_t>(eval_node_id)])) {
                nogoods->note_pruned();
                metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                continue;
            }
            if (!probes.v22_hygiene &&
                potentials && potentials->is_active() && !potentials->is_cheap_for_gen() &&
                potentials->is_dead_end(cur_packed_buf.data())) {
                potentials->note_pruned();
                metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                continue;
            }
            const bool defer_acyc_to_filter =
                probes.v25_deadends && probes.v24_chains_rpg;
            if (!defer_acyc_to_filter && acyclic_deadends && acyclic_deadends->is_active() &&
                !acyclic_deadends->is_unproductive() &&
                acyclic_deadends->is_dead_end(cur_packed_buf.data(), /*full_up=*/true)) {
                if ((metas[static_cast<std::size_t>(eval_node_id)].flags & 16U) != 0U) ++la_dead;
                acyclic_deadends->note_pruned();
                metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                continue;
            }
            if (freeze_deadends && freeze_deadends->is_active() &&
                !freeze_deadends->is_unproductive() &&
                (metas[static_cast<std::size_t>(eval_node_id)].op_id < 0 ||
                 (metas[static_cast<std::size_t>(eval_node_id)].flags & 16U) != 0U ||
                 freeze_deadends->op_relevant(
                     metas[static_cast<std::size_t>(eval_node_id)].op_id)) &&
                freeze_deadends->is_dead_end(cur_packed_buf.data(), /*full_matching=*/true)) {
                if ((metas[static_cast<std::size_t>(eval_node_id)].flags & 16U) != 0U) ++la_dead;
                freeze_deadends->note_pruned();
                metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                continue;
            }
            if (por_oneshot && por_oneshot->is_active() &&
                por_oneshot->is_dead_end(cur_packed_buf.data())) {
                if ((metas[static_cast<std::size_t>(eval_node_id)].flags & 16U) != 0U) ++la_dead;
                metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                continue;
            }
            if (use_dred) {
                const auto& em = metas[static_cast<std::size_t>(eval_node_id)];
                const int par_slot = find_ws_cache(em.parent_id);
                if (par_slot >= 0 && em.op_id >= 0) {
                    const WorkingState& pws = ws_cache_ws[static_cast<std::size_t>(par_slot)];
                    const std::uint64_t* par_pk = arena.get(static_cast<std::uint32_t>(em.parent_id));
                    eval_axioms_from_parent(
                        pws, par_pk, cur_packed_buf.data(),
                        active_task.operators[static_cast<std::size_t>(em.op_id)],
                        nullptr, cur_ws);
                } else {
                    fdr.unpack(cur_packed_buf.data(), cur_ws);
                    guard.check_periodic(true);
                    fast_axioms.evaluate(cur_ws);
                }
            } else {
                fdr.unpack(cur_packed_buf.data(), cur_ws);
                if (has_axioms) {
                    guard.check_periodic(true);
                    fast_axioms.evaluate(cur_ws);
                }
            }
            if (use_dred) store_ws_cache(eval_node_id, cur_ws);
        } else {
            const std::uint32_t eid = cur_entry.ref_id();
            const SearchEdge e = edges_[static_cast<std::size_t>(eid)];
            if (use_edge_recycling) {
                if (e.op_id < 0) {
                    release_edge_ref(eid);
                    continue;
                }
                edges_[static_cast<std::size_t>(eid)].op_id = -1;
                release_edge_ref(eid);
            }
            const GroundOperator& op = active_task.operators[static_cast<std::size_t>(e.op_id)];
            const std::uint64_t* parent_packed = arena.get(e.parent_id);
            const int par_cache_slot = find_ws_cache(static_cast<std::int32_t>(e.parent_id));
            const WorkingState* par_ws_ptr =
                (par_cache_slot >= 0) ? &ws_cache_ws[static_cast<std::size_t>(par_cache_slot)]
                                      : nullptr;

            scratch_fired.clear();
            if (op.cond_effects.empty()) {
                fdr.apply_to_packed_strips(op, parent_packed, next_packed_buf.data());
            } else {
                if (par_ws_ptr) {
                    fdr.apply_to_packed(op, *par_ws_ptr, parent_packed, next_packed_buf.data(),
                                        scratch_fired);
                } else {
                    fdr.unpack(parent_packed, parent_ws);
                    if (has_axioms) {
                        guard.check_periodic(true);
                        fast_axioms.evaluate(parent_ws);
                        if (use_dred) {
                            store_ws_cache(e.parent_id, parent_ws);
                            par_ws_ptr = &parent_ws;
                        }
                    }
                    fdr.apply_to_packed(op, parent_ws, parent_packed, next_packed_buf.data(),
                                        scratch_fired);
                }
            }

            const bool need_lazy_ng_or_pot =
                ((nogoods && nogoods->has_nogoods()) || (potentials && potentials->is_active())) &&
                num_fdr_vars > 0;
            if (need_lazy_ng_or_pot) {
                ng_changed_vars.clear();
                ++ng_stamp_id;
                const int nb = active_task.num_base_facts;
                auto rec_lazy_ng = [&](int f) {
                    if (f < 0 || f >= nb) return;
                    const int v = fdr.fact_to_var(f);
                    if (ng_var_seen_stamp[static_cast<std::size_t>(v)] == ng_stamp_id) return;
                    ng_var_seen_stamp[static_cast<std::size_t>(v)] = ng_stamp_id;
                    if (fdr.read_var_packed(next_packed_buf.data(), v) != fdr.read_var_packed(parent_packed, v)) {
                        ng_changed_vars.push_back(v);
                    }
                };
                for (int f : op.add_effects) rec_lazy_ng(f);
                for (int f : op.del_effects) rec_lazy_ng(f);
                for (int ci : scratch_fired) {
                    for (int f : op.cond_effects[static_cast<std::size_t>(ci)].adds) rec_lazy_ng(f);
                    for (int f : op.cond_effects[static_cast<std::size_t>(ci)].dels) rec_lazy_ng(f);
                }
                if (nogoods && nogoods->has_nogoods() &&
                    nogoods->matches_changed(next_packed_buf.data(), ng_changed_vars)) {
                    nogoods->note_pruned();
                    continue;
                }
                if (potentials && potentials->is_active() &&
                    potentials->matches_static_changed(next_packed_buf.data(), ng_changed_vars)) {
                    potentials->note_pruned();
                    continue;
                }
            }
            if (acyclic_deadends && acyclic_deadends->is_active() &&
                !acyclic_deadends->is_unproductive() &&
                acyclic_deadends->is_dead_end(next_packed_buf.data(), /*full_up=*/true)) {
                acyclic_deadends->note_pruned();
                continue;
            }
            if (freeze_deadends && freeze_deadends->is_active() &&
                !freeze_deadends->is_unproductive() &&
                (e.op_id < 0 || freeze_deadends->op_relevant(e.op_id)) &&
                freeze_deadends->is_dead_end(next_packed_buf.data(), /*full_matching=*/true)) {
                freeze_deadends->note_pruned();
                continue;
            }
            if (por_oneshot && por_oneshot->is_active() &&
                por_oneshot->is_dead_end(next_packed_buf.data())) {
                continue;
            }
            if (probes.v25_axioms_mem && hard_stop_mem_mode) {
                if (should_unwind_mem()) {
                    if (is_round1_default) {
                        paused = Progress{best_goals, lm_active ? best_h_lm : paused.landmarks};
                    }
                    dropped_under_mem = true;
                    return false;
                }
                if (last_rss_bytes >= abort_mem_budget) {
                    dropped_under_mem = true;
                    break;
                }
                if (!phase_weighted_g &&
                    select_q != Q_FF_PREF && select_q != Q_LM_PREF &&
                    cur_entry.h > best_h_ff + 1.0f) {
                    dropped_under_mem = true;
                    continue;
                }
            }

            SearchNodeMeta child_meta;
            child_meta.parent_id = static_cast<std::int32_t>(e.parent_id);
            child_meta.op_id = e.op_id;
            child_meta.g_depth = metas[static_cast<std::size_t>(e.parent_id)].g_depth + 1U;
            child_meta.flags = 0U;

            auto [new_id, inserted] = visited_insert_state(next_packed_buf.data(), child_meta);
            if (!inserted) {
                continue;
            }
            if (nogoods) node_ng_epoch.push_back(nogoods->clause_epoch());
            ++res.generated;

            if (solved_child(new_id, cur_ws, par_ws_ptr, parent_packed, &op, &scratch_fired)) {
                return true;
            }
            if (fast_goal_path) fdr.unpack(next_packed_buf.data(), cur_ws);
            eval_node_id = new_id;
            metas[static_cast<std::size_t>(eval_node_id)].flags |= 1U;
            cur_packed_buf.swap(next_packed_buf);
            if (use_dred) store_ws_cache(eval_node_id, cur_ws);
        }

        const bool is_la_endpoint =
            ((metas[static_cast<std::size_t>(eval_node_id)].flags & 16U) != 0U);
        if (use_dyn_pot_phase && potentials && potentials->is_active() &&
            potentials->is_dead_end_dynamic(cur_packed_buf.data(),
                                            guard.elapsed_sec() - phase_wall_start, 0.08, true)) {
            if (is_la_endpoint) ++la_dead;
            potentials->note_pruned();
            metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
            continue;
        }
        // Deterministic Forced-Chain Contraction (v24_chains_rpg) & 0-succ guard:
        // When a non-goal state has strictly 1 applicable operator (e.g., folding, labyrinth,
        // ricochet-robots sliding/macro phases), step deterministically up to 128 plies with
        // 0 RPG evaluations, pruning 0-applicable endpoints and closed-cycle dead ends cleanly
        // while preserving exact parent/op links and landmark status for sound reconstruction.
        bool cands_pregen = false;
        acyc_forced_ops.clear();
        if (probes.v24_chains_rpg) {
            sg.generate_applicable(cur_packed_buf.data(), cur_ws, candidate_ops);
            cands_pregen = true;
            if (candidate_ops.empty()) {
                if (is_la_endpoint) ++la_dead;
                const std::size_t ng_zero_op_cap =
                    probes.v29_search_sched ? 120000ULL : 50000ULL;
                if (probes.v25_bfws_portfolio && probes.nogoods && nogoods &&
                    active_task.operators.size() <= ng_zero_op_cap && nogoods->size() < 64ULL &&
                    (!probes.v29_search_sched ||
                     active_task.operators.size() <= 50000ULL ||
                     (ng_zero_succ_sec < 0.10 && ng_zero_succ_calls < 32ULL))) {
                    const double ng_t0 = probes.v29_search_sched ? guard.elapsed_sec() : 0.0;
                    nogoods->learn_from_dead_end(cur_packed_buf.data());
                    if (probes.v29_search_sched) {
                        ng_zero_succ_sec += std::max(0.0, guard.elapsed_sec() - ng_t0);
                        ++ng_zero_succ_calls;
                    }
                }
                if (use_utraps_now) {
                    nogoods->try_learn_utrap(cur_packed_buf.data());
                }
                metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                continue;
            }
            if (probes.v25_deadends && acyclic_deadends && acyclic_deadends->is_active() &&
                !acyclic_deadends->is_unproductive()) {
                if (acyclic_deadends->propagate_and_filter(
                        cur_packed_buf.data(), &candidate_ops, &acyc_forced_ops) ||
                    candidate_ops.empty()) {
                    if (is_la_endpoint) ++la_dead;
                    acyclic_deadends->note_pruned();
                    metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                    continue;
                }
            }
            if (por_oneshot && por_oneshot->is_active()) {
                if (por_oneshot->filter_applicable(cur_packed_buf.data(), candidate_ops) ||
                    candidate_ops.empty()) {
                    if (is_la_endpoint) ++la_dead;
                    metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                    continue;
                }
            }
            if (candidate_ops.size() == 1ULL && !in_forced_prefix && !high_mem_mode) {
                const int max_chain_steps =
                    probes.v25_bfws_portfolio
                        ? 16
                        : ((last_rss_bytes > (mem_limit_bytes * 45ULL) / 100ULL) ? 32 : 128);
                const int chain_start_g_goals =
                    probes.v25_bfws_portfolio
                        ? (fast_goal_path
                               ? fdr.count_unsatisfied_goals_packed(cur_packed_buf.data())
                               : count_unsat_goals(active_task, cur_ws))
                        : -1;
                bool chain_pruned = false;
                bool chain_solved = false;
                bool chain_touched_freeze = false;
                int chain_steps_taken = 0;
                for (int chain_step = 0;
                     chain_step < max_chain_steps && candidate_ops.size() == 1ULL;
                     ++chain_step) {
                    guard.check_periodic(has_axioms);
                    // Ensure current node's landmark bitset is materialized before stepping.
                    if (lm_active) {
                        const std::int32_t par_id =
                            metas[static_cast<std::size_t>(eval_node_id)].parent_id;
                        if (par_id >= 0) {
                            const std::uint32_t par_lm_off =
                                metas[static_cast<std::size_t>(par_id)].lm_word_offset;
                            const std::uint64_t* par_lm_ptr = lm_arena.ptr(par_lm_off);
                            const int ch_lm = lm_graph.evaluate_h(
                                cur_ws, par_lm_ptr, scratch_lm_reached_.data());
                            if (std::memcmp(scratch_lm_reached_.data(), par_lm_ptr,
                                            lm_words * sizeof(std::uint64_t)) == 0) {
                                metas[static_cast<std::size_t>(eval_node_id)].lm_word_offset =
                                    par_lm_off;
                            } else {
                                const std::uint32_t cur_lm_off = lm_arena.allocate();
                                std::memcpy(lm_arena.ptr(cur_lm_off), scratch_lm_reached_.data(),
                                            lm_words * sizeof(std::uint64_t));
                                metas[static_cast<std::size_t>(eval_node_id)].lm_word_offset =
                                    cur_lm_off;
                            }
                            metas[static_cast<std::size_t>(eval_node_id)].h_lm = ch_lm;
                        }
                    }
                    const int only_op_id = candidate_ops[0];
                    if (freeze_deadends && freeze_deadends->op_relevant(only_op_id)) {
                        chain_touched_freeze = true;
                    }
                    const GroundOperator& only_op =
                        active_task.operators[static_cast<std::size_t>(only_op_id)];
                    scratch_fired.clear();
                    if (only_op.cond_effects.empty()) {
                        fdr.apply_to_packed_strips(only_op, cur_packed_buf.data(),
                                                   next_packed_buf.data());
                    } else {
                        fdr.apply_to_packed(only_op, cur_ws, cur_packed_buf.data(),
                                            next_packed_buf.data(), scratch_fired);
                    }
                    if (nogoods && nogoods->has_nogoods() &&
                        nogoods->matches_any(next_packed_buf.data())) {
                        nogoods->note_pruned();
                        metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                        chain_pruned = true;
                        break;
                    }
                    if (potentials && potentials->is_active() &&
                        potentials->matches_static(next_packed_buf.data())) {
                        potentials->note_pruned();
                        metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                        chain_pruned = true;
                        break;
                    }
                    if (acyclic_deadends && acyclic_deadends->is_active() &&
                        !acyclic_deadends->is_unproductive() &&
                        acyclic_deadends->is_dead_end(next_packed_buf.data(), /*full_up=*/false)) {
                        acyclic_deadends->note_pruned();
                        metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                        chain_pruned = true;
                        break;
                    }
                    if (freeze_deadends && freeze_deadends->is_active() &&
                        !freeze_deadends->is_unproductive() &&
                        freeze_deadends->is_dead_end(next_packed_buf.data(), /*full_matching=*/false)) {
                        freeze_deadends->note_pruned();
                        metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                        chain_pruned = true;
                        break;
                    }
                    if (por_oneshot && por_oneshot->is_active() &&
                        por_oneshot->is_dead_end(next_packed_buf.data())) {
                        metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                        chain_pruned = true;
                        break;
                    }
                    SearchNodeMeta cm;
                    cm.parent_id = static_cast<std::int32_t>(eval_node_id);
                    cm.op_id = only_op_id;
                    cm.g_depth = metas[static_cast<std::size_t>(eval_node_id)].g_depth + 1U;
                    cm.flags = 1U;
                    auto [next_id, ins] = visited_insert_state(next_packed_buf.data(), cm);
                    if (!ins) {
                        if ((metas[static_cast<std::size_t>(next_id)].flags & 3U) != 0U) {
                            chain_pruned = true;
                        }
                        break;
                    }
                    if (nogoods) node_ng_epoch.push_back(nogoods->clause_epoch());
                    ++res.generated;
                    ++res.expanded;
                    ++chain_steps_taken;
                    if (solved_child(next_id, next_ws, &cur_ws, cur_packed_buf.data(), &only_op,
                                     &scratch_fired)) {
                        chain_solved = true;
                        break;
                    }
                    if (fast_goal_path) {
                        fdr.unpack(next_packed_buf.data(), next_ws);
                    }
                    int step_g_goals = chain_start_g_goals;
                    if (probes.v25_bfws_portfolio) {
                        step_g_goals = fast_goal_path
                                           ? fdr.count_unsatisfied_goals_packed(next_packed_buf.data())
                                           : count_unsat_goals(active_task, next_ws);
                        if (use_nov_reset) {
                            const std::uint64_t lm_pk =
                                lm_active ? static_cast<std::uint64_t>(
                                                metas[static_cast<std::size_t>(eval_node_id)].h_lm)
                                          : 0ULL;
                            const std::uint64_t ch_key =
                                fact_novelty
                                    ? static_cast<std::uint64_t>(step_g_goals)
                                    : hash64_2(static_cast<std::uint64_t>(step_g_goals), lm_pk);
                            if (!fact_novelty && num_fdr_vars > 0) {
                                ++nov_op_stamp;
                                const int nb_ch = active_task.num_base_facts;
                                auto mark_ch_var = [&](int f) {
                                    if (f < 0 || f >= nb_ch) return;
                                    const int v = fdr.fact_to_var(f);
                                    if (var_seen_stamp[static_cast<std::size_t>(v)] == nov_op_stamp) {
                                        return;
                                    }
                                    var_seen_stamp[static_cast<std::size_t>(v)] = nov_op_stamp;
                                    const int ov = fdr.read_var_packed(cur_packed_buf.data(), v);
                                    const int nv = fdr.read_var_packed(next_packed_buf.data(), v);
                                    if (nv != ov) {
                                        mark_nov1(hash64_2(ch_key, fdr_atom_tag(v, nv)));
                                    }
                                };
                                for (int f : only_op.add_effects) mark_ch_var(f);
                                for (int f : only_op.del_effects) mark_ch_var(f);
                                for (int ci : scratch_fired) {
                                    const auto& ce =
                                        only_op.cond_effects[static_cast<std::size_t>(ci)];
                                    for (int f : ce.adds) mark_ch_var(f);
                                    for (int f : ce.dels) mark_ch_var(f);
                                }
                            } else {
                                for (int f : only_op.add_effects) {
                                    if (f >= 0 && f < active_task.num_facts && !cur_ws.test(f)) {
                                        const std::uint64_t tag =
                                            fact_novelty
                                                ? static_cast<std::uint64_t>(f)
                                                : (static_cast<std::uint64_t>(f) | (1ULL << 63));
                                        mark_nov1(hash64_2(ch_key, tag));
                                    }
                                }
                                for (int ci : scratch_fired) {
                                    for (int f :
                                         only_op.cond_effects[static_cast<std::size_t>(ci)].adds) {
                                        if (f >= 0 && f < active_task.num_facts && !cur_ws.test(f)) {
                                            const std::uint64_t tag =
                                                fact_novelty
                                                    ? static_cast<std::uint64_t>(f)
                                                    : (static_cast<std::uint64_t>(f) | (1ULL << 63));
                                            mark_nov1(hash64_2(ch_key, tag));
                                        }
                                    }
                                }
                            }
                        }
                    }
                    cur_ws.words.swap(next_ws.words);
                    cur_packed_buf.swap(next_packed_buf);
                    eval_node_id = next_id;
                    if (use_dred) store_ws_cache(eval_node_id, cur_ws);
                    sg.generate_applicable(cur_packed_buf.data(), cur_ws, candidate_ops);
                    if (candidate_ops.empty()) {
                        const std::size_t ng_zero_op_cap =
                            probes.v29_search_sched ? 120000ULL : 50000ULL;
                        if (probes.v25_bfws_portfolio && probes.nogoods && nogoods &&
                            active_task.operators.size() <= ng_zero_op_cap &&
                            nogoods->size() < 64ULL &&
                            (!probes.v29_search_sched ||
                             active_task.operators.size() <= 50000ULL ||
                             (ng_zero_succ_sec < 0.10 && ng_zero_succ_calls < 32ULL))) {
                            const double ng_t0 =
                                probes.v29_search_sched ? guard.elapsed_sec() : 0.0;
                            nogoods->learn_from_dead_end(cur_packed_buf.data());
                            if (probes.v29_search_sched) {
                                ng_zero_succ_sec += std::max(0.0, guard.elapsed_sec() - ng_t0);
                                ++ng_zero_succ_calls;
                            }
                        }
                        if (probes.v25_bfws_portfolio && use_utraps_now) {
                            nogoods->try_learn_utrap(cur_packed_buf.data());
                        }
                        metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                        chain_pruned = true;
                        break;
                    }
                    if (probes.v25_deadends && acyclic_deadends && acyclic_deadends->is_active() &&
                        !acyclic_deadends->is_unproductive()) {
                        acyc_forced_ops.clear();
                        if (acyclic_deadends->propagate_and_filter(
                                cur_packed_buf.data(), &candidate_ops, &acyc_forced_ops) ||
                            candidate_ops.empty()) {
                            acyclic_deadends->note_pruned();
                            metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                            chain_pruned = true;
                            break;
                        }
                    }
                    if (por_oneshot && por_oneshot->is_active()) {
                        if (por_oneshot->filter_applicable(cur_packed_buf.data(), candidate_ops) ||
                            candidate_ops.empty()) {
                            metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                            chain_pruned = true;
                            break;
                        }
                    }
                    if (probes.v25_bfws_portfolio && step_g_goals < chain_start_g_goals) {
                        break;
                    }
                }
                if (chain_solved) return true;
                if (!chain_pruned && chain_steps_taken > 0 && acyclic_deadends &&
                    acyclic_deadends->is_active() && !acyclic_deadends->is_unproductive() &&
                    acyclic_deadends->is_dead_end(cur_packed_buf.data(), /*full_up=*/true)) {
                    acyclic_deadends->note_pruned();
                    metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                    chain_pruned = true;
                }
                if (!chain_pruned && chain_steps_taken > 0 && chain_touched_freeze &&
                    freeze_deadends && freeze_deadends->is_active() &&
                    !freeze_deadends->is_unproductive() &&
                    freeze_deadends->is_dead_end(cur_packed_buf.data(), /*full_matching=*/true)) {
                    freeze_deadends->note_pruned();
                    metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                    chain_pruned = true;
                }
                if (chain_pruned) {
                    if (is_la_endpoint) ++la_dead;
                    continue;
                }
            }
        } else if (probes.v23_axioms && has_axioms) {
            sg.generate_applicable(cur_packed_buf.data(), cur_ws, candidate_ops);
            cands_pregen = true;
            if (candidate_ops.empty()) {
                if (is_la_endpoint) ++la_dead;
                metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                continue;
            }
            if (por_oneshot && por_oneshot->is_active()) {
                if (por_oneshot->filter_applicable(cur_packed_buf.data(), candidate_ops) ||
                    candidate_ops.empty()) {
                    if (is_la_endpoint) ++la_dead;
                    metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                    continue;
                }
            }
            if (candidate_ops.size() == 1ULL) {
                const GroundOperator& only_op =
                    active_task.operators[static_cast<std::size_t>(candidate_ops[0])];
                scratch_fired.clear();
                if (only_op.cond_effects.empty()) {
                    fdr.apply_to_packed_strips(only_op, cur_packed_buf.data(),
                                               next_packed_buf.data());
                } else {
                    fdr.apply_to_packed(only_op, cur_ws, cur_packed_buf.data(),
                                        next_packed_buf.data(), scratch_fired);
                }
                const std::uint32_t ex_id =
                    orbit_active
                        ? (orbit_sym->canonicalize_packed(next_packed_buf.data(),
                                                          canon_packed_buf.data()),
                           visited.find(canon_packed_buf.data(), canon_arena))
                        : visited.find(next_packed_buf.data(), arena);
                if (ex_id != FlatStateHashSet::EMPTY &&
                    (metas[static_cast<std::size_t>(ex_id)].flags & 3U) != 0U) {
                    continue;
                }
            }
        }
        float cur_res_score_f = 0.0f;
        bool cur_res_active = false;
        if (use_q_res && !high_mem_mode && potentials) {
            int cur_res_slack = std::numeric_limits<int>::max();
            double cur_res_frac = 0.0;
            const int cur_res_lb = potentials->eval_concrete_resource_lb(
                cur_packed_buf.data(), &cur_res_slack, &cur_res_frac);
            if (cur_res_lb < 0) {
                if (is_la_endpoint) ++la_dead;
                potentials->note_pruned();
                metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                continue;
            }
            if (cur_res_slack < std::numeric_limits<int>::max() / 2) {
                const int slack_loss = std::max(0, init_res_slack - cur_res_slack);
                if (probes.v28_pot_flow) {
                    const bool frac_tight = (cur_res_frac < root_res_frac - 1e-6) ||
                                            (cur_res_frac <= best_res_frac + 0.5);
                    const double slack_w = frac_tight ? 0.5 : 1.5;
                    cur_res_score_f = static_cast<float>(cur_res_frac + slack_w * slack_loss);
                    if (cur_res_frac < best_res_frac) best_res_frac = cur_res_frac;
                } else {
                    cur_res_score_f = static_cast<float>(cur_res_frac + 1.5 * slack_loss);
                }
                cur_res_active = true;
            }
        }
        const bool extract_rp =
            phase_full_lookahead || (phase_slow_lookahead && initial_slow_rpg);
        const auto eval_t0 = std::chrono::steady_clock::now();
        const double h_ff_raw = heuristic.evaluate(
            cur_ws, guard, pref_ff, extract_rp ? &rp_ops : nullptr);
        const double eval_dt =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - eval_t0).count();
        if (eval_dt >= 0.008) {
            initial_slow_rpg = true;
            if (phase == SearchPhase::Default) {
                last_initial_slow_rpg = true;
            }
        }
        if (h_ff_raw == Heuristic::DEAD_END) {
            if (is_la_endpoint) ++la_dead;
            metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
            if (probes.nogoods && nogoods) nogoods->learn_from_dead_end(cur_packed_buf.data());
            ++expansions_since_improvement;
            ++expansions_since_nov_reset;
            if (!high_mem_mode && probes.v27_mem_nov && probes.nov_reset &&
                (phase_stochastic || phase_weighted_g) &&
                expansions_since_nov_reset >= 65536ULL) {
                reset_nov1();
                reset_nov2();
                clear_heap_queue(Q_NOV);
                boost_active[Q_NOV] = false;
                expansions_since_nov_reset = 0ULL;
            }
            if ((!high_mem_mode || (probes.v28_plateau_mem && !emergency_mem_mode && !q_nov_mem_cleared)) &&
                expansions_since_improvement >= kPlateauInterval) {
                ++plateau_count;
                const std::int64_t base_p =
                    (phase == SearchPhase::Default) ? min_main_prio() : min_active_prio();
                const int boost_q =
                    (!high_mem_mode && phase_type_based && !type_queue.empty() &&
                     ((plateau_count & 1ULL) == 0ULL))
                        ? Q_TYPE
                        : Q_NOV;
                if (boost_q != Q_NOV || !q_nov_mem_cleared) {
                    prio[boost_q] = std::min(prio[boost_q], base_p) - 256;
                    boost_active[boost_q] = queue_empty(boost_q);
                    nov2_touched = true;
                    normalize_prios_if_needed(std::min(min_active_prio(), prio[boost_q]));
                }
                in_plateau = true;
                expansions_since_improvement = 0;
            }
            continue;
        }

        const float h_ff = static_cast<float>(h_ff_raw);
        metas[static_cast<std::size_t>(eval_node_id)].h_ff = h_ff;

        int h_lm = 0;
        if (lm_active) {
            const std::int32_t parent_id =
                metas[static_cast<std::size_t>(eval_node_id)].parent_id;
            const std::uint32_t parent_lm_off =
                metas[static_cast<std::size_t>(parent_id)].lm_word_offset;
            const std::uint64_t* parent_lm_ptr = lm_arena.ptr(parent_lm_off);
            h_lm = lm_graph.evaluate_h(cur_ws,
                                       parent_lm_ptr,
                                       scratch_lm_reached_.data());
            if (std::memcmp(scratch_lm_reached_.data(),
                            parent_lm_ptr,
                            lm_words * sizeof(std::uint64_t)) == 0) {
                metas[static_cast<std::size_t>(eval_node_id)].lm_word_offset = parent_lm_off;
            } else if (probes.v25_axioms_mem && emergency_mem_mode && h_lm > best_h_lm + 4) {
                dropped_under_mem = true;
                continue;
            } else {
                const std::uint32_t cur_lm_off = lm_arena.allocate();
                std::memcpy(lm_arena.ptr(cur_lm_off),
                            scratch_lm_reached_.data(),
                            lm_words * sizeof(std::uint64_t));
                metas[static_cast<std::size_t>(eval_node_id)].lm_word_offset = cur_lm_off;
            }
            metas[static_cast<std::size_t>(eval_node_id)].h_lm = h_lm;
        }

        {
            std::size_t loop_open_bytes = 0;
            std::size_t loop_total_bytes = 0;
            update_mem_status(loop_open_bytes, loop_total_bytes);
            if (should_unwind_mem()) {
                if (is_round1_default) {
                    paused = Progress{best_goals, lm_active ? best_h_lm : paused.landmarks};
                }
                dropped_under_mem = true;
                return false;
            }
        }

        // Never prune or declare Unsolvable on h_cea == DEAD_END when h_ff is finite,
        // EXCEPT when sound conflict-driven u-trap verification independently proves cur_packed_buf dead.
        float cur_h_cea_f = 0.0f;
        bool cur_cea_finite = false;
        bool cea_ran_this_exp = false;
        if (!high_mem_mode && cea_runtime_active) {
            const bool do_cea =
                (!v27_wide_cea) || ((cea_call_counter++ % cea_eval_stride) == 0ULL);
            if (do_cea) {
                cea_ran_this_exp = true;
                if (eval_cea_timed(cur_ws, cur_packed_buf.data(), pref_cea, cur_h_cea_f)) {
                    cur_cea_finite = true;
                } else if (!cea_runtime_active) {
                    disable_cea_and_clear();
                } else if (use_utraps_now &&
                           nogoods->try_learn_utrap(cur_packed_buf.data())) {
                    if (is_la_endpoint) ++la_dead;
                    nogoods->note_pruned();
                    metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
                    continue;
                }
            }
        }
        if (use_utraps_now && in_plateau &&
            (res.expanded & 63ULL) == 0ULL &&
            nogoods->try_learn_utrap(cur_packed_buf.data())) {
            if (is_la_endpoint) ++la_dead;
            nogoods->note_pruned();
            metas[static_cast<std::size_t>(eval_node_id)].flags |= 2U;
            continue;
        }

        // Basin-escape resync: if all entries remaining in the open queues have h strictly
        // above best_h (e.g., after a forced root transition like psr-large wait, or after
        // completely exhausting a deceptive dead-end basin once preferred boost has drained),
        // raise best_h to the current frontier minimum so preferred-operator boosting resumes.
        // Never lift while the preferred queue is actively boosted (avoids oscillating boosts
        // on local-minimum rims that would starve non-preferred queues).
        if (!probes.v19_no_resync && !phase_weighted_g) {
            const bool allow_ff_resync =
                (prio[Q_FF_PREF] + 10 >= prio[Q_FF]) &&
                (res.expanded <= 16 || expansions_since_improvement >= 512);
            if (allow_ff_resync) {
                float open_min_ff = h_ff;
                if (!queues[Q_FF].empty()) open_min_ff = std::min(open_min_ff, queues[Q_FF].top().h);
                if (!queues[Q_FF_PREF].empty()) {
                    open_min_ff = std::min(open_min_ff, queues[Q_FF_PREF].top().h);
                }
                if (open_min_ff > best_h_ff) {
                    best_h_ff = open_min_ff;
                }
            }
            if (lm_active) {
                const bool allow_lm_resync =
                    (prio[Q_LM_PREF] + 10 >= prio[Q_LM]) &&
                    (res.expanded <= 16 || expansions_since_improvement >= 512);
                if (allow_lm_resync) {
                    float open_min_lm_f = static_cast<float>(h_lm);
                    if (!queues[Q_LM].empty()) {
                        open_min_lm_f = std::min(open_min_lm_f, queues[Q_LM].top().h);
                    }
                    if (!queues[Q_LM_PREF].empty()) {
                        open_min_lm_f = std::min(open_min_lm_f, queues[Q_LM_PREF].top().h);
                    }
                    const int open_min_lm = static_cast<int>(open_min_lm_f);
                    if (open_min_lm > best_h_lm) {
                        best_h_lm = open_min_lm;
                    }
                }
            }
        }

        bool forced_root_reset_here = false;
        if (in_forced_prefix &&
            metas[static_cast<std::size_t>(eval_node_id)].parent_id == forced_prefix_parent) {
            forced_root_reset_here = true;
            const bool should_reset_baseline =
                probes.v20_forced_root ||
                (probes.v22_axioms && (h_ff > best_h_ff || (lm_active && h_lm > best_h_lm)));
            if (should_reset_baseline) {
                best_h_ff = h_ff;
                if (lm_active) best_h_lm = h_lm;
                if (cea_runtime_active && cur_cea_finite) best_h_cea = cur_h_cea_f;
                const int cur_g_forced = fast_goal_path
                                             ? fdr.count_unsatisfied_goals_packed(cur_packed_buf.data())
                                             : count_unsat_goals(active_task, cur_ws);
                best_goals = cur_g_forced;
                true_best_h_ff = h_ff;
                if (lm_active) true_best_h_lm = h_lm;
                if (cea_runtime_active && cur_cea_finite) true_best_h_cea = cur_h_cea_f;
                true_best_goals = cur_g_forced;
                res_boost_streak = 0;
                if (continuation.active()) {
                    continuation.reset_baseline({cur_g_forced, lm_active ? h_lm : -1, h_ff_raw});
                }
            }
        } else {
            in_forced_prefix = false;
        }

        bool improved_goals_here = false;
        const int cur_g_eval_state =
            (probes.v28_plateau_mem || probes.v29_search_sched ||
             (probes.v27_portfolio && use_q_res))
                ? (fast_goal_path ? fdr.count_unsatisfied_goals_packed(cur_packed_buf.data())
                                  : count_unsat_goals(active_task, cur_ws))
                : -1;
        if (cur_g_eval_state >= 0 && cur_g_eval_state < best_goals) {
            improved_goals_here = true;
            best_goals = cur_g_eval_state;
        }
        bool true_improved = false;
        if (probes.v29_search_sched) {
            if (cur_g_eval_state >= 0 && cur_g_eval_state < true_best_goals) {
                true_best_goals = cur_g_eval_state;
                true_improved = true;
            }
            if (h_ff < true_best_h_ff) {
                true_best_h_ff = h_ff;
                true_improved = true;
            }
            if (lm_active && h_lm < true_best_h_lm) {
                true_best_h_lm = h_lm;
                true_improved = true;
            }
            if (cea_runtime_active && cur_cea_finite && cur_h_cea_f < true_best_h_cea) {
                true_best_h_cea = cur_h_cea_f;
                true_improved = true;
            }
            if (true_improved) {
                true_last_progress_sec = guard.elapsed_sec();
            }
        }
        if (probes.v28_plateau_mem && cur_g_eval_state >= 0 &&
            is_better_triple(cur_g_eval_state, lm_active ? h_lm : -1, h_ff,
                             best_local_g, best_local_lm, best_local_ff, lm_active)) {
            best_local_g = cur_g_eval_state;
            if (lm_active) best_local_lm = h_lm;
            best_local_ff = h_ff;
            best_local_node = eval_node_id;
        }
        const float prev_best_h_ff = best_h_ff;
        const int prev_best_h_lm = best_h_lm;
        const bool improved_ff = (h_ff < best_h_ff);
        const bool improved_lm = (lm_active && h_lm < best_h_lm);
        const bool improved_cea =
            (cea_runtime_active && cur_cea_finite && cur_h_cea_f < best_h_cea);
        const bool improved_ff_or_lm = improved_ff || improved_lm;
        if (improved_ff_or_lm || improved_goals_here) {
            res_boost_streak = 0;
        }
        const bool raw_improved_res =
            (cur_res_active && cur_res_score_f + 0.25f < best_res_score);
        if (improved_ff) {
            best_h_ff = h_ff;
        }
        if (improved_lm) {
            best_h_lm = h_lm;
        }
        if (improved_cea) {
            best_h_cea = cur_h_cea_f;
        }
        if (raw_improved_res) {
            best_res_score = cur_res_score_f;
        }
        const bool improved_res =
            raw_improved_res && (!probes.v27_portfolio || res_boost_streak < 8ULL);
        if (probes.v27_portfolio && improved_res && !improved_ff_or_lm) {
            ++res_boost_streak;
        }

        if (improved_ff_or_lm && is_la_endpoint) {
            ++la_good;
        }
        if (cea_runtime_active && cea_ran_this_exp) {
            if (improved_cea) {
                cea_no_improve_expansions = 0;
                ff_lm_improve_since_cea_improve = 0;
            } else {
                ++cea_no_improve_expansions;
                if (improved_ff_or_lm) {
                    ++ff_lm_improve_since_cea_improve;
                }
                const std::size_t cea_disable_limit =
                    (probes.v28_plateau_mem && phase_lm_free) ? 16384ULL : 4096ULL;
                if (cea_no_improve_expansions >= cea_disable_limit &&
                    ff_lm_improve_since_cea_improve >= 4) {
                    disable_cea_and_clear();
                    cur_cea_finite = false;
                    pref_cea.clear();
                }
            }
        }

        const bool core_improved =
            improved_ff_or_lm || improved_cea ||
            (probes.v28_plateau_mem && improved_goals_here) ||
            (improved_res && (!probes.v27_portfolio || improved_goals_here));
        const bool allow_policy_progress =
            probes.v29_search_sched ? true_improved : core_improved;
        if (core_improved || improved_ff_or_lm || improved_cea || improved_res) {
            if (allow_policy_progress &&
                (policy.enabled() || (probes.v27_portfolio && round2_due_at > 0.0))) {
                policy.progress(guard.elapsed_sec());
            }
            const std::int64_t min_p = min_active_prio();
            std::int64_t new_min = min_p;
            auto boost_preferred = [&](int q) {
                if (queues[q].empty() && !boost_active[q]) prio[q] = std::max(prio[q], min_p);
                prio[q] = std::max(prio[q] - 1000, min_p - 2000);
                boost_active[q] = queues[q].empty();
                new_min = std::min(new_min, prio[q]);
            };
            if (improved_ff_or_lm) {
                boost_preferred(Q_FF_PREF);
                if (lm_active) boost_preferred(Q_LM_PREF);
                if (use_nov_reset) {
                    reset_nov1();
                    if (probes.v27_mem_nov && nov2_touched) {
                        reset_nov2();
                    }
                    clear_heap_queue(Q_NOV);
                    boost_active[Q_NOV] = false;
                }
            }
            if (improved_cea && cea_runtime_active) boost_preferred(Q_CEA_PREF);
            if (improved_res && cur_res_active) boost_preferred(Q_RES_PREF);
            if (core_improved) {
                in_plateau = false;
                expansions_since_improvement = 0;
                expansions_since_nov_reset = 0;
            }
            normalize_prios_if_needed(new_min);
        }
        bool trigger_mc_burst_here = false;
        if (!core_improved) {
            ++expansions_since_improvement;
            ++expansions_since_nov_reset;
            if ((!high_mem_mode || (probes.v28_plateau_mem && !emergency_mem_mode)) &&
                !q_nov_mem_cleared &&
                probes.v27_mem_nov && probes.nov_reset &&
                (phase_stochastic || phase_weighted_g || phase_frontier_escape) &&
                expansions_since_nov_reset >= 65536ULL) {
                reset_nov1();
                reset_nov2();
                clear_heap_queue(Q_NOV);
                boost_active[Q_NOV] = false;
                expansions_since_nov_reset = 0ULL;
            }
            if ((!high_mem_mode || (probes.v28_plateau_mem && !emergency_mem_mode)) &&
                expansions_since_improvement >= kPlateauInterval) {
                ++plateau_count;
                const std::int64_t base_p =
                    (phase == SearchPhase::Default) ? min_main_prio() : min_active_prio();
                const int boost_q =
                    (!high_mem_mode && phase_type_based && !type_queue.empty() &&
                     ((plateau_count & 1ULL) == 0ULL))
                        ? Q_TYPE
                        : Q_NOV;
                if (boost_q != Q_NOV || !q_nov_mem_cleared) {
                    prio[boost_q] = std::min(prio[boost_q], base_p) - 256;
                    boost_active[boost_q] = queue_empty(boost_q);
                    nov2_touched = true;
                    normalize_prios_if_needed(std::min(min_active_prio(), prio[boost_q]));
                }
                in_plateau = true;
                expansions_since_improvement = 0;
                if (allow_mc_burst && (res.expanded - last_mc_burst_exp >= 256ULL) &&
                    (guard.elapsed_sec() - last_mc_burst_sec >= 0.6)) {
                    trigger_mc_burst_here = true;
                }
            }
        }

        ++res.expanded;
        if (probes.v27_mem_nov && !q_nov_mem_cleared &&
            (!high_mem_mode || (probes.v28_plateau_mem && !emergency_mem_mode)) &&
            (res.expanded & 4095ULL) == 0ULL) {
            if (use_nov_reset) {
                if (sampled_epoch_saturated(nov1_epoch, cur_nov_epoch)) {
                    reset_nov1();
                }
            } else if (sampled_bitset_saturated(nov1)) {
                reset_nov1();
            }
            if (nov2_touched && sampled_bitset_saturated(nov2)) {
                reset_nov2();
            }
        }
        const bool la_healthy =
            (la_attempts < 8) ||
            (la_dead * 3 < la_attempts && (la_attempts < 16 || la_good * 6 >= la_attempts));
        const bool want_la =
            extract_rp && !high_mem_mode && !has_recursive_axioms && rp_ops.size() >= 2 &&
            ((phase_slow_lookahead && eval_dt >= 0.008 && la_healthy) ||
             (phase_full_lookahead &&
              (eval_dt >= 0.004 ||
               (la_healthy &&
                (improved_ff_or_lm || eval_dt >= 0.002 || (res.expanded & 7ULL) == 0ULL)))));
        if (want_la &&
            run_lookahead(eval_node_id,
                          cur_ws,
                          cur_packed_buf.data(),
                          h_ff,
                          lm_active ? h_lm : 0,
                          metas[static_cast<std::size_t>(eval_node_id)].g_depth,
                          rp_ops)) {
            return true;
        }
        const float cur_freq_h_ff =
            use_fact_freq ? update_and_eval_freq_h(cur_ws, cur_packed_buf.data(), h_ff) : -1.0f;
        if (trigger_mc_burst_here &&
            run_mc_escape_burst(eval_node_id,
                                cur_ws,
                                cur_packed_buf.data(),
                                metas[static_cast<std::size_t>(eval_node_id)].g_depth,
                                pref_ff)) {
            return true;
        }
        if (expand_state(eval_node_id,
                         cur_ws,
                         cur_packed_buf.data(),
                         h_ff,
                         lm_active ? h_lm : 0,
                         cur_h_cea_f,
                         cur_cea_finite,
                         cur_res_score_f,
                         cur_res_active,
                         metas[static_cast<std::size_t>(eval_node_id)].g_depth,
                         pref_ff,
                         lm_active ? &pref_lm : nullptr,
                         cur_cea_finite ? &pref_cea : nullptr,
                         cands_pregen,
                         improved_ff_or_lm,
                         cur_freq_h_ff)) {
            return true;
        }
        if (probes.v22_axioms && has_axioms && !forced_root_reset_here &&
            last_expand_raw_cands == 1 && h_ff <= 1.0f) {
            // Do not let a forced single-action choke-point state (|app| == 1 with h_ff == 1,
            // e.g. a deceptive fault/wait cycle where one mandatory action undoes derived goals)
            // permanently freeze best_h_ff / best_h_lm at 1 and starve preferred-operator boosts.
            best_h_ff = prev_best_h_ff;
            best_h_lm = prev_best_h_lm;
        }
        if (forced_root_reset_here) {
            if (last_expand_raw_cands == 1 && ++forced_prefix_len < 16) {
                forced_prefix_parent = static_cast<std::int32_t>(eval_node_id);
            } else {
                in_forced_prefix = false;
            }
        }
        if (continuation.active() && policy.enabled()) {
            continuation.observe({best_goals, lm_active ? h_lm : -1, h_ff_raw});
        }
    }

    if (dropped_non_pref_edges || dropped_under_mem || phase_incomplete) {
        res.status = SearchStatus::ResourceLimit;
        return false;
    }
    res.status = SearchStatus::Unsolvable;
    return true;
}

namespace v27_detail {

bool test_v27_run_single_phase(const Task& task,
                               ResourceGuard& guard,
                               SearchPhase phase,
                               SearchResult& out_res,
                               ProbeOptions probes,
                               int round,
                               std::uint64_t round_seed);
bool test_v27_edge_recycling_and_shedding_selftest();
bool test_v27_novelty_saturation_selftest();
bool test_v27_sampled_novelty_saturation_selftest();
bool test_v27_q_res_throttle_selftest();

bool test_v27_run_single_phase(const Task& task,
                               ResourceGuard& guard,
                               SearchPhase phase,
                               SearchResult& out_res,
                               ProbeOptions probes,
                               int round,
                               std::uint64_t round_seed) {
    WorkingState ws0 = task.initial_state;
    if (task.has_axioms()) {
        task.evaluate_axioms(ws0);
    }
    if (task.is_goal(ws0)) {
        out_res.status = SearchStatus::Solved;
        out_res.plan_cost = 0.0;
        return true;
    }
    FDREncoder fdr(task, guard, nullptr, probes.v22_hygiene, probes.v24_rb_ce,
                   probes.v25_bfws_portfolio);
    SuccessorGenerator sg(task, fdr);
    std::optional<TaskSymmetry> symmetry;
    LandmarkGraph lm_graph(task, guard, &fdr, nullptr, probes.v18_landmarks,
                           probes.v20_ce_pref, probes.v21_landmarks, probes.v22_axioms,
                           probes.v23_goal_order, probes.v26_budget_inv, nullptr,
                           probes.v30_pot_cover);
    std::optional<DeadEndNogoodDB> nogoods_db;
    if (probes.nogoods || probes.utraps) {
        nogoods_db.emplace(task, fdr, guard, probes.v19_axiom_nogoods);
        nogoods_db->set_learning_enabled(probes.nogoods);
        nogoods_db->set_mus_enabled(probes.mus_nogoods);
        nogoods_db->set_utraps_enabled(probes.utraps);
        nogoods_db->set_subset_utraps_enabled(probes.v21_utraps);
        nogoods_db->set_v27_mem_nov(probes.v27_mem_nov);
        nogoods_db->seed_structural_dead_ends(nullptr);
    }
    DeadEndNogoodDB* nogoods_ptr =
        (nogoods_db && nogoods_db->is_eligible()) ? &(*nogoods_db) : nullptr;
    std::optional<BfwsEngine> bfws_engine;
    std::optional<RedBlackEngine> rb_engine;
    std::optional<DecoupledEngine> dec_engine;
    std::optional<Heuristic> shared_heuristic;
    const int root_g = count_unsat_goals(task, ws0);
    SearchContext ctx{task, guard, ws0, fdr, sg, symmetry, nullptr, lm_graph, nogoods_ptr,
                      nullptr, nullptr, nullptr, nullptr, bfws_engine, rb_engine, dec_engine,
                      shared_heuristic, false, -1, 0ULL, /*allow_restarts=*/false,
                      /*retain_frontier=*/true, /*start_with_facts=*/false,
                      /*was_rerooted=*/false, root_g, probes};
    return ctx.run_phase(phase, /*fact_novelty=*/false, std::chrono::steady_clock::now(),
                         out_res, /*return_by=*/0.0, /*patience_override_arg=*/0.0,
                         /*max_extend_sec=*/-1.0, round, round_seed);
}

bool test_v27_edge_recycling_and_shedding_selftest() {
    PagedVector<SearchEdge> edges;
    PagedVector<std::uint8_t> refcnt;
    std::vector<std::uint32_t> free_edges;
    PagedMinHeap<OpenEntry> q_ff;
    PagedMinHeap<OpenEntry> q_lm;
    PagedMinHeap<OpenEntry> q_nov;
    TypeBasedOpenList type_q;
    type_q.seed(0xabc123ULL);

    auto alloc_edge = [&](std::uint32_t pid, std::int32_t oid) -> std::uint32_t {
        if (!free_edges.empty()) {
            const std::uint32_t id = free_edges.back();
            free_edges.pop_back();
            edges[static_cast<std::size_t>(id)] = SearchEdge{pid, oid};
            refcnt[static_cast<std::size_t>(id)] = 0U;
            return id;
        }
        const std::uint32_t id = static_cast<std::uint32_t>(edges.size());
        edges.push_back(SearchEdge{pid, oid});
        refcnt.push_back(0U);
        return id;
    };
    auto inc_ref = [&](std::uint32_t eid) { ++refcnt[static_cast<std::size_t>(eid)]; };
    auto rel_ref = [&](std::uint32_t eid) {
        std::uint8_t& rc = refcnt[static_cast<std::size_t>(eid)];
        if (rc > 0U && --rc == 0U) {
            edges[static_cast<std::size_t>(eid)].op_id = -1;
            free_edges.push_back(eid);
        }
    };
    auto push_q = [&](PagedMinHeap<OpenEntry>& q, const OpenEntry& e) {
        if (e.is_edge()) inc_ref(e.ref_id());
        q.push(e);
    };
    auto push_t = [&](int h_int, std::uint32_t g_d, std::uint32_t pref) {
        bool evicted = false;
        std::uint32_t evicted_ref = 0U;
        const bool stored = type_q.push(h_int, g_d, pref, &evicted, &evicted_ref);
        if (stored && OpenEntry::is_edge_ref(pref)) inc_ref(OpenEntry::unpack_ref_id(pref));
        if (evicted && OpenEntry::is_edge_ref(evicted_ref)) {
            rel_ref(OpenEntry::unpack_ref_id(evicted_ref));
        }
    };

    // Part 1: Multi-queue refcounting + tombstone skip + bulk clears + slot reuse.
    constexpr std::size_t kCount = 200ULL;
    for (std::size_t i = 0; i < kCount; ++i) {
        const std::uint32_t eid = alloc_edge(static_cast<std::uint32_t>(i), static_cast<std::int32_t>(i + 1));
        const std::uint32_t pref = pack_edge_ref(eid);
        push_q(q_ff, OpenEntry{static_cast<float>(i), 0.0f, static_cast<std::uint32_t>(i), pref});
        push_q(q_lm, OpenEntry{static_cast<float>(i), 0.0f, static_cast<std::uint32_t>(i), pref});
        push_q(q_nov, OpenEntry{1.0f, static_cast<float>(i), static_cast<std::uint32_t>(i), pref});
        push_t(static_cast<int>(i % 16ULL), static_cast<std::uint32_t>(i % 8ULL), pref);
        if (refcnt[eid] != 4U) return false;
    }

    // Pop all from q_ff -> tombstones each edge and drops refcnt 4 -> 3.
    std::size_t real_pops = 0;
    while (!q_ff.empty()) {
        const OpenEntry e = q_ff.top();
        q_ff.pop();
        const std::uint32_t eid = e.ref_id();
        const SearchEdge se = edges[eid];
        if (se.op_id < 0) return false;
        ++real_pops;
        edges[eid].op_id = -1;
        rel_ref(eid);
    }
    if (real_pops != kCount || !free_edges.empty()) return false;

    // Pop all from q_lm -> every single one must hit tombstone skip (op_id < 0)!
    std::size_t tomb_skips = 0;
    while (!q_lm.empty()) {
        const OpenEntry e = q_lm.top();
        q_lm.pop();
        const std::uint32_t eid = e.ref_id();
        if (edges[eid].op_id >= 0) return false;
        ++tomb_skips;
        rel_ref(eid);
    }
    if (tomb_skips != kCount || !free_edges.empty()) return false;

    // Bulk-clear q_nov (refcnt 2 -> 1), then clear type_q (refcnt 1 -> 0 -> free_edges).
    while (!q_nov.empty()) {
        const OpenEntry e = q_nov.top();
        q_nov.pop();
        if (e.is_edge()) rel_ref(e.ref_id());
    }
    if (!free_edges.empty()) return false;
    type_q.clear_and_release([&](std::uint32_t r) {
        if (OpenEntry::is_edge_ref(r)) rel_ref(OpenEntry::unpack_ref_id(r));
    });
    if (free_edges.size() != kCount) return false;
    for (std::size_t i = 0; i < kCount; ++i) {
        if (refcnt[i] != 0U) return false;
    }

    // Allocate kCount fresh edges -> must reuse all freed slots without growing edges.size()!
    for (std::size_t i = 0; i < kCount; ++i) {
        const std::uint32_t eid = alloc_edge(0U, static_cast<std::int32_t>(i));
        const std::uint32_t pref = pack_edge_ref(eid);
        push_q(q_ff, OpenEntry{static_cast<float>(i), 0.0f, static_cast<std::uint32_t>(i), pref});
    }
    if (edges.size() != kCount || !free_edges.empty()) return false;
    while (!q_ff.empty()) {
        const OpenEntry e = q_ff.top();
        q_ff.pop();
        rel_ref(e.ref_id());
    }
    if (free_edges.size() != kCount) return false;

    // Part 2: Reservoir eviction in TypeBasedOpenList when total_entries_ >= kMaxEntries.
    const std::size_t total_type_pushes = TypeBasedOpenList::kMaxEntries + 64ULL;
    std::size_t eviction_count = 0ULL;
    for (std::size_t i = 0; i < total_type_pushes; ++i) {
        const std::uint32_t eid = alloc_edge(1U, static_cast<std::int32_t>(i));
        const std::uint32_t pref = pack_edge_ref(eid);
        bool evicted = false;
        std::uint32_t evicted_ref = 0U;
        const bool stored = type_q.push(1, 1U, pref, &evicted, &evicted_ref);
        if (!stored) return false;
        inc_ref(eid);
        if (evicted) {
            ++eviction_count;
            if (!OpenEntry::is_edge_ref(evicted_ref)) return false;
            rel_ref(OpenEntry::unpack_ref_id(evicted_ref));
        }
    }
    if (eviction_count != 64ULL) return false;
    if (type_q.size() != TypeBasedOpenList::kMaxEntries) return false;
    type_q.clear_and_release([&](std::uint32_t r) {
        if (OpenEntry::is_edge_ref(r)) rel_ref(OpenEntry::unpack_ref_id(r));
    });
    if (free_edges.size() != edges.size()) return false;
    for (std::size_t i = 0; i < refcnt.size(); ++i) {
        if (refcnt[i] != 0U) return false;
    }

    // Part 3: Tail shedding keeps best 50% (smallest h), drops worst 50% + tombstones,
    // releases all discarded edge refs cleanly, and sets dropped_under_mem = true.
    constexpr std::size_t kLive = 5000ULL;
    constexpr std::size_t kDead = 400ULL;
    for (std::size_t i = 0; i < kLive; ++i) {
        const std::uint32_t eid = alloc_edge(2U, static_cast<std::int32_t>(i));
        const std::uint32_t pref = pack_edge_ref(eid);
        push_q(q_ff, OpenEntry{static_cast<float>(kLive - 1ULL - i), 0.0f,
                               static_cast<std::uint32_t>(i), pref});
    }
    for (std::size_t i = 0; i < kDead; ++i) {
        const std::uint32_t eid = alloc_edge(2U, -1); // tombstoned
        const std::uint32_t pref = pack_edge_ref(eid);
        push_q(q_ff, OpenEntry{0.0f, 0.0f, static_cast<std::uint32_t>(kLive + i), pref});
    }
    bool dropped_under_mem = false;
    const std::size_t orig_sz = q_ff.size();
    const std::size_t keep = orig_sz / 2ULL;
    std::vector<OpenEntry> kept;
    kept.reserve(keep);
    while (!q_ff.empty()) {
        const OpenEntry e = q_ff.top();
        q_ff.pop();
        if (e.is_edge() && edges[e.ref_id()].op_id < 0) {
            rel_ref(e.ref_id());
            continue;
        }
        if (kept.size() < keep) {
            kept.push_back(e);
        } else {
            if (e.is_edge()) rel_ref(e.ref_id());
            dropped_under_mem = true;
        }
    }
    q_ff.clear();
    for (const OpenEntry& e : kept) q_ff.push(e);
    if (!dropped_under_mem) return false;
    if (q_ff.size() != keep) return false;
    // Every kept entry must have h < keep (exact best half: 0 .. keep-1).
    float prev_h = -1.0f;
    while (!q_ff.empty()) {
        const OpenEntry e = q_ff.top();
        q_ff.pop();
        if (e.h < prev_h || e.h >= static_cast<float>(keep)) return false;
        prev_h = e.h;
        rel_ref(e.ref_id());
    }
    if (free_edges.size() != edges.size()) return false;
    for (std::size_t i = 0; i < refcnt.size(); ++i) {
        if (refcnt[i] != 0U) return false;
    }
    return true;
}

bool test_v27_novelty_saturation_selftest() {
    // Verify exact 40% saturation auto-reset on nov1_epoch (kNov1EpochSize = 2^20)
    // and uint16_t epoch wraparound.
    std::vector<std::uint16_t> nov1_epoch(kNov1EpochSize, 0);
    std::uint16_t cur_epoch = 1;
    std::size_t bits_set = 0ULL;
    const std::size_t sat_limit = (kNov1EpochSize * 40ULL) / 100ULL;
    std::size_t resets = 0ULL;

    auto reset_nov1 = [&]() {
        ++resets;
        if (cur_epoch == std::numeric_limits<std::uint16_t>::max()) {
            std::fill(nov1_epoch.begin(), nov1_epoch.end(), static_cast<std::uint16_t>(0));
            cur_epoch = 1;
        } else {
            ++cur_epoch;
        }
        bits_set = 0ULL;
    };
    auto mark_nov1 = [&](std::uint64_t hash) -> bool {
        const std::size_t idx = static_cast<std::size_t>(hash & kNov1EpochMask);
        if (nov1_epoch[idx] == cur_epoch) return false;
        nov1_epoch[idx] = cur_epoch;
        if (++bits_set > sat_limit) {
            reset_nov1();
            nov1_epoch[idx] = cur_epoch;
            bits_set = 1ULL;
        }
        return true;
    };

    // Insert sat_limit + 10 distinct slots directly (bijective mod kNov1EpochSize).
    for (std::size_t i = 0; i < sat_limit + 10ULL; ++i) {
        if (!mark_nov1(static_cast<std::uint64_t>(i))) return false;
    }
    if (resets != 1ULL || cur_epoch != 2 || bits_set != 10ULL) return false;
    // Slot 0 was set before reset, so it must now be treated as novel again after auto-reset!
    if (!mark_nov1(0ULL)) return false;
    if (bits_set != 11ULL) return false;

    // Verify uint16_t wraparound zeroes table cleanly.
    cur_epoch = std::numeric_limits<std::uint16_t>::max();
    nov1_epoch[42] = cur_epoch;
    reset_nov1();
    if (cur_epoch != 1 || nov1_epoch[42] != 0 || bits_set != 0ULL) return false;
    return true;
}

bool test_v27_sampled_novelty_saturation_selftest() {
    // 1. Sampled 64-word popcount saturation check on nov1 bitset (2^18 words).
    std::vector<std::uint64_t> bits(kNov1Words, 0ULL);
    if (sampled_bitset_saturated(bits)) return false;

    // Fill 35% of bits uniformly (22 bits per 64-bit word = 34.375%) -> must NOT trigger.
    const std::uint64_t low_mask = (1ULL << 22) - 1ULL;
    std::fill(bits.begin(), bits.end(), low_mask);
    if (sampled_bitset_saturated(bits)) return false;

    // Fill 45% of bits uniformly (29 bits per 64-bit word = 45.3125%) -> MUST trigger!
    const std::uint64_t hi_mask = (1ULL << 29) - 1ULL;
    std::fill(bits.begin(), bits.end(), hi_mask);
    if (!sampled_bitset_saturated(bits)) return false;

    // Reset clears table -> no longer saturated.
    std::fill(bits.begin(), bits.end(), 0ULL);
    if (sampled_bitset_saturated(bits)) return false;

    // 2. Sampled 256-slot saturation check on epoch table (kNov1EpochSize entries).
    std::vector<std::uint16_t> tbl(kNov1EpochSize, 0);
    std::uint16_t cur_epoch = 1;
    if (sampled_epoch_saturated(tbl, cur_epoch)) return false;

    // Fill 35% of sampled strided slots -> must NOT trigger.
    const std::size_t stride = kNov1EpochSize / 256ULL;
    for (std::size_t i = 0; i < 90ULL; ++i) {
        tbl[i * stride] = cur_epoch;
    }
    if (sampled_epoch_saturated(tbl, cur_epoch)) return false;

    // Fill 45% of sampled strided slots (116 / 256 = 45.3%) -> MUST trigger!
    for (std::size_t i = 90ULL; i < 116ULL; ++i) {
        tbl[i * stride] = cur_epoch;
    }
    if (!sampled_epoch_saturated(tbl, cur_epoch)) return false;

    // Advancing epoch clears saturation in O(1).
    ++cur_epoch;
    if (sampled_epoch_saturated(tbl, cur_epoch)) return false;

    // 3. Edge case: empty and tiny tables never divide by zero or read OOB.
    std::vector<std::uint64_t> empty_bits;
    std::vector<std::uint16_t> empty_tbl;
    if (sampled_bitset_saturated(empty_bits)) return false;
    if (sampled_epoch_saturated(empty_tbl, 1)) return false;
    std::vector<std::uint64_t> tiny_bits(4ULL, ~0ULL);
    if (!sampled_bitset_saturated(tiny_bits)) return false;
    return true;
}

bool test_v27_q_res_throttle_selftest() {
    // Verify Q_RES_PREF boost-streak throttling stops boosting after 8 consecutive
    // improved_res events without improved_ff_or_lm or goal drops, preserves stall/plateau
    // counters unless goals drop, and resets streak cleanly when ff/lm or goals improve.
    std::size_t res_boost_streak = 0;
    std::size_t q_res_boosts = 0;
    std::size_t policy_progress_calls = 0;
    std::size_t expansions_since_improvement = 0;
    float best_res_score = 100.0f;

    auto step = [&](bool improved_ff_or_lm, bool improved_goals_here, float cur_res_score_f) {
        if (improved_ff_or_lm || improved_goals_here) {
            res_boost_streak = 0;
        }
        const bool raw_improved_res = (cur_res_score_f + 0.25f < best_res_score);
        if (raw_improved_res) {
            best_res_score = cur_res_score_f;
        }
        const bool improved_res = raw_improved_res && (res_boost_streak < 8ULL);
        if (improved_res && !improved_ff_or_lm) {
            ++res_boost_streak;
        }
        const bool core_improved = improved_ff_or_lm || (improved_res && improved_goals_here);
        if (core_improved) {
            ++policy_progress_calls;
            expansions_since_improvement = 0;
        }
        if (improved_res) {
            ++q_res_boosts;
        }
        if (!core_improved) {
            ++expansions_since_improvement;
        }
    };

    // 20 consecutive resource improvements with zero ff/lm/goal improvement:
    // must cap Q_RES_PREF boosts at 8, never call policy.progress(), and never reset plateau counter!
    for (int i = 1; i <= 20; ++i) {
        step(false, false, 100.0f - static_cast<float>(i));
    }
    if (q_res_boosts != 8ULL || res_boost_streak != 8ULL) return false;
    if (policy_progress_calls != 0ULL) return false;
    if (expansions_since_improvement != 20ULL) return false;

    // A goal drop resets streak to 0 and allows progress/boost again.
    step(false, true, 79.0f);
    if (q_res_boosts != 9ULL || res_boost_streak != 1ULL) return false;
    if (policy_progress_calls != 1ULL || expansions_since_improvement != 0ULL) return false;

    // An h_ff / h_lm improvement resets streak to 0.
    step(true, false, 79.0f);
    if (res_boost_streak != 0ULL || policy_progress_calls != 2ULL) return false;
    return true;
}

} // namespace v27_detail

namespace v28_detail {

bool test_v28_run_frontier_escape(const Task& task,
                                  ResourceGuard& guard,
                                  const std::vector<int>& seed_prefix,
                                  SearchResult& out_res,
                                  ProbeOptions probes,
                                  int round,
                                  std::uint64_t round_seed);
bool test_v28_exhausted_bfws_cache_selftest(const Task& task,
                                            ResourceGuard& guard,
                                            ProbeOptions probes);
bool test_v28_paged_shed_selftest();

bool test_v28_run_frontier_escape(const Task& task,
                                  ResourceGuard& guard,
                                  const std::vector<int>& seed_prefix,
                                  SearchResult& out_res,
                                  ProbeOptions probes,
                                  int round,
                                  std::uint64_t round_seed) {
    WorkingState ws0 = task.initial_state;
    if (task.has_axioms()) {
        task.evaluate_axioms(ws0);
    }
    if (task.is_goal(ws0)) {
        out_res.status = SearchStatus::Solved;
        out_res.plan_cost = 0.0;
        return true;
    }
    FDREncoder fdr(task, guard, nullptr, probes.v22_hygiene, probes.v24_rb_ce,
                   probes.v25_bfws_portfolio);
    SuccessorGenerator sg(task, fdr);
    std::optional<TaskSymmetry> symmetry;
    LandmarkGraph lm_graph(task, guard, &fdr, nullptr, probes.v18_landmarks,
                           probes.v20_ce_pref, probes.v21_landmarks, probes.v22_axioms,
                           probes.v23_goal_order, probes.v26_budget_inv, nullptr,
                           probes.v30_pot_cover);
    std::optional<DeadEndNogoodDB> nogoods_db;
    if (probes.nogoods || probes.utraps) {
        nogoods_db.emplace(task, fdr, guard, probes.v19_axiom_nogoods);
        nogoods_db->set_learning_enabled(probes.nogoods);
        nogoods_db->set_mus_enabled(probes.mus_nogoods);
        nogoods_db->set_utraps_enabled(probes.utraps);
        nogoods_db->set_subset_utraps_enabled(probes.v21_utraps);
        nogoods_db->set_v27_mem_nov(probes.v27_mem_nov);
        nogoods_db->seed_structural_dead_ends(nullptr);
    }
    DeadEndNogoodDB* nogoods_ptr =
        (nogoods_db && nogoods_db->is_eligible()) ? &(*nogoods_db) : nullptr;
    std::optional<BfwsEngine> bfws_engine;
    std::optional<RedBlackEngine> rb_engine;
    std::optional<DecoupledEngine> dec_engine;
    std::optional<Heuristic> shared_heuristic;
    const int root_g = count_unsat_goals(task, ws0);
    SearchContext ctx{task, guard, ws0, fdr, sg, symmetry, nullptr, lm_graph, nogoods_ptr,
                      nullptr, nullptr, nullptr, nullptr, bfws_engine, rb_engine, dec_engine,
                      shared_heuristic, false, -1, 0ULL, /*allow_restarts=*/false,
                      /*retain_frontier=*/true, /*start_with_facts=*/false,
                      /*was_rerooted=*/false, root_g, probes};
    if (!seed_prefix.empty()) {
        WorkingState cur = ws0;
        WorkingState nxt(task.num_facts);
        std::vector<int> fired;
        for (int oid : seed_prefix) {
            if (oid < 0 || oid >= static_cast<int>(task.operators.size())) return false;
            const auto& op = task.operators[static_cast<std::size_t>(oid)];
            if (!task.is_applicable(op, cur)) return false;
            fired.clear();
            task.apply(op, cur, nxt, fired);
            if (task.has_axioms()) task.evaluate_axioms(nxt);
            cur.words.swap(nxt.words);
        }
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(fdr.words_per_state()), 0ULL);
        fdr.pack(cur, pk.data());
        const int g_seed = count_unsat_goals(task, cur);
        ctx.record_saved_frontier(g_seed, -1, static_cast<float>(g_seed),
                                  pk.data(), fdr.words_per_state(), seed_prefix);
    }
    return ctx.run_phase(SearchPhase::FrontierEscape, /*fact_novelty=*/false,
                         std::chrono::steady_clock::now(), out_res, /*return_by=*/0.0,
                         /*patience_override_arg=*/0.0, /*max_extend_sec=*/-1.0,
                         round, round_seed);
}

bool test_v28_exhausted_bfws_cache_selftest(const Task& task,
                                            ResourceGuard& guard,
                                            ProbeOptions probes) {
    WorkingState ws0 = task.initial_state;
    if (task.has_axioms()) task.evaluate_axioms(ws0);
    FDREncoder fdr(task, guard, nullptr, probes.v22_hygiene, probes.v24_rb_ce,
                   probes.v25_bfws_portfolio);
    SuccessorGenerator sg(task, fdr);
    std::optional<TaskSymmetry> symmetry;
    LandmarkGraph lm_graph(task, guard, &fdr, nullptr, probes.v18_landmarks,
                           probes.v20_ce_pref, probes.v21_landmarks, probes.v22_axioms,
                           probes.v23_goal_order, probes.v26_budget_inv, nullptr,
                           probes.v30_pot_cover);
    std::optional<DeadEndNogoodDB> nogoods_db;
    nogoods_db.emplace(task, fdr, guard, probes.v19_axiom_nogoods);
    nogoods_db->set_learning_enabled(true);
    nogoods_db->set_v27_mem_nov(probes.v27_mem_nov);
    DeadEndNogoodDB* nogoods_ptr = nogoods_db->is_eligible() ? &(*nogoods_db) : nullptr;
    std::optional<BfwsEngine> bfws_engine;
    std::optional<RedBlackEngine> rb_engine;
    std::optional<DecoupledEngine> dec_engine;
    std::optional<Heuristic> shared_heuristic;
    const int root_g = count_unsat_goals(task, ws0);
    probes.bfws = true;
    probes.bfws2_lm = true;
    probes.red_black = false;
    probes.decoupled = false;
    probes.v28_plateau_mem = true;
    SearchContext ctx{task, guard, ws0, fdr, sg, symmetry, nullptr, lm_graph, nogoods_ptr,
                      nullptr, nullptr, nullptr, nullptr, bfws_engine, rb_engine, dec_engine,
                      shared_heuristic, false, -1, 0ULL, /*allow_restarts=*/true,
                      /*retain_frontier=*/true, /*start_with_facts=*/false,
                      /*was_rerooted=*/false, root_g, probes};
    // Verify initial state: no cached exhaustion yet.
    if (ctx.bfws2_exhausted_cached || ctx.bfws2_lm_exhausted_cached) return false;
    const std::size_t ng0 = ctx.current_ng_count();
    ctx.bfws2_exhausted_cached = true;
    ctx.bfws2_exhausted_ng_count = ng0;
    ctx.bfws2_lm_exhausted_cached = true;
    ctx.bfws2_lm_exhausted_ng_count = ng0;
    // With ng count unchanged, cache hits (ng_now <= exhausted_ng_count).
    if (!(ctx.current_ng_count() <= ctx.bfws2_exhausted_ng_count)) return false;
    // Verify champion tracking updates strictly on better (goals, lm, h_ff).
    ctx.record_phase_progress(SearchContext::LP_LAMA_RESTART, 5, 4, 6.0f);
    if (ctx.champion_phase != SearchContext::LP_LAMA_RESTART) return false;
    ctx.record_phase_progress(SearchContext::LP_LM_FREE, 6, -1, 5.0f);
    if (ctx.champion_phase != SearchContext::LP_LAMA_RESTART) return false;
    ctx.record_phase_progress(SearchContext::LP_WEIGHTED_G, 3, 2, 4.0f);
    if (ctx.champion_phase != SearchContext::LP_WEIGHTED_G) return false;
    // Verify best_frontier_states caps at 4 and keeps sorted distinct states.
    const int wps = fdr.words_per_state();
    for (int i = 0; i < 6; ++i) {
        std::vector<std::uint64_t> pk(static_cast<std::size_t>(wps), static_cast<std::uint64_t>(i + 1));
        ctx.record_saved_frontier(10 - i, -1, static_cast<float>(10 - i), pk.data(), wps, {0});
    }
    if (ctx.best_frontier_states.size() != 4ULL) return false;
    if (ctx.best_frontier_states.front().goals != 5) return false;
    return true;
}

bool test_v28_paged_shed_selftest() {
    PagedVector<SearchEdge> edges;
    PagedVector<std::uint8_t> refcnt;
    std::vector<std::uint32_t> free_edges;
    PagedMinHeap<OpenEntry> q;
    auto alloc_edge = [&](std::uint32_t pid, std::int32_t oid) -> std::uint32_t {
        const std::uint32_t id = static_cast<std::uint32_t>(edges.size());
        edges.push_back(SearchEdge{pid, oid});
        refcnt.push_back(0U);
        return id;
    };
    auto rel_ref = [&](std::uint32_t eid) {
        std::uint8_t& rc = refcnt[static_cast<std::size_t>(eid)];
        if (rc > 0U && --rc == 0U) {
            edges[static_cast<std::size_t>(eid)].op_id = -1;
            free_edges.push_back(eid);
        }
    };
    constexpr std::size_t kN = 10000ULL;
    for (std::size_t i = 0; i < kN; ++i) {
        const std::uint32_t eid = alloc_edge(0U, static_cast<std::int32_t>(i));
        ++refcnt[eid];
        q.push(OpenEntry{static_cast<float>(kN - 1ULL - i), 0.0f,
                         static_cast<std::uint32_t>(i), pack_edge_ref(eid)});
    }
    const std::size_t keep = q.size() / 2ULL;
    PagedVector<OpenEntry> shed_buf;
    bool dropped = false;
    while (!q.empty()) {
        const OpenEntry e = q.top();
        q.pop();
        if (shed_buf.size() < keep) {
            shed_buf.push_back(e);
        } else {
            if (e.is_edge()) rel_ref(e.ref_id());
            dropped = true;
        }
    }
    q.clear();
    for (std::size_t i = 0; i < shed_buf.size(); ++i) q.push(shed_buf[i]);
    shed_buf.clear();
    if (!dropped || q.size() != keep || free_edges.size() != (kN - keep)) return false;
    float prev_h = -1.0f;
    while (!q.empty()) {
        const OpenEntry e = q.top();
        q.pop();
        if (e.h < prev_h || e.h >= static_cast<float>(keep)) return false;
        prev_h = e.h;
        rel_ref(e.ref_id());
    }
    return free_edges.size() == kN;
}

} // namespace v28_detail

namespace v29_detail {

bool test_v29_probe_mem_cap_rss_primary();
bool test_v29_1b_gating_selftest(const Task& task, ResourceGuard& guard);
bool test_v29_defer_unwind_monotonic_selftest();

bool test_v29_probe_mem_cap_rss_primary() {
    const std::size_t lim = 4096ULL << 20;
    // Case 1: Low RSS (300 MiB), bloated allocator VSize (2600 MiB = 63% of 4 GiB).
    // v28 choked on VSize (safe_ceil 72% - 63% = 9%); v29 stays RSS-primary with 86% VSize soft guard!
    const std::size_t c_v28 =
        compute_probe_mem_cap_impl(lim, 300ULL << 20, 2600ULL << 20, true, false, true, true);
    const std::size_t c_v29 =
        compute_probe_mem_cap_impl(lim, 300ULL << 20, 2600ULL << 20, true, true, true, true);
    if (!(c_v29 > c_v28 * 3ULL)) return false;
    // Case 2: High VSize (88% of limit) triggers the 86% soft VSize safety guard -> throttles to <= 4% of lim.
    const std::size_t c_vsize_hi =
        compute_probe_mem_cap_impl(lim, 400ULL << 20, (lim * 88ULL) / 100ULL, true, true, true, true);
    if (!(c_vsize_hi <= (lim * 5ULL) / 100ULL)) return false;
    // Case 3: cap_hi is 64% when RSS and VSize are low.
    const std::size_t c_hi =
        compute_probe_mem_cap_impl(lim, 200ULL << 20, 200ULL << 20, true, true, true, true);
    if (c_hi != (lim * 64ULL) / 100ULL) return false;
    return true;
}

bool test_v29_1b_gating_selftest(const Task& task, ResourceGuard& guard) {
    WorkingState ws0 = task.initial_state;
    if (task.has_axioms()) task.evaluate_axioms(ws0);
    FDREncoder fdr(task, guard, nullptr, true, true, true);
    SuccessorGenerator sg(task, fdr);
    std::optional<TaskSymmetry> symmetry;
    LandmarkGraph lm_graph(task, guard, &fdr, nullptr, true, true, true, true, true, true);
    std::optional<BfwsEngine> bfws_engine;
    std::optional<RedBlackEngine> rb_engine;
    std::optional<DecoupledEngine> dec_engine;
    std::optional<Heuristic> shared_heuristic;
    ProbeOptions probes;
    probes.v29_search_sched = true;
    const int root_g = count_unsat_goals(task, ws0);
    SearchContext ctx{task, guard, ws0, fdr, sg, symmetry, nullptr, lm_graph, nullptr,
                      nullptr, nullptr, nullptr, nullptr, bfws_engine, rb_engine, dec_engine,
                      shared_heuristic, false, -1, 0ULL, /*allow_restarts=*/true,
                      /*retain_frontier=*/true, /*start_with_facts=*/false,
                      /*was_rerooted=*/false, root_g, probes};
    // Initial state: deep_horizon_complete_ran == false, phase_best_goals == max.
    if (ctx.deep_horizon_complete_ran) return false;
    ctx.record_phase_progress(SearchContext::LP_INITIAL, 10, -1, 10.0f);
    ctx.record_phase_progress(SearchContext::LP_BFWS, 4, -1, 4.0f);
    // BFWS halved initial's best goals (4 * 2 <= 10) -> must suppress 1b!
    const int init_g = ctx.phase_best_goals[SearchContext::LP_INITIAL];
    const int bfws_g = ctx.phase_best_goals[SearchContext::LP_BFWS];
    if (init_g != 10 || bfws_g != 4) return false;
    if (!(bfws_g * 2 <= init_g)) return false;
    // Also check champion == LP_REDBLACK suppression.
    ctx.record_phase_progress(SearchContext::LP_REDBLACK, 1, -1, 1.0f);
    if (ctx.champion_phase != SearchContext::LP_REDBLACK) return false;
    return true;
}

bool test_v29_defer_unwind_monotonic_selftest() {
    // Verify true monotonic progress tracking across basin-escape resync and suspend_long shift.
    float best_h_ff = 10.0f;
    float true_best_h_ff = 10.0f;
    double true_last_progress_sec = 0.0;

    // Real progress at t=5s: h_ff drops 10 -> 4.
    double now = 5.0;
    float h = 4.0f;
    if (h < best_h_ff) best_h_ff = h;
    if (h < true_best_h_ff) {
        true_best_h_ff = h;
        true_last_progress_sec = now;
    }
    if (true_last_progress_sec != 5.0) return false;

    // Basin-escape resync at t=30s lifts best_h_ff from 4 -> 8, then state at t=31s has h=6.
    // best_h_ff improves (6 < 8 -> preferred boosts resume), but true_best_h_ff stays 4!
    now = 30.0;
    best_h_ff = 8.0f;
    now = 31.0;
    h = 6.0f;
    const bool improved_ff = (h < best_h_ff);
    if (improved_ff) best_h_ff = h;
    bool true_improved = false;
    if (h < true_best_h_ff) {
        true_best_h_ff = h;
        true_improved = true;
        true_last_progress_sec = now;
    }
    if (!improved_ff || true_improved || true_last_progress_sec != 5.0) return false;

    // Suspend from t=35s to t=55s (+20s): shift preserves accumulated 30s idle time!
    const double susp_start = 35.0;
    const double susp_end = 55.0;
    true_last_progress_sec += (susp_end - susp_start); // 5 -> 25
    const double idle_at_resume = susp_end - true_last_progress_sec; // 30s (NOT 0s!)
    if (std::abs(idle_at_resume - 30.0) > 1e-9) return false;

    // 16s later (t=71s) with no true progress -> idle = 46s >= 45s -> unwinds cleanly!
    const double idle_later = 71.0 - true_last_progress_sec;
    if (!(idle_later >= 45.0)) return false;

    // True progress at t=72s (h=3 < 4) resets true_last_progress_sec to 72s.
    h = 3.0f;
    if (h < true_best_h_ff) {
        true_best_h_ff = h;
        true_last_progress_sec = 72.0;
    }
    if (true_last_progress_sec != 72.0) return false;
    return true;
}

} // namespace v29_detail

} // namespace autoplan
