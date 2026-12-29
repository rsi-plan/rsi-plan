#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace autoplan {

// Negative values denote missing measurements (e.g. no landmark graph).
struct InitialRecord {
    int goals;
    int landmarks;
    double ff;
};

// Track the initial search alone, on the ResourceGuard clock. The preferred
// queues can raise their boost thresholds when escaping a local minimum.
// Independent all-time records prevent that reset from buying extra time.
class InitialContinuation {
public:
    InitialContinuation(double start, double checkpoint, double deadline, InitialRecord root,
                        double reserve_frac = 1.0 / 3.0, int max_grants = 0,
                        bool rolling_progress = false)
        : best_(root), previous_(root), window_((checkpoint - start) / 2.0),
          until_(checkpoint), next_(start + window_),
          reserve_(std::max(0.0, (deadline - checkpoint) * std::clamp(reserve_frac, 0.0, 1.0))),
          limit_(deadline - reserve_),
          active_(std::isfinite(start) && std::isfinite(checkpoint) &&
                  std::isfinite(deadline) && next_ > start && next_ < checkpoint &&
                  // RestartPolicy requires at least one patience interval
                  // to remain at suspension. Keep short budgets unchanged.
                  reserve_ > std::max(1.0, (deadline - start) / 10.0)),
          max_grants_(max_grants),
          grant_limit_set_(max_grants > 0),
          rolling_progress_(rolling_progress) {}

    bool active() const { return active_; }
    double until() const { return until_; }
    double reserve() const { return reserve_; }
    double next_boundary() const { return next_; }
    InitialRecord best() const { return best_; }
    void set_max_grants(int mg) noexcept {
        max_grants_ = mg;
        grant_limit_set_ = (mg >= 0);
    }
    int grants() const noexcept { return grants_; }
    int max_grants() const noexcept { return max_grants_; }

    void observe(InitialRecord sample) {
        ++window_expansions_;
        update(best_.goals, sample.goals);
        update(best_.landmarks, sample.landmarks);
        if (std::isfinite(sample.ff)) update(best_.ff, sample.ff);
    }

    // Reset baseline when the initial state sits at the head of a forced single-successor chain
    // (branching factor 1), so an artificial pre-branch minimum (e.g. h_FF=1 before a mandatory
    // root transition) never suppresses trend tracking from the first true branching state.
    void reset_baseline(InitialRecord root) {
        if (grants_ == 0 && prior_records_ == 0) {
            best_ = root;
            previous_ = root;
        }
    }

    // Return true only during a granted window. Fixed absolute boundaries
    // charge polling delays to this search and never move the probe reserve.
    // When min_window_expansions > 0 (v0.30), a search that actually improved
    // in the current window (records != 0) but has not yet expanded
    // min_window_expansions states (e.g., under multi-worker CPU contention)
    // may take at most one bounded hold per grant window, advancing both
    // next_ and until_ strictly ahead of now while respecting limit_ and
    // next_ + window_.
    bool poll(double now, bool memory_pressure, std::size_t min_window_expansions = 0) {
        if (!active_) return false;
        if (memory_pressure || now >= limit_ || now >= next_ + window_) {
            active_ = false;
            return false;
        }
        if (now < next_) return granted_;

        const unsigned records =
            (improved(previous_.goals, best_.goals) ? 1U : 0U) |
            (improved(previous_.landmarks, best_.landmarks) ? 2U : 0U) |
            (improved(previous_.ff, best_.ff) ? 4U : 0U);
        const bool repeated = rolling_progress_
                                  ? (records != 0U)
                                  : ((records & prior_records_) != 0U);
        if (min_window_expansions > 0 && next_ >= until_ &&
            window_expansions_ < min_window_expansions && !exp_floor_hold_used_) {
            const bool can_grant_more = !grant_limit_set_ || grants_ < max_grants_;
            if (can_grant_more && records != 0U) {
                const double hold_until = std::min(
                    limit_, std::min(next_ + window_, now + std::min(window_ * 0.5, 2.0)));
                if (hold_until > now) {
                    exp_floor_hold_used_ = true;
                    until_ = next_ = hold_until;
                    granted_ = true;
                    return true;
                }
            }
        }
        previous_ = best_;
        prior_records_ = records;
        window_expansions_ = 0;
        if (next_ < until_) {
            // The first half of the original search slice establishes a trend.
            next_ = until_;
            return false;
        }
        if (!repeated || (grant_limit_set_ && grants_ >= max_grants_)) {
            active_ = false;
            return false;
        }
        ++grants_;
        exp_floor_hold_used_ = false;
        next_ = until_ = std::min(limit_, until_ + window_);
        granted_ = true;
        return true;
    }

private:
    template<typename T>
    static bool improved(T before, T after) {
        return before >= 0 && std::isfinite(before) && after >= 0 && after < before;
    }

    template<typename T>
    static void update(T& best, T sample) {
        if (sample >= 0 && (!std::isfinite(best) || best < 0 || sample < best)) best = sample;
    }

    InitialRecord best_;
    InitialRecord previous_;
    double window_;
    double until_;
    double next_;
    double reserve_;
    double limit_;
    bool active_;
    int max_grants_ = 0;
    bool grant_limit_set_ = false;
    bool rolling_progress_ = false;
    int grants_ = 0;
    bool granted_ = false;
    bool exp_floor_hold_used_ = false;
    unsigned prior_records_ = 0;
    std::size_t window_expansions_ = 0;
};

} // namespace autoplan
