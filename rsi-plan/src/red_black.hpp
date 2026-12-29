#pragma once

#include "acyclic_deadends.hpp"
#include "fdr.hpp"
#include "landmarks.hpp"
#include "nogoods.hpp"
#include "potential_deadends.hpp"
#include "resource_guard.hpp"
#include "search.hpp"
#include "successor_generator.hpp"
#include "symmetry.hpp"
#include "task.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace autoplan {

class OrbitSymmetry;
class CommutativeOneShotPOR;

struct RedBlackOptions {
    bool use_landmarks = true;
    bool use_lookahead = true;
    double deadline_sec = 1e18;
    double extend_deadline_sec = 0.0; // > deadline_sec: optional single extension when progressing
    double win_deadline_sec = 0.0;    // extended budget when clearly outperforming paused initial search
    int paused_goals = -1;            // >= 0: baseline goals to beat for extension
    int paused_lm = -1;               // >= 0: baseline landmarks to beat for extension
    double stall_sec = 0.0;           // >0: exit early if no progress for stall_sec after warmup
    std::size_t max_expansions = 0;   // 0 = unlimited
    std::size_t max_bytes = 0;        // 0 = auto from ResourceGuard
    bool use_dynamic_potentials = true; // allow pop-time budgeted Tier-2 dynamic potentials
    bool use_v22_rb = true;
    bool use_v23_rb = true;
    bool use_v24_rb = true;
    bool use_v24_chains = true;
    bool use_v25_rb = true;
    bool use_v26_por_mem = true;
    bool use_v26_heur = true;
    bool use_v27_mem_nov = true;
    bool use_v28_rb = true;
    bool use_v29_rb = true;
    bool use_v30_rb = true;
    std::uint64_t op_seed = 0;
    const OrbitSymmetry* orbit_sym = nullptr;
    bool trace = false;
    const char* phase_name = "rb-gbfs";
};

// Mercury-style Red-Black Partial Delete-Relaxation Engine (h^RB + Concrete Lookahead + RB-GBFS).
// Shares precomputed FDREncoder, SuccessorGenerator, TaskSymmetry, and LandmarkGraph.
class RedBlackEngine {
public:
    static constexpr double DEAD_END = 1e30;

    RedBlackEngine(const Task& task,
                   const FDREncoder& fdr,
                   SuccessorGenerator& sg,
                   TaskSymmetry* symmetry,
                   const LandmarkGraph& lm_graph,
                   ResourceGuard& guard,
                   DeadEndNogoodDB* nogoods = nullptr,
                   bool enable_v18 = true,
                   const PotentialDeadEndDetector* potentials = nullptr,
                   const AcyclicOneShotDeadEndDetector* acyclic_deadends = nullptr,
                   bool enable_v23_rb = true,
                   bool enable_v24_rb = true,
                   bool enable_v25_rb = true,
                   const CommutativeOneShotPOR* por = nullptr,
                   bool enable_v26_heur = true,
                   bool enable_v26_budget = true,
                   bool enable_v28_rb = true,
                   bool enable_v29_rb = true,
                   bool enable_v30_rb = true);

    bool is_active() const noexcept { return active_; }
    int num_black_vars() const noexcept { return static_cast<int>(black_vars_.size()); }
    int num_non_inv_black_vars() const noexcept { return num_non_inv_black_; }
    std::size_t last_peak_edges() const noexcept { return last_peak_edges_; }
    std::size_t last_recycled_edges() const noexcept { return last_recycled_edges_; }
    std::size_t last_nov1_resets() const noexcept { return last_nov1_resets_; }

    // Evaluate h^RB on a concrete state.
    // Returns DEAD_END ONLY when proved unreachable by sound delete-relaxation / fixed-point DTG analysis.
    // Populates out_rb_plan (sequence of operator IDs) and out_pref_ops (applicable ops in plan).
    double evaluate(const WorkingState& ws,
                    const std::uint64_t* packed,
                    std::vector<int>& out_rb_plan,
                    std::vector<int>& out_pref_ops);

