#include "fixture_memory.hpp"
#include "lifted.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace autoplan::detail {
bool v30_test_compile_inspect(const DomainAST& domain,
                              const ProblemAST& problem,
                              ResourceGuard& guard,
                              bool v30_lifted,
                              int& out_acyclic_chains,
                              int& out_coloc_guards,
                              int& out_carrier_infos,
                              int& out_refillable_cnt_sgs,
                              int& out_non_refillable_cnt_sgs,
                              int& out_counter_supply_preds);

SearchResult v30_test_bfws_burst(const DomainAST& domain,
                                 const ProblemAST& problem,
                                 ResourceGuard& guard,
                                 bool v30_lifted,
                                 double budget_sec,
                                 std::size_t max_expansions);

bool v30_test_coloc_dead_end_step(const DomainAST& domain,
                                  const ProblemAST& problem,
                                  ResourceGuard& guard,
                                  const std::string& action_name,
                                  const std::vector<std::string>& arg_names,
                                  int& out_coloc_guards,
                                  int& out_enabler_preds,
                                  int& out_goal_enabler_reqs,
                                  bool& out_is_dead_end);

std::size_t v30_test_trim_undo_log(std::vector<int>& undo_log,
                                   std::vector<std::size_t>& commit_marks,
                                   bool txn_active,
                                   std::size_t& txn_undo_mark,
                                   int& active_commit_goal,
                                   std::size_t& active_commit_undo_mark,
                                   int goal_backtracks,
                                   int max_goal_backtracks,
                                   std::size_t max_undo_log);

bool v30_test_compile_inspect_fpg(const DomainAST& domain,
                                  const ProblemAST& problem,
                                  ResourceGuard& guard,
                                  bool v30_lifted,
                                  bool fast_post_ground,
                                  int& out_max_diam,
                                  int& out_refillable_cnt_sgs,
                                  int& out_non_refillable_cnt_sgs,
                                  int& out_counter_supply_preds);
} // namespace autoplan::detail

using namespace autoplan;

namespace {

void require(bool cond, const char* msg, int line) {
    if (!cond) {
        std::cerr << "FAIL at line " << line << ": " << msg << "\n";
        std::exit(1);
    }
}
#define REQ(cond, msg) require((cond), (msg), __LINE__)

// Independent STRIPS plan validator directly against the parsed DomainAST / ProblemAST.
std::string atom_to_str(const std::string& pred, const std::vector<std::string>& args) {
    std::string s = pred;
    for (const auto& a : args) {
        s.push_back(' ');
        s += a;
    }
    return s;
}

bool verify_plan_independent(const DomainAST& dom,
                             const ProblemAST& prob,
                             const std::vector<std::string>& plan) {
    std::unordered_set<std::string> state;
    for (const auto& a : prob.init_pos_atoms) {
        std::vector<std::string> args;
        for (const auto& t : a.args) args.push_back(t.name);
        state.insert(atom_to_str(a.predicate, args));
    }

    auto eval_formula = [&](auto&& self, const Formula* f,
                            const std::unordered_map<std::string, std::string>& subst) -> bool {
        if (!f) return true;
        auto resolve = [&](const Term& t) -> std::string {
            if (!t.is_var) return t.name;
            auto it = subst.find(t.name);
            return (it != subst.end()) ? it->second : t.name;
        };
        switch (f->kind) {
            case Formula::Kind::True:
                return true;
            case Formula::Kind::False:
                return false;
            case Formula::Kind::Atom: {
                std::vector<std::string> args;
                for (const auto& t : f->atom.args) args.push_back(resolve(t));
                return state.contains(atom_to_str(f->atom.predicate, args));
            }
            case Formula::Kind::Equals:
                return resolve(f->eq_lhs) == resolve(f->eq_rhs);
            case Formula::Kind::Not:
                return !self(self, f->children[0].get(), subst);
            case Formula::Kind::And:
                for (const auto& ch : f->children) {
                    if (!self(self, ch.get(), subst)) return false;
                }
                return true;
            default:
                return false;
        }
    };

    auto collect_eff = [&](auto&& self, const Effect* e,
                           const std::unordered_map<std::string, std::string>& subst,
                           std::vector<std::string>& adds,
                           std::vector<std::string>& dels) -> void {
        if (!e) return;
        auto resolve = [&](const Term& t) -> std::string {
            if (!t.is_var) return t.name;
            auto it = subst.find(t.name);
            return (it != subst.end()) ? it->second : t.name;
        };
        if (e->kind == Effect::Kind::Atom) {
            std::vector<std::string> args;
            for (const auto& t : e->atom.args) args.push_back(resolve(t));
            adds.push_back(atom_to_str(e->atom.predicate, args));
        } else if (e->kind == Effect::Kind::NotAtom) {
            std::vector<std::string> args;
            for (const auto& t : e->atom.args) args.push_back(resolve(t));
            dels.push_back(atom_to_str(e->atom.predicate, args));
        } else if (e->kind == Effect::Kind::And) {
            for (const auto& ch : e->children) self(self, ch.get(), subst, adds, dels);
        }
    };

    for (const auto& step : plan) {
        std::string trimmed = step;
        if (!trimmed.empty() && trimmed.front() == '(') trimmed.erase(trimmed.begin());
        if (!trimmed.empty() && trimmed.back() == ')') trimmed.pop_back();
        std::istringstream iss(trimmed);
        std::string aname;
        iss >> aname;
        std::vector<std::string> args;
        std::string tok;
        while (iss >> tok) args.push_back(tok);

        const ActionDecl* matched = nullptr;
        for (const auto& act : dom.actions) {
            if (act.name == aname && act.params.size() == args.size()) {
                matched = &act;
                break;
            }
        }
        if (!matched) {
            std::cerr << "Validator: unknown action " << step << "\n";
            return false;
        }
        std::unordered_map<std::string, std::string> subst;
        for (std::size_t i = 0; i < args.size(); ++i) {
            subst[matched->params[i].name] = args[i];
        }
        if (!eval_formula(eval_formula, matched->precondition.get(), subst)) {
            std::cerr << "Validator: precondition failed for " << step << "\n";
            return false;
        }
        std::vector<std::string> adds, dels;
        collect_eff(collect_eff, matched->effect.get(), subst, adds, dels);
        for (const auto& d : dels) state.erase(d);
        for (const auto& a : adds) state.insert(a);
    }

    std::unordered_map<std::string, std::string> empty_subst;
    return eval_formula(eval_formula, prob.goal.get(), empty_subst);
}

// ============================================================================
// 1. Branch 1A: Lifted Consumptive Non-Articulation Serialization
// ============================================================================
void test_branch_1a_guarded_depot_serialization() {
    const std::string dom_str = R"(
        (define (domain synth-guarded-vault)
          (:requirements :strips :typing)
          (:types bot box zone node - object
                  cell hub - node
                  vault dock - zone)
          (:predicates
            (vacant ?c - cell)
            (part-of ?x - (either cell box) ?z - zone)
            (idle ?b - bot)
            (carrying ?b - bot ?x - box)
            (bot-at ?b - bot ?n - node)
            (resting ?x - box ?c - cell)
            (link ?n1 ?n2 - node))
          (:action grab
            :parameters (?b - bot ?x - box ?c - cell ?n - node ?z - zone)
            :precondition (and (link ?c ?n) (bot-at ?b ?n) (idle ?b)
                               (resting ?x ?c) (part-of ?c ?z))
            :effect (and (not (resting ?x ?c)) (vacant ?c)
                         (not (idle ?b)) (carrying ?b ?x) (not (part-of ?x ?z))))
          (:action place
            :parameters (?b - bot ?x - box ?c - cell ?n - node ?z - zone)
            :precondition (and (link ?c ?n) (bot-at ?b ?n) (carrying ?b ?x)
                               (vacant ?c) (part-of ?c ?z))
            :effect (and (not (carrying ?b ?x)) (idle ?b)
                         (not (vacant ?c)) (resting ?x ?c) (part-of ?x ?z)))
          (:action step
            :parameters (?b - bot ?u ?v - cell)
            :precondition (and (bot-at ?b ?u) (vacant ?v) (link ?u ?v))
            :effect (and (not (bot-at ?b ?u)) (bot-at ?b ?v)
                         (not (vacant ?v)) (vacant ?u)))
          (:action leave
            :parameters (?b - bot ?u - cell ?t - hub)
            :precondition (and (bot-at ?b ?u) (link ?u ?t))
            :effect (and (not (bot-at ?b ?u)) (bot-at ?b ?t) (vacant ?u)))
          (:action enter
            :parameters (?b - bot ?t - hub ?u - cell)
            :precondition (and (bot-at ?b ?t) (link ?t ?u) (vacant ?u))
            :effect (and (not (bot-at ?b ?t)) (bot-at ?b ?u) (not (vacant ?u)))))
    )";

