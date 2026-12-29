#!/usr/bin/env python3
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

_PARENTS = Path(__file__).resolve().parents
REPO_ROOT = _PARENTS[3] if len(_PARENTS) > 3 else _PARENTS[-1]
REPO_IVAL = REPO_ROOT / "experiments" / "ival" / "build" / "ival"
REPO_VAL = REPO_ROOT / "experiments" / "val" / "build" / "Release" / "bin" / "Validate"
VALIDATE = (
    os.environ.get("VALIDATE")
    or (str(REPO_IVAL) if REPO_IVAL.exists() else None)
    or (str(REPO_VAL) if REPO_VAL.exists() else None)
    or shutil.which("ival")
    or shutil.which("Validate")
    or shutil.which("validate")
    or "/usr/local/bin/validate"
)
LEGACY_VALIDATE = str(REPO_VAL) if REPO_VAL.exists() else None


def run_cmd(cmd):
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)


def check_validator(validator_bin, domain_p, problem_p, plan_p):
    res = run_cmd([validator_bin, str(domain_p), str(problem_p), str(plan_p)])
    out = res.stdout + "\n" + res.stderr
    assert res.returncode == 0, f"{validator_bin} failed rc={res.returncode}: {out}"
    assert "Plan valid" in out, f"{validator_bin} did not report 'Plan valid': {out}"
    for bad in ("Bad plan", "Plan failed", "Plan invalid", "Goal not satisfied"):
        assert bad not in out, f"{validator_bin} reported '{bad}': {out}"


def check_val(domain_p, problem_p, plan_p):
    check_validator(VALIDATE, domain_p, problem_p, plan_p)
    if LEGACY_VALIDATE and LEGACY_VALIDATE != VALIDATE:
        check_validator(LEGACY_VALIDATE, domain_p, problem_p, plan_p)


