#include "search.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <queue>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace autoplan {
namespace {

struct SvHash {
    using is_transparent = void;
    std::size_t operator()(std::string_view sv) const noexcept {
        std::uint64_t h = 14695981039346656037ULL;
        for (unsigned char c : sv) {
            h ^= c;
            h *= 1099511628211ULL;
        }
        h ^= h >> 33;
        h *= 0xff51afd7ed558ccdULL;
        h ^= h >> 33;
        return static_cast<std::size_t>(h);
    }
};

struct VecIntHash {
    std::size_t operator()(const std::vector<int>& v) const noexcept {
        std::uint64_t h = static_cast<std::uint64_t>(v.size()) * 0x9e3779b97f4a7c15ULL;
        for (int a : v) {
            std::uint64_t x = static_cast<std::uint64_t>(static_cast<std::uint32_t>(a));
            x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
            h ^= x + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        }
        return static_cast<std::size_t>(h);
    }
};

std::size_t mix_state_goal_hash(std::size_t sh, int goal) noexcept {
    std::uint64_t h = static_cast<std::uint64_t>(sh);
    std::uint64_t g = static_cast<std::uint64_t>(static_cast<std::uint32_t>(goal)) +
                      0x9e3779b97f4a7c15ULL;
    g = (g ^ (g >> 30)) * 0xbf58476d1ce4e5b9ULL;
    g = (g ^ (g >> 27)) * 0x94d049bb133111ebULL;
    g ^= (g >> 31);
    h ^= g + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    return static_cast<std::size_t>(h);
}

bool vec_contains_fact(const std::vector<int>& vec, int f) noexcept {
    for (int x : vec) {
        if (x == f) return true;
    }
    return false;
}

std::size_t compute_max_agenda_bytes(std::size_t memory_limit_mb, bool use_v27_agenda) noexcept {
    if (!use_v27_agenda) return 128ULL << 20;
    if (memory_limit_mb == 0ULL) return 256ULL << 20;
    constexpr std::size_t kMaxMbNoOverflow = std::numeric_limits<std::size_t>::max() >> 20;
    const std::size_t safe_mb = std::min(memory_limit_mb, kMaxMbNoOverflow);
    const std::size_t mem_lim_bytes = safe_mb << 20;
    return std::min<std::size_t>(256ULL << 20, mem_lim_bytes / 10ULL);
}

std::size_t compute_rss_limit_bytes(std::size_t memory_limit_mb, bool use_v28_agenda) noexcept {
    if (memory_limit_mb == 0ULL) return std::numeric_limits<std::size_t>::max();
    constexpr std::size_t kMaxMbNoOverflow = std::numeric_limits<std::size_t>::max() >> 20;
    const std::size_t safe_mb = std::min(memory_limit_mb, kMaxMbNoOverflow);
    if (use_v28_agenda) {
        return ((safe_mb << 20) / 100ULL) * 78ULL;
    }
    return safe_mb * 820ULL * 1024ULL;
}

std::size_t compute_mono_op_cap(bool use_v27_agenda) noexcept {
    return use_v27_agenda ? 250000ULL : 150000ULL;
}

double compute_mono_depth0_goal_sec(std::size_t num_ops, int mono_achieved,
                                    bool use_v26_budget, bool use_v27_agenda) noexcept {
    if (use_v27_agenda) {
        return (mono_achieved > 0) ? 2.0 : 1.2;
    }
    return (use_v26_budget && num_ops <= 30000ULL && mono_achieved > 0) ? 0.95 : 0.60;
}

struct V29PassBudget {
    int max_exp_d0 = 4000;
    int max_exp_d1 = 800;
    int max_exp_d2 = 400;
    int max_subgoals = 32;
    int early_defer_stagnant = 600;
    double max_goal_sec = 6.0;
};

V29PassBudget compute_v29_pass_budget(int pass_num) noexcept {
    if (pass_num <= 0) {
        return V29PassBudget{200, 100, 50, 6, 60, 6.0};
    }
    if (pass_num == 1) {
        return V29PassBudget{1000, 300, 150, 16, 160, 6.0};
    }
    return V29PassBudget{4000, 800, 400, 32, 600, 6.0};
}

struct V30PassBudget {
    int max_exp_d0 = 4000;
    int max_exp_d1 = 250;
    int max_exp_d2 = 120;
    int max_subgoals = 32;
    int c_passes_d0 = 2;
    int c_passes_deep = 1;
    double max_goal_sec = 3.0;
    double eval_cap = 3.0;
    bool preserve_nearest = true;
};

V30PassBudget compute_v30_pass_budget(int pass_num) noexcept {
    if (pass_num <= 0) {
        // Tier A (fast pass): deterministic expansion-counted fast trajectory matching v0.29
        // on easy/medium DAGs with use_nearest preserved via fact_deferred_.
        return V30PassBudget{4000, 250, 120, 32, 2, 1, 3.0, 3.0, true};
    }
    // Tier B (deep escalation pass): escalated subgoal expansions, full conflict resolution
    // passes, and structured dependency goal ordering (use_nearest = false).
    return V30PassBudget{4000, 800, 400, 32, 5, 5, 4.0, 4.0, false};
}

std::size_t compute_consumptive_op_cap(bool use_v30_agenda) noexcept {
    return use_v30_agenda ? 3000000ULL : 1000000ULL;
}

double compute_mono_stall_cap(std::size_t num_ops, int mono_achieved,
                              bool use_v26_budget, bool use_v27_agenda,
                              bool use_v28_agenda = false,
                              bool use_v29_progress = false) noexcept {
    if (use_v28_agenda && use_v27_agenda) {
        return (mono_achieved > 0 || use_v29_progress) ? 8.0 : 3.0;
    }
    if (use_v27_agenda) {
        return (mono_achieved > 0) ? 5.0 : 3.0;
    }
    return (use_v26_budget && num_ops <= 30000ULL && mono_achieved > 0) ? 1.45 : 0.80;
}

bool compute_v30_progress_unlocked(bool use_v27_agenda, bool use_v28_agenda,
                                   bool use_v29_agenda, bool use_v30_agenda,
                                   bool monotonic_fallback_enabled,
                                   std::size_t num_ops, bool use_v26_budget,
                                   int init_sat_goals, int best_sat_goals, int total_goals,
                                   int mono_achieved, double now_sec,
                                   double last_sat_improve_sec,
                                   double mono_since_progress_sec) noexcept {
    if (!(use_v29_agenda && use_v28_agenda && use_v27_agenda &&
          monotonic_fallback_enabled && total_goals > 0)) {
        return false;
    }
    if (best_sat_goals * 4 >= total_goals &&
        (best_sat_goals > init_sat_goals || mono_achieved > 0)) {
        return true;
    }
    if (use_v30_agenda && mono_achieved >= 16) {
        const double stall_cap = compute_mono_stall_cap(
            num_ops, mono_achieved, use_v26_budget, use_v27_agenda, use_v28_agenda, false);
        const double since_progress =
            (last_sat_improve_sec >= 0.0 && now_sec >= last_sat_improve_sec)
                ? std::min(mono_since_progress_sec, now_sec - last_sat_improve_sec)
                : mono_since_progress_sec;
        if (since_progress <= stall_cap) {
            return true;
        }
    }
    return false;
}

bool compute_v30_tier_a_direct_escalate(bool allow_early_defer_pass,
                                        bool any_goal_early_deferred_this_pass,
                                        int pass_start_mono_achieved,
                                        int mono_achieved,
                                        double fallback_time_used) noexcept {
    if (!(allow_early_defer_pass && any_goal_early_deferred_this_pass)) {
        return true;
    }
    return (mono_achieved <= pass_start_mono_achieved) || (fallback_time_used >= 12.0);
}

bool compute_v30_mono_stall_triggered(double since_progress_sec, double stall_cap,
                                      int mono_achieved, int failed_goals_since_progress,
                                      bool use_v30_agenda) noexcept {
    if (since_progress_sec < stall_cap) {
        return false;
    }
    if (use_v30_agenda && mono_achieved > 0) {
        return failed_goals_since_progress >= 4;
    }
    return true;
}

double compute_mono_dyn_cap(double initial_left, bool use_v27_agenda,
                            bool use_v28_agenda = false,
                            bool use_v29_progress = false) noexcept {
    if (use_v28_agenda && use_v27_agenda) {
        // Smooth progress-gated ceiling eliminating the abrupt 120s cliff:
        // short horizons (<= 120s): up to min(36.0, 0.62 * left), or under v29 when >= 25% of
        // goals are satisfied with active progress up to min(54.0, 0.90 * left);
        // long horizons (> 120s): smoothly rises to min(220.0, 0.18 * left).
        const double short_cap = use_v29_progress ? std::min(54.0, 0.90 * initial_left)
                                                  : std::min(36.0, 0.62 * initial_left);
        const double long_cap = std::min(220.0, 0.18 * initial_left);
        return std::min(220.0, std::max(short_cap, long_cap));
    }
    if (use_v27_agenda) {
        return (initial_left > 120.0) ? std::min(60.0, 0.15 * initial_left)
                                      : std::min(16.0, 0.30 * initial_left);
    }
    return std::min(12.0, 0.25 * initial_left);
}

double compute_mono_total_cap(double initial_left, int mono_achieved,
                              bool use_v27_agenda, bool use_v28_agenda = false,
                              bool use_v29_progress = false) noexcept {
    const double base_cap = use_v27_agenda
                                ? std::min(3.2, 0.10 * initial_left)
                                : std::min(2.0, 0.05 * initial_left);
    const double dyn_cap =
        compute_mono_dyn_cap(initial_left, use_v27_agenda, use_v28_agenda, use_v29_progress);
    if (mono_achieved > 0 || use_v29_progress) return dyn_cap;
    return std::min(use_v27_agenda ? 3.2 : 0.80, base_cap);
}

double compute_hard_dl_span(double left, bool use_v24_agenda, bool use_v26_budget,
                            bool use_v27_agenda, bool use_v28_agenda = false,
                            bool use_v29_progress = false) noexcept {
    const double base_span = std::min(10.0, use_v26_budget ? (left * 0.30) : (left / 5.0));
    if (!use_v24_agenda) return base_span;
    if (use_v28_agenda && use_v27_agenda) {
        // Smooth progress-gated hard deadline span (only reachable while making goal/checkpoint
        // progress; stalled tasks still abort tightly via stall_cap / v26_stall_deadline).
        const double short_span = use_v29_progress ? std::min(54.0, 0.90 * left)
                                                   : std::min(42.0, 0.72 * left);
        const double long_span = std::min(260.0, 0.22 * left);
        return std::min(260.0, std::max(short_span, long_span));
    }
    if (use_v27_agenda) {
        return (left > 120.0) ? std::min(65.0, left * 0.20)
                              : std::min(20.0, left * 0.38);
    }
    return std::min(16.0, left * (use_v26_budget ? 0.35 : 0.30));
}

// Pure syntactic O(|O|) detection of monotonic save/load checkpoint pairs (f, m):
//   - f is non-monotonic (!is_monotonic[f]), m is monotonic (is_monotonic[m]),
//   - o_save has f in pos_pre and m in add_effects (compact save arity),
//   - o_load has m in pos_pre and f in add_effects (f not in pos_pre).
// Shared counter/status facts paired with disproportionately many monotonic facts
// are filtered via the bipartite minimum volatile-degree bound.
void build_monotonic_checkpoint_csr(const Task& task,
                                    const std::vector<std::uint8_t>& is_monotonic,
                                    int n_base,
                                    ResourceGuard* guard,
                                    double deadline,
                                    std::vector<int>& out_offset,
                                    std::vector<int>& out_facts) {
    out_offset.clear();
    out_facts.clear();
    if (n_base <= 0 || task.num_facts <= 0 ||
        static_cast<int>(is_monotonic.size()) < n_base) {
        return;
    }

    auto pack_pair = [](int f, int m) noexcept -> std::uint64_t {
        return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(f)) << 32) |
               static_cast<std::uint64_t>(static_cast<std::uint32_t>(m));
    };

    constexpr std::size_t kMaxRawPairs = 262144ULL;
    constexpr int kMaxCheckpointsPerFact = 8;
    std::vector<std::uint64_t> save_pairs;
    save_pairs.reserve(std::min<std::size_t>(task.operators.size(), 16384ULL));
    std::vector<int> op_mono_adds;
    op_mono_adds.reserve(8);

    for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
        if (guard && (oi & 4095ULL) == 0ULL) {
            guard->check_periodic();
            if (guard->elapsed_sec() >= deadline) return;
        }
        const auto& op = task.operators[oi];
        if (op.pos_pre.empty() || op.add_effects.empty()) continue;
        const bool compact_save =
            (op.pos_pre.size() <= 4ULL) ||
            (op.neg_pre.empty() && op.pos_pre.size() <= 8ULL);
        if (!compact_save) continue;

        op_mono_adds.clear();
        bool too_many_mono = false;
        for (int m : op.add_effects) {
            if (m >= 0 && m < n_base && is_monotonic[static_cast<std::size_t>(m)]) {
                op_mono_adds.push_back(m);
                if (op_mono_adds.size() > 4ULL) {
                    too_many_mono = true;
                    break;
                }
            }
        }
        if (op_mono_adds.empty() || too_many_mono) continue;

        for (int f : op.pos_pre) {
            if (f < 0 || f >= n_base || is_monotonic[static_cast<std::size_t>(f)]) continue;
            for (int m : op_mono_adds) {
                save_pairs.push_back(pack_pair(f, m));
            }
        }
        if (save_pairs.size() >= kMaxRawPairs) {
            std::sort(save_pairs.begin(), save_pairs.end());
            save_pairs.erase(std::unique(save_pairs.begin(), save_pairs.end()),
                             save_pairs.end());
            if (guard && guard->elapsed_sec() >= deadline) return;
            if (save_pairs.size() >= (kMaxRawPairs * 3ULL) / 4ULL) break;
        }
    }
    if (save_pairs.empty()) return;

    std::sort(save_pairs.begin(), save_pairs.end());
    save_pairs.erase(std::unique(save_pairs.begin(), save_pairs.end()), save_pairs.end());

    std::vector<std::uint8_t> has_save_vol(static_cast<std::size_t>(n_base), 0);
    std::vector<std::uint8_t> has_save_mono(static_cast<std::size_t>(n_base), 0);
    for (std::uint64_t key : save_pairs) {
        const int f = static_cast<int>(key >> 32);
        const int m = static_cast<int>(key & 0xffffffffULL);
        has_save_vol[static_cast<std::size_t>(f)] = 1;
        has_save_mono[static_cast<std::size_t>(m)] = 1;
    }

    std::vector<std::uint8_t> matched(save_pairs.size(), 0);
    std::vector<int> op_mono_pres;
    op_mono_pres.reserve(8);
    std::size_t matched_total = 0;

    for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
        if (guard && (oi & 4095ULL) == 0ULL) {
            guard->check_periodic();
            if (guard->elapsed_sec() >= deadline) return;
        }
        const auto& op = task.operators[oi];
        if (op.pos_pre.empty() || op.add_effects.empty() || op.pos_pre.size() > 12ULL) continue;

        op_mono_pres.clear();
        for (int m : op.pos_pre) {
            if (m >= 0 && m < n_base && has_save_mono[static_cast<std::size_t>(m)]) {
                op_mono_pres.push_back(m);
            }
        }
        if (op_mono_pres.empty() || op_mono_pres.size() > 4ULL) continue;

        for (int f : op.add_effects) {
            if (f < 0 || f >= n_base || !has_save_vol[static_cast<std::size_t>(f)]) continue;
            if (vec_contains_fact(op.pos_pre, f)) continue;
            for (int m : op_mono_pres) {
                const std::uint64_t key = pack_pair(f, m);
                auto it = std::lower_bound(save_pairs.begin(), save_pairs.end(), key);
                if (it != save_pairs.end() && *it == key) {
                    const std::size_t idx = static_cast<std::size_t>(it - save_pairs.begin());
                    if (!matched[idx]) {
                        matched[idx] = 1;
                        ++matched_total;
                    }
                }
            }
        }
    }
    if (matched_total == 0) return;

    std::vector<int> vol_deg(static_cast<std::size_t>(n_base), 0);
    for (std::size_t idx = 0; idx < save_pairs.size(); ++idx) {
        if (!matched[idx]) continue;
        const int f = static_cast<int>(save_pairs[idx] >> 32);
        ++vol_deg[static_cast<std::size_t>(f)];
    }
    std::vector<int> min_vol_deg_for_mono(static_cast<std::size_t>(n_base),
                                          std::numeric_limits<int>::max());
    for (std::size_t idx = 0; idx < save_pairs.size(); ++idx) {
        if (!matched[idx]) continue;
        const int f = static_cast<int>(save_pairs[idx] >> 32);
        const int m = static_cast<int>(save_pairs[idx] & 0xffffffffULL);
        const std::size_t um = static_cast<std::size_t>(m);
        min_vol_deg_for_mono[um] =
            std::min(min_vol_deg_for_mono[um], vol_deg[static_cast<std::size_t>(f)]);
    }

    out_offset.assign(static_cast<std::size_t>(task.num_facts) + 1ULL, 0);
    for (std::size_t idx = 0; idx < save_pairs.size(); ++idx) {
        if (!matched[idx]) continue;
        const int f = static_cast<int>(save_pairs[idx] >> 32);
        const int m = static_cast<int>(save_pairs[idx] & 0xffffffffULL);
        const std::int64_t vdeg = vol_deg[static_cast<std::size_t>(f)];
        const std::int64_t mmin = min_vol_deg_for_mono[static_cast<std::size_t>(m)];
        if (vdeg > 2LL * mmin) continue;
        int& cnt = out_offset[static_cast<std::size_t>(f) + 1ULL];
        if (cnt < kMaxCheckpointsPerFact) {
            ++cnt;
        }
    }
    for (std::size_t i = 1; i <= static_cast<std::size_t>(task.num_facts); ++i) {
        out_offset[i] += out_offset[i - 1];
    }
    const int total_cp = out_offset[static_cast<std::size_t>(task.num_facts)];
    if (total_cp <= 0) {
        out_offset.clear();
        return;
    }
    out_facts.resize(static_cast<std::size_t>(total_cp));
    std::vector<int> wpos = out_offset;
    for (std::size_t idx = 0; idx < save_pairs.size(); ++idx) {
        if (!matched[idx]) continue;
        const int f = static_cast<int>(save_pairs[idx] >> 32);
        const int m = static_cast<int>(save_pairs[idx] & 0xffffffffULL);
        const std::size_t uf = static_cast<std::size_t>(f);
        const std::int64_t vdeg = vol_deg[uf];
        const std::int64_t mmin = min_vol_deg_for_mono[static_cast<std::size_t>(m)];
        if (vdeg > 2LL * mmin) continue;
        if (wpos[uf] < out_offset[uf + 1ULL]) {
            out_facts[static_cast<std::size_t>(wpos[uf]++)] = m;
        }
    }
}

// Lazy, sound lifted-invariant mutex oracle: verifies weight <= 1 in the initial state
// for every grounded lifted-invariant instance and caches per-fact mutex groups on demand.
class LiftedMutexOracle {
    const Task& task_;
    int num_base_ = 0;
    bool active_ = false;

    struct PartRef {
        int inv_idx = -1;
        int part_idx = -1;
        std::vector<int> expected_consts;
    };

    std::unordered_map<std::string, int, SvHash, std::equal_to<>> pred_intern_;
    std::unordered_map<std::string, int, SvHash, std::equal_to<>> arg_intern_;
    std::vector<std::vector<PartRef>> pred_to_parts_;
    std::unordered_set<std::vector<int>, VecIntHash> bad_keys_;
    std::unordered_map<std::vector<int>, int, VecIntHash> key_to_gid_;
    int num_gids_ = 0;

    std::vector<std::uint8_t> fact_cached_;
    std::vector<std::vector<int>> fact_gids_;
    std::vector<int> parse_args_buf_;
    std::vector<int> key_buf_;
    std::vector<std::vector<int>> matched_keys_buf_;

    int intern_arg(std::string_view sv) {
        auto it = arg_intern_.find(sv);
        if (it != arg_intern_.end()) return it->second;
        int id = static_cast<int>(arg_intern_.size());
        arg_intern_.emplace(std::string(sv), id);
        return id;
    }

    int parse_fact(int f, std::vector<int>& out_args) {
        out_args.clear();
        if (f < 0 || static_cast<std::size_t>(f) >= task_.fact_names.size()) return -1;
        std::string_view sv(task_.fact_names[static_cast<std::size_t>(f)]);
        while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t' || sv.front() == '(')) {
            sv.remove_prefix(1);
        }
        while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t' || sv.back() == ')')) {
            sv.remove_suffix(1);
        }
        if (sv.empty()) return -1;

        std::size_t pos = 0;
        auto next_tok = [&]() -> std::string_view {
            while (pos < sv.size() && (sv[pos] == ' ' || sv[pos] == '\t')) ++pos;
            std::size_t start = pos;
            while (pos < sv.size() && sv[pos] != ' ' && sv[pos] != '\t') ++pos;
            return sv.substr(start, pos - start);
        };

        std::string_view pred = next_tok();
        if (pred.empty()) return -1;
        auto pit = pred_intern_.find(pred);
        if (pit == pred_intern_.end()) return -1;
        while (pos < sv.size()) {
            std::string_view tok = next_tok();
            if (tok.empty()) break;
            out_args.push_back(intern_arg(tok));
        }
        return pit->second;
    }

    void match_fact_keys(int f, std::vector<std::vector<int>>& out_keys) {
        out_keys.clear();
        const int pid = parse_fact(f, parse_args_buf_);
        if (pid < 0) return;
        const auto& prefs = pred_to_parts_[static_cast<std::size_t>(pid)];
        for (const auto& pr : prefs) {
            const auto& inv = task_.lifted_invariants[static_cast<std::size_t>(pr.inv_idx)];
            const auto& part = inv.parts[static_cast<std::size_t>(pr.part_idx)];
            if (parse_args_buf_.size() != part.args.size()) continue;
            key_buf_.assign(static_cast<std::size_t>(inv.arity) + 1, -1);
            key_buf_[0] = pr.inv_idx;
            bool ok = true;
            for (std::size_t i = 0; i < part.args.size(); ++i) {
                const int aid = parse_args_buf_[i];
                const auto& la = part.args[i];
                if (la.kind == LiftedInvariantArg::Kind::Counted) {
                    continue;
                } else if (la.kind == LiftedInvariantArg::Kind::Const) {
                    if (aid != pr.expected_consts[i]) {
                        ok = false;
                        break;
                    }
                } else {
                    const int pidx = la.param_idx;
                    if (pidx < 0 || pidx >= inv.arity) {
                        ok = false;
                        break;
                    }
                    int& slot = key_buf_[static_cast<std::size_t>(pidx) + 1];
                    if (slot < 0) slot = aid;
                    else if (slot != aid) {
                        ok = false;
                        break;
                    }
                }
            }
            if (ok) {
                out_keys.push_back(key_buf_);
            }
        }
        if (out_keys.size() > 1) {
            std::sort(out_keys.begin(), out_keys.end());
            out_keys.erase(std::unique(out_keys.begin(), out_keys.end()), out_keys.end());
        }
    }

public:
    LiftedMutexOracle(const Task& task, ResourceGuard& guard, double deadline, bool enable)
        : task_(task), num_base_(std::max(0, task.num_base_facts)) {
        if (!enable || num_base_ <= 0 || task_.lifted_invariants.empty() ||
            task_.fact_names.empty()) {
            return;
        }
        for (std::size_t inv_idx = 0; inv_idx < task_.lifted_invariants.size(); ++inv_idx) {
            const auto& inv = task_.lifted_invariants[inv_idx];
            if (inv.arity < 0 || inv.parts.empty()) continue;
            for (std::size_t p_idx = 0; p_idx < inv.parts.size(); ++p_idx) {
                const auto& part = inv.parts[p_idx];
                auto it = pred_intern_.find(part.predicate);
                int pid = -1;
                if (it == pred_intern_.end()) {
                    pid = static_cast<int>(pred_to_parts_.size());
                    pred_intern_.emplace(part.predicate, pid);
                    pred_to_parts_.emplace_back();
                } else {
                    pid = it->second;
                }
                PartRef pr;
                pr.inv_idx = static_cast<int>(inv_idx);
                pr.part_idx = static_cast<int>(p_idx);
                pr.expected_consts.assign(part.args.size(), -1);
                for (std::size_t i = 0; i < part.args.size(); ++i) {
                    if (part.args[i].kind == LiftedInvariantArg::Kind::Const) {
                        pr.expected_consts[i] = intern_arg(part.args[i].const_name);
                    }
                }
                pred_to_parts_[static_cast<std::size_t>(pid)].push_back(std::move(pr));
            }
        }
        if (pred_to_parts_.empty()) return;

        // Verify initial-state count <= 1 on every grounded invariant instance.
        std::unordered_map<std::vector<int>, int, VecIntHash> init_count;
        for (std::size_t w = 0; w < task_.initial_state.words.size(); ++w) {
            if ((w & 63ULL) == 0ULL) {
                guard.check_periodic(true);
                if (guard.elapsed_sec() >= deadline) return;
            }
            for (std::uint64_t bits = task_.initial_state.words[w]; bits; bits &= bits - 1) {
                const int f = static_cast<int>(64 * w + std::countr_zero(bits));
                if (f >= num_base_) break;
                match_fact_keys(f, matched_keys_buf_);
                for (const auto& key : matched_keys_buf_) {
                    int& cnt = init_count[key];
                    if (++cnt == 2) {
                        bad_keys_.insert(key);
                    }
                }
            }
        }

        fact_cached_.assign(static_cast<std::size_t>(num_base_), 0);
        fact_gids_.resize(static_cast<std::size_t>(num_base_));
        active_ = true;
    }

    bool active() const noexcept { return active_; }
    int num_gids() const noexcept { return num_gids_; }

    const std::vector<int>& get_mgroups(int f) {
        static const std::vector<int> kEmpty;
        if (!active_ || f < 0 || f >= num_base_) return kEmpty;
        const std::size_t uf = static_cast<std::size_t>(f);
        if (fact_cached_[uf]) return fact_gids_[uf];
        fact_cached_[uf] = 1;
        match_fact_keys(f, matched_keys_buf_);
        auto& out = fact_gids_[uf];
        for (const auto& key : matched_keys_buf_) {
            if (bad_keys_.find(key) != bad_keys_.end()) continue;
            auto [it, inserted] = key_to_gid_.emplace(key, num_gids_);
            if (inserted) ++num_gids_;
            out.push_back(it->second);
        }
        if (out.size() > 1) {
            std::sort(out.begin(), out.end());
            out.erase(std::unique(out.begin(), out.end()), out.end());
        }
        return out;
    }

    bool are_mutex(int f1, int f2) {
        if (!active_ || f1 == f2 || f1 < 0 || f2 < 0 || f1 >= num_base_ || f2 >= num_base_) {
            return false;
        }
        const auto& g1 = get_mgroups(f1);
        if (g1.empty()) return false;
        const auto& g2 = get_mgroups(f2);
        if (g2.empty()) return false;
        std::size_t i = 0;
        std::size_t j = 0;
        while (i < g1.size() && j < g2.size()) {
            if (g1[i] == g2[j]) return true;
            if (g1[i] < g2[j]) ++i;
            else ++j;
        }
        return false;
    }
};

// Iterative O(|V|+|E|) Tarjan articulation-point finder on an induced subgraph `active`.
void compute_articulation_points(const std::vector<std::vector<int>>& adj,
                                 const std::vector<std::uint8_t>& active,
                                 int start_v,
                                 std::vector<std::uint8_t>& is_art,
                                 int& visited_cnt) {
    const int n = static_cast<int>(adj.size());
    is_art.assign(static_cast<std::size_t>(n), 0);
    visited_cnt = 0;
    if (start_v < 0 || start_v >= n || !active[static_cast<std::size_t>(start_v)]) return;

    std::vector<int> disc(static_cast<std::size_t>(n), -1);
    std::vector<int> low(static_cast<std::size_t>(n), -1);
    std::vector<int> parent(static_cast<std::size_t>(n), -1);
    std::vector<int> child_cnt(static_cast<std::size_t>(n), 0);
    struct Frame {
        int u = -1;
        std::size_t idx = 0;
    };
    std::vector<Frame> st;
    st.reserve(static_cast<std::size_t>(n));

    int timer = 0;
    disc[static_cast<std::size_t>(start_v)] = low[static_cast<std::size_t>(start_v)] = timer++;
    ++visited_cnt;
    st.push_back(Frame{start_v, 0ULL});

    while (!st.empty()) {
        Frame& top = st.back();
        const int u = top.u;
        const std::size_t uu = static_cast<std::size_t>(u);
        if (top.idx < adj[uu].size()) {
            const int v = adj[uu][top.idx++];
            const std::size_t uv = static_cast<std::size_t>(v);
            if (!active[uv]) continue;
            if (disc[uv] == -1) {
                parent[uv] = u;
                ++child_cnt[uu];
                disc[uv] = low[uv] = timer++;
                ++visited_cnt;
                st.push_back(Frame{v, 0ULL});
            } else if (v != parent[uu]) {
                low[uu] = std::min(low[uu], disc[uv]);
            }
        } else {
            st.pop_back();
            const int p = parent[uu];
            if (p >= 0) {
                const std::size_t up = static_cast<std::size_t>(p);
                low[up] = std::min(low[up], low[uu]);
                if (parent[up] >= 0 && low[uu] >= disc[up]) {
                    is_art[up] = 1;
                }
            } else if (child_cnt[uu] > 1) {
                is_art[uu] = 1;
            }
        }
    }
}

// Purely structural, domain-independent Guarded Static-Graph Sliding-Token Boundary-Peeling
// Solver (v0.29 Pillar 1B). Detects 2-swap token/guard operators directly from Task operators'
// (del: {p_u, c_v}; add: {p_v, c_u}) bipartite structure without inspecting any predicate,
// action, or object names. Peels non-articulation boundary vertices and paired 2-vertex strip
// tails, finishes small cores by exact BFS, and concretely replays & verifies every step.
bool try_guarded_sliding_graph_peeling(const Task& task, ResourceGuard& guard,
                                       SearchResult& result) {
    if (task.goal_pos.size() < 4 || task.has_axioms() || task.goal_extra_cond >= 0 ||
        !task.goal_neg.empty() || task.operators.size() < 16 || task.num_facts <= 0) {
        return false;
    }
    const double now = guard.elapsed_sec();
    const double left = guard.time_limit_sec() < 0.0 ? 60.0 : (guard.time_limit_sec() - now);
    if (left < 0.1) return false;
    const double dl = now + std::min(5.0, std::max(0.05, left * 0.5));

    const int NF = task.num_facts;
    std::vector<std::uint8_t> ever_deleted(static_cast<std::size_t>(NF), 0);
    for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
        if ((oi & 8191ULL) == 0ULL) {
            guard.check_periodic(true);
            if (guard.elapsed_sec() >= dl) return false;
        }
        const auto& op = task.operators[oi];
        for (int d : op.del_effects) {
            if (d >= 0 && d < NF && !vec_contains_fact(op.add_effects, d)) {
                ever_deleted[static_cast<std::size_t>(d)] = 1;
            }
        }
        for (const auto& ce : op.cond_effects) {
            for (int d : ce.dels) {
                if (d >= 0 && d < NF && !vec_contains_fact(ce.adds, d) &&
                    !vec_contains_fact(op.add_effects, d)) {
                    ever_deleted[static_cast<std::size_t>(d)] = 1;
                }
            }
        }
    }

    struct RawSwapOp {
        int op_id = -1;
        int d0 = -1;
        int d1 = -1;
        int a0 = -1;
        int a1 = -1;
    };
    std::vector<RawSwapOp> swaps;
    swaps.reserve(std::min<std::size_t>(task.operators.size(), 32768ULL));
    std::vector<std::uint8_t> in_swaps(static_cast<std::size_t>(NF), 0);

    for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
        if ((oi & 8191ULL) == 0ULL) {
            guard.check_periodic(true);
            if (guard.elapsed_sec() >= dl) return false;
        }
        const auto& op = task.operators[oi];
        if (!op.neg_pre.empty() || op.extra_cond >= 0 || !op.cond_effects.empty()) continue;
        if (op.del_effects.size() < 2ULL || op.add_effects.size() < 2ULL) continue;
        int d0 = -1;
        int d1 = -1;
        int dc = 0;
        for (int d : op.del_effects) {
            if (d < 0 || d >= NF || vec_contains_fact(op.add_effects, d)) continue;
            if (d == d0 || d == d1) continue;
            if (dc == 0) d0 = d;
            else if (dc == 1) d1 = d;
            ++dc;
            if (dc > 2) break;
        }
        if (dc != 2) continue;
        if (!vec_contains_fact(op.pos_pre, d0) || !vec_contains_fact(op.pos_pre, d1)) continue;

        int a0 = -1;
        int a1 = -1;
        int ac = 0;
        for (int a : op.add_effects) {
            if (a < 0 || a >= NF || vec_contains_fact(op.pos_pre, a)) continue;
            if (a == a0 || a == a1) continue;
            if (ac == 0) a0 = a;
            else if (ac == 1) a1 = a;
            ++ac;
            if (ac > 2) break;
        }
        if (ac != 2) continue;
        if (a0 == d0 || a0 == d1 || a1 == d0 || a1 == d1) continue;

        bool pre_ok = true;
        for (int p : op.pos_pre) {
            if (p == d0 || p == d1) continue;
            if (p < 0 || p >= NF || !task.initial_state.test(p) ||
                ever_deleted[static_cast<std::size_t>(p)]) {
                pre_ok = false;
                break;
            }
        }
        if (!pre_ok) continue;

        swaps.push_back(RawSwapOp{static_cast<int>(oi), d0, d1, a0, a1});
        in_swaps[static_cast<std::size_t>(d0)] = 1;
        in_swaps[static_cast<std::size_t>(d1)] = 1;
        in_swaps[static_cast<std::size_t>(a0)] = 1;
        in_swaps[static_cast<std::size_t>(a1)] = 1;
    }
    if (swaps.size() < 16ULL) return false;

    std::vector<std::uint8_t> is_goal_fact(static_cast<std::size_t>(NF), 0);
    for (int g : task.goal_pos) {
        if (g < 0 || g >= NF) return false;
        is_goal_fact[static_cast<std::size_t>(g)] = 1;
        if (!in_swaps[static_cast<std::size_t>(g)]) {
            if (!task.initial_state.test(g) || ever_deleted[static_cast<std::size_t>(g)]) {
                return false;
            }
        }
    }

    // Build compact co-effect bipartite graph H_bip over facts in `in_swaps`:
    // edges (d0, d1) and (a0, a1) separate guard/clear facts C from token-position facts P.
    std::vector<int> fact_to_local(static_cast<std::size_t>(NF), -1);
    std::vector<int> local_to_fact;
    local_to_fact.reserve(std::min<std::size_t>(static_cast<std::size_t>(NF), 65536ULL));
    for (int f = 0; f < NF; ++f) {
        if (in_swaps[static_cast<std::size_t>(f)]) {
            fact_to_local[static_cast<std::size_t>(f)] = static_cast<int>(local_to_fact.size());
            local_to_fact.push_back(f);
        }
    }
    const int NL = static_cast<int>(local_to_fact.size());
    if (NL < 20) return false;

    std::vector<int> del_cnt(static_cast<std::size_t>(NL), 0);
    std::vector<std::array<int, 2>> common_add(static_cast<std::size_t>(NL), {-1, -1});
    std::vector<int> common_add_sz(static_cast<std::size_t>(NL), 0);
    std::vector<int> bip_deg(static_cast<std::size_t>(NL), 0);

    auto upd_ca = [&](int lf, int a0, int a1) {
        const std::size_t u = static_cast<std::size_t>(lf);
        if (++del_cnt[u] == 1) {
            common_add[u] = {a0, a1};
            common_add_sz[u] = 2;
        } else if (common_add_sz[u] > 0) {
            int nsz = 0;
            for (int k = 0; k < common_add_sz[u]; ++k) {
                const int cand = common_add[u][static_cast<std::size_t>(k)];
                if (cand == a0 || cand == a1) {
                    common_add[u][static_cast<std::size_t>(nsz++)] = cand;
                }
            }
            common_add_sz[u] = nsz;
        }
    };

    for (const auto& sw : swaps) {
        const int ld0 = fact_to_local[static_cast<std::size_t>(sw.d0)];
        const int ld1 = fact_to_local[static_cast<std::size_t>(sw.d1)];
        const int la0 = fact_to_local[static_cast<std::size_t>(sw.a0)];
        const int la1 = fact_to_local[static_cast<std::size_t>(sw.a1)];
        upd_ca(ld0, la0, la1);
        upd_ca(ld1, la0, la1);
        bip_deg[static_cast<std::size_t>(ld0)] += 1;
        bip_deg[static_cast<std::size_t>(ld1)] += 1;
        bip_deg[static_cast<std::size_t>(la0)] += 1;
        bip_deg[static_cast<std::size_t>(la1)] += 1;
    }

    // Flat CSR adjacency for H_bip (avoids vector-of-vector heap overhead on 22x22 puzzles).
    std::vector<int> bip_off(static_cast<std::size_t>(NL) + 1ULL, 0);
    for (int i = 0; i < NL; ++i) {
        bip_off[static_cast<std::size_t>(i) + 1ULL] =
            bip_off[static_cast<std::size_t>(i)] + bip_deg[static_cast<std::size_t>(i)];
    }
    std::vector<int> bip_adj(static_cast<std::size_t>(bip_off[static_cast<std::size_t>(NL)]));
    std::vector<int> bip_w = bip_off;
    for (const auto& sw : swaps) {
        const int ld0 = fact_to_local[static_cast<std::size_t>(sw.d0)];
        const int ld1 = fact_to_local[static_cast<std::size_t>(sw.d1)];
        const int la0 = fact_to_local[static_cast<std::size_t>(sw.a0)];
        const int la1 = fact_to_local[static_cast<std::size_t>(sw.a1)];
        bip_adj[static_cast<std::size_t>(bip_w[static_cast<std::size_t>(ld0)]++)] = ld1;
        bip_adj[static_cast<std::size_t>(bip_w[static_cast<std::size_t>(ld1)]++)] = ld0;
        bip_adj[static_cast<std::size_t>(bip_w[static_cast<std::size_t>(la0)]++)] = la1;
        bip_adj[static_cast<std::size_t>(bip_w[static_cast<std::size_t>(la1)]++)] = la0;
    }

    // 2-color every connected component of H_bip and orient C (cells) vs P (token-positions).
    std::vector<std::int8_t> color(static_cast<std::size_t>(NL), -1);
    std::vector<std::uint8_t> is_cell_local(static_cast<std::size_t>(NL), 0);
    std::vector<int> q;
    q.reserve(static_cast<std::size_t>(NL));
    for (int s = 0; s < NL; ++s) {
        if (color[static_cast<std::size_t>(s)] != -1) continue;
        q.clear();
        color[static_cast<std::size_t>(s)] = 0;
        q.push_back(s);
        for (std::size_t qi = 0; qi < q.size(); ++qi) {
            const int u = q[qi];
            const std::int8_t next_c = static_cast<std::int8_t>(1 - color[static_cast<std::size_t>(u)]);
            for (int e = bip_off[static_cast<std::size_t>(u)];
                 e < bip_off[static_cast<std::size_t>(u) + 1ULL]; ++e) {
                const int v = bip_adj[static_cast<std::size_t>(e)];
                const std::size_t uv = static_cast<std::size_t>(v);
                if (color[uv] == -1) {
                    color[uv] = next_c;
                    q.push_back(v);
                } else if (color[uv] != next_c) {
                    return false; // Odd cycle -> not a bipartite guard/token swap system.
                }
            }
        }
        int cnt[2] = {0, 0};
        int goal_cnt[2] = {0, 0};
        int init_cnt[2] = {0, 0};
        int ca_score[2] = {0, 0};
        for (int u : q) {
            const std::size_t uu = static_cast<std::size_t>(u);
            const int c = color[uu];
            ++cnt[c];
            const int f = local_to_fact[uu];
            if (is_goal_fact[static_cast<std::size_t>(f)]) ++goal_cnt[c];
            if (task.initial_state.test(f)) ++init_cnt[c];
            if (del_cnt[uu] >= 2 && common_add_sz[uu] == 1) {
                const int target_l = common_add[uu][0];
                if (target_l >= 0 && del_cnt[static_cast<std::size_t>(target_l)] > del_cnt[uu]) {
                    ++ca_score[c];
                }
            }
        }
        int cell_side = -1;
        if (cnt[0] != cnt[1]) {
            cell_side = (cnt[0] < cnt[1]) ? 0 : 1;
        } else if (ca_score[0] != ca_score[1]) {
            cell_side = (ca_score[0] < ca_score[1]) ? 0 : 1;
        } else if (goal_cnt[0] != goal_cnt[1]) {
            cell_side = (goal_cnt[0] < goal_cnt[1]) ? 0 : 1;
        } else if (init_cnt[0] != init_cnt[1]) {
            cell_side = (init_cnt[0] < init_cnt[1]) ? 0 : 1;
        } else {
            return false;
        }
        for (int u : q) {
            if (color[static_cast<std::size_t>(u)] == cell_side) {
                is_cell_local[static_cast<std::size_t>(u)] = 1;
            }
        }
    }

    // Assign compact cell IDs 0..V-1 and verify 1-to-1 cell assignment + token Union-Find on P.
    std::vector<int> local_to_cell(static_cast<std::size_t>(NL), -1);
    std::vector<int> cell_to_clear_fact;
    for (int l = 0; l < NL; ++l) {
        if (is_cell_local[static_cast<std::size_t>(l)]) {
            local_to_cell[static_cast<std::size_t>(l)] =
                static_cast<int>(cell_to_clear_fact.size());
            cell_to_clear_fact.push_back(local_to_fact[static_cast<std::size_t>(l)]);
        }
    }
    const int V = static_cast<int>(cell_to_clear_fact.size());
    if (V < 9 || V > 2500) return false;

    std::vector<int> p_cell(static_cast<std::size_t>(NL), -1);
    std::vector<int> uf(static_cast<std::size_t>(NL));
    for (int i = 0; i < NL; ++i) uf[static_cast<std::size_t>(i)] = i;
    auto uf_find = [&](int x) {
        while (uf[static_cast<std::size_t>(x)] != x) {
            uf[static_cast<std::size_t>(x)] =
                uf[static_cast<std::size_t>(uf[static_cast<std::size_t>(x)])];
            x = uf[static_cast<std::size_t>(x)];
        }
        return x;
    };
    auto uf_unite = [&](int a, int b) {
        a = uf_find(a);
        b = uf_find(b);
        if (a != b) uf[static_cast<std::size_t>(b)] = a;
    };

    struct DecodedSwap {
        int op_id = -1;
        int lp_from = -1;
        int u = -1;
        int v = -1;
    };
    std::vector<DecodedSwap> decoded;
    decoded.reserve(swaps.size());

    for (const auto& sw : swaps) {
        const int ld0 = fact_to_local[static_cast<std::size_t>(sw.d0)];
        const int ld1 = fact_to_local[static_cast<std::size_t>(sw.d1)];
        const int la0 = fact_to_local[static_cast<std::size_t>(sw.a0)];
        const int la1 = fact_to_local[static_cast<std::size_t>(sw.a1)];
        const bool cd0 = is_cell_local[static_cast<std::size_t>(ld0)] != 0;
        const bool cd1 = is_cell_local[static_cast<std::size_t>(ld1)] != 0;
        const bool ca0 = is_cell_local[static_cast<std::size_t>(la0)] != 0;
        const bool ca1 = is_cell_local[static_cast<std::size_t>(la1)] != 0;
        if (cd0 == cd1 || ca0 == ca1) return false;

        const int lp_u = cd0 ? ld1 : ld0;
        const int lc_v = cd0 ? ld0 : ld1;
        const int lp_v = ca0 ? la1 : la0;
        const int lc_u = ca0 ? la0 : la1;
        const int u = local_to_cell[static_cast<std::size_t>(lc_u)];
        const int v = local_to_cell[static_cast<std::size_t>(lc_v)];
        if (u < 0 || v < 0 || u == v) return false;

        int& cu = p_cell[static_cast<std::size_t>(lp_u)];
        if (cu == -1) cu = u;
        else if (cu != u) return false;

        int& cv = p_cell[static_cast<std::size_t>(lp_v)];
        if (cv == -1) cv = v;
        else if (cv != v) return false;

        uf_unite(lp_u, lp_v);
        decoded.push_back(DecodedSwap{sw.op_id, lp_u, u, v});
    }

    // Assign token IDs 0..T-1 to connected components of P.
    std::vector<int> root_to_tok(static_cast<std::size_t>(NL), -1);
    std::vector<int> local_to_tok(static_cast<std::size_t>(NL), -1);
    int T = 0;
    for (int l = 0; l < NL; ++l) {
        if (is_cell_local[static_cast<std::size_t>(l)]) continue;
        if (p_cell[static_cast<std::size_t>(l)] < 0) return false;
        const int r = uf_find(l);
        if (root_to_tok[static_cast<std::size_t>(r)] < 0) {
            root_to_tok[static_cast<std::size_t>(r)] = T++;
        }
        local_to_tok[static_cast<std::size_t>(l)] = root_to_tok[static_cast<std::size_t>(r)];
    }
    if (T < 4 || T >= V) return false;

    // Verify exact initial-state token/blank occupancy invariant.
    std::vector<int> tok_pos(static_cast<std::size_t>(T), -1);
    std::vector<int> cell_tok(static_cast<std::size_t>(V), -1);
    std::vector<std::uint8_t> init_clear(static_cast<std::size_t>(V), 0);
    for (int u = 0; u < V; ++u) {
        if (task.initial_state.test(cell_to_clear_fact[static_cast<std::size_t>(u)])) {
            init_clear[static_cast<std::size_t>(u)] = 1;
        }
    }
    for (int l = 0; l < NL; ++l) {
        if (is_cell_local[static_cast<std::size_t>(l)]) continue;
        if (!task.initial_state.test(local_to_fact[static_cast<std::size_t>(l)])) continue;
        const int t = local_to_tok[static_cast<std::size_t>(l)];
        const int u = p_cell[static_cast<std::size_t>(l)];
        if (tok_pos[static_cast<std::size_t>(t)] != -1 ||
            cell_tok[static_cast<std::size_t>(u)] != -1 ||
            init_clear[static_cast<std::size_t>(u)]) {
            return false;
        }
        tok_pos[static_cast<std::size_t>(t)] = u;
        cell_tok[static_cast<std::size_t>(u)] = t;
    }
    int num_blanks = 0;
    for (int t = 0; t < T; ++t) {
        if (tok_pos[static_cast<std::size_t>(t)] < 0) return false;
    }
    for (int u = 0; u < V; ++u) {
        const bool has_tok = (cell_tok[static_cast<std::size_t>(u)] >= 0);
        const bool is_clr = (init_clear[static_cast<std::size_t>(u)] != 0);
        if (has_tok == is_clr) return false;
        if (is_clr) ++num_blanks;
    }
    if (num_blanks < 1) return false;

    // Extract directed edge index and flat operator lookup dir_op[t * D + deid].
    std::vector<std::uint32_t> raw_edges;
    raw_edges.reserve(decoded.size() / static_cast<std::size_t>(std::max(1, T)) + 64ULL);
    auto pack_uv = [](int u, int v) noexcept -> std::uint32_t {
        return (static_cast<std::uint32_t>(u) << 16) | static_cast<std::uint32_t>(v);
    };
    for (const auto& ds : decoded) {
        raw_edges.push_back(pack_uv(ds.u, ds.v));
    }
    std::sort(raw_edges.begin(), raw_edges.end());
    raw_edges.erase(std::unique(raw_edges.begin(), raw_edges.end()), raw_edges.end());
    const std::size_t D = raw_edges.size();
    if (D == 0ULL || static_cast<std::uint64_t>(T) * static_cast<std::uint64_t>(D) > 25000000ULL) {
        return false;
    }
    std::vector<int> dir_op(static_cast<std::size_t>(T) * D, -1);
    for (const auto& ds : decoded) {
        const std::uint32_t key = pack_uv(ds.u, ds.v);
        auto it = std::lower_bound(raw_edges.begin(), raw_edges.end(), key);
        const std::size_t deid = static_cast<std::size_t>(it - raw_edges.begin());
        const int t = local_to_tok[static_cast<std::size_t>(ds.lp_from)];
        int& slot = dir_op[static_cast<std::size_t>(t) * D + deid];
        if (slot < 0 ||
            task.operators[static_cast<std::size_t>(ds.op_id)].cost <
                task.operators[static_cast<std::size_t>(slot)].cost) {
            slot = ds.op_id;
        }
    }

    // Build verified undirected adjacency graph G=(V,E) where ALL tokens can traverse both ways.
    std::vector<std::vector<int>> adj(static_cast<std::size_t>(V));
    std::vector<std::vector<int>> adj_deid(static_cast<std::size_t>(V));
    for (std::size_t deid = 0; deid < D; ++deid) {
        const int u = static_cast<int>(raw_edges[deid] >> 16);
        const int v = static_cast<int>(raw_edges[deid] & 0xffffU);
        const std::uint32_t rev_key = pack_uv(v, u);
        auto rit = std::lower_bound(raw_edges.begin(), raw_edges.end(), rev_key);
        if (rit == raw_edges.end() || *rit != rev_key) continue;
        const std::size_t rev_deid = static_cast<std::size_t>(rit - raw_edges.begin());
        bool all_toks = true;
        for (int t = 0; t < T; ++t) {
            if (dir_op[static_cast<std::size_t>(t) * D + deid] < 0 ||
                dir_op[static_cast<std::size_t>(t) * D + rev_deid] < 0) {
                all_toks = false;
                break;
            }
        }
        if (all_toks) {
            adj[static_cast<std::size_t>(u)].push_back(v);
            adj_deid[static_cast<std::size_t>(u)].push_back(static_cast<int>(deid));
        }
    }
    auto find_deid = [&](int u, int v) noexcept -> int {
        const auto& nb = adj[static_cast<std::size_t>(u)];
        for (std::size_t i = 0; i < nb.size(); ++i) {
            if (nb[i] == v) return adj_deid[static_cast<std::size_t>(u)][i];
        }
        return -1;
    };

    // Extract goals.
    std::vector<int> goal_tok(static_cast<std::size_t>(V), -1);
    std::vector<std::uint8_t> goal_blank(static_cast<std::size_t>(V), 0);
    std::vector<int> tok_goal_cell(static_cast<std::size_t>(T), -1);
    int num_tok_goals = 0;
    for (int g : task.goal_pos) {
        const int lg = fact_to_local[static_cast<std::size_t>(g)];
        if (lg < 0) continue; // Static already-true goal.
        if (is_cell_local[static_cast<std::size_t>(lg)]) {
            const int u = local_to_cell[static_cast<std::size_t>(lg)];
            if (goal_tok[static_cast<std::size_t>(u)] >= 0) return false;
            goal_blank[static_cast<std::size_t>(u)] = 1;
        } else {
            const int t = local_to_tok[static_cast<std::size_t>(lg)];
            const int u = p_cell[static_cast<std::size_t>(lg)];
            if (goal_blank[static_cast<std::size_t>(u)]) return false;
            if (goal_tok[static_cast<std::size_t>(u)] >= 0 &&
                goal_tok[static_cast<std::size_t>(u)] != t) {
                return false;
            }
            if (tok_goal_cell[static_cast<std::size_t>(t)] >= 0 &&
                tok_goal_cell[static_cast<std::size_t>(t)] != u) {
                return false;
            }
            if (goal_tok[static_cast<std::size_t>(u)] < 0) {
                goal_tok[static_cast<std::size_t>(u)] = t;
                tok_goal_cell[static_cast<std::size_t>(t)] = u;
                ++num_tok_goals;
            }
        }
    }
    if (num_tok_goals < 4) return false;

    // Boundary-peeling solver state.
    const std::size_t max_plan_len =
        std::max<std::size_t>(60000ULL, static_cast<std::size_t>(V) * static_cast<std::size_t>(V) * 4ULL);
    std::vector<int> plan_ops;
    plan_ops.reserve(static_cast<std::size_t>(V) * 32ULL);
    std::vector<std::uint8_t> locked(static_cast<std::size_t>(V), 0);

    auto do_slide = [&](int from_u, int to_v) -> bool {
        if (plan_ops.size() >= max_plan_len) return false;
        if (from_u < 0 || from_u >= V || to_v < 0 || to_v >= V) return false;
        if (locked[static_cast<std::size_t>(from_u)] || locked[static_cast<std::size_t>(to_v)]) {
            return false;
        }
        const int t = cell_tok[static_cast<std::size_t>(from_u)];
        if (t < 0 || cell_tok[static_cast<std::size_t>(to_v)] != -1) return false;
        const int deid = find_deid(from_u, to_v);
        if (deid < 0) return false;
        const int op_id = dir_op[static_cast<std::size_t>(t) * D + static_cast<std::size_t>(deid)];
        if (op_id < 0) return false;
        plan_ops.push_back(op_id);
        tok_pos[static_cast<std::size_t>(t)] = to_v;
        cell_tok[static_cast<std::size_t>(to_v)] = t;
        cell_tok[static_cast<std::size_t>(from_u)] = -1;
        return true;
    };

    auto all_goals_satisfied = [&]() noexcept -> bool {
        for (int u = 0; u < V; ++u) {
            const std::size_t uu = static_cast<std::size_t>(u);
            if (goal_tok[uu] >= 0 && cell_tok[uu] != goal_tok[uu]) return false;
            if (goal_blank[uu] && cell_tok[uu] != -1) return false;
        }
        return true;
    };

    std::vector<int> bfs_par(static_cast<std::size_t>(V), -1);
    std::vector<int> bfs_dist(static_cast<std::size_t>(V), -1);
    std::vector<int> bfs_q;
    bfs_q.reserve(static_cast<std::size_t>(V));

    auto route_blank_to = [&](int dest, int avoid1, int avoid2 = -1) -> bool {
        if (cell_tok[static_cast<std::size_t>(dest)] == -1) return true;
        if (locked[static_cast<std::size_t>(dest)] || dest == avoid1 || dest == avoid2) {
            return false;
        }
        std::fill(bfs_par.begin(), bfs_par.end(), -2);
        bfs_q.clear();
        for (int u = 0; u < V; ++u) {
            if (!locked[static_cast<std::size_t>(u)] && cell_tok[static_cast<std::size_t>(u)] == -1 &&
                u != avoid1 && u != avoid2) {
                bfs_par[static_cast<std::size_t>(u)] = -1;
                bfs_q.push_back(u);
            }
        }
        bool found = false;
        for (std::size_t qi = 0; qi < bfs_q.size(); ++qi) {
            const int u = bfs_q[qi];
            if (u == dest) {
                found = true;
                break;
            }
            for (int nb : adj[static_cast<std::size_t>(u)]) {
                const std::size_t unb = static_cast<std::size_t>(nb);
                if (locked[unb] || nb == avoid1 || nb == avoid2 || bfs_par[unb] != -2) continue;
                bfs_par[unb] = u;
                bfs_q.push_back(nb);
            }
        }
        if (!found) return false;
        std::vector<int> path;
        for (int cur = dest; cur != -1; cur = bfs_par[static_cast<std::size_t>(cur)]) {
            path.push_back(cur);
        }
        std::reverse(path.begin(), path.end());
        for (std::size_t i = 0; i + 1ULL < path.size(); ++i) {
            if (!do_slide(path[i + 1ULL], path[i])) return false;
        }
        return cell_tok[static_cast<std::size_t>(dest)] == -1;
    };

    auto move_tile_to = [&](int t, int dest, int extra_lock = -1) -> bool {
        const int src = tok_pos[static_cast<std::size_t>(t)];
        if (src == dest) return true;
        if (locked[static_cast<std::size_t>(dest)] || dest == extra_lock) return false;
        std::fill(bfs_par.begin(), bfs_par.end(), -2);
        bfs_q.clear();
        bfs_par[static_cast<std::size_t>(src)] = -1;
        bfs_q.push_back(src);
        bool found = false;
        for (std::size_t qi = 0; qi < bfs_q.size(); ++qi) {
            const int u = bfs_q[qi];
            if (u == dest) {
                found = true;
                break;
            }
            for (int nb : adj[static_cast<std::size_t>(u)]) {
                const std::size_t unb = static_cast<std::size_t>(nb);
                if (locked[unb] || nb == extra_lock || bfs_par[unb] != -2) continue;
                bfs_par[unb] = u;
                bfs_q.push_back(nb);
            }
        }
        if (!found) return false;
        std::vector<int> path;
        for (int cur = dest; cur != -1; cur = bfs_par[static_cast<std::size_t>(cur)]) {
            path.push_back(cur);
        }
        std::reverse(path.begin(), path.end());
        for (std::size_t i = 0; i + 1ULL < path.size(); ++i) {
            const int cur_u = path[i];
            const int nxt_u = path[i + 1ULL];
            if (!route_blank_to(nxt_u, cur_u, extra_lock)) return false;
            if (!do_slide(cur_u, nxt_u)) return false;
        }
        return tok_pos[static_cast<std::size_t>(t)] == dest;
    };

    auto solve_pair_local_bfs = [&](int u, int t1, int w, int t2, int b0,
                                    int k_target, const std::vector<std::uint8_t>& forbid) -> bool {
        if (tok_pos[static_cast<std::size_t>(t1)] == u &&
            tok_pos[static_cast<std::size_t>(t2)] == w) {
            return true;
        }
        const int p1_start = tok_pos[static_cast<std::size_t>(t1)];
        const int p2_start = tok_pos[static_cast<std::size_t>(t2)];
        if (forbid[static_cast<std::size_t>(u)] || forbid[static_cast<std::size_t>(w)] ||
            forbid[static_cast<std::size_t>(p1_start)] ||
            forbid[static_cast<std::size_t>(p2_start)] || forbid[static_cast<std::size_t>(b0)]) {
            return false;
        }
        // Build connected local patch N_local by BFS from {u, w} inside H \ forbid.
        std::vector<int> g2l(static_cast<std::size_t>(V), -1);
        std::vector<int> l2g;
        l2g.reserve(static_cast<std::size_t>(std::min(V, 32)));
        auto push_v = [&](int x) {
            if (g2l[static_cast<std::size_t>(x)] < 0 && !forbid[static_cast<std::size_t>(x)]) {
                g2l[static_cast<std::size_t>(x)] = static_cast<int>(l2g.size());
                l2g.push_back(x);
            }
        };
        push_v(u);
        push_v(w);
        const int k_hard = std::min(32, std::max(k_target, 14));
        for (std::size_t qi = 0; qi < l2g.size(); ++qi) {
            const bool have_all =
                g2l[static_cast<std::size_t>(p1_start)] >= 0 &&
                g2l[static_cast<std::size_t>(p2_start)] >= 0 &&
                g2l[static_cast<std::size_t>(b0)] >= 0;
            if (have_all && static_cast<int>(l2g.size()) >= k_target) break;
            if (static_cast<int>(l2g.size()) >= k_hard) break;
            const int x = l2g[qi];
            for (int nb : adj[static_cast<std::size_t>(x)]) {
                if (!locked[static_cast<std::size_t>(nb)] && !forbid[static_cast<std::size_t>(nb)] &&
                    g2l[static_cast<std::size_t>(nb)] < 0) {
                    push_v(nb);
                    if (static_cast<int>(l2g.size()) >= k_hard) break;
                }
            }
        }
        const int lu = g2l[static_cast<std::size_t>(u)];
        const int lw = g2l[static_cast<std::size_t>(w)];
        const int lp1 = g2l[static_cast<std::size_t>(p1_start)];
        const int lp2 = g2l[static_cast<std::size_t>(p2_start)];
        const int lb0 = g2l[static_cast<std::size_t>(b0)];
        if (lu < 0 || lw < 0 || lp1 < 0 || lp2 < 0 || lb0 < 0) return false;

        const int K = static_cast<int>(l2g.size());
        std::vector<std::vector<int>> ladj(static_cast<std::size_t>(K));
        for (int i = 0; i < K; ++i) {
            for (int nb : adj[static_cast<std::size_t>(l2g[static_cast<std::size_t>(i)])]) {
                const int j = g2l[static_cast<std::size_t>(nb)];
                if (j >= 0) ladj[static_cast<std::size_t>(i)].push_back(j);
            }
        }
        const int n_states = K * K * K;
        std::vector<int> par(static_cast<std::size_t>(n_states), -2);
        std::vector<std::int8_t> step_nb(static_cast<std::size_t>(n_states), -1);
        std::vector<int> sq;
        sq.reserve(static_cast<std::size_t>(std::min(n_states, 24000)));
        const int start_key = (lp1 * K + lp2) * K + lb0;
        par[static_cast<std::size_t>(start_key)] = -1;
        sq.push_back(start_key);

        int goal_key = -1;
        int exps = 0;
        for (std::size_t qi = 0; qi < sq.size() && exps < 20000; ++qi) {
            if ((exps & 1023) == 0 && guard.elapsed_sec() >= dl) return false;
            ++exps;
            const int key = sq[qi];
            const int lb = key % K;
            const int rem = key / K;
            const int p2 = rem % K;
            const int p1 = rem / K;
            if (p1 == lu && p2 == lw) {
                goal_key = key;
                break;
            }
            for (int nb : ladj[static_cast<std::size_t>(lb)]) {
                const int np1 = (nb == p1) ? lb : p1;
                const int np2 = (nb == p2) ? lb : p2;
                const int nkey = (np1 * K + np2) * K + nb;
                if (par[static_cast<std::size_t>(nkey)] == -2) {
                    par[static_cast<std::size_t>(nkey)] = key;
                    step_nb[static_cast<std::size_t>(nkey)] = static_cast<std::int8_t>(nb);
                    sq.push_back(nkey);
                    if (np1 == lu && np2 == lw) {
                        goal_key = nkey;
                        break;
                    }
                }
            }
            if (goal_key >= 0) break;
        }
        if (goal_key < 0) return false;

        std::vector<int> blank_seq;
        for (int cur = goal_key; cur != start_key; cur = par[static_cast<std::size_t>(cur)]) {
            blank_seq.push_back(l2g[static_cast<std::size_t>(step_nb[static_cast<std::size_t>(cur)])]);
        }
        blank_seq.push_back(b0);
        std::reverse(blank_seq.begin(), blank_seq.end());
        for (std::size_t i = 0; i + 1ULL < blank_seq.size(); ++i) {
            if (!do_slide(blank_seq[i + 1ULL], blank_seq[i])) return false;
        }
        return tok_pos[static_cast<std::size_t>(t1)] == u &&
               tok_pos[static_cast<std::size_t>(t2)] == w;
    };

    auto solve_pair_astar = [&](int u, int t1, int w, int t2, int b0,
                                const std::vector<std::uint8_t>& forbid) -> bool {
        auto bfs_from = [&](int src, std::vector<int>& out_d) {
            out_d.assign(static_cast<std::size_t>(V), V + 1);
            bfs_q.clear();
            if (!locked[static_cast<std::size_t>(src)] && !forbid[static_cast<std::size_t>(src)]) {
                out_d[static_cast<std::size_t>(src)] = 0;
                bfs_q.push_back(src);
            }
            for (std::size_t qi = 0; qi < bfs_q.size(); ++qi) {
                const int x = bfs_q[qi];
                const int d = out_d[static_cast<std::size_t>(x)] + 1;
                for (int nb : adj[static_cast<std::size_t>(x)]) {
                    const std::size_t unb = static_cast<std::size_t>(nb);
                    if (!locked[unb] && !forbid[unb] && out_d[unb] > d) {
                        out_d[unb] = d;
                        bfs_q.push_back(nb);
                    }
                }
            }
        };
        std::vector<int> du, dw;
        bfs_from(u, du);
        bfs_from(w, dw);

        auto pack_st = [](int p1, int p2, int b) noexcept -> std::uint64_t {
            return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(p1)) << 32) |
                   (static_cast<std::uint64_t>(static_cast<std::uint32_t>(p2)) << 16) |
                   static_cast<std::uint64_t>(static_cast<std::uint32_t>(b));
        };
        struct PQItem {
            int f = 0;
            int g = 0;
            std::uint64_t key = 0;
            bool operator>(const PQItem& o) const noexcept {
                return std::tie(f, g, key) > std::tie(o.f, o.g, o.key);
            }
        };
        std::priority_queue<PQItem, std::vector<PQItem>, std::greater<PQItem>> pq;
        std::unordered_map<std::uint64_t, std::pair<std::uint64_t, int>> par;
        std::unordered_map<std::uint64_t, int> best_g;
        par.reserve(4096);
        best_g.reserve(4096);

        const int p1_0 = tok_pos[static_cast<std::size_t>(t1)];
        const int p2_0 = tok_pos[static_cast<std::size_t>(t2)];
        const std::uint64_t skey = pack_st(p1_0, p2_0, b0);
        const int h0 = 3 * (du[static_cast<std::size_t>(p1_0)] + dw[static_cast<std::size_t>(p2_0)]);
        pq.push(PQItem{h0, 0, skey});
        best_g[skey] = 0;
        par[skey] = {skey, -1};

        std::uint64_t goal_key = 0;
        bool found = false;
        int exps = 0;
        while (!pq.empty() && exps < 20000) {
            if ((exps & 511) == 0 && guard.elapsed_sec() >= dl) return false;
            const auto cur = pq.top();
            pq.pop();
            auto git = best_g.find(cur.key);
            if (git == best_g.end() || cur.g > git->second) continue;
            ++exps;
            const int p1 = static_cast<int>(cur.key >> 32);
            const int p2 = static_cast<int>((cur.key >> 16) & 0xffffULL);
            const int lb = static_cast<int>(cur.key & 0xffffULL);
            if (p1 == u && p2 == w) {
                goal_key = cur.key;
                found = true;
                break;
            }
            for (int nb : adj[static_cast<std::size_t>(lb)]) {
                const std::size_t unb = static_cast<std::size_t>(nb);
                if (locked[unb] || forbid[unb]) continue;
                const int np1 = (nb == p1) ? lb : p1;
                const int np2 = (nb == p2) ? lb : p2;
                const std::uint64_t nkey = pack_st(np1, np2, nb);
                const int ng = cur.g + 1;
                auto it = best_g.find(nkey);
                if (it != best_g.end() && it->second <= ng) continue;
                best_g[nkey] = ng;
                par[nkey] = {cur.key, nb};
                const int nh =
                    3 * (du[static_cast<std::size_t>(np1)] + dw[static_cast<std::size_t>(np2)]);
                pq.push(PQItem{ng + nh, ng, nkey});
            }
        }
        if (!found) return false;
        std::vector<int> blank_seq;
        for (std::uint64_t cur = goal_key; cur != skey; cur = par[cur].first) {
            blank_seq.push_back(par[cur].second);
        }
        blank_seq.push_back(b0);
        std::reverse(blank_seq.begin(), blank_seq.end());
        for (std::size_t i = 0; i + 1ULL < blank_seq.size(); ++i) {
            if (!do_slide(blank_seq[i + 1ULL], blank_seq[i])) return false;
        }
        return tok_pos[static_cast<std::size_t>(t1)] == u &&
               tok_pos[static_cast<std::size_t>(t2)] == w;
    };

    auto solve_pair = [&](int u, int t1, int w, int t2) -> bool {
        if (tok_pos[static_cast<std::size_t>(t1)] == u &&
            tok_pos[static_cast<std::size_t>(t2)] == w) {
            return true;
        }
        // Compute BFS distances from {u, w} in H.
        std::fill(bfs_dist.begin(), bfs_dist.end(), V + 1);
        bfs_q.clear();
        bfs_dist[static_cast<std::size_t>(u)] = 0;
        bfs_dist[static_cast<std::size_t>(w)] = 0;
        bfs_q.push_back(u);
        bfs_q.push_back(w);
        for (std::size_t qi = 0; qi < bfs_q.size(); ++qi) {
            const int x = bfs_q[qi];
            const int d = bfs_dist[static_cast<std::size_t>(x)] + 1;
            for (int nb : adj[static_cast<std::size_t>(x)]) {
                const std::size_t unb = static_cast<std::size_t>(nb);
                if (!locked[unb] && bfs_dist[unb] > d) {
                    bfs_dist[unb] = d;
                    bfs_q.push_back(nb);
                }
            }
        }
        // Stage t1 close to {u, w}.
        if (bfs_dist[static_cast<std::size_t>(tok_pos[static_cast<std::size_t>(t1)])] > 2) {
            if (!move_tile_to(t1, w) && !move_tile_to(t1, u)) return false;
        }
        // Stage t2 close to {u, w} while preserving t1 nearby.
        if (bfs_dist[static_cast<std::size_t>(tok_pos[static_cast<std::size_t>(t2)])] > 2) {
            const int p1 = tok_pos[static_cast<std::size_t>(t1)];
            int s2 = -1;
            int best_d = V + 1;
            for (int x = 0; x < V; ++x) {
                if (locked[static_cast<std::size_t>(x)] || x == p1) continue;
                const int dx = bfs_dist[static_cast<std::size_t>(x)];
                if (dx >= 1 && dx < best_d) {
                    best_d = dx;
                    s2 = x;
                }
            }
            if (s2 < 0) s2 = (p1 == w) ? u : w;
            if (!move_tile_to(t2, s2, p1)) {
                if (!move_tile_to(t2, s2, -1)) return false;
                if (bfs_dist[static_cast<std::size_t>(tok_pos[static_cast<std::size_t>(t1)])] > 3) {
                    const int p2 = tok_pos[static_cast<std::size_t>(t2)];
                    const int s1 = (p2 == w) ? u : w;
                    if (!move_tile_to(t1, s1, p2) && !move_tile_to(t1, s1, -1)) return false;
                }
            }
        }
        // Stage nearest blank within distance <= 3 of {u, w}.
        auto nearest_blank = [&]() -> int {
            int best_b = -1;
            int best_d = V + 1;
            for (int x = 0; x < V; ++x) {
                if (!locked[static_cast<std::size_t>(x)] &&
                    cell_tok[static_cast<std::size_t>(x)] == -1 &&
                    bfs_dist[static_cast<std::size_t>(x)] < best_d) {
                    best_d = bfs_dist[static_cast<std::size_t>(x)];
                    best_b = x;
                }
            }
            return best_b;
        };
        int b0 = nearest_blank();
        if (b0 < 0) return false;
        if (bfs_dist[static_cast<std::size_t>(b0)] > 3) {
            const int p1 = tok_pos[static_cast<std::size_t>(t1)];
            const int p2 = tok_pos[static_cast<std::size_t>(t2)];
            int sb = -1;
            int best_d = V + 1;
            for (int x = 0; x < V; ++x) {
                if (locked[static_cast<std::size_t>(x)] || x == p1 || x == p2) continue;
                const int dx = bfs_dist[static_cast<std::size_t>(x)];
                if (dx <= 2 && dx < best_d) {
                    best_d = dx;
                    sb = x;
                }
            }
            if (sb >= 0) {
                if (!route_blank_to(sb, p1, p2)) {
                    (void)route_blank_to(sb, -1, -1);
                }
            }
            b0 = nearest_blank();
            if (b0 < 0) return false;
        }

        // For multi-blank instances, vacate any secondary blank from {u, w} and exclude it from
        // the single-active-blank local maneuver.
        std::vector<std::uint8_t> forbid(static_cast<std::size_t>(V), 0);
        if (num_blanks > 1) {
            for (int x : {u, w}) {
                if (x != b0 && cell_tok[static_cast<std::size_t>(x)] == -1) {
                    for (int nb : adj[static_cast<std::size_t>(x)]) {
                        if (!locked[static_cast<std::size_t>(nb)] &&
                            cell_tok[static_cast<std::size_t>(nb)] >= 0) {
                            (void)do_slide(nb, x);
                            break;
                        }
                    }
                }
            }
            b0 = nearest_blank();
            if (b0 < 0) return false;
            for (int x = 0; x < V; ++x) {
                if (!locked[static_cast<std::size_t>(x)] &&
                    cell_tok[static_cast<std::size_t>(x)] == -1 && x != b0) {
                    forbid[static_cast<std::size_t>(x)] = 1;
                }
            }
        }

        if (solve_pair_local_bfs(u, t1, w, t2, b0, 14, forbid)) return true;
        if (solve_pair_local_bfs(u, t1, w, t2, b0, 28, forbid)) return true;
        return solve_pair_astar(u, t1, w, t2, b0, forbid);
    };

    auto solve_core_bfs = [&]() -> bool {
        std::vector<int> h_verts;
        std::vector<int> g2h(static_cast<std::size_t>(V), -1);
        for (int u = 0; u < V; ++u) {
            if (!locked[static_cast<std::size_t>(u)]) {
                g2h[static_cast<std::size_t>(u)] = static_cast<int>(h_verts.size());
                h_verts.push_back(u);
            }
        }
        const int K = static_cast<int>(h_verts.size());
        if (K == 0) return all_goals_satisfied();
        if (K > 8) return false;

        std::vector<std::vector<int>> hadj(static_cast<std::size_t>(K));
        for (int i = 0; i < K; ++i) {
            for (int nb : adj[static_cast<std::size_t>(h_verts[static_cast<std::size_t>(i)])]) {
                const int j = g2h[static_cast<std::size_t>(nb)];
                if (j >= 0) hadj[static_cast<std::size_t>(i)].push_back(j);
            }
        }

        std::unordered_map<int, int> tok2loc;
        int next_loc_t = 0;
        std::uint32_t start_code = 0U;
        for (int i = 0; i < K; ++i) {
            const int t = cell_tok[static_cast<std::size_t>(h_verts[static_cast<std::size_t>(i)])];
            std::uint32_t nib = 15U;
            if (t >= 0) {
                const int lt = next_loc_t++;
                tok2loc[t] = lt;
                nib = static_cast<std::uint32_t>(lt);
            }
            start_code |= (nib << static_cast<unsigned int>(4 * i));
        }

        std::array<int, 8> want{};
        want.fill(-2); // -2 = don't care, -1 = blank, >=0 = specific local token
        for (int i = 0; i < K; ++i) {
            const int gu = h_verts[static_cast<std::size_t>(i)];
            const int gt = goal_tok[static_cast<std::size_t>(gu)];
            if (gt >= 0) {
                auto it = tok2loc.find(gt);
                if (it == tok2loc.end()) return false;
                want[static_cast<std::size_t>(i)] = it->second;
            } else if (goal_blank[static_cast<std::size_t>(gu)]) {
                want[static_cast<std::size_t>(i)] = -1;
            }
        }

        auto is_core_goal = [&](std::uint32_t code) noexcept -> bool {
            for (int i = 0; i < K; ++i) {
                const int wv = want[static_cast<std::size_t>(i)];
                if (wv == -2) continue;
                const int nib = static_cast<int>((code >> static_cast<unsigned int>(4 * i)) & 15U);
                if (wv == -1) {
                    if (nib != 15) return false;
                } else if (nib != wv) {
                    return false;
                }
            }
            return true;
        };
        if (is_core_goal(start_code)) return true;

        std::unordered_map<std::uint32_t, std::pair<std::uint32_t, std::uint16_t>> par;
        par.reserve(1024);
        std::vector<std::uint32_t> sq;
        sq.reserve(1024);
        par[start_code] = {start_code, 0U};
        sq.push_back(start_code);

        std::uint32_t goal_code = 0U;
        bool found = false;
        int exps = 0;
        for (std::size_t qi = 0; qi < sq.size() && exps < 50000; ++qi) {
            if ((exps & 1023) == 0 && guard.elapsed_sec() >= dl) return false;
            ++exps;
            const std::uint32_t code = sq[qi];
            for (int bi = 0; bi < K; ++bi) {
                const std::uint32_t bnib = (code >> static_cast<unsigned int>(4 * bi)) & 15U;
                if (bnib != 15U) continue;
                for (int ni : hadj[static_cast<std::size_t>(bi)]) {
                    const std::uint32_t nnib = (code >> static_cast<unsigned int>(4 * ni)) & 15U;
                    if (nnib == 15U) continue;
                    std::uint32_t ncode = code;
                    ncode &= ~(15U << static_cast<unsigned int>(4 * bi));
                    ncode |= (nnib << static_cast<unsigned int>(4 * bi));
                    ncode &= ~(15U << static_cast<unsigned int>(4 * ni));
                    ncode |= (15U << static_cast<unsigned int>(4 * ni));
                    if (par.find(ncode) == par.end()) {
                        const std::uint16_t mv =
                            static_cast<std::uint16_t>((ni << 4) | bi); // move tile from ni -> bi
                        par[ncode] = {code, mv};
                        if (is_core_goal(ncode)) {
                            goal_code = ncode;
                            found = true;
                            break;
                        }
                        sq.push_back(ncode);
                    }
                }
                if (found) break;
            }
            if (found) break;
        }
        if (!found) return false;
        std::vector<std::pair<int, int>> moves;
        for (std::uint32_t cur = goal_code; cur != start_code;) {
            const auto [prev, mv] = par[cur];
            moves.emplace_back(h_verts[static_cast<std::size_t>(mv >> 4)],
                               h_verts[static_cast<std::size_t>(mv & 15)]);
            cur = prev;
        }
        std::reverse(moves.begin(), moves.end());
        for (const auto& [fu, tv] : moves) {
            if (!do_slide(fu, tv)) return false;
        }
        return all_goals_satisfied();
    };

    // Helper to test connectivity, deg<=1 creation, and articulation creation of H \ {skip1, skip2}.
    std::vector<std::uint8_t> tmp_active(static_cast<std::size_t>(V), 0);
    std::vector<std::uint8_t> tmp_art;
    auto inspect_after_removal = [&](int skip1, int skip2, int unlocked_cnt, bool& out_conn,
                                     bool& out_has_deg1, bool& out_has_art) {
        const int expect = unlocked_cnt - (skip1 >= 0 ? 1 : 0) - (skip2 >= 0 ? 1 : 0);
        if (expect <= 0) {
            out_conn = true;
            out_has_deg1 = false;
            out_has_art = false;
            return;
        }
        int start_v = -1;
        for (int x = 0; x < V; ++x) {
            const bool act = !locked[static_cast<std::size_t>(x)] && x != skip1 && x != skip2;
            tmp_active[static_cast<std::size_t>(x)] = act ? 1 : 0;
            if (act && start_v < 0) start_v = x;
        }
        int vis = 0;
        compute_articulation_points(adj, tmp_active, start_v, tmp_art, vis);
        out_conn = (vis == expect);
        out_has_deg1 = false;
        out_has_art = false;
        if (!out_conn) return;
        for (int x = 0; x < V; ++x) {
            if (!tmp_active[static_cast<std::size_t>(x)]) continue;
            if (tmp_art[static_cast<std::size_t>(x)]) out_has_art = true;
            int d = 0;
            for (int nb : adj[static_cast<std::size_t>(x)]) {
                if (tmp_active[static_cast<std::size_t>(nb)]) ++d;
            }
            if (d <= 1) out_has_deg1 = true;
        }
    };

    // Main boundary-peeling goal-locking loop.
    int last_locked = -1;
    std::vector<std::uint8_t> h_active(static_cast<std::size_t>(V), 0);
    std::vector<std::uint8_t> h_art;
    std::vector<int> h_deg(static_cast<std::size_t>(V), 0);
    std::vector<int> dist_nogoal(static_cast<std::size_t>(V), 0);

    while (!all_goals_satisfied()) {
        guard.check_periodic(true);
        if (guard.elapsed_sec() >= dl) return false;

        int unlocked_cnt = 0;
        int first_unlocked = -1;
        for (int u = 0; u < V; ++u) {
            const bool act = !locked[static_cast<std::size_t>(u)];
            h_active[static_cast<std::size_t>(u)] = act ? 1 : 0;
            if (act) {
                ++unlocked_cnt;
                if (first_unlocked < 0) first_unlocked = u;
            }
        }
        if (unlocked_cnt <= 6) {
            if (!solve_core_bfs()) return false;
            break;
        }

        int vis_cnt = 0;
        compute_articulation_points(adj, h_active, first_unlocked, h_art, vis_cnt);
        if (vis_cnt != unlocked_cnt) return false; // Disconnected remaining unlocked subgraph.

        // Compute degrees in H and BFS distance from any non-goal / blank-goal vertex.
        std::fill(dist_nogoal.begin(), dist_nogoal.end(), V + 1);
        bfs_q.clear();
        for (int u = 0; u < V; ++u) {
            const std::size_t uu = static_cast<std::size_t>(u);
            if (!h_active[uu]) {
                h_deg[uu] = 0;
                continue;
            }
            int d = 0;
            for (int nb : adj[uu]) {
                if (h_active[static_cast<std::size_t>(nb)]) ++d;
            }
            h_deg[uu] = d;
            if (goal_tok[uu] < 0) {
                dist_nogoal[uu] = 0;
                bfs_q.push_back(u);
            }
        }
        for (std::size_t qi = 0; qi < bfs_q.size(); ++qi) {
            const int x = bfs_q[qi];
            const int d = dist_nogoal[static_cast<std::size_t>(x)] + 1;
            for (int nb : adj[static_cast<std::size_t>(x)]) {
                const std::size_t unb = static_cast<std::size_t>(nb);
                if (h_active[unb] && dist_nogoal[unb] > d) {
                    dist_nogoal[unb] = d;
                    bfs_q.push_back(nb);
                }
            }
        }

        auto is_adj_to_last = [&](int u) noexcept -> bool {
            if (last_locked < 0) return false;
            for (int nb : adj[static_cast<std::size_t>(u)]) {
                if (nb == last_locked) return true;
            }
            return false;
        };
        auto locked_nb_cnt = [&](int u) noexcept -> int {
            int c = 0;
            for (int nb : adj[static_cast<std::size_t>(u)]) {
                if (locked[static_cast<std::size_t>(nb)]) ++c;
            }
            return c;
        };

        struct PeelMove {
            int u = -1;
            int w = -1; // -1 for single lock, >=0 for paired strip-tail lock
            // Lower tuple is better:
            // (has_deg1_in_rem, has_art_in_rem, not_adj_to_last, min_deg, is_pair,
            //  -locked_nbs, -dist_nogoal, u, w)
            std::tuple<int, int, int, int, int, int, int, int, int> key{};
        };
        bool have_move = false;
        PeelMove best_move;
        auto consider_move = [&](const PeelMove& cand) {
            if (!have_move || cand.key < best_move.key) {
                have_move = true;
                best_move = cand;
            }
        };

        // Pre-filter minimum degree among non-articulation goal vertices so we only run O(V+E)
        // post-removal checks on boundary vertices (deg <= min_deg + 1), keeping large grids fast.
        int min_cand_deg = V + 1;
        for (int u = 0; u < V; ++u) {
            const std::size_t uu = static_cast<std::size_t>(u);
            if (!h_active[uu] || goal_tok[uu] < 0 || h_art[uu]) continue;
            min_cand_deg = std::min(min_cand_deg, h_deg[uu]);
        }

        for (int u = 0; u < V; ++u) {
            const std::size_t uu = static_cast<std::size_t>(u);
            if (!h_active[uu] || goal_tok[uu] < 0 || h_art[uu]) continue;
            if (h_deg[uu] > min_cand_deg + 1) continue;

            // Check whether locking u alone creates a degree-1 leaf neighbor w.
            int leaf_w = -1;
            int leaf_cnt = 0;
            for (int nb : adj[uu]) {
                const std::size_t unb = static_cast<std::size_t>(nb);
                if (h_active[unb] && h_deg[unb] <= 2) {
                    leaf_w = nb;
                    ++leaf_cnt;
                }
            }
            if (leaf_cnt == 0) {
                bool conn = false;
                bool has_deg1 = false;
                bool has_art = false;
                inspect_after_removal(u, -1, unlocked_cnt, conn, has_deg1, has_art);
                if (conn) {
                    const int not_adj = is_adj_to_last(u) ? 0 : 1;
                    PeelMove pm;
                    pm.u = u;
                    pm.w = -1;
                    pm.key = std::tuple{has_deg1 ? 1 : 0, has_art ? 1 : 0, not_adj, h_deg[uu], 0,
                                        -locked_nb_cnt(u), -dist_nogoal[uu], u, -1};
                    consider_move(pm);
                }
            } else if (leaf_cnt == 1 && leaf_w >= 0 &&
                       goal_tok[static_cast<std::size_t>(leaf_w)] >= 0) {
                // 2-vertex strip tail pairing {u, leaf_w}.
                bool conn = false;
                bool has_deg1 = false;
                bool has_art = false;
                inspect_after_removal(u, leaf_w, unlocked_cnt, conn, has_deg1, has_art);
                if (conn) {
                    const int not_adj =
                        (is_adj_to_last(u) || is_adj_to_last(leaf_w)) ? 0 : 1;
                    const int md = std::min(h_deg[uu], h_deg[static_cast<std::size_t>(leaf_w)]);
                    const int lnb = locked_nb_cnt(u) + locked_nb_cnt(leaf_w);
                    const int dng =
                        std::min(dist_nogoal[uu], dist_nogoal[static_cast<std::size_t>(leaf_w)]);
                    PeelMove pm;
                    pm.u = u;
                    pm.w = leaf_w;
                    pm.key = std::tuple{has_deg1 ? 1 : 0, has_art ? 1 : 0, not_adj, md, 1, -lnb,
                                        -dng, u, leaf_w};
                    consider_move(pm);
                }
            } else {
                // Fallback: allow single lock even if it creates a leaf only when nothing cleaner
                // exists (scored with has_deg1 = 1).
                bool conn = false;
                bool has_deg1 = false;
                bool has_art = false;
                inspect_after_removal(u, -1, unlocked_cnt, conn, has_deg1, has_art);
                if (conn) {
                    const int not_adj = is_adj_to_last(u) ? 0 : 1;
                    PeelMove pm;
                    pm.u = u;
                    pm.w = -1;
                    pm.key = std::tuple{1, has_art ? 1 : 0, not_adj, h_deg[uu], 0,
                                        -locked_nb_cnt(u), -dist_nogoal[uu], u, -1};
                    consider_move(pm);
                }
            }
        }

        if (!have_move) {
            if (unlocked_cnt <= 8 && solve_core_bfs()) break;
            return false;
        }

        if (best_move.w < 0) {
            const int u = best_move.u;
            const int t = goal_tok[static_cast<std::size_t>(u)];
            if (!move_tile_to(t, u)) return false;
            locked[static_cast<std::size_t>(u)] = 1;
            last_locked = u;
        } else {
            const int u = best_move.u;
            const int w = best_move.w;
            const int t1 = goal_tok[static_cast<std::size_t>(u)];
            const int t2 = goal_tok[static_cast<std::size_t>(w)];
            if (!solve_pair(u, t1, w, t2)) return false;
            locked[static_cast<std::size_t>(u)] = 1;
            locked[static_cast<std::size_t>(w)] = 1;
            last_locked = is_adj_to_last(u) ? w : u;
        }
    }

    // Strict concrete replay verification from task.initial_state before committing.
    State verify_s = task.initial_state;
    State next_s(task.num_facts);
    std::vector<int> scratch_fired;
    double total_cost = 0.0;
    for (std::size_t i = 0; i < plan_ops.size(); ++i) {
        if ((i & 4095ULL) == 0ULL) guard.check_periodic(true);
        const int a = plan_ops[i];
        if (a < 0 || static_cast<std::size_t>(a) >= task.operators.size()) return false;
        const auto& op = task.operators[static_cast<std::size_t>(a)];
        if (!task.is_applicable(op, verify_s)) return false;
        task.apply(op, verify_s, next_s, scratch_fired);
        verify_s.words.swap(next_s.words);
        total_cost += op.cost;
    }
    if (!task.is_goal(verify_s)) return false;

    result.plan.clear();
    result.plan.reserve(plan_ops.size());
    for (int a : plan_ops) {
        result.plan.emplace_back(task.op_name(a));
    }
    result.plan_cost = total_cost;
    result.status = SearchStatus::Solved;
    result.phase = "agenda";
    result.expanded = result.generated = plan_ops.size();
    return true;
}

// Bounded, unit-weight additive relaxation. Each action costs one plus
// the sum of its precondition estimates, so regression strictly decreases
// distance. Negative preconditions are checked only during execution.
class Agenda {
    const Task& task;
    ResourceGuard& guard;
    const double start_sec;
    const double deadline;
    const double hard_deadline;
    const double progress_hard_deadline;
    const double initial_left;
    const bool use_v23_goal_order;
    const bool use_v24_agenda;
    const bool use_v26_budget;
    const bool use_v27_agenda;
    const bool use_v28_agenda;
    const bool use_v29_agenda;
    const bool use_v30_agenda_;
    LiftedMutexOracle mutex_oracle;
    State state;
    std::vector<int> offset, consumers, arity, remaining, supporter, producers;
    static constexpr int infinity = 8192;
    std::vector<std::vector<int>> buckets{infinity};
    int max_bucket_used = -1;
    std::vector<int> stack, plan, distance, cost;
    std::vector<char> target;
    std::unordered_set<std::size_t> visited;

    // v28 packed 8-byte lazy-stamped RPG state, flat add-effect CSR, & reusable GBFS/FF buffers
    struct EvalOpState {
        std::uint32_t stamp = 0;
        std::uint16_t cost = 0;
        std::uint8_t rem = 0;
        std::uint8_t arity = 0;
    };
    struct EvalOpMeta {
        double cost = 1.0;
        std::uint32_t ndels = 0;
        std::int32_t neg_nadds = 0;
    };
    struct InlineAdds {
        int a0 = -1;
        int a1 = -1; // >= 0: 2nd add; -1: <=1 add; -2: >2 adds (use op_add_off_/op_add_data_)
    };
    struct GbfsAppOpState {
        int app_stamp = 0;
        int pref_stamp = 0;
        std::uint16_t app_hits = 0;
        std::uint16_t arity = 0;
    };
    struct AltCand {
        double cost = 1.0;
        std::size_t ndels = 0;
        int oid = -1;
        bool operator<(const AltCand& o) const noexcept {
            return std::tie(cost, ndels, oid) < std::tie(o.cost, o.ndels, o.oid);
        }
    };
    std::vector<EvalOpState> eval_op_state_;
    std::vector<EvalOpMeta> eval_op_meta_;
    std::vector<InlineAdds> op_inline_adds_;
    std::vector<int> op_add_off_;
    std::vector<int> op_add_data_;
    std::vector<std::uint8_t> op_has_neg_pre_;
    std::vector<std::uint32_t> fact_eval_stamp_;
    std::uint32_t cur_eval_stamp_ = 0;

    std::vector<int> gbfs_rp_fact_stamp_;
    std::vector<int> gbfs_rp_op_stamp_;
    int gbfs_cur_rp_stamp_ = 0;
    std::vector<GbfsAppOpState> gbfs_app_state_;
    int gbfs_cur_app_stamp_ = 0;
    int gbfs_cur_pref_stamp_ = 0;
    std::vector<int> gbfs_rp_queue_;
    std::vector<int> gbfs_pref_ops_;
    std::vector<int> gbfs_applicable_ops_;
    std::vector<int> gbfs_scratch_fired_;

    std::vector<int> eval_best_pref_;
    std::vector<int> eval_best_rp_q_;
    std::vector<int> eval_best_rp_ops_;
    std::vector<int> eval_cur_pref_;
    std::vector<int> eval_cur_rp_ops_;
    std::vector<std::pair<int, int>> eval_conflicted_app_ops_;
    std::vector<AltCand> eval_alts_;

    // Active-progress deadline tracking (v24 / v26 initial-progress guard)
    int init_sat_goals = 0;
    int total_goals = 0;
    int cur_sat_goals = 0;
    int best_sat_goals = 0;
    double last_sat_improve_sec = -1.0;

    // v24 domain-independent FFD resource-chain & EDF monotonic-clock metadata
    bool has_resource_chains = false;
    bool has_v24_priority = false;
    bool has_edf_distinction = false;
    std::vector<int> goal_deadline;
    std::vector<int> goal_res_demand;
    std::vector<int> goal_direct_demand;
    std::vector<int> op_res_cost;
    std::vector<int> op_res_fit;

    // v28 EDF clock & per-fact deadline metadata for multi-goal same-deadline wave bundling
    std::vector<int> edf_clock_id_;
    std::vector<int> edf_clock_rank_;
    std::vector<std::vector<int>> edf_clock_facts_;
    std::vector<int> goal_fact_deadline_;
    std::vector<int> goal_fact_clock_;
    int wave_cached_cid_ = -1;
    std::vector<int> wave_op_clock_req_;
    std::vector<int> wave_op_clock_add_;
    std::vector<int> wave_clock_free_ops_;
    std::vector<int> wave_op_dedup_stamp_;
    int wave_cur_dedup_stamp_ = 0;
    std::vector<int> wave_target_stamp_;
    int wave_cur_target_stamp_ = 0;
    std::vector<int> wave_rp_needed_stamp_;
    int wave_cur_rp_needed_stamp_ = 0;
    double wave_time_used_ = 0.0;

    // v25 monotonic-fact subgoal chaining & delete-conflict-free relaxed planning
    bool monotonic_fallback_enabled = false;
    std::vector<std::uint8_t> is_monotonic;
    std::vector<int> add_offset;
    std::vector<int> adders;
    // v27 monotonic save/load checkpoint table (CSR: fact -> monotonic checkpoints)
    std::vector<int> cp_offset_;
    std::vector<int> cp_facts_;
    std::vector<int> rp_needed_stamp;
    std::vector<int> rp_needed_count;
    int cur_rp_needed_stamp = 0;
    std::vector<std::pair<int, int>> rp_all_ops_buf;
    std::vector<std::uint8_t> rp_op_app_buf;
    std::vector<int> cf_bit_stamp;
    std::vector<std::uint16_t> cf_bit_mask;
    std::vector<std::uint16_t> fact_clob;
    int cur_cf_stamp = 0;
    std::vector<int> pref_dedup_stamp;
    int cur_pref_dedup_stamp = 0;
    std::vector<int> chain_rp_fact_stamp;
    std::vector<int> chain_rp_op_stamp;
    int chain_cur_rp_stamp = 0;
    std::vector<int> chain_subgoal_stamp;
    int chain_cur_subgoal_stamp = 0;
    int mono_fallback_achieved = 0;
    double mono_fallback_since_progress = 0.0;
    int mono_failed_goals_since_progress = 0;
    std::vector<int> mono_failed_goal_stamp_;
    int mono_cur_failed_stamp_ = 1;

    // v29 per-fact deferred mask (preserves use_nearest across deferrals)
    std::vector<std::uint8_t> fact_deferred_;

    // v29 consumptive guarded-graph non-articulation ordering & operator scoring (1B)
    bool has_consumptive_clear_graph_ = false;
    bool has_consumptive_goal_order_ = false;
    bool relax_cut_forbid_ = false;
    int clear_num_cells_ = 0;
    int clear_num_nodes_ = 0; // clear cells [0..clear_num_cells_-1] + transit hubs + virtual root
    std::vector<int> clear_fact_;                     // [0..clear_num_cells_-1] -> clear(v) fact
    std::vector<std::vector<int>> clear_agent_facts_; // [0..clear_num_cells_-1] -> at_agent(*, v)
    std::vector<std::vector<int>> clear_adj_;         // [0..clear_num_nodes_-1]
    std::vector<int> op_consumptive_cell_;            // [0..nops-1] -> cell v or -1
    std::vector<int> cell_penalty_;                   // [0..clear_num_cells_-1]
    std::vector<std::uint8_t> clear_avail_buf_;
    std::vector<std::uint8_t> clear_art_buf_;
    std::vector<int> clear_dist_buf_;
    std::vector<int> clear_comp_buf_;
    std::vector<int> clear_comp_max_dist_;
    std::vector<int> clear_bfs_q_;
    std::vector<std::uint8_t> clear_node_is_bridge_; // [0..clear_num_nodes_-1]: non-source transit bridge
    struct ClearAgentMove {
        int op_id = -1;
        int ag_to = -1;
        int cell_to = -1;
    };
    struct ClearAgentExit {
        int op_id = -1;
        bool is_source = false;
    };
    std::unordered_map<int, std::vector<ClearAgentMove>> clear_agent_moves_;
    std::unordered_map<int, std::vector<ClearAgentExit>> clear_agent_exits_;

    // Goal-ordered serialization state (active only when use_v23_goal_order && has_order_edges)
    bool ordered_mode = false;
    int current_goal = -1;
    std::vector<int> protected_stamp;
    int cur_protected_stamp = 0;
    std::vector<int> keep_stamp;
    int cur_keep_stamp = 0;
    std::vector<int> last_strict_add;
    std::vector<int> last_strict_del;
    std::vector<int> banned_op_stamp;
    int cur_ban_stamp = 0;
    std::vector<int> tmp_flipped_del;
    std::vector<int> tmp_flipped_add;
    int last_cycle_op = -1;

    enum class AdvanceStatus {
        Progress,
        Cycle,
        Failed
    };

    void reset_mono_progress_stall() noexcept {
        mono_fallback_since_progress = 0.0;
        mono_failed_goals_since_progress = 0;
        if (++mono_cur_failed_stamp_ >= std::numeric_limits<int>::max() - 2) {
            std::fill(mono_failed_goal_stamp_.begin(), mono_failed_goal_stamp_.end(), 0);
            mono_cur_failed_stamp_ = 1;
        }
    }

    void record_mono_failed_top_goal(int goal_fact) noexcept {
        if (goal_fact < 0 ||
            static_cast<std::size_t>(goal_fact) >= mono_failed_goal_stamp_.size()) {
            ++mono_failed_goals_since_progress;
            return;
        }
        const std::size_t ug = static_cast<std::size_t>(goal_fact);
        if (mono_failed_goal_stamp_[ug] != mono_cur_failed_stamp_) {
            mono_failed_goal_stamp_[ug] = mono_cur_failed_stamp_;
            ++mono_failed_goals_since_progress;
        }
    }

    bool dual_stall_grace_active() const noexcept {
        return use_v30_agenda_ && use_v27_agenda && monotonic_fallback_enabled &&
               mono_fallback_achieved > 0 && mono_failed_goals_since_progress < 4;
    }

    bool v29_progress_unlocked_at(double now) const noexcept {
        return compute_v30_progress_unlocked(
            use_v27_agenda, use_v28_agenda, use_v29_agenda, use_v30_agenda_,
            monotonic_fallback_enabled, task.operators.size(), use_v26_budget,
            init_sat_goals, best_sat_goals, total_goals, mono_fallback_achieved,
            now, last_sat_improve_sec, mono_fallback_since_progress);
    }

    bool v29_progress_unlocked() const {
        return v29_progress_unlocked_at(use_v30_agenda_ ? guard.elapsed_sec() : 0.0);
    }

    double active_hard_deadline_at(double now) const noexcept {
        return v29_progress_unlocked_at(now) ? std::max(hard_deadline, progress_hard_deadline)
                                             : hard_deadline;
    }

    double active_hard_deadline() const {
        return active_hard_deadline_at(use_v30_agenda_ ? guard.elapsed_sec() : 0.0);
    }

    double mono_depth0_goal_sec() const noexcept {
        return compute_mono_depth0_goal_sec(task.operators.size(), mono_fallback_achieved,
                                            use_v26_budget, use_v27_agenda);
    }

    double mono_stall_cap_at(double now) const noexcept {
        return compute_mono_stall_cap(task.operators.size(), mono_fallback_achieved,
                                      use_v26_budget, use_v27_agenda, use_v28_agenda,
                                      v29_progress_unlocked_at(now));
    }

    double mono_stall_cap() const {
        return mono_stall_cap_at(use_v30_agenda_ ? guard.elapsed_sec() : 0.0);
    }

    double mono_progress_grace_at(double now) const noexcept {
        return (use_v27_agenda && monotonic_fallback_enabled &&
                (mono_fallback_achieved > 0 || v29_progress_unlocked_at(now)))
                   ? mono_stall_cap_at(now)
                   : 2.0;
    }

    double mono_progress_grace() const {
        return mono_progress_grace_at(use_v30_agenda_ ? guard.elapsed_sec() : 0.0);
    }

    double v26_stall_deadline_at(double now) const noexcept {
        if (!use_v26_budget || task.operators.size() < 30000ULL || total_goals <= 0) {
            return std::numeric_limits<double>::infinity();
        }
        const int newly_sat = best_sat_goals - init_sat_goals;
        if (newly_sat <= 0) {
            if (use_v27_agenda && monotonic_fallback_enabled) {
                if (mono_fallback_achieved > 0 && last_sat_improve_sec >= 0.0) {
                    if (dual_stall_grace_active()) {
                        return active_hard_deadline_at(now);
                    }
                    return last_sat_improve_sec + mono_stall_cap_at(now);
                }
                return start_sec + 3.2;
            }
            return start_sec + 2.0;
        }
        if (best_sat_goals * 4 < total_goals && last_sat_improve_sec >= 0.0) {
            if (dual_stall_grace_active()) {
                return active_hard_deadline_at(now);
            }
            const double grace =
                (use_v27_agenda && monotonic_fallback_enabled)
                    ? (mono_fallback_achieved > 0 ? mono_stall_cap_at(now) : 3.2)
                    : 2.0;
            return last_sat_improve_sec + grace;
        }
        return std::numeric_limits<double>::infinity();
    }

    double v26_stall_deadline() const {
        return v26_stall_deadline_at(use_v30_agenda_ ? guard.elapsed_sec() : 0.0);
    }

    double current_deadline() const {
        const double now = use_v30_agenda_ ? guard.elapsed_sec() : 0.0;
        double dl = deadline;
        const double hdl = active_hard_deadline_at(now);
        if (use_v24_agenda && hdl > deadline && last_sat_improve_sec >= 0.0) {
            if (dual_stall_grace_active()) {
                dl = std::max(deadline, hdl);
            } else {
                dl = std::max(deadline,
                              std::min(hdl, last_sat_improve_sec + mono_progress_grace_at(now)));
            }
        }
        return std::min(dl, v26_stall_deadline_at(now));
    }

    bool expired() {
        guard.check_periodic(true);
        const double now = guard.elapsed_sec();
        if (now >= v26_stall_deadline_at(now)) return true;
        if (now < deadline) return false;
        const double hdl = active_hard_deadline_at(now);
        if (!use_v24_agenda || hdl <= deadline || last_sat_improve_sec < 0.0) {
            return true;
        }
        if (now >= hdl) return true;
        if (dual_stall_grace_active()) {
            return false;
        }
        return (now - last_sat_improve_sec) > mono_progress_grace_at(now);
    }

    // Recompute O(|V_clear|+|E_clear|) dynamic non-articulation & deepest-first penalties on the
    // currently passable subgraph H_avail(state) U {R}. Non-negative, preserving monotone Dijkstra.
    void update_consumptive_cell_penalties(const State& s) {
        if (!has_consumptive_clear_graph_ || clear_num_cells_ <= 0) return;
        const int Vc = clear_num_cells_;
        const int Vt = clear_num_nodes_;
        const int R = Vt - 1;
        clear_avail_buf_.assign(static_cast<std::size_t>(Vt), 0);
        for (int v = 0; v < Vc; ++v) {
            const std::size_t uv = static_cast<std::size_t>(v);
            bool open = s.test(clear_fact_[uv]);
            if (!open) {
                for (int af : clear_agent_facts_[uv]) {
                    if (s.test(af)) {
                        open = true;
                        break;
                    }
                }
            }
            clear_avail_buf_[uv] = open ? 1 : 0;
        }
        for (int t = Vc; t < Vt; ++t) {
            // Exclude non-source depot-to-depot bridges from primary articulation/distance pass
            // so each region protects its own direct entrance to the source hub rather than
            // relying on a neighbor region's pass-through that will itself be filled.
            const bool is_bridge =
                (static_cast<std::size_t>(t) < clear_node_is_bridge_.size() &&
                 clear_node_is_bridge_[static_cast<std::size_t>(t)] != 0);
            clear_avail_buf_[static_cast<std::size_t>(t)] = is_bridge ? 0 : 1;
        }

        // BFS from super-root R over H_avail(s) U {R} (direct source hubs first).
        clear_dist_buf_.assign(static_cast<std::size_t>(Vt), -1);
        clear_bfs_q_.clear();
        clear_dist_buf_[static_cast<std::size_t>(R)] = 0;
        clear_bfs_q_.push_back(R);
        for (std::size_t qi = 0; qi < clear_bfs_q_.size(); ++qi) {
            const int u = clear_bfs_q_[qi];
            const int nd = clear_dist_buf_[static_cast<std::size_t>(u)] + 1;
            for (int nb : clear_adj_[static_cast<std::size_t>(u)]) {
                const std::size_t unb = static_cast<std::size_t>(nb);
                if (clear_avail_buf_[unb] && clear_dist_buf_[unb] < 0) {
                    clear_dist_buf_[unb] = nd;
                    clear_bfs_q_.push_back(nb);
                }
            }
        }

        // Tarjan articulation points on direct-source H_avail(s) U {R} rooted at R.
        int vis_cnt = 0;
        compute_articulation_points(clear_adj_, clear_avail_buf_, R, clear_art_buf_, vis_cnt);

        // If any open cell was unreachable without bridges (e.g. a region whose only access is
        // via a transit bridge), run a fallback pass including bridges for those unreachable cells.
        bool any_unreach_open = false;
        for (int v = 0; v < Vc; ++v) {
            const std::size_t uv = static_cast<std::size_t>(v);
            if (clear_avail_buf_[uv] && clear_dist_buf_[uv] < 0) {
                any_unreach_open = true;
                break;
            }
        }
        if (any_unreach_open) {
            std::vector<std::uint8_t> full_avail = clear_avail_buf_;
            for (int t = Vc; t < Vt; ++t) full_avail[static_cast<std::size_t>(t)] = 1;
            std::vector<int> full_dist(static_cast<std::size_t>(Vt), -1);
            clear_bfs_q_.clear();
            full_dist[static_cast<std::size_t>(R)] = 0;
            clear_bfs_q_.push_back(R);
            for (std::size_t qi = 0; qi < clear_bfs_q_.size(); ++qi) {
                const int u = clear_bfs_q_[qi];
                const int nd = full_dist[static_cast<std::size_t>(u)] + 1;
                for (int nb : clear_adj_[static_cast<std::size_t>(u)]) {
                    const std::size_t unb = static_cast<std::size_t>(nb);
                    if (full_avail[unb] && full_dist[unb] < 0) {
                        full_dist[unb] = nd;
                        clear_bfs_q_.push_back(nb);
                    }
                }
            }
            std::vector<std::uint8_t> full_art;
            int full_vis = 0;
            compute_articulation_points(clear_adj_, full_avail, R, full_art, full_vis);
            for (int v = 0; v < Vc; ++v) {
                const std::size_t uv = static_cast<std::size_t>(v);
                if (clear_avail_buf_[uv] && clear_dist_buf_[uv] < 0 && full_dist[uv] >= 0) {
                    clear_dist_buf_[uv] = full_dist[uv];
                    clear_art_buf_[uv] = full_art[uv];
                }
            }
        }

        // Connected components within clear cells [0..Vc-1] (each depot region independently) so
        // depth_gap is measured against each region's own deepest remaining CLEAR cell.
        clear_comp_buf_.assign(static_cast<std::size_t>(Vc), -1);
        clear_comp_max_dist_.clear();
        for (int v = 0; v < Vc; ++v) {
            const std::size_t uv = static_cast<std::size_t>(v);
            if (!clear_avail_buf_[uv] || clear_dist_buf_[uv] < 0 || clear_comp_buf_[uv] >= 0) {
                continue;
            }
            const int cid = static_cast<int>(clear_comp_max_dist_.size());
            int max_clear_d = -1;
            int max_avail_d = 0;
            clear_bfs_q_.clear();
            clear_comp_buf_[uv] = cid;
            clear_bfs_q_.push_back(v);
            for (std::size_t qi = 0; qi < clear_bfs_q_.size(); ++qi) {
                const int u = clear_bfs_q_[qi];
                const std::size_t uu = static_cast<std::size_t>(u);
                const int du = clear_dist_buf_[uu];
                max_avail_d = std::max(max_avail_d, du);
                if (s.test(clear_fact_[uu])) {
                    max_clear_d = std::max(max_clear_d, du);
                }
                for (int nb : clear_adj_[uu]) {
                    if (nb >= Vc) continue;
                    const std::size_t unb = static_cast<std::size_t>(nb);
                    if (clear_avail_buf_[unb] && clear_dist_buf_[unb] >= 0 &&
                        clear_comp_buf_[unb] < 0) {
                        clear_comp_buf_[unb] = cid;
                        clear_bfs_q_.push_back(nb);
                    }
                }
            }
            clear_comp_max_dist_.push_back(max_clear_d >= 0 ? max_clear_d : max_avail_d);
        }

        cell_penalty_.assign(static_cast<std::size_t>(Vc), infinity);
        for (int v = 0; v < Vc; ++v) {
            const std::size_t uv = static_cast<std::size_t>(v);
            if (!clear_avail_buf_[uv] || clear_dist_buf_[uv] < 0 || clear_comp_buf_[uv] < 0) {
                continue;
            }
            const int max_d = clear_comp_max_dist_[static_cast<std::size_t>(clear_comp_buf_[uv])];
            const int gap = std::max(0, max_d - clear_dist_buf_[uv]);
            const int cut_pen = clear_art_buf_[uv] ? (relax_cut_forbid_ ? 1024 : infinity) : 0;
            const int occ_pen = s.test(clear_fact_[uv]) ? 0 : 64;
            cell_penalty_[uv] = std::min(infinity, cut_pen + occ_pen + 4 * gap);
        }
    }

    // Domain-independent structural extraction of a consumptive guarded passability graph G_clear
    // (supporting both 2-swap mutual-exclusion moves like storage and guard-tested moves).
    // Sets has_consumptive_clear_graph_ / op_consumptive_cell_ and, when goals target cells at
    // distinct depths, reorders `goals` deepest non-articulation cells first.
    void analyze_consumptive_clear_graph(std::vector<int>& goals) {
        has_consumptive_clear_graph_ = false;
        has_consumptive_goal_order_ = false;
        clear_num_cells_ = 0;
        clear_num_nodes_ = 0;
        clear_fact_.clear();
        clear_agent_facts_.clear();
        clear_adj_.clear();
        op_consumptive_cell_.clear();
        cell_penalty_.clear();
        clear_agent_moves_.clear();
        clear_agent_exits_.clear();
        const std::size_t consumptive_op_cap = compute_consumptive_op_cap(use_v30_agenda_);
        if (!use_v29_agenda || task.operators.size() < 16 ||
            task.operators.size() > consumptive_op_cap ||
            task.num_facts <= 0 || goals.size() < 2) {
            return;
        }
        const std::size_t nops = task.operators.size();
        const double ana_span = (use_v30_agenda_ && nops > 1000000ULL) ? 1.50 : 0.80;
        const double ana_dl = std::min(deadline, guard.elapsed_sec() + ana_span);
        const int NF = task.num_facts;

        // Collect reversible 2-swap move operators AND track which facts are ever deleted.
        std::vector<std::uint8_t> ever_deleted(static_cast<std::size_t>(NF), 0);
        for (std::size_t oi = 0; oi < nops; ++oi) {
            if ((oi & 16383ULL) == 0ULL) {
                guard.check_periodic(true);
                if (guard.elapsed_sec() >= ana_dl) return;
            }
            const auto& op = task.operators[oi];
            for (int d : op.del_effects) {
                if (d >= 0 && d < NF && !contains_fact(op.add_effects, d)) {
                    ever_deleted[static_cast<std::size_t>(d)] = 1;
                }
            }
        }
        struct Swap2 {
            int d0 = -1, d1 = -1, a0 = -1, a1 = -1;
            std::size_t oi = 0;
        };
        std::vector<Swap2> raw_swaps;
        std::vector<std::uint8_t> is_raw_swap(nops, 0);

        for (std::size_t oi = 0; oi < nops; ++oi) {
            if ((oi & 8191ULL) == 0ULL) {
                guard.check_periodic(true);
                if (guard.elapsed_sec() >= ana_dl) return;
            }
            const auto& op = task.operators[oi];
            if (op.neg_pre.empty() && op.extra_cond < 0 && op.cond_effects.empty() &&
                op.del_effects.size() >= 2ULL && op.add_effects.size() >= 2ULL) {
                int d0 = -1, d1 = -1, dc = 0;
                for (int d : op.del_effects) {
                    if (d < 0 || d >= NF || contains_fact(op.add_effects, d)) continue;
                    if (d == d0 || d == d1) continue;
                    if (dc == 0) d0 = d;
                    else if (dc == 1) d1 = d;
                    ++dc;
                    if (dc > 2) break;
                }
                int a0 = -1, a1 = -1, ac = 0;
                if (dc == 2 && contains_fact(op.pos_pre, d0) && contains_fact(op.pos_pre, d1)) {
                    for (int a : op.add_effects) {
                        if (a < 0 || a >= NF || contains_fact(op.pos_pre, a)) continue;
                        if (a == a0 || a == a1) continue;
                        if (ac == 0) a0 = a;
                        else if (ac == 1) a1 = a;
                        ++ac;
                        if (ac > 2) break;
                    }
                    if (ac == 2 && a0 != d0 && a0 != d1 && a1 != d0 && a1 != d1) {
                        bool extra_static = true;
                        for (int p : op.pos_pre) {
                            if (p == d0 || p == d1) continue;
                            if (p < 0 || p >= NF || !task.initial_state.test(p) ||
                                ever_deleted[static_cast<std::size_t>(p)]) {
                                extra_static = false;
                                break;
                            }
                        }
                        if (extra_static) {
                            if (d0 > d1) std::swap(d0, d1);
                            if (a0 > a1) std::swap(a0, a1);
                            raw_swaps.push_back(Swap2{d0, d1, a0, a1, oi});
                            is_raw_swap[oi] = 1;
                        }
                    }
                }
            }
        }

        // Keep only reversible 2-swap moves ({d0,d1} -> {a0,a1} where {a0,a1} -> {d0,d1} exists).
        auto pack_pair4 = [](int x0, int x1) noexcept -> std::uint64_t {
            return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x0)) << 32) |
                   static_cast<std::uint64_t>(static_cast<std::uint32_t>(x1));
        };
        std::vector<std::pair<std::uint64_t, std::uint64_t>> swap_keys;
        swap_keys.reserve(raw_swaps.size());
        for (const auto& sw : raw_swaps) {
            swap_keys.emplace_back(pack_pair4(sw.d0, sw.d1), pack_pair4(sw.a0, sw.a1));
        }
        std::sort(swap_keys.begin(), swap_keys.end());
        swap_keys.erase(std::unique(swap_keys.begin(), swap_keys.end()), swap_keys.end());

        std::vector<Swap2> swaps;
        swaps.reserve(raw_swaps.size());
        std::vector<std::uint8_t> in_swaps(static_cast<std::size_t>(NF), 0);
        std::vector<std::uint8_t> is_rev_swap(nops, 0);
        for (const auto& sw : raw_swaps) {
            const std::pair<std::uint64_t, std::uint64_t> rev_key{
                pack_pair4(sw.a0, sw.a1), pack_pair4(sw.d0, sw.d1)};
            if (std::binary_search(swap_keys.begin(), swap_keys.end(), rev_key)) {
                swaps.push_back(sw);
                is_rev_swap[sw.oi] = 1;
                in_swaps[static_cast<std::size_t>(sw.d0)] = 1;
                in_swaps[static_cast<std::size_t>(sw.d1)] = 1;
                in_swaps[static_cast<std::size_t>(sw.a0)] = 1;
                in_swaps[static_cast<std::size_t>(sw.a1)] = 1;
            }
        }
        std::vector<int> non_swap_del_cnt(static_cast<std::size_t>(NF), 0);
        for (std::size_t oi = 0; oi < nops; ++oi) {
            if ((oi & 16383ULL) == 0ULL) {
                guard.check_periodic(true);
                if (guard.elapsed_sec() >= ana_dl) return;
            }
            if (is_rev_swap[oi]) continue;
            const auto& op = task.operators[oi];
            for (int d : op.del_effects) {
                if (d >= 0 && d < NF && !contains_fact(op.add_effects, d)) {
                    ++non_swap_del_cnt[static_cast<std::size_t>(d)];
                }
            }
        }

        std::vector<int> fact_to_cell(static_cast<std::size_t>(NF), -1);
        std::vector<int> fact_to_agent_cell(static_cast<std::size_t>(NF), -1);
        std::vector<std::vector<int>> cell_edges;
        int Vc = 0;

        // Mode 1: Extract G_clear from 2-swap mutual-exclusion agent moves (e.g., storage).
        if (swaps.size() >= 6ULL) {
            std::vector<int> f2l(static_cast<std::size_t>(NF), -1);
            std::vector<int> l2f;
            for (int f = 0; f < NF; ++f) {
                if (in_swaps[static_cast<std::size_t>(f)]) {
                    f2l[static_cast<std::size_t>(f)] = static_cast<int>(l2f.size());
                    l2f.push_back(f);
                }
            }
            const int NL = static_cast<int>(l2f.size());
            std::vector<std::vector<int>> badj(static_cast<std::size_t>(NL));
            for (const auto& sw : swaps) {
                const int ld0 = f2l[static_cast<std::size_t>(sw.d0)];
                const int ld1 = f2l[static_cast<std::size_t>(sw.d1)];
                const int la0 = f2l[static_cast<std::size_t>(sw.a0)];
                const int la1 = f2l[static_cast<std::size_t>(sw.a1)];
                badj[static_cast<std::size_t>(ld0)].push_back(ld1);
                badj[static_cast<std::size_t>(ld1)].push_back(ld0);
                badj[static_cast<std::size_t>(la0)].push_back(la1);
                badj[static_cast<std::size_t>(la1)].push_back(la0);
            }
            std::vector<std::int8_t> color(static_cast<std::size_t>(NL), -1);
            std::vector<std::uint8_t> is_clear_l(static_cast<std::size_t>(NL), 0);
            bool bip_ok = true;
            std::vector<int> q;
            q.reserve(static_cast<std::size_t>(NL));
            for (int s = 0; s < NL && bip_ok; ++s) {
                if (color[static_cast<std::size_t>(s)] != -1) continue;
                q.clear();
                color[static_cast<std::size_t>(s)] = 0;
                q.push_back(s);
                for (std::size_t qi = 0; qi < q.size(); ++qi) {
                    const int u = q[qi];
                    const std::int8_t nc =
                        static_cast<std::int8_t>(1 - color[static_cast<std::size_t>(u)]);
                    for (int v : badj[static_cast<std::size_t>(u)]) {
                        if (color[static_cast<std::size_t>(v)] == -1) {
                            color[static_cast<std::size_t>(v)] = nc;
                            q.push_back(v);
                        } else if (color[static_cast<std::size_t>(v)] != nc) {
                            bip_ok = false;
                            break;
                        }
                    }
                    if (!bip_ok) break;
                }
                if (!bip_ok) break;
                int cnt[2] = {0, 0};
                int init_t[2] = {0, 0};
                int ns_del[2] = {0, 0};
                for (int u : q) {
                    const int c = color[static_cast<std::size_t>(u)];
                    const int f = l2f[static_cast<std::size_t>(u)];
                    ++cnt[c];
                    if (task.initial_state.test(f)) ++init_t[c];
                    if (non_swap_del_cnt[static_cast<std::size_t>(f)] > 0) ++ns_del[c];
                }
                int clear_side = -1;
                if (cnt[0] != cnt[1]) {
                    clear_side = (cnt[0] < cnt[1]) ? 0 : 1;
                } else if (ns_del[0] != ns_del[1]) {
                    clear_side = (ns_del[0] > ns_del[1]) ? 0 : 1;
                } else if (init_t[0] != init_t[1]) {
                    clear_side = (init_t[0] > init_t[1]) ? 0 : 1;
                } else {
                    bip_ok = false;
                    break;
                }
                for (int u : q) {
                    if (color[static_cast<std::size_t>(u)] == clear_side) {
                        is_clear_l[static_cast<std::size_t>(u)] = 1;
                    }
                }
            }
            if (bip_ok) {
                for (int l = 0; l < NL; ++l) {
                    if (is_clear_l[static_cast<std::size_t>(l)]) {
                        const int f = l2f[static_cast<std::size_t>(l)];
                        fact_to_cell[static_cast<std::size_t>(f)] = Vc++;
                        clear_fact_.push_back(f);
                    }
                }
                if (Vc >= 4 && Vc <= 2000) {
                    clear_agent_facts_.assign(static_cast<std::size_t>(Vc), {});
                    cell_edges.assign(static_cast<std::size_t>(Vc), {});
                    bool consistent = true;
                    for (const auto& sw : swaps) {
                        const int ld0 = f2l[static_cast<std::size_t>(sw.d0)];
                        const int ld1 = f2l[static_cast<std::size_t>(sw.d1)];
                        const int la0 = f2l[static_cast<std::size_t>(sw.a0)];
                        const int la1 = f2l[static_cast<std::size_t>(sw.a1)];
                        const bool cd0 = is_clear_l[static_cast<std::size_t>(ld0)] != 0;
                        const bool cd1 = is_clear_l[static_cast<std::size_t>(ld1)] != 0;
                        const bool ca0 = is_clear_l[static_cast<std::size_t>(la0)] != 0;
                        const bool ca1 = is_clear_l[static_cast<std::size_t>(la1)] != 0;
                        if (cd0 == cd1 || ca0 == ca1) {
                            consistent = false;
                            break;
                        }
                        const int fp_u = cd0 ? sw.d1 : sw.d0;
                        const int fc_v = cd0 ? sw.d0 : sw.d1;
                        const int fp_v = ca0 ? sw.a1 : sw.a0;
                        const int fc_u = ca0 ? sw.a0 : sw.a1;
                        const int u = fact_to_cell[static_cast<std::size_t>(fc_u)];
                        const int v = fact_to_cell[static_cast<std::size_t>(fc_v)];
                        if (u < 0 || v < 0 || u == v) {
                            consistent = false;
                            break;
                        }
                        int& au = fact_to_agent_cell[static_cast<std::size_t>(fp_u)];
                        if (au == -1) {
                            au = u;
                            clear_agent_facts_[static_cast<std::size_t>(u)].push_back(fp_u);
                        } else if (au != u) {
                            consistent = false;
                            break;
                        }
                        int& av = fact_to_agent_cell[static_cast<std::size_t>(fp_v)];
                        if (av == -1) {
                            av = v;
                            clear_agent_facts_[static_cast<std::size_t>(v)].push_back(fp_v);
                        } else if (av != v) {
                            consistent = false;
                            break;
                        }
                        cell_edges[static_cast<std::size_t>(u)].push_back(v);
                        cell_edges[static_cast<std::size_t>(v)].push_back(u);
                        clear_agent_moves_[fp_u].push_back(
                            ClearAgentMove{static_cast<int>(sw.oi), fp_v, v});
                    }
                    if (!consistent) {
                        Vc = 0;
                        clear_fact_.clear();
                        clear_agent_facts_.clear();
                        clear_agent_moves_.clear();
                        cell_edges.clear();
                        std::fill(fact_to_cell.begin(), fact_to_cell.end(), -1);
                        std::fill(fact_to_agent_cell.begin(), fact_to_agent_cell.end(), -1);
                    }
                } else {
                    Vc = 0;
                    clear_fact_.clear();
                    std::fill(fact_to_cell.begin(), fact_to_cell.end(), -1);
                }
            }
        }

        // Mode 2: Fallback for non-blocking guard-tested agent moves:
        // pre: {at(agent, u), clear(v)}, del: {at(agent, u)}, add: {at(agent, v)} where clear(v)
        // is initially true and consumptively deleted by non-move placement operators.
        if (Vc == 0) {
            std::vector<std::uint8_t> cand_clear(static_cast<std::size_t>(NF), 0);
            for (std::size_t oi = 0; oi < nops; ++oi) {
                if ((oi & 16383ULL) == 0ULL) {
                    guard.check_periodic(true);
                    if (guard.elapsed_sec() >= ana_dl) return;
                }
                const auto& op = task.operators[oi];
                for (int d : op.del_effects) {
                    if (d >= 0 && d < NF && task.initial_state.test(d) &&
                        !contains_fact(op.add_effects, d) && !target[static_cast<std::size_t>(d)]) {
                        cand_clear[static_cast<std::size_t>(d)] = 1;
                    }
                }
            }
            struct GuardMove {
                int fp_u = -1;
                int fp_v = -1;
                int fc_v = -1;
            };
            std::vector<GuardMove> gmoves;
            std::vector<int> add_guard(static_cast<std::size_t>(NF), -1);
            std::vector<int> add_guard_cnt(static_cast<std::size_t>(NF), 0);
            for (std::size_t oi = 0; oi < nops; ++oi) {
                if ((oi & 16383ULL) == 0ULL) {
                    guard.check_periodic(true);
                    if (guard.elapsed_sec() >= ana_dl) return;
                }
                const auto& op = task.operators[oi];
                if (!op.neg_pre.empty() || op.extra_cond >= 0 || !op.cond_effects.empty()) continue;
                int d0 = -1, dc = 0;
                for (int d : op.del_effects) {
                    if (d >= 0 && d < NF && !contains_fact(op.add_effects, d)) {
                        if (d != d0) {
                            d0 = d;
                            ++dc;
                        }
                    }
                }
                if (dc != 1 || !contains_fact(op.pos_pre, d0)) continue;
                int a0 = -1, ac = 0;
                for (int a : op.add_effects) {
                    if (a >= 0 && a < NF && !contains_fact(op.pos_pre, a)) {
                        if (a != a0) {
                            a0 = a;
                            ++ac;
                        }
                    }
                }
                if (ac != 1 || a0 == d0) continue;
                // Find unique dynamic guard fact in pos_pre \ {d0}.
                int g_fact = -1;
                int g_cnt = 0;
                for (int p : op.pos_pre) {
                    if (p == d0 || p < 0 || p >= NF) continue;
                    if (cand_clear[static_cast<std::size_t>(p)]) {
                        g_fact = p;
                        ++g_cnt;
                    }
                }
                if (g_cnt != 1) continue;
                gmoves.push_back(GuardMove{d0, a0, g_fact});
                const std::size_t ua = static_cast<std::size_t>(a0);
                if (++add_guard_cnt[ua] == 1) {
                    add_guard[ua] = g_fact;
                } else if (add_guard[ua] != g_fact) {
                    add_guard[ua] = -2;
                }
            }
            if (gmoves.size() >= 6ULL) {
                for (const auto& gm : gmoves) {
                    if (add_guard[static_cast<std::size_t>(gm.fp_v)] != gm.fc_v) continue;
                    if (fact_to_cell[static_cast<std::size_t>(gm.fc_v)] < 0) {
                        fact_to_cell[static_cast<std::size_t>(gm.fc_v)] = Vc++;
                        clear_fact_.push_back(gm.fc_v);
                    }
                }
                if (Vc >= 4 && Vc <= 2000) {
                    clear_agent_facts_.assign(static_cast<std::size_t>(Vc), {});
                    cell_edges.assign(static_cast<std::size_t>(Vc), {});
                    for (int f = 0; f < NF; ++f) {
                        const int gf = add_guard[static_cast<std::size_t>(f)];
                        if (gf >= 0 && fact_to_cell[static_cast<std::size_t>(gf)] >= 0) {
                            const int c = fact_to_cell[static_cast<std::size_t>(gf)];
                            fact_to_agent_cell[static_cast<std::size_t>(f)] = c;
                            clear_agent_facts_[static_cast<std::size_t>(c)].push_back(f);
                        }
                    }
                    for (const auto& gm : gmoves) {
                        const int u = fact_to_agent_cell[static_cast<std::size_t>(gm.fp_u)];
                        const int v = fact_to_cell[static_cast<std::size_t>(gm.fc_v)];
                        if (u >= 0 && v >= 0 && u != v) {
                            cell_edges[static_cast<std::size_t>(u)].push_back(v);
                            cell_edges[static_cast<std::size_t>(v)].push_back(u);
                        }
                    }
                } else {
                    Vc = 0;
                    clear_fact_.clear();
                    std::fill(fact_to_cell.begin(), fact_to_cell.end(), -1);
                }
            }
        }
        if (Vc < 4) return;

        // Deduplicate clear-cell adjacency and check non-trivial graph connectivity.
        int edge_cnt = 0;
        for (int u = 0; u < Vc; ++u) {
            auto& nb = cell_edges[static_cast<std::size_t>(u)];
            std::sort(nb.begin(), nb.end());
            nb.erase(std::unique(nb.begin(), nb.end()), nb.end());
            edge_cnt += static_cast<int>(nb.size());
        }
        if (edge_cnt < 4) return;

        // Identify consumptive placement operators (delete clear(v), add neither any clear(u) nor
        // any agent_at(v)) AND transit-entry/exit facts (go-in / go-out) connecting to G_clear.
        op_consumptive_cell_.assign(nops, -1);
        std::vector<std::uint8_t> cell_has_goal_drop(static_cast<std::size_t>(Vc), 0);
        int goal_drop_cells = 0;
        std::unordered_map<int, std::vector<int>> transit_fact_nbrs;
        std::vector<std::uint8_t> is_transit_op(nops, 0);
        struct RawExitOp {
            int op_id = -1;
            int ag_from = -1;
            int transit_fact = -1;
        };
        std::vector<RawExitOp> raw_exit_ops;

        for (std::size_t oi = 0; oi < nops; ++oi) {
            if ((oi & 8191ULL) == 0ULL) {
                guard.check_periodic(true);
                if (guard.elapsed_sec() >= ana_dl) return;
            }
            const auto& op = task.operators[oi];
            int del_clear_v = -1;
            int del_clear_cnt = 0;
            bool adds_any_clear = false;
            for (int a : op.add_effects) {
                if (a >= 0 && a < NF && fact_to_cell[static_cast<std::size_t>(a)] >= 0) {
                    adds_any_clear = true;
                    break;
                }
            }
            for (int d : op.del_effects) {
                if (d >= 0 && d < NF && !contains_fact(op.add_effects, d)) {
                    const int cv = fact_to_cell[static_cast<std::size_t>(d)];
                    if (cv >= 0) {
                        del_clear_v = cv;
                        ++del_clear_cnt;
                    }
                }
            }
            if (del_clear_cnt == 1 && !adds_any_clear) {
                bool adds_agent_at_v = false;
                for (int a : op.add_effects) {
                    if (a >= 0 && a < NF &&
                        fact_to_agent_cell[static_cast<std::size_t>(a)] == del_clear_v) {
                        adds_agent_at_v = true;
                        break;
                    }
                }
                if (adds_agent_at_v) {
                    // Transit go-in operator: deletes {agent_transit, clear(v)}, adds {agent_v}.
                    is_transit_op[oi] = 1;
                    for (int d : op.del_effects) {
                        if (d >= 0 && d < NF && !contains_fact(op.add_effects, d) &&
                            fact_to_cell[static_cast<std::size_t>(d)] < 0 &&
                            fact_to_agent_cell[static_cast<std::size_t>(d)] < 0) {
                            transit_fact_nbrs[d].push_back(del_clear_v);
                        }
                    }
                } else {
                    // Consumptive placement operator onto cell del_clear_v!
                    op_consumptive_cell_[oi] = del_clear_v;
                    for (int a : op.add_effects) {
                        if (a >= 0 && a < NF && target[static_cast<std::size_t>(a)]) {
                            if (!cell_has_goal_drop[static_cast<std::size_t>(del_clear_v)]) {
                                cell_has_goal_drop[static_cast<std::size_t>(del_clear_v)] = 1;
                                ++goal_drop_cells;
                            }
                            break;
                        }
                    }
                }
            } else if (del_clear_cnt == 0 && adds_any_clear) {
                // Check for go-out operator (deletes agent_v, adds clear(v) + agent_transit).
                int del_ag_v = -1;
                int del_ag_fact = -1;
                for (int d : op.del_effects) {
                    if (d >= 0 && d < NF && !contains_fact(op.add_effects, d) &&
                        fact_to_agent_cell[static_cast<std::size_t>(d)] >= 0) {
                        del_ag_v = fact_to_agent_cell[static_cast<std::size_t>(d)];
                        del_ag_fact = d;
                        break;
                    }
                }
                if (del_ag_v >= 0 &&
                    contains_fact(op.add_effects, clear_fact_[static_cast<std::size_t>(del_ag_v)])) {
                    is_transit_op[oi] = 1;
                    for (int a : op.add_effects) {
                        if (a >= 0 && a < NF && !contains_fact(op.pos_pre, a) &&
                            fact_to_cell[static_cast<std::size_t>(a)] < 0 &&
                            fact_to_agent_cell[static_cast<std::size_t>(a)] < 0) {
                            transit_fact_nbrs[a].push_back(del_ag_v);
                            raw_exit_ops.push_back(
                                RawExitOp{static_cast<int>(oi), del_ag_fact, a});
                        }
                    }
                }
            }
        }
        if (goal_drop_cells < 2) {
            op_consumptive_cell_.clear();
            clear_fact_.clear();
            clear_agent_facts_.clear();
            return;
        }

        // Check which transit facts are external source hubs (used in non-transit, non-drop ops
        // such as lifting crates from a container at loadarea) vs depot-to-depot bridges.
        std::vector<std::uint8_t> is_transit_fact(static_cast<std::size_t>(NF), 0);
        for (const auto& [tf, _] : transit_fact_nbrs) {
            is_transit_fact[static_cast<std::size_t>(tf)] = 1;
        }
        std::vector<std::uint8_t> transit_is_source(static_cast<std::size_t>(NF), 0);
        if (!transit_fact_nbrs.empty()) {
            for (std::size_t oi = 0; oi < nops; ++oi) {
                if ((oi & 16383ULL) == 0ULL) {
                    guard.check_periodic(true);
                    if (guard.elapsed_sec() >= ana_dl) {
                        op_consumptive_cell_.clear();
                        clear_fact_.clear();
                        clear_agent_facts_.clear();
                        return;
                    }
                }
                if (is_transit_op[oi] || op_consumptive_cell_[oi] >= 0) continue;
                const auto& op = task.operators[oi];
                for (int p : op.pos_pre) {
                    if (p >= 0 && p < NF && is_transit_fact[static_cast<std::size_t>(p)]) {
                        transit_is_source[static_cast<std::size_t>(p)] = 1;
                    }
                }
            }
        }

        // Group identical transit-area neighbor sets into unique transit vertices [Vc .. Vc+T-1].
        std::map<std::vector<int>, bool> transit_hub_source;
        for (auto& [tf, nbrs] : transit_fact_nbrs) {
            std::sort(nbrs.begin(), nbrs.end());
            nbrs.erase(std::unique(nbrs.begin(), nbrs.end()), nbrs.end());
            if (nbrs.empty()) continue;
            auto it = transit_hub_source.find(nbrs);
            const bool src = (transit_is_source[static_cast<std::size_t>(tf)] != 0);
            if (it == transit_hub_source.end()) {
                transit_hub_source.emplace(nbrs, src);
            } else if (src) {
                it->second = true;
            }
        }

        const int num_transit = static_cast<int>(transit_hub_source.size());
        clear_num_cells_ = Vc;
        clear_num_nodes_ = Vc + num_transit + 1; // last node R = clear_num_nodes_ - 1
        const int R = clear_num_nodes_ - 1;
        clear_adj_.assign(static_cast<std::size_t>(clear_num_nodes_), {});
        clear_node_is_bridge_.assign(static_cast<std::size_t>(clear_num_nodes_), 0);
        for (int u = 0; u < Vc; ++u) {
            clear_adj_[static_cast<std::size_t>(u)] = cell_edges[static_cast<std::size_t>(u)];
        }
        bool any_source_hub = false;
        for (const auto& [_, is_src] : transit_hub_source) {
            if (is_src) {
                any_source_hub = true;
                break;
            }
        }
        int tidx = Vc;
        for (const auto& [nbrs, is_src] : transit_hub_source) {
            for (int v : nbrs) {
                clear_adj_[static_cast<std::size_t>(tidx)].push_back(v);
                clear_adj_[static_cast<std::size_t>(v)].push_back(tidx);
            }
            if (is_src || !any_source_hub) {
                clear_adj_[static_cast<std::size_t>(R)].push_back(tidx);
                clear_adj_[static_cast<std::size_t>(tidx)].push_back(R);
            } else {
                clear_node_is_bridge_[static_cast<std::size_t>(tidx)] = 1;
            }
            ++tidx;
        }
        if (clear_adj_[static_cast<std::size_t>(R)].empty()) {
            // No transit hub: connect virtual root R to all cells initially occupied by an agent.
            for (int v = 0; v < Vc; ++v) {
                for (int af : clear_agent_facts_[static_cast<std::size_t>(v)]) {
                    if (task.initial_state.test(af)) {
                        clear_adj_[static_cast<std::size_t>(R)].push_back(v);
                        clear_adj_[static_cast<std::size_t>(v)].push_back(R);
                        break;
                    }
                }
            }
        }
        if (clear_adj_[static_cast<std::size_t>(R)].empty()) {
            // Fallback: connect R to any initially-occupied non-clear cell or minimum-degree entry.
            op_consumptive_cell_.clear();
            clear_fact_.clear();
            clear_agent_facts_.clear();
            clear_adj_.clear();
            clear_num_cells_ = 0;
            clear_num_nodes_ = 0;
            return;
        }

        has_consumptive_clear_graph_ = true;
        for (const auto& re : raw_exit_ops) {
            const bool is_src = (transit_is_source[static_cast<std::size_t>(re.transit_fact)] != 0);
            if (!any_source_hub || is_src) {
                clear_agent_exits_[re.ag_from].push_back(ClearAgentExit{re.op_id, is_src});
            }
        }
        update_consumptive_cell_penalties(task.initial_state);

        // Order placement goals deepest-first (decreasing BFS distance from open frontier R,
        // non-articulation first) when goals discriminate distinct cell depths.
        const std::size_t G = goals.size();
        std::vector<int> goal_idx(static_cast<std::size_t>(NF), -1);
        for (std::size_t gi = 0; gi < G; ++gi) {
            goal_idx[static_cast<std::size_t>(goals[gi])] = static_cast<int>(gi);
        }
        std::vector<int> goal_max_dist(G, -1);
        std::vector<int> goal_min_dist(G, std::numeric_limits<int>::max());
        std::vector<std::uint8_t> goal_all_consumptive(G, 1);
        std::vector<int> goal_ach_cnt(G, 0);
        std::vector<std::uint8_t> goal_has_noncut(G, 0);

        for (std::size_t oi = 0; oi < nops; ++oi) {
            if ((oi & 16383ULL) == 0ULL) {
                guard.check_periodic(true);
                if (guard.elapsed_sec() >= ana_dl) return;
            }
            const auto& op = task.operators[oi];
            const int cv = op_consumptive_cell_[oi];
            for (int a : op.add_effects) {
                if (a < 0 || a >= NF) continue;
                const int gi = goal_idx[static_cast<std::size_t>(a)];
                if (gi < 0) continue;
                const std::size_t ugi = static_cast<std::size_t>(gi);
                ++goal_ach_cnt[ugi];
                if (cv < 0) {
                    goal_all_consumptive[ugi] = 0;
                } else {
                    const int d = clear_dist_buf_[static_cast<std::size_t>(cv)];
                    if (d >= 0) {
                        goal_max_dist[ugi] = std::max(goal_max_dist[ugi], d);
                        goal_min_dist[ugi] = std::min(goal_min_dist[ugi], d);
                    }
                    if (!clear_art_buf_[static_cast<std::size_t>(cv)]) {
                        goal_has_noncut[ugi] = 1;
                    }
                }
            }
        }
        int min_gd = std::numeric_limits<int>::max();
        int max_gd = -1;
        for (std::size_t gi = 0; gi < G; ++gi) {
            if (goal_ach_cnt[gi] > 0 && goal_all_consumptive[gi] &&
                goal_min_dist[gi] < std::numeric_limits<int>::max()) {
                min_gd = std::min(min_gd, goal_min_dist[gi]);
                max_gd = std::max(max_gd, goal_min_dist[gi]);
            }
        }
        if (max_gd >= 0 && min_gd < max_gd) {
            std::vector<std::size_t> perm(G);
            for (std::size_t i = 0; i < G; ++i) perm[i] = i;
            std::stable_sort(perm.begin(), perm.end(), [&](std::size_t a, std::size_t b) {
                const int da =
                    (goal_ach_cnt[a] > 0 && goal_all_consumptive[a] && goal_max_dist[a] >= 0)
                        ? goal_max_dist[a]
                        : -1;
                const int db =
                    (goal_ach_cnt[b] > 0 && goal_all_consumptive[b] && goal_max_dist[b] >= 0)
                        ? goal_max_dist[b]
                        : -1;
                const int na = goal_has_noncut[a] ? 0 : 1;
                const int nb = goal_has_noncut[b] ? 0 : 1;
                return std::tuple{-da, na} < std::tuple{-db, nb};
            });
            std::vector<int> reordered;
            reordered.reserve(G);
            for (std::size_t idx : perm) reordered.push_back(goals[idx]);
            goals.swap(reordered);
            has_consumptive_goal_order_ = true;
        }
    }

    // Domain-independent corridor deadlock recovery for consumptive guarded-graph tasks with
    // transit exits: evacuate mobile agents currently occupying guarded cells along shortest
    // clear-cell paths (nearest-to-exit first) out to a source transit hub using verified
    // concrete operators. Returns true iff at least one agent exited.
    bool evacuate_agents_to_transit() {
        if (!has_consumptive_clear_graph_ || clear_agent_exits_.empty() ||
            clear_agent_moves_.empty()) {
            return false;
        }
        bool any_moved = false;
        std::vector<int> scratch_fired;
        State next_ws(task.num_facts);

        for (int iter = 0; iter < clear_num_cells_; ++iter) {
            update_consumptive_cell_penalties(state);
            // Collect all (dist, cell, ag_fact) currently inside G_clear, closest to exit first.
            std::vector<std::tuple<int, int, int>> inside;
            for (int v = 0; v < clear_num_cells_; ++v) {
                const int dv = clear_dist_buf_[static_cast<std::size_t>(v)];
                if (dv < 0) continue;
                for (int af : clear_agent_facts_[static_cast<std::size_t>(v)]) {
                    if (state.test(af)) {
                        inside.emplace_back(dv, v, af);
                    }
                }
            }
            if (inside.empty()) break;
            std::sort(inside.begin(), inside.end());

            bool moved_one = false;
            for (const auto& [dv, start_cell, start_af] : inside) {
                (void)dv;
                (void)start_cell;
                // BFS over this agent's move operators through currently clear cells to an exit.
                std::unordered_map<int, std::pair<int, int>> par; // ag_f -> (prev_ag_f, op_id)
                std::vector<int> q;
                par[start_af] = {-1, -1};
                q.push_back(start_af);
                int exit_af = -1;
                int exit_op = -1;

                for (std::size_t qi = 0; qi < q.size() && exit_op < 0; ++qi) {
                    const int cur_af = q[qi];
                    auto eit = clear_agent_exits_.find(cur_af);
                    if (eit != clear_agent_exits_.end()) {
                        for (const auto& ex : eit->second) {
                            const auto& eop = task.operators[static_cast<std::size_t>(ex.op_id)];
                            // Verify no extra non-satisfied preconditions besides cur_af.
                            bool pre_ok = true;
                            for (int p : eop.pos_pre) {
                                if (p != cur_af && !state.test(p)) {
                                    pre_ok = false;
                                    break;
                                }
                            }
                            for (int np : eop.neg_pre) {
                                if (state.test(np)) {
                                    pre_ok = false;
                                    break;
                                }
                            }
                            if (pre_ok) {
                                exit_af = cur_af;
                                exit_op = ex.op_id;
                                break;
                            }
                        }
                        if (exit_op >= 0) break;
                    }
                    auto mit = clear_agent_moves_.find(cur_af);
                    if (mit == clear_agent_moves_.end()) continue;
                    for (const auto& mv : mit->second) {
                        if (!state.test(clear_fact_[static_cast<std::size_t>(mv.cell_to)])) {
                            continue;
                        }
                        if (par.find(mv.ag_to) != par.end()) continue;
                        par[mv.ag_to] = {cur_af, mv.op_id};
                        q.push_back(mv.ag_to);
                    }
                }
                if (exit_op < 0) continue;

                std::vector<int> ops;
                ops.push_back(exit_op);
                for (int cur = exit_af; cur != start_af;) {
                    const auto [prev_af, op_id] = par[cur];
                    ops.push_back(op_id);
                    cur = prev_af;
                }
                std::reverse(ops.begin(), ops.end());
                if (plan.size() + ops.size() >= 50000ULL) return any_moved;

                // Concrete replay verification before committing.
                State test_s = state;
                bool ok = true;
                for (int oid : ops) {
                    const auto& op = task.operators[static_cast<std::size_t>(oid)];
                    if (!task.is_applicable(op, test_s)) {
                        ok = false;
                        break;
                    }
                    task.apply(op, test_s, next_ws, scratch_fired);
                    test_s.words.swap(next_ws.words);
                }
                if (!ok) continue;

                state = std::move(test_s);
                for (int oid : ops) plan.push_back(oid);
                any_moved = true;
                moved_one = true;
                break;
            }
            if (!moved_one) break;
        }
        if (any_moved) {
            clear_last_action();
            clear_keep_facts();
            ++cur_ban_stamp;
        }
        return any_moved;
    }

    std::uint32_t next_eval_stamp() noexcept {
        if (++cur_eval_stamp_ >= std::numeric_limits<std::uint32_t>::max() - 2U) {
            for (auto& eos : eval_op_state_) eos.stamp = 0U;
            std::fill(fact_eval_stamp_.begin(), fact_eval_stamp_.end(), 0U);
            cur_eval_stamp_ = 1U;
        }
        return cur_eval_stamp_;
    }

    int fact_distance(int f) const noexcept {
        if (f < 0 || f > task.num_facts) return infinity;
        const std::size_t uf = static_cast<std::size_t>(f);
        if (use_v28_agenda && !fact_eval_stamp_.empty()) {
            return (fact_eval_stamp_[uf] == cur_eval_stamp_) ? distance[uf] : infinity;
        }
        return distance[uf];
    }

    void ensure_eval_buffers() {
        if (!use_v28_agenda) return;
        const std::size_t nops = task.operators.size();
        const std::size_t nfacts = static_cast<std::size_t>(task.num_facts) + 1ULL;
        if (eval_op_state_.size() != nops) {
            eval_op_state_.resize(nops);
            eval_op_meta_.resize(nops);
            op_inline_adds_.resize(nops);
            op_has_neg_pre_.resize(nops);
            op_add_off_.resize(nops + 1ULL);
            int total_adds = 0;
            for (std::size_t oi = 0; oi < nops; ++oi) {
                const auto& op = task.operators[oi];
                eval_op_state_[oi] = EvalOpState{
                    0U, 0U, 0U, static_cast<std::uint8_t>(std::min(arity[oi], 255))};
                eval_op_meta_[oi] = EvalOpMeta{
                    op.cost,
                    static_cast<std::uint32_t>(op.del_effects.size()),
                    -static_cast<std::int32_t>(op.add_effects.size())};
                const std::size_t na = op.add_effects.size();
                if (na == 0ULL) {
                    op_inline_adds_[oi] = InlineAdds{-1, -1};
                } else if (na == 1ULL) {
                    op_inline_adds_[oi] = InlineAdds{op.add_effects[0], -1};
                } else if (na == 2ULL) {
                    op_inline_adds_[oi] = InlineAdds{op.add_effects[0], op.add_effects[1]};
                } else {
                    op_inline_adds_[oi] = InlineAdds{op.add_effects[0], -2};
                }
                op_has_neg_pre_[oi] = op.neg_pre.empty() ? 0U : 1U;
                op_add_off_[oi] = total_adds;
                total_adds += static_cast<int>(na);
            }
            op_add_off_[nops] = total_adds;
            op_add_data_.resize(static_cast<std::size_t>(total_adds));
            int pos = 0;
            for (std::size_t oi = 0; oi < nops; ++oi) {
                for (int add : task.operators[oi].add_effects) {
                    op_add_data_[static_cast<std::size_t>(pos++)] = add;
                }
            }
        }
        if (fact_eval_stamp_.size() != nfacts) {
            fact_eval_stamp_.assign(nfacts, 0U);
            cur_eval_stamp_ = 0U;
        }
    }

    void ensure_adders_csr() {
        if (!add_offset.empty()) return;
        const std::size_t nf = static_cast<std::size_t>(task.num_facts);
        add_offset.assign(nf + 1ULL, 0);
        for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
            for (int af : task.operators[oi].add_effects) {
                if (af >= 0 && af < task.num_facts) {
                    ++add_offset[static_cast<std::size_t>(af) + 1ULL];
                }
            }
        }
        for (std::size_t i = 1; i <= nf; ++i) {
            add_offset[i] += add_offset[i - 1];
        }
        adders.resize(static_cast<std::size_t>(add_offset[nf]));
        std::vector<int> wpos = add_offset;
        for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
            for (int af : task.operators[oi].add_effects) {
                if (af >= 0 && af < task.num_facts) {
                    adders[static_cast<std::size_t>(wpos[static_cast<std::size_t>(af)]++)] =
                        static_cast<int>(oi);
                }
            }
        }
    }

    void ensure_gbfs_buffers() {
        const std::size_t nops = task.operators.size();
        const std::size_t nfacts = static_cast<std::size_t>(task.num_facts);
        if (gbfs_rp_fact_stamp_.size() != nfacts) {
            gbfs_rp_fact_stamp_.assign(nfacts, 0);
            gbfs_cur_rp_stamp_ = 0;
        }
        if (gbfs_rp_op_stamp_.size() != nops) {
            gbfs_rp_op_stamp_.assign(nops, 0);
            gbfs_cur_rp_stamp_ = 0;
        }
        if (gbfs_app_state_.size() != nops) {
            gbfs_app_state_.resize(nops);
            for (std::size_t oi = 0; oi < nops; ++oi) {
                gbfs_app_state_[oi] = GbfsAppOpState{
                    0, 0, 0U, static_cast<std::uint16_t>(arity[oi])};
            }
            gbfs_cur_app_stamp_ = 0;
            gbfs_cur_pref_stamp_ = 0;
        }
    }

    void ensure_wave_clock_tables(int cid) {
        if (wave_cached_cid_ == cid) return;
        wave_cached_cid_ = cid;
        const std::size_t nops = task.operators.size();
        const int NF = task.num_facts;
        wave_op_clock_req_.assign(nops, -1);
        wave_op_clock_add_.assign(nops, -1);
        wave_clock_free_ops_.clear();
        wave_clock_free_ops_.reserve(std::min<std::size_t>(nops, 16384ULL));
        for (std::size_t oi = 0; oi < nops; ++oi) {
            const auto& op = task.operators[oi];
            int min_req = -1;
            for (int pf : op.pos_pre) {
                if (pf >= 0 && pf < NF && edf_clock_id_[static_cast<std::size_t>(pf)] == cid) {
                    const int r = edf_clock_rank_[static_cast<std::size_t>(pf)];
                    min_req = (min_req < 0) ? r : std::min(min_req, r);
                }
            }
            int max_add = -1;
            for (int af : op.add_effects) {
                if (af >= 0 && af < NF && edf_clock_id_[static_cast<std::size_t>(af)] == cid &&
                    !contains_fact(op.pos_pre, af)) {
                    max_add = std::max(max_add, edf_clock_rank_[static_cast<std::size_t>(af)]);
                }
            }
            wave_op_clock_req_[oi] = min_req;
            wave_op_clock_add_[oi] = max_add;
            if (min_req < 0) {
                wave_clock_free_ops_.push_back(static_cast<int>(oi));
            }
        }
        if (wave_op_dedup_stamp_.size() != nops) {
            wave_op_dedup_stamp_.assign(nops, 0);
            wave_cur_dedup_stamp_ = 0;
        }
        if (wave_target_stamp_.size() != static_cast<std::size_t>(NF) + 1ULL) {
            wave_target_stamp_.assign(static_cast<std::size_t>(NF) + 1ULL, 0);
            wave_cur_target_stamp_ = 0;
        }
        if (wave_rp_needed_stamp_.size() != static_cast<std::size_t>(NF)) {
            wave_rp_needed_stamp_.assign(static_cast<std::size_t>(NF), 0);
            wave_cur_rp_needed_stamp_ = 0;
        }
        ensure_eval_buffers();
        ensure_gbfs_buffers();
    }

    int current_clock_rank(const State& s, int cid) const noexcept {
        if (cid < 0 || static_cast<std::size_t>(cid) >= edf_clock_facts_.size()) return -1;
        const auto& cfacts = edf_clock_facts_[static_cast<std::size_t>(cid)];
        for (std::size_t r = 0; r < cfacts.size(); ++r) {
            if (s.test(cfacts[r])) return static_cast<int>(r);
        }
        return -1;
    }

    void refresh_sat_goals(const std::vector<int>& goals) {
        int sat = 0;
        for (int g : goals) {
            if (state.test(g)) ++sat;
        }
        cur_sat_goals = sat;
        if (cur_sat_goals > best_sat_goals) {
            best_sat_goals = cur_sat_goals;
            last_sat_improve_sec = guard.elapsed_sec();
            if (use_v30_agenda_ && monotonic_fallback_enabled) {
                reset_mono_progress_stall();
            }
        }
    }

    static bool contains_fact(const std::vector<int>& vec, int f) noexcept {
        for (int x : vec) {
            if (x == f) return true;
        }
        return false;
    }

    // Exact 1-step reversal check against the immediately preceding action within the
    // current goal: true iff op strictly deletes all facts added by last_op and re-adds
    // all facts deleted by last_op (avoiding false positives on partial overlaps).
    bool is_exact_reversal(const GroundOperator& op) const noexcept {
        if ((last_strict_add.empty() && last_strict_del.empty()) ||
            last_strict_add.size() > 32 || last_strict_del.size() > 32) {
            return false;
        }
        if (op.del_effects.size() < last_strict_add.size() ||
            op.add_effects.size() < last_strict_del.size()) {
            return false;
        }
        for (int f : last_strict_add) {
            if (!contains_fact(op.del_effects, f) || contains_fact(op.add_effects, f)) {
                return false;
            }
        }
        for (int f : last_strict_del) {
            if (!contains_fact(op.add_effects, f)) {
                return false;
            }
        }
        return true;
    }

    // Non-negative soft penalty evaluated lazily only for operators whose preconditions
    // all become reachable in propagate(), preserving monotone weighted Dijkstra.
    int ordered_op_penalty(int a, const GroundOperator& op) const noexcept {
        int pen = 0;
        if (cur_ban_stamp > 0 && banned_op_stamp[static_cast<std::size_t>(a)] == cur_ban_stamp) {
            pen += 512;
        }
        int prot_pen = 0;
        int keep_pen = 0;
        for (int d : op.del_effects) {
            if (d < 0 || d >= task.num_facts) continue;
            const std::size_t ud = static_cast<std::size_t>(d);
            const bool is_prot =
                (cur_protected_stamp > 0 && protected_stamp[ud] == cur_protected_stamp &&
                 state.test(d));
            const bool is_keep = (cur_keep_stamp > 0 && keep_stamp[ud] == cur_keep_stamp);
            if ((is_prot || is_keep) && !contains_fact(op.add_effects, d)) {
                if (is_prot && prot_pen < 64) prot_pen += 16;
                if (is_keep && keep_pen < 32) keep_pen += 8;
            }
        }
        pen += prot_pen + keep_pen;
        if (is_exact_reversal(op)) {
            pen += 8;
        }
        return pen;
    }

    void clear_last_action() {
        last_strict_add.clear();
        last_strict_del.clear();
    }

    void clear_keep_facts() {
        ++cur_keep_stamp;
    }

    void set_keep_facts_for_blocked(const GroundOperator& op) {
        ++cur_keep_stamp;
        for (int p : op.pos_pre) {
            if (p >= 0 && p < task.num_facts && state.test(p)) {
                keep_stamp[static_cast<std::size_t>(p)] = cur_keep_stamp;
            }
        }
    }

    // Apply op under PDDL add-after-delete semantics and test visited. If the successor
    // hits a visited cycle, roll back state in O(|eff|) and set hit_cycle = true.
    bool apply_and_record(int a, bool& hit_cycle) {
        hit_cycle = false;
        const auto& op = task.operators[static_cast<std::size_t>(a)];
        if (plan.size() >= 50000 || expired()) return false;
        tmp_flipped_del.clear();
        tmp_flipped_add.clear();
        for (int d : op.del_effects) {
            if (state.test(d) && !contains_fact(op.add_effects, d)) {
                state.clear(d);
                tmp_flipped_del.push_back(d);
            }
        }
        for (int p : op.add_effects) {
            if (!state.test(p)) {
                state.set(p);
                tmp_flipped_add.push_back(p);
            }
        }
        std::size_t h = StateHash{}(state);
        if (ordered_mode) {
            h = mix_state_goal_hash(h, current_goal);
        }
        // Even a hash collision only causes a fallback to normal search.
        if (!visited.insert(h).second) {
            for (int p : tmp_flipped_add) state.clear(p);
            for (int d : tmp_flipped_del) state.set(d);
            hit_cycle = true;
            return false;
        }
        plan.push_back(a);
        for (int d : tmp_flipped_del) {
            if (target[static_cast<std::size_t>(d)]) --cur_sat_goals;
        }
        for (int p : tmp_flipped_add) {
            if (target[static_cast<std::size_t>(p)]) ++cur_sat_goals;
        }
        if (cur_sat_goals > best_sat_goals) {
            best_sat_goals = cur_sat_goals;
            last_sat_improve_sec = guard.elapsed_sec();
            if (use_v30_agenda_ && monotonic_fallback_enabled) {
                reset_mono_progress_stall();
            }
        }
        if (ordered_mode) {
            last_strict_add = tmp_flipped_add;
            last_strict_del = tmp_flipped_del;
        }
        return true;
    }

    // Fast O(1)-capped 1-step applicability repair when blocked_op fails exactly one
    // positive precondition (and zero negative preconditions) after a preceding step.
    int find_one_step_repair(int blocked_op_id) const {
        if (!ordered_mode || last_strict_add.empty()) return -1;
        const auto& bop = task.operators[static_cast<std::size_t>(blocked_op_id)];
        for (int np : bop.neg_pre) {
            if (state.test(np)) return -1;
        }
        int missing = -1;
        for (int p : bop.pos_pre) {
            if (!state.test(p)) {
                if (missing >= 0) return -1;
                missing = p;
            }
        }
        if (missing < 0) return -1;

        int best_r = -1;
        std::tuple<std::size_t, int, int> best_key{};
        int scanned = 0;
        constexpr int kScanCap = 4096;

        for (int fa : last_strict_add) {
            if (fa < 0 || fa >= task.num_facts) continue;
            for (int j = offset[fa]; j < offset[fa + 1] && scanned < kScanCap; ++j, ++scanned) {
                const int r = consumers[j];
                if (r == blocked_op_id) continue;
                if (cur_ban_stamp > 0 &&
                    banned_op_stamp[static_cast<std::size_t>(r)] == cur_ban_stamp) {
                    continue;
                }
                const auto& rop = task.operators[static_cast<std::size_t>(r)];
                if (!contains_fact(rop.add_effects, missing)) continue;
                if (!task.is_applicable(rop, state)) continue;
                if (is_exact_reversal(rop)) continue;

                bool safe = true;
                for (int d : rop.del_effects) {
                    if (contains_fact(rop.add_effects, d)) continue;
                    if (contains_fact(bop.pos_pre, d)) {
                        safe = false;
                        break;
                    }
                    if (cur_protected_stamp > 0 && d >= 0 && d < task.num_facts &&
                        protected_stamp[static_cast<std::size_t>(d)] == cur_protected_stamp &&
                        state.test(d)) {
                        safe = false;
                        break;
                    }
                }
                if (!safe) continue;
                for (int np : bop.neg_pre) {
                    if (contains_fact(rop.add_effects, np)) {
                        safe = false;
                        break;
                    }
                }
                if (!safe) continue;

                const auto key = std::tuple{rop.del_effects.size(),
                                            -static_cast<int>(rop.add_effects.size()), r};
                if (best_r < 0 || key < best_key) {
                    best_r = r;
                    best_key = key;
                }
            }
            if (scanned >= kScanCap) break;
        }
        return best_r;
    }

    bool propagate(int& goal, bool nearest) {
        if (has_consumptive_clear_graph_) {
            update_consumptive_cell_penalties(state);
        }
        const bool stamped = use_v28_agenda;
        std::uint32_t est = 0U;
        if (stamped) {
            ensure_eval_buffers();
            est = next_eval_stamp();
        } else {
            remaining = arity;
            std::fill(distance.begin(), distance.end(), infinity);
            std::fill(cost.begin(), cost.end(), 1);
        }
        for (int b = 0; b <= max_bucket_used; ++b)
            buckets[static_cast<std::size_t>(b)].clear();
        max_bucket_used = 0;
        auto seed = [&](int f) {
            const std::size_t uf = static_cast<std::size_t>(f);
            if (stamped) fact_eval_stamp_[uf] = est;
            distance[uf] = 0;
            supporter[uf] = -1;
            buckets[0].push_back(f);
        };
        seed(task.num_facts); // sentinel for actions without positive preconditions
        for (std::size_t i = 0; i < state.words.size(); ++i) {
            for (auto bits = state.words[i]; bits; bits &= bits - 1)
                seed(static_cast<int>(64 * i + std::countr_zero(bits)));
        }
        auto get_dist = [&](int f) noexcept -> int {
            const std::size_t uf = static_cast<std::size_t>(f);
            return (!stamped || fact_eval_stamp_[uf] == est) ? distance[uf] : infinity;
        };
        for (int d = 0; d < infinity; ++d) {
            const int gd = get_dist(goal);
            if (!nearest && gd <= d) return true;
            if (nearest && gd == d) return true;
            for (int f : buckets[static_cast<std::size_t>(d)]) {
                if (distance[static_cast<std::size_t>(f)] != d) continue;
                if (nearest && d && target[static_cast<std::size_t>(f)] &&
                    (!use_v29_agenda || fact_deferred_.empty() ||
                     !fact_deferred_[static_cast<std::size_t>(f)])) {
                    goal = f;
                    return true;
                }
                for (int j = offset[static_cast<std::size_t>(f)];
                     j < offset[static_cast<std::size_t>(f) + 1]; ++j) {
                    if ((j & 16383) == 0 && expired()) return false;
                    int a = consumers[static_cast<std::size_t>(j)];
                    const std::size_t ua = static_cast<std::size_t>(a);
                    int eff_cost = 0;
                    if (stamped) {
                        auto& eos = eval_op_state_[ua];
                        const bool fresh = (eos.stamp == est);
                        eos.stamp = est;
                        const int rem_a =
                            (fresh ? static_cast<int>(eos.rem) : static_cast<int>(eos.arity)) - 1;
                        eff_cost = (fresh ? static_cast<int>(eos.cost) : 1) + d;
                        eos.rem = static_cast<std::uint8_t>(rem_a);
                        eos.cost = static_cast<std::uint16_t>(std::min(eff_cost, infinity));
                        if (rem_a != 0 || eff_cost >= infinity) continue;
                        if (!nearest && eff_cost > get_dist(goal)) continue;
                        const int abeg = op_add_off_[ua];
                        const int aend = op_add_off_[ua + 1ULL];
                        bool any_imp = false;
                        for (int idx = abeg; idx < aend; ++idx) {
                            if (eff_cost <= get_dist(op_add_data_[static_cast<std::size_t>(idx)])) {
                                any_imp = true;
                                break;
                            }
                        }
                        if (!any_imp) continue;
                    } else {
                        cost[ua] += d;
                        if (--remaining[ua] || cost[ua] >= infinity) continue;
                        eff_cost = cost[ua];
                    }
                    if (ordered_mode) {
                        eff_cost += ordered_op_penalty(a, task.operators[ua]);
                        if (eff_cost >= infinity) continue;
                    }
                    if (has_consumptive_clear_graph_) {
                        const int cv = op_consumptive_cell_[ua];
                        if (cv >= 0) {
                            eff_cost += cell_penalty_[static_cast<std::size_t>(cv)];
                            if (eff_cost >= infinity) continue;
                        }
                        const auto& op = task.operators[ua];
                        for (int d : op.del_effects) {
                            if (d >= 0 && d < task.num_facts &&
                                target[static_cast<std::size_t>(d)] && state.test(d) &&
                                !contains_fact(op.add_effects, d)) {
                                eff_cost += 1024;
                                break;
                            }
                        }
                        if (eff_cost >= infinity) continue;
                    }
                    if (!nearest && eff_cost > get_dist(goal)) continue;
                    const int abeg = stamped ? op_add_off_[ua] : 0;
                    const int aend = stamped
                                         ? op_add_off_[ua + 1ULL]
                                         : static_cast<int>(task.operators[ua].add_effects.size());
                    const int* add_ptr = stamped
                                             ? op_add_data_.data()
                                             : task.operators[ua].add_effects.data();
                    for (int idx = abeg; idx < aend; ++idx) {
                        const int add = add_ptr[static_cast<std::size_t>(idx)];
                        const std::size_t uadd = static_cast<std::size_t>(add);
                        const int old_d = get_dist(add);
                        if (eff_cost > old_d) continue;
                        if (eff_cost == old_d) {
                            if (supporter[uadd] < 0) continue;
                            const int prev_a = supporter[uadd];
                            if (stamped) {
                                const auto& m_cur = eval_op_meta_[ua];
                                const auto& m_prev =
                                    eval_op_meta_[static_cast<std::size_t>(prev_a)];
                                if (use_v24_agenda && has_resource_chains) {
                                    if (std::tuple{op_res_fit[ua], m_cur.ndels, m_cur.neg_nadds} >=
                                        std::tuple{op_res_fit[static_cast<std::size_t>(prev_a)],
                                                   m_prev.ndels, m_prev.neg_nadds}) {
                                        continue;
                                    }
                                } else {
                                    if (std::pair{m_cur.ndels, m_cur.neg_nadds} >=
                                        std::pair{m_prev.ndels, m_prev.neg_nadds}) {
                                        continue;
                                    }
                                }
                            } else {
                                const auto& op = task.operators[ua];
                                const auto& prev_op =
                                    task.operators[static_cast<std::size_t>(prev_a)];
                                if (use_v24_agenda && has_resource_chains) {
                                    auto key24 = [&](int oid, const GroundOperator& u) {
                                        return std::tuple{op_res_fit[static_cast<std::size_t>(oid)],
                                                          u.del_effects.size(),
                                                          -int(u.add_effects.size())};
                                    };
                                    if (key24(a, op) >= key24(prev_a, prev_op)) continue;
                                } else {
                                    auto key = [](const GroundOperator& u) {
                                        return std::pair{u.del_effects.size(),
                                                         -int(u.add_effects.size())};
                                    };
                                    if (key(op) >= key(prev_op)) continue;
                                }
                            }
                        } else {
                            if (eff_cost > max_bucket_used) max_bucket_used = eff_cost;
                            buckets[static_cast<std::size_t>(eff_cost)].push_back(add);
                            if (stamped) fact_eval_stamp_[uadd] = est;
                            distance[uadd] = eff_cost;
                        }
                        supporter[uadd] = a;
                    }
                }
            }
        }
        return false;
    }

    // Prefer a consumed prerequisite to a reusable one. For example, get
    // cargo aboard before moving the vehicle to its destination.
    AdvanceStatus advance(int goal) {
        auto before = plan.size();
        last_cycle_op = -1;
        stack.assign(1, goal);
        while (!stack.empty()) {
            int f = stack.back();
            stack.pop_back();
            if (f < 0) {
                int a = ~f;
                const auto& op = task.operators[static_cast<std::size_t>(a)];
                if (!task.is_applicable(op, state)) {
                    if (ordered_mode) {
                        const int repair = find_one_step_repair(a);
                        if (repair >= 0) {
                            bool rep_cycle = false;
                            if (apply_and_record(repair, rep_cycle) &&
                                task.is_applicable(op, state)) {
                                bool op_cycle = false;
                                if (!apply_and_record(a, op_cycle)) {
                                    if (op_cycle) {
                                        last_cycle_op = a;
                                        return plan.size() > before ? AdvanceStatus::Progress
                                                                    : AdvanceStatus::Cycle;
                                    }
                                    return AdvanceStatus::Failed;
                                }
                                clear_keep_facts();
                                continue;
                            }
                            if (!rep_cycle) return AdvanceStatus::Failed;
                            if (plan.size() == before) {
                                last_cycle_op = repair;
                                return AdvanceStatus::Cycle;
                            }
                        }
                        set_keep_facts_for_blocked(op);
                    }
                    break;
                }
                bool hit_cycle = false;
                if (!apply_and_record(a, hit_cycle)) {
                    if (hit_cycle) {
                        last_cycle_op = a;
                        if (ordered_mode && plan.size() > before) {
                            return AdvanceStatus::Progress;
                        }
                        return AdvanceStatus::Cycle;
                    }
                    return AdvanceStatus::Failed;
                }
                if (ordered_mode) {
                    clear_keep_facts();
                }
                continue;
            }
            if (state.test(f)) continue;
            int a = supporter[f];
            if (a < 0) continue;
            supporter[f] = -1;
            const auto& op = task.operators[static_cast<std::size_t>(a)];
            stack.push_back(~a); // negative entries execute after the prerequisites
            auto start = stack.size();
            for (int p : op.pos_pre)
                if (supporter[p] >= 0) stack.push_back(p);
            const std::size_t n_pre = stack.size() - start;
            if (use_v23_goal_order && n_pre >= 2 && n_pre <= 16) {
                // Order prerequisites that interfere with another prerequisite's supporter
                // AFTER that prerequisite (placed earlier in LIFO stack).
                std::array<int, 16> pre_slice{};
                std::array<int, 16> blocks_cnt{};
                std::array<std::size_t, 16> idx_order{};
                for (std::size_t i = 0; i < n_pre; ++i) {
                    pre_slice[i] = stack[start + i];
                    idx_order[i] = i;
                }
                for (std::size_t i = 0; i < n_pre; ++i) {
                    const int pi = pre_slice[i];
                    for (std::size_t j = 0; j < n_pre; ++j) {
                        if (i == j) continue;
                        const int aq = supporter[pre_slice[j]];
                        if (aq < 0) continue;
                        const auto& opq = task.operators[static_cast<std::size_t>(aq)];
                        bool blocks_j = false;
                        if (std::find(opq.del_effects.begin(), opq.del_effects.end(), pi) !=
                                opq.del_effects.end() &&
                            std::find(opq.add_effects.begin(), opq.add_effects.end(), pi) ==
                                opq.add_effects.end()) {
                            blocks_j = true;
                        } else if (mutex_oracle.active()) {
                            for (int r : opq.pos_pre) {
                                if (mutex_oracle.are_mutex(pi, r)) {
                                    blocks_j = true;
                                    break;
                                }
                            }
                        }
                        if (blocks_j) ++blocks_cnt[i];
                    }
                }
                auto priority_idx = [&](std::size_t idx) {
                    const int p = pre_slice[idx];
                    const auto& del = op.del_effects;
                    return std::tuple{blocks_cnt[idx],
                                      std::find(del.begin(), del.end(), p) == del.end(),
                                      -distance[p], producers[p]};
                };
                std::sort(idx_order.begin(),
                          idx_order.begin() + static_cast<std::ptrdiff_t>(n_pre),
                          [&](std::size_t x, std::size_t y) {
                              return priority_idx(y) < priority_idx(x);
                          });
                for (std::size_t i = 0; i < n_pre; ++i) {
                    stack[start + i] = pre_slice[idx_order[i]];
                }
            } else {
                auto priority = [&](int p) {
                    auto& del = op.del_effects;
                    return std::tuple{std::find(del.begin(), del.end(), p) == del.end(),
                                      -distance[p], producers[p]};
                };
                std::sort(stack.begin() + static_cast<std::ptrdiff_t>(start), stack.end(),
                          [&](int x, int y) { return priority(y) < priority(x); });
            }
        }
        return plan.size() > before ? AdvanceStatus::Progress : AdvanceStatus::Failed;
    }

    // Koehler-Hoffmann (2000) reasonable goal ordering via goal-interference graph
    // over CommonPre / CommonDel / CommonAdd and verified lifted-invariant mutex groups.
    // Returns true iff at least one directed goal-interference ordering edge was discovered.
    bool order_goals_koehler_hoffmann(std::vector<int>& goals, const std::vector<int>& difficulty) {
        const std::size_t G = goals.size();
        if (G < 2 || G > 4096) return false;
        const double order_deadline =
            std::min(deadline, guard.elapsed_sec() + std::min(1.0, std::max(0.05, (deadline - guard.elapsed_sec()) * 0.25)));

        std::vector<int> goal_index(static_cast<std::size_t>(task.num_facts), -1);
        for (std::size_t i = 0; i < G; ++i) {
            const int g = goals[i];
            if (g >= 0 && g < task.num_facts) {
                goal_index[static_cast<std::size_t>(g)] = static_cast<int>(i);
            }
        }

        std::vector<std::vector<int>> common_pre(G);
        std::vector<std::vector<int>> common_del(G);
        std::vector<std::vector<int>> common_add(G);
        std::vector<int> ach_count(G, 0);
        std::vector<int> sorted_pre;
        std::vector<int> sorted_add;
        std::vector<int> eff_del;
        std::vector<int> tmp_inter;

        auto ensure_sorted_unique = [](const std::vector<int>& src, std::vector<int>& dst) {
            dst = src;
            if (!std::is_sorted(dst.begin(), dst.end())) {
                std::sort(dst.begin(), dst.end());
            }
            dst.erase(std::unique(dst.begin(), dst.end()), dst.end());
        };

        for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
            if ((oi & 4095ULL) == 0ULL) {
                guard.check_periodic(true);
                if (guard.elapsed_sec() >= order_deadline) return false;
            }
            const auto& op = task.operators[oi];
            bool touches_goal = false;
            for (int af : op.add_effects) {
                if (af >= 0 && af < task.num_facts &&
                    goal_index[static_cast<std::size_t>(af)] >= 0) {
                    touches_goal = true;
                    break;
                }
            }
            if (!touches_goal) continue;

            ensure_sorted_unique(op.pos_pre, sorted_pre);
            ensure_sorted_unique(op.add_effects, sorted_add);
            eff_del.clear();
            for (int df : op.del_effects) {
                if (!std::binary_search(sorted_add.begin(), sorted_add.end(), df)) {
                    eff_del.push_back(df);
                }
            }
            if (eff_del.size() > 1) {
                std::sort(eff_del.begin(), eff_del.end());
                eff_del.erase(std::unique(eff_del.begin(), eff_del.end()), eff_del.end());
            }

            for (int af : sorted_add) {
                if (af < 0 || af >= task.num_facts) continue;
                const int gi = goal_index[static_cast<std::size_t>(af)];
                if (gi < 0) continue;
                const std::size_t ugi = static_cast<std::size_t>(gi);
                if (ach_count[ugi] == 0) {
                    common_pre[ugi] = sorted_pre;
                    common_del[ugi] = eff_del;
                    common_add[ugi] = sorted_add;
                } else {
                    if (!common_pre[ugi].empty()) {
                        tmp_inter.clear();
                        std::set_intersection(common_pre[ugi].begin(), common_pre[ugi].end(),
                                              sorted_pre.begin(), sorted_pre.end(),
                                              std::back_inserter(tmp_inter));
                        common_pre[ugi].swap(tmp_inter);
                    }
                    if (!common_del[ugi].empty()) {
                        tmp_inter.clear();
                        std::set_intersection(common_del[ugi].begin(), common_del[ugi].end(),
                                              eff_del.begin(), eff_del.end(),
                                              std::back_inserter(tmp_inter));
                        common_del[ugi].swap(tmp_inter);
                    }
                    if (!common_add[ugi].empty()) {
                        tmp_inter.clear();
                        std::set_intersection(common_add[ugi].begin(), common_add[ugi].end(),
                                              sorted_add.begin(), sorted_add.end(),
                                              std::back_inserter(tmp_inter));
                        common_add[ugi].swap(tmp_inter);
                    }
                }
                ++ach_count[ugi];
            }
        }

        // Index goals by verified lifted-invariant mutex groups
        std::vector<std::vector<int>> mgroup_goals;
        if (mutex_oracle.active()) {
            for (std::size_t j = 0; j < G; ++j) {
                if ((j & 255ULL) == 0ULL) {
                    guard.check_periodic(true);
                    if (guard.elapsed_sec() >= order_deadline) return false;
                }
                const auto& gids = mutex_oracle.get_mgroups(goals[j]);
                for (int gid : gids) {
                    if (static_cast<std::size_t>(gid) >= mgroup_goals.size()) {
                        mgroup_goals.resize(static_cast<std::size_t>(gid) + 1);
                    }
                    mgroup_goals[static_cast<std::size_t>(gid)].push_back(static_cast<int>(j));
                }
            }
        }

        // Directed edge i -> j means "achieve goals[i] BEFORE goals[j]"
        std::vector<std::vector<int>> adj(G);
        std::vector<int> in_deg(G, 0);
        std::vector<int> out_deg(G, 0);
        std::vector<int> edge_stamp(G, 0);
        constexpr std::size_t kMaxEdges = 200000;
        std::size_t total_edges = 0;

        for (std::size_t i = 0; i < G && total_edges < kMaxEdges; ++i) {
            if ((i & 127ULL) == 0ULL) {
                guard.check_periodic(true);
                if (guard.elapsed_sec() >= order_deadline) break;
            }
            if (ach_count[i] == 0) continue;
            const int stamp = static_cast<int>(i) + 1;
            auto add_edge = [&](int j) {
                if (j < 0 || static_cast<std::size_t>(j) == i || total_edges >= kMaxEdges) return;
                const std::size_t uj = static_cast<std::size_t>(j);
                if (edge_stamp[uj] == stamp) return;
                edge_stamp[uj] = stamp;
                adj[i].push_back(j);
                ++out_deg[i];
                ++in_deg[uj];
                ++total_edges;
            };

            // 1. Direct common delete interference: g_j in CommonDel(g_i)
            for (int d : common_del[i]) {
                if (d >= 0 && d < task.num_facts) {
                    const int j = goal_index[static_cast<std::size_t>(d)];
                    if (j >= 0) add_edge(j);
                }
            }

            // 2 & 3. Verified lifted-invariant mutex with CommonPre(g_i) or CommonAdd(g_i)
            if (mutex_oracle.active() && !mgroup_goals.empty()) {
                auto add_mutex_targets = [&](int fact_id) {
                    const auto& gids = mutex_oracle.get_mgroups(fact_id);
                    for (int gid : gids) {
                        if (static_cast<std::size_t>(gid) >= mgroup_goals.size()) continue;
                        for (int j : mgroup_goals[static_cast<std::size_t>(gid)]) {
                            if (goals[static_cast<std::size_t>(j)] != fact_id) {
                                add_edge(j);
                                if (total_edges >= kMaxEdges) return;
                            }
                        }
                    }
                };
                for (int p : common_pre[i]) {
                    add_mutex_targets(p);
                    if (total_edges >= kMaxEdges) break;
                }
                for (int a : common_add[i]) {
                    if (a == goals[i]) continue;
                    add_mutex_targets(a);
                    if (total_edges >= kMaxEdges) break;
                }
            }
        }

        if (total_edges == 0) return false;

        // Kahn topological sort with min-heap breaking ties by
        // (EDF deadline, -FFD res_demand, -FFD direct_demand, -difficulty, original_idx)
        // and deterministic cycle breaking by minimum
        // (in_deg, -out_deg, EDF deadline, -FFD res_demand, -FFD direct_demand, -difficulty, idx).
        const bool use_pri = use_v24_agenda && has_v24_priority &&
                             goal_deadline.size() == G && goal_res_demand.size() == G &&
                             goal_direct_demand.size() == G;
        struct HeapKey {
            int deadline_rank = std::numeric_limits<int>::max();
            int neg_res = 0;
            int neg_dir_res = 0;
            int neg_diff = 0;
            int idx = 0;
            bool operator>(const HeapKey& o) const noexcept {
                return std::tie(deadline_rank, neg_res, neg_dir_res, neg_diff, idx) >
                       std::tie(o.deadline_rank, o.neg_res, o.neg_dir_res, o.neg_diff, o.idx);
            }
        };
        auto make_heap_key = [&](std::size_t i) noexcept -> HeapKey {
            const int dl = use_pri ? goal_deadline[i] : std::numeric_limits<int>::max();
            const int nr = use_pri ? -goal_res_demand[i] : 0;
            const int ndr = use_pri ? -goal_direct_demand[i] : 0;
            return HeapKey{dl, nr, ndr, -difficulty[static_cast<std::size_t>(goals[i])],
                           static_cast<int>(i)};
        };
        std::priority_queue<HeapKey, std::vector<HeapKey>, std::greater<HeapKey>> ready;
        std::vector<std::uint8_t> emitted(G, 0);
        for (std::size_t i = 0; i < G; ++i) {
            if (in_deg[i] == 0) {
                ready.push(make_heap_key(i));
            }
        }

        std::vector<int> ordered;
        ordered.reserve(G);
        auto emit_node = [&](int u) {
            const std::size_t uu = static_cast<std::size_t>(u);
            emitted[uu] = 1;
            ordered.push_back(goals[uu]);
            for (int v : adj[uu]) {
                const std::size_t uv = static_cast<std::size_t>(v);
                if (emitted[uv]) continue;
                if (--in_deg[uv] == 0) {
                    ready.push(make_heap_key(uv));
                }
            }
        };

        while (ordered.size() < G) {
            while (!ready.empty()) {
                const int u = ready.top().idx;
                ready.pop();
                if (emitted[static_cast<std::size_t>(u)]) continue;
                emit_node(u);
            }
            if (ordered.size() < G) {
                int best_u = -1;
                std::tuple<int, int, int, int, int, int, int> best_key{};
                for (std::size_t i = 0; i < G; ++i) {
                    if (emitted[i]) continue;
                    const HeapKey hk = make_heap_key(i);
                    const auto k = std::tuple{in_deg[i], -out_deg[i], hk.deadline_rank, hk.neg_res,
                                              hk.neg_dir_res, hk.neg_diff, hk.idx};
                    if (best_u < 0 || k < best_key) {
                        best_u = static_cast<int>(i);
                        best_key = k;
                    }
                }
                if (best_u < 0) break;
                emit_node(best_u);
            }
        }

        if (ordered.size() == G) {
            goals.swap(ordered);
        }
        return true;
    }

    // Clean unit-weight additive Dijkstra from task.initial_state to all goals,
    // populating `distance` and `supporter` for root relaxed-plan resource demand estimation.
    bool propagate_all_goals_root(const std::vector<int>& goals, double limit_dl) {
        int unsat = 0;
        for (int g : goals) {
            if (!task.initial_state.test(g)) ++unsat;
        }
        if (unsat == 0) return true;

        const bool stamped = use_v28_agenda;
        std::uint32_t est = 0U;
        if (stamped) {
            ensure_eval_buffers();
            est = next_eval_stamp();
        } else {
            remaining = arity;
            std::fill(distance.begin(), distance.end(), infinity);
            std::fill(cost.begin(), cost.end(), 1);
        }
        for (int b = 0; b <= max_bucket_used; ++b) {
            buckets[static_cast<std::size_t>(b)].clear();
        }
        max_bucket_used = 0;
        auto seed = [&](int f) {
            const std::size_t uf = static_cast<std::size_t>(f);
            if (stamped) fact_eval_stamp_[uf] = est;
            distance[uf] = 0;
            supporter[uf] = -1;
            buckets[0].push_back(f);
        };
        seed(task.num_facts);
        for (std::size_t i = 0; i < task.initial_state.words.size(); ++i) {
            for (auto bits = task.initial_state.words[i]; bits; bits &= bits - 1) {
                seed(static_cast<int>(64 * i + std::countr_zero(bits)));
            }
        }
        for (int d = 0; d < infinity && unsat > 0; ++d) {
            for (int f : buckets[static_cast<std::size_t>(d)]) {
                if (distance[static_cast<std::size_t>(f)] != d) continue;
                if (d > 0 && f < task.num_facts && target[static_cast<std::size_t>(f)]) {
                    if (--unsat == 0) return true;
                }
                for (int j = offset[static_cast<std::size_t>(f)];
                     j < offset[static_cast<std::size_t>(f) + 1]; ++j) {
                    if ((j & 16383) == 0) {
                        guard.check_periodic(true);
                        if (guard.elapsed_sec() >= limit_dl) return false;
                    }
                    const int a = consumers[static_cast<std::size_t>(j)];
                    const std::size_t ua_op = static_cast<std::size_t>(a);
                    int c = 0;
                    if (stamped) {
                        auto& eos = eval_op_state_[ua_op];
                        const bool fresh = (eos.stamp == est);
                        eos.stamp = est;
                        const int rem_a =
                            (fresh ? static_cast<int>(eos.rem) : static_cast<int>(eos.arity)) - 1;
                        c = (fresh ? static_cast<int>(eos.cost) : 1) + d;
                        eos.rem = static_cast<std::uint8_t>(rem_a);
                        eos.cost = static_cast<std::uint16_t>(std::min(c, infinity));
                        if (rem_a != 0 || c >= infinity) continue;
                    } else {
                        cost[ua_op] += d;
                        if (--remaining[ua_op] || cost[ua_op] >= infinity) {
                            continue;
                        }
                        c = cost[ua_op];
                    }
                    const auto& op = task.operators[ua_op];
                    for (int add : op.add_effects) {
                        const std::size_t ua = static_cast<std::size_t>(add);
                        const int old_d =
                            (!stamped || fact_eval_stamp_[ua] == est) ? distance[ua] : infinity;
                        if (c >= old_d) continue;
                        if (c > max_bucket_used) max_bucket_used = c;
                        buckets[static_cast<std::size_t>(c)].push_back(add);
                        if (stamped) fact_eval_stamp_[ua] = est;
                        distance[ua] = c;
                        supporter[ua] = a;
                    }
                }
            }
        }
        return true;
    }

    // Domain-independent detection of:
    //  A) Monotonic irreversible clocks (EDF): single active fact advancing c_0 -> c_1 -> ... -> c_m
    //     where c_0 is initially true with no adders, and every transition is mandatory both ways.
    //  B) Acyclic decreasing-chain resources (FFD & Best-Fit): verified lifted-invariant mutex
    //     groups whose intra-group transitions form a DAG of depth >= 2 over non-goal facts.
    void analyze_v24_chains_and_priorities(const std::vector<int>& goals) {
        const std::size_t G = goals.size();
        const int NF = task.num_facts;
        goal_deadline.assign(G, std::numeric_limits<int>::max());
        goal_res_demand.assign(G, 0);
        goal_direct_demand.assign(G, 0);
        has_resource_chains = false;
        has_v24_priority = false;
        has_edf_distinction = false;
        edf_clock_id_.clear();
        edf_clock_rank_.clear();
        edf_clock_facts_.clear();
        goal_fact_deadline_.clear();
        goal_fact_clock_.clear();
        if (!use_v24_agenda || G < 2 || G > 4096 || NF <= 0 || NF > 300000 ||
            task.operators.empty()) {
            return;
        }

        const double analysis_cap = use_v28_agenda ? 0.35 : 0.15;
        const double analysis_dl =
            std::min(deadline,
                     guard.elapsed_sec() +
                         std::min(analysis_cap, std::max(0.05, (deadline - guard.elapsed_sec()) * 0.15)));

        std::vector<int> goal_index(static_cast<std::size_t>(NF), -1);
        for (std::size_t i = 0; i < G; ++i) {
            goal_index[static_cast<std::size_t>(goals[i])] = static_cast<int>(i);
        }

        // --- A. Monotonic Irreversible Clock Detection (EDF) ---
        std::vector<int> add_cnt(static_cast<std::size_t>(NF), 0);
        std::vector<int> del_cnt(static_cast<std::size_t>(NF), 0);
        std::vector<std::vector<int>> common_del_pre(static_cast<std::size_t>(NF));
        std::vector<std::vector<int>> common_add_of_del(static_cast<std::size_t>(NF));
        std::vector<int> strict_del;
        std::vector<int> strict_add;
        strict_del.reserve(16);
        strict_add.reserve(16);

        bool timed_out = false;
        for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
            if ((oi & 4095ULL) == 0ULL) {
                guard.check_periodic(true);
                if (guard.elapsed_sec() >= analysis_dl) {
                    timed_out = true;
                    break;
                }
            }
            const auto& op = task.operators[oi];
            strict_del.clear();
            strict_add.clear();
            for (int d : op.del_effects) {
                if (d >= 0 && d < NF && contains_fact(op.pos_pre, d) &&
                    !contains_fact(op.add_effects, d)) {
                    strict_del.push_back(d);
                }
            }
            for (int a : op.add_effects) {
                if (a >= 0 && a < NF && !contains_fact(op.pos_pre, a)) {
                    strict_add.push_back(a);
                }
            }
            for (int a : strict_add) {
                const std::size_t ua = static_cast<std::size_t>(a);
                const int c = ++add_cnt[ua];
                if (task.initial_state.test(a)) continue;
                if (c == 1) {
                    if (strict_del.size() <= 8) common_del_pre[ua] = strict_del;
                } else if (!common_del_pre[ua].empty()) {
                    auto& vec = common_del_pre[ua];
                    std::size_t w = 0;
                    for (int x : vec) {
                        if (contains_fact(strict_del, x)) vec[w++] = x;
                    }
                    vec.resize(w);
                }
            }
            for (int d : strict_del) {
                const std::size_t ud = static_cast<std::size_t>(d);
                const int c = ++del_cnt[ud];
                if (c == 1) {
                    if (strict_add.size() <= 8) common_add_of_del[ud] = strict_add;
                } else if (!common_add_of_del[ud].empty()) {
                    auto& vec = common_add_of_del[ud];
                    std::size_t w = 0;
                    for (int x : vec) {
                        if (contains_fact(strict_add, x)) vec[w++] = x;
                    }
                    vec.resize(w);
                }
            }
        }
        if (timed_out) return;

        std::vector<int> clock_id(static_cast<std::size_t>(NF), -1);
        std::vector<int> clock_rank(static_cast<std::size_t>(NF), -1);
        std::vector<int> clock_max_rank;
        std::vector<std::vector<int>> all_clock_facts;
        std::vector<std::uint8_t> in_chain(static_cast<std::size_t>(NF), 0);

        auto find_mandatory_next = [&](int u) -> int {
            const std::size_t uu = static_cast<std::size_t>(u);
            if (del_cnt[uu] == 0) return -1;
            for (int v : common_add_of_del[uu]) {
                if (v == u || v < 0 || v >= NF) continue;
                const std::size_t uv = static_cast<std::size_t>(v);
                if (in_chain[uv] || task.initial_state.test(v) || add_cnt[uv] == 0 ||
                    goal_index[uv] >= 0) {
                    continue;
                }
                if (contains_fact(common_del_pre[uv], u)) {
                    return v;
                }
            }
            return -1;
        };

        std::vector<int> chain_buf;
        for (int s = 0; s < NF && clock_max_rank.size() < 64; ++s) {
            const std::size_t us = static_cast<std::size_t>(s);
            if (!task.initial_state.test(s) || add_cnt[us] != 0 || del_cnt[us] == 0 ||
                in_chain[us] || goal_index[us] >= 0) {
                continue;
            }
            chain_buf.clear();
            int cur = s;
            while (cur >= 0 && !in_chain[static_cast<std::size_t>(cur)]) {
                in_chain[static_cast<std::size_t>(cur)] = 1;
                chain_buf.push_back(cur);
                cur = find_mandatory_next(cur);
            }
            if (chain_buf.size() >= 3) {
                const int cid = static_cast<int>(clock_max_rank.size());
                const int m = static_cast<int>(chain_buf.size()) - 1;
                clock_max_rank.push_back(m);
                if (use_v28_agenda) {
                    all_clock_facts.push_back(chain_buf);
                }
                for (int r = 0; r <= m; ++r) {
                    const std::size_t uf = static_cast<std::size_t>(chain_buf[static_cast<std::size_t>(r)]);
                    clock_id[uf] = cid;
                    clock_rank[uf] = r;
                }
            } else {
                for (int f : chain_buf) in_chain[static_cast<std::size_t>(f)] = 0;
            }
        }

        // Release temporary clock intersection buffers before resource-chain analysis.
        common_del_pre.clear();
        common_del_pre.shrink_to_fit();
        common_add_of_del.clear();
        common_add_of_del.shrink_to_fit();

        if (!clock_max_rank.empty()) {
            const std::size_t C = clock_max_rank.size();
            std::vector<std::uint8_t> all_have(G * C, 1);
            std::vector<int> max_r(G * C, -1);
            std::vector<int> ach_cnt(G, 0);
            std::vector<int> op_cr(C, -1);

            for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
                if ((oi & 4095ULL) == 0ULL) {
                    guard.check_periodic(true);
                    if (guard.elapsed_sec() >= analysis_dl) {
                        timed_out = true;
                        break;
                    }
                }
                const auto& op = task.operators[oi];
                bool adds_goal = false;
                for (int af : op.add_effects) {
                    if (af >= 0 && af < NF && goal_index[static_cast<std::size_t>(af)] >= 0) {
                        adds_goal = true;
                        break;
                    }
                }
                if (!adds_goal) continue;
                std::fill(op_cr.begin(), op_cr.end(), -1);
                for (int p : op.pos_pre) {
                    if (p >= 0 && p < NF) {
                        const int cid = clock_id[static_cast<std::size_t>(p)];
                        if (cid >= 0) {
                            int& slot = op_cr[static_cast<std::size_t>(cid)];
                            slot = std::max(slot, clock_rank[static_cast<std::size_t>(p)]);
                        }
                    }
                }
                for (int af : op.add_effects) {
                    if (af < 0 || af >= NF) continue;
                    const int gi = goal_index[static_cast<std::size_t>(af)];
                    if (gi < 0) continue;
                    const std::size_t ugi = static_cast<std::size_t>(gi);
                    ++ach_cnt[ugi];
                    for (std::size_t cid = 0; cid < C; ++cid) {
                        if (op_cr[cid] >= 0) {
                            int& mr = max_r[ugi * C + cid];
                            mr = std::max(mr, op_cr[cid]);
                        } else {
                            all_have[ugi * C + cid] = 0;
                        }
                    }
                }
            }
            if (!timed_out) {
                // Only use shared clocks that actually discriminate deadlines across >= 2 goals,
                // preventing private per-object lifecycle chains from shadowing a global clock.
                std::vector<std::uint8_t> clock_is_edf(C, 0);
                for (std::size_t cid = 0; cid < C; ++cid) {
                    int used_goals = 0;
                    int c_min = std::numeric_limits<int>::max();
                    int c_max = -1;
                    for (std::size_t gi = 0; gi < G; ++gi) {
                        if (ach_cnt[gi] == 0 || !all_have[gi * C + cid]) continue;
                        const int mr = max_r[gi * C + cid];
                        if (mr < 0) continue;
                        ++used_goals;
                        c_min = std::min(c_min, mr);
                        c_max = std::max(c_max, mr);
                    }
                    if (used_goals >= 2 && c_min < clock_max_rank[cid] && c_min < c_max) {
                        clock_is_edf[cid] = 1;
                    }
                }
                std::vector<int> goal_best_cid(G, -1);
                int min_dl = std::numeric_limits<int>::max();
                int max_dl = -1;
                for (std::size_t gi = 0; gi < G; ++gi) {
                    if (ach_cnt[gi] == 0) continue;
                    int strict_dl = std::numeric_limits<int>::max();
                    int best_cid = -1;
                    bool any_end_clock = false;
                    for (std::size_t cid = 0; cid < C; ++cid) {
                        if (!clock_is_edf[cid] || !all_have[gi * C + cid]) continue;
                        const int mr = max_r[gi * C + cid];
                        if (mr >= 0 && mr < clock_max_rank[cid]) {
                            if (mr < strict_dl) {
                                strict_dl = mr;
                                best_cid = static_cast<int>(cid);
                            }
                        } else if (mr == clock_max_rank[cid]) {
                            any_end_clock = true;
                        }
                    }
                    if (strict_dl < std::numeric_limits<int>::max()) {
                        goal_deadline[gi] = strict_dl;
                        goal_best_cid[gi] = best_cid;
                    } else if (any_end_clock) {
                        goal_deadline[gi] = std::numeric_limits<int>::max() - 1;
                    }
                    min_dl = std::min(min_dl, goal_deadline[gi]);
                    max_dl = std::max(max_dl, goal_deadline[gi]);
                }
                if (min_dl < std::numeric_limits<int>::max() - 1 && min_dl < max_dl) {
                    has_edf_distinction = true;
                    if (use_v28_agenda) {
                        std::vector<int> cid_remap(C, -1);
                        edf_clock_id_.assign(static_cast<std::size_t>(NF), -1);
                        edf_clock_rank_.assign(static_cast<std::size_t>(NF), -1);
                        edf_clock_facts_.clear();
                        for (std::size_t cid = 0; cid < C; ++cid) {
                            if (!clock_is_edf[cid]) continue;
                            const int new_cid = static_cast<int>(edf_clock_facts_.size());
                            cid_remap[cid] = new_cid;
                            const auto& cf = all_clock_facts[cid];
                            for (std::size_t r = 0; r < cf.size(); ++r) {
                                const std::size_t uf = static_cast<std::size_t>(cf[r]);
                                edf_clock_id_[uf] = new_cid;
                                edf_clock_rank_[uf] = static_cast<int>(r);
                            }
                            edf_clock_facts_.push_back(cf);
                        }
                        goal_fact_deadline_.assign(static_cast<std::size_t>(NF),
                                                   std::numeric_limits<int>::max());
                        goal_fact_clock_.assign(static_cast<std::size_t>(NF), -1);
                        for (std::size_t gi = 0; gi < G; ++gi) {
                            if (goal_best_cid[gi] >= 0) {
                                const std::size_t ug = static_cast<std::size_t>(goals[gi]);
                                goal_fact_deadline_[ug] = goal_deadline[gi];
                                goal_fact_clock_[ug] =
                                    cid_remap[static_cast<std::size_t>(goal_best_cid[gi])];
                            }
                        }
                    }
                }
            }
        }

        // --- B. Decreasing-Chain Resource Consumption Detection (FFD & Best-Fit) ---
        bool has_ffd_distinction = false;
        if (!timed_out && mutex_oracle.active() && guard.elapsed_sec() < analysis_dl) {
            std::unordered_map<int, std::vector<std::pair<int, int>>> mg_edges;
            for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
                if ((oi & 4095ULL) == 0ULL) {
                    guard.check_periodic(true);
                    if (guard.elapsed_sec() >= analysis_dl) {
                        timed_out = true;
                        break;
                    }
                }
                const auto& op = task.operators[oi];
                if (op.del_effects.empty() || op.add_effects.empty()) continue;
                strict_del.clear();
                strict_add.clear();
                for (int d : op.del_effects) {
                    if (d >= 0 && d < NF && clock_id[static_cast<std::size_t>(d)] < 0 &&
                        contains_fact(op.pos_pre, d) && !contains_fact(op.add_effects, d)) {
                        strict_del.push_back(d);
                    }
                }
                if (strict_del.empty()) continue;
                for (int a : op.add_effects) {
                    if (a >= 0 && a < NF && clock_id[static_cast<std::size_t>(a)] < 0 &&
                        !contains_fact(op.pos_pre, a)) {
                        strict_add.push_back(a);
                    }
                }
                if (strict_add.empty()) continue;
                for (int d : strict_del) {
                    const auto& gd = mutex_oracle.get_mgroups(d);
                    if (gd.empty()) continue;
                    for (int a : strict_add) {
                        if (a == d) continue;
                        const auto& ga = mutex_oracle.get_mgroups(a);
                        if (ga.empty()) continue;
                        std::size_t i1 = 0, i2 = 0;
                        while (i1 < gd.size() && i2 < ga.size()) {
                            if (gd[i1] == ga[i2]) {
                                auto& ev = mg_edges[gd[i1]];
                                if (ev.size() < 4096) ev.emplace_back(d, a);
                                ++i1;
                                ++i2;
                            } else if (gd[i1] < ga[i2]) {
                                ++i1;
                            } else {
                                ++i2;
                            }
                        }
                    }
                }
            }

            std::vector<int> fact_res_gid(static_cast<std::size_t>(NF), -1);
            std::vector<int> fact_res_rank(static_cast<std::size_t>(NF), -1);
            std::vector<int> fact_res_depth(static_cast<std::size_t>(NF), 0);
            int num_res_chains = 0;

            if (!timed_out) {
                std::unordered_map<int, int> lidx;
                std::vector<int> lnodes;
                std::vector<std::vector<int>> ladj;
                std::vector<int> lindeg;
                std::vector<int> topo;
                std::vector<int> lrank;

                for (auto& [gid, edges_vec] : mg_edges) {
                    if (edges_vec.size() < 2) continue;
                    guard.check_periodic();
                    if (guard.elapsed_sec() >= analysis_dl) {
                        timed_out = true;
                        break;
                    }
                    std::sort(edges_vec.begin(), edges_vec.end());
                    edges_vec.erase(std::unique(edges_vec.begin(), edges_vec.end()),
                                    edges_vec.end());
                    if (edges_vec.size() < 2) continue;

                    lidx.clear();
                    lnodes.clear();
                    bool touches_goal = false;
                    for (const auto& [u, v] : edges_vec) {
                        if (target[static_cast<std::size_t>(u)] ||
                            target[static_cast<std::size_t>(v)]) {
                            touches_goal = true;
                            break;
                        }
                        if (lidx.emplace(u, static_cast<int>(lnodes.size())).second) {
                            lnodes.push_back(u);
                        }
                        if (lidx.emplace(v, static_cast<int>(lnodes.size())).second) {
                            lnodes.push_back(v);
                        }
                    }
                    if (touches_goal || lnodes.size() < 3) continue;

                    const std::size_t N = lnodes.size();
                    ladj.assign(N, {});
                    lindeg.assign(N, 0);
                    for (const auto& [u, v] : edges_vec) {
                        const int lu = lidx[u];
                        const int lv = lidx[v];
                        ladj[static_cast<std::size_t>(lu)].push_back(lv);
                        ++lindeg[static_cast<std::size_t>(lv)];
                    }

                    topo.clear();
                    topo.reserve(N);
                    for (std::size_t u = 0; u < N; ++u) {
                        if (lindeg[u] == 0) topo.push_back(static_cast<int>(u));
                    }
                    for (std::size_t qi = 0; qi < topo.size(); ++qi) {
                        const int u = topo[qi];
                        for (int v : ladj[static_cast<std::size_t>(u)]) {
                            if (--lindeg[static_cast<std::size_t>(v)] == 0) {
                                topo.push_back(v);
                            }
                        }
                    }
                    if (topo.size() != N) continue; // Cyclic -> not an acyclic resource chain.

                    lrank.assign(N, 0);
                    int max_r = 0;
                    for (std::size_t ri = N; ri-- > 0;) {
                        const int u = topo[ri];
                        int best = 0;
                        for (int v : ladj[static_cast<std::size_t>(u)]) {
                            best = std::max(best, 1 + lrank[static_cast<std::size_t>(v)]);
                        }
                        lrank[static_cast<std::size_t>(u)] = best;
                        max_r = std::max(max_r, best);
                    }
                    if (max_r < 2) continue;

                    bool has_init_supply = false;
                    for (std::size_t u = 0; u < N; ++u) {
                        if (task.initial_state.test(lnodes[u]) && lrank[u] >= 2) {
                            has_init_supply = true;
                            break;
                        }
                    }
                    if (!has_init_supply) continue;

                    const int rcid = num_res_chains++;
                    for (std::size_t u = 0; u < N; ++u) {
                        const std::size_t uf = static_cast<std::size_t>(lnodes[u]);
                        if (max_r > fact_res_depth[uf]) {
                            fact_res_gid[uf] = rcid;
                            fact_res_rank[uf] = lrank[u];
                            fact_res_depth[uf] = max_r;
                        }
                    }
                }
            }

            if (!timed_out && num_res_chains > 0) {
                op_res_cost.assign(task.operators.size(), 0);
                op_res_fit.assign(task.operators.size(), -1);
                std::vector<int> dir_min(G, std::numeric_limits<int>::max());
                std::vector<int> dir_cnt(G, 0);

                for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
                    if ((oi & 4095ULL) == 0ULL) {
                        guard.check_periodic(true);
                        if (guard.elapsed_sec() >= analysis_dl) {
                            timed_out = true;
                            break;
                        }
                    }
                    const auto& op = task.operators[oi];
                    int total_step = 0;
                    int best_rem = -1;
                    for (int d : op.del_effects) {
                        if (d < 0 || d >= NF) continue;
                        const int rcid = fact_res_gid[static_cast<std::size_t>(d)];
                        if (rcid < 0 || !contains_fact(op.pos_pre, d) ||
                            contains_fact(op.add_effects, d)) {
                            continue;
                        }
                        const int rd = fact_res_rank[static_cast<std::size_t>(d)];
                        for (int a : op.add_effects) {
                            if (a < 0 || a >= NF || a == d || contains_fact(op.pos_pre, a)) continue;
                            if (fact_res_gid[static_cast<std::size_t>(a)] == rcid) {
                                const int ra = fact_res_rank[static_cast<std::size_t>(a)];
                                if (rd > ra) {
                                    total_step += (rd - ra);
                                    if (best_rem < 0 || ra < best_rem) best_rem = ra;
                                }
                            }
                        }
                    }
                    op_res_cost[oi] = total_step;
                    op_res_fit[oi] = best_rem;

                    for (int a : op.add_effects) {
                        if (a < 0 || a >= NF) continue;
                        const int gi = goal_index[static_cast<std::size_t>(a)];
                        if (gi < 0) continue;
                        const std::size_t ugi = static_cast<std::size_t>(gi);
                        ++dir_cnt[ugi];
                        dir_min[ugi] = std::min(dir_min[ugi], total_step);
                    }
                }

                if (!timed_out) {
                    has_resource_chains = true;
                    for (std::size_t gi = 0; gi < G; ++gi) {
                        if (!task.initial_state.test(goals[gi]) && dir_cnt[gi] > 0 &&
                            dir_min[gi] < std::numeric_limits<int>::max()) {
                            goal_direct_demand[gi] = dir_min[gi];
                            goal_res_demand[gi] = dir_min[gi];
                        }
                    }
                    // Also estimate indirect resource demand from root relaxed plans so downstream
                    // goals (e.g., finishing operations on a large resource consumer) inherit FFD!
                    if (propagate_all_goals_root(goals, analysis_dl)) {
                        std::vector<int> f_stamp(static_cast<std::size_t>(NF), 0);
                        std::vector<int> o_stamp(task.operators.size(), 0);
                        int cur_st = 0;
                        std::vector<int> q;
                        q.reserve(64);
                        for (std::size_t gi = 0; gi < G; ++gi) {
                            const int g = goals[gi];
                            if (task.initial_state.test(g) ||
                                fact_distance(g) >= infinity) {
                                continue;
                            }
                            ++cur_st;
                            q.clear();
                            q.push_back(g);
                            f_stamp[static_cast<std::size_t>(g)] = cur_st;
                            int rp_cost = 0;
                            int ops_used = 0;
                            for (std::size_t qi = 0; qi < q.size() && ops_used < 256; ++qi) {
                                const int f = q[qi];
                                if (task.initial_state.test(f)) continue;
                                const int a = supporter[static_cast<std::size_t>(f)];
                                if (a < 0 || o_stamp[static_cast<std::size_t>(a)] == cur_st) continue;
                                o_stamp[static_cast<std::size_t>(a)] = cur_st;
                                ++ops_used;
                                rp_cost += op_res_cost[static_cast<std::size_t>(a)];
                                for (int p : task.operators[static_cast<std::size_t>(a)].pos_pre) {
                                    if (p >= 0 && p < NF && !task.initial_state.test(p) &&
                                        f_stamp[static_cast<std::size_t>(p)] != cur_st) {
                                        f_stamp[static_cast<std::size_t>(p)] = cur_st;
                                        q.push_back(p);
                                    }
                                }
                            }
                            goal_res_demand[gi] = std::max(goal_res_demand[gi], rp_cost);
                        }
                    }
                    int min_d = std::numeric_limits<int>::max();
                    int max_d = 0;
                    for (std::size_t gi = 0; gi < G; ++gi) {
                        min_d = std::min(min_d, goal_res_demand[gi]);
                        max_d = std::max(max_d, goal_res_demand[gi]);
                    }
                    if (max_d > 0 && max_d > min_d) {
                        has_ffd_distinction = true;
                    }
                }
            }
        }

        has_v24_priority = has_edf_distinction || has_ffd_distinction;
    }

    double remaining_mono_fallback_budget(double fallback_time_used) const {
        const double now = use_v30_agenda_ ? guard.elapsed_sec() : 0.0;
        const bool prog_unlocked = v29_progress_unlocked_at(now);
        const double total_cap = compute_mono_total_cap(initial_left, mono_fallback_achieved,
                                                        use_v27_agenda, use_v28_agenda,
                                                        prog_unlocked);
        const double rem_total = total_cap - fallback_time_used;
        if (dual_stall_grace_active()) {
            return rem_total;
        }
        const double stall_cap = compute_mono_stall_cap(
            task.operators.size(), mono_fallback_achieved,
            use_v26_budget, use_v27_agenda, use_v28_agenda, prog_unlocked);
        const double rem_stall = stall_cap - mono_fallback_since_progress;
        return std::min(rem_total, rem_stall);
    }

    // Fast single-goal delete-relaxed h_FF + exact external-RP delete-conflict resolution
    // + optional causal-link conflict-avoiding re-propagation for bounded monotonic fallback.
    bool eval_single_goal_ff(const State& s,
                             int target_goal,
                             double limit_dl,
                             int& out_h_ff,
                             int& out_h_add,
                             std::vector<int>& out_pref_ops,
                             std::vector<int>& rp_fact_stamp,
                             std::vector<int>& rp_op_stamp,
                             int& cur_rp_stamp,
                             std::vector<int>& rp_queue,
                             std::vector<int>* out_rp_ops = nullptr,
                             int max_conflict_passes = 1,
                             const std::array<int, 16>* fixed_cf = nullptr,
                             int fixed_num_cf = 0,
                             std::array<int, 16>* out_cf = nullptr,
                             int* out_num_cf = nullptr) {
        out_pref_ops.clear();
        if (out_rp_ops) out_rp_ops->clear();
        if (out_num_cf) *out_num_cf = 0;
        if (s.test(target_goal)) {
            out_h_ff = 0;
            out_h_add = 0;
            return true;
        }

        const bool stamped = use_v28_agenda;
        if (stamped) {
            ensure_eval_buffers();
        }
        const bool have_conflict_tables =
            !rp_needed_stamp.empty() && !add_offset.empty() && !pref_dedup_stamp.empty();
        std::array<int, 16> conflict_facts{};
        int num_cf = 0;
        if (fixed_cf && fixed_num_cf > 0) {
            num_cf = std::min(fixed_num_cf, 16);
            for (int b = 0; b < num_cf; ++b) {
                conflict_facts[static_cast<std::size_t>(b)] =
                    (*fixed_cf)[static_cast<std::size_t>(b)];
            }
        }

        bool have_valid = false;
        int best_h_ff = 0;
        int best_h_add = 0;
        int best_unres = std::numeric_limits<int>::max();
        eval_best_pref_.clear();
        eval_best_rp_q_.clear();
        eval_best_rp_ops_.clear();
        const int max_passes = have_conflict_tables ? std::max(1, max_conflict_passes) : 1;
        const std::size_t ug_target = static_cast<std::size_t>(target_goal);

        for (int c_pass = 0; c_pass < max_passes; ++c_pass) {
            const bool use_clob = (num_cf > 0 && have_conflict_tables);
            if (use_clob) {
                if (++cur_cf_stamp >= std::numeric_limits<int>::max() - 2) {
                    std::fill(cf_bit_stamp.begin(), cf_bit_stamp.end(), 0);
                    cur_cf_stamp = 1;
                }
                for (int b = 0; b < num_cf; ++b) {
                    const std::size_t uf = static_cast<std::size_t>(conflict_facts[static_cast<std::size_t>(b)]);
                    cf_bit_stamp[uf] = cur_cf_stamp;
                    cf_bit_mask[uf] = static_cast<std::uint16_t>(1U << static_cast<unsigned int>(b));
                }
                if (!stamped) {
                    std::fill(fact_clob.begin(), fact_clob.end(), static_cast<std::uint16_t>(0));
                }
            }
            auto cf_bit = [&](int f) noexcept -> std::uint16_t {
                if (f < 0 || f >= task.num_facts) return 0U;
                const std::size_t uf = static_cast<std::size_t>(f);
                return (cf_bit_stamp[uf] == cur_cf_stamp) ? cf_bit_mask[uf] : 0U;
            };

            std::uint32_t est = 0U;
            if (stamped) {
                est = next_eval_stamp();
            } else {
                remaining = arity;
                std::fill(distance.begin(), distance.end(), infinity);
                std::fill(cost.begin(), cost.end(), 1);
            }
            for (int b = 0; b <= max_bucket_used; ++b) {
                buckets[static_cast<std::size_t>(b)].clear();
            }
            max_bucket_used = 0;
            auto seed = [&](int f) {
                const std::size_t uf = static_cast<std::size_t>(f);
                if (stamped) fact_eval_stamp_[uf] = est;
                distance[uf] = 0;
                supporter[uf] = -1;
                if (use_clob && stamped) fact_clob[uf] = 0U;
                buckets[0].push_back(f);
            };
            seed(task.num_facts);
            for (std::size_t i = 0; i < s.words.size(); ++i) {
                for (auto bits = s.words[i]; bits; bits &= bits - 1) {
                    seed(static_cast<int>(64 * i + std::countr_zero(bits)));
                }
            }

            auto get_dist = [&](std::size_t uf) noexcept -> int {
                return (!stamped || fact_eval_stamp_[uf] == est) ? distance[uf] : infinity;
            };

            bool reached = false;
            bool timed_out = false;
            const int* __restrict__ add_data_ptr = stamped ? op_add_data_.data() : nullptr;
            const int* __restrict__ add_off_ptr = stamped ? op_add_off_.data() : nullptr;
            for (int d = 0; d < infinity; ++d) {
                if (get_dist(ug_target) <= d) {
                    reached = true;
                    break;
                }
                for (int f : buckets[static_cast<std::size_t>(d)]) {
                    if (distance[static_cast<std::size_t>(f)] != d) continue;
                    for (int j = offset[static_cast<std::size_t>(f)];
                         j < offset[static_cast<std::size_t>(f) + 1]; ++j) {
                        if ((j & 16383) == 0) {
                            guard.check_periodic(true);
                            if (guard.elapsed_sec() >= limit_dl) {
                                timed_out = true;
                                break;
                            }
                        }
                        const int a = consumers[static_cast<std::size_t>(j)];
                        const std::size_t ua_op = static_cast<std::size_t>(a);
                        int c = 0;
                        if (stamped) {
                            auto& eos = eval_op_state_[ua_op];
                            const bool fresh = (eos.stamp == est);
                            eos.stamp = est;
                            const int rem_a =
                                (fresh ? static_cast<int>(eos.rem) : static_cast<int>(eos.arity)) - 1;
                            c = (fresh ? static_cast<int>(eos.cost) : 1) + d;
                            eos.rem = static_cast<std::uint8_t>(rem_a);
                            eos.cost = static_cast<std::uint16_t>(std::min(c, infinity));
                            if (rem_a != 0 || c >= infinity || c > get_dist(ug_target)) {
                                continue;
                            }
                            // Fast inline add-effect pre-check BEFORE chasing GroundOperator/pos_pre/del_effects!
                            // Since neg_pre and use_clob can only keep or increase `c` (or reject `a`),
                            // skipping when no add_effect can strictly improve or win a tie is 100% bit-exact.
                            const auto ia = op_inline_adds_[ua_op];
                            if (ia.a0 < 0) continue;
                            auto can_beat_fact = [&](int add) noexcept -> bool {
                                const std::size_t ua = static_cast<std::size_t>(add);
                                const int old_d = get_dist(ua);
                                if (c < old_d) return true;
                                if (c > old_d) return false;
                                const int prev = supporter[ua];
                                if (prev < 0) return false;
                                if (use_clob && fact_clob[ua] != 0U) return true;
                                const auto& mc = eval_op_meta_[ua_op];
                                const auto& mp = eval_op_meta_[static_cast<std::size_t>(prev)];
                                return std::tuple{mc.ndels, mc.cost, mc.neg_nadds} <
                                       std::tuple{mp.ndels, mp.cost, mp.neg_nadds};
                            };
                            bool any_can_improve = false;
                            if (ia.a1 >= -1) {
                                any_can_improve =
                                    can_beat_fact(ia.a0) || (ia.a1 >= 0 && can_beat_fact(ia.a1));
                            } else {
                                const int abeg = add_off_ptr[ua_op];
                                const int aend = add_off_ptr[ua_op + 1ULL];
                                for (int idx = abeg; idx < aend; ++idx) {
                                    if (can_beat_fact(add_data_ptr[idx])) {
                                        any_can_improve = true;
                                        break;
                                    }
                                }
                            }
                            if (!any_can_improve) continue;
                            if (c == 1 && op_has_neg_pre_[ua_op]) {
                                for (int np : task.operators[ua_op].neg_pre) {
                                    if (s.test(np)) {
                                        ++c;
                                        break;
                                    }
                                }
                            }
                            std::uint16_t base_clob = 0U;
                            if (use_clob) {
                                const auto& op = task.operators[ua_op];
                                std::uint16_t req_m = 0U;
                                std::uint16_t pre_cl = 0U;
                                for (int p : op.pos_pre) {
                                    req_m |= cf_bit(p);
                                    pre_cl |= fact_clob[static_cast<std::size_t>(p)];
                                }
                                if ((pre_cl & req_m) != 0U) continue;
                                std::uint16_t del_m = 0U;
                                for (int df : op.del_effects) {
                                    const std::uint16_t bm = cf_bit(df);
                                    if (bm != 0U && !contains_fact(op.add_effects, df)) {
                                        del_m |= bm;
                                    }
                                }
                                if (del_m != 0U) {
                                    c += 4 * std::popcount(del_m);
                                }
                                base_clob = static_cast<std::uint16_t>(pre_cl | del_m);
                            }
                            if (c >= infinity || c > get_dist(ug_target)) {
                                continue;
                            }
                            const auto& m_cur = eval_op_meta_[ua_op];
                            auto relax_add = [&](int add) {
                                const std::size_t ua = static_cast<std::size_t>(add);
                                const int old_d = get_dist(ua);
                                if (c > old_d) return;
                                const std::uint16_t out_cl =
                                    use_clob ? static_cast<std::uint16_t>(base_clob & ~cf_bit(add))
                                             : 0U;
                                if (c == old_d) {
                                    const int prev = supporter[ua];
                                    if (prev < 0) return;
                                    if (use_clob) {
                                        const int pc_new = std::popcount(out_cl);
                                        const int pc_old = std::popcount(fact_clob[ua]);
                                        if (pc_new > pc_old) return;
                                        if (pc_new == pc_old) {
                                            const auto& m_prev =
                                                eval_op_meta_[static_cast<std::size_t>(prev)];
                                            if (std::tuple{m_cur.ndels, m_cur.cost, m_cur.neg_nadds} >=
                                                std::tuple{m_prev.ndels, m_prev.cost, m_prev.neg_nadds}) {
                                                return;
                                            }
                                        }
                                    } else {
                                        const auto& m_prev =
                                            eval_op_meta_[static_cast<std::size_t>(prev)];
                                        if (std::tuple{m_cur.ndels, m_cur.cost, m_cur.neg_nadds} >=
                                            std::tuple{m_prev.ndels, m_prev.cost, m_prev.neg_nadds}) {
                                            return;
                                        }
                                    }
                                } else {
                                    if (c > max_bucket_used) max_bucket_used = c;
                                    buckets[static_cast<std::size_t>(c)].push_back(add);
                                    fact_eval_stamp_[ua] = est;
                                    distance[ua] = c;
                                }
                                supporter[ua] = a;
                                if (use_clob) fact_clob[ua] = out_cl;
                            };
                            if (ia.a1 >= -1) {
                                relax_add(ia.a0);
                                if (ia.a1 >= 0) relax_add(ia.a1);
                            } else {
                                const int abeg = add_off_ptr[ua_op];
                                const int aend = add_off_ptr[ua_op + 1ULL];
                                for (int idx = abeg; idx < aend; ++idx) {
                                    relax_add(add_data_ptr[idx]);
                                }
                            }
                            continue;
                        }

                        cost[ua_op] += d;
                        if (--remaining[ua_op] || cost[ua_op] >= infinity) {
                            continue;
                        }
                        c = cost[ua_op];
                        const auto& op = task.operators[ua_op];
                        if (c == 1 && !op.neg_pre.empty()) {
                            for (int np : op.neg_pre) {
                                if (s.test(np)) {
                                    ++c;
                                    break;
                                }
                            }
                        }
                        std::uint16_t base_clob = 0U;
                        if (use_clob) {
                            std::uint16_t req_m = 0U;
                            std::uint16_t pre_cl = 0U;
                            for (int p : op.pos_pre) {
                                req_m |= cf_bit(p);
                                pre_cl |= fact_clob[static_cast<std::size_t>(p)];
                            }
                            // Reject operator if its own precondition chain clobbered one of its
                            // required causal-link facts in C.
                            if ((pre_cl & req_m) != 0U) continue;
                            std::uint16_t del_m = 0U;
                            for (int df : op.del_effects) {
                                const std::uint16_t bm = cf_bit(df);
                                if (bm != 0U && !contains_fact(op.add_effects, df)) {
                                    del_m |= bm;
                                }
                            }
                            if (del_m != 0U) {
                                c += 4 * std::popcount(del_m);
                            }
                            base_clob = static_cast<std::uint16_t>(pre_cl | del_m);
                        }
                        if (c >= infinity || c > get_dist(ug_target)) {
                            continue;
                        }
                        for (int add : op.add_effects) {
                            const std::size_t ua = static_cast<std::size_t>(add);
                            const int old_d = get_dist(ua);
                            if (c > old_d) continue;
                            const std::uint16_t out_cl =
                                use_clob ? static_cast<std::uint16_t>(base_clob & ~cf_bit(add)) : 0U;
                            if (c == old_d) {
                                const int prev = supporter[ua];
                                if (prev < 0) continue;
                                if (use_clob) {
                                    const int pc_new = std::popcount(out_cl);
                                    const int pc_old = std::popcount(fact_clob[ua]);
                                    if (pc_new > pc_old) continue;
                                    if (pc_new == pc_old) {
                                        const auto& prev_op =
                                            task.operators[static_cast<std::size_t>(prev)];
                                        auto key = [](const GroundOperator& u) {
                                            return std::tuple{u.del_effects.size(), u.cost,
                                                              -int(u.add_effects.size())};
                                        };
                                        if (key(op) >= key(prev_op)) continue;
                                    }
                                } else {
                                    const auto& prev_op =
                                        task.operators[static_cast<std::size_t>(prev)];
                                    auto key = [](const GroundOperator& u) {
                                        return std::tuple{u.del_effects.size(), u.cost,
                                                          -int(u.add_effects.size())};
                                    };
                                    if (key(op) >= key(prev_op)) continue;
                                }
                            } else {
                                if (c > max_bucket_used) max_bucket_used = c;
                                buckets[static_cast<std::size_t>(c)].push_back(add);
                                distance[ua] = c;
                            }
                            supporter[ua] = a;
                            if (use_clob) fact_clob[ua] = out_cl;
                        }
                    }
                    if (timed_out) break;
                }
                if (timed_out) break;
            }
            if (timed_out) {
                if (have_valid) break;
                return false;
            }
            const int final_g_dist = get_dist(ug_target);
            if (!reached && final_g_dist >= infinity) {
                if (have_valid) break;
                return false;
            }

            if (++cur_rp_stamp >= std::numeric_limits<int>::max() - 2) {
                std::fill(rp_fact_stamp.begin(), rp_fact_stamp.end(), 0);
                std::fill(rp_op_stamp.begin(), rp_op_stamp.end(), 0);
                cur_rp_stamp = 1;
            }
            if (have_conflict_tables &&
                ++cur_rp_needed_stamp >= std::numeric_limits<int>::max() - 2) {
                std::fill(rp_needed_stamp.begin(), rp_needed_stamp.end(), 0);
                cur_rp_needed_stamp = 1;
            }
            rp_all_ops_buf.clear();
            rp_op_app_buf.clear();
            auto mark_rp_needed = [&](int p) {
                if (!have_conflict_tables || p < 0 || p >= task.num_facts) return;
                const std::size_t up = static_cast<std::size_t>(p);
                if (rp_needed_stamp[up] != cur_rp_needed_stamp) {
                    rp_needed_stamp[up] = cur_rp_needed_stamp;
                    rp_needed_count[up] = 1;
                } else {
                    ++rp_needed_count[up];
                }
            };

            rp_queue.clear();
            eval_cur_pref_.clear();
            eval_cur_rp_ops_.clear();
            rp_queue.push_back(target_goal);
            rp_fact_stamp[ug_target] = cur_rp_stamp;
            mark_rp_needed(target_goal);
            int ff_count = 0;
            for (std::size_t qi = 0; qi < rp_queue.size(); ++qi) {
                const int f = rp_queue[qi];
                if (s.test(f)) continue;
                const int a = supporter[static_cast<std::size_t>(f)];
                if (a < 0) continue;
                if (rp_op_stamp[static_cast<std::size_t>(a)] == cur_rp_stamp) continue;
                rp_op_stamp[static_cast<std::size_t>(a)] = cur_rp_stamp;
                ++ff_count;
                if (out_rp_ops) eval_cur_rp_ops_.push_back(a);
                const auto& op = task.operators[static_cast<std::size_t>(a)];
                bool all_pos_true = true;
                for (int p : op.pos_pre) {
                    mark_rp_needed(p);
                    if (!s.test(p)) {
                        all_pos_true = false;
                        if (rp_fact_stamp[static_cast<std::size_t>(p)] != cur_rp_stamp) {
                            rp_fact_stamp[static_cast<std::size_t>(p)] = cur_rp_stamp;
                            rp_queue.push_back(p);
                        }
                    }
                }
                const bool is_app = all_pos_true && task.is_applicable(op, s);
                if (have_conflict_tables) {
                    rp_all_ops_buf.emplace_back(a, f);
                    rp_op_app_buf.push_back(is_app ? 1 : 0);
                } else if (is_app) {
                    eval_cur_pref_.push_back(a);
                }
            }

            int unresolvable_conflicts = 0;
            bool added_new_cf = false;

            if (have_conflict_tables) {
                if (++cur_pref_dedup_stamp >= std::numeric_limits<int>::max() - 2) {
                    std::fill(pref_dedup_stamp.begin(), pref_dedup_stamp.end(), 0);
                    cur_pref_dedup_stamp = 1;
                }
                auto emit_pref = [&](int oid) {
                    const std::size_t uo = static_cast<std::size_t>(oid);
                    if (pref_dedup_stamp[uo] != cur_pref_dedup_stamp) {
                        pref_dedup_stamp[uo] = cur_pref_dedup_stamp;
                        eval_cur_pref_.push_back(oid);
                    }
                };
                // Exact external RP conflict check: cand_op clobbers a fact needed by ANOTHER
                // RP operator (excluding preconditions consumed solely by orig_rp_op itself).
                auto deletes_external_rp_needed = [&](const GroundOperator& cand_op,
                                                      const GroundOperator& orig_rp_op) -> bool {
                    for (int d : cand_op.del_effects) {
                        if (d < 0 || d >= task.num_facts) continue;
                        const std::size_t ud = static_cast<std::size_t>(d);
                        if (rp_needed_stamp[ud] != cur_rp_needed_stamp) continue;
                        if (contains_fact(cand_op.add_effects, d)) continue;
                        const int own = contains_fact(orig_rp_op.pos_pre, d) ? 1 : 0;
                        if (rp_needed_count[ud] > own) {
                            return true;
                        }
                    }
                    return false;
                };
                auto record_conflict_facts = [&](const GroundOperator& op) {
                    for (int d : op.del_effects) {
                        if (d < 0 || d >= task.num_facts) continue;
                        const std::size_t ud = static_cast<std::size_t>(d);
                        if (rp_needed_stamp[ud] != cur_rp_needed_stamp) continue;
                        if (contains_fact(op.add_effects, d)) continue;
                        const int own = contains_fact(op.pos_pre, d) ? 1 : 0;
                        if (rp_needed_count[ud] <= own) continue;
                        bool exists = false;
                        for (int b = 0; b < num_cf; ++b) {
                            if (conflict_facts[static_cast<std::size_t>(b)] == d) {
                                exists = true;
                                break;
                            }
                        }
                        if (!exists && num_cf < 16) {
                            conflict_facts[static_cast<std::size_t>(num_cf++)] = d;
                            added_new_cf = true;
                        }
                    }
                };
                eval_conflicted_app_ops_.clear();
                for (std::size_t i = 0; i < rp_all_ops_buf.size(); ++i) {
                    const auto [a, sup_f] = rp_all_ops_buf[i];
                    const auto& op = task.operators[static_cast<std::size_t>(a)];
                    const bool ext_conf = deletes_external_rp_needed(op, op);
                    if (rp_op_app_buf[i]) {
                        if (!ext_conf) {
                            emit_pref(a);
                        } else {
                            eval_conflicted_app_ops_.emplace_back(a, sup_f);
                        }
                    } else if (ext_conf) {
                        // Deeper non-applicable RP op strictly deletes a fact required by
                        // another RP op (e.g. concurrent consumption of a shared capacity fact).
                        ++unresolvable_conflicts;
                        record_conflict_facts(op);
                    }
                }

                // For any applicable RP op whose deletes clobber an externally needed RP fact,
                // scan alternative applicable producers of its supported fact with zero external
                // RP delete conflicts, preferring lowest cost and fewest delete effects.
                for (const auto& [a, sup_f] : eval_conflicted_app_ops_) {
                    const auto& orig_op = task.operators[static_cast<std::size_t>(a)];
                    eval_alts_.clear();
                    if (sup_f >= 0 && sup_f < task.num_facts) {
                        const int abeg = add_offset[static_cast<std::size_t>(sup_f)];
                        const int aend = add_offset[static_cast<std::size_t>(sup_f) + 1ULL];
                        int scanned = 0;
                        constexpr int kMaxAltScan = 256;
                        for (int idx = abeg; idx < aend && scanned < kMaxAltScan; ++idx, ++scanned) {
                            const int alt = adders[static_cast<std::size_t>(idx)];
                            if (alt == a) continue;
                            const auto& alt_op = task.operators[static_cast<std::size_t>(alt)];
                            if (!task.is_applicable(alt_op, s)) continue;
                            if (deletes_external_rp_needed(alt_op, orig_op)) continue;
                            eval_alts_.push_back(AltCand{alt_op.cost, alt_op.del_effects.size(), alt});
                        }
                    }
                    if (!eval_alts_.empty()) {
                        const std::size_t keep = std::min<std::size_t>(eval_alts_.size(), 4ULL);
                        std::partial_sort(eval_alts_.begin(),
                                          eval_alts_.begin() + static_cast<std::ptrdiff_t>(keep),
                                          eval_alts_.end());
                        for (std::size_t k = 0; k < keep; ++k) {
                            emit_pref(eval_alts_[k].oid);
                        }
                    } else {
                        ++unresolvable_conflicts;
                        record_conflict_facts(orig_op);
                    }
                }

                // Keep original conflicted RP ops last in pref_ops for completeness.
                for (const auto& [a, sup_f] : eval_conflicted_app_ops_) {
                    (void)sup_f;
                    emit_pref(a);
                }
            }

            const int cand_h_ff = std::max(1, ff_count) + 4 * unresolvable_conflicts;
            const int cand_h_add = final_g_dist + 4 * unresolvable_conflicts;
            if (!have_valid || unresolvable_conflicts < best_unres ||
                (unresolvable_conflicts == best_unres && cand_h_ff < best_h_ff)) {
                have_valid = true;
                best_unres = unresolvable_conflicts;
                best_h_ff = cand_h_ff;
                best_h_add = cand_h_add;
                eval_best_pref_ = eval_cur_pref_;
                eval_best_rp_q_ = rp_queue;
                if (out_rp_ops) eval_best_rp_ops_ = eval_cur_rp_ops_;
            }
            if (unresolvable_conflicts == 0 || !added_new_cf) {
                break;
            }
        }

        if (!have_valid) return false;
        out_h_ff = best_h_ff;
        out_h_add = best_h_add;
        out_pref_ops.swap(eval_best_pref_);
        rp_queue.swap(eval_best_rp_q_);
        if (out_rp_ops) out_rp_ops->swap(eval_best_rp_ops_);
        if (out_cf && out_num_cf) {
            *out_cf = conflict_facts;
            *out_num_cf = num_cf;
        }
        return true;
    }

    // Bounded concrete single-goal triple-queue (Q_PREF + Q_NOV + Q_REG) GBFS fallback for
    // monotonic-goal tasks (where no operator deletes any goal fact, so achieved goals and
    // monotonic intermediate facts can never be clobbered).
    bool run_single_goal_gbfs(int target_goal, double& fallback_time_used,
                              const std::vector<int>& goals, int depth = 0,
                              bool allow_early_defer = false,
                              bool* out_early_deferred = nullptr,
                              int pass_num = 2) {
        if (out_early_deferred) *out_early_deferred = false;
        const V30PassBudget pb30 = compute_v30_pass_budget(pass_num);
        const V29PassBudget pb = compute_v29_pass_budget(pass_num);
        const int max_expansions =
            use_v30_agenda_
                ? ((depth == 0) ? pb30.max_exp_d0
                                : ((depth == 1) ? pb30.max_exp_d1 : pb30.max_exp_d2))
                : (use_v29_agenda
                       ? ((depth == 0) ? pb.max_exp_d0
                                       : ((depth == 1) ? std::min(pb.max_exp_d1, 250)
                                                       : std::min(pb.max_exp_d2, 120)))
                       : ((depth == 0) ? 4000 : ((depth == 1) ? 800 : 400)));
        const double depth0_goal_sec = mono_depth0_goal_sec();
        const double depth1_goal_sec = use_v27_agenda ? 0.45 : 0.12;
        const double depth2_goal_sec = use_v27_agenda ? 0.20 : 0.06;
        const double max_goal_sec =
            use_v30_agenda_
                ? pb30.max_goal_sec
                : (use_v29_agenda
                       ? pb.max_goal_sec
                       : ((depth == 0) ? depth0_goal_sec
                                       : ((depth == 1) ? depth1_goal_sec : depth2_goal_sec)));
        const int early_defer_stagnant_cap = 120;

        if (state.test(target_goal)) return true;
        const double rem_total = remaining_mono_fallback_budget(fallback_time_used);
        if (rem_total <= 0.005) return false;
        const double t_start = guard.elapsed_sec();
        const double g_dl =
            std::min({current_deadline(), t_start + max_goal_sec, t_start + rem_total});
        if (t_start >= g_dl) return false;

        auto finish = [&](bool ok) -> bool {
            const double dt = std::max(0.0, guard.elapsed_sec() - t_start);
            fallback_time_used += dt;
            if (ok) {
                ++mono_fallback_achieved;
                reset_mono_progress_stall();
                last_sat_improve_sec = guard.elapsed_sec();
            } else {
                mono_fallback_since_progress += dt;
            }
            return ok;
        };

        const std::size_t per_node_bytes =
            state.words.size() * sizeof(std::uint64_t) + 128ULL;
        const std::size_t max_nodes =
            std::min<std::size_t>(65536ULL, (32ULL << 20) / std::max<std::size_t>(per_node_bytes, 64ULL));
        const std::size_t reg_node_cap = (max_nodes * 3ULL) / 4ULL;
        const std::size_t rss_lim_bytes =
            compute_rss_limit_bytes(guard.memory_limit_mb(), use_v28_agenda);
        double last_rss_sec = -1.0;
        auto mem_exceeded = [&](bool force = false) -> bool {
            if (guard.memory_limit_mb() == 0ULL) return false;
            if (use_v28_agenda && !force) {
                const double now = guard.elapsed_sec();
                if (last_rss_sec >= 0.0 && (now - last_rss_sec) < 0.025) return false;
                last_rss_sec = now;
            }
            return guard.current_rss_bytes() > rss_lim_bytes;
        };
        if (mem_exceeded(true)) return finish(false);

        struct Node {
            State s;
            int parent = -1;
            int op_id = -1;
            int g_depth = 0;
            bool expanded = false;
            bool pref_expanded = false;
            bool full_expanded = false;
            bool dead_end = false;
            int cached_h_ff = 0;
            int cached_h_add = 0;
            int enqueued_h_ff = std::numeric_limits<int>::max();
        };
        struct OpenEntry {
            int h_ff = 0;
            int h_add = 0;
            int g_depth = 0;
            int nid = 0;
            bool operator>(const OpenEntry& o) const noexcept {
                return std::tie(h_ff, h_add, g_depth, nid) >
                       std::tie(o.h_ff, o.h_add, o.g_depth, o.nid);
            }
        };
        struct NovEntry {
            int h_ff = 0;
            int novel_rank = 0; // 0 = newly added fact, 1 = newly deleted fact
            int h_add = 0;
            int g_depth = 0;
            int nid = 0;
            bool operator>(const NovEntry& o) const noexcept {
                return std::tie(h_ff, novel_rank, h_add, g_depth, nid) >
                       std::tie(o.h_ff, o.novel_rank, o.h_add, o.g_depth, o.nid);
            }
        };

        std::vector<Node> nodes;
        nodes.reserve(1024);
        std::unordered_set<State, StateHash> seen;
        seen.reserve(2048);

        Node root_node;
        root_node.s = state;
        nodes.push_back(std::move(root_node));
        seen.insert(state);

        std::priority_queue<OpenEntry, std::vector<OpenEntry>, std::greater<OpenEntry>> q_reg;
        std::priority_queue<OpenEntry, std::vector<OpenEntry>, std::greater<OpenEntry>> q_pref;
        std::priority_queue<NovEntry, std::vector<NovEntry>, std::greater<NovEntry>> q_nov;
        if (use_v28_agenda) {
            q_pref.push(OpenEntry{0, 0, 0, 0});
            q_reg.push(OpenEntry{0, 0, 0, 0});
        } else {
            q_reg.push(OpenEntry{0, 0, 0, 0});
        }

        // Compact width-1 novelty bitsets (8192 bits each, stack-allocated, zero heap blowup).
        std::array<std::uint64_t, 128> seen_added{};
        std::array<std::uint64_t, 128> seen_deleted{};
        auto reset_novelty_from = [&](const State& base_s) {
            seen_added.fill(0ULL);
            seen_deleted.fill(0ULL);
            for (std::size_t wi = 0; wi < base_s.words.size(); ++wi) {
                for (auto bits = base_s.words[wi]; bits; bits &= bits - 1) {
                    const std::size_t idx =
                        static_cast<std::size_t>(64 * wi + std::countr_zero(bits)) & 8191ULL;
                    seen_added[idx >> 6] |= (1ULL << (idx & 63ULL));
                }
            }
        };
        reset_novelty_from(state);

        auto eval_and_mark_novelty = [&](const GroundOperator& op, const State& cur_s) -> int {
            int rank = 2;
            for (int af : op.add_effects) {
                if (af >= 0 && af < task.num_facts && !cur_s.test(af)) {
                    const std::size_t idx = static_cast<std::size_t>(af) & 8191ULL;
                    const std::uint64_t mask = 1ULL << (idx & 63ULL);
                    if ((seen_added[idx >> 6] & mask) == 0ULL) {
                        seen_added[idx >> 6] |= mask;
                        rank = 0;
                    }
                }
            }
            for (int df : op.del_effects) {
                if (df >= 0 && df < task.num_facts && cur_s.test(df) &&
                    !contains_fact(op.add_effects, df)) {
                    const std::size_t idx = static_cast<std::size_t>(df) & 8191ULL;
                    const std::uint64_t mask = 1ULL << (idx & 63ULL);
                    if ((seen_deleted[idx >> 6] & mask) == 0ULL) {
                        seen_deleted[idx >> 6] |= mask;
                        if (rank > 1) rank = 1;
                    }
                }
            }
            return rank;
        };

        // Under use_v28_agenda, reuse class-level stamped buffers (zero per-call O(|O|) alloc/fill).
        std::vector<int> local_rp_fact_stamp;
        std::vector<int> local_rp_op_stamp;
        int local_cur_rp_stamp = 0;
        std::vector<int> local_rp_queue;
        std::vector<int> local_app_stamp;
        std::vector<int> local_app_hits;
        int local_cur_app_stamp = 0;
        std::vector<int> local_pref_stamp;
        int local_cur_pref_stamp = 0;
        std::vector<int> local_pref_ops;
        std::vector<int> local_applicable_ops;
        std::vector<int> local_scratch_fired;
        if (use_v28_agenda) {
            ensure_gbfs_buffers();
            gbfs_rp_queue_.clear();
            gbfs_pref_ops_.clear();
            gbfs_applicable_ops_.clear();
            gbfs_scratch_fired_.clear();
        } else {
            local_rp_fact_stamp.assign(static_cast<std::size_t>(task.num_facts), 0);
            local_rp_op_stamp.assign(task.operators.size(), 0);
            local_rp_queue.reserve(128);
            local_app_stamp.assign(task.operators.size(), 0);
            local_app_hits.assign(task.operators.size(), 0);
            local_pref_stamp.assign(task.operators.size(), 0);
        }
        std::vector<int>& rp_fact_stamp =
            use_v28_agenda ? gbfs_rp_fact_stamp_ : local_rp_fact_stamp;
        std::vector<int>& rp_op_stamp =
            use_v28_agenda ? gbfs_rp_op_stamp_ : local_rp_op_stamp;
        int& cur_rp_stamp = use_v28_agenda ? gbfs_cur_rp_stamp_ : local_cur_rp_stamp;
        std::vector<int>& rp_queue = use_v28_agenda ? gbfs_rp_queue_ : local_rp_queue;
        std::vector<int>& pref_ops = use_v28_agenda ? gbfs_pref_ops_ : local_pref_ops;
        std::vector<int>& applicable_ops =
            use_v28_agenda ? gbfs_applicable_ops_ : local_applicable_ops;
        std::vector<int>& scratch_fired =
            use_v28_agenda ? gbfs_scratch_fired_ : local_scratch_fired;
        State next_s(task.num_facts);
        State cur_s(task.num_facts);

        int expansions = 0;
        int best_h_ff = std::numeric_limits<int>::max();
        int pref_stall_expansions = 0;
        int expansions_since_best_h = 0;
        constexpr int kPrefStallThreshold = 8;
        constexpr int kEarlyDeferMinH = 16;
        std::int64_t prio_reg = 0;
        std::int64_t prio_pref = 0;
        std::int64_t prio_nov = 0;
        std::array<int, 16> root_cf{};
        int num_root_cf = 0;

        auto commit_solution = [&](int parent_nid, int last_op) -> bool {
            std::vector<int> subplan;
            subplan.push_back(last_op);
            for (int cur = parent_nid; cur >= 0 && nodes[static_cast<std::size_t>(cur)].op_id >= 0;
                 cur = nodes[static_cast<std::size_t>(cur)].parent) {
                subplan.push_back(nodes[static_cast<std::size_t>(cur)].op_id);
            }
            std::reverse(subplan.begin(), subplan.end());
            if (plan.size() + subplan.size() > 50000) return false;

            // Strictly replay-verify every operator onto concrete `state` before committing.
            State verify_ws = state;
            State tmp_ws(task.num_facts);
            for (int a : subplan) {
                const auto& op = task.operators[static_cast<std::size_t>(a)];
                if (!task.is_applicable(op, verify_ws)) return false;
                task.apply(op, verify_ws, tmp_ws, scratch_fired);
                verify_ws.words.swap(tmp_ws.words);
            }
            if (!verify_ws.test(target_goal)) return false;

            state = std::move(verify_ws);
            for (int a : subplan) plan.push_back(a);
            refresh_sat_goals(goals);
            if (!ordered_mode) {
                visited.insert(StateHash{}(state));
            } else {
                clear_last_action();
                clear_keep_facts();
            }
            return true;
        };

        auto advance_pref_stamp = [&]() -> int {
            if (use_v28_agenda) {
                if (++gbfs_cur_pref_stamp_ >= std::numeric_limits<int>::max() - 2) {
                    for (auto& st : gbfs_app_state_) st.pref_stamp = 0;
                    gbfs_cur_pref_stamp_ = 1;
                }
                return gbfs_cur_pref_stamp_;
            }
            if (++local_cur_pref_stamp >= std::numeric_limits<int>::max() - 2) {
                std::fill(local_pref_stamp.begin(), local_pref_stamp.end(), 0);
                local_cur_pref_stamp = 1;
            }
            return local_cur_pref_stamp;
        };

        auto expand_nonpref = [&](int nid, int cur_g, int h_ff, int h_add,
                                  int cur_p_stamp, bool& solved) -> bool {
            solved = false;
            if (nodes.size() >= max_nodes) return true;
            applicable_ops.clear();
            if (use_v28_agenda) {
                if (++gbfs_cur_app_stamp_ >= std::numeric_limits<int>::max() - 2) {
                    for (auto& st : gbfs_app_state_) st.app_stamp = 0;
                    gbfs_cur_app_stamp_ = 1;
                }
                const int ast = gbfs_cur_app_stamp_;
                auto scan_fact_v28 = [&](int f) {
                    for (int j = offset[static_cast<std::size_t>(f)];
                         j < offset[static_cast<std::size_t>(f) + 1]; ++j) {
                        const int a = consumers[static_cast<std::size_t>(j)];
                        const std::size_t ua = static_cast<std::size_t>(a);
                        auto& st = gbfs_app_state_[ua];
                        int hits = 0;
                        if (st.app_stamp != ast) {
                            st.app_stamp = ast;
                            hits = 1;
                            st.app_hits = 1;
                        } else {
                            hits = ++st.app_hits;
                        }
                        if (hits == st.arity && st.pref_stamp != cur_p_stamp) {
                            if (task.is_applicable(task.operators[ua], cur_s)) {
                                applicable_ops.push_back(a);
                            }
                        }
                    }
                };
                scan_fact_v28(task.num_facts);
                for (std::size_t wi = 0; wi < cur_s.words.size(); ++wi) {
                    for (auto bits = cur_s.words[wi]; bits; bits &= bits - 1) {
                        scan_fact_v28(static_cast<int>(64 * wi + std::countr_zero(bits)));
                    }
                }
            } else {
                if (++local_cur_app_stamp >= std::numeric_limits<int>::max() - 2) {
                    std::fill(local_app_stamp.begin(), local_app_stamp.end(), 0);
                    local_cur_app_stamp = 1;
                }
                auto scan_fact = [&](int f) {
                    for (int j = offset[static_cast<std::size_t>(f)];
                         j < offset[static_cast<std::size_t>(f) + 1]; ++j) {
                        const int a = consumers[static_cast<std::size_t>(j)];
                        const std::size_t ua = static_cast<std::size_t>(a);
                        if (local_app_stamp[ua] != local_cur_app_stamp) {
                            local_app_stamp[ua] = local_cur_app_stamp;
                            local_app_hits[ua] = 1;
                        } else {
                            ++local_app_hits[ua];
                        }
                        if (local_app_hits[ua] == arity[ua] &&
                            local_pref_stamp[ua] != cur_p_stamp) {
                            if (task.is_applicable(task.operators[ua], cur_s)) {
                                applicable_ops.push_back(a);
                            }
                        }
                    }
                };
                scan_fact(task.num_facts);
                for (std::size_t wi = 0; wi < cur_s.words.size(); ++wi) {
                    for (auto bits = cur_s.words[wi]; bits; bits &= bits - 1) {
                        scan_fact(static_cast<int>(64 * wi + std::countr_zero(bits)));
                    }
                }
            }

            for (int a : applicable_ops) {
                const auto& op = task.operators[static_cast<std::size_t>(a)];
                task.apply(op, cur_s, next_s, scratch_fired);
                if (next_s.test(target_goal)) {
                    solved = true;
                    return commit_solution(nid, a);
                }
                if (nodes.size() >= max_nodes) break;
                const int nov_r = eval_and_mark_novelty(op, cur_s);
                if (nodes.size() >= reg_node_cap && nov_r >= 2) continue;
                if (seen.insert(next_s).second) {
                    const int cid = static_cast<int>(nodes.size());
                    Node child;
                    child.s = next_s;
                    child.parent = nid;
                    child.op_id = a;
                    child.g_depth = cur_g + 1;
                    child.enqueued_h_ff = h_ff;
                    nodes.push_back(std::move(child));
                    q_reg.push(OpenEntry{h_ff, h_add, cur_g + 1, cid});
                    if (nov_r < 2) {
                        q_nov.push(NovEntry{h_ff, nov_r, h_add, cur_g + 1, cid});
                    }
                }
            }
            return true;
        };

        while ((!q_reg.empty() || !q_pref.empty() || !q_nov.empty()) &&
               expansions < max_expansions) {
            if ((expansions & 15) == 0) {
                guard.check_periodic(true);
                if (guard.elapsed_sec() >= g_dl || mem_exceeded()) return finish(false);
            }
            int q_pick = -1; // 0 = pref, 1 = nov, 2 = reg
            std::int64_t best_p = std::numeric_limits<std::int64_t>::max();
            if (!q_pref.empty() && prio_pref < best_p) {
                best_p = prio_pref;
                q_pick = 0;
            }
            if (!q_nov.empty() && prio_nov < best_p) {
                best_p = prio_nov;
                q_pick = 1;
            }
            if (!q_reg.empty() && prio_reg < best_p) {
                q_pick = 2;
            }
            int nid = -1;
            if (q_pick == 0) {
                nid = q_pref.top().nid;
                q_pref.pop();
                prio_pref += 1;
            } else if (q_pick == 1) {
                nid = q_nov.top().nid;
                q_nov.pop();
                prio_nov += 2;
            } else {
                nid = q_reg.top().nid;
                q_reg.pop();
                prio_reg += 2;
            }

            if (use_v28_agenda) {
                auto& node = nodes[static_cast<std::size_t>(nid)];
                if (node.dead_end) continue;
                if (q_pick == 0) {
                    if (node.pref_expanded || node.full_expanded) continue;
                } else {
                    if (node.full_expanded) continue;
                    if (node.pref_expanded) {
                        // Deferred non-preferred expansion: reuse cached heuristic, zero FF re-eval.
                        node.full_expanded = true;
                        ++expansions;
                        cur_s.words = node.s.words;
                        const int cur_g = node.g_depth;
                        const int h_ff = node.cached_h_ff;
                        const int h_add = node.cached_h_add;
                        const int empty_p_stamp = advance_pref_stamp();
                        bool solved = false;
                        const bool committed =
                            expand_nonpref(nid, cur_g, h_ff, h_add, empty_p_stamp, solved);
                        if (solved) return finish(committed);
                        continue;
                    }
                }
                node.pref_expanded = true;
                if (q_pick != 0) node.full_expanded = true;
            } else {
                if (nodes[static_cast<std::size_t>(nid)].expanded) continue;
                nodes[static_cast<std::size_t>(nid)].expanded = true;
            }
            ++expansions;

            cur_s.words = nodes[static_cast<std::size_t>(nid)].s.words;
            const int cur_g = nodes[static_cast<std::size_t>(nid)].g_depth;

            int h_ff = 0;
            int h_add = 0;
            const bool discover_cf =
                (expansions == 1) || ((expansions & 63) == 0 && num_root_cf < 16);
            const int c_passes = (expansions == 1) ? 5 : (discover_cf ? 2 : 1);
            if (!eval_single_goal_ff(cur_s, target_goal, g_dl, h_ff, h_add, pref_ops,
                                     rp_fact_stamp, rp_op_stamp, cur_rp_stamp, rp_queue,
                                     nullptr, c_passes,
                                     (num_root_cf > 0) ? &root_cf : nullptr, num_root_cf,
                                     discover_cf ? &root_cf : nullptr,
                                     discover_cf ? &num_root_cf : nullptr)) {
                if (use_v28_agenda) {
                    nodes[static_cast<std::size_t>(nid)].dead_end = true;
                }
                if (guard.elapsed_sec() >= g_dl) return finish(false);
                continue; // Unreachable dead-end state for target_goal.
            }
            if (use_v28_agenda) {
                nodes[static_cast<std::size_t>(nid)].cached_h_ff = h_ff;
                nodes[static_cast<std::size_t>(nid)].cached_h_add = h_add;
            }
            if (h_ff < best_h_ff) {
                best_h_ff = h_ff;
                prio_pref = std::min({prio_pref, prio_nov, prio_reg}) - 200;
                pref_stall_expansions = 0;
                expansions_since_best_h = 0;
                reset_novelty_from(cur_s);
            } else {
                ++expansions_since_best_h;
                if (use_v28_agenda && q_pick == 0) {
                    ++pref_stall_expansions;
                }
                if (use_v28_agenda && depth == 0 && allow_early_defer &&
                    best_h_ff >= kEarlyDeferMinH &&
                    expansions_since_best_h >= early_defer_stagnant_cap) {
                    if (out_early_deferred) *out_early_deferred = true;
                    return finish(false);
                }
            }

            const int cur_p_stamp = advance_pref_stamp();
            if (use_v28_agenda) {
                for (int pa : pref_ops) {
                    gbfs_app_state_[static_cast<std::size_t>(pa)].pref_stamp = cur_p_stamp;
                }
            } else {
                for (int pa : pref_ops) {
                    local_pref_stamp[static_cast<std::size_t>(pa)] = cur_p_stamp;
                }
            }

            // First expand preferred operators so conflict-free / checkpoint / goal-directed steps
            // are never starved by caps.
            int pref_children_added = 0;
            for (int a : pref_ops) {
                const auto& op = task.operators[static_cast<std::size_t>(a)];
                if (!task.is_applicable(op, cur_s)) continue;
                task.apply(op, cur_s, next_s, scratch_fired);
                if (next_s.test(target_goal)) {
                    return finish(commit_solution(nid, a));
                }
                if (nodes.size() < max_nodes && seen.insert(next_s).second) {
                    ++pref_children_added;
                    const int cid = static_cast<int>(nodes.size());
                    Node child;
                    child.s = next_s;
                    child.parent = nid;
                    child.op_id = a;
                    child.g_depth = cur_g + 1;
                    child.enqueued_h_ff = h_ff;
                    nodes.push_back(std::move(child));
                    const OpenEntry ent{h_ff, h_add, cur_g + 1, cid};
                    q_pref.push(ent);
                    q_reg.push(ent);
                    const int nov_r = eval_and_mark_novelty(op, cur_s);
                    if (nov_r < 2) {
                        q_nov.push(NovEntry{h_ff, nov_r, h_add, cur_g + 1, cid});
                    }
                }
            }

            // Under use_v28_agenda, defer the O(|O|) non-preferred scan while q_pref is actively
            // descending. Because `nid` remains in q_reg with full_expanded == false, if q_pref
            // later stalls or empties, q_reg will pop `nid` and expand all its non-preferred ops.
            if (use_v28_agenda && q_pick == 0) {
                if (pref_children_added > 0 && pref_stall_expansions < kPrefStallThreshold) {
                    if (nid == 0 || h_ff < nodes[static_cast<std::size_t>(nid)].enqueued_h_ff) {
                        nodes[static_cast<std::size_t>(nid)].enqueued_h_ff = h_ff;
                        q_reg.push(OpenEntry{h_ff, h_add, cur_g, nid});
                    }
                    continue;
                }
                if (pref_stall_expansions >= kPrefStallThreshold) {
                    const std::int64_t min_other = std::min(prio_nov, prio_reg);
                    if (prio_pref < min_other) prio_pref = min_other;
                }
                nodes[static_cast<std::size_t>(nid)].full_expanded = true;
            }

            bool solved = false;
            const bool committed = expand_nonpref(nid, cur_g, h_ff, h_add, cur_p_stamp, solved);
            if (solved) return finish(committed);
        }
        return finish(false);
    }

    // Conjunctive deadline-constrained delete-relaxed h_FF for a same-deadline EDF goal wave.
    // Excludes operators that advance the EDF clock past `dl`, providing sound dead-end pruning.
    bool eval_wave_ff(const State& cur_s,
                      const std::vector<int>& wave_goals,
                      const std::vector<int>& preserved_goals,
                      int dl,
                      const std::vector<int>& cur_off,
                      const std::vector<int>& cur_cons,
                      bool filter_dl,
                      double limit_dl,
                      int& out_h_ff,
                      int& out_h_add,
                      std::vector<int>& out_pref_ops) {
        out_pref_ops.clear();
        if (++wave_cur_target_stamp_ >= std::numeric_limits<int>::max() - 2) {
            std::fill(wave_target_stamp_.begin(), wave_target_stamp_.end(), 0);
            wave_cur_target_stamp_ = 1;
        }
        const int tst = wave_cur_target_stamp_;
        std::vector<int> cur_targets;
        cur_targets.reserve(wave_goals.size() + 4ULL);
        for (int g : wave_goals) {
            if (!cur_s.test(g) && wave_target_stamp_[static_cast<std::size_t>(g)] != tst) {
                wave_target_stamp_[static_cast<std::size_t>(g)] = tst;
                cur_targets.push_back(g);
            }
        }
        for (int pg : preserved_goals) {
            if (!cur_s.test(pg) && wave_target_stamp_[static_cast<std::size_t>(pg)] != tst) {
                wave_target_stamp_[static_cast<std::size_t>(pg)] = tst;
                cur_targets.push_back(pg);
            }
        }
        if (cur_targets.empty()) {
            out_h_ff = 0;
            out_h_add = 0;
            return true;
        }

        ensure_eval_buffers();
        const std::uint32_t est = next_eval_stamp();
        for (int b = 0; b <= max_bucket_used; ++b) {
            buckets[static_cast<std::size_t>(b)].clear();
        }
        max_bucket_used = 0;
        auto seed = [&](int f) {
            const std::size_t uf = static_cast<std::size_t>(f);
            fact_eval_stamp_[uf] = est;
            distance[uf] = 0;
            supporter[uf] = -1;
            buckets[0].push_back(f);
        };
        seed(task.num_facts);
        for (std::size_t i = 0; i < cur_s.words.size(); ++i) {
            for (auto bits = cur_s.words[i]; bits; bits &= bits - 1) {
                seed(static_cast<int>(64 * i + std::countr_zero(bits)));
            }
        }

        int unsat_targets = static_cast<int>(cur_targets.size());
        bool timed_out = false;
        const int* __restrict__ add_data_ptr = op_add_data_.data();
        const int* __restrict__ add_off_ptr = op_add_off_.data();
        for (int d = 0; d < infinity && unsat_targets > 0; ++d) {
            for (int f : buckets[static_cast<std::size_t>(d)]) {
                const std::size_t uf = static_cast<std::size_t>(f);
                if (distance[uf] != d) continue;
                if (d > 0 && wave_target_stamp_[uf] == tst) {
                    if (--unsat_targets == 0) break;
                }
                for (int j = cur_off[uf]; j < cur_off[uf + 1ULL]; ++j) {
                    if ((j & 16383) == 0) {
                        guard.check_periodic(true);
                        if (guard.elapsed_sec() >= limit_dl) {
                            timed_out = true;
                            break;
                        }
                    }
                    const int a = cur_cons[static_cast<std::size_t>(j)];
                    const std::size_t ua_op = static_cast<std::size_t>(a);
                    if (filter_dl &&
                        (wave_op_clock_add_[ua_op] > dl || wave_op_clock_req_[ua_op] > dl)) {
                        continue;
                    }
                    auto& eos = eval_op_state_[ua_op];
                    const bool fresh = (eos.stamp == est);
                    eos.stamp = est;
                    const int rem_a =
                        (fresh ? static_cast<int>(eos.rem) : static_cast<int>(eos.arity)) - 1;
                    int c = (fresh ? static_cast<int>(eos.cost) : 1) + d;
                    eos.rem = static_cast<std::uint8_t>(rem_a);
                    eos.cost = static_cast<std::uint16_t>(std::min(c, infinity));
                    if (rem_a != 0 || c >= infinity) continue;
                    const int abeg = add_off_ptr[ua_op];
                    const int aend = add_off_ptr[ua_op + 1ULL];
                    bool any_can_improve = false;
                    for (int idx = abeg; idx < aend; ++idx) {
                        const std::size_t ua = static_cast<std::size_t>(add_data_ptr[idx]);
                        const int old_d =
                            (fact_eval_stamp_[ua] == est) ? distance[ua] : infinity;
                        if (c <= old_d) {
                            any_can_improve = true;
                            break;
                        }
                    }
                    if (!any_can_improve) continue;
                    if (c == 1 && op_has_neg_pre_[ua_op]) {
                        for (int np : task.operators[ua_op].neg_pre) {
                            if (cur_s.test(np)) {
                                ++c;
                                break;
                            }
                        }
                    }
                    if (c >= infinity) continue;
                    const auto& m_cur = eval_op_meta_[ua_op];
                    for (int idx = abeg; idx < aend; ++idx) {
                        const int add = add_data_ptr[idx];
                        const std::size_t ua = static_cast<std::size_t>(add);
                        const int old_d =
                            (fact_eval_stamp_[ua] == est) ? distance[ua] : infinity;
                        if (c > old_d) continue;
                        if (c == old_d) {
                            const int prev = supporter[ua];
                            if (prev < 0) continue;
                            const auto& m_prev = eval_op_meta_[static_cast<std::size_t>(prev)];
                            if (std::tuple{m_cur.ndels, m_cur.cost, m_cur.neg_nadds} >=
                                std::tuple{m_prev.ndels, m_prev.cost, m_prev.neg_nadds}) {
                                continue;
                            }
                        } else {
                            if (c > max_bucket_used) max_bucket_used = c;
                            buckets[static_cast<std::size_t>(c)].push_back(add);
                            fact_eval_stamp_[ua] = est;
                            distance[ua] = c;
                        }
                        supporter[ua] = a;
                    }
                }
                if (timed_out) break;
            }
            if (timed_out) break;
        }
        if (timed_out) return false;
        int sum_add = 0;
        for (int t : cur_targets) {
            const std::size_t ut = static_cast<std::size_t>(t);
            if (fact_eval_stamp_[ut] != est || distance[ut] >= infinity) {
                return false;
            }
            sum_add = std::min(infinity, sum_add + distance[ut]);
        }

        if (++gbfs_cur_rp_stamp_ >= std::numeric_limits<int>::max() - 2) {
            std::fill(gbfs_rp_fact_stamp_.begin(), gbfs_rp_fact_stamp_.end(), 0);
            std::fill(gbfs_rp_op_stamp_.begin(), gbfs_rp_op_stamp_.end(), 0);
            gbfs_cur_rp_stamp_ = 1;
        }
        if (++wave_cur_rp_needed_stamp_ >= std::numeric_limits<int>::max() - 2) {
            std::fill(wave_rp_needed_stamp_.begin(), wave_rp_needed_stamp_.end(), 0);
            wave_cur_rp_needed_stamp_ = 1;
        }
        const int rp_st = gbfs_cur_rp_stamp_;
        const int need_st = wave_cur_rp_needed_stamp_;
        gbfs_rp_queue_.clear();
        for (int t : cur_targets) {
            const std::size_t ut = static_cast<std::size_t>(t);
            if (gbfs_rp_fact_stamp_[ut] != rp_st) {
                gbfs_rp_fact_stamp_[ut] = rp_st;
                gbfs_rp_queue_.push_back(t);
            }
            wave_rp_needed_stamp_[ut] = need_st;
        }
        int ff_count = 0;
        for (std::size_t qi = 0; qi < gbfs_rp_queue_.size(); ++qi) {
            const int f = gbfs_rp_queue_[qi];
            if (cur_s.test(f)) continue;
            const int a = supporter[static_cast<std::size_t>(f)];
            if (a < 0) continue;
            const std::size_t ua = static_cast<std::size_t>(a);
            if (gbfs_rp_op_stamp_[ua] == rp_st) continue;
            gbfs_rp_op_stamp_[ua] = rp_st;
            ++ff_count;
            const auto& op = task.operators[ua];
            bool all_pos_true = true;
            for (int p : op.pos_pre) {
                if (p >= 0 && p < task.num_facts) {
                    wave_rp_needed_stamp_[static_cast<std::size_t>(p)] = need_st;
                }
                if (!cur_s.test(p)) {
                    all_pos_true = false;
                    if (gbfs_rp_fact_stamp_[static_cast<std::size_t>(p)] != rp_st) {
                        gbfs_rp_fact_stamp_[static_cast<std::size_t>(p)] = rp_st;
                        gbfs_rp_queue_.push_back(p);
                    }
                }
            }
            if (all_pos_true && wave_op_clock_add_[ua] <= dl && task.is_applicable(op, cur_s)) {
                out_pref_ops.push_back(a);
            }
        }
        out_h_ff = std::max(1, ff_count);
        out_h_add = sum_add;
        return true;
    }

    // Bounded joint wave micro-GBFS for k (2 <= k <= 6) goals sharing the exact same earliest
    // finite EDF deadline rank `dl` on irreversible monotonic clock `cid`.
    bool run_wave_gbfs(const std::vector<int>& wave_goals,
                       const std::vector<int>& all_goals,
                       int cid,
                       int dl) {
        if (wave_goals.empty() || cid < 0) return false;
        const int start_clock = current_clock_rank(state, cid);
        if (start_clock < 0 || start_clock > dl) return false;

        const double total_wave_cap = std::min(15.0, std::max(3.0, 0.35 * initial_left));
        const double rem_wave_budget = total_wave_cap - wave_time_used_;
        if (rem_wave_budget <= 0.01) return false;
        const double t_start = guard.elapsed_sec();
        constexpr double kMaxWaveSec = 1.4;
        // Leave >= 0.35s headroom before current_deadline() so if a wave fails, the 1-by-1
        // agenda fallback still has room to run without being killed by v26_stall_deadline().
        const double dl_with_margin = current_deadline() - 0.35;
        const double g_dl =
            std::min({dl_with_margin, t_start + kMaxWaveSec, t_start + rem_wave_budget});
        if (t_start + 0.01 >= g_dl) return false;

        auto finish = [&](bool ok) -> bool {
            wave_time_used_ += std::max(0.0, guard.elapsed_sec() - t_start);
            return ok;
        };

        const std::size_t rss_lim_bytes =
            compute_rss_limit_bytes(guard.memory_limit_mb(), use_v28_agenda);
        double last_rss_sec = -1.0;
        auto mem_exceeded = [&](bool force = false) -> bool {
            if (guard.memory_limit_mb() == 0ULL) return false;
            if (!force) {
                const double now = guard.elapsed_sec();
                if (last_rss_sec >= 0.0 && (now - last_rss_sec) < 0.025) return false;
                last_rss_sec = now;
            }
            return guard.current_rss_bytes() > rss_lim_bytes;
        };
        if (mem_exceeded(true)) return finish(false);

        ensure_wave_clock_tables(cid);

        // Preserve all currently satisfied goals (including previously achieved goals and any
        // initially-true transaction/split-ready invariants) at the terminal wave state.
        std::vector<int> preserved_goals;
        preserved_goals.reserve(all_goals.size());
        for (int g : all_goals) {
            if (state.test(g)) preserved_goals.push_back(g);
        }

        // Build compact wave-relevant CSR via domain-independent backward relevance from the
        // current wave goals within clock window [start_clock, dl]. This strips irrelevant items
        // and out-of-window clock transitions (e.g. 314k -> ~4k ops, 86k -> ~11k ops).
        std::vector<int> w_offset;
        std::vector<int> w_consumers;
        bool use_wave_csr = false;
        if (task.operators.size() >= 4096ULL) {
            ensure_adders_csr();
            if (++wave_cur_dedup_stamp_ >= std::numeric_limits<int>::max() - 2) {
                std::fill(wave_op_dedup_stamp_.begin(), wave_op_dedup_stamp_.end(), 0);
                wave_cur_dedup_stamp_ = 1;
            }
            const int dst = wave_cur_dedup_stamp_;
            const int NF = task.num_facts;
            std::vector<int> active_ops;
            active_ops.reserve(4096ULL);
            std::vector<std::uint8_t> bq_seen(static_cast<std::size_t>(NF), 0);
            std::vector<std::uint8_t> added_by_active(static_cast<std::size_t>(NF), 0);
            std::vector<std::uint8_t> pre_of_active(static_cast<std::size_t>(NF), 0);
            std::vector<std::uint8_t> del_by_active(static_cast<std::size_t>(NF), 0);
            std::vector<int> bq;
            bq.reserve(256);
            for (int g : wave_goals) {
                if (g >= 0 && g < NF && !state.test(g) && !bq_seen[static_cast<std::size_t>(g)]) {
                    bq_seen[static_cast<std::size_t>(g)] = 1;
                    bq.push_back(g);
                }
            }
            auto add_wave_op = [&](int a) {
                const std::size_t ua = static_cast<std::size_t>(a);
                if (wave_op_dedup_stamp_[ua] == dst) return;
                if (wave_op_clock_add_[ua] > dl) return;
                const int req = wave_op_clock_req_[ua];
                if (req >= 0 && (req < start_clock || req > dl)) return;
                wave_op_dedup_stamp_[ua] = dst;
                active_ops.push_back(a);
                const auto& op = task.operators[ua];
                for (int p : op.pos_pre) {
                    if (p >= 0 && p < NF) {
                        const std::size_t up = static_cast<std::size_t>(p);
                        pre_of_active[up] = 1;
                        if (!bq_seen[up]) {
                            bq_seen[up] = 1;
                            bq.push_back(p);
                        }
                    }
                }
                for (int af : op.add_effects) {
                    if (af >= 0 && af < NF) added_by_active[static_cast<std::size_t>(af)] = 1;
                }
                for (int df : op.del_effects) {
                    if (df >= 0 && df < NF && !contains_fact(op.add_effects, df)) {
                        del_by_active[static_cast<std::size_t>(df)] = 1;
                    }
                }
            };
            auto drain_bq = [&]() {
                for (std::size_t qi = 0; qi < bq.size(); ++qi) {
                    const int f = bq[qi];
                    if (state.test(f)) continue;
                    const std::size_t uf = static_cast<std::size_t>(f);
                    for (int idx = add_offset[uf]; idx < add_offset[uf + 1ULL]; ++idx) {
                        add_wave_op(adders[static_cast<std::size_t>(idx)]);
                    }
                }
            };
            drain_bq();
            // 1-hop restoration closure for initially-true facts deleted by active ops that have
            // no restorer in active_ops yet (e.g. returning a vehicle to its starting location
            // or restoring a deleted preserved goal).
            const std::size_t bq_start2 = bq.size();
            for (int pg : preserved_goals) {
                if (pg >= 0 && pg < NF) pre_of_active[static_cast<std::size_t>(pg)] = 1;
            }
            for (int f = 0; f < NF; ++f) {
                const std::size_t uf = static_cast<std::size_t>(f);
                if (!state.test(f) || !del_by_active[uf] || !pre_of_active[uf] ||
                    added_by_active[uf]) {
                    continue;
                }
                if (edf_clock_id_[uf] == cid) continue; // Irreversible clock cannot be restored.
                const int n_add = add_offset[uf + 1ULL] - add_offset[uf];
                if (n_add > 0 && (n_add <= 256 || target[uf])) {
                    for (int idx = add_offset[uf]; idx < add_offset[uf + 1ULL]; ++idx) {
                        add_wave_op(adders[static_cast<std::size_t>(idx)]);
                    }
                }
            }
            if (bq.size() > bq_start2) {
                for (std::size_t qi = bq_start2; qi < bq.size(); ++qi) {
                    const int f = bq[qi];
                    if (state.test(f)) continue;
                    const std::size_t uf = static_cast<std::size_t>(f);
                    for (int idx = add_offset[uf]; idx < add_offset[uf + 1ULL]; ++idx) {
                        add_wave_op(adders[static_cast<std::size_t>(idx)]);
                    }
                }
            }
            if (!active_ops.empty() && active_ops.size() * 4ULL < task.operators.size() * 3ULL) {
                use_wave_csr = true;
                w_offset.assign(static_cast<std::size_t>(NF) + 2ULL, 0);
                for (int a : active_ops) {
                    const auto& op = task.operators[static_cast<std::size_t>(a)];
                    if (op.pos_pre.empty()) {
                        ++w_offset[static_cast<std::size_t>(NF)];
                    } else {
                        for (int p : op.pos_pre) ++w_offset[static_cast<std::size_t>(p)];
                    }
                }
                int w_edges = 0;
                for (int& cnt : w_offset) cnt = w_edges += cnt;
                w_consumers.resize(static_cast<std::size_t>(w_edges));
                for (std::size_t i = active_ops.size(); i-- > 0;) {
                    const int a = active_ops[i];
                    const auto& op = task.operators[static_cast<std::size_t>(a)];
                    if (op.pos_pre.empty()) {
                        w_consumers[static_cast<std::size_t>(
                            --w_offset[static_cast<std::size_t>(NF)])] = a;
                    } else {
                        for (int p : op.pos_pre) {
                            w_consumers[static_cast<std::size_t>(
                                --w_offset[static_cast<std::size_t>(p)])] = a;
                        }
                    }
                }
            }
        }
        const std::vector<int>& cur_off = use_wave_csr ? w_offset : offset;
        const std::vector<int>& cur_cons = use_wave_csr ? w_consumers : consumers;
        const bool filter_dl = !use_wave_csr;

        const std::size_t per_node_bytes =
            state.words.size() * sizeof(std::uint64_t) + 128ULL;
        const std::size_t max_nodes =
            std::min<std::size_t>(65536ULL, (32ULL << 20) / std::max<std::size_t>(per_node_bytes, 64ULL));
        const std::size_t reg_node_cap = (max_nodes * 3ULL) / 4ULL;
        constexpr int kMaxWaveExpansions = 20000;

        struct WaveNode {
            State s;
            int parent = -1;
            int op_id = -1;
            int g_depth = 0;
            int clock_rank = 0;
            bool pref_expanded = false;
            bool full_expanded = false;
            bool dead_end = false;
            int cached_h_ff = 0;
            int cached_unsat = 0;
        };
        struct WaveEntry {
            int f_clock = 0; // 2 * clock_ticks + h_ff
            int h_ff = 0;
            int unsat_wave = 0;
            int del_deg = 0;
            int clock_ticks = 0;
            int g_depth = 0;
            int nid = 0;
            bool operator>(const WaveEntry& o) const noexcept {
                return std::tie(f_clock, h_ff, unsat_wave, del_deg, clock_ticks, o.g_depth, nid) >
                       std::tie(o.f_clock, o.h_ff, o.unsat_wave, o.del_deg, o.clock_ticks,
                                g_depth, o.nid);
            }
        };
        struct ClkEntry {
            int clock_ticks = 0;
            int h_ff = 0;
            int del_deg = 0;
            int unsat_wave = 0;
            int g_depth = 0;
            int nid = 0;
            bool operator>(const ClkEntry& o) const noexcept {
                return std::tie(clock_ticks, h_ff, del_deg, unsat_wave, g_depth, nid) >
                       std::tie(o.clock_ticks, o.h_ff, o.del_deg, o.unsat_wave, o.g_depth, o.nid);
            }
        };
        auto op_del_deg = [&](const GroundOperator& op) noexcept -> int {
            int deg = 0;
            for (int d : op.del_effects) {
                if (d >= 0 && d < task.num_facts && !contains_fact(op.add_effects, d)) {
                    const std::size_t ud = static_cast<std::size_t>(d);
                    deg += cur_off[ud + 1ULL] - cur_off[ud];
                }
            }
            return deg;
        };

        auto is_wave_solved = [&](const State& s) noexcept -> bool {
            for (int g : wave_goals) {
                if (!s.test(g)) return false;
            }
            for (int pg : preserved_goals) {
                if (!s.test(pg)) return false;
            }
            return true;
        };
        auto all_preserved_true = [&](const State& s) noexcept -> bool {
            for (int pg : preserved_goals) {
                if (!s.test(pg)) return false;
            }
            return true;
        };
        auto count_unsat_wave = [&](const State& s) noexcept -> int {
            int u = 0;
            for (int g : wave_goals) {
                if (!s.test(g)) ++u;
            }
            return u;
        };

        std::vector<WaveNode> nodes;
        nodes.reserve(1024);
        std::unordered_set<State, StateHash> seen;
        seen.reserve(2048);

        WaveNode root_wn;
        root_wn.s = state;
        root_wn.clock_rank = start_clock;
        nodes.push_back(std::move(root_wn));
        seen.insert(state);

        std::priority_queue<WaveEntry, std::vector<WaveEntry>, std::greater<WaveEntry>> q_pref;
        std::priority_queue<ClkEntry, std::vector<ClkEntry>, std::greater<ClkEntry>> q_clk;
        std::priority_queue<WaveEntry, std::vector<WaveEntry>, std::greater<WaveEntry>> q_reg;
        const int root_unsat = count_unsat_wave(state);
        const WaveEntry root_ent{0, 0, root_unsat, 0, 0, 0, 0};
        q_pref.push(root_ent);
        q_clk.push(ClkEntry{0, 0, 0, root_unsat, 0, 0});
        q_reg.push(root_ent);

        gbfs_pref_ops_.clear();
        gbfs_applicable_ops_.clear();
        gbfs_scratch_fired_.clear();
        State cur_s(task.num_facts);
        State next_s(task.num_facts);

        auto commit_wave = [&](int parent_nid, int last_op) -> bool {
            std::vector<int> subplan;
            subplan.push_back(last_op);
            for (int cur = parent_nid; cur >= 0 && nodes[static_cast<std::size_t>(cur)].op_id >= 0;
                 cur = nodes[static_cast<std::size_t>(cur)].parent) {
                subplan.push_back(nodes[static_cast<std::size_t>(cur)].op_id);
            }
            std::reverse(subplan.begin(), subplan.end());
            if (plan.size() + subplan.size() > 50000) return false;

            // Strictly replay-verify every operator onto concrete `state` before committing.
            State verify_ws = state;
            State tmp_ws(task.num_facts);
            for (int a : subplan) {
                const auto& op = task.operators[static_cast<std::size_t>(a)];
                if (!task.is_applicable(op, verify_ws)) return false;
                task.apply(op, verify_ws, tmp_ws, gbfs_scratch_fired_);
                verify_ws.words.swap(tmp_ws.words);
            }
            if (!is_wave_solved(verify_ws)) return false;

            state = std::move(verify_ws);
            for (int a : subplan) plan.push_back(a);
            refresh_sat_goals(all_goals);
            if (!ordered_mode) {
                visited.insert(StateHash{}(state));
            } else {
                clear_last_action();
                clear_keep_facts();
            }
            return true;
        };

        auto deletes_rp_needed = [&](const GroundOperator& op, int need_st) noexcept -> bool {
            for (int d : op.del_effects) {
                if (d < 0 || d >= task.num_facts) continue;
                if (wave_rp_needed_stamp_[static_cast<std::size_t>(d)] == need_st &&
                    !contains_fact(op.add_effects, d)) {
                    return true;
                }
            }
            return false;
        };
        auto is_direct_inverse = [&](const GroundOperator& op, int prev_op_id) noexcept -> bool {
            if (prev_op_id < 0) return false;
            const auto& prev = task.operators[static_cast<std::size_t>(prev_op_id)];
            if (prev.add_effects.empty() || prev.del_effects.empty()) return false;
            if (op.del_effects.size() < prev.add_effects.size() ||
                op.add_effects.size() < prev.del_effects.size()) {
                return false;
            }
            for (int f : prev.add_effects) {
                if (!contains_fact(op.del_effects, f)) return false;
            }
            for (int f : prev.del_effects) {
                if (!contains_fact(op.add_effects, f)) return false;
            }
            return true;
        };

        auto expand_wave_nonpref = [&](int nid, int cur_g, int cur_clock, int h_ff, int cur_unsat,
                                       int pst, int need_st, bool preserved_intact,
                                       bool promoted_only, int& promoted_added,
                                       bool& solved) -> bool {
            solved = false;
            promoted_added = 0;
            if (nodes.size() >= max_nodes) return true;
            if (++gbfs_cur_app_stamp_ >= std::numeric_limits<int>::max() - 2) {
                for (auto& st : gbfs_app_state_) st.app_stamp = 0;
                gbfs_cur_app_stamp_ = 1;
            }
            const int ast = gbfs_cur_app_stamp_;
            const int parent_op_id = nodes[static_cast<std::size_t>(nid)].op_id;
            gbfs_applicable_ops_.clear();
            auto scan_wave_fact = [&](int f) {
                for (int j = cur_off[static_cast<std::size_t>(f)];
                     j < cur_off[static_cast<std::size_t>(f) + 1ULL]; ++j) {
                    const int a = cur_cons[static_cast<std::size_t>(j)];
                    const std::size_t ua = static_cast<std::size_t>(a);
                    auto& st = gbfs_app_state_[ua];
                    int hits = 0;
                    if (st.app_stamp != ast) {
                        st.app_stamp = ast;
                        hits = 1;
                        st.app_hits = 1U;
                    } else {
                        hits = ++st.app_hits;
                    }
                    if (hits == static_cast<int>(st.arity) && st.pref_stamp != pst) {
                        if (promoted_only) {
                            if (wave_op_clock_add_[ua] >= 0) continue;
                            const auto& op = task.operators[ua];
                            if (!deletes_rp_needed(op, need_st)) continue;
                            if (is_direct_inverse(op, parent_op_id)) continue;
                            if (task.is_applicable(op, cur_s)) {
                                gbfs_applicable_ops_.push_back(a);
                            }
                        } else if (wave_op_clock_add_[ua] <= dl &&
                                   task.is_applicable(task.operators[ua], cur_s)) {
                            gbfs_applicable_ops_.push_back(a);
                        }
                    }
                }
            };
            scan_wave_fact(task.num_facts);
            for (std::size_t wi = 0; wi < cur_s.words.size(); ++wi) {
                for (auto bits = cur_s.words[wi]; bits; bits &= bits - 1) {
                    scan_wave_fact(static_cast<int>(64 * wi + std::countr_zero(bits)));
                }
            }

            for (int a : gbfs_applicable_ops_) {
                const std::size_t ua = static_cast<std::size_t>(a);
                const int next_clock =
                    (wave_op_clock_add_[ua] >= 0) ? wave_op_clock_add_[ua] : cur_clock;
                if (next_clock > dl) continue;
                const auto& op = task.operators[ua];
                const bool promote =
                    promoted_only ||
                    (preserved_intact && next_clock == cur_clock && need_st > 0 &&
                     deletes_rp_needed(op, need_st) && !is_direct_inverse(op, parent_op_id));
                if (!promote && nodes.size() >= reg_node_cap) continue;
                task.apply(op, cur_s, next_s, gbfs_scratch_fired_);
                if (is_wave_solved(next_s)) {
                    solved = true;
                    return commit_wave(nid, a);
                }
                if (nodes.size() >= max_nodes) break;
                if (seen.insert(next_s).second) {
                    const int child_unsat = count_unsat_wave(next_s);
                    const int child_ticks = next_clock - start_clock;
                    const int est_h = std::max(0, h_ff - std::max(0, cur_unsat - child_unsat));
                    const int cid_node = static_cast<int>(nodes.size());
                    WaveNode wn;
                    wn.s = next_s;
                    wn.parent = nid;
                    wn.op_id = a;
                    wn.g_depth = cur_g + 1;
                    wn.clock_rank = next_clock;
                    nodes.push_back(std::move(wn));
                    const int ddeg = op_del_deg(op);
                    const WaveEntry ent{2 * child_ticks + est_h, est_h, child_unsat, ddeg,
                                        child_ticks, cur_g + 1, cid_node};
                    q_reg.push(ent);
                    if (promote) {
                        ++promoted_added;
                        q_pref.push(ent);
                        q_clk.push(ClkEntry{child_ticks, est_h, ddeg, child_unsat, cur_g + 1,
                                            cid_node});
                    }
                }
            }
            return true;
        };

        int expansions = 0;
        int best_unsat = root_unsat;
        int best_h_at_unsat = std::numeric_limits<int>::max();
        std::int64_t prio_pref = 0;
        std::int64_t prio_clk = 0;
        std::int64_t prio_reg = 0;

        while ((!q_pref.empty() || !q_clk.empty() || !q_reg.empty()) &&
               expansions < kMaxWaveExpansions) {
            if ((expansions & 15) == 0) {
                guard.check_periodic(true);
                if (guard.elapsed_sec() >= g_dl || mem_exceeded()) return finish(false);
            }
            int q_pick = -1; // 0 = pref, 1 = clk, 2 = reg
            std::int64_t best_p = std::numeric_limits<std::int64_t>::max();
            if (!q_pref.empty() && prio_pref < best_p) {
                best_p = prio_pref;
                q_pick = 0;
            }
            if (!q_clk.empty() && prio_clk < best_p) {
                best_p = prio_clk;
                q_pick = 1;
            }
            if (!q_reg.empty() && prio_reg < best_p) {
                q_pick = 2;
            }
            int nid = -1;
            if (q_pick == 0) {
                nid = q_pref.top().nid;
                q_pref.pop();
                prio_pref += 1;
            } else if (q_pick == 1) {
                nid = q_clk.top().nid;
                q_clk.pop();
                prio_clk += 2;
            } else {
                nid = q_reg.top().nid;
                q_reg.pop();
                prio_reg += 4;
            }
            {
                auto& node = nodes[static_cast<std::size_t>(nid)];
                if (node.dead_end) continue;
                if (q_pick != 2) {
                    if (node.pref_expanded || node.full_expanded) continue;
                    node.pref_expanded = true;
                } else {
                    if (node.full_expanded) continue;
                    if (node.pref_expanded) {
                        // Deferred full non-preferred expansion when q_reg catches up.
                        node.full_expanded = true;
                        ++expansions;
                        cur_s.words = node.s.words;
                        const int cur_g = node.g_depth;
                        const int cur_clock = node.clock_rank;
                        const int h_ff = node.cached_h_ff;
                        const int cur_unsat = node.cached_unsat;
                        if (cur_clock > dl) continue;
                        if (++gbfs_cur_pref_stamp_ >= std::numeric_limits<int>::max() - 2) {
                            for (auto& st : gbfs_app_state_) st.pref_stamp = 0;
                            gbfs_cur_pref_stamp_ = 1;
                        }
                        int dummy_prom = 0;
                        bool solved = false;
                        const bool committed = expand_wave_nonpref(
                            nid, cur_g, cur_clock, h_ff, cur_unsat, gbfs_cur_pref_stamp_, 0, false,
                            false, dummy_prom, solved);
                        if (solved) return finish(committed);
                        continue;
                    }
                    node.pref_expanded = true;
                    node.full_expanded = true;
                }
            }
            ++expansions;

            cur_s.words = nodes[static_cast<std::size_t>(nid)].s.words;
            const int cur_g = nodes[static_cast<std::size_t>(nid)].g_depth;
            const int cur_clock = nodes[static_cast<std::size_t>(nid)].clock_rank;
            if (cur_clock > dl) {
                nodes[static_cast<std::size_t>(nid)].dead_end = true;
                continue;
            }

            int h_ff = 0;
            int h_add = 0;
            if (!eval_wave_ff(cur_s, wave_goals, preserved_goals, dl, cur_off, cur_cons, filter_dl,
                              g_dl, h_ff, h_add, gbfs_pref_ops_)) {
                nodes[static_cast<std::size_t>(nid)].dead_end = true;
                if (guard.elapsed_sec() >= g_dl) return finish(false);
                continue; // Sound deadline-constrained dead-end prune.
            }
            const int cur_unsat = count_unsat_wave(cur_s);
            nodes[static_cast<std::size_t>(nid)].cached_h_ff = h_ff;
            nodes[static_cast<std::size_t>(nid)].cached_unsat = cur_unsat;
            if (cur_unsat < best_unsat ||
                (cur_unsat == best_unsat && h_ff < best_h_at_unsat)) {
                best_unsat = cur_unsat;
                best_h_at_unsat = h_ff;
                prio_pref = std::min({prio_pref, prio_clk, prio_reg}) - 32;
            }
            const int need_st = wave_cur_rp_needed_stamp_;
            const bool preserved_intact = all_preserved_true(cur_s);

            if (++gbfs_cur_pref_stamp_ >= std::numeric_limits<int>::max() - 2) {
                for (auto& st : gbfs_app_state_) st.pref_stamp = 0;
                gbfs_cur_pref_stamp_ = 1;
            }
            const int pst = gbfs_cur_pref_stamp_;
            for (int pa : gbfs_pref_ops_) {
                gbfs_app_state_[static_cast<std::size_t>(pa)].pref_stamp = pst;
            }

            // Expand preferred operators first.
            int pref_added = 0;
            for (int a : gbfs_pref_ops_) {
                const std::size_t ua = static_cast<std::size_t>(a);
                const int next_clock =
                    (wave_op_clock_add_[ua] >= 0) ? wave_op_clock_add_[ua] : cur_clock;
                if (next_clock > dl) continue;
                const auto& op = task.operators[ua];
                if (!task.is_applicable(op, cur_s)) continue;
                task.apply(op, cur_s, next_s, gbfs_scratch_fired_);
                if (is_wave_solved(next_s)) {
                    return finish(commit_wave(nid, a));
                }
                if (nodes.size() < max_nodes && seen.insert(next_s).second) {
                    ++pref_added;
                    const int child_unsat = count_unsat_wave(next_s);
                    const int child_ticks = next_clock - start_clock;
                    const int est_h = std::max(0, h_ff - std::max(0, cur_unsat - child_unsat));
                    const int ddeg = op_del_deg(op);
                    const int cid_node = static_cast<int>(nodes.size());
                    WaveNode wn;
                    wn.s = next_s;
                    wn.parent = nid;
                    wn.op_id = a;
                    wn.g_depth = cur_g + 1;
                    wn.clock_rank = next_clock;
                    nodes.push_back(std::move(wn));
                    const WaveEntry ent{2 * child_ticks + est_h, est_h, child_unsat, ddeg,
                                        child_ticks, cur_g + 1, cid_node};
                    q_pref.push(ent);
                    q_clk.push(ClkEntry{child_ticks, est_h, ddeg, child_unsat, cur_g + 1, cid_node});
                    q_reg.push(ent);
                }
            }

            if (q_pick != 2) {
                // On preferred/clock-guided pops, only expand zero-clock RP-needed alternatives
                // when preserved goals are intact (skipping irrelevant clock-advancing ops).
                int prom_added = 0;
                if (preserved_intact) {
                    bool solved = false;
                    const bool committed = expand_wave_nonpref(
                        nid, cur_g, cur_clock, h_ff, cur_unsat, pst, need_st, true, true,
                        prom_added, solved);
                    if (solved) return finish(committed);
                }
                if (pref_added + prom_added > 0) {
                    continue; // Defer non-promoted ops to q_reg for completeness.
                }
                nodes[static_cast<std::size_t>(nid)].full_expanded = true;
            }

            int dummy_prom = 0;
            bool solved = false;
            const bool committed = expand_wave_nonpref(
                nid, cur_g, cur_clock, h_ff, cur_unsat, pst, need_st, preserved_intact, false,
                dummy_prom, solved);
            if (solved) return finish(committed);
        }
        return finish(false);
    }

    // Recursive monotonic-fact subgoal chaining (depth <= 4): when stalled on goal g, inspect its
    // relaxed plan for unachieved intermediate monotonic facts m in M (either directly in the RP
    // or the monotonic checkpoint add of an intermediate RP fact f) with smaller FF distance than
    // g, and achieve them bottom-up first. Every achieved m in M permanently shrinks the DAG.
    bool solve_monotonic_goal_chaining(int target_goal,
                                       double& fallback_time_used,
                                       const std::vector<int>& goals,
                                       int depth,
                                       int cur_attempt_stamp,
                                       int& attempted_count,
                                       bool allow_early_defer = false,
                                       bool* out_early_deferred = nullptr,
                                       int pass_num = 2) {
        if (out_early_deferred) *out_early_deferred = false;
        static constexpr int kMaxDepth = 4;
        const V30PassBudget pb30 = compute_v30_pass_budget(pass_num);
        const V29PassBudget pb = compute_v29_pass_budget(pass_num);
        const int max_subgoals =
            use_v30_agenda_
                ? pb30.max_subgoals
                : (use_v29_agenda ? pb.max_subgoals : (use_v27_agenda ? 32 : 16));
        const int max_rounds = use_v27_agenda ? 16 : 8;

        if (state.test(target_goal)) return true;
        if (expired() || remaining_mono_fallback_budget(fallback_time_used) <= 0.005) {
            return false;
        }

        std::vector<int> rp_q;
        std::vector<int> rp_ops;
        std::vector<int> pref_tmp;
        rp_q.reserve(128);
        rp_ops.reserve(64);
        pref_tmp.reserve(32);

        struct MonoCand {
            int est_dist = 0;
            int tier = 0; // 0 = direct RP monotonic fact, 1 = save/load checkpoint of RP fact
            int fact = -1;
            bool operator<(const MonoCand& o) const noexcept {
                return std::tie(est_dist, tier, fact) < std::tie(o.est_dist, o.tier, o.fact);
            }
        };
        std::vector<MonoCand> cands;
        int last_g_h_ff = 0;
        bool hit_subgoal_cap = false;

        for (int round = 0; round < max_rounds && !state.test(target_goal); ++round) {
            const double rem_b = remaining_mono_fallback_budget(fallback_time_used);
            if (expired() || rem_b <= 0.005) return false;
            const double eval_cap =
                use_v30_agenda_
                    ? pb30.eval_cap
                    : (use_v29_agenda ? pb.max_goal_sec : (use_v27_agenda ? 0.40 : 0.15));
            const double eval_dl =
                std::min(current_deadline(), guard.elapsed_sec() + std::min(eval_cap, rem_b));

            const double t_rp0 = guard.elapsed_sec();
            int g_h_ff = 0;
            int g_h_add = 0;
            const int chain_c_passes =
                use_v30_agenda_
                    ? ((depth == 0) ? pb30.c_passes_d0 : pb30.c_passes_deep)
                    : (use_v29_agenda ? ((depth == 0) ? 2 : 1) : 5);
            const bool g_ok = eval_single_goal_ff(state, target_goal, eval_dl, g_h_ff, g_h_add,
                                                  pref_tmp, chain_rp_fact_stamp, chain_rp_op_stamp,
                                                  chain_cur_rp_stamp, rp_q, &rp_ops,
                                                  chain_c_passes);
            const double dt_rp = std::max(0.0, guard.elapsed_sec() - t_rp0);
            fallback_time_used += dt_rp;
            mono_fallback_since_progress += dt_rp;
            if (!g_ok) {
                return false;
            }
            last_g_h_ff = g_h_ff;
            if (depth >= kMaxDepth || g_h_ff < 3 || attempted_count >= max_subgoals) {
                if (attempted_count >= max_subgoals) hit_subgoal_cap = true;
                break;
            }

            const int raw_g_dist = fact_distance(target_goal);
            const int g_dist = (raw_g_dist < infinity) ? raw_g_dist : std::max(1, g_h_add);
            cands.clear();
            for (std::size_t rqi = 0; rqi < rp_q.size(); ++rqi) {
                const int f = rp_q[rqi];
                if (f < 0 || f >= task.num_facts || f == target_goal || state.test(f)) continue;
                const std::size_t uf = static_cast<std::size_t>(f);
                const int raw_df = fact_distance(f);
                const int df = (raw_df < infinity) ? raw_df
                                                   : std::max(0, g_dist - 1 - static_cast<int>(rqi));
                if (is_monotonic[uf]) {
                    if (df < g_dist) cands.push_back(MonoCand{df, 0, f});
                } else if (use_v27_agenda && !cp_offset_.empty()) {
                    const int cbeg = cp_offset_[uf];
                    const int cend = cp_offset_[uf + 1ULL];
                    for (int ci = cbeg; ci < cend; ++ci) {
                        const int m = cp_facts_[static_cast<std::size_t>(ci)];
                        if (m >= 0 && m < task.num_facts && m != target_goal && !state.test(m)) {
                            const int raw_dm = fact_distance(m);
                            const int dm = (raw_dm < infinity) ? raw_dm : (df + 1);
                            cands.push_back(MonoCand{dm, 1, m});
                        }
                    }
                }
            }
            for (int oid : rp_ops) {
                const auto& op = task.operators[static_cast<std::size_t>(oid)];
                for (int m : op.add_effects) {
                    if (m >= 0 && m < task.num_facts && m != target_goal && !state.test(m) &&
                        is_monotonic[static_cast<std::size_t>(m)]) {
                        const int raw_dm = fact_distance(m);
                        const int dm = (raw_dm < infinity) ? raw_dm : (g_dist - 1);
                        if (target[static_cast<std::size_t>(m)] || dm < g_dist) {
                            cands.push_back(MonoCand{dm, 0, m});
                        }
                    }
                }
                if (use_v27_agenda && !cp_offset_.empty()) {
                    // Also checkpoint already-true volatile facts required by RP operators
                    // before later actions overwrite or evict them.
                    for (int p : op.pos_pre) {
                        if (p < 0 || p >= task.num_facts || !state.test(p)) continue;
                        const std::size_t up = static_cast<std::size_t>(p);
                        if (is_monotonic[up]) continue;
                        const int cbeg = cp_offset_[up];
                        const int cend = cp_offset_[up + 1ULL];
                        for (int ci = cbeg; ci < cend; ++ci) {
                            const int m = cp_facts_[static_cast<std::size_t>(ci)];
                            if (m >= 0 && m < task.num_facts && m != target_goal && !state.test(m)) {
                                const int raw_dm = fact_distance(m);
                                const int dm = (raw_dm < infinity) ? raw_dm : 1;
                                cands.push_back(MonoCand{dm, 1, m});
                            }
                        }
                    }
                }
            }
            if (cands.empty()) break;

            if (use_v27_agenda && cands.size() > 1ULL) {
                std::sort(cands.begin(), cands.end(),
                          [](const MonoCand& a, const MonoCand& b) noexcept {
                              return std::tie(a.fact, a.est_dist, a.tier) <
                                     std::tie(b.fact, b.est_dist, b.tier);
                          });
                cands.erase(
                    std::unique(cands.begin(), cands.end(),
                                [](const MonoCand& a, const MonoCand& b) noexcept {
                                    return a.fact == b.fact;
                                }),
                    cands.end());
            }
            std::sort(cands.begin(), cands.end());
            bool chained_any = false;
            int tried_this_round = 0;
            int checked_this_round = 0;
            std::vector<int> rp_q_sub;
            std::vector<int> pref_sub;

            if (use_v27_agenda) {
                struct EvalCand {
                    int h_ff = 0;
                    int est_dist = 0;
                    int tier = 0;
                    int fact = -1;
                    bool operator<(const EvalCand& o) const noexcept {
                        return std::tie(h_ff, est_dist, tier, fact) <
                               std::tie(o.h_ff, o.est_dist, o.tier, o.fact);
                    }
                };
                std::vector<EvalCand> eval_cands;
                eval_cands.reserve(8);
                for (std::size_t ci = 0;
                     ci < cands.size() && checked_this_round < 16 && eval_cands.size() < 8ULL;
                     ++ci) {
                    const int m = cands[ci].fact;
                    if (m < 0 || m >= task.num_facts || state.test(m)) continue;
                    if (chain_subgoal_stamp[static_cast<std::size_t>(m)] == cur_attempt_stamp) {
                        continue;
                    }
                    const double rem_sub = remaining_mono_fallback_budget(fallback_time_used);
                    if (expired() || rem_sub <= 0.005) {
                        return false;
                    }

                    ++checked_this_round;
                    int m_h_ff = 0;
                    int m_h_add = 0;
                    bool m_ok = false;
                    if (use_v28_agenda && fact_distance(m) < infinity &&
                        supporter[static_cast<std::size_t>(m)] >= 0) {
                        // Reuse the already-computed RPG from target_goal in O(|RP_m|) instead
                        // of running up to 8 redundant O(|O|) RPG propagations from the same state.
                        if (++chain_cur_rp_stamp >= std::numeric_limits<int>::max() - 2) {
                            std::fill(chain_rp_fact_stamp.begin(), chain_rp_fact_stamp.end(), 0);
                            std::fill(chain_rp_op_stamp.begin(), chain_rp_op_stamp.end(), 0);
                            chain_cur_rp_stamp = 1;
                        }
                        const int rst = chain_cur_rp_stamp;
                        rp_q_sub.clear();
                        rp_q_sub.push_back(m);
                        chain_rp_fact_stamp[static_cast<std::size_t>(m)] = rst;
                        int fast_ff = 0;
                        bool valid_trace = true;
                        for (std::size_t qi = 0; qi < rp_q_sub.size(); ++qi) {
                            const int f = rp_q_sub[qi];
                            if (state.test(f)) continue;
                            const int fd = fact_distance(f);
                            const int a = supporter[static_cast<std::size_t>(f)];
                            if (fd >= infinity || a < 0) {
                                valid_trace = false;
                                break;
                            }
                            if (chain_rp_op_stamp[static_cast<std::size_t>(a)] == rst) continue;
                            chain_rp_op_stamp[static_cast<std::size_t>(a)] = rst;
                            ++fast_ff;
                            for (int p : task.operators[static_cast<std::size_t>(a)].pos_pre) {
                                if (p < 0 || p >= task.num_facts || state.test(p)) continue;
                                if (fact_distance(p) >= fd) {
                                    valid_trace = false;
                                    break;
                                }
                                if (chain_rp_fact_stamp[static_cast<std::size_t>(p)] != rst) {
                                    chain_rp_fact_stamp[static_cast<std::size_t>(p)] = rst;
                                    rp_q_sub.push_back(p);
                                }
                            }
                            if (!valid_trace) break;
                        }
                        if (valid_trace && fast_ff > 0) {
                            m_ok = true;
                            m_h_ff = fast_ff;
                        }
                    }
                    if (!m_ok) {
                        const double t_sub0 = guard.elapsed_sec();
                        const double sub_cap =
                            use_v30_agenda_ ? pb30.eval_cap
                                            : (use_v29_agenda ? pb.max_goal_sec : 0.25);
                        const double sub_dl =
                            std::min(current_deadline(), t_sub0 + std::min(sub_cap, rem_sub));
                        m_ok = eval_single_goal_ff(state, m, sub_dl, m_h_ff, m_h_add, pref_sub,
                                                   chain_rp_fact_stamp, chain_rp_op_stamp,
                                                   chain_cur_rp_stamp, rp_q_sub);
                        const double dt_sub = std::max(0.0, guard.elapsed_sec() - t_sub0);
                        fallback_time_used += dt_sub;
                        mono_fallback_since_progress += dt_sub;
                    }
                    if (!m_ok || m_h_ff >= g_h_ff) {
                        chain_subgoal_stamp[static_cast<std::size_t>(m)] = cur_attempt_stamp;
                        continue;
                    }
                    eval_cands.push_back(
                        EvalCand{m_h_ff, cands[ci].est_dist, cands[ci].tier, m});
                    if (m_h_ff <= 2) break;
                }
                std::sort(eval_cands.begin(), eval_cands.end());
                for (const auto& ec : eval_cands) {
                    if (attempted_count >= max_subgoals || tried_this_round >= 4) break;
                    const int m = ec.fact;
                    if (state.test(m)) continue;
                    if (chain_subgoal_stamp[static_cast<std::size_t>(m)] == cur_attempt_stamp) {
                        continue;
                    }
                    if (expired() || remaining_mono_fallback_budget(fallback_time_used) <= 0.005) {
                        return false;
                    }
                    chain_subgoal_stamp[static_cast<std::size_t>(m)] = cur_attempt_stamp;
                    ++attempted_count;
                    ++tried_this_round;
                    if (solve_monotonic_goal_chaining(m, fallback_time_used, goals, depth + 1,
                                                      cur_attempt_stamp, attempted_count, false,
                                                      nullptr, pass_num)) {
                        chained_any = true;
                        break;
                    }
                }
            } else {
                for (std::size_t ci = 0;
                     ci < cands.size() && attempted_count < max_subgoals &&
                     checked_this_round < 12;
                     ++ci) {
                    const int m = cands[ci].fact;
                    if (m < 0 || m >= task.num_facts || state.test(m)) continue;
                    if (chain_subgoal_stamp[static_cast<std::size_t>(m)] == cur_attempt_stamp) {
                        continue;
                    }
                    if (expired() || remaining_mono_fallback_budget(fallback_time_used) <= 0.005) {
                        return false;
                    }

                    // Verify strictly smaller FF distance than target_goal before committing search.
                    ++checked_this_round;
                    const double t_sub0 = guard.elapsed_sec();
                    int m_h_ff = 0;
                    int m_h_add = 0;
                    const double sub_dl = std::min(current_deadline(), t_sub0 + 0.10);
                    const bool m_ok =
                        eval_single_goal_ff(state, m, sub_dl, m_h_ff, m_h_add, pref_sub,
                                            chain_rp_fact_stamp, chain_rp_op_stamp,
                                            chain_cur_rp_stamp, rp_q_sub);
                    const double dt_sub = std::max(0.0, guard.elapsed_sec() - t_sub0);
                    fallback_time_used += dt_sub;
                    mono_fallback_since_progress += dt_sub;
                    if (!m_ok || m_h_ff >= g_h_ff) {
                        chain_subgoal_stamp[static_cast<std::size_t>(m)] = cur_attempt_stamp;
                        continue;
                    }

                    chain_subgoal_stamp[static_cast<std::size_t>(m)] = cur_attempt_stamp;
                    ++attempted_count;
                    ++tried_this_round;

                    if (solve_monotonic_goal_chaining(m, fallback_time_used, goals, depth + 1,
                                                      cur_attempt_stamp, attempted_count, false,
                                                      nullptr, pass_num)) {
                        chained_any = true;
                        break;
                    }
                    if (tried_this_round >= 4) break;
                }
            }
            if (!chained_any) break;
        }

        if (state.test(target_goal)) return true;
        if (!use_v30_agenda_ && use_v29_agenda && depth == 0 && allow_early_defer && pass_num < 2 &&
            hit_subgoal_cap && last_g_h_ff >= 16) {
            if (out_early_deferred) *out_early_deferred = true;
            return false;
        }
        return run_single_goal_gbfs(target_goal, fallback_time_used, goals, depth,
                                    allow_early_defer, out_early_deferred, pass_num);
    }

    bool try_monotonic_fallback_goal(int target_goal, double& fallback_time_used,
                                     const std::vector<int>& goals,
                                     bool allow_early_defer = false,
                                     bool* out_early_deferred = nullptr,
                                     int pass_num = 2) {
        if (out_early_deferred) *out_early_deferred = false;
        if (state.test(target_goal)) return true;
        if (expired() || remaining_mono_fallback_budget(fallback_time_used) <= 0.005) {
            return false;
        }
        if (++chain_cur_subgoal_stamp >= std::numeric_limits<int>::max() - 2) {
            std::fill(chain_subgoal_stamp.begin(), chain_subgoal_stamp.end(), 0);
            chain_cur_subgoal_stamp = 1;
        }
        int attempted_count = 0;
        return solve_monotonic_goal_chaining(target_goal, fallback_time_used, goals, 0,
                                             chain_cur_subgoal_stamp, attempted_count,
                                             allow_early_defer, out_early_deferred, pass_num);
    }

public:
    Agenda(const Task& t, ResourceGuard& g, double start, double end, double hard_end,
           double left_sec, bool v23_goal_order, bool v24_agenda, bool v26_budget,
           bool v27_agenda, bool v28_agenda, double progress_hard_end = -1.0,
           bool v29_agenda = false, bool v30_agenda = false)
        : task(t), guard(g), start_sec(start), deadline(end), hard_deadline(hard_end),
          progress_hard_deadline(progress_hard_end >= 0.0 ? progress_hard_end : hard_end),
          initial_left(left_sec), use_v23_goal_order(v23_goal_order), use_v24_agenda(v24_agenda),
          use_v26_budget(v26_budget), use_v27_agenda(v27_agenda), use_v28_agenda(v28_agenda),
          use_v29_agenda(v29_agenda), use_v30_agenda_(v30_agenda),
          mutex_oracle(t, g, end, v23_goal_order || v24_agenda),
          state(t.initial_state), offset(t.num_facts + 2), supporter(t.num_facts + 1),
          producers(t.num_facts), distance(t.num_facts + 1),
          cost(v28_agenda ? 0ULL : t.operators.size()),
          target(t.num_facts) {}

    void init_csr_for_test(bool with_conflict_tables) {
        arity.clear();
        arity.reserve(task.operators.size());
        std::fill(offset.begin(), offset.end(), 0);
        for (const auto& op : task.operators) {
            arity.push_back(std::max<int>(1, static_cast<int>(op.pos_pre.size())));
            if (op.pos_pre.empty()) ++offset[static_cast<std::size_t>(task.num_facts)];
            for (int f : op.pos_pre) ++offset[static_cast<std::size_t>(f)];
        }
        int edges = 0;
        for (int& count : offset) count = edges += count;
        consumers.resize(static_cast<std::size_t>(edges));
        for (int a = static_cast<int>(arity.size()) - 1; a >= 0; --a) {
            const auto& op = task.operators[static_cast<std::size_t>(a)];
            if (op.pos_pre.empty()) {
                consumers[static_cast<std::size_t>(--offset[static_cast<std::size_t>(task.num_facts)])] = a;
            }
            for (int f : op.pos_pre) {
                consumers[static_cast<std::size_t>(--offset[static_cast<std::size_t>(f)])] = a;
            }
        }
        if (with_conflict_tables) {
            add_offset.assign(static_cast<std::size_t>(task.num_facts) + 1ULL, 0);
            for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
                for (int af : task.operators[oi].add_effects) {
                    if (af >= 0 && af < task.num_facts) {
                        ++add_offset[static_cast<std::size_t>(af) + 1ULL];
                    }
                }
            }
            for (std::size_t i = 1; i <= static_cast<std::size_t>(task.num_facts); ++i) {
                add_offset[i] += add_offset[i - 1];
            }
            adders.resize(static_cast<std::size_t>(add_offset[static_cast<std::size_t>(task.num_facts)]));
            std::vector<int> wpos = add_offset;
            for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
                for (int af : task.operators[oi].add_effects) {
                    if (af >= 0 && af < task.num_facts) {
                        adders[static_cast<std::size_t>(wpos[static_cast<std::size_t>(af)]++)] =
                            static_cast<int>(oi);
                    }
                }
            }
            rp_needed_stamp.assign(static_cast<std::size_t>(task.num_facts), 0);
            rp_needed_count.assign(static_cast<std::size_t>(task.num_facts), 0);
            cur_rp_needed_stamp = 0;
            cf_bit_stamp.assign(static_cast<std::size_t>(task.num_facts) + 1ULL, 0);
            cf_bit_mask.assign(static_cast<std::size_t>(task.num_facts) + 1ULL, 0U);
            fact_clob.assign(static_cast<std::size_t>(task.num_facts) + 1ULL, 0U);
            cur_cf_stamp = 0;
            pref_dedup_stamp.assign(task.operators.size(), 0);
            cur_pref_dedup_stamp = 0;
        }
        ensure_eval_buffers();
        ensure_gbfs_buffers();
    }

    bool eval_ff_for_test(const State& s, int target_goal, int max_conflict_passes,
                          int& out_h_ff, int& out_h_add, std::vector<int>& out_pref,
                          std::vector<int>& out_rp_ops) {
        return eval_single_goal_ff(s, target_goal, deadline, out_h_ff, out_h_add, out_pref,
                                   gbfs_rp_fact_stamp_, gbfs_rp_op_stamp_, gbfs_cur_rp_stamp_,
                                   gbfs_rp_queue_, &out_rp_ops, max_conflict_passes);
    }

    bool run(SearchResult& result) {
        // Prioritize goals with more mandatory conditions, e.g. those
        // requiring scarce resources that other goals could also use.
        std::vector<int> difficulty(task.num_facts, task.num_facts);
        arity.reserve(task.operators.size());
        for (const auto& op : task.operators) {
            guard.check_periodic();
            arity.push_back(std::max<int>(1, static_cast<int>(op.pos_pre.size())));
            if (op.pos_pre.empty()) ++offset[task.num_facts];
            for (int f : op.pos_pre)
                ++offset[f];
            for (int f : op.add_effects) {
                ++producers[f];
                difficulty[f] = std::min(difficulty[f], arity.back());
            }
        }
        int edges = 0;
        for (int& count : offset)
            count = edges += count;
        consumers.resize(edges);
        for (int a = static_cast<int>(arity.size()) - 1; a >= 0; --a) {
            guard.check_periodic();
            const auto& op = task.operators[a];
            if (op.pos_pre.empty()) consumers[--offset[task.num_facts]] = a;
            for (int f : op.pos_pre)
                consumers[--offset[f]] = a;
        }
        std::vector<int> goals;
        goals.reserve(task.goal_pos.size());
        for (int g : task.goal_pos) {
            if (g >= 0 && g < task.num_facts && !target[static_cast<std::size_t>(g)]) {
                target[static_cast<std::size_t>(g)] = true;
                goals.push_back(g);
            }
        }
        if (goals.empty()) return false;

        cur_sat_goals = 0;
        for (int g : goals) {
            if (state.test(g)) ++cur_sat_goals;
        }
        init_sat_goals = cur_sat_goals;
        total_goals = static_cast<int>(goals.size());
        best_sat_goals = cur_sat_goals;
        last_sat_improve_sec = -1.0;

        if (use_v24_agenda && goals.size() >= 2 && goals.size() <= 4096) {
            analyze_v24_chains_and_priorities(goals);
        }

        bool has_order_edges = false;
        if (use_v23_goal_order && goals.size() >= 2 && goals.size() <= 4096) {
            has_order_edges = order_goals_koehler_hoffmann(goals, difficulty);
        }
        if (!has_order_edges) {
            if (use_v24_agenda && has_v24_priority && goal_deadline.size() == goals.size()) {
                std::vector<std::size_t> perm(goals.size());
                for (std::size_t i = 0; i < goals.size(); ++i) perm[i] = i;
                std::stable_sort(perm.begin(), perm.end(), [&](std::size_t a, std::size_t b) {
                    return std::tuple{goal_deadline[a], -goal_res_demand[a],
                                      -goal_direct_demand[a],
                                      -difficulty[static_cast<std::size_t>(goals[a])]} <
                           std::tuple{goal_deadline[b], -goal_res_demand[b],
                                      -goal_direct_demand[b],
                                      -difficulty[static_cast<std::size_t>(goals[b])]};
                });
                std::vector<int> sorted_goals;
                sorted_goals.reserve(goals.size());
                for (std::size_t idx : perm) sorted_goals.push_back(goals[idx]);
                goals.swap(sorted_goals);
            } else {
                std::stable_sort(goals.begin(), goals.end(),
                                 [&](int x, int y) { return difficulty[x] > difficulty[y]; });
            }
        }
        if (use_v29_agenda && goals.size() >= 2 && goals.size() <= 4096) {
            std::vector<int> saved_goals;
            const bool keep_existing_order =
                has_order_edges || (use_v24_agenda && has_v24_priority);
            if (keep_existing_order) saved_goals = goals;
            analyze_consumptive_clear_graph(goals);
            if (keep_existing_order && has_consumptive_goal_order_) {
                goals.swap(saved_goals);
                has_consumptive_goal_order_ = false;
            }
        }
        ordered_mode =
            (use_v23_goal_order && has_order_edges) ||
            (use_v29_agenda && has_consumptive_clear_graph_);
        if (ordered_mode) {
            protected_stamp.assign(static_cast<std::size_t>(task.num_facts), 0);
            keep_stamp.assign(static_cast<std::size_t>(task.num_facts), 0);
            banned_op_stamp.assign(task.operators.size(), 0);
        }
        const bool nearest = !has_order_edges && !(use_v24_agenda && has_v24_priority) &&
                             !has_consumptive_goal_order_ &&
                             (difficulty[goals.front()] == 1);
        if (!ordered_mode) {
            visited.insert(StateHash{}(state));
        }

        // Static O(|O|) monotonic-fact analysis (v25) plus syntactic check for
        // monotonic-goal bounded concrete single-goal fallback.
        monotonic_fallback_enabled = false;
        const std::size_t mono_op_cap = compute_mono_op_cap(use_v27_agenda);
        if (use_v24_agenda && task.goal_neg.empty() && !task.has_axioms() &&
            task.goal_extra_cond < 0 && task.operators.size() <= mono_op_cap &&
            task.num_facts <= 30000) {
            const int n_base = std::min(std::max(0, task.num_base_facts), task.num_facts);
            is_monotonic.assign(static_cast<std::size_t>(task.num_facts), 0);
            std::vector<std::uint8_t> has_add(static_cast<std::size_t>(n_base), 0);
            std::vector<std::uint8_t> has_del(static_cast<std::size_t>(n_base), 0);
            monotonic_fallback_enabled = true;
            for (const auto& op : task.operators) {
                for (int af : op.add_effects) {
                    if (af >= 0 && af < n_base) {
                        has_add[static_cast<std::size_t>(af)] = 1;
                    }
                }
                for (int d : op.del_effects) {
                    if (d >= 0 && d < task.num_facts && !contains_fact(op.add_effects, d)) {
                        if (d < n_base) has_del[static_cast<std::size_t>(d)] = 1;
                        if (target[static_cast<std::size_t>(d)]) {
                            monotonic_fallback_enabled = false;
                        }
                    }
                }
                for (const auto& ce : op.cond_effects) {
                    for (int af : ce.adds) {
                        if (af >= 0 && af < n_base) has_add[static_cast<std::size_t>(af)] = 1;
                    }
                    for (int d : ce.dels) {
                        if (d >= 0 && d < task.num_facts && !contains_fact(ce.adds, d) &&
                            !contains_fact(op.add_effects, d)) {
                            if (d < n_base) has_del[static_cast<std::size_t>(d)] = 1;
                            if (target[static_cast<std::size_t>(d)]) {
                                monotonic_fallback_enabled = false;
                            }
                        }
                    }
                }
            }
            for (int f = 0; f < n_base; ++f) {
                const std::size_t uf = static_cast<std::size_t>(f);
                if (has_add[uf] && !has_del[uf]) {
                    is_monotonic[uf] = 1;
                }
            }
            if (monotonic_fallback_enabled) {
                add_offset.assign(static_cast<std::size_t>(task.num_facts) + 1ULL, 0);
                for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
                    for (int af : task.operators[oi].add_effects) {
                        if (af >= 0 && af < task.num_facts) {
                            ++add_offset[static_cast<std::size_t>(af) + 1ULL];
                        }
                    }
                }
                for (std::size_t i = 1; i <= static_cast<std::size_t>(task.num_facts); ++i) {
                    add_offset[i] += add_offset[i - 1];
                }
                adders.resize(static_cast<std::size_t>(
                    add_offset[static_cast<std::size_t>(task.num_facts)]));
                {
                    std::vector<int> wpos = add_offset;
                    for (std::size_t oi = 0; oi < task.operators.size(); ++oi) {
                        for (int af : task.operators[oi].add_effects) {
                            if (af >= 0 && af < task.num_facts) {
                                adders[static_cast<std::size_t>(
                                    wpos[static_cast<std::size_t>(af)]++)] = static_cast<int>(oi);
                            }
                        }
                    }
                }
                rp_needed_stamp.assign(static_cast<std::size_t>(task.num_facts), 0);
                rp_needed_count.assign(static_cast<std::size_t>(task.num_facts), 0);
                cur_rp_needed_stamp = 0;
                cf_bit_stamp.assign(static_cast<std::size_t>(task.num_facts) + 1ULL, 0);
                cf_bit_mask.assign(static_cast<std::size_t>(task.num_facts) + 1ULL, 0U);
                fact_clob.assign(static_cast<std::size_t>(task.num_facts) + 1ULL, 0U);
                cur_cf_stamp = 0;
                pref_dedup_stamp.assign(task.operators.size(), 0);
                cur_pref_dedup_stamp = 0;
                chain_rp_fact_stamp.assign(static_cast<std::size_t>(task.num_facts), 0);
                chain_rp_op_stamp.assign(task.operators.size(), 0);
                chain_cur_rp_stamp = 0;
                chain_subgoal_stamp.assign(static_cast<std::size_t>(task.num_facts), 0);
                chain_cur_subgoal_stamp = 0;
                mono_fallback_achieved = 0;
                mono_fallback_since_progress = 0.0;
                mono_failed_goals_since_progress = 0;
                mono_failed_goal_stamp_.assign(static_cast<std::size_t>(task.num_facts), 0);
                mono_cur_failed_stamp_ = 1;
                if (use_v27_agenda) {
                    build_monotonic_checkpoint_csr(task, is_monotonic, n_base, &guard,
                                                   current_deadline(), cp_offset_, cp_facts_);
                }
            }
        }
        double fallback_time_used = 0.0;
        int sat_goals_prev = 0;
        int iters_since_goal_sat = 0;
        std::vector<std::uint8_t> goal_deferred(goals.size(), 0);
        if (use_v29_agenda && monotonic_fallback_enabled) {
            fact_deferred_.assign(static_cast<std::size_t>(task.num_facts), 0);
        }
        int pass_num = use_v30_agenda_ ? 0 : 2;
        int pass_start_mono_achieved = 0;
        bool any_goal_achieved_this_pass = false;
        bool allow_early_defer_pass = use_v28_agenda;
        bool any_goal_early_deferred_this_pass = false;
        auto defer_goal_idx = [&](std::size_t idx) noexcept {
            if (idx >= goals.size()) return;
            goal_deferred[idx] = 1;
            if (use_v29_agenda && !fact_deferred_.empty()) {
                const int gf = goals[idx];
                if (gf >= 0 && gf < task.num_facts) {
                    fact_deferred_[static_cast<std::size_t>(gf)] = 1;
                }
            }
        };
        auto can_early_defer_goal = [&](std::size_t idx) noexcept -> bool {
            if (!allow_early_defer_pass) return false;
            int total_unsat = 0;
            bool has_other_nondef = false;
            for (std::size_t gi = 0; gi < goals.size(); ++gi) {
                if (!state.test(goals[gi])) {
                    ++total_unsat;
                    if (gi != idx && !goal_deferred[gi]) {
                        has_other_nondef = true;
                    }
                }
            }
            if (use_v29_agenda && (use_v30_agenda_ || pass_num >= 2) && total_unsat <= 3) {
                return false;
            }
            return has_other_nondef;
        };
        if (monotonic_fallback_enabled) {
            for (int g : goals) {
                if (state.test(g)) ++sat_goals_prev;
            }
        }

        const int max_steps_per_goal =
            std::clamp(static_cast<int>(goals.size()) * 4, 512, 4096);
        constexpr int kMaxStagnantProps = 10;
        constexpr int kMaxBanRetries = 3;
        std::unordered_set<std::uint64_t> failed_waves;
        while (true) {
            std::size_t cur_idx = goals.size();
            if (monotonic_fallback_enabled) {
                bool any_unsat = false;
                for (std::size_t gi = 0; gi < goals.size(); ++gi) {
                    if (!state.test(goals[gi])) {
                        any_unsat = true;
                        if (!goal_deferred[gi]) {
                            cur_idx = gi;
                            break;
                        }
                    }
                }
                if (!any_unsat) break;
                if (cur_idx == goals.size()) {
                    if (use_v30_agenda_) {
                        if (pass_num == 0) {
                            if (!any_goal_achieved_this_pass) {
                                if (!compute_v30_tier_a_direct_escalate(
                                        allow_early_defer_pass,
                                        any_goal_early_deferred_this_pass,
                                        pass_start_mono_achieved,
                                        mono_fallback_achieved,
                                        fallback_time_used)) {
                                    allow_early_defer_pass = false;
                                    any_goal_early_deferred_this_pass = false;
                                } else {
                                    if (expired() ||
                                        remaining_mono_fallback_budget(fallback_time_used) <=
                                            0.005) {
                                        return false;
                                    }
                                    // Deterministic Tier A -> Tier B deep escalation pass.
                                    pass_num = 1;
                                    allow_early_defer_pass = false;
                                    any_goal_early_deferred_this_pass = false;
                                }
                            } else {
                                allow_early_defer_pass = use_v28_agenda;
                                any_goal_early_deferred_this_pass = false;
                            }
                        } else {
                            // Tier B (pass_num == 1): keep sweeping while goals or permanent
                            // monotonic subgoals drop; terminate cleanly on a zero-progress sweep.
                            const bool tier_b_progress =
                                any_goal_achieved_this_pass ||
                                (mono_fallback_achieved > pass_start_mono_achieved);
                            if (!tier_b_progress || expired() ||
                                remaining_mono_fallback_budget(fallback_time_used) <= 0.005) {
                                return false;
                            }
                            allow_early_defer_pass = false;
                            any_goal_early_deferred_this_pass = false;
                        }
                    } else if (use_v29_agenda) {
                        if (!any_goal_achieved_this_pass) {
                            if (pass_num < 2) {
                                ++pass_num;
                                allow_early_defer_pass = use_v28_agenda;
                                any_goal_early_deferred_this_pass = false;
                            } else if (allow_early_defer_pass &&
                                       any_goal_early_deferred_this_pass) {
                                allow_early_defer_pass = false;
                                any_goal_early_deferred_this_pass = false;
                            } else {
                                return false;
                            }
                        } else {
                            allow_early_defer_pass = use_v28_agenda;
                            any_goal_early_deferred_this_pass = false;
                        }
                    } else {
                        if (!any_goal_achieved_this_pass) {
                            if (any_goal_early_deferred_this_pass) {
                                allow_early_defer_pass = false;
                                any_goal_early_deferred_this_pass = false;
                            } else {
                                return false;
                            }
                        } else {
                            allow_early_defer_pass = use_v28_agenda;
                            any_goal_early_deferred_this_pass = false;
                        }
                    }
                    std::fill(goal_deferred.begin(), goal_deferred.end(), 0);
                    if (use_v29_agenda && !fact_deferred_.empty()) {
                        std::fill(fact_deferred_.begin(), fact_deferred_.end(), 0);
                    }
                    any_goal_achieved_this_pass = false;
                    pass_start_mono_achieved = mono_fallback_achieved;
                    for (std::size_t gi = 0; gi < goals.size(); ++gi) {
                        if (!state.test(goals[gi])) {
                            cur_idx = gi;
                            break;
                        }
                    }
                    if (cur_idx == goals.size()) break;
                }
            } else {
                auto next = std::find_if(goals.begin(), goals.end(),
                                         [&](int g) { return !state.test(g); });
                if (next == goals.end()) break;
                cur_idx = static_cast<std::size_t>(next - goals.begin());
            }
            int goal = goals[cur_idx];

            // v28 Multi-Goal Same-Deadline EDF Wave Bundling: when EDF clock detection found
            // k (2 <= k <= 6) unsatisfied goals sharing the exact same earliest finite deadline
            // rank, try a bounded joint wave micro-GBFS before falling back to 1-by-1.
            if (use_v28_agenda && has_edf_distinction &&
                goal >= 0 && static_cast<std::size_t>(goal) < goal_fact_deadline_.size()) {
                const int g_dl_rank = goal_fact_deadline_[static_cast<std::size_t>(goal)];
                const int g_cid = goal_fact_clock_[static_cast<std::size_t>(goal)];
                if (g_cid >= 0 && g_dl_rank < std::numeric_limits<int>::max() - 1) {
                    const std::uint64_t wkey =
                        (static_cast<std::uint64_t>(static_cast<std::uint32_t>(g_cid)) << 32) |
                        static_cast<std::uint64_t>(static_cast<std::uint32_t>(g_dl_rank));
                    if (failed_waves.find(wkey) == failed_waves.end()) {
                        std::vector<int> wave_goals;
                        wave_goals.reserve(6);
                        for (std::size_t gi = cur_idx;
                             gi < goals.size() && wave_goals.size() < 6ULL; ++gi) {
                            const int wg = goals[gi];
                            if (state.test(wg)) continue;
                            if (wg >= 0 &&
                                static_cast<std::size_t>(wg) < goal_fact_clock_.size() &&
                                goal_fact_clock_[static_cast<std::size_t>(wg)] == g_cid &&
                                goal_fact_deadline_[static_cast<std::size_t>(wg)] == g_dl_rank) {
                                wave_goals.push_back(wg);
                            }
                        }
                        if (wave_goals.size() >= 2ULL) {
                            if (!expired() && run_wave_gbfs(wave_goals, goals, g_cid, g_dl_rank)) {
                                if (monotonic_fallback_enabled) {
                                    sat_goals_prev = cur_sat_goals;
                                    iters_since_goal_sat = 0;
                                    reset_mono_progress_stall();
                                    any_goal_achieved_this_pass = true;
                                }
                                continue;
                            }
                            failed_waves.insert(wkey);
                        }
                    }
                }
            }

            if (ordered_mode) {
                current_goal = goal;
                ++cur_protected_stamp;
                for (std::size_t k = 0; k < cur_idx; ++k) {
                    const int pg = goals[k];
                    if (state.test(pg)) {
                        protected_stamp[static_cast<std::size_t>(pg)] = cur_protected_stamp;
                    }
                }
                clear_last_action();
                clear_keep_facts();
                ++cur_ban_stamp;
                // Record entry (state, goal) so returning to the identical state for the
                // identical target goal across outer iterations immediately aborts loops.
                if (!visited.insert(mix_state_goal_hash(StateHash{}(state), current_goal)).second) {
                    if (monotonic_fallback_enabled && !expired()) {
                        bool early_def = false;
                        if (try_monotonic_fallback_goal(goal, fallback_time_used, goals,
                                                        can_early_defer_goal(cur_idx),
                                                        &early_def, pass_num)) {
                            any_goal_achieved_this_pass = true;
                            continue;
                        }
                        record_mono_failed_top_goal(goal);
                        if (early_def) any_goal_early_deferred_this_pass = true;
                        if (!expired() &&
                            remaining_mono_fallback_budget(fallback_time_used) > 0.005) {
                            defer_goal_idx(cur_idx);
                            continue;
                        }
                    }
                    return false;
                }
                const std::size_t goal_plan_start = plan.size();
                int best_goal_dist = infinity;
                int stagnant_props = 0;
                int ban_retries = 0;
                bool evacuated_this_goal = false;
                relax_cut_forbid_ = false;
                while (!state.test(goal)) {
                    bool failed_goal = false;
                    if (static_cast<int>(plan.size() - goal_plan_start) >= max_steps_per_goal) {
                        failed_goal = true;
                    } else if (expired()) {
                        return false;
                    } else if (!propagate(goal, false)) {
                        failed_goal = true;
                    } else if (fact_distance(goal) < best_goal_dist) {
                        best_goal_dist = fact_distance(goal);
                        stagnant_props = 0;
                    } else if (++stagnant_props >= kMaxStagnantProps) {
                        failed_goal = true;
                    }
                    if (!failed_goal) {
                        const AdvanceStatus st = advance(goal);
                        if (st == AdvanceStatus::Progress) {
                            ban_retries = 0;
                            ++cur_ban_stamp;
                            if (monotonic_fallback_enabled && state.test(goal)) {
                                reset_mono_progress_stall();
                                any_goal_achieved_this_pass = true;
                            }
                        } else if (st == AdvanceStatus::Cycle && last_cycle_op >= 0 &&
                                   ban_retries < kMaxBanRetries) {
                            banned_op_stamp[static_cast<std::size_t>(last_cycle_op)] =
                                cur_ban_stamp;
                            ++ban_retries;
                        } else {
                            failed_goal = true;
                        }
                    }
                    if (failed_goal) {
                        if (has_consumptive_clear_graph_ && !evacuated_this_goal && !expired() &&
                            evacuate_agents_to_transit()) {
                            evacuated_this_goal = true;
                            best_goal_dist = infinity;
                            stagnant_props = 0;
                            ban_retries = 0;
                            continue;
                        }
                        if (has_consumptive_clear_graph_ && !relax_cut_forbid_ && !expired()) {
                            relax_cut_forbid_ = true;
                            best_goal_dist = infinity;
                            stagnant_props = 0;
                            ban_retries = 0;
                            ++cur_ban_stamp;
                            continue;
                        }
                        if (monotonic_fallback_enabled && !expired()) {
                            bool early_def = false;
                            if (try_monotonic_fallback_goal(goal, fallback_time_used, goals,
                                                            can_early_defer_goal(cur_idx),
                                                            &early_def, pass_num)) {
                                any_goal_achieved_this_pass = true;
                                break;
                            }
                            record_mono_failed_top_goal(goal);
                            if (early_def) any_goal_early_deferred_this_pass = true;
                            if (!expired() &&
                                remaining_mono_fallback_budget(fallback_time_used) > 0.005) {
                                defer_goal_idx(cur_idx);
                                break;
                            }
                        }
                        return false;
                    }
                }
            } else {
                if (expired()) return false;
                bool any_deferred = false;
                if (monotonic_fallback_enabled && !use_v29_agenda) {
                    for (std::uint8_t d : goal_deferred) {
                        if (d) { any_deferred = true; break; }
                    }
                }
                const bool use_nearest =
                    use_v30_agenda_ ? (nearest && compute_v30_pass_budget(pass_num).preserve_nearest)
                                    : (use_v29_agenda ? nearest : (nearest && !any_deferred));
                const bool ok_step = propagate(goal, use_nearest) &&
                                     advance(goal) == AdvanceStatus::Progress;
                if (monotonic_fallback_enabled) {
                    int sat_now = 0;
                    for (int g : goals) {
                        if (state.test(g)) ++sat_now;
                    }
                    if (sat_now > sat_goals_prev) {
                        sat_goals_prev = sat_now;
                        iters_since_goal_sat = 0;
                        reset_mono_progress_stall();
                        any_goal_achieved_this_pass = true;
                    } else {
                        ++iters_since_goal_sat;
                    }
                    if (!ok_step || (!state.test(goal) && iters_since_goal_sat >= 8)) {
                        if (expired()) return false;
                        std::size_t act_idx = cur_idx;
                        if (use_v29_agenda && goals[act_idx] != goal) {
                            for (std::size_t gi = 0; gi < goals.size(); ++gi) {
                                if (goals[gi] == goal) {
                                    act_idx = gi;
                                    break;
                                }
                            }
                        }
                        bool early_def = false;
                        if (try_monotonic_fallback_goal(goal, fallback_time_used, goals,
                                                        can_early_defer_goal(act_idx),
                                                        &early_def, pass_num)) {
                            any_goal_achieved_this_pass = true;
                        } else {
                            record_mono_failed_top_goal(goal);
                            if (!expired() &&
                                remaining_mono_fallback_budget(fallback_time_used) > 0.005) {
                                if (early_def) any_goal_early_deferred_this_pass = true;
                                if (use_v29_agenda) {
                                    defer_goal_idx(act_idx);
                                } else {
                                    for (std::size_t gi = 0; gi < goals.size(); ++gi) {
                                        if (goals[gi] == goal) {
                                            goal_deferred[gi] = 1;
                                            break;
                                        }
                                    }
                                }
                            } else {
                                return false;
                            }
                        }
                        sat_goals_prev = 0;
                        for (int g : goals) {
                            if (state.test(g)) ++sat_goals_prev;
                        }
                        iters_since_goal_sat = 0;
                    }
                } else if (!ok_step) {
                    return false;
                }
            }
        }
        if (!task.is_goal(state)) return false;
        for (int a : plan) {
            result.plan.emplace_back(task.op_name(a));
            result.plan_cost += task.operators[a].cost;
        }
        result.status = SearchStatus::Solved;
        result.phase = "agenda";
        result.expanded = result.generated = plan.size();
        return true;
    }
};
} // namespace

bool try_agenda(const Task& task, ResourceGuard& guard, SearchResult& result,
                bool use_v23_goal_order, bool use_v24_agenda, bool use_v26_budget,
                bool use_v27_agenda, bool use_v28_agenda, bool use_v29_agenda,
                bool use_v30_agenda) {
    const bool eff_v28_agenda = use_v28_agenda && use_v27_agenda;
    const bool eff_v30_agenda = use_v30_agenda && use_v29_agenda && eff_v28_agenda;
    if (task.goal_pos.size() < 4 || task.has_axioms() || task.goal_extra_cond >= 0 ||
        !task.goal_neg.empty()) {
        return false;
    }
    if (use_v29_agenda && try_guarded_sliding_graph_peeling(task, guard, result)) {
        return true;
    }
    if (task.operators.size() < 1000 && task.goal_pos.size() < 12) {
        return false;
    }
    double now = guard.elapsed_sec();
    double left = guard.time_limit_sec() < 0 ? 60 : guard.time_limit_sec() - now;
    if (left < 0.1) return false;
    std::size_t bytes = 96ULL * task.num_facts +
                        (eff_v28_agenda ? 64ULL : 16ULL) * task.operators.size() + (4ULL << 20);
    for (const auto& op : task.operators) {
        guard.check_periodic();
        if (op.extra_cond >= 0 || !op.cond_effects.empty() || op.pos_pre.size() > 64) return false;
        bytes += 8 * op.add_effects.size();
        bytes += 4 * std::max<std::size_t>(1, op.pos_pre.size());
    }
    const std::size_t max_agenda_bytes =
        compute_max_agenda_bytes(guard.memory_limit_mb(), use_v27_agenda);
    if (bytes > max_agenda_bytes ||
        (guard.memory_limit_mb() &&
         guard.current_vsize_bytes() + bytes > guard.memory_limit_mb() * 900ULL * 1024))
        return false;
    if (eff_v28_agenda && guard.memory_limit_mb() > 0 &&
        guard.current_rss_bytes() + bytes >
            compute_rss_limit_bytes(guard.memory_limit_mb(), true)) {
        return false;
    }
    const double base_dl =
        now + std::min(10.0, use_v26_budget ? (left * 0.30) : (left / 5.0));
    const double hard_dl =
        now + compute_hard_dl_span(left, use_v24_agenda, use_v26_budget, use_v27_agenda,
                                   eff_v28_agenda);
    const double progress_hard_dl =
        now + compute_hard_dl_span(left, use_v24_agenda, use_v26_budget, use_v27_agenda,
                                   eff_v28_agenda, use_v29_agenda);
    return Agenda(task, guard, now, base_dl, hard_dl, left, use_v23_goal_order, use_v24_agenda,
                  use_v26_budget, use_v27_agenda, eff_v28_agenda, progress_hard_dl, use_v29_agenda,
                  eff_v30_agenda)
        .run(result);
}

namespace v27_agenda_detail {

struct AgendaBudgetSnapshot {
    double depth0_goal_sec = 0.0;
    double stall_cap = 0.0;
    double dyn_cap = 0.0;
    double total_cap = 0.0;
    double hard_dl_span = 0.0;
    double v26_stall_grace = 0.0;
    std::size_t max_agenda_bytes = 0;
    std::size_t mono_op_cap = 0;
};

AgendaBudgetSnapshot inspect_budget(std::size_t num_ops, double initial_left,
                                    std::size_t memory_limit_mb, int mono_achieved,
                                    bool monotonic_enabled, bool use_v24_agenda,
                                    bool use_v26_budget, bool use_v27_agenda) noexcept {
    AgendaBudgetSnapshot s;
    s.depth0_goal_sec =
        compute_mono_depth0_goal_sec(num_ops, mono_achieved, use_v26_budget, use_v27_agenda);
    s.stall_cap =
        compute_mono_stall_cap(num_ops, mono_achieved, use_v26_budget, use_v27_agenda);
    s.dyn_cap = compute_mono_dyn_cap(initial_left, use_v27_agenda);
    s.total_cap = compute_mono_total_cap(initial_left, mono_achieved, use_v27_agenda);
    s.hard_dl_span =
        compute_hard_dl_span(initial_left, use_v24_agenda, use_v26_budget, use_v27_agenda);
    s.v26_stall_grace =
        (use_v27_agenda && monotonic_enabled)
            ? (mono_achieved > 0 ? s.stall_cap : 3.2)
            : 2.0;
    s.max_agenda_bytes = compute_max_agenda_bytes(memory_limit_mb, use_v27_agenda);
    s.mono_op_cap = compute_mono_op_cap(use_v27_agenda);
    return s;
}

std::vector<std::pair<int, int>> detect_monotonic_checkpoints(const Task& task) {
    std::vector<std::pair<int, int>> pairs;
    if (!task.goal_neg.empty() || task.has_axioms() || task.goal_extra_cond >= 0 ||
        task.operators.size() > compute_mono_op_cap(true) || task.num_facts <= 0 ||
        task.num_facts > 30000) {
        return pairs;
    }
    std::vector<char> is_goal(static_cast<std::size_t>(task.num_facts), 0);
    for (int g : task.goal_pos) {
        if (g >= 0 && g < task.num_facts) is_goal[static_cast<std::size_t>(g)] = 1;
    }
    const int n_base = std::min(std::max(0, task.num_base_facts), task.num_facts);
    std::vector<std::uint8_t> is_mono(static_cast<std::size_t>(task.num_facts), 0);
    std::vector<std::uint8_t> has_add(static_cast<std::size_t>(n_base), 0);
    std::vector<std::uint8_t> has_del(static_cast<std::size_t>(n_base), 0);
    bool all_goals_mono = true;
    for (const auto& op : task.operators) {
        for (int af : op.add_effects) {
            if (af >= 0 && af < n_base) has_add[static_cast<std::size_t>(af)] = 1;
        }
        for (int d : op.del_effects) {
            if (d >= 0 && d < task.num_facts && !vec_contains_fact(op.add_effects, d)) {
                if (d < n_base) has_del[static_cast<std::size_t>(d)] = 1;
                if (is_goal[static_cast<std::size_t>(d)]) all_goals_mono = false;
            }
        }
        for (const auto& ce : op.cond_effects) {
            for (int af : ce.adds) {
                if (af >= 0 && af < n_base) has_add[static_cast<std::size_t>(af)] = 1;
            }
            for (int d : ce.dels) {
                if (d >= 0 && d < task.num_facts && !vec_contains_fact(ce.adds, d) &&
                    !vec_contains_fact(op.add_effects, d)) {
                    if (d < n_base) has_del[static_cast<std::size_t>(d)] = 1;
                    if (is_goal[static_cast<std::size_t>(d)]) all_goals_mono = false;
                }
            }
        }
    }
    if (!all_goals_mono) return pairs;
    for (int f = 0; f < n_base; ++f) {
        const std::size_t uf = static_cast<std::size_t>(f);
        if (has_add[uf] && !has_del[uf]) is_mono[uf] = 1;
    }
    std::vector<int> off;
    std::vector<int> facts;
    build_monotonic_checkpoint_csr(task, is_mono, n_base, nullptr,
                                   std::numeric_limits<double>::infinity(), off, facts);
    if (off.empty()) return pairs;
    for (int f = 0; f < task.num_facts; ++f) {
        const std::size_t uf = static_cast<std::size_t>(f);
        for (int idx = off[uf]; idx < off[uf + 1ULL]; ++idx) {
            pairs.emplace_back(f, facts[static_cast<std::size_t>(idx)]);
        }
    }
    return pairs;
}

} // namespace v27_agenda_detail

namespace v28_agenda_detail {

struct V28BudgetSnapshot {
    double depth0_goal_sec = 0.0;
    double stall_cap = 0.0;
    double dyn_cap = 0.0;
    double total_cap = 0.0;
    double hard_dl_span = 0.0;
    std::size_t max_agenda_bytes = 0;
    std::size_t rss_limit_bytes = 0;
    std::size_t mono_op_cap = 0;
};

V28BudgetSnapshot inspect_budget(std::size_t num_ops, double initial_left,
                                 std::size_t memory_limit_mb, int mono_achieved,
                                 bool use_v24_agenda, bool use_v26_budget,
                                 bool use_v27_agenda, bool use_v28_agenda) noexcept {
    V28BudgetSnapshot s;
    const bool eff_v28 = use_v28_agenda && use_v27_agenda;
    s.depth0_goal_sec =
        compute_mono_depth0_goal_sec(num_ops, mono_achieved, use_v26_budget, use_v27_agenda);
    s.stall_cap =
        compute_mono_stall_cap(num_ops, mono_achieved, use_v26_budget, use_v27_agenda, eff_v28);
    s.dyn_cap = compute_mono_dyn_cap(initial_left, use_v27_agenda, eff_v28);
    s.total_cap = compute_mono_total_cap(initial_left, mono_achieved, use_v27_agenda, eff_v28);
    s.hard_dl_span = compute_hard_dl_span(initial_left, use_v24_agenda, use_v26_budget,
                                          use_v27_agenda, eff_v28);
    s.max_agenda_bytes = compute_max_agenda_bytes(memory_limit_mb, use_v27_agenda);
    s.rss_limit_bytes = compute_rss_limit_bytes(memory_limit_mb, eff_v28);
    s.mono_op_cap = compute_mono_op_cap(use_v27_agenda);
    return s;
}

struct EvalFFComparison {
    bool dense_ok = false;
    bool stamped_ok = false;
    int dense_h_ff = -1;
    int stamped_h_ff = -1;
    int dense_h_add = -1;
    int stamped_h_add = -1;
    std::vector<int> dense_pref;
    std::vector<int> stamped_pref;
    std::vector<int> dense_rp_ops;
    std::vector<int> stamped_rp_ops;
};

EvalFFComparison compare_stamped_vs_dense_eval_ff(const Task& task,
                                                  const std::vector<std::pair<State, int>>& queries,
                                                  bool with_conflict_tables,
                                                  int max_conflict_passes) {
    EvalFFComparison out;
    ResourceGuard guard(10.0, 0);
    Agenda ag_dense(task, guard, 0.0, 10.0, 10.0, 10.0, true, true, true, true, false);
    Agenda ag_stamped(task, guard, 0.0, 10.0, 10.0, 10.0, true, true, true, true, true);
    ag_dense.init_csr_for_test(with_conflict_tables);
    ag_stamped.init_csr_for_test(with_conflict_tables);
    for (const auto& [st, g] : queries) {
        out.dense_ok = ag_dense.eval_ff_for_test(st, g, max_conflict_passes, out.dense_h_ff,
                                                 out.dense_h_add, out.dense_pref,
                                                 out.dense_rp_ops);
        out.stamped_ok = ag_stamped.eval_ff_for_test(st, g, max_conflict_passes, out.stamped_h_ff,
                                                     out.stamped_h_add, out.stamped_pref,
                                                     out.stamped_rp_ops);
        if (out.dense_ok != out.stamped_ok || out.dense_h_ff != out.stamped_h_ff ||
            out.dense_h_add != out.stamped_h_add || out.dense_pref != out.stamped_pref ||
            out.dense_rp_ops != out.stamped_rp_ops) {
            return out;
        }
    }
    return out;
}

} // namespace v28_agenda_detail

namespace v29_agenda_detail {

struct V29PassSnapshot {
    int max_exp_d0 = 0;
    int max_exp_d1 = 0;
    int max_exp_d2 = 0;
    int max_subgoals = 0;
    int early_defer_stagnant = 0;
    double max_goal_sec = 0.0;
};

V29PassSnapshot inspect_pass_budget(int pass_num) noexcept {
    const V29PassBudget pb = compute_v29_pass_budget(pass_num);
    return V29PassSnapshot{pb.max_exp_d0, pb.max_exp_d1, pb.max_exp_d2, pb.max_subgoals,
                           pb.early_defer_stagnant, pb.max_goal_sec};
}

struct V29BudgetSnapshot {
    double stall_cap = 0.0;
    double dyn_cap = 0.0;
    double total_cap = 0.0;
    double hard_dl_span = 0.0;
};

V29BudgetSnapshot inspect_budget(std::size_t num_ops, double initial_left,
                                 int mono_achieved, int best_sat_goals, int total_goals,
                                 bool use_v29_agenda) noexcept {
    const bool prog_unlocked =
        use_v29_agenda && total_goals > 0 && best_sat_goals * 4 >= total_goals &&
        mono_achieved > 0;
    V29BudgetSnapshot s;
    s.stall_cap =
        compute_mono_stall_cap(num_ops, mono_achieved, true, true, true, prog_unlocked);
    s.dyn_cap = compute_mono_dyn_cap(initial_left, true, true, prog_unlocked);
    s.total_cap =
        compute_mono_total_cap(initial_left, mono_achieved, true, true, prog_unlocked);
    s.hard_dl_span =
        compute_hard_dl_span(initial_left, true, true, true, true, prog_unlocked);
    return s;
}

} // namespace v29_agenda_detail

namespace v30_agenda_detail {

struct V30PassSnapshot {
    int max_exp_d0 = 0;
    int max_exp_d1 = 0;
    int max_exp_d2 = 0;
    int max_subgoals = 0;
    int c_passes_d0 = 0;
    int c_passes_deep = 0;
    double max_goal_sec = 0.0;
    double eval_cap = 0.0;
    bool preserve_nearest = true;
};

V30PassSnapshot inspect_pass_budget(int pass_num) noexcept {
    const V30PassBudget pb = compute_v30_pass_budget(pass_num);
    return V30PassSnapshot{pb.max_exp_d0, pb.max_exp_d1, pb.max_exp_d2, pb.max_subgoals,
                           pb.c_passes_d0, pb.c_passes_deep, pb.max_goal_sec, pb.eval_cap,
                           pb.preserve_nearest};
}

struct V30BudgetSnapshot {
    bool progress_unlocked = false;
    bool stall_triggered = false;
    double stall_cap = 0.0;
    double dyn_cap = 0.0;
    double total_cap = 0.0;
    double hard_dl_span = 0.0;
    std::size_t consumptive_op_cap = 0;
};

V30BudgetSnapshot inspect_budget(std::size_t num_ops, double initial_left,
                                 int mono_achieved, int init_sat_goals,
                                 int best_sat_goals, int total_goals,
                                 double now_sec, double last_sat_improve_sec,
                                 double since_progress_sec, int failed_goals_since_progress,
                                 bool use_v30_agenda) noexcept {
    const bool prog_unlocked = compute_v30_progress_unlocked(
        true, true, true, use_v30_agenda, true, num_ops, true,
        init_sat_goals, best_sat_goals, total_goals, mono_achieved,
        now_sec, last_sat_improve_sec, since_progress_sec);
    const double stall_cap =
        compute_mono_stall_cap(num_ops, mono_achieved, true, true, true, prog_unlocked);
    const bool stalled = compute_v30_mono_stall_triggered(
        since_progress_sec, stall_cap, mono_achieved, failed_goals_since_progress,
        use_v30_agenda);
    V30BudgetSnapshot s;
    s.progress_unlocked = prog_unlocked;
    s.stall_triggered = stalled;
    s.stall_cap = stall_cap;
    s.dyn_cap = compute_mono_dyn_cap(initial_left, true, true, prog_unlocked);
    s.total_cap =
        compute_mono_total_cap(initial_left, mono_achieved, true, true, prog_unlocked);
    s.hard_dl_span =
        compute_hard_dl_span(initial_left, true, true, true, true, prog_unlocked);
    s.consumptive_op_cap = compute_consumptive_op_cap(use_v30_agenda);
    return s;
}

bool inspect_tier_a_direct_escalate(bool allow_early_defer_pass,
                                    bool any_goal_early_deferred_this_pass,
                                    int pass_start_mono_achieved,
                                    int mono_achieved,
                                    double fallback_time_used) noexcept {
    return compute_v30_tier_a_direct_escalate(allow_early_defer_pass,
                                              any_goal_early_deferred_this_pass,
                                              pass_start_mono_achieved,
                                              mono_achieved,
                                              fallback_time_used);
}

} // namespace v30_agenda_detail

} // namespace autoplan
