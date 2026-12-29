#pragma once

#include "fdr.hpp"
#include "resource_guard.hpp"
#include "task.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace autoplan {

class DeadEndNogoodDB;

// Sound Acyclic-DTG One-Shot Resource Counting & Forced-Parity Arc-Consistency Dead-End Detector.
// Automatically detects acyclic-DTG FDR variables (supporting both positive and multi-valued
// negative goals) whose transitions consume irreversible one-shot boolean variables, and runs
// a zero-allocation fixpoint arc-consistency + forced-parity propagation per concrete state.
class AcyclicOneShotDeadEndDetector {
public:
    AcyclicOneShotDeadEndDetector(const Task& task,
                                  const FDREncoder& fdr,
                                  ResourceGuard& guard,
                                  bool enable_v24 = true,
                                  bool enable_v25 = true,
                                  bool enable_v26 = true,
                                  DeadEndNogoodDB* nogoods = nullptr,
                                  bool enable_v27 = true,
                                  bool enable_v29 = true);

    bool is_active() const noexcept { return active_; }
    bool is_unproductive() const noexcept {
        return eval_calls_ >= 4096ULL && pruned_count_ == 0ULL && filter_pruned_count_ == 0ULL;
    }
    std::size_t pruned_count() const noexcept { return pruned_count_; }
    void note_pruned() const noexcept { ++pruned_count_; }
    int num_tracked_vars() const noexcept { return num_tracked_vars_; }
    int num_oneshots() const noexcept { return num_oneshots_; }
    bool trail_active() const noexcept { return trail_active_; }
    bool trail_parity_ok() const noexcept { return trail_parity_ok_; }

    bool touches_changed(const std::vector<int>& changed_vars) const noexcept {
        if (!active_ || is_unproductive()) return false;
        for (int v : changed_vars) {
            if (v >= 0 && static_cast<std::size_t>(v) < var_relevant_.size() &&
                var_relevant_[static_cast<std::size_t>(v)] != 0U) {
                return true;
            }
        }
        return false;
    }

    // Zero-allocation sound fixpoint dead-end check on concrete packed state.
    // Returns true ONLY when state s is provably unsolvable.
    bool is_dead_end(const std::uint64_t* packed, bool full_up = true) const noexcept;

    // Runs full bidirectional unit propagation and budgeted 1-step failed-literal probing on
    // `packed`. Returns true if `packed` is provably a dead end. Otherwise, if `candidate_ops`
    // is non-null, removes any operator consuming a proven-dead one-shot (100% sound), and
    // populates `out_forced_ops` (if non-null) with remaining candidate operators that consume
    // a proven-forced one-shot.
    bool propagate_and_filter(const std::uint64_t* packed,
                              std::vector<int>* candidate_ops,
                              std::vector<int>* out_forced_ops) const noexcept;

private:
    bool evaluate_state(const std::uint64_t* packed,
                        bool full_up,
                        int* out_stamp) const noexcept;
    static constexpr int kMaxAcyclicDomain = 16;
    static constexpr int kMaxCounterDomain = 256;
    static constexpr int kMaxHallDemand = 128;
    static constexpr std::uint8_t kInfStep = 255;
    static constexpr std::uint16_t kInfCapDist = 65535;

    struct TrackedVar {
        int var = -1;
        int ds = 0;
        std::uint16_t goal_mask = 0;
        bool single_os_per_op = false; // every live op modifying var consumes <= 1 one-shot in var_inc_os_
        std::array<std::uint16_t, kMaxAcyclicDomain> can_reach{};
        std::array<std::uint8_t, kMaxAcyclicDomain> dist_to_goal{};
        std::array<std::uint8_t, kMaxAcyclicDomain> max_goal_dist{};
        std::array<std::uint8_t, kMaxAcyclicDomain> min_other_goal_dist{};
        // CSR range into var_inc_os_ (only one-shots whose every live op modifies this var)
        int inc_off = 0;
        int inc_end = 0;
        // CSR range into var_touch_os_ / var_touch_pre_mask_ (all one-shots with >=1 live op modifying var)
        int touch_off = 0;
        int touch_end = 0;
        // CSR range into tv_req_by_os_ / tv_req_by_mask_ (one-shots whose every live op requires var in mask)
        int req_by_off = 0;
        int req_by_end = 0;
    };

