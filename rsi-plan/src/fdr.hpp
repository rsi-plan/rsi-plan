#pragma once

#include "h2_mutexes.hpp"
#include "resource_guard.hpp"
#include "task.hpp"

#include <cstdint>
#include <vector>

namespace autoplan {

class FDREncoder {
public:
    FDREncoder() = default;
    FDREncoder(const Task& task, ResourceGuard& guard, const H2Result* h2 = nullptr,
               bool v22_hygiene = true, bool v24_fdr = true, bool v25_fdr = true);

    int words_per_state() const noexcept { return words_per_state_; }
    int num_vars() const noexcept { return num_vars_; }
    int num_base_facts() const noexcept { return num_base_facts_; }

    int fact_to_var(int f) const noexcept {
        return fact_to_var_[static_cast<std::size_t>(f)];
    }

    int fact_to_val(int f) const noexcept {
        return fact_to_val_[static_cast<std::size_t>(f)];
    }

    int var_none_val(int v) const noexcept {
        return var_none_val_[static_cast<std::size_t>(v)];
    }

    int var_domain_size(int v) const noexcept {
        return var_domain_size_[static_cast<std::size_t>(v)];
    }

    int var_fact(int v, int val) const noexcept {
        return var_val_to_fact_[static_cast<std::size_t>(
            var_fact_offset_[static_cast<std::size_t>(v)] + val)];
    }

    int read_var_packed(const std::uint64_t* packed, int v) const noexcept {
        return read_var(packed, v);
    }

    const std::vector<int>& goal_vars() const noexcept {
        return goal_vars_;
    }

    const std::vector<std::vector<int>>& var_dtg(int v) const noexcept {
        return var_dtgs_[static_cast<std::size_t>(v)];
    }

    const std::vector<std::vector<int>>& mutex_groups() const noexcept {
        return mutex_groups_;
    }

    bool are_facts_mutex(int f1, int f2) const noexcept {
        if (f1 == f2 || f1 < 0 || f2 < 0 || f1 >= num_base_facts_ || f2 >= num_base_facts_) {
            return false;
        }
        const int v1 = fact_to_var_[static_cast<std::size_t>(f1)];
        if (v1 >= 0 && v1 == fact_to_var_[static_cast<std::size_t>(f2)]) {
            return true;
        }
        if (fact_mutex_off_.empty()) return false;
        int i1 = fact_mutex_off_[static_cast<std::size_t>(f1)];
        const int e1 = fact_mutex_off_[static_cast<std::size_t>(f1) + 1];
        int i2 = fact_mutex_off_[static_cast<std::size_t>(f2)];
        const int e2 = fact_mutex_off_[static_cast<std::size_t>(f2) + 1];
        while (i1 < e1 && i2 < e2) {
            const int g1 = fact_mutex_dat_[static_cast<std::size_t>(i1)];
            const int g2 = fact_mutex_dat_[static_cast<std::size_t>(i2)];
            if (g1 == g2) return true;
            if (g1 < g2) ++i1;
            else ++i2;
        }
        return false;
    }

    void pack(const WorkingState& ws, std::uint64_t* dst) const;
    void unpack(const std::uint64_t* src, WorkingState& ws) const;

    bool is_goal_packed(const std::uint64_t* packed) const;
    int count_unsatisfied_goals_packed(const std::uint64_t* packed) const;

    void apply_to_packed(const GroundOperator& op,
                         const WorkingState& pre_ws,
                         const std::uint64_t* pre_packed,
                         std::uint64_t* next_packed,
                         std::vector<int>& scratch_fired) const;

    void apply_to_packed_strips(const GroundOperator& op,
                                const std::uint64_t* cur_packed,
                                std::uint64_t* out_packed) const;

private:
    int read_var(const std::uint64_t* packed, int v) const noexcept {
        const std::size_t idx = static_cast<std::size_t>(v);
        const std::uint64_t w = packed[var_word_idx_[idx]];
        return static_cast<int>((w >> var_bit_shift_[idx]) & var_mask_[idx]);
    }

    void write_var(std::uint64_t* packed, int v, int val) const noexcept {
        const std::size_t idx = static_cast<std::size_t>(v);
        const std::size_t widx = static_cast<std::size_t>(var_word_idx_[idx]);
        const std::uint8_t shift = var_bit_shift_[idx];
        const std::uint64_t mask = var_mask_[idx];
        packed[widx] = (packed[widx] & ~(mask << shift)) |
                       ((static_cast<std::uint64_t>(val) & mask) << shift);
    }

    const Task* task_ = nullptr;
    int num_base_facts_ = 0;
    int num_vars_ = 0;
    int words_per_state_ = 1;

    std::vector<int> var_none_val_;
    std::vector<int> var_domain_size_;
    std::vector<int> var_word_idx_;
    std::vector<std::uint8_t> var_bit_shift_;
    std::vector<std::uint64_t> var_mask_;

    std::vector<int> fact_to_var_;
    std::vector<int> fact_to_val_;

    // For unpack(): maps (v, val) -> base fact id (or -1 for none_val)
    std::vector<int> var_fact_offset_;
    std::vector<int> var_val_to_fact_;

    std::vector<int> goal_vars_;
    std::vector<std::vector<std::vector<int>>> var_dtgs_;

    // All verified overlapping mutex groups (lifted invariants + syntactic + h^2)
    std::vector<std::vector<int>> mutex_groups_;
    std::vector<int> fact_mutex_off_;
    std::vector<int> fact_mutex_dat_;

    // Precomputed state where every variable has its default/none value (0 for binary/closed, none_val for open)
    std::vector<std::uint64_t> default_packed_;
};

} // namespace autoplan
