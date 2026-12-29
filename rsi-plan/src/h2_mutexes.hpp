#pragma once

#include "resource_guard.hpp"
#include "task.hpp"

#include <utility>
#include <vector>

namespace autoplan {

struct H2Result {
    bool proved_unsolvable = false;
    bool computed = false;
    std::vector<bool> reachable_fact;           // post-compaction size (all true if compacted)
    std::vector<bool> reachable_op;             // post-compaction size (all true if compacted)
    std::vector<std::vector<int>> mutex_groups; // post-compaction fact IDs matching mutated Task
    // Sound backward-only h^2 dead-end unit literals (post-compaction IDs in [0, 2*new_N):
    // [0, new_N) = positive fact f, [new_N, 2*new_N) = negative fact not(f - new_N)).
    // Every literal l here is forward-h^2 reachable yet NOT backward-h^2 reachable from goal.
    std::vector<int> dead_end_units;
    // Sound backward-only h^2 dead-end literal pairs (post-compaction IDs in [0, 2*new_N):
    // [0, new_N) = positive fact f, [new_N, 2*new_N) = negative fact not(f - new_N)).
    // Every pair (l1, l2) here is forward-h^2 reachable yet NOT backward-h^2 reachable from goal.
    std::vector<std::pair<int, int>> dead_end_pairs;
    // Non-truncating control-pivoted backward-h^2 oracle (v0.30):
    // ctrl_pivot_facts[ci] is a post-compaction base fact in the verified exact-1 control variable C;
    // ctrl_dead_facts lists control facts proved backward-unreachable;
    // ctrl_forbidden_facts[ci] lists sorted base facts f proved backward-unreachable whenever
    // ctrl_pivot_facts[ci] holds.
    std::vector<int> ctrl_pivot_facts;
    std::vector<int> ctrl_dead_facts;
    std::vector<std::vector<int>> ctrl_forbidden_facts;
};

// Returns true iff `task` qualifies for v0.30 fast root projected non-CE forward h^2
// or root iterative control-pivoted backward h^2 beyond the standard 160k op cap.
bool is_eligible_for_v30_root_h2(const Task& task);

H2Result run_h2_pruning(Task& task,
                        ResourceGuard& guard,
                        double time_budget_sec = 0.35,
                        bool allow_ce_backward = true,
                        bool fast_v19 = true,
                        bool scale_v20 = false,
                        bool use_v21_fast_h2 = true,
                        bool use_v22_hygiene = true,
                        bool use_v24_ce_bailout = true,
                        bool use_v26_h2 = false,
                        bool use_v28_h2 = true,
                        bool use_v29_h2 = true,
                        bool use_v30_h2 = true);

} // namespace autoplan
