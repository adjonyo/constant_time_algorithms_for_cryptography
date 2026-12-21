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
| `make_entry_point.py` | generates the entry points of the four tools and the policy of the gate from the targets (`tree`), and checks that the committed ones are up to date (`check`) |
| `entry_points/` | the generated entry points (committed): `timecop/`, `binsec/`, `policy/`, `dudect/`, `rtlf/`, one set of files per module. They are the files which the tools are run on. See `entry_points/README.md` for each file and each field, and for the commands which run one target by hand |
| `save_harnesses.py`, `entry_points/<tool>/harness/` | the harness sources which the toolchain generated from the entry points, copied from the directories of the runs for review, with their digests (`entry_points/harness_manifest.json`); `save_harnesses.py check` verifies them |
| `run.sh`, `in_container.sh` | build the library in the image of the toolchain and run the gate with Timecop and Binsec |
| `collect.py` | collects the verdicts and a capture of the output of the tools |
| `results/<module>.json` | the collected results (committed) |
| `make_evidence.py` | generates the appendix `book/evidence.tex` and the tables of the chapter on verification (`book/evidence_*.tex`) from the results |
| `measure_remote.sh`, `measure_on_machine.py` | collect the timing measurements on a dedicated machine, through ssh (dudect, measurements only) |
| `measurements/` | the measurements of the targets (committed), their index and the description of the collection (`measurements/README.md`) |
| `measurements_controls/` | A/A control measurements (both classes identical), from which the noise floor of the measurement process is derived |
| `measurements_investigation/` | the measurements made to look at the differences reported on constant-time targets (variants of the two classes) |
| `make_delta.py`, `rtlf_delta.json` | the rule which gives RTLF its second smallest difference of interest (Delta), from the control measurements |
| `run_statistics.sh`, `in_container_statistics.sh`, `rtlf_seed.R` | run dudect (statistics only) and RTLF on the saved measurements, in the image of the toolchain |
| `run_statistics_collection.sh`, `statistics_collection.py` | the same two tools on the controls and on the investigation measurements (`results_statistical/controls.json`, `investigation.json`) |
| `experiments/` | two experiments with the performance counters, made to tell an effect of the input from an effect of the measurement |
| `collect_statistics.py`, `results_statistical/<module>.json` | the verdicts of the two tools for each target (committed), and `results_statistical/SUMMARY.md` |
| `make_statistical_evidence.py` | generates the tables of the book about the statistical tools (`book/statistical_*.tex`) and the two `SUMMARY.md` |
| `describe_measurements.py` | prints the quantiles of the two classes of a target: a reading aid, not a test |

## Running

