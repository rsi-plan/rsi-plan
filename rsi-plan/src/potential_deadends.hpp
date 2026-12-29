#pragma once

#include "fdr.hpp"
#include "resource_guard.hpp"
#include "task.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace autoplan {

// Sound Generalized Conservation-Potential Dead-End Detector:
// Automatically discovers non-increasing linear potentials Phi_k(s) = sum_{v in S_k} h_v(s[v])
// over FDR variables (acyclic weighted DAGs, coupled transfer chains, staged storage+active pools,
// and replenishable local pools with explicit replenisher set O^+_k).
//
// Soundness Theorems (zero false dead ends):
//  1. Global budget & per-goal deadlines (O^+_k = empty):
//     With non-negative lower-bound operator resource cost c_k(o) = min_s (-Delta Phi_k(o, s)) >= 0,
//     any admissible heuristic h^adm_{c_k}(s) (bounded h^max or h^LM-cut) satisfies:
//       - h^adm_{c_k}(s -> G) > Phi_k(s) - Phi_min(G) => s is provably unsolvable.
//       - h^max_{c_k}(s -> g) > Phi_k(s) - Phi_min_post(g) for any unsatisfied goal g => unsolvable.
//  2. Replenishment-Escape Bound (O^+_k != empty):
//     In the restricted operator set O \ O^+_k, every valid plan must either reach G or first enable
//     some replenisher o^+ in O^+_k before Phi_k can ever increase. Therefore:
//       - h^max_{c_k}(s -> G v bigvee_{o^+ in O^+_k} pre(o^+) | O \ O^+_k) > Phi_k(s) => unsolvable.
//  3. Transfer-Disabled Mode (coupled transfer chains):
//     If every transfer operator in O_trans requires max_{v in S_k} h_v >= H_min_xfer and no
//     operator outside O_trans increases any h_v, then whenever max_{v in S_k} h_v(s[v]) < H_min_xfer,
//     O_trans can never fire again and can be soundly excluded from reachability/h^max/h^LM-cut.
class PotentialDeadEndDetector {
public:
    PotentialDeadEndDetector(const Task& task,
                             const FDREncoder& fdr,
                             ResourceGuard& guard,
                             bool enable_v22 = true,
                             bool enable_v23 = true,
                             bool enable_v24 = true,
                             bool enable_v25 = true,
                             bool enable_v26 = true,
                             bool enable_v26_budget = true,
                             bool enable_v27 = true,
                             bool enable_v28 = true,
                             bool enable_v29 = true,
                             bool enable_v30 = true);

    bool is_active() const noexcept { return active_; }
    bool has_static_bounds() const noexcept { return active_; }
    bool has_fleet_or_staged_cut() const noexcept;
    bool has_resettable_lock_cover() const noexcept;
    const std::vector<std::vector<int>>& cover_disjunctive_landmarks() const noexcept {
        return cover_disj_landmarks_;
    }
    bool is_cheap_for_gen() const noexcept { return false; }
    std::size_t num_potentials() const noexcept { return potentials_.size(); }
    std::size_t pruned_count() const noexcept { return pruned_count_; }
    void note_pruned() const noexcept { ++pruned_count_; }
    std::string debug_summary() const;

    // True iff FDR variable v participates in an active global (O^+ = empty) potential.
    bool is_global_potential_var(int v) const noexcept;

    // Concrete static resource lower bound across active global potentials (fleet + staged cut).
    // Returns -1 if provably dead-end, 0 if no positive static lower bound applies, or >= 1.
    int eval_concrete_resource_lb(const std::uint64_t* packed,
                                  int* out_min_slack = nullptr,
                                  double* out_frac_lb = nullptr) const noexcept;

    // Pure transfer operator queries: true iff op_id transfers potential within a global
    // potential S (sum_delta == 0, 1 donor -> 1 recipient) and modifies zero vars outside S.
    bool is_pure_transfer_op(int op_id) const noexcept;
    int pure_transfer_dst_var(int op_id) const noexcept;
    int pure_transfer_dst_height(int op_id, const std::uint64_t* packed) const noexcept;

