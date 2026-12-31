# Autoplan: Technical Roadmap toward a State-of-the-Art C++ Classical PDDL Planner

Autoplan is a C++20 classical planning system developed through an automated LLM hill-climbing loop, targeting the **2027 International Planning Competition (IPC 2027) Classical Tracks** (`CALL.txt`).

---

## 1. IPC 2027 Target Specification (`CALL.txt`)

### 1.1 Competition Tracks & Scoring

Autoplan aims to support all four IPC 2027 classical tracks:

| Track                | Time Limit    | Input Restrictions                                    | Scoring Function                                                                  | Existing Key Algorithmic Demands                                                                                                                |
| :------------------- | :------------ | :---------------------------------------------------- | :-------------------------------------------------------------------------------- | :---------------------------------------------------------------------------------------------------------------------------------------------- |
| **optimal**          | 30 min        | Full IPC PDDL 3.1 subset                              | Number of tasks solved optimally; suboptimal plans count as invalid               | Admissible heuristics (`h_LM-cut`, `h_CEGAR`, SCP, operator counting), symbolic search, symmetry/POR pruning                                    |
| **agile**            | 5 min (300 s) | Full IPC PDDL 3.1 subset                              | $1$ if $T \le 1$; $1 - \frac{\log T}{\log 300}$ if $1 < T \le 300$; $0$ otherwise | Fast invariant/FDR translation, reachability grounding, `h_FF`/`h_CEA`, preferred operators, width-based search (`BFWS`/`IW`), decoupled search |
| **plan-improvement** | 30 min        | Full IPC PDDL 3.1 subset + initial plan of cost $G$   | $\frac{\log(G/C)}{\log(G/C^*)}$ if $C < G$, else $0$                              | Anytime Weighted $A^*$, restarting search, Large Neighborhood Search (LNS), subplan re-planning, redundant-action elimination                   |
| **hard-to-ground**   | 30 min        | **No axioms, no conditional effects, no quantifiers** | $C^* / C$ on solved tasks                                                         | Lifted planning: join-tree/Yannakakis successor generation, Datalog relaxed heuristics, lifted width/GBFS search                                |

### 1.2 Compute Constraints, Packaging, & Disqualification Rules

- **Per-task resources**: **1 CPU core**, **8 GB RAM**, **no internet connection**.
- **Submission**: Private repository branch `ipc2027-classical` with root `Apptainer.<shortname>` container recipes declaring supported tracks via the `Tracks` label. One variant per planner abstract; feature freeze in late March / early April 2027.
- **Zero-tolerance soundness rule**: Returning an invalid plan in one domain invalidates **all** tasks in that domain; returning invalid plans in more than one domain **disqualifies the entire entry**. Soundness verified by VAL is therefore a non-negotiable invariant at every iteration.

---

## 2. Full PDDL 3.1 Fragment Roadmap

Autoplan must parse 100% of the competition and benchmark PDDL fragment cleanly and execute all features soundly:

1. **Core STRIPS & Costs**: `:strips`, `:action-costs` (`total-cost`, `increase`, constant and function-valued costs, unit-cost fallback when `:action-costs` is absent).
2. **Typing & Equality**: `:typing` (hierarchical types, default `object`, `(either t1 t2)`), `:constants`, `:equality` (`=`, `(not (= ...))`).
3. **Negative & Disjunctive Preconditions**: `:negative-preconditions`, `:disjunctive-preconditions` (`or`, `imply`), arbitrary nested boolean formulas.
4. **Quantifiers**: `:universal-preconditions` (`forall`), `:existential-preconditions` (`exists`), `:quantified-preconditions`.
5. **Conditional & Quantified Effects**: `:conditional-effects` (`when`, nested `forall` effects, simultaneous effect semantics — collect all triggered add/delete/numeric effects before applying to avoid intra-action ordering bugs).
6. **Axioms / Derived Predicates**: `:derived-predicates` (`(:derived (<pred> ?v...) <formula>)`), stratified fixed-point evaluation (required for full ADL/IPC satisficing coverage, excluded only from `hard-to-ground`).

---

## 3. Benchmark, Baseline, & Evaluation Infrastructure

### 3.1 Benchmark Suite (`benchmarks/manifest.json`)
- **Autoscale**: `AI-Planning/autoscale-benchmarks` (`21.11-agile-strips` only).
- **IPC**: `aibasel/downward-benchmarks` (`suite_satisficing()` only: STRIPS + ADL).
- **PDDL Generators**: `AI-Planning/pddl-generators` (up to 10 distinct problems per domain, object counts linearly scaled up to `1000` where structurally feasible).
- **Deduplication & Canonical Normalization**: Content-hash deduplication across all three sources (`ipc` -> `autoscale` -> `pddl-generators`); all domain variants (`blocks`/`ipcxx-blocksworld`, `logistics98`/`logistics00`, `depot`/`depots`, etc.) normalized to digit-free, prefix/suffix-free canonical domain names.

### 3.2 Baselines (`baselines/`)
- **`lama-first`**: Fast Downward (`aibasel/downward`) `--alias lama-first`.
- **`decstar`**: DecStar (`ipc2023-classical/planner15`) `--alias seq-agl-decstar`.
- **`levitron`**: Levitron (`ipc2023-classical/planner8`) hybrid agile planner (Scorpion Maidu `seq-agl-maidu` + Powerlifted agile portfolio fallback).

