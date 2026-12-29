#pragma once

#include "resource_guard.hpp"
#include "task.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace autoplan {

enum class SearchStatus {
    Solved,
    Unsolvable,
    ResourceLimit
};

struct ProbeOptions {
    bool adaptive = true;
    bool diversify = true;
    bool trace = false;
    bool agenda = true;
    bool bfws = true;
    bool bfws_only = false;
    bool bfws_no_lm = false;
    bool bfws_f5 = false;
    bool bfws_early = true;
    bool red_black = true;
    bool rb_only = false;
    bool rb_lookahead = true;
    bool rb_no_lm = false;
    bool rb_early = false;
    bool decoupled = true;
    bool decoupled_only = false;
    bool decoupled_no_lm = false;
    bool nogoods = true;
    bool h2_nogoods = true;
    bool type_based = true;
    bool nov_reset = true;
    bool lookahead = true;
    bool bfws2_lm = true;
    bool lama_pref_union = false;
    bool lm_fifo = false;
    bool v18_landmarks = true;
    bool multivar_decoupled = true;
    bool ce_h2 = true;
    bool mus_nogoods = true;
    bool utraps = true;
    bool rb_v18 = true;
    bool lifted_bfws = true;
    bool v19_continuation = true;
    double v19_cont_reserve = 0.5;
    int v19_cont_grants = 1;
    bool v19_fast_h2 = true;
    bool v19_bfws_extend = true;
    bool v19_axiom_nogoods = true;
    bool v19_no_resync = true;
    bool v19_no_pref_sort = true;
    bool v19_lm_fifo_axioms = true;
    bool v19_rec_ax_probe = true;
    bool v20_ce_pref = true;
    bool v20_hadd_scale = true;
    bool v20_forced_root = false;
    bool v20_dred_axioms = true;
    bool v20_bfws_axiom_rpg = true;
    bool v20_bfws2_extend = false;
    bool v20_h2_scale = false;
    bool v20_potentials = false;
    bool v21_landmarks = false;
    bool v21_h2 = true;
    bool v21_potentials = true;
    bool v21_potentials_dynamic = false;
    bool v21_utraps = false;
    bool v21_decoupled = true;
    bool v21_decoupled_fork_lm = false;
    bool v21_lifted = true;
    bool v22_hygiene = true;
    bool v22_bwd_prune = true;
    bool v22_lifted = true;
    bool v22_potentials = true;
    bool v22_decoupled = true;
    bool v22_axioms = false;
    bool v22_portfolio = true;
    bool v23_potentials = true;
    bool v23_oneshot = true;
    bool v23_axioms = false;
    bool v23_rpg_dom = false;
    bool v23_goal_order = true;
    bool v23_bfws_rb_dec = true;
    bool v23_hygiene = true;
    bool v24_axioms = true;
    bool v24_chains_rpg = true;
    bool v24_rb_ce = true;
    bool v24_deadends = true;
    bool v24_agenda_lifted = true;
    bool v24_portfolio = true;
    bool v25_axioms_mem = true;
    bool v25_bfws_portfolio = true;
    bool v25_rb_ce = true;
    bool v25_deadends = true;
    bool v25_lifted_ground = true;
    bool v26_ground_split = true;
    bool v26_por_mem = true;
    bool v26_lifted_delta = true;
    bool v26_budget_inv = true;
    bool v26_heur_deadends = true;
    bool v27_portfolio = true;
    bool v27_mem_nov = true;
    bool v27_lifted = true;
    bool v27_heur_deadends = true;
    bool v28_agenda_wave = true;
    bool v28_split_ground = true;
    bool v28_pot_flow = true;
    bool v28_plateau_mem = true;
    bool v28_lifted_sym = true;
    bool v29_agenda_graph = true;
    bool v29_decoupled_rev = true;
    bool v29_pot_cover = true;
    bool v29_search_sched = true;
    bool v29_lifted_sym = true;
    bool v30_ground_h2 = true;
    bool v30_pot_cover = true;
    bool v30_lifted_graph = true;
    bool v30_agenda_tier = true;
    bool v30_bfws_sched = true;
};

struct SearchResult {
    SearchStatus status = SearchStatus::ResourceLimit;
    std::vector<std::string> plan;
    double plan_cost = 0.0;
    std::size_t expanded = 0;
    std::size_t generated = 0;
    std::size_t restarts = 0;
    bool resumed = false;
    bool extended = false;
    const char* phase = "initial";
};

bool try_agenda(const Task& task, ResourceGuard& guard, SearchResult& result,
                bool use_v23_goal_order = true, bool use_v24_agenda = true,
                bool use_v26_budget = true, bool use_v27_agenda = true,
                bool use_v28_agenda = true, bool use_v29_agenda = true,
                bool use_v30_agenda = true);
SearchResult run_gbfs(const Task& task, ResourceGuard& guard, bool allow_restarts = true,
                      bool retain_frontier = true, ProbeOptions probes = {});
bool verify_grounded_plan(const Task& task, const SearchResult& result);
std::string format_plan_cost(double cost);

} // namespace autoplan
