# Benchmarks

Every implementation of the library is benchmarked, in its constant-time version and in its variable-time
version. The method follows the two sessions of the *Performance measurement workshop* (20 and 24 November
2026); the notes of the workshop are in `workshop_material/performance_measurement_notes.pdf`.

## Layout

| Path | Content |
|---|---|
| `common/bench.{h,c}` | the measurement harness |
| `generate_benchmarks.py` | generates one benchmark per implementation from the descriptions of the constant-time tests (`ct_tests/targets/<module>.py`) |
| `<module>/benchmark_<module>_functions.{c,h}` | the generated benchmarks (do not edit by hand) |
| `binary_field/benchmark_binary_field.{c,h}` | the older benchmarks of the binary field (they use `clock()` and none of the precautions below) |
| `report.py` | turns the CSV of a run into a Markdown report |
| `setup_linux_machine.sh` | checks or applies the configuration of a Linux machine for measurements |
| `BENCHMARK_MACHINE.md` | the reference machine, its configuration and the exact procedure of a run |
| `results/` | the results of the runs which have been kept: `linux_i9-10900T_gcc13.*` is the reference run (CPU cycles, isolated core), `macos_*` an earlier wall-clock run on a laptop |
| `make_book_tables.py` | generates the tables of the chapter "The cost of constant time" of the book from the reference run |
| `workshop_material/` | the notes written from the two sessions of the workshop (the installer `install-bench.sh` and the other material of the speaker are internal and are not distributed in this repository) |

## Running

```bash
python3 benchmarks/generate_benchmarks.py && python3 create_main.py     # after a change of the targets
mkdir -p build && cd build && cmake -DCMAKE_BUILD_TYPE=Release ../ && make

./main/ct-alg-executable benchmark-all                                   # everything
./main/ct-alg-executable benchmark-mlkem                                 # one module
BENCH_FILTER=decaps ./main/ct-alg-executable benchmark-mlkem             # the functions whose name contains "decaps"

# keep the results
BENCH_CSV=run.csv ./main/ct-alg-executable benchmark-all > run.log
python3 ../benchmarks/report.py run.csv > RESULTS.md
```

On the Linux machine dedicated to the measurements, the configuration is installed once with the script of the
workshop, `install-bench.sh` (internal, not distributed in this repository; `BENCHMARK_MACHINE.md` lists everything it sets: kernel parameters which isolate cores from the scheduler, from the
timer tick and from the interrupts, and a boot-time script: turbo off, fixed frequency, ASLR off, access to the
PMU). Hyper-threading is disabled in the firmware setup. The benchmarks are then pinned to an isolated core:

```bash
sudo ./install-bench.sh --system 0-2 --isolated 3-7 --dry-run   # look first
sudo ./install-bench.sh --system 0-2 --isolated 3-7 && sudo reboot
BENCH_CPU=3 ./main/ct-alg-executable benchmark-all                       # on an isolated performance core
```

On another Linux machine, without changing its boot configuration, the settings which can be changed at run time
are applied until the next reboot with:

```bash
./benchmarks/setup_linux_machine.sh check 3          # what is the configuration?
sudo ./benchmarks/setup_linux_machine.sh apply 3     # turbo off, performance governor, SMT off, interrupts moved, PMU access
BENCH_CPU=3 setarch -R ./main/ct-alg-executable benchmark-all            # pinned to CPU 3, without ASLR
sudo ./benchmarks/setup_linux_machine.sh restore
```

Environment variables of the harness: `BENCH_CPU` (pin to a logical CPU, Linux), `BENCH_CSV` (append the
results to a file), `BENCH_FILTER`, `BENCH_SAMPLES` (default 301), `BENCH_SAMPLE_US` (duration of a sample in
microseconds, default 200).

## What the harness does, and why

Each line refers to a lesson of the workshop.

