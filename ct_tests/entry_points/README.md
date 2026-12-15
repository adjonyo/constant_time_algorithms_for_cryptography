# Entry points

The files which the [ct-fuzzing-toolchain](https://gitlab.com/adjonyok-group/adjonyok-project) is given for each
of the four tools, one set per module of the library, and the harnesses which it generated from them. They are generated from `ct_tests/targets/<module>.py`
(and, for the two statistical tools, from the index of the measurements) by

```bash
python3 ct_tests/make_entry_point.py tree     # write this directory
python3 ct_tests/make_entry_point.py check    # exit 1 if it is not what `tree` would write
```

and they are committed so that they can be read, compared and run by hand. They are not a copy of what the tools
use: `run.sh`, `run_statistics.sh` and `measure_on_machine.py` read these files, after running `check`, and stop
if the directory is not up to date with the targets. Do not edit them: change the target and run `tree`.

| Path | Tool | What it is |
|---|---|---|
| `timecop/<module>.json` | Timecop | entry point of the gated run: the targets which declare `timecop` (all of them), library built with `gcc -g -O2` |
| `timecop/<module>_O0.json` | Timecop | entry point of the recorded run on a `-O0` build: the targets `no-leak-in-this-build` |
| `binsec/<module>.json` | Binsec | entry point of the gated run: the targets which declare `binsec` |
| `binsec/<module>_attempt.json` | Binsec | entry point of the run which is recorded and not gated: the targets which do not declare `binsec` (execution path longer than the limit of the tool) |
| `binsec/<module>_O0.json` | Binsec | same targets as `timecop/<module>_O0.json` |
| `policy/<module>.json` | gate | the policy against which the gate of the toolchain (`ctagent.py`) compares the reports of Timecop and Binsec |
| `dudect/<module>.json` | dudect and RTLF | entry point of the **measurements**: the toolchain generates from it, in its mode *measurements only*, the harness which measures each target. It is the entry point of both statistical tools, which analyse the files this harness wrote |
| `dudect/<module>_runs.json` | dudect and RTLF | how each target was measured: batch size, number of batches, file |
| `rtlf/<module>.json` | RTLF | the runs of RTLF on the files of measurements, with their parameters. The analysis consumes the files of measurements and needs no description of the target: RTLF takes no entry point at all; for dudect in its mode *statistics only* the toolchain still asks for the entry point, because it builds the statistics program from the same harness source, in which nothing of the target is used but the batch size |
| `<tool>/harness/<module>/<target>.c` | Timecop, Binsec, dudect | the harness which the toolchain generated from the entry of the target, as it was compiled and run (see "The saved harnesses") |
| `dudect/harness_variants/<variant>/<module>/<target>.c` | dudect and RTLF | the harness of a variant of the two classes (control and investigation measurements) |
| `harness_manifest.json` | | digest of each saved harness, digest of the entry it was generated from, commit of the toolchain |

A file exists only when it has at least one target (`sha3` has no `_O0` and no `_attempt` file, for example).

## The saved harnesses

The toolchain writes a C harness for each target and each tool, compiles it against the library and runs it.
These sources are saved here so that what was executed can be read and debugged. They are not generated again
for this purpose: `ct_tests/save_harnesses.py` copies them from the directories of the runs.

| Files | Copied from | What they are |
|---|---|---|
| `timecop/harness/<module>/<target>.c` | the work directory of `run.sh` (`timecop/<target>/`) | the program run under Valgrind: it fills the arguments of `random_data`, poisons the ones of `secret_arguments`, calls the target |
| `binsec/harness/<module>/<target>.c`, `.gdb`, `.ini` | the work directory of `run.sh` (`binsec/<target>/`, or `attempt/binsec/<target>/` for a target which is not gated with Binsec) | the program whose snapshot is explored, the gdb script which takes the snapshot at the call of the target, and the script of Binsec (which globals are secret) |
| `dudect/harness/<module>/<target>.c` | the build directory of `measure_on_machine.py` on the measurement machine | the program which produced `ct_tests/measurements/<module>/<target>_measurements.csv.gz`, with the batch size which was used (`NUMBER_OF_MEASUREMENTS`) |
| `dudect/harness_variants/<variant>/<module>/<target>.c` | same for the controls; derived for the investigation | the same harness with one or two statements of `prepare_inputs` replaced (`VARIANTS` in `measure_on_machine.py`), for the files of `ct_tests/measurements_controls/` and `ct_tests/measurements_investigation/`. The 34 harnesses of the controls are copies of the files compiled on the machine; the others were derived from the saved harness with the same function (`variant_source`), which reproduces the 34 copies byte for byte |

- The same dudect source serves the three modes of the toolchain; the measurements were made with the binary
  compiled with `-DDUDECT_MEASUREMENTS_ONLY` (`gcc -g -O2 -std=c11`), started as
  `./<target> <file> <batches>` and pinned by the toolchain to core 3 with `sched_setaffinity`
  (`--dudect_cpu_core 3`): the pinning is not in the source. dudect (statistics only) compiles the same source
  with `-DDUDECT_STATISTICS_ONLY`: the part which calls the target is then left out, and only the batch size is used.
- The harnesses of the `_O0` runs are the same files: only the flags of the build change (the script checks it).
- All of them were generated by the toolchain at the commit recorded in `harness_manifest.json`
  (`4a8c1aa`, branch `fix-dudect-harness-input-layout`: the corrected generator of the dudect harness).
- The 571 dudect harnesses were also generated a second time, in the image, from the committed entry points and with the same commit of the toolchain: the 571 files are identical to the ones copied from the machine (535 from the collection of 2026-12-14, 36 from the one of the module `symmetric` on 2026-12-15).
- `python3 ct_tests/save_harnesses.py check` verifies that each file has the recorded digest, that it was
  generated from the entry which is in the entry point today, and that no measured or gated target lacks its
  harness. A harness cannot be regenerated without the toolchain: after a change of a target, run the tool again
  (`run.sh <module>`, or a new collection of the measurements) and then
  `save_harnesses.py gate <work directory> <commit>` or `save_harnesses.py dudect <copy of the build directories> <commit>`.

## Fields of an entry point

An entry point (`timecop/`, `binsec/`, `dudect/`) is the JSON format of the toolchain:

```json
{
 "targets": {
  "constant_time_memcmp": {
   "initialization": ["uint8_t a[LEN] = {0}", "uint8_t b[LEN] = {0}", "uint16_t len = LEN"],
   "function_call": "constant_time_memcmp(a, b, len);",
   "return_type": "uint8_t",
   "secret_arguments": ["a", "b"],
   "includes": ["src/utils/utils.h"],
   "random_data": ["a", "b"],
   "additional_block": null,
   "allocate_memory": null,
   "macro": {"LEN": 32}
  }
 },
 "compilation_flags": "-g -O2",
 "compiler": "gcc"
}
```

| Field | Meaning | Field of `spec.target` |
|---|---|---|
| key of `targets` | name of the target: one implementation under test | `name` |
| `initialization` | C declarations of the arguments, in the order of the call. A secret or random scalar has no initialiser; a public one has its value | `decl` |
| `function_call` | the call which is tested; `ctw_...` is a wrapper of `ct_tests/wrappers/` | `call` |
| `return_type` | type of the value returned by the call | `ret` |
| `secret_arguments` | Timecop: marked as secret (poisoned). Binsec: symbolic and secret. dudect: not used | `secret` |
| `includes` | headers included by the harness (resolved from the root of the repository and from `ct_tests/wrappers/`) | `includes` |
| `random_data` | Timecop: filled with random bytes before the call. Binsec: symbolic. dudect: taken from the block of bytes of a measurement, all zero for the class `static` and random for the class `random` | `random` (Timecop, Binsec), `stat_random` (dudect) |
| `macro` | `#define`s of the harness (sizes) | `macros` |
| `additional_block`, `allocate_memory` | not used by this library (no pointer argument: only arrays and scalars) | |
| `compilation_flags`, `compiler` | build of the harness; the library is built with the same flags by `in_container.sh` | `COMPILATION_FLAGS` in `make_entry_point.py` |

The entry points of Timecop and of Binsec of a module differ only by their list of targets. The one of dudect
has all the targets with at least one argument in `random_data`; it differs from the others on the targets which
give `stat_random` (a secret mask on a valid key, which stays at zero for Timecop and Binsec and is random for
the class `random` of dudect).

## Fields of a policy

`policy/<module>.json` is the policy format of the gate of the toolchain (`ct-tools/ct_agent/README.md` there).

| Field | Meaning |
|---|---|
| `targets.<name>.expect` | `ct`: the tools must report the target secure. `leak`: the target is a negative control, the tools must report a leak |
| `targets.<name>.expected_classes` | for a `leak`: the classes which each tool must report (`control-flow`, `memory-access`, `variable-latency`) |
| `targets.<name>.reason` | why the counterpart leaks (the text of the `NOT CONSTANT TIME` comment, shortened) |
| `suppressions` | reports on a constant-time target which are accepted because the value is public by design: tool, target, function, class, reason, reviewer |
| `declassification_policy` | the rules which a suppression may invoke |
| `gate` | `fail_on: open` (a report which is not explained fails the gate), `unknown_is_failure`, `error_is_failure` |

A target `no-leak-in-this-build` has `expect: ct` in the policy: in this build the tools must report it secure.
Its claim is kept in `ct_tests/results/<module>.json`.

## Fields of `dudect/<module>_runs.json`

| Field | Meaning |
|---|---|
| `entry_point` | the entry point from which the harness was generated |
| `collection` | date, compiler, kernel, core, time limit, flags, and what identifies the source and the toolchain which were measured |
| `toolchain_options` | the options of `tiicttools.py` common to all the collections |
| `targets.<name>.measured` | `false` when the target has no harness (with the `reason`) |
| `batch_size` | N: `--additional_tool_options measurements=N`. Fixed when the harness is compiled; a batch of N gives N-1 measurements. dudect (statistics only) must be given the same N |
| `batches_requested`, `batches_collected` | `--dudect_batches`, and the number of whole batches in the file (smaller when the time limit stopped the collection: `stopped_by_timeout`) |
| `measurements`, `static`, `random` | number of lines of the file, and of each class |
| `median_ticks`, `seconds` | median of the measurements, duration of the collection |
| `measurements_file` | the saved file (`gzip -9 -n`) |

## Fields of `rtlf/<module>.json`

| Field | Meaning |
|---|---|
| `entry_point`, `harnesses` | the entry point of the measurements and the directory of the harnesses which produced the files |
| `alpha` | type-1 error of the test (`--alpha`) |
| `bootstrap_samples` | number of bootstrap samples (`--b`) |
| `seed_file` | R profile which fixes the seed of the bootstrap |
| `delta_default` | the smallest difference of interest (`--delta`, in ticks) which is the default of the toolchain |
| `delta_noise_floor_rule` | the rule and the two constants from which the second Delta of each target is computed (`ct_tests/make_delta.py`, from the control measurements) |
| `targets.<name>.measurements_file`, `measurements`, `median_ticks` | the input of the run |
| `targets.<name>.delta` | the values of Delta of the two runs of RTLF on this file: `default` and `noise_floor` |

## Running one target by hand

All the commands run in the image of the toolchain, from a scratch directory, with this repository mounted on
`/repo` and a checkout of the toolchain on `/toolchain`:

```bash
mkdir -p /tmp/ct_one && docker run --rm -it -v "$PWD":/repo:ro -v "$PWD/../adjonyok-project":/toolchain:ro \
    -v /tmp/ct_one:/work -w /work ct-fuzzing-toolchain:dev bash
# inside the container: the library under test, with the wrappers of the module (here utils, which has none)
M=utils; T=constant_time_memcmp; EP=/repo/ct_tests/entry_points
mkdir -p lib && gcc -g -O2 -fPIC -shared -I/repo -I/repo/ct_tests/wrappers -o lib/libctalgo.so /repo/src/*/*.c \
    $(ls /repo/ct_tests/wrappers/ctw_$M.c 2>/dev/null)
COMMON="--path_to_library /work/lib --path_to_includes /repo /repo/ct_tests/wrappers --libraries ctalgo --base-dirs /repo/src"
```

**Timecop** (harness in `timecop/$T/$T.c`, Valgrind report in `timecop/$T/$T.xml`):

```bash
python3 /toolchain/ct-tools/tiicttools.py ct-tests --entry_point $EP/timecop/$M.json --tools timecop \
    --target_basename $T $COMMON --additional_tool_options timeout=300
```

**Binsec** (harness, script and log in `binsec/$T/`):

```bash
python3 /toolchain/ct-tools/tiicttools.py ct-tests --entry_point $EP/binsec/$M.json --tools binsec \
    --target_basename $T $COMMON --additional_tool_options timeout=300 \
    --binsec_features control-flow memory-access divisor dividend
```

**The gate** on one tool and one target, with the policy (what `run.sh` does for all the targets):

```bash
python3 /toolchain/ct-tools/ctagent.py run --workdir . --out ct_results --tools timecop \
    --entry_point $EP/timecop/$M.json --policy $EP/policy/$M.json --targets $T \
    --base-dirs /repo/src --path_to_library /work/lib --libraries ctalgo \
    --toolchain-args="$COMMON --additional_tool_options timeout=300"
```

The line of the target in `ct_results/report.md` gives its verdict (`PASS`). The verdict of the whole report is
`FAIL` when only a part of the targets is run: the policy lists the negative controls of the module, and the gate
counts a negative control which was not run as a failure.

`./ct_tests/run.sh utils constant_time_memcmp` does these three steps. For the `_O0` files the library is built
with `-g -O0`, and for `_attempt` the command is the one of Binsec.

**dudect.** A timing measurement made in a container, on a laptop, is not worth much: the saved measurements were
collected natively on a dedicated machine (`ct_tests/measurements/README.md`). The same commands, with N and the
number of batches of `dudect/${M}_runs.json`:

```bash
# harness (dudect/$T/$T.c) and measurements; add --dudect_cpu_core <core> on a machine with an isolated core
python3 /toolchain/ct-tools/tiicttools.py ct-tests --entry_point $EP/dudect/$M.json --tools dudect \
    --target_basename $T $COMMON --dudect_mode measurements --dudect_batches 101 \
    --dudect_measurements_file /work/${T}_measurements.csv --additional_tool_options measurements=1000 timeout=60

# statistics only, on the saved measurements (the directory given must hold <target>_measurements.csv)
mkdir -p csv && gzip -dc /repo/ct_tests/measurements/$M/${T}_measurements.csv.gz > csv/${T}_measurements.csv
python3 /toolchain/ct-tools/tiicttools.py ct-tests --entry_point $EP/dudect/$M.json --tools dudect \
    --target_basename $T $COMMON --dudect_mode statistics --dudect_measurements_file /work/csv/ \
    --additional_tool_options measurements=1000 timeout=600
cat dudect/$T/$T.log
```

**RTLF**, on the same file, with the parameters and one of the two values of Delta of `rtlf/$M.json`
(started from the directory of the image which holds the R scripts):

```bash
cd /tii_dast && R_PROFILE_USER=/repo/ct_tests/rtlf_seed.R python3 /toolchain/ct-tools/tiicttools.py ct-tests \
    --tools rtlf --input_file /work/csv/${T}_measurements.csv --output_folder /work/rtlf \
    --alpha 0.05 --b 10000 --delta 0.01
cat /work/rtlf/${T}_measurements_summary_results.json
```

`./ct_tests/run_statistics.sh utils` does the last two steps for all the targets of a module.