    // Tier-0: Ultra-fast O(sum |S_k| + deadlines) static floor check (safe at every child generation).
    bool matches_fast(const std::uint64_t* packed) const noexcept;
    bool matches_fast_changed(const std::uint64_t* packed,
                              const std::vector<int>& changed_vars) const noexcept;

    // Tier-0 + Tier-1: Ultra-fast (~10-200 ns) static bounds (floors + deadlines + weighted DTG
    // shortest paths + carrier required-visit LB + EDF + Family-3 static replenishment escape).
    bool matches_static(const std::uint64_t* packed) const noexcept;
    bool matches_static_changed(const std::uint64_t* packed,
                                const std::vector<int>& changed_vars) const noexcept;

    // Decoupled static dead-end API (zero heap allocations, ~150 ns, 100% sound).
    bool has_decoupled_static(const std::vector<std::uint8_t>& is_center_var) const noexcept;
    bool is_decoupled_dead_end(const int* center_var_vals,
                               const std::uint64_t* const* leaf_var_bits,
                               const int* leaf_var_words,
                               const std::vector<std::uint8_t>& is_center_var) const noexcept;

    // Zero-allocation admissible static resource lower bound for a decoupled state.
    // Returns -1 if provably dead-end, 0 if no positive static lower bound applies,
    // or >= 1 (max over active global potentials of static resource lower bound).
    // If out_min_slack != nullptr, writes minimum (phi_s - min_goal_phi - lb) across active
    // global potentials (or INT_MAX if none).
    int eval_decoupled_resource_lb(const int* center_var_vals,
                                   const std::uint64_t* const* leaf_var_bits,
                                   const int* leaf_var_words,
                                   const std::vector<std::uint8_t>& is_center_var,
                                   int* out_min_slack = nullptr) const noexcept;

    // Full sound dead-end check (Tier-0/1 static + Tier-2 dynamic bounded h^max + deadlines +
    // replenishment-escape + cost-bounded h^LM-cut). Returns true ONLY when provably unsolvable.
    bool is_dead_end(const std::uint64_t* packed) const;

    // Pop-only engine-budgeted Tier-2 dynamic check (Tier-0/1 static ALWAYS runs first; dynamic
    // RPG/LM-cut throttles when full_time_sec_ > max_time_frac * max(0.05, phase_elapsed_sec)
    // and prune rate < 10%).
    bool is_dead_end_dynamic(const std::uint64_t* packed,
                             double phase_elapsed_sec,
                             double max_time_frac = 0.06,
                             bool allow_lmcut = true) const;

    // Admissible resource-cost lower bound across global (O^+ = empty) potentials (0 if none).
    int max_resource_lmcut(const std::uint64_t* packed) const;

private:
    static constexpr int kMaxCarrierDomain = 512;
    static constexpr int kCarrierWords = 8; // 8 * 64 = 512 bits
    static constexpr int kMaxVisitVerts = 65;
    static constexpr int kMaxFleetLocs = 512;
    static constexpr int kMaxFleetCars = 128;
    static constexpr int kMaxMsfVerts = 128;
    static constexpr int kMaxStagedCars = 256;
    static constexpr std::size_t kMaxPotWords = 16; // 16 * 64 = 1024 bits

    struct GoalDeadline {
        int goal_prop = -1; // proposition ID in [0, num_props_)
        int goal_var = -1;
        int goal_val = -1;
        std::uint8_t goal_neg = 0; // 0: var == val, 1: var != val
        int min_post_phi = 0;      // minimum Phi_k immediately after achieving goal_prop
    };

    struct DtgGoalBound {
        int var = -1;
        int goal_val = -1;
        int group_id = 0;       // independent-set partition index
        int deadline_idx = -1;  // -1 or index into pot.deadlines
        std::vector<int> dist;  // size ds(var): shortest c_k cost to goal_val (kInfDist if unreachable)
    };

    struct AdditiveDtgGroup {
        int k_denom = 1;            // max count of group vars modified by any single live op with c_k > 0
        std::vector<int> vars;      // goal FDR variables in this additive group
        std::vector<int> dist_off;  // CSR offsets into dist_val (size vars.size() + 1)
        std::vector<int> dist_val;  // flattened shortest c_k distances per variable
    };

