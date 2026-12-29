#pragma once

#include "resource_guard.hpp"
#include "task.hpp"

#include <cstdint>
#include <functional>
#include <limits>
#include <queue>
#include <vector>

namespace autoplan {

class Heuristic {
public:
    static constexpr double DEAD_END = std::numeric_limits<double>::infinity();

    explicit Heuristic(const Task& task,
                       bool force_layers = false,
                       bool use_v18_axioms = true,
                       bool exact_ce_pref = true,
                       bool scale_h_add = true,
                       bool use_v23_rpg_dom = true,
                       bool use_v23_scale_hadd = false,
                       bool use_v24_rpg = true,
                       ResourceGuard* guard = nullptr,
                       bool use_v27_rpg = true);

    double evaluate(const WorkingState& ws,
                    ResourceGuard& guard,
                    std::vector<int>& out_pref_ops,
                    std::vector<int>* out_rp_ops = nullptr);

    bool uses_h_add() const noexcept { return use_h_add_; }
    std::size_t bucket_count() const noexcept { return buckets_.size(); }
    std::size_t fact_cost_size() const noexcept { return fact_cost_.size(); }

private:
    static constexpr int kNumBuckets = 4096;
    static constexpr std::size_t kBucketMaskWords = kNumBuckets / 64;
    static constexpr std::int64_t kInfCost = std::numeric_limits<std::int64_t>::max() / 4;
    static constexpr std::int32_t kInfCost32 = 1000000000;
    static constexpr std::int32_t kMaxFiniteCost32 = kInfCost32 - 1;

    struct HeapEntry {
        std::int32_t dist = 0;
        int prop = -1;

        bool operator>(const HeapEntry& other) const noexcept {
            return dist > other.dist;
        }
    };

    // Compact 8-byte per-operator state for cache-friendly h_add Dijkstra propagation.
    struct HAddOpState {
        std::int32_t unsat = 0;
        std::int32_t cost = 0;
    };

    const Task& task_;
    bool use_goal_count_fallback_ = false;
    bool use_h_add_ = false;
    bool hadd_dirty_reset_ = false;
    bool use_v27_rpg_ = true;
    bool hadd_stamped_ = false;
    bool exact_ce_pref_ = true;
    bool has_nr_scarcity_ = false;
    bool has_incomplete_neg_derived_ = false;
    int num_neg_props_ = 0;
    int num_props_ = 0;

    std::vector<int> fact_to_neg_slot_;  // size num_facts_, -1 if unused
    std::vector<int> tracked_neg_facts_; // fact IDs (base or derived) with slot >= 0, indexed by slot
    std::vector<std::uint8_t> neg_slot_incomplete_; // 1 if slot is a derived fact with incomplete negation rules
    std::vector<int> goal_props_;        // goal_pos + tracked goal_neg prop IDs
    std::vector<char> is_goal_prop_;     // size num_props_
    std::vector<char> is_goal_extra_prop_; // size num_props_

    // Flat parallel CSR arrays for relaxed operators (zero per-op heap allocations)
    std::vector<int> rop_parent_op_;
    std::vector<int> rop_ce_idx_;
    std::vector<std::uint8_t> rop_is_axiom_;
    std::vector<int> rop_extra_cond_;
    std::vector<int> rop_extra_cond2_;
    std::vector<int> rop_pre_offsets_;
    std::vector<int> rop_pre_data_;
    std::vector<int> rop_adds_offsets_;
    std::vector<int> rop_adds_data_;

    // Non-replenishable resource guidance
    std::vector<std::uint8_t> is_non_replenishable_;
    std::vector<int> nr_consumer_count_;
    std::vector<int> op_uncond_nr_del_offsets_;
    std::vector<int> op_uncond_nr_del_data_;
    std::vector<int> rop_ce_nr_del_offsets_;
    std::vector<int> rop_ce_nr_del_data_;
    std::vector<std::uint16_t> rop_nr_scarcity_;
    std::vector<int> fact_supporter_count_;