| Rule | How it is applied here |
|---|---|
| Measure CPU cycles with the PMU, not time, and never with `RDTSC` (a wall clock with a fixed rate) | On Linux the cycles and the instructions are read from the PMU through `perf_event`, for the thread and in user mode only. The wall-clock time (`CLOCK_MONOTONIC_RAW`) is always reported next to them |
| The PMU counts the user mode only | Nothing in the library calls the kernel, so the cycles are complete. A function which did would have to be judged on its time |
| Reading a counter costs time (a system call) | The cost of one measurement is measured and printed. One sample is a batch of calls of about 200 microseconds, over which it is amortised |
| Many short counts: a sample must be shorter than the period of the interrupts | 301 samples of about 200 microseconds, instead of one long loop. A function longer than that is measured one call per sample |
| Report a low percentile and the median, not the mean, and not the bare minimum | The 5th percentile and the median are reported, with the interquartile range as a measure of the disturbance |
| Cold code is slow: caches, branch predictor, clock ramp-up | The processor is kept busy for 200 ms at the start, and each function is called for about 2 ms before it is measured |
| The result can depend on the name of the executable, on its arguments and on the environment, through the position of the stack | The benchmarks run on a stack whose pointer is moved to a page boundary. ASLR has to be disabled from outside (`setarch -R`) |
| Turbo, frequency governor, SMT, interrupts, core type (P or E), migration between cores | These belong to the machine: `setup_linux_machine.sh` applies them, `BENCH_CPU` pins the process, and the harness prints the state of each of them at the start of a run, with a warning for the ones which are wrong |
| Functions with rejection sampling have a time which depends on the seed | See the limits below |

## The inputs

The list of the functions and the way to call them come from the constant-time tests, so the benchmarks cover
exactly the implementations which Timecop and Binsec test. Each function is measured on two sets of inputs:

- **test**: the inputs of the constant-time tests. The secret arrays are zero, or the valid keys and
  ciphertexts held by the wrappers of `ct_tests/wrappers`; the secret scalars are pseudo-random.
- **random**: the secret arrays are filled with pseudo-random bytes. A random array is not always a valid
  input (a function may index memory with it), so the call is first tried in a child process, and the
  measurement is skipped if the child does not end normally.

A constant-time function must take the same time on both. This makes the benchmark a (weak) timing test:
a constant-time function whose two times differ is either a function with rejection sampling, or a leak.
It has found one: with Apple Clang 21 at `-O3`, the masked conditional copy at the end of
`prime_field_p256_sub` was compiled into a branch on the borrow (10.0 ns against 13.1 ns). GCC 13, the compiler of
the constant-time tests, does not do it. The masks of the prime field now go through a value barrier.

The time of a variable-time function depends on the input by definition: the ratio between the two versions
of a pair is a property of the input as much as of the code, and the two input sets often give very
different ratios.

## Limits

- **macOS**: the PMU is not accessible from user code without private interfaces and root, the core cannot be
  chosen (the harness only sets the quality-of-service class which favours the performance cores), and turbo and
  the frequency policy cannot be controlled. Only the wall-clock time is reported there, and the numbers are good for
  comparing implementations measured in the same run, not as absolute values.
- **The PMU path has only been tested for compilation**: the Linux environment available when the harness was
  written (a container in a virtual machine) gives no access to the PMU. It has to be checked on a real Linux
  machine.
- **Rejection sampling**: the signatures (ML-DSA, FN-DSA), the samplers and the key generations which loop
  until a candidate is accepted are measured on two fixed inputs only. Their time depends on the number of
  attempts; a correct figure needs a sweep over thousands of deterministic seeds, which is not done here.
- **Data-independent timing mode** (Intel DOIT, Arm DIT): the workshop recommends enabling it for
  cryptographic benchmarks. The harness does not set it.
- **Code alignment**: the layout of the code can move a result by about one percent. The alignment of the
  functions is not forced.
- **Very short functions** (a few nanoseconds) are measured through a call from another object file: the call
  and the loop are a large part of the figure.
