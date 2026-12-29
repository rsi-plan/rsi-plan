#include "lifted.hpp"
#include "parser.hpp"
#include "resource_guard.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

using namespace autoplan;

void check(bool value, const char* msg) {
    if (!value) {
        std::cerr << "FAILED: " << msg << "\n";
        std::abort();
    }
}

int main() {
    ResourceGuard guard(10.0);

    // 1. Typed multi-goal logistics-like delivery with action costs (tests LiftedAgenda + static fluents)
    const std::string deliv_domain = R"(
        (define (domain deliv)
          (:requirements :strips :typing :action-costs)
          (:types truck pkg loc - object)
          (:predicates (at-t ?t - truck ?l - loc)
                       (at-p ?p - pkg ?l - loc)
                       (in ?p - pkg ?t - truck)
                       (road ?a ?b - loc))
          (:functions (total-cost) - number (dist ?a ?b - loc) - number)
          (:action drive
            :parameters (?t - truck ?a ?b - loc)
            :precondition (and (at-t ?t ?a) (road ?a ?b))
            :effect (and (not (at-t ?t ?a)) (at-t ?t ?b) (increase (total-cost) (dist ?a ?b))))
          (:action load
            :parameters (?p - pkg ?t - truck ?l - loc)
            :precondition (and (at-p ?p ?l) (at-t ?t ?l))
            :effect (and (not (at-p ?p ?l)) (in ?p ?t) (increase (total-cost) 1)))
          (:action unload
            :parameters (?p - pkg ?t - truck ?l - loc)
            :precondition (and (in ?p ?t) (at-t ?t ?l))
            :effect (and (not (in ?p ?t)) (at-p ?p ?l) (increase (total-cost) 1))))
    )";
    const std::string deliv_problem = R"(
        (define (problem d1) (:domain deliv)
          (:objects t1 - truck p1 p2 - pkg l1 l2 l3 - loc)
          (:init (at-t t1 l1) (at-p p1 l1) (at-p p2 l2)
                 (road l1 l2) (road l2 l3) (road l3 l2) (road l2 l1)
                 (= (total-cost) 0) (= (dist l1 l2) 5) (= (dist l2 l3) 3)
                 (= (dist l3 l2) 3) (= (dist l2 l1) 5))
          (:goal (and (at-p p1 l3) (at-p p2 l1)))
          (:metric minimize (total-cost)))
    )";
    {
        auto d = parse_domain_str(deliv_domain);
        auto p = parse_problem_str(deliv_problem);
        validate_semantics(d, p);
        check(is_lifted_eligible(d, p), "deliv eligible");
        auto res = run_lifted(d, p, guard);
        check(res.status == SearchStatus::Solved, "deliv solved");
        check(!res.plan.empty() && res.plan_cost > 0.0, "deliv cost computed");
    }

    // 2. Negative preconditions, inequality, and negative goals (tests LiftedGBFS/BFWS)
    const std::string neg_domain = R"(
        (define (domain negtest)
          (:requirements :strips :typing :equality :negative-preconditions :action-costs)
          (:types item - object)
          (:predicates (has ?x - item) (locked ?x - item) (done ?x - item))
          (:functions (total-cost) - number)
          (:action unlock
            :parameters (?x - item)
            :precondition (locked ?x)
            :effect (and (not (locked ?x)) (increase (total-cost) 2)))
          (:action finish
            :parameters (?x ?y - item)
            :precondition (and (has ?x) (not (locked ?x)) (not (= ?x ?y)))
            :effect (and (done ?x) (not (has ?x)) (increase (total-cost) 3))))
    )";
    const std::string neg_problem = R"(
        (define (problem neg1) (:domain negtest)
          (:objects a b - item)
          (:init (has a) (locked a) (= (total-cost) 0))
          (:goal (and (done a) (not (has a))))
          (:metric minimize (total-cost)))
    )";
    {
        auto d = parse_domain_str(neg_domain);
        auto p = parse_problem_str(neg_problem);
        validate_semantics(d, p);
        check(is_lifted_eligible(d, p), "negtest eligible");
        auto res = run_lifted(d, p, guard);
        check(res.status == SearchStatus::Solved, "negtest solved");
        check(res.plan.size() == 2, "negtest len 2");
        check(res.plan_cost == 5.0, "negtest cost 5");
    }

    // 3. Ineligible task with conditional effects must be cleanly rejected
    // 3. Conditional effects ARE supported in v0.16 lifted ADL, while derived predicates remain ineligible
    const std::string ce_domain = R"(
        (define (domain cetest)
          (:requirements :strips :conditional-effects)
          (:predicates (p) (q))
          (:action a
            :parameters ()
            :precondition (and)
            :effect (when (p) (q))))
    )";
    const std::string ce_problem = R"(
        (define (problem ce1) (:domain cetest) (:init (p)) (:goal (q)))
    )";
    {
        auto d = parse_domain_str(ce_domain);
        auto p = parse_problem_str(ce_problem);
        check(is_lifted_eligible(d, p), "cond effects eligible in v0.16");
        validate_semantics(d, p);
        auto res = run_lifted(d, p, guard);
        check(res.status == SearchStatus::Solved && res.plan.size() == 1, "cond effect lifted solve");
    }
    const std::string derived_domain = R"(
        (define (domain drvtest)
          (:requirements :strips :derived-predicates)
          (:predicates (p) (q))
          (:derived (q) (p))
          (:action a :parameters () :precondition (and) :effect (p)))
    )";
    const std::string derived_problem = R"(
        (define (problem drv1) (:domain drvtest) (:init) (:goal (q)))
    )";
    {
        auto d = parse_domain_str(derived_domain);
        auto p = parse_problem_str(derived_problem);
        check(!is_lifted_eligible(d, p), "derived predicates ineligible");
    }

    // 4. Unsolvable task must return Unsolvable
    const std::string unsat_problem = R"(
        (define (problem neg_unsat) (:domain negtest)
          (:objects a - item)
          (:init (has a) (= (total-cost) 0))
          (:goal (done a))
          (:metric minimize (total-cost)))
    )";
    {
        auto d = parse_domain_str(neg_domain);
        auto p = parse_problem_str(unsat_problem);
        validate_semantics(d, p);
        auto res = run_lifted(d, p, guard);
        check(res.status == SearchStatus::Unsolvable, "unsat proved unsolvable");
    }

    // 5. Ground-heavy schemas (hundreds of ground preconditions & ground adds) must compile
    //    in <50ms with tiny memory and solve cleanly without Cartesian ForwardRule blowup!
    {
        std::ostringstream dom;
        dom << "(define (domain ground_heavy)\n"
            << "  (:requirements :strips :typing)\n"
            << "  (:types obj - object)\n"
            << "  (:constants";
        for (int i = 0; i < 150; ++i) dom << " o" << i;
        dom << " - obj)\n"
            << "  (:predicates (p0 ?x - obj) (p1 ?x - obj) (p2 ?x - obj)"
            << " (p3 ?x - obj) (p4 ?x - obj) (done))\n";
        // 6 schemas, each with 300 ground fluent preconditions and 300 ground add effects
        // (would produce 540,000 Cartesian ForwardRules before grouping).
        for (int s = 0; s < 6; ++s) {
            dom << "  (:action big" << s << "\n"
                << "    :parameters ()\n"
                << "    :precondition (and";
            for (int i = 0; i < 100; ++i) {
                dom << " (p0 o" << i << ") (p1 o" << i << ") (p2 o" << i << ")";
            }
            dom << ")\n"
                << "    :effect (and";
            for (int i = 0; i < 150; ++i) {
                dom << " (p3 o" << i << ") (p4 o" << i << ")";
            }
            dom << "))\n";
        }
        dom << "  (:action finish\n"
            << "    :parameters ()\n"
            << "    :precondition (and (p3 o149) (p4 o149))\n"
            << "    :effect (done)))\n";

        std::ostringstream prob;
        prob << "(define (problem gh1) (:domain ground_heavy)\n"
             << "  (:init";
        for (int i = 0; i < 100; ++i) {
            prob << " (p0 o" << i << ") (p1 o" << i << ") (p2 o" << i << ")";
        }
        prob << ")\n"
             << "  (:goal (done)))\n";

        auto d = parse_domain_str(dom.str());
        auto p = parse_problem_str(prob.str());
        validate_semantics(d, p);
        check(is_lifted_eligible(d, p), "ground_heavy eligible");

        ResourceGuard gh_guard(5.0);
        LiftedOptions opts;
        opts.run_agenda = false; // exercise grouped ForwardRules inside LiftedBFWS/GBFS
        opts.run_gbfs = true;
        opts.lifted_bfws = true;
        const std::size_t rss_before = gh_guard.current_rss_bytes();
        const auto t0 = std::chrono::steady_clock::now();
        auto res = run_lifted(d, p, gh_guard, opts);
        const double elapsed_ms =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        const std::size_t rss_after = gh_guard.current_rss_bytes();
        const std::size_t rss_delta_mb =
            (rss_after > rss_before) ? ((rss_after - rss_before) >> 20) : 0ULL;
        check(res.status == SearchStatus::Solved, "ground_heavy solved");
        check(res.plan.size() == 2, "ground_heavy plan len 2");
        check(elapsed_ms < 50.0, "ground_heavy compile+solve < 50ms");
        check(rss_delta_mb < 64ULL, "ground_heavy tiny memory");
    }

    // 6. LiftedOptions::lifted_bfws solves and verifies multi-step delete-interaction task
    {
        const std::string bfws_domain = R"(
            (define (domain lockgrid)
              (:requirements :strips :typing :negative-preconditions)
              (:types room key - object)
              (:predicates (at ?r - room) (adj ?a ?b - room)
                           (key-at ?k - key ?r - room) (holding ?k - key) (hand-empty)
                           (locked ?r - room) (opens ?k - key ?r - room)
                           (visited ?r - room))
              (:action move
                :parameters (?a ?b - room)
                :precondition (and (at ?a) (adj ?a ?b) (not (locked ?b)))
                :effect (and (not (at ?a)) (at ?b) (visited ?b)))
              (:action pickup
                :parameters (?k - key ?r - room)
                :precondition (and (at ?r) (key-at ?k ?r) (hand-empty))
                :effect (and (not (key-at ?k ?r)) (not (hand-empty)) (holding ?k)))
              (:action drop
                :parameters (?k - key ?r - room)
                :precondition (and (at ?r) (holding ?k))
                :effect (and (key-at ?k ?r) (hand-empty) (not (holding ?k))))
              (:action unlock
                :parameters (?k - key ?a ?b - room)
                :precondition (and (at ?a) (adj ?a ?b) (holding ?k) (opens ?k ?b) (locked ?b))
                :effect (not (locked ?b))))
        )";
        const std::string bfws_problem = R"(
            (define (problem lg1) (:domain lockgrid)
              (:objects r1 r2 r3 r4 - room k1 k2 - key)
              (:init (at r1) (visited r1) (hand-empty)
                     (adj r1 r2) (adj r2 r1) (adj r2 r3) (adj r3 r2) (adj r3 r4) (adj r4 r3)
                     (key-at k1 r1) (key-at k2 r2)
                     (locked r2) (locked r4)
                     (opens k1 r2) (opens k2 r4))
              (:goal (and (visited r4) (at r1) (hand-empty))))
        )";
        auto d = parse_domain_str(bfws_domain);
        auto p = parse_problem_str(bfws_problem);
        validate_semantics(d, p);

        LiftedOptions opts_bfws;
        opts_bfws.run_agenda = false;
        opts_bfws.run_gbfs = true;
        opts_bfws.lifted_bfws = true;
        auto res1 = run_lifted(d, p, guard, opts_bfws);
        check(res1.status == SearchStatus::Solved, "lifted_bfws solved lockgrid");
        check(!res1.plan.empty(), "lifted_bfws non-empty plan");
        check(std::string(res1.phase) == "lifted_bfws", "lifted_bfws phase used");

        LiftedOptions opts_nobfws = opts_bfws;
        opts_nobfws.lifted_bfws = false;
        auto res2 = run_lifted(d, p, guard, opts_nobfws);
        check(res2.status == SearchStatus::Solved, "lifted_gbfs without bfws solved lockgrid");
        check(std::string(res2.phase) == "lifted_gbfs", "lifted_gbfs phase used");
    }

    // 7. Truncated successor generation must NEVER return Unsolvable (even on empty open list!)
    {
        std::ostringstream dom;
        dom << "(define (domain trunc_sound)\n"
            << "  (:requirements :strips :typing :equality :conditional-effects :negative-preconditions)\n"
            << "  (:types item - object)\n"
            << "  (:constants o59 - item)\n"
            << "  (:predicates (flag))\n"
            << "  (:action try-pair\n"
            << "    :parameters (?x ?y - item)\n"
            << "    :precondition (flag)\n"
            << "    :effect (when (and (= ?x o59) (= ?y o59)) (not (flag)))))\n";
        std::ostringstream prob;
        prob << "(define (problem ts1) (:domain trunc_sound)\n"
             << "  (:objects";
        for (int i = 0; i < 59; ++i) prob << " o" << i;
        prob << " - item)\n"
             << "  (:init (flag))\n"
             << "  (:goal (not (flag))))\n";

        auto d = parse_domain_str(dom.str());
        auto p = parse_problem_str(prob.str());
        validate_semantics(d, p);
        check(is_lifted_eligible(d, p), "trunc_sound eligible");

        for (bool bfws_flag : {true, false}) {
            LiftedOptions opts;
            opts.run_agenda = false;
            opts.run_gbfs = true;
            opts.lifted_bfws = bfws_flag;
            auto res = run_lifted(d, p, guard, opts);
            check(res.status != SearchStatus::Unsolvable,
                  "truncated successor generation must never return Unsolvable");
        }
    }

    // 8. Schema starvation prevention: multiple explosive no-op schemas must not starve a valid schema
    {
        std::ostringstream dom;
        dom << "(define (domain no_starve)\n"
            << "  (:requirements :strips :typing :negative-preconditions)\n"
            << "  (:types item - object)\n"
            << "  (:predicates (flag))\n";
        for (int s = 0; s < 5; ++s) {
            dom << "  (:action spam" << s << "\n"
                << "    :parameters (?x ?y - item)\n"
                << "    :precondition (flag)\n"
                << "    :effect (and))\n";
        }
        dom << "  (:action win\n"
            << "    :parameters ()\n"
            << "    :precondition (flag)\n"
            << "    :effect (not (flag))))\n";
        std::ostringstream prob;
        prob << "(define (problem ns1) (:domain no_starve)\n"
             << "  (:objects";
        for (int i = 0; i < 60; ++i) prob << " o" << i;
        prob << " - item)\n"
             << "  (:init (flag))\n"
             << "  (:goal (not (flag))))\n";

        auto d = parse_domain_str(dom.str());
        auto p = parse_problem_str(prob.str());
        validate_semantics(d, p);

        LiftedOptions opts;
        opts.run_agenda = false;
        opts.run_gbfs = true;
        opts.lifted_bfws = true;
        auto res = run_lifted(d, p, guard, opts);
        check(res.status == SearchStatus::Solved && res.plan.size() == 1,
              "no_starve solved in 1 step without schema starvation");
    }

    std::cout << "Lifted tests passed\n";
    return 0;
}
