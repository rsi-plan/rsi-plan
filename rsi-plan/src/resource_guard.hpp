#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace autoplan {

class ResourceLimitException : public std::runtime_error {
public:
    explicit ResourceLimitException(const std::string& msg) : std::runtime_error(msg) {}
};

class UnsupportedFeatureException : public std::runtime_error {
public:
    explicit UnsupportedFeatureException(const std::string& msg) : std::runtime_error(msg) {}
};

class ResourceGuard {
public:
    ResourceGuard(double time_limit_sec = -1.0,
                  std::size_t memory_limit_mb = 0,
                  std::size_t max_ground_facts = 1000000,
                  std::size_t max_ground_ops = 2000000,
                  std::size_t max_ground_cond_effects = 4000000);

    void apply_os_memory_limit();

    double elapsed_sec() const;
    std::size_t current_rss_bytes() const;
    std::size_t current_vsize_bytes() const;

    void check_periodic(bool force = false, bool force_memory = false);
    void check_grounding_limits(std::size_t num_facts,
                                std::size_t num_ops,
                                std::size_t num_cond_effects = 0);

    double time_limit_sec() const { return time_limit_sec_; }
    std::size_t memory_limit_mb() const { return memory_limit_mb_; }
    std::size_t max_ground_cond_effects() const { return max_ground_cond_effects_; }

private:
    double time_limit_sec_;
    std::size_t memory_limit_mb_;
    std::size_t memory_soft_limit_bytes_;
    std::size_t max_ground_facts_;
    std::size_t max_ground_ops_;
    std::size_t max_ground_cond_effects_;
    std::chrono::steady_clock::time_point start_time_;
    std::uint64_t tick_ = 0;
    double last_rss_check_sec_ = -1.0;
    long page_size_ = 4096;
};

} // namespace autoplan
