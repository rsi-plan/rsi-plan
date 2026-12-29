#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <utility>
#include <vector>

namespace autoplan {

struct SearchNodeMeta {
    float h_ff = 0.0f;
    std::int32_t h_lm = 0;
    std::uint32_t lm_word_offset = UINT32_MAX;
    std::int32_t parent_id = -1;
    std::int32_t op_id = -1;
    std::uint32_t g_depth = 0;
    std::uint8_t flags = 0; // bit 0: expanded/evaluated, bit 1: dead_end
};
static_assert(sizeof(SearchNodeMeta) <= 28);
static_assert(sizeof(SearchNodeMeta) <= 32);

struct SearchEdge {
    std::uint32_t parent_id = 0;
    std::int32_t op_id = -1;
};
static_assert(sizeof(SearchEdge) == 8);

template <typename T>
class PagedVector {
public:
    static constexpr std::size_t kChunkBits = 16;
    static constexpr std::size_t kChunkSize = 1ULL << kChunkBits; // 65,536 elements
    static constexpr std::size_t kChunkMask = kChunkSize - 1ULL;

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }

    void reserve(std::size_t) {}

    void clear() noexcept {
        chunks_.clear();
        size_ = 0;
    }

    void push_back(const T& val) {
        const std::size_t chunk_idx = size_ >> kChunkBits;
        if (chunk_idx >= chunks_.size()) {
            chunks_.emplace_back();
            chunks_.back().reserve(kChunkSize);
        }
        chunks_[chunk_idx].push_back(val);
        ++size_;
    }

    void push_back(T&& val) {
        const std::size_t chunk_idx = size_ >> kChunkBits;
        if (chunk_idx >= chunks_.size()) {
            chunks_.emplace_back();
            chunks_.back().reserve(kChunkSize);
        }
        chunks_[chunk_idx].push_back(std::move(val));
        ++size_;
    }

    template <typename... Args>
    void emplace_back(Args&&... args) {
        const std::size_t chunk_idx = size_ >> kChunkBits;
        if (chunk_idx >= chunks_.size()) {
            chunks_.emplace_back();
            chunks_.back().reserve(kChunkSize);
        }
        chunks_[chunk_idx].emplace_back(std::forward<Args>(args)...);
        ++size_;
    }

    void pop_back() noexcept {
        const std::size_t last_idx = --size_;
        chunks_[last_idx >> kChunkBits].pop_back();
        if (chunks_.size() > (last_idx >> kChunkBits) + 2) {
            chunks_.pop_back();
        }
    }

    void resize(std::size_t new_size, const T& val = T()) {
        if (new_size > size_) {
            while (size_ < new_size) {
                const std::size_t chunk_idx = size_ >> kChunkBits;
                if (chunk_idx >= chunks_.size()) {
                    chunks_.emplace_back();
                    chunks_.back().reserve(kChunkSize);
                }
                const std::size_t avail = kChunkSize - chunks_[chunk_idx].size();
                const std::size_t add = std::min(avail, new_size - size_);
                chunks_[chunk_idx].insert(chunks_[chunk_idx].end(), add, val);
                size_ += add;
            }
        } else if (new_size < size_) {
            if (new_size == 0) {
                clear();
                return;
            }
            const std::size_t last_chunk = (new_size - 1) >> kChunkBits;
            const std::size_t keep_in_last = ((new_size - 1) & kChunkMask) + 1;
            chunks_.resize(last_chunk + 1);
            chunks_[last_chunk].resize(keep_in_last);
            size_ = new_size;
        }
    }

    T& operator[](std::size_t idx) noexcept {
        return chunks_[idx >> kChunkBits][idx & kChunkMask];
    }

    const T& operator[](std::size_t idx) const noexcept {
        return chunks_[idx >> kChunkBits][idx & kChunkMask];
    }

    T& back() noexcept { return (*this)[size_ - 1]; }
    const T& back() const noexcept { return (*this)[size_ - 1]; }

    std::size_t bytes_used() const noexcept {
        return size_ * sizeof(T);
    }

private:
    std::vector<std::vector<T>> chunks_;
    std::size_t size_ = 0;
};

template <typename T, typename Compare = std::greater<T>>
class PagedMinHeap {
public:
    bool empty() const noexcept { return data_.empty(); }
    std::size_t size() const noexcept { return data_.size(); }
    std::size_t bytes_used() const noexcept { return data_.bytes_used(); }
    const T& top() const noexcept { return data_[0]; }

    void clear() noexcept { data_.clear(); }

    void push(const T& val) {
        std::size_t idx = data_.size();
        data_.push_back(val);
        while (idx > 0) {
            const std::size_t parent = (idx - 1) >> 1;
            if (comp_(data_[parent], val)) {
                data_[idx] = data_[parent];
                idx = parent;
            } else {
                break;
            }
        }
        data_[idx] = val;
    }

    void pop() {
        T last = std::move(data_.back());
        data_.pop_back();
        if (data_.empty()) return;

        const std::size_t n = data_.size();
        std::size_t idx = 0;
        while (true) {
            const std::size_t left = (idx << 1) + 1;
            if (left >= n) break;
            const std::size_t right = left + 1;
            std::size_t best = left;
            if (right < n && comp_(data_[left], data_[right])) {
                best = right;
            }
            if (comp_(last, data_[best])) {
                data_[idx] = std::move(data_[best]);
                idx = best;
            } else {
                break;
            }
        }
        data_[idx] = std::move(last);
    }

private:
    PagedVector<T> data_;
    Compare comp_{};
};

