#pragma once

#include "fdr.hpp"
#include "landmarks.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "task.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace autoplan {

class DeadEndNogoodDB;
class PotentialDeadEndDetector;

struct DecoupledOptions {
    bool use_landmarks = true;
    bool allow_fork_landmarks = false;
    bool use_v21_decoupled = true;
    bool use_v22_decoupled = true;
    bool use_v23_decoupled = true;  // Q_NOV + Q_TYPE escape, eager low-branch dedup, lm_confirms on <=4 goals
    bool use_v23_potentials = true; // multi-var leaf projection + pure-transfer exclusion from eval_all_edges
    bool use_v24_decoupled = true;  // unblock stall under strong few_goal_lm_win + raised large-task caps
    bool use_v25_decoupled = true;  // mobility-decoupled strong landmark/ff win extension
    bool use_v27_dec = true;        // v0.27 fast high-op mono, PagedMinHeap/RSS guard, op_seed diversification
    bool use_v28_mem = true;        // v0.28 PagedMinHeap open lists, accurate bytes, safe VSize guard & 1-leaf cap
    bool use_v29_dec = true;        // v0.29 symmetric-leaf accounting, prevail-buffer leaf & 2-stage reversible goals
    std::uint64_t op_seed = 0;      // non-zero: round-seeded tie-break diversification
    double deadline_sec = 0.0;
    double extend_deadline_sec = 0.0; // optional extension if actively making heuristic progress
    double win_deadline_sec = 0.0;    // extended budget when clearly outperforming paused initial search
    int paused_goals = -1;            // unsatisfied goals of paused initial search (-1 = unknown)
    int paused_lm = -1;               // unsatisfied landmarks of paused initial search (-1 = unknown)
    double stall_sec = 0.0;           // 0 = disabled
    std::size_t max_expansions = 0;
    std::size_t max_bytes = 512ULL << 20;
    bool trace = false;
    std::string phase_name = "decoupled";
};

// Generalized Multi-Variable Star-Topology Decoupled Search Engine.
// Supports 1-variable and compact multi-variable (2..4 var, <= 256 reachable states) leaves,
// unifying Fork Decoupling (pure-fork goal leaves) and Inverted-Fork / Mobility Decoupling
// using exact lazy edge expansion with deduplicated pops, incremental dependent-leaf closure,
// generalized pure-fork goal canonicalization, exact simulation & monotone center dominance,
// decoupled unit-cost FF (+ landmarks), and exact spine-BFS reconstruction with concrete
// forward self-verification.
class DecoupledEngine {
public:
    DecoupledEngine(const Task& task,
                    const FDREncoder& fdr,
                    const LandmarkGraph& lm_graph,
                    ResourceGuard& guard,
                    bool allow_multivar = true,
                    const DeadEndNogoodDB* nogoods = nullptr,
                    const PotentialDeadEndDetector* potentials = nullptr,
                    bool use_v22_decoupled = true,
                    bool use_v23_decoupled = true,
                    bool use_v24_decoupled = true,
                    bool enable_v25_dec = true,
                    double ctor_budget_sec = 0.0,
                    bool enable_v26_dec = true,
                    bool enable_v27_dec = true,
                    bool enable_v28_dec = true,
                    bool enable_v29_dec = true);

    bool is_active() const noexcept { return active_; }
    bool is_symmetric_mobility() const noexcept { return symmetric_mobility_; }
    bool has_reversible_pres_goals() const noexcept { return has_rev_pres_goals_; }
    bool is_strong_factoring() const noexcept {
        if (!active_ || num_leaves_ < 2) return false;
        if (num_pf_goals_ >= 2 || num_multivar_leaves_ == 0) return true;
        return use_v22_decoupled_ && num_leaves_ >= 4 && num_sim_leaves_ >= 4 &&
               static_cast<int>(mono_center_vars_.size()) >= 4;
    }
    bool is_mobility_only() const noexcept { return active_ && num_leaves_ == 1; }
    int num_leaves() const noexcept { return num_leaves_; }
    int num_multivar_leaves() const noexcept { return num_multivar_leaves_; }
    int num_pure_fork_goals() const noexcept { return num_pf_goals_; }
    int num_leaf_ops() const noexcept { return num_leaf_ops_; }
    int num_center_ops() const noexcept { return static_cast<int>(cops_.size()); }
    double leaf_op_compression_ratio() const noexcept {
        const int sum_ops = num_leaf_ops_ + static_cast<int>(cops_.size());
        const int denom = (sum_ops > 1) ? sum_ops : 1;
        return static_cast<double>(num_leaf_ops_) / static_cast<double>(denom);
    }
    int num_monotone_center_vars() const noexcept { return static_cast<int>(mono_center_vars_.size()); }
    bool monotone_var_dominates(int var, int a, int b) const noexcept {
        for (const auto& mv : mono_center_vars_) {
            if (mv.var == var) {
                if (a < 0 || a >= mv.dom || b < 0 || b >= mv.dom) return false;
                return mv.dominates(a, b);
            }
        }
        return false;
    }
    int num_sim_leaves() const noexcept { return num_sim_leaves_; }

