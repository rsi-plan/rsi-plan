#pragma once

#include "acyclic_deadends.hpp"
#include "fast_axioms.hpp"
#include "fdr.hpp"
#include "freeze_deadends.hpp"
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
#include <memory>
#include <vector>

namespace autoplan {

class Heuristic;
class OrbitSymmetry;
class CommutativeOneShotPOR;

struct BfwsOptions {
    int max_width = 2;              // 1: 1-BFWS, 2: 2-BFWS / complete Dual-BFWS
    bool prune_above_width = true;  // true: k-BFWS (incomplete polynomial); false: complete BFWS(f5)
    bool use_landmarks = true;      // partition by h_lm when LandmarkGraph is active
    bool use_hff_partition = false; // true: informed BFWS(f5) evaluating h_FF per expanded state
    double deadline_sec = 1e18;     // absolute guard.elapsed_sec() deadline
    double extend_deadline_sec = 0.0; // > deadline_sec: allow extension while best_goals descends
    double win_deadline_sec = 0.0; // > extend_deadline_sec: extended budget when beating paused search
    int paused_goals = -1;         // >= 0: paused initial goals baseline for winning check
    int paused_lm = -1;            // >= 0: paused initial landmarks baseline for winning check
    double progress_grace_sec = 0.45; // max gap since last best_goals drop to keep extending
    double stall_sec = 0.0;         // >0: exit early if best_g and best_lm stall after warmup
    std::size_t max_expansions = 0; // 0 = unlimited
    std::size_t max_bytes = 0;      // explicit memory cap (0 = auto from ResourceGuard)
    bool use_dynamic_potentials = true; // allow stall/R-gated Tier-2 dynamic potentials
    bool use_v22_hygiene = true;   // 1-BFWS w1-before-visited/potentials, utrap cap
    bool use_v22_bfws = true;      // fix 2-bfws-lm optimistic flooding, adaptive R_G refresh, win extension
    bool use_v23_bfws = true;       // single-probe visited, exact pop lm on flood, dead-end before nov2, adaptive utrap
    bool use_v23_axioms = true;     // 0-new-succ / 1-op cycle leaf guard before RPG, fast neg-axiom fallback + base del R_G
    bool use_v23_rpg_dom = true;    // lazy-refresh R_G striding on >50k ops + native RPG dominance pruning
    bool use_v23_potentials = true; // pure-transfer op de-flooding from q_w1
    bool use_v23_hygiene = true;    // 10% win margin (best_goals * 10 <= paused_goals * 9)
    bool use_v24_chains = true;     // deterministic forced-chain contraction (|app(s)| == 1, cap 256)
    bool use_v24_axioms = true;     // delete-effects in R_G whenever negative goals/preconditions exist
    bool use_v24_portfolio = true;  // relaxed win_grace & single-goal adaptive sampled dead-end probing
    bool use_v25_bfws = true;       // v0.25 high-throughput best_g<=1 grace, multi-val w2_vars & freeze dead ends
    bool use_v26_heur = true;       // v0.26 single-goal/zero-LM BFWS partitioning & plateau R_G refresh
    bool use_v26_budget = true;     // v0.26 progress-aware grace near budget boundary
    bool use_v27_mem_nov = true;    // v0.27 adaptive lazy q_w2 edges, scaled/reset nov2, RSS guard
    bool use_v28_plateau = false;   // v0.28 16 MiB nov2 at 4GiB, 1-bfws exp floor & anti-plateau tuning (set by search.cpp from probes.v28_plateau_mem)
    bool use_v29_bfws = false;      // v0.29 split-transparent nov, 16 MiB nov2, pure-xfer ordering, plateau DE probe, h_dtg (set by search.cpp from probes.v29_search_sched)
    bool use_v30_bfws = false;      // v0.30 inner-loop RSS guard, structural split-tx collapse, fanout-fair tie-break, unified 16 MiB nov2 (set by search.cpp from probes.v30_bfws_sched)
    std::size_t lazy_mem_threshold_bytes = 0; // 0 = adaptive 70% of max_bytes; 1 = immediate
    std::uint64_t op_seed = 0;      // non-zero: round-seeded operator iteration / tie-break diversification
    int max_r_recomputes = 0;       // 0 = default (64/128); >0 = custom plateau R_G recompute cap
    const OrbitSymmetry* orbit_sym = nullptr;
    bool trace = false;
    const char* phase_name = "bfws";
};

// Reusable Best-First Width Search (BFWS / k-BFWS / Dual-BFWS) engine.
// Shares already-computed FDREncoder, SuccessorGenerator, TaskSymmetry, and LandmarkGraph.
class BfwsEngine {
public:
    BfwsEngine(const Task& task,
               const FDREncoder& fdr,
               SuccessorGenerator& sg,
               TaskSymmetry* symmetry,
               const LandmarkGraph& lm_graph,
               ResourceGuard& guard,
               DeadEndNogoodDB* nogoods = nullptr,
               bool enable_dred_axioms = true,
               bool enable_axiom_rpg = true,
               const PotentialDeadEndDetector* potentials = nullptr,
               const AcyclicOneShotDeadEndDetector* acyclic_deadends = nullptr,
               bool enable_v23_rpg_dom = true,
               bool enable_v23_axioms = true,
               bool enable_v24_rpg = true,
               Heuristic* shared_heuristic = nullptr,
               const FreezeDeadEndDetector* freeze_deadends = nullptr,
               bool enable_v25_bfws = true,
               const CommutativeOneShotPOR* por = nullptr);
    ~BfwsEngine();

