#pragma once

#include "fdr.hpp"
#include "resource_guard.hpp"
#include "task.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace autoplan {

// Sound Commutative One-Shot Action-Group Partial-Order Reduction (Strong Ample-Set POR).
//
// Automatically detects exclusive one-shot FDR decision groups G_k on variables v_k with
// initial/available value val0_k satisfying exact commutativity & harmlessness invariants:
//  (C1) Every o in G_k requires (v_k == val0_k), has no neg_pre, no CEs, no extra_cond,
//       and any other positive precondition of o is a never-deleted fact.
//  (C2) Every o in G_k transitions v_k from val0_k to some used_val != val0_k; no op ever
//       transitions into val0_k; no op outside G_k reads or writes v_k; (v_k, val0_k) is
//       not a positive goal and no (v_k, used_val) is a negative goal.
//  (C3) Every o in G_k deletes ONLY fact(v_k, val0_k) and every added fact never appears
//       in any operator neg_pre, CE condition, or negative goal.
//  (C4) No operator outside G_k deletes any fact added by any o in G_k.
//
// Soundness Theorem:
//   For any state s where v_k == val0_k and all o in G_k are applicable, replacing the full
//   applicable operator set with G_k preserves exact satisficing solvability and unsolvability
//   (any valid plan either moves its G_k action to the front or can prepend any o in G_k).
//   Furthermore, for positive goals whose achievers lie solely within verified groups,
//   zero remaining enabled achievers is a 100% sound dead end, and a unique remaining enabled
//   achiever o* forms a 100% sound singleton ample set {o*}.
class CommutativeOneShotPOR {
public:
    CommutativeOneShotPOR(const Task& task,
                          const FDREncoder& fdr,
                          ResourceGuard& guard,
                          bool enable = true);

    bool is_active() const noexcept { return active_; }
    int num_groups() const noexcept { return static_cast<int>(groups_.size()); }
    int num_group_only_goals() const noexcept { return static_cast<int>(group_goals_.size()); }
    std::size_t pruned_ops_count() const noexcept { return pruned_ops_count_; }
    std::size_t dead_ends_count() const noexcept { return dead_ends_count_; }

    // Filters `candidate_ops` at state `packed` using a 100% sound ample set when an
    // active commutative one-shot group applies.
    // Returns true iff `packed` is provably a dead end (e.g. an unsatisfied group-only
    // goal has zero remaining enabled achievers).
    // If `preferred_ops` is non-null, it may be used as a tie-breaker when choosing among
    // equally constrained MRV groups (never affecting soundness).
    bool filter_applicable(const std::uint64_t* packed,
                           std::vector<int>& candidate_ops,
                           const std::vector<int>* preferred_ops = nullptr) const noexcept;

    // Fast dead-end-only check (for generation/pop pruning without modifying candidate_ops).
    bool is_dead_end(const std::uint64_t* packed) const noexcept;

private:
    struct OneShotGroup {
        int var = -1;
        int val0 = 0;
        int op_off = 0;
        int op_end = 0; // CSR range into group_ops_
        bool all_always_enabled = true; // true iff no op has extra non-v_k pos_pre
    };

    struct GroupGoal {
        int fact_id = -1;
        int fdr_var = -1;
        int fdr_val = -1;
        int ach_off = 0;
        int ach_end = 0; // CSR range into goal_ach_ops_ / goal_ach_grp_
    };

    bool group_fully_applicable(int gi, const std::uint64_t* packed) const noexcept;
    bool op_extra_pres_sat(int go_idx, const std::uint64_t* packed) const noexcept;
    bool fact_true(int fact_id, int var, int val, const std::uint64_t* packed) const noexcept;

    const FDREncoder& fdr_;
    bool active_ = false;
    std::vector<OneShotGroup> groups_;
    std::vector<int> group_ops_;
    // CSR of extra positive preconditions (excluding v_k==val0_k) per entry in group_ops_
    std::vector<int> gop_epre_off_;
    std::vector<int> gop_epre_var_;
    std::vector<int> gop_epre_val_;
    // CSR of group-only goal indices added by each entry in group_ops_
    std::vector<int> gop_goals_off_;
    std::vector<int> gop_goals_dat_;
    // Strict add-dominance bit: within group gi, op go_idx has another op in gi with superset
    // of all add_effects (including non-goal adds) and identical/subset extra preconditions.
    std::vector<std::uint8_t> gop_dominated_;
    // Fast lookup: op_id -> group index (or -1) and group_ops_ index (or -1)
    std::vector<int> op_to_group_;
    std::vector<int> op_to_goidx_;

    std::vector<GroupGoal> group_goals_;
    std::vector<int> goal_ach_ops_;   // op_id
    std::vector<int> goal_ach_gidx_;  // index into groups_
    std::vector<int> goal_ach_goidx_; // index into group_ops_

    mutable std::size_t pruned_ops_count_ = 0;
    mutable std::size_t dead_ends_count_ = 0;
    mutable std::vector<std::uint8_t> scratch_grp_active_;
    mutable std::vector<std::uint8_t> scratch_goal_unsat_;
    mutable std::vector<int> scratch_pref_stamp_;
    mutable int scratch_stamp_ = 0;
    mutable std::vector<int> scratch_cand_stamp_;
    mutable int scratch_cand_id_ = 0;
    mutable std::vector<int> scratch_tmp_ops_;
};

} // namespace autoplan