    struct CarrierGoalCutset {
        int r = -1; // required carrier value
        std::array<std::uint64_t, kCarrierWords> can_reach_without{};
    };

    struct CarrierGoalInfo {
        int trigger_var = -1;      // goal variable checked for satisfaction (defaults to var)
        int trigger_goal_val = -1; // goal value of trigger_var
        int var = -1;              // variable whose DTG cutsets are evaluated (== trigger_var or 1-hop req pre)
        int goal_val = -1;         // target value of var
        int goal_entry_req = -1;   // >= 0 iff EVERY transition entering goal_val requires carrier == goal_entry_req
        int deadline_idx = -1;     // -1 or index into pot.deadlines
        std::vector<CarrierGoalCutset> cutsets; // for decoupled bitset lookup
        std::vector<int> req_visits_off;        // CSR offsets (size ds+1) for O(1) concrete lookup
        std::vector<int> req_visits_data;       // flattened required carrier values per val of var
    };

    struct CarrierInfo {
        int var = -1;
        int ds = 0;
        int goal_val = -1; // >= 0 if carrier var itself has a unique positive goal
        bool has_vrep = false;
        bool all_pairs_reachable = false;
        int max_dir_dist = 1000000000; // max finite dist_flat[u * ds + v]
        std::vector<int> dist_flat;            // ds * ds: dist_c[u * ds + w]
        std::vector<int> sym_dist_flat;        // ds * ds: min(dist_c[u][w], dist_c[w][u])
        std::vector<int> esc_dist;             // size ds (Family-3): min_{u in V_rep} dist_c[val][u]
        std::vector<CarrierGoalInfo> goals;
        std::vector<int> deadline_to_goal_idx; // size pot.deadlines.size(), -1 or index into goals
    };

    struct FleetCarrier {
        int var = -1;
        int cap_var = -1;
        int capacity = 0;
        std::vector<int> val_to_loc; // size ds(var): canonical location id in [0, num_locs) or -1
    };

    struct FleetCargo {
        int var = -1;
        int goal_val = -1;
        int goal_loc = -1;
        int max_cap = 0; // max capacity over carriers that can hold this cargo (<= flt.max_cap)
        // >= 0: canonical at-location id; <= -2: in carrier idx (-v - 2); -1: unknown
        std::vector<int> val_loc_or_car;
    };

    struct FleetFlowDual {
        bool has_fuel_dual = false;
        bool requires_no_xfer = false;
        double tau = 0.0;
        std::vector<double> pi_flat;    // L * L: pi[d * L + u] >= 0
        std::vector<double> alpha_flat; // K * L: alpha[k * L + u] >= 0
        std::vector<double> mu;         // L: mu[u] >= 0
        std::vector<double> beta;       // L: beta[u] >= 0
    };

    struct FleetInfo {
        int num_locs = 0;
        int max_cap = 0;       // K_max = max_c C_c >= 1
        std::int64_t cap_lcm = 1; // exact integer LCM of distinct cargo max_cap values
        std::vector<FleetCarrier> carriers;
        std::vector<FleetCargo> cargos;
        std::vector<int> fleet_dist;      // num_locs * num_locs APSP
        std::vector<int> loc_pot_idx;     // size num_locs: index in pot.vars or -1 (departures)
        std::vector<int> loc_min_out_pot; // size num_locs: min consumption of pot.vars[loc_pot_idx[l]] per dep
        std::vector<int> loc_min_out_phi; // size num_locs: min total pot consumption per dep
        std::vector<int> loc_in_pot_idx;  // size num_locs: index in pot.vars or -1 (arrivals)
        std::vector<int> loc_min_in_pot;  // size num_locs: min consumption of pot.vars[loc_in_pot_idx[l]] per arr
        std::vector<int> loc_min_in_phi;  // size num_locs: min total pot consumption per arr
        // v0.25 compact CSR directed fleet graph (populated when num_locs <= 128)
        std::vector<int> adj_off;   // size num_locs + 1
        std::vector<int> adj_dst;   // directed edge targets
        std::vector<int> adj_cost;  // directed edge min potential costs
        bool all_edges_unit_cost = false;
        bool any_loc_has_inc_op = false;
        bool uniform_rem_xfer = false;
        int uniform_xfer_rem = 0;
        // v0.27 precomputed sound upper-bound metadata for O(1) dead-end-only MSF fast-skip
        bool all_pairs_reachable = false;
        int max_finite_sym_dist = 1000000000;
        std::int64_t sym_full_mst_2x = 1000000000LL;
        // v0.28 split-lock guard & state-independent dual-bank coupled fleet-fuel flow LP
        int split_lock_pot_idx = -1;
        std::vector<int> cap_classes;       // sorted distinct positive capacities
        std::vector<int> car_cap_class;     // per-carrier index into cap_classes, or -1
        std::vector<int> non_loc_pot_sidxs; // pot.vars indices not mapped by loc_pot_idx
        bool flow_lp_eligible = false;
        bool flow_fuel_eligible = false;
        mutable std::vector<FleetFlowDual> dual_bank;
        mutable int dyn_dual_solves = 0;
    };