    // Runs decoupled search from ws0. Returns true iff a verified plan (or proved unsolvable)
    // was written into res; returns false on time/memory/stall cutoff.
    bool run(const WorkingState& ws0,
             const DecoupledOptions& opts,
             SearchResult& res);

private:
    struct VarVal {
        int var = -1;
        int val = -1;
    };

    struct LeafEdge {
        int to_val = -1;
        int op_id = -1;
        std::vector<VarVal> center_pres;
    };

    struct MultiLeafTouch {
        int leaf = -1;
        bool has_pre = false;
        bool has_eff = false;
        int full_overwrite_dst = -1;
        std::array<std::uint64_t, 4> pre_mask{};
        // Populated only when has_eff && full_overwrite_dst < 0: maps src dense state -> dst dense state (-1 if invalid).
        std::vector<std::int16_t> eff_map;
    };

    struct CenterOpInfo {
        int op_id = -1;
        bool has_unprecond_del = false;
        std::vector<VarVal> center_pres;
        std::vector<VarVal> leaf_pres;
        std::vector<VarVal> center_effs;
        std::vector<VarVal> leaf_effs;
        std::vector<MultiLeafTouch> multi_leaf_touches;
        std::vector<int> neg_center_facts;
    };

    struct CenterSGNode {
        int var = -1;
        std::vector<int> op_indices;
        int default_child = -1;
        std::vector<std::pair<int, int>> val_children;
    };

    void build_center_sg();
    int build_center_sg_rec(const std::vector<int>& idxs, std::vector<std::uint8_t>& used);
    void generate_center_ops(const std::uint64_t* dec_st, std::vector<int>& out) const;

    void build_leaf_simulation();
    void build_monotone_center_vars();
    void build_cvar_dep_leaves();
    void detect_v29_structure(const std::vector<int>& init_vals);
    void build_flat_rpg(const std::vector<std::uint8_t>& op_keep,
                        const std::vector<std::uint8_t>& rel_prop);
    int eval_decoupled_ff(const WorkingState& ws,
                          const std::uint64_t* dec_st,
                          std::vector<int>& out_pref,
                          std::vector<std::pair<int, int>>* out_rplan = nullptr,
                          const std::vector<int>* custom_goals = nullptr,
                          const std::vector<std::uint8_t>* custom_is_goal = nullptr,
                          bool allow_learn_cut = true);
    bool run_core(const WorkingState& ws0,
                  const DecoupledOptions& opts,
                  SearchResult& res,
                  std::vector<int>* out_plan_ids = nullptr,
                  WorkingState* out_best_peel_ws = nullptr,
                  std::vector<int>* out_best_peel_plan = nullptr,
                  int* out_best_peel_sq = nullptr);
    bool run_two_stage_rev_goals(const WorkingState& ws0,
                                 const DecoupledOptions& opts,
                                 SearchResult& res);
    bool matches_dec_cut(const std::uint64_t* dec_st);
    void learn_dec_cut(int eid);
    void ensure_rpg_prods();

    void close_leaf(int li,
                    const std::uint64_t* dec_st,
                    std::uint64_t* r_ptr,
                    bool allow_canonicalize,
                    std::vector<int>* pval = nullptr,
                    std::vector<int>* pop = nullptr) const;

    int read_cv(const std::uint64_t* pk, int v) const noexcept {
        const std::size_t idx = static_cast<std::size_t>(v);
        return static_cast<int>((pk[cvar_widx_[idx]] >> cvar_shift_[idx]) & cvar_mask_[idx]);
    }
    void write_cv(std::uint64_t* pk, int v, int val) const noexcept {
        const std::size_t idx = static_cast<std::size_t>(v);
        const int wi = cvar_widx_[idx];
        const std::uint8_t sh = cvar_shift_[idx];
        const std::uint64_t m = cvar_mask_[idx];
        pk[wi] = (pk[wi] & ~(m << sh)) | (static_cast<std::uint64_t>(val) << sh);
    }

    const Task& task_;
    const FDREncoder& fdr_;
    const LandmarkGraph& lm_graph_;
    ResourceGuard& guard_;

