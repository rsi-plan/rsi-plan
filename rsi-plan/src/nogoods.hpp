#pragma once

#include "fdr.hpp"
#include "h2_mutexes.hpp"
#include "resource_guard.hpp"
#include "task.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace autoplan {

// Sound task-level Delete-Relaxation Nogood Database (Conflict-Driven Unreached-Cut Learning).
//
// Whenever any search engine (GBFS, BFWS, or Red-Black) encounters a delete-relaxation dead end
// (goal unreachable in the delete-relaxed planning graph), this module computes a minimal backward-
// relevant cut B <= A \ R from an unreached goal through unfired relaxed operators.
//
// Theorem (100% Soundness): Every relaxed operator adding any atom in B has >= 1 precondition in B.
// Therefore, any concrete state s' whose layer-0 atoms are disjoint from B can never reach any atom
// in B (and hence cannot reach the unreached goal in B) in the delete-relaxed planning graph, and is
// provably unsolvable. Because this invariant depends solely on the planning task, learned nogoods
// are safely shared across all search phases and engines.
class DeadEndNogoodDB {
public:
    DeadEndNogoodDB(const Task& task,
                    const FDREncoder& fdr,
                    ResourceGuard& guard,
                    bool allow_positive_axioms = true);

    bool is_eligible() const noexcept {
        return (eligible_ && (learning_enabled_ || utraps_enabled_)) ||
               has_h2_pairs() || !active_clause_ids_.empty() || has_resource_pools();
    }
    bool has_nogoods() const noexcept {
        return !active_clause_ids_.empty() || has_h2_pairs() || has_resource_pools();
    }
    bool has_h2_pairs() const noexcept { return has_h2_pairs_ || has_ctrl_forb_; }
    void set_learning_enabled(bool enabled) noexcept { learning_enabled_ = enabled; }
    void set_mus_enabled(bool enabled) noexcept { mus_enabled_ = enabled; }
    void set_utraps_enabled(bool enabled) noexcept { utraps_enabled_ = enabled; }
    void set_subset_utraps_enabled(bool enabled) noexcept { subset_utraps_enabled_ = enabled; }
    void set_v27_mem_nov(bool enabled) noexcept { v27_mem_nov_ = enabled; }
    void reset_round_throttle() noexcept;
    std::size_t h2_pair_count() const noexcept { return h2_pair_count_; }
    std::size_t size() const noexcept { return active_clause_ids_.size(); }
    std::size_t pruned_count() const noexcept { return pruned_count_; }
    void note_pruned() noexcept { ++pruned_count_; }
    std::size_t utrap_count() const noexcept { return utrap_count_; }
    std::size_t sink_trap_count() const noexcept { return sink_trap_count_; }
    std::size_t compaction_count() const noexcept { return compaction_count_; }
    std::uint64_t clause_epoch() const noexcept { return clause_epoch_; }
    bool has_resource_pools() const noexcept {
        return !nr_pools_.empty() || !dag_counters_.empty();
    }

    // Seed sound backward-only h^2 dead-end literal units & pairs into an O(degree) CSR table.
    void seed_h2_dead_end_pairs(const H2Result& h2);

    // Seed structural sound dead ends: O(|V|+|O|) DTG sink traps, forward-mutex index for u-traps,
    // and unified resource-sufficiency pools (NrPool + DAG-DTG monotone counters).
    void seed_structural_dead_ends(const H2Result* h2 = nullptr);

    // Lazily builds RPG tables on first dead end (zero cost on dead-end-free tasks) and attempts
    // to learn a compact, sound nogood clause explaining why `packed` is a delete-relaxation dead end
    // (or falls back to conflict-driven u-trap learning when plain RPG reaches the goal).
    // Returns true if a new nogood was learned.
    bool learn_from_dead_end(const std::uint64_t* packed);

    // Attempt to learn a sound mutex-closed unsolvable trap (u-trap) explaining why `packed`
    // is a dead end. Returns true if a new u-trap clause was learned.
    bool try_learn_utrap(const std::uint64_t* packed);

    // Sound external conflict-clause literal (var == val when is_eq, else var != val).
    struct ExternalLit {
        int var = 0;
        int val = 0;
        bool is_eq = true;
    };