    // Vault A: 2x3 grid (6 cells) with 3 bots initially inside blocking exit a23; 5 boxes must fit!
    // Vault B: 1x3 narrow dead-end corridor (b1-b2-b3*, exit at b3) with 1 bot at b3; 3 boxes (100% full!).
    const std::string prob_str = R"(
        (define (problem vault-non-ap-test)
          (:domain synth-guarded-vault)
          (:objects
            a11 a12 a13 a21 a22 a23
            b1 b2 b3
            d0 d1 d2 d3 d4 d5 d6 d7 - cell
            hub0 - hub
            va vb - vault
            dock0 - dock
            bot0 bot1 bot2 bot3 - bot
            box0 box1 box2 box3 box4 box5 box6 box7 - box)
          (:init
            ;; Vault A 2x3 bidirectional grid
            (link a11 a12) (link a12 a11) (link a12 a13) (link a13 a12)
            (link a21 a22) (link a22 a21) (link a22 a23) (link a23 a22)
            (link a11 a21) (link a21 a11) (link a12 a22) (link a22 a12) (link a13 a23) (link a23 a13)
            (link a23 hub0) (link hub0 a23)
            (part-of a11 va) (part-of a12 va) (part-of a13 va)
            (part-of a21 va) (part-of a22 va) (part-of a23 va)
            ;; Vault B 1x3 corridor (100% capacity packing requires deepest-first: b1, b2, then b3 from hub0!)
            (link b1 b2) (link b2 b1) (link b2 b3) (link b3 b2)
            (link b3 hub0) (link hub0 b3)
            (part-of b1 vb) (part-of b2 vb) (part-of b3 vb)
            ;; Dock cells connected to hub0
            (link d0 hub0) (link hub0 d0) (part-of d0 dock0)
            (link d1 hub0) (link hub0 d1) (part-of d1 dock0)
            (link d2 hub0) (link hub0 d2) (part-of d2 dock0)
            (link d3 hub0) (link hub0 d3) (part-of d3 dock0)
            (link d4 hub0) (link hub0 d4) (part-of d4 dock0)
            (link d5 hub0) (link hub0 d5) (part-of d5 dock0)
            (link d6 hub0) (link hub0 d6) (part-of d6 dock0)
            (link d7 hub0) (link hub0 d7) (part-of d7 dock0)
            ;; Boxes on dock
            (resting box0 d0) (part-of box0 dock0)
            (resting box1 d1) (part-of box1 dock0)
            (resting box2 d2) (part-of box2 dock0)
            (resting box3 d3) (part-of box3 dock0)
            (resting box4 d4) (part-of box4 dock0)
            (resting box5 d5) (part-of box5 dock0)
            (resting box6 d6) (part-of box6 dock0)
            (resting box7 d7) (part-of box7 dock0)
            ;; Blocking bots inside va and vb!
            (bot-at bot0 a23) (idle bot0)
            (bot-at bot1 a13) (idle bot1)
            (bot-at bot2 a22) (idle bot2)
            (bot-at bot3 b3) (idle bot3)
            ;; Vacant cells
            (vacant a11) (vacant a12) (vacant a21)
            (vacant b1) (vacant b2))
          (:goal (and
            (part-of box0 va) (part-of box1 va) (part-of box2 va)
            (part-of box3 va) (part-of box4 va)
            (part-of box5 vb) (part-of box6 vb) (part-of box7 vb))))
    )";

    DomainAST dom = parse_domain_str(dom_str);
    ProblemAST prob = parse_problem_str(prob_str);
    REQ(!has_lifted_carrier_counter_structure(dom, prob),
        "Guarded depot must NOT be flagged as carrier-counter");

    {
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        LiftedOptions opts;
        opts.v30_lifted = true;
        opts.run_gbfs = false;
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Solved, "Branch 1A must solve guarded multi-bot depot");
        REQ(std::string(res.phase) == "lifted_guarded_cell_graph", "Branch 1A must run lifted_guarded_cell_graph");
        REQ(verify_plan_independent(dom, prob, res.plan), "Branch 1A plan must pass independent validator");
    }

    // Soundness check on unsolvable over-capacity instance (4 boxes into 3-cell corridor):
    // must cleanly fail Branch 1A without claiming Solved or crashing!
    const std::string overcap_prob = R"(
        (define (problem vault-overcap)
          (:domain synth-guarded-vault)
          (:objects
            b1 b2 b3 d0 d1 d2 d3 - cell
            hub0 - hub
            vb - vault
            dock0 - dock
            bot0 - bot
            box0 box1 box2 box3 - box)
          (:init
            (link b1 b2) (link b2 b1) (link b2 b3) (link b3 b2)
            (link b3 hub0) (link hub0 b3)
            (part-of b1 vb) (part-of b2 vb) (part-of b3 vb)
            (link d0 hub0) (link hub0 d0) (part-of d0 dock0)
            (link d1 hub0) (link hub0 d1) (part-of d1 dock0)
            (link d2 hub0) (link hub0 d2) (part-of d2 dock0)
            (link d3 hub0) (link hub0 d3) (part-of d3 dock0)
            (resting box0 d0) (part-of box0 dock0)
            (resting box1 d1) (part-of box1 dock0)
            (resting box2 d2) (part-of box2 dock0)
            (resting box3 d3) (part-of box3 dock0)
            (bot-at bot0 hub0) (idle bot0)
            (vacant b1) (vacant b2) (vacant b3))
          (:goal (and (part-of box0 vb) (part-of box1 vb) (part-of box2 vb) (part-of box3 vb))))
    )";
    {
        ProblemAST p_over = parse_problem_str(overcap_prob);
        ResourceGuard g(1.5, fixture_memory_mb(1500));
        SearchResult res;
        bool ok = try_lifted_agenda(dom, p_over, g, 1.0, res, false, true, true, 0.5,
                                    true, true, true, true, true, true, 1.0, true, true, false, true);
        REQ(!ok && res.status != SearchStatus::Solved && res.plan.empty(),
            "Over-capacity depot must cleanly fail with zero result mutation");
    }

    // Test 4-param transit schema variant with distinct P_agent_t != P_agent
    const std::string dom4_str = R"(
        (define (domain synth-guarded-4param)
          (:requirements :strips :typing)
          (:types bot box zone cell hub - object)
          (:predicates
            (vacant ?c - cell)
            (in-zone ?c - cell ?z - zone)
            (placed ?x - box ?z - zone)
            (idle ?b - bot)
            (holding ?b - bot ?x - box)
            (at-cell ?b - bot ?c - cell)
            (at-hub ?b - bot ?h - hub)
            (box-at ?x - box ?h - hub)
            (adj ?c1 ?c2 - cell)
            (gate ?c - cell ?h - hub))
          (:action pick-hub
            :parameters (?b - bot ?x - box ?h - hub)
            :precondition (and (at-hub ?b ?h) (idle ?b) (box-at ?x ?h))
            :effect (and (not (box-at ?x ?h)) (not (idle ?b)) (holding ?b ?x)))
          (:action put-cell
            :parameters (?b - bot ?x - box ?c - cell ?s - cell ?z - zone)
            :precondition (and (adj ?c ?s) (at-cell ?b ?s) (holding ?b ?x) (vacant ?c) (in-zone ?c ?z))
            :effect (and (not (holding ?b ?x)) (idle ?b) (not (vacant ?c)) (placed ?x ?z)))
          (:action put-from-hub
            :parameters (?b - bot ?x - box ?c - cell ?h - hub ?z - zone)
            :precondition (and (gate ?c ?h) (at-hub ?b ?h) (holding ?b ?x) (vacant ?c) (in-zone ?c ?z))
            :effect (and (not (holding ?b ?x)) (idle ?b) (not (vacant ?c)) (placed ?x ?z)))
          (:action walk
            :parameters (?b - bot ?u ?v - cell)
            :precondition (and (at-cell ?b ?u) (vacant ?v) (adj ?u ?v))
            :effect (and (not (at-cell ?b ?u)) (at-cell ?b ?v) (not (vacant ?v)) (vacant ?u)))
          (:action exit-zone
            :parameters (?b - bot ?u - cell ?z - zone ?h - hub)
            :precondition (and (at-cell ?b ?u) (in-zone ?u ?z) (gate ?u ?h))
            :effect (and (not (at-cell ?b ?u)) (at-hub ?b ?h) (vacant ?u)))
          (:action enter-zone
            :parameters (?b - bot ?h - hub ?u - cell ?z - zone)
            :precondition (and (at-hub ?b ?h) (in-zone ?u ?z) (gate ?u ?h) (vacant ?u))
            :effect (and (not (at-hub ?b ?h)) (at-cell ?b ?u) (not (vacant ?u)))))
    )";
    const std::string prob4_str = R"(
        (define (problem synth-4param-prob)
          (:domain synth-guarded-4param)
          (:objects c1 c2 c3 - cell h0 - hub z0 - zone b0 b1 - bot x0 x1 x2 - box)
          (:init
            (adj c1 c2) (adj c2 c1) (adj c2 c3) (adj c3 c2)
            (gate c3 h0)
            (in-zone c1 z0) (in-zone c2 z0) (in-zone c3 z0)
            (at-cell b0 c3) (idle b0)
            (at-cell b1 c2) (idle b1)
            (vacant c1)
            (box-at x0 h0) (box-at x1 h0) (box-at x2 h0))
          (:goal (and (placed x0 z0) (placed x1 z0) (placed x2 z0))))
    )";
    {
        DomainAST d4 = parse_domain_str(dom4_str);
        ProblemAST p4 = parse_problem_str(prob4_str);
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        LiftedOptions opts;
        opts.v30_lifted = true;
        opts.run_gbfs = false;
        SearchResult res = run_lifted(d4, p4, g, opts);
        REQ(res.status == SearchStatus::Solved, "Branch 1A must solve 4-param distinct-pred transit variant");
        REQ(std::string(res.phase) == "lifted_guarded_cell_graph", "Branch 1A 4-param must use lifted_guarded_cell_graph");
        REQ(verify_plan_independent(d4, p4, res.plan), "Branch 1A 4-param plan must pass independent validator");
    }
    std::cout << "[PASS] test_branch_1a_guarded_depot_serialization\n";
}