    bool active_ = false;
    bool goal_conflict_ = false;
    int num_vars_ = 0;
    int num_leaves_ = 0;
    int num_multivar_leaves_ = 0;
    int num_pf_goals_ = 0;
    int num_leaf_ops_ = 0;
    int chosen_strat_ = -1;

    std::vector<int> goal_val_;
    std::vector<int> none_val_;
    std::vector<std::uint8_t> var_is_live_;
    std::vector<std::vector<int>> leaf_vars_;
    std::vector<int> var_to_leaf_;
    std::vector<int> var_leaf_pos_;
    std::vector<int> leaf_dom_;
    std::vector<int> leaf_word_off_;
    std::vector<int> leaf_nwords_;
    std::vector<std::uint8_t> leaf_has_goal_;
    std::vector<std::vector<std::uint64_t>> leaf_goal_mask_;
    std::vector<std::vector<std::uint64_t>> leaf_goal_sink_mask_;
    std::vector<std::uint8_t> leaf_has_cpre_;
    std::vector<std::uint8_t> leaf_has_partial_eff_;
    std::vector<std::vector<std::uint64_t>> leaf_cpre_mask_;
    std::vector<std::vector<std::uint64_t>> leaf_cpre_ancestors_;
    std::vector<std::uint8_t> pure_fork_goal_;
    std::vector<std::vector<std::array<int, 4>>> leaf_state_vals_;
    std::vector<std::vector<std::array<int, 4>>> leaf_state_facts_;
    std::vector<std::unordered_map<std::uint64_t, int>> leaf_tuple_to_id_;
    std::vector<std::vector<int>> cvar_to_dep_leaves_;
    int total_leaf_words_ = 0;

    std::vector<int> center_vars_;
    std::vector<VarVal> center_goal_vars_;
    std::vector<VarVal> center_neg_goals_;
    std::vector<int> cvar_widx_;
    std::vector<std::uint8_t> cvar_shift_;
    std::vector<std::uint64_t> cvar_mask_;
    int c_words_ = 1;
    int dec_words_ = 1;
    std::vector<std::uint64_t> non_mono_center_mask_;

    // Exact leaf simulation preorder & antichain pruning (Gnad & Hoffmann JAIR 2018)
    int num_sim_leaves_ = 0;
    std::vector<std::uint8_t> leaf_has_sim_;
    // Indexed by [li][val * leaf_nwords_[li] + w]
    std::vector<std::vector<std::uint64_t>> leaf_strict_dom_by_;
    std::vector<std::vector<std::uint64_t>> leaf_strict_dominates_;
    std::vector<std::vector<std::uint64_t>> leaf_sim_by_;

    // Acyclic monotone resource center variable dominance (e.g., fuel / time)
    struct MonoCenterVar {
        int var = -1;
        int dom = 0;
        int nwords = 0;
        // Bitset: dom_bits[a * nwords + (b >> 6)] bit (b & 63) == 1 iff value a dominates value b
        std::vector<std::uint64_t> dom_bits;
        bool dominates(int a, int b) const noexcept {
            return ((dom_bits[static_cast<std::size_t>(a) * static_cast<std::size_t>(nwords) +
                              static_cast<std::size_t>(b >> 6)] >> (b & 63)) & 1ULL) != 0ULL;
        }
    };
    std::vector<MonoCenterVar> mono_center_vars_;

    std::vector<std::vector<std::vector<LeafEdge>>> leaf_edges_;
    std::vector<std::vector<LeafEdge>> leaf_any_edges_;
    std::vector<CenterOpInfo> cops_;
    std::vector<CenterSGNode> csg_nodes_;
    mutable std::vector<int> bfs_q_;
    mutable std::vector<int> csg_stk_;

