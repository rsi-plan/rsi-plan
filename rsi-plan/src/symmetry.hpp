#pragma once

#include "resource_guard.hpp"
#include "task.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace autoplan {

class TaskSymmetry {
public:
    TaskSymmetry() = default;
    TaskSymmetry(const Task& task,
                 ResourceGuard& guard,
                 double budget_sec = 0.15,
                 std::size_t min_class_size = 2);

    bool is_active() const noexcept { return active_; }
    std::size_t num_classes() const noexcept { return classes_.size(); }
    const std::vector<std::vector<int>>& classes() const noexcept { return classes_; }

    void prune_applicable_ops(const WorkingState& ws,
                              std::vector<int>& candidate_ops,
                              std::vector<std::uint64_t>& op_pref_ff_tag,
                              std::vector<std::uint64_t>& op_pref_lm_tag,
                              std::vector<std::uint64_t>& op_pref_cea_tag,
                              std::uint64_t expand_id);

private:
    struct SigSlice {
        std::uint32_t offset = 0;
        std::uint32_t len = 0;
    };

    struct FactKeyHash {
        const std::vector<int>* fact_pred = nullptr;
        const std::vector<std::uint32_t>* fact_args_offsets = nullptr;
        const std::vector<int>* fact_args_data = nullptr;

        std::uint64_t hash_key(int pred_id, const int* args, std::size_t arity) const noexcept;
        bool equal_fact(int f, int pred_id, const int* args, std::size_t arity) const noexcept;
    };

    int lookup_fact(int pred_id, const int* args, std::size_t arity) const noexcept;
    int lookup_canonical_op(const std::vector<int>& norm_op_buf, std::uint64_t h) const noexcept;
    void release_storage() noexcept;

    bool active_ = false;
    int num_base_facts_ = 0;
    int num_objs_ = 0;
    int num_sym_objs_ = 0;

    // Fact decomposition: fact_id -> (pred_id, args[])
    std::vector<int> fact_pred_;
    std::vector<std::uint32_t> fact_args_offsets_;
    std::vector<int> fact_args_data_;
    std::vector<std::uint8_t> fact_has_sym_obj_;

    // Open-addressing hash table for (pred_id, args[]) -> fact_id + 1 (0 = empty).
    std::vector<int> fact_hash_table_;
    std::vector<std::uint64_t> fact_hashes_;

    // Flat canonical normalized operator pool & open-addressing lookup table.
    std::vector<int> norm_op_pool_;
    std::vector<std::uint32_t> norm_op_offsets_;
    std::vector<std::uint32_t> norm_op_lens_;
    std::vector<std::uint64_t> norm_op_hashes_;
    std::vector<int> op_hash_table_; // stores rep_op_id + 1 (0 = empty)

    // Verified disjoint object symmetry classes.
    std::vector<std::vector<int>> classes_;
    std::vector<std::uint32_t> class_offsets_; // into sym_to_obj_ (size num_classes + 1)
    std::vector<int> sym_to_obj_;              // dense sym_idx -> obj_id (ascending within class)
    std::vector<int> obj_to_sym_idx_;          // obj_id -> sym_idx (-1 if non-symmetric)

    // Per-operator deduplicated CSR of symmetric object indices (sym_idx), sorted by obj_id ascending.
    std::vector<std::uint32_t> op_sym_objs_offsets_;
    std::vector<int> op_sym_objs_data_;

    // Pre-allocated runtime scratch buffers (no per-expansion heap churn).
    std::vector<int> sig_arena_;
    std::vector<std::vector<SigSlice>> sym_entries_;
    std::vector<std::uint64_t> sym_sig_hashes_;
    std::vector<int> class_order_;
    std::vector<int> sym_bucket_id_;
    std::vector<int> sym_bucket_rank_;
    std::vector<std::uint32_t> bucket_offsets_;
    std::vector<int> bucket_objs_;
    std::vector<int> bucket_seen_stamp_;
    std::vector<int> bucket_next_rank_;
    int op_stamp_ = 0;

    std::vector<int> obj_map_;
    std::vector<int> obj_map_stamp_;
    int remap_stamp_ = 0;

    std::vector<int> scratch_args_;
    std::vector<int> scratch_vec_;
    std::vector<int> scratch_norm_op_;
    struct ScratchCE {
        std::vector<int> pos_cond;
        std::vector<int> neg_cond;
        std::vector<int> adds;
        std::vector<int> dels;

        bool operator<(const ScratchCE& other) const noexcept {
            if (pos_cond != other.pos_cond) return pos_cond < other.pos_cond;
            if (neg_cond != other.neg_cond) return neg_cond < other.neg_cond;
            if (adds != other.adds) return adds < other.adds;
            return dels < other.dels;
        }
    };
    std::vector<ScratchCE> scratch_ces_;
};

} // namespace autoplan
