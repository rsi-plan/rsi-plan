#pragma once

#include <cstddef>

namespace autoplan {

// ASan reserves a virtual shadow mapping before main. A fixed address-space
// cap would stop functional tests before search begins. Only those fixtures
// opt out under ASan. Tests of memory pressure always use their raw limits.
constexpr std::size_t fixture_memory_mb(std::size_t budget) {
#if defined(__SANITIZE_ADDRESS__)
    return 0;
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
    return 0;
#endif
#endif
    return budget;
}

// ASan + UBSan + stack-use-after-return instrumentation adds ~10-20x wall-clock
// overhead on large synthetic grounding fixtures (~700k ops). Scale only under ASan.
constexpr double fixture_time_sec(double budget) {
#if defined(__SANITIZE_ADDRESS__)
    return budget * 8.0;
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
    return budget * 8.0;
#endif
#endif
    return budget;
}

} // namespace autoplan
