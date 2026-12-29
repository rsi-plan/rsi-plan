#pragma once

#include "resource_guard.hpp"
#include "task.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace autoplan {

class FDREncoder;
struct H2Result;

class LandmarkGraph {
public:
    LandmarkGraph(const Task& task,
                  ResourceGuard& guard,
                  const FDREncoder* fdr = nullptr,
                  const H2Result* h2 = nullptr,
                  bool use_v18_enhancements = true,
                  bool exact_ce_pref = true,
                  bool use_v21_enhancements = true,
                  bool use_v22_derived_prefs = true,
                  bool use_v23_scale = true,
                  bool use_v26_budget = true,
                  const std::vector<std::vector<int>>* extra_disj_landmarks = nullptr,
                  bool use_v30_landmarks = true);

    bool is_active() const { return active_; }
    bool has_derived_landmarks() const noexcept { return has_derived_lms_; }
    int num_landmarks() const { return static_cast<int>(landmarks_.size()); }
    std::size_t num_words() const { return num_words_; }
    int num_gn_orderings() const {
        int c = 0;
        for (const auto& lm : landmarks_) c += static_cast<int>(lm.gn_preds.size());
        return c;
    }
    int num_natural_orderings() const {
        int c = 0;
        for (const auto& lm : landmarks_) c += static_cast<int>(lm.ord_preds.size());
        return c;
    }
    int num_reasonable_orderings() const {
        int c = 0;
        for (const auto& lm : landmarks_) c += static_cast<int>(lm.reas_preds.size());
        return c;
    }

    int evaluate_root(const WorkingState& ws0,
                      std::uint64_t* out_reached,
                      std::vector<int>& out_pref_ops) const;

    int evaluate(const WorkingState& ws,
                 const std::uint64_t* parent_reached,
                 std::uint64_t* out_reached,
                 std::vector<int>& out_pref_ops) const;

    // Split evaluation + preferred-operator extraction so callers that already generated
    // applicable operators can avoid scanning tens of thousands of high-fanin landmark achievers.
    int evaluate_root_h(const WorkingState& ws0,
                        std::uint64_t* out_reached) const;

    int evaluate_h(const WorkingState& ws,
                   const std::uint64_t* parent_reached,
                   std::uint64_t* out_reached) const;

    void collect_preferred_ops(const WorkingState& ws,
                               const std::vector<int>* applicable_ops,
                               std::vector<int>& out_pref_ops) const;

    void collect_preferred_ops(const WorkingState& ws,
                               const std::uint64_t* reached,
                               const std::vector<int>* applicable_ops,
                               std::vector<int>& out_pref_ops) const;

private:
    struct LandmarkNode {
        std::array<int, 8> facts{};   // sorted, unique inline facts [0..min(num_facts,8)-1]
        std::vector<int> extra_facts; // overflow facts [8..num_facts-1] when num_facts > 8 (up to 36)
        std::uint8_t num_facts = 0;
        bool is_goal = false;
        bool inactive = false;
        bool is_instantaneous = false;
        std::vector<int> gn_preds;
        std::vector<int> gn_succs;
        std::vector<int> ord_preds;  // sound natural (_n) predecessors
        std::vector<int> ord_succs;  // sound natural (_n) successors
        std::vector<int> reas_preds; // HPS reasonable (_r) predecessors (progress future without blocking past)

        int fact_at(std::uint8_t k) const noexcept {
            return (k < 8) ? facts[k] : extra_facts[static_cast<std::size_t>(k - 8)];
        }
    };

    const Task& task_;
    bool active_ = false;
    bool exact_ce_pref_ = true;
    bool use_v21_enhancements_ = true;
    bool use_v30_landmarks_ = true;
    bool has_derived_lms_ = false;
    bool has_eval_cycle_ = false;
    std::size_t num_words_ = 0;

    int num_neg_props_ = 0;
    std::vector<int> neg_slot_to_fact_; // neg slot -> base fact id
    std::vector<int> fact_to_neg_slot_; // base fact id -> neg slot (empty if num_neg_props_ == 0)

    std::vector<LandmarkNode> landmarks_;
    std::vector<int> topo_order_;
    std::vector<std::uint64_t> active_mask_;
    std::vector<std::uint64_t> goal_or_has_gn_succ_mask_;
    std::vector<std::uint64_t> has_reas_pred_mask_;

    // Map prop_id -> offset index in lm_slot_to_ops_offsets_, or -1 if prop not in any landmark
    std::vector<int> prop_to_lm_slot_;
    std::vector<int> lm_slot_to_ops_offsets_;
    std::vector<int> lm_slot_to_ops_data_;
    // Parallel to lm_slot_to_ops_data_: -1 = unconditional, >=0 = unique ce index, -2 = multiple CEs
    std::vector<int> lm_slot_to_ce_idx_;

    // Reusable per-expansion scratch buffers for zero-allocation, sort-free compute_h_and_prefs()
    mutable std::vector<int> op_pref_stamp_;
    mutable int op_pref_stamp_id_ = 0;
    mutable std::vector<int> slot_pref_stamp_;
    mutable int slot_pref_stamp_id_ = 0;
    mutable std::vector<int> frontier_lms_scratch_;
    mutable std::vector<int> fallback_lms_scratch_;
    mutable std::vector<std::uint64_t> last_reached_scratch_;

    bool is_prop_satisfied(int prop_id, const WorkingState& ws) const;
    bool is_satisfied(const LandmarkNode& lm, const WorkingState& ws) const;
    int compute_h_only(const WorkingState& ws,
                       const std::uint64_t* reached) const;
    int compute_h_and_frontier(const WorkingState& ws,
                               const std::uint64_t* reached) const;
    int compute_h_and_prefs(const WorkingState& ws,
                            const std::uint64_t* reached,
                            std::vector<int>& out_pref_ops) const;
};

} // namespace autoplan