    // Run Red-Black GBFS with concrete lookahead, preferred operators, landmarks, and novelty.
    // Returns true if Solved or proved Unsolvable; false if deadline/stall/memory cap reached.
    bool run(const WorkingState& ws0,
             const RedBlackOptions& opts,
             SearchResult& out_res,
             int* out_best_goals = nullptr,
             int* out_best_lm = nullptr);

private:
    struct DtgEdge {
        std::int32_t dst = 0;
        std::int32_t op_id = 0;
        std::int32_t bce_id = -1; // -1 for unconditional black effect; >= 0 for black-CE index
        std::uint8_t has_other_bpre = 0;
    };

    struct CarrierResPair {
        int carrier_bi = -1; // invertible black var (D <= 128)
        int res_bi = -1;     // acyclic non-invertible black resource var (D <= 512)
    };

    struct RbBlackReq {
        int bi = -1;
        int val = 0;
        std::uint8_t is_neg = 0;
    };

    bool run_base_rpg(const std::uint64_t* packed,
                      std::vector<int>& out_rp_ops,
                      bool run_to_fixpoint = false);
    bool check_rb_dead_end(const std::uint64_t* packed);

    bool is_red_sat(int op_id) const noexcept;
    bool is_black_sat(int op_id) const noexcept;
    bool is_rce_red_sat(int rce_id) const noexcept;
    bool is_rce_black_sat(int rce_id) const noexcept;
    bool is_rce_sat(int rce_id) const noexcept;
    bool is_bce_red_sat(int bce_id) const noexcept;
    bool is_bce_black_sat(int bce_id) const noexcept;
    bool is_bce_sat(int bce_id) const noexcept;
    void relax_black_var(int bi) noexcept;
    void apply_rb_op(int op_id, std::vector<int>& out_rb_plan, bool record_undo = false) noexcept;
    int edge_resource_cost(int bi, int op_id) const noexcept;
    bool repair_black_var(int bi,
                          int target_val,
                          int depth,
                          std::size_t step_cap,
                          std::vector<int>& out_rb_plan,
                          bool target_is_neg = false);

    const Task& task_;
    const FDREncoder& fdr_;
    SuccessorGenerator& sg_;
    TaskSymmetry* symmetry_;
    const LandmarkGraph& lm_graph_;
    ResourceGuard& guard_;
    DeadEndNogoodDB* nogoods_ = nullptr;
    const PotentialDeadEndDetector* potentials_ = nullptr;
    const AcyclicOneShotDeadEndDetector* acyclic_deadends_ = nullptr;
    const CommutativeOneShotPOR* por_ = nullptr;
    bool enable_v18_ = true;
    bool enable_v23_rb_ = true;
    bool enable_v24_rb_ = true;
    bool enable_v25_rb_ = true;
    bool enable_v26_heur_ = true;
    bool enable_v26_budget_ = true;
    bool enable_v28_rb_ = true;
    bool enable_v29_rb_ = true;

    bool active_ = false;
    bool rb_dead_end_active_ = false;
    bool has_mv_neg_goals_ = false;
    bool has_cap_release_ = false;
    bool has_red_ces_ = false;
    bool has_black_ces_ = false;
    bool has_compiled_ce_rpg_ = false;
    int num_vars_ = 0;
    int total_atoms_ = 0;
    int num_ops_ = 0;
    int num_non_inv_black_ = 0;

    std::vector<int> var_atom_offset_;
    std::vector<int> var_domain_size_;

    // Painting: var_to_black_[v] = black index bi in [0, num_black), or -1 if red
    std::vector<int> var_to_black_;
    std::vector<int> black_vars_;
    std::vector<std::uint8_t> black_is_non_inv_;
    std::vector<int> black_rank_;
    std::vector<int> non_inv_black_indices_;
    std::vector<std::vector<int>> black_dag_longest_;
    std::vector<CarrierResPair> carrier_res_pairs_;
    std::vector<int> black_coupled_res_;
    std::vector<std::uint8_t> black_has_ni_cost_;
    std::vector<std::uint8_t> black_is_global_pot_;
    std::vector<std::vector<int>> black_pot_height_;
    std::vector<std::int16_t> op_xfer_donor_bi_;

    // Goals as (var, val, is_neg) tuples (is_neg == 0: val == goal_val; is_neg == 1: val != goal_val)
    std::vector<int> goal_vars_;
    std::vector<int> goal_vals_;
    std::vector<int> goal_atoms_;
    std::vector<std::uint8_t> goal_is_neg_;
    std::vector<std::uint8_t> is_goal_atom_;
    std::vector<int> black_goal_order_; // goal indices for black vars sorted descending by black_rank_
    // Populated only when has_mv_neg_goals_ is true (multi-valued negative goals ds > 2)
    std::vector<int> atom_var_;
    std::vector<std::vector<int>> var_mv_neg_goals_;
    std::vector<int> neg_goal_reached_stamp_;
    std::vector<int> neg_goal_witness_atom_;

