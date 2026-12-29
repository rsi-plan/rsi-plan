#pragma once

#include "fdr.hpp"
#include "resource_guard.hpp"
#include "symmetry.hpp"
#include "task.hpp"

#include <array>
#include <bit>
#include <cstdint>
#include <vector>

namespace autoplan {

// Sound Orbit Space Canonicalization over verified product-of-symmetric-groups
// automorphisms prod_k Sym(C_k) <= Aut(Pi) with verified FDR variable equivariance.
class OrbitSymmetry {
public:
    OrbitSymmetry() = default;
    OrbitSymmetry(const Task& task,
                  const FDREncoder& fdr,
                  const TaskSymmetry& sym,
                  ResourceGuard& guard);

    bool is_active() const noexcept { return active_; }
    int words_per_state() const noexcept { return words_per_state_; }

    // Writes canonical packed state pi_s(packed) for an explicit verified automorphism
    // pi_s in prod_k Sym(C_k) <= Aut(Pi) into out_canon (size >= words_per_state_).
    // 100% sound for both satisficing duplicate pruning and unsolvability proofs.
    void canonicalize_packed(const std::uint64_t* packed,
                             std::uint64_t* out_canon) const noexcept;

    // Invokes fn(var, val_in_b) in strict ascending order of FDR variable index for every
    // variable where packed_a and packed_b differ, using word-XOR skipping and ctz on
    // contiguous 1-bit words. Bit-exact with a full 0..num_vars-1 scan in O(words + |diff|).
    template <typename Fn>
    void for_each_diff_var(const std::uint64_t* packed_a,
                           const std::uint64_t* packed_b,
                           Fn&& fn) const noexcept {
        if (!active_ || packed_a == nullptr || packed_b == nullptr) return;
        for (int w = 0; w < words_per_state_; ++w) {
            const std::size_t uw = static_cast<std::size_t>(w);
            const std::uint64_t diff = packed_a[uw] ^ packed_b[uw];
            if (diff == 0ULL) continue;
            const std::uint32_t beg = word_var_offsets_[uw];
            const std::uint32_t end = word_var_offsets_[uw + 1ULL];
            const std::uint64_t wb = packed_b[uw];
            if (word_all_1bit_[uw] != 0U) {
                const int base_var = word_vars_[beg].var;
                std::uint64_t rem = diff & word_used_mask_[uw];
                while (rem != 0ULL) {
                    const int bit = std::countr_zero(rem);
                    rem &= (rem - 1ULL);
                    const int new_val = static_cast<int>((wb >> bit) & 1ULL);
                    fn(base_var + bit, new_val);
                }
            } else {
                for (std::uint32_t p = beg; p < end; ++p) {
                    const WordVar& wv = word_vars_[p];
                    if ((diff & wv.shifted_mask) != 0ULL) {
                        const int new_val = static_cast<int>((wb >> wv.shift) & wv.mask);
                        fn(wv.var, new_val);
                    }
                }
            }
        }
    }

private:
    struct WordVar {
        int var = 0;
        std::uint8_t shift = 0;
        std::uint64_t mask = 0;
        std::uint64_t shifted_mask = 0;
    };

    struct SymDirtyWord {
        int word_idx = 0;
        std::uint64_t clear_mask = ~0ULL;
        std::uint64_t default_or = 0ULL;
    };

    struct SymBinWord {
        int word_idx = 0;
        std::uint64_t bit_mask = 0ULL;
        std::uint64_t none_bits = 0ULL;
        std::array<int, 64> bit_fact{};
    };

    struct SymMvVar {
        int word_idx = 0;
        std::uint8_t shift = 0;
        std::uint64_t mask = 0ULL;
        int none_val = -1;
        std::uint32_t ds = 0U;
        std::uint32_t fact_off = 0U;
    };

    struct FactWrite {
        int word_idx = -1;
        std::uint64_t clear_mask = ~0ULL;
        std::uint64_t set_bits = 0ULL;
    };

