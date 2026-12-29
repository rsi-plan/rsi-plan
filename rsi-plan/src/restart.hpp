#pragma once

#include <algorithm>
#include <cmath>

namespace autoplan {

enum class SearchPhase {
    Default,
    TypeLookahead,
    FactNovelty,
    Layered,
    Diversified,
    LmFreeDiverse,
    WeightedG,
    StochasticRestart,
    FrontierEscape
};

// These are independent minima over expanded states. The FF estimates
// themselves are not comparable between additive and layered searches.
struct Progress {
    int goals;
    int landmarks;

    bool leads(Progress other) const {
        return goals <= other.goals && landmarks <= other.landmarks &&
               (goals < other.goals || landmarks < other.landmarks);
    }
};

// Times are absolute seconds on the shared ResourceGuard clock. Only a
// strict improvement of a heuristic minimum extends a phase's patience.
class RestartPolicy {
public:
    static double compute_initial_checkpoint(double start, double deadline,
                                             double target_sec = 10.5) noexcept {
        if (!std::isfinite(deadline) || deadline <= start) return 0.0;
        const double rem = deadline - start;
        return start + std::min(target_sec, rem * 0.35);
    }

    static double compute_initial_patience(double start, double deadline,
                                           double /*target_checkpoint_offset*/ = 0.0) noexcept {
        if (!std::isfinite(deadline) || deadline <= start) return 6.5;
        const double rem = deadline - start;
        return std::min(6.5, std::max(4.0, rem * 0.18));
    }

    static double compute_probe_patience(SearchPhase phase, double avail_rem) noexcept {
        const double target = (phase == SearchPhase::TypeLookahead) ? 7.0 : 5.0;
        const double clamped_rem = std::max(0.0, avail_rem);
        return std::min(target, std::max(1.0, clamped_rem * 0.6));
    }

    RestartPolicy(SearchPhase phase, double start, double deadline, bool enabled,
                  double return_by = 0, double initial_probe_at = 0,
                  double patience_override = 0.0, double max_extend_sec = -1.0)
        : start_(start), return_by_(return_by), deadline_(deadline), last_progress_(start),
          initial_probe_at_(initial_probe_at),
          patience_(patience_override > 0.0
                        ? patience_override
                        : std::max(1.0, (deadline - start) /
                                            (phase == SearchPhase::Default || return_by > 0 ? 10.0 : 5.0))),
          max_extend_sec_(max_extend_sec),
          enabled_(return_by > 0 ||
                   (enabled && phase != SearchPhase::Layered &&
                    std::isfinite(deadline) && deadline - start >= 2.0)) {}

    bool enabled() const { return enabled_; }
    double patience() const noexcept { return patience_; }
    double initial_probe_at() const noexcept { return initial_probe_at_; }
    double return_by() const noexcept { return return_by_; }
    void finish_probes() { enabled_ = false; }
    void progress(double now) { last_progress_ = now; }
    double time_since_progress(double now) const { return now - last_progress_; }

    // A leading trial may borrow at most half the remaining time once (capped by
    // max_extend_sec_ when >= 0.0; max_extend_sec_ == 0.0 forbids extension,
    // while negative values mean uncapped).
    // Always keep time for the suspended search, and keep polling memory.
    bool extend(double now, bool high_memory, Progress trial, Progress paused) {
        if (return_by_ <= 0 || extended_ || high_memory || !trial.leads(paused) ||
            deadline_ - now < 2.0) return false;
        if (max_extend_sec_ >= 0.0 && max_extend_sec_ < 1e-9) return false;
        extended_ = true;
        const double ext = (max_extend_sec_ > 0.0)
                               ? std::min(max_extend_sec_, (deadline_ - now) / 2.0)
                               : ((deadline_ - now) / 2.0);
        return_by_ = now + ext;
        last_progress_ = now;
        patience_ = ext;
        return true;
    }

    bool should_restart(double now, bool high_memory) const {
        if (return_by_ > 0) {
            return enabled_ && (high_memory || now >= return_by_ || now - last_progress_ >= patience_);
        }
        // Leave enough remaining time for probes, without letting a large initial patience
        // prevent scheduled probes from launching on shorter budgets.
        const double min_rem =
            (initial_probe_at_ > 0.0 && now >= initial_probe_at_)
                ? std::min(patience_, 2.0)
                : std::min(patience_, std::max(1.0, (deadline_ - start_) * 0.25));
        return enabled_ && deadline_ - now >= min_rem &&
               (high_memory || now - last_progress_ >= patience_ ||
                (initial_probe_at_ > 0.0 && now >= initial_probe_at_));
    }

private:
    double start_;
    double return_by_;
    double deadline_;
    double last_progress_;
    double initial_probe_at_;
    double patience_;
    double max_extend_sec_;
    bool enabled_;
    bool extended_ = false;
};

} // namespace autoplan
