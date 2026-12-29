#pragma once

#include "pddl_ast.hpp"
#include "resource_guard.hpp"
#include "task.hpp"

#include <vector>

namespace autoplan {

std::vector<LiftedInvariant> synthesize_lifted_invariants(
    const DomainAST& domain,
    const ProblemAST& problem,
    ResourceGuard& guard,
    double time_budget_sec = 0.15);

} // namespace autoplan