    // Dual-mode backward-relevant unit-cost delete-relaxed RPG:
    // - Compressed precondition-group 1-watched RPG when live ops <= 250k
    // - Zero-hash-map flat CSR counter RPG when live ops > 250k (L3-friendly & fast ctor)
    bool rpg_flat_mode_ = false;
    int num_rpg_props_ = 0;
    int num_neg_props_ = 0;
    int num_rpg_rules_ = 0;
    int num_rpg_pgs_ = 0;
    std::vector<int> fact_to_neg_slot_;
    std::vector<int> tracked_neg_facts_;
    std::vector<std::uint8_t> rpg_rel_prop_;
    // Flat counter-RPG arrays (populated only when rpg_flat_mode_ == true)
    std::vector<int> rpg_flat_op_id_;
    std::vector<int> rpg_flat_pre_off_;
    std::vector<int> rpg_flat_pre_dat_;
    std::vector<int> rpg_flat_add_off_;
    std::vector<int> rpg_flat_add_dat_;
    std::vector<int> rpg_flat_p2o_off_;
    std::vector<int> rpg_flat_p2o_dat_;
    std::vector<int> rpg_flat_unsat0_;
    std::vector<int> rpg_flat_unsat_;
    std::vector<int> rpg_flat_zero_ops_;
    std::vector<int> rpg_flat_o_fired_;
    std::vector<int> rpg_flat_dirty_ops_;
    // Compressed PG 1-watched RPG arrays (populated only when rpg_flat_mode_ == false)
    std::vector<int> rpg_pg_pre_off_;
    std::vector<int> rpg_pg_pre_dat_;
    std::vector<int> rpg_pg_rules_off_;
    std::vector<int> rpg_pg_rules_dat_;
    std::vector<int> rpg_rule_pre_group_;
    std::vector<int> rpg_rule_add_off_;
    std::vector<int> rpg_rule_add_dat_;
    std::vector<int> rpg_rule_cops_off_;
    std::vector<int> rpg_rule_cops_dat_;
    std::vector<int> rpg_init_watch_off_;
    std::vector<int> rpg_init_watch_dat_;
    std::vector<int> rpg_zero_pgs_;
    std::vector<int> rpg_pg_watch_pos_;
    std::vector<int> rpg_pg_moved_;
    std::vector<int> rpg_pg_fired_;
    std::vector<int> rpg_dyn_head_;
    std::vector<int> rpg_dyn_next_;
    std::vector<int> rpg_dirty_pgs_;
    std::vector<int> rpg_dirty_props_;
    std::vector<int> rpg_dirty_p_stamp_;
    std::vector<int> rpg_layer_;
    std::vector<int> rpg_supp_;
    std::vector<int> rpg_p_reached_;
    std::vector<int> rpg_p_settled_;
    std::vector<int> rpg_p_mark_;
    std::vector<int> rpg_rule_used_;
    std::vector<int> rpg_q_cur_;
    std::vector<int> rpg_q_next_;
    std::vector<int> rpg_g_q_;
    std::vector<int> rpg_goal_props_;
    std::vector<std::uint8_t> rpg_is_goal_;
    int rpg_eval_id_ = 0;

    // Lazy sound delete-relaxation unreached-cut cache (evaluated directly on packed dec_st)
    struct DecCutLit {
        // kind: 0 = center var == val, 1 = center var != val,
        //       2 = 1-var leaf bit val set, 3 = multi-var leaf mask overlap (<= 4 words),
        //       4 = 1-var leaf any bit != val set
        std::uint8_t kind = 0;
        int id = -1;
        int val = -1;
        std::array<std::uint64_t, 4> mask{};
    };
    struct DecCut {
        std::vector<DecCutLit> lits;
    };
    bool cut_lit_holds(const DecCutLit& lit, const std::uint64_t* dec_st) const noexcept;
    bool rpg_prods_built_ = false;
    std::vector<int> rpg_prop_prods_off_;
    std::vector<int> rpg_prop_prods_dat_;
    std::vector<int> cut_stamp_;
    int cut_id_ = 0;
    std::vector<DecCut> dec_cuts_;
    std::vector<std::uint64_t> dec_cut_hashes_;
    const PotentialDeadEndDetector* potentials_ = nullptr;
    bool use_v22_decoupled_ = true;
    bool use_v23_decoupled_ = true;
    bool use_v24_decoupled_ = true;
    bool enable_v25_dec_ = true;
    bool enable_v26_dec_ = true;
    bool enable_v27_dec_ = true;
    bool enable_v28_dec_ = true;
    bool enable_v29_dec_ = true;
    bool symmetric_mobility_ = false;
    bool all_leaves_sym_nodom_ = false;
    bool has_rev_pres_goals_ = false;
    bool in_stage2_ = false;
    std::vector<std::vector<int>> center_rev_cg_;
    std::vector<std::vector<int>> center_goal_dtg_dist_; // [v][val] = shortest DTG dist to goal_val_[v]
    double ctor_dl_ = 1e18;

    friend struct DecoupledV28Diag;
    friend struct DecoupledV29Diag;
    std::size_t last_dom_pruned_ = 0;
    std::size_t last_peak_cur_bytes_ = 0;
    int last_best_goals_ = -1;
    int last_best_lm_ = -1;
    bool last_beat_paused_ = false;
    bool last_hit_vsize_guard_ = false;
    bool last_used_paged_heap_ = false;
    bool last_used_dom_ = false;
    bool last_used_two_stage_ = false;
};

} // namespace autoplan
