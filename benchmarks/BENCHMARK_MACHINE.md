# The benchmark machine and the measurement setup

This file describes the machine on which the reference performance figures of the library are collected, how it
is configured, and the exact procedure of a run. The results are in `results/linux_i9-10900T_gcc13.{csv,md,log}`.
The reasons behind each setting are summarised in `README.md` ("What the harness does, and why") and in the
chapter "The cost of constant time" of the book.

All the values below were read from the machine on 2026-12-11, the day of the first reference run. The run was made
again on 2026-12-14, after the wrapper of one benchmark had changed, and on 2026-12-15, with the module
`symmetric`, on the same configuration; the results kept are the ones of 2026-12-15 (one run of all the benchmarks), and the measurement environment printed by the harness is at the top of their log.
Nothing on the machine was changed for the runs: it had been configured beforehand with the installer `install-bench.sh` of the workshop (an internal script, not distributed in this repository; the two sections below list everything it sets).

## Hardware

| | |
|---|---|
| Machine | Lenovo ThinkStation, type 30DF (firmware M2WKT46A, 2021-04-16) |
| Processor | Intel Core i9-10900T (Comet Lake, family 6, model 165, stepping 5, microcode 0x100) |
| Cores | 10 cores, all of the same kind (no performance/efficiency split), one socket |
| Hyper-threading | disabled in the firmware setup: one thread per core (`smt/active` = 0) |
| Frequencies | base 1.9 GHz; minimum 0.8 GHz; maximum with turbo 4.6 GHz (turbo is off, see below) |
| Caches | L1 data 32 KiB and L1 instructions 32 KiB per core; L2 256 KiB per core; L3 20 MiB shared |
| Memory | 32 GB, one NUMA node |

## Software

| | |
|---|---|
| Operating system | Ubuntu 24.04 LTS, Linux 6.8.0-149-generic (x86-64) |
| Compiler | gcc 13.3.0 (Ubuntu 13.3.0-6ubuntu2~24.04.1); GNU ld 2.42; glibc 2.39 |
| Build | CMake 3.28.3, `-DCMAKE_BUILD_TYPE=Release`, i.e. `-O3 -DNDEBUG`; no `-march` option, static libraries, no LTO |
| Source | commit `f1242f4` plus the module `symmetric`, its wrappers and its generated benchmarks: the working tree of 2026-12-15 (the commit which contains this file) |

## Boot configuration (kernel command line)

Installed by `install-bench.sh --system 0-2 --isolated 3-9`:

```
isolcpus=domain,managed_irq,3-9 nohz_full=3-9 rcu_nocbs=3-9 rcu_nocb_poll irqaffinity=0-2
nmi_watchdog=0 tsc=reliable clocksource=tsc intel_idle.max_cstate=1 skew_tick=1 transparent_hugepage=never
```

| Parameter | Effect |
|---|---|
| `isolcpus=domain,managed_irq,3-9` | cores 3 to 9 are removed from the scheduler and from the managed interrupts: nothing runs there unless it is pinned there |
| `nohz_full=3-9` | no periodic timer tick on these cores while a single task runs on them |
| `rcu_nocbs=3-9 rcu_nocb_poll` | the RCU callbacks of these cores are executed by kernel threads on the other cores |
| `irqaffinity=0-2` | the interrupts are served by cores 0 to 2 by default |
| `nmi_watchdog=0` | no watchdog interrupt |
| `tsc=reliable clocksource=tsc` | the time-stamp counter is the clock source, without run-time checks |
| `intel_idle.max_cstate=1` | the cores do not enter deep sleep states (only POLL and C1): no wake-up latency |
| `skew_tick=1` | the remaining ticks of the cores are not simultaneous |
| `transparent_hugepage=never` | no background compaction of the memory into huge pages |

Cores 0 to 2 are the *system* cores (everything else runs there, including the SSH session); cores 3 to 9 are
*isolated*. `/sys/devices/system/cpu/isolated` and `nohz_full` both read `3-9`.

## Run-time configuration (applied at each boot by `bench-setup.service`)

| Setting | Value read | Meaning |
|---|---|---|
| `intel_pstate/no_turbo` | 1 | Turbo Boost off: the frequency does not depend on the load of the other cores or on the temperature |
| `intel_pstate/min_perf_pct`, `max_perf_pct` | 100, 100 | the frequency is pinned: minimum = maximum = base clock (1.9 GHz) |
| scaling governor, all cores | `performance` (driver `intel_pstate`, energy preference `performance`) | no ramp-up at the start of a measurement |
| `kernel/randomize_va_space` | 0 | no address space layout randomisation: the same addresses at every run |
| `kernel/perf_event_paranoid` | 0 | the performance counters are available to the users |
| `/sys/devices/cpu/rdpmc` | 2 (set by the boot script; not readable without root) | the `RDPMC` instruction is allowed in user mode |
| `kernel/timer_migration`, `kernel/numa_balancing` | 0, 0 | no migration of timers, no NUMA balancing |
| `vm/stat_interval` | 120 | the memory statistics are refreshed every two minutes instead of every second |
| machine-check polling | off | no periodic polling interrupt |
| unbound workqueues and writeback | cpumask `007` (cores 0 to 2) | kernel work is kept off the isolated cores |
| `irqbalance` | not installed/disabled; interrupt affinities swept to cores 0 to 2 | the interrupts are not moved back |
| transparent huge pages | `never` | |
| clock source | `tsc` | |