    bool uses_fallback_heuristic() const noexcept {
        return !native_rpg_ && (fallback_heuristic_ != nullptr || shared_heuristic_ != nullptr);
    }

    std::size_t last_arena_states() const noexcept { return last_arena_states_; }
    std::size_t last_nov2_words() const noexcept { return last_nov2_words_; }
    std::size_t last_nov2_resets() const noexcept { return last_nov2_resets_; }
    std::size_t last_peak_lazy_edges() const noexcept { return last_peak_lazy_edges_; }
    std::size_t last_lazy_edges_recycled() const noexcept { return last_lazy_edges_recycled_; }
    std::size_t last_expanded() const noexcept { return last_expanded_; }
    std::size_t last_dead_ends() const noexcept { return last_dead_ends_; }
    std::size_t last_tx_zero_succ_pruned() const noexcept { return last_tx_zero_succ_pruned_; }
    std::size_t last_tx_chains_collapsed() const noexcept { return last_tx_chains_collapsed_; }
    bool has_structural_tx_lock() const noexcept { return struct_has_split_locks_; }
    int structural_tx_lock_var() const noexcept { return struct_idle_var_; }
    int structural_tx_idle_val() const noexcept { return struct_idle_val_; }
    int num_structural_pure_phases() const noexcept { return struct_pure_phase_count_; }
    int num_op_schemas() const noexcept { return num_op_schemas_; }
    std::int32_t op_schema_id(int op_id) const noexcept {
        return (op_id >= 0 && static_cast<std::size_t>(op_id) < op_schema_id_.size())
                   ? op_schema_id_[static_cast<std::size_t>(op_id)]
                   : -1;
    }
    int last_best_goals() const noexcept { return last_best_goals_; }
    int last_best_lm() const noexcept { return last_best_lm_; }
    const std::vector<int>& last_best_prefix() const noexcept { return last_best_prefix_; }
    const std::vector<std::uint64_t>& last_best_packed() const noexcept { return last_best_packed_; }

    // Returns true if Solved (or Unsolvable when !opts.prune_above_width).
    // Returns false if incomplete search exhausted, timed out, or hit memory cap.
    bool run(const WorkingState& ws0,
             const BfwsOptions& opts,
             SearchResult& out_res,
             int* out_best_goals = nullptr,
             int* out_best_lm = nullptr,
             bool* out_exhausted = nullptr);

private:
    bool extract_relaxed_plan(const WorkingState& ws,
                              std::vector<int>& out_r_facts,
                              std::vector<int>& out_pref_ops,
                              int* out_h_ff = nullptr,
                              bool include_base_dels = false);
    void ensure_dtg_distances();

    const Task& task_;
    const FDREncoder& fdr_;
    SuccessorGenerator& sg_;
    TaskSymmetry* symmetry_;
    const LandmarkGraph& lm_graph_;
    ResourceGuard& guard_;
    DeadEndNogoodDB* nogoods_ = nullptr;
    const PotentialDeadEndDetector* potentials_ = nullptr;
    const AcyclicOneShotDeadEndDetector* acyclic_deadends_ = nullptr;
    const FreezeDeadEndDetector* freeze_deadends_ = nullptr;
    const CommutativeOneShotPOR* por_ = nullptr;
    bool enable_v23_rpg_dom_ = true;
    bool enable_v23_axioms_ = true;
    bool enable_v24_rpg_ = true;
    bool enable_v25_bfws_ = true;
    bool has_neg_derived_axioms_ = false;
    bool has_neg_pre_ = false;

