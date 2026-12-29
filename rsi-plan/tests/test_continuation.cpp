#include "continuation.hpp"
#include "restart.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace autoplan;

namespace {

void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "Continuation test failed: " << message << '\n';
        std::exit(1);
    }
}

// All times are samples from a simulated ResourceGuard clock. Neither
// machine speed nor time spent grounding affects any decision here.
bool grant(InitialRecord root, InitialRecord first, InitialRecord second) {
    InitialContinuation policy(7, 17, 67, root);
    policy.observe(first);
    check(!policy.poll(12, false), "first window granted time prematurely");
    policy.observe(second);
    return policy.poll(17, false);
}

void test_evidence() {
    constexpr double inf = std::numeric_limits<double>::infinity();
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();
    check(grant({3, -1, inf}, {2, -1, inf}, {1, -1, inf}), "missing landmarks blocked goal progress");
    check(grant({1, 5, 6}, {1, 4, 7}, {1, 3, 8}), "landmark progress was ignored");
    check(grant({1, -1, 4}, {1, -1, 3.5}, {1, -1, 3.25}), "fractional FF progress was ignored");
    check(!grant({3, 5, 9}, {2, 4, 9}, {2, 4, 8}), "unrelated improvements were combined");
    check(!grant({3, 5, 9}, {3, 5, 9}, {1, 2, 3}), "a single late improvement was sufficient");
    check(!grant({3, 5, 9}, {1, 2, 3}, {1, 2, 3}), "a flat second window was rewarded");
    check(!grant({3, 5, 9}, {2, 4, 8}, {-1, -1, -1}), "missing values counted as improvement");
    check(!grant({1, -1, inf}, {1, -1, 5}, {1, -1, 4}), "infinite root created a false record");
    check(!grant({1, -1, 5}, {1, -1, nan}, {1, -1, 3}), "NaN created a false record");

    InitialContinuation minima(0, 10, 60, {4, 8, 15});
    minima.observe({1, 3, 5});
    minima.observe({4, 8, 15});
    check(!minima.poll(5, false), "first sample granted time");
    minima.observe({2, 4, 7});
    check(!minima.poll(10, false), "recovery below a former peak counted as a new best");
}

void test_renew_and_resume() {
    InitialContinuation schedule(0, 10, 60, {4, 7, 8});
    RestartPolicy restart(SearchPhase::Default, 0, 60, true, 0, 10);
    schedule.observe({4, 7, 7});
    check(!schedule.poll(5, false), "first window granted time");
    schedule.observe({3, 7, 6});
    restart.progress(9);
    check(restart.should_restart(10, false), "missing initial checkpoint");
    check(schedule.poll(10.25, false) && schedule.until() == 15,
          "poll delay changed the absolute end of the FF grant");
    check(schedule.poll(14, false) && schedule.until() == 15, "in-flight grant changed");
    schedule.observe({2, 7, 6});
    check(schedule.poll(15, false) && schedule.until() == 20, "new goal streak failed to renew");
    check(!schedule.poll(20, false) && !schedule.active(), "flat window failed to stop");
    check(restart.should_restart(20, false), "no handoff to the probe schedule");
    restart.finish_probes();
    schedule.observe({1, 5, 4});
    check(!schedule.poll(25, false) && !restart.should_restart(25, false),
          "resumed frontier triggered a second probe cycle");
}

void test_budget_and_pressure() {
    InitialContinuation schedule(0, 10, 60, {100, -1, 1});
    const double stop = 60 - schedule.reserve();
    check(std::abs(schedule.reserve() - 50.0 / 3) < 1e-9, "incorrect probe reserve");
    schedule.observe({99, -1, 1});
    check(!schedule.poll(5, false), "premature grant");
    for (int t = 10; t < stop; t += 5) {
        schedule.observe({100 - t, -1, 1});
        check(schedule.poll(t, false), "strict goal progress failed to renew");
        check(schedule.until() > t && schedule.until() <= t + 5 && schedule.until() <= stop,
              "grant consumed time reserved for other engines");
    }
    check(!schedule.poll(stop, false), "reserve boundary was exceeded");

    for (double pressure_at : {10.0, 12.0}) {
        InitialContinuation pressure(0, 10, 60, {4, 5, 6});
        pressure.observe({3, 4, 5});
        pressure.poll(5, false);
        pressure.observe({2, 3, 4});
        if (pressure_at > 10) check(pressure.poll(10, false), "missing grant before pressure");
        check(!pressure.poll(pressure_at, true) && !pressure.active(), "ignored memory pressure");
        pressure.observe({1, 2, 3});
        check(!pressure.poll(15, false), "reactivated after pressure");
    }

    InitialContinuation skipped(0, 10, 60, {4, 5, 6});
    skipped.observe({3, 4, 5});
    skipped.poll(5, false);
    skipped.observe({2, 3, 4});
    check(!skipped.poll(16, false), "missed an entire window and still granted time");
    InitialContinuation short_budget(0, 3.5, 5.5, {4, 5, 6});
    check(!short_budget.active(), "probe reserve was shorter than restart patience");
    for (double deadline : {9.0, 10.0, std::numeric_limits<double>::infinity()}) {
        InitialContinuation disabled(0, 10, deadline, {4, 5, 6});
        check(!disabled.active(), "invalid deadline enabled the policy");
    }
}

} // namespace

int main() {
    test_evidence();
    test_renew_and_resume();
    test_budget_and_pressure();
    std::cout << "[PASS] Initial continuation, budget bounds and resumption\n";
}