    struct PhaseGatedTerm {
        int m_var = -1;
        int c_var = -1;
        std::uint64_t r_mask = 0ULL; // backward-closed set R of m_var values (ds(m_var) <= 64)
        std::vector<int> c_height;   // size ds(c_var), non-negative
    };

    struct DisjunctivePreTerm {
        int var = -1;                // v_k
        int req_val = -1;            // u_k
        int dist_from_u_to_goal = 0; // shortest op_cost path u_k -> goal_val(v_k), or 0
        std::vector<int> dist_to_u;  // size ds(v_k): shortest op_cost path val -> u_k
    };

    struct DisjunctiveRtGoal {
        int var = -1;
        int goal_val = -1;
        std::vector<DisjunctivePreTerm> pres; // P_g: disjunction of preconditions hitting all achievers
    };

    struct DisjunctiveActGoal {
        int var = -1;
        int goal_val = -1;
        int weight = 0; // w_g > 0, disjoint from all V_g modifications and pairwise non-co-achievable
    };

    struct StagedCutComp {
        int depth = 0;   // >= 1
        int parent = -1; // -1 for depth == 1 (children of L_0)
    };

    struct StagedCutCarrier {
        int var = -1;
        int cap_var = -1;
        int capacity = 0;
        int sym_clique_id = -1;                   // v0.25 symmetric conflict clique id, or -1
        std::vector<int> val_to_comp;             // size ds(var): deepest comp_id in [0, num_comps) or -1
        std::vector<std::uint8_t> is_dead_val;    // size ds(var): 1 iff verified dead carrier value
        std::vector<std::uint8_t> is_in_l0;       // size ds(var): 1 iff value maps to L_0
        std::vector<std::uint8_t> can_reach_load; // size ds(var): 1 iff value can reach Outside_load
        std::vector<std::uint8_t> is_load_val;    // v0.25: 1 iff value is in Outside_load
        std::vector<int> cap_h;                   // size ds(cap_var): remaining load capacity height >= 0
    };

    struct StagedCutToken {
        int pot_var = -1;
        int pot_sidx = -1;
        int full_val = 1;
        int g_var = -1;
        // >= 0: deepest comp_id in [0, num_comps); <= -2: held by carrier (-v - 2); -1: L_0/Outside
        std::vector<int> val_comp_or_car;
        // Virtual 1-sum mutex group fallback (when g_var < 0, e.g., binary vars not merged by h^2):
        // pairwise-mutex binary location/held vars with comp_or_car != -1.
        struct VmgSlot {
            int var = -1;
            std::uint8_t on_val = 1;
            int comp_or_car = -1;
        };
        std::vector<VmgSlot> vmg_slots;
    };

    struct StagedCutActGoal {
        int var = -1;
        int goal_val = -1;
        int weight = 0;
        int comp_id = -1; // -1 for root (L_0/Outside), >= 0 for superlevel component
    };

    struct StagedCutRtGoal {
        int var = -1;
        int goal_val = -1;
        int comp_id = -1; // >= 0
    };