// ============================================================================
// 2. Branch 1B: Lifted Multi-Cell Deepest-Sink Packing (1-cell, 2-cell, 3-cell L)
// ============================================================================
void test_branch_1b_multi_cell_sink_packing() {
    const std::string dom_str = R"(
        (define (domain synth-polyomino-clear)
          (:requirements :strips :typing :equality :negative-preconditions :action-costs)
          (:types mono duo elbow - token
                  tile - object)
          (:predicates
            (open ?p - tile)
            (adj ?p1 ?p2 - tile)
            (mono-at ?e - mono ?p - tile)
            (duo-at ?e - duo ?p1 ?p2 - tile)
            (elbow-at ?e - elbow ?p1 ?p2 ?p3 - tile))
          (:functions (total-cost) - number)
          (:action slide-mono
            :parameters (?a ?b - tile ?e - mono)
            :precondition (and (open ?b) (mono-at ?e ?a) (adj ?a ?b) (adj ?b ?a))
            :effect (and (open ?a) (mono-at ?e ?b) (not (open ?b)) (not (mono-at ?e ?a))
                         (increase (total-cost) 1)))
          (:action slide-duo
            :parameters (?a1 ?a2 ?b - tile ?e - duo)
            :precondition (and (open ?b) (duo-at ?e ?a1 ?a2) (adj ?a2 ?b))
            :effect (and (open ?a1) (duo-at ?e ?a2 ?b) (not (open ?b)) (not (duo-at ?e ?a1 ?a2))
                         (increase (total-cost) 2)))
          (:action elbow-right
            :parameters (?i1 ?i2 ?i3 ?f1 ?f2 ?mid - tile ?e - elbow)
            :precondition (and (open ?f1) (open ?f2) (elbow-at ?e ?i1 ?i2 ?i3)
                               (adj ?i1 ?f1) (adj ?i3 ?f2) (adj ?i3 ?f1)
                               (adj ?f1 ?mid) (adj ?f2 ?mid)
                               (not (= ?f1 ?f2)) (not (= ?mid ?i3)) (not (adj ?i1 ?f2)))
            :effect (and (open ?i2) (open ?i1) (elbow-at ?e ?f1 ?i3 ?f2)
                         (not (open ?f1)) (not (open ?f2)) (not (elbow-at ?e ?i1 ?i2 ?i3))
                         (increase (total-cost) 3)))
          (:action elbow-left
            :parameters (?i1 ?i2 ?i3 ?f1 ?f2 - tile ?e - elbow)
            :precondition (and (open ?f1) (open ?f2) (elbow-at ?e ?i1 ?i2 ?i3)
                               (adj ?i1 ?f1) (adj ?i2 ?f2) (adj ?f2 ?f1)
                               (not (= ?f1 ?f2)))
            :effect (and (open ?i3) (open ?i1) (elbow-at ?e ?f1 ?f2 ?i2)
                         (not (open ?f1)) (not (open ?f2)) (not (elbow-at ?e ?i1 ?i2 ?i3))
                         (increase (total-cost) 3)))
          (:action elbow-up
            :parameters (?i1 ?i2 ?i3 ?f1 ?f2 ?mid - tile ?e - elbow)
            :precondition (and (open ?f1) (open ?f2) (elbow-at ?e ?i1 ?i2 ?i3)
                               (adj ?i1 ?f1) (adj ?i3 ?f2) (adj ?i1 ?f2)
                               (adj ?f1 ?mid) (adj ?f2 ?mid)
                               (not (= ?f1 ?f2)) (not (= ?mid ?i1)) (not (adj ?i3 ?f1)))
            :effect (and (open ?i2) (open ?i3) (elbow-at ?e ?f1 ?i1 ?f2)
                         (not (open ?f1)) (not (open ?f2)) (not (elbow-at ?e ?i1 ?i2 ?i3))
                         (increase (total-cost) 3)))
          (:action elbow-down
            :parameters (?i1 ?i2 ?i3 ?f1 ?f2 - tile ?e - elbow)
            :precondition (and (open ?f1) (open ?f2) (elbow-at ?e ?i1 ?i2 ?i3)
                               (adj ?i2 ?f1) (adj ?i3 ?f2) (adj ?f2 ?f1)
                               (not (= ?f1 ?f2)))
            :effect (and (open ?i3) (open ?i1) (elbow-at ?e ?i2 ?f1 ?f2)
                         (not (open ?f1)) (not (open ?f2)) (not (elbow-at ?e ?i1 ?i2 ?i3))
                         (increase (total-cost) 3))))
    )";

    // Build an 8x4 grid: top 4 rows (r0..r3) are goal-open; bottom 4 rows (r4..r7) are sink (16 cells).
    // Place 1 mono (1 cell), 2 duos (4 cells, including one blocking r4 in the sink!), and 2 elbows (6 cells)
    // = 11 occupied cells into 16 sink cells!
    std::ostringstream oss;
    oss << "(define (problem poly-grid-8x4)\n(:domain synth-polyomino-clear)\n(:objects\n";
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 4; ++c) oss << " t" << r << "_" << c;
    }
    oss << " - tile\n m0 - mono\n d0 d1 - duo\n e0 e1 - elbow)\n(:init\n";
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (c + 1 < 4) {
                oss << " (adj t" << r << "_" << c << " t" << r << "_" << (c + 1) << ")"
                    << " (adj t" << r << "_" << (c + 1) << " t" << r << "_" << c << ")\n";
            }
            if (r + 1 < 8) {
                oss << " (adj t" << r << "_" << c << " t" << (r + 1) << "_" << c << ")"
                    << " (adj t" << (r + 1) << "_" << c << " t" << r << "_" << c << ")\n";
            }
        }
    }
    // Occupied footprints:
    // e0 at (0,0)-(1,0)-(1,1) [right-L in V_goal]
    // e1 at (2,1)-(3,1)-(3,2) [right-L at boundary of V_goal]
    // d0 at (0,2)-(0,3) [duo in V_goal]
    // d1 at (4,1)-(4,2) [shallow duo inside V_sink blocking the entrance!]
    // m0 at (2,0) [mono in V_goal]
    std::set<std::pair<int, int>> occupied = {
        {0, 0}, {1, 0}, {1, 1},
        {2, 1}, {3, 1}, {3, 2},
        {0, 2}, {0, 3},
        {4, 1}, {4, 2},
        {2, 0}
    };
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (!occupied.contains({r, c})) {
                oss << " (open t" << r << "_" << c << ")\n";
            }
        }
    }
    oss << " (elbow-at e0 t0_0 t1_0 t1_1)\n";
    oss << " (elbow-at e1 t2_1 t3_1 t3_2)\n";
    oss << " (duo-at d0 t0_2 t0_3)\n";
    oss << " (duo-at d1 t4_1 t4_2)\n";
    oss << " (mono-at m0 t2_0)\n";
    oss << " (= (total-cost) 0))\n(:goal (and\n";
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) oss << " (open t" << r << "_" << c << ")\n";
    }
    oss << "))\n(:metric minimize (total-cost)))\n";

    DomainAST dom = parse_domain_str(dom_str);
    ProblemAST prob = parse_problem_str(oss.str());
    REQ(!has_lifted_carrier_counter_structure(dom, prob),
        "Multi-cell grid must NOT be flagged as carrier-counter");

    {
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        LiftedOptions opts;
        opts.v30_lifted = true;
        opts.run_gbfs = false;
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(res.status == SearchStatus::Solved, "Branch 1B must solve 1+2+3-cell sink packing task");
        REQ(std::string(res.phase) == "lifted_guarded_cell_graph", "Branch 1B must use lifted_guarded_cell_graph");
        REQ(res.plan_cost > 0.0, "Branch 1B must preserve action costs");
        REQ(verify_plan_independent(dom, prob, res.plan), "Branch 1B plan must pass independent validator");
    }

    // Verify v30_lifted=false toggle-off does NOT invoke lifted_guarded_cell_graph
    {
        ResourceGuard g(2.0, fixture_memory_mb(1500));
        LiftedOptions opts;
        opts.v30_lifted = false;
        opts.run_gbfs = false;
        SearchResult res = run_lifted(dom, prob, g, opts);
        REQ(std::string(res.phase) != "lifted_guarded_cell_graph",
            "Turning off v30_lifted must disable lifted_guarded_cell_graph");
    }
    std::cout << "[PASS] test_branch_1b_multi_cell_sink_packing\n";
}

