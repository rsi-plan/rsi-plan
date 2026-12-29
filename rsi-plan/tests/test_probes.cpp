#include "restart.hpp"

#include <cstdlib>
#include <iostream>

using namespace autoplan;

void check(bool value) {
    if (!value) std::abort();
}

int main() {
    // Both trials share one absolute return time. Even a recently improving
    // last phase must hand control back, and memory pressure ends it early.
    for (auto phase : {SearchPhase::FactNovelty, SearchPhase::Layered}) {
        RestartPolicy probe(phase, 10, 60, true, 35);
        check(probe.enabled());
        check(!probe.should_restart(14, false));
        check(probe.should_restart(15, false));
        probe.progress(14);
        check(!probe.should_restart(15, false));
        check(probe.should_restart(15, true));
        probe.progress(34);
        check(!probe.should_restart(34.9, false));
        check(probe.should_restart(35, false));
    }

    const Progress paused{3, 8};
    check(Progress{2, 8}.leads(paused));
    check(Progress{3, 7}.leads(paused));
    check(!Progress{3, 8}.leads(paused));
    check(!Progress{2, 9}.leads(paused));
    check(!Progress{4, 7}.leads(paused));
    check(Progress{1, 0}.leads({2, 0})); // no landmark graph

    RestartPolicy leader(SearchPhase::FactNovelty, 10, 60, true, 35);
    check(!leader.extend(15, true, {2, 6}, paused));
    check(!leader.extend(15, false, {2, 9}, paused));
    check(leader.extend(15, false, {2, 6}, paused));
    check(leader.should_restart(16, true));
    check(!leader.should_restart(36, false));
    leader.progress(37);
    check(leader.should_restart(37.5, false));
    check(!leader.extend(37.5, false, {1, 3}, paused));
    RestartPolicy late(SearchPhase::Diversified, 55, 60, true, 59);
    check(!late.extend(59, false, {1, 3}, paused));

    RestartPolicy primary(SearchPhase::Default, 0, 60, true);
    check(primary.should_restart(6, false));
    check(!primary.extend(6, false, {1, 3}, paused));
    primary.finish_probes();
    check(!primary.enabled());
    check(!primary.should_restart(40, true));
    std::cout << "[PASS] bounded probes and single resumption\n";
}
