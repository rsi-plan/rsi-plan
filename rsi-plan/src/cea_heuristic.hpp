#pragma once

#include "fdr.hpp"
#include "resource_guard.hpp"
#include "task.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace autoplan {

class CEAHeuristic {
public:
    static constexpr double DEAD_END = std::numeric_limits<double>::infinity();

    CEAHeuristic(const Task& task,
                 const FDREncoder& fdr,
                 ResourceGuard& guard,
                 double ctor_budget_sec = 0.25);

    bool is_active() const noexcept { return active_; }

    double evaluate(const WorkingState& ws,
                    const std::uint64_t* packed_state,
                    ResourceGuard& guard,
                    std::vector<int>& out_pref_ops);

private:
    static constexpr std::int64_t kInfCost = std::numeric_limits<std::int64_t>::max() / 4;
    static constexpr int kMaxDomainSize = 2048;
    static constexpr std::size_t kMaxSumDomainSq = 4000000ULL;
    static constexpr std::size_t kMaxTransitions = 2000000ULL;
    static constexpr std::size_t kMaxCondsAndEffs = 16000000ULL;
    static constexpr std::size_t kMaxEvalWaitNodes = 8000000ULL;
    static constexpr std::size_t kMaxEvalContextInts = 32000000ULL;

    struct Cond {
        std::int32_t pred_idx = 0;
        std::int32_t val = 0;
    };

    struct SideEff {
        std::int32_t pred_idx = 0;
        std::int32_t match_val = -1; // -1: unconditional set new_val; >=0: if == match_val -> new_val
        std::int32_t new_val = 0;
    };

    struct Transition {
        std::int32_t op_id = -1;
        std::int32_t target_val = -1;
        std::uint32_t cond_begin = 0;
        std::uint32_t cond_end = 0;
        std::uint32_t eff_begin = 0;
        std::uint32_t eff_end = 0;
    };

    struct GoalTarget {
        int var = 0;
        int val = 0;
        bool is_neg_disj = false;
    };

    struct HeapEntry {
        std::int64_t dist = 0;
        std::int32_t local_node = 0;
        std::int32_t var = 0;
        std::int16_t start_val = 0;
        std::int16_t val = 0;

        bool operator>(const HeapEntry& other) const noexcept {
            if (dist != other.dist) return dist > other.dist;
            return local_node > other.local_node;
        }
    };

    struct WaitingTransition {
        std::int32_t target_node = -1;
        std::int32_t source_node = -1;
        std::int32_t trans_idx = -1;
        std::int32_t target_var = 0;
        std::int16_t target_start_val = 0;
        std::int16_t target_val = 0;
        std::int64_t total_cost = 0;
        std::int32_t remaining_unsat = 0;
    };

    struct WaitNode {
        std::int32_t wt_idx = -1;
        std::int32_t next = -1;
    };

    struct ActiveGoalNode {
        std::int32_t local_node = -1;
        int var = 0;
        int start_val = 0;
        int val = 0;
    };

    struct PrefStackEntry {
        std::int32_t local_node = -1;
        int var = 0;
        int start_val = 0;
        int val = 0;
    };

    const Task& task_;
    const FDREncoder& fdr_;
    bool active_ = false;
    bool contradictory_goals_ = false;

    int num_vars_ = 0;
    int total_values_ = 0;
    std::size_t total_nodes_ = 0;

    std::vector<int> var_domain_size_;
    std::vector<int> var_none_val_;
    std::vector<int> var_val_offset_;
    std::vector<std::uint32_t> local_prob_offset_;

    // Causal predecessors per variable v: preds_list_[preds_offset_[v] .. preds_offset_[v+1])
    std::vector<int> preds_offset_;
    std::vector<int> preds_list_;

    // Specific transitions indexed by val_id = var_val_offset_[v] + src_val
    std::vector<std::uint32_t> specific_offsets_;
    std::vector<Transition> transitions_;

    // Wildcard transitions (src_val == -1) indexed by v
    std::vector<std::uint32_t> wildcard_offsets_;
    std::vector<Transition> wildcard_transitions_;

    std::vector<Cond> conds_;
    std::vector<SideEff> side_effs_;

    std::vector<GoalTarget> goals_;

    // Reusable per-evaluation scratch buffers (no heap churn after warmup)
    std::uint32_t eval_stamp_ = 0;
    std::vector<std::uint64_t> scratch_packed_;
    std::vector<std::uint32_t> problem_init_stamp_;
    std::vector<std::int64_t> node_dist_;
    std::vector<std::int32_t> waiter_head_;
    std::vector<std::int32_t> best_parent_;
    std::vector<std::int32_t> best_trans_; // >= 0: transitions_[i]; <= -2: wildcard_transitions_[-2 - i]
    std::vector<std::uint32_t> settled_stamp_;
    std::vector<std::int32_t> context_offset_;
    std::vector<std::uint32_t> visited_pref_stamp_;
    std::vector<std::uint32_t> op_pref_stamp_;

    // Goal tracking per (v, start_val) problem
    std::vector<std::uint32_t> pos_goal_target_stamp_;
    std::vector<int> pos_goal_target_val_;
    std::vector<std::uint32_t> disj_goal_stamp_;
    std::vector<int> disj_goal_fb_val_;
    std::vector<std::int32_t> disj_goal_win_node_;
    std::vector<int> disj_goal_win_var_;
    std::vector<int> disj_goal_win_start_;
    std::vector<int> disj_goal_win_val_;

    std::vector<HeapEntry> pq_buf_;
    std::vector<WaitingTransition> waiting_trans_;
    std::vector<WaitNode> wait_nodes_;
    std::vector<int> context_pool_;
    std::vector<std::int32_t> pending_cond_nodes_;
    std::vector<ActiveGoalNode> active_goal_nodes_;
    std::vector<int> active_disj_probs_;
    std::vector<PrefStackEntry> pref_stack_;

    void disable_and_clear() noexcept;
    std::int32_t ensure_problem_initialized(int v, int start_val, const std::uint64_t* packed_state);
    bool materialize_context(int v, std::int32_t u_node);
    void relax_target(std::int32_t target_node,
                      std::int32_t source_node,
                      std::int32_t enc_trans_idx,
                      std::int64_t new_cost,
                      int target_var,
                      int target_start_val,
                      int target_val);
};

} // namespace autoplan