// ============================================================================
// 3. Shared-Chain Wavefront + Syntactic Co-Location Mobility Dead-End Guard
// ============================================================================
void test_wavefront_and_coloc_mobility_guard() {
    const std::string dom_str = R"(
        (define (domain synth-ridge-shuttle)
          (:requirements :strips :typing :equality :negative-preconditions)
          (:types buggy shelter walker team camp - object)
          (:predicates
            (shelter-at ?s - shelter ?c - camp)
            (walker-at ?w - walker ?c - camp)
            (buggy-at ?b - buggy ?c - camp)
            (paired ?t - team ?w1 ?w2 - walker)
            (pitched ?s - shelter)
            (packed ?s - shelter)
            (reached ?t - team ?c - camp)
            (trail ?c1 ?c2 - camp))
          (:action pack-shelter
            :parameters (?w - walker ?c - camp ?s - shelter)
            :precondition (and (walker-at ?w ?c) (shelter-at ?s ?c) (pitched ?s))
            :effect (and (packed ?s) (not (pitched ?s))))
          (:action pitch-shelter
            :parameters (?w - walker ?c - camp ?s - shelter)
            :precondition (and (walker-at ?w ?c) (shelter-at ?s ?c) (packed ?s))
            :effect (and (pitched ?s) (not (packed ?s))))
          (:action ride-pair
            :parameters (?w1 - walker ?c1 ?c2 - camp ?b - buggy ?w2 - walker)
            :precondition (and (walker-at ?w1 ?c1) (buggy-at ?b ?c1)
                               (walker-at ?w2 ?c1) (not (= ?w1 ?w2)))
            :effect (and (walker-at ?w1 ?c2) (not (walker-at ?w1 ?c1))
                         (buggy-at ?b ?c2) (not (buggy-at ?b ?c1))
                         (walker-at ?w2 ?c2) (not (walker-at ?w2 ?c1))))
          (:action ride-solo
            :parameters (?w1 - walker ?c1 ?c2 - camp ?b - buggy)
            :precondition (and (walker-at ?w1 ?c1) (buggy-at ?b ?c1))
            :effect (and (walker-at ?w1 ?c2) (not (walker-at ?w1 ?c1))
                         (buggy-at ?b ?c2) (not (buggy-at ?b ?c1))))
          (:action haul-shelter
            :parameters (?w1 - walker ?c1 ?c2 - camp ?b - buggy ?s - shelter)
            :precondition (and (walker-at ?w1 ?c1) (buggy-at ?b ?c1)
                               (shelter-at ?s ?c1) (packed ?s))
            :effect (and (walker-at ?w1 ?c2) (not (walker-at ?w1 ?c1))
                         (buggy-at ?b ?c2) (not (buggy-at ?b ?c1))
                         (shelter-at ?s ?c2) (not (shelter-at ?s ?c1))))
          (:action march-team
            :parameters (?s - shelter ?c2 - camp ?w1 - walker ?c1 - camp ?w2 - walker ?t - team)
            :precondition (and (shelter-at ?s ?c2) (pitched ?s)
                               (walker-at ?w1 ?c1) (trail ?c1 ?c2)
                               (walker-at ?w2 ?c1) (not (= ?w1 ?w2))
                               (reached ?t ?c1) (paired ?t ?w1 ?w2))
            :effect (and (walker-at ?w1 ?c2) (not (walker-at ?w1 ?c1))
                         (walker-at ?w2 ?c2) (not (walker-at ?w2 ?c1))
                         (reached ?t ?c2) (not (reached ?t ?c1)))))
    )";

    // 2 teams, ONLY 1 buggy, 1 shelter, 6-camp one-way trail!
    // Without wavefront + co-location guard, advancing team0 to c5 or marching team1 leaves buggy stranded!
    const std::string prob_2team = R"(
        (define (problem ridge-2team-1buggy)
          (:domain synth-ridge-shuttle)
          (:objects
            b0 - buggy
            s0 - shelter
            t0 t1 - team
            c0 c1 c2 c3 c4 c5 - camp
            w0a w0b w1a w1b - walker)
          (:init
            (paired t0 w0a w0b) (paired t1 w1a w1b)
            (walker-at w0a c0) (walker-at w0b c0)
            (walker-at w1a c0) (walker-at w1b c0)
            (reached t0 c0) (reached t1 c0)
            (shelter-at s0 c0) (pitched s0)
            (buggy-at b0 c0)
            (trail c0 c1) (trail c1 c2) (trail c2 c3) (trail c3 c4) (trail c4 c5))
          (:goal (and (reached t0 c5) (reached t1 c5))))
    )";

    DomainAST dom = parse_domain_str(dom_str);
    ProblemAST prob = parse_problem_str(prob_2team);
    REQ(!has_lifted_carrier_counter_structure(dom, prob),
        "Ridge shuttle must NOT be flagged as carrier-counter");

    // Inspect structural detection with v30_lifted=true vs false
    {
        ResourceGuard g(5.0, fixture_memory_mb(1500));
        int ac0 = 0, cg0 = 0, ci0 = 0, rf0 = 0, nr0 = 0, cs0 = 0;
        REQ(detail::v30_test_compile_inspect(dom, prob, g, false, ac0, cg0, ci0, rf0, nr0, cs0),
            "compile_inspect(v30=false) must succeed");
        REQ(ac0 == 0 && cg0 == 0, "v30=false must not populate v30 chain/coloc metadata");

        int ac1 = 0, cg1 = 0, ci1 = 0, rf1 = 0, nr1 = 0, cs1 = 0;
        REQ(detail::v30_test_compile_inspect(dom, prob, g, true, ac1, cg1, ci1, rf1, nr1, cs1),
            "compile_inspect(v30=true) must succeed");
        REQ(ac1 >= 1, "v30=true must detect strictly-static acyclic chain on reached");
        REQ(cg1 == 1, "v30=true must detect exact (walker-at, buggy-at, trail) guard and NOT shelter-at");
    }

    // Agenda-only with v30_lifted=false gets trapped by stranding buggy at c0
    {
        ResourceGuard g(2.0, fixture_memory_mb(1500));
        LiftedOptions opts;
        opts.v30_lifted = false;
        opts.run_gbfs = false;
        SearchResult res_off = run_lifted(dom, prob, g, opts);
        REQ(res_off.status != SearchStatus::Solved,
            "Without v30_lifted wavefront+guard, agenda-only must fail on 2-team 1-buggy shuttle");
    }

    // Agenda-only with v30_lifted=true solves cleanly via wavefront + guard + depth-3 shuttle!
    {
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        LiftedOptions opts;
        opts.v30_lifted = true;
        opts.run_gbfs = false;
        SearchResult res_on = run_lifted(dom, prob, g, opts);
        REQ(res_on.status == SearchStatus::Solved,
            "With v30_lifted wavefront+guard, agenda-only must solve 2-team 1-buggy shuttle");
        REQ(verify_plan_independent(dom, prob, res_on.plan),
            "2-team 1-buggy shuttle plan must pass independent validator");
    }

    // Also test 1-team 2-buggy shuttle DAG
    const std::string prob_1team = R"(
        (define (problem ridge-1team-2buggy)
          (:domain synth-ridge-shuttle)
          (:objects
            b0 b1 - buggy
            s0 - shelter
            t0 - team
            c0 c1 c2 c3 c4 - camp
            w0a w0b - walker)
          (:init
            (paired t0 w0a w0b)
            (walker-at w0a c0) (walker-at w0b c0)
            (reached t0 c0)
            (shelter-at s0 c0) (pitched s0)
            (buggy-at b0 c0) (buggy-at b1 c0)
            (trail c0 c1) (trail c1 c2) (trail c2 c3) (trail c3 c4))
          (:goal (and (reached t0 c4))))
    )";
    {
        ProblemAST p1 = parse_problem_str(prob_1team);
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        LiftedOptions opts;
        opts.v30_lifted = true;
        opts.run_gbfs = false;
        SearchResult res1 = run_lifted(dom, p1, g, opts);
        REQ(res1.status == SearchStatus::Solved,
            "With v30_lifted guard+micro-search, agenda-only must solve 1-team 2-buggy shuttle");
        REQ(verify_plan_independent(dom, p1, res1.plan),
            "1-team 2-buggy shuttle plan must pass independent validator");
    }
    std::cout << "[PASS] test_wavefront_and_coloc_mobility_guard\n";
}