### 3.3 Experiment Harness & Validation (`experiments/`)
- **Validator**: In-repo improved version of VAL `experiments/ival/build/ival` (and upstream `experiments/val/build/Release/bin/Validate`). Every produced plan is verified by iVAL; any rejection marks `invalid_plan`.
- **Resource Limits & Interactive Compute Node Workflow**:
  - Autoplan development iterations run with **60 seconds** wall-clock timeout and **4 GiB** memory limit per problem on the Trillium CPU cluster (192 CPUs, ~755 GiB RAM per whole node, RAM-backed `$SLURM_TMPDIR`); baselines (`lama-first`, `decstar`, `levitron`) are evaluated on Trillium with **30 minutes (1800 s)** and **8 GiB** memory limit so logs can be reused across envelopes.
  - When developing directly inside an **interactive Trillium compute node** allocation (e.g., `tri0xxx`), `experiments/trillium.py` auto-detects local cluster execution:
    - Compilation (`python3 experiments/trillium.py build --target vX.Y`), CTest / ASan-UBSan verification, the 100% parse gate (`python3 experiments/trillium.py parse-gate --solver vX.Y`), and fast parallel smoke/ablation runs (`python3 experiments/trillium.py smoke ...` or `experiments/run_experiments.py --jobs auto`) run directly on the interactive compute node using high concurrency (up to 160 workers) and `$SLURM_TMPDIR`.
    - Full 4,431-task benchmark evaluations MUST still be submitted as dedicated Slurm whole-node batch jobs (`python3 experiments/trillium.py submit --solvers vX.Y --num-shards 4 --time 00:20:00`) rather than running on the interactive compute node. Because Trillium restricts `sbatch --partition=compute` to login nodes, `trillium.py submit` automatically hops over SSH to `$SLURM_SUBMIT_HOST` (e.g. `tri-login01`) when invoked from a compute node.
- **Visualisation (`visualisation/generate_report.py` -> `visualisation/index.html`)**: Self-contained HTML report comparing `v*` against `lama-first`, `decstar`, and `levitron`, with support for clamping higher-limit baseline logs down to tighter resource envelopes (e.g., 60 s timeout / 4 GiB memory via auto-clamping or `--timeout-limit` / `--memory-limit`).

---

## 4. Automated LLM Hill-Climbing Workflow

Every improvement iteration (`v0.1` -> `v0.2` -> ...) follows a strict scientific loop, output findings in the conversations after each step is completed:

1. **Analyze Results**: 
   - Compare the latest `.logs/vX.Y.json` against `lama-first`, `decstar`, `levitron`, and `vX.(Y-1)` across canonical domains (inspecting solved counts, timeout vs. memout vs. unsolvable breakdown, runtime distribution, and object-count scaling).
2. **Formulate Hypothesis**: 
   - Identify a single high-impact bottleneck and propose a general targeted algorithmic change that is not a hardcoded solution to a specific domain
   - Do not focus too much on parameter tuning but more on impactful and innovative changes. Changes can be in high-level algorithms and low-level optimisations.
3. **Implement in C++20**: 
   - Write clean, modular C++20 code under the new version directory (or active planner tree) with `-O3 -Wall -Wextra`, internal time/memory guards, and zero hardcoded domain/problem special cases.
   - Do not modify any other code besides `src/vX.Y` and reports unless explicitly asked for
4. **Verify Build, Unit Tests, & 100% Parse Gate**:
   - Compile in Release mode with zero errors/warnings (on an interactive Trillium compute node, use `python3 experiments/trillium.py build --target vX.Y` or `cmake --build -j64`).
   - Run C++ unit/integration tests (and ASan/UBSan on new components) and validate sample plans with `experiments/ival/build/ival` (and `experiments/val/build/Release/bin/Validate` when built).
   - Run `autoplan --parse-only` across 100% of `benchmarks/manifest.json` (`python3 experiments/trillium.py parse-gate --solver vX.Y`, finishing in a few seconds in parallel on an interactive compute node; must remain **0 parse failures**).
5. **Run Benchmark Evaluation**:
   - Run fast parallel smoke/ablation subsets on bottleneck domains directly on the interactive Trillium compute node (`python3 experiments/trillium.py smoke --solver vX.Y --manifest ... --output ...`, or `experiments/run_experiments.py --jobs auto`), using `$SLURM_TMPDIR` and up to 160 concurrent workers.
   - Launch dedicated Slurm batch jobs via `python3 experiments/trillium.py submit --solvers vX.Y --time 00:20:00 --num-shards 4 --timeout 60 --memory-mb 4096` for full 4,431-task `benchmarks/manifest.json` evaluations (do NOT run the full 4,431-task benchmark on the interactive compute node; keep full evaluations in fresh isolated Slurm jobs), then merge shards with `python3 experiments/trillium.py merge-shards`.
   - **Hard Acceptance Gate**: `invalid_plan == 0` and `validation_error == 0`. Any invalid plan triggers immediate root-cause debugging before promotion.
6. **Update Visualisation & Promote**:
   - Regenerate `visualisation/index.html` via `python3 visualisation/generate_report.py`.
   - Confirm measurable gain in solved tasks / agile score / plan quality over previous best `v*`, record findings, and iterate.
   - Analyse and report major changes made in this version. Output findings in minimal html output in `reports/analysis/autoplan_analysis_vX_Y.html`; explain in style understandable by computer science masters student; title the report AutoPlan vX.Y report
7. **Handoff for next version**
   - Prepare a markdown handoff `reports/handoffs/autoplan_handoff_vX_Y.md` complementing the autoplan analysis reports for the next agent session to work from
8. **Version Control**
   - git add commit push changes to main branch after each version is completed
9.  **Full Benchmark Evaluation**:
   - run heldout full benchmark evaluation which now consists of 1800s timeout and 8GB RAM
   - these experiments should only be done after all previous steps, and previous steps should not run experiments with these higher computation limits