    struct StagedCutInfo {
        bool active = false;
        bool has_tree = false;
        bool has_dead_carriers = false;
        bool all_goals_outside_l = false;
        bool one_trip_entry_cut = false;
        int num_sym_cliques = 0; // v0.25 number of vertex-disjoint symmetric preclusion cliques
        int max_cap = 0; // C = max_k C_k
        int base_enter_cost = 0;
        int base_exit_cost = 0;
        int min_goal_phi_tok = 0; // sum_{tok in tokens} pot.var_goal_min_h[tok.pot_sidx]
        // v0.29 split-transaction lock guard for one-trip entry cut (+1 in-flight credit when != idle)
        int split_tx_var = -1;
        int split_tx_idle_val = -1;
        // v0.30 split-transaction carrier-move lifting transient-state guard
        bool has_lifted_move_locks = false;
        int split_tx_goal_reserve = 0; // >= 0 when split_tx_var is in pot.vars and must end at idle
        std::vector<std::uint8_t> is_lifted_move_lock; // size ds(split_tx_var): 1 iff lifted move lock
        std::vector<StagedCutComp> comps; // ordered by increasing depth (bottom-up = reverse)
        std::vector<StagedCutCarrier> carriers;
        std::vector<StagedCutToken> tokens;
        std::vector<StagedCutActGoal> act_goals;
        std::vector<StagedCutRtGoal> rt_goals;
    };

    // v0.29 Sound 1-Level Disjunctive Precondition-Landmark Resource Cost:
    // Adds min_{f in req_facts} min_ach_cost_k(f) to a k_denom==1 additive DTG group when
    // triggered (by unsat goal or depleted intermediate pool) and disjoint from G_add achievers.
    struct DisjPreLandmark {
        std::uint8_t mode = 0; // 0 = direct goal trigger, 1 = depleted pool producer trigger
        int add_group_idx = -1; // index into pot.add_dtg_groups (k_denom == 1), or -1
        int cost_lb = 0;
        int trigger_var = -1;
        int trigger_goal_val = -1;
        std::vector<int> pool_vars;
        std::vector<std::vector<int>> pool_h;
        std::vector<std::pair<int, int>> pool_cons_goals;
        std::vector<std::pair<int, int>> req_facts;
    };

    // v0.29 Sound Resettable-Lock Conjunctive Set-Cover Barrier & Cover Landmarks:
    struct ResettableLockResetOp {
        int op_id = -1;
        int num_bits = 0; // 1 <= num_bits <= 64
        std::array<int, 64> p_var{};
        std::array<int, 64> p_val{};
        std::vector<std::pair<int, int>> mono_block_guards; // (var, val) permanently blocking o_r
        bool homogeneous = true;
        bool resets_clear_all_p = false;
        int min_cover_full = 0;
        int max_mask_pop = 0;
        std::vector<std::uint64_t> dom_masks;
        std::array<std::vector<int>, 64> bit_to_masks;
        std::vector<std::vector<std::uint64_t>> per_lock_masks;
        // Admissible cover-matching DTG guidance (used ONLY for Q_RES out_frac_lb, never dead-ends)
        std::vector<std::uint64_t> cov_cls_masks;
        std::vector<std::vector<int>> min_covers;
        std::vector<std::vector<std::uint16_t>> cls_lock_dist; // [c * num_locks + li][car_val]
        // v0.30 pairwise-incompatible bit conflict table, zero-enum unweighted guidance,
        // and potential-coupled reverse-Dijkstra bit-to-lock distances
        std::array<std::uint64_t, 64> compat_mask{};
        std::vector<std::vector<std::uint16_t>> bit_lock_unw_dist; // [b * num_locks + li][car_val]
        bool has_pot_cover = false;
        std::vector<int> full_indep_bits;
        std::vector<std::vector<int>> bit_lock_pot_dist; // [b * num_locks + li][car_val]
    };

