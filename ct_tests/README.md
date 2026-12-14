# Constant-time tests

This directory tests the claims made by the library: every function claimed to be constant time must be reported
as secure by **Timecop** and **Binsec**, and every `_not_constant_time` counterpart must be reported as leaking
(it is a *negative control*: it shows that the tools would have seen the leak).

The tools are run through the [ct-fuzzing-toolchain](https://gitlab.com/adjonyok-group/adjonyok-project), which
generates the test harnesses, runs the tools inside its Docker image, and gates the result against a policy.
The toolchain is described in *Systematic Timing Leakage Analysis of NIST PQDSS Candidates: Tooling and Lessons Learned*
([arXiv:2509.04010](https://arxiv.org/abs/2509.04010)). Timecop and Binsec gate the claims. The statistical tools of
the toolchain (dudect, RTLF) are run on measurements taken on a dedicated machine: see "Statistical tools" below.

## Layout

| Path | Content |
|---|---|
| `spec.py` | the helper `target(...)` used to describe one implementation under test |
| `targets/<module>.py` | the targets of a module (`TARGETS`), the reports accepted by the policy (`SUPPRESSIONS`) and the functions which are not tested, with the reason (`NOT_TESTED`) |
| `wrappers/ctw_<module>.c` | wrappers which give the functions an interface made of integer arrays and scalars only, and which hold the public test data |
| `make_entry_point.py` | generates the entry point and the policy of the toolchain from the targets |
| `run.sh`, `in_container.sh` | build the library in the image of the toolchain and run the gate with both tools |
| `collect.py` | collects the verdicts and a capture of the output of the tools |
| `results/<module>.json` | the collected results (committed) |
| `make_evidence.py` | generates the appendix `book/evidence.tex` and the tables of the chapter on verification (`book/evidence_*.tex`) from the results |
| `measure_remote.sh`, `measure_on_machine.py`, `patch_dudect_taskset.py` | collect the timing measurements on a dedicated machine, through ssh (dudect, measurements only) |
| `measurements/` | the measurements (committed), their index and the description of the collection (`measurements/README.md`) |
| `run_statistics.sh`, `in_container_statistics.sh`, `rtlf_seed.R` | run dudect (statistics only) and RTLF on the saved measurements, in the image of the toolchain |
| `collect_statistics.py`, `results_statistical/<module>.json` | the verdicts of the two tools for each target (committed) |
| `make_statistical_evidence.py` | generates the tables of the book about the statistical tools (`book/statistical_*.tex`) |
| `describe_measurements.py` | prints the quantiles of the two classes of a target: a reading aid, not a test |

## Running

Requirements: Docker, the image of the toolchain, and a checkout of the toolchain project.

```bash
# one module (results copied to ct_tests/results/<module>.json)
CT_TOOLCHAIN=../adjonyok-project CT_IMAGE=ct-fuzzing-toolchain:dev ./ct_tests/run.sh utils

# a few targets only, while working on them (results stay in build/ct/<module>/)
./ct_tests/run.sh utils constant_time_memcmp utils_memcmp_not_constant_time

# regenerate the appendix of the book
python3 ct_tests/make_evidence.py
```

The outputs of the tools are in `build/ct/<module>/`: `gate.log`, `ct_results_<tool>/report.md`,
`timecop/<target>/`, `binsec/<target>/`.

## The three kinds of claim

| `expect` | Meaning | What the tools must report |
|---|---|---|
| `ct` | constant time | secure (or reports which are all accepted by a reviewed suppression) |
| `leak` | variable-time counterpart | a leak of the listed classes |
| `no-leak-in-this-build` | written with a leaky construct, but the optimising compiler translates it without a leak | secure; the target is run again on a `-O0` build, and the result is recorded |

Binsec explores at most 1,000,000 instructions on a path (a limit of the toolchain). On the targets which are
longer, it answers *unknown*: these targets are gated with Timecop only (`tools=('timecop',)`), and the output of
Binsec is recorded without being counted as a pass.

## What the results are valid for

The library and the harnesses are compiled with `gcc -g -O2` for x86-64, in the image of the toolchain.
A different compiler, version, option or processor can give different results: see the chapter
"Verifying constant-time code" of the book. Binsec is run with the leak classes control-flow, memory-access,
divisor and dividend; word multiplications are assumed to be constant time, as stated in the book.

## Statistical tools

dudect and RTLF compare the execution times of two classes of inputs. The two steps are separate.

```bash
# 1. measurements, on a dedicated machine (gcc, python3, taskset; no Docker, no root), one target at a time,
#    each harness pinned with taskset to an isolated core; the files come back in ct_tests/measurements/
CT_MEASURE_HOST=user@machine ./ct_tests/measure_remote.sh start
CT_MEASURE_HOST=user@machine ./ct_tests/measure_remote.sh status
CT_MEASURE_HOST=user@machine ./ct_tests/measure_remote.sh fetch

# 2. statistics, anywhere, in the image of the toolchain, from the saved files only
./ct_tests/run_statistics.sh all          # or one module
python3 ct_tests/make_statistical_evidence.py && python3 ct_tests/make_evidence.py
```

`results_statistical/<module>.json` gives, for each target: the claim, the number of measurements, the verdict of
dudect (`leak`, `no-evidence`, or `not-enough` below 10,000 measurements) with its value of |t|, and the verdict of
RTLF (`difference`, `no-difference`, or `error` when the tool stops) with its statistic and its threshold.
The parameters are in `results_statistical/versions.txt`: for RTLF, alpha = 0.05, 10,000 bootstrap samples,
Delta = 0.01 (the defaults of the toolchain) and a fixed seed, so that a second run gives the same numbers.
What the toolchain runs under the name RTLF is SILENT, its successor: one decision, without the list of deciles.

The step 2 must not be suspended: the toolchain stops an RTLF run after 30 minutes of its clock, and a laptop
which sleeps makes the clock jump. `run_statistics.sh` refuses to store such results; `CT_RESUME=1` with `CT_WORK`
set to the directory of the interrupted run redoes only what was stopped.

Results of 2026-12-11 (details and limits in the book, section "Statistical measurements"):

| Claim | Measured | dudect reports a leak | RTLF reports a difference | neither |
|---|---|---|---|---|
| constant time | 259 | 7 | 64 | 194 |
| leak | 129 | 100 | 120 | 9 |
| no leak in this build | 31 | 0 | 4 | 27 |

- 116 of the 535 targets are not measured: 6 have no random argument, and for 110 the harness generated by the
  toolchain reads an argument outside its input block (see `measurements/README.md`).
- 45 measured targets have fewer than 10,000 measurements (slow functions): no conclusion.
- Of the 65 constant-time targets reported by a tool, 16 have a reviewed suppression (rejection sampling and
  other public values: their time depends on the input by design), 41 show at most 4 ticks between the quantiles
  of the two classes, and 8 remain to be investigated. RTLF stops without a decision on 13 very short functions.
- These tools do not gate anything: the two classes (all-zero against random) are the same for every target.