    // Inserts a sound externally proven conflict clause (e.g., from AcyclicOneShotDeadEndDetector
    // local UP contradiction) into the shared nogood DB with subsumption & deduplication.
    // Returns true if a new clause was inserted.
    bool add_external_clause(const std::vector<ExternalLit>& lits);

    // Fast child-generation check: assumes parent did NOT match any nogood, so only nogoods
    // mentioning at least one variable in `changed_vars` can newly match `packed`.
    bool matches_changed(const std::uint64_t* packed,
                         const std::vector<int>& changed_vars) const noexcept;

    // Pop-time check: evaluates ONLY learned/structural clauses (`nogoods_`) without redundantly
    // re-scanning static h^2 pair tables or resource pools already checked on generation.
    bool matches_clauses_only(const std::uint64_t* packed) const noexcept;

    // Pop-time incremental check: returns true iff `packed` matches an active clause inserted
    // strictly after `since_epoch`. O(1) immediate false when `since_epoch >= clause_epoch()`.
    bool matches_clauses_since(const std::uint64_t* packed,
                               std::uint64_t since_epoch) const noexcept;

    // General state check (for lookahead or when parent was not checked against current DB).
    bool matches_any(const std::uint64_t* packed) const noexcept;

private:
    enum class LitKind : std::uint8_t {
        Mask64 = 0,      // ds <= 64: bit d set in mask iff val d is NOT in cut B
        AllowSmall = 1,  // ds > 64 and <= 4 values NOT in B: matches iff val in vals[0..cnt-1]
        ForbidSmall = 2, // ds > 64 and <= 4 values IN B: matches iff val not in vals[0..cnt-1]
        ExactVal = 3     // ds > 64 fallback: matches iff val == vals[0] (sound specialization)
    };

    struct NogoodLit {
        int var = 0;
        LitKind kind = LitKind::Mask64;
        std::uint8_t cnt = 0;
        std::uint64_t mask = 0;
        std::array<int, 4> vals{};

        bool matches(int val) const noexcept {
            switch (kind) {
                case LitKind::Mask64:
                    return (val >= 0 && val < 64) && (((mask >> val) & 1ULL) != 0ULL);
                case LitKind::AllowSmall:
                    for (std::uint8_t i = 0; i < cnt; ++i) {
                        if (vals[i] == val) return true;
                    }
                    return false;
                case LitKind::ForbidSmall:
                    for (std::uint8_t i = 0; i < cnt; ++i) {
                        if (vals[i] == val) return false;
                    }
                    return true;
                case LitKind::ExactVal:
                    return val == vals[0];
            }
            return false;
        }
    };

    struct NogoodClause {
        std::vector<NogoodLit> lits;
        std::uint64_t epoch = 0;
        bool dead = false;
    };

    // Contiguous compiled flat clause representations (zero heap chasing on hot matching path)
    struct Word0Pair {
        std::uint64_t mask = 0;
        std::uint64_t exp = 0;
    };
    struct WordCheck {
        std::uint64_t mask = 0;
        std::uint64_t exp = 0;
        std::uint32_t word = 0;
    };
    struct FastMaskLit {
        std::uint64_t allowed_mask = 0;
        std::uint32_t word = 0;
        std::uint8_t shift = 0;
        std::uint8_t bit_mask = 0;
    };
    struct GenTrigger {
        std::uint64_t mask0 = 0;
        std::uint64_t exp0 = 0;
        std::uint32_t word0 = 0;
        // bit 31: 1 = FastMaskLit prefilter, 0 = exact WordCheck prefilter
        // bit 30: 1 = prefilter IS the complete clause (return true immediately)
        // bits 0..29: index into compiled_clauses_
        std::uint32_t tag = 0;
    };
    struct CompiledClause {
        std::uint64_t mask0 = 0;
        std::uint64_t exp0 = 0;
        std::uint64_t epoch = 0;
        std::uint32_t word0 = 0;
        std::uint32_t ng_id = 0;
        std::uint32_t extra_word_beg = 0;
        std::uint32_t mask_lit_beg = 0;
        std::uint32_t large_lit_beg = 0;
        std::uint16_t extra_word_cnt = 0;
        std::uint16_t mask_lit_cnt = 0;
        std::uint8_t large_lit_cnt = 0;
        std::uint8_t filter_is_mask = 0;
        std::uint8_t self_sufficient = 0;
        std::uint8_t fallback_slow = 0;
    };
    struct UTrapSeedCand {
        int deg = 0;
        int var = -1;
        int cur_val = -1;
        int goal_val = -1;
        std::uint8_t goal_neg = 0;
    };