    struct ResettableLockPool {
        int num_locks = 0; // 1 <= R <= 16
        std::vector<int> lock_vars;
        std::vector<int> lock_free_vals;
        std::vector<int> lock_car_var;
        bool has_car_dist = false;
        struct ReqGoal {
            int var = -1;
            int val = -1;
            std::uint8_t neg = 0;
            int unique_reset_idx = -1;
        };
        std::vector<ReqGoal> req_goals;
        std::vector<int> lock_goal_free_idx;
        std::vector<ResettableLockResetOp> resets;
        bool all_resets_clear_p = false;
        int global_min_unblocked_hom_cover = 1000000;
        // v0.30 potential-coupled lock-cover dead-end pruning metadata
        bool has_pot_cover = false;
        int pot_idx = -1;
        int pot_split_tx_var = -1;
        int pot_split_tx_idle = -1;
        // v0.30 sound inter-reset matching lower bound d_inter(r1 -> r2)
        bool has_inter_reset_dist = false;
        std::vector<int> pot_mand_resets;   // mandatory goal reset indices into resets
        std::vector<int> reset_to_mand_idx; // size resets.size(): -1 or index into pot_mand_resets
        std::vector<int> inter_reset_dist;  // M * M: d_inter(mi -> mj)
    };

    struct Potential {
        bool has_replenishers = false;
        bool has_transfer_gate = false;
        bool use_lmcut = false;
        int min_goal_phi = 0;
        int num_dtg_groups = 0;

        std::vector<int> vars;                     // S_k
        std::vector<std::vector<int>> height;      // height[i][val] >= 0 for vars[i]
        std::vector<int> var_min_xfer_h;           // per-var min height to donate (kInf if var never donates)
        std::vector<int> var_xfer_rem_h;           // per-var min post-height after donating (kInf if never donates)
        std::vector<int> var_goal_min_h;           // per-var min height compatible with goal (>= 0)
        std::vector<std::uint8_t> var_has_inc_op;  // 1 if any non-dead op can increase vars[i]
        std::vector<int> op_cost;                  // c_k(op) >= 0 for op not in O^+_k; -1 if op in O^+_k
        std::vector<std::uint8_t> op_is_transfer;  // 1 if op is in O_trans (for transfer gate)
        std::vector<int> rep_ops;                  // operator IDs in O^+_k
        // Disjunction of guard facts: if NONE of rep_guard_facts holds in s, NO op in O^+_k is applicable.
        bool has_rep_guard_facts = false;
        std::vector<int> rep_guard_vars;
        std::vector<int> rep_guard_vals;

        std::vector<GoalDeadline> deadlines; // sorted descending by min_post_phi
        std::vector<int> prop_deadline_idx;  // size num_props_, -1 or index into deadlines

        // Tier-1 static bounds
        std::vector<DtgGoalBound> dtg_bounds;
        std::vector<AdditiveDtgGroup> add_dtg_groups;
        std::vector<CarrierInfo> carriers;
        FleetInfo fleet;
        std::vector<PhaseGatedTerm> gated_terms;
        std::vector<DisjunctiveActGoal> disj_act_goals;
        std::vector<DisjunctiveRtGoal> disj_rt_goals;
        StagedCutInfo staged_cut;
        std::vector<DisjPreLandmark> disj_pre_landmarks;
    };

    static bool can_cover_homogeneous(const ResettableLockResetOp& rop,
                                      std::uint64_t rem_mask,
                                      int k_left,
                                      int& nodes_left) noexcept;
    static bool can_cover_heterogeneous(const ResettableLockResetOp& rop,
                                        std::uint64_t rem_mask,
                                        const int* free_locks,
                                        int num_free,
                                        std::uint32_t used_lock_bits,
                                        int& nodes_left) noexcept;
    static int min_cover_homogeneous(const ResettableLockResetOp& rop,
                                     std::uint64_t rem_mask,
                                     int max_k) noexcept;
    static int greedy_indep_bits(const ResettableLockResetOp& rop,
                                 std::uint64_t mask,
                                 int out_bits[64]) noexcept;
    bool check_lock_pool_dead(const ResettableLockPool& pool,
                              const std::uint64_t* packed,
                              int* out_lb = nullptr,
                              int* out_slack = nullptr,
                              double* out_frac_lb = nullptr,
                              bool run_cover_dfs = true) const noexcept;

