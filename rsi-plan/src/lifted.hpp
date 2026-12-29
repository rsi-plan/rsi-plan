#pragma once

#include "pddl_ast.hpp"
#include "resource_guard.hpp"
#include "search.hpp"

namespace autoplan {

struct LiftedOptions {
    bool run_agenda = true;
    bool run_gbfs = true;
    bool type_based = true;
    bool lookahead = true;
    bool trace = false;
    bool lifted_bfws = true;
    bool v21_fixes = true;
    bool v22_fixes = true;
    bool v23_fixes = true;
    bool v23_goal_order = true;
    bool v24_lifted = true;
    bool v25_lifted = true;
    bool v26_lifted = true;
    bool v27_lifted = true;
    bool v28_lifted = true;
    bool v29_lifted = true;
    bool v30_lifted = true;
    bool allow_grounding_retry = false;
    bool skip_initial_phases = false;
    bool* out_retry_grounding = nullptr;
};

// Returns true iff the task is in the lifted STRIPS/ADL fragment:
// typing, constants, equality/inequality, negative preconditions, action costs,
// small disjunctive preconditions (DNF), universal preconditions (forall/imply),
// universal/conditional effects (forall/when), and conjunctive goal literals
// (no derived predicates/axioms, no existential quantifiers).
bool is_lifted_eligible(const DomainAST& domain, const ProblemAST& problem);

// Returns true iff the task is in the pure STRIPS subset (no conditional effects,
// universal preconditions, or disjunctive preconditions), where proactive early
// grounding caps (e.g., 1M ops / 8s) should yield quickly to lifted search.
bool is_lifted_strips_eligible(const DomainAST& domain, const ProblemAST& problem);

// Runs the lifted planner (LiftedAgenda followed by LiftedGBFS/BFWS) directly
// on the PDDL AST without grounding the full operator space.
// Guarantees that any returned plan has been replayed and verified against
// the exact lifted task semantics.
SearchResult run_lifted(const DomainAST& domain,
                        const ProblemAST& problem,
                        ResourceGuard& guard,
                        LiftedOptions options = {});

// Runs only the bounded LiftedAgenda phase (useful as a fast pass on huge
// grounded tasks where grounded agenda failed or was skipped).
bool try_lifted_agenda(const DomainAST& domain,
                       const ProblemAST& problem,
                       ResourceGuard& guard,
                       double time_budget_sec,
                       SearchResult& result,
                       bool trace = false,
                       bool v21_fixes = true,
                       bool v22_fixes = true,
                       double stall_sec = 0.0,
                       bool v23_fixes = true,
                       bool v23_goal_order = true,
                       bool v24_lifted = true,
                       bool v25_lifted = true,
                       bool v26_lifted = true,
                       bool v27_lifted = true,
                       double hard_budget_sec = 0.0,
                       bool v28_lifted = true,
                       bool v29_lifted = true,
                       bool fast_post_ground = false,
                       bool v30_lifted = true);

// Fast purely syntactic check: returns true iff the lifted AST exhibits a carrier-transport
// + source-counter chain structure (load/unload + move decrementing a location counter).
bool has_lifted_carrier_counter_structure(const DomainAST& domain,
                                          const ProblemAST& problem);

} // namespace autoplan