// ============================================================================
// 4. Syntactic Carrier Co-Loading/Co-Unloading & Non-Refillable Bottleneck-Safe Sweeping
// ============================================================================
void test_carrier_coload_and_non_refillable_sweep() {
    // Non-refillable carrier-counter ring domain (no refill/donate schema!)
    const std::string dom_nonref_str = R"(
        (define (domain synth-nonref-ring)
          (:requirements :strips :typing)
          (:types stop charge slot movable - object
                  mover parcel - movable)
          (:predicates
            (pos ?m - movable ?s - stop)
            (road ?s1 ?s2 - stop)
            (energy ?s - stop ?e - charge)
            (enext ?e1 ?e2 - charge)
            (aboard ?p - parcel ?v - mover)
            (room ?v - mover ?k - slot)
            (snext ?k1 ?k2 - slot))
          (:action travel
            :parameters (?v - mover ?s1 ?s2 - stop ?e1 ?e2 - charge)
            :precondition (and (pos ?v ?s1) (road ?s1 ?s2)
                               (energy ?s1 ?e1) (enext ?e2 ?e1))
            :effect (and (not (pos ?v ?s1)) (pos ?v ?s2)
                         (not (energy ?s1 ?e1)) (energy ?s1 ?e2)))
          (:action board
            :parameters (?p - parcel ?v - mover ?s - stop ?k1 ?k2 - slot)
            :precondition (and (pos ?p ?s) (pos ?v ?s) (room ?v ?k1) (snext ?k2 ?k1))
            :effect (and (not (pos ?p ?s)) (aboard ?p ?v)
                         (not (room ?v ?k1)) (room ?v ?k2)))
          (:action unboard
            :parameters (?p - parcel ?v - mover ?s - stop ?k1 ?k2 - slot)
            :precondition (and (aboard ?p ?v) (pos ?v ?s) (room ?v ?k1) (snext ?k1 ?k2))
            :effect (and (not (aboard ?p ?v)) (pos ?p ?s)
                         (not (room ?v ?k1)) (room ?v ?k2))))
    )";

    // 8-node directed ring n0->n1->n2->n3->n4->n5->n6->n7->n0 (plus bidirectional safe arc n0..n5!).
    // Wait: make an undirected ring n0-n1-n2-n3-n4-n5-n6-n7-n0 where:
    //   n0..n5 each have energy=2 (so 1-by-1 delivery of 4 parcels across 5 hops would run out of energy!),
    //   n6 has energy=1 (bottleneck! crossing n6 once turns it to energy=0!),
    //   n7 has energy=0 (FINAL SINK! entering n7 traps v0 forever!).
    // Parcels:
    //   p0 at n0 -> goal n7 (sink destination! MUST be deferred until after p1,p2,p3 are delivered!)
    //   p1 at n0 -> goal n3
    //   p2 at n1 -> goal n4
    //   p3 at n2 -> goal n5
    // Notice: p0 is listed FIRST in (:goal)! Without sink deferral, v0 delivers p0 to n7 (energy=0)
    // and gets permanently stranded! Without co-loading, delivering p1,p2,p3 1-by-1 depletes n0..n5!
    const std::string prob_nonref_str = R"(
        (define (problem ring-tight-nonref)
          (:domain synth-nonref-ring)
          (:objects
            n0 n1 n2 n3 n4 n5 n6 n7 - stop
            e0 e1 e2 e3 - charge
            k0 k1 k2 k3 k4 - slot
            v0 - mover
            p0 p1 p2 p3 - parcel)
          (:init
            (enext e0 e1) (enext e1 e2) (enext e2 e3)
            (snext k0 k1) (snext k1 k2) (snext k2 k3) (snext k3 k4)
            (road n0 n1) (road n1 n0)
            (road n1 n2) (road n2 n1)
            (road n2 n3) (road n3 n2)
            (road n3 n4) (road n4 n3)
            (road n4 n5) (road n5 n4)
            (road n5 n6) (road n6 n5)
            (road n6 n7) (road n7 n6)
            (road n7 n0) (road n0 n7)
            (energy n0 e2) (energy n1 e2) (energy n2 e2)
            (energy n3 e2) (energy n4 e2) (energy n5 e2)
            (energy n6 e1) (energy n7 e0)
            (pos v0 n0) (room v0 k4)
            (pos p0 n0) (pos p1 n0) (pos p2 n1) (pos p3 n2))
          (:goal (and (pos p0 n7) (pos p1 n3) (pos p2 n4) (pos p3 n5))))
    )";

    DomainAST dom_nr = parse_domain_str(dom_nonref_str);
    ProblemAST prob_nr = parse_problem_str(prob_nonref_str);

    // 3A: Fast syntactic AST detector
    REQ(has_lifted_carrier_counter_structure(dom_nr, prob_nr),
        "has_lifted_carrier_counter_structure must return true on non-refillable carrier-counter task");

    // 3B: Compile inspection verifies non-refillable detection & CarrierTransportInfo
    {
        ResourceGuard g(5.0, fixture_memory_mb(1500));
        int ac = 0, cg = 0, ci = 0, rf = 0, nr = 0, cs = 0;
        REQ(detail::v30_test_compile_inspect(dom_nr, prob_nr, g, true, ac, cg, ci, rf, nr, cs),
            "compile_inspect on non-refillable ring must succeed");
        REQ(ci >= 1, "Must detect CarrierTransportInfo");
        REQ(nr >= 1 && rf == 0, "Must classify ring as non-refillable src-counter graph");
    }

    // 3C-3E: Solve non-refillable tight ring via agenda-only with v30_lifted=true!
    {
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        LiftedOptions opts;
        opts.v30_lifted = true;
        opts.run_gbfs = false;
        SearchResult res = run_lifted(dom_nr, prob_nr, g, opts);
        REQ(res.status == SearchStatus::Solved,
            "v30_lifted must solve tight non-refillable ring with co-loading and sink deferral");
        REQ(verify_plan_independent(dom_nr, prob_nr, res.plan),
            "Non-refillable ring plan must pass independent validator");
        // Verify co-loading actually swept in <= 18 steps (vs >25 needed for 1-by-1!)
        REQ(res.plan.size() <= 20ULL, "Co-loading sweep should produce compact single-pass plan");
    }

    // Refillable variant (with fuel-transfer action and NO init level-0 vertices -> tests 3B drop has_init_sink!)
    const std::string dom_ref_str = R"(
        (define (domain synth-refill-ring)
          (:requirements :strips :typing :equality :negative-preconditions)
          (:types stop charge slot movable - object
                  mover parcel - movable)
          (:predicates
            (pos ?m - movable ?s - stop)
            (road ?s1 ?s2 - stop)
            (energy ?s - stop ?e - charge)
            (enext ?e1 ?e2 - charge)
            (aboard ?p - parcel ?v - mover)
            (room ?v - mover ?k - slot)
            (snext ?k1 ?k2 - slot))
          (:action travel
            :parameters (?v - mover ?s1 ?s2 - stop ?e1 ?e2 - charge)
            :precondition (and (pos ?v ?s1) (road ?s1 ?s2)
                               (energy ?s1 ?e1) (enext ?e2 ?e1))
            :effect (and (not (pos ?v ?s1)) (pos ?v ?s2)
                         (not (energy ?s1 ?e1)) (energy ?s1 ?e2)))
          (:action board
            :parameters (?p - parcel ?v - mover ?s - stop ?k1 ?k2 - slot)
            :precondition (and (pos ?p ?s) (pos ?v ?s) (room ?v ?k1) (snext ?k2 ?k1))
            :effect (and (not (pos ?p ?s)) (aboard ?p ?v)
                         (not (room ?v ?k1)) (room ?v ?k2)))
          (:action unboard
            :parameters (?p - parcel ?v - mover ?s - stop ?k1 ?k2 - slot)
            :precondition (and (aboard ?p ?v) (pos ?v ?s) (room ?v ?k1) (snext ?k1 ?k2))
            :effect (and (not (aboard ?p ?v)) (pos ?p ?s)
                         (not (room ?v ?k1)) (room ?v ?k2)))
          (:action siphon
            :parameters (?s1 ?s2 - stop ?a1 ?a2 ?a3 ?b1 ?b2 - charge)
            :precondition (and (not (= ?s1 ?s2))
                               (energy ?s1 ?a1) (enext ?a2 ?a1) (enext ?a3 ?a2)
                               (energy ?s2 ?b1) (enext ?b1 ?b2))
            :effect (and (not (energy ?s1 ?a1)) (energy ?s1 ?a2)
                         (not (energy ?s2 ?b1)) (energy ?s2 ?b2))))
    )";
    const std::string prob_ref_str = R"(
        (define (problem ring-refill-no-init-zero)
          (:domain synth-refill-ring)
          (:objects
            n0 n1 n2 n3 n4 - stop
            e0 e1 e2 e3 - charge
            k0 k1 k2 - slot
            v0 - mover
            p0 p1 - parcel)
          (:init
            (enext e0 e1) (enext e1 e2) (enext e2 e3)
            (snext k0 k1) (snext k1 k2)
            (road n0 n1) (road n1 n0) (road n1 n2) (road n2 n1)
            (road n2 n3) (road n3 n2) (road n3 n4) (road n4 n3) (road n4 n0) (road n0 n4)
            (energy n0 e2) (energy n1 e2) (energy n2 e2) (energy n3 e2) (energy n4 e2)
            (pos v0 n0) (room v0 k2)
            (pos p0 n0) (pos p1 n1))
          (:goal (and (pos p0 n3) (pos p1 n4))))
    )";
    {
        DomainAST dr = parse_domain_str(dom_ref_str);
        ProblemAST pr = parse_problem_str(prob_ref_str);
        REQ(has_lifted_carrier_counter_structure(dr, pr),
            "has_lifted_carrier_counter_structure must return true on refillable carrier-counter task");
        ResourceGuard g(10.0, fixture_memory_mb(1500));
        int ac = 0, cg = 0, ci = 0, rf = 0, nr = 0, cs = 0;
        REQ(detail::v30_test_compile_inspect(dr, pr, g, true, ac, cg, ci, rf, nr, cs),
            "compile_inspect on refillable ring must succeed");
        REQ(rf >= 1 && nr == 0, "Must classify siphon-ring as refillable");
        REQ(cs >= 1, "v30=true must activate counter_supply_preds even with no init level-0 vertices");

        LiftedOptions opts;
        opts.v30_lifted = true;
        opts.run_gbfs = false;
        SearchResult res = run_lifted(dr, pr, g, opts);
        REQ(res.status == SearchStatus::Solved, "Refillable ring must solve cleanly");
        REQ(verify_plan_independent(dr, pr, res.plan), "Refillable ring plan must pass validator");
    }

    // Negative check for has_lifted_carrier_counter_structure: carrier without location counter
    const std::string dom_nocnt_str = R"(
        (define (domain synth-plain-carrier)
          (:requirements :strips :typing)
          (:types stop mover parcel - object)
          (:predicates
            (at-m ?v - mover ?s - stop)
            (at-p ?p - parcel ?s - stop)
            (in-m ?p - parcel ?v - mover)
            (road ?s1 ?s2 - stop))
          (:action drive
            :parameters (?v - mover ?s1 ?s2 - stop)
            :precondition (and (at-m ?v ?s1) (road ?s1 ?s2))
            :effect (and (not (at-m ?v ?s1)) (at-m ?v ?s2)))
          (:action load
            :parameters (?p - parcel ?v - mover ?s - stop)
            :precondition (and (at-p ?p ?s) (at-m ?v ?s))
            :effect (and (not (at-p ?p ?s)) (in-m ?p ?v)))
          (:action unload
            :parameters (?p - parcel ?v - mover ?s - stop)
            :precondition (and (in-m ?p ?v) (at-m ?v ?s))
            :effect (and (not (in-m ?p ?v)) (at-p ?p ?s))))
    )";
    const std::string prob_nocnt_str = R"(
        (define (problem plain-carrier-p)
          (:domain synth-plain-carrier)
          (:objects s0 s1 - stop v0 - mover p0 - parcel)
          (:init (road s0 s1) (at-m v0 s0) (at-p p0 s0))
          (:goal (and (at-p p0 s1))))
    )";
    REQ(!has_lifted_carrier_counter_structure(
            parse_domain_str(dom_nocnt_str), parse_problem_str(prob_nocnt_str)),
        "Plain carrier without location counter must return false");

    std::cout << "[PASS] test_carrier_coload_and_non_refillable_sweep\n";
}