    int eval_phi(const Potential& pot,
                 const std::uint64_t* packed,
                 bool* out_transfers_disabled = nullptr,
                 int* out_var_h = nullptr) const noexcept;
    bool check_pot_fast(const Potential& pot, const std::uint64_t* packed) const noexcept;
    int eval_pot_static_concrete(const Potential& pot,
                                 const std::uint64_t* packed,
                                 int* out_slack = nullptr,
                                 double* out_frac_lb = nullptr,
                                 bool dead_end_only = false) const noexcept;
    bool check_pot_static(const Potential& pot, const std::uint64_t* packed) const noexcept;
    int eval_decoupled_resource_lb_impl(const int* center_var_vals,
                                        const std::uint64_t* const* leaf_var_bits,
                                        const int* leaf_var_words,
                                        const std::vector<std::uint8_t>& is_center_var,
                                        int* out_min_slack,
                                        bool dead_end_only) const noexcept;
    static int check_fleet_msf_skip_or_dead_end(const FleetInfo& flt,
                                                const int* v0_locs,
                                                int num_v0,
                                                const int* req_locs,
                                                int num_req,
                                                int budget) noexcept;
    static int compute_fleet_msf_lb(const FleetInfo& flt,
                                    const int* v0_locs,
                                    int num_v0,
                                    const int* req_locs,
                                    int num_req) noexcept;
    double eval_fleet_dual(const FleetInfo& flt,
                           const FleetFlowDual& dual,
                           const Potential& pot,
                           const int* car_loc,
                           const int* var_h,
                           const std::uint64_t* packed,
                           bool transfers_disabled) const noexcept;
    bool solve_and_add_fleet_dual(const FleetInfo& flt,
                                  const Potential& pot,
                                  const int* car_loc,
                                  const int* var_h,
                                  const std::uint64_t* packed,
                                  bool allow_fuel_dual,
                                  bool no_xfer_mode,
                                  int max_iters,
                                  double* out_val = nullptr) const;
    bool check_fleet_zero_barrier_dead_end(const FleetInfo& flt,
                                           const Potential& pot,
                                           const int* car_loc,
                                           const int* var_h,
                                           const std::uint64_t* packed,
                                           bool transfers_disabled) const noexcept;
    static bool can_skip_visit_lb(const CarrierInfo& c,
                                  int v0,
                                  const std::uint64_t r_bits[kCarrierWords],
                                  bool return_to_v0,
                                  bool end_at_v0,
                                  int min_extra_lb,
                                  int limit) noexcept;
    static int compute_visit_lb(const CarrierInfo& c,
                                int v0,
                                const std::uint64_t r_bits[kCarrierWords],
                                bool return_to_v0 = false,
                                bool end_at_v0 = false,
                                int min_extra_lb = 0) noexcept;
    bool any_rep_applicable(const Potential& pot, const std::uint64_t* packed) const noexcept;
    bool check_escape_hmax(const Potential& pot, const std::uint64_t* packed, int budget) const;
    bool check_global_hmax_and_lmcut(const Potential& pot,
                                     const std::uint64_t* packed,
                                     int phi_s,
                                     bool exclude_transfers,
                                     int* out_lmcut = nullptr,
                                     bool allow_lmcut = true) const;
    int run_lmcut_bounded(const Potential& pot,
                          const std::uint64_t* packed,
                          int budget,
                          bool exclude_transfers,
                          bool reuse_init_hmax = false,
                          int init_stamp = 0,
                          int init_last_goal_prop = -1,
                          int init_last_goal_dist = 0) const;
    bool run_dynamic_tier2(const std::uint64_t* packed, bool allow_lmcut) const;

    const Task& task_;
    const FDREncoder& fdr_;
    ResourceGuard& guard_;

    bool enable_v22_ = true;
    bool enable_v23_ = true;
    bool enable_v24_ = true;
    bool enable_v25_ = true;
    bool enable_v26_ = true;
    bool enable_v26_budget_ = true;
    bool enable_v27_ = true;
    bool enable_v28_ = true;
    bool active_ = false;
    bool tier2_built_ = false;
    bool cheap_for_gen_ = false;
    int num_vars_ = 0;
    int n_base_ = 0;
    int num_neg_props_ = 0;
    int num_props_ = 0;
    int num_ops_ = 0;
    int num_rops_ = 0;

    std::vector<int> fact_to_neg_slot_;
    std::vector<int> tracked_neg_facts_;
    std::vector<int> goal_props_;
    std::vector<std::uint8_t> is_goal_prop_;
    std::vector<std::uint8_t> prop_is_relevant_;
    std::vector<std::uint8_t> prop_is_relevant_esc_;