    static constexpr std::uint32_t kTagFilterIsMask = 0x80000000U;
    static constexpr std::uint32_t kTagSelfSufficient = 0x40000000U;
    static constexpr std::uint32_t kTagIdxMask = 0x3FFFFFFFU;

    // Sound backward-only h^2 binary dead-end atom pair index (CSR by FDR atom + neq var index)
    struct H2Partner {
        int var = 0;
        int val = 0;
        std::uint8_t neq = 0; // 0: read_var(var) == val, 1: read_var(var) != val
    };
    struct H2NeqEntry {
        int self_forbid_val = 0; // matches iff read_var(v) != self_forbid_val
        H2Partner partner;
    };
    struct CtrlForbAtom {
        int var = 0;
        int val = 0;
    };

    // Forward-sound u-trap transition breakers
    struct UTrapBreaker {
        int op_id = 0;
        int ce_idx = -1; // -1 = unconditional effect, >= 0 = cond_effects[ce_idx]
    };
    struct UTrapUncondBreaker {
        int op_id = 0;
        int ce_idx = -1;
        int dst_val = -1;
    };
    struct GoalLitSpec {
        int var = 0;
        int val = 0;
        std::uint8_t neg = 0; // 0: goal requires var == val, 1: goal requires var != val
    };

    // Unified resource-sufficiency pools (100% sound static supply-demand + DAG-DTG counters)
    struct NrResourceEntry {
        int var = 0;
        int val = 0;
        int wmax = 1;
    };
    struct NrGoalEntry {
        int var = 0;
        int val = 0;
    };
    struct NrPool {
        std::vector<NrGoalEntry> dep_goals;
        std::vector<NrResourceEntry> resources;
    };

    struct DagGoalEntry {
        int goal_var = 0;
        int goal_val = 0;
        int req_carrier_val = -1; // >= 0 for carrier-coupled mode, -1 for direct mode
    };
    struct DagCounterPool {
        int res_var = -1;
        int carrier_var = -1; // -1 for direct mode, >= 0 for carrier-coupled mode
        int min_drop = 1;
        int max_goals_per_step = 1;
        std::vector<int> longest_rem; // longest DTG path length from each val of res_var
        std::vector<DagGoalEntry> dep_goals;
    };

    int read_var_fast(const std::uint64_t* packed, int v) const noexcept {
        if (fast_layout_ok_) {
            const std::size_t uv = static_cast<std::size_t>(v);
            return static_cast<int>((packed[var_word_idx_[uv]] >> var_bit_shift_[uv]) & var_bit_mask_[uv]);
        }
        return fdr_.read_var_packed(packed, v);
    }
    void init_fast_layout();
    void ensure_trigger_atom_map();
    template <typename Fn>
    void for_each_clause_bucket(const NogoodClause& cl, Fn&& fn) const;
    void register_compiled_clause(int ng_id, std::uint64_t epoch);
    void unregister_compiled_clause(int ng_id);
    bool eval_compiled_tail(const std::uint64_t* packed, const CompiledClause& cc) const noexcept;
    bool eval_compiled_clause(const std::uint64_t* packed, const CompiledClause& cc) const noexcept;
    void ensure_initialized();
    void ensure_utrap_index(const H2Result* h2 = nullptr);
    void build_resource_pools();
    int atom_to_var(int a) const noexcept;
    bool eval_clause(const std::uint64_t* packed, const NogoodClause& cl) const noexcept;
    static bool lit_implies(const NogoodLit& narrow, const NogoodLit& wide) noexcept;
    static bool clause_subsumes(const NogoodClause& a, const NogoodClause& b) noexcept;
    void deactivate_clause(int ng_id);
    std::size_t effective_max_nogoods() const noexcept;
    bool ensure_capacity_for_insert();
    bool maybe_compact_clauses();
    void rebuild_compiled_structures();
    void note_clause_hit(std::size_t uid) const noexcept {
        if (v27_mem_nov_ && uid < clause_hits_.size() &&
            clause_hits_[uid] < 0xFFFFFFFFU) {
            ++clause_hits_[uid];
        }
    }
    bool insert_clause(NogoodClause&& cl);
    bool are_facts_fmutex(int f1, int f2) const noexcept;
    bool eval_nr_pool(const std::uint64_t* packed, const NrPool& pool) const noexcept;
    bool eval_dag_counter(const std::uint64_t* packed, const DagCounterPool& pool) const noexcept;
    bool matches_resource_pools_any(const std::uint64_t* packed) const noexcept;
    bool matches_ctrl_forb(const std::uint64_t* packed) const noexcept;