    // Dense FDR atom numbering: atom_id(v, val) = var_atom_offset_[v] + val
    int num_vars_ = 0;
    int total_atoms_ = 0;
    std::vector<int> var_atom_offset_;
    std::vector<int> w2_vars_; // All FDR vars if <= 256; else goal + strided sample up to 256

    // Grounder synthetic split-action transaction lock metadata (v0.29 split-transparent novelty)
    bool has_split_locks_ = false;
    bool split_idle_is_goal_ = false;
    int split_idle_fact_ = -1;
    int split_idle_var_ = -1;
    int split_idle_val_ = -1;
    std::vector<std::uint8_t> fact_is_split_tx_;
    std::vector<std::uint8_t> atom_is_split_tx_;
    std::vector<std::uint8_t> var_is_split_tx_;
    std::vector<int> split_lock_vars_;

    // Generalized structural transaction-lock metadata (v0.30, 100% domain-independent)
    bool struct_has_split_locks_ = false;
    bool struct_idle_is_goal_ = false;
    int struct_idle_fact_ = -1;
    int struct_idle_var_ = -1;
    int struct_idle_val_ = -1;
    int struct_pure_phase_count_ = 0;
    std::vector<std::uint8_t> struct_fact_is_tx_;
    std::vector<std::uint8_t> struct_atom_is_tx_;
    std::vector<std::uint8_t> struct_var_is_tx_;
    std::vector<std::uint8_t> struct_phase_is_pure_;
    std::vector<std::int16_t> struct_op_dest_phase_;

    // Anonymous per-schema operator grouping (v0.30 fanout-fair tie-breaking)
    std::vector<std::int32_t> op_schema_id_;
    int num_op_schemas_ = 0;

    // Fast O(|V|) additive SAS+ DTG shortest-path goal distance tie-breaker (v0.29)
    bool dtg_dist_built_ = false;
    bool has_dtg_tiebreak_ = false;
    std::vector<int> dtg_var_offset_;
    std::vector<std::int16_t> dtg_dist_data_;

    // Lightweight delete-relaxed RPG for fast R_G extraction (STRIPS + neg-pre + CE + pos-axioms)
    bool native_rpg_ = false;
    bool has_positive_axioms_ = false;
    int n_pos_props_ = 0;
    int num_neg_props_ = 0;
    int num_props_ = 0;
    std::vector<int> fact_to_neg_slot_;
    std::vector<int> tracked_neg_facts_;
    std::vector<int> goal_props_;
    std::vector<std::uint8_t> is_goal_prop_;

    std::vector<int> rop_parent_op_;
    std::vector<int> rop_pre_offsets_;
    std::vector<int> rop_pre_data_;
    std::vector<int> rop_adds_offsets_;
    std::vector<int> rop_adds_data_;
    std::vector<int> zero_pre_rops_;
    std::vector<int> prop_to_rops_offsets_;
    std::vector<int> prop_to_rops_data_;

    // Stamped RPG scratch (zero full-array clears per call)
    int rpg_eval_id_ = 0;
    std::vector<int> prop_stamp_;
    std::vector<int> prop_layer_;
    std::vector<int> prop_supporter_;
    std::vector<int> rop_stamp_;
    std::vector<int> rop_rem_;
    std::vector<int> rop_layer_;
    std::vector<int> bfs_q_;
    std::vector<int> next_bfs_q_;
    std::vector<int> back_q_;
    std::vector<int> fact_marked_stamp_;
    std::vector<int> op_pref_marked_stamp_;

    // Persistent fallback Heuristic for axioms / extra_conds / huge tasks (avoids per-call rebuilds).
    // When shared_heuristic_ is provided by the caller (non-owning), fallback_heuristic_ is never built.
    Heuristic* shared_heuristic_ = nullptr;
    std::unique_ptr<Heuristic> fallback_heuristic_;
    std::vector<int> fallback_rp_ops_;
    FastAxiomEvaluator fast_axioms_;

    // Read-only last-run diagnostics (updated on run() exit)
    std::size_t last_arena_states_ = 0;
    std::size_t last_nov2_words_ = 0;
    std::size_t last_nov2_resets_ = 0;
    std::size_t last_peak_lazy_edges_ = 0;
    std::size_t last_lazy_edges_recycled_ = 0;
    std::size_t last_expanded_ = 0;
    std::size_t last_dead_ends_ = 0;
    std::size_t last_tx_zero_succ_pruned_ = 0;
    std::size_t last_tx_chains_collapsed_ = 0;
    int last_best_goals_ = -1;
    int last_best_lm_ = -1;
    std::vector<int> last_best_prefix_;
    std::vector<std::uint64_t> last_best_packed_;
};

} // namespace autoplan
