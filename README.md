# RSI Plan

C++20 classical PDDL planner supporting STRIPS, ADL, derived predicates (axioms), and action costs. Website: [https://rsi-plan.github.io/](https://rsi-plan.github.io/).

## Repository Layout

- `rsi-plan/` — C++20 planner source, CMake build configuration, and test suite
- `benchmarks/` — PDDL benchmark suite (`ipc/`, `autoscale/`, `pddl-generators/`)

## Requirements

- C++20 compiler (e.g. GCC 10+ or Clang 12+)
- CMake >= 3.16

## Compile

Build the planner binary:

```bash
cmake -S rsi-plan -B rsi-plan/build -DCMAKE_BUILD_TYPE=Release
cmake --build rsi-plan/build --target rsi-plan -j
```

This produces `rsi-plan/build/rsi-plan`.

To also build and run the C++ unit test suite:

```bash
cmake --build rsi-plan/build -j
ctest --test-dir rsi-plan/build --output-on-failure -j
```

## Usage

Positional form:

```bash
./rsi-plan/build/rsi-plan <domain.pddl> <problem.pddl> <plan.out> [options]
```

Flag form:

```bash
./rsi-plan/build/rsi-plan \
  --domain <domain.pddl> \
  --problem <problem.pddl> \
  --plan <plan.out> \
  [--time-limit <seconds>] \
  [--memory-limit <MiB>]
```

Example:

```bash
./rsi-plan/build/rsi-plan \
  benchmarks/ipc/blocks/domain.pddl \
  benchmarks/ipc/blocks/probBLOCKS-10-0.pddl \
  plan.out \
  --time-limit 60 \
  --memory-limit 4096
```

Common options:

- `--time-limit <sec>` — wall-clock time limit in seconds
- `--memory-limit <mb>` — memory limit in MiB
- `--parse-only` — parse and validate the PDDL task without searching
- `-h`, `--help` — show all CLI options

Exit codes:

- `0` — plan found and written to `<plan.out>` (or `--parse-only` succeeded)
- `10` — task proved unsolvable
- `11` — time or memory limit reached
- `20` — CLI, I/O, or PDDL parse/semantic error
- `21` — unsupported PDDL feature