    const Task& task_;
    const FDREncoder& fdr_;
    ResourceGuard& guard_;

    bool eligible_ = false;
    bool has_positive_axioms_ = false;
    bool learning_enabled_ = true;
    bool mus_enabled_ = true;
    bool utraps_enabled_ = true;
    bool subset_utraps_enabled_ = true;
    bool v27_mem_nov_ = true;
    bool initialized_ = false;
    bool init_failed_ = false;
    bool structural_seeded_ = false;
    bool utrap_index_built_ = false;
    bool utrap_index_failed_ = false;

    int num_vars_ = 0;
    int words_per_state_ = 1;
    bool fast_layout_ok_ = false;
    std::vector<int> var_word_idx_;
    std::vector<std::uint8_t> var_bit_shift_;
    std::vector<std::uint64_t> var_bit_mask_;
    std::vector<int> var_ds_cache_;

    int base_atoms_ = 0;
    int total_atoms_ = 0;
    std::vector<int> var_atom_offset_;
    std::vector<int> var_domain_size_;
    std::vector<int> goal_atoms_;
    std::vector<std::uint8_t> is_goal_atom_;

    // Flat CSR sound FDR-atom RPG + reverse producer index
    std::vector<int> rpg_pre_offsets_;
    std::vector<int> rpg_pre_atoms_;
    std::vector<int> rpg_add_offsets_;
    std::vector<int> rpg_add_atoms_;
    std::vector<int> rpg_zero_pre_;
    std::vector<int> atom_to_rpg_offsets_;
    std::vector<int> atom_to_rpg_data_;
    std::vector<int> atom_add_rpg_offsets_;
    std::vector<int> atom_add_rpg_data_;

    // Stamped RPG + cut + MUS scratch
    int rpg_stamp_ = 0;
    std::vector<int> atom_rpg_stamp_;
    std::vector<int> rop_rpg_stamp_;
    std::vector<int> rop_rpg_rem_;
    std::vector<int> rpg_bfs_q_;

    int cut_id_ = 0;
    std::vector<int> cut_stamp_;
    std::vector<int> cut_q_;
    std::vector<int> cut_var_stamp_;
    std::vector<int> cut_vars_buf_;
    std::vector<int> cut_var_in_count_;

    int mus_stamp_ = 0;
    std::vector<int> mus_in_u_stamp_;
    std::vector<int> mus_rop_fired_stamp_;
    std::vector<int> mus_removed_q_;
    std::vector<int> mus_active_atoms_;

    // Learned & structural nogood storage & subsumption inverted index
    std::vector<NogoodClause> nogoods_;
    std::vector<int> active_clause_ids_;
    std::vector<int> clause_active_pos_;
    std::vector<std::vector<int>> var_to_nogoods_;

    // Contiguous compiled flat clauses + atom-indexed trigger buckets
    static constexpr std::size_t kRecentEpochRingSize = 64;
    std::array<std::pair<std::uint64_t, std::uint32_t>, kRecentEpochRingSize> recent_epoch_ring_{};
    std::vector<std::pair<std::uint64_t, std::uint32_t>> epoch_clause_log_;
    mutable std::vector<std::uint32_t> clause_hits_;
    std::uint64_t clause_epoch_ = 0;
    std::uint64_t max_word0_epoch_ = 0;
    std::uint64_t max_gen_epoch_ = 0;
    std::vector<std::uint8_t> clause_tier_; // 0 = dead/uncompiled, 1 = Word0, 2 = General
    std::vector<int> clause_tier_pos_;
    std::vector<Word0Pair> word0_pairs_;
    std::vector<std::uint64_t> word0_epochs_;
    std::vector<int> word0_ng_ids_;
    std::vector<CompiledClause> compiled_clauses_;
    std::vector<WordCheck> extra_word_checks_;
    std::vector<FastMaskLit> flat_mask_lits_;
    std::vector<NogoodLit> flat_large_lits_;

