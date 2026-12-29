#include "grounder.hpp"
#include "lexer.hpp"
#include "lifted.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "search.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <new>
#include <string>
#include <vector>
#if defined(__GLIBC__)
#include <malloc.h>
#endif

namespace {

void print_usage(const char* prog) {
    std::cerr << "Usage:\n"
              << "  " << prog << " <domain.pddl> <problem.pddl> <plan.out> [options]\n"
              << "  " << prog << " --domain <d.pddl> --problem <p.pddl> [--plan <plan.out>] [options]\n"
              << "Options:\n"
              << "  --parse-only         Parse and validate PDDL only, exit 0 on success\n"
              << "  --no-agenda          Skip serialized relaxed planning\n"
              << "  --no-bfws            Disable Best-First Width Search (Dual-BFWS)\n"
              << "  --bfws-only          Run only Dual-BFWS after grounding\n"
              << "  --bfws-no-lm         Partition BFWS by goal count only (ignore landmarks)\n"
              << "  --no-rb              Disable Red-Black partial delete-relaxation search\n"
              << "  --rb-only            Run only Red-Black GBFS + Lookahead after grounding\n"
              << "  --rb-no-lookahead    Disable concrete lookahead inside Red-Black search\n"
              << "  --rb-no-lm           Disable landmarks inside Red-Black search\n"
              << "  --rb-early           Run a brief Red-Black burst before initial GBFS\n"
              << "  --no-decoupled       Disable Star-Topology Decoupled Search\n"
              << "  --decoupled-only     Run only Star-Topology Decoupled Search after grounding\n"
              << "  --decoupled-no-lm    Disable landmarks inside Decoupled Search\n"
              << "  --no-nogoods         Disable sound delete-relaxation dead-end nogood learning\n"
              << "  --no-h2-nogoods      Disable backward-h^2 binary dead-end pair seeding\n"
              << "  --no-type-based      Disable type-based exploration open list (Q_TYPE)\n"
              << "  --no-nov-reset       Disable progress-reset-clear width-1 novelty in Q_NOV\n"
              << "  --no-lookahead       Disable YAHSP concrete relaxed-plan lookahead\n"
              << "  --no-bfws2-lm        Disable landmark partitioning inside 2-BFWS\n"
              << "  --no-v18-landmarks   Disable v0.18 ground-SCC axiom & complete RHW landmark upgrades\n"
              << "  --no-multivar-decoupled Disable multi-variable leaves in Decoupled Search\n"
              << "  --no-ce-h2           Disable CE-safe backward-h^2 dead-end analysis\n"
              << "  --no-mus-nogoods     Disable MUS nogood minimization & subsumption\n"
              << "  --no-utraps          Disable DTG sink traps and conflict-driven u-trap learning\n"
              << "  --no-rb-v18          Disable v0.18 Red-Black dead-end & resource upgrades\n"
              << "  --no-lifted-bfws     Disable lifted 1-BFWS(R_G) width search\n"
              << "  --lama-pref-union    Share FF+LM preferred ops across both preferred queues\n"
              << "  --lm-fifo            Use FIFO tie-breaking in Q_LM (no h_FF secondary key)\n"
              << "  --no-lifted          Disable lifted planning fallback\n"
              << "  --lifted-only        Skip grounding and run the lifted planner directly\n"
              << "  --ground-op-cap <n>  Grounding operator cap before lifted fallback (default 1000000)\n"
              << "  --ground-time-cap <s> Grounding time cap before lifted fallback (default 8s)\n"
              << "  --no-restarts        Keep the initial search strategy until timeout\n"
              << "  --no-v19-continuation Use the v0.18 initial search schedule\n"
              << "  --v19-cont-reserve <f> Probe reserve fraction for continuation (default 0.5)\n"
              << "  --v19-cont-grants <n> Max continuation grant windows (default 1, 0 = unlimited)\n"
              << "  --no-v19-fast-h2     Use v0.18 h^2 fact/op caps and budget\n"
              << "  --no-v19-bfws-extend Disable active-progress 1-BFWS deadline extension\n"
              << "  --no-v19-axiom-nogoods Disable positive-axiom RPG dead-end nogoods\n"
              << "  --no-v19-no-resync   Restore v0.18 basin-escape resync in GBFS\n"
              << "  --no-v19-no-pref-sort Restore v0.18 pref_ff partition on non-preferred queues\n"
              << "  --no-v19-lm-fifo-axioms Disable FIFO Q_LM tie-breaking on recursive-axiom tasks\n"
              << "  --no-v19-rec-ax-probe Restore 0.64 probe fraction on recursive-axiom tasks\n"
              << "  --no-v20-ce-pref     Disable exact CE-condition check for FF/LM preferred ops\n"
              << "  --no-v20-hadd-scale  Disable scaled dirty-reset h_add thresholds\n"
              << "  --v20-forced-root    Enable forced-root chain heuristic baseline reset\n"
              << "  --no-v20-forced-root Disable forced-root chain heuristic baseline reset\n"
              << "  --no-v20-dred-axioms Disable incremental DRed stratified axiom evaluation\n"
              << "  --no-v20-bfws-axiom-rpg Disable native positive-axiom RPG inside BFWS\n"
              << "  --v20-bfws2-extend   Enable active-progress 2-BFWS deadline extension\n"
              << "  --no-v20-bfws2-extend Disable active-progress 2-BFWS deadline extension\n"
              << "  --v20-h2-scale       Enable scaled sparse h^2 fact/op/memory caps\n"
              << "  --no-v20-h2-scale    Disable scaled sparse h^2 fact/op/memory caps\n"
              << "  --v20-potentials     Enable sound conservation-potential dead-end detector\n"
              << "  --no-v20-potentials  Disable sound conservation-potential dead-end detector\n"
              << "  --v21-landmarks      Enable v0.21 axiom-aware & exact-exclusion landmarks\n"
              << "  --no-v21-landmarks   Disable v0.21 axiom-aware & exact-exclusion landmarks\n"
              << "  --no-v21-h2          Disable v0.21 SAS+-compressed tiled h^2 mutexes\n"
              << "  --no-v21-potentials  Disable v0.21 Tier-0/1 static conservation potentials\n"
              << "  --v21-potentials-dynamic Enable v0.21 Tier-2 dynamic potential RPG/LM-cut\n"
              << "  --no-v21-potentials-dynamic Disable v0.21 Tier-2 dynamic potential RPG/LM-cut\n"
              << "  --v21-utraps         Enable v0.21 subset u-traps and plateau u-trap triggers\n"
              << "  --no-v21-utraps      Disable v0.21 subset u-traps and plateau u-trap triggers\n"
              << "  --no-v21-decoupled   Disable v0.21 decoupled potentials & goal-progress extension\n"
              << "  --v21-decoupled-fork-lm Enable landmarks on multi-goal fork factorings\n"
              << "  --no-v21-lifted      Disable v0.21 lifted fact-checkpoint & grounder guard fixes\n"
              << "  --no-v22-hygiene     Disable v0.22 eager-pop potential gate, 1-BFWS ordering, FDR/h2 hygiene\n"
              << "  --no-v22-bwd-prune   Disable v0.22 dual-polarity backward relevance pruning in grounder\n"
              << "  --no-v22-lifted      Disable v0.22 lifted hash/GC watermark, partial demand & CE fallback\n"
              << "  --no-v22-potentials  Disable v0.22 fleet/surplus/phase-gated/round-trip potentials\n"
              << "  --no-v22-decoupled   Disable v0.22 decoupled resource guidance & regression fixes\n"
              << "  --v22-axioms         Enable v0.22 derived-LM prefs, forced-root & axiom 1-BFWS/CEA\n"
              << "  --no-v22-axioms      Disable v0.22 derived-LM prefs, forced-root & axiom 1-BFWS/CEA\n"
              << "  --no-v22-portfolio   Disable v0.22 RB lazy/win-ext, 2-BFWS-LM fixes & portfolio continuation\n"
              << "  --no-v23-potentials  Disable v0.23 linear-time potentials, superlevel-cut Jeep bound, Q_RES & xfer deflood\n"
              << "  --no-v23-oneshot     Disable v0.23 acyclic-DTG one-shot resource counting & forced-parity dead ends\n"
              << "  --v23-axioms         Enable v0.23 forced-prefix re-rooting, 0-succ leaf guard & axiom Q_LM tie-break\n"
              << "  --no-v23-axioms      Disable v0.23 forced-prefix re-rooting, 0-succ leaf guard & axiom Q_LM tie-break\n"
              << "  --v23-rpg-dom        Enable v0.23 exact whole-rop RPG dominance pruning & lazy R_G striding\n"
              << "  --no-v23-rpg-dom     Disable v0.23 exact whole-rop RPG dominance pruning & lazy R_G striding\n"
              << "  --no-v23-goal-order  Disable v0.23 Koehler-Hoffmann goal ordering & scaled landmark/h_add caps\n"
              << "  --no-v23-bfws-rb-dec Disable v0.23 BFWS/RB/Decoupled fixes, capacity/neg-goal RB & decoupled Q_NOV\n"
              << "  --no-v23-hygiene     Disable v0.23 portfolio coordination, bwd-prune gate & lifted regression fixes\n"
              << "  --no-v24-axioms      Disable v0.24 quantified-cond factoring, axiom subsumption/min-layer & LM-only/Q_LM protection\n"
              << "  --no-v24-chains-rpg  Disable v0.24 forced-chain contraction, bwd RPG pruning, CE gate, shared Heuristic & grounder guard opts\n"
              << "  --no-v24-rb-ce       Disable v0.24 CE-aware/scalable Red-Black & complement-lock FDR\n"
              << "  --no-v24-deadends    Disable v0.24 bidirectional one-shot UP, one-trip carrier cut & fleet/Q_FF de-flooding\n"
              << "  --no-v24-agenda-lifted Disable v0.24 FFD/EDF agenda, monotonic sub-search & lifted budget/relaxation scaling\n"
              << "  --no-v24-portfolio   Disable v0.24 Q_NOV stride fix, patience decoupling, decoupled/BFWS/RB scheduling, dynamic mem & LM-free backup\n"
              << "  --no-v25-axioms-mem  Disable v0.25 causal-interference derived guidance & tiered RSS-bounded frontier\n"
              << "  --no-v25-bfws-portfolio Disable v0.25 multi-valued novelty, unblocked dual-BFWS, dec_reserve & regression fixes\n"
              << "  --no-v25-rb-ce       Disable v0.25 CE-condition Red-Black repair, potential awareness & cyclic-SCC blockers\n"
              << "  --no-v25-deadends    Disable v0.25 live-depleted Fleet flow, trail/FL acyclic UP & cyclic freeze/Hall dead ends\n"
              << "  --no-v25-lifted-ground Disable v0.25 static-graph lifted DemandRelaxation, lifted mem compaction & static AC-3\n"
              << "  --no-v26-ground-split Disable v0.26 treewidth-2/0-sep reactive splitting & sink/fact-aware pruning\n"
              << "  --no-v26-por-mem     Disable v0.26 commutative one-shot POR, RB queue shedding & Decoupled ctor cap\n"
              << "  --no-v26-lifted-delta Disable v0.26 delta-from-init lifted states, O(1) StateIndex, RSS cap & agenda backtrack\n"
              << "  --no-v26-budget-inv  Disable v0.26 budget-invariant Round-1 portfolio slices & patience\n"
              << "  --no-v26-heur-deadends Disable v0.26 h2 work-gate, RB cap-release, 1-goal BFWS, freeze-2048 & UP nogoods\n"
              << "  --no-v27-portfolio   Disable v0.27 continuous multi-round portfolio, Round-1 fixes & diverse GBFS phases\n"
              << "  --no-v27-mem-nov     Disable v0.27 refcounted lazy-edge recycling, tail shedding & saturation-reset novelty\n"
              << "  --no-v27-lifted      Disable v0.27 lifted RSS guard, grounding escalation & lifted search upgrades\n"
              << "  --no-v27-heur-deadends Disable v0.27 heuristic & dead-end detector upgrades\n"
              << "  --no-v28-agenda-wave Disable v0.28 fast stamped agenda, progress-gated budgets & EDF wave bundling\n"
              << "  --no-v28-split-ground Disable v0.28 irreflexive/sub-1M splitting, subtype-static CEs & forced-CE h^2\n"
              << "  --no-v28-pot-flow    Disable v0.28 star/split/CE potentials & coupled heterogeneous fleet-fuel flow\n"
              << "  --no-v28-plateau-mem Disable v0.28 long-horizon anti-plateau portfolio, Decoupled memout fix & 1-BFWS/RB handoff\n"
              << "  --no-v28-lifted-sym  Disable v0.28 lifted static projection, unused-obj symmetry, CE-order & batch chains\n"
              << "  --no-v29-agenda-graph Disable v0.29 deterministic progressive agenda & guarded-graph peeling serialization\n"
              << "  --no-v29-decoupled-rev Disable v0.29 symmetric mobility decoupled, prevail-buffer leaf & 2-stage reversible goals\n"
              << "  --no-v29-pot-cover   Disable v0.29 resettable-lock set-cover, CE sub-potentials, split gate & control-pivoted h^2\n"
              << "  --no-v29-search-sched Disable v0.29 split-transparent/16M BFWS, lazy RB, pure-xfer ordering & portfolio fixes\n"
              << "  --no-v29-lifted-sym  Disable v0.29 dynamic state-indistinguishable symmetry, lock relaxation & carrier demand\n"
              << "  --no-v30-ground-h2   Disable v0.30 grounder reachability & scaled root projected/control h^2\n"
              << "  --no-v30-pot-cover   Disable v0.30 conservation-potential & cover-landmark upgrades\n"
              << "  --no-v30-lifted-graph Disable v0.30 lifted graph & carrier-counter upgrades\n"
              << "  --no-v30-agenda-tier Disable v0.30 tiered agenda serialization upgrades\n"
              << "  --no-v30-bfws-sched  Disable v0.30 BFWS RSS guard, structural tx-collapse, fanout tie-break & scheduling fixes\n"
              << "  --discard-frontier   Discard stalled searches as in v0.8\n"
              << "  --fixed-probes       Use the v0.9 trial schedule\n"
              << "  --no-diversification Disable the extra tie-breaking trial\n"
              << "  --trace-search       Report trial progress and decisions to stderr\n"
              << "  --time-limit <sec>   Wall-clock time limit in seconds\n"
              << "  --memory-limit <mb>  Memory limit in MiB\n"
              << "  -h, --help           Show this help message\n";
}

int emit_result(const autoplan::SearchResult& result,
                const std::string& plan_path,
                const autoplan::ResourceGuard& guard) {
    if (result.status == autoplan::SearchStatus::Solved) {
        std::ofstream ofs(plan_path);
        if (!ofs) {
            std::cerr << "Error: cannot write plan file '" << plan_path << "'\n";
            return 20;
        }
        for (const auto& step : result.plan) {
            ofs << "(" << step << ")\n";
        }
        const std::string cost_str = autoplan::format_plan_cost(result.plan_cost);
        ofs << "; cost = " << cost_str << " (unit/action cost)\n";
        ofs.flush();
        if (!ofs) {
            std::cerr << "Error: failed flushing plan file '" << plan_path << "'\n";
            return 20;
        }
        std::cout << "Solution found! length=" << result.plan.size()
                  << " cost=" << cost_str
                  << " expanded=" << result.expanded
                  << " generated=" << result.generated
                  << " restarts=" << result.restarts
                  << " extended=" << result.extended
                  << " resumed=" << result.resumed
                  << " phase=" << result.phase
                  << " time=" << guard.elapsed_sec() << "s\n";
        return 0;
    } else if (result.status == autoplan::SearchStatus::Unsolvable) {
        std::cout << "Task proved unsolvable! expanded=" << result.expanded
                  << " generated=" << result.generated
                  << " restarts=" << result.restarts
                  << " extended=" << result.extended
                  << " resumed=" << result.resumed
                  << " phase=" << result.phase
                  << " time=" << guard.elapsed_sec() << "s\n";
        return 10;
    } else {
        std::cerr << "Resource limit reached (time or memory) during search ("
                  << guard.elapsed_sec() << "s)\n";
        return 11;
    }
}

} // namespace