    struct OneShotVar {
        int var = -1;
        std::uint8_t val0 = 0;     // available (unconsumed) value
        std::uint8_t used_val = 1; // exact consumed target value (1-val0 for binary; branch val for star)
        // CSR range into os_req_tv_ / os_req_mask_ (tracked vars required by all live ops)
        int req_off = 0;
        int req_end = 0;
        // CSR range into os_req_os_var_ / os_req_os_val0_ (other one-shots required unconsumed)
        int req_os_off = 0;
        int req_os_end = 0;
        // CSR range into os_touch_tv_ / os_touch_pre_mask_ (tracked vars modified by >=1 live op)
        int touch_off = 0;
        int touch_end = 0;
        // CSR range into os_inc_tv_ (tracked vars modified by EVERY live op of this one-shot)
        int inc_tv_off = 0;
        int inc_tv_end = 0;
        // CSR range into os_req_cons_os_ (tracked one-shots required ALREADY consumed before this one-shot)
        int req_cons_off = 0;
        int req_cons_end = 0;
        // CSR range into os_dep_cons_os_ (tracked one-shots requiring THIS one-shot to be consumed first)
        int dep_cons_off = 0;
        int dep_cons_end = 0;
        // CSR range into os_star_sib_ (mutually exclusive sibling one-shots on same star FDR var)
        int star_sib_off = 0;
        int star_sib_end = 0;
    };

    // Sound Monotone-Blocker Capacity Counting (v0.24):
    // Proves sum_{c in counters} paid_demand(c, s) <= count_{b in supply}(s[b]==val0 && all blockers unblocked).
    struct MonotoneFact {
        int var = -1;
        int val0 = 0; // monotone value that no op can re-enter
    };

    struct SupplyUnit {
        int var = -1;
        int val0 = 0;
        int blk_off = 0;
        int blk_end = 0; // CSR range into CapacityGroup::blockers
    };

    struct CounterItem {
        int var = -1;
        int trigger_var = -1;      // == var if direct goal, else 1-hop positive goal var
        int trigger_goal_val = -1; // satisfied value of trigger_var (unused when trigger_var == var)
        int lock_var = -1;         // >= 0 iff O_free is mode-locked by lock_var == lock_val
        int lock_val = -1;
        std::vector<std::uint16_t> dist_to_target; // size ds(var), kInfCapDist if unreachable
    };

    struct CapacityGroup {
        std::vector<CounterItem> counters;
        std::vector<SupplyUnit> supply;
        std::vector<MonotoneFact> blockers;
    };

    const FDREncoder& fdr_;
    bool enable_v24_ = true;
    bool enable_v25_ = true;
    bool enable_v26_ = true;
    bool enable_v27_ = true;
    DeadEndNogoodDB* nogoods_ = nullptr;
    bool active_ = false;
    bool trail_active_ = false;
    bool trail_parity_ok_ = false;
    int trail_gate_var_ = -1;
    std::uint8_t trail_gate_val0_ = 0;
    int num_tracked_vars_ = 0;
    int num_oneshots_ = 0;
    int num_trail_nodes_ = 0;
    int num_ops_ = 0;

    std::vector<TrackedVar> tracked_vars_;
    std::vector<OneShotVar> oneshots_;
    std::vector<int> var_inc_os_;
    std::vector<int> var_touch_os_;
    std::vector<std::uint16_t> var_touch_pre_mask_;
    std::vector<int> tv_req_by_os_;
    std::vector<std::uint16_t> tv_req_by_mask_;
    std::vector<int> os_req_tv_;
    std::vector<std::uint16_t> os_req_mask_;
    std::vector<int> os_req_os_var_;
    std::vector<std::uint8_t> os_req_os_val0_;
    std::vector<int> os_touch_tv_;
    std::vector<std::uint16_t> os_touch_pre_mask_;
    std::vector<int> os_inc_tv_;
    std::vector<int> os_req_cons_os_;
    std::vector<int> os_dep_cons_os_;
    std::vector<int> os_star_sib_;
    std::vector<CapacityGroup> capacity_groups_;
    std::vector<std::uint8_t> var_relevant_;

