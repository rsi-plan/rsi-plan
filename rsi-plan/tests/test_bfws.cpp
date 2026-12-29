#include "bfws.hpp"
#include "fdr.hpp"
#include "grounder.hpp"
#include "landmarks.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"
#include "successor_generator.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace autoplan;

void check(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "FAILED: " << msg << "\n";
        std::abort();
    }
}

int main() {
    ResourceGuard guard(10.0);

    // 1. Classic 6-block Blocksworld (width <= 2, tests 1-BFWS/2-BFWS with landmarks + R_G)
    const std::string bw_domain = R"(
        (define (domain bw)
          (:requirements :strips)
          (:predicates (on ?x ?y) (ontable ?x) (clear ?x) (holding ?x) (handempty))
          (:action pick-up
            :parameters (?x)
            :precondition (and (clear ?x) (ontable ?x) (handempty))
            :effect (and (not (ontable ?x)) (not (clear ?x)) (not (handempty)) (holding ?x)))
          (:action put-down
            :parameters (?x)
            :precondition (holding ?x)
            :effect (and (not (holding ?x)) (clear ?x) (handempty) (ontable ?x)))
          (:action stack
            :parameters (?x ?y)
            :precondition (and (holding ?x) (clear ?y))
            :effect (and (not (holding ?x)) (not (clear ?y)) (clear ?x) (handempty) (on ?x ?y)))
          (:action unstack
            :parameters (?x ?y)
            :precondition (and (on ?x ?y) (clear ?x) (handempty))
            :effect (and (holding ?x) (clear ?y) (not (clear ?x)) (not (handempty)) (not (on ?x ?y)))))
    )";
    const std::string bw_problem = R"(
        (define (problem bw6) (:domain bw)
          (:objects a b c d e f)
          (:init (handempty) (ontable a) (on b a) (on c b) (clear c)
                 (ontable d) (on e d) (on f e) (clear f))
          (:goal (and (on a b) (on b c) (on c d) (on d e) (on e f))))
    )";
    {
        auto d = parse_domain_str(bw_domain);
        auto p = parse_problem_str(bw_problem);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

        SearchResult res;
        BfwsOptions opts;
        opts.max_width = 2;
        opts.prune_above_width = true;
        opts.use_landmarks = true;
        check(eng.run(task.initial_state, opts, res), "bw6 solved by 2-bfws");
        check(res.status == SearchStatus::Solved, "bw6 status solved");
        check(!res.plan.empty(), "bw6 non-empty plan");
    }

    // 2. Negative preconditions, conditional effects, and action costs
    const std::string ce_domain = R"(
        (define (domain ce-bfws)
          (:requirements :strips :negative-preconditions :conditional-effects :action-costs)
          (:predicates (a) (b) (c) (flag))
          (:functions (total-cost) - number)
          (:action step1
            :parameters ()
            :precondition (not (flag))
            :effect (and (a) (when (a) (b)) (increase (total-cost) 3)))
          (:action step2
            :parameters ()
            :precondition (a)
            :effect (and (flag) (when (a) (c)) (increase (total-cost) 4))))
    )";
    const std::string ce_problem = R"(
        (define (problem ce1) (:domain ce-bfws)
          (:init (= (total-cost) 0))
          (:goal (and (c) (not (b))))
          (:metric minimize (total-cost)))
    )";
    {
        auto d = parse_domain_str(ce_domain);
        auto p = parse_problem_str(ce_problem);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

        SearchResult res;
        BfwsOptions opts;
        opts.max_width = 2;
        opts.prune_above_width = false;
        check(eng.run(task.initial_state, opts, res), "ce1 solved by dual-bfws");
        check(res.status == SearchStatus::Solved, "ce1 status solved");
        check(res.plan.size() == 2 && res.plan_cost == 7.0, "ce1 exact cost 7");
    }

    // 3. Unsolvable task must return false in incomplete k-BFWS and Unsolvable in complete Dual-BFWS
    const std::string unsat_domain = R"(
        (define (domain unsat)
          (:requirements :strips)
          (:predicates (p) (q) (r))
          (:action toggle
            :parameters ()
            :precondition (p)
            :effect (and (not (p)) (q)))
          (:action back
            :parameters ()
            :precondition (q)
            :effect (and (not (q)) (p))))
    )";
    const std::string unsat_problem = R"(
        (define (problem u1) (:domain unsat)
          (:init (p))
          (:goal (r)))
    )";
    {
        auto d = parse_domain_str(unsat_domain);
        auto p = parse_problem_str(unsat_problem);
        validate_semantics(d, p);
        auto task = ground_task(d, p, guard);
        FDREncoder fdr(task, guard);
        SuccessorGenerator sg(task, fdr);
        LandmarkGraph lm(task, guard, &fdr);
        BfwsEngine eng(task, fdr, sg, nullptr, lm, guard);

        SearchResult res1;
        BfwsOptions opts1;
        opts1.max_width = 1;
        opts1.prune_above_width = true;
        check(!eng.run(task.initial_state, opts1, res1), "unsat incomplete 1-bfws returns false");

        SearchResult res2;
        BfwsOptions opts2;
        opts2.max_width = 2;
        opts2.prune_above_width = false;
        check(eng.run(task.initial_state, opts2, res2), "unsat complete dual-bfws returns true");
        check(res2.status == SearchStatus::Unsolvable, "unsat proved unsolvable");
    }

    std::cout << "BFWS tests passed\n";
    return 0;
}