    // Capacity-coupled black resource guidance (populated only when has_cap_release_ is true)
    std::vector<int> op_release_atom_;
    std::vector<std::uint8_t> black_has_release_ops_;
    std::vector<int> red_fact_released_stamp_;
    std::vector<std::pair<int, int>> rb_release_undo_;
    std::vector<int> blocked_cap_black_stamp_;

    // Compiled FDR operator tables (flat CSR, zero per-eval allocations)
    std::vector<std::uint8_t> op_valid_;
    std::vector<int> op_rpre_offsets_; // red preconditions as atom IDs
    std::vector<int> op_rpre_atoms_;
    std::vector<int> op_bpre_offsets_; // black preconditions as (black_idx, val)
    std::vector<int> op_bpre_bidx_;
    std::vector<int> op_bpre_val_;

    std::vector<int> op_reff_offsets_; // red effects as atom IDs (unconditional only when enable_v24_rb_)
    std::vector<int> op_reff_atoms_;
    std::vector<int> op_beff_offsets_; // black effects as (black_idx, val)
    std::vector<int> op_beff_bidx_;
    std::vector<int> op_beff_val_;

    // Conditional-effect descriptors (flat CSR, populated when enable_v24_rb_ is true)
    std::vector<int> op_rce_offsets_;
    std::vector<int> rce_rcond_offsets_;
    std::vector<int> rce_rcond_atoms_;
    std::vector<int> rce_rcond_neg_offsets_;
    std::vector<int> rce_rcond_neg_var_;
    std::vector<int> rce_rcond_neg_val_;
    std::vector<int> rce_bcond_offsets_;
    std::vector<int> rce_bcond_bidx_;
    std::vector<int> rce_bcond_val_;
    std::vector<int> rce_bcond_neg_offsets_;
    std::vector<int> rce_bcond_neg_bidx_;
    std::vector<int> rce_bcond_neg_val_;
    std::vector<int> rce_radd_offsets_;
    std::vector<int> rce_radd_atoms_;

    std::vector<int> op_bce_offsets_;
    std::vector<int> bce_bidx_;
    std::vector<int> bce_src_;
    std::vector<int> bce_dst_;
    std::vector<int> bce_rcond_offsets_;
    std::vector<int> bce_rcond_atoms_;
    std::vector<int> bce_rcond_neg_offsets_;
    std::vector<int> bce_rcond_neg_var_;
    std::vector<int> bce_rcond_neg_val_;
    std::vector<int> bce_bcond_offsets_;
    std::vector<int> bce_bcond_bidx_;
    std::vector<int> bce_bcond_val_;
    std::vector<int> bce_bcond_neg_offsets_;
    std::vector<int> bce_bcond_neg_bidx_;
    std::vector<int> bce_bcond_neg_val_;
    std::vector<std::uint8_t> black_has_ce_;

    // Full RPG tables over all FDR atoms (all valid operators + cond-effect relaxed sub-ops)
    std::vector<int> rpg_op_parent_;
    std::vector<std::uint8_t> rpg_ce_kind_; // 0 = unconditional, 1 = rce, 2 = bce
    std::vector<int> rpg_ce_idx_;           // index into rce_* or bce_*, or -1
    std::vector<int> rpg_pre_offsets_;
    std::vector<int> rpg_pre_atoms_;
    std::vector<int> rpg_add_offsets_;
    std::vector<int> rpg_add_atoms_;
    std::vector<int> rpg_zero_pre_;
    std::vector<int> atom_to_rpg_offsets_;
    std::vector<int> atom_to_rpg_data_;

    // Per-op flag: should this op be scheduled directly in RB execution (red effect or goal-black effect
    // without modifying non-invertible non-goal resource)?
    std::vector<std::uint8_t> op_is_productive_;
    // Per-op flag: modifies at least one non-invertible non-goal variable (e.g. fuel/time)
    std::vector<std::uint8_t> op_modifies_ni_resource_;