Requirements: Docker and the image of the toolchain, `docker pull olivierkoffi/ct-fuzzing-toolchain:2026-12-21`
([Docker Hub](https://hub.docker.com/r/olivierkoffi/ct-fuzzing-toolchain)). The image contains the tools and the toolchain
itself, at the version used for the results of this repository. When a checkout of the toolchain project is found
(`../adjonyok-project` by default, variable `CT_TOOLCHAIN`), it is used instead of the copy of the image; the
measurements on a dedicated machine (`measure_remote.sh`) need such a checkout.

```bash
# one module (results copied to ct_tests/results/<module>.json)
./ct_tests/run.sh utils

# a few targets only, while working on them (results stay in build/ct/<module>/)
./ct_tests/run.sh utils constant_time_memcmp utils_memcmp_not_constant_time

# regenerate the appendix of the book
python3 ct_tests/make_evidence.py
```

After a change in `targets/`, regenerate the entry points first: `python3 ct_tests/make_entry_point.py tree`.
`run.sh` stops when `entry_points/` is not what the targets generate (`make_entry_point.py check`), so that the
committed files are always the ones which were run. After the run, save the harnesses which the toolchain
generated, and check them:

```bash
python3 ct_tests/save_harnesses.py gate build/ct $(git -C ../adjonyok-project rev-parse --short HEAD) utils
python3 ct_tests/save_harnesses.py check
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

dudect and RTLF compare the execution times of two classes of inputs. Measuring and analysing are separate steps.

```bash
# 1. measurements, on a dedicated machine (gcc, python3; no Docker, no root), one target at a time,
#    each harness pinned to an isolated core; the files come back in ct_tests/measurements/
CT_MEASURE_HOST=user@machine ./ct_tests/measure_remote.sh start
CT_MEASURE_HOST=user@machine ./ct_tests/measure_remote.sh status
CT_MEASURE_HOST=user@machine ./ct_tests/measure_remote.sh fetch
#    A/A controls and variants of the classes, from the same copy on the machine (see measurements/README.md)
CT_MEASURE_HOST=user@machine CT_MEASURE_OUT=controls ./ct_tests/measure_remote.sh again --variants aa-zero aa-random --repeat 3 --targets ...
CT_MEASURE_HOST=user@machine CT_MEASURE_OUT=controls ./ct_tests/measure_remote.sh fetch ct_tests/measurements_controls

# 2. the smallest difference of interest of RTLF, from the controls; then the entry points (manifests of the runs)
python3 ct_tests/make_delta.py && python3 ct_tests/make_entry_point.py tree

# 3. statistics, anywhere, in the image of the toolchain, from the saved files only
./ct_tests/run_statistics.sh all                      # or one module
./ct_tests/run_statistics_collection.sh controls      # the tools on the A/A controls
./ct_tests/run_statistics_collection.sh investigation # and on the variants of the classes
python3 ct_tests/make_statistical_evidence.py && python3 ct_tests/make_evidence.py
```

**The entry point of the two tools is the one of the measurements**, `entry_points/dudect/<module>.json`: the
toolchain generates from it, in its mode *measurements only*, the harness which measures each target, and both
tools analyse the files which this harness wrote. The generated harnesses are saved in
`entry_points/dudect/harness/`. The analysis needs no description of the target, only the files
(`entry_points/rtlf/<module>.json` lists the runs of RTLF and their parameters).

`results_statistical/<module>.json` gives, for each target: the claim, the number of measurements, the verdict of
dudect (`leak`, `no-evidence`, or `not-enough` below 10,000 measurements) with its value of |t|, and two verdicts
of RTLF (`difference`, `no-difference`, or `error` when the tool stops) with their statistic and threshold:
`rtlf` with Delta = 0.01 tick, the default of the toolchain, and `rtlf_noise_floor` with the Delta derived from
the controls. The other parameters are alpha = 0.05, 10,000 bootstrap samples and a fixed seed, so that a second
run gives the same numbers (`results_statistical/versions.txt`).
What the toolchain runs under the name RTLF is SILENT, its successor: one decision, without the list of deciles.

**Delta.** RTLF tests whether the quantiles of the two classes differ by more than Delta. 0.01 tick is below
what the counter resolves. The second value is the noise floor of the measurement process: collections in which
the two classes are identical (`measurements_controls/`) show how large a difference can be when there is nothing
to find, and `make_delta.py` takes the 95th percentile of these differences (`rtlf_delta.json`). Both verdicts are
kept and reported; neither replaces the other.

The step 3 must not be suspended: the toolchain stops an RTLF run after 30 minutes of its clock, and a laptop
which sleeps makes the clock jump. `run_statistics.sh` refuses to store such results; `CT_RESUME=1` with `CT_WORK`
set to the directory of the interrupted run redoes only what was stopped.

**Results.** [`results_statistical/SUMMARY.md`](results_statistical/SUMMARY.md) (generated) gives the counts, the
constant-time targets on which a tool reports a difference, with their class, and the leaking targets which no
tool reports. [`measurements/SUMMARY.md`](measurements/SUMMARY.md) counts what was measured. The reading of these
results, the look at each remaining difference and the limits are in the book, section "Statistical measurements".
These tools do not gate anything: the two classes (all-zero against random) are the same for every target.
