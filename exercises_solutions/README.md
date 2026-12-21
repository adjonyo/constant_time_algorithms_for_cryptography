# Corrections of the exercises

The corrections of the exercises of the book (part "Exercises", material in `../exercises/`). They are kept in
the repository and are **not** included in the book.

Try the exercise first. A correction read too early teaches little: most exercises are about finding
something, and the answer is short once it is found.

## Layout

One folder for each chapter, with the same name as in `../exercises/`.

| Path | Content |
|---|---|
| `<series>/SOLUTIONS.md` | the written corrections, one section `## <identifier> - <title>` for each exercise (`algorithms/` has two files: `SOLUTIONS.md` for the rewriting exercises and `SOLUTIONS_explain.md` for the ones which study a pair of the library) |
| `<series>/*.c` | corrected code: a file here replaces the file of the same name of `../exercises/<series>/` |
| `<series>/entry_points/*.json` | completed or corrected entry points and policies of the toolchain |
| `<series>/asm/` | assembly excerpts, each obtained with the compiler and the flags named in its header |
| `measurement/expected/` | outputs of the statistical tools on the saved measurements |
| `toolchain_runs.json` | every Timecop, Binsec and gate run which a correction relies on, with the verdict which was observed |
| `asm_checks.json` | every assembly excerpt, with the compiler, the flags, and the patterns which the correction says are there (or are not) |
| `measurement/statistical_runs.json` | the dudect and RTLF runs of the chapter on measurements, with their verdicts |
| `tools/` | the scripts which make these runs again and compare |
| `check.py` | the checker |

## What the verdicts are valid for

Every "this leaks" and every "this is reported secure" of the corrections was observed, not deduced:

- the verdicts of Timecop and Binsec come from runs in the image of the toolchain, with gcc 13.3 on x86-64 and
  the flags of the entry point (`-g -O2`, or `-g -O0` where stated). They are properties of these builds;
- the assembly excerpts name their compiler and flags (Compiler Explorer identifiers, or the local compiler);
- the outputs of dudect and RTLF are computed from the measurements saved in `../ct_tests/measurements*/`,
  which were collected on the machine described in `../benchmarks/BENCHMARK_MACHINE.md`;
- where an answer could not be checked with the means at hand (the timing of a processor which was not
  available, for example), the correction says so and gives its source.

Binsec is given the leak classes control-flow, memory-access, divisor and dividend, as in `../ct_tests/`.

## Checking

```bash
python3 exercises_solutions/check.py            # about a minute
python3 exercises_solutions/check.py --gcc --toolchain --statistics --online   # everything
```

Without option the checker verifies the text of the exercises (identifiers, levels, files named), the JSON
files, that every exercise has a correction, the build without warning and the tests of the exercises and of
the corrections with the default compiler, the same tests under the address and undefined-behaviour
sanitizers, and the saved assembly excerpts against their patterns.

| Option | What it adds | Needs |
|---|---|---|
| `--gcc` | the builds and the tests with gcc, in the image | Docker, the image |
| `--toolchain` | makes every run of `toolchain_runs.json` again and compares the verdict and the leak classes (341 runs, about two hours; `tools/check_toolchain.py --only <identifier> ...` for a part) | Docker, the image, the checkout of the toolchain |
| `--statistics` | makes the dudect and RTLF runs again (a few minutes) | the same |
| `--online` | compiles the snippets again through the API of Compiler Explorer and checks the patterns | network |

To run the tools on the corrected code by hand: `EX_SOLUTIONS=1 ./ct.sh timecop algorithms/entry_points/algorithms.json`
from `../exercises/` (the outputs go to `build/ct/` here).

After a change of an exercise or of a correction which affects a tool run:
`python3 exercises_solutions/tools/check_toolchain.py --record --only <identifier>` prints what is observed
and writes `toolchain_runs.json.observed`; review it before it replaces the recorded file.