    int read_var_local(const std::uint64_t* packed, int v) const noexcept {
        const std::size_t idx = static_cast<std::size_t>(v);
        const std::uint64_t w = packed[var_word_idx_[idx]];
        return static_cast<int>((w >> var_bit_shift_[idx]) & var_mask_[idx]);
    }

    int lookup_multi_fact(int pred_id, const int* args, std::size_t arity) const noexcept;
    void release_storage() noexcept;

    const FDREncoder* fdr_ = nullptr;
    bool active_ = false;
    int words_per_state_ = 1;
    int num_base_facts_ = 0;
    int num_objs_ = 0;
    int num_sym_objs_ = 0;
    int num_classes_ = 0;

    // Self-verified mirror of FDREncoder's bit-packing layout & word-indexed diff tables
    std::vector<int> var_word_idx_;
    std::vector<std::uint8_t> var_bit_shift_;
    std::vector<std::uint64_t> var_mask_;
    std::vector<std::uint32_t> word_var_offsets_; // size words_per_state_ + 1
    std::vector<WordVar> word_vars_;
    std::vector<std::uint8_t> word_all_1bit_;
    std::vector<std::uint64_t> word_used_mask_;

    // Compact hot-path structures for reading, resetting, and writing symmetric FDR variables
    std::vector<SymDirtyWord> sym_dirty_words_;
    std::vector<SymBinWord> sym_bin_words_;
    std::vector<SymMvVar> sym_mv_vars_;
    std::vector<int> mv_var_facts_;
    std::vector<FactWrite> fact_writes_;

    // Verified disjoint FDR-equivariant symmetry classes C_0, ..., C_{m-1}
    std::vector<std::uint32_t> class_offsets_; // size num_classes_ + 1
    std::vector<int> sym_to_obj_;              // dense sym_idx -> obj_id
    std::vector<int> sym_class_;               // dense sym_idx -> class_id
    std::vector<int> obj_to_sym_idx_;          // obj_id -> sym_idx (-1 if non-symmetric)

    // Per-base-fact classification:
    //   0 = Invariant (0 sym objs), 1 = SingleSym (1 distinct sym obj), 2 = MultiSym (>=2 distinct sym objs)
    std::vector<std::uint8_t> fact_kind_;
    std::vector<int> fact_single_sym_;         // sym_idx for kind == 1, else -1
    std::vector<int> fact_tmpl_base_;          // base offset into tmpl_facts_ for kind == 1
    std::vector<int> tmpl_facts_;              // flat orbit table: base + local_idx -> fact_id
    std::vector<std::uint64_t> fact_h1_;       // precomputed commutative hash1 for kind == 1
    std::vector<std::uint64_t> fact_h2_;       // precomputed commutative hash2 for kind == 1

    // Compact decomposition & open-addressing lookup table (retained only when MultiSym facts exist)
    std::vector<int> fact_pred_;
    std::vector<std::uint64_t> fact_base_ph_;
    std::vector<std::uint32_t> fact_args_offsets_;
    std::vector<int> fact_args_data_;
    std::vector<std::uint64_t> fact_hashes_;
    std::vector<int> multi_hash_table_; // stores fact_id + 1 (0 = empty)

    // Pre-allocated zero-allocation runtime scratch buffers
    mutable std::vector<int> active_sym_facts_;
    mutable std::vector<int> active_multi_facts_;
    mutable std::vector<std::uint64_t> base_sum_;
    mutable std::vector<std::uint64_t> base_xor_;
    mutable std::vector<std::uint64_t> sig_sum_;
    mutable std::vector<std::uint64_t> sig_xor_;
    mutable std::vector<int> sym_col_;
    mutable std::vector<int> sym_next_col_;
    mutable std::vector<int> class_order_;
    mutable std::vector<int> sym_pi_local_;
    mutable std::vector<int> obj_pi_;
    mutable std::vector<int> multi_touched_stamp_;
    mutable int multi_touch_cur_stamp_ = 0;
    mutable std::vector<int> scratch_args_;
};

} // namespace autoplan