// ============================================================================
// 5. Lifted BFWS Fanout-Fair Round-Robin (compact schema never starved by 2000-succ schema)
// ============================================================================
void test_bfws_fanout_fair_round_robin() {
    // 5 high-fanout 4-param noise schemas (each has 10^4 = 10,000 applicable groundings at init!)
    // declared BEFORE a compact 1-param goal schema (only 1 grounding needed at each of 2 steps!).
    // Under v29 first-come-first-served (max_succ_per_schema=2048, max_succ_total=8192):
    // schemas 0..3 can consume the entire budget (4 * 2048 = 8192!) starving the compact schema;
    // under v30 fanout-fair sorting + round-robin quota, the compact schema runs FIRST and solves in <= 4 expansions!
    const std::string dom_str = R"(
        (define (domain synth-bfws-fanout)
          (:requirements :strips :typing)
          (:types tok - object)
          (:predicates
            (avail ?x - tok)
            (noise0 ?a ?b ?c ?d - tok)
            (noise1 ?a ?b ?c ?d - tok)
            (noise2 ?a ?b ?c ?d - tok)
            (noise3 ?a ?b ?c ?d - tok)
            (noise4 ?a ?b ?c ?d - tok)
            (stage0 ?x - tok)
            (stage1 ?x - tok)
            (stage2 ?x - tok))
          (:action bloat-0
            :parameters (?a ?b ?c ?d - tok)
            :precondition (and (avail ?a) (avail ?b) (avail ?c) (avail ?d))
            :effect (and (noise0 ?a ?b ?c ?d)))
          (:action bloat-1
            :parameters (?a ?b ?c ?d - tok)
            :precondition (and (avail ?a) (avail ?b) (avail ?c) (avail ?d))
            :effect (and (noise1 ?a ?b ?c ?d)))
          (:action bloat-2
            :parameters (?a ?b ?c ?d - tok)
            :precondition (and (avail ?a) (avail ?b) (avail ?c) (avail ?d))
            :effect (and (noise2 ?a ?b ?c ?d)))
          (:action bloat-3
            :parameters (?a ?b ?c ?d - tok)
            :precondition (and (avail ?a) (avail ?b) (avail ?c) (avail ?d))
            :effect (and (noise3 ?a ?b ?c ?d)))
          (:action bloat-4
            :parameters (?a ?b ?c ?d - tok)
            :precondition (and (avail ?a) (avail ?b) (avail ?c) (avail ?d))
            :effect (and (noise4 ?a ?b ?c ?d)))
          (:action step-one
            :parameters (?x - tok)
            :precondition (and (stage0 ?x))
            :effect (and (not (stage0 ?x)) (stage1 ?x)))
          (:action step-two
            :parameters (?x - tok)
            :precondition (and (stage1 ?x))
            :effect (and (not (stage1 ?x)) (stage2 ?x))))
    )";

    std::ostringstream oss;
    oss << "(define (problem bfws-fanout-p)\n(:domain synth-bfws-fanout)\n(:objects";
    for (int i = 0; i < 10; ++i) oss << " k" << i;
    oss << " - tok)\n(:init\n";
    for (int i = 0; i < 10; ++i) oss << " (avail k" << i << ")\n";
    oss << " (stage0 k0))\n(:goal (and (stage2 k0))))\n";

    DomainAST dom = parse_domain_str(dom_str);
    ProblemAST prob = parse_problem_str(oss.str());

    ResourceGuard g(5.0, fixture_memory_mb(1500));
    SearchResult res = detail::v30_test_bfws_burst(dom, prob, g, /*v30_lifted=*/true, 2.0, 200ULL);
    REQ(res.status == SearchStatus::Solved,
        "BFWS with v30 fanout-fair round-robin must immediately solve without starving compact schemas");
    REQ(res.expanded <= 10ULL, "Compact schema must be explored early (<= 10 expansions)");
    REQ(verify_plan_independent(dom, prob, res.plan),
        "BFWS fanout-fair plan must pass independent validator");

    std::cout << "[PASS] test_bfws_fanout_fair_round_robin (expanded=" << res.expanded << ")\n";
}