class StateArena {
public:
    explicit StateArena(int words_per_state = 1)
        : words_per_state_(std::max(1, words_per_state)),
          states_per_chunk_(std::max<std::size_t>(
              1, std::bit_floor(524288ULL / std::max<std::size_t>(
                                                1, static_cast<std::size_t>(words_per_state_))))),
          chunk_shift_(static_cast<unsigned>(std::countr_zero(states_per_chunk_))),
          chunk_mask_(states_per_chunk_ - 1ULL),
          chunk_words_(states_per_chunk_ * static_cast<std::size_t>(words_per_state_)) {}

    int words_per_state() const noexcept { return words_per_state_; }
    std::size_t states_per_chunk() const noexcept { return states_per_chunk_; }
    std::uint32_t size() const noexcept { return num_states_; }

    void reserve(std::size_t) {}

    std::uint32_t allocate_node() {
        const std::uint32_t id = num_states_++;
        const std::size_t chunk_idx = static_cast<std::size_t>(id) >> chunk_shift_;
        if (chunk_idx >= chunks_.size()) {
            chunks_.emplace_back();
            chunks_.back().reserve(chunk_words_);
        }
        auto& chunk = chunks_[chunk_idx];
        chunk.resize(chunk.size() + static_cast<std::size_t>(words_per_state_), 0ULL);
        return id;
    }

    std::uint32_t push_state(const std::uint64_t* src) {
        const std::uint32_t id = num_states_++;
        const std::size_t chunk_idx = static_cast<std::size_t>(id) >> chunk_shift_;
        if (chunk_idx >= chunks_.size()) {
            chunks_.emplace_back();
            chunks_.back().reserve(chunk_words_);
        }
        auto& chunk = chunks_[chunk_idx];
        chunk.insert(chunk.end(), src, src + words_per_state_);
        return id;
    }

    const std::uint64_t* get(std::uint32_t node_id) const noexcept {
        return chunks_[static_cast<std::size_t>(node_id) >> chunk_shift_].data() +
               (static_cast<std::size_t>(node_id) & chunk_mask_) *
                   static_cast<std::size_t>(words_per_state_);
    }

    std::uint64_t* get_mut(std::uint32_t node_id) noexcept {
        return chunks_[static_cast<std::size_t>(node_id) >> chunk_shift_].data() +
               (static_cast<std::size_t>(node_id) & chunk_mask_) *
                   static_cast<std::size_t>(words_per_state_);
    }

    std::size_t bytes_used() const noexcept {
        return static_cast<std::size_t>(num_states_) *
               static_cast<std::size_t>(words_per_state_) * sizeof(std::uint64_t);
    }

private:
    int words_per_state_ = 1;
    std::size_t states_per_chunk_ = 1;
    unsigned chunk_shift_ = 0;
    std::size_t chunk_mask_ = 0;
    std::size_t chunk_words_ = 1;
    std::uint32_t num_states_ = 0;
    std::vector<std::vector<std::uint64_t>> chunks_;
};

class FlatStateHashSet {
public:
    static constexpr std::uint32_t EMPTY = UINT32_MAX;

    explicit FlatStateHashSet(int words_per_state = 1, std::size_t initial_capacity = 1024)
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
    std::size_t capacity() const noexcept { return buckets_.size(); }
    std::size_t bytes_used() const noexcept { return buckets_.bytes_used() + next_node_.bytes_used(); }

    std::uint32_t find(const std::uint64_t* packed, const StateArena& arena) const noexcept {
        const std::uint64_t h = hash_state(packed);
        const std::size_t b = bucket_index(h);
        for (std::uint32_t cur = buckets_[b]; cur != EMPTY; cur = next_node_[cur]) {
            if (equal_states(arena.get(cur), packed)) return cur;
        }
        return EMPTY;
    }

    template <typename MetaContainer>
    std::pair<std::uint32_t, bool> find_or_insert(const std::uint64_t* candidate_packed,
                                                  StateArena& arena,
                                                  MetaContainer& metas) {
        return insert_if_absent(candidate_packed, arena, SearchNodeMeta{}, metas);
    }

    template <typename MetaContainer>
    std::pair<std::uint32_t, bool> insert_if_absent(const std::uint64_t* packed,
                                                    StateArena& arena,
                                                    const SearchNodeMeta& init_meta,
                                                    MetaContainer& metas) {
        const std::uint64_t h = hash_state(packed);
        std::size_t b = bucket_index(h);
        for (std::uint32_t cur = buckets_[b]; cur != EMPTY; cur = next_node_[cur]) {
            if (equal_states(arena.get(cur), packed)) {
                return {cur, false};
            }
        }

        while (size_ + 1 > max_load_) {
            split_next_bucket(arena);
        }
        b = bucket_index(h);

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
        return {new_id, true};
    }

private:
    static std::uint64_t mix64(std::uint64_t x) noexcept {
        x += 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    }

    std::uint64_t hash_state(const std::uint64_t* words) const noexcept {
        std::uint64_t h = 0x243f6a8885a308d3ULL ^ static_cast<std::uint64_t>(words_per_state_);
        for (int i = 0; i < words_per_state_; ++i) {
            h = mix64(h ^ mix64(words[i]));
        }
        return h;
    }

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

} // namespace autoplan
