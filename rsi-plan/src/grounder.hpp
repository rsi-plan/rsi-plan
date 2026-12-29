#pragma once

#include "pddl_ast.hpp"
#include "resource_guard.hpp"
#include "task.hpp"

#include <string>
#include <vector>

namespace autoplan {

struct SplitActionEntry {
    std::string orig_name;
    int orig_arity = 0;
    std::string split1_name;
    std::string split2_name;
    std::string split3_name;           // empty for 2-step split (no crossing neq)
    int split3_orig_param = -1;        // original param index in split3, or -1
    std::vector<int> split1_param_map; // split1 arg pos -> original param index
    std::vector<int> split2_param_map; // split2 arg pos -> original param index
};

struct SplitActionPlanMap {
    std::vector<SplitActionEntry> entries;
    bool active() const noexcept { return !entries.empty(); }
};

bool desugar_split_plan(const SplitActionPlanMap& map,
                        std::vector<std::string>& plan);

Task ground_task(const DomainAST& domain,
                 const ProblemAST& problem,
                 ResourceGuard& guard,
                 bool v21_fixes = true,
                 bool v22_bwd_prune = false,
                 bool v23_bwd_gate = true,
                 bool v24_axioms = true,
                 bool v24_ground_opt = true,
                 bool v25_ground_opt = true,
                 SplitActionPlanMap* out_split_map = nullptr,
                 bool v26_ground_split = true,
                 bool v28_split_ground = true,
                 bool v29_ground = true,
                 bool v30_ground = true);

} // namespace autoplan