// ============================================================================
// 6. Audit [M1] Soundness of CoLocMobilityGuard & is_coloc_mobility_dead_end
// ============================================================================
void test_m1_coloc_mobility_soundness() {
    // Domain where an agent can walk forward along a one-way DAG without a vehicle,
    // drive a vehicle anywhere when co-located with it, carry portable equipment only via vehicle,
    // mark a non-DAG goal `(done)` at the final node, or perform an enabler-gated `milestone`.
    const std::string dom_str = R"(
        (define (domain synth-m1-coloc)
          (:requirements :strips :typing)
          (:types runner rover gear node - object)
          (:predicates
            (runner-at ?r - runner ?n - node)
            (rover-at ?v - rover ?n - node)
            (gear-at ?g - gear ?n - node)
            (milestone ?r - runner ?n - node)
            (done)
            (fwd ?n1 ?n2 - node))
          (:action walk-fwd
            :parameters (?r - runner ?n1 ?n2 - node)
            :precondition (and (runner-at ?r ?n1) (fwd ?n1 ?n2))
            :effect (and (not (runner-at ?r ?n1)) (runner-at ?r ?n2)))
          (:action drive
            :parameters (?r - runner ?v - rover ?n1 ?n2 - node)
            :precondition (and (runner-at ?r ?n1) (rover-at ?v ?n1))
            :effect (and (not (runner-at ?r ?n1)) (runner-at ?r ?n2)
                         (not (rover-at ?v ?n1)) (rover-at ?v ?n2)))
          (:action haul-gear
            :parameters (?r - runner ?v - rover ?g - gear ?n1 ?n2 - node)
            :precondition (and (runner-at ?r ?n1) (rover-at ?v ?n1) (gear-at ?g ?n1))
            :effect (and (not (runner-at ?r ?n1)) (runner-at ?r ?n2)
                         (not (rover-at ?v ?n1)) (rover-at ?v ?n2)
                         (not (gear-at ?g ?n1)) (gear-at ?g ?n2)))
          (:action record-milestone
            :parameters (?r - runner ?g - gear ?n1 ?n2 - node)
            :precondition (and (runner-at ?r ?n1) (fwd ?n1 ?n2) (gear-at ?g ?n2))
            :effect (and (not (runner-at ?r ?n1)) (runner-at ?r ?n2)
                         (milestone ?r ?n2)))
          (:action finish
            :parameters (?r - runner ?n - node)
            :precondition (and (runner-at ?r ?n))
            :effect (and (done))))
    )";
    DomainAST dom = parse_domain_str(dom_str);

    // (a) Agent walking forward along DAG to higher-rank P_agent goal with vehicle left behind at n0:
    // MUST NOT be pruned (walking forward n0 -> n1 -> n2 -> n3 solves cleanly!).
    const std::string prob_a_str = R"(
        (define (problem m1-agent-forward)
          (:domain synth-m1-coloc)
          (:objects r0 - runner v0 - rover g0 - gear n0 n1 n2 n3 - node)
          (:init
            (fwd n0 n1) (fwd n1 n2) (fwd n2 n3)
            (runner-at r0 n0) (rover-at v0 n0) (gear-at g0 n0))
          (:goal (and (runner-at r0 n3))))
    )";
    {
        ProblemAST pa = parse_problem_str(prob_a_str);
        ResourceGuard g(5.0, fixture_memory_mb(1500));
        int cg = 0, ep = 0, greq = 0;
        bool is_de = true;
        REQ(detail::v30_test_coloc_dead_end_step(
                dom, pa, g, "walk-fwd", {"r0", "n0", "n1"}, cg, ep, greq, is_de),
            "[M1a] step inspection must succeed");
        REQ(cg == 1 && ep >= 1, "[M1a] must detect CoLocMobilityGuard and vehicle-gated gear-at enabler");
        REQ(!is_de, "[M1a] walking forward toward higher-rank P_agent goal MUST NOT be pruned");

        LiftedOptions opts;
        opts.v30_lifted = true;
        opts.run_gbfs = false;
        SearchResult res = run_lifted(dom, pa, g, opts);
        REQ(res.status == SearchStatus::Solved, "[M1a] forward P_agent goal must solve cleanly");
        REQ(verify_plan_independent(dom, pa, res.plan), "[M1a] plan must validate");
    }

    // (b) Non-DAG goal `(done)` with vehicle left behind at n0: MUST NOT be pruned!
    const std::string prob_b_str = R"(
        (define (problem m1-nondag-goal)
          (:domain synth-m1-coloc)
          (:objects r0 - runner v0 - rover g0 - gear n0 n1 n2 - node)
          (:init
            (fwd n0 n1) (fwd n1 n2)
            (runner-at r0 n0) (rover-at v0 n0) (gear-at g0 n0))
          (:goal (and (done) (runner-at r0 n2))))
    )";
    {
        ProblemAST pb = parse_problem_str(prob_b_str);
        ResourceGuard g(5.0, fixture_memory_mb(1500));
        int cg = 0, ep = 0, greq = 0;
        bool is_de = true;
        REQ(detail::v30_test_coloc_dead_end_step(
                dom, pb, g, "walk-fwd", {"r0", "n0", "n1"}, cg, ep, greq, is_de),
            "[M1b] step inspection must succeed");
        REQ(cg == 1, "[M1b] must detect CoLocMobilityGuard");
        REQ(!is_de, "[M1b] non-DAG goal (done) with vehicle behind MUST NOT be pruned");

        LiftedOptions opts;
        opts.v30_lifted = true;
        opts.run_gbfs = false;
        SearchResult res = run_lifted(dom, pb, g, opts);
        REQ(res.status == SearchStatus::Solved, "[M1b] non-DAG goal must solve cleanly");
        REQ(verify_plan_independent(dom, pb, res.plan), "[M1b] plan must validate");
    }

    // (c) Enabler-gated goal `(milestone r0 n2)` requiring vehicle-moved `(gear-at ?g n2)`:
    // Walking r0 from n0 -> n1 leaving v0 at n0 (with gear-at g0 n0, NOT at n2) IS provably dead-end!
    const std::string prob_c_str = R"(
        (define (problem m1-enabler-dead-end)
          (:domain synth-m1-coloc)
          (:objects r0 - runner v0 - rover g0 - gear n0 n1 n2 - node)
          (:init
            (fwd n0 n1) (fwd n1 n2)
            (runner-at r0 n0) (rover-at v0 n0) (gear-at g0 n0))
          (:goal (and (milestone r0 n2))))
    )";
    {
        ProblemAST pc = parse_problem_str(prob_c_str);
        ResourceGuard g(5.0, fixture_memory_mb(1500));
        int cg = 0, ep = 0, greq = 0;
        bool is_de = false;
        REQ(detail::v30_test_coloc_dead_end_step(
                dom, pc, g, "walk-fwd", {"r0", "n0", "n1"}, cg, ep, greq, is_de),
            "[M1c] step inspection must succeed");
        REQ(cg == 1 && ep >= 1 && greq >= 1,
            "[M1c] must detect goal_pred_requires_enabler(milestone -> gear-at)");
        REQ(is_de, "[M1c] stranding rover with no gear at goal MUST be soundly pruned");
    }

    // (c2) Same enabler-gated goal, EXCEPT gear-at g0 n2 ALREADY sits at n2:
    // Walking r0 n0 -> n1 -> record-milestone at n2 is solvable, so MUST NOT be pruned!
    const std::string prob_c2_str = R"(
        (define (problem m1-enabler-already-present)
          (:domain synth-m1-coloc)
          (:objects r0 - runner v0 - rover g0 - gear n0 n1 n2 - node)
          (:init
            (fwd n0 n1) (fwd n1 n2)
            (runner-at r0 n0) (rover-at v0 n0) (gear-at g0 n2))
          (:goal (and (milestone r0 n2))))
    )";
    {
        ProblemAST pc2 = parse_problem_str(prob_c2_str);
        ResourceGuard g(5.0, fixture_memory_mb(1500));
        int cg = 0, ep = 0, greq = 0;
        bool is_de = true;
        REQ(detail::v30_test_coloc_dead_end_step(
                dom, pc2, g, "walk-fwd", {"r0", "n0", "n1"}, cg, ep, greq, is_de),
            "[M1c2] step inspection must succeed");
        REQ(!is_de, "[M1c2] when enabler already sits at goal location, MUST NOT be pruned");
    }

    // (d) Case (i) vehicle goal & Case (ii) backward agent goal (grk < cur_ag_rk) ARE soundly pruned!
    const std::string prob_d1_str = R"(
        (define (problem m1-veh-goal)
          (:domain synth-m1-coloc)
          (:objects r0 - runner v0 - rover g0 - gear n0 n1 n2 - node)
          (:init (fwd n0 n1) (fwd n1 n2) (runner-at r0 n0) (rover-at v0 n0) (gear-at g0 n0))
          (:goal (and (rover-at v0 n2))))
    )";
    const std::string prob_d2_str = R"(
        (define (problem m1-agent-back-goal)
          (:domain synth-m1-coloc)
          (:objects r0 - runner v0 - rover g0 - gear n0 n1 n2 - node)
          (:init (fwd n0 n1) (fwd n1 n2) (runner-at r0 n1) (rover-at v0 n1) (gear-at g0 n0))
          (:goal (and (runner-at r0 n0))))
    )";
    {
        ResourceGuard g(5.0, fixture_memory_mb(1500));
        int cg = 0, ep = 0, greq = 0;
        bool is_de = false;
        REQ(detail::v30_test_coloc_dead_end_step(
                dom, parse_problem_str(prob_d1_str), g, "walk-fwd", {"r0", "n0", "n1"},
                cg, ep, greq, is_de),
            "[M1d1] step inspection must succeed");
        REQ(is_de, "[M1d1] unsatisfied vehicle goal when min_ag_rk > max_vh_rk MUST be pruned");

        is_de = false;
        REQ(detail::v30_test_coloc_dead_end_step(
                dom, parse_problem_str(prob_d2_str), g, "walk-fwd", {"r0", "n1", "n2"},
                cg, ep, greq, is_de),
            "[M1d2] step inspection must succeed");
        REQ(is_de, "[M1d2] unsatisfied agent goal with grk < cur_ag_rk when min_ag_rk > max_vh_rk MUST be pruned");
    }

    // (e) Action checking veh_p(?v, ?other_loc) NOT co-located at deleted agent loc ?l1
    // MUST NOT be falsely treated as vehicle-gated!
    const std::string dom_noncoloc_str = R"(
        (define (domain synth-m1-noncoloc-veh)
          (:requirements :strips :typing)
          (:types runner rover node - object)
          (:predicates
            (runner-at ?r - runner ?n - node)
            (rover-at ?v - rover ?n - node)
            (fwd ?n1 ?n2 - node))
          (:action walk-fwd
            :parameters (?r - runner ?n1 ?n2 - node)
            :precondition (and (runner-at ?r ?n1) (fwd ?n1 ?n2))
            :effect (and (not (runner-at ?r ?n1)) (runner-at ?r ?n2)))
          (:action drive
            :parameters (?r - runner ?v - rover ?n1 ?n2 - node)
            :precondition (and (runner-at ?r ?n1) (rover-at ?v ?n1))
            :effect (and (not (runner-at ?r ?n1)) (runner-at ?r ?n2)
                         (not (rover-at ?v ?n1)) (rover-at ?v ?n2)))
          (:action remote-teleport-runner
            :parameters (?r - runner ?v - rover ?n1 ?n2 ?n3 - node)
            :precondition (and (runner-at ?r ?n1) (rover-at ?v ?n3))
            :effect (and (not (runner-at ?r ?n1)) (runner-at ?r ?n2))))
    )";
    const std::string prob_nc_str = R"(
        (define (problem m1-noncoloc-p)
          (:domain synth-m1-noncoloc-veh)
          (:objects r0 - runner v0 - rover n0 n1 n2 - node)
          (:init (fwd n0 n1) (fwd n1 n2) (runner-at r0 n0) (rover-at v0 n0))
          (:goal (and (rover-at v0 n2))))
    )";
    {
        ResourceGuard g(5.0, fixture_memory_mb(1500));
        int ac = 0, cg = 0, ci = 0, rf = 0, nr = 0, cs = 0;
        REQ(detail::v30_test_compile_inspect(
                parse_domain_str(dom_noncoloc_str), parse_problem_str(prob_nc_str), g,
                true, ac, cg, ci, rf, nr, cs),
            "[M1e] compile_inspect must succeed");
        REQ(cg == 0, "[M1e] non-colocated veh_p(?v, ?n3) action must prevent CoLocMobilityGuard detection");
    }

    std::cout << "[PASS] test_m1_coloc_mobility_soundness\n";
}

