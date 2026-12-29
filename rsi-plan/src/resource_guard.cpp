#include "resource_guard.hpp"

#include <algorithm>
#include <fstream>
#include <sys/resource.h>
#include <unistd.h>

namespace autoplan {

namespace {

bool read_statm_bytes(long page_size,
                      std::size_t& vsize_bytes,
                      std::size_t& rss_bytes) {
    std::ifstream ifs("/proc/self/statm");
    std::size_t size_pages = 0;
    std::size_t rss_pages = 0;
    if (ifs >> size_pages >> rss_pages) {
        const std::size_t ps = static_cast<std::size_t>(page_size);
        vsize_bytes = size_pages * ps;
        rss_bytes = rss_pages * ps;
        return true;
    }
    vsize_bytes = 0;
    rss_bytes = 0;
    return false;
}

} // namespace

ResourceGuard::ResourceGuard(double time_limit_sec,
                             std::size_t memory_limit_mb,
                             std::size_t max_ground_facts,
                             std::size_t max_ground_ops,
                             std::size_t max_ground_cond_effects)
    : time_limit_sec_(time_limit_sec),
      memory_limit_mb_(memory_limit_mb),
      memory_soft_limit_bytes_(0),
      max_ground_facts_(max_ground_facts),
      max_ground_ops_(max_ground_ops),
      max_ground_cond_effects_(max_ground_cond_effects),
      start_time_(std::chrono::steady_clock::now()) {
    long ps = sysconf(_SC_PAGESIZE);
    if (ps > 0) {
        page_size_ = ps;
    }
    if (memory_limit_mb_ > 0) {
        std::size_t bytes = memory_limit_mb_ * 1024ULL * 1024ULL;
        // Leave small headroom before hard RLIMIT_AS / OOM killer
        std::size_t headroom = (memory_limit_mb_ > 256) ? (64ULL * 1024ULL * 1024ULL) : (bytes / 10);
        memory_soft_limit_bytes_ = (bytes > headroom) ? (bytes - headroom) : bytes;
    }
}

void ResourceGuard::apply_os_memory_limit() {
    if (memory_limit_mb_ == 0) return;
    rlim_t limit = static_cast<rlim_t>(memory_limit_mb_) * 1024ULL * 1024ULL;
    struct rlimit cur {};
    if (getrlimit(RLIMIT_AS, &cur) == 0) {
        if (cur.rlim_cur == RLIM_INFINITY || cur.rlim_cur > limit) {
            struct rlimit next = cur;
            next.rlim_cur = limit;
            setrlimit(RLIMIT_AS, &next);
        }
    }
}

double ResourceGuard::elapsed_sec() const {
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(now - start_time_).count();
}

std::size_t ResourceGuard::current_rss_bytes() const {
    std::size_t vsize = 0;
    std::size_t rss = 0;
    if (read_statm_bytes(page_size_, vsize, rss)) {
        return rss;
    }
    return 0;
}

std::size_t ResourceGuard::current_vsize_bytes() const {
    std::size_t vsize = 0;
    std::size_t rss = 0;
    if (read_statm_bytes(page_size_, vsize, rss)) {
        return vsize;
    }
    return 0;
}

void ResourceGuard::check_periodic(bool force, bool force_memory) {
    if (!force && !force_memory && (++tick_ & 255ULL) != 0) {
        return;
    }
    const double elapsed = elapsed_sec();
    if (time_limit_sec_ >= 0.0 && elapsed >= time_limit_sec_) {
        throw ResourceLimitException("time limit exceeded");
    }
    if (memory_soft_limit_bytes_ > 0 &&
        (force_memory || last_rss_check_sec_ < 0.0 ||
         (elapsed - last_rss_check_sec_) >= 0.025)) {
        last_rss_check_sec_ = elapsed;
        std::size_t vsize = 0;
        std::size_t rss = 0;
        if (read_statm_bytes(page_size_, vsize, rss)) {
            if (std::max(vsize, rss) >= memory_soft_limit_bytes_) {
                throw ResourceLimitException("memory limit exceeded");
            }
        }
    }
}

void ResourceGuard::check_grounding_limits(std::size_t num_facts,
                                           std::size_t num_ops,
                                           std::size_t num_cond_effects) {
    check_periodic(true);
    if (num_facts > max_ground_facts_) {
        throw ResourceLimitException("grounding fact limit exceeded");
    }
    if (num_ops > max_ground_ops_) {
        throw ResourceLimitException("grounding operator limit exceeded");
    }
    if (num_cond_effects > max_ground_cond_effects_) {
        throw ResourceLimitException("grounding cond-effect limit exceeded");
    }
}

} // namespace autoplan
