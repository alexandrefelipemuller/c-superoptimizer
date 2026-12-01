# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

`AGENTS.md` holds the repository guidelines (layout, style, test conventions, commit format) and applies here
in full; this file only adds what that one doesn't cover.

## Two tools in one binary

- **AlgoSearch** (`./algosearch --problem NAME ...`): beam search over Mini-C against the built-in `Problem`
  registry in `src/main.cpp`. Described in `docs/ALGOSEARCH_README.md`.
- **c-superoptimizer** (the current focus, `src/superopt/`): imports a C function, searches for a faster
  equivalent, emits C. `./c-superoptimizer` is a symlink to `algosearch`; `main()` dispatches on `argv[0]`.
  `./algosearch superopt ...` and `./algosearch c-import ...` are the same entry points.

Pipeline: `CFrontend` parses the supported C subset into Mini-C AST (`src/ast/`) → the C function becomes a
reference problem → `BeamSearch` (`src/search/`) searches, scored by the `Interpreter` and, with `--time-top K`,
by real `gcc -O2` compiled timing (`CompiledTimer`) → `Superoptimizer` emits C and reports `measured_speedup`
and an `equivalence_level` (`exhaustive` / `fuzzed` / `tested` / `reference`). Design: `docs/superopt.md`.

## Commands

```sh
make                 # builds ./algosearch and the ./c-superoptimizer symlink
make test            # builds/runs ./algosearch_tests (does NOT rebuild ./algosearch -- run make too)
./c-superoptimizer file.c --seconds 60 --time-top 4 --idiom-moves --out file.opt.c
./c-superoptimizer import file.c --func NAME     # check the function imports; print its Mini-C
```

There is no per-test filter: `tests/test_main.cpp` runs every registered `TEST`. To focus, grep the
`[FAIL]` lines in the output. Sample C inputs for experiments live in `tests/c_samples*/`.

Batch/verification scripts in `scripts/`: `run_superopt_battery.sh` (samples × seeds), `c_roundtrip.py`
(compiled check vs. original), `c_speedup.py`, `c_exhaustive_check.py` (unary function on all 2³² inputs).
Timing uses `rdtsc`; Linux x86-64 + gcc only.

## Research conventions

- Read `FINDINGS.md` before changing search or language code; claims are backed by numbered sections in
  `docs/findings/` (new work appends to the last chunk and adds one line to `FINDINGS.md`).
- Speedup claims are medians over matched seeds with a stated budget, comparing a control arm to the
  change; negative results are recorded, not dropped.
- `tested` equivalence is not a proof; only unary functions get `exhaustive`.