    // v0.25 Operator -> Consumed Tracked One-Shots CSR & goal-dead mask
    std::vector<std::uint8_t> op_is_goal_dead_;
    std::vector<int> op_to_consumed_os_off_;
    std::vector<int> op_to_consumed_os_dat_;

    // v0.27 Sound Bipartite / Hall Matching tables (unit-demand exclusive tracked vars & collapsed RHS supply)
    int num_hall_rhs_ = 0;
    std::vector<int> hall_tvs_;
    std::vector<int> os_rhs_id_;

    // v0.25 Trail / Frontier Component Reachability & Odd-Active Parity tables
    std::vector<int> tv_to_trail_;
    std::vector<int> trail_node_tv_;
    std::vector<std::uint16_t> trail_active_mask_;
    std::vector<std::uint8_t> os_is_trail_edge_;
    std::vector<int> trail_tn_to_os_off_;
    std::vector<int> trail_tn_to_os_dat_;
    std::vector<int> trail_os_act_off_;
    std::vector<int> trail_os_act_dat_;
    std::vector<int> trail_cc_off_;
    std::vector<int> trail_cc_os_;
    std::vector<int> trail_cc_nbr_;

    // Reusable zero-allocation scratch buffers
    mutable std::size_t eval_calls_ = 0;
    mutable std::size_t pruned_count_ = 0;
    mutable std::size_t filter_pruned_count_ = 0;
    mutable std::size_t up_eval_calls_ = 0;
    mutable std::size_t up_only_pruned_ = 0;
    mutable std::size_t probe_eval_calls_ = 0;
    mutable std::size_t probe_pruned_ = 0;
    mutable std::size_t hall_calls_ = 0;
    mutable std::size_t hall_pruned_ = 0;
    mutable int eval_stamp_ = 0;
    mutable int trail_stamp_ = 0;
    mutable int hall_match_stamp_ = 0;
    mutable int hall_vis_stamp_ = 0;
    mutable std::vector<std::uint8_t> cur_val_;
    mutable std::vector<int> oneshot_dead_;
    mutable std::vector<int> oneshot_forced_;
    mutable std::vector<int> oneshot_avail_;
    mutable std::vector<int> var_alive_cnt_;
    mutable std::vector<int> var_forced_cnt_;
    mutable std::vector<int> var_zero_frozen_;
    mutable std::vector<int> queue_;
    mutable std::vector<int> in_queue_;
    mutable std::vector<int> forced_q_;
    mutable std::vector<int> in_forced_q_;
    mutable std::vector<int> kill_os_q_;
    mutable std::vector<int> force_os_q_;
    mutable std::vector<int> trail_tn_vis_;
    mutable std::vector<int> trail_os_reach_;
    mutable std::vector<int> trail_bfs_q_;
    mutable std::vector<int> trail_act_list_;
    mutable std::vector<std::uint8_t> trail_is_act_now_;
    mutable std::vector<int> trail_cc_vis_;
    mutable std::vector<int> probe_zf_undo_;
    mutable std::vector<int> probe_alive_dec_;
    mutable std::vector<int> probe_forced_inc_;

    // v0.26 zero-alloc local UP provenance buffers (allocated only when enable_v26_ && nogoods_)
    mutable std::vector<std::uint8_t> kill_reason_kind_;
    mutable std::vector<int> kill_reason_id_;
    mutable std::vector<int> kill_order_;
    mutable std::vector<std::uint8_t> force_reason_kind_;
    mutable std::vector<int> force_reason_id_;
    mutable std::vector<int> force_order_;
    mutable std::vector<int> tv_zf_order_;
    mutable std::vector<int> tv_forced_order_;
    mutable std::vector<int> tv_maxf_order_;

    // v0.27 zero-alloc Kuhn bipartite matching scratch buffers
    mutable std::vector<int> hall_match_rhs_;
    mutable std::vector<int> hall_match_rhs_stamp_;
    mutable std::vector<int> hall_vis_rhs_;
};

} // namespace autoplan