// ============================================================================
// 7. trim_agenda_undo_log with txn.active == true & Bug 2D fast_post_ground
// ============================================================================
void test_trim_undo_log_and_bug2d_fpg() {
    // Case 1: txn.active == true, goal_commits empty -> must cut [0, txn_undo_mark) and preserve active suffix!
    {
        std::vector<int> log(100);
        for (int i = 0; i < 100; ++i) log[static_cast<std::size_t>(i)] = i;
        std::vector<std::size_t> commits;
        std::size_t txn_mark = 70;
        int active_goal = 42;
        std::size_t active_mark = 50; // < cut (70), must reset active_goal = -1
        const std::size_t cut = detail::v30_test_trim_undo_log(
            log, commits, /*txn_active=*/true, txn_mark, active_goal, active_mark,
            /*goal_backtracks=*/0, /*max_goal_backtracks=*/6, /*max_undo_log=*/64);
        REQ(cut == 70ULL, "Empty commits with txn.active must cut exact prefix up to txn.undo_mark");
        REQ(txn_mark == 0ULL, "txn.undo_mark must shift to 0");
        REQ(log.size() == 30ULL && log.front() == 70 && log.back() == 99,
            "Active txn suffix [70, 100) must be preserved verbatim");
        REQ(active_goal == -1 && active_mark == 0ULL,
            "active_commit_goal with undo_mark < cut must reset to -1");
    }

    // Case 2: txn.active == true, goal_commits non-empty where commit mark > txn_mark -> clamp cut to txn_mark!
    {
        std::vector<int> log(120);
        for (int i = 0; i < 120; ++i) log[static_cast<std::size_t>(i)] = 1000 + i;
        std::vector<std::size_t> commits = {10, 30, 65}; // min_cut = 120 - 64 = 56 -> commit 65 clamped to txn_mark=50!
        std::size_t txn_mark = 50;
        int active_goal = 7;
        std::size_t active_mark = 80; // >= cut (50), must shift to 30
        const std::size_t cut = detail::v30_test_trim_undo_log(
            log, commits, /*txn_active=*/true, txn_mark, active_goal, active_mark,
            /*goal_backtracks=*/0, /*max_goal_backtracks=*/6, /*max_undo_log=*/64);
        REQ(cut == 50ULL, "Cut must be clamped to txn.undo_mark when commit mark > txn.undo_mark");
        REQ(txn_mark == 0ULL, "txn.undo_mark must shift by cut to 0");
        REQ(log.size() == 70ULL && log.front() == 1050 && log.back() == 1119,
            "Active txn suffix [50, 120) must be preserved verbatim");
        REQ(commits.size() == 1ULL && commits[0] == 15ULL,
            "Commits < cut dropped and kept commit shifted by cut (65 - 50 = 15)");
        REQ(active_goal == 7 && active_mark == 30ULL,
            "active_commit_undo_mark >= cut must shift by cut (80 - 50 = 30)");
    }

    // Case 3: Repeated appends under txn.active == true with advancing txn_mark -> zero unbounded growth / thrash!
    {
        std::vector<int> log;
        std::vector<std::size_t> commits;
        std::size_t txn_mark = 0;
        int active_goal = -1;
        std::size_t active_mark = 0;
        for (int round = 0; round < 50; ++round) {
            txn_mark = log.size();
            for (int k = 0; k < 20; ++k) log.push_back(round * 100 + k);
            detail::v30_test_trim_undo_log(
                log, commits, /*txn_active=*/true, txn_mark, active_goal, active_mark,
                /*goal_backtracks=*/0, /*max_goal_backtracks=*/6, /*max_undo_log=*/64);
            REQ(log.size() <= 84ULL, "Trimmed undo log must stay strictly bounded across long active txns");
            REQ(log.size() - txn_mark == 20ULL && log[txn_mark] == round * 100,
                "Current active txn window must remain intact after every trim");
        }
    }

    // Case 4: Bug 2D fast_post_ground=true retains approx_diameter, src_counter_pred,
    // src_counter_has_increaser, and counter_supply_preds when v30_lifted=true (and NOT when false)!
    const std::string dom_ref_str = R"(
        (define (domain synth-fpg-refill)
          (:requirements :strips :typing :equality :negative-preconditions)
          (:types stop charge slot movable - object
                  mover parcel - movable)
          (:predicates
            (pos ?m - movable ?s - stop)
            (road ?s1 ?s2 - stop)
            (energy ?s - stop ?e - charge)
            (enext ?e1 ?e2 - charge)
            (aboard ?p - parcel ?v - mover)
            (room ?v - mover ?k - slot)
            (snext ?k1 ?k2 - slot))
          (:action travel
            :parameters (?v - mover ?s1 ?s2 - stop ?e1 ?e2 - charge)
            :precondition (and (pos ?v ?s1) (road ?s1 ?s2)
                               (energy ?s1 ?e1) (enext ?e2 ?e1))
            :effect (and (not (pos ?v ?s1)) (pos ?v ?s2)
                         (not (energy ?s1 ?e1)) (energy ?s1 ?e2)))
          (:action board
            :parameters (?p - parcel ?v - mover ?s - stop ?k1 ?k2 - slot)
            :precondition (and (pos ?p ?s) (pos ?v ?s) (room ?v ?k1) (snext ?k2 ?k1))
            :effect (and (not (pos ?p ?s)) (aboard ?p ?v)
                         (not (room ?v ?k1)) (room ?v ?k2)))
          (:action unboard
            :parameters (?p - parcel ?v - mover ?s - stop ?k1 ?k2 - slot)
            :precondition (and (aboard ?p ?v) (pos ?v ?s) (room ?v ?k1) (snext ?k1 ?k2))
            :effect (and (not (aboard ?p ?v)) (pos ?p ?s)
                         (not (room ?v ?k1)) (room ?v ?k2)))
          (:action siphon
            :parameters (?s1 ?s2 - stop ?a1 ?a2 ?a3 ?b1 ?b2 - charge)
            :precondition (and (not (= ?s1 ?s2))
                               (energy ?s1 ?a1) (enext ?a2 ?a1) (enext ?a3 ?a2)
                               (energy ?s2 ?b1) (enext ?b1 ?b2))
            :effect (and (not (energy ?s1 ?a1)) (energy ?s1 ?a2)
                         (not (energy ?s2 ?b1)) (energy ?s2 ?b2))))
    )";
    const std::string prob_ref_str = R"(
        (define (problem fpg-refill-p)
          (:domain synth-fpg-refill)
          (:objects
            n0 n1 n2 n3 n4 n5 - stop
            e0 e1 e2 e3 - charge
            k0 k1 k2 k3 k4 - slot
            v0 v1 - mover
            p0 p1 p2 - parcel)
          (:init
            (enext e0 e1) (enext e1 e2) (enext e2 e3)
            (snext k0 k1) (snext k1 k2) (snext k2 k3) (snext k3 k4)
            (road n0 n1) (road n1 n0) (road n1 n2) (road n2 n1)
            (road n2 n3) (road n3 n2) (road n3 n4) (road n4 n3) (road n4 n5) (road n5 n4)
            (energy n0 e2) (energy n1 e2) (energy n2 e2) (energy n3 e2) (energy n4 e2) (energy n5 e2)
            (pos v0 n0) (room v0 k3)
            (pos v1 n5) (room v1 k1)
            (aboard p0 v0) (pos p1 n1) (pos p2 n2))
          (:goal (and (pos p0 n5) (pos p1 n4) (pos p2 n5))))
    )";
    {
        DomainAST dr = parse_domain_str(dom_ref_str);
        ProblemAST pr = parse_problem_str(prob_ref_str);
        ResourceGuard g(10.0, fixture_memory_mb(1500));

        int diam0 = 0, rf0 = 0, nr0 = 0, cs0 = 0;
        REQ(detail::v30_test_compile_inspect_fpg(dr, pr, g, /*v30=*/false, /*fpg=*/true,
                                                 diam0, rf0, nr0, cs0),
            "fpg inspect(v30=false) must succeed");
        REQ(diam0 == 0 && rf0 == 0 && nr0 == 0 && cs0 == 0,
            "v30=false with fast_post_ground=true must keep v29 skip behavior");

        int diam1 = 0, rf1 = 0, nr1 = 0, cs1 = 0;
        REQ(detail::v30_test_compile_inspect_fpg(dr, pr, g, /*v30=*/true, /*fpg=*/true,
                                                 diam1, rf1, nr1, cs1),
            "fpg inspect(v30=true) must succeed");
        REQ(diam1 >= 4 && rf1 >= 1 && nr1 == 0 && cs1 >= 1,
            "v30=true with fast_post_ground=true must populate approx_diameter, src_counter, and supply preds");

        // Also solve multi-vehicle shared-predicate carrier task (p0 onboard v0 while idle v1 sits at dst n5!)
        // exercising Bugs 2A, 2B, 2C, 2E (anchor suppression, active sweep preference, cap refresh).
        LiftedOptions opts;
        opts.v30_lifted = true;
        opts.run_gbfs = false;
        SearchResult res = run_lifted(dr, pr, g, opts);
        REQ(res.status == SearchStatus::Solved,
            "Multi-vehicle shared-pred carrier sweep with onboard cargo + parked idle vehicle at dst must solve");
        REQ(verify_plan_independent(dr, pr, res.plan),
            "Multi-vehicle carrier sweep plan must pass independent validator");
    }

    std::cout << "[PASS] test_trim_undo_log_and_bug2d_fpg\n";
}

} // namespace

int main() {
    test_branch_1a_guarded_depot_serialization();
    test_branch_1b_multi_cell_sink_packing();
    test_wavefront_and_coloc_mobility_guard();
    test_carrier_coload_and_non_refillable_sweep();
    test_bfws_fanout_fair_round_robin();
    test_m1_coloc_mobility_soundness();
    test_trim_undo_log_and_bug2d_fpg();
    std::cout << "ALL v0.30 Pillar 3 (lifted_graph) tests passed!\n";
    return 0;
}
