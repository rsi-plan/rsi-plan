#include "red_black.hpp"

#include "orbit_symmetry.hpp"
#include "por_oneshot.hpp"
#include "state_arena.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstring>
#include <iostream>
#include <limits>
#include <utility>
#include <vector>

namespace autoplan {

namespace {

constexpr int kMaxVarsV22 = 4096;
constexpr int kMaxVarsV23 = 16384;
constexpr int kMaxBlackVars = 256;
constexpr int kMaxBlackVarsV29 = 512;
constexpr int kMaxBlackDomain = 4096;
constexpr std::size_t kMaxOps = 350000;
constexpr std::size_t kMaxOpsV25 = 550000;
constexpr std::size_t kMaxOpsV28 = 950000;
constexpr std::size_t kMaxBaseFacts = 200000;
constexpr std::size_t kMaxRpgOps = 700000;
constexpr std::size_t kMaxRpgOpsV25 = 900000;
constexpr std::size_t kMaxRpgOpsV28 = 1600000;
constexpr std::size_t kMaxDtgEdges = 1500000;
constexpr std::size_t kMaxDtgEdgesV25 = 2500000;
constexpr std::size_t kMaxDtgEdgesV28 = 4500000;

constexpr std::size_t kNov1Bits = 1ULL << 23; // 1 MiB (2^23 bits)
constexpr std::size_t kNov1Words = kNov1Bits / 64ULL;
constexpr std::uint64_t kNov1Mask = kNov1Bits - 1ULL;

inline std::uint64_t splitmix64(std::uint64_t x) noexcept {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

inline std::uint64_t hash64_2(std::uint64_t a, std::uint64_t b) noexcept {
    return splitmix64(splitmix64(a) ^ (b + 0x9e3779b97f4a7c15ULL));
}

inline bool test_and_set_bit(std::vector<std::uint64_t>& bits, std::uint64_t idx) noexcept {
    const std::size_t word = static_cast<std::size_t>(idx >> 6);
    const std::uint64_t mask = 1ULL << (idx & 63ULL);
    const bool was_set = (bits[word] & mask) != 0ULL;
    bits[word] |= mask;
    return !was_set;
}

std::vector<std::string> reconstruct_rb_plan(const Task& task,
                                             const PagedVector<SearchNodeMeta>& metas,
                                             std::uint32_t goal_id,
                                             double& total_cost) {
    std::vector<std::string> plan;
    total_cost = 0.0;
    std::int32_t cur = static_cast<std::int32_t>(goal_id);
    while (cur >= 0) {
        const SearchNodeMeta& m = metas[static_cast<std::size_t>(cur)];
        if (m.op_id >= 0) {
            total_cost += task.operators[static_cast<std::size_t>(m.op_id)].cost;
            plan.emplace_back(task.op_name(m.op_id));
        }
        cur = m.parent_id;
    }
    std::reverse(plan.begin(), plan.end());
    return plan;
}

class RbLmArena {
public:
    static constexpr std::size_t kChunkBits = 16;
    static constexpr std::size_t kChunkWords = 1ULL << kChunkBits;
    static constexpr std::size_t kChunkMask = kChunkWords - 1ULL;

    void init(std::size_t lm_words) {
        lm_words_ = lm_words;
        chunks_.clear();
        cur_used_ = kChunkWords;
        total_words_ = 0;
    }

    std::uint32_t allocate() {
        if (chunks_.empty() || cur_used_ + lm_words_ > chunks_.back().size()) {
            const std::size_t cap = std::max(kChunkWords, lm_words_);
            chunks_.emplace_back(cap, 0ULL);
            cur_used_ = 0;
        }
        const std::size_t chunk_idx = chunks_.size() - 1;
        const std::size_t offset_in_chunk = cur_used_;
        cur_used_ += lm_words_;
        total_words_ += lm_words_;
        return static_cast<std::uint32_t>((chunk_idx << kChunkBits) | offset_in_chunk);
    }

    std::uint64_t* ptr(std::uint32_t offset) noexcept {
        return chunks_[static_cast<std::size_t>(offset >> kChunkBits)].data() +
               (static_cast<std::size_t>(offset) & kChunkMask);
    }

    const std::uint64_t* ptr(std::uint32_t offset) const noexcept {
        return chunks_[static_cast<std::size_t>(offset >> kChunkBits)].data() +
               (static_cast<std::size_t>(offset) & kChunkMask);
    }

    std::size_t bytes_used() const noexcept {
        return total_words_ * sizeof(std::uint64_t);
    }

private:
    std::size_t lm_words_ = 0;
    std::size_t cur_used_ = 0;
    std::size_t total_words_ = 0;
    std::vector<std::vector<std::uint64_t>> chunks_;
};

constexpr std::uint32_t kRbIsEdgeBit = (1U << 31);
constexpr std::uint32_t kRbRefMask = kRbIsEdgeBit - 1U;

struct RbOpenEntry {
    float h = 0.0f;
    float tie_h = 0.0f;
    std::uint32_t seq = 0;
    std::uint32_t packed_ref = 0; // bit 31: 1 = lazy edge_id, 0 = eager node_id

    bool is_edge() const noexcept { return (packed_ref & kRbIsEdgeBit) != 0U; }
    std::uint32_t ref_id() const noexcept { return packed_ref & kRbRefMask; }

    bool operator>(const RbOpenEntry& o) const noexcept {
        if (h != o.h) return h > o.h;
        if (tie_h != o.tie_h) return tie_h > o.tie_h;
        return seq > o.seq;
    }
};
static_assert(sizeof(RbOpenEntry) == 16);

// Tarjan SCC on an induced subgraph of `adj` restricted to vertices with `in_set[v] != 0`.
// Returns number of SCCs; fills `scc_id` and `sccs` (in reverse topological order: sinks first).
int compute_sccs(const std::vector<std::vector<int>>& adj,
                 const std::vector<std::uint8_t>& in_set,
                 std::vector<int>& scc_id,
                 std::vector<std::vector<int>>& sccs) {
    const int n = static_cast<int>(adj.size());
    scc_id.assign(static_cast<std::size_t>(n), -1);
    sccs.clear();
    std::vector<int> disc(static_cast<std::size_t>(n), -1);
    std::vector<int> low(static_cast<std::size_t>(n), 0);
    std::vector<std::uint8_t> on_st(static_cast<std::size_t>(n), 0);
    std::vector<int> st;
    st.reserve(static_cast<std::size_t>(n));
    int timer = 0;

    // Iterative Tarjan to guarantee zero stack overflow even on 4096-var chains
    struct Frame {
        int u = 0;
        std::size_t next_idx = 0;
    };
    std::vector<Frame> call_st;
    call_st.reserve(static_cast<std::size_t>(n));

    for (int start = 0; start < n; ++start) {
        if (!in_set[static_cast<std::size_t>(start)] || disc[static_cast<std::size_t>(start)] >= 0) {
            continue;
        }
        disc[static_cast<std::size_t>(start)] = low[static_cast<std::size_t>(start)] = timer++;
        st.push_back(start);
        on_st[static_cast<std::size_t>(start)] = 1;
        call_st.push_back(Frame{start, 0});

        while (!call_st.empty()) {
            Frame& fr = call_st.back();
            const int u = fr.u;
            const auto& nbrs = adj[static_cast<std::size_t>(u)];
            if (fr.next_idx < nbrs.size()) {
                const int w = nbrs[fr.next_idx++];
                if (!in_set[static_cast<std::size_t>(w)]) continue;
                if (disc[static_cast<std::size_t>(w)] < 0) {
                    disc[static_cast<std::size_t>(w)] = low[static_cast<std::size_t>(w)] = timer++;
                    st.push_back(w);
                    on_st[static_cast<std::size_t>(w)] = 1;
                    call_st.push_back(Frame{w, 0});
                } else if (on_st[static_cast<std::size_t>(w)]) {
                    low[static_cast<std::size_t>(u)] =
                        std::min(low[static_cast<std::size_t>(u)], disc[static_cast<std::size_t>(w)]);
                }
            } else {
                call_st.pop_back();
                if (!call_st.empty()) {
                    const int p = call_st.back().u;
                    low[static_cast<std::size_t>(p)] =
                        std::min(low[static_cast<std::size_t>(p)], low[static_cast<std::size_t>(u)]);
                }
                if (low[static_cast<std::size_t>(u)] == disc[static_cast<std::size_t>(u)]) {
                    const int cid = static_cast<int>(sccs.size());
                    sccs.emplace_back();
                    auto& comp = sccs.back();
                    while (true) {
                        const int x = st.back();
                        st.pop_back();
                        on_st[static_cast<std::size_t>(x)] = 0;
                        scc_id[static_cast<std::size_t>(x)] = cid;
                        comp.push_back(x);
                        if (x == u) break;
                    }
                }
            }
        }
    }
    return static_cast<int>(sccs.size());
}

} // namespace

RedBlackEngine::RedBlackEngine(const Task& task,
                               const FDREncoder& fdr,
                               SuccessorGenerator& sg,
                               TaskSymmetry* symmetry,
                               const LandmarkGraph& lm_graph,
                               ResourceGuard& guard,
                               DeadEndNogoodDB* nogoods,
                               bool enable_v18,
                               const PotentialDeadEndDetector* potentials,
                               const AcyclicOneShotDeadEndDetector* acyclic_deadends,
                               bool enable_v23_rb,
                               bool enable_v24_rb,
                               bool enable_v25_rb,
                               const CommutativeOneShotPOR* por,
                               bool enable_v26_heur,
                               bool enable_v26_budget,
                               bool enable_v28_rb,
                               bool enable_v29_rb,
                               bool enable_v30_rb)
    : task_(task),
      fdr_(fdr),
      sg_(sg),
      symmetry_(symmetry),
      lm_graph_(lm_graph),
      guard_(guard),
      nogoods_(nogoods),
      potentials_(potentials),
      acyclic_deadends_(acyclic_deadends),
      por_(por),
      enable_v18_(enable_v18),
      enable_v23_rb_(enable_v23_rb),
      enable_v24_rb_(enable_v24_rb),
      enable_v25_rb_(enable_v25_rb),
      enable_v26_heur_(enable_v26_heur),
      enable_v26_budget_(enable_v26_budget),
      enable_v28_rb_(enable_v28_rb),
      enable_v29_rb_(enable_v29_rb),
      num_vars_(fdr.num_vars()),
      num_ops_(static_cast<int>(task.operators.size())) {
    const int max_vars_lim =
        enable_v24_rb_ ? 65536 : (enable_v23_rb_ ? kMaxVarsV23 : kMaxVarsV22);
    const bool over_v25_ops = (task_.operators.size() > kMaxOpsV25);
    const bool v29_scale_ok =
        !enable_v29_rb_ || !over_v25_ops ||
        (!task_.has_conditional_effects() && num_vars_ <= 8192);
    const bool allow_v28_scale =
        enable_v28_rb_ && enable_v25_rb_ && num_vars_ <= 16384 &&
        task_.operators.size() <= kMaxOpsV28 && v29_scale_ok;
    const bool allow_v25_scale =
        enable_v25_rb_ && num_vars_ <= 2048 && task_.operators.size() <= 600000ULL;
    const std::size_t max_ops_lim =
        allow_v28_scale ? kMaxOpsV28 : (allow_v25_scale ? kMaxOpsV25 : kMaxOps);
    const std::size_t max_rpg_ops_lim =
        allow_v28_scale ? kMaxRpgOpsV28 : (allow_v25_scale ? kMaxRpgOpsV25 : kMaxRpgOps);
    const std::size_t max_dtg_edges_lim =
        allow_v28_scale ? kMaxDtgEdgesV28 : (allow_v25_scale ? kMaxDtgEdgesV25 : kMaxDtgEdges);
    if (task_.has_axioms() || task_.has_extra_conds() ||
        num_vars_ <= 0 || (!enable_v24_rb_ && num_vars_ > max_vars_lim) ||
        num_ops_ <= 0 || static_cast<std::size_t>(num_ops_) > max_ops_lim ||
        task_.num_base_facts <= 0 || static_cast<std::size_t>(task_.num_base_facts) > kMaxBaseFacts) {
        return;
    }

    std::size_t total_ces = 0;
    for (const auto& op : task_.operators) total_ces += op.cond_effects.size();
    if (static_cast<std::size_t>(num_ops_) + total_ces > max_rpg_ops_lim) {
        return;
    }

    const auto ctor_start = std::chrono::steady_clock::now();
    const double base_ctor_cap =
        (allow_v28_scale && task_.operators.size() > 250000ULL) ? 1.5 : 1.0;
    double ctor_budget = enable_v24_rb_ ? base_ctor_cap : 0.40;
    if (guard_.time_limit_sec() > 0.0) {
        const double rem = std::max(0.0, guard_.time_limit_sec() - guard_.elapsed_sec());
        if (enable_v24_rb_) {
            const double rem_frac = enable_v26_budget_ ? 0.20 : 0.04;
            ctor_budget = std::min(base_ctor_cap, std::max(0.40, rem * rem_frac));
            if (rem < ctor_budget) ctor_budget = rem * 0.5;
        } else {
            ctor_budget = std::min(ctor_budget, rem * 0.08);
        }
    }
    auto ctor_expired = [&]() -> bool {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - ctor_start).count() >=
               ctor_budget;
    };

    const int n_base = task_.num_base_facts;
    var_atom_offset_.resize(static_cast<std::size_t>(num_vars_), 0);
    var_domain_size_.resize(static_cast<std::size_t>(num_vars_), 0);
    std::vector<std::uint8_t> force_red(static_cast<std::size_t>(num_vars_), 0);

    int atom_off = 0;
    for (int v = 0; v < num_vars_; ++v) {
        const int ds = std::max(1, fdr_.var_domain_size(v));
        var_atom_offset_[static_cast<std::size_t>(v)] = atom_off;
        var_domain_size_[static_cast<std::size_t>(v)] = ds;
        if (ds < 2 || ds > kMaxBlackDomain) {
            force_red[static_cast<std::size_t>(v)] = 1;
        }
        atom_off += ds;
    }
    total_atoms_ = atom_off;
    if (total_atoms_ <= 0 || total_atoms_ > 400000) return;

    // Exclude purely monotonic / delete-free and static variables from kMaxVars & CG/SCC
    // when enable_v24_rb_ is enabled (they are forced RED anyway; var_to_black_ still maps them to -1).
    std::vector<int> var_to_cg(static_cast<std::size_t>(num_vars_), -1);
    std::vector<int> cg_to_var;
    if (enable_v24_rb_) {
        std::vector<std::uint8_t> var_has_neg_ref(static_cast<std::size_t>(num_vars_), 0);
        for (int f : task_.goal_neg) {
            if (f >= 0 && f < n_base) {
                var_has_neg_ref[static_cast<std::size_t>(fdr_.fact_to_var(f))] = 1;
            }
        }
        for (int op_id = 0; op_id < num_ops_; ++op_id) {
            if ((op_id & 8191) == 0) {
                guard_.check_periodic();
                if (ctor_expired()) return;
            }
            const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
            for (int f : op.neg_pre) {
                if (f >= 0 && f < n_base) {
                    var_has_neg_ref[static_cast<std::size_t>(fdr_.fact_to_var(f))] = 1;
                }
            }
            for (const auto& ce : op.cond_effects) {
                for (int f : ce.neg_cond) {
                    if (f >= 0 && f < n_base) {
                        var_has_neg_ref[static_cast<std::size_t>(fdr_.fact_to_var(f))] = 1;
                    }
                }
            }
        }
        cg_to_var.reserve(static_cast<std::size_t>(std::min(num_vars_, max_vars_lim)));
        for (int v = 0; v < num_vars_; ++v) {
            const std::size_t uv = static_cast<std::size_t>(v);
            if (force_red[uv]) continue;
            const int ds = var_domain_size_[uv];
            const auto& dtg = fdr_.var_dtg(v);
            int edge_cnt = 0;
            for (int u = 0; u < ds; ++u) {
                edge_cnt += static_cast<int>(dtg[static_cast<std::size_t>(u)].size());
            }
            if (edge_cnt == 0) {
                force_red[uv] = 1;
                continue;
            }
            const int nv = fdr_.var_none_val(v);
            if (nv >= 0 && !var_has_neg_ref[uv]) {
                bool any_non_none_out = false;
                for (int u = 0; u < ds; ++u) {
                    if (u != nv && !dtg[static_cast<std::size_t>(u)].empty()) {
                        any_non_none_out = true;
                        break;
                    }
                }
                if (!any_non_none_out) {
                    force_red[uv] = 1;
                    continue;
                }
            }
            var_to_cg[uv] = static_cast<int>(cg_to_var.size());
            cg_to_var.push_back(v);
        }
        if (cg_to_var.empty() || static_cast<int>(cg_to_var.size()) > max_vars_lim) {
            return;
        }
    } else {
        cg_to_var.resize(static_cast<std::size_t>(num_vars_));
        for (int v = 0; v < num_vars_; ++v) {
            var_to_cg[static_cast<std::size_t>(v)] = v;
            cg_to_var[static_cast<std::size_t>(v)] = v;
        }
    }
    const int num_cg_vars = static_cast<int>(cg_to_var.size());

    // 1. Compile goal atoms; require every goal literal to map cleanly to an FDR atom
    is_goal_atom_.assign(static_cast<std::size_t>(total_atoms_), 0);
    std::vector<std::uint8_t> is_goal_var(static_cast<std::size_t>(num_vars_), 0);
    for (int f : task_.goal_pos) {
        if (f < 0 || f >= n_base) return;
        const int v = fdr_.fact_to_var(f);
        const int val = fdr_.fact_to_val(f);
        const int a = var_atom_offset_[static_cast<std::size_t>(v)] + val;
        if (!is_goal_atom_[static_cast<std::size_t>(a)]) {
            is_goal_atom_[static_cast<std::size_t>(a)] = 1;
            goal_vars_.push_back(v);
            goal_vals_.push_back(val);
            goal_atoms_.push_back(a);
            goal_is_neg_.push_back(0U);
            is_goal_var[static_cast<std::size_t>(v)] = 1;
        }
    }
    for (int f : task_.goal_neg) {
        if (f < 0 || f >= n_base) return;
        const int v = fdr_.fact_to_var(f);
        const int ds = var_domain_size_[static_cast<std::size_t>(v)];
        if (ds == 2) {
            const int val = 1 - fdr_.fact_to_val(f);
            const int a = var_atom_offset_[static_cast<std::size_t>(v)] + val;
            if (!is_goal_atom_[static_cast<std::size_t>(a)]) {
                is_goal_atom_[static_cast<std::size_t>(a)] = 1;
                goal_vars_.push_back(v);
                goal_vals_.push_back(val);
                goal_atoms_.push_back(a);
                goal_is_neg_.push_back(0U);
                is_goal_var[static_cast<std::size_t>(v)] = 1;
            }
        } else {
            if (!enable_v23_rb_ || ds < 2) {
                return; // Multi-valued negative goal disabled or unsatisfiable
            }
            const int forb_val = fdr_.fact_to_val(f);
            const int forb_a = var_atom_offset_[static_cast<std::size_t>(v)] + forb_val;
            bool dup = false;
            for (std::size_t gi = 0; gi < goal_vars_.size(); ++gi) {
                if (goal_is_neg_[gi] != 0U && goal_vars_[gi] == v && goal_vals_[gi] == forb_val) {
                    dup = true;
                    break;
                }
            }
            if (!dup) {
                goal_vars_.push_back(v);
                goal_vals_.push_back(forb_val);
                goal_atoms_.push_back(forb_a);
                goal_is_neg_.push_back(1U);
                is_goal_var[static_cast<std::size_t>(v)] = 1;
                has_mv_neg_goals_ = true;
            }
        }
    }
    if (goal_vars_.empty()) return;

    if (has_mv_neg_goals_) {
        atom_var_.resize(static_cast<std::size_t>(total_atoms_), 0);
        for (int v = 0; v < num_vars_; ++v) {
            const int off = var_atom_offset_[static_cast<std::size_t>(v)];
            const int ds = var_domain_size_[static_cast<std::size_t>(v)];
            for (int d = 0; d < ds; ++d) {
                atom_var_[static_cast<std::size_t>(off + d)] = v;
            }
        }
        var_mv_neg_goals_.resize(static_cast<std::size_t>(num_vars_));
        for (std::size_t gi = 0; gi < goal_vars_.size(); ++gi) {
            if (goal_is_neg_[gi] != 0U) {
                var_mv_neg_goals_[static_cast<std::size_t>(goal_vars_[gi])].push_back(static_cast<int>(gi));
            }
        }
        neg_goal_reached_stamp_.assign(goal_vars_.size(), 0);
        neg_goal_witness_atom_.assign(goal_vars_.size(), -1);
    }

    // 2. First pass over operators: compile exact SAS+ pre/eff, mark force_red, build CG
    struct TempOp {
        bool valid = true;
        std::vector<std::pair<int, int>> pre; // (v, val)
        std::vector<std::pair<int, int>> eff; // (v, new_val)
    };
    std::vector<TempOp> temp_ops(static_cast<std::size_t>(num_ops_));
    std::vector<std::uint8_t> atom_is_pre_or_goal(static_cast<std::size_t>(total_atoms_), 0);
    for (std::size_t gi = 0; gi < goal_vars_.size(); ++gi) {
        if (goal_is_neg_[gi] == 0U) {
            atom_is_pre_or_goal[static_cast<std::size_t>(goal_atoms_[gi])] = 1;
        } else {
            const int v = goal_vars_[gi];
            const int forb = goal_vals_[gi];
            const int off = var_atom_offset_[static_cast<std::size_t>(v)];
            const int ds = var_domain_size_[static_cast<std::size_t>(v)];
            for (int w = 0; w < ds; ++w) {
                if (w != forb) atom_is_pre_or_goal[static_cast<std::size_t>(off + w)] = 1;
            }
        }
    }

    std::vector<int> var_pre_stamp(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> var_pre_val(static_cast<std::size_t>(num_vars_), -1);
    std::vector<int> var_add_stamp(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> var_add_val(static_cast<std::size_t>(num_vars_), -1);
    std::vector<int> var_del_stamp(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> var_del_val(static_cast<std::size_t>(num_vars_), -1);
    std::vector<int> touched_pre_vars;
    std::vector<int> touched_eff_vars;
    int stamp = 0;

    std::vector<std::vector<int>> cg_out(static_cast<std::size_t>(num_cg_vars));
    std::vector<std::uint8_t> var_has_del_val(static_cast<std::size_t>(num_vars_), 0);
    std::vector<std::uint8_t> var_in_multi_op_pre(static_cast<std::size_t>(num_vars_), 0);

    // Scratch arrays for v24 deterministic conditional SAS+ analysis
    struct OpVarCeInfo {
        int ci = -1;
        int src = -1;
        int dst = -1;
    };
    std::vector<int> ce_touch_stamp;
    std::vector<int> ce_add_cnt;
    std::vector<int> ce_add_val;
    std::vector<int> ce_del_cnt;
    std::vector<int> ce_del_val;
    std::vector<int> ce_cond_stamp;
    std::vector<int> ce_cond_val;
    std::vector<int> op_ce_var_stamp;
    std::vector<std::vector<OpVarCeInfo>> op_var_ces;
    std::vector<int> ce_touched_vars;
    std::vector<int> ce_cond_vars;
    std::vector<int> ce_neg_vars;
    std::vector<int> op_ce_vars;
    std::vector<int> pair_v_stamp;
    std::vector<int> pair_v_val;
    std::vector<int> pair_f_stamp;
    std::vector<int> src_seen_stamp;
    std::vector<int> src_seen_dst;
    int ce_stamp = 0;
    int ce_pair_stamp = 0;
    int ce_src_stamp = 0;
    if (enable_v24_rb_ && total_ces > 0) {
        ce_touch_stamp.assign(static_cast<std::size_t>(num_vars_), 0);
        ce_add_cnt.assign(static_cast<std::size_t>(num_vars_), 0);
        ce_add_val.assign(static_cast<std::size_t>(num_vars_), -1);
        ce_del_cnt.assign(static_cast<std::size_t>(num_vars_), 0);
        ce_del_val.assign(static_cast<std::size_t>(num_vars_), -1);
        ce_cond_stamp.assign(static_cast<std::size_t>(num_vars_), 0);
        ce_cond_val.assign(static_cast<std::size_t>(num_vars_), -1);
        op_ce_var_stamp.assign(static_cast<std::size_t>(num_vars_), 0);
        op_var_ces.resize(static_cast<std::size_t>(num_vars_));
        pair_v_stamp.assign(static_cast<std::size_t>(num_vars_), 0);
        pair_v_val.assign(static_cast<std::size_t>(num_vars_), -1);
        pair_f_stamp.assign(static_cast<std::size_t>(n_base), 0);
        src_seen_stamp.assign(static_cast<std::size_t>(kMaxBlackDomain), 0);
        src_seen_dst.assign(static_cast<std::size_t>(kMaxBlackDomain), -1);
    }

    auto add_cg_edge = [&](int u, int v) {
        if (u == v) return;
        const int cu = var_to_cg[static_cast<std::size_t>(u)];
        const int cv = var_to_cg[static_cast<std::size_t>(v)];
        if (cu >= 0 && cv >= 0) {
            cg_out[static_cast<std::size_t>(cu)].push_back(cv);
        }
    };

    for (int op_id = 0; op_id < num_ops_; ++op_id) {
        if ((op_id & 4095) == 0) {
            guard_.check_periodic();
            if (ctor_expired()) return;
        }
        const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
        auto& top = temp_ops[static_cast<std::size_t>(op_id)];
        ++stamp;
        touched_pre_vars.clear();
        touched_eff_vars.clear();

        if (!enable_v24_rb_) {
            // Any variable modified by a conditional effect is forced RED
            for (const auto& ce : op.cond_effects) {
                for (int f : ce.adds) {
                    if (f >= 0 && f < n_base) force_red[static_cast<std::size_t>(fdr_.fact_to_var(f))] = 1;
                }
                for (int f : ce.dels) {
                    if (f >= 0 && f < n_base) force_red[static_cast<std::size_t>(fdr_.fact_to_var(f))] = 1;
                }
            }
        }

        // Positive preconditions
        for (int f : op.pos_pre) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            if (var_pre_stamp[static_cast<std::size_t>(v)] != stamp) {
                var_pre_stamp[static_cast<std::size_t>(v)] = stamp;
                var_pre_val[static_cast<std::size_t>(v)] = val;
                touched_pre_vars.push_back(v);
            } else if (var_pre_val[static_cast<std::size_t>(v)] != val) {
                top.valid = false;
                break;
            }
        }
        if (!top.valid) continue;

        // Negative preconditions
        for (int f : op.neg_pre) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            const int ds = var_domain_size_[static_cast<std::size_t>(v)];
            if (ds == 2) {
                const int req = 1 - val;
                if (var_pre_stamp[static_cast<std::size_t>(v)] != stamp) {
                    var_pre_stamp[static_cast<std::size_t>(v)] = stamp;
                    var_pre_val[static_cast<std::size_t>(v)] = req;
                    touched_pre_vars.push_back(v);
                } else if (var_pre_val[static_cast<std::size_t>(v)] != req) {
                    top.valid = false;
                    break;
                }
            } else if (var_pre_stamp[static_cast<std::size_t>(v)] == stamp) {
                if (var_pre_val[static_cast<std::size_t>(v)] == val) {
                    top.valid = false;
                    break;
                }
            } else {
                // Multi-valued neg_pre without pos_pre: force v RED (sound)
                force_red[static_cast<std::size_t>(v)] = 1;
            }
        }
        if (!top.valid) continue;

        // Unconditional add effects
        for (int f : op.add_effects) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            if (var_add_stamp[static_cast<std::size_t>(v)] != stamp) {
                var_add_stamp[static_cast<std::size_t>(v)] = stamp;
                var_add_val[static_cast<std::size_t>(v)] = val;
                touched_eff_vars.push_back(v);
            } else if (var_add_val[static_cast<std::size_t>(v)] != val) {
                force_red[static_cast<std::size_t>(v)] = 1;
            }
        }

        // Unconditional delete effects
        for (int f : op.del_effects) {
            if (f < 0 || f >= n_base) continue;
            const int v = fdr_.fact_to_var(f);
            const int val = fdr_.fact_to_val(f);
            if (var_add_stamp[static_cast<std::size_t>(v)] == stamp) {
                // Variable transitions from old val to add_val
                if (var_add_val[static_cast<std::size_t>(v)] != val) {
                    var_has_del_val[static_cast<std::size_t>(v)] = 1;
                }
                continue;
            }
            const int ds = var_domain_size_[static_cast<std::size_t>(v)];
            const int nv = fdr_.var_none_val(v);
            if (ds == 2) {
                const int eff_val = 1 - val;
                var_has_del_val[static_cast<std::size_t>(v)] = 1;
                if (var_del_stamp[static_cast<std::size_t>(v)] != stamp) {
                    var_del_stamp[static_cast<std::size_t>(v)] = stamp;
                    var_del_val[static_cast<std::size_t>(v)] = eff_val;
                    touched_eff_vars.push_back(v);
                }
            } else if (nv >= 0 && var_pre_stamp[static_cast<std::size_t>(v)] == stamp &&
                       var_pre_val[static_cast<std::size_t>(v)] == val) {
                var_has_del_val[static_cast<std::size_t>(v)] = 1;
                if (var_del_stamp[static_cast<std::size_t>(v)] != stamp) {
                    var_del_stamp[static_cast<std::size_t>(v)] = stamp;
                    var_del_val[static_cast<std::size_t>(v)] = nv;
                    touched_eff_vars.push_back(v);
                }
            } else {
                force_red[static_cast<std::size_t>(v)] = 1;
                if (nv >= 0 && var_del_stamp[static_cast<std::size_t>(v)] != stamp) {
                    var_del_stamp[static_cast<std::size_t>(v)] = stamp;
                    var_del_val[static_cast<std::size_t>(v)] = nv;
                    touched_eff_vars.push_back(v);
                }
            }
        }

        top.pre.reserve(touched_pre_vars.size());
        for (int v : touched_pre_vars) {
            const int val = var_pre_val[static_cast<std::size_t>(v)];
            top.pre.emplace_back(v, val);
            atom_is_pre_or_goal[static_cast<std::size_t>(var_atom_offset_[static_cast<std::size_t>(v)] + val)] = 1;
        }
        top.eff.reserve(touched_eff_vars.size());
        for (int v : touched_eff_vars) {
            const int new_val = (var_add_stamp[static_cast<std::size_t>(v)] == stamp)
                                    ? var_add_val[static_cast<std::size_t>(v)]
                                    : var_del_val[static_cast<std::size_t>(v)];
            if (var_pre_stamp[static_cast<std::size_t>(v)] == stamp &&
                var_pre_val[static_cast<std::size_t>(v)] == new_val) {
                continue; // No-op on v
            }
            top.eff.emplace_back(v, new_val);
            if (var_pre_stamp[static_cast<std::size_t>(v)] == stamp &&
                var_pre_val[static_cast<std::size_t>(v)] != new_val) {
                var_has_del_val[static_cast<std::size_t>(v)] = 1;
            }
        }

        if (!top.eff.empty()) {
            for (const auto& [u, uval] : top.pre) {
                (void)uval;
                for (const auto& [v, vval] : top.eff) {
                    (void)vval;
                    if (u != v) {
                        add_cg_edge(u, v);
                        var_in_multi_op_pre[static_cast<std::size_t>(u)] = 1;
                    }
                }
            }
            for (std::size_t i = 0; i < top.eff.size(); ++i) {
                for (std::size_t j = i + 1; j < top.eff.size(); ++j) {
                    const int u = top.eff[i].first;
                    const int v = top.eff[j].first;
                    if (u != v) {
                        add_cg_edge(u, v);
                        add_cg_edge(v, u);
                    }
                }
            }
        }

        // v24: Deterministic conditional SAS+ black-candidate analysis & CE causal graph edges
        if (enable_v24_rb_ && !op.cond_effects.empty()) {
            op_ce_vars.clear();
            for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                const auto& ce = op.cond_effects[ci];
                ++ce_stamp;
                ce_touched_vars.clear();

                for (int f : ce.adds) {
                    if (f < 0 || f >= n_base) continue;
                    const int v = fdr_.fact_to_var(f);
                    const std::size_t uv = static_cast<std::size_t>(v);
                    if (force_red[uv]) continue;
                    const int val = fdr_.fact_to_val(f);
                    if (ce_touch_stamp[uv] != ce_stamp) {
                        ce_touch_stamp[uv] = ce_stamp;
                        ce_add_cnt[uv] = 1;
                        ce_add_val[uv] = val;
                        ce_del_cnt[uv] = 0;
                        ce_del_val[uv] = -1;
                        ce_touched_vars.push_back(v);
                    } else if (ce_add_cnt[uv] == 0) {
                        ce_add_cnt[uv] = 1;
                        ce_add_val[uv] = val;
                    } else if (ce_add_val[uv] != val) {
                        ++ce_add_cnt[uv];
                    }
                }
                for (int f : ce.dels) {
                    if (f < 0 || f >= n_base) continue;
                    const int v = fdr_.fact_to_var(f);
                    const std::size_t uv = static_cast<std::size_t>(v);
                    if (force_red[uv]) continue;
                    const int val = fdr_.fact_to_val(f);
                    if (ce_touch_stamp[uv] != ce_stamp) {
                        ce_touch_stamp[uv] = ce_stamp;
                        ce_add_cnt[uv] = 0;
                        ce_add_val[uv] = -1;
                        ce_del_cnt[uv] = 1;
                        ce_del_val[uv] = val;
                        ce_touched_vars.push_back(v);
                    } else if (ce_del_cnt[uv] == 0) {
                        ce_del_cnt[uv] = 1;
                        ce_del_val[uv] = val;
                    } else if (ce_del_val[uv] != val) {
                        ++ce_del_cnt[uv];
                    }
                }
                if (ce_touched_vars.empty()) continue;

                // Validate ce conditions against op.pre and collect condition variables
                ce_cond_vars.clear();
                ce_neg_vars.clear();
                bool ce_sat = true;
                for (int f : ce.pos_cond) {
                    if (f < 0 || f >= n_base) continue;
                    const int u = fdr_.fact_to_var(f);
                    const std::size_t uu = static_cast<std::size_t>(u);
                    const int val = fdr_.fact_to_val(f);
                    if (var_pre_stamp[uu] == stamp && var_pre_val[uu] != val) {
                        ce_sat = false;
                        break;
                    }
                    if (ce_cond_stamp[uu] != ce_stamp) {
                        ce_cond_stamp[uu] = ce_stamp;
                        ce_cond_val[uu] = val;
                        ce_cond_vars.push_back(u);
                    } else if (ce_cond_val[uu] != val) {
                        ce_sat = false;
                        break;
                    }
                }
                if (!ce_sat) continue;

                for (int f : ce.neg_cond) {
                    if (f < 0 || f >= n_base) continue;
                    const int u = fdr_.fact_to_var(f);
                    const std::size_t uu = static_cast<std::size_t>(u);
                    const int val = fdr_.fact_to_val(f);
                    const int dsu = var_domain_size_[uu];
                    if (dsu == 2) {
                        const int req = 1 - val;
                        if (var_pre_stamp[uu] == stamp && var_pre_val[uu] != req) {
                            ce_sat = false;
                            break;
                        }
                        if (ce_cond_stamp[uu] != ce_stamp) {
                            ce_cond_stamp[uu] = ce_stamp;
                            ce_cond_val[uu] = req;
                            ce_cond_vars.push_back(u);
                        } else if (ce_cond_val[uu] != req) {
                            ce_sat = false;
                            break;
                        }
                    } else {
                        if ((var_pre_stamp[uu] == stamp && var_pre_val[uu] == val) ||
                            (ce_cond_stamp[uu] == ce_stamp && ce_cond_val[uu] == val)) {
                            ce_sat = false;
                            break;
                        }
                        ce_neg_vars.push_back(u);
                    }
                }
                if (!ce_sat) continue;

                for (int nf : op.neg_pre) {
                    if (nf < 0 || nf >= n_base) continue;
                    const int u = fdr_.fact_to_var(nf);
                    const std::size_t uu = static_cast<std::size_t>(u);
                    if (var_domain_size_[uu] > 2 &&
                        ce_cond_stamp[uu] == ce_stamp &&
                        ce_cond_val[uu] == fdr_.fact_to_val(nf)) {
                        ce_sat = false;
                        break;
                    }
                }
                if (!ce_sat) continue;

                for (int u : ce_cond_vars) {
                    const int val = ce_cond_val[static_cast<std::size_t>(u)];
                    atom_is_pre_or_goal[static_cast<std::size_t>(
                        var_atom_offset_[static_cast<std::size_t>(u)] + val)] = 1;
                }

                for (int v : ce_touched_vars) {
                    const std::size_t uv = static_cast<std::size_t>(v);
                    if (force_red[uv]) continue;
                    // Disallow modifying the same black variable both unconditionally and conditionally in one op
                    if (var_add_stamp[uv] == stamp || var_del_stamp[uv] == stamp) {
                        force_red[uv] = 1;
                        continue;
                    }
                    int src = -1;
                    if (ce_cond_stamp[uv] == ce_stamp) {
                        src = ce_cond_val[uv];
                    } else if (var_pre_stamp[uv] == stamp) {
                        src = var_pre_val[uv];
                    }

                    int dst = -1;
                    if (ce_add_cnt[uv] > 1) {
                        force_red[uv] = 1;
                        continue;
                    } else if (ce_add_cnt[uv] == 1) {
                        dst = ce_add_val[uv];
                        if (src >= 0 && src == dst) continue; // No-op on v
                        var_has_del_val[uv] = 1;
                    } else {
                        const int ds = var_domain_size_[uv];
                        const int nv = fdr_.var_none_val(v);
                        if (nv < 0 || ce_del_cnt[uv] > 1) {
                            force_red[uv] = 1;
                            continue;
                        }
                        const int dval = ce_del_val[uv];
                        if (ds == 2) {
                            dst = 1 - dval;
                            if (src >= 0 && src == dst) continue;
                            var_has_del_val[uv] = 1;
                        } else {
                            if (src >= 0) {
                                if (src != dval) continue; // Deleting non-matching value: no-op
                                dst = nv;
                                var_has_del_val[uv] = 1;
                            } else {
                                bool dval_forb = false;
                                for (int nf : ce.neg_cond) {
                                    if (nf >= 0 && nf < n_base &&
                                        fdr_.fact_to_var(nf) == v && fdr_.fact_to_val(nf) == dval) {
                                        dval_forb = true;
                                        break;
                                    }
                                }
                                for (int nf : op.neg_pre) {
                                    if (nf >= 0 && nf < n_base &&
                                        fdr_.fact_to_var(nf) == v && fdr_.fact_to_val(nf) == dval) {
                                        dval_forb = true;
                                        break;
                                    }
                                }
                                if (dval_forb) continue;
                                src = dval;
                                dst = nv;
                                var_has_del_val[uv] = 1;
                            }
                        }
                    }

                    if (op_ce_var_stamp[uv] != stamp) {
                        op_ce_var_stamp[uv] = stamp;
                        op_var_ces[uv].clear();
                        op_ce_vars.push_back(v);
                    }
                    op_var_ces[uv].push_back(OpVarCeInfo{static_cast<int>(ci), src, dst});

                    // Causal graph edges: op.pre and ce.cond -> v
                    for (int u : touched_pre_vars) {
                        if (u != v) {
                            add_cg_edge(u, v);
                            var_in_multi_op_pre[static_cast<std::size_t>(u)] = 1;
                        }
                    }
                    for (int u : ce_cond_vars) {
                        if (u != v) {
                            add_cg_edge(u, v);
                            var_in_multi_op_pre[static_cast<std::size_t>(u)] = 1;
                        }
                    }
                    for (int u : ce_neg_vars) {
                        if (u != v) {
                            add_cg_edge(u, v);
                            var_in_multi_op_pre[static_cast<std::size_t>(u)] = 1;
                        }
                    }
                }
            }

            // Verify non-conflict across multiple CEs of op modifying the same candidate black var
            for (int v : op_ce_vars) {
                const std::size_t uv = static_cast<std::size_t>(v);
                if (force_red[uv]) continue;
                const auto& ces = op_var_ces[uv];
                if (ces.size() <= 1ULL) continue;

                // Fast path 1: all CEs agree on the exact same dst value
                bool all_same_dst = true;
                const int first_dst = ces[0].dst;
                for (std::size_t i = 1; i < ces.size(); ++i) {
                    if (ces[i].dst != first_dst) {
                        all_same_dst = false;
                        break;
                    }
                }
                if (all_same_dst) continue;

                // Fast path 2: all CEs specify concrete src >= 0, and same src => same dst
                bool all_distinct_src = true;
                ++ce_src_stamp;
                for (const auto& info : ces) {
                    if (info.src < 0 || info.src >= kMaxBlackDomain) {
                        all_distinct_src = false;
                        break;
                    }
                    const std::size_t us = static_cast<std::size_t>(info.src);
                    if (src_seen_stamp[us] == ce_src_stamp) {
                        if (src_seen_dst[us] != info.dst) {
                            all_distinct_src = false;
                            break;
                        }
                    } else {
                        src_seen_stamp[us] = ce_src_stamp;
                        src_seen_dst[us] = info.dst;
                    }
                }
                if (all_distinct_src) continue;

                // General pairwise mutual-exclusion check for small CE sets
                const std::size_t max_ce_pair_check =
                    (enable_v25_rb_ && total_ces <= 250000ULL) ? 64ULL : 32ULL;
                if (ces.size() > max_ce_pair_check) {
                    force_red[uv] = 1;
                    continue;
                }
                if (ces.size() > 32ULL && ctor_expired()) return;
                bool conflict_possible = false;
                for (std::size_t i = 0; i < ces.size() && !conflict_possible; ++i) {
                    const auto& c1 = op.cond_effects[static_cast<std::size_t>(ces[i].ci)];
                    for (std::size_t j = i + 1; j < ces.size(); ++j) {
                        if (ces[i].dst == ces[j].dst) continue;
                        if (ces[i].src >= 0 && ces[j].src >= 0 && ces[i].src != ces[j].src) continue;
                        const auto& c2 = op.cond_effects[static_cast<std::size_t>(ces[j].ci)];

                        ++ce_pair_stamp;
                        bool mutex = false;
                        auto mark_pos = [&](int f) {
                            if (f < 0 || f >= n_base) return;
                            pair_f_stamp[static_cast<std::size_t>(f)] = ce_pair_stamp;
                            const int u = fdr_.fact_to_var(f);
                            const std::size_t uu = static_cast<std::size_t>(u);
                            const int val = fdr_.fact_to_val(f);
                            if (pair_v_stamp[uu] != ce_pair_stamp) {
                                pair_v_stamp[uu] = ce_pair_stamp;
                                pair_v_val[uu] = val;
                            } else if (pair_v_val[uu] != val) {
                                mutex = true;
                            }
                        };
                        for (int f : c1.pos_cond) mark_pos(f);
                        for (int f : c2.pos_cond) mark_pos(f);
                        auto mark_bin_neg = [&](int f) {
                            if (f < 0 || f >= n_base) return;
                            if (pair_f_stamp[static_cast<std::size_t>(f)] == ce_pair_stamp) {
                                mutex = true;
                                return;
                            }
                            const int u = fdr_.fact_to_var(f);
                            const std::size_t uu = static_cast<std::size_t>(u);
                            const int val = fdr_.fact_to_val(f);
                            if (var_domain_size_[uu] == 2) {
                                const int req = 1 - val;
                                if (pair_v_stamp[uu] != ce_pair_stamp) {
                                    pair_v_stamp[uu] = ce_pair_stamp;
                                    pair_v_val[uu] = req;
                                } else if (pair_v_val[uu] != req) {
                                    mutex = true;
                                }
                            } else if (pair_v_stamp[uu] == ce_pair_stamp && pair_v_val[uu] == val) {
                                mutex = true;
                            }
                        };
                        if (!mutex) {
                            for (int f : c1.neg_cond) {
                                mark_bin_neg(f);
                                if (mutex) break;
                            }
                        }
                        if (!mutex) {
                            for (int f : c2.neg_cond) {
                                mark_bin_neg(f);
                                if (mutex) break;
                            }
                        }
                        if (!mutex && ces[i].src >= 0) {
                            for (int f : c2.neg_cond) {
                                if (f >= 0 && f < n_base &&
                                    fdr_.fact_to_var(f) == v && fdr_.fact_to_val(f) == ces[i].src) {
                                    mutex = true;
                                    break;
                                }
                            }
                        }
                        if (!mutex && ces[j].src >= 0) {
                            for (int f : c1.neg_cond) {
                                if (f >= 0 && f < n_base &&
                                    fdr_.fact_to_var(f) == v && fdr_.fact_to_val(f) == ces[j].src) {
                                    mutex = true;
                                    break;
                                }
                            }
                        }
                        if (!mutex) {
                            conflict_possible = true;
                            break;
                        }
                    }
                }
                if (conflict_possible) {
                    force_red[uv] = 1;
                }
            }
        }
    }

    // Deduplicate compressed CG edges and compute in/out degrees
    std::vector<int> cg_in_deg(static_cast<std::size_t>(num_cg_vars), 0);
    std::vector<int> cg_out_deg(static_cast<std::size_t>(num_cg_vars), 0);
    for (int cu = 0; cu < num_cg_vars; ++cu) {
        auto& out = cg_out[static_cast<std::size_t>(cu)];
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
        cg_out_deg[static_cast<std::size_t>(cu)] = static_cast<int>(out.size());
        for (int cv : out) ++cg_in_deg[static_cast<std::size_t>(cv)];
    }

    // 3. Classify DTG invertibility for each eligible variable
    std::vector<std::uint8_t> var_non_inv(static_cast<std::size_t>(num_vars_), 0);
    std::vector<std::uint8_t> var_is_global_pot(static_cast<std::size_t>(num_vars_), 0);
    std::vector<std::uint8_t> eligible(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> dtg_scc_id;
    std::vector<std::vector<int>> dtg_sccs;
    bool any_global_pot_var = false;

    for (int cv = 0; cv < num_cg_vars; ++cv) {
        const int v = cg_to_var[static_cast<std::size_t>(cv)];
        if (force_red[static_cast<std::size_t>(v)] || !var_has_del_val[static_cast<std::size_t>(v)]) {
            continue;
        }
        const auto& dtg = fdr_.var_dtg(v);
        const int ds = var_domain_size_[static_cast<std::size_t>(v)];
        int edge_cnt = 0;
        for (int a = 0; a < ds; ++a) edge_cnt += static_cast<int>(dtg[static_cast<std::size_t>(a)].size());
        if (edge_cnt == 0) continue;

        eligible[static_cast<std::size_t>(v)] = 1;
        // Check if every directed transition (a -> b) lies inside a single DTG SCC (b can reach a)
        std::vector<std::uint8_t> all_vals(static_cast<std::size_t>(ds), 1);
        compute_sccs(dtg, all_vals, dtg_scc_id, dtg_sccs);
        bool non_inv = false;
        for (int a = 0; a < ds && !non_inv; ++a) {
            for (int b : dtg[static_cast<std::size_t>(a)]) {
                if (dtg_scc_id[static_cast<std::size_t>(a)] != dtg_scc_id[static_cast<std::size_t>(b)]) {
                    non_inv = true;
                    break;
                }
            }
        }
        if (non_inv) var_non_inv[static_cast<std::size_t>(v)] = 1;
    }

    // v25: Query multi-valued globally conserved potential variables (e.g. transferable fuel/resources).
    // Exclude binary (ds <= 2) cell-occupancy flags so grid-clear invariants never bloat the BLACK set.
    // Never used for sound non-invertible dead-end pruning; used ONLY for BLACK prioritization
    // and resource-aware heuristic path costs in repair_black_var.
    if (enable_v25_rb_ && potentials_ && potentials_->is_active()) {
        for (int v = 0; v < num_vars_; ++v) {
            if (var_domain_size_[static_cast<std::size_t>(v)] >= 3 &&
                potentials_->is_global_potential_var(v)) {
                var_is_global_pot[static_cast<std::size_t>(v)] = 1;
                any_global_pot_var = true;
            }
        }
    }

    // Detect invertible multi-valued carriers sharing co-effects with non-invertible resources (e.g. truck + fuel)
    // AND binary/small blockers co-effected with a monotone/non-invertible variable (e.g. clear(tile) + painted(tile))
    // AND v25 small-domain reversible linear-chain counter/capacity vars co-effected with >= 2 goal variables.
    std::vector<std::uint8_t> var_is_monotone_eff(static_cast<std::size_t>(num_vars_), 0);
    for (int v = 0; v < num_vars_; ++v) {
        if (!var_has_del_val[static_cast<std::size_t>(v)]) {
            var_is_monotone_eff[static_cast<std::size_t>(v)] = 1;
        }
    }
    std::vector<std::uint8_t> is_linear_chain_cand(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> first_coeff_goal(static_cast<std::size_t>(num_vars_), -1);
    std::vector<std::uint8_t> is_cap_counter(static_cast<std::size_t>(num_vars_), 0);
    if (enable_v25_rb_) {
        std::array<std::uint32_t, 32> adj_mask{};
        for (int v = 0; v < num_vars_; ++v) {
            const std::size_t uv = static_cast<std::size_t>(v);
            if (!eligible[uv] || var_non_inv[uv] || var_is_global_pot[uv]) continue;
            const int ds = var_domain_size_[uv];
            if (ds < 3 || ds > 32) continue;
            const auto& dtg = fdr_.var_dtg(v);
            for (int u = 0; u < ds; ++u) adj_mask[static_cast<std::size_t>(u)] = 0U;
            for (int u = 0; u < ds; ++u) {
                for (int w : dtg[static_cast<std::size_t>(u)]) {
                    if (w != u && w >= 0 && w < ds) {
                        adj_mask[static_cast<std::size_t>(u)] |= (1U << static_cast<unsigned>(w));
                    }
                }
            }
            int active_verts = 0;
            int deg1 = 0;
            int deg2 = 0;
            int start_u = -1;
            bool chain_ok = true;
            for (int u = 0; u < ds && chain_ok; ++u) {
                const std::uint32_t m = adj_mask[static_cast<std::size_t>(u)];
                if (m == 0U) continue;
                ++active_verts;
                const int deg = std::popcount(m);
                if (deg == 1) {
                    ++deg1;
                    if (start_u < 0) start_u = u;
                } else if (deg == 2) {
                    ++deg2;
                } else {
                    chain_ok = false;
                    break;
                }
                std::uint32_t rem = m;
                while (rem != 0U) {
                    const int w = std::countr_zero(rem);
                    rem &= (rem - 1U);
                    if ((adj_mask[static_cast<std::size_t>(w)] & (1U << static_cast<unsigned>(u))) == 0U) {
                        chain_ok = false;
                        break;
                    }
                }
            }
            if (!chain_ok || active_verts < 3 || deg1 != 2 || deg2 != active_verts - 2 || start_u < 0) {
                continue;
            }
            // Verify single connected linear chain from start_u
            std::uint32_t vis = (1U << static_cast<unsigned>(start_u));
            int cur = start_u;
            int vis_cnt = 1;
            while (true) {
                const std::uint32_t nxt_m = adj_mask[static_cast<std::size_t>(cur)] & ~vis;
                if (nxt_m == 0U) break;
                cur = std::countr_zero(nxt_m);
                vis |= (1U << static_cast<unsigned>(cur));
                ++vis_cnt;
            }
            if (vis_cnt == active_verts) {
                is_linear_chain_cand[uv] = 1;
            }
        }
    }
    std::vector<std::uint8_t> coeffect_with_non_inv(static_cast<std::size_t>(num_vars_), 0);
    std::vector<std::uint8_t> coeffect_with_global_pot(static_cast<std::size_t>(num_vars_), 0);
    std::vector<std::uint8_t> coupled_blocker(static_cast<std::size_t>(num_vars_), 0);
    for (int op_id = 0; op_id < num_ops_; ++op_id) {
        if ((op_id & 16383) == 0 && ctor_expired()) return;
        const auto& top = temp_ops[static_cast<std::size_t>(op_id)];
        if (!top.valid || top.eff.size() < 2) continue;
        bool has_ni = false;
        bool has_gpot = false;
        bool has_mono = false;
        bool has_chain_cand = false;
        bool has_goal_eff = false;
        for (const auto& [v, _] : top.eff) {
            if (eligible[static_cast<std::size_t>(v)] && var_non_inv[static_cast<std::size_t>(v)]) {
                has_ni = true;
            }
            if (enable_v25_rb_ && any_global_pot_var && var_is_global_pot[static_cast<std::size_t>(v)]) {
                has_gpot = true;
            }
            if (var_is_monotone_eff[static_cast<std::size_t>(v)]) {
                has_mono = true;
            }
            if (enable_v25_rb_ && is_linear_chain_cand[static_cast<std::size_t>(v)] &&
                !is_cap_counter[static_cast<std::size_t>(v)]) {
                has_chain_cand = true;
            }
            if (is_goal_var[static_cast<std::size_t>(v)]) {
                has_goal_eff = true;
            }
        }
        if (has_ni) {
            for (const auto& [v, _] : top.eff) {
                if (eligible[static_cast<std::size_t>(v)] && !var_non_inv[static_cast<std::size_t>(v)] &&
                    var_domain_size_[static_cast<std::size_t>(v)] > 2) {
                    coeffect_with_non_inv[static_cast<std::size_t>(v)] = 1;
                }
            }
        }
        if (has_gpot && !(potentials_ && potentials_->is_pure_transfer_op(op_id))) {
            for (const auto& [v, _] : top.eff) {
                if (eligible[static_cast<std::size_t>(v)] && !var_non_inv[static_cast<std::size_t>(v)] &&
                    !var_is_global_pot[static_cast<std::size_t>(v)] &&
                    var_domain_size_[static_cast<std::size_t>(v)] > 2) {
                    coeffect_with_global_pot[static_cast<std::size_t>(v)] = 1;
                }
            }
        }
        if (has_mono) {
            for (const auto& [v, _] : top.eff) {
                if (eligible[static_cast<std::size_t>(v)] && !var_non_inv[static_cast<std::size_t>(v)] &&
                    var_domain_size_[static_cast<std::size_t>(v)] == 2 &&
                    var_in_multi_op_pre[static_cast<std::size_t>(v)]) {
                    coupled_blocker[static_cast<std::size_t>(v)] = 1;
                }
            }
        }
        if (has_chain_cand && has_goal_eff) {
            for (const auto& [v, _] : top.eff) {
                const std::size_t uv = static_cast<std::size_t>(v);
                if (!is_linear_chain_cand[uv] || is_cap_counter[uv]) continue;
                for (const auto& [g, _g] : top.eff) {
                    if (g == v || !is_goal_var[static_cast<std::size_t>(g)]) continue;
                    if (first_coeff_goal[uv] < 0) {
                        first_coeff_goal[uv] = g;
                    } else if (first_coeff_goal[uv] != g) {
                        is_cap_counter[uv] = 1;
                        break;
                    }
                }
            }
        }
    }

    // 4. Mercury Hybrid Painting:
    //    (a) Score eligible variables (non-invertible resources, multi-valued objects, causal roots)
    //    (b) Compute maximal acyclic DAG black set via Tarjan SCC cycle-breaking + greedy re-insertion
    //    (c) Augment with coupled non-invertible resource/blocker vars & their multi-valued co-effect carriers
    std::vector<int> var_score(static_cast<std::size_t>(num_vars_), 0);
    std::vector<int> cand_vars;
    cand_vars.reserve(static_cast<std::size_t>(num_cg_vars));
    for (int cv = 0; cv < num_cg_vars; ++cv) {
        const int v = cg_to_var[static_cast<std::size_t>(cv)];
        if (!eligible[static_cast<std::size_t>(v)]) continue;
        int sc = 0;
        const int ds = var_domain_size_[static_cast<std::size_t>(v)];
        if (var_non_inv[static_cast<std::size_t>(v)]) sc += 220;
        else if (enable_v25_rb_ && var_is_global_pot[static_cast<std::size_t>(v)]) sc += 200;
        if (ds > 2) sc += 140 + std::min(ds, 64);
        if (enable_v25_rb_ && is_cap_counter[static_cast<std::size_t>(v)]) sc += 180;
        if (coeffect_with_non_inv[static_cast<std::size_t>(v)] ||
            (enable_v25_rb_ && coeffect_with_global_pot[static_cast<std::size_t>(v)])) sc += 120;
        if (coupled_blocker[static_cast<std::size_t>(v)]) sc += 110;
        sc += std::min(150, (cg_out_deg[static_cast<std::size_t>(cv)] * 25) /
                                (cg_in_deg[static_cast<std::size_t>(cv)] + 1));
        if (var_in_multi_op_pre[static_cast<std::size_t>(v)]) sc += 25;
        if (is_goal_var[static_cast<std::size_t>(v)]) sc += 30;
        var_score[static_cast<std::size_t>(v)] = sc;
        cand_vars.push_back(v);
    }
    if (cand_vars.empty()) return;

    std::sort(cand_vars.begin(), cand_vars.end(), [&](int a, int b) {
        if (var_score[static_cast<std::size_t>(a)] != var_score[static_cast<std::size_t>(b)]) {
            return var_score[static_cast<std::size_t>(a)] > var_score[static_cast<std::size_t>(b)];
        }
        return a < b;
    });
    const int max_black_vars =
        (enable_v29_rb_ && !(enable_v30_rb && task_.operators.size() > 250000ULL))
            ? kMaxBlackVarsV29
            : kMaxBlackVars;
    if (!enable_v18_ && static_cast<int>(cand_vars.size()) > max_black_vars) {
        cand_vars.resize(static_cast<std::size_t>(max_black_vars));
    }

    std::vector<std::uint8_t> in_dag(static_cast<std::size_t>(num_cg_vars), 0);
    for (int v : cand_vars) in_dag[static_cast<std::size_t>(var_to_cg[static_cast<std::size_t>(v)])] = 1;

    // Iteratively break all non-trivial SCCs in CG[in_dag] by removing lowest-score vertex per SCC
    // (before capping at kMaxBlackVars when enable_v18_ is true so acyclic vars aren't prematurely cut).
    std::vector<int> scc_id;
    std::vector<std::vector<int>> sccs;
    while (true) {
        if (ctor_expired()) return;
        compute_sccs(cg_out, in_dag, scc_id, sccs);
        bool broke_any = false;
        for (auto& comp : sccs) {
            if (comp.size() <= 1) continue;
            broke_any = true;
            if (enable_v18_ && comp.size() > 64ULL) {
                // Batch-drop lowest-scoring 1/16th of huge SCCs to stay sub-millisecond on 4k-var cliques
                const std::size_t drop_n = std::max<std::size_t>(1ULL, comp.size() / 16ULL);
                std::nth_element(
                    comp.begin(),
                    comp.begin() + static_cast<std::ptrdiff_t>(drop_n),
                    comp.end(),
                    [&](int ca, int cb) {
                        const int va = cg_to_var[static_cast<std::size_t>(ca)];
                        const int vb = cg_to_var[static_cast<std::size_t>(cb)];
                        if (var_score[static_cast<std::size_t>(va)] != var_score[static_cast<std::size_t>(vb)]) {
                            return var_score[static_cast<std::size_t>(va)] < var_score[static_cast<std::size_t>(vb)];
                        }
                        return va > vb;
                    });
                for (std::size_t i = 0; i < drop_n; ++i) {
                    in_dag[static_cast<std::size_t>(comp[i])] = 0;
                }
            } else {
                int drop_c = comp[0];
                int drop_v = cg_to_var[static_cast<std::size_t>(drop_c)];
                for (int c : comp) {
                    const int v = cg_to_var[static_cast<std::size_t>(c)];
                    if (var_score[static_cast<std::size_t>(v)] < var_score[static_cast<std::size_t>(drop_v)] ||
                        (var_score[static_cast<std::size_t>(v)] == var_score[static_cast<std::size_t>(drop_v)] &&
                         v > drop_v)) {
                        drop_c = c;
                        drop_v = v;
                    }
                }
                in_dag[static_cast<std::size_t>(drop_c)] = 0;
            }
        }
        if (!broke_any) break;
    }

    // Cap surviving DAG to top max_black_vars highest-scoring variables (any subset of a DAG is a DAG).
    int dag_count = 0;
    for (int v : cand_vars) {
        const std::size_t cv = static_cast<std::size_t>(var_to_cg[static_cast<std::size_t>(v)]);
        if (!in_dag[cv]) continue;
        if (dag_count < max_black_vars) {
            ++dag_count;
        } else {
            in_dag[cv] = 0;
        }
    }

    // Maximal acyclic greedy re-insertion: recover dropped high-value variables whose cycles
    // were already broken by later removals (up to max_black_vars).
    if (dag_count < max_black_vars) {
        std::vector<int> bfs_vis(static_cast<std::size_t>(num_cg_vars), 0);
        std::vector<int> bfs_q;
        bfs_q.reserve(static_cast<std::size_t>(max_black_vars));
        int vis_tag = 0;
        for (int v : cand_vars) {
            if (dag_count >= max_black_vars) break;
            const int cv = var_to_cg[static_cast<std::size_t>(v)];
            if (in_dag[static_cast<std::size_t>(cv)]) continue;
            if (ctor_expired()) break;
            ++vis_tag;
            bfs_q.clear();
            bool creates_cycle = false;
            for (int cw : cg_out[static_cast<std::size_t>(cv)]) {
                if (!in_dag[static_cast<std::size_t>(cw)]) continue;
                if (cw == cv) {
                    creates_cycle = true;
                    break;
                }
                if (bfs_vis[static_cast<std::size_t>(cw)] != vis_tag) {
                    bfs_vis[static_cast<std::size_t>(cw)] = vis_tag;
                    bfs_q.push_back(cw);
                }
            }
            for (std::size_t qi = 0; qi < bfs_q.size() && !creates_cycle; ++qi) {
                const int cu = bfs_q[qi];
                for (int cw : cg_out[static_cast<std::size_t>(cu)]) {
                    if (cw == cv) {
                        creates_cycle = true;
                        break;
                    }
                    if (!in_dag[static_cast<std::size_t>(cw)]) continue;
                    if (bfs_vis[static_cast<std::size_t>(cw)] != vis_tag) {
                        bfs_vis[static_cast<std::size_t>(cw)] = vis_tag;
                        bfs_q.push_back(cw);
                    }
                }
            }
            if (!creates_cycle) {
                in_dag[static_cast<std::size_t>(cv)] = 1;
                ++dag_count;
            }
        }
    }

    // Build final black set: maximal DAG black vars + top coupled non-invertible / global-pot / carrier / blocker vars
    std::vector<std::uint8_t> is_black(in_dag);
    int black_count = dag_count;
    for (int v : cand_vars) {
        if (black_count >= max_black_vars) break;
        const std::size_t cv = static_cast<std::size_t>(var_to_cg[static_cast<std::size_t>(v)]);
        if (is_black[cv]) continue;
        if (var_non_inv[static_cast<std::size_t>(v)] ||
            (enable_v25_rb_ && var_is_global_pot[static_cast<std::size_t>(v)]) ||
            (enable_v25_rb_ && is_cap_counter[static_cast<std::size_t>(v)]) ||
            coeffect_with_non_inv[static_cast<std::size_t>(v)] ||
            (enable_v25_rb_ && coeffect_with_global_pot[static_cast<std::size_t>(v)]) ||
            coupled_blocker[static_cast<std::size_t>(v)]) {
            is_black[cv] = 1;
            ++black_count;
        }
    }

    // v25: Bounded cyclic-SCC compact blocker retention pass (+24 extra BLACK vars max)
    // restricted to small BLACK sets (<= 48) so it enriches starved cyclic-SCC factorings
    // without bloating already-large acyclic BLACK sets or hurting lookahead.
    if (enable_v25_rb_ && black_count > 0 && black_count <= 48 &&
        black_count < max_black_vars && num_ops_ <= 100000 && !ctor_expired()) {
        std::vector<std::uint8_t> all_cg_in(static_cast<std::size_t>(num_cg_vars), 1U);
        std::vector<int> full_scc_id;
        std::vector<std::vector<int>> full_sccs;
        compute_sccs(cg_out, all_cg_in, full_scc_id, full_sccs);

        std::vector<std::uint8_t> scc_has_black(full_sccs.size(), 0U);
        for (std::size_t sid = 0; sid < full_sccs.size(); ++sid) {
            if (full_sccs[sid].size() <= 1ULL) continue;
            for (int cv : full_sccs[sid]) {
                if (is_black[static_cast<std::size_t>(cv)]) {
                    scc_has_black[sid] = 1U;
                    break;
                }
            }
        }

        // Identify variables that directly appear in a conditional-effect condition.
        std::vector<std::uint8_t> var_in_ce_cond(static_cast<std::size_t>(num_vars_), 0U);
        for (int op_id = 0; op_id < num_ops_; ++op_id) {
            if ((op_id & 8191) == 0) guard_.check_periodic();
            const auto& raw_op = task_.operators[static_cast<std::size_t>(op_id)];
            if (raw_op.cond_effects.empty()) continue;
            for (const auto& ce : raw_op.cond_effects) {
                for (int cf : ce.pos_cond) {
                    if (cf >= 0 && cf < n_base) {
                        const int fv = fdr_.fact_to_var(cf);
                        if (fv >= 0 && fv < num_vars_) {
                            var_in_ce_cond[static_cast<std::size_t>(fv)] = 1U;
                        }
                    }
                }
                for (int cf : ce.neg_cond) {
                    if (cf >= 0 && cf < n_base) {
                        const int fv = fdr_.fact_to_var(cf);
                        if (fv >= 0 && fv < num_vars_) {
                            var_in_ce_cond[static_cast<std::size_t>(fv)] = 1U;
                        }
                    }
                }
            }
        }

        std::vector<int> cand_idx(static_cast<std::size_t>(num_vars_), -1);
        std::vector<int> ret_cand_vars;
        for (int cv = 0; cv < num_cg_vars; ++cv) {
            if (is_black[static_cast<std::size_t>(cv)]) continue;
            const int sid = full_scc_id[static_cast<std::size_t>(cv)];
            if (sid < 0 || !scc_has_black[static_cast<std::size_t>(sid)]) continue;
            const int v = cg_to_var[static_cast<std::size_t>(cv)];
            if (!eligible[static_cast<std::size_t>(v)]) continue;
            const int ds = var_domain_size_[static_cast<std::size_t>(v)];
            if (ds < 2 || ds > 8) continue;
            // For non-goal binary variables, retain only those that directly guard a conditional
            // effect condition; keep goal blockers (ds==2) and compact multi-valued blockers (3 <= ds <= 8).
            if (ds == 2 && !is_goal_var[static_cast<std::size_t>(v)] &&
                !var_in_ce_cond[static_cast<std::size_t>(v)]) {
                continue;
            }
            cand_idx[static_cast<std::size_t>(v)] = static_cast<int>(ret_cand_vars.size());
            ret_cand_vars.push_back(v);
        }

        if (!ret_cand_vars.empty()) {
            std::vector<int> black_slot(static_cast<std::size_t>(num_cg_vars), -1);
            int next_slot = 0;
            for (int cv = 0; cv < num_cg_vars; ++cv) {
                if (is_black[static_cast<std::size_t>(cv)]) {
                    black_slot[static_cast<std::size_t>(cv)] = next_slot++;
                }
            }

            const std::size_t n_cands = ret_cand_vars.size();
            std::vector<std::array<std::uint64_t, 4>> cand_black_mask(
                n_cands, std::array<std::uint64_t, 4>{0ULL, 0ULL, 0ULL, 0ULL});
            std::vector<std::array<int, 8>> cand_val_deg(
                n_cands, std::array<int, 8>{0, 0, 0, 0, 0, 0, 0, 0});
            std::vector<int> cand_wild_deg(n_cands, 0);
            std::vector<int> ce_cand_seen(n_cands, 0);
            int ce_cand_tag = 0;

            bool ret_timed_out = false;
            for (int op_id = 0; op_id < num_ops_; ++op_id) {
                if ((op_id & 8191) == 0) {
                    guard_.check_periodic();
                    if (ctor_expired()) {
                        ret_timed_out = true;
                        break;
                    }
                }
                const auto& top = temp_ops[static_cast<std::size_t>(op_id)];
                if (!top.valid) continue;

                std::array<std::uint64_t, 4> eff_mask{0ULL, 0ULL, 0ULL, 0ULL};
                for (const auto& [ev, new_val] : top.eff) {
                    const int ce_cg = var_to_cg[static_cast<std::size_t>(ev)];
                    if (ce_cg >= 0 && is_black[static_cast<std::size_t>(ce_cg)]) {
                        const int slot = black_slot[static_cast<std::size_t>(ce_cg)];
                        eff_mask[static_cast<std::size_t>(slot >> 6)] |=
                            (1ULL << static_cast<unsigned>(slot & 63));
                    }
                    const int ck = cand_idx[static_cast<std::size_t>(ev)];
                    if (ck >= 0) {
                        int src = -1;
                        for (const auto& [pv, pval] : top.pre) {
                            if (pv == ev) {
                                src = pval;
                                break;
                            }
                        }
                        if (src >= 0 && src < 8) {
                            if (src != new_val) {
                                ++cand_val_deg[static_cast<std::size_t>(ck)][static_cast<std::size_t>(src)];
                            }
                        } else {
                            ++cand_wild_deg[static_cast<std::size_t>(ck)];
                        }
                    }
                }
                if ((eff_mask[0] | eff_mask[1] | eff_mask[2] | eff_mask[3]) != 0ULL) {
                    for (const auto& [pv, _] : top.pre) {
                        const int ck = cand_idx[static_cast<std::size_t>(pv)];
                        if (ck >= 0) {
                            auto& dst_m = cand_black_mask[static_cast<std::size_t>(ck)];
                            for (std::size_t w = 0; w < 4; ++w) dst_m[w] |= eff_mask[w];
                        }
                    }
                }

                const auto& raw_op = task_.operators[static_cast<std::size_t>(op_id)];
                if (enable_v24_rb_ && !raw_op.cond_effects.empty()) {
                    for (const auto& ce : raw_op.cond_effects) {
                        std::array<std::uint64_t, 4> ce_eff_mask{0ULL, 0ULL, 0ULL, 0ULL};
                        ++ce_cand_tag;
                        auto note_ce_eff = [&](int f) {
                            if (f < 0 || f >= n_base) return;
                            const int ev = fdr_.fact_to_var(f);
                            const int ce_cg = var_to_cg[static_cast<std::size_t>(ev)];
                            if (ce_cg >= 0 && is_black[static_cast<std::size_t>(ce_cg)]) {
                                const int slot = black_slot[static_cast<std::size_t>(ce_cg)];
                                ce_eff_mask[static_cast<std::size_t>(slot >> 6)] |=
                                    (1ULL << static_cast<unsigned>(slot & 63));
                            }
                            const int ck = cand_idx[static_cast<std::size_t>(ev)];
                            if (ck >= 0 && ce_cand_seen[static_cast<std::size_t>(ck)] != ce_cand_tag) {
                                ce_cand_seen[static_cast<std::size_t>(ck)] = ce_cand_tag;
                                int src = -1;
                                for (int cf : ce.pos_cond) {
                                    if (cf >= 0 && cf < n_base && fdr_.fact_to_var(cf) == ev) {
                                        src = fdr_.fact_to_val(cf);
                                        break;
                                    }
                                }
                                if (src < 0 && var_domain_size_[static_cast<std::size_t>(ev)] == 2) {
                                    for (int cf : ce.neg_cond) {
                                        if (cf >= 0 && cf < n_base && fdr_.fact_to_var(cf) == ev) {
                                            src = 1 - fdr_.fact_to_val(cf);
                                            break;
                                        }
                                    }
                                }
                                if (src < 0) {
                                    for (const auto& [pv, pval] : top.pre) {
                                        if (pv == ev) {
                                            src = pval;
                                            break;
                                        }
                                    }
                                }
                                if (src >= 0 && src < 8) {
                                    ++cand_val_deg[static_cast<std::size_t>(ck)][static_cast<std::size_t>(src)];
                                } else {
                                    ++cand_wild_deg[static_cast<std::size_t>(ck)];
                                }
                            }
                        };
                        for (int f : ce.adds) note_ce_eff(f);
                        for (int f : ce.dels) note_ce_eff(f);

                        if ((ce_eff_mask[0] | ce_eff_mask[1] | ce_eff_mask[2] | ce_eff_mask[3]) != 0ULL) {
                            for (const auto& [pv, _] : top.pre) {
                                const int ck = cand_idx[static_cast<std::size_t>(pv)];
                                if (ck >= 0) {
                                    auto& dst_m = cand_black_mask[static_cast<std::size_t>(ck)];
                                    for (std::size_t w = 0; w < 4; ++w) dst_m[w] |= ce_eff_mask[w];
                                }
                            }
                            auto note_ce_cond = [&](int f) {
                                if (f < 0 || f >= n_base) return;
                                const int pv = fdr_.fact_to_var(f);
                                const int ck = cand_idx[static_cast<std::size_t>(pv)];
                                if (ck >= 0) {
                                    auto& dst_m = cand_black_mask[static_cast<std::size_t>(ck)];
                                    for (std::size_t w = 0; w < 4; ++w) dst_m[w] |= ce_eff_mask[w];
                                }
                            };
                            for (int f : ce.pos_cond) note_ce_cond(f);
                            for (int f : ce.neg_cond) note_ce_cond(f);
                        }
                    }
                }
            }

            if (!ret_timed_out) {
                struct PromCand {
                    int score = 0;
                    int base_score = 0;
                    int v = -1;
                };
                std::vector<PromCand> prom_cands;
                prom_cands.reserve(n_cands);
                for (std::size_t ck = 0; ck < n_cands; ++ck) {
                    const int v = ret_cand_vars[ck];
                    const int ds = var_domain_size_[static_cast<std::size_t>(v)];
                    int max_deg = 0;
                    for (int u = 0; u < ds; ++u) {
                        max_deg = std::max(max_deg, cand_val_deg[ck][static_cast<std::size_t>(u)] +
                                                        cand_wild_deg[ck]);
                    }
                    if (max_deg > 64) continue;
                    const auto& m = cand_black_mask[ck];
                    const int dep_blacks = std::popcount(m[0]) + std::popcount(m[1]) +
                                           std::popcount(m[2]) + std::popcount(m[3]);
                    if (dep_blacks <= 0) continue;

                    int psc = dep_blacks * 100;
                    if (is_goal_var[static_cast<std::size_t>(v)]) psc += 150;
                    if (ds <= 4) psc += 60;
                    psc += (64 - max_deg) / 4;
                    prom_cands.push_back(PromCand{psc, var_score[static_cast<std::size_t>(v)], v});
                }

                std::sort(prom_cands.begin(), prom_cands.end(), [](const PromCand& a, const PromCand& b) {
                    if (a.score != b.score) return a.score > b.score;
                    if (a.base_score != b.base_score) return a.base_score > b.base_score;
                    return a.v < b.v;
                });

                constexpr int kMaxCyclicAdd = 24;
                const int promote_cap = std::min(kMaxCyclicAdd, max_black_vars - black_count);
                const int n_prom = std::min(promote_cap, static_cast<int>(prom_cands.size()));
                for (int i = 0; i < n_prom; ++i) {
                    const int v = prom_cands[static_cast<std::size_t>(i)].v;
                    const std::size_t cv = static_cast<std::size_t>(var_to_cg[static_cast<std::size_t>(v)]);
                    if (!is_black[cv]) {
                        is_black[cv] = 1;
                        ++black_count;
                    }
                }
            }
        }
    }

    if (black_count == 0) return;

    // Order black variables in topological root-first order (using SCCs of CG[is_black]; Tarjan returns sinks first)
    compute_sccs(cg_out, is_black, scc_id, sccs);
    black_vars_.reserve(static_cast<std::size_t>(black_count));
    for (int ci = static_cast<int>(sccs.size()) - 1; ci >= 0; --ci) {
        auto comp = sccs[static_cast<std::size_t>(ci)];
        // Inside any small co-effect SCC, place multi-valued invertible carrier before resource var
        std::sort(comp.begin(), comp.end(), [&](int ca, int cb) {
            const int va = cg_to_var[static_cast<std::size_t>(ca)];
            const int vb = cg_to_var[static_cast<std::size_t>(cb)];
            const bool a_res = (var_non_inv[static_cast<std::size_t>(va)] != 0) ||
                               (enable_v25_rb_ && var_is_global_pot[static_cast<std::size_t>(va)] != 0);
            const bool b_res = (var_non_inv[static_cast<std::size_t>(vb)] != 0) ||
                               (enable_v25_rb_ && var_is_global_pot[static_cast<std::size_t>(vb)] != 0);
            if (a_res != b_res) {
                return !a_res;
            }
            return var_score[static_cast<std::size_t>(va)] > var_score[static_cast<std::size_t>(vb)];
        });
        for (int c : comp) black_vars_.push_back(cg_to_var[static_cast<std::size_t>(c)]);
    }

    const int num_black = static_cast<int>(black_vars_.size());
    var_to_black_.assign(static_cast<std::size_t>(num_vars_), -1);
    black_is_non_inv_.assign(static_cast<std::size_t>(num_black), 0);
    black_is_global_pot_.assign(static_cast<std::size_t>(num_black), 0);
    black_rank_.assign(static_cast<std::size_t>(num_black), 0);
    for (int bi = 0; bi < num_black; ++bi) {
        const int v = black_vars_[static_cast<std::size_t>(bi)];
        var_to_black_[static_cast<std::size_t>(v)] = bi;
        black_rank_[static_cast<std::size_t>(bi)] = bi;
        if (var_non_inv[static_cast<std::size_t>(v)]) {
            black_is_non_inv_[static_cast<std::size_t>(bi)] = 1;
            ++num_non_inv_black_;
        }
        if (enable_v25_rb_ && any_global_pot_var && var_is_global_pot[static_cast<std::size_t>(v)]) {
            black_is_global_pot_[static_cast<std::size_t>(bi)] = 1;
        }
    }

    // 5. Pack compiled red/black operator CSR tables & count DTG transitions
    op_valid_.assign(static_cast<std::size_t>(num_ops_), 0);
    op_is_productive_.assign(static_cast<std::size_t>(num_ops_), 0);
    op_modifies_ni_resource_.assign(static_cast<std::size_t>(num_ops_), 0);
    op_rpre_offsets_.resize(static_cast<std::size_t>(num_ops_) + 1, 0);
    op_bpre_offsets_.resize(static_cast<std::size_t>(num_ops_) + 1, 0);
    op_reff_offsets_.resize(static_cast<std::size_t>(num_ops_) + 1, 0);
    op_beff_offsets_.resize(static_cast<std::size_t>(num_ops_) + 1, 0);

    black_has_ce_.assign(static_cast<std::size_t>(num_black), 0);
    wildcard_edges_.assign(static_cast<std::size_t>(num_black), {});
    black_has_wild_self_neg_.assign(static_cast<std::size_t>(num_black), 0);

    const bool build_v24_ces = enable_v24_rb_ && (total_ces > 0);
    if (build_v24_ces) {
        op_rce_offsets_.assign(static_cast<std::size_t>(num_ops_) + 1, 0);
        rce_rcond_offsets_.push_back(0);
        rce_rcond_neg_offsets_.push_back(0);
        rce_bcond_offsets_.push_back(0);
        rce_bcond_neg_offsets_.push_back(0);
        rce_radd_offsets_.push_back(0);

        op_bce_offsets_.assign(static_cast<std::size_t>(num_ops_) + 1, 0);
        bce_rcond_offsets_.push_back(0);
        bce_rcond_neg_offsets_.push_back(0);
        bce_bcond_offsets_.push_back(0);
        bce_bcond_neg_offsets_.push_back(0);
    }

    dtg_node_offset_.resize(static_cast<std::size_t>(num_black) + 1, 0);
    for (int bi = 0; bi < num_black; ++bi) {
        dtg_node_offset_[static_cast<std::size_t>(bi) + 1] =
            dtg_node_offset_[static_cast<std::size_t>(bi)] +
            var_domain_size_[static_cast<std::size_t>(black_vars_[static_cast<std::size_t>(bi)])];
    }
    const int total_dtg_nodes = dtg_node_offset_.back();
    std::vector<int> dtg_deg(static_cast<std::size_t>(total_dtg_nodes), 0);
    std::size_t total_dtg_edges = 0;

    // Reusable scratch for v24 CE descriptor compilation
    std::vector<int> tmp_rcond;
    std::vector<std::pair<int, int>> tmp_rcond_neg;
    std::vector<std::pair<int, int>> tmp_bcond;
    std::vector<std::pair<int, int>> tmp_bcond_neg;
    std::vector<int> tmp_radds;
    std::vector<int> tmp_ce_bvars;
    std::vector<int> red_add_var_stamp;
    int red_add_stamp = 0;
    if (build_v24_ces) {
        red_add_var_stamp.assign(static_cast<std::size_t>(num_vars_), 0);
    }

    for (int op_id = 0; op_id < num_ops_; ++op_id) {
        if ((op_id & 4095) == 0) {
            guard_.check_periodic();
            if (ctor_expired()) return;
        }
        const auto& top = temp_ops[static_cast<std::size_t>(op_id)];
        if (top.valid) {
            op_valid_[static_cast<std::size_t>(op_id)] = 1;
            if (build_v24_ces) {
                ++stamp;
                for (const auto& [v, val] : top.pre) {
                    var_pre_stamp[static_cast<std::size_t>(v)] = stamp;
                    var_pre_val[static_cast<std::size_t>(v)] = val;
                }
            }
            for (const auto& [v, val] : top.pre) {
                const int bi = var_to_black_[static_cast<std::size_t>(v)];
                if (bi >= 0) {
                    op_bpre_bidx_.push_back(bi);
                    op_bpre_val_.push_back(val);
                } else {
                    op_rpre_atoms_.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + val);
                }
            }
            for (const auto& [v, new_val] : top.eff) {
                const int bi = var_to_black_[static_cast<std::size_t>(v)];
                if (bi >= 0) {
                    op_beff_bidx_.push_back(bi);
                    op_beff_val_.push_back(new_val);
                } else {
                    op_reff_atoms_.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + new_val);
                }
            }

            // Sort black preconditions by ascending topological rank (roots repaired first!)
            const int bpb = op_bpre_offsets_[static_cast<std::size_t>(op_id)];
            const int bpe = static_cast<int>(op_bpre_bidx_.size());
            if (bpe - bpb > 1) {
                for (int i = bpb + 1; i < bpe; ++i) {
                    const int kb = op_bpre_bidx_[static_cast<std::size_t>(i)];
                    const int kv = op_bpre_val_[static_cast<std::size_t>(i)];
                    int j = i - 1;
                    while (j >= bpb && op_bpre_bidx_[static_cast<std::size_t>(j)] > kb) {
                        op_bpre_bidx_[static_cast<std::size_t>(j + 1)] = op_bpre_bidx_[static_cast<std::size_t>(j)];
                        op_bpre_val_[static_cast<std::size_t>(j + 1)] = op_bpre_val_[static_cast<std::size_t>(j)];
                        --j;
                    }
                    op_bpre_bidx_[static_cast<std::size_t>(j + 1)] = kb;
                    op_bpre_val_[static_cast<std::size_t>(j + 1)] = kv;
                }
            }

            const auto& raw_op = task_.operators[static_cast<std::size_t>(op_id)];
            if (!enable_v24_rb_) {
                // Legacy path: unconditionally dump red-variable conditional effects into op_reff_atoms_
                for (const auto& ce : raw_op.cond_effects) {
                    for (int f : ce.adds) {
                        if (f >= 0 && f < n_base) {
                            const int v = fdr_.fact_to_var(f);
                            if (var_to_black_[static_cast<std::size_t>(v)] < 0) {
                                op_reff_atoms_.push_back(var_atom_offset_[static_cast<std::size_t>(v)] +
                                                         fdr_.fact_to_val(f));
                            }
                        }
                    }
                    for (int f : ce.dels) {
                        if (f >= 0 && f < n_base) {
                            const int v = fdr_.fact_to_var(f);
                            if (var_to_black_[static_cast<std::size_t>(v)] < 0) {
                                const int nv = fdr_.var_none_val(v);
                                if (var_domain_size_[static_cast<std::size_t>(v)] == 2) {
                                    op_reff_atoms_.push_back(var_atom_offset_[static_cast<std::size_t>(v)] +
                                                             (1 - fdr_.fact_to_val(f)));
                                } else if (nv >= 0) {
                                    op_reff_atoms_.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + nv);
                                }
                            }
                        }
                    }
                }
            } else if (!raw_op.cond_effects.empty()) {
                // v24 path: compile compact Red-CE and Black-CE descriptors (keeping op_reff_atoms_ unconditional)
                for (const auto& ce : raw_op.cond_effects) {
                    ++ce_stamp;
                    tmp_rcond.clear();
                    tmp_rcond_neg.clear();
                    tmp_bcond.clear();
                    tmp_bcond_neg.clear();
                    bool ce_sat = true;

                    for (int f : ce.pos_cond) {
                        if (f < 0 || f >= n_base) continue;
                        const int u = fdr_.fact_to_var(f);
                        const std::size_t uu = static_cast<std::size_t>(u);
                        const int val = fdr_.fact_to_val(f);
                        if (var_pre_stamp[uu] == stamp && var_pre_val[uu] != val) {
                            ce_sat = false;
                            break;
                        }
                        if (ce_cond_stamp[uu] != ce_stamp) {
                            ce_cond_stamp[uu] = ce_stamp;
                            ce_cond_val[uu] = val;
                            if (var_pre_stamp[uu] != stamp) {
                                const int bi = var_to_black_[uu];
                                if (bi >= 0) tmp_bcond.emplace_back(bi, val);
                                else tmp_rcond.push_back(var_atom_offset_[uu] + val);
                            }
                        } else if (ce_cond_val[uu] != val) {
                            ce_sat = false;
                            break;
                        }
                    }
                    if (!ce_sat) continue;

                    for (int f : ce.neg_cond) {
                        if (f < 0 || f >= n_base) continue;
                        const int u = fdr_.fact_to_var(f);
                        const std::size_t uu = static_cast<std::size_t>(u);
                        const int val = fdr_.fact_to_val(f);
                        const int dsu = var_domain_size_[uu];
                        if (dsu == 2) {
                            const int req = 1 - val;
                            if (var_pre_stamp[uu] == stamp && var_pre_val[uu] != req) {
                                ce_sat = false;
                                break;
                            }
                            if (ce_cond_stamp[uu] != ce_stamp) {
                                ce_cond_stamp[uu] = ce_stamp;
                                ce_cond_val[uu] = req;
                                if (var_pre_stamp[uu] != stamp) {
                                    const int bi = var_to_black_[uu];
                                    if (bi >= 0) tmp_bcond.emplace_back(bi, req);
                                    else tmp_rcond.push_back(var_atom_offset_[uu] + req);
                                }
                            } else if (ce_cond_val[uu] != req) {
                                ce_sat = false;
                                break;
                            }
                        } else {
                            if ((var_pre_stamp[uu] == stamp && var_pre_val[uu] == val) ||
                                (ce_cond_stamp[uu] == ce_stamp && ce_cond_val[uu] == val)) {
                                ce_sat = false;
                                break;
                            }
                            if (var_pre_stamp[uu] != stamp && ce_cond_stamp[uu] != ce_stamp) {
                                const int bi = var_to_black_[uu];
                                if (bi >= 0) tmp_bcond_neg.emplace_back(bi, val);
                                else tmp_rcond_neg.emplace_back(u, val);
                            }
                        }
                    }
                    if (!ce_sat) continue;

                    for (int nf : raw_op.neg_pre) {
                        if (nf < 0 || nf >= n_base) continue;
                        const int u = fdr_.fact_to_var(nf);
                        const std::size_t uu = static_cast<std::size_t>(u);
                        if (var_domain_size_[uu] > 2 &&
                            ce_cond_stamp[uu] == ce_stamp &&
                            ce_cond_val[uu] == fdr_.fact_to_val(nf)) {
                            ce_sat = false;
                            break;
                        }
                    }
                    if (!ce_sat) continue;

                    // Deduplicate condition lists
                    std::sort(tmp_rcond.begin(), tmp_rcond.end());
                    tmp_rcond.erase(std::unique(tmp_rcond.begin(), tmp_rcond.end()), tmp_rcond.end());
                    std::sort(tmp_rcond_neg.begin(), tmp_rcond_neg.end());
                    tmp_rcond_neg.erase(std::unique(tmp_rcond_neg.begin(), tmp_rcond_neg.end()),
                                        tmp_rcond_neg.end());
                    std::sort(tmp_bcond.begin(), tmp_bcond.end());
                    tmp_bcond.erase(std::unique(tmp_bcond.begin(), tmp_bcond.end()), tmp_bcond.end());
                    std::sort(tmp_bcond_neg.begin(), tmp_bcond_neg.end());
                    tmp_bcond_neg.erase(std::unique(tmp_bcond_neg.begin(), tmp_bcond_neg.end()),
                                        tmp_bcond_neg.end());

                    // Partition ce effects into Red-CE adds and deterministic Black-CE transitions
                    tmp_radds.clear();
                    tmp_ce_bvars.clear();
                    ++red_add_stamp;
                    for (int f : ce.adds) {
                        if (f < 0 || f >= n_base) continue;
                        const int v = fdr_.fact_to_var(f);
                        const std::size_t uv = static_cast<std::size_t>(v);
                        const int val = fdr_.fact_to_val(f);
                        const int bi = var_to_black_[uv];
                        if (bi < 0) {
                            red_add_var_stamp[uv] = red_add_stamp;
                            tmp_radds.push_back(var_atom_offset_[uv] + val);
                        } else {
                            if (ce_touch_stamp[uv] != ce_stamp) {
                                ce_touch_stamp[uv] = ce_stamp;
                                ce_add_cnt[uv] = 1;
                                ce_add_val[uv] = val;
                                ce_del_cnt[uv] = 0;
                                ce_del_val[uv] = -1;
                                tmp_ce_bvars.push_back(v);
                            } else if (ce_add_cnt[uv] == 0) {
                                ce_add_cnt[uv] = 1;
                                ce_add_val[uv] = val;
                            } else if (ce_add_val[uv] != val) {
                                ++ce_add_cnt[uv];
                            }
                        }
                    }
                    for (int f : ce.dels) {
                        if (f < 0 || f >= n_base) continue;
                        const int v = fdr_.fact_to_var(f);
                        const std::size_t uv = static_cast<std::size_t>(v);
                        const int val = fdr_.fact_to_val(f);
                        const int bi = var_to_black_[uv];
                        if (bi < 0) {
                            if (red_add_var_stamp[uv] == red_add_stamp) continue; // Add-after-delete wins
                            const int nv = fdr_.var_none_val(v);
                            if (var_domain_size_[uv] == 2) {
                                tmp_radds.push_back(var_atom_offset_[uv] + (1 - val));
                            } else if (nv >= 0) {
                                tmp_radds.push_back(var_atom_offset_[uv] + nv);
                            }
                        } else {
                            if (ce_touch_stamp[uv] != ce_stamp) {
                                ce_touch_stamp[uv] = ce_stamp;
                                ce_add_cnt[uv] = 0;
                                ce_add_val[uv] = -1;
                                ce_del_cnt[uv] = 1;
                                ce_del_val[uv] = val;
                                tmp_ce_bvars.push_back(v);
                            } else if (ce_del_cnt[uv] == 0) {
                                ce_del_cnt[uv] = 1;
                                ce_del_val[uv] = val;
                            } else if (ce_del_val[uv] != val) {
                                ++ce_del_cnt[uv];
                            }
                        }
                    }

                    // Emit Red-CE descriptor if this CE has any red effects
                    if (!tmp_radds.empty()) {
                        std::sort(tmp_radds.begin(), tmp_radds.end());
                        tmp_radds.erase(std::unique(tmp_radds.begin(), tmp_radds.end()), tmp_radds.end());
                        rce_rcond_atoms_.insert(rce_rcond_atoms_.end(), tmp_rcond.begin(), tmp_rcond.end());
                        rce_rcond_offsets_.push_back(static_cast<int>(rce_rcond_atoms_.size()));
                        for (const auto& [rv, rforb] : tmp_rcond_neg) {
                            rce_rcond_neg_var_.push_back(rv);
                            rce_rcond_neg_val_.push_back(rforb);
                        }
                        rce_rcond_neg_offsets_.push_back(static_cast<int>(rce_rcond_neg_var_.size()));
                        for (const auto& [bj, bval] : tmp_bcond) {
                            rce_bcond_bidx_.push_back(bj);
                            rce_bcond_val_.push_back(bval);
                        }
                        rce_bcond_offsets_.push_back(static_cast<int>(rce_bcond_bidx_.size()));
                        for (const auto& [bj, bforb] : tmp_bcond_neg) {
                            rce_bcond_neg_bidx_.push_back(bj);
                            rce_bcond_neg_val_.push_back(bforb);
                        }
                        rce_bcond_neg_offsets_.push_back(static_cast<int>(rce_bcond_neg_bidx_.size()));
                        rce_radd_atoms_.insert(rce_radd_atoms_.end(), tmp_radds.begin(), tmp_radds.end());
                        rce_radd_offsets_.push_back(static_cast<int>(rce_radd_atoms_.size()));
                        has_red_ces_ = true;
                    }

                    // Emit deterministic Black-CE descriptors (one per modified black variable)
                    for (int v : tmp_ce_bvars) {
                        const std::size_t uv = static_cast<std::size_t>(v);
                        const int bi = var_to_black_[uv];
                        int src = -1;
                        if (ce_cond_stamp[uv] == ce_stamp) src = ce_cond_val[uv];
                        else if (var_pre_stamp[uv] == stamp) src = var_pre_val[uv];

                        int dst = -1;
                        bool implicit_src = false;
                        if (ce_add_cnt[uv] == 1) {
                            dst = ce_add_val[uv];
                            if (src >= 0 && src == dst) continue;
                        } else if (ce_add_cnt[uv] == 0 && ce_del_cnt[uv] == 1) {
                            const int ds = var_domain_size_[uv];
                            const int nv = fdr_.var_none_val(v);
                            const int dval = ce_del_val[uv];
                            if (ds == 2) {
                                dst = 1 - dval;
                                if (src >= 0 && src == dst) continue;
                            } else {
                                if (src >= 0) {
                                    if (src != dval) continue;
                                    dst = nv;
                                } else {
                                    bool dval_forb = false;
                                    for (int nf : ce.neg_cond) {
                                        if (nf >= 0 && nf < n_base &&
                                            fdr_.fact_to_var(nf) == v && fdr_.fact_to_val(nf) == dval) {
                                            dval_forb = true;
                                            break;
                                        }
                                    }
                                    for (int nf : raw_op.neg_pre) {
                                        if (nf >= 0 && nf < n_base &&
                                            fdr_.fact_to_var(nf) == v && fdr_.fact_to_val(nf) == dval) {
                                            dval_forb = true;
                                            break;
                                        }
                                    }
                                    if (dval_forb) continue;
                                    src = dval;
                                    dst = nv;
                                    implicit_src = true;
                                }
                            }
                        } else {
                            continue;
                        }

                        const int bce_id = static_cast<int>(bce_bidx_.size());
                        bce_bidx_.push_back(bi);
                        bce_src_.push_back(src);
                        bce_dst_.push_back(dst);

                        bce_rcond_atoms_.insert(bce_rcond_atoms_.end(), tmp_rcond.begin(), tmp_rcond.end());
                        bce_rcond_offsets_.push_back(static_cast<int>(bce_rcond_atoms_.size()));
                        for (const auto& [rv, rforb] : tmp_rcond_neg) {
                            bce_rcond_neg_var_.push_back(rv);
                            bce_rcond_neg_val_.push_back(rforb);
                        }
                        bce_rcond_neg_offsets_.push_back(static_cast<int>(bce_rcond_neg_var_.size()));

                        const int bcb_start = static_cast<int>(bce_bcond_bidx_.size());
                        bool inserted_imp = !implicit_src;
                        for (const auto& [bj, bval] : tmp_bcond) {
                            if (!inserted_imp && bj > bi) {
                                bce_bcond_bidx_.push_back(bi);
                                bce_bcond_val_.push_back(src);
                                inserted_imp = true;
                            }
                            if (bj == bi && implicit_src) inserted_imp = true;
                            bce_bcond_bidx_.push_back(bj);
                            bce_bcond_val_.push_back(bval);
                        }
                        if (!inserted_imp) {
                            bce_bcond_bidx_.push_back(bi);
                            bce_bcond_val_.push_back(src);
                        }
                        const int bcb_end = static_cast<int>(bce_bcond_bidx_.size());
                        bce_bcond_offsets_.push_back(bcb_end);

                        bool has_self_neg = false;
                        int other_bcond = 0;
                        for (int pi = bpb; pi < bpe; ++pi) {
                            if (op_bpre_bidx_[static_cast<std::size_t>(pi)] != bi) ++other_bcond;
                        }
                        for (int pi = bcb_start; pi < bcb_end; ++pi) {
                            if (bce_bcond_bidx_[static_cast<std::size_t>(pi)] != bi) ++other_bcond;
                        }
                        for (const auto& [bj, bforb] : tmp_bcond_neg) {
                            if (implicit_src && bj == bi) continue; // Concrete src already checked
                            bce_bcond_neg_bidx_.push_back(bj);
                            bce_bcond_neg_val_.push_back(bforb);
                            ++other_bcond;
                            if (bj == bi) has_self_neg = true;
                        }
                        bce_bcond_neg_offsets_.push_back(static_cast<int>(bce_bcond_neg_bidx_.size()));

                        has_black_ces_ = true;
                        black_has_ce_[static_cast<std::size_t>(bi)] = 1;

                        const std::uint8_t hob = (other_bcond > 0) ? 1U : 0U;
                        const int base = dtg_node_offset_[static_cast<std::size_t>(bi)];
                        if (src >= 0) {
                            if (src != dst) {
                                ++dtg_deg[static_cast<std::size_t>(base + src)];
                                ++total_dtg_edges;
                            }
                        } else {
                            wildcard_edges_[static_cast<std::size_t>(bi)].push_back(
                                DtgEdge{dst, op_id, bce_id, hob});
                            if (has_self_neg) {
                                black_has_wild_self_neg_[static_cast<std::size_t>(bi)] = 1;
                            }
                            ++total_dtg_edges;
                        }
                    }
                }
            }

            // Count DTG edges for each unconditional black effect of op_id
            const int beb = op_beff_offsets_[static_cast<std::size_t>(op_id)];
            const int bee = static_cast<int>(op_beff_bidx_.size());
            for (int ei = beb; ei < bee; ++ei) {
                const int bi = op_beff_bidx_[static_cast<std::size_t>(ei)];
                const int dst = op_beff_val_[static_cast<std::size_t>(ei)];
                int src = -1;
                int other_bpre = 0;
                for (int pi = bpb; pi < bpe; ++pi) {
                    if (op_bpre_bidx_[static_cast<std::size_t>(pi)] == bi) {
                        src = op_bpre_val_[static_cast<std::size_t>(pi)];
                    } else {
                        ++other_bpre;
                    }
                }
                const int ds = var_domain_size_[static_cast<std::size_t>(black_vars_[static_cast<std::size_t>(bi)])];
                const int base = dtg_node_offset_[static_cast<std::size_t>(bi)];
                if (src >= 0) {
                    if (src != dst) {
                        ++dtg_deg[static_cast<std::size_t>(base + src)];
                        ++total_dtg_edges;
                    }
                } else if (enable_v24_rb_) {
                    const std::uint8_t hob = (other_bpre > 0) ? 1U : 0U;
                    wildcard_edges_[static_cast<std::size_t>(bi)].push_back(
                        DtgEdge{dst, op_id, -1, hob});
                    ++total_dtg_edges;
                } else {
                    for (int u = 0; u < ds; ++u) {
                        if (u != dst) {
                            ++dtg_deg[static_cast<std::size_t>(base + u)];
                            ++total_dtg_edges;
                        }
                    }
                }
            }
        }
        op_rpre_offsets_[static_cast<std::size_t>(op_id) + 1] = static_cast<int>(op_rpre_atoms_.size());
        op_bpre_offsets_[static_cast<std::size_t>(op_id) + 1] = static_cast<int>(op_bpre_bidx_.size());
        op_reff_offsets_[static_cast<std::size_t>(op_id) + 1] = static_cast<int>(op_reff_atoms_.size());
        op_beff_offsets_[static_cast<std::size_t>(op_id) + 1] = static_cast<int>(op_beff_bidx_.size());
        if (build_v24_ces) {
            op_rce_offsets_[static_cast<std::size_t>(op_id) + 1] =
                static_cast<int>(rce_radd_offsets_.size()) - 1;
            op_bce_offsets_[static_cast<std::size_t>(op_id) + 1] =
                static_cast<int>(bce_bidx_.size());
        }
        if (op_valid_[static_cast<std::size_t>(op_id)]) {
            const bool has_red_eff =
                (op_reff_offsets_[static_cast<std::size_t>(op_id) + 1] >
                 op_reff_offsets_[static_cast<std::size_t>(op_id)]) ||
                (build_v24_ces &&
                 op_rce_offsets_[static_cast<std::size_t>(op_id) + 1] >
                     op_rce_offsets_[static_cast<std::size_t>(op_id)]);
            const bool is_pure_xfer =
                enable_v25_rb_ && any_global_pot_var && potentials_ &&
                potentials_->is_pure_transfer_op(op_id);
            bool mods_goal_black = false;
            bool mods_ni_nongoal = false;
            int ni_res_mods = 0;
            for (int ei = op_beff_offsets_[static_cast<std::size_t>(op_id)];
                 ei < op_beff_offsets_[static_cast<std::size_t>(op_id) + 1]; ++ei) {
                const int bi = op_beff_bidx_[static_cast<std::size_t>(ei)];
                const int v = black_vars_[static_cast<std::size_t>(bi)];
                if (is_goal_var[static_cast<std::size_t>(v)]) {
                    mods_goal_black = true;
                } else if (black_is_non_inv_[static_cast<std::size_t>(bi)] ||
                           (enable_v25_rb_ && !is_pure_xfer &&
                            var_is_global_pot[static_cast<std::size_t>(v)])) {
                    mods_ni_nongoal = true;
                    ++ni_res_mods;
                }
            }
            if (build_v24_ces) {
                for (int ci = op_bce_offsets_[static_cast<std::size_t>(op_id)];
                     ci < op_bce_offsets_[static_cast<std::size_t>(op_id) + 1]; ++ci) {
                    const int bi = bce_bidx_[static_cast<std::size_t>(ci)];
                    const int v = black_vars_[static_cast<std::size_t>(bi)];
                    if (is_goal_var[static_cast<std::size_t>(v)]) {
                        mods_goal_black = true;
                    } else if (black_is_non_inv_[static_cast<std::size_t>(bi)] ||
                               (enable_v25_rb_ && !is_pure_xfer &&
                                var_is_global_pot[static_cast<std::size_t>(v)])) {
                        mods_ni_nongoal = true;
                        ++ni_res_mods;
                    }
                }
            }
            if (enable_v25_rb_ && !is_pure_xfer && any_global_pot_var) {
                for (const auto& [v, _] : top.eff) {
                    if (var_to_black_[static_cast<std::size_t>(v)] < 0 &&
                        !is_goal_var[static_cast<std::size_t>(v)] &&
                        var_is_global_pot[static_cast<std::size_t>(v)]) {
                        ++ni_res_mods;
                    }
                }
            }
            op_modifies_ni_resource_[static_cast<std::size_t>(op_id)] =
                enable_v25_rb_
                    ? static_cast<std::uint8_t>(std::min(ni_res_mods, 8))
                    : (mods_ni_nongoal ? 1U : 0U);
            // Productive ops: produce a red fact, OR modify a goal black variable without burning a
            // non-goal non-invertible resource (pure transport/fuel ops like drive/move are synthesized
            // dynamically by repair_black_var using current fuel/time/clear state!).
            if (has_red_eff || (mods_goal_black && !mods_ni_nongoal)) {
                op_is_productive_[static_cast<std::size_t>(op_id)] = 1U;
            }
        }
    }

    if (build_v24_ces && !has_red_ces_) {
        op_rce_offsets_.clear();
        rce_rcond_offsets_.clear();
        rce_rcond_neg_offsets_.clear();
        rce_bcond_offsets_.clear();
        rce_bcond_neg_offsets_.clear();
        rce_radd_offsets_.clear();
    }
    if (build_v24_ces && !has_black_ces_) {
        op_bce_offsets_.clear();
        bce_rcond_offsets_.clear();
        bce_rcond_neg_offsets_.clear();
        bce_bcond_offsets_.clear();
        bce_bcond_neg_offsets_.clear();
    }

    if (total_dtg_edges == 0 || total_dtg_edges > max_dtg_edges_lim) return;

    // Populate flat CSR dtg_edges_ (explicit src >= 0 edges; wildcards stay compact in wildcard_edges_)
    dtg_edge_offsets_.assign(static_cast<std::size_t>(total_dtg_nodes) + 1, 0);
    for (int i = 0; i < total_dtg_nodes; ++i) {
        dtg_edge_offsets_[static_cast<std::size_t>(i) + 1] =
            dtg_edge_offsets_[static_cast<std::size_t>(i)] + dtg_deg[static_cast<std::size_t>(i)];
    }
    dtg_edges_.resize(static_cast<std::size_t>(dtg_edge_offsets_.back()));
    std::vector<int> dtg_cursor = dtg_edge_offsets_;

    for (int op_id = 0; op_id < num_ops_; ++op_id) {
        if ((op_id & 8191) == 0) {
            guard_.check_periodic();
            if (ctor_expired()) return;
        }
        if (!op_valid_[static_cast<std::size_t>(op_id)]) continue;
        const int bpb = op_bpre_offsets_[static_cast<std::size_t>(op_id)];
        const int bpe = op_bpre_offsets_[static_cast<std::size_t>(op_id) + 1];
        const int beb = op_beff_offsets_[static_cast<std::size_t>(op_id)];
        const int bee = op_beff_offsets_[static_cast<std::size_t>(op_id) + 1];
        for (int ei = beb; ei < bee; ++ei) {
            const int bi = op_beff_bidx_[static_cast<std::size_t>(ei)];
            const int dst = op_beff_val_[static_cast<std::size_t>(ei)];
            int src = -1;
            int other_bpre = 0;
            for (int pi = bpb; pi < bpe; ++pi) {
                if (op_bpre_bidx_[static_cast<std::size_t>(pi)] == bi) {
                    src = op_bpre_val_[static_cast<std::size_t>(pi)];
                } else {
                    ++other_bpre;
                }
            }
            const std::uint8_t hob = (other_bpre > 0) ? 1U : 0U;
            const int ds = var_domain_size_[static_cast<std::size_t>(black_vars_[static_cast<std::size_t>(bi)])];
            const int base = dtg_node_offset_[static_cast<std::size_t>(bi)];
            if (src >= 0) {
                if (src != dst) {
                    const int pos = dtg_cursor[static_cast<std::size_t>(base + src)]++;
                    dtg_edges_[static_cast<std::size_t>(pos)] = DtgEdge{dst, op_id, -1, hob};
                }
            } else if (!enable_v24_rb_) {
                for (int u = 0; u < ds; ++u) {
                    if (u != dst) {
                        const int pos = dtg_cursor[static_cast<std::size_t>(base + u)]++;
                        dtg_edges_[static_cast<std::size_t>(pos)] = DtgEdge{dst, op_id, -1, hob};
                    }
                }
            }
        }
        if (has_black_ces_) {
            const int bcb = op_bce_offsets_[static_cast<std::size_t>(op_id)];
            const int bce = op_bce_offsets_[static_cast<std::size_t>(op_id) + 1];
            for (int ci = bcb; ci < bce; ++ci) {
                const int bi = bce_bidx_[static_cast<std::size_t>(ci)];
                const int src = bce_src_[static_cast<std::size_t>(ci)];
                const int dst = bce_dst_[static_cast<std::size_t>(ci)];
                if (src < 0 || src == dst) continue; // Wildcards already stored in wildcard_edges_[bi]
                int other_bcond = 0;
                for (int pi = bpb; pi < bpe; ++pi) {
                    if (op_bpre_bidx_[static_cast<std::size_t>(pi)] != bi) ++other_bcond;
                }
                for (int pi = bce_bcond_offsets_[static_cast<std::size_t>(ci)];
                     pi < bce_bcond_offsets_[static_cast<std::size_t>(ci) + 1]; ++pi) {
                    if (bce_bcond_bidx_[static_cast<std::size_t>(pi)] != bi) ++other_bcond;
                }
                other_bcond += bce_bcond_neg_offsets_[static_cast<std::size_t>(ci) + 1] -
                               bce_bcond_neg_offsets_[static_cast<std::size_t>(ci)];
                const std::uint8_t hob = (other_bcond > 0) ? 1U : 0U;
                const int base = dtg_node_offset_[static_cast<std::size_t>(bi)];
                const int pos = dtg_cursor[static_cast<std::size_t>(base + src)]++;
                dtg_edges_[static_cast<std::size_t>(pos)] = DtgEdge{dst, op_id, ci, hob};
            }
        }
    }

    auto dtg_edge_cmp = [](const DtgEdge& a, const DtgEdge& b) {
        if (a.dst != b.dst) return a.dst < b.dst;
        if (a.has_other_bpre != b.has_other_bpre) return a.has_other_bpre < b.has_other_bpre;
        const bool a_ce = (a.bce_id >= 0);
        const bool b_ce = (b.bce_id >= 0);
        if (a_ce != b_ce) return a_ce < b_ce;
        if (a.op_id != b.op_id) return a.op_id < b.op_id;
        return a.bce_id < b.bce_id;
    };

    // Sort each DTG node's outgoing edges and wildcard edge lists by (dst, has_other_bpre, is_ce, op_id)
    for (int node = 0; node < total_dtg_nodes; ++node) {
        const int beg = dtg_edge_offsets_[static_cast<std::size_t>(node)];
        const int end = dtg_edge_offsets_[static_cast<std::size_t>(node) + 1];
        if (end - beg > 1) {
            std::sort(dtg_edges_.begin() + beg, dtg_edges_.begin() + end, dtg_edge_cmp);
        }
    }
    for (int bi = 0; bi < num_black; ++bi) {
        auto& wed = wildcard_edges_[static_cast<std::size_t>(bi)];
        if (wed.size() > 1ULL) {
            std::sort(wed.begin(), wed.end(), dtg_edge_cmp);
        }
    }

    // 6. Build full sound FDR-atom RPG (covers unconditional + conditional effects)
    rpg_pre_offsets_.push_back(0);
    rpg_add_offsets_.push_back(0);
    std::vector<int> pre_buf;
    std::vector<int> add_buf;

    const std::size_t rce_cnt = has_red_ces_ ? (rce_radd_offsets_.size() - 1ULL) : 0ULL;
    const std::size_t bce_cnt = has_black_ces_ ? bce_bidx_.size() : 0ULL;
    const bool use_compiled_ce_rpg =
        enable_v25_rb_ && build_v24_ces && (has_red_ces_ || has_black_ces_) &&
        (static_cast<std::size_t>(num_ops_) + rce_cnt + bce_cnt <= max_rpg_ops_lim);
    has_compiled_ce_rpg_ = use_compiled_ce_rpg;

    auto push_rpg_op = [&](int parent_op, std::uint8_t ce_kind, int ce_idx) {
        std::sort(pre_buf.begin(), pre_buf.end());
        pre_buf.erase(std::unique(pre_buf.begin(), pre_buf.end()), pre_buf.end());
        std::sort(add_buf.begin(), add_buf.end());
        add_buf.erase(std::unique(add_buf.begin(), add_buf.end()), add_buf.end());
        if (add_buf.empty()) return;
        const int rid = static_cast<int>(rpg_op_parent_.size());
        rpg_op_parent_.push_back(parent_op);
        if (use_compiled_ce_rpg) {
            rpg_ce_kind_.push_back(ce_kind);
            rpg_ce_idx_.push_back(ce_idx);
        }
        if (pre_buf.empty()) rpg_zero_pre_.push_back(rid);
        rpg_pre_atoms_.insert(rpg_pre_atoms_.end(), pre_buf.begin(), pre_buf.end());
        rpg_pre_offsets_.push_back(static_cast<int>(rpg_pre_atoms_.size()));
        rpg_add_atoms_.insert(rpg_add_atoms_.end(), add_buf.begin(), add_buf.end());
        rpg_add_offsets_.push_back(static_cast<int>(rpg_add_atoms_.size()));
    };

    for (int op_id = 0; op_id < num_ops_; ++op_id) {
        if ((op_id & 4095) == 0) {
            guard_.check_periodic();
            if (ctor_expired()) return;
        }
        const auto& top = temp_ops[static_cast<std::size_t>(op_id)];
        if (!top.valid) continue;
        const auto& op = task_.operators[static_cast<std::size_t>(op_id)];

        pre_buf.clear();
        add_buf.clear();
        for (const auto& [v, val] : top.pre) {
            pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + val);
        }
        for (const auto& [v, new_val] : top.eff) {
            add_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + new_val);
        }
        push_rpg_op(op_id, 0U, -1);

        if (use_compiled_ce_rpg) {
            if (has_red_ces_) {
                const int rcb = op_rce_offsets_[static_cast<std::size_t>(op_id)];
                const int rce = op_rce_offsets_[static_cast<std::size_t>(op_id) + 1];
                for (int cid = rcb; cid < rce; ++cid) {
                    const std::size_t uc = static_cast<std::size_t>(cid);
                    pre_buf.clear();
                    add_buf.clear();
                    for (const auto& [v, val] : top.pre) {
                        pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + val);
                    }
                    for (int i = rce_rcond_offsets_[uc]; i < rce_rcond_offsets_[uc + 1]; ++i) {
                        pre_buf.push_back(rce_rcond_atoms_[static_cast<std::size_t>(i)]);
                    }
                    for (int i = rce_bcond_offsets_[uc]; i < rce_bcond_offsets_[uc + 1]; ++i) {
                        const int bi = rce_bcond_bidx_[static_cast<std::size_t>(i)];
                        const int v = black_vars_[static_cast<std::size_t>(bi)];
                        pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] +
                                          rce_bcond_val_[static_cast<std::size_t>(i)]);
                    }
                    for (int i = rce_radd_offsets_[uc]; i < rce_radd_offsets_[uc + 1]; ++i) {
                        add_buf.push_back(rce_radd_atoms_[static_cast<std::size_t>(i)]);
                    }
                    push_rpg_op(op_id, 1U, cid);
                }
            }
            if (has_black_ces_) {
                const int bcb = op_bce_offsets_[static_cast<std::size_t>(op_id)];
                const int bce = op_bce_offsets_[static_cast<std::size_t>(op_id) + 1];
                for (int cid = bcb; cid < bce; ++cid) {
                    const std::size_t uc = static_cast<std::size_t>(cid);
                    pre_buf.clear();
                    add_buf.clear();
                    for (const auto& [v, val] : top.pre) {
                        pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + val);
                    }
                    for (int i = bce_rcond_offsets_[uc]; i < bce_rcond_offsets_[uc + 1]; ++i) {
                        pre_buf.push_back(bce_rcond_atoms_[static_cast<std::size_t>(i)]);
                    }
                    for (int i = bce_bcond_offsets_[uc]; i < bce_bcond_offsets_[uc + 1]; ++i) {
                        const int bi = bce_bcond_bidx_[static_cast<std::size_t>(i)];
                        const int v = black_vars_[static_cast<std::size_t>(bi)];
                        pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] +
                                          bce_bcond_val_[static_cast<std::size_t>(i)]);
                    }
                    const int bi = bce_bidx_[uc];
                    const int v = black_vars_[static_cast<std::size_t>(bi)];
                    add_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + bce_dst_[uc]);
                    push_rpg_op(op_id, 2U, cid);
                }
            }
        } else {
            for (const auto& ce : op.cond_effects) {
                pre_buf.clear();
                add_buf.clear();
                for (const auto& [v, val] : top.pre) {
                    pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + val);
                }
                for (int f : ce.pos_cond) {
                    if (f >= 0 && f < n_base) {
                        const int v = fdr_.fact_to_var(f);
                        pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + fdr_.fact_to_val(f));
                    }
                }
                for (int f : ce.neg_cond) {
                    if (f >= 0 && f < n_base) {
                        const int v = fdr_.fact_to_var(f);
                        if (var_domain_size_[static_cast<std::size_t>(v)] == 2) {
                            pre_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + (1 - fdr_.fact_to_val(f)));
                        }
                    }
                }
                for (int f : ce.adds) {
                    if (f >= 0 && f < n_base) {
                        const int v = fdr_.fact_to_var(f);
                        add_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + fdr_.fact_to_val(f));
                    }
                }
                for (int f : ce.dels) {
                    if (f >= 0 && f < n_base) {
                        const int v = fdr_.fact_to_var(f);
                        const int nv = fdr_.var_none_val(v);
                        if (var_domain_size_[static_cast<std::size_t>(v)] == 2) {
                            add_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + (1 - fdr_.fact_to_val(f)));
                        } else if (nv >= 0) {
                            add_buf.push_back(var_atom_offset_[static_cast<std::size_t>(v)] + nv);
                        }
                    }
                }
                push_rpg_op(op_id, 0U, -1);
            }
        }
    }

    const int num_rops = static_cast<int>(rpg_op_parent_.size());
    atom_to_rpg_offsets_.assign(static_cast<std::size_t>(total_atoms_) + 1, 0);
    for (int r = 0; r < num_rops; ++r) {
        for (int i = rpg_pre_offsets_[static_cast<std::size_t>(r)];
             i < rpg_pre_offsets_[static_cast<std::size_t>(r) + 1]; ++i) {
            ++atom_to_rpg_offsets_[static_cast<std::size_t>(rpg_pre_atoms_[static_cast<std::size_t>(i)]) + 1];
        }
    }
    for (int a = 0; a < total_atoms_; ++a) {
        atom_to_rpg_offsets_[static_cast<std::size_t>(a) + 1] +=
            atom_to_rpg_offsets_[static_cast<std::size_t>(a)];
    }
    atom_to_rpg_data_.resize(static_cast<std::size_t>(atom_to_rpg_offsets_.back()));
    std::vector<int> a_cursor = atom_to_rpg_offsets_;
    for (int r = 0; r < num_rops; ++r) {
        for (int i = rpg_pre_offsets_[static_cast<std::size_t>(r)];
             i < rpg_pre_offsets_[static_cast<std::size_t>(r) + 1]; ++i) {
            const int a = rpg_pre_atoms_[static_cast<std::size_t>(i)];
            atom_to_rpg_data_[static_cast<std::size_t>(a_cursor[static_cast<std::size_t>(a)]++)] = r;
        }
    }

    // 7. Precompute non-invertible DAG structures, (carrier, monotone_resource) pairs,
    //    resource-aware repair metadata, and descending-rank black goal order.
    non_inv_black_indices_.clear();
    black_dag_longest_.assign(static_cast<std::size_t>(num_black), {});
    black_coupled_res_.assign(static_cast<std::size_t>(num_black), -1);
    black_has_ni_cost_.assign(static_cast<std::size_t>(num_black), 0);
    carrier_res_pairs_.clear();

    for (int bi = 0; bi < num_black; ++bi) {
        if (!black_is_non_inv_[static_cast<std::size_t>(bi)]) continue;
        non_inv_black_indices_.push_back(bi);
        const int v = black_vars_[static_cast<std::size_t>(bi)];
        const int ds = var_domain_size_[static_cast<std::size_t>(v)];
        if (ds >= 2 && ds <= 512) {
            const auto& dtg = fdr_.var_dtg(v);
            std::vector<int> indeg(static_cast<std::size_t>(ds), 0);
            bool has_self_loop = false;
            int ecnt = 0;
            for (int u = 0; u < ds; ++u) {
                for (int w : dtg[static_cast<std::size_t>(u)]) {
                    if (w == u) {
                        has_self_loop = true;
                        break;
                    }
                    ++indeg[static_cast<std::size_t>(w)];
                    ++ecnt;
                }
                if (has_self_loop) break;
            }
            if (!has_self_loop && ecnt > 0) {
                std::vector<int> topo;
                topo.reserve(static_cast<std::size_t>(ds));
                for (int u = 0; u < ds; ++u) {
                    if (indeg[static_cast<std::size_t>(u)] == 0) topo.push_back(u);
                }
                for (std::size_t qi = 0; qi < topo.size(); ++qi) {
                    const int u = topo[qi];
                    for (int w : dtg[static_cast<std::size_t>(u)]) {
                        if (--indeg[static_cast<std::size_t>(w)] == 0) topo.push_back(w);
                    }
                }
                if (static_cast<int>(topo.size()) == ds) {
                    std::vector<int> longest(static_cast<std::size_t>(ds), 0);
                    for (int i = ds - 1; i >= 0; --i) {
                        const int u = topo[static_cast<std::size_t>(i)];
                        int best = 0;
                        for (int w : dtg[static_cast<std::size_t>(u)]) {
                            best = std::max(best, 1 + longest[static_cast<std::size_t>(w)]);
                        }
                        longest[static_cast<std::size_t>(u)] = best;
                    }
                    black_dag_longest_[static_cast<std::size_t>(bi)] = std::move(longest);
                }
            }
        }
    }

    // v25: Compute decreasing-direction potential height rankings for black global-potential
    // variables and map transfer operators to their donor black index so repair_black_var()
    // prefers maximum-surplus donors (avoiding donors at height <= 1).
    black_pot_height_.assign(static_cast<std::size_t>(num_black), {});
    op_xfer_donor_bi_.clear();
    if (enable_v25_rb_ && any_global_pot_var && potentials_ && potentials_->is_active()) {
        std::vector<std::vector<std::vector<int>>> dec_adj(static_cast<std::size_t>(num_black));
        for (int bi = 0; bi < num_black; ++bi) {
            if (!black_is_global_pot_[static_cast<std::size_t>(bi)]) continue;
            const int ds = var_domain_size_[static_cast<std::size_t>(black_vars_[static_cast<std::size_t>(bi)])];
            if (ds >= 2 && ds <= 512) {
                dec_adj[static_cast<std::size_t>(bi)].resize(static_cast<std::size_t>(ds));
            }
        }
        for (int op_id = 0; op_id < num_ops_; ++op_id) {
            if (!op_valid_[static_cast<std::size_t>(op_id)]) continue;
            const int beb = op_beff_offsets_[static_cast<std::size_t>(op_id)];
            const int bee = op_beff_offsets_[static_cast<std::size_t>(op_id) + 1];
            if (beb >= bee) continue;
            const bool is_pt = potentials_->is_pure_transfer_op(op_id);
            const int pt_dst_v = is_pt ? potentials_->pure_transfer_dst_var(op_id) : -1;
            const int bpb = op_bpre_offsets_[static_cast<std::size_t>(op_id)];
            const int bpe = op_bpre_offsets_[static_cast<std::size_t>(op_id) + 1];
            for (int ei = beb; ei < bee; ++ei) {
                const int bi = op_beff_bidx_[static_cast<std::size_t>(ei)];
                if (!black_is_global_pot_[static_cast<std::size_t>(bi)]) continue;
                auto& adj = dec_adj[static_cast<std::size_t>(bi)];
                if (adj.empty()) continue;
                const int dst = op_beff_val_[static_cast<std::size_t>(ei)];
                int src = -1;
                for (int pi = bpb; pi < bpe; ++pi) {
                    if (op_bpre_bidx_[static_cast<std::size_t>(pi)] == bi) {
                        src = op_bpre_val_[static_cast<std::size_t>(pi)];
                        break;
                    }
                }
                if (src < 0 || src == dst) continue;
                if (is_pt && black_vars_[static_cast<std::size_t>(bi)] == pt_dst_v) {
                    // Recipient transitions upward (src -> dst): decreasing edge is dst -> src
                    adj[static_cast<std::size_t>(dst)].push_back(src);
                } else {
                    // Donor or non-transfer consumer transitions downward: decreasing edge is src -> dst
                    adj[static_cast<std::size_t>(src)].push_back(dst);
                }
            }
        }
        for (int bi = 0; bi < num_black; ++bi) {
            auto& adj = dec_adj[static_cast<std::size_t>(bi)];
            if (adj.empty()) continue;
            const int ds = static_cast<int>(adj.size());
            std::vector<int> indeg(static_cast<std::size_t>(ds), 0);
            int ecnt = 0;
            for (int u = 0; u < ds; ++u) {
                auto& out = adj[static_cast<std::size_t>(u)];
                std::sort(out.begin(), out.end());
                out.erase(std::unique(out.begin(), out.end()), out.end());
                for (int w : out) {
                    ++indeg[static_cast<std::size_t>(w)];
                    ++ecnt;
                }
            }
            if (ecnt == 0) continue;
            std::vector<int> topo;
            topo.reserve(static_cast<std::size_t>(ds));
            for (int u = 0; u < ds; ++u) {
                if (indeg[static_cast<std::size_t>(u)] == 0) topo.push_back(u);
            }
            for (std::size_t qi = 0; qi < topo.size(); ++qi) {
                for (int w : adj[static_cast<std::size_t>(topo[qi])]) {
                    if (--indeg[static_cast<std::size_t>(w)] == 0) topo.push_back(w);
                }
            }
            if (static_cast<int>(topo.size()) == ds) {
                std::vector<int> height(static_cast<std::size_t>(ds), 0);
                for (int i = ds - 1; i >= 0; --i) {
                    const int u = topo[static_cast<std::size_t>(i)];
                    int best = 0;
                    for (int w : adj[static_cast<std::size_t>(u)]) {
                        best = std::max(best, 1 + height[static_cast<std::size_t>(w)]);
                    }
                    height[static_cast<std::size_t>(u)] = best;
                }
                black_pot_height_[static_cast<std::size_t>(bi)] = std::move(height);
            }
        }

        op_xfer_donor_bi_.assign(static_cast<std::size_t>(num_ops_), static_cast<std::int16_t>(-1));
        bool any_xfer_donor = false;
        for (int op_id = 0; op_id < num_ops_; ++op_id) {
            if (!op_valid_[static_cast<std::size_t>(op_id)]) continue;
            const int beb = op_beff_offsets_[static_cast<std::size_t>(op_id)];
            const int bee = op_beff_offsets_[static_cast<std::size_t>(op_id) + 1];
            if (bee - beb < 2) continue;
            if (potentials_->is_pure_transfer_op(op_id)) {
                const int pt_dst_v = potentials_->pure_transfer_dst_var(op_id);
                for (int ei = beb; ei < bee; ++ei) {
                    const int bj = op_beff_bidx_[static_cast<std::size_t>(ei)];
                    if (black_is_global_pot_[static_cast<std::size_t>(bj)] &&
                        black_vars_[static_cast<std::size_t>(bj)] != pt_dst_v) {
                        op_xfer_donor_bi_[static_cast<std::size_t>(op_id)] = static_cast<std::int16_t>(bj);
                        any_xfer_donor = true;
                        break;
                    }
                }
            } else {
                // Also recognize non-pure transfers that decrement one black global-pot var
                // while incrementing another black global-pot var.
                const int bpb = op_bpre_offsets_[static_cast<std::size_t>(op_id)];
                const int bpe = op_bpre_offsets_[static_cast<std::size_t>(op_id) + 1];
                int inc_cnt = 0;
                int dec_cnt = 0;
                int dec_bi = -1;
                for (int ei = beb; ei < bee; ++ei) {
                    const int bj = op_beff_bidx_[static_cast<std::size_t>(ei)];
                    if (!black_is_global_pot_[static_cast<std::size_t>(bj)]) continue;
                    const auto& hvec = black_pot_height_[static_cast<std::size_t>(bj)];
                    if (hvec.empty()) continue;
                    const int dst = op_beff_val_[static_cast<std::size_t>(ei)];
                    int src = -1;
                    for (int pi = bpb; pi < bpe; ++pi) {
                        if (op_bpre_bidx_[static_cast<std::size_t>(pi)] == bj) {
                            src = op_bpre_val_[static_cast<std::size_t>(pi)];
                            break;
                        }
                    }
                    if (src < 0 || src == dst) continue;
                    const int hs = hvec[static_cast<std::size_t>(src)];
                    const int hd = hvec[static_cast<std::size_t>(dst)];
                    if (hd > hs) {
                        ++inc_cnt;
                    } else if (hd < hs) {
                        ++dec_cnt;
                        dec_bi = bj;
                    }
                }
                if (inc_cnt == 1 && dec_cnt == 1 && dec_bi >= 0) {
                    op_xfer_donor_bi_[static_cast<std::size_t>(op_id)] = static_cast<std::int16_t>(dec_bi);
                    any_xfer_donor = true;
                }
            }
        }
        if (!any_xfer_donor) {
            op_xfer_donor_bi_.clear();
        }
    }

    // Detect (carrier bi, acyclic non-invertible resource ri) co-effected black pairs
    // and enable resource-aware Dijkstra weights for carriers coupled with global-potential resources.
    if (!non_inv_black_indices_.empty() || (enable_v25_rb_ && any_global_pot_var)) {
        std::vector<int> res_hits(static_cast<std::size_t>(num_black), 0);
        for (int bi = 0; bi < num_black; ++bi) {
            const int v = black_vars_[static_cast<std::size_t>(bi)];
            const int ds = var_domain_size_[static_cast<std::size_t>(v)];
            const int node_beg = dtg_node_offset_[static_cast<std::size_t>(bi)];
            const int edge_beg = dtg_edge_offsets_[static_cast<std::size_t>(node_beg)];
            const int edge_end = dtg_edge_offsets_[static_cast<std::size_t>(node_beg + ds)];

            bool any_ni_edge = false;
            bool any_free_edge = false;
            bool any_donor_edge = false;
            int min_ni_w = std::numeric_limits<int>::max();
            int max_ni_w = 0;
            int best_ri = -1;
            int best_ri_hits = 0;
            std::vector<int> touched_ris;

            auto scan_edge_op = [&](int op_id) {
                const int w = static_cast<int>(op_modifies_ni_resource_[static_cast<std::size_t>(op_id)]);
                if (w > 0) {
                    any_ni_edge = true;
                    min_ni_w = std::min(min_ni_w, w);
                    max_ni_w = std::max(max_ni_w, w);
                } else {
                    any_free_edge = true;
                }
                if (!op_xfer_donor_bi_.empty()) {
                    const int dbi = static_cast<int>(op_xfer_donor_bi_[static_cast<std::size_t>(op_id)]);
                    if (dbi >= 0 && dbi != bi) any_donor_edge = true;
                }
                if (!non_inv_black_indices_.empty()) {
                    const int beb = op_beff_offsets_[static_cast<std::size_t>(op_id)];
                    const int bee = op_beff_offsets_[static_cast<std::size_t>(op_id) + 1];
                    for (int k = beb; k < bee; ++k) {
                        const int ri = op_beff_bidx_[static_cast<std::size_t>(k)];
                        if (ri == bi || black_dag_longest_[static_cast<std::size_t>(ri)].empty()) continue;
                        if (res_hits[static_cast<std::size_t>(ri)] == 0) touched_ris.push_back(ri);
                        const int h = ++res_hits[static_cast<std::size_t>(ri)];
                        if (h > best_ri_hits) {
                            best_ri_hits = h;
                            best_ri = ri;
                        }
                    }
                }
            };
            for (int ei = edge_beg; ei < edge_end; ++ei) {
                scan_edge_op(dtg_edges_[static_cast<std::size_t>(ei)].op_id);
            }
            for (const DtgEdge& we : wildcard_edges_[static_cast<std::size_t>(bi)]) {
                scan_edge_op(we.op_id);
            }
            for (int ri : touched_ris) res_hits[static_cast<std::size_t>(ri)] = 0;

            if (best_ri >= 0) {
                black_coupled_res_[static_cast<std::size_t>(bi)] = best_ri;
                black_has_ni_cost_[static_cast<std::size_t>(bi)] = 1;
                if (!black_is_non_inv_[static_cast<std::size_t>(bi)] && ds >= 2 && ds <= 128 &&
                    touched_ris.size() == 1ULL &&
                    !black_has_ce_[static_cast<std::size_t>(bi)] &&
                    !black_has_ce_[static_cast<std::size_t>(best_ri)]) {
                    carrier_res_pairs_.push_back(CarrierResPair{bi, best_ri});
                }
            } else if ((enable_v25_rb_ && black_is_global_pot_[static_cast<std::size_t>(bi)] && any_donor_edge) ||
                       (any_ni_edge &&
                        (any_free_edge ||
                         (enable_v25_rb_ &&
                          (max_ni_w > min_ni_w ||
                           (!var_is_global_pot[static_cast<std::size_t>(v)] &&
                            coeffect_with_global_pot[static_cast<std::size_t>(v)])))))) {
                black_has_ni_cost_[static_cast<std::size_t>(bi)] = 1;
            }
        }
    }

    // Capacity-coupled release guidance (v0.26): tracks per-slot red capacity release facts
    // so delete relaxation cannot double-reclaim a shared resource slot for free.
    // Gated by a strict structural capacity-reclaim discriminator:
    //   (a) zero-cost pure capacity-reclaim operator (has_action_costs && cost == 0.0), OR
    //   (b) non-goal binary red release fact with >= 2 distinct release facts sharing the
    //       identical black transition (bi, b_src -> b_dst) (shared multi-item pool capacity,
    //       cleanly excluding single-container reversible chains).
    if (enable_v26_heur_ && enable_v23_rb_) {
        struct CapReleaseCand {
            int bi = -1;
            int b_src = -1;
            int b_dst = -1;
            int rel_atom = -1;
            int op_id = -1;
            bool is_zero_cost = false;
        };
        std::vector<CapReleaseCand> cands;
        for (int op_id = 0; op_id < num_ops_; ++op_id) {
            if (!op_valid_[static_cast<std::size_t>(op_id)]) continue;
            const int beb = op_beff_offsets_[static_cast<std::size_t>(op_id)];
            const int bee = op_beff_offsets_[static_cast<std::size_t>(op_id) + 1];
            if (bee - beb != 1) continue;
            const int bi = op_beff_bidx_[static_cast<std::size_t>(beb)];
            if (black_is_non_inv_[static_cast<std::size_t>(bi)]) continue;
            if (var_domain_size_[static_cast<std::size_t>(black_vars_[static_cast<std::size_t>(bi)])] < 3) {
                continue;
            }
            const int bpb = op_bpre_offsets_[static_cast<std::size_t>(op_id)];
            const int bpe = op_bpre_offsets_[static_cast<std::size_t>(op_id) + 1];
            int b_src = -1;
            for (int pi = bpb; pi < bpe; ++pi) {
                if (op_bpre_bidx_[static_cast<std::size_t>(pi)] == bi) {
                    b_src = op_bpre_val_[static_cast<std::size_t>(pi)];
                    break;
                }
            }
            const int b_dst = op_beff_val_[static_cast<std::size_t>(beb)];
            if (b_src < 0 || b_src == b_dst) continue;
            if (!task_.operators[static_cast<std::size_t>(op_id)].cond_effects.empty()) continue;

            const auto& top = temp_ops[static_cast<std::size_t>(op_id)];
            int rel_atom = -1;
            int rel_cnt = 0;
            bool adds_pos_red = false;
            for (const auto& [v, new_val] : top.eff) {
                if (var_to_black_[static_cast<std::size_t>(v)] >= 0) continue;
                if (fdr_.var_fact(v, new_val) >= 0) {
                    adds_pos_red = true;
                    break;
                }
                if (var_domain_size_[static_cast<std::size_t>(v)] == 2 &&
                    new_val == fdr_.var_none_val(v)) {
                    const int req_val = 1 - new_val;
                    if (fdr_.var_fact(v, req_val) >= 0) {
                        bool has_req = false;
                        for (const auto& [pv, pval] : top.pre) {
                            if (pv == v && pval == req_val) {
                                has_req = true;
                                break;
                            }
                        }
                        if (has_req) {
                            rel_atom = var_atom_offset_[static_cast<std::size_t>(v)] + req_val;
                            ++rel_cnt;
                        }
                    }
                }
            }
            if (!adds_pos_red && rel_cnt == 1 && rel_atom >= 0) {
                const bool zero_cost =
                    task_.has_action_costs &&
                    task_.operators[static_cast<std::size_t>(op_id)].cost == 0.0;
                cands.push_back(CapReleaseCand{bi, b_src, b_dst, rel_atom, op_id, zero_cost});
            }
        }
        if (!cands.empty()) {
            std::sort(cands.begin(), cands.end(),
                      [](const CapReleaseCand& a, const CapReleaseCand& b) {
                          if (a.bi != b.bi) return a.bi < b.bi;
                          if (a.b_src != b.b_src) return a.b_src < b.b_src;
                          if (a.b_dst != b.b_dst) return a.b_dst < b.b_dst;
                          if (a.rel_atom != b.rel_atom) return a.rel_atom < b.rel_atom;
                          return a.op_id < b.op_id;
                      });
            op_release_atom_.assign(static_cast<std::size_t>(num_ops_), -1);
            black_has_release_ops_.assign(static_cast<std::size_t>(num_black), 0);
            std::size_t ci = 0;
            while (ci < cands.size()) {
                std::size_t cj = ci + 1;
                while (cj < cands.size() &&
                       cands[cj].bi == cands[ci].bi &&
                       cands[cj].b_src == cands[ci].b_src &&
                       cands[cj].b_dst == cands[ci].b_dst) {
                    ++cj;
                }
                int distinct_non_goal_rel = 0;
                int last_ng_atom = -1;
                for (std::size_t ck = ci; ck < cj; ++ck) {
                    const int ra = cands[ck].rel_atom;
                    if (!is_goal_atom_[static_cast<std::size_t>(ra)] && ra != last_ng_atom) {
                        ++distinct_non_goal_rel;
                        last_ng_atom = ra;
                    }
                }
                for (std::size_t ck = ci; ck < cj; ++ck) {
                    const auto& c = cands[ck];
                    const bool pass_pool =
                        !is_goal_atom_[static_cast<std::size_t>(c.rel_atom)] &&
                        distinct_non_goal_rel >= 2;
                    if (c.is_zero_cost || pass_pool) {
                        op_release_atom_[static_cast<std::size_t>(c.op_id)] = c.rel_atom;
                        black_has_release_ops_[static_cast<std::size_t>(c.bi)] = 1;
                        has_cap_release_ = true;
                    }
                }
                ci = cj;
            }
        }
        if (has_cap_release_) {
            // Only activate capacity-release guidance on true monotonic/acyclic counter/chain
            // black variables (ds >= 3 and acyclic release-transition subgraph), never cyclic vars.
            has_cap_release_ = false;
            for (int bi = 0; bi < num_black; ++bi) {
                if (!black_has_release_ops_[static_cast<std::size_t>(bi)]) continue;
                const int v = black_vars_[static_cast<std::size_t>(bi)];
                const int ds = var_domain_size_[static_cast<std::size_t>(v)];
                const int base = dtg_node_offset_[static_cast<std::size_t>(bi)];
                std::vector<int> indeg(static_cast<std::size_t>(ds), 0);
                std::vector<std::vector<int>> radj(static_cast<std::size_t>(ds));
                std::vector<int> rel_ops_bi;
                for (int u = 0; u < ds; ++u) {
                    const int eb = dtg_edge_offsets_[static_cast<std::size_t>(base + u)];
                    const int ee = dtg_edge_offsets_[static_cast<std::size_t>(base + u) + 1];
                    for (int ei = eb; ei < ee; ++ei) {
                        const auto& e = dtg_edges_[static_cast<std::size_t>(ei)];
                        if (op_release_atom_[static_cast<std::size_t>(e.op_id)] >= 0) {
                            rel_ops_bi.push_back(e.op_id);
                            radj[static_cast<std::size_t>(u)].push_back(e.dst);
                        }
                    }
                }
                for (int u = 0; u < ds; ++u) {
                    auto& adj = radj[static_cast<std::size_t>(u)];
                    std::sort(adj.begin(), adj.end());
                    adj.erase(std::unique(adj.begin(), adj.end()), adj.end());
                    for (int w : adj) ++indeg[static_cast<std::size_t>(w)];
                }
                std::vector<int> kq;
                kq.reserve(static_cast<std::size_t>(ds));
                for (int u = 0; u < ds; ++u) {
                    if (indeg[static_cast<std::size_t>(u)] == 0) kq.push_back(u);
                }
                for (std::size_t qi = 0; qi < kq.size(); ++qi) {
                    for (int w : radj[static_cast<std::size_t>(kq[qi])]) {
                        if (--indeg[static_cast<std::size_t>(w)] == 0) kq.push_back(w);
                    }
                }
                if (static_cast<int>(kq.size()) < ds) {
                    black_has_release_ops_[static_cast<std::size_t>(bi)] = 0;
                    for (int op_id : rel_ops_bi) {
                        op_release_atom_[static_cast<std::size_t>(op_id)] = -1;
                    }
                } else {
                    has_cap_release_ = true;
                }
            }
        }
        if (!has_cap_release_) {
            op_release_atom_.clear();
            black_has_release_ops_.clear();
        } else {
            red_fact_released_stamp_.assign(static_cast<std::size_t>(total_atoms_), 0);
            rb_release_undo_.reserve(128);
            blocked_cap_black_stamp_.assign(static_cast<std::size_t>(num_black), 0);
            // Mark pure capacity-release ops whose sole red <none> effect is never required as
            // a precondition or goal with productive tag 2U so evaluate() delegates their
            // scheduling to repair_black_var (avoiding stale RPG double-reclaim duplicates).
            for (int op_id = 0; op_id < num_ops_; ++op_id) {
                const std::size_t uop = static_cast<std::size_t>(op_id);
                if (op_release_atom_[uop] < 0 || op_is_productive_[uop] == 0U) continue;
                bool red_eff_needed = false;
                const int reb = op_reff_offsets_[uop];
                const int ree = op_reff_offsets_[uop + 1];
                for (int i = reb; i < ree; ++i) {
                    const int a = op_reff_atoms_[static_cast<std::size_t>(i)];
                    if (a >= 0 && a < total_atoms_ &&
                        atom_is_pre_or_goal[static_cast<std::size_t>(a)] != 0U) {
                        red_eff_needed = true;
                        break;
                    }
                }
                if (!red_eff_needed) {
                    op_is_productive_[uop] = 2U;
                }
            }
        }
    }

    // Order black goals in descending black_rank_ (leaves before roots!)
    black_goal_order_.clear();
    for (std::size_t gi = 0; gi < goal_vars_.size(); ++gi) {
        const int bi = var_to_black_[static_cast<std::size_t>(goal_vars_[gi])];
        if (bi >= 0) black_goal_order_.push_back(static_cast<int>(gi));
    }
    std::sort(black_goal_order_.begin(), black_goal_order_.end(), [&](int a, int b) {
        const int ba = var_to_black_[static_cast<std::size_t>(goal_vars_[static_cast<std::size_t>(a)])];
        const int bb = var_to_black_[static_cast<std::size_t>(goal_vars_[static_cast<std::size_t>(b)])];
        if (black_rank_[static_cast<std::size_t>(ba)] != black_rank_[static_cast<std::size_t>(bb)]) {
            return black_rank_[static_cast<std::size_t>(ba)] > black_rank_[static_cast<std::size_t>(bb)];
        }
        return a < b;
    });

    bool any_sound_ni_black = false;
    for (int bi : non_inv_black_indices_) {
        if (!black_has_ce_[static_cast<std::size_t>(bi)]) {
            any_sound_ni_black = true;
            break;
        }
    }
    rb_dead_end_active_ =
        enable_v18_ &&
        (any_sound_ni_black || !carrier_res_pairs_.empty()) &&
        num_ops_ <= 80000 && total_atoms_ <= 40000;

    // Allocate all reusable per-eval scratch buffers once
    atom_rpg_stamp_.assign(static_cast<std::size_t>(total_atoms_), 0);
    atom_rpg_layer_.assign(static_cast<std::size_t>(total_atoms_), 0);
    atom_rpg_cost_.assign(static_cast<std::size_t>(total_atoms_), 0);
    atom_rpg_sup_.assign(static_cast<std::size_t>(total_atoms_), -1);
    rop_rpg_stamp_.assign(static_cast<std::size_t>(num_rops), 0);
    rop_rpg_rem_.assign(static_cast<std::size_t>(num_rops), 0);
    rop_rpg_layer_.assign(static_cast<std::size_t>(num_rops), 0);
    rop_rpg_cost_.assign(static_cast<std::size_t>(num_rops), 0);
    atom_back_stamp_.assign(static_cast<std::size_t>(total_atoms_), 0);
    op_extracted_stamp_.assign(static_cast<std::size_t>(num_ops_), 0);
    rpg_bfs_q_.reserve(static_cast<std::size_t>(total_atoms_));
    rpg_back_q_.reserve(256);
    layered_ops_buf_.reserve(128);
    if (has_compiled_ce_rpg_) {
        rop_extracted_stamp_.assign(static_cast<std::size_t>(num_rops), 0);
        op_rp_ce_head_.assign(static_cast<std::size_t>(num_ops_), -1);
        rp_ce_rops_buf_.reserve(128);
        rp_ce_next_.reserve(128);
        rp_op_ces_buf_.reserve(16);
        rp_op_ce_done_buf_.reserve(16);
        rp_req_buf_.reserve(32);
    }

    cur_black_.assign(static_cast<std::size_t>(num_black), 0);
    red_atom_stamp_.assign(static_cast<std::size_t>(total_atoms_), 0);
    temp_relaxed_stamp_.assign(static_cast<std::size_t>(num_black), 0);
    in_repair_stack_.assign(static_cast<std::size_t>(num_black), 0);
    op_pref_stamp_.assign(static_cast<std::size_t>(num_ops_), 0);
    rb_black_undo_.reserve(256);
    rb_red_undo_.reserve(256);
    rb_fired_rce_.reserve(32);
    rb_fired_bce_.reserve(32);

    int max_b_dom = 2;
    for (int bi = 0; bi < num_black; ++bi) {
        max_b_dom = std::max(max_b_dom, var_domain_size_[static_cast<std::size_t>(black_vars_[static_cast<std::size_t>(bi)])]);
    }
    atom_forbid_stamp_.assign(static_cast<std::size_t>(total_atoms_), 0);
    rb_dtg_vis_.assign(static_cast<std::size_t>(max_b_dom), 0);
    rb_dtg_q_.reserve(static_cast<std::size_t>(max_b_dom));

    for (int d = 0; d < kMaxRepairDepth; ++d) {
        dtg_val_stamp_[d].assign(static_cast<std::size_t>(max_b_dom), 0);
        dtg_parent_val_[d].assign(static_cast<std::size_t>(max_b_dom), -1);
        dtg_parent_op_[d].assign(static_cast<std::size_t>(max_b_dom), -1);
        dtg_parent_bce_[d].assign(static_cast<std::size_t>(max_b_dom), -1);
        dtg_q_[d].reserve(static_cast<std::size_t>(max_b_dom));
        dtg_dist_[d].assign(static_cast<std::size_t>(max_b_dom), 0);
        dtg_heap_[d].reserve(static_cast<std::size_t>(max_b_dom));
        dtg_path_vals_[d].reserve(64);
        dtg_path_ops_[d].reserve(64);
        dtg_path_bces_[d].reserve(64);
    }

    active_ = true;
}

bool RedBlackEngine::run_base_rpg(const std::uint64_t* packed,
                                  std::vector<int>& out_rp_ops,
                                  bool run_to_fixpoint) {
    out_rp_ops.clear();
    if (rpg_stamp_ >= std::numeric_limits<int>::max() - 4) {
        std::fill(atom_rpg_stamp_.begin(), atom_rpg_stamp_.end(), 0);
        std::fill(rop_rpg_stamp_.begin(), rop_rpg_stamp_.end(), 0);
        std::fill(atom_back_stamp_.begin(), atom_back_stamp_.end(), 0);
        std::fill(op_extracted_stamp_.begin(), op_extracted_stamp_.end(), 0);
        if (has_compiled_ce_rpg_) {
            std::fill(rop_extracted_stamp_.begin(), rop_extracted_stamp_.end(), 0);
        }
        if (has_mv_neg_goals_) {
            std::fill(neg_goal_reached_stamp_.begin(), neg_goal_reached_stamp_.end(), 0);
        }
        rpg_stamp_ = 1;
    } else {
        ++rpg_stamp_;
    }
    const int st = rpg_stamp_;

    rpg_bfs_q_.clear();
    int unreached_goals = static_cast<int>(goal_vars_.size());

    auto reach_atom = [&](int a, int layer, int cost, int sup) {
        if (atom_rpg_stamp_[static_cast<std::size_t>(a)] != st) {
            atom_rpg_stamp_[static_cast<std::size_t>(a)] = st;
            atom_rpg_layer_[static_cast<std::size_t>(a)] = layer;
            atom_rpg_cost_[static_cast<std::size_t>(a)] = cost;
            atom_rpg_sup_[static_cast<std::size_t>(a)] = sup;
            rpg_bfs_q_.push_back(a);
            if (is_goal_atom_[static_cast<std::size_t>(a)]) {
                --unreached_goals;
            }
            if (has_mv_neg_goals_) {
                const int v = atom_var_[static_cast<std::size_t>(a)];
                const auto& ngs = var_mv_neg_goals_[static_cast<std::size_t>(v)];
                if (!ngs.empty()) {
                    const int val = a - var_atom_offset_[static_cast<std::size_t>(v)];
                    for (int gi : ngs) {
                        const std::size_t ugi = static_cast<std::size_t>(gi);
                        if (neg_goal_reached_stamp_[ugi] != st && val != goal_vals_[ugi]) {
                            neg_goal_reached_stamp_[ugi] = st;
                            neg_goal_witness_atom_[ugi] = a;
                            --unreached_goals;
                        }
                    }
                }
            }
        } else if (layer == atom_rpg_layer_[static_cast<std::size_t>(a)] &&
                   cost < atom_rpg_cost_[static_cast<std::size_t>(a)]) {
            // Same-layer h_add tie-break: pick cheaper additive supporter!
            atom_rpg_cost_[static_cast<std::size_t>(a)] = cost;
            atom_rpg_sup_[static_cast<std::size_t>(a)] = sup;
        }
    };

    for (int v = 0; v < num_vars_; ++v) {
        const int a = var_atom_offset_[static_cast<std::size_t>(v)] + fdr_.read_var_packed(packed, v);
        reach_atom(a, 0, 0, -1);
    }

    for (int r : rpg_zero_pre_) {
        rop_rpg_stamp_[static_cast<std::size_t>(r)] = st;
        rop_rpg_rem_[static_cast<std::size_t>(r)] = 0;
        rop_rpg_layer_[static_cast<std::size_t>(r)] = 0;
        rop_rpg_cost_[static_cast<std::size_t>(r)] = 1;
        for (int i = rpg_add_offsets_[static_cast<std::size_t>(r)];
             i < rpg_add_offsets_[static_cast<std::size_t>(r) + 1]; ++i) {
            reach_atom(rpg_add_atoms_[static_cast<std::size_t>(i)], 1, 1, r);
        }
    }

    std::size_t head = 0;
    while (head < rpg_bfs_q_.size() && (run_to_fixpoint || unreached_goals > 0)) {
        if ((head & 255ULL) == 0ULL) guard_.check_periodic();
        const int a = rpg_bfs_q_[head++];
        const int d = atom_rpg_layer_[static_cast<std::size_t>(a)];
        const int ac = atom_rpg_cost_[static_cast<std::size_t>(a)];
        const int beg = atom_to_rpg_offsets_[static_cast<std::size_t>(a)];
        const int end = atom_to_rpg_offsets_[static_cast<std::size_t>(a) + 1];
        for (int idx = beg; idx < end; ++idx) {
            const int r = atom_to_rpg_data_[static_cast<std::size_t>(idx)];
            if (rop_rpg_stamp_[static_cast<std::size_t>(r)] != st) {
                rop_rpg_stamp_[static_cast<std::size_t>(r)] = st;
                rop_rpg_rem_[static_cast<std::size_t>(r)] =
                    rpg_pre_offsets_[static_cast<std::size_t>(r) + 1] -
                    rpg_pre_offsets_[static_cast<std::size_t>(r)];
                rop_rpg_cost_[static_cast<std::size_t>(r)] = 1;
            }
            int rc = rop_rpg_cost_[static_cast<std::size_t>(r)] + ac;
            if (rc > 1000000) rc = 1000000;
            rop_rpg_cost_[static_cast<std::size_t>(r)] = rc;
            if (--rop_rpg_rem_[static_cast<std::size_t>(r)] == 0) {
                rop_rpg_layer_[static_cast<std::size_t>(r)] = d;
                for (int ai = rpg_add_offsets_[static_cast<std::size_t>(r)];
                     ai < rpg_add_offsets_[static_cast<std::size_t>(r) + 1]; ++ai) {
                    reach_atom(rpg_add_atoms_[static_cast<std::size_t>(ai)], d + 1, rc, r);
                }
            }
        }
    }

    if (unreached_goals > 0) {
        return false; // Exact delete-relaxation dead end!
    }

    // Backward extract relaxed plan operators sorted by RPG layer ascending
    rpg_back_q_.clear();
    rp_layers_buf_.clear();
    for (std::size_t gi = 0; gi < goal_vars_.size(); ++gi) {
        const int ga = (goal_is_neg_[gi] != 0U) ? neg_goal_witness_atom_[gi] : goal_atoms_[gi];
        if (ga >= 0 &&
            atom_rpg_layer_[static_cast<std::size_t>(ga)] > 0 &&
            atom_back_stamp_[static_cast<std::size_t>(ga)] != st) {
            atom_back_stamp_[static_cast<std::size_t>(ga)] = st;
            rpg_back_q_.push_back(ga);
        }
    }

    layered_ops_buf_.clear();
    const bool track_ce = enable_v25_rb_ && has_compiled_ce_rpg_;
    if (track_ce) {
        rp_ce_rops_buf_.clear();
        rp_ce_next_.clear();
    }
    for (std::size_t bi = 0; bi < rpg_back_q_.size(); ++bi) {
        const int a = rpg_back_q_[bi];
        const int r = atom_rpg_sup_[static_cast<std::size_t>(a)];
        if (r < 0) continue;
        const int op_id = rpg_op_parent_[static_cast<std::size_t>(r)];
        if (op_extracted_stamp_[static_cast<std::size_t>(op_id)] != st) {
            op_extracted_stamp_[static_cast<std::size_t>(op_id)] = st;
            if (track_ce) op_rp_ce_head_[static_cast<std::size_t>(op_id)] = -1;
            layered_ops_buf_.emplace_back(rop_rpg_layer_[static_cast<std::size_t>(r)], op_id);
        }
        if (track_ce && rpg_ce_kind_[static_cast<std::size_t>(r)] != 0U &&
            rop_extracted_stamp_[static_cast<std::size_t>(r)] != st) {
            rop_extracted_stamp_[static_cast<std::size_t>(r)] = st;
            const int node = static_cast<int>(rp_ce_rops_buf_.size());
            rp_ce_rops_buf_.push_back(r);
            rp_ce_next_.push_back(op_rp_ce_head_[static_cast<std::size_t>(op_id)]);
            op_rp_ce_head_[static_cast<std::size_t>(op_id)] = node;
        }
        const int pb = rpg_pre_offsets_[static_cast<std::size_t>(r)];
        const int pe = rpg_pre_offsets_[static_cast<std::size_t>(r) + 1];
        for (int pi = pb; pi < pe; ++pi) {
            const int pre_a = rpg_pre_atoms_[static_cast<std::size_t>(pi)];
            if (atom_rpg_layer_[static_cast<std::size_t>(pre_a)] > 0 &&
                atom_back_stamp_[static_cast<std::size_t>(pre_a)] != st) {
                atom_back_stamp_[static_cast<std::size_t>(pre_a)] = st;
                rpg_back_q_.push_back(pre_a);
            }
        }
    }
    std::sort(layered_ops_buf_.begin(), layered_ops_buf_.end());
    out_rp_ops.reserve(layered_ops_buf_.size());
    for (const auto& [lay, op_id] : layered_ops_buf_) {
        (void)lay;
        out_rp_ops.push_back(op_id);
    }
    return true;
}

bool RedBlackEngine::check_rb_dead_end(const std::uint64_t* packed) {
    if (forbid_stamp_ >= std::numeric_limits<int>::max() - 4) {
        std::fill(atom_forbid_stamp_.begin(), atom_forbid_stamp_.end(), 0);
        forbid_stamp_ = 1;
    } else {
        ++forbid_stamp_;
    }
    const int fst = forbid_stamp_;

    for (int round = 0; round < 2; ++round) {
        const int st = rpg_stamp_;
        bool newly_forbidden_in_R = false;

        auto op_other_pres_ok = [&](int op_id, int skip_bi) noexcept -> bool {
            const int rpb = op_rpre_offsets_[static_cast<std::size_t>(op_id)];
            const int rpe = op_rpre_offsets_[static_cast<std::size_t>(op_id) + 1];
            for (int i = rpb; i < rpe; ++i) {
                const int a = op_rpre_atoms_[static_cast<std::size_t>(i)];
                if (atom_rpg_stamp_[static_cast<std::size_t>(a)] != st ||
                    atom_forbid_stamp_[static_cast<std::size_t>(a)] == fst) {
                    return false;
                }
            }
            const int bpb = op_bpre_offsets_[static_cast<std::size_t>(op_id)];
            const int bpe = op_bpre_offsets_[static_cast<std::size_t>(op_id) + 1];
            for (int i = bpb; i < bpe; ++i) {
                const int bj = op_bpre_bidx_[static_cast<std::size_t>(i)];
                if (bj == skip_bi) continue;
                const int vj = black_vars_[static_cast<std::size_t>(bj)];
                const int a = var_atom_offset_[static_cast<std::size_t>(vj)] +
                              op_bpre_val_[static_cast<std::size_t>(i)];
                if (atom_rpg_stamp_[static_cast<std::size_t>(a)] != st ||
                    atom_forbid_stamp_[static_cast<std::size_t>(a)] == fst) {
                    return false;
                }
            }
            return true;
        };

        // 1. Single-var DTG BFS for every non-invertible black variable using only edges with
        //    other preconditions in R \ Forbid (100% sound over-approximation of concrete reachability).
        //    Skip CE-modified black variables for 100% soundness when has_black_ces_ is true.
        for (int bi : non_inv_black_indices_) {
            if (black_has_ce_[static_cast<std::size_t>(bi)]) continue;
            const int v = black_vars_[static_cast<std::size_t>(bi)];
            const int ds = var_domain_size_[static_cast<std::size_t>(v)];
            const int start_val = fdr_.read_var_packed(packed, v);
            const int base = dtg_node_offset_[static_cast<std::size_t>(bi)];

            if (rb_dtg_vis_stamp_ >= std::numeric_limits<int>::max() - 4) {
                std::fill(rb_dtg_vis_.begin(), rb_dtg_vis_.end(), 0);
                rb_dtg_vis_stamp_ = 1;
            } else {
                ++rb_dtg_vis_stamp_;
            }
            const int vs = rb_dtg_vis_stamp_;

            rb_dtg_q_.clear();
            rb_dtg_vis_[static_cast<std::size_t>(start_val)] = vs;
            rb_dtg_q_.push_back(start_val);

            auto relax_de_edge = [&](const DtgEdge& e) {
                if (rb_dtg_vis_[static_cast<std::size_t>(e.dst)] == vs) return;
                const int dst_a = var_atom_offset_[static_cast<std::size_t>(v)] + e.dst;
                if (atom_forbid_stamp_[static_cast<std::size_t>(dst_a)] == fst) return;
                if (!op_other_pres_ok(e.op_id, bi)) return;
                rb_dtg_vis_[static_cast<std::size_t>(e.dst)] = vs;
                rb_dtg_q_.push_back(e.dst);
            };

            // Wildcard edges (src < 0) apply from start_val directly (and dominate all later u)
            for (const DtgEdge& e : wildcard_edges_[static_cast<std::size_t>(bi)]) {
                relax_de_edge(e);
            }

            for (std::size_t qi = 0; qi < rb_dtg_q_.size(); ++qi) {
                const int u = rb_dtg_q_[qi];
                const int eb = dtg_edge_offsets_[static_cast<std::size_t>(base + u)];
                const int ee = dtg_edge_offsets_[static_cast<std::size_t>(base + u) + 1];
                for (int ei = eb; ei < ee; ++ei) {
                    relax_de_edge(dtg_edges_[static_cast<std::size_t>(ei)]);
                }
            }

            const int a_off = var_atom_offset_[static_cast<std::size_t>(v)];
            for (int val = 0; val < ds; ++val) {
                if (rb_dtg_vis_[static_cast<std::size_t>(val)] != vs) {
                    const int a = a_off + val;
                    if (atom_forbid_stamp_[static_cast<std::size_t>(a)] != fst) {
                        atom_forbid_stamp_[static_cast<std::size_t>(a)] = fst;
                        if (is_goal_atom_[static_cast<std::size_t>(a)]) {
                            return true; // 100% sound dead end!
                        }
                        if (atom_rpg_stamp_[static_cast<std::size_t>(a)] == st) {
                            newly_forbidden_in_R = true;
                        }
                    }
                }
            }
            if (has_mv_neg_goals_ && !var_mv_neg_goals_[static_cast<std::size_t>(v)].empty()) {
                for (int gi : var_mv_neg_goals_[static_cast<std::size_t>(v)]) {
                    const int forb = goal_vals_[static_cast<std::size_t>(gi)];
                    bool any_allowed = false;
                    for (int val = 0; val < ds; ++val) {
                        if (val != forb && atom_forbid_stamp_[static_cast<std::size_t>(a_off + val)] != fst) {
                            any_allowed = true;
                            break;
                        }
                    }
                    if (!any_allowed) return true; // 100% sound dead end!
                }
            }
        }

        // 2. 1-pass Max-Remaining-Resource Dijkstra for (carrier, monotone_resource) black pairs.
        for (const auto& cr : carrier_res_pairs_) {
            const int c_bi = cr.carrier_bi;
            const int r_bi = cr.res_bi;
            const int cv = black_vars_[static_cast<std::size_t>(c_bi)];
            const int rv = black_vars_[static_cast<std::size_t>(r_bi)];
            const int c_ds = var_domain_size_[static_cast<std::size_t>(cv)];
            const auto& longest = black_dag_longest_[static_cast<std::size_t>(r_bi)];
            const int start_c = fdr_.read_var_packed(packed, cv);
            const int start_r = fdr_.read_var_packed(packed, rv);
            const int start_budget = longest[static_cast<std::size_t>(start_r)];
            const int base = dtg_node_offset_[static_cast<std::size_t>(c_bi)];
            const int c_aoff = var_atom_offset_[static_cast<std::size_t>(cv)];

            for (int d = 0; d < c_ds; ++d) {
                cr_best_rem_[static_cast<std::size_t>(d)] = -1;
                cr_settled_[static_cast<std::size_t>(d)] = 0;
            }
            cr_best_rem_[static_cast<std::size_t>(start_c)] = start_budget;

            for (int iter = 0; iter < c_ds; ++iter) {
                int u = -1;
                int best_b = -1;
                for (int d = 0; d < c_ds; ++d) {
                    if (!cr_settled_[static_cast<std::size_t>(d)] &&
                        cr_best_rem_[static_cast<std::size_t>(d)] > best_b) {
                        best_b = cr_best_rem_[static_cast<std::size_t>(d)];
                        u = d;
                    }
                }
                if (u < 0) break;
                cr_settled_[static_cast<std::size_t>(u)] = 1;

                auto relax_cr_edge = [&](const DtgEdge& e) {
                    if (cr_settled_[static_cast<std::size_t>(e.dst)]) return;
                    if (cr_best_rem_[static_cast<std::size_t>(e.dst)] >= best_b) return;
                    if (atom_forbid_stamp_[static_cast<std::size_t>(c_aoff + e.dst)] == fst) return;
                    if (!op_other_pres_ok(e.op_id, c_bi)) return;

                    int r_pre = -1;
                    const int bpb = op_bpre_offsets_[static_cast<std::size_t>(e.op_id)];
                    const int bpe = op_bpre_offsets_[static_cast<std::size_t>(e.op_id) + 1];
                    for (int pi = bpb; pi < bpe; ++pi) {
                        if (op_bpre_bidx_[static_cast<std::size_t>(pi)] == r_bi) {
                            r_pre = op_bpre_val_[static_cast<std::size_t>(pi)];
                            break;
                        }
                    }
                    if (r_pre >= 0 && longest[static_cast<std::size_t>(r_pre)] > best_b) {
                        return;
                    }

                    int r_eff = -1;
                    const int beb = op_beff_offsets_[static_cast<std::size_t>(e.op_id)];
                    const int bee = op_beff_offsets_[static_cast<std::size_t>(e.op_id) + 1];
                    for (int bi_i = beb; bi_i < bee; ++bi_i) {
                        if (op_beff_bidx_[static_cast<std::size_t>(bi_i)] == r_bi) {
                            r_eff = op_beff_val_[static_cast<std::size_t>(bi_i)];
                            break;
                        }
                    }

                    int cand_rem = best_b;
                    if (r_eff >= 0) {
                        const int l_eff = longest[static_cast<std::size_t>(r_eff)];
                        if (r_pre >= 0 && r_pre != r_eff) {
                            const int drop = std::max(1, longest[static_cast<std::size_t>(r_pre)] - l_eff);
                            cand_rem = std::min(best_b - drop, l_eff);
                        } else {
                            cand_rem = std::min(best_b, l_eff);
                        }
                    }
                    if (cand_rem >= 0 && cand_rem > cr_best_rem_[static_cast<std::size_t>(e.dst)]) {
                        cr_best_rem_[static_cast<std::size_t>(e.dst)] = cand_rem;
                    }
                };

                const int eb = dtg_edge_offsets_[static_cast<std::size_t>(base + u)];
                const int ee = dtg_edge_offsets_[static_cast<std::size_t>(base + u) + 1];
                for (int ei = eb; ei < ee; ++ei) {
                    relax_cr_edge(dtg_edges_[static_cast<std::size_t>(ei)]);
                }
                if (u == start_c) {
                    for (const DtgEdge& e : wildcard_edges_[static_cast<std::size_t>(c_bi)]) {
                        relax_cr_edge(e);
                    }
                }
            }

            for (int val = 0; val < c_ds; ++val) {
                if (cr_best_rem_[static_cast<std::size_t>(val)] < 0) {
                    const int a = c_aoff + val;
                    if (atom_forbid_stamp_[static_cast<std::size_t>(a)] != fst) {
                        atom_forbid_stamp_[static_cast<std::size_t>(a)] = fst;
                        if (is_goal_atom_[static_cast<std::size_t>(a)]) {
                            return true; // 100% sound dead end!
                        }
                        if (atom_rpg_stamp_[static_cast<std::size_t>(a)] == st) {
                            newly_forbidden_in_R = true;
                        }
                    }
                }
            }
            if (has_mv_neg_goals_ && !var_mv_neg_goals_[static_cast<std::size_t>(cv)].empty()) {
                for (int gi : var_mv_neg_goals_[static_cast<std::size_t>(cv)]) {
                    const int forb = goal_vals_[static_cast<std::size_t>(gi)];
                    bool any_allowed = false;
                    for (int val = 0; val < c_ds; ++val) {
                        if (val != forb && atom_forbid_stamp_[static_cast<std::size_t>(c_aoff + val)] != fst) {
                            any_allowed = true;
                            break;
                        }
                    }
                    if (!any_allowed) return true; // 100% sound dead end!
                }
            }
        }

        if (!newly_forbidden_in_R || round == 1) break;

        // 3. Round-2 fixed-point RPG excluding all forbidden atoms & any ops requiring them.
        if (rpg_stamp_ >= std::numeric_limits<int>::max() - 4) {
            std::fill(atom_rpg_stamp_.begin(), atom_rpg_stamp_.end(), 0);
            std::fill(rop_rpg_stamp_.begin(), rop_rpg_stamp_.end(), 0);
            std::fill(atom_back_stamp_.begin(), atom_back_stamp_.end(), 0);
            std::fill(op_extracted_stamp_.begin(), op_extracted_stamp_.end(), 0);
            if (has_compiled_ce_rpg_) {
                std::fill(rop_extracted_stamp_.begin(), rop_extracted_stamp_.end(), 0);
            }
            if (has_mv_neg_goals_) {
                std::fill(neg_goal_reached_stamp_.begin(), neg_goal_reached_stamp_.end(), 0);
            }
            rpg_stamp_ = 1;
        } else {
            ++rpg_stamp_;
        }
        const int st2 = rpg_stamp_;
        rpg_bfs_q_.clear();
        int unreached_goals = static_cast<int>(goal_vars_.size());

        auto reach2 = [&](int a) {
            if (atom_forbid_stamp_[static_cast<std::size_t>(a)] == fst ||
                atom_rpg_stamp_[static_cast<std::size_t>(a)] == st2) {
                return;
            }
            atom_rpg_stamp_[static_cast<std::size_t>(a)] = st2;
            rpg_bfs_q_.push_back(a);
            if (is_goal_atom_[static_cast<std::size_t>(a)]) --unreached_goals;
            if (has_mv_neg_goals_) {
                const int v = atom_var_[static_cast<std::size_t>(a)];
                const auto& ngs = var_mv_neg_goals_[static_cast<std::size_t>(v)];
                if (!ngs.empty()) {
                    const int val = a - var_atom_offset_[static_cast<std::size_t>(v)];
                    for (int gi : ngs) {
                        const std::size_t ugi = static_cast<std::size_t>(gi);
                        if (neg_goal_reached_stamp_[ugi] != st2 && val != goal_vals_[ugi]) {
                            neg_goal_reached_stamp_[ugi] = st2;
                            --unreached_goals;
                        }
                    }
                }
            }
        };

        for (int v = 0; v < num_vars_; ++v) {
            reach2(var_atom_offset_[static_cast<std::size_t>(v)] + fdr_.read_var_packed(packed, v));
        }
        for (int r : rpg_zero_pre_) {
            rop_rpg_stamp_[static_cast<std::size_t>(r)] = st2;
            rop_rpg_rem_[static_cast<std::size_t>(r)] = 0;
            for (int i = rpg_add_offsets_[static_cast<std::size_t>(r)];
                 i < rpg_add_offsets_[static_cast<std::size_t>(r) + 1]; ++i) {
                reach2(rpg_add_atoms_[static_cast<std::size_t>(i)]);
            }
        }
        for (std::size_t head = 0; head < rpg_bfs_q_.size(); ++head) {
            if ((head & 255ULL) == 0ULL) guard_.check_periodic();
            const int a = rpg_bfs_q_[head];
            const int beg = atom_to_rpg_offsets_[static_cast<std::size_t>(a)];
            const int end = atom_to_rpg_offsets_[static_cast<std::size_t>(a) + 1];
            for (int idx = beg; idx < end; ++idx) {
                const int r = atom_to_rpg_data_[static_cast<std::size_t>(idx)];
                if (rop_rpg_stamp_[static_cast<std::size_t>(r)] != st2) {
                    rop_rpg_stamp_[static_cast<std::size_t>(r)] = st2;
                    rop_rpg_rem_[static_cast<std::size_t>(r)] =
                        rpg_pre_offsets_[static_cast<std::size_t>(r) + 1] -
                        rpg_pre_offsets_[static_cast<std::size_t>(r)];
                }
                if (--rop_rpg_rem_[static_cast<std::size_t>(r)] == 0) {
                    for (int ai = rpg_add_offsets_[static_cast<std::size_t>(r)];
                         ai < rpg_add_offsets_[static_cast<std::size_t>(r) + 1]; ++ai) {
                        reach2(rpg_add_atoms_[static_cast<std::size_t>(ai)]);
                    }
                }
            }
        }

        if (unreached_goals > 0) {
            return true; // 100% sound fixed-point dead end!
        }
    }
    return false;
}

bool RedBlackEngine::is_red_sat(int op_id) const noexcept {
    if (has_cap_release_) {
        const int rel_a = op_release_atom_[static_cast<std::size_t>(op_id)];
        if (rel_a >= 0 && red_fact_released_stamp_[static_cast<std::size_t>(rel_a)] == rb_stamp_) {
            return false;
        }
    }
    const int rpb = op_rpre_offsets_[static_cast<std::size_t>(op_id)];
    const int rpe = op_rpre_offsets_[static_cast<std::size_t>(op_id) + 1];
    for (int i = rpb; i < rpe; ++i) {
        if (red_atom_stamp_[static_cast<std::size_t>(op_rpre_atoms_[static_cast<std::size_t>(i)])] != rb_stamp_) {
            return false;
        }
    }
    // Also check temporarily-relaxed black preconditions against red_atom_stamp_
    const int bpb = op_bpre_offsets_[static_cast<std::size_t>(op_id)];
    const int bpe = op_bpre_offsets_[static_cast<std::size_t>(op_id) + 1];
    for (int i = bpb; i < bpe; ++i) {
        const int bi = op_bpre_bidx_[static_cast<std::size_t>(i)];
        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) {
            const int v = black_vars_[static_cast<std::size_t>(bi)];
            const int a = var_atom_offset_[static_cast<std::size_t>(v)] + op_bpre_val_[static_cast<std::size_t>(i)];
            if (red_atom_stamp_[static_cast<std::size_t>(a)] != rb_stamp_) return false;
        }
    }
    return true;
}

bool RedBlackEngine::is_black_sat(int op_id) const noexcept {
    const int bpb = op_bpre_offsets_[static_cast<std::size_t>(op_id)];
    const int bpe = op_bpre_offsets_[static_cast<std::size_t>(op_id) + 1];
    for (int i = bpb; i < bpe; ++i) {
        const int bi = op_bpre_bidx_[static_cast<std::size_t>(i)];
        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) continue;
        if (cur_black_[static_cast<std::size_t>(bi)] != op_bpre_val_[static_cast<std::size_t>(i)]) {
            return false;
        }
    }
    return true;
}

bool RedBlackEngine::is_rce_red_sat(int rce_id) const noexcept {
    const std::size_t idx = static_cast<std::size_t>(rce_id);
    for (int i = rce_rcond_offsets_[idx]; i < rce_rcond_offsets_[idx + 1]; ++i) {
        if (red_atom_stamp_[static_cast<std::size_t>(rce_rcond_atoms_[static_cast<std::size_t>(i)])] !=
            rb_stamp_) {
            return false;
        }
    }
    for (int i = rce_rcond_neg_offsets_[idx]; i < rce_rcond_neg_offsets_[idx + 1]; ++i) {
        const int v = rce_rcond_neg_var_[static_cast<std::size_t>(i)];
        const int forb = rce_rcond_neg_val_[static_cast<std::size_t>(i)];
        const int off = var_atom_offset_[static_cast<std::size_t>(v)];
        const int ds = var_domain_size_[static_cast<std::size_t>(v)];
        bool any_ok = false;
        for (int w = 0; w < ds; ++w) {
            if (w != forb && red_atom_stamp_[static_cast<std::size_t>(off + w)] == rb_stamp_) {
                any_ok = true;
                break;
            }
        }
        if (!any_ok) return false;
    }
    for (int i = rce_bcond_offsets_[idx]; i < rce_bcond_offsets_[idx + 1]; ++i) {
        const int bi = rce_bcond_bidx_[static_cast<std::size_t>(i)];
        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) {
            const int v = black_vars_[static_cast<std::size_t>(bi)];
            const int a = var_atom_offset_[static_cast<std::size_t>(v)] +
                          rce_bcond_val_[static_cast<std::size_t>(i)];
            if (red_atom_stamp_[static_cast<std::size_t>(a)] != rb_stamp_) return false;
        }
    }
    for (int i = rce_bcond_neg_offsets_[idx]; i < rce_bcond_neg_offsets_[idx + 1]; ++i) {
        const int bi = rce_bcond_neg_bidx_[static_cast<std::size_t>(i)];
        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) {
            const int v = black_vars_[static_cast<std::size_t>(bi)];
            const int off = var_atom_offset_[static_cast<std::size_t>(v)];
            const int ds = var_domain_size_[static_cast<std::size_t>(v)];
            const int forb = rce_bcond_neg_val_[static_cast<std::size_t>(i)];
            bool any_ok = false;
            for (int w = 0; w < ds; ++w) {
                if (w != forb && red_atom_stamp_[static_cast<std::size_t>(off + w)] == rb_stamp_) {
                    any_ok = true;
                    break;
                }
            }
            if (!any_ok) return false;
        }
    }
    return true;
}

bool RedBlackEngine::is_rce_black_sat(int rce_id) const noexcept {
    const std::size_t idx = static_cast<std::size_t>(rce_id);
    for (int i = rce_bcond_offsets_[idx]; i < rce_bcond_offsets_[idx + 1]; ++i) {
        const int bi = rce_bcond_bidx_[static_cast<std::size_t>(i)];
        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) continue;
        if (cur_black_[static_cast<std::size_t>(bi)] != rce_bcond_val_[static_cast<std::size_t>(i)]) {
            return false;
        }
    }
    for (int i = rce_bcond_neg_offsets_[idx]; i < rce_bcond_neg_offsets_[idx + 1]; ++i) {
        const int bi = rce_bcond_neg_bidx_[static_cast<std::size_t>(i)];
        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) continue;
        if (cur_black_[static_cast<std::size_t>(bi)] == rce_bcond_neg_val_[static_cast<std::size_t>(i)]) {
            return false;
        }
    }
    return true;
}

bool RedBlackEngine::is_rce_sat(int rce_id) const noexcept {
    return is_rce_red_sat(rce_id) && is_rce_black_sat(rce_id);
}

bool RedBlackEngine::is_bce_red_sat(int bce_id) const noexcept {
    const std::size_t idx = static_cast<std::size_t>(bce_id);
    for (int i = bce_rcond_offsets_[idx]; i < bce_rcond_offsets_[idx + 1]; ++i) {
        if (red_atom_stamp_[static_cast<std::size_t>(bce_rcond_atoms_[static_cast<std::size_t>(i)])] !=
            rb_stamp_) {
            return false;
        }
    }
    for (int i = bce_rcond_neg_offsets_[idx]; i < bce_rcond_neg_offsets_[idx + 1]; ++i) {
        const int v = bce_rcond_neg_var_[static_cast<std::size_t>(i)];
        const int forb = bce_rcond_neg_val_[static_cast<std::size_t>(i)];
        const int off = var_atom_offset_[static_cast<std::size_t>(v)];
        const int ds = var_domain_size_[static_cast<std::size_t>(v)];
        bool any_ok = false;
        for (int w = 0; w < ds; ++w) {
            if (w != forb && red_atom_stamp_[static_cast<std::size_t>(off + w)] == rb_stamp_) {
                any_ok = true;
                break;
            }
        }
        if (!any_ok) return false;
    }
    for (int i = bce_bcond_offsets_[idx]; i < bce_bcond_offsets_[idx + 1]; ++i) {
        const int bi = bce_bcond_bidx_[static_cast<std::size_t>(i)];
        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) {
            const int v = black_vars_[static_cast<std::size_t>(bi)];
            const int a = var_atom_offset_[static_cast<std::size_t>(v)] +
                          bce_bcond_val_[static_cast<std::size_t>(i)];
            if (red_atom_stamp_[static_cast<std::size_t>(a)] != rb_stamp_) return false;
        }
    }
    for (int i = bce_bcond_neg_offsets_[idx]; i < bce_bcond_neg_offsets_[idx + 1]; ++i) {
        const int bi = bce_bcond_neg_bidx_[static_cast<std::size_t>(i)];
        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) {
            const int v = black_vars_[static_cast<std::size_t>(bi)];
            const int off = var_atom_offset_[static_cast<std::size_t>(v)];
            const int ds = var_domain_size_[static_cast<std::size_t>(v)];
            const int forb = bce_bcond_neg_val_[static_cast<std::size_t>(i)];
            bool any_ok = false;
            for (int w = 0; w < ds; ++w) {
                if (w != forb && red_atom_stamp_[static_cast<std::size_t>(off + w)] == rb_stamp_) {
                    any_ok = true;
                    break;
                }
            }
            if (!any_ok) return false;
        }
    }
    return true;
}

bool RedBlackEngine::is_bce_black_sat(int bce_id) const noexcept {
    const std::size_t idx = static_cast<std::size_t>(bce_id);
    for (int i = bce_bcond_offsets_[idx]; i < bce_bcond_offsets_[idx + 1]; ++i) {
        const int bi = bce_bcond_bidx_[static_cast<std::size_t>(i)];
        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) continue;
        if (cur_black_[static_cast<std::size_t>(bi)] != bce_bcond_val_[static_cast<std::size_t>(i)]) {
            return false;
        }
    }
    for (int i = bce_bcond_neg_offsets_[idx]; i < bce_bcond_neg_offsets_[idx + 1]; ++i) {
        const int bi = bce_bcond_neg_bidx_[static_cast<std::size_t>(i)];
        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) continue;
        if (cur_black_[static_cast<std::size_t>(bi)] == bce_bcond_neg_val_[static_cast<std::size_t>(i)]) {
            return false;
        }
    }
    return true;
}

bool RedBlackEngine::is_bce_sat(int bce_id) const noexcept {
    return is_bce_red_sat(bce_id) && is_bce_black_sat(bce_id);
}

void RedBlackEngine::relax_black_var(int bi) noexcept {
    if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) return;
    temp_relaxed_stamp_[static_cast<std::size_t>(bi)] = rb_stamp_;
    const int v = black_vars_[static_cast<std::size_t>(bi)];
    const int a = var_atom_offset_[static_cast<std::size_t>(v)] + cur_black_[static_cast<std::size_t>(bi)];
    red_atom_stamp_[static_cast<std::size_t>(a)] = rb_stamp_;
}

void RedBlackEngine::apply_rb_op(int op_id, std::vector<int>& out_rb_plan, bool record_undo) noexcept {
    out_rb_plan.push_back(op_id);
    const std::size_t uop = static_cast<std::size_t>(op_id);

    // Step 1: Evaluate all Red-CE and Black-CE trigger conditions on the PRE-state
    // (simultaneous PDDL semantics — before mutating red_atom_stamp_ or cur_black_!).
    if (has_red_ces_) {
        rb_fired_rce_.clear();
        const int rcb = op_rce_offsets_[uop];
        const int rce = op_rce_offsets_[uop + 1];
        for (int idx = rcb; idx < rce; ++idx) {
            if (is_rce_sat(idx)) {
                rb_fired_rce_.push_back(idx);
            }
        }
    }
    if (has_black_ces_) {
        rb_fired_bce_.clear();
        const int bcb = op_bce_offsets_[uop];
        const int bce = op_bce_offsets_[uop + 1];
        for (int idx = bcb; idx < bce; ++idx) {
            if (is_bce_sat(idx)) {
                rb_fired_bce_.emplace_back(
                    bce_bidx_[static_cast<std::size_t>(idx)],
                    bce_dst_[static_cast<std::size_t>(idx)]);
            }
        }
    }

    if (has_cap_release_) {
        const int rel_a = op_release_atom_[uop];
        if (rel_a >= 0) {
            const int old_rel = red_fact_released_stamp_[static_cast<std::size_t>(rel_a)];
            if (old_rel != rb_stamp_) {
                if (record_undo) rb_release_undo_.emplace_back(rel_a, old_rel);
                red_fact_released_stamp_[static_cast<std::size_t>(rel_a)] = rb_stamp_;
            }
        }
    }

    auto apply_red_atom = [&](int a) noexcept {
        const int old_st = red_atom_stamp_[static_cast<std::size_t>(a)];
        if (old_st != rb_stamp_) {
            if (record_undo) rb_red_undo_.emplace_back(a, old_st);
            red_atom_stamp_[static_cast<std::size_t>(a)] = rb_stamp_;
        }
        if (has_cap_release_ && red_fact_released_stamp_[static_cast<std::size_t>(a)] == rb_stamp_) {
            if (record_undo) rb_release_undo_.emplace_back(a, rb_stamp_);
            red_fact_released_stamp_[static_cast<std::size_t>(a)] = 0;
        }
    };

    // Step 2: Apply unconditional red effects + triggered Red-CE effects
    const int reb = op_reff_offsets_[uop];
    const int ree = op_reff_offsets_[uop + 1];
    for (int i = reb; i < ree; ++i) {
        apply_red_atom(op_reff_atoms_[static_cast<std::size_t>(i)]);
    }
    if (has_red_ces_) {
        for (int rce_id : rb_fired_rce_) {
            const int ab = rce_radd_offsets_[static_cast<std::size_t>(rce_id)];
            const int ae = rce_radd_offsets_[static_cast<std::size_t>(rce_id) + 1];
            for (int i = ab; i < ae; ++i) {
                apply_red_atom(rce_radd_atoms_[static_cast<std::size_t>(i)]);
            }
        }
    }

    auto apply_black_eff = [&](int bi, int nv) noexcept {
        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) {
            const int v = black_vars_[static_cast<std::size_t>(bi)];
            const int a = var_atom_offset_[static_cast<std::size_t>(v)] + nv;
            const int old_st = red_atom_stamp_[static_cast<std::size_t>(a)];
            if (old_st != rb_stamp_) {
                if (record_undo) rb_red_undo_.emplace_back(a, old_st);
                red_atom_stamp_[static_cast<std::size_t>(a)] = rb_stamp_;
            }
        } else {
            const int old_v = cur_black_[static_cast<std::size_t>(bi)];
            if (old_v != nv) {
                if (record_undo) rb_black_undo_.emplace_back(bi, old_v);
                cur_black_[static_cast<std::size_t>(bi)] = nv;
            }
        }
    };

    // Step 3: Apply unconditional black effects + triggered Black-CE effects
    const int beb = op_beff_offsets_[uop];
    const int bee = op_beff_offsets_[uop + 1];
    for (int i = beb; i < bee; ++i) {
        apply_black_eff(op_beff_bidx_[static_cast<std::size_t>(i)],
                        op_beff_val_[static_cast<std::size_t>(i)]);
    }
    if (has_black_ces_) {
        for (const auto& [bi, nv] : rb_fired_bce_) {
            apply_black_eff(bi, nv);
        }
    }
}

int RedBlackEngine::edge_resource_cost(int bi, int op_id) const noexcept {
    const int ri = black_coupled_res_[static_cast<std::size_t>(bi)];
    if (ri >= 0 && !black_dag_longest_[static_cast<std::size_t>(ri)].empty()) {
        int r_pre = -1;
        const int bpb = op_bpre_offsets_[static_cast<std::size_t>(op_id)];
        const int bpe = op_bpre_offsets_[static_cast<std::size_t>(op_id) + 1];
        for (int pi = bpb; pi < bpe; ++pi) {
            if (op_bpre_bidx_[static_cast<std::size_t>(pi)] == ri) {
                r_pre = op_bpre_val_[static_cast<std::size_t>(pi)];
                break;
            }
        }
        int r_eff = -1;
        const int beb = op_beff_offsets_[static_cast<std::size_t>(op_id)];
        const int bee = op_beff_offsets_[static_cast<std::size_t>(op_id) + 1];
        for (int ei = beb; ei < bee; ++ei) {
            if (op_beff_bidx_[static_cast<std::size_t>(ei)] == ri) {
                r_eff = op_beff_val_[static_cast<std::size_t>(ei)];
                break;
            }
        }
        if (r_pre >= 0 && r_eff >= 0 && r_pre != r_eff) {
            const auto& longest = black_dag_longest_[static_cast<std::size_t>(ri)];
            const int drop = std::max(1, longest[static_cast<std::size_t>(r_pre)] -
                                             longest[static_cast<std::size_t>(r_eff)]);
            return 1 + 8 * drop;
        }
    }
    const int mods = static_cast<int>(op_modifies_ni_resource_[static_cast<std::size_t>(op_id)]);
    return (mods > 0) ? (1 + 8 * mods) : 1;
}

bool RedBlackEngine::repair_black_var(int bi,
                                      int target_val,
                                      int depth,
                                      std::size_t step_cap,
                                      std::vector<int>& out_rb_plan,
                                      bool target_is_neg) {
    auto is_target = [&](int val) noexcept -> bool {
        return target_is_neg ? (val != target_val) : (val == target_val);
    };
    if (is_target(cur_black_[static_cast<std::size_t>(bi)]) ||
        temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) {
        return true;
    }
    if (depth >= kMaxRepairDepth || out_rb_plan.size() >= step_cap ||
        in_repair_stack_[static_cast<std::size_t>(bi)]) {
        return false;
    }

    in_repair_stack_[static_cast<std::size_t>(bi)] = 1;
    const int start_val = cur_black_[static_cast<std::size_t>(bi)];
    const int base = dtg_node_offset_[static_cast<std::size_t>(bi)];
    const std::size_t plan_mark = out_rb_plan.size();
    const std::size_t black_undo_mark = rb_black_undo_.size();
    const std::size_t red_undo_mark = rb_red_undo_.size();
    const std::size_t rel_undo_mark = rb_release_undo_.size();

    auto rollback = [&]() noexcept {
        out_rb_plan.resize(plan_mark);
        while (rb_black_undo_.size() > black_undo_mark) {
            const auto [u_bi, old_v] = rb_black_undo_.back();
            rb_black_undo_.pop_back();
            cur_black_[static_cast<std::size_t>(u_bi)] = old_v;
        }
        while (rb_red_undo_.size() > red_undo_mark) {
            const auto [u_a, old_st] = rb_red_undo_.back();
            rb_red_undo_.pop_back();
            red_atom_stamp_[static_cast<std::size_t>(u_a)] = old_st;
        }
        if (has_cap_release_) {
            while (rb_release_undo_.size() > rel_undo_mark) {
                const auto [u_a, old_rel] = rb_release_undo_.back();
                rb_release_undo_.pop_back();
                red_fact_released_stamp_[static_cast<std::size_t>(u_a)] = old_rel;
            }
        }
    };

    auto bump_bfs_stamp = [&]() -> int {
        if (dtg_bfs_stamp_ >= std::numeric_limits<int>::max() - 4) {
            for (int d = 0; d < kMaxRepairDepth; ++d) {
                std::fill(dtg_val_stamp_[d].begin(), dtg_val_stamp_[d].end(), 0);
            }
            dtg_bfs_stamp_ = 1;
        } else {
            ++dtg_bfs_stamp_;
        }
        return dtg_bfs_stamp_;
    };

    auto& val_stamp = dtg_val_stamp_[depth];
    auto& par_val = dtg_parent_val_[depth];
    auto& par_op = dtg_parent_op_[depth];
    auto& par_bce = dtg_parent_bce_[depth];
    auto& q = dtg_q_[depth];
    auto& dist = dtg_dist_[depth];
    auto& heap = dtg_heap_[depth];
    auto& path_vals = dtg_path_vals_[depth];
    auto& path_ops = dtg_path_ops_[depth];
    auto& path_bces = dtg_path_bces_[depth];

    const auto& wed = wildcard_edges_[static_cast<std::size_t>(bi)];
    const bool wild_self_neg = (black_has_wild_self_neg_[static_cast<std::size_t>(bi)] != 0U);

    auto is_edge_red_sat = [&](int op_id, int bce_id) noexcept -> bool {
        return is_red_sat(op_id) && (bce_id < 0 || is_bce_red_sat(bce_id));
    };
    auto is_edge_black_sat = [&](int op_id, int bce_id) noexcept -> bool {
        return is_black_sat(op_id) && (bce_id < 0 || is_bce_black_sat(bce_id));
    };

    auto op_coeffects_black = [&](int op_id, int bj) noexcept -> bool {
        const int beb = op_beff_offsets_[static_cast<std::size_t>(op_id)];
        const int bee = op_beff_offsets_[static_cast<std::size_t>(op_id) + 1];
        for (int ei = beb; ei < bee; ++ei) {
            if (op_beff_bidx_[static_cast<std::size_t>(ei)] == bj) return true;
        }
        if (has_black_ces_) {
            const int bcb = op_bce_offsets_[static_cast<std::size_t>(op_id)];
            const int bce = op_bce_offsets_[static_cast<std::size_t>(op_id) + 1];
            for (int ci = bcb; ci < bce; ++ci) {
                if (bce_bidx_[static_cast<std::size_t>(ci)] == bj) return true;
            }
        }
        return false;
    };

    // Helper: check if (op_id, bce_id)'s OTHER black preconditions hold (or are co-effected on hops > 0)
    auto other_black_ok_for_bfs = [&](int op_id, int bce_id, int cur_u, bool is_first_hop) -> bool {
        auto check_req = [&](int bj, int req) noexcept -> bool {
            if (bj == bi || temp_relaxed_stamp_[static_cast<std::size_t>(bj)] == rb_stamp_) return true;
            if (cur_black_[static_cast<std::size_t>(bj)] == req) return true;
            if (is_first_hop) return false;
            if (!op_coeffects_black(op_id, bj)) return false;
            const int vj = black_vars_[static_cast<std::size_t>(bj)];
            const int aj = var_atom_offset_[static_cast<std::size_t>(vj)] + req;
            return atom_rpg_stamp_[static_cast<std::size_t>(aj)] == rpg_stamp_;
        };

        const int bpb = op_bpre_offsets_[static_cast<std::size_t>(op_id)];
        const int bpe = op_bpre_offsets_[static_cast<std::size_t>(op_id) + 1];
        for (int i = bpb; i < bpe; ++i) {
            if (!check_req(op_bpre_bidx_[static_cast<std::size_t>(i)],
                           op_bpre_val_[static_cast<std::size_t>(i)])) {
                return false;
            }
        }
        if (bce_id >= 0) {
            const std::size_t ub = static_cast<std::size_t>(bce_id);
            for (int i = bce_bcond_offsets_[ub]; i < bce_bcond_offsets_[ub + 1]; ++i) {
                if (!check_req(bce_bcond_bidx_[static_cast<std::size_t>(i)],
                               bce_bcond_val_[static_cast<std::size_t>(i)])) {
                    return false;
                }
            }
            for (int i = bce_bcond_neg_offsets_[ub]; i < bce_bcond_neg_offsets_[ub + 1]; ++i) {
                const int bj = bce_bcond_neg_bidx_[static_cast<std::size_t>(i)];
                const int forb = bce_bcond_neg_val_[static_cast<std::size_t>(i)];
                if (bj == bi) {
                    if (cur_u == forb) return false;
                    continue;
                }
                if (temp_relaxed_stamp_[static_cast<std::size_t>(bj)] == rb_stamp_) continue;
                if (cur_black_[static_cast<std::size_t>(bj)] != forb) continue;
                if (is_first_hop) return false;
                if (!op_coeffects_black(op_id, bj)) return false;
            }
        }
        return true;
    };

    const bool surplus_donor_aware =
        enable_v25_rb_ &&
        !black_is_global_pot_.empty() &&
        (black_is_global_pot_[static_cast<std::size_t>(bi)] != 0U) &&
        !op_xfer_donor_bi_.empty();
    const bool resource_aware =
        (enable_v18_ && (black_has_ni_cost_[static_cast<std::size_t>(bi)] != 0)) ||
        surplus_donor_aware;
    auto edge_cost_for_repair = [&](int op_id) noexcept -> int {
        const int base_c = edge_resource_cost(bi, op_id);
        if (!surplus_donor_aware) return base_c;
        const int dbi = static_cast<int>(op_xfer_donor_bi_[static_cast<std::size_t>(op_id)]);
        if (dbi < 0 || dbi == bi) return base_c * 64;
        const auto& hvec = black_pot_height_[static_cast<std::size_t>(dbi)];
        const int cur_dval = cur_black_[static_cast<std::size_t>(dbi)];
        const int dh = (!hvec.empty() && cur_dval >= 0 && cur_dval < static_cast<int>(hvec.size()))
                           ? hvec[static_cast<std::size_t>(cur_dval)]
                           : cur_dval;
        const int capped_dh = std::clamp(dh, 0, 32);
        const int low_pen = (dh <= 1) ? 48 : 0;
        return base_c * 64 + low_pen + (32 - capped_dh);
    };

    // Pass 1: Strict black-feasible shortest path (resource-cost-aware when co-effecting ni-resource)
    {
        const int bs = bump_bfs_stamp();
        bool found = false;
        int reached_target = target_val;

        if (resource_aware) {
            heap.clear();
            val_stamp[static_cast<std::size_t>(start_val)] = bs;
            dist[static_cast<std::size_t>(start_val)] = 0;
            par_val[static_cast<std::size_t>(start_val)] = -1;
            par_op[static_cast<std::size_t>(start_val)] = -1;
            par_bce[static_cast<std::size_t>(start_val)] = -1;
            auto heap_cmp = [](const std::pair<int, int>& a, const std::pair<int, int>& b) noexcept {
                return a.first > b.first; // min-heap by distance
            };
            heap.emplace_back(0, start_val);
            bool wild_hop2_done = false;
            while (!heap.empty()) {
                std::pop_heap(heap.begin(), heap.end(), heap_cmp);
                const auto [du, u] = heap.back();
                heap.pop_back();
                if (du > dist[static_cast<std::size_t>(u)]) continue;
                if (is_target(u)) {
                    reached_target = u;
                    found = true;
                    break;
                }
                const bool is_first_hop = (u == start_val);
                auto relax_p1_dijk = [&](const DtgEdge& e) {
                    if (e.dst == u) return;
                    if (!is_edge_red_sat(e.op_id, e.bce_id)) return;
                    if (e.has_other_bpre && !other_black_ok_for_bfs(e.op_id, e.bce_id, u, is_first_hop)) {
                        return;
                    }
                    const int nd = du + edge_cost_for_repair(e.op_id);
                    if (val_stamp[static_cast<std::size_t>(e.dst)] != bs ||
                        nd < dist[static_cast<std::size_t>(e.dst)]) {
                        val_stamp[static_cast<std::size_t>(e.dst)] = bs;
                        dist[static_cast<std::size_t>(e.dst)] = nd;
                        par_val[static_cast<std::size_t>(e.dst)] = u;
                        par_op[static_cast<std::size_t>(e.dst)] = e.op_id;
                        par_bce[static_cast<std::size_t>(e.dst)] = e.bce_id;
                        heap.emplace_back(nd, e.dst);
                        std::push_heap(heap.begin(), heap.end(), heap_cmp);
                    }
                };
                const int eb = dtg_edge_offsets_[static_cast<std::size_t>(base + u)];
                const int ee = dtg_edge_offsets_[static_cast<std::size_t>(base + u) + 1];
                for (int ei = eb; ei < ee; ++ei) {
                    relax_p1_dijk(dtg_edges_[static_cast<std::size_t>(ei)]);
                }
                if (!wed.empty() && (wild_self_neg || is_first_hop || !wild_hop2_done)) {
                    if (!is_first_hop) wild_hop2_done = true;
                    for (const DtgEdge& e : wed) {
                        relax_p1_dijk(e);
                    }
                }
            }
        } else {
            q.clear();
            val_stamp[static_cast<std::size_t>(start_val)] = bs;
            par_val[static_cast<std::size_t>(start_val)] = -1;
            par_op[static_cast<std::size_t>(start_val)] = -1;
            par_bce[static_cast<std::size_t>(start_val)] = -1;
            q.push_back(start_val);

            bool wild_hop2_done = false;
            for (std::size_t qi = 0; qi < q.size() && !found; ++qi) {
                const int u = q[qi];
                const bool is_first_hop = (u == start_val);
                auto relax_p1_bfs = [&](const DtgEdge& e) -> bool {
                    if (e.dst == u || val_stamp[static_cast<std::size_t>(e.dst)] == bs) return false;
                    if (!is_edge_red_sat(e.op_id, e.bce_id)) return false;
                    if (e.has_other_bpre && !other_black_ok_for_bfs(e.op_id, e.bce_id, u, is_first_hop)) {
                        return false;
                    }
                    val_stamp[static_cast<std::size_t>(e.dst)] = bs;
                    par_val[static_cast<std::size_t>(e.dst)] = u;
                    par_op[static_cast<std::size_t>(e.dst)] = e.op_id;
                    par_bce[static_cast<std::size_t>(e.dst)] = e.bce_id;
                    if (is_target(e.dst)) {
                        reached_target = e.dst;
                        found = true;
                        return true;
                    }
                    q.push_back(e.dst);
                    return false;
                };
                const int eb = dtg_edge_offsets_[static_cast<std::size_t>(base + u)];
                const int ee = dtg_edge_offsets_[static_cast<std::size_t>(base + u) + 1];
                for (int ei = eb; ei < ee; ++ei) {
                    if (relax_p1_bfs(dtg_edges_[static_cast<std::size_t>(ei)])) break;
                }
                if (!found && !wed.empty() && (wild_self_neg || is_first_hop || !wild_hop2_done)) {
                    if (!is_first_hop) wild_hop2_done = true;
                    for (const DtgEdge& e : wed) {
                        if (relax_p1_bfs(e)) break;
                    }
                }
            }
        }

        if (found) {
            path_vals.clear();
            path_ops.clear();
            path_bces.clear();
            for (int cur = reached_target; cur != start_val; cur = par_val[static_cast<std::size_t>(cur)]) {
                path_vals.push_back(cur);
                path_ops.push_back(par_op[static_cast<std::size_t>(cur)]);
                path_bces.push_back(par_bce[static_cast<std::size_t>(cur)]);
            }
            std::reverse(path_vals.begin(), path_vals.end());
            std::reverse(path_ops.begin(), path_ops.end());
            std::reverse(path_bces.begin(), path_bces.end());

            bool exec_ok = true;
            for (std::size_t i = 0; i < path_vals.size(); ++i) {
                if (out_rb_plan.size() >= step_cap) {
                    exec_ok = false;
                    break;
                }
                const int u = cur_black_[static_cast<std::size_t>(bi)];
                const int dst = path_vals[i];
                if (u == dst) continue;
                int chosen_op = path_ops[i];
                int chosen_bce = path_bces[i];
                if ((surplus_donor_aware && i > 0) ||
                    !(is_edge_red_sat(chosen_op, chosen_bce) && is_edge_black_sat(chosen_op, chosen_bce))) {
                    // Dynamically locate matching transition for updated co-effect state (e.g. updated fuel level)
                    chosen_op = -1;
                    chosen_bce = -1;
                    int best_cost = std::numeric_limits<int>::max();
                    auto try_cand = [&](const DtgEdge& e) -> bool {
                        if (is_edge_red_sat(e.op_id, e.bce_id) && is_edge_black_sat(e.op_id, e.bce_id)) {
                            if (!resource_aware) {
                                chosen_op = e.op_id;
                                chosen_bce = e.bce_id;
                                return true;
                            }
                            const int ec = edge_cost_for_repair(e.op_id);
                            if (ec < best_cost) {
                                best_cost = ec;
                                chosen_op = e.op_id;
                                chosen_bce = e.bce_id;
                                if (!surplus_donor_aware && ec <= 1) return true;
                            }
                        }
                        return false;
                    };
                    const int eb = dtg_edge_offsets_[static_cast<std::size_t>(base + u)];
                    const int ee = dtg_edge_offsets_[static_cast<std::size_t>(base + u) + 1];
                    auto it = std::lower_bound(dtg_edges_.begin() + eb, dtg_edges_.begin() + ee, dst,
                                               [](const DtgEdge& e, int d) { return e.dst < d; });
                    bool early_stop = false;
                    for (; it != dtg_edges_.begin() + ee && it->dst == dst; ++it) {
                        if (try_cand(*it)) {
                            early_stop = true;
                            break;
                        }
                    }
                    if (!early_stop && !wed.empty()) {
                        auto wit = std::lower_bound(wed.begin(), wed.end(), dst,
                                                    [](const DtgEdge& e, int d) { return e.dst < d; });
                        for (; wit != wed.end() && wit->dst == dst; ++wit) {
                            if (try_cand(*wit)) break;
                        }
                    }
                }
                if (chosen_op < 0) {
                    exec_ok = false;
                    break;
                }
                apply_rb_op(chosen_op, out_rb_plan, true);
            }
            if (exec_ok && is_target(cur_black_[static_cast<std::size_t>(bi)])) {
                in_repair_stack_[static_cast<std::size_t>(bi)] = 0;
                return true;
            }
            // P0 Fix: Atomically roll back failed Pass 1 mutations before trying Pass 2!
            rollback();
        }
    }

    // Pass 2: Relaxed-other-black BFS + Recursive Topological Repair of blocking black preconditions
    if (depth + 1 < kMaxRepairDepth && out_rb_plan.size() < step_cap) {
        const int cur_start = cur_black_[static_cast<std::size_t>(bi)];
        if (is_target(cur_start)) {
            in_repair_stack_[static_cast<std::size_t>(bi)] = 0;
            return true;
        }
        const int bs = bump_bfs_stamp();
        q.clear();
        val_stamp[static_cast<std::size_t>(cur_start)] = bs;
        par_val[static_cast<std::size_t>(cur_start)] = -1;
        par_op[static_cast<std::size_t>(cur_start)] = -1;
        par_bce[static_cast<std::size_t>(cur_start)] = -1;
        q.push_back(cur_start);

        bool found = false;
        int reached_target = target_val;
        for (std::size_t qi = 0; qi < q.size() && !found; ++qi) {
            const int u = q[qi];
            auto relax_p2 = [&](const DtgEdge& e) -> bool {
                if (e.dst == u || val_stamp[static_cast<std::size_t>(e.dst)] == bs) return false;
                if (!is_edge_red_sat(e.op_id, e.bce_id)) return false;
                // Prefer transitions whose blocking black vars aren't already in our recursion stack
                bool blocked_in_stack = false;
                if (e.has_other_bpre) {
                    const int bpb = op_bpre_offsets_[static_cast<std::size_t>(e.op_id)];
                    const int bpe = op_bpre_offsets_[static_cast<std::size_t>(e.op_id) + 1];
                    for (int pi = bpb; pi < bpe; ++pi) {
                        const int bj = op_bpre_bidx_[static_cast<std::size_t>(pi)];
                        if (bj != bi && temp_relaxed_stamp_[static_cast<std::size_t>(bj)] != rb_stamp_ &&
                            cur_black_[static_cast<std::size_t>(bj)] != op_bpre_val_[static_cast<std::size_t>(pi)] &&
                            in_repair_stack_[static_cast<std::size_t>(bj)]) {
                            blocked_in_stack = true;
                            break;
                        }
                    }
                    if (!blocked_in_stack && e.bce_id >= 0) {
                        const std::size_t ub = static_cast<std::size_t>(e.bce_id);
                        for (int pi = bce_bcond_offsets_[ub]; pi < bce_bcond_offsets_[ub + 1]; ++pi) {
                            const int bj = bce_bcond_bidx_[static_cast<std::size_t>(pi)];
                            if (bj != bi && temp_relaxed_stamp_[static_cast<std::size_t>(bj)] != rb_stamp_ &&
                                cur_black_[static_cast<std::size_t>(bj)] != bce_bcond_val_[static_cast<std::size_t>(pi)] &&
                                in_repair_stack_[static_cast<std::size_t>(bj)]) {
                                blocked_in_stack = true;
                                break;
                            }
                        }
                        for (int pi = bce_bcond_neg_offsets_[ub];
                             !blocked_in_stack && pi < bce_bcond_neg_offsets_[ub + 1]; ++pi) {
                            const int bj = bce_bcond_neg_bidx_[static_cast<std::size_t>(pi)];
                            const int forb = bce_bcond_neg_val_[static_cast<std::size_t>(pi)];
                            if (bj == bi) {
                                if (u == forb) blocked_in_stack = true;
                            } else if (temp_relaxed_stamp_[static_cast<std::size_t>(bj)] != rb_stamp_ &&
                                       cur_black_[static_cast<std::size_t>(bj)] == forb &&
                                       in_repair_stack_[static_cast<std::size_t>(bj)]) {
                                blocked_in_stack = true;
                            }
                        }
                    }
                }
                if (blocked_in_stack) return false;
                val_stamp[static_cast<std::size_t>(e.dst)] = bs;
                par_val[static_cast<std::size_t>(e.dst)] = u;
                par_op[static_cast<std::size_t>(e.dst)] = e.op_id;
                par_bce[static_cast<std::size_t>(e.dst)] = e.bce_id;
                if (is_target(e.dst)) {
                    reached_target = e.dst;
                    found = true;
                    return true;
                }
                q.push_back(e.dst);
                return false;
            };
            const int eb = dtg_edge_offsets_[static_cast<std::size_t>(base + u)];
            const int ee = dtg_edge_offsets_[static_cast<std::size_t>(base + u) + 1];
            for (int ei = eb; ei < ee; ++ei) {
                if (relax_p2(dtg_edges_[static_cast<std::size_t>(ei)])) break;
            }
            if (!found && !wed.empty() && (wild_self_neg || u == cur_start)) {
                for (const DtgEdge& e : wed) {
                    if (relax_p2(e)) break;
                }
            }
        }

        if (found) {
            path_vals.clear();
            path_ops.clear();
            path_bces.clear();
            for (int cur = reached_target; cur != cur_start; cur = par_val[static_cast<std::size_t>(cur)]) {
                path_vals.push_back(cur);
                path_ops.push_back(par_op[static_cast<std::size_t>(cur)]);
                path_bces.push_back(par_bce[static_cast<std::size_t>(cur)]);
            }
            std::reverse(path_vals.begin(), path_vals.end());
            std::reverse(path_ops.begin(), path_ops.end());
            std::reverse(path_bces.begin(), path_bces.end());

            bool exec_ok = true;
            for (std::size_t i = 0; i < path_vals.size(); ++i) {
                if (out_rb_plan.size() >= step_cap) {
                    exec_ok = false;
                    break;
                }
                const int u = cur_black_[static_cast<std::size_t>(bi)];
                const int dst = path_vals[i];
                if (is_target(u)) break;
                if (u == dst) continue;

                // Pick best op for (u -> dst): if one is already black-sat, use it directly
                // (when surplus_donor_aware, scan all (u -> dst) edges to maximize donor potential height).
                int chosen_op = path_ops[i];
                int chosen_bce = path_bces[i];
                if (surplus_donor_aware ||
                    !(is_edge_red_sat(chosen_op, chosen_bce) && is_edge_black_sat(chosen_op, chosen_bce))) {
                    bool found_sat = false;
                    int best_sat_cost = std::numeric_limits<int>::max();
                    int best_unsat_op = chosen_op;
                    int best_unsat_bce = chosen_bce;
                    int best_unsat_cost =
                        (surplus_donor_aware && is_edge_red_sat(chosen_op, chosen_bce))
                            ? edge_cost_for_repair(chosen_op)
                            : std::numeric_limits<int>::max();
                    auto try_p2_edge = [&](const DtgEdge& e) -> bool {
                        if (!is_edge_red_sat(e.op_id, e.bce_id)) return false;
                        if (is_edge_black_sat(e.op_id, e.bce_id)) {
                            if (!surplus_donor_aware) {
                                chosen_op = e.op_id;
                                chosen_bce = e.bce_id;
                                found_sat = true;
                                return true;
                            }
                            const int ec = edge_cost_for_repair(e.op_id);
                            if (!found_sat || ec < best_sat_cost) {
                                found_sat = true;
                                best_sat_cost = ec;
                                chosen_op = e.op_id;
                                chosen_bce = e.bce_id;
                            }
                        } else if (surplus_donor_aware && !found_sat) {
                            const int ec = edge_cost_for_repair(e.op_id);
                            if (ec < best_unsat_cost) {
                                best_unsat_cost = ec;
                                best_unsat_op = e.op_id;
                                best_unsat_bce = e.bce_id;
                            }
                        }
                        return false;
                    };
                    const int eb = dtg_edge_offsets_[static_cast<std::size_t>(base + u)];
                    const int ee = dtg_edge_offsets_[static_cast<std::size_t>(base + u) + 1];
                    auto it = std::lower_bound(dtg_edges_.begin() + eb, dtg_edges_.begin() + ee, dst,
                                               [](const DtgEdge& e, int d) { return e.dst < d; });
                    bool early_stop = false;
                    for (; it != dtg_edges_.begin() + ee && it->dst == dst; ++it) {
                        if (try_p2_edge(*it)) {
                            early_stop = true;
                            break;
                        }
                    }
                    if (!early_stop && !wed.empty()) {
                        auto wit = std::lower_bound(wed.begin(), wed.end(), dst,
                                                    [](const DtgEdge& e, int d) { return e.dst < d; });
                        for (; wit != wed.end() && wit->dst == dst; ++wit) {
                            if (try_p2_edge(*wit)) break;
                        }
                    }
                    if (!found_sat && surplus_donor_aware) {
                        chosen_op = best_unsat_op;
                        chosen_bce = best_unsat_bce;
                    }
                }
                if (!is_edge_red_sat(chosen_op, chosen_bce)) {
                    exec_ok = false;
                    break;
                }

                // Repair any unsatisfied OTHER black preconditions in topological order
                const int bpb = op_bpre_offsets_[static_cast<std::size_t>(chosen_op)];
                const int bpe = op_bpre_offsets_[static_cast<std::size_t>(chosen_op) + 1];
                bool sub_ok = true;
                for (int pi = bpb; pi < bpe; ++pi) {
                    const int bj = op_bpre_bidx_[static_cast<std::size_t>(pi)];
                    if (bj == bi || temp_relaxed_stamp_[static_cast<std::size_t>(bj)] == rb_stamp_) continue;
                    const int req = op_bpre_val_[static_cast<std::size_t>(pi)];
                    if (cur_black_[static_cast<std::size_t>(bj)] != req) {
                        if (!repair_black_var(bj, req, depth + 1, step_cap, out_rb_plan)) {
                            sub_ok = false;
                            break;
                        }
                    }
                }
                if (sub_ok && chosen_bce >= 0) {
                    const std::size_t ub = static_cast<std::size_t>(chosen_bce);
                    for (int pi = bce_bcond_offsets_[ub]; pi < bce_bcond_offsets_[ub + 1]; ++pi) {
                        const int bj = bce_bcond_bidx_[static_cast<std::size_t>(pi)];
                        if (bj == bi || temp_relaxed_stamp_[static_cast<std::size_t>(bj)] == rb_stamp_) continue;
                        const int req = bce_bcond_val_[static_cast<std::size_t>(pi)];
                        if (cur_black_[static_cast<std::size_t>(bj)] != req) {
                            if (!repair_black_var(bj, req, depth + 1, step_cap, out_rb_plan)) {
                                sub_ok = false;
                                break;
                            }
                        }
                    }
                    for (int pi = bce_bcond_neg_offsets_[ub];
                         sub_ok && pi < bce_bcond_neg_offsets_[ub + 1]; ++pi) {
                        const int bj = bce_bcond_neg_bidx_[static_cast<std::size_t>(pi)];
                        if (bj == bi || temp_relaxed_stamp_[static_cast<std::size_t>(bj)] == rb_stamp_) continue;
                        const int forb = bce_bcond_neg_val_[static_cast<std::size_t>(pi)];
                        if (cur_black_[static_cast<std::size_t>(bj)] == forb) {
                            if (!repair_black_var(bj, forb, depth + 1, step_cap, out_rb_plan, true)) {
                                sub_ok = false;
                                break;
                            }
                        }
                    }
                }
                if (!sub_ok) {
                    exec_ok = false;
                    break;
                }
                if (is_target(cur_black_[static_cast<std::size_t>(bi)])) break;
                if (!is_edge_black_sat(chosen_op, chosen_bce) || !is_edge_red_sat(chosen_op, chosen_bce)) {
                    exec_ok = false;
                    break;
                }
                apply_rb_op(chosen_op, out_rb_plan, true);
            }
            if (exec_ok && is_target(cur_black_[static_cast<std::size_t>(bi)])) {
                in_repair_stack_[static_cast<std::size_t>(bi)] = 0;
                return true;
            }
            // P0 Fix: Atomically roll back failed Pass 2 / recursive repair mutations!
            rollback();
        }
    }

    in_repair_stack_[static_cast<std::size_t>(bi)] = 0;
    return false;
}

double RedBlackEngine::evaluate(const WorkingState& ws,
                                const std::uint64_t* packed,
                                std::vector<int>& out_rb_plan,
                                std::vector<int>& out_pref_ops) {
    out_rb_plan.clear();
    out_pref_ops.clear();

    if (!run_base_rpg(packed, rp_ops_buf_, rb_dead_end_active_)) {
        return DEAD_END; // Exact sound delete-relaxation dead end!
    }
    if (rp_ops_buf_.empty()) {
        return 0.0;
    }
    if (rb_dead_end_active_ && check_rb_dead_end(packed)) {
        return DEAD_END; // 100% sound fixed-point non-invertible DTG / carrier-resource dead end!
    }

    if (rb_stamp_ >= std::numeric_limits<int>::max() - 4) {
        std::fill(red_atom_stamp_.begin(), red_atom_stamp_.end(), 0);
        std::fill(temp_relaxed_stamp_.begin(), temp_relaxed_stamp_.end(), 0);
        if (has_cap_release_) {
            std::fill(red_fact_released_stamp_.begin(), red_fact_released_stamp_.end(), 0);
            std::fill(blocked_cap_black_stamp_.begin(), blocked_cap_black_stamp_.end(), 0);
        }
        rb_stamp_ = 1;
    } else {
        ++rb_stamp_;
    }
    rb_black_undo_.clear();
    rb_red_undo_.clear();
    if (has_cap_release_) rb_release_undo_.clear();

    for (int v = 0; v < num_vars_; ++v) {
        const int val = fdr_.read_var_packed(packed, v);
        const int bi = var_to_black_[static_cast<std::size_t>(v)];
        if (bi >= 0) {
            cur_black_[static_cast<std::size_t>(bi)] = val;
        } else {
            red_atom_stamp_[static_cast<std::size_t>(var_atom_offset_[static_cast<std::size_t>(v)] + val)] = rb_stamp_;
        }
    }

    // Schedule ONLY productive ops (ops adding a red fact or modifying a goal black variable without
    // consuming a non-goal non-invertible resource). Pure transport/resource ops (e.g. drive/move)
    // are synthesized dynamically by repair_black_var using current fuel/time/clear black state!
    const std::size_t num_rp = rp_ops_buf_.size();
    pending_rp_.assign(num_rp, 0);
    std::size_t remaining_rp = 0;
    for (std::size_t i = 0; i < num_rp; ++i) {
        const int op_id = rp_ops_buf_[i];
        const std::uint8_t prod = op_is_productive_[static_cast<std::size_t>(op_id)];
        if (prod == 1U || (prod == 2U && !has_cap_release_)) {
            pending_rp_[i] = 1;
            ++remaining_rp;
            if (has_cap_release_ && is_red_sat(op_id)) {
                // Check if this productive goal/subgoal achiever is concretely blocked ONLY by
                // a single black capacity/counter variable with capacity-freeing release ops.
                int blocked_bi = -1;
                int blocked_cnt = 0;
                const int bpb0 = op_bpre_offsets_[static_cast<std::size_t>(op_id)];
                const int bpe0 = op_bpre_offsets_[static_cast<std::size_t>(op_id) + 1];
                for (int pi = bpb0; pi < bpe0; ++pi) {
                    const int bi = op_bpre_bidx_[static_cast<std::size_t>(pi)];
                    if (cur_black_[static_cast<std::size_t>(bi)] != op_bpre_val_[static_cast<std::size_t>(pi)]) {
                        blocked_bi = bi;
                        ++blocked_cnt;
                    }
                }
                if (blocked_cnt == 1 && blocked_bi >= 0 &&
                    black_has_release_ops_[static_cast<std::size_t>(blocked_bi)]) {
                    blocked_cap_black_stamp_[static_cast<std::size_t>(blocked_bi)] = rb_stamp_;
                }
            }
        }
    }
    const std::size_t step_cap =
        enable_v25_rb_
            ? std::min<std::size_t>(1024, std::max<std::size_t>(512, num_rp * 4 + 64))
            : std::min<std::size_t>(512, num_rp * 4 + 64);
    out_rb_plan.reserve(std::min<std::size_t>(step_cap, num_rp * 2 + 16));

    const bool use_ce_repair = enable_v25_rb_ && has_compiled_ce_rpg_;

    auto is_ce_effect_done = [&](std::uint8_t kind, int ce_idx) noexcept -> bool {
        if (kind == 1U) {
            const int ab = rce_radd_offsets_[static_cast<std::size_t>(ce_idx)];
            const int ae = rce_radd_offsets_[static_cast<std::size_t>(ce_idx) + 1];
            for (int ai = ab; ai < ae; ++ai) {
                if (red_atom_stamp_[static_cast<std::size_t>(rce_radd_atoms_[static_cast<std::size_t>(ai)])] !=
                    rb_stamp_) {
                    return false;
                }
            }
            return true;
        }
        if (kind == 2U) {
            const int bi = bce_bidx_[static_cast<std::size_t>(ce_idx)];
            const int dst = bce_dst_[static_cast<std::size_t>(ce_idx)];
            if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) {
                const int v = black_vars_[static_cast<std::size_t>(bi)];
                return red_atom_stamp_[static_cast<std::size_t>(
                           var_atom_offset_[static_cast<std::size_t>(v)] + dst)] == rb_stamp_;
            }
            return cur_black_[static_cast<std::size_t>(bi)] == dst;
        }
        return true;
    };

    auto is_ce_red_ready = [&](std::uint8_t kind, int ce_idx) noexcept -> bool {
        if (kind == 1U) return is_rce_red_sat(ce_idx);
        if (kind == 2U) return is_bce_red_sat(ce_idx);
        return true;
    };

    auto is_ce_black_ready = [&](std::uint8_t kind, int ce_idx) noexcept -> bool {
        if (kind == 1U) return is_rce_black_sat(ce_idx);
        if (kind == 2U) return is_bce_black_sat(ce_idx);
        return true;
    };

    auto count_ce_unsat_bp = [&](std::uint8_t kind, int ce_idx) noexcept -> int {
        int cnt = 0;
        const std::size_t uc = static_cast<std::size_t>(ce_idx);
        if (kind == 1U) {
            for (int pi = rce_bcond_offsets_[uc]; pi < rce_bcond_offsets_[uc + 1]; ++pi) {
                const int bi = rce_bcond_bidx_[static_cast<std::size_t>(pi)];
                if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] != rb_stamp_ &&
                    cur_black_[static_cast<std::size_t>(bi)] != rce_bcond_val_[static_cast<std::size_t>(pi)]) {
                    ++cnt;
                }
            }
            for (int pi = rce_bcond_neg_offsets_[uc]; pi < rce_bcond_neg_offsets_[uc + 1]; ++pi) {
                const int bi = rce_bcond_neg_bidx_[static_cast<std::size_t>(pi)];
                if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] != rb_stamp_ &&
                    cur_black_[static_cast<std::size_t>(bi)] == rce_bcond_neg_val_[static_cast<std::size_t>(pi)]) {
                    ++cnt;
                }
            }
        } else if (kind == 2U) {
            for (int pi = bce_bcond_offsets_[uc]; pi < bce_bcond_offsets_[uc + 1]; ++pi) {
                const int bi = bce_bcond_bidx_[static_cast<std::size_t>(pi)];
                if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] != rb_stamp_ &&
                    cur_black_[static_cast<std::size_t>(bi)] != bce_bcond_val_[static_cast<std::size_t>(pi)]) {
                    ++cnt;
                }
            }
            for (int pi = bce_bcond_neg_offsets_[uc]; pi < bce_bcond_neg_offsets_[uc + 1]; ++pi) {
                const int bi = bce_bcond_neg_bidx_[static_cast<std::size_t>(pi)];
                if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] != rb_stamp_ &&
                    cur_black_[static_cast<std::size_t>(bi)] == bce_bcond_neg_val_[static_cast<std::size_t>(pi)]) {
                    ++cnt;
                }
            }
        }
        return cnt;
    };

    auto relax_black_req = [&](int bi, int val, bool is_neg) noexcept {
        relax_black_var(bi);
        const int v = black_vars_[static_cast<std::size_t>(bi)];
        const int off = var_atom_offset_[static_cast<std::size_t>(v)];
        if (!is_neg) {
            red_atom_stamp_[static_cast<std::size_t>(off + val)] = rb_stamp_;
        } else {
            const int ds = var_domain_size_[static_cast<std::size_t>(v)];
            int pick_w = -1;
            for (int w = 0; w < ds; ++w) {
                if (w != val && red_atom_stamp_[static_cast<std::size_t>(off + w)] == rb_stamp_) {
                    pick_w = w;
                    break;
                }
            }
            if (pick_w < 0) {
                for (int w = 0; w < ds; ++w) {
                    if (w != val && atom_rpg_stamp_[static_cast<std::size_t>(off + w)] == rpg_stamp_) {
                        pick_w = w;
                        break;
                    }
                }
            }
            if (pick_w < 0) pick_w = (val == 0) ? 1 : 0;
            red_atom_stamp_[static_cast<std::size_t>(off + pick_w)] = rb_stamp_;
        }
    };

    auto append_ce_reqs = [&](std::uint8_t kind, int ce_idx, std::vector<RbBlackReq>& dst) {
        const std::size_t uc = static_cast<std::size_t>(ce_idx);
        if (kind == 1U) {
            for (int pi = rce_bcond_offsets_[uc]; pi < rce_bcond_offsets_[uc + 1]; ++pi) {
                dst.push_back(RbBlackReq{rce_bcond_bidx_[static_cast<std::size_t>(pi)],
                                         rce_bcond_val_[static_cast<std::size_t>(pi)], 0U});
            }
            for (int pi = rce_bcond_neg_offsets_[uc]; pi < rce_bcond_neg_offsets_[uc + 1]; ++pi) {
                dst.push_back(RbBlackReq{rce_bcond_neg_bidx_[static_cast<std::size_t>(pi)],
                                         rce_bcond_neg_val_[static_cast<std::size_t>(pi)], 1U});
            }
        } else if (kind == 2U) {
            for (int pi = bce_bcond_offsets_[uc]; pi < bce_bcond_offsets_[uc + 1]; ++pi) {
                dst.push_back(RbBlackReq{bce_bcond_bidx_[static_cast<std::size_t>(pi)],
                                         bce_bcond_val_[static_cast<std::size_t>(pi)], 0U});
            }
            for (int pi = bce_bcond_neg_offsets_[uc]; pi < bce_bcond_neg_offsets_[uc + 1]; ++pi) {
                dst.push_back(RbBlackReq{bce_bcond_neg_bidx_[static_cast<std::size_t>(pi)],
                                         bce_bcond_neg_val_[static_cast<std::size_t>(pi)], 1U});
            }
        }
    };

    auto reqs_compatible = [&](const std::vector<RbBlackReq>& cur,
                               std::uint8_t kind,
                               int ce_idx) noexcept -> bool {
        auto check_one = [&](int bi, int val, std::uint8_t is_neg) noexcept -> bool {
            for (const auto& r : cur) {
                if (r.bi != bi) continue;
                if (is_neg == 0U && r.is_neg == 0U && r.val != val) return false;
                if (is_neg == 0U && r.is_neg != 0U && r.val == val) return false;
                if (is_neg != 0U && r.is_neg == 0U && r.val == val) return false;
                if (is_neg != 0U && r.is_neg != 0U && r.val != val) return false;
            }
            return true;
        };
        const std::size_t uc = static_cast<std::size_t>(ce_idx);
        if (kind == 1U) {
            for (int pi = rce_bcond_offsets_[uc]; pi < rce_bcond_offsets_[uc + 1]; ++pi) {
                if (!check_one(rce_bcond_bidx_[static_cast<std::size_t>(pi)],
                               rce_bcond_val_[static_cast<std::size_t>(pi)], 0U)) {
                    return false;
                }
            }
            for (int pi = rce_bcond_neg_offsets_[uc]; pi < rce_bcond_neg_offsets_[uc + 1]; ++pi) {
                if (!check_one(rce_bcond_neg_bidx_[static_cast<std::size_t>(pi)],
                               rce_bcond_neg_val_[static_cast<std::size_t>(pi)], 1U)) {
                    return false;
                }
            }
        } else if (kind == 2U) {
            for (int pi = bce_bcond_offsets_[uc]; pi < bce_bcond_offsets_[uc + 1]; ++pi) {
                if (!check_one(bce_bcond_bidx_[static_cast<std::size_t>(pi)],
                               bce_bcond_val_[static_cast<std::size_t>(pi)], 0U)) {
                    return false;
                }
            }
            for (int pi = bce_bcond_neg_offsets_[uc]; pi < bce_bcond_neg_offsets_[uc + 1]; ++pi) {
                if (!check_one(bce_bcond_neg_bidx_[static_cast<std::size_t>(pi)],
                               bce_bcond_neg_val_[static_cast<std::size_t>(pi)], 1U)) {
                    return false;
                }
            }
        }
        return true;
    };

    int rb_conflicts = 0;

    while (remaining_rp > 0 && out_rb_plan.size() < step_cap) {
        // Phase A: Greedy pass — execute any pending relaxed-plan op already red-black applicable
        bool progressed = false;
        for (std::size_t i = 0; i < num_rp; ++i) {
            if (!pending_rp_[i]) continue;
            const int op_id = rp_ops_buf_[i];
            if (!is_red_sat(op_id)) continue;

            // Skip if op has NO black effects (uncond or CE) and ALL its red effects (uncond + CE) are already reached
            const std::size_t uop = static_cast<std::size_t>(op_id);
            const int beb = op_beff_offsets_[uop];
            const int bee = op_beff_offsets_[uop + 1];
            const int bcb = has_black_ces_ ? op_bce_offsets_[uop] : 0;
            const int bce = has_black_ces_ ? op_bce_offsets_[uop + 1] : 0;
            const int reb = op_reff_offsets_[uop];
            const int ree = op_reff_offsets_[uop + 1];
            const int rcb = has_red_ces_ ? op_rce_offsets_[uop] : 0;
            const int rce = has_red_ces_ ? op_rce_offsets_[uop + 1] : 0;

            if (beb == bee && bcb == bce) {
                bool all_red_done = true;
                for (int ri = reb; ri < ree; ++ri) {
                    if (red_atom_stamp_[static_cast<std::size_t>(op_reff_atoms_[static_cast<std::size_t>(ri)])] != rb_stamp_) {
                        all_red_done = false;
                        break;
                    }
                }
                for (int ci = rcb; ci < rce && all_red_done; ++ci) {
                    const int ab = rce_radd_offsets_[static_cast<std::size_t>(ci)];
                    const int ae = rce_radd_offsets_[static_cast<std::size_t>(ci) + 1];
                    for (int ai = ab; ai < ae; ++ai) {
                        if (red_atom_stamp_[static_cast<std::size_t>(rce_radd_atoms_[static_cast<std::size_t>(ai)])] != rb_stamp_) {
                            all_red_done = false;
                            break;
                        }
                    }
                }
                if (all_red_done) {
                    pending_rp_[i] = 0;
                    --remaining_rp;
                    progressed = true;
                    continue;
                }
            }

            if (use_ce_repair && beb == bee && reb == ree && op_rp_ce_head_[uop] >= 0) {
                bool all_needed_ces_done = true;
                for (int node = op_rp_ce_head_[uop]; node >= 0;
                     node = rp_ce_next_[static_cast<std::size_t>(node)]) {
                    const int rop = rp_ce_rops_buf_[static_cast<std::size_t>(node)];
                    if (!is_ce_effect_done(rpg_ce_kind_[static_cast<std::size_t>(rop)],
                                           rpg_ce_idx_[static_cast<std::size_t>(rop)])) {
                        all_needed_ces_done = false;
                        break;
                    }
                }
                if (all_needed_ces_done) {
                    pending_rp_[i] = 0;
                    --remaining_rp;
                    progressed = true;
                    continue;
                }
            }

            if (is_black_sat(op_id)) {
                // v25: If op was extracted for specific CE(s) whose effect is not yet reached,
                // defer in Phase A until those needed CE trigger conditions hold (or Phase B repairs them).
                if (use_ce_repair && op_rp_ce_head_[uop] >= 0) {
                    bool needed_ce_unsat = false;
                    for (int node = op_rp_ce_head_[uop]; node >= 0;
                         node = rp_ce_next_[static_cast<std::size_t>(node)]) {
                        const int rop = rp_ce_rops_buf_[static_cast<std::size_t>(node)];
                        const std::uint8_t kind = rpg_ce_kind_[static_cast<std::size_t>(rop)];
                        const int ce_idx = rpg_ce_idx_[static_cast<std::size_t>(rop)];
                        if (is_ce_effect_done(kind, ce_idx)) continue;
                        if (!is_ce_red_ready(kind, ce_idx) || !is_ce_black_ready(kind, ce_idx)) {
                            needed_ce_unsat = true;
                            break;
                        }
                    }
                    if (needed_ce_unsat) continue;
                }

                // If op has ONLY conditional effects (no unconditional effects), defer in Phase A
                // if none of its CEs currently trigger with a new effect, so earlier ops can enable them first.
                if (beb == bee && reb == ree && (rcb < rce || bcb < bce)) {
                    bool any_ce_useful = false;
                    for (int ci = rcb; ci < rce && !any_ce_useful; ++ci) {
                        if (!is_rce_sat(ci)) continue;
                        const int ab = rce_radd_offsets_[static_cast<std::size_t>(ci)];
                        const int ae = rce_radd_offsets_[static_cast<std::size_t>(ci) + 1];
                        for (int ai = ab; ai < ae; ++ai) {
                            if (red_atom_stamp_[static_cast<std::size_t>(rce_radd_atoms_[static_cast<std::size_t>(ai)])] != rb_stamp_) {
                                any_ce_useful = true;
                                break;
                            }
                        }
                    }
                    for (int ci = bcb; ci < bce && !any_ce_useful; ++ci) {
                        if (!is_bce_sat(ci)) continue;
                        const int bi = bce_bidx_[static_cast<std::size_t>(ci)];
                        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_ ||
                            cur_black_[static_cast<std::size_t>(bi)] != bce_dst_[static_cast<std::size_t>(ci)]) {
                            any_ce_useful = true;
                            break;
                        }
                    }
                    if (!any_ce_useful) continue;
                }
                apply_rb_op(op_id, out_rb_plan);
                pending_rp_[i] = 0;
                --remaining_rp;
                progressed = true;
                if (out_rb_plan.size() >= step_cap) break;
            }
        }
        if (progressed) continue;

        // Phase B: Pick pending op with red preconditions satisfied and FEWEST unsatisfied black preconditions
        // (including black CE trigger conditions of needed CEs when enable_v25_rb_ is active).
        int pick_idx = -1;
        int best_unsat_bp = std::numeric_limits<int>::max();
        int fallback_pick_idx = -1;
        int fallback_unsat_bp = std::numeric_limits<int>::max();
        for (std::size_t i = 0; i < num_rp; ++i) {
            if (!pending_rp_[i]) continue;
            const int oid = rp_ops_buf_[i];
            if (!is_red_sat(oid)) continue;
            int unsat_bp = 0;
            const int bpb0 = op_bpre_offsets_[static_cast<std::size_t>(oid)];
            const int bpe0 = op_bpre_offsets_[static_cast<std::size_t>(oid) + 1];
            for (int pi = bpb0; pi < bpe0; ++pi) {
                const int bi = op_bpre_bidx_[static_cast<std::size_t>(pi)];
                if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] != rb_stamp_ &&
                    cur_black_[static_cast<std::size_t>(bi)] != op_bpre_val_[static_cast<std::size_t>(pi)]) {
                    ++unsat_bp;
                }
            }
            bool ce_red_ok = true;
            if (use_ce_repair && op_rp_ce_head_[static_cast<std::size_t>(oid)] >= 0) {
                for (int node = op_rp_ce_head_[static_cast<std::size_t>(oid)]; node >= 0;
                     node = rp_ce_next_[static_cast<std::size_t>(node)]) {
                    const int rop = rp_ce_rops_buf_[static_cast<std::size_t>(node)];
                    const std::uint8_t kind = rpg_ce_kind_[static_cast<std::size_t>(rop)];
                    const int ce_idx = rpg_ce_idx_[static_cast<std::size_t>(rop)];
                    if (is_ce_effect_done(kind, ce_idx)) continue;
                    if (!is_ce_red_ready(kind, ce_idx)) ce_red_ok = false;
                    unsat_bp += count_ce_unsat_bp(kind, ce_idx);
                }
            }
            if (ce_red_ok) {
                if (unsat_bp < best_unsat_bp) {
                    best_unsat_bp = unsat_bp;
                    pick_idx = static_cast<int>(i);
                    if (unsat_bp <= 1) break;
                }
            } else if (unsat_bp < fallback_unsat_bp) {
                fallback_unsat_bp = unsat_bp;
                fallback_pick_idx = static_cast<int>(i);
            }
        }
        bool pick_ce_red_ok = true;
        if (pick_idx < 0 && fallback_pick_idx >= 0) {
            pick_idx = fallback_pick_idx;
            pick_ce_red_ok = false;
        }
        if (pick_idx < 0) {
            // Only possible if a skipped/deferred producer failed; pick earliest pending op and relax its missing pres
            for (std::size_t i = 0; i < num_rp; ++i) {
                if (pending_rp_[i]) {
                    pick_idx = static_cast<int>(i);
                    break;
                }
            }
            if (pick_idx < 0) break;
            ++rb_conflicts;
            const int op_id = rp_ops_buf_[static_cast<std::size_t>(pick_idx)];
            apply_rb_op(op_id, out_rb_plan);
            pending_rp_[static_cast<std::size_t>(pick_idx)] = 0;
            --remaining_rp;
            continue;
        }

        const int op_id = rp_ops_buf_[static_cast<std::size_t>(pick_idx)];
        const int bpb = op_bpre_offsets_[static_cast<std::size_t>(op_id)];
        const int bpe = op_bpre_offsets_[static_cast<std::size_t>(op_id) + 1];

        bool handled_via_ce_repair = false;
        if (use_ce_repair && op_rp_ce_head_[static_cast<std::size_t>(op_id)] >= 0) {
            rp_op_ces_buf_.clear();
            for (int node = op_rp_ce_head_[static_cast<std::size_t>(op_id)]; node >= 0;
                 node = rp_ce_next_[static_cast<std::size_t>(node)]) {
                const int rop = rp_ce_rops_buf_[static_cast<std::size_t>(node)];
                if (!is_ce_effect_done(rpg_ce_kind_[static_cast<std::size_t>(rop)],
                                       rpg_ce_idx_[static_cast<std::size_t>(rop)])) {
                    rp_op_ces_buf_.push_back(rop);
                }
            }
            if (!rp_op_ces_buf_.empty()) {
                handled_via_ce_repair = true;
                std::reverse(rp_op_ces_buf_.begin(), rp_op_ces_buf_.end());
                const std::size_t num_ce = rp_op_ces_buf_.size();
                rp_op_ce_done_buf_.assign(num_ce, 0U);
                for (std::size_t ci = 0; ci < num_ce && out_rb_plan.size() < step_cap; ++ci) {
                    if (rp_op_ce_done_buf_[ci]) continue;
                    const int rop0 = rp_op_ces_buf_[ci];
                    const std::uint8_t k0 = rpg_ce_kind_[static_cast<std::size_t>(rop0)];
                    const int idx0 = rpg_ce_idx_[static_cast<std::size_t>(rop0)];
                    if (is_ce_effect_done(k0, idx0)) {
                        rp_op_ce_done_buf_[ci] = 1U;
                        continue;
                    }
                    rp_op_ce_done_buf_[ci] = 1U;

                    rp_req_buf_.clear();
                    for (int pi = bpb; pi < bpe; ++pi) {
                        rp_req_buf_.push_back(RbBlackReq{
                            op_bpre_bidx_[static_cast<std::size_t>(pi)],
                            op_bpre_val_[static_cast<std::size_t>(pi)],
                            0U});
                    }
                    append_ce_reqs(k0, idx0, rp_req_buf_);
                    for (std::size_t cj = ci + 1; cj < num_ce; ++cj) {
                        if (rp_op_ce_done_buf_[cj]) continue;
                        const int ropj = rp_op_ces_buf_[cj];
                        const std::uint8_t kj = rpg_ce_kind_[static_cast<std::size_t>(ropj)];
                        const int idxj = rpg_ce_idx_[static_cast<std::size_t>(ropj)];
                        if (is_ce_effect_done(kj, idxj)) {
                            rp_op_ce_done_buf_[cj] = 1U;
                            continue;
                        }
                        if (reqs_compatible(rp_req_buf_, kj, idxj)) {
                            append_ce_reqs(kj, idxj, rp_req_buf_);
                            rp_op_ce_done_buf_[cj] = 1U;
                        }
                    }

                    // Sort in ascending black_rank_ (topological root-first repair order) & deduplicate
                    std::sort(rp_req_buf_.begin(), rp_req_buf_.end(),
                              [](const RbBlackReq& a, const RbBlackReq& b) {
                                  if (a.bi != b.bi) return a.bi < b.bi;
                                  if (a.is_neg != b.is_neg) return a.is_neg < b.is_neg;
                                  return a.val < b.val;
                              });
                    rp_req_buf_.erase(
                        std::unique(rp_req_buf_.begin(), rp_req_buf_.end(),
                                    [](const RbBlackReq& a, const RbBlackReq& b) {
                                        return a.bi == b.bi && a.is_neg == b.is_neg && a.val == b.val;
                                    }),
                        rp_req_buf_.end());

                    for (const auto& req : rp_req_buf_) {
                        const std::size_t ubi = static_cast<std::size_t>(req.bi);
                        if (temp_relaxed_stamp_[ubi] == rb_stamp_) {
                            if (!pick_ce_red_ok) {
                                const int v = black_vars_[ubi];
                                const int off = var_atom_offset_[static_cast<std::size_t>(v)];
                                bool ok = false;
                                if (req.is_neg == 0U) {
                                    ok = (red_atom_stamp_[static_cast<std::size_t>(off + req.val)] == rb_stamp_);
                                } else {
                                    const int ds = var_domain_size_[static_cast<std::size_t>(v)];
                                    for (int w = 0; w < ds; ++w) {
                                        if (w != req.val &&
                                            red_atom_stamp_[static_cast<std::size_t>(off + w)] == rb_stamp_) {
                                            ok = true;
                                            break;
                                        }
                                    }
                                }
                                if (!ok) {
                                    ++rb_conflicts;
                                    relax_black_req(req.bi, req.val, req.is_neg != 0U);
                                }
                            }
                            continue;
                        }
                        const bool unsat = (req.is_neg != 0U) ? (cur_black_[ubi] == req.val)
                                                              : (cur_black_[ubi] != req.val);
                        if (unsat) {
                            if (!repair_black_var(req.bi, req.val, 0, step_cap, out_rb_plan,
                                                  req.is_neg != 0U)) {
                                ++rb_conflicts;
                                if (has_cap_release_ && black_has_release_ops_[ubi]) {
                                    blocked_cap_black_stamp_[ubi] = rb_stamp_;
                                }
                                relax_black_req(req.bi, req.val, req.is_neg != 0U);
                            }
                        }
                    }

                    bool all_req_sat = true;
                    for (const auto& req : rp_req_buf_) {
                        const std::size_t ubi = static_cast<std::size_t>(req.bi);
                        if (temp_relaxed_stamp_[ubi] == rb_stamp_) continue;
                        const bool unsat = (req.is_neg != 0U) ? (cur_black_[ubi] == req.val)
                                                              : (cur_black_[ubi] != req.val);
                        if (unsat) {
                            all_req_sat = false;
                            break;
                        }
                    }
                    if (!all_req_sat) {
                        ++rb_conflicts;
                        for (const auto& req : rp_req_buf_) {
                            const std::size_t ubi = static_cast<std::size_t>(req.bi);
                            if (temp_relaxed_stamp_[ubi] == rb_stamp_) continue;
                            const bool unsat = (req.is_neg != 0U) ? (cur_black_[ubi] == req.val)
                                                                  : (cur_black_[ubi] != req.val);
                            if (unsat) {
                                relax_black_req(req.bi, req.val, req.is_neg != 0U);
                            }
                        }
                    }
                    if (!pick_ce_red_ok) ++rb_conflicts;
                    apply_rb_op(op_id, out_rb_plan);
                }
            }
        }

        if (!handled_via_ce_repair) {
            for (int pi = bpb; pi < bpe; ++pi) {
                const int bi = op_bpre_bidx_[static_cast<std::size_t>(pi)];
                if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) continue;
                const int req = op_bpre_val_[static_cast<std::size_t>(pi)];
                if (cur_black_[static_cast<std::size_t>(bi)] != req) {
                    if (!repair_black_var(bi, req, 0, step_cap, out_rb_plan)) {
                        ++rb_conflicts;
                        if (has_cap_release_ && black_has_release_ops_[static_cast<std::size_t>(bi)]) {
                            blocked_cap_black_stamp_[static_cast<std::size_t>(bi)] = rb_stamp_;
                        }
                        relax_black_var(bi);
                        const int v = black_vars_[static_cast<std::size_t>(bi)];
                        red_atom_stamp_[static_cast<std::size_t>(var_atom_offset_[static_cast<std::size_t>(v)] + req)] = rb_stamp_;
                    }
                }
            }

            // If a second black repair displaced an earlier black precondition, try one quick re-check or relax
            if (!is_black_sat(op_id)) {
                ++rb_conflicts;
                for (int pi = bpb; pi < bpe; ++pi) {
                    const int bi = op_bpre_bidx_[static_cast<std::size_t>(pi)];
                    if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) continue;
                    const int req = op_bpre_val_[static_cast<std::size_t>(pi)];
                    if (cur_black_[static_cast<std::size_t>(bi)] != req) {
                        relax_black_var(bi);
                        const int v = black_vars_[static_cast<std::size_t>(bi)];
                        red_atom_stamp_[static_cast<std::size_t>(var_atom_offset_[static_cast<std::size_t>(v)] + req)] = rb_stamp_;
                    }
                }
            }
            apply_rb_op(op_id, out_rb_plan);
        }
        pending_rp_[static_cast<std::size_t>(pick_idx)] = 0;
        --remaining_rp;
    }

    // Account for any unexecuted ops if step_cap was reached
    if (remaining_rp > 0) {
        rb_conflicts += static_cast<int>(remaining_rp);
    }

    // Phase C: Repair black goal variables in descending black_rank_ (leaves before roots),
    // and verify temporarily-relaxed / negative goal variables in red_atom_stamp_.
    for (int gi : black_goal_order_) {
        const std::size_t ugi = static_cast<std::size_t>(gi);
        const int v = goal_vars_[ugi];
        const int bi = var_to_black_[static_cast<std::size_t>(v)];
        const int gval = goal_vals_[ugi];
        const bool is_neg = (goal_is_neg_[ugi] != 0U);
        if (temp_relaxed_stamp_[static_cast<std::size_t>(bi)] == rb_stamp_) {
            const int off = var_atom_offset_[static_cast<std::size_t>(v)];
            if (!is_neg) {
                if (red_atom_stamp_[static_cast<std::size_t>(off + gval)] != rb_stamp_) {
                    ++rb_conflicts;
                }
            } else {
                const int ds = var_domain_size_[static_cast<std::size_t>(v)];
                bool any_ok = false;
                for (int w = 0; w < ds; ++w) {
                    if (w != gval && red_atom_stamp_[static_cast<std::size_t>(off + w)] == rb_stamp_) {
                        any_ok = true;
                        break;
                    }
                }
                if (!any_ok) ++rb_conflicts;
            }
            continue;
        }
        const bool need_repair = is_neg ? (cur_black_[static_cast<std::size_t>(bi)] == gval)
                                        : (cur_black_[static_cast<std::size_t>(bi)] != gval);
        if (need_repair) {
            if (!repair_black_var(bi, gval, 0, step_cap, out_rb_plan, is_neg)) {
                ++rb_conflicts;
                if (has_cap_release_ && black_has_release_ops_[static_cast<std::size_t>(bi)]) {
                    blocked_cap_black_stamp_[static_cast<std::size_t>(bi)] = rb_stamp_;
                }
            }
        }
    }
    if (has_mv_neg_goals_) {
        for (std::size_t gi = 0; gi < goal_vars_.size(); ++gi) {
            if (goal_is_neg_[gi] == 0U) continue;
            const int v = goal_vars_[gi];
            if (var_to_black_[static_cast<std::size_t>(v)] >= 0) continue;
            const int forb = goal_vals_[gi];
            const int off = var_atom_offset_[static_cast<std::size_t>(v)];
            const int ds = var_domain_size_[static_cast<std::size_t>(v)];
            bool any_ok = false;
            for (int w = 0; w < ds; ++w) {
                if (w != forb && red_atom_stamp_[static_cast<std::size_t>(off + w)] == rb_stamp_) {
                    any_ok = true;
                    break;
                }
            }
            if (!any_ok) ++rb_conflicts;
        }
    }

    // Collect concretely applicable preferred operators from out_rb_plan
    if (pref_stamp_ >= std::numeric_limits<int>::max() - 4) {
        std::fill(op_pref_stamp_.begin(), op_pref_stamp_.end(), 0);
        pref_stamp_ = 1;
    } else {
        ++pref_stamp_;
    }
    const int ps = pref_stamp_;
    for (int op_id : out_rb_plan) {
        if (op_pref_stamp_[static_cast<std::size_t>(op_id)] == ps) continue;
        if (task_.is_applicable(task_.operators[static_cast<std::size_t>(op_id)], ws)) {
            op_pref_stamp_[static_cast<std::size_t>(op_id)] = ps;
            out_pref_ops.push_back(op_id);
        }
    }
    if (has_cap_release_) {
        const int num_black = static_cast<int>(black_vars_.size());
        for (int bi = 0; bi < num_black; ++bi) {
            if (blocked_cap_black_stamp_[static_cast<std::size_t>(bi)] != rb_stamp_) continue;
            const int v = black_vars_[static_cast<std::size_t>(bi)];
            const int start_val = fdr_.read_var_packed(packed, v);
            const int base = dtg_node_offset_[static_cast<std::size_t>(bi)];
            const int eb = dtg_edge_offsets_[static_cast<std::size_t>(base + start_val)];
            const int ee = dtg_edge_offsets_[static_cast<std::size_t>(base + start_val) + 1];
            for (int ei = eb; ei < ee; ++ei) {
                const int op_id = dtg_edges_[static_cast<std::size_t>(ei)].op_id;
                if (op_release_atom_[static_cast<std::size_t>(op_id)] < 0) continue;
                if (op_pref_stamp_[static_cast<std::size_t>(op_id)] == ps) continue;
                if (task_.is_applicable(task_.operators[static_cast<std::size_t>(op_id)], ws)) {
                    op_pref_stamp_[static_cast<std::size_t>(op_id)] = ps;
                    out_pref_ops.push_back(op_id);
                }
            }
        }
    }
    if (out_pref_ops.empty()) {
        for (int op_id : rp_ops_buf_) {
            if (op_pref_stamp_[static_cast<std::size_t>(op_id)] == ps) continue;
            if (task_.is_applicable(task_.operators[static_cast<std::size_t>(op_id)], ws)) {
                op_pref_stamp_[static_cast<std::size_t>(op_id)] = ps;
                out_pref_ops.push_back(op_id);
            }
        }
    }

    const double h_val = static_cast<double>(out_rb_plan.size()) + 4.0 * static_cast<double>(rb_conflicts);
    return (h_val > 0.0) ? h_val : 1.0;
}

bool RedBlackEngine::run(const WorkingState& ws0,
                         const RedBlackOptions& opts,
                         SearchResult& out_res,
                         int* out_best_goals,
                         int* out_best_lm) {
    last_peak_edges_ = 0;
    last_recycled_edges_ = 0;
    last_nov1_resets_ = 0;
    if (!active_) return false;
    if (task_.is_goal(ws0)) {
        out_res.status = SearchStatus::Solved;
        out_res.plan.clear();
        out_res.plan_cost = 0.0;
        out_res.phase = opts.phase_name;
        return true;
    }

    const bool saved_cap_release = has_cap_release_;
    has_cap_release_ = saved_cap_release && opts.use_v26_heur;
    const bool saved_v25_rb = enable_v25_rb_;
    enable_v25_rb_ = enable_v25_rb_ && opts.use_v25_rb;
    struct FlagRestore {
        bool& cap_flag;
        bool orig_cap;
        bool& v25_flag;
        bool orig_v25;
        ~FlagRestore() noexcept {
            cap_flag = orig_cap;
            v25_flag = orig_v25;
        }
    } flag_restore{has_cap_release_, saved_cap_release, enable_v25_rb_, saved_v25_rb};

    const int words_per_state = fdr_.words_per_state();
    const bool use_lm = opts.use_landmarks && lm_graph_.is_active();
    const std::size_t lm_words = use_lm ? lm_graph_.num_words() : 0ULL;

    const std::size_t mem_limit_bytes =
        (guard_.memory_limit_mb() > 0)
            ? (guard_.memory_limit_mb() * 1024ULL * 1024ULL)
            : (4096ULL * 1024ULL * 1024ULL);
    const std::size_t max_bytes =
        (opts.max_bytes > 0) ? opts.max_bytes : ((mem_limit_bytes * 32ULL) / 100ULL);

    const bool orbit_active =
        opts.orbit_sym != nullptr &&
        opts.orbit_sym->is_active() &&
        opts.orbit_sym->words_per_state() == words_per_state;

    StateArena arena(words_per_state);
    StateArena canon_arena(orbit_active ? words_per_state : 1);
    PagedVector<SearchNodeMeta> metas;
    PagedVector<SearchEdge> edges;
    PagedVector<std::uint8_t> edge_refcnt;
    std::vector<std::uint32_t> free_edges;
    std::size_t recycled_edges = 0;
    PagedVector<std::uint64_t> node_ng_epoch;
    FlatStateHashSet visited(words_per_state, 4096);
    RbLmArena lm_arena;
    if (use_lm) lm_arena.init(lm_words);

    std::vector<std::uint64_t> cur_packed(static_cast<std::size_t>(words_per_state), 0ULL);
    std::vector<std::uint64_t> next_packed(static_cast<std::size_t>(words_per_state), 0ULL);
    std::vector<std::uint64_t> la_packed(static_cast<std::size_t>(words_per_state), 0ULL);
    std::vector<std::uint64_t> canon_packed;
    std::vector<std::uint64_t> la_start_canon;
    std::vector<std::uint64_t> la_trace_canon;
    if (orbit_active) {
        canon_packed.assign(static_cast<std::size_t>(words_per_state), 0ULL);
        la_start_canon.assign(static_cast<std::size_t>(words_per_state), 0ULL);
        la_trace_canon.reserve(96ULL * static_cast<std::size_t>(words_per_state));
    }
    fdr_.pack(ws0, cur_packed.data());

    // Orbit-space canonical duplicate helpers:
    // When orbit_active is true, visited keys on canonical states in canon_arena while arena
    // stores the exact concrete state at the identical node_id (1-to-1 lockstep with metas).
    auto visited_find_state = [&](const std::uint64_t* concrete_packed) -> std::uint32_t {
        if (!orbit_active) {
            return visited.find(concrete_packed, arena);
        }
        opts.orbit_sym->canonicalize_packed(concrete_packed, canon_packed.data());
        return visited.find(canon_packed.data(), canon_arena);
    };
    auto visited_insert_precanon = [&](const std::uint64_t* concrete_packed,
                                       const std::uint64_t* pre_canon,
                                       const SearchNodeMeta& cm) -> std::pair<std::uint32_t, bool> {
        if (!orbit_active) {
            return visited.insert_if_absent(concrete_packed, arena, cm, metas);
        }
        auto ins_res = visited.insert_if_absent(pre_canon, canon_arena, cm, metas);
        if (ins_res.second) {
            (void)arena.push_state(concrete_packed);
        }
        return ins_res;
    };
    auto visited_insert_state = [&](const std::uint64_t* concrete_packed,
                                    const SearchNodeMeta& cm) -> std::pair<std::uint32_t, bool> {
        if (!orbit_active) {
            return visited.insert_if_absent(concrete_packed, arena, cm, metas);
        }
        opts.orbit_sym->canonicalize_packed(concrete_packed, canon_packed.data());
        return visited_insert_precanon(concrete_packed, canon_packed.data(), cm);
    };

    std::vector<int> rb_plan_buf;
    std::vector<int> pref_rb;
    std::vector<int> pref_lm;
    std::vector<int> dummy_pref;

    if (nogoods_ && nogoods_->has_nogoods() && nogoods_->matches_any(cur_packed.data())) {
        nogoods_->note_pruned();
        out_res.status = SearchStatus::Unsolvable;
        out_res.phase = opts.phase_name;
        return true;
    }
    if (potentials_ && potentials_->is_active() && potentials_->is_dead_end(cur_packed.data())) {
        potentials_->note_pruned();
        out_res.status = SearchStatus::Unsolvable;
        out_res.phase = opts.phase_name;
        return true;
    }
    if (acyclic_deadends_ && acyclic_deadends_->is_active() &&
        acyclic_deadends_->is_dead_end(cur_packed.data())) {
        acyclic_deadends_->note_pruned();
        out_res.status = SearchStatus::Unsolvable;
        out_res.phase = opts.phase_name;
        return true;
    }
    if (opts.use_v26_por_mem && por_ && por_->is_active() &&
        por_->is_dead_end(cur_packed.data())) {
        out_res.status = SearchStatus::Unsolvable;
        out_res.phase = opts.phase_name;
        return true;
    }

    SearchNodeMeta root_meta;
    root_meta.parent_id = -1;
    root_meta.op_id = -1;
    root_meta.g_depth = 0;
    root_meta.h_ff = 0.0f;
    root_meta.flags = 1U;

    int best_lm = std::numeric_limits<int>::max();
    if (use_lm) {
        root_meta.lm_word_offset = lm_arena.allocate();
        root_meta.h_lm = lm_graph_.evaluate_root_h(ws0, lm_arena.ptr(root_meta.lm_word_offset));
        root_meta.flags |= 4U;
        best_lm = root_meta.h_lm;
    }

    auto [root_id, root_ins] = visited_insert_state(cur_packed.data(), root_meta);
    (void)root_ins;
    if (nogoods_) node_ng_epoch.push_back(nogoods_->clause_epoch());
    ++out_res.generated;

    // 5-queue alternation: Q_RB, Q_RB_PREF, Q_LM, Q_LM_PREF, Q_NOV
    constexpr int Q_RB = 0;
    constexpr int Q_RB_PREF = 1;
    constexpr int Q_LM = 2;
    constexpr int Q_LM_PREF = 3;
    constexpr int Q_NOV = 4;
    constexpr int kNumQ = 5;

    PagedMinHeap<RbOpenEntry> queues[kNumQ];
    std::int64_t prio[kNumQ] = {0, 0, 0, 0, 0};
    bool boost_active[kNumQ] = {false, false, false, false, false};
    int next_q = 0;
    std::uint32_t seq = 0;

    constexpr auto kNoPrio = std::numeric_limits<std::int64_t>::max();
    auto queue_min = [&](bool active_only, int skip = -1) {
        auto best = kNoPrio;
        for (int q = 0; q < kNumQ; ++q) {
            if (q != skip && (!active_only || !queues[q].empty())) best = std::min(best, prio[q]);
        }
        return best;
    };
    auto min_active_prio = [&]() {
        const auto best = queue_min(true);
        return best == kNoPrio ? queue_min(false) : best;
    };
    auto normalize_prios = [&](std::int64_t ref_min) {
        if (ref_min < -100000) {
            for (int q = 0; q < kNumQ; ++q) prio[q] -= ref_min;
        }
    };
    auto push_q = [&](int q, const RbOpenEntry& e) {
        if (queues[q].empty()) {
            const auto mp = queue_min(true);
            if (mp != kNoPrio) {
                const auto boost = boost_active[q] ? (q == Q_NOV ? 256 : 2000) : 0;
                prio[q] = std::max(prio[q], mp - boost);
            }
            boost_active[q] = false;
        }
        queues[q].push(e);
    };

    std::vector<std::uint64_t> nov1(kNov1Words, 0ULL);
    const std::size_t nov_bytes = nov1.size() * sizeof(std::uint64_t);
    constexpr std::size_t kNov1ResetThresh = (kNov1Bits * 40ULL) / 100ULL;
    std::size_t nov1_bits_set = 0;
    std::size_t nov1_resets = 0;
    auto set_nov1 = [&](std::uint64_t idx) noexcept -> bool {
        if (test_and_set_bit(nov1, idx)) {
            ++nov1_bits_set;
            return true;
        }
        return false;
    };
    auto maybe_reset_nov1 = [&]() noexcept {
        if (opts.use_v27_mem_nov && nov1_bits_set > kNov1ResetThresh) {
            std::fill(nov1.begin(), nov1.end(), 0ULL);
            nov1_bits_set = 0;
            ++nov1_resets;
        }
    };
    auto next_seq = [&](int op_mix) noexcept -> std::uint32_t {
        const std::uint32_t cur_s = seq++;
        if (opts.use_v27_mem_nov && opts.op_seed != 0ULL) {
            return static_cast<std::uint32_t>(splitmix64(
                opts.op_seed ^
                (static_cast<std::uint64_t>(cur_s) * 0x9e3779b97f4a7c15ULL) ^
                static_cast<std::uint64_t>(static_cast<std::uint32_t>(op_mix))));
        }
        return cur_s;
    };

    struct RbDiagGuard {
        RedBlackEngine& self;
        const PagedVector<SearchEdge>& edges_ref;
        const std::size_t& recycled_ref;
        const std::size_t& nov1_resets_ref;
        ~RbDiagGuard() noexcept {
            self.last_peak_edges_ = edges_ref.size();
            self.last_recycled_edges_ = recycled_ref;
            self.last_nov1_resets_ = nov1_resets_ref;
        }
    } rb_diag_guard{*this, edges, recycled_edges, nov1_resets};

    WorkingState cur_ws = ws0;
    WorkingState par_ws(task_.num_facts);
    WorkingState la_ws(task_.num_facts);
    std::vector<std::uint64_t> scratch_lm(lm_words, 0ULL);
    std::vector<int> candidate_ops;
    candidate_ops.reserve(256);
    std::vector<int> scratch_fired;
    scratch_fired.reserve(16);
    std::vector<std::uint64_t> op_pref_rb_tag(static_cast<std::size_t>(num_ops_), 0ULL);
    std::vector<std::uint64_t> op_pref_lm_tag(static_cast<std::size_t>(num_ops_), 0ULL);
    std::vector<std::uint64_t> op_pref_dummy_tag(static_cast<std::size_t>(num_ops_), 0ULL);
    std::uint64_t expand_id = 0;

    std::vector<int> la_plan_ops;
    std::vector<std::uint8_t> la_used;
    std::vector<int> la_trace_ops;
    std::vector<std::uint64_t> la_trace_packed;
    std::vector<int> la_end_plan_buf;
    std::vector<int> la_end_pref_buf;
    la_plan_ops.reserve(128);
    la_used.reserve(128);
    la_trace_ops.reserve(96);
    la_trace_packed.reserve(96ULL * static_cast<std::size_t>(words_per_state));
    la_end_plan_buf.reserve(128);
    la_end_pref_buf.reserve(64);

    std::vector<int> child_changed_vars;
    child_changed_vars.reserve(16);
    std::vector<int> acyc_forced_ops;
    acyc_forced_ops.reserve(32);
    std::size_t nogood_pruned = 0;

    std::size_t local_expanded = 0;
    std::size_t la_jumps = 0;
    std::size_t la_steps_total = 0;
    std::size_t chain_steps_total = 0;
    std::size_t dead_ends = 0;
    std::size_t exp_since_improve = 0;
    const double phase_start_sec = guard_.elapsed_sec();
    double last_progress_sec = phase_start_sec;
    int best_goals = fdr_.count_unsatisfied_goals_packed(cur_packed.data());
    const int g_goals0 = best_goals;
    const std::size_t soft_rb_bytes = max_bytes / 2ULL;
    bool dropped_under_mem = false;

    auto cur_rb_bytes = [&]() noexcept -> std::size_t {
        std::size_t cb = arena.bytes_used() + (orbit_active ? canon_arena.bytes_used() : 0ULL) +
                         visited.bytes_used() + metas.bytes_used() +
                         edges.bytes_used() + edge_refcnt.bytes_used() +
                         free_edges.capacity() * sizeof(std::uint32_t) +
                         lm_arena.bytes_used() + nov_bytes;
        for (int q = 0; q < kNumQ; ++q) cb += queues[q].bytes_used();
        return cb;
    };

    const bool use_acyc_filter =
        opts.use_v26_por_mem && acyclic_deadends_ != nullptr && acyclic_deadends_->is_active() &&
        !acyclic_deadends_->is_unproductive();
    const bool use_por_filter =
        opts.use_v26_por_mem && por_ != nullptr && por_->is_active();
    auto filter_por_and_acyc = [&](const std::uint64_t* pk,
                                   std::vector<int>& ops,
                                   std::vector<int>* forced_out,
                                   const std::vector<int>* pref_hint) -> bool {
        if (use_acyc_filter) {
            if (acyclic_deadends_->propagate_and_filter(pk, &ops, forced_out) || ops.empty()) {
                ++dead_ends;
                acyclic_deadends_->note_pruned();
                return true;
            }
        }
        if (use_por_filter) {
            if (por_->filter_applicable(pk, ops, pref_hint) || ops.empty()) {
                ++dead_ends;
                return true;
            }
        }
        return false;
    };

    auto ensure_node_lm = [&](std::uint32_t node_id, const WorkingState& node_ws) -> int {
        if (!use_lm) return 0;
        auto& m = metas[static_cast<std::size_t>(node_id)];
        if ((m.flags & 4U) != 0U) return m.h_lm;
        const std::int32_t par = m.parent_id;
        const std::uint32_t par_off = metas[static_cast<std::size_t>(par)].lm_word_offset;
        const std::uint64_t* par_ptr = lm_arena.ptr(par_off);
        const int h_lm_val = lm_graph_.evaluate_h(node_ws, par_ptr, scratch_lm.data());
        if (std::memcmp(scratch_lm.data(), par_ptr, lm_words * sizeof(std::uint64_t)) == 0) {
            m.lm_word_offset = par_off;
        } else {
            const std::uint32_t new_off = lm_arena.allocate();
            std::memcpy(lm_arena.ptr(new_off), scratch_lm.data(), lm_words * sizeof(std::uint64_t));
            m.lm_word_offset = new_off;
        }
        m.flags |= 4U;
        m.h_lm = h_lm_val;
        return h_lm_val;
    };

    // Deterministic forced-chain contraction (|app(s)| == 1):
    // Advances deterministically up to kMaxChainSteps without calling h^RB, recording each
    // intermediate (parent, op) node cleanly in arena/metas/visited and updating landmarks.
    auto contract_forced_chain = [&](std::uint32_t& u,
                                     WorkingState& ws,
                                     std::vector<std::uint64_t>& packed,
                                     bool& solved,
                                     bool& dead) -> int {
        solved = false;
        dead = false;
        if (candidate_ops.empty()) {
            ++dead_ends;
            metas[static_cast<std::size_t>(u)].flags |= 2U;
            dead = true;
            return 0;
        }
        constexpr int kMaxChainSteps = 128;
        int steps = 0;
        const int n_base = task_.num_base_facts;

        while (candidate_ops.size() == 1ULL && steps < kMaxChainSteps) {
            if ((steps & 15) == 0) guard_.check_periodic();
            if (use_lm) (void)ensure_node_lm(u, ws);

            const int op_id = candidate_ops[0];
            const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
            scratch_fired.clear();
            if (op.cond_effects.empty()) {
                fdr_.apply_to_packed_strips(op, packed.data(), next_packed.data());
            } else {
                fdr_.apply_to_packed(op, ws, packed.data(), next_packed.data(), scratch_fired);
            }

            const bool need_chk =
                (nogoods_ && nogoods_->has_nogoods()) || (potentials_ && potentials_->is_active());
            if (need_chk) {
                child_changed_vars.clear();
                auto rec_chg = [&](int f) {
                    if (f < 0 || f >= n_base) return;
                    const int v = fdr_.fact_to_var(f);
                    if (fdr_.read_var_packed(next_packed.data(), v) !=
                        fdr_.read_var_packed(packed.data(), v)) {
                        child_changed_vars.push_back(v);
                    }
                };
                for (int f : op.add_effects) rec_chg(f);
                for (int f : op.del_effects) rec_chg(f);
                for (int ci : scratch_fired) {
                    for (int f : op.cond_effects[static_cast<std::size_t>(ci)].adds) rec_chg(f);
                    for (int f : op.cond_effects[static_cast<std::size_t>(ci)].dels) rec_chg(f);
                }
                if (nogoods_ && nogoods_->has_nogoods() &&
                    nogoods_->matches_changed(next_packed.data(), child_changed_vars)) {
                    ++nogood_pruned;
                    nogoods_->note_pruned();
                    metas[static_cast<std::size_t>(u)].flags |= 2U;
                    dead = true;
                    return steps;
                }
                if (potentials_ && potentials_->is_active() &&
                    potentials_->matches_static_changed(next_packed.data(), child_changed_vars)) {
                    potentials_->note_pruned();
                    metas[static_cast<std::size_t>(u)].flags |= 2U;
                    dead = true;
                    return steps;
                }
            }
            if (acyclic_deadends_ && acyclic_deadends_->is_active() &&
                acyclic_deadends_->is_dead_end(next_packed.data())) {
                ++dead_ends;
                acyclic_deadends_->note_pruned();
                metas[static_cast<std::size_t>(u)].flags |= 2U;
                dead = true;
                return steps;
            }
            if (use_por_filter && por_->is_dead_end(next_packed.data())) {
                ++dead_ends;
                metas[static_cast<std::size_t>(u)].flags |= 2U;
                dead = true;
                return steps;
            }

            if (fdr_.is_goal_packed(next_packed.data())) {
                out_res.status = SearchStatus::Solved;
                out_res.plan = reconstruct_rb_plan(task_, metas, u, out_res.plan_cost);
                out_res.plan_cost += op.cost;
                out_res.plan.emplace_back(task_.op_name(op_id));
                out_res.phase = opts.phase_name;
                if (out_best_goals) *out_best_goals = 0;
                if (out_best_lm) *out_best_lm = 0;
                if (opts.trace) {
                    std::cerr << "rb=" << opts.phase_name
                              << " solved(chain) len=" << out_res.plan.size()
                              << " exp=" << local_expanded
                              << " la_jumps=" << la_jumps
                              << " la_steps=" << la_steps_total
                              << " chain_steps=" << (chain_steps_total + static_cast<std::size_t>(steps + 1))
                              << " black=" << black_vars_.size()
                              << " ni=" << num_non_inv_black_
                              << " elapsed=" << guard_.elapsed_sec() << '\n';
                }
                solved = true;
                return steps + 1;
            }

            SearchNodeMeta cm;
            cm.parent_id = static_cast<std::int32_t>(u);
            cm.op_id = op_id;
            cm.g_depth = metas[static_cast<std::size_t>(u)].g_depth + 1U;
            cm.h_ff = metas[static_cast<std::size_t>(u)].h_ff;
            cm.h_lm = metas[static_cast<std::size_t>(u)].h_lm;
            cm.flags = 1U;

            auto [cid, inserted] = visited_insert_state(next_packed.data(), cm);
            if (!inserted) {
                // Reached an already-visited state (on-chain cycle or already queued/explored state).
                dead = true;
                return steps;
            }
            if (nogoods_) node_ng_epoch.push_back(nogoods_->clause_epoch());
            ++out_res.generated;

            packed.swap(next_packed);
            fdr_.unpack(packed.data(), ws);
            u = cid;
            if (use_lm) (void)ensure_node_lm(u, ws);
            ++steps;
            ++chain_steps_total;

            sg_.generate_applicable(packed.data(), ws, candidate_ops);
            if (candidate_ops.empty()) {
                ++dead_ends;
                metas[static_cast<std::size_t>(u)].flags |= 2U;
                dead = true;
                return steps;
            }
            if (use_acyc_filter || use_por_filter) {
                acyc_forced_ops.clear();
                if (filter_por_and_acyc(packed.data(), candidate_ops, &acyc_forced_ops, nullptr)) {
                    metas[static_cast<std::size_t>(u)].flags |= 2U;
                    dead = true;
                    return steps;
                }
            }
        }
        return steps;
    };

    // Concrete Red-Black Plan Lookahead (buffered endpoint evaluation, zero fake h=0 flooding, zero lm_arena leaks)
    auto try_lookahead = [&](std::uint32_t start_node,
                             const WorkingState& start_ws,
                             const std::uint64_t* start_packed,
                             float start_h_rb,
                             int start_h_lm,
                             const std::vector<int>& plan_ops) -> bool {
        if (!opts.use_lookahead || plan_ops.empty()) return false;
        const std::size_t n_la = std::min<std::size_t>(plan_ops.size(), 128ULL);
        la_plan_ops.assign(plan_ops.begin(), plan_ops.begin() + static_cast<std::ptrdiff_t>(n_la));
        la_used.assign(n_la, 0);
        la_trace_ops.clear();
        la_trace_packed.clear();
        if (orbit_active) {
            la_trace_canon.clear();
            opts.orbit_sym->canonicalize_packed(start_packed, la_start_canon.data());
        }

        const std::size_t state_bytes =
            static_cast<std::size_t>(words_per_state) * sizeof(std::uint64_t);
        std::memcpy(la_packed.data(), start_packed, state_bytes);
        la_ws = start_ws;

        std::size_t steps = 0;
        std::size_t scan_start = 0;
        constexpr std::size_t kMaxLaSteps = 96;
        constexpr std::size_t kScanWindow = 32;
        const int n_base = task_.num_base_facts;

        while (steps < kMaxLaSteps && scan_start < n_la) {
            while (scan_start < n_la && la_used[scan_start]) ++scan_start;
            if (scan_start >= n_la) break;

            int chosen_idx = -1;
            const std::size_t limit = std::min(n_la, scan_start + kScanWindow);
            for (std::size_t i = scan_start; i < limit; ++i) {
                if (la_used[i]) continue;
                const auto& op = task_.operators[static_cast<std::size_t>(la_plan_ops[i])];
                if (task_.is_applicable(op, la_ws)) {
                    chosen_idx = static_cast<int>(i);
                    break;
                }
            }
            if (chosen_idx < 0) break;

            la_used[static_cast<std::size_t>(chosen_idx)] = 1;
            const int op_id = la_plan_ops[static_cast<std::size_t>(chosen_idx)];
            const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
            scratch_fired.clear();
            if (op.cond_effects.empty()) {
                fdr_.apply_to_packed_strips(op, la_packed.data(), next_packed.data());
            } else {
                fdr_.apply_to_packed(op, la_ws, la_packed.data(), next_packed.data(), scratch_fired);
            }

            const bool need_la_chg =
                (nogoods_ && nogoods_->has_nogoods()) || (potentials_ && potentials_->is_active());
            if (need_la_chg) {
                child_changed_vars.clear();
                auto record_la_chg = [&](int f) {
                    if (f < 0 || f >= n_base) return;
                    const int v = fdr_.fact_to_var(f);
                    if (fdr_.read_var_packed(next_packed.data(), v) !=
                        fdr_.read_var_packed(la_packed.data(), v)) {
                        child_changed_vars.push_back(v);
                    }
                };
                for (int f : op.add_effects) record_la_chg(f);
                for (int f : op.del_effects) record_la_chg(f);
                for (int ci : scratch_fired) {
                    for (int f : op.cond_effects[static_cast<std::size_t>(ci)].adds) record_la_chg(f);
                    for (int f : op.cond_effects[static_cast<std::size_t>(ci)].dels) record_la_chg(f);
                }
                if (nogoods_ && nogoods_->has_nogoods() &&
                    nogoods_->matches_changed(next_packed.data(), child_changed_vars)) {
                    ++nogood_pruned;
                    nogoods_->note_pruned();
                    break; // Stop lookahead before stepping into a provable dead end
                }
                if (potentials_ && potentials_->is_active() &&
                    potentials_->matches_static_changed(next_packed.data(), child_changed_vars)) {
                    potentials_->note_pruned();
                    break;
                }
            }
            if (acyclic_deadends_ && acyclic_deadends_->is_active() &&
                acyclic_deadends_->is_dead_end(next_packed.data())) {
                acyclic_deadends_->note_pruned();
                break;
            }
            if (use_por_filter && por_->is_dead_end(next_packed.data())) {
                break;
            }

            if (fdr_.is_goal_packed(next_packed.data())) {
                out_res.status = SearchStatus::Solved;
                out_res.plan = reconstruct_rb_plan(task_, metas, start_node, out_res.plan_cost);
                for (int top_id : la_trace_ops) {
                    out_res.plan_cost += task_.operators[static_cast<std::size_t>(top_id)].cost;
                    out_res.plan.emplace_back(task_.op_name(top_id));
                }
                out_res.plan_cost += op.cost;
                out_res.plan.emplace_back(task_.op_name(op_id));
                out_res.phase = opts.phase_name;
                if (out_best_goals) *out_best_goals = 0;
                if (out_best_lm) *out_best_lm = 0;
                if (opts.trace) {
                    std::cerr << "rb=" << opts.phase_name
                              << " solved(lookahead) len=" << out_res.plan.size()
                              << " exp=" << local_expanded
                              << " la_jumps=" << (la_jumps + 1)
                              << " la_steps=" << (la_steps_total + steps + 1)
                              << " black=" << black_vars_.size()
                              << " ni=" << num_non_inv_black_
                              << " elapsed=" << guard_.elapsed_sec() << '\n';
                }
                return true;
            }

            // Loop avoidance against visited and current lookahead trace (before committing!)
            if (visited_find_state(next_packed.data()) != FlatStateHashSet::EMPTY) break;
            const std::uint64_t* cmp_key = orbit_active ? canon_packed.data() : next_packed.data();
            const std::uint64_t* cmp_start = orbit_active ? la_start_canon.data() : start_packed;
            const std::uint64_t* cmp_trace = orbit_active ? la_trace_canon.data() : la_trace_packed.data();
            bool in_trace = (std::memcmp(cmp_key, cmp_start, state_bytes) == 0);
            for (std::size_t ti = 0; ti < steps && !in_trace; ++ti) {
                const std::uint64_t* prev_p =
                    cmp_trace + ti * static_cast<std::size_t>(words_per_state);
                if (std::memcmp(cmp_key, prev_p, state_bytes) == 0) {
                    in_trace = true;
                }
            }
            if (in_trace) break;

            la_trace_ops.push_back(op_id);
            la_trace_packed.insert(la_trace_packed.end(),
                                   next_packed.data(),
                                   next_packed.data() + words_per_state);
            if (orbit_active) {
                la_trace_canon.insert(la_trace_canon.end(),
                                      canon_packed.data(),
                                      canon_packed.data() + words_per_state);
            }
            ++steps;
            la_packed.swap(next_packed);
            fdr_.unpack(la_packed.data(), la_ws);
        }

        if (steps >= 2) {
            // Evaluate true h_rb on lookahead endpoint before committing/boosting!
            const double end_h_raw = evaluate(la_ws, la_packed.data(), la_end_plan_buf, la_end_pref_buf);
            if (end_h_raw >= DEAD_END * 0.5) {
                ++dead_ends;
                if (nogoods_) nogoods_->learn_from_dead_end(la_packed.data());
                return false; // Discard dead-end lookahead cleanly
            }
            const float end_h_f = static_cast<float>(end_h_raw);
            const int end_g = fdr_.count_unsatisfied_goals_packed(la_packed.data());
            const int start_g = fdr_.count_unsatisfied_goals_packed(start_packed);
            if (end_h_f > start_h_rb && end_g >= start_g) {
                return false; // Discard regressions while allowing plateau and goal-progress commits
            }

            // Commit trace into visited/metas, mark lm_word_offset computed (flags |= 4U),
            // queue intermediates conservatively in Q_RB for completeness, boost endpoint in Q_RB_PREF.
            std::uint32_t cur_parent = start_node;
            std::uint32_t cur_depth = metas[static_cast<std::size_t>(start_node)].g_depth;
            const float inter_h = start_h_rb + 1.0f;

            for (std::size_t si = 0; si < steps; ++si) {
                const std::uint64_t* st_ptr =
                    la_trace_packed.data() + si * static_cast<std::size_t>(words_per_state);
                const bool is_endpoint = (si + 1 == steps);

                SearchNodeMeta cm;
                cm.parent_id = static_cast<std::int32_t>(cur_parent);
                cm.op_id = la_trace_ops[si];
                cm.g_depth = cur_depth + 1U;
                cm.h_ff = is_endpoint ? end_h_f : inter_h;
                cm.h_lm = start_h_lm;
                cm.flags = 0U;

                const std::uint64_t* canon_ptr =
                    orbit_active
                        ? (la_trace_canon.data() + si * static_cast<std::size_t>(words_per_state))
                        : st_ptr;
                auto [cid, inserted] = visited_insert_precanon(st_ptr, canon_ptr, cm);
                if (!inserted) {
                    if (orbit_active) break; // Never chain concrete ops onto a distinct symmetric state
                    cur_parent = cid;
                    ++cur_depth;
                    continue;
                }
                cur_parent = cid;
                ++cur_depth;
                if (nogoods_) node_ng_epoch.push_back(nogoods_->clause_epoch());
                ++out_res.generated;

                if (use_lm) {
                    fdr_.unpack(st_ptr, la_ws);
                    const std::uint32_t par_off =
                        metas[static_cast<std::size_t>(metas[static_cast<std::size_t>(cid)].parent_id)].lm_word_offset;
                    const std::uint64_t* par_ptr = lm_arena.ptr(par_off);
                    int h_lm_c = 0;
                    if (opts.use_v22_rb) {
                        h_lm_c = lm_graph_.evaluate_h(la_ws, par_ptr, scratch_lm.data());
                    } else {
                        dummy_pref.clear();
                        h_lm_c = lm_graph_.evaluate(la_ws, par_ptr, scratch_lm.data(), dummy_pref);
                    }
                    if (std::memcmp(scratch_lm.data(), par_ptr, lm_words * sizeof(std::uint64_t)) == 0) {
                        metas[static_cast<std::size_t>(cid)].lm_word_offset = par_off;
                    } else {
                        const std::uint32_t new_off = lm_arena.allocate();
                        std::memcpy(lm_arena.ptr(new_off), scratch_lm.data(), lm_words * sizeof(std::uint64_t));
                        metas[static_cast<std::size_t>(cid)].lm_word_offset = new_off;
                    }
                    metas[static_cast<std::size_t>(cid)].h_lm = h_lm_c;
                    metas[static_cast<std::size_t>(cid)].flags |= 4U; // lm_word_offset already computed
                }

                const float node_lm_f =
                    use_lm ? static_cast<float>(metas[static_cast<std::size_t>(cid)].h_lm) : 0.0f;
                const std::uint32_t s = next_seq(la_trace_ops[si]);
                if (!is_endpoint) {
                    // Completeness invariant without flooding Q_RB with fake h=0 intermediates
                    push_q(Q_RB, RbOpenEntry{inter_h, node_lm_f, s, cid});
                } else {
                    ++la_jumps;
                    la_steps_total += steps;
                    if (end_g < best_goals) {
                        best_goals = end_g;
                        last_progress_sec = guard_.elapsed_sec();
                    }
                    push_q(Q_RB, RbOpenEntry{end_h_f, node_lm_f, s, cid});
                    push_q(Q_RB_PREF, RbOpenEntry{end_h_f, node_lm_f, s, cid});
                    if (use_lm) {
                        push_q(Q_LM, RbOpenEntry{node_lm_f, end_h_f, s, cid});
                        push_q(Q_LM_PREF, RbOpenEntry{node_lm_f, end_h_f, s, cid});
                    }
                }
            }
        }
        return false;
    };

    // Expand helper for an already-evaluated state u
    auto expand_node = [&](std::uint32_t u,
                           const WorkingState& ws,
                           const std::uint64_t* packed,
                           float h_rb_f,
                           int h_lm_u,
                           const std::vector<int>& cur_pref_rb,
                           std::vector<int>& cur_pref_lm,
                           bool have_applicable = false) -> bool {
        if (!have_applicable) {
            sg_.generate_applicable(packed, ws, candidate_ops);
            acyc_forced_ops.clear();
            if (candidate_ops.empty()) return false;
            if ((use_acyc_filter || use_por_filter) &&
                filter_por_and_acyc(packed, candidate_ops, &acyc_forced_ops, &cur_pref_rb)) {
                metas[static_cast<std::size_t>(u)].flags |= 2U;
                return false;
            }
        }
        if (candidate_ops.empty()) return false;

        ++expand_id;
        if (use_lm && opts.use_v22_rb) {
            lm_graph_.collect_preferred_ops(
                ws,
                lm_arena.ptr(metas[static_cast<std::size_t>(u)].lm_word_offset),
                &candidate_ops,
                cur_pref_lm);
        }
        for (int op_id : cur_pref_rb) {
            op_pref_rb_tag[static_cast<std::size_t>(op_id)] = expand_id;
        }
        for (int op_id : acyc_forced_ops) {
            op_pref_rb_tag[static_cast<std::size_t>(op_id)] = expand_id;
        }
        for (int op_id : cur_pref_lm) {
            op_pref_lm_tag[static_cast<std::size_t>(op_id)] = expand_id;
        }

        if (symmetry_ && symmetry_->is_active()) {
            std::sort(candidate_ops.begin(), candidate_ops.end());
            symmetry_->prune_applicable_ops(
                ws, candidate_ops, op_pref_rb_tag, op_pref_lm_tag, op_pref_dummy_tag, expand_id);
        }

        const std::uint32_t cur_depth = metas[static_cast<std::size_t>(u)].g_depth;
        const float h_lm_f = use_lm ? static_cast<float>(h_lm_u) : 0.0f;
        const std::uint64_t lm_pk = use_lm ? static_cast<std::uint64_t>(h_lm_u) : 0ULL;
        const std::size_t eager_cutoff =
            (opts.use_v29_rb &&
             (num_ops_ >= 200000 ||
              (num_ops_ >= 10000 && (!nogoods_ || nogoods_->size() < 64ULL))))
                ? 0ULL
                : 16ULL;
        const std::size_t net_new_edges =
            (opts.use_v27_mem_nov && free_edges.size() > 0ULL)
                ? ((candidate_ops.size() > free_edges.size())
                       ? (candidate_ops.size() - free_edges.size())
                       : 0ULL)
                : candidate_ops.size();
        const bool use_eager =
            !opts.use_v22_rb || (candidate_ops.size() <= eager_cutoff) ||
            (edges.size() + net_new_edges >= static_cast<std::size_t>(kRbIsEdgeBit));

        // Tiered Lazy-Edge Memory Shedding (v0.26 / v0.27): under soft memory pressure on wide states
        // (>64 applicable ops), shed non-preferred auxiliary queue entries and cap non-preferred
        // SearchEdges when preferred ops exist and Q_RB is non-empty (marking dropped_under_mem
        // so incomplete frontiers never emit false Unsolvable).
        bool soft_mem_shed = false;
        if (opts.use_v26_por_mem && !use_eager && candidate_ops.size() > 64ULL) {
            const std::size_t cb = cur_rb_bytes();
            if (opts.use_v27_mem_nov) {
                const bool rss_or_arena_soft =
                    (guard_.memory_limit_mb() > 0 &&
                     std::max(guard_.current_rss_bytes(), cb) >=
                         (mem_limit_bytes * 65ULL) / 100ULL);
                soft_mem_shed = (cb >= (max_bytes * 65ULL) / 100ULL || rss_or_arena_soft);
            } else {
                const bool rss_soft =
                    (guard_.memory_limit_mb() > 0 &&
                     guard_.current_rss_bytes() >= (mem_limit_bytes * 55ULL) / 100ULL);
                soft_mem_shed = (cb >= soft_rb_bytes || rss_soft);
            }
        }

        const bool split_prefs = opts.use_v22_rb;
        auto pref_it = std::stable_partition(candidate_ops.begin(), candidate_ops.end(), [&](int op_id) {
            return (split_prefs && !soft_mem_shed)
                       ? (op_pref_rb_tag[static_cast<std::size_t>(op_id)] == expand_id)
                       : (op_pref_rb_tag[static_cast<std::size_t>(op_id)] == expand_id ||
                          op_pref_lm_tag[static_cast<std::size_t>(op_id)] == expand_id);
        });
        if (opts.use_v27_mem_nov && opts.op_seed != 0ULL) {
            const std::uint64_t h_rot = splitmix64(opts.op_seed ^ static_cast<std::uint64_t>(u));
            const std::size_t n_pref =
                static_cast<std::size_t>(pref_it - candidate_ops.begin());
            if (n_pref > 1ULL) {
                std::rotate(candidate_ops.begin(),
                            candidate_ops.begin() + static_cast<std::ptrdiff_t>(h_rot % n_pref),
                            pref_it);
            }
            const std::size_t n_non =
                static_cast<std::size_t>(candidate_ops.end() - pref_it);
            if (n_non > 1ULL) {
                std::rotate(pref_it,
                            pref_it + static_cast<std::ptrdiff_t>((h_rot >> 32) % n_non),
                            candidate_ops.end());
            }
        }

        const int n_base = task_.num_base_facts;
        const std::uint64_t lazy_pk =
            use_eager
                ? 0ULL
                : hash64_2(static_cast<std::uint64_t>(fdr_.count_unsatisfied_goals_packed(packed)),
                           lm_pk);
        std::size_t pref_pushed = 0;
        std::size_t non_pref_pushed = 0;

        for (int op_id : candidate_ops) {
            const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
            const bool is_p_rb = (op_pref_rb_tag[static_cast<std::size_t>(op_id)] == expand_id);
            const bool is_p_lm = (op_pref_lm_tag[static_cast<std::size_t>(op_id)] == expand_id);
            const bool is_any_pref = is_p_rb || is_p_lm;
            const bool push_rb_pref = split_prefs ? is_p_rb : (is_p_rb || is_p_lm);
            const bool push_lm_pref = split_prefs ? is_p_lm : (is_p_lm || is_p_rb);
            // Defer non-preferred pure-transfer operators into non-depleted recipients on
            // branching states: keep in Q_RB (+2.0 penalty, 100% complete) while avoiding
            // flooding Q_RB / Q_LM / Q_NOV with redundant resource-transfer siblings.
            const bool defer_pure_xfer =
                enable_v25_rb_ && !is_p_rb && !is_p_lm &&
                candidate_ops.size() > 16ULL &&
                potentials_ != nullptr && potentials_->is_active() &&
                potentials_->is_pure_transfer_op(op_id) &&
                potentials_->pure_transfer_dst_height(op_id, packed) > 0;

            if (!use_eager) {
                if (soft_mem_shed) {
                    if (is_any_pref) {
                        ++pref_pushed;
                    } else {
                        if (!queues[Q_RB].empty() && pref_pushed > 0ULL && non_pref_pushed >= 32ULL) {
                            dropped_under_mem = true;
                            continue;
                        }
                        ++non_pref_pushed;
                    }
                }
                std::uint32_t eid = 0;
                if (opts.use_v27_mem_nov && !free_edges.empty()) {
                    eid = free_edges.back();
                    free_edges.pop_back();
                    edges[static_cast<std::size_t>(eid)] = SearchEdge{u, op_id};
                    edge_refcnt[static_cast<std::size_t>(eid)] = 0U;
                    ++recycled_edges;
                } else {
                    eid = static_cast<std::uint32_t>(edges.size());
                    edges.push_back(SearchEdge{u, op_id});
                    if (opts.use_v27_mem_nov) {
                        edge_refcnt.push_back(0U);
                    }
                }
                const std::uint32_t ref = eid | kRbIsEdgeBit;
                const std::uint32_t s = next_seq(op_id);
                auto push_edge_q = [&](int q, const RbOpenEntry& e) {
                    push_q(q, e);
                    if (opts.use_v27_mem_nov) {
                        ++edge_refcnt[static_cast<std::size_t>(eid)];
                    }
                };

                const float q_rb_h = defer_pure_xfer ? (h_rb_f + 2.0f) : h_rb_f;
                push_edge_q(Q_RB, RbOpenEntry{q_rb_h, h_lm_f, s, ref});
                if (push_rb_pref) {
                    push_edge_q(Q_RB_PREF, RbOpenEntry{h_rb_f, h_lm_f, s, ref});
                }
                if (defer_pure_xfer) {
                    continue;
                }
                if (use_lm) {
                    if (!soft_mem_shed || is_any_pref) {
                        push_edge_q(Q_LM, RbOpenEntry{h_lm_f, h_rb_f, s, ref});
                    }
                    if (push_lm_pref) {
                        push_edge_q(Q_LM_PREF, RbOpenEntry{h_lm_f, h_rb_f, s, ref});
                    }
                }
                if (soft_mem_shed && !is_any_pref) {
                    continue;
                }

                bool w1 = false;
                auto test_lazy_add = [&](int f) noexcept {
                    if (f >= 0 && f < n_base && !ws.test(f)) {
                        const int v = fdr_.fact_to_var(f);
                        const int nv = fdr_.fact_to_val(f);
                        const std::uint64_t a =
                            static_cast<std::uint64_t>(var_atom_offset_[static_cast<std::size_t>(v)] + nv);
                        if (set_nov1(hash64_2(lazy_pk, a) & kNov1Mask)) w1 = true;
                    }
                };
                for (int f : op.add_effects) test_lazy_add(f);
                if (w1) {
                    push_edge_q(Q_NOV, RbOpenEntry{1.0f, h_rb_f + h_lm_f, s, ref});
                }
                continue;
            }

            scratch_fired.clear();
            if (op.cond_effects.empty()) {
                fdr_.apply_to_packed_strips(op, packed, next_packed.data());
            } else {
                fdr_.apply_to_packed(op, ws, packed, next_packed.data(), scratch_fired);
            }

            // Collect changed FDR vars once for both sound nogood pruning and width-1 novelty
            child_changed_vars.clear();
            auto record_chg = [&](int f) {
                if (f < 0 || f >= n_base) return;
                const int v = fdr_.fact_to_var(f);
                if (fdr_.read_var_packed(next_packed.data(), v) != fdr_.read_var_packed(packed, v)) {
                    child_changed_vars.push_back(v);
                }
            };
            for (int f : op.add_effects) record_chg(f);
            for (int f : op.del_effects) record_chg(f);
            for (int ci : scratch_fired) {
                for (int f : op.cond_effects[static_cast<std::size_t>(ci)].adds) record_chg(f);
                for (int f : op.cond_effects[static_cast<std::size_t>(ci)].dels) record_chg(f);
            }
            if (nogoods_ && nogoods_->has_nogoods() &&
                nogoods_->matches_changed(next_packed.data(), child_changed_vars)) {
                ++nogood_pruned;
                nogoods_->note_pruned();
                continue;
            }
            if (potentials_ && potentials_->is_active() &&
                potentials_->matches_static_changed(next_packed.data(), child_changed_vars)) {
                potentials_->note_pruned();
                continue;
            }
            if (acyclic_deadends_ && acyclic_deadends_->is_active() &&
                acyclic_deadends_->is_dead_end(next_packed.data())) {
                ++dead_ends;
                acyclic_deadends_->note_pruned();
                continue;
            }
            if (use_por_filter && por_->is_dead_end(next_packed.data())) {
                ++dead_ends;
                continue;
            }

            SearchNodeMeta cm;
            cm.parent_id = static_cast<std::int32_t>(u);
            cm.op_id = op_id;
            cm.g_depth = cur_depth + 1U;
            cm.h_ff = h_rb_f;
            cm.h_lm = h_lm_u;
            cm.flags = 0U;

            auto [cid, inserted] = visited_insert_state(next_packed.data(), cm);
            if (!inserted) continue;
            if (nogoods_) node_ng_epoch.push_back(nogoods_->clause_epoch());
            ++out_res.generated;

            if (fdr_.is_goal_packed(next_packed.data())) {
                out_res.status = SearchStatus::Solved;
                out_res.plan = reconstruct_rb_plan(task_, metas, cid, out_res.plan_cost);
                out_res.phase = opts.phase_name;
                if (out_best_goals) *out_best_goals = 0;
                if (out_best_lm) *out_best_lm = 0;
                if (opts.trace) {
                    std::cerr << "rb=" << opts.phase_name
                              << " solved len=" << out_res.plan.size()
                              << " exp=" << local_expanded
                              << " la_jumps=" << la_jumps
                              << " la_steps=" << la_steps_total
                              << " black=" << black_vars_.size()
                              << " ni=" << num_non_inv_black_
                              << " elapsed=" << guard_.elapsed_sec() << '\n';
                }
                return true;
            }

            const std::uint32_t s = next_seq(op_id);
            const float q_rb_h = defer_pure_xfer ? (h_rb_f + 2.0f) : h_rb_f;
            push_q(Q_RB, RbOpenEntry{q_rb_h, h_lm_f, s, cid});
            if (push_rb_pref) {
                push_q(Q_RB_PREF, RbOpenEntry{h_rb_f, h_lm_f, s, cid});
            }
            if (defer_pure_xfer) {
                continue;
            }
            if (use_lm) {
                push_q(Q_LM, RbOpenEntry{h_lm_f, h_rb_f, s, cid});
                if (push_lm_pref) {
                    push_q(Q_LM_PREF, RbOpenEntry{h_lm_f, h_rb_f, s, cid});
                }
            }

            // Lightweight width-1 novelty over changed FDR vars for plateau escape
            const int cg = fdr_.count_unsatisfied_goals_packed(next_packed.data());
            const std::uint64_t pk = hash64_2(static_cast<std::uint64_t>(cg), lm_pk);
            bool w1 = false;
            for (int v : child_changed_vars) {
                const int nv = fdr_.read_var_packed(next_packed.data(), v);
                const std::uint64_t a =
                    static_cast<std::uint64_t>(var_atom_offset_[static_cast<std::size_t>(v)] + nv);
                if (set_nov1(hash64_2(pk, a) & kNov1Mask)) w1 = true;
            }
            if (w1) {
                push_q(Q_NOV, RbOpenEntry{1.0f, h_rb_f + h_lm_f, s, cid});
            }
        }
        maybe_reset_nov1();
        return false;
    };

    // Root forced-chain contraction (if enabled) + evaluation + lookahead + expansion
    std::uint32_t root_u = root_id;
    bool have_root_app = false;
    if (opts.use_v24_chains || use_acyc_filter || use_por_filter) {
        sg_.generate_applicable(cur_packed.data(), cur_ws, candidate_ops);
        have_root_app = true;
        acyc_forced_ops.clear();
        if (candidate_ops.empty() ||
            filter_por_and_acyc(cur_packed.data(), candidate_ops, &acyc_forced_ops, nullptr)) {
            out_res.status = SearchStatus::Unsolvable;
            out_res.phase = opts.phase_name;
            return true;
        }
        if (opts.use_v24_chains) {
            bool r_solved = false;
            bool r_dead = false;
            const int r_steps = contract_forced_chain(root_u, cur_ws, cur_packed, r_solved, r_dead);
            if (r_solved) return true;
            if (r_dead) {
                out_res.status = SearchStatus::Unsolvable;
                out_res.phase = opts.phase_name;
                return true;
            }
            if (r_steps > 0 && opts.use_dynamic_potentials && potentials_ && potentials_->is_active() &&
                potentials_->is_dead_end_dynamic(cur_packed.data(),
                                                 guard_.elapsed_sec() - phase_start_sec, 0.08, true)) {
                potentials_->note_pruned();
                out_res.status = SearchStatus::Unsolvable;
                out_res.phase = opts.phase_name;
                return true;
            }
        }
    }

    const double h_rb0 = evaluate(cur_ws, cur_packed.data(), rb_plan_buf, pref_rb);
    if (h_rb0 >= DEAD_END * 0.5) {
        out_res.status = SearchStatus::Unsolvable;
        out_res.phase = opts.phase_name;
        return true;
    }

    float best_h_rb = static_cast<float>(h_rb0);
    metas[static_cast<std::size_t>(root_u)].h_ff = best_h_rb;
    best_goals = fdr_.count_unsatisfied_goals_packed(cur_packed.data());
    if (use_lm) {
        if (opts.use_v22_rb) {
            best_lm = metas[static_cast<std::size_t>(root_u)].h_lm;
        } else {
            pref_lm.clear();
            if (root_u == root_id) {
                best_lm = lm_graph_.evaluate_root(cur_ws, scratch_lm.data(), pref_lm);
            } else {
                const std::int32_t rpar = metas[static_cast<std::size_t>(root_u)].parent_id;
                const std::uint64_t* rpar_ptr = lm_arena.ptr(metas[static_cast<std::size_t>(rpar)].lm_word_offset);
                best_lm = lm_graph_.evaluate(cur_ws, rpar_ptr, scratch_lm.data(), pref_lm);
            }
            metas[static_cast<std::size_t>(root_u)].h_lm = best_lm;
        }
    }
    {
        const std::uint64_t pk0 = hash64_2(static_cast<std::uint64_t>(best_goals),
                                           use_lm ? static_cast<std::uint64_t>(best_lm) : 0ULL);
        for (int v = 0; v < num_vars_; ++v) {
            const std::uint64_t a =
                static_cast<std::uint64_t>(var_atom_offset_[static_cast<std::size_t>(v)] +
                                           fdr_.read_var_packed(cur_packed.data(), v));
            set_nov1(hash64_2(pk0, a) & kNov1Mask);
        }
    }

    ++local_expanded;
    ++out_res.expanded;
    if (try_lookahead(root_u, cur_ws, cur_packed.data(), best_h_rb, use_lm ? best_lm : 0, rb_plan_buf)) {
        return true;
    }
    if (expand_node(root_u, cur_ws, cur_packed.data(), best_h_rb, use_lm ? best_lm : 0,
                    pref_rb, pref_lm, have_root_app)) {
        return true;
    }

    double cur_deadline = opts.deadline_sec;
    bool rb_extended = false;
    std::size_t local_pops = 0;

    // Main Red-Black GBFS loop
    while (true) {
        guard_.check_periodic();
        const double now = guard_.elapsed_sec();
        constexpr double kWinStallSec = 6.0;
        const bool v29_near_goal_ext =
            opts.use_v29_rb &&
            ((best_goals <= 1 && g_goals0 >= 2) ||
             (opts.paused_goals >= 0 && opts.paused_goals <= 1 &&
              best_goals <= opts.paused_goals && nogood_pruned > 0ULL));
        const bool winning_vs_paused =
            opts.use_v22_rb && opts.win_deadline_sec > 0.0 &&
            ((opts.paused_goals > 0 && best_goals < opts.paused_goals) ||
             (use_lm && opts.paused_lm > 0 && best_lm >= 0 &&
              static_cast<std::int64_t>(best_lm) * 4 <=
                  static_cast<std::int64_t>(opts.paused_lm) * 3) ||
             v29_near_goal_ext);
        if (now >= cur_deadline) {
            if (winning_vs_paused && opts.win_deadline_sec > cur_deadline &&
                (now - last_progress_sec) < kWinStallSec) {
                cur_deadline = opts.win_deadline_sec;
                rb_extended = true;
            } else if (!rb_extended && opts.extend_deadline_sec > cur_deadline) {
                const bool leads_paused =
                    (opts.paused_goals >= 0 && best_goals < opts.paused_goals) ||
                    (use_lm && opts.paused_lm >= 0 && best_lm < opts.paused_lm);
                const bool recent_prog = (now - last_progress_sec <= 1.0);
                if (leads_paused || recent_prog || v29_near_goal_ext) {
                    rb_extended = true;
                    cur_deadline = opts.extend_deadline_sec;
                } else {
                    break;
                }
            } else {
                break;
            }
        }
        if (opts.max_expansions > 0 && local_expanded >= opts.max_expansions) break;
        const double eff_stall =
            ((winning_vs_paused && opts.win_deadline_sec > opts.deadline_sec) ||
             (v29_near_goal_ext && opts.extend_deadline_sec > opts.deadline_sec))
                ? std::max(opts.stall_sec, kWinStallSec)
                : opts.stall_sec;
        if (eff_stall > 0.0 && local_expanded >= 256 &&
            now - last_progress_sec >= eff_stall) {
            break;
        }
        if ((local_pops & 63ULL) == 0ULL) {
            maybe_reset_nov1();
            const std::size_t cur_bytes = cur_rb_bytes();
            const std::size_t rb_vsize_pct =
                opts.use_v29_rb ? 86ULL
                                : (opts.use_v28_rb ? 82ULL
                                                   : (opts.use_v27_mem_nov ? 92ULL : 78ULL));
            const bool proc_mem_hit =
                guard_.memory_limit_mb() > 0 &&
                ((opts.use_v28_rb || opts.use_v27_mem_nov)
                     ? (guard_.current_rss_bytes() >= (mem_limit_bytes * 78ULL) / 100ULL ||
                        guard_.current_vsize_bytes() >= (mem_limit_bytes * rb_vsize_pct) / 100ULL)
                     : (guard_.current_vsize_bytes() >= (mem_limit_bytes * 78ULL) / 100ULL));
            if (cur_bytes >= max_bytes || proc_mem_hit) {
                break;
            }
        }

        int select_q = -1;
        std::int64_t best_prio = kNoPrio;
        for (int off = 0; off < kNumQ; ++off) {
            const int q = (next_q + off) % kNumQ;
            if (!queues[q].empty() && prio[q] < best_prio) {
                best_prio = prio[q];
                select_q = q;
            }
        }
        if (select_q < 0) {
            if (dropped_under_mem) {
                break;
            }
            // Exhausted entire reachable state space (complete search!)
            out_res.status = SearchStatus::Unsolvable;
            out_res.phase = opts.phase_name;
            return true;
        }

        auto update_empty_boost = [&](int q) {
            if (queues[q].empty()) {
                auto mp = queue_min(true);
                if (mp == kNoPrio) mp = queue_min(false, q);
                boost_active[q] = (prio[q] < mp);
            }
        };

        const RbOpenEntry entry = queues[select_q].top();
        queues[select_q].pop();
        ++local_pops;
        prio[select_q] += (select_q == Q_NOV) ? kNumQ : 1;
        next_q = (select_q + 1) % kNumQ;
        update_empty_boost(select_q);

        std::uint32_t u = 0;
        if (!entry.is_edge()) {
            u = entry.ref_id();
            if (metas[static_cast<std::size_t>(u)].flags & 1U) continue;
            metas[static_cast<std::size_t>(u)].flags |= 1U;

            std::memcpy(cur_packed.data(), arena.get(u),
                        static_cast<std::size_t>(words_per_state) * sizeof(std::uint64_t));
            if (nogoods_ &&
                static_cast<std::size_t>(u) < node_ng_epoch.size() &&
                node_ng_epoch[static_cast<std::size_t>(u)] < nogoods_->clause_epoch() &&
                nogoods_->matches_clauses_since(cur_packed.data(),
                                                node_ng_epoch[static_cast<std::size_t>(u)])) {
                ++nogood_pruned;
                nogoods_->note_pruned();
                metas[static_cast<std::size_t>(u)].flags |= 2U;
                continue;
            }
        } else {
            const std::uint32_t eid = entry.ref_id();
            SearchEdge& edge = edges[static_cast<std::size_t>(eid)];
            const std::uint32_t par_id = edge.parent_id;
            const int op_id = edge.op_id;
            if (op_id >= 0) {
                edge.op_id = -1;
            }
            if (opts.use_v27_mem_nov) {
                std::uint8_t& rc = edge_refcnt[static_cast<std::size_t>(eid)];
                if (rc > 0U) {
                    --rc;
                    if (rc == 0U) {
                        edge.op_id = -1;
                        free_edges.push_back(eid);
                    }
                }
            }
            if (op_id < 0) continue;

            const auto& op = task_.operators[static_cast<std::size_t>(op_id)];
            const std::uint64_t* par_packed = arena.get(par_id);
            scratch_fired.clear();
            if (op.cond_effects.empty()) {
                fdr_.apply_to_packed_strips(op, par_packed, cur_packed.data());
            } else {
                fdr_.unpack(par_packed, par_ws);
                fdr_.apply_to_packed(op, par_ws, par_packed, cur_packed.data(), scratch_fired);
            }

            if (visited_find_state(cur_packed.data()) != FlatStateHashSet::EMPTY) {
                continue;
            }

            const bool need_lazy_check =
                (nogoods_ && nogoods_->has_nogoods()) || (potentials_ && potentials_->is_active());
            if (need_lazy_check) {
                child_changed_vars.clear();
                const int n_base = task_.num_base_facts;
                auto rec_lazy = [&](int f) {
                    if (f < 0 || f >= n_base) return;
                    const int v = fdr_.fact_to_var(f);
                    if (fdr_.read_var_packed(cur_packed.data(), v) !=
                        fdr_.read_var_packed(par_packed, v)) {
                        child_changed_vars.push_back(v);
                    }
                };
                for (int f : op.add_effects) rec_lazy(f);
                for (int f : op.del_effects) rec_lazy(f);
                for (int ci : scratch_fired) {
                    for (int f : op.cond_effects[static_cast<std::size_t>(ci)].adds) rec_lazy(f);
                    for (int f : op.cond_effects[static_cast<std::size_t>(ci)].dels) rec_lazy(f);
                }
                if (nogoods_ && nogoods_->has_nogoods()) {
                    const bool ng_hit =
                        nogoods_->matches_changed(cur_packed.data(), child_changed_vars) ||
                        (static_cast<std::size_t>(par_id) < node_ng_epoch.size() &&
                         node_ng_epoch[static_cast<std::size_t>(par_id)] < nogoods_->clause_epoch() &&
                         nogoods_->matches_clauses_since(
                             cur_packed.data(),
                             node_ng_epoch[static_cast<std::size_t>(par_id)]));
                    if (ng_hit) {
                        ++nogood_pruned;
                        nogoods_->note_pruned();
                        continue;
                    }
                }
                if (potentials_ && potentials_->is_active() &&
                    potentials_->matches_static_changed(cur_packed.data(), child_changed_vars)) {
                    potentials_->note_pruned();
                    continue;
                }
            }
            if (acyclic_deadends_ && acyclic_deadends_->is_active() &&
                acyclic_deadends_->is_dead_end(cur_packed.data())) {
                ++dead_ends;
                acyclic_deadends_->note_pruned();
                continue;
            }
            if (use_por_filter && por_->is_dead_end(cur_packed.data())) {
                ++dead_ends;
                continue;
            }

            SearchNodeMeta cm;
            cm.parent_id = static_cast<std::int32_t>(par_id);
            cm.op_id = op_id;
            cm.g_depth = metas[static_cast<std::size_t>(par_id)].g_depth + 1U;
            cm.h_ff = entry.h;
            cm.h_lm = metas[static_cast<std::size_t>(par_id)].h_lm;
            cm.flags = 1U;

            auto [new_id, inserted] = visited_insert_precanon(
                cur_packed.data(), orbit_active ? canon_packed.data() : cur_packed.data(), cm);
            if (!inserted) continue;
            if (nogoods_) node_ng_epoch.push_back(nogoods_->clause_epoch());
            ++out_res.generated;
            u = new_id;

            if (fdr_.is_goal_packed(cur_packed.data())) {
                out_res.status = SearchStatus::Solved;
                out_res.plan = reconstruct_rb_plan(task_, metas, u, out_res.plan_cost);
                out_res.phase = opts.phase_name;
                if (out_best_goals) *out_best_goals = 0;
                if (out_best_lm) *out_best_lm = 0;
                if (opts.trace) {
                    std::cerr << "rb=" << opts.phase_name
                              << " solved(lazy) len=" << out_res.plan.size()
                              << " exp=" << local_expanded
                              << " la_jumps=" << la_jumps
                              << " la_steps=" << la_steps_total
                              << " black=" << black_vars_.size()
                              << " ni=" << num_non_inv_black_
                              << " elapsed=" << guard_.elapsed_sec() << '\n';
                }
                return true;
            }
        }

        if (opts.use_dynamic_potentials && potentials_ && potentials_->is_active() &&
            potentials_->is_dead_end_dynamic(cur_packed.data(),
                                             guard_.elapsed_sec() - phase_start_sec, 0.08, true)) {
            ++dead_ends;
            potentials_->note_pruned();
            metas[static_cast<std::size_t>(u)].flags |= 2U;
            continue;
        }
        fdr_.unpack(cur_packed.data(), cur_ws);

        bool have_app = false;
        if (opts.use_v24_chains || use_acyc_filter || use_por_filter) {
            sg_.generate_applicable(cur_packed.data(), cur_ws, candidate_ops);
            have_app = true;
            acyc_forced_ops.clear();
            if (candidate_ops.empty()) {
                ++dead_ends;
                metas[static_cast<std::size_t>(u)].flags |= 2U;
                continue;
            }
            if (filter_por_and_acyc(cur_packed.data(), candidate_ops, &acyc_forced_ops, nullptr)) {
                metas[static_cast<std::size_t>(u)].flags |= 2U;
                continue;
            }
            if (opts.use_v24_chains) {
                bool c_solved = false;
                bool c_dead = false;
                const int c_steps = contract_forced_chain(u, cur_ws, cur_packed, c_solved, c_dead);
                if (c_solved) return true;
                if (c_dead) continue;
                if (c_steps > 0 && opts.use_dynamic_potentials && potentials_ && potentials_->is_active() &&
                    potentials_->is_dead_end_dynamic(cur_packed.data(),
                                                     guard_.elapsed_sec() - phase_start_sec, 0.08, true)) {
                    ++dead_ends;
                    potentials_->note_pruned();
                    metas[static_cast<std::size_t>(u)].flags |= 2U;
                    continue;
                }
            }
        }

        const double h_rb_raw = evaluate(cur_ws, cur_packed.data(), rb_plan_buf, pref_rb);
        if (h_rb_raw >= DEAD_END * 0.5) {
            ++dead_ends;
            metas[static_cast<std::size_t>(u)].flags |= 2U;
            if (nogoods_) nogoods_->learn_from_dead_end(cur_packed.data());
            continue;
        }
        const float h_rb_f = static_cast<float>(h_rb_raw);
        metas[static_cast<std::size_t>(u)].h_ff = h_rb_f;

        int h_lm_u = 0;
        pref_lm.clear();
        if (use_lm) {
            const std::int32_t par = metas[static_cast<std::size_t>(u)].parent_id;
            const std::uint32_t par_off = metas[static_cast<std::size_t>(par)].lm_word_offset;
            const std::uint64_t* par_ptr = lm_arena.ptr(par_off);
            if (opts.use_v22_rb) {
                if ((metas[static_cast<std::size_t>(u)].flags & 4U) != 0U) {
                    h_lm_u = metas[static_cast<std::size_t>(u)].h_lm;
                } else {
                    h_lm_u = lm_graph_.evaluate_h(cur_ws, par_ptr, scratch_lm.data());
                    if (std::memcmp(scratch_lm.data(), par_ptr, lm_words * sizeof(std::uint64_t)) == 0) {
                        metas[static_cast<std::size_t>(u)].lm_word_offset = par_off;
                    } else {
                        const std::uint32_t new_off = lm_arena.allocate();
                        std::memcpy(lm_arena.ptr(new_off), scratch_lm.data(), lm_words * sizeof(std::uint64_t));
                        metas[static_cast<std::size_t>(u)].lm_word_offset = new_off;
                    }
                    metas[static_cast<std::size_t>(u)].flags |= 4U;
                    metas[static_cast<std::size_t>(u)].h_lm = h_lm_u;
                }
            } else {
                h_lm_u = lm_graph_.evaluate(cur_ws, par_ptr, scratch_lm.data(), pref_lm);
                if ((metas[static_cast<std::size_t>(u)].flags & 4U) == 0U) {
                    if (std::memcmp(scratch_lm.data(), par_ptr, lm_words * sizeof(std::uint64_t)) == 0) {
                        metas[static_cast<std::size_t>(u)].lm_word_offset = par_off;
                    } else {
                        const std::uint32_t new_off = lm_arena.allocate();
                        std::memcpy(lm_arena.ptr(new_off), scratch_lm.data(), lm_words * sizeof(std::uint64_t));
                        metas[static_cast<std::size_t>(u)].lm_word_offset = new_off;
                    }
                    metas[static_cast<std::size_t>(u)].flags |= 4U;
                }
                metas[static_cast<std::size_t>(u)].h_lm = h_lm_u;
            }
        }

        const int cur_g = fdr_.count_unsatisfied_goals_packed(cur_packed.data());
        const bool imp_rb = (h_rb_f < best_h_rb);
        const bool imp_lm = (use_lm && h_lm_u < best_lm);
        const bool imp_g = (cur_g < best_goals);
        if (imp_rb) best_h_rb = h_rb_f;
        if (imp_lm) best_lm = h_lm_u;
        if (imp_g) best_goals = cur_g;

        if (imp_rb || imp_lm || imp_g) {
            last_progress_sec = guard_.elapsed_sec();
            exp_since_improve = 0;
            const std::int64_t min_p = min_active_prio();
            std::int64_t new_min = min_p;
            auto boost_pref = [&](int q) {
                if (queues[q].empty() && !boost_active[q]) prio[q] = std::max(prio[q], min_p);
                prio[q] = std::max(prio[q] - 1000, min_p - 2000);
                boost_active[q] = queues[q].empty();
                new_min = std::min(new_min, prio[q]);
            };
            boost_pref(Q_RB_PREF);
            if (use_lm) boost_pref(Q_LM_PREF);
            normalize_prios(new_min);
        } else if (++exp_since_improve >= 512) {
            const std::int64_t min_p = min_active_prio();
            prio[Q_NOV] = std::min(prio[Q_NOV], min_p) - 256;
            boost_active[Q_NOV] = queues[Q_NOV].empty();
            exp_since_improve = 0;
            normalize_prios(std::min(min_p, prio[Q_NOV]));
        }

        ++local_expanded;
        ++out_res.expanded;

        if (imp_rb || imp_lm || imp_g || (local_expanded & 7ULL) == 0ULL) {
            if (try_lookahead(u, cur_ws, cur_packed.data(), h_rb_f, h_lm_u, rb_plan_buf)) {
                return true;
            }
        }
        if (expand_node(u, cur_ws, cur_packed.data(), h_rb_f, h_lm_u, pref_rb, pref_lm, have_app)) {
            return true;
        }
    }

    if (out_best_goals) *out_best_goals = best_goals;
    if (out_best_lm) *out_best_lm = use_lm ? best_lm : best_goals;
    if (opts.trace) {
        std::cerr << "rb=" << opts.phase_name
                  << " stop exp=" << local_expanded
                  << " la_jumps=" << la_jumps
                  << " la_steps=" << la_steps_total
                  << " chain_steps=" << chain_steps_total
                  << " dead=" << dead_ends
                  << " ng=" << (nogoods_ ? nogoods_->size() : 0ULL)
                  << " ng_pruned=" << nogood_pruned
                  << " best_rb=" << best_h_rb
                  << " best_g=" << best_goals
                  << " best_lm=" << (use_lm ? best_lm : best_goals)
                  << " black=" << black_vars_.size()
                  << " ni=" << num_non_inv_black_
                  << " elapsed=" << guard_.elapsed_sec() << '\n';
    }
    return false;
}

} // namespace autoplan
