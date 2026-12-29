#pragma once

#include "fdr.hpp"
#include "resource_guard.hpp"
#include "task.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace autoplan {

// Sound Inductively-Verified Cyclic-Blocker Freeze & Hall Bipartite Matching Dead-End Detector.
// Automatically detects movable-token FDR variables whose transitions require shared binary
// occupancy/blocker flags (inductively verified across all operators, never assuming mutexes),
// and runs:
//   1. Fast least-fixpoint first-movability freeze detection (zero-alloc, ~100-200ns):
//      proves when a non-goal token can never execute a first move in any concrete plan.
//   2. Sound bipartite token-to-goal Hall matching (pop time):
//      proves when k tokens cannot be matched to k disjoint required goal slots through
//      non-frozen reachability.
class FreezeDeadEndDetector {
public:
    FreezeDeadEndDetector(const Task& task,
                          const FDREncoder& fdr,
                          ResourceGuard& guard,
                          bool enable_v25 = true,
                          bool enable_v26 = true);

    bool is_active() const noexcept { return active_; }
    bool is_unproductive() const noexcept {
        return (eval_calls_ >= 8192ULL && pruned_count_ == 0ULL) ||
               (eval_calls_ >= 16384ULL && pruned_count_ * 500ULL < eval_calls_);
    }
    std::size_t pruned_count() const noexcept { return pruned_count_; }
    void note_pruned() const noexcept { ++pruned_count_; }
    int num_tokens() const noexcept { return num_goal_tokens_; }
    int num_total_tokens() const noexcept { return static_cast<int>(tokens_.size()); }
    int num_cells() const noexcept { return num_cells_; }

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

    bool op_relevant(int op_id) const noexcept {
        return op_id >= 0 && static_cast<std::size_t>(op_id) < op_relevant_.size() &&
               op_relevant_[static_cast<std::size_t>(op_id)] != 0U;
    }

    // Returns true ONLY when packed state s is provably unsolvable.
    // full_matching=false runs freeze fixpoint only (fast enough for child generation).
    // full_matching=true also runs bipartite token-to-goal matching (pop time).
    bool is_dead_end(const std::uint64_t* packed, bool full_matching = true) const noexcept;

private:
    struct Transition {
        int next_cell = -1; // actual destination cell val_to_cell[post_v], or -1 if leaving cells
        int req_cell1 = -1; // verified token-free precondition cell (typically next_cell), or -1
        int req_cell2 = -1; // optional second verified precondition cell (empty if mover_tok<0, else mover-at-cell), or -1
        int mover_tok = -1; // -1: req_cell2 must be empty of all tokens; >=0: req_cell2 requires mover_tok
    };

    struct TokenVar {
        int var = -1;
        int ds = 0;
        int goal_var = -1;   // either var itself (positive goal on pos) or auxiliary binary goal flag
        int goal_val = -1;   // satisfied value of goal_var
        bool goal_on_pos = true;
        bool is_goal_token = true;
        // Maps FDR value in [0, ds) -> cell index in [0, num_cells_) or -1
        std::vector<int> val_to_cell;
        // CSR of verified transitions out of each cell: trans_off[c]..trans_off[c+1]
        std::vector<int> trans_off;
        std::vector<Transition> trans_dat;
        // Goal cell mask (1 if cell is a valid goal cell for this token)
        std::vector<std::uint8_t> is_goal_cell;
    };

    const FDREncoder& fdr_;
    bool active_ = false;
    bool has_bipartite_goals_ = false;
    int num_cells_ = 0;
    int num_goal_tokens_ = 0;
    std::vector<TokenVar> tokens_;
    std::vector<int> goal_cells_;      // distinct shared goal cells for Hall matching
    std::vector<int> cell_to_gslot_;   // cell -> index in [0, goal_cells_.size()) or -1
    std::vector<std::uint8_t> var_relevant_;
    std::vector<std::uint8_t> op_relevant_;
    // Precomputed static non-frozen goal-slot reachability bitmask [tok_idx * num_cells_ + cell]
    std::vector<std::uint64_t> static_reach_bitmask_;

    // Reusable zero-allocation scratch buffers
    mutable std::size_t eval_calls_ = 0;
    mutable std::size_t pruned_count_ = 0;
    mutable std::vector<int> tok_cell_;
    mutable std::vector<std::uint8_t> tok_at_goal_;
    mutable std::vector<std::uint8_t> tok_can_move_;
    mutable std::vector<std::uint8_t> cell_free_;
    mutable std::vector<std::uint8_t> cell_frozen_;
    mutable std::vector<int> cell_frozen_tok_;
    mutable std::vector<int> bfs_q_;
    mutable std::vector<int> vis_stamp_;
    mutable int cur_stamp_ = 0;
    // Bitmask bipartite matching scratch (tokens -> goal_cells_, <= 64 slots)
    bool dfs_augment_mask(int tok_idx, std::uint64_t& visited_slots) const noexcept;
    mutable std::vector<int> match_slot_;
    mutable std::vector<std::uint64_t> tok_reach_mask_;
};

} // namespace autoplan
