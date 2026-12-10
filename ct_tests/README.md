# Constant-time tests

This directory tests the claims made by the library: every function claimed to be constant time must be reported
as secure by **Timecop** and **Binsec**, and every `_not_constant_time` counterpart must be reported as leaking
(it is a *negative control*: it shows that the tools would have seen the leak).

The tools are run through the [ct-fuzzing-toolchain](https://gitlab.com/adjonyok-group/adjonyok-project), which
generates the test harnesses, runs the tools inside its Docker image, and gates the result against a policy.
The toolchain is described in *Systematic Timing Leakage Analysis of NIST PQDSS Candidates: Tooling and Lessons Learned*
([arXiv:2509.04010](https://arxiv.org/abs/2509.04010)). Only Timecop and Binsec are used here; the statistical tools of
the toolchain (dudect, RTLF) need measurements on dedicated hardware and are not run.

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