    bool trig_map_built_ = false;
    int total_trig_atoms_ = 0;
    std::vector<int> trig_var_atom_off_;
    std::vector<std::vector<Word0Pair>> atom_word0_pairs_;
    std::vector<std::vector<int>> atom_word0_ng_ids_;
    std::vector<std::vector<Word0Pair>> var_wide_word0_pairs_;
    std::vector<std::vector<int>> var_wide_word0_ng_ids_;
    std::vector<std::vector<GenTrigger>> atom_gen_triggers_;
    std::vector<std::vector<int>> atom_gen_ng_ids_;
    std::vector<std::vector<GenTrigger>> var_wide_gen_triggers_;
    std::vector<std::vector<int>> var_wide_gen_ng_ids_;

    // Sound backward-only h^2 binary dead-end atom pair index
    bool has_h2_pairs_ = false;
    bool has_h2_neq_ = false;
    std::size_t h2_pair_count_ = 0;
    std::vector<std::uint8_t> h2_var_has_pair_;
    std::vector<int> h2_var_atom_off_;
    std::vector<int> h2_pair_off_;
    std::vector<H2Partner> h2_pair_partners_;
    std::vector<int> h2_var_neq_off_;
    std::vector<H2NeqEntry> h2_var_neq_entries_;
    std::vector<int> h2_active_vars_;

    // Non-truncating control-pivoted backward-h^2 dead-end oracle (v0.30)
    bool has_ctrl_forb_ = false;
    int ctrl_var_ = -1;
    int ctrl_domain_size_ = 0;
    std::vector<std::uint8_t> ctrl_dead_val_;
    std::vector<int> ctrl_forb_off_;
    std::vector<CtrlForbAtom> ctrl_forb_atoms_;
    std::vector<std::uint8_t> ctrl_forb_var_mask_;

    // Forward-sound mutex groups & breaker indices for conflict-driven u-traps
    std::vector<std::vector<int>> saved_h2_mutex_groups_;
    std::vector<std::vector<int>> fmutex_groups_;
    std::vector<int> fact_to_fmg_off_;
    std::vector<int> fact_to_fmg_dat_;
    std::vector<int> utrap_var_atom_off_;
    std::vector<int> atom_breaker_off_;
    std::vector<UTrapBreaker> atom_breakers_;
    std::vector<int> var_uncond_breaker_off_;
    std::vector<UTrapUncondBreaker> var_uncond_breakers_;
    std::vector<GoalLitSpec> goal_lit_specs_;
    int utrap_m_stamp_ = 0;
    std::vector<int> utrap_in_m_stamp_;
    std::vector<int> utrap_m_val_;
    std::vector<std::uint64_t> utrap_m_mask_;

    // Unified resource-sufficiency pools
    std::vector<NrPool> nr_pools_;
    std::vector<std::vector<int>> var_to_nr_pools_;
    std::vector<DagCounterPool> dag_counters_;
    std::vector<std::vector<int>> var_to_dag_counters_;

    // Reusable scratch buffers for zero-alloc learning/subsumption
    std::vector<int> scratch_to_kill_;
    std::vector<UTrapSeedCand> scratch_utrap_seeds_;
    std::vector<std::pair<int, int>> scratch_utrap_m_;
    std::vector<int> scratch_utrap_m_vars_;
    std::vector<std::pair<int, int>> scratch_goal_cands_;
    std::vector<int> scratch_try_order_;

    std::size_t learn_calls_ = 0;
    std::size_t consecutive_learn_fails_ = 0;
    std::size_t utrap_calls_ = 0;
    std::size_t consecutive_utrap_fails_ = 0;
    std::size_t learned_clause_count_ = 0;
    std::size_t pruned_count_ = 0;
    std::size_t utrap_count_ = 0;
    std::size_t sink_trap_count_ = 0;
    std::size_t compact_attempt_counter_ = 0;
    std::size_t last_compact_attempt_ = 0;
    bool has_compacted_ = false;
    std::size_t compaction_count_ = 0;
};

} // namespace autoplan
