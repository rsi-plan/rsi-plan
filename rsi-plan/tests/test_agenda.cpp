#include "search.hpp"

#include <cstdlib>
#include <iostream>

using namespace autoplan;

void check(bool value) {
    if (!value) std::abort();
}

int main() {
    ResourceGuard guard(10);
    Task t;
    t.num_facts = t.num_base_facts = 14;
    t.initial_state = State(t.num_facts);
    for (int i = 0; i < t.num_facts; ++i) t.fact_names.push_back("(f" + std::to_string(i) + ")");
    // Each delivery consumes a token. The next goal must replenish it.
    GroundOperator token;
    token.add_effects = {12};
    token.cost = 0;
    t.operators.push_back(token);
    for (int i = 0; i < 12; ++i) {
        t.goal_pos.push_back(i);
        GroundOperator deliver;
        deliver.pos_pre = {12};
        deliver.del_effects = {12};
        deliver.add_effects = {i};
        deliver.cost = 2;
        t.operators.push_back(deliver);
    }
    SearchResult result;
    check(try_agenda(t, guard, result));
    check(result.status == SearchStatus::Solved && result.plan.size() == 24 && result.plan_cost == 24);
    check(!t.initial_state.test(12) && !t.initial_state.test(0));

    // The relaxation ignores this blocker. A failure after a nonempty prefix
    // must publish nothing and leave the original state intact for GBFS.
    t.initial_state.set(13);
    t.operators.back().neg_pre = {13};
    SearchResult failed;
    check(!try_agenda(t, guard, failed));
    check(failed.plan.empty() && failed.plan_cost == 0 && !t.initial_state.test(0));
    GroundOperator unblock;
    unblock.del_effects = {13};
    t.operators.push_back(unblock);
    auto fallback = run_gbfs(t, guard);
    check(fallback.status == SearchStatus::Solved && fallback.plan_cost == 25);

    t.operators.back().cond_effects.emplace_back();
    check(!try_agenda(t, guard, failed));
    std::cout << "Agenda tests passed\n";
}