    // Sound RPG-filtered irreversible consumable-resource supply-demand dead-end detector:
    // partitions never-added consumed resources into co-consumption independent pools P_k so
    // operators consuming multiple resources (e.g., useable + loose in Spanner) are never
    // double-counted. For each pool P_k and its strictly dependent goals G_k, if the sum over
    // true, RPG-usable resources r in P_k of their max achievable unsatisfied goals in G_k is
    // strictly less than |G_k \ s|, the state is provably a dead end (100% sound).
    struct NrConsumerOp {
        int op_id = -1;
        int dep_goals_beg = 0;
        int dep_goals_end = 0;
    };
    struct NrPool {
        std::vector<int> dep_goals;              // positive base goals strictly requiring P
        std::vector<int> resources;              // never-added base facts in P
        std::vector<int> res_wmax;               // static upper bound w_max(r)
        std::vector<int> res_cpre_offsets;       // CSR into res_cpre_data (common pos_pre of r's ops)
        std::vector<int> res_cpre_data;
        std::vector<int> res_ops_offsets;        // CSR into res_ops
        std::vector<NrConsumerOp> res_ops;       // consuming ops achieving >= 1 dep_goal
        std::vector<int> op_dep_goals_data;      // flat list of dep goal fact IDs
        bool need_rpg_fixpoint = false;
    };
    bool nr_sd_active_ = false;
    bool nr_sd_need_rpg_fixpoint_ = false;
    std::vector<NrPool> nr_pools_;

    std::vector<int> zero_pre_rops_;
    std::vector<int> zero_pre_complex_rops_;

    // Immutable CSR: initial watch (pre[0]) -> rop IDs (used for layered RPG when !use_h_add_)
    std::vector<int> init_watch_offsets_;
    std::vector<int> init_watch_data_;

    // Flat precondition-counter CSR & 8-byte per-op state (used for h_add Dijkstra when use_h_add_)
    std::vector<int> hadd_p2o_offsets_;
    std::vector<int> hadd_p2o_data_;
    std::vector<HAddOpState> hadd_op_state0_;
    std::vector<HAddOpState> hadd_op_state_;

    // CSR adjacency: prop p -> complex rop IDs that reference p in extra_cond/extra_cond2
    std::vector<int> prop_to_complex_offsets_;
    std::vector<int> prop_to_complex_data_;

    // v25 Add-Group Skipping: group relaxed ops with identical sorted adds; once every fact in
    // a group's adds is settled (group_unreached_[g] == 0), skip firing any rop in group g.
    bool use_add_groups_ = false;
    std::vector<int> rop_add_group_;
    std::vector<int> group_adds_size_;
    std::vector<int> group_unreached_;
    std::vector<int> group_touched_;
    std::vector<int> dirty_groups_;
    std::vector<int> prop_to_add_groups_offsets_;
    std::vector<int> prop_to_add_groups_data_;

    // Reusable scratch buffers
    int eval_id_ = 0;
    int eval_stamp_ = 0;
    std::vector<int> prop_eval_stamp_;
    std::vector<int> op_eval_stamp_;
    std::vector<std::int32_t> fact_cost_;
    std::vector<std::vector<int>> buckets_;
    std::vector<std::uint64_t> bucket_mask_;
    std::priority_queue<HeapEntry, std::vector<HeapEntry>, std::greater<HeapEntry>> overflow_heap_;

    std::vector<int> fact_layer_;
    std::vector<int> fact_tie_layer_;
    std::vector<int> prop_tie_cost_;
    std::vector<int> best_supporter_;
    std::vector<int> settled_;
    std::vector<int> reached_stamp_;

    std::vector<int> dyn_head_;
    std::vector<int> dyn_next_;
    std::vector<int> watch_pos_;
    std::vector<int> rop_moved_;
    std::vector<int> rop_fired_;
    std::vector<int> rop_touched_;
    std::vector<int> prop_touched_;
    std::vector<int> dirty_rops_;
    std::vector<int> dirty_props_;

    std::vector<int> cur_layer_;
    std::vector<int> next_layer_;
    std::vector<int> ready_ops_;

    std::vector<int> fact_marked_;
    std::vector<int> rop_extracted_;
    std::vector<int> op_used_;
    std::vector<int> op_pref_marked_;
    std::vector<int> nr_consumed_stamp_;
    std::vector<int> op_nr_consumed_stamp_;

    std::vector<int> goal_queue_;
    std::vector<int> witness_scratch_;
    std::vector<std::pair<std::int64_t, int>> rp_order_scratch_;

    int cond_atom_prop(int node_idx) const;
    bool eval_relaxed_cond(int node_idx) const;
    std::int64_t eval_relaxed_cond_cost(int node_idx) const;
    void collect_relaxed_witnesses(int node_idx, std::vector<int>& out) const;
    int compute_rop_tie_cost(int ri) const;
    double evaluate_goal_count(const WorkingState& ws) const;
    double evaluate_impl(const WorkingState& ws,
                         ResourceGuard& guard,
                         std::vector<int>& out_pref_ops,
                         bool relax_incomplete_neg_derived,
                         std::vector<int>* out_rp_ops = nullptr);
};

} // namespace autoplan