    // Shared flat CSR relaxed operators (unconditional + conditional effects)
    std::vector<int> rop_parent_op_;
    std::vector<int> rop_pre_offsets_;
    std::vector<int> rop_pre_data_;
    std::vector<int> rop_adds_offsets_;
    std::vector<int> rop_adds_data_;
    std::vector<int> zero_pre_rops_;
    std::vector<int> prop_to_rops_offsets_;
    std::vector<int> prop_to_rops_data_;

    // Preconditions per operator (for O^+_k escape checking)
    std::vector<int> op_pre_offsets_;
    std::vector<int> op_pre_data_;
    std::vector<int> prop_to_ops_offsets_;
    std::vector<int> prop_to_ops_data_;

    std::vector<Potential> potentials_;
    std::vector<std::uint8_t> var_in_global_pot_;    // 1 iff var participates in any global potential
    std::vector<std::uint64_t> var_fast_pot_mask_;   // Tier-0 touched potentials bitmask per var
    std::vector<std::uint64_t> var_static_pot_mask_; // Tier-0/1 touched potentials bitmask per var
    std::vector<std::vector<int>> var_to_fast_pots_; // Tier-0/1 indexed potentials per var
    std::vector<int> op_pure_xfer_pot_;              // size num_ops_, -1 or global pot index
    std::vector<int> op_pure_xfer_dst_var_;          // size num_ops_, -1 or recipient var v_dst
    std::vector<int> op_pure_xfer_dst_sidx_;         // size num_ops_, -1 or index of v_dst in pot.vars

    // Reusable scratch buffers (zero per-state heap allocations)
    mutable std::vector<int> scratch_var_h_;
    mutable std::vector<int> scratch_pot_d_;
    mutable std::vector<int> scratch_pot_a_;
    mutable std::vector<int> staged_n_;
    mutable std::vector<int> staged_e_;
    mutable std::vector<std::int64_t> staged_i_;
    mutable std::vector<std::uint8_t> staged_need_;
    mutable std::size_t pruned_count_ = 0;
    mutable std::uint64_t full_checks_ = 0;
    mutable std::uint64_t full_pruned_ = 0;
    mutable double full_time_sec_ = 0.0;
    mutable bool full_throttled_ = false;
    mutable int eval_stamp_ = 0;
    mutable std::vector<int> prop_dist_;
    mutable std::vector<int> prop_stamp_;
    mutable std::vector<int> prop_settled_;
    mutable std::vector<int> rop_rem_;
    mutable std::vector<int> rop_stamp_;
    mutable std::vector<int> rop_max_pre_; // argmax precondition prop (for LM-cut PCF)
    mutable std::vector<int> op_rep_rem_;
    mutable std::vector<int> op_rep_stamp_;
    mutable std::vector<std::uint8_t> op_is_rep_mark_;
    mutable std::vector<int> work_op_cost_;
    mutable std::vector<std::uint8_t> prop_zone_; // 0=unvisited, 1=V0, 2=V*
    mutable std::vector<int> bfs_q_;
    mutable std::vector<int> cut_ops_;
    mutable std::vector<int> cut_op_stamp_;
    mutable int cut_stamp_id_ = 0;
    // Per-call flat reverse index of fired 0-cost rops for O(|V*|) backward BFS in LM-cut
    mutable std::vector<int> zero_add_head_;
    mutable std::vector<int> zero_add_head_stamp_;
    mutable std::vector<int> zero_add_pcf_;
    mutable std::vector<int> zero_add_next_;

    // Dial buckets for fast integer Dijkstra [0..kDialBuckets-1]
    static constexpr int kDialBuckets = 512;
    mutable std::vector<std::vector<int>> dial_buckets_;
    bool enable_v29_ = true;
    bool enable_v30_ = true;
    std::vector<ResettableLockPool> lock_pools_;
    std::vector<std::uint64_t> var_lock_pool_mask_;
    std::vector<std::uint64_t> var_lock_struct_mask_;
    std::vector<std::vector<int>> cover_disj_landmarks_;
};

} // namespace autoplan