    // Labeled DTG per black variable: node_id = dtg_node_offset_[bi] + val
    std::vector<int> dtg_node_offset_;
    std::vector<int> dtg_edge_offsets_;
    std::vector<DtgEdge> dtg_edges_;
    // Compact wildcard DTG edges (src < 0) per black variable (sorted by dst, has_other_bpre, op_id)
    std::vector<std::vector<DtgEdge>> wildcard_edges_;
    std::vector<std::uint8_t> black_has_wild_self_neg_;

    // Co-effect bitset/flag: does op_id modify another black variable besides bi?
    // Checked fast via op_beff_offsets_[op+1] - op_beff_offsets_[op] > 1.

    // Stamped RPG scratch (h_add cost-guided + backward cut extraction)
    int rpg_stamp_ = 0;
    std::vector<int> atom_rpg_stamp_;
    std::vector<int> atom_rpg_layer_;
    std::vector<int> atom_rpg_cost_;
    std::vector<int> atom_rpg_sup_;
    std::vector<int> rop_rpg_stamp_;
    std::vector<int> rop_rpg_rem_;
    std::vector<int> rop_rpg_layer_;
    std::vector<int> rop_rpg_cost_;
    std::vector<int> rpg_bfs_q_;
    std::vector<int> rpg_back_q_;
    std::vector<int> atom_back_stamp_;
    std::vector<int> op_extracted_stamp_;
    std::vector<int> rp_ops_buf_;
    std::vector<int> rp_layers_buf_;
    std::vector<std::pair<int, int>> layered_ops_buf_;
    // Reusable CE-aware extraction & Phase-B repair scratch (zero per-eval allocations)
    std::vector<int> rop_extracted_stamp_;
    std::vector<int> op_rp_ce_head_;
    std::vector<int> rp_ce_rops_buf_;
    std::vector<int> rp_ce_next_;
    std::vector<int> rp_op_ces_buf_;
    std::vector<std::uint8_t> rp_op_ce_done_buf_;
    std::vector<RbBlackReq> rp_req_buf_;

    // Stamped Red-Black execution scratch + atomic rollback undo logs
    int rb_stamp_ = 0;
    std::vector<int> cur_black_;
    std::vector<int> red_atom_stamp_;
    std::vector<int> temp_relaxed_stamp_;
    std::vector<std::uint8_t> in_repair_stack_;
    std::vector<std::uint8_t> pending_rp_;
    std::vector<int> op_pref_stamp_;
    int pref_stamp_ = 0;
    std::vector<std::pair<int, int>> rb_black_undo_;
    std::vector<std::pair<int, int>> rb_red_undo_;
    std::vector<int> rb_fired_rce_;
    std::vector<std::pair<int, int>> rb_fired_bce_;

    // Sound fixed-point Red-Black dead-end detection scratch
    int forbid_stamp_ = 0;
    std::vector<int> atom_forbid_stamp_;
    int rb_dtg_vis_stamp_ = 0;
    std::vector<int> rb_dtg_vis_;
    std::vector<int> rb_dtg_q_;
    std::array<int, 128> cr_best_rem_{};
    std::array<std::uint8_t, 128> cr_settled_{};

    // Reusable per-depth BFS / resource-aware Dijkstra scratch (depth 0, 1, 2 -> zero heap churn)
    static constexpr int kMaxRepairDepth = 3;
    int dtg_bfs_stamp_ = 0;
    std::vector<int> dtg_val_stamp_[kMaxRepairDepth];
    std::vector<int> dtg_parent_val_[kMaxRepairDepth];
    std::vector<int> dtg_parent_op_[kMaxRepairDepth];
    std::vector<int> dtg_parent_bce_[kMaxRepairDepth];
    std::vector<int> dtg_q_[kMaxRepairDepth];
    std::vector<int> dtg_dist_[kMaxRepairDepth];
    std::vector<std::pair<int, int>> dtg_heap_[kMaxRepairDepth];
    std::vector<int> dtg_path_vals_[kMaxRepairDepth];
    std::vector<int> dtg_path_ops_[kMaxRepairDepth];
    std::vector<int> dtg_path_bces_[kMaxRepairDepth];

    // Read-only last-run diagnostics (updated on run() exit)
    std::size_t last_peak_edges_ = 0;
    std::size_t last_recycled_edges_ = 0;
    std::size_t last_nov1_resets_ = 0;
};

} // namespace autoplan