int main(int argc, char** argv) {
    std::string domain_path;
    std::string problem_path;
    std::string plan_path;
    bool parse_only = false;
    bool allow_restarts = true;
    bool retain_frontier = true;
    bool disable_lifted = false;
    bool lifted_only = false;
    std::size_t ground_op_cap = 1000000;
    bool user_set_ground_op_cap = false;
    double ground_time_cap = 8.0;
    autoplan::ProbeOptions probes;
    double time_limit_sec = -1.0;
    std::size_t memory_limit_mb = 0;
    std::vector<std::string> positional;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            return 0;
        } else if (arg == "--parse-only") {
            parse_only = true;
        } else if (arg == "--no-agenda") {
            probes.agenda = false;
        } else if (arg == "--no-bfws") {
            probes.bfws = false;
        } else if (arg == "--bfws-only") {
            probes.bfws_only = true;
            probes.agenda = false;
        } else if (arg == "--bfws-no-lm") {
            probes.bfws_no_lm = true;
        } else if (arg == "--bfws-f5") {
            probes.bfws_f5 = true;
            probes.bfws_only = true;
            probes.agenda = false;
        } else if (arg == "--bfws-early") {
            probes.bfws_early = true;
        } else if (arg == "--no-bfws-early") {
            probes.bfws_early = false;
        } else if (arg == "--no-rb") {
            probes.red_black = false;
        } else if (arg == "--rb-only") {
            probes.rb_only = true;
            probes.agenda = false;
        } else if (arg == "--rb-no-lookahead") {
            probes.rb_lookahead = false;
        } else if (arg == "--rb-no-lm") {
            probes.rb_no_lm = true;
        } else if (arg == "--rb-early") {
            probes.rb_early = true;
        } else if (arg == "--no-rb-early") {
            probes.rb_early = false;
        } else if (arg == "--no-decoupled") {
            probes.decoupled = false;
        } else if (arg == "--decoupled-only") {
            probes.decoupled_only = true;
            probes.agenda = false;
        } else if (arg == "--decoupled-no-lm") {
            probes.decoupled_no_lm = true;
        } else if (arg == "--no-nogoods") {
            probes.nogoods = false;
        } else if (arg == "--no-h2-nogoods") {
            probes.h2_nogoods = false;
        } else if (arg == "--no-type-based") {
            probes.type_based = false;
        } else if (arg == "--no-nov-reset") {
            probes.nov_reset = false;
        } else if (arg == "--no-lookahead") {
            probes.lookahead = false;
        } else if (arg == "--no-bfws2-lm") {
            probes.bfws2_lm = false;
        } else if (arg == "--bfws2-lm") {
            probes.bfws2_lm = true;
        } else if (arg == "--no-v18-landmarks") {
            probes.v18_landmarks = false;
        } else if (arg == "--no-multivar-decoupled") {
            probes.multivar_decoupled = false;
        } else if (arg == "--no-ce-h2") {
            probes.ce_h2 = false;
        } else if (arg == "--no-mus-nogoods") {
            probes.mus_nogoods = false;
        } else if (arg == "--no-utraps") {
            probes.utraps = false;
        } else if (arg == "--no-rb-v18") {
            probes.rb_v18 = false;
        } else if (arg == "--no-lifted-bfws") {
            probes.lifted_bfws = false;
        } else if (arg == "--lama-pref-union") {
            probes.lama_pref_union = true;
        } else if (arg == "--lm-fifo") {
            probes.lm_fifo = true;
        } else if (arg == "--no-lifted") {
            disable_lifted = true;
        } else if (arg == "--lifted-only") {
            lifted_only = true;
        } else if (arg == "--ground-op-cap" && i + 1 < argc) {
            try {
                long long v = std::stoll(argv[++i]);
                if (v <= 0) throw std::runtime_error("non-positive");
                ground_op_cap = static_cast<std::size_t>(v);
                user_set_ground_op_cap = true;
            } catch (...) {
                std::cerr << "Error: invalid --ground-op-cap value\n";
                return 20;
            }
        } else if (arg == "--ground-time-cap" && i + 1 < argc) {
            try {
                ground_time_cap = std::stod(argv[++i]);
                if (ground_time_cap <= 0.0 || std::isnan(ground_time_cap)) {
                    throw std::runtime_error("non-positive");
                }
            } catch (...) {
                std::cerr << "Error: invalid --ground-time-cap value\n";
                return 20;
            }
        } else if (arg == "--no-restarts") {
            allow_restarts = false;
        } else if (arg == "--no-v19-continuation") {
            probes.v19_continuation = false;
        } else if (arg == "--v19-cont-reserve" && i + 1 < argc) {
            try {
                double v = std::stod(argv[++i]);
                if (v < 0.0 || v > 1.0 || std::isnan(v)) throw std::runtime_error("range");
                probes.v19_cont_reserve = v;
            } catch (...) {
                std::cerr << "Error: invalid --v19-cont-reserve value\n";
                return 20;
            }
        } else if (arg == "--v19-cont-grants" && i + 1 < argc) {
            try {
                int v = std::stoi(argv[++i]);
                if (v < 0) throw std::runtime_error("negative");
                probes.v19_cont_grants = v;
            } catch (...) {
                std::cerr << "Error: invalid --v19-cont-grants value\n";
                return 20;
            }
        } else if (arg == "--no-v19-fast-h2") {
            probes.v19_fast_h2 = false;
        } else if (arg == "--no-v19-bfws-extend") {
            probes.v19_bfws_extend = false;
        } else if (arg == "--no-v19-axiom-nogoods") {
            probes.v19_axiom_nogoods = false;
        } else if (arg == "--no-v19-no-resync") {
            probes.v19_no_resync = false;
        } else if (arg == "--no-v19-no-pref-sort") {
            probes.v19_no_pref_sort = false;
        } else if (arg == "--no-v19-lm-fifo-axioms") {
            probes.v19_lm_fifo_axioms = false;
        } else if (arg == "--no-v19-rec-ax-probe") {
            probes.v19_rec_ax_probe = false;
        } else if (arg == "--no-v20-ce-pref") {
            probes.v20_ce_pref = false;
        } else if (arg == "--no-v20-hadd-scale") {
            probes.v20_hadd_scale = false;
        } else if (arg == "--v20-forced-root") {
            probes.v20_forced_root = true;
        } else if (arg == "--no-v20-forced-root") {
            probes.v20_forced_root = false;
        } else if (arg == "--no-v20-dred-axioms") {
            probes.v20_dred_axioms = false;
        } else if (arg == "--no-v20-bfws-axiom-rpg") {
            probes.v20_bfws_axiom_rpg = false;
        } else if (arg == "--v20-bfws2-extend") {
            probes.v20_bfws2_extend = true;
        } else if (arg == "--no-v20-bfws2-extend") {
            probes.v20_bfws2_extend = false;
        } else if (arg == "--v20-h2-scale") {
            probes.v20_h2_scale = true;
        } else if (arg == "--no-v20-h2-scale") {
            probes.v20_h2_scale = false;
        } else if (arg == "--v20-potentials") {
            probes.v20_potentials = true;
        } else if (arg == "--no-v20-potentials") {
            probes.v20_potentials = false;
        } else if (arg == "--v21-landmarks") {
            probes.v21_landmarks = true;
        } else if (arg == "--no-v21-landmarks") {
            probes.v21_landmarks = false;
        } else if (arg == "--no-v21-h2") {
            probes.v21_h2 = false;
        } else if (arg == "--no-v21-potentials") {
            probes.v21_potentials = false;
        } else if (arg == "--v21-potentials-dynamic") {
            probes.v21_potentials_dynamic = true;
        } else if (arg == "--no-v21-potentials-dynamic") {
            probes.v21_potentials_dynamic = false;
        } else if (arg == "--v21-utraps") {
            probes.v21_utraps = true;
        } else if (arg == "--no-v21-utraps") {
            probes.v21_utraps = false;
        } else if (arg == "--no-v21-decoupled") {
            probes.v21_decoupled = false;
        } else if (arg == "--v21-decoupled-fork-lm") {
            probes.v21_decoupled_fork_lm = true;
        } else if (arg == "--no-v21-decoupled-fork-lm") {
            probes.v21_decoupled_fork_lm = false;
        } else if (arg == "--no-v21-lifted") {
            probes.v21_lifted = false;
        } else if (arg == "--no-v22-hygiene") {
            probes.v22_hygiene = false;
        } else if (arg == "--no-v22-bwd-prune") {
            probes.v22_bwd_prune = false;
        } else if (arg == "--no-v22-lifted") {
            probes.v22_lifted = false;
        } else if (arg == "--no-v22-potentials") {
            probes.v22_potentials = false;
        } else if (arg == "--no-v22-decoupled") {
            probes.v22_decoupled = false;
        } else if (arg == "--v22-axioms") {
            probes.v22_axioms = true;
        } else if (arg == "--no-v22-axioms") {
            probes.v22_axioms = false;
        } else if (arg == "--no-v22-portfolio") {
            probes.v22_portfolio = false;
        } else if (arg == "--no-v23-potentials") {
            probes.v23_potentials = false;
        } else if (arg == "--no-v23-oneshot") {
            probes.v23_oneshot = false;
        } else if (arg == "--v23-axioms") {
            probes.v23_axioms = true;
        } else if (arg == "--no-v23-axioms") {
            probes.v23_axioms = false;
        } else if (arg == "--v23-rpg-dom") {
            probes.v23_rpg_dom = true;
        } else if (arg == "--no-v23-rpg-dom") {
            probes.v23_rpg_dom = false;
        } else if (arg == "--no-v23-goal-order") {
            probes.v23_goal_order = false;
        } else if (arg == "--no-v23-bfws-rb-dec") {
            probes.v23_bfws_rb_dec = false;
        } else if (arg == "--no-v23-hygiene") {
            probes.v23_hygiene = false;
        } else if (arg == "--v24-axioms") {
            probes.v24_axioms = true;
        } else if (arg == "--no-v24-axioms") {
            probes.v24_axioms = false;
        } else if (arg == "--v24-chains-rpg") {
            probes.v24_chains_rpg = true;
        } else if (arg == "--no-v24-chains-rpg") {
            probes.v24_chains_rpg = false;
        } else if (arg == "--v24-rb-ce") {
            probes.v24_rb_ce = true;
        } else if (arg == "--no-v24-rb-ce") {
            probes.v24_rb_ce = false;
        } else if (arg == "--v24-deadends") {
            probes.v24_deadends = true;
        } else if (arg == "--no-v24-deadends") {
            probes.v24_deadends = false;
        } else if (arg == "--v24-agenda-lifted") {
            probes.v24_agenda_lifted = true;
        } else if (arg == "--no-v24-agenda-lifted") {
            probes.v24_agenda_lifted = false;
        } else if (arg == "--v24-portfolio") {
            probes.v24_portfolio = true;
        } else if (arg == "--no-v24-portfolio") {
            probes.v24_portfolio = false;
        } else if (arg == "--v25-axioms-mem") {
            probes.v25_axioms_mem = true;
        } else if (arg == "--no-v25-axioms-mem") {
            probes.v25_axioms_mem = false;
        } else if (arg == "--v25-bfws-portfolio") {
            probes.v25_bfws_portfolio = true;
        } else if (arg == "--no-v25-bfws-portfolio") {
            probes.v25_bfws_portfolio = false;
        } else if (arg == "--v25-rb-ce") {
            probes.v25_rb_ce = true;
        } else if (arg == "--no-v25-rb-ce") {
            probes.v25_rb_ce = false;
        } else if (arg == "--v25-deadends") {
            probes.v25_deadends = true;
        } else if (arg == "--no-v25-deadends") {
            probes.v25_deadends = false;
        } else if (arg == "--v25-lifted-ground") {
            probes.v25_lifted_ground = true;
        } else if (arg == "--no-v25-lifted-ground") {
            probes.v25_lifted_ground = false;
        } else if (arg == "--v26-ground-split") {
            probes.v26_ground_split = true;
        } else if (arg == "--no-v26-ground-split") {
            probes.v26_ground_split = false;
        } else if (arg == "--v26-por-mem") {
            probes.v26_por_mem = true;
        } else if (arg == "--no-v26-por-mem") {
            probes.v26_por_mem = false;
        } else if (arg == "--v26-lifted-delta") {
            probes.v26_lifted_delta = true;
        } else if (arg == "--no-v26-lifted-delta") {
            probes.v26_lifted_delta = false;
        } else if (arg == "--v26-budget-inv") {
            probes.v26_budget_inv = true;
        } else if (arg == "--no-v26-budget-inv") {
            probes.v26_budget_inv = false;
        } else if (arg == "--v26-heur-deadends") {
            probes.v26_heur_deadends = true;
        } else if (arg == "--no-v26-heur-deadends") {
            probes.v26_heur_deadends = false;
        } else if (arg == "--v27-portfolio") {
            probes.v27_portfolio = true;
        } else if (arg == "--no-v27-portfolio") {
            probes.v27_portfolio = false;
        } else if (arg == "--v27-mem-nov") {
            probes.v27_mem_nov = true;
        } else if (arg == "--no-v27-mem-nov") {
            probes.v27_mem_nov = false;
        } else if (arg == "--v27-lifted") {
            probes.v27_lifted = true;
        } else if (arg == "--no-v27-lifted") {
            probes.v27_lifted = false;
        } else if (arg == "--v27-heur-deadends") {
            probes.v27_heur_deadends = true;
        } else if (arg == "--no-v27-heur-deadends") {
            probes.v27_heur_deadends = false;
        } else if (arg == "--v28-agenda-wave") {
            probes.v28_agenda_wave = true;
        } else if (arg == "--no-v28-agenda-wave") {
            probes.v28_agenda_wave = false;
        } else if (arg == "--v28-split-ground") {
            probes.v28_split_ground = true;
        } else if (arg == "--no-v28-split-ground") {
            probes.v28_split_ground = false;
        } else if (arg == "--v28-pot-flow") {
            probes.v28_pot_flow = true;
        } else if (arg == "--no-v28-pot-flow") {
            probes.v28_pot_flow = false;
        } else if (arg == "--v28-plateau-mem") {
            probes.v28_plateau_mem = true;
        } else if (arg == "--no-v28-plateau-mem") {
            probes.v28_plateau_mem = false;
        } else if (arg == "--v28-lifted-sym") {
            probes.v28_lifted_sym = true;
        } else if (arg == "--no-v28-lifted-sym") {
            probes.v28_lifted_sym = false;
        } else if (arg == "--v29-agenda-graph") {
            probes.v29_agenda_graph = true;
        } else if (arg == "--no-v29-agenda-graph") {
            probes.v29_agenda_graph = false;
        } else if (arg == "--v29-decoupled-rev") {
            probes.v29_decoupled_rev = true;
        } else if (arg == "--no-v29-decoupled-rev") {
            probes.v29_decoupled_rev = false;
        } else if (arg == "--v29-pot-cover") {
            probes.v29_pot_cover = true;
        } else if (arg == "--no-v29-pot-cover") {
            probes.v29_pot_cover = false;
        } else if (arg == "--v29-search-sched") {
            probes.v29_search_sched = true;
        } else if (arg == "--no-v29-search-sched") {
            probes.v29_search_sched = false;
        } else if (arg == "--v29-lifted-sym") {
            probes.v29_lifted_sym = true;
        } else if (arg == "--no-v29-lifted-sym") {
            probes.v29_lifted_sym = false;
        } else if (arg == "--v30-ground-h2") {
            probes.v30_ground_h2 = true;
        } else if (arg == "--no-v30-ground-h2") {
            probes.v30_ground_h2 = false;
        } else if (arg == "--v30-pot-cover") {
            probes.v30_pot_cover = true;
        } else if (arg == "--no-v30-pot-cover") {
            probes.v30_pot_cover = false;
        } else if (arg == "--v30-lifted-graph") {
            probes.v30_lifted_graph = true;
        } else if (arg == "--no-v30-lifted-graph") {
            probes.v30_lifted_graph = false;
        } else if (arg == "--v30-agenda-tier") {
            probes.v30_agenda_tier = true;
        } else if (arg == "--no-v30-agenda-tier") {
            probes.v30_agenda_tier = false;
        } else if (arg == "--v30-bfws-sched") {
            probes.v30_bfws_sched = true;
        } else if (arg == "--no-v30-bfws-sched") {
            probes.v30_bfws_sched = false;
        } else if (arg == "--discard-frontier") {
            retain_frontier = false;
        } else if (arg == "--fixed-probes") {
            probes.adaptive = probes.diversify = false;
        } else if (arg == "--no-diversification") {
            probes.diversify = false;
        } else if (arg == "--trace-search") {
            probes.trace = true;
        } else if (arg == "--domain" && i + 1 < argc) {
            domain_path = argv[++i];
        } else if (arg == "--problem" && i + 1 < argc) {
            problem_path = argv[++i];
        } else if (arg == "--plan" && i + 1 < argc) {
            plan_path = argv[++i];
        } else if (arg == "--time-limit" && i + 1 < argc) {
            try {
                time_limit_sec = std::stod(argv[++i]);
                if (time_limit_sec < 0.0 || std::isnan(time_limit_sec)) {
                    throw std::runtime_error("negative or NaN");
                }
            } catch (...) {
                std::cerr << "Error: invalid --time-limit value\n";
                return 20;
            }
        } else if (arg == "--memory-limit" && i + 1 < argc) {
            try {
                long long mb = std::stoll(argv[++i]);
                if (mb < 0) throw std::runtime_error("negative");
                memory_limit_mb = static_cast<std::size_t>(mb);
            } catch (...) {
                std::cerr << "Error: invalid --memory-limit value\n";
                return 20;
            }
        } else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "Error: unknown or incomplete option '" << arg << "'\n";
            print_usage(argv[0]);
            return 20;
        } else {
            positional.push_back(arg);
        }
    }

    if (domain_path.empty() && positional.size() >= 1) domain_path = positional[0];
    if (problem_path.empty() && positional.size() >= 2) problem_path = positional[1];
    if (plan_path.empty() && positional.size() >= 3) plan_path = positional[2];

    if (domain_path.empty() || problem_path.empty() || (!parse_only && plan_path.empty())) {
        print_usage(argv[0]);
        return 20;
    }

    autoplan::ResourceGuard guard(time_limit_sec, memory_limit_mb);
    try {
        if (!parse_only) {
            guard.apply_os_memory_limit();
            guard.check_periodic(true);
        }
    } catch (const autoplan::ResourceLimitException& e) {
        std::cerr << "Resource limit reached: " << e.what() << " (" << guard.elapsed_sec() << "s)\n";
        return 11;
    }

    autoplan::DomainAST domain;
    autoplan::ProblemAST problem;
    try {
        domain = autoplan::parse_domain_file(domain_path);
        problem = autoplan::parse_problem_file(problem_path);
        autoplan::validate_semantics(domain, problem);
        if (!parse_only) {
            guard.check_periodic(true, true);
        }
    } catch (const autoplan::ResourceLimitException& e) {
        std::cerr << "Resource limit reached: " << e.what() << " (" << guard.elapsed_sec() << "s)\n";
        return 11;
    } catch (const std::bad_alloc&) {
        std::cerr << "Out of memory during parsing (std::bad_alloc)\n";
        return 11;
    } catch (const autoplan::ParseError& e) {
        std::cerr << "Parse error: " << e.what() << "\n";
        return 20;
    } catch (const std::exception& e) {
        std::cerr << "Error during parsing: " << e.what() << "\n";
        return 20;
    }

    if (parse_only) {
        return 0;
    }

    const bool lifted_ok = !disable_lifted && autoplan::is_lifted_eligible(domain, problem);
    const bool lifted_strips_ok = lifted_ok && autoplan::is_lifted_strips_eligible(domain, problem);
    autoplan::LiftedOptions lifted_opts;
    lifted_opts.run_agenda = probes.agenda;
    lifted_opts.run_gbfs = true;
    lifted_opts.type_based = probes.type_based;
    lifted_opts.lookahead = probes.lookahead;
    lifted_opts.lifted_bfws = probes.lifted_bfws;
    lifted_opts.trace = probes.trace;
    lifted_opts.v21_fixes = probes.v21_lifted;
    lifted_opts.v22_fixes = probes.v22_lifted;
    lifted_opts.v23_fixes = probes.v23_hygiene;
    lifted_opts.v23_goal_order = probes.v23_goal_order;
    lifted_opts.v24_lifted = probes.v24_agenda_lifted;
    lifted_opts.v25_lifted = probes.v25_lifted_ground;
    lifted_opts.v26_lifted = probes.v26_lifted_delta;
    lifted_opts.v27_lifted = probes.v27_lifted;
    lifted_opts.v28_lifted = probes.v28_lifted_sym;
    lifted_opts.v29_lifted = probes.v29_lifted_sym;
    lifted_opts.v30_lifted = probes.v30_lifted_graph;

    try {
        if (lifted_only) {
            if (!autoplan::is_lifted_eligible(domain, problem)) {
                std::cerr << "Task is not eligible for lifted planning\n";
                return 21;
            }
            auto result = autoplan::run_lifted(domain, problem, guard, lifted_opts);
            return emit_result(result, plan_path, guard);
        }

        autoplan::Task task;
        autoplan::SplitActionPlanMap split_map;
        autoplan::SplitActionPlanMap* split_ptr =
            probes.v25_lifted_ground ? &split_map : nullptr;
        bool grounded = false;
        bool from_ground_escalation = false;
        try {
            if (lifted_strips_ok) {
                double g_limit = time_limit_sec;
                if (time_limit_sec >= 8.0) {
                    const double rem = std::max(0.5, time_limit_sec - guard.elapsed_sec());
                    g_limit = std::min(ground_time_cap, rem * 0.25);
                } else if (time_limit_sec < 0.0) {
                    g_limit = ground_time_cap;
                }
                std::size_t effective_ground_op_cap = ground_op_cap;
                std::size_t strips_mem_cap = memory_limit_mb;
                if (probes.v30_bfws_sched && !user_set_ground_op_cap &&
                    domain.actions.size() > 256ULL) {
                    effective_ground_op_cap = std::max<std::size_t>(ground_op_cap, 1500000ULL);
                    if (memory_limit_mb > 0) {
                        strips_mem_cap = std::min<std::size_t>(
                            memory_limit_mb,
                            std::max<std::size_t>(1024ULL, (memory_limit_mb * 55ULL) / 100ULL));
                    }
                }
                autoplan::ResourceGuard g_guard(g_limit, strips_mem_cap, 1000000,
                                                effective_ground_op_cap, 4000000);
                task = autoplan::ground_task(domain, problem, g_guard, probes.v21_lifted,
                                             probes.v22_bwd_prune, probes.v23_hygiene,
                                             probes.v24_axioms, probes.v24_chains_rpg,
                                             probes.v25_lifted_ground, split_ptr,
                                             probes.v26_ground_split,
                                             probes.v28_split_ground,
                                             probes.v29_pot_cover,
                                             probes.v30_ground_h2);
            } else if (lifted_ok) {
                // ADL tasks (conditional effects / universal preconditions / DNF Or):
                // give the grounder full standard operator/CE capacity so groundable ADL
                // tasks stay grounded; fall back to Lifted ADL only when grounding
                // genuinely exceeds the full limits or time/memory budget.
                double g_limit = time_limit_sec;
                std::size_t adl_mem_cap = memory_limit_mb;
                std::size_t adl_op_cap = 2000000ULL;
                if (probes.v28_split_ground && probes.v27_lifted) {
                    const std::size_t adl_mem_pct = probes.v29_search_sched ? 60ULL : 55ULL;
                    if (memory_limit_mb > 0) {
                        adl_mem_cap = std::min<std::size_t>(
                            memory_limit_mb,
                            std::max<std::size_t>(1024ULL, (memory_limit_mb * adl_mem_pct) / 100ULL));
                    }
                    if (time_limit_sec >= 12.0) {
                        const double rem = std::max(0.5, time_limit_sec - guard.elapsed_sec());
                        g_limit = (time_limit_sec <= 120.0)
                                      ? std::min(10.0, rem * 0.25)
                                      : std::min(14.0, rem * 0.25);
                    } else if (time_limit_sec < 0.0) {
                        g_limit = 10.0;
                    }
                    adl_op_cap = probes.v29_search_sched ? 2000000ULL : 1200000ULL;
                } else if (probes.v27_lifted) {
                    if (memory_limit_mb > 0) {
                        adl_mem_cap = std::min<std::size_t>(
                            memory_limit_mb,
                            std::max<std::size_t>(1024ULL, (memory_limit_mb * 65ULL) / 100ULL));
                    }
                    if (time_limit_sec >= 12.0) {
                        const double rem = std::max(0.5, time_limit_sec - guard.elapsed_sec());
                        g_limit = (time_limit_sec <= 120.0)
                                      ? std::min(std::max(16.0, ground_time_cap), rem * 0.40)
                                      : std::min(std::max(24.0, ground_time_cap), rem * 0.40);
                    } else if (time_limit_sec < 0.0) {
                        g_limit = std::max(16.0, ground_time_cap);
                    }
                } else {
                    if (time_limit_sec >= 12.0) {
                        const double rem = std::max(0.5, time_limit_sec - guard.elapsed_sec());
                        g_limit = std::min(std::max(24.0, ground_time_cap), rem * 0.50);
                    } else if (time_limit_sec < 0.0) {
                        g_limit = std::max(24.0, ground_time_cap);
                    }
                }
                autoplan::ResourceGuard g_guard(g_limit, adl_mem_cap, 1000000, adl_op_cap, 4000000);
                task = autoplan::ground_task(domain, problem, g_guard, probes.v21_lifted,
                                             probes.v22_bwd_prune, probes.v23_hygiene,
                                             probes.v24_axioms, probes.v24_chains_rpg,
                                             probes.v25_lifted_ground, split_ptr,
                                             probes.v26_ground_split,
                                             probes.v28_split_ground,
                                             probes.v29_pot_cover,
                                             probes.v30_ground_h2);
            } else {
                task = autoplan::ground_task(domain, problem, guard, probes.v21_lifted,
                                             probes.v22_bwd_prune, probes.v23_hygiene,
                                             probes.v24_axioms, probes.v24_chains_rpg,
                                             probes.v25_lifted_ground, split_ptr,
                                             probes.v26_ground_split,
                                             probes.v28_split_ground,
                                             probes.v29_pot_cover,
                                             probes.v30_ground_h2);
            }
            grounded = true;
        } catch (const autoplan::ResourceLimitException& e) {
            if (!lifted_ok) throw;
            split_map.entries.clear();
            guard.check_periodic(true, true);
            if (probes.trace) {
                std::cerr << "Grounding stopped (" << e.what() << ") at "
                          << guard.elapsed_sec() << "s; falling back to lifted planner\n";
            }
        } catch (const std::bad_alloc&) {
            if (!lifted_ok) throw;
            split_map.entries.clear();
            guard.check_periodic(true, true);
            if (probes.trace) {
                std::cerr << "Grounding OOM at " << guard.elapsed_sec()
                          << "s; falling back to lifted planner\n";
            }
        }

        if (!grounded) {
            {
                autoplan::Task empty_task;
                std::swap(task, empty_task);
            }
            split_map.entries.clear();
#if defined(__GLIBC__)
            if (probes.v21_lifted) {
                malloc_trim(0);
            }
#endif
            if (probes.v27_lifted && probes.v27_portfolio &&
                (lifted_strips_ok || (probes.v29_search_sched && lifted_ok)) &&
                time_limit_sec >= 180.0) {
                bool retry_gnd = false;
                lifted_opts.allow_grounding_retry = true;
                lifted_opts.out_retry_grounding = &retry_gnd;
                auto result = autoplan::run_lifted(domain, problem, guard, lifted_opts);
                lifted_opts.allow_grounding_retry = false;
                lifted_opts.out_retry_grounding = nullptr;

                if (result.status == autoplan::SearchStatus::ResourceLimit && retry_gnd) {
                    const double rem = time_limit_sec - guard.elapsed_sec();
                    if (rem >= 60.0) {
                        const double g_limit = std::min(45.0, rem * 0.15);
                        const std::size_t esc_mem_pct =
                            (probes.v30_bfws_sched && !lifted_strips_ok) ? 50ULL : 65ULL;
                        const std::size_t esc_mem_cap =
                            (memory_limit_mb > 0)
                                ? std::max<std::size_t>(1ULL, (memory_limit_mb * esc_mem_pct) / 100ULL)
                                : 0ULL;
                        if (probes.trace) {
                            std::cerr << "Escalated STRIPS grounding retry at "
                                      << guard.elapsed_sec() << "s (limit=" << g_limit
                                      << "s, mem_cap=" << esc_mem_cap << "MiB)\n";
                        }
                        try {
                            split_map.entries.clear();
                            autoplan::ResourceGuard g_guard(g_limit, esc_mem_cap,
                                                            3000000, 3000000, 6000000);
                            task = autoplan::ground_task(domain, problem, g_guard, probes.v21_lifted,
                                                         probes.v22_bwd_prune, probes.v23_hygiene,
                                                         probes.v24_axioms, probes.v24_chains_rpg,
                                                         probes.v25_lifted_ground, split_ptr,
                                                         probes.v26_ground_split,
                                                         probes.v28_split_ground,
                                                         probes.v29_pot_cover,
                                                         probes.v30_ground_h2);
                            if (probes.v30_bfws_sched && !lifted_strips_ok && memory_limit_mb > 0 &&
                                (guard.current_rss_bytes() >
                                     (memory_limit_mb * 1024ULL * 1024ULL * 55ULL) / 100ULL ||
                                 (task.num_facts >= 100000 &&
                                  task.operators.size() >= 2000000ULL))) {
                                if (probes.trace) {
                                    std::cerr << "Escalated ADL grounding rejected due to RSS/size ceiling at "
                                              << guard.elapsed_sec() << "s (facts=" << task.num_facts
                                              << " ops=" << task.operators.size()
                                              << " rss=" << (guard.current_rss_bytes() >> 20)
                                              << "MiB); resuming lifted planner\n";
                                }
                                autoplan::Task empty_task;
                                std::swap(task, empty_task);
                                split_map.entries.clear();
#if defined(__GLIBC__)
                                malloc_trim(0);
#endif
                                grounded = false;
                                from_ground_escalation = false;
                            } else {
                                grounded = true;
                                from_ground_escalation = true;
                            }
                        } catch (const autoplan::ResourceLimitException& e) {
                            split_map.entries.clear();
                            guard.check_periodic(true, true);
                            if (probes.trace) {
                                std::cerr << "Escalated grounding stopped (" << e.what() << ") at "
                                          << guard.elapsed_sec() << "s; resuming lifted planner\n";
                            }
                        } catch (const std::bad_alloc&) {
                            split_map.entries.clear();
                            guard.check_periodic(true, true);
                            if (probes.trace) {
                                std::cerr << "Escalated grounding OOM at " << guard.elapsed_sec()
                                          << "s; resuming lifted planner\n";
                            }
                        }
                    }
                    if (!grounded) {
                        {
                            autoplan::Task empty_task;
                            std::swap(task, empty_task);
                        }
                        split_map.entries.clear();
#if defined(__GLIBC__)
                        malloc_trim(0);
#endif
                        lifted_opts.skip_initial_phases = true;
                        result = autoplan::run_lifted(domain, problem, guard, lifted_opts);
                        return emit_result(result, plan_path, guard);
                    }
                }
                if (!grounded) {
                    return emit_result(result, plan_path, guard);
                }
            } else {
                auto result = autoplan::run_lifted(domain, problem, guard, lifted_opts);
                return emit_result(result, plan_path, guard);
            }
        }

        const double ground_done_sec = guard.elapsed_sec();
        std::cout << "Grounded: " << task.num_facts << " facts, "
                  << task.operators.size() << " operators ("
                  << ground_done_sec << "s)\n";

        // Run grounded agenda first (handles medium/large grounded tasks in milliseconds and
        // immediately skips when memory exceeds 128 MiB). Only if grounded agenda fails on a
        // huge grounded task, try bounded lifted agenda before heavy FDR/landmark GBFS.
        if (probes.agenda) {
            autoplan::SearchResult ag_res;
            if (!task.has_axioms() && task.is_goal(task.initial_state)) {
                ag_res.status = autoplan::SearchStatus::Solved;
                ag_res.plan_cost = 0.0;
                return emit_result(ag_res, plan_path, guard);
            }
            if (autoplan::try_agenda(task, guard, ag_res, probes.v23_goal_order,
                                     probes.v24_agenda_lifted, probes.v26_budget_inv,
                                     probes.v27_heur_deadends, probes.v28_agenda_wave,
                                     probes.v29_agenda_graph, probes.v30_agenda_tier)) {
                if (autoplan::verify_grounded_plan(task, ag_res)) {
                    if (!split_map.active() || autoplan::desugar_split_plan(split_map, ag_res.plan)) {
                        return emit_result(ag_res, plan_path, guard);
                    }
                    if (probes.trace) {
                        std::cerr << "Warning: grounded agenda split plan failed desugaring; falling back to search\n";
                    }
                } else if (probes.trace) {
                    std::cerr << "Warning: grounded agenda plan failed concrete verification; falling back to search\n";
                }
            }
            std::size_t total_ces = 0;
            if (probes.v25_lifted_ground && lifted_ok) {
                for (const auto& op : task.operators) {
                    total_ces += op.cond_effects.size();
                }
            }
            const bool legacy_post_ground_lifted_ok =
                (lifted_strips_ok ||
                 (probes.v24_agenda_lifted && lifted_ok &&
                  task.operators.size() >= 1000000ULL && !task.has_conditional_effects())) &&
                (task.operators.size() >= 250000ULL || task.num_facts >= 50000);
            const bool v25_post_ground_lifted_ok =
                probes.v25_lifted_ground && lifted_ok &&
                (task.operators.size() + total_ces >= 100000ULL ||
                 task.num_facts >= 50000 ||
                 (probes.v26_ground_split && split_map.active()));
            bool skip_many_low_arity_lifted_agenda = false;
            if (probes.v28_split_ground && domain.actions.size() > 256ULL) {
                std::size_t max_arity = 0;
                for (const auto& act : domain.actions) {
                    max_arity = std::max(max_arity, act.params.size());
                }
                if (max_arity <= 3ULL) {
                    skip_many_low_arity_lifted_agenda = true;
                }
            }
            const bool v30_carrier_counter_post_ground =
                probes.v30_lifted_graph && probes.v30_bfws_sched &&
                !from_ground_escalation && !skip_many_low_arity_lifted_agenda &&
                lifted_strips_ok && task.operators.size() < 100000ULL &&
                autoplan::has_lifted_carrier_counter_structure(domain, problem);
            if (!from_ground_escalation && !skip_many_low_arity_lifted_agenda &&
                (legacy_post_ground_lifted_ok || v25_post_ground_lifted_ok ||
                 v30_carrier_counter_post_ground)) {
                autoplan::SearchResult lifted_res;
                const double now = guard.elapsed_sec();
                const double rem = (time_limit_sec > 0.0) ? (time_limit_sec - now) : 60.0;
                const bool fast_ground_medium =
                    probes.v26_budget_inv &&
                    !split_map.active() &&
                    ground_done_sec < 1.0 &&
                    task.operators.size() < 200000ULL;
                const bool base_skip_fast_medium =
                    probes.v29_search_sched && fast_ground_medium &&
                    ground_done_sec < 0.5 && task.operators.size() < 100000ULL;
                const bool v30_carrier_tight =
                    v30_carrier_counter_post_ground &&
                    (!(legacy_post_ground_lifted_ok || v25_post_ground_lifted_ok) ||
                     base_skip_fast_medium);
                const double budget =
                    v30_carrier_tight
                        ? std::min(1.2, rem * 0.10)
                        : ((probes.v26_ground_split && split_map.active())
                               ? std::min(28.0, rem * 0.48)
                               : (fast_ground_medium
                                      ? std::min(4.0, rem * 0.10)
                                      : (probes.v22_lifted
                                             ? std::min(16.0, rem * 0.30)
                                             : std::min(6.0, rem * 0.15))));
                const double stall_cap =
                    v30_carrier_tight
                        ? 0.6
                        : (fast_ground_medium
                               ? 1.0
                               : (probes.v25_lifted_ground
                                      ? 2.0
                                      : ((probes.v24_agenda_lifted || probes.v22_lifted) ? 2.5 : 0.0)));
                const double hard_budget =
                    v30_carrier_tight
                        ? std::max(budget, std::min(2.0, rem * 0.15))
                        : (probes.v27_lifted
                               ? std::max(
                                     budget,
                                     fast_ground_medium
                                         ? std::min(10.0, rem * 0.25)
                                         : ((rem > 120.0) ? std::min(75.0, rem * 0.20)
                                                          : std::min(30.0, rem * 0.42)))
                               : 0.0);
                const bool skip_fast_medium_lifted_agenda =
                    base_skip_fast_medium && !v30_carrier_counter_post_ground;
                if (!skip_fast_medium_lifted_agenda && budget > 0.2 &&
                    autoplan::try_lifted_agenda(domain, problem, guard, budget, lifted_res,
                                                probes.trace, probes.v21_lifted,
                                                probes.v22_lifted, stall_cap,
                                                probes.v23_hygiene, probes.v23_goal_order,
                                                probes.v24_agenda_lifted,
                                                probes.v25_lifted_ground,
                                                probes.v26_lifted_delta,
                                                probes.v27_lifted,
                                                hard_budget,
                                                probes.v28_lifted_sym,
                                                probes.v29_lifted_sym,
                                                (probes.v29_search_sched && fast_ground_medium) ||
                                                    v30_carrier_tight,
                                                probes.v30_lifted_graph)) {
                    return emit_result(lifted_res, plan_path, guard);
                }
            }
            probes.agenda = false;
        }

        autoplan::SearchResult result = autoplan::run_gbfs(
            task, guard, allow_restarts, retain_frontier, probes);
        if (result.status == autoplan::SearchStatus::Solved) {
            if (!autoplan::verify_grounded_plan(task, result)) {
                std::cerr << "Internal error: grounded plan failed concrete verification (phase="
                          << result.phase << ")\n";
                return 22;
            }
            if (split_map.active() && !autoplan::desugar_split_plan(split_map, result.plan)) {
                std::cerr << "Internal error: grounded split plan failed desugaring (phase="
                          << result.phase << ")\n";
                return 22;
            }
        }
        return emit_result(result, plan_path, guard);
    } catch (const autoplan::UnsupportedFeatureException& e) {
        std::cerr << "Unsupported feature: " << e.what() << "\n";
        return 21;
    } catch (const autoplan::ResourceLimitException& e) {
        std::cerr << "Resource limit reached: " << e.what() << " (" << guard.elapsed_sec() << "s)\n";
        return 11;
    } catch (const std::bad_alloc&) {
        std::cerr << "Out of memory (std::bad_alloc)\n";
        return 11;
    } catch (const autoplan::ParseError& e) {
        std::cerr << "Semantic error: " << e.what() << "\n";
        return 20;
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << "\n";
        return 20;
    }
}