def main(autoplan):
    assert autoplan.exists(), f"Missing binary: {autoplan}"
    assert Path(VALIDATE).exists(), f"Missing validator binary: {VALIDATE}"
    print(f"Using autoplan: {autoplan}")
    print(f"Using primary validator: {VALIDATE}")
    if LEGACY_VALIDATE and LEGACY_VALIDATE != VALIDATE:
        print(f"Using secondary validator: {LEGACY_VALIDATE}")

    with tempfile.TemporaryDirectory() as tmp:
        tmp_dir = Path(tmp)

        # 1. Blocksworld STRIPS (positional CLI) + Validate
        bw_dom = tmp_dir / "bw_dom.pddl"
        bw_prob = tmp_dir / "bw_prob.pddl"
        bw_plan = tmp_dir / "bw.plan"
        bw_dom.write_text("""
(define (domain blocksworld)
  (:requirements :strips :typing)
  (:types block)
  (:predicates (on ?x ?y - block) (ontable ?x - block) (clear ?x - block) (handempty) (holding ?x - block))
  (:action pick-up
    :parameters (?x - block)
    :precondition (and (clear ?x) (ontable ?x) (handempty))
    :effect (and (not (ontable ?x)) (not (clear ?x)) (not (handempty)) (holding ?x)))
  (:action put-down
    :parameters (?x - block)
    :precondition (holding ?x)
    :effect (and (not (holding ?x)) (clear ?x) (handempty) (ontable ?x)))
  (:action stack
    :parameters (?x ?y - block)
    :precondition (and (holding ?x) (clear ?y))
    :effect (and (not (holding ?x)) (not (clear ?y)) (clear ?x) (handempty) (on ?x ?y)))
  (:action unstack
    :parameters (?x ?y - block)
    :precondition (and (on ?x ?y) (clear ?x) (handempty))
    :effect (and (holding ?x) (clear ?y) (not (clear ?x)) (not (handempty)) (not (on ?x ?y))))
)
""")
        bw_prob.write_text("""
(define (problem bw-4)
  (:domain blocksworld)
  (:objects a b c d - block)
  (:init (ontable a) (ontable b) (on c a) (on d b) (clear c) (clear d) (handempty))
  (:goal (and (on a b) (on b c) (on c d)))
)
""")
        r = run_cmd([str(autoplan), str(bw_dom), str(bw_prob), str(bw_plan)])
        assert r.returncode == 0, f"BW failed: {r.stdout}\n{r.stderr}"
        check_val(bw_dom, bw_prob, bw_plan)
        print("[PASS] Blocksworld STRIPS + VAL")

        # 2. Action-cost + Flag CLI + Validate
        cost_dom = tmp_dir / "cost_dom.pddl"
        cost_prob = tmp_dir / "cost_prob.pddl"
        cost_plan = tmp_dir / "cost.plan"
        cost_dom.write_text("""
(define (domain travel)
  (:requirements :strips :typing :action-costs)
  (:types loc)
  (:predicates (at ?l - loc) (road ?a ?b - loc) (tunnel ?a ?b - loc))
  (:functions (total-cost) - number (toll ?a ?b - loc) - number)
  (:action drive-road
    :parameters (?a ?b - loc)
    :precondition (and (at ?a) (road ?a ?b))
    :effect (and (not (at ?a)) (at ?b) (increase (total-cost) (toll ?a ?b))))
  (:action walk-tunnel
    :parameters (?a ?b - loc)
    :precondition (and (at ?a) (tunnel ?a ?b))
    :effect (and (not (at ?a)) (at ?b)))
)
""")
        cost_prob.write_text("""
(define (problem travel-p1)
  (:domain travel)
  (:objects l1 l2 l3 - loc)
  (:init (at l1) (road l1 l2) (= (toll l1 l2) 5) (tunnel l2 l3) (= (total-cost) 0))
  (:goal (at l3))
  (:metric minimize (total-cost))
)
""")
        r = run_cmd([
            str(autoplan),
            "--domain", str(cost_dom),
            "--problem", str(cost_prob),
            "--plan", str(cost_plan),
            "--time-limit", "10",
            "--memory-limit", "1024",
        ])
        assert r.returncode == 0, f"Action-cost failed: {r.stdout}\n{r.stderr}"
        check_val(cost_dom, cost_prob, cost_plan)
        print("[PASS] Action-cost + Flag CLI + VAL")

        # 3. ADL: negative precond + conditional effects + forall + exists + or + imply + '=' + NNF + VAL
        adl_dom = tmp_dir / "adl_dom.pddl"
        adl_prob = tmp_dir / "adl_prob.pddl"
        adl_plan = tmp_dir / "adl.plan"
        adl_dom.write_text("""
(define (domain adl-test)
  (:requirements :strips :typing :negative-preconditions :disjunctive-preconditions
                 :equality :existential-preconditions :universal-preconditions
                 :conditional-effects)
  (:types box)
  (:predicates (packed ?b - box) (fragile ?b - box) (sealed) (ready))
  (:action prepare
    :parameters ()
    :precondition (not (ready))
    :effect (ready))
  (:action pack-one
    :parameters (?b - box)
    :precondition (and (ready) (not (packed ?b)))
    :effect (packed ?b))
  (:action seal-all
    :parameters (?x - box)
    :precondition (and (ready)
                       (or (fragile ?x) (exists (?y - box) (and (not (= ?x ?y)) (fragile ?y))))
                       (not (exists (?b - box) (not (packed ?b)))))
    :effect (and (sealed)
                 (forall (?b - box)
                   (when (not (packed ?b))
                     (packed ?b)))))
)
""")
        adl_prob.write_text("""
(define (problem adl-p1)
  (:domain adl-test)
  (:objects b1 b2 b3 - box)
  (:init (fragile b1))
  (:goal (and (sealed) (forall (?b - box) (packed ?b))))
)
""")
        r = run_cmd([str(autoplan), str(adl_dom), str(adl_prob), str(adl_plan)])
        assert r.returncode == 0, f"ADL failed: {r.stdout}\n{r.stderr}"
        check_val(adl_dom, adl_prob, adl_plan)
        print("[PASS] ADL (neg/cond/forall/exists/or/=/NNF) + VAL")

        # 4. 0-action goal already satisfied + VAL
        zero_prob = tmp_dir / "zero_prob.pddl"
        zero_plan = tmp_dir / "zero.plan"
        zero_prob.write_text("""
(define (problem bw-0)
  (:domain blocksworld)
  (:objects a - block)
  (:init (ontable a) (clear a) (handempty))
  (:goal (ontable a))
)
""")
        r = run_cmd([str(autoplan), str(bw_dom), str(zero_prob), str(zero_plan)])
        assert r.returncode == 0, f"0-action failed: {r.stdout}\n{r.stderr}"
        check_val(bw_dom, zero_prob, zero_plan)
        print("[PASS] 0-action goal + VAL")

        # 5. Unsolvable task -> exit 10
        unsolv_prob = tmp_dir / "unsolv_prob.pddl"
        unsolv_plan = tmp_dir / "unsolv.plan"
        unsolv_prob.write_text("""
(define (problem bw-unsolv)
  (:domain blocksworld)
  (:objects a - block)
  (:init (ontable a) (clear a) (handempty))
  (:goal (on a a))
)
""")
        r = run_cmd([str(autoplan), str(bw_dom), str(unsolv_prob), str(unsolv_plan)])
        assert r.returncode == 10, f"Expected exit 10 for unsolvable, got {r.returncode}: {r.stdout}\n{r.stderr}"
        print("[PASS] Unsolvable exit 10")

        # 6. Resource guard (tiny time limit on huge grounding) -> exit 11
        big_dom = tmp_dir / "big_dom.pddl"
        big_prob = tmp_dir / "big_prob.pddl"
        big_plan = tmp_dir / "big.plan"
        big_dom.write_text("""
(define (domain big)
  (:predicates (p ?a ?b ?c ?d))
  (:action act
    :parameters (?a ?b ?c ?d)
    :precondition ()
    :effect (p ?a ?b ?c ?d))
)
""")
        objs = " ".join(f"o{i}" for i in range(60))
        big_prob.write_text(f"""
(define (problem big-p)
  (:domain big)
  (:objects {objs})
  (:init)
  (:goal (p o0 o1 o2 o3))
)
""")
        r = run_cmd([
            str(autoplan),
            "--domain", str(big_dom),
            "--problem", str(big_prob),
            "--plan", str(big_plan),
            "--no-v26-ground-split",
            "--time-limit", "0.05",
            "--memory-limit", "256",
        ])
        assert r.returncode == 11, f"Expected exit 11 for resource guard, got {r.returncode}: {r.stdout}\n{r.stderr}"
        print("[PASS] Resource guard exit 11")

        # 6b. --memory-limit 1 -> exit 11
        r = run_cmd([
            str(autoplan),
            "--domain", str(bw_dom),
            "--problem", str(bw_prob),
            "--plan", str(bw_plan),
            "--memory-limit", "1",
        ])
        assert r.returncode == 11, f"Expected exit 11 for --memory-limit 1, got {r.returncode}: {r.stdout}\n{r.stderr}"
        print("[PASS] --memory-limit 1 exit 11")

        # 6c. --time-limit 0 -> exit 11
        r = run_cmd([
            str(autoplan),
            "--domain", str(bw_dom),
            "--problem", str(bw_prob),
            "--plan", str(bw_plan),
            "--time-limit", "0",
        ])
        assert r.returncode == 11, f"Expected exit 11 for --time-limit 0, got {r.returncode}: {r.stdout}\n{r.stderr}"
        print("[PASS] --time-limit 0 exit 11")

        # 6d. Negative --time-limit -> exit 20
        r = run_cmd([
            str(autoplan),
            "--domain", str(bw_dom),
            "--problem", str(bw_prob),
            "--plan", str(bw_plan),
            "--time-limit", "-1",
        ])
        assert r.returncode == 20, f"Expected exit 20 for --time-limit -1, got {r.returncode}: {r.stdout}\n{r.stderr}"
        print("[PASS] --time-limit -1 exit 20")

        # 7. Parse error -> exit 20
        bad_prob = tmp_dir / "bad_prob.pddl"
        bad_prob.write_text("(define (problem bad) (:domain nonexistent) (:init) (:goal ()))")
        r = run_cmd([str(autoplan), "--domain", str(bw_dom), "--problem", str(bad_prob), "--parse-only"])
        assert r.returncode == 20, f"Expected exit 20 for parse error, got {r.returncode}"
        print("[PASS] Parse/semantic error exit 20")

        # 8. Simple stratified :derived predicate -> parse-only exit 0, solve exit 0 + VAL Plan valid
        drv_simple_dom = tmp_dir / "drv_simple_dom.pddl"
        drv_simple_prob = tmp_dir / "drv_simple_prob.pddl"
        drv_simple_plan = tmp_dir / "drv_simple.plan"
        drv_simple_dom.write_text("""
(define (domain drv-simple)
  (:requirements :strips :typing :negative-preconditions :derived-predicates)
  (:types item)
  (:predicates (has-a ?x - item) (has-b ?x - item) (derived-ok ?x - item) (done ?x - item))
  (:derived (derived-ok ?x - item)
    (and (has-a ?x) (not (has-b ?x))))
  (:action set-a :parameters (?x - item) :precondition () :effect (has-a ?x))
  (:action clear-b :parameters (?x - item) :precondition (has-b ?x) :effect (not (has-b ?x)))
  (:action finish :parameters (?x - item) :precondition (derived-ok ?x) :effect (done ?x))
)
""")
        drv_simple_prob.write_text("""
(define (problem drv-simple-p)
  (:domain drv-simple)
  (:objects x1 - item)
  (:init (has-b x1))
  (:goal (done x1))
)
""")
        r1 = run_cmd([str(autoplan), "--domain", str(drv_simple_dom), "--problem", str(drv_simple_prob), "--parse-only"])
        assert r1.returncode == 0, f"Expected exit 0 for --parse-only on simple :derived, got {r1.returncode}: {r1.stderr}"
        r2 = run_cmd([str(autoplan), str(drv_simple_dom), str(drv_simple_prob), str(drv_simple_plan)])
        assert r2.returncode == 0, f"Expected exit 0 for simple :derived solve, got {r2.returncode}: {r2.stdout}\n{r2.stderr}"
        check_val(drv_simple_dom, drv_simple_prob, drv_simple_plan)
        print("[PASS] Simple stratified :derived + VAL")

        # 9. Recursive transitive-closure + multi-stratum :derived predicate -> VAL Plan valid
        drv_rec_dom = tmp_dir / "drv_rec_dom.pddl"
        drv_rec_prob = tmp_dir / "drv_rec_prob.pddl"
        drv_rec_plan = tmp_dir / "drv_rec.plan"
        drv_rec_dom.write_text("""
(define (domain drv-rec)
  (:requirements :strips :typing :negative-preconditions :existential-preconditions :derived-predicates)
  (:types node)
  (:predicates (edge ?u ?v - node) (active ?u - node) (faulty ?u - node)
               (reachable ?u - node) (healthy-reach ?u - node) (goal-done))
  (:derived (reachable ?u - node)
    (active ?u))
  (:derived (reachable ?v - node)
    (exists (?u - node) (and (reachable ?u) (edge ?u ?v))))
  (:derived (healthy-reach ?u - node)
    (and (reachable ?u) (not (faulty ?u))))
  (:action link
    :parameters (?u ?v - node)
    :precondition (not (edge ?u ?v))
    :effect (edge ?u ?v))
  (:action repair
    :parameters (?u - node)
    :precondition (faulty ?u)
    :effect (not (faulty ?u)))
  (:action complete
    :parameters (?u - node)
    :precondition (healthy-reach ?u)
    :effect (goal-done))
)
""")
        drv_rec_prob.write_text("""
(define (problem drv-rec-p)
  (:domain drv-rec)
  (:objects n1 n2 n3 n4 - node)
  (:init (active n1) (edge n1 n2) (edge n3 n4) (faulty n4))
  (:goal (and (healthy-reach n4) (goal-done)))
)
""")
        r1 = run_cmd([str(autoplan), "--domain", str(drv_rec_dom), "--problem", str(drv_rec_prob), "--parse-only"])
        assert r1.returncode == 0, f"Expected exit 0 for --parse-only on recursive :derived, got {r1.returncode}: {r1.stderr}"
        r2 = run_cmd([str(autoplan), str(drv_rec_dom), str(drv_rec_prob), str(drv_rec_plan)])
        assert r2.returncode == 0, f"Expected exit 0 for recursive :derived solve, got {r2.returncode}: {r2.stdout}\n{r2.stderr}"
        check_val(drv_rec_dom, drv_rec_prob, drv_rec_plan)
        print("[PASS] Recursive transitive closure :derived + VAL")

        # 10. Unstratifiable negative :derived cycle -> --parse-only exit 0, solve exit 21
        neg_cycle_dom = tmp_dir / "neg_cycle_dom.pddl"
        neg_cycle_prob = tmp_dir / "neg_cycle_prob.pddl"
        neg_cycle_plan = tmp_dir / "neg_cycle.plan"
        neg_cycle_dom.write_text("""
(define (domain drv-neg-cycle)
  (:requirements :strips :negative-preconditions :derived-predicates)
  (:predicates (a ?x) (d1 ?x) (d2 ?x))
  (:derived (d1 ?x) (and (a ?x) (not (d2 ?x))))
  (:derived (d2 ?x) (d1 ?x))
  (:action set-a :parameters (?x) :precondition () :effect (a ?x))
)
""")
        neg_cycle_prob.write_text("(define (problem p-nc) (:domain drv-neg-cycle) (:objects x1) (:init (a x1)) (:goal (d1 x1)))")
        r1 = run_cmd([str(autoplan), "--domain", str(neg_cycle_dom), "--problem", str(neg_cycle_prob), "--parse-only"])
        assert r1.returncode == 0, f"Expected exit 0 for --parse-only on negative cycle, got {r1.returncode}: {r1.stderr}"
        r2 = run_cmd([str(autoplan), str(neg_cycle_dom), str(neg_cycle_prob), str(neg_cycle_plan)])
        assert r2.returncode == 21, f"Expected exit 21 for negative :derived cycle, got {r2.returncode}: {r2.stdout}\n{r2.stderr}"
        print("[PASS] Unstratifiable negative :derived cycle (parse-only=0, solve=21)")

        # 11. Action-modified :derived predicate -> --parse-only exit 0, solve exit 21
        act_mod_dom = tmp_dir / "act_mod_dom.pddl"
        act_mod_prob = tmp_dir / "act_mod_prob.pddl"
        act_mod_plan = tmp_dir / "act_mod.plan"
        act_mod_dom.write_text("""
(define (domain drv-act-mod)
  (:requirements :strips :derived-predicates)
  (:predicates (a ?x) (b ?x))
  (:derived (b ?x) (a ?x))
  (:action set-b :parameters (?x) :precondition () :effect (b ?x))
)
""")
        act_mod_prob.write_text("(define (problem p-am) (:domain drv-act-mod) (:objects x1) (:init) (:goal (b x1)))")
        r1 = run_cmd([str(autoplan), "--domain", str(act_mod_dom), "--problem", str(act_mod_prob), "--parse-only"])
        assert r1.returncode == 0, f"Expected exit 0 for --parse-only on action-modified :derived, got {r1.returncode}: {r1.stderr}"
        r2 = run_cmd([str(autoplan), str(act_mod_dom), str(act_mod_prob), str(act_mod_plan)])
        assert r2.returncode == 21, f"Expected exit 21 for action-modified :derived, got {r2.returncode}: {r2.stdout}\n{r2.stderr}"
        print("[PASS] Action-modified :derived predicate (parse-only=0, solve=21)")

        # 12. Openstacks-like cost-0 + unit-cost trap + VAL + exact cost line
        os_dom = tmp_dir / "os_dom.pddl"
        os_prob = tmp_dir / "os_prob.pddl"
        os_plan = tmp_dir / "os.plan"
        os_dom.write_text("""
(define (domain os-like)
  (:requirements :strips :typing :action-costs)
  (:types count order)
  (:predicates (avail ?n - count) (next ?n1 ?n2 - count) (made ?o - order) (shipped ?o - order))
  (:functions (total-cost) - number)
  (:action open-stack
    :parameters (?n1 ?n2 - count)
    :precondition (and (avail ?n1) (next ?n1 ?n2))
    :effect (and (not (avail ?n1)) (avail ?n2) (increase (total-cost) 1)))
  (:action make-order
    :parameters (?o - order)
    :precondition ()
    :effect (and (made ?o) (increase (total-cost) 0)))
  (:action ship-order
    :parameters (?o - order ?n1 ?n2 - count)
    :precondition (and (made ?o) (avail ?n1) (next ?n1 ?n2))
    :effect (and (shipped ?o) (increase (total-cost) 0)))
)
""")
        os_prob.write_text("""
(define (problem os-p)
  (:domain os-like)
  (:objects n0 n1 n2 - count o1 - order)
  (:init (avail n0) (next n0 n1) (next n1 n2) (= (total-cost) 0))
  (:goal (shipped o1))
  (:metric minimize (total-cost))
)
""")
        r = run_cmd([str(autoplan), str(os_dom), str(os_prob), str(os_plan)])
        assert r.returncode == 0, f"Openstacks-like failed: {r.stdout}\n{r.stderr}"
        check_val(os_dom, os_prob, os_plan)
        plan_text = os_plan.read_text()
        assert "; cost = 0" in plan_text, f"Expected '; cost = 0' in plan:\n{plan_text}"
        print("[PASS] Openstacks-like cost-0 + unit-cost trap + VAL")

        # 13. Fridge-like negative preconditions + VAL
        fridge_dom = tmp_dir / "fridge_dom.pddl"
        fridge_prob = tmp_dir / "fridge_prob.pddl"
        fridge_plan = tmp_dir / "fridge.plan"
        fridge_dom.write_text("""
(define (domain fridge-neg)
  (:requirements :strips :typing :negative-preconditions :equality)
  (:types screw fridge comp)
  (:predicates (screwed ?s - screw) (fridge-on ?f - fridge) (attached ?c - comp ?f - fridge))
  (:action unscrew
    :parameters (?s - screw)
    :precondition (screwed ?s)
    :effect (not (screwed ?s)))
  (:action turn-off
    :parameters (?f - fridge)
    :precondition (fridge-on ?f)
    :effect (not (fridge-on ?f)))
  (:action attach
    :parameters (?c - comp ?f - fridge ?s1 ?s2 - screw)
    :precondition (and (not (= ?s1 ?s2)) (not (screwed ?s1)) (not (screwed ?s2))
                       (not (fridge-on ?f)) (not (attached ?c ?f)))
    :effect (attached ?c ?f))
)
""")
        fridge_prob.write_text("""
(define (problem fridge-p)
  (:domain fridge-neg)
  (:objects s1 s2 s3 - screw f1 - fridge c1 - comp)
  (:init (screwed s1) (screwed s2) (screwed s3) (fridge-on f1))
  (:goal (attached c1 f1))
)
""")
        r = run_cmd([str(autoplan), str(fridge_dom), str(fridge_prob), str(fridge_plan)])
        assert r.returncode == 0, f"Fridge-like failed: {r.stdout}\n{r.stderr}"
        check_val(fridge_dom, fridge_prob, fridge_plan)
        print("[PASS] Fridge-like negative preconditions + VAL")

        # 14. Conditional effects with unreachable CE & ce.dels-only CE + VAL
        ce_dom = tmp_dir / "ce_dom.pddl"
        ce_prob = tmp_dir / "ce_prob.pddl"
        ce_plan = tmp_dir / "ce.plan"
        ce_dom.write_text("""
(define (domain ce-dels)
  (:requirements :strips :negative-preconditions :conditional-effects)
  (:predicates (ready) (trig) (never) (ghost) (target) (done))
  (:action prime
    :parameters ()
    :precondition (ready)
    :effect (trig))
  (:action fire
    :parameters ()
    :precondition (ready)
    :effect (and (done)
                 (when (never) (ghost))
                 (when (trig) (not (target)))))
)
""")
        ce_prob.write_text("""
(define (problem ce-p)
  (:domain ce-dels)
  (:init (ready) (target))
  (:goal (and (done) (not (target))))
)
""")
        r = run_cmd([str(autoplan), str(ce_dom), str(ce_prob), str(ce_plan)])
        assert r.returncode == 0, f"CE dels-only failed: {r.stdout}\n{r.stderr}"
        check_val(ce_dom, ce_prob, ce_plan)
        print("[PASS] Conditional-effects unreachable/dels-only + VAL")

        # 15. Mutex goal unsolvable (h2 exit 10)
        h2_unsolv_dom = tmp_dir / "h2_unsolv_dom.pddl"
        h2_unsolv_prob = tmp_dir / "h2_unsolv_prob.pddl"
        h2_unsolv_plan = tmp_dir / "h2_unsolv.plan"
        h2_unsolv_dom.write_text("""
(define (domain mutex-unsolv)
  (:requirements :strips)
  (:predicates (a) (b))
  (:action swap-ab :parameters () :precondition (a) :effect (and (not (a)) (b)))
  (:action swap-ba :parameters () :precondition (b) :effect (and (not (b)) (a)))
)
""")
        h2_unsolv_prob.write_text("""
(define (problem mutex-unsolv-p)
  (:domain mutex-unsolv)
  (:init (a))
  (:goal (and (a) (b)))
)
""")
        r = run_cmd([str(autoplan), str(h2_unsolv_dom), str(h2_unsolv_prob), str(h2_unsolv_plan)])
        assert r.returncode == 10, f"Expected exit 10 for mutex unsolvable, got {r.returncode}: {r.stdout}\n{r.stderr}"
        print("[PASS] Mutex goal unsolvable (h2) exit 10")

        # 16. Pathways-like consumable-slot trap + VAL
        pw_dom = tmp_dir / "pw_dom.pddl"
        pw_prob = tmp_dir / "pw_prob.pddl"
        pw_plan = tmp_dir / "pw.plan"
        pw_dom.write_text("""
(define (domain pathways-like)
  (:requirements :strips :typing :negative-preconditions)
  (:types molecule level)
  (:predicates
    (possible ?m - molecule)
    (chosen ?m - molecule)
    (available ?m - molecule)
    (association ?m1 ?m2 ?m3 - molecule)
    (num-subs ?l - level)
    (next ?l1 ?l2 - level)
    (goal-reached)
  )
  (:action choose
    :parameters (?m - molecule ?l1 ?l2 - level)
    :precondition (and (possible ?m) (not (chosen ?m)) (num-subs ?l1) (next ?l1 ?l2))
    :effect (and (chosen ?m) (not (num-subs ?l1)) (num-subs ?l2)))
  (:action initialize
    :parameters (?m - molecule)
    :precondition (chosen ?m)
    :effect (available ?m))
  (:action associate
    :parameters (?m1 ?m2 ?m3 - molecule)
    :precondition (and (available ?m1) (available ?m2) (association ?m1 ?m2 ?m3))
    :effect (and (not (available ?m1)) (not (available ?m2)) (available ?m3)))
  (:action finish
    :parameters (?m - molecule)
    :precondition (available ?m)
    :effect (goal-reached))
)
""")
        pw_prob.write_text("""
(define (problem pw-p)
  (:domain pathways-like)
  (:objects m1 m2 m3 d1 d2 d3 d4 d5 - molecule l0 l1 l2 - level)
  (:init
    (possible m1) (possible m2)
    (possible d1) (possible d2) (possible d3) (possible d4) (possible d5)
    (association m1 m2 m3)
    (num-subs l0) (next l0 l1) (next l1 l2)
  )
  (:goal (available m3))
)
""")
        r = run_cmd([str(autoplan), str(pw_dom), str(pw_prob), str(pw_plan)])
        assert r.returncode == 0, f"Pathways-like failed: {r.stdout}\n{r.stderr}"
        check_val(pw_dom, pw_prob, pw_plan)
        print("[PASS] Pathways-like consumable-slot trap + VAL")

        # 17. Hiking-like coupled multi-variable transitions + VAL
        hk_dom = tmp_dir / "hk_dom.pddl"
        hk_prob = tmp_dir / "hk_prob.pddl"
        hk_plan = tmp_dir / "hk.plan"
        hk_dom.write_text("""
(define (domain hiking-like)
  (:requirements :strips :typing :negative-preconditions)
  (:types couple place car person tent)
  (:predicates
    (partners ?x - couple ?p1 ?p2 - person)
    (at_tent ?t - tent ?l - place)
    (up ?t - tent)
    (at_person ?p - person ?l - place)
    (at_car ?c - car ?l - place)
    (walked ?x - couple ?l - place)
    (next ?l1 ?l2 - place)
  )
  (:action put_down
    :parameters (?p - person ?l - place ?t - tent)
    :precondition (and (at_person ?p ?l) (at_tent ?t ?l) (up ?t))
    :effect (not (up ?t)))
  (:action put_up
    :parameters (?p - person ?l - place ?t - tent)
    :precondition (and (at_person ?p ?l) (at_tent ?t ?l))
    :effect (up ?t))
  (:action drive_tent
    :parameters (?p - person ?l1 ?l2 - place ?c - car ?t - tent)
    :precondition (and (at_person ?p ?l1) (at_car ?c ?l1) (at_tent ?t ?l1))
    :effect (and (not (at_person ?p ?l1)) (at_person ?p ?l2)
                 (not (at_car ?c ?l1)) (at_car ?c ?l2)
                 (not (at_tent ?t ?l1)) (at_tent ?t ?l2) (not (up ?t))))
  (:action drive_passenger
    :parameters (?p1 ?p2 - person ?l1 ?l2 - place ?c - car)
    :precondition (and (at_person ?p1 ?l1) (at_person ?p2 ?l1) (at_car ?c ?l1))
    :effect (and (not (at_person ?p1 ?l1)) (at_person ?p1 ?l2)
                 (not (at_person ?p2 ?l1)) (at_person ?p2 ?l2)
                 (not (at_car ?c ?l1)) (at_car ?c ?l2)))
  (:action walk_together
    :parameters (?t - tent ?l2 - place ?p1 - person ?l1 - place ?p2 - person ?x - couple)
    :precondition (and (at_tent ?t ?l2) (up ?t) (at_person ?p1 ?l1) (at_person ?p2 ?l1)
                       (next ?l1 ?l2) (partners ?x ?p1 ?p2) (walked ?x ?l1))
    :effect (and (not (at_person ?p1 ?l1)) (at_person ?p1 ?l2)
                 (not (at_person ?p2 ?l1)) (at_person ?p2 ?l2)
                 (not (walked ?x ?l1)) (walked ?x ?l2)))
)
""")
        hk_prob.write_text("""
(define (problem hk-p)
  (:domain hiking-like)
  (:objects c0 - couple p0 p1 p2 - person car0 - car t0 - tent l0 l1 l2 - place)
  (:init
    (partners c0 p0 p1)
    (at_person p0 l0) (at_person p1 l0) (at_person p2 l0)
    (at_car car0 l0) (at_tent t0 l0) (up t0)
    (walked c0 l0) (next l0 l1) (next l1 l2)
  )
  (:goal (walked c0 l2))
)
""")
        r = run_cmd([str(autoplan), str(hk_dom), str(hk_prob), str(hk_plan)])
        assert r.returncode == 0, f"Hiking-like failed: {r.stdout}\n{r.stderr}"
        check_val(hk_dom, hk_prob, hk_plan)
        print("[PASS] Hiking-like coupled transitions + VAL")

        # 18. Fridge-like full repair cycle (stop -> unfasten -> swap -> fasten -> start) + VAL
        fr2_dom = tmp_dir / "fr2_dom.pddl"
        fr2_prob = tmp_dir / "fr2_prob.pddl"
        fr2_plan = tmp_dir / "fr2.plan"
        fr2_dom.write_text("""
(define (domain fridge-full)
  (:requirements :strips :typing :quantified-preconditions :negative-preconditions)
  (:types screw compressor fridge)
  (:predicates (screwed ?s - screw) (attached ?c - compressor ?f - fridge)
               (fits ?s - screw ?c - compressor) (fridge-on ?f - fridge))
  (:action fasten
    :parameters (?x - screw)
    :precondition (not (screwed ?x))
    :effect (screwed ?x))
  (:action unfasten
    :parameters (?x - screw ?c - compressor ?f - fridge)
    :precondition (and (attached ?c ?f) (fits ?x ?c) (not (fridge-on ?f)) (screwed ?x))
    :effect (not (screwed ?x)))
  (:action stop-fridge
    :parameters (?f - fridge)
    :precondition (fridge-on ?f)
    :effect (not (fridge-on ?f)))
  (:action start-fridge
    :parameters (?f - fridge ?c - compressor)
    :precondition (and (attached ?c ?f) (not (fridge-on ?f))
                       (forall (?a - screw) (imply (fits ?a ?c) (screwed ?a))))
    :effect (fridge-on ?f))
  (:action remove-compressor
    :parameters (?c - compressor ?f - fridge)
    :precondition (and (not (fridge-on ?f)) (attached ?c ?f)
                       (forall (?a - screw) (imply (fits ?a ?c) (not (screwed ?a)))))
    :effect (not (attached ?c ?f)))
  (:action attach-compressor
    :parameters (?c - compressor ?f - fridge)
    :precondition (and (not (fridge-on ?f)) (not (attached ?c ?f))
                       (forall (?a - screw) (imply (fits ?a ?c) (not (screwed ?a)))))
    :effect (attached ?c ?f))
)
""")
        fr2_prob.write_text("""
(define (problem fr2-p)
  (:domain fridge-full)
  (:objects s1 s2 s3 s4 - screw c_old c_new - compressor f1 - fridge)
  (:init
    (fridge-on f1) (attached c_old f1)
    (fits s1 c_old) (fits s2 c_old) (fits s3 c_old) (fits s4 c_old)
    (fits s1 c_new) (fits s2 c_new) (fits s3 c_new) (fits s4 c_new)
    (screwed s1) (screwed s2) (screwed s3) (screwed s4)
  )
  (:goal (and (attached c_new f1) (fridge-on f1)))
)
""")
        r = run_cmd([str(autoplan), str(fr2_dom), str(fr2_prob), str(fr2_plan)])
        assert r.returncode == 0, f"Fridge-full failed: {r.stdout}\n{r.stderr}"
        check_val(fr2_dom, fr2_prob, fr2_plan)
        print("[PASS] Fridge-like full repair cycle + VAL")

        # 19. Reachable non-initial state with h_cea == inf while h_ff is finite -> must solve + VAL
        cea_reach_dom = tmp_dir / "cea_reach_dom.pddl"
        cea_reach_prob = tmp_dir / "cea_reach_prob.pddl"
        cea_reach_plan = tmp_dir / "cea_reach.plan"
        cea_reach_dom.write_text("""
(define (domain cea-inf-reach)
  (:requirements :strips :typing)
  (:types loc mode)
  (:constants l0 l1 lmid l2 l3 - loc m0 m1 - mode)
  (:predicates (at ?l - loc) (m ?x - mode) (key))
  (:action get-key
    :parameters ()
    :precondition (m m0)
    :effect (key))
  (:action enter-s1
    :parameters ()
    :precondition (and (at l0) (m m0))
    :effect (and (not (at l0)) (at l1) (not (m m0)) (m m1)))
  (:action bad-s1-to-l2
    :parameters ()
    :precondition (at l1)
    :effect (and (not (at l1)) (at l2) (not (key))))
  (:action s1-to-mid
    :parameters ()
    :precondition (at l1)
    :effect (and (not (at l1)) (at lmid)))
  (:action mid-to-l2
    :parameters ()
    :precondition (at lmid)
    :effect (and (not (at lmid)) (at l2)))
  (:action l2-to-goal
    :parameters ()
    :precondition (and (at l2) (key))
    :effect (and (not (at l2)) (at l3)))
)
""")
        cea_reach_prob.write_text("""
(define (problem cea-inf-reach-p)
  (:domain cea-inf-reach)
  (:init (at l0) (m m0) (key))
  (:goal (at l3))
)
""")
        r = run_cmd([str(autoplan), str(cea_reach_dom), str(cea_reach_prob), str(cea_reach_plan)])
        assert r.returncode == 0, f"CEA reachable-inf failed: {r.stdout}\n{r.stderr}"
        check_val(cea_reach_dom, cea_reach_prob, cea_reach_plan)
        print("[PASS] Reachable non-initial h_cea == inf (h_ff finite) + VAL")

        # 20. Multi-valued FDR (D>=4) + neg_pre + neg_goal + CE + add-after-del + 0-cost + :derived + or + VAL
        combo_dom = tmp_dir / "combo_dom.pddl"
        combo_prob = tmp_dir / "combo_prob.pddl"
        combo_plan = tmp_dir / "combo.plan"
        combo_dom.write_text("""
(define (domain fdr-combo-all)
  (:requirements :strips :typing :equality :negative-preconditions :disjunctive-preconditions
                 :conditional-effects :derived-predicates :action-costs)
  (:types pos)
  (:constants p0 p1 p2 p3 - pos)
  (:predicates (at ?p - pos) (armed) (flag) (seal) (done) (ready-to-finish))
  (:functions (total-cost) - number)
  (:derived (ready-to-finish)
    (and (done) (flag) (seal) (not (at p0))))
  (:action move012
    :parameters (?a ?b - pos)
    :precondition (and (at ?a) (not (= ?b p3)) (not (at p3)))
    :effect (and (not (at ?a)) (at ?b) (increase (total-cost) 0)))
  (:action arm
    :parameters ()
    :precondition (and (not (at p0)) (or (at p1) (at p2)) (not (armed)))
    :effect (and (armed) (increase (total-cost) 0)))
  (:action trigger-aad
    :parameters ()
    :precondition (and (at p2) (armed) (flag) (seal))
    :effect (and
      (not (flag))
      (not (at p2))
      (seal)
      (when (armed) (and (flag) (at p2) (not (seal)) (done)))
      (increase (total-cost) 3)))
  (:action move-to-p3
    :parameters ()
    :precondition (and (at p2) (ready-to-finish))
    :effect (and (not (at p2)) (at p3) (increase (total-cost) 0)))
)
""")
        combo_prob.write_text("""
(define (problem fdr-combo-all-p)
  (:domain fdr-combo-all)
  (:init (at p0) (flag) (seal) (= (total-cost) 0))
  (:goal (and (not (at p0)) (not (at p1)) (not (at p2)) (ready-to-finish)))
  (:metric minimize (total-cost))
)
""")
        r = run_cmd([str(autoplan), str(combo_dom), str(combo_prob), str(combo_plan)])
        assert r.returncode == 0, f"Combo FDR/derived/CE failed: {r.stdout}\n{r.stderr}"
        check_val(combo_dom, combo_prob, combo_plan)
        print("[PASS] Multi-valued FDR + neg/CE/add-after-del/0-cost/:derived/or + VAL")

        # 21. High-cost precision (>= 16777216 where float loses unit precision) matching VAL
        hc_dom = tmp_dir / "hc_dom.pddl"
        hc_prob = tmp_dir / "hc_prob.pddl"
        hc_plan = tmp_dir / "hc.plan"
        hc_dom.write_text("""
(define (domain high-cost)
  (:requirements :strips :action-costs)
  (:predicates (s0) (s1) (s2))
  (:functions (total-cost) - number)
  (:action step1
    :parameters ()
    :precondition (s0)
    :effect (and (not (s0)) (s1) (increase (total-cost) 16777216)))
  (:action step2
    :parameters ()
    :precondition (s1)
    :effect (and (not (s1)) (s2) (increase (total-cost) 1)))
)
""")
        hc_prob.write_text("""
(define (problem high-cost-p)
  (:domain high-cost)
  (:init (s0) (= (total-cost) 0))
  (:goal (s2))
  (:metric minimize (total-cost))
)
""")
        r = run_cmd([str(autoplan), str(hc_dom), str(hc_prob), str(hc_plan)])
        assert r.returncode == 0, f"High-cost failed: {r.stdout}\n{r.stderr}"
        check_val(hc_dom, hc_prob, hc_plan)
        val_res = run_cmd([VALIDATE, str(hc_dom), str(hc_prob), str(hc_plan)])
        m_val = re.search(r"Final value:\s*([0-9eE+\-.]+)", val_res.stdout)
        assert m_val, f"Missing Final value in VAL output: {val_res.stdout}"
        hc_text = hc_plan.read_text()
        m_cost = re.search(r";\s*cost\s*=\s*([^\s]+)", hc_text)
        assert m_cost, f"Missing '; cost =' in plan:\n{hc_text}"
        assert abs(float(m_cost.group(1)) - float(m_val.group(1))) < 1e-6, (
            f"Plan '; cost = {m_cost.group(1)}' does not match VAL Final value '{m_val.group(1)}':\n{hc_text}"
        )
        print("[PASS] High-cost >= 16777216 exact plan cost + VAL")

        # 22. Upgrade A: (either t1 t2) + hierarchical types + 0-ary (handempty)/(holding) + constants + VAL
        upga_dom = tmp_dir / "upga_dom.pddl"
        upga_prob = tmp_dir / "upga_prob.pddl"
        upga_plan = tmp_dir / "upga.plan"
        upga_dom.write_text("""
(define (domain v05-upga)
  (:requirements :strips :typing)
  (:types
    car truck - vehicle
    vehicle - movable
    place box
  )
  (:constants depot - place)
  (:predicates
    (at ?v - (either car truck) ?p - place)
    (road ?a ?b - place)
    (box-at ?b - box ?p - place)
    (handempty)
    (holding ?b - box)
    (inspected ?m - movable)
  )
  (:action drive
    :parameters (?v - (either car truck) ?a ?b - place)
    :precondition (and (at ?v ?a) (road ?a ?b))
    :effect (and (not (at ?v ?a)) (at ?v ?b) (inspected ?v)))
  (:action pick-at-depot
    :parameters (?b - box ?v - car)
    :precondition (and (box-at ?b depot) (handempty) (at ?v depot))
    :effect (and (not (box-at ?b depot)) (not (handempty)) (holding ?b)))
  (:action drop
    :parameters (?b - box ?p - place ?v - car)
    :precondition (and (holding ?b) (at ?v ?p))
    :effect (and (not (holding ?b)) (handempty) (box-at ?b ?p)))
)
""")
        upga_prob.write_text("""
(define (problem v05-upga-p)
  (:domain v05-upga)
  (:objects c1 - car t1 - truck h1 - place b1 b2 - box)
  (:init
    (at c1 depot) (at t1 h1)
    (road depot h1) (road h1 depot)
    (box-at b1 depot) (box-at b2 depot)
    (handempty)
  )
  (:goal (and (box-at b1 h1) (box-at b2 h1) (at t1 depot) (inspected c1) (inspected t1)))
)
""")
        r = run_cmd([str(autoplan), str(upga_dom), str(upga_prob), str(upga_plan)])
        assert r.returncode == 0, f"Upgrade A failed: {r.stdout}\n{r.stderr}"
        check_val(upga_dom, upga_prob, upga_plan)
        print("[PASS] Upgrade A (either/hierarchy/0-ary/constants invariants) + VAL")

        # 23. Upgrade B: pos_pre + (or ...) extra_cond RPG-BFS wakeup + intra-layer :derived axioms + VAL
        upgb_dom = tmp_dir / "upgb_dom.pddl"
        upgb_prob = tmp_dir / "upgb_prob.pddl"
        upgb_plan = tmp_dir / "upgb.plan"
        upgb_dom.write_text("""
(define (domain v05-upgb)
  (:requirements :strips :typing :negative-preconditions :disjunctive-preconditions :derived-predicates)
  (:types node)
  (:constants n0 n3 - node)
  (:predicates
    (armed) (s0) (edge ?u ?v - node) (seed ?u - node)
    (reach ?u - node) (gate ?u - node) (alt) (key-a) (key-b) (done)
  )
  (:derived (reach ?u - node) (seed ?u))
  (:derived (reach ?v - node) (exists (?u - node) (and (reach ?u) (edge ?u ?v))))
  (:derived (gate ?u - node) (reach ?u))
  (:action activate
    :parameters ()
    :precondition (s0)
    :effect (and (not (s0)) (seed n0)))
  (:action unlock-key
    :parameters ()
    :precondition (gate n3)
    :effect (key-a))
  (:action prep-alt
    :parameters ()
    :precondition (gate n3)
    :effect (alt))
  (:action unlock-key-b
    :parameters ()
    :precondition (alt)
    :effect (key-b))
  (:action finish
    :parameters ()
    :precondition (and (armed) (or (key-a) (key-b)))
    :effect (done))
)
""")
        upgb_prob.write_text("""
(define (problem v05-upgb-p)
  (:domain v05-upgb)
  (:objects n1 n2 - node)
  (:init (armed) (s0) (edge n0 n1) (edge n1 n2) (edge n2 n3))
  (:goal (done))
)
""")
        r = run_cmd([str(autoplan), str(upgb_dom), str(upgb_prob), str(upgb_plan)])
        assert r.returncode == 0, f"Upgrade B failed: {r.stdout}\n{r.stderr}"
        check_val(upgb_dom, upgb_prob, upgb_plan)
        print("[PASS] Upgrade B (extra_cond RPG-BFS wakeup + :derived intra-layer) + VAL")

        # 24. Upgrade C: :derived-predicates + :conditional-effects on lazy pop + VAL
        upgc_dom = tmp_dir / "upgc_dom.pddl"
        upgc_prob = tmp_dir / "upgc_prob.pddl"
        upgc_plan = tmp_dir / "upgc.plan"
        upgc_dom.write_text("""
(define (domain v05-upgc)
  (:requirements :strips :negative-preconditions :conditional-effects :derived-predicates)
  (:predicates
    (step0) (base-ready) (base-blk)
    (drv-ready) (drv-blk)
    (fired) (got-good) (bad-flag) (done)
  )
  (:derived (drv-ready) (base-ready))
  (:derived (drv-blk) (base-blk))
  (:action enable-ready
    :parameters ()
    :precondition (step0)
    :effect (and (not (step0)) (base-ready)))
  (:action fire-ce
    :parameters ()
    :precondition (not (fired))
    :effect (and
      (fired)
      (when (drv-ready) (got-good))
      (when (not (drv-blk)) (bad-flag))
    ))
  (:action complete
    :parameters ()
    :precondition (and (got-good) (not (bad-flag)))
    :effect (done))
)
""")
        upgc_prob.write_text("""
(define (problem v05-upgc-p)
  (:domain v05-upgc)
  (:init (step0) (base-blk))
  (:goal (and (done) (not (bad-flag))))
)
""")
        r = run_cmd([str(autoplan), str(upgc_dom), str(upgc_prob), str(upgc_plan)])
        assert r.returncode == 0, f"Upgrade C failed: {r.stdout}\n{r.stderr}"
        check_val(upgc_dom, upgc_prob, upgc_plan)
        print("[PASS] Upgrade C (:derived + :conditional-effects lazy pop) + VAL")

        # 25. Upgrade D: Grounder CondEffect explosion -> clean exit 11 (no OOM)
        ce_boom_dom = tmp_dir / "ce_boom_dom.pddl"
        ce_boom_prob = tmp_dir / "ce_boom_prob.pddl"
        ce_boom_plan = tmp_dir / "ce_boom.plan"
        ce_boom_dom.write_text("""
(define (domain ce-boom)
  (:requirements :strips :typing :conditional-effects)
  (:types ta tb item)
  (:predicates (ok-a ?a - ta) (ok-b ?b - tb) (trig ?i - item) (done ?i - item) (goal-flag))
  (:action clear-trig
    :parameters (?i - item)
    :precondition (trig ?i)
    :effect (not (trig ?i)))
  (:action explode
    :parameters (?a - ta ?b - tb)
    :precondition (and (ok-a ?a) (ok-b ?b))
    :effect (and
      (goal-flag)
      (forall (?i - item) (when (trig ?i) (done ?i)))
    ))
)
""")
        objs_a = " ".join(f"a{i}" for i in range(100))
        objs_b = " ".join(f"b{i}" for i in range(100))
        objs_i = " ".join(f"i{i}" for i in range(450))
        init_a = " ".join(f"(ok-a a{i})" for i in range(100))
        init_b = " ".join(f"(ok-b b{i})" for i in range(100))
        init_i = " ".join(f"(trig i{i})" for i in range(450))
        ce_boom_prob.write_text(f"""
(define (problem ce-boom-p)
  (:domain ce-boom)
  (:objects {objs_a} - ta {objs_b} - tb {objs_i} - item)
  (:init {init_a} {init_b} {init_i})
  (:goal (goal-flag))
)
""")
        r = run_cmd([str(autoplan), str(ce_boom_dom), str(ce_boom_prob), str(ce_boom_plan)])
        assert r.returncode == 0, f"Expected v0.16 lifted ADL fallback to solve CE explosion, got {r.returncode}: {r.stdout}\n{r.stderr}"
        check_val(ce_boom_dom, ce_boom_prob, ce_boom_plan)
        print("[PASS] Upgrade D (CE grounding limit -> v0.16 lifted ADL fallback + VAL)")

        # 25b. Grounder CondEffect explosion with :derived (ineligible for lifted) -> clean exit 11 (no OOM)
        ce_boom_drv_dom = tmp_dir / "ce_boom_drv_dom.pddl"
        ce_boom_drv_prob = tmp_dir / "ce_boom_drv_prob.pddl"
        ce_boom_drv_plan = tmp_dir / "ce_boom_drv.plan"
        ce_boom_drv_dom.write_text("""
(define (domain ce-boom-drv)
  (:requirements :strips :typing :conditional-effects :derived-predicates)
  (:types ta tb item)
  (:predicates (ok-a ?a - ta) (ok-b ?b - tb) (trig ?i - item) (done ?i - item) (goal-flag) (goal-drv))
  (:derived (goal-drv) (goal-flag))
  (:action clear-trig
    :parameters (?i - item)
    :precondition (trig ?i)
    :effect (not (trig ?i)))
  (:action explode
    :parameters (?a - ta ?b - tb)
    :precondition (and (ok-a ?a) (ok-b ?b))
    :effect (and
      (goal-flag)
      (forall (?i - item) (when (trig ?i) (done ?i)))
    ))
)
""")
        ce_boom_drv_prob.write_text(f"""
(define (problem ce-boom-drv-p)
  (:domain ce-boom-drv)
  (:objects {objs_a} - ta {objs_b} - tb {objs_i} - item)
  (:init {init_a} {init_b} {init_i})
  (:goal (goal-drv))
)
""")
        r = run_cmd([str(autoplan), str(ce_boom_drv_dom), str(ce_boom_drv_prob), str(ce_boom_drv_plan)])
        assert r.returncode == 11, f"Expected exit 11 for derived CE explosion, got {r.returncode}: {r.stdout}\n{r.stderr}"
        combined = (r.stdout + "\n" + r.stderr).lower()
        assert "cond-effect" in combined or "memory" in combined or "time" in combined, (
            f"Expected cond-effect/resource limit message on exit 11, got:\n{combined}"
        )
        print("[PASS] Upgrade D (derived CE grounding limit exit 11)")

        # 26. v0.6 High-branching (>48 ops) + 70-var CEA + derived predicates + validator
        v06_dom = tmp_dir / "v06_dom.pddl"
        v06_prob = tmp_dir / "v06_prob.pddl"
        v06_plan = tmp_dir / "v06.plan"
        v06_dom.write_text("""
(define (domain v06-adaptive)
  (:requirements :strips :typing :negative-preconditions :derived-predicates)
  (:types item)
  (:constants x0 x1 x2 - item)
  (:predicates (on ?x - item) (ready) (done))
  (:derived (ready) (and (on x0) (on x1) (on x2)))
  (:action turn-on
    :parameters (?x - item)
    :precondition (not (on ?x))
    :effect (on ?x))
  (:action finish
    :parameters ()
    :precondition (ready)
    :effect (done))
)
""")
        objs = " ".join(f"x{i}" for i in range(3, 65))
        v06_prob.write_text(f"""
(define (problem v06-adaptive-p)
  (:domain v06-adaptive)
  (:objects {objs} - item)
  (:init)
  (:goal (and (ready) (done)))
)
""")
        r = run_cmd([str(autoplan), str(v06_dom), str(v06_prob), str(v06_plan)])
        assert r.returncode == 0, f"v0.6 adaptive test failed: {r.stdout}\n{r.stderr}"
        check_val(v06_dom, v06_prob, v06_plan)
        print("[PASS] v0.6 adaptive high-branching + :derived + validator")

        # 27. v0.7 childsnack-style symmetric + non-replenishable resource trap + ival/Validate
        cs_dom = tmp_dir / "cs_dom.pddl"
        cs_prob = tmp_dir / "cs_prob.pddl"
        cs_plan = tmp_dir / "cs.plan"
        cs_dom.write_text("""
(define (domain child-snack-v07)
  (:requirements :typing :strips)
  (:types child bread-portion content-portion sandwich tray place)
  (:constants kitchen - place)
  (:predicates
    (at_kitchen_bread ?b - bread-portion)
    (at_kitchen_content ?c - content-portion)
    (at_kitchen_sandwich ?s - sandwich)
    (no_gluten_bread ?b - bread-portion)
    (no_gluten_content ?c - content-portion)
    (ontray ?s - sandwich ?t - tray)
    (no_gluten_sandwich ?s - sandwich)
    (allergic_gluten ?c - child)
    (not_allergic_gluten ?c - child)
    (served ?c - child)
    (waiting ?c - child ?p - place)
    (at ?t - tray ?p - place)
    (notexist ?s - sandwich)
  )
  (:action make_sandwich_no_gluten
    :parameters (?s - sandwich ?b - bread-portion ?c - content-portion)
    :precondition (and (at_kitchen_bread ?b) (at_kitchen_content ?c)
                       (no_gluten_bread ?b) (no_gluten_content ?c) (notexist ?s))
    :effect (and (not (at_kitchen_bread ?b)) (not (at_kitchen_content ?c))
                 (at_kitchen_sandwich ?s) (no_gluten_sandwich ?s) (not (notexist ?s))))
  (:action make_sandwich
    :parameters (?s - sandwich ?b - bread-portion ?c - content-portion)
    :precondition (and (at_kitchen_bread ?b) (at_kitchen_content ?c) (notexist ?s))
    :effect (and (not (at_kitchen_bread ?b)) (not (at_kitchen_content ?c))
                 (at_kitchen_sandwich ?s) (not (notexist ?s))))
  (:action put_on_tray
    :parameters (?s - sandwich ?t - tray)
    :precondition (and (at_kitchen_sandwich ?s) (at ?t kitchen))
    :effect (and (not (at_kitchen_sandwich ?s)) (ontray ?s ?t)))
  (:action serve_sandwich_no_gluten
    :parameters (?s - sandwich ?c - child ?t - tray ?p - place)
    :precondition (and (allergic_gluten ?c) (ontray ?s ?t) (waiting ?c ?p)
                       (no_gluten_sandwich ?s) (at ?t ?p))
    :effect (and (not (ontray ?s ?t)) (served ?c)))
  (:action serve_sandwich
    :parameters (?s - sandwich ?c - child ?t - tray ?p - place)
    :precondition (and (not_allergic_gluten ?c) (waiting ?c ?p)
                       (ontray ?s ?t) (at ?t ?p))
    :effect (and (not (ontray ?s ?t)) (served ?c)))
  (:action move_tray
    :parameters (?t - tray ?p1 ?p2 - place)
    :precondition (at ?t ?p1)
    :effect (and (not (at ?t ?p1)) (at ?t ?p2)))
)
""")
        # 10 interchangeable sandwiches, 6 no-gluten breads/contents + 4 gluten breads/contents,
        # 3 trays, 8 children (6 allergic -> non-replenishable trap if wasted on regular sandwiches!)
        breads = " ".join(f"b{i}" for i in range(10))
        contents = " ".join(f"c{i}" for i in range(10))
        sandwiches = " ".join(f"s{i}" for i in range(12))
        children = " ".join(f"ch{i}" for i in range(8))
        init_lines = [
            "(at tr1 kitchen) (at tr2 kitchen) (at tr3 kitchen)",
            *(f"(at_kitchen_bread b{i})" for i in range(10)),
            *(f"(at_kitchen_content c{i})" for i in range(10)),
            *(f"(no_gluten_bread b{i})" for i in range(6)),
            *(f"(no_gluten_content c{i})" for i in range(6)),
            *(f"(notexist s{i})" for i in range(12)),
            *(f"(allergic_gluten ch{i})" for i in range(6)),
            "(not_allergic_gluten ch6) (not_allergic_gluten ch7)",
            *(f"(waiting ch{i} table{(i % 3) + 1})" for i in range(8)),
        ]
        goals = " ".join(f"(served ch{i})" for i in range(8))
        cs_prob.write_text(f"""
(define (problem cs-v07-p)
  (:domain child-snack-v07)
  (:objects
    {children} - child
    {breads} - bread-portion
    {contents} - content-portion
    {sandwiches} - sandwich
    tr1 tr2 tr3 - tray
    table1 table2 table3 - place
  )
  (:init {" ".join(init_lines)})
  (:goal (and {goals}))
)
""")
        r = run_cmd([str(autoplan), "--time-limit", "10", str(cs_dom), str(cs_prob), str(cs_plan)])
        assert r.returncode == 0, f"Childsnack-style v0.7 test failed: {r.stdout}\n{r.stderr}"
        check_val(cs_dom, cs_prob, cs_plan)
        print("[PASS] v0.7 childsnack-style symmetry + non-replenishable trap + VAL")

        # 28. v0.7 schedule-style multi-landmark high-fact-count ADL/STRIPS task + ival/Validate
        sched_dom = tmp_dir / "sched_dom.pddl"
        sched_prob = tmp_dir / "sched_prob.pddl"
        sched_plan = tmp_dir / "sched.plan"
        sched_dom.write_text("""
(define (domain schedule-v07)
  (:requirements :strips :typing :negative-preconditions :conditional-effects)
  (:types part shape surface colour temperature machine)
  (:constants
    cylindrical oblong - shape
    polished smooth rough - surface
    blue red yellow - colour
    cold hot - temperature
    polisher roller lathe grinder painter - machine
  )
  (:predicates
    (shape ?p - part ?s - shape)
    (surface-condition ?p - part ?s - surface)
    (painted ?p - part ?c - colour)
    (temperature ?p - part ?t - temperature)
    (busy ?m - machine)
    (scheduled ?p - part)
    (objscheduled)
  )
  (:action do-polish
    :parameters (?p - part)
    :precondition (and (not (busy polisher)) (temperature ?p cold) (not (scheduled ?p)))
    :effect (and
      (busy polisher)
      (scheduled ?p)
      (surface-condition ?p polished)
      (forall (?s - surface) (when (and (not (= ?s polished)) (surface-condition ?p ?s))
                                  (not (surface-condition ?p ?s))))
    ))
  (:action do-lathe
    :parameters (?p - part)
    :precondition (and (not (busy lathe)) (not (scheduled ?p)))
    :effect (and
      (busy lathe)
      (scheduled ?p)
      (shape ?p cylindrical)
      (surface-condition ?p rough)
      (forall (?sh - shape) (when (and (not (= ?sh cylindrical)) (shape ?p ?sh))
                                 (not (shape ?p ?sh))))
      (forall (?sf - surface) (when (and (not (= ?sf rough)) (surface-condition ?p ?sf))
                                   (not (surface-condition ?p ?sf))))
      (forall (?c - colour) (when (painted ?p ?c) (not (painted ?p ?c))))
    ))
  (:action do-roll
    :parameters (?p - part)
    :precondition (and (not (busy roller)) (not (scheduled ?p)))
    :effect (and
      (busy roller)
      (scheduled ?p)
      (shape ?p cylindrical)
      (temperature ?p hot)
      (not (temperature ?p cold))
      (forall (?sh - shape) (when (and (not (= ?sh cylindrical)) (shape ?p ?sh))
                                 (not (shape ?p ?sh))))
      (forall (?c - colour) (when (painted ?p ?c) (not (painted ?p ?c))))
    ))
  (:action do-cool
    :parameters (?p - part)
    :precondition (temperature ?p hot)
    :effect (and (not (temperature ?p hot)) (temperature ?p cold)))
  (:action do-spray-paint
    :parameters (?p - part ?c - colour)
    :precondition (and (not (busy painter)) (temperature ?p cold) (not (scheduled ?p)))
    :effect (and
      (busy painter)
      (scheduled ?p)
      (painted ?p ?c)
      (forall (?oc - colour) (when (and (not (= ?oc ?c)) (painted ?p ?oc))
                                   (not (painted ?p ?oc))))
    ))
  (:action time-step
    :parameters ()
    :precondition ()
    :effect (and
      (forall (?m - machine) (when (busy ?m) (not (busy ?m))))
      (forall (?p - part) (when (scheduled ?p) (not (scheduled ?p))))
    ))
)
""")
        # 24 parts -> hundreds of facts and > 72 landmarks (shape, surface, colour, cooling, time-step)
        parts = " ".join(f"p{i}" for i in range(24))
        s_inits = []
        s_goals = []
        colours = ["blue", "red", "yellow"]
        for i in range(24):
            s_inits.append(f"(shape p{i} oblong) (surface-condition p{i} rough) (temperature p{i} cold)")
            if i % 3 == 0:
                s_goals.append(f"(shape p{i} cylindrical) (surface-condition p{i} polished) (painted p{i} {colours[i % 3]})")
            elif i % 3 == 1:
                s_goals.append(f"(surface-condition p{i} polished) (painted p{i} {colours[i % 3]})")
            else:
                s_goals.append(f"(shape p{i} cylindrical) (painted p{i} {colours[i % 3]})")
        sched_prob.write_text(f"""
(define (problem sched-v07-p)
  (:domain schedule-v07)
  (:objects {parts} - part)
  (:init {" ".join(s_inits)})
  (:goal (and {" ".join(s_goals)}))
)
""")
        r = run_cmd([str(autoplan), "--time-limit", "10", str(sched_dom), str(sched_prob), str(sched_plan)])
        assert r.returncode == 0, f"Schedule-style v0.7 test failed: {r.stdout}\n{r.stderr}"
        check_val(sched_dom, sched_prob, sched_plan)
        print("[PASS] v0.7 schedule-style multi-landmark ADL/STRIPS + VAL")

        # 29. v0.7 symmetric objects with cond_effects + mixed 0/positive action costs + ival/Validate
        sym_ce_dom = tmp_dir / "sym_ce_dom.pddl"
        sym_ce_prob = tmp_dir / "sym_ce_prob.pddl"
        sym_ce_plan = tmp_dir / "sym_ce.plan"
        sym_ce_dom.write_text("""
(define (domain sym-ce-cost)
  (:requirements :strips :typing :negative-preconditions :conditional-effects :action-costs)
  (:types pkg worker)
  (:predicates
    (at-depot ?p - pkg)
    (delivered ?p - pkg)
    (priority ?p - pkg)
    (bonus ?p - pkg)
    (idle ?w - worker)
    (certified ?w - worker)
    (all-done)
  )
  (:functions (total-cost) - number)
  (:action certify
    :parameters (?w - worker)
    :precondition (and (idle ?w) (not (certified ?w)))
    :effect (and (certified ?w) (increase (total-cost) 0)))
  (:action ship
    :parameters (?p - pkg ?w - worker)
    :precondition (and (at-depot ?p) (idle ?w))
    :effect (and
      (not (at-depot ?p))
      (delivered ?p)
      (when (certified ?w) (bonus ?p))
      (increase (total-cost) 2)
    ))
  (:action finish-check
    :parameters (?p - pkg)
    :precondition (and (delivered ?p) (bonus ?p) (priority ?p))
    :effect (and (all-done) (increase (total-cost) 1)))
)
""")
        # p0..p4 (p0..p3 symmetric non-priority; p4 asymmetric priority); w0..w4 symmetric workers
        sym_ce_prob.write_text("""
(define (problem sym-ce-cost-p)
  (:domain sym-ce-cost)
  (:objects p0 p1 p2 p3 p4 - pkg w0 w1 w2 w3 w4 - worker)
  (:init
    (at-depot p0) (at-depot p1) (at-depot p2) (at-depot p3) (at-depot p4)
    (priority p4)
    (idle w0) (idle w1) (idle w2) (idle w3) (idle w4)
    (= (total-cost) 0)
  )
  (:goal (and (delivered p0) (delivered p1) (delivered p2) (delivered p4) (all-done)))
  (:metric minimize (total-cost))
)
""")
        r = run_cmd([str(autoplan), "--time-limit", "10", str(sym_ce_dom), str(sym_ce_prob), str(sym_ce_plan)])
        assert r.returncode == 0, f"Symmetric cond_effects + cost test failed: {r.stdout}\n{r.stderr}"
        check_val(sym_ce_dom, sym_ce_prob, sym_ce_plan)
        print("[PASS] v0.7 symmetric cond_effects + mixed 0/positive costs + VAL")

        # 30. v0.16 Spanner irreversible consumable resource trap + VAL
        sp_dom = tmp_dir / "sp_dom.pddl"
        sp_prob = tmp_dir / "sp_prob.pddl"
        sp_plan = tmp_dir / "sp.plan"
        sp_dom.write_text("""
(define (domain spanner-v16)
  (:requirements :typing :strips)
  (:types location locatable - object man nut spanner - locatable)
  (:predicates
    (at ?m - locatable ?l - location)
    (carrying ?m - man ?s - spanner)
    (useable ?s - spanner)
    (link ?l1 - location ?l2 - location)
    (tightened ?n - nut)
    (loose ?n - nut))
  (:action walk
    :parameters (?start - location ?end - location ?m - man)
    :precondition (and (at ?m ?start) (link ?start ?end))
    :effect (and (not (at ?m ?start)) (at ?m ?end)))
  (:action pickup_spanner
    :parameters (?l - location ?s - spanner ?m - man)
    :precondition (and (at ?m ?l) (at ?s ?l))
    :effect (and (not (at ?s ?l)) (carrying ?m ?s)))
  (:action tighten_nut
    :parameters (?l - location ?s - spanner ?m - man ?n - nut)
    :precondition (and (at ?m ?l) (at ?n ?l) (carrying ?m ?s) (useable ?s) (loose ?n))
    :effect (and (not (loose ?n)) (not (useable ?s)) (tightened ?n)))
)
""")
        locs = " ".join(f"l{i}" for i in range(1, 9))
        sps = " ".join(f"s{i}" for i in range(1, 9))
        nuts = " ".join(f"n{i}" for i in range(1, 9))
        links = ["(link shed l1)"] + [f"(link l{i} l{i+1})" for i in range(1, 8)] + ["(link l8 gate)"]
        sp_inits = (
            ["(at bob shed)"] + links
            + [f"(at s{i} l{i}) (useable s{i})" for i in range(1, 9)]
            + [f"(at n{i} gate) (loose n{i})" for i in range(1, 9)]
        )
        sp_goals = " ".join(f"(tightened n{i})" for i in range(1, 9))
        sp_prob.write_text(f"""
(define (problem sp-v16-p)
  (:domain spanner-v16)
  (:objects bob - man {sps} - spanner {nuts} - nut shed gate {locs} - location)
  (:init {" ".join(sp_inits)})
  (:goal (and {sp_goals}))
)
""")
        r = run_cmd([str(autoplan), "--time-limit", "10", str(sp_dom), str(sp_prob), str(sp_plan)])
        assert r.returncode == 0, f"v0.16 spanner test failed: {r.stdout}\n{r.stderr}"
        check_val(sp_dom, sp_prob, sp_plan)
        print("[PASS] v0.16 irreversible consumable resource supply-demand dead-end + VAL")

        # 31. v0.16 Lifted ADL (--lifted-only) universal preconditions + conditional effects + VAL
        bc_dom = tmp_dir / "bc_dom.pddl"
        bc_prob = tmp_dir / "bc_prob.pddl"
        bc_plan = tmp_dir / "bc.plan"
        bc_dom.write_text("""
(define (domain briefcase-v16)
  (:requirements :strips :typing :adl)
  (:types loc item)
  (:predicates (is-at ?l - loc) (at ?x - item ?l - loc) (in ?x - item) (locked ?l - loc))
  (:action move
    :parameters (?m ?l - loc)
    :precondition (and (is-at ?m) (not (= ?m ?l))
                       (forall (?k - loc) (imply (= ?k ?l) (not (locked ?k)))))
    :effect (and (is-at ?l) (not (is-at ?m))
                 (forall (?x - item)
                   (when (in ?x) (and (at ?x ?l) (not (at ?x ?m)))))))
  (:action put-in
    :parameters (?x - item ?l - loc)
    :precondition (and (is-at ?l) (at ?x ?l) (not (in ?x)))
    :effect (in ?x))
  (:action take-out
    :parameters (?x - item)
    :precondition (in ?x)
    :effect (not (in ?x)))
)
""")
        bc_prob.write_text("""
(define (problem bc-v16-p)
  (:domain briefcase-v16)
  (:objects home office bank - loc p1 p2 - item)
  (:init (is-at home) (at p1 home) (at p2 office) (locked bank))
  (:goal (and (at p1 office) (at p2 home) (not (in p1)) (not (in p2))))
)
""")
        r = run_cmd([str(autoplan), "--lifted-only", "--time-limit", "10", str(bc_dom), str(bc_prob), str(bc_plan)])
        assert r.returncode == 0, f"v0.16 lifted ADL test failed: {r.stdout}\n{r.stderr}"
        check_val(bc_dom, bc_prob, bc_plan)
        print("[PASS] v0.16 lifted ADL (forall pre + forall/when effects) + VAL")

        # A task solved before the first checkpoint must follow the same
        # initial search with and without the continuation policy.
        plans = []
        for name, flags in (("default", []), ("control", ["--no-v19-continuation"]),
                            ("uninterrupted", ["--no-restarts"])):
            plan = tmp_dir / f"initial-{name}.plan"
            r = run_cmd([str(autoplan), "--no-agenda", "--no-bfws-early", "--no-lifted",
                         "--time-limit", "60", *flags, str(bw_dom), str(bw_prob), str(plan)])
            assert r.returncode == 0, f"{name} failed: {r.stdout}\n{r.stderr}"
            assert "phase=initial" in r.stdout and "restarts=0" in r.stdout, r.stdout
            check_val(bw_dom, bw_prob, plan)
            plans.append(plan.read_text())
        assert plans[0] == plans[1] == plans[2], "Continuation changed a pre-checkpoint plan"
        print("[PASS] Initial search and continuation control + VAL")

        # A binary counter has a unique path to the high bit. Its shortest
        # plan has 2**27 steps, so a brief search cannot prove it unsolvable.
        counter_dom = tmp_dir / "counter.pddl"
        counter_prob = tmp_dir / "count.pddl"
        counter_plan = tmp_dir / "count.plan"
        bits = [f"(b{i})" for i in range(28)]
        increments = []
        for i, bit in enumerate(bits):
            lower = " ".join(bits[:i])
            reset = " ".join(f"(not {b})" for b in bits[:i])
            increments.append(f"""(:action increment-{i} :parameters ()
                :precondition (and (not {bit}) {lower})
                :effect (and {bit} {reset}))""")
        counter_dom.write_text(f"""(define (domain counter)
            (:requirements :strips :negative-preconditions)
            (:predicates {" ".join(bits)})
            {" ".join(increments)})""")
        counter_prob.write_text(f"""(define (problem count) (:domain counter)
            (:init) (:goal {bits[-1]}))""")
        r = run_cmd([str(autoplan), "--no-agenda", "--no-bfws-early", "--no-lifted",
                     "--time-limit", "0.05", str(counter_dom), str(counter_prob), str(counter_plan)])
        assert r.returncode == 11, f"Interrupted counter search: {r.stdout}\n{r.stderr}"
        assert not counter_plan.exists(), "Interrupted search wrote a plan"
        print("[PASS] Interrupted search on a solvable counter exits with resource limit")

    print("All integration tests passed!")