Not controlled: the data-independent timing mode of the processor (this processor generation predates the
`DOITM` control), the alignment of the code, and the room temperature. The package temperature read before and
after the run of 2026-12-11 was between 47 and 58 degrees Celsius (it was not read on 2026-12-14 and 2026-12-15); the frequency being fixed at the base clock, far below the
thermal limit, there is no throttling.

## The run

```bash
# on the development machine: copy exactly the committed tree
git archive --format=tar HEAD | ssh <machine> 'mkdir -p ~/ct_bench/src_<commit> && tar -x -C ~/ct_bench/src_<commit>'

# on the benchmark machine
cd ~/ct_bench/src_<commit> && mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc ../ && make -j3     # the build uses the system cores
BENCH_CPU=3 BENCH_SAMPLE_US=1000 BENCH_CSV=run.csv \
    taskset -c 3 setarch -R ./main/ct-alg-executable benchmark-all > run.log
```

| | |
|---|---|
| Core | logical CPU 3, an isolated core; the process is pinned with `taskset` and again by the harness (`BENCH_CPU`) |
| Priority | normal scheduling class (`chrt` needs root, which the account used does not have); the core being isolated, nothing else is scheduled on it |
| ASLR | off system-wide, and `setarch -R` in addition |
| Machine state | no other user process, one SSH session on a system core; on 2026-12-14 and 2026-12-15 the run followed the collection of the timing measurements of `ct_tests/` (finished) and the build |
| Duration | about 11 minutes for the 1019 measurements (571 implementations, most of them on two inputs) |

## What is measured, and how

- **Counter**: CPU cycles and instructions from the performance monitoring unit, through `perf_event_open`, for
  the benchmark thread only and in user mode only; the wall-clock time (`CLOCK_MONOTONIC_RAW`) next to them.
  The library makes no system call, so nothing is missed by counting the user mode only.
- **Warm-up**: 200 ms of activity at the start, then each function is called for about 10 ms before it is measured.
- **Samples**: 301 samples for each function, each sample being as many calls as fit in about 1000 microseconds
  (one call for the functions which take longer; fewer samples, at least 5, for the functions which take more
  than 10 ms). The default of the harness is 200 microseconds; 1000 was chosen here because reading the counters
  costs 2.8 microseconds of wall-clock time (111 cycles in user mode) on this machine, and because the isolated
  core receives no periodic interrupt which a long sample could catch.
- **Statistic**: the 5th percentile of the samples is the figure reported; the median and the interquartile range
  are recorded to judge the quality of the measurement.
- **Stack**: the benchmarks run on a stack whose pointer is moved to a page boundary.
- **Inputs**: each function is measured twice. *test*: the inputs of the constant-time tests (secret arrays set
  to zero, or the valid keys and ciphertexts of the wrappers; pseudo-random secret scalars). *random*: the secret
  arrays filled with pseudo-random bytes.

## Quality of the measurements

- The interquartile range of the samples, relative to the median, is 0.03 % for the median function, and below
  0.27 % for 90 % of them. The largest values belong to functions of a few cycles and to the long operations
  measured with 5 samples.
- The median and the 5th percentile of the cycle counts differ by 0.03 % for the median function.
- Of the 293 constant-time functions measured on both inputs, 281 take the same number of cycles within 2 %.
  Four of the others use rejection sampling, and their time depends on the number of attempts by design
  (`fndsa_sampler_z`, `classic_mceliece_keygen`, `mldsa_sign`, `mldsa_sign_internal`). The eight remaining ones
  differ by 2.5 % to 14 % (`prime_field_is_zero`: 8.0 and 7.0 cycles; `binary_field_compute_mask_inverse`: 8.6 and
  8.1; `fndsa_sampler_init_with_random_bytes`: 44.0 and 46.7; `sqisign_fp_are_equal`: 10.5 and 10.0;
  `binary_field_carryless_squaring`: 15.8 and 16.4; `polynomial_ring_reduce`: 236 and 244;
  `binary_vector_space_to_row_echelon_form_uint8_t`: 1676 and 1628; `prime_field_25519_add`: 38.0 and 38.9).
  Five runs were made, three on 2026-12-11 on three successive builds, one on 2026-12-14 and this one; the
  functions in this list changed from one run to the next (`polynomial_ring_are_equal`, 79.0 and 86.5 cycles on
  2026-12-14, is not in it any more), except `prime_field_25519_add`, which showed the same one-cycle
  difference each time. For the others this points to the layout of the code or to the measurement rather than
  to a leak.
- `prime_field_25519_add` was examined on 2026-12-14 (`ct_tests/experiments/README.md`). Its machine code in this
  build is a straight line of `mov`, `add`, `shr`, `neg` and `and`: no branch, no conditional move, no instruction
  whose duration depends on its operands. The benchmark measures the two inputs in two loops, at two places of the
  code. With the inputs exchanged between the two loops, the first loop still takes 37.9 cycles and the second
  39.2: the difference belongs to the loop, not to the input. It is an effect of the placement of the code, which
  this setup does not control (see "Not controlled" above).

## Limits

- One machine, one compiler, one set of options. The figures compare the implementations of this library with each
  other; they are not comparable with optimised libraries (32-bit limbs, no vector instructions, no assembly).
- The variable-time functions depend on their input by definition. On the *random* input, a function which
  validates its input can stop at once (a random byte string is not a valid FN-DSA key, for example), which makes
  it look arbitrarily fast. The ratios must be read with the two inputs side by side.
- Signatures and key generations with rejection sampling are measured on two fixed inputs, not on a sweep of
  seeds.
