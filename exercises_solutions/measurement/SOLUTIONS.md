# Solutions: timing measurements (series M)

Two kinds of answers are given here.

- **M1 to M12** are done on the reader's machine. Their figures depend on it, so the solutions give what to expect
  and why, with the public description of the reference machine (`benchmarks/BENCHMARK_MACHINE.md`) as the example.
  No figure measured on a laptop or in a container is given as a result.
- **M13 to M17** run dudect and RTLF on the measurement files committed in `ct_tests/`. Their outputs are the same
  for every reader: the ones quoted below were obtained with the image `olivierkoffi/ct-fuzzing-toolchain:2026-12-21` (gcc 13.3.0,
  R 4.6.2, the SILENT scripts which the toolchain runs under the name RTLF) and the toolchain at commit `4a8c1aa`.
  `statistical_runs.json` lists the 15 runs with their verdicts; `python3 exercises_solutions/tools/check_statistics.py`
  runs them again (about three minutes) and compares. The raw outputs are in `expected/`.

The programs of `exercises/measurement/programs/` were compiled with `-O2 -Wall -Wextra`, without warning, with
Apple Clang 21 on macOS and with gcc 13.3 in the image of the toolchain, and run in both places.

---

## M1 - Inventory

1. On a Linux machine the script prints one line per setting. In the image of the toolchain, run with Docker on a
   laptop, it prints `hypervisor present`, `container yes`, `not available` for every frequency setting (there is
   no `cpufreq` directory), an empty list of isolated CPUs, `randomize_va_space` = 2, a load average above zero:
   nearly every line is wrong or out of reach.
2. Mapping to the list of the section "How to measure":

   | Lines of the script | Rule |
   |---|---|
   | turbo, boost, governor, frequency, min and max | fix the frequency |
   | SMT active, thread siblings | disable hyper-threading |
   | isolated CPUs, nohz_full, kernel command line, irqbalance, interrupts counted | reserve a core |
   | address randomisation, transparent huge pages | remove the sources of variation between runs |
   | perf_event_paranoid, clock source | count CPU cycles, read from the PMU |
   | virtualisation, container, temperature, load average | conditions without which none of the rules can be applied |

3. - **At run time** (root, lost at the next reboot; `setup_linux_machine.sh apply`, or the boot-time service of
     the reference machine): turbo (`intel_pstate/no_turbo` or `cpufreq/boost`), the governor, `min_perf_pct` and
     `max_perf_pct`, SMT (`smt/control`), the affinity of the interrupts which can be moved, `randomize_va_space`,
     `perf_event_paranoid`, transparent huge pages, `irqbalance`.
   - **At boot** (kernel command line): `isolcpus`, `nohz_full`, `rcu_nocbs`, `irqaffinity`, `nmi_watchdog`,
     `intel_idle.max_cstate`, `tsc=reliable clocksource=tsc`, `skew_tick`, `transparent_hugepage=never`.
   - **In the firmware setup**: hyper-threading on the reference machine (it can also be turned off at run time),
     and, depending on the machine, turbo and the sleep states.

## M2 - Three clocks

1. `perf_event_paranoid` is 2 by default in the kernel: an unprivileged user may count events of their own
   threads in user mode, which is what the program asks for (`exclude_kernel = 1`). Values 1, 0 and -1 allow more
   (kernel events, events of a whole CPU, everything). Some distributions (Debian and Ubuntu, for example) add stricter levels, 3 or 4, which refuse every
   unprivileged use: the counter then needs `sudo sysctl kernel.perf_event_paranoid=2`
   (the script of the library sets 1, the reference machine 0). In a container the system call is usually
   filtered by the runtime, and in a virtual machine the hypervisor often exposes no PMU at all. In the image of
   the toolchain, under Docker on a laptop, the program printed
   `PMU: not available (perf_event_open: No such file or directory); see /proc/sys/kernel/perf_event_paranoid`:
   the kernel of the virtual machine has no hardware counter to give.
2. The same instructions take more or fewer cycles depending on the state of the caches and of the branch
   predictor, and each cycle lasts more or less time depending on the frequency. The number of instructions is a
   check that the same code ran (and that nothing was preempted in user mode), not a duration.
3. On current x86 processors the time-stamp counter advances at a constant rate, the nominal frequency of the
   processor, whatever the core is doing. The PMU counts the cycles of the core clock. The ratio is therefore
   (nominal frequency) / (actual frequency): 1 when the core runs at its nominal frequency, below 1 when turbo
   raises the clock (more cycles than ticks), above 1 when the governor has lowered it. With turbo the ratio also
   changes when the other cores become busy, since the turbo frequency depends on the number of active cores.
   `RDTSC` is a clock, not a cycle counter: it measures time, in units of 1 / (nominal frequency).
4. Turbo off (`no_turbo` = 1), `min_perf_pct` = `max_perf_pct` = 100 and the governor `performance`: the cores
   are pinned at the base clock, 1.9 GHz, which is the rate of the counter (`tsc=reliable clocksource=tsc`). On
   that machine, and because of these settings only, a tick is a cycle (`ct_tests/measurements/README.md`, "Unit").

## M3 - The frequency of the processor

1. `/sys/devices/system/cpu/cpu<N>/cpufreq/scaling_governor`, `scaling_cur_freq`, `scaling_min_freq`,
   `scaling_max_freq` (and `cpuinfo_max_freq`, `base_frequency`); turbo: `intel_pstate/no_turbo` (1 = off) with
   the driver `intel_pstate`, `cpufreq/boost` (0 = off) with the others.
2. With a governor which follows the load (`powersave`, `schedutil`, `ondemand`), the first runs after an idle
   period are slower in wall-clock time: the clock has to ramp up. Their number of cycles is much closer to the
   one of the later runs, because a cycle count does not depend on the duration of a cycle. Cycles are the more
   stable quantity; they are not perfectly stable either (cold caches, and memory accesses whose latency is a
   time, not a number of cycles).
3. After `apply`: governor `performance`, turbo off, SMT off, interrupts moved away from the CPU. The runs take
   the same wall-clock time from the first one, and the ratio ticks/cycle of M2 stays the same from run to run.
4. The base frequency: 1.9 GHz on the reference machine. A turbo frequency depends on the number of active cores
   and on the temperature, so it changes during a run and from run to run; the base frequency can be held
   indefinitely, far from the thermal limit, and it makes a tick of the time-stamp counter one cycle.

## M4 - The first calls

1. The first call is tens of times longer than the median (the exact factor depends on the machine). It pays for:
   the page faults on the first access to the two buffers and to the stack; the misses of the instruction cache,
   of the data caches and of the TLB; the training of the branch predictor on the loop; possibly the ramp-up of
   the clock.
2. ```
   $ gzip -dc ct_tests/measurements/utils/constant_time_memcmp_measurements.csv.gz | head -2
   static,10819
   random,140
   ```
   The median of the file is 144 ticks (`index.csv`). The first measurement is 75 times the median, and the
   function is constant time all the same (Timecop and Binsec report it secure): this is the first call of the
   process, not a property of the input. The same is seen in the other files (`random,11078` for the variable-time
   comparison, `random,20220` for the S-box).
3. dudect discards the largest measurements before its test, and RTLF compares the percentiles 5 to 95: one
   value among 100,899 moves none of them. A comparison of two means over a thousand measurements would be moved
   by it: (10819 - 144) / 500 = 21 ticks on the mean of the class which received it, a "leak" of 15 % made of one
   cold call.
4. A loop of a few thousand calls before the measured loop (on the same buffers) makes the first printed call
   comparable with the others. The first call after the warm-up can still be slightly longer than the median
   (the timing code itself is cold).

## M5 - Two threads on one core

1. `thread_siblings_list` gives the logical CPUs of the same core, e.g. `3,13`. On the reference machine it gives
   the CPU alone and `smt/active` is 0.
2. Expected: alone and with a copy on another core, the medians are close (the second differs by what the two
   cores share: the last-level cache, the turbo budget). With a copy on the sibling, the median is markedly
   larger, since the two threads share the execution units, the L1 and L2 caches and the TLB of the core.
3. An idle sibling still wakes up, for its timer tick, for interrupts and for kernel threads, and each wake-up
   takes resources from the core during the measurement. Offline, it cannot.
4. Two threads of one core observe each other through the shared resources: port contention (PortSmash), the
   caches and the TLB of the core. A process on the sibling thread is the best-placed attacker for the leaks of
   the second rule of the book.

## M6 - Reserving a core

1. - without `isolcpus=domain,...`: the scheduler places any process on core 3 and balances the load onto it;
     without `managed_irq`, managed device interrupts are served there;
   - without `nohz_full`: the periodic timer tick (hundreds per second) interrupts the measured task;
   - without `rcu_nocbs` (and `rcu_nocb_poll`): the RCU callbacks of the core run on the core, in its softirq
     context, instead of in kernel threads on the system cores;
   - without `irqaffinity=0-2`: the interrupts are served by any core by default.
2. `isolcpus=domain,managed_irq,2-7 nohz_full=2-7 rcu_nocbs=2-7 rcu_nocb_poll irqaffinity=0-1`
3. `/sys/devices/system/cpu/isolated` and `/sys/devices/system/cpu/nohz_full` (both must read `2-7`), and
   `/proc/cmdline`.
4. By pinning it: `taskset -c 3 ./program`, or `sched_setaffinity` in the program (what `BENCH_CPU` and
   `--dudect_cpu_core` do). Two programs pinned to the same isolated core share it: with `isolcpus=domain` the
   scheduler does not move either of them away, they alternate, and the timer tick comes back, since `nohz_full`
   stops it only while a single task is runnable on the core.
5. Everything else has to run somewhere: the kernel threads, the interrupts, the SSH session, the script which
   starts the harnesses and writes the files. A compilation running during a measurement shares the last-level
   cache and the memory bus with the measured core, even from a system core: all the compilations were finished
   before the first measurement, and the targets were measured one after the other.

## M7 - Interrupts and pinning

1. On an ordinary CPU, `LOC` (the local timer interrupt: the scheduler tick) grows by `CONFIG_HZ` per second
   while the CPU is busy (250 on many distributions, 100 to 1000 in general), and by less when it is idle
   (tickless idle). `RES` (rescheduling), `CAL` (function calls from other CPUs), `TLB` (shootdowns) and device
   lines also grow. In the image of the toolchain on a laptop the script listed `LOC`, `RES`, `CAL` and `TLB`
   within two seconds.
2. On an isolated `nohz_full` core running one pinned task: about one `LOC` per second (the residual tick), and
   nothing else in the ideal case.
3. `/proc/irq/<n>/smp_affinity_list` (or `smp_affinity`, a mask). The script writes the list of the other CPUs
   in each of them. Some interrupts cannot be moved (per-CPU interrupts, interrupts managed by their driver): the
   write fails, and this is expected. The daemon `irqbalance` redistributes the interrupts periodically; on the
   reference machine it is not installed, and `irqaffinity=0-2` sets the default at boot.
4. A sample of 1 ms on a CPU with a tick every 4 ms: one sample in four contains a tick. This is why the
   benchmarks report the 5th percentile and the median of 301 samples: three quarters of the samples are clean,
   and both statistics fall among them. A call of 150 cycles lasts about 80 ns at 1.9 GHz: 250 x 80 ns = 2 x 10^-5
   of the calls contain a tick, about two of the 100,899 measurements of a file. They are in the far tail, which
   dudect discards and which the percentiles 5 to 95 of RTLF do not see.

## M8 - The same program at another address

1. Without `setarch -R` the four addresses change at each run. With it they are the same at each run; in the
   image of the toolchain (gcc 13.3, `-O2`):
   ```
   code   0x5555555550c0
   data   0x555555558014
   heap   0x5555555592a0
   stack  0x7fffffffec04
   ```
   `setarch -R` starts the program with the personality flag `ADDR_NO_RANDOMIZE`, which disables address space
   layout randomisation for this process and its children. `/proc/sys/kernel/randomize_va_space` (0) does it for
   the whole machine; the reference machine uses both.
2. Any two of: the low bits of an address select the set of the cache, so two buffers can compete for the same
   set or not; a load which follows a store to an address with the same low 12 bits is delayed (the processor
   takes it for the same address at first); an access which crosses a cache line or a page costs more; the TLB
   entry depends on the page; the branch predictor is indexed with the address of the branch.
3. With an environment variable of 36 more characters the stack moved down by 32 bytes (the stack pointer is
   aligned on 16 bytes), everything else being equal:
   ```
   $ setarch -R env X=aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa ./m08_addresses
   stack  0x7fffffffebe4
   ```
   The harness of the benchmarks runs them on a stack whose pointer is moved to a page boundary, so that the
   position does not depend on the name, the arguments or the environment.
4. `classic_mceliece_apply_control_bits`, the Benes network of Classic McEliece. A harness which writes the
   inputs of one class once (random bytes from the kernel) and the inputs of the other class twice (zeros written
   over them by the program) compares two histories of the memory as well as two contents: a difference of ten
   cycles can come from the harness. Hence the variants `rewrite-random`, `recopy-random` and `fixed-fixed` of
   `ct_tests/measurements_investigation/`.

## M9 - How regular is a constant computation?

1.-2. Expected ordering, not figures. On a laptop or in a container: a 95th percentile several per cent above
   the median, a 99th percentile several times the median, a maximum thousands of times the median (a
   preemption). On an unprepared Linux machine, pinned: a tighter body of the distribution, and still a tail made
   of the timer ticks. Fixing the frequency tightens the body (the ratio of the 95th percentile to the median);
   pinning and isolation remove the tail (the 99th percentile and the maximum); SMT off lowers and stabilises the
   median.
3. The reference machine: interquartile range of 0.03 % of the median (for samples of one millisecond, which
   average many calls). Reaching it needs the complete configuration; a laptop is one or two orders of magnitude
   away.
4. Ten cycles out of 2,000 is 0.5 %. If the dispersion of one measurement is larger than that, a single
   measurement shows nothing. A statistical tool compares estimates (a mean, a quantile) whose error decreases
   with the square root of the number of measurements: the leak is visible when this error is well below ten
   cycles, and only if the noise is the same for the two classes, which is what the A/A control of M12 checks.
   The quantity to look at is the spread of the body of the distribution (5th to 95th percentile) against the
   size of the leak, and the number of measurements.

## M10 - Where not to measure

1. **Container on a shared Linux server**: the kernel is shared, the other containers load the same cores, the
   same caches and the same memory bus; the frequency, the isolation and usually the PMU are out of reach. Good
   for running Timecop and Binsec, whose verdict does not depend on time, and for the statistics on saved files.
2. **Container on a laptop whose system is not Linux**: the container runs in a Linux virtual machine, on a
   hypervisor, on the system of the laptop. Two schedulers, no control of the frequency, no PMU. Same use as 1.
3. **Cloud virtual machine**: the virtual CPU can be descheduled by the hypervisor, the neighbours are unknown
   and change, the time-stamp counter can be virtualised, the PMU is absent or partial, the hardware can change
   between two runs. Good for functional tests.
4. **Laptop**: on battery the governor saves energy and the frequency follows the load; after ten minutes of
   compilation the processor is hot and throttles, so the frequency falls during the measurement. A comparison
   of two implementations measured in the same run, interleaved, remains meaningful; an absolute figure does not.
5. **Shared CI runner**: all of the above, plus a different machine at each run. Timing tests there are flaky by
   construction: gate with Timecop and Binsec, and measure elsewhere.
6. **Four targets at once on four isolated cores**: they share the last-level cache (20 MiB on the reference
   machine) and the memory bandwidth, and also the power and thermal budget of the package. A target which uses a
   lot of memory changes the time of its neighbours. The collection of the library measures one target at a time.

## M11 - Recording the environment

1. `environment.txt`: date, compiler, kernel, version of `taskset`, isolated cores, measurement core, flags, time
   limit per target, the commit and the digest of the source, the commit of the toolchain, the variants and the
   repetitions. The README adds the machine (by reference to `BENCHMARK_MACHINE.md`), the entry points, the
   pinning, the order of the collection and its duration.
2. The script records the settings which `environment.txt` leaves to `BENCHMARK_MACHINE.md` (processor,
   microcode, SMT, turbo, governor, frequency, clock source, ASLR, `perf_event_paranoid`, huge pages,
   virtualisation, temperature, load). It does not record what only the collection knows: the toolchain, the
   time limit, the variants, the digest of the source, the flags and the command (two lines are left to fill).
3. No host name, no IP or MAC address, no user name, no home path, no serial number. The kernel command line can
   contain identifiers (the UUID of the root device, an identifier of the virtual machine): the script prints
   only the parameters which matter for a measurement, selected by name, instead of the whole line.
4. The commit says which revision the tree was based on; the working tree which was actually sent can differ
   from it (uncommitted changes). The digest of the files identifies what was compiled, whatever the state of
   the repository, and lets anyone check that a given tree is the measured one.

## M12 - A control before the experiment

1. Expected: on a prepared machine, a largest difference of 0 to 2 ticks for a function this short (the controls
   of the library give 0 or 1 tick for the functions of less than a thousand cycles). The noise floor is the
   largest of the six values (or, with more files, a high percentile of them, as in M16).
2. Yes, by a wide margin on any machine: the class `static` (equal buffers, 32 iterations) is slower than the
   class `random` (the first bytes differ, one iteration). The difference of the medians is tens of ticks.
3. The noise floor is larger and less reproducible (it changes from one collection to the next); the leak of
   this exercise, 31 iterations, remains visible. The smallest leak which can be reported is above the noise
   floor of that environment: nothing below it can be told from the measurement process.
   (Checked qualitatively, in a container on a laptop: the two A/A experiments gave a difference of a few ticks
   and RTLF did not reject; `early-exit` gave a difference of tens of ticks and RTLF rejected. These figures are
   not results.)
4. The state of the machine drifts (frequency, temperature, an other process starting): with one block per class
   the drift is attributed to the class. Interleaving at random spreads it over both. Preparing the inputs before
   the batch keeps the random generator and the copies out of the measured interval, and out of the caches'
   recent history as far as possible.
5. Several functions because the noise may depend on the duration and on the memory used by the function (it
   turned out to depend on neither, with two exceptions which have several modes). Several collections because
   one collection can be lucky: `mlkem_byte_decode` shows 2 ticks in one collection and 316 in the next.

---

## M13 - Reading a file of measurements

1. The two arrays `a` and `b` are both in `random_data`. Class `static`: the whole block is zero, so `a` = `b` =
   0 (32 equal bytes). Class `random`: both arrays are random.
2. The class `random` is faster: two random arrays differ at the first byte with probability 255/256, so the
   loop stops after one iteration, instead of 32 on equal arrays: 31 iterations fewer.
3. `expected/m13_describe_memcmp_pair.txt`:
   ```
   constant_time_memcmp (utils): 50205 static, 50694 random
     quantile           5%         10%         25%         50%         75%         90%         95%         99%          mean
     static            138         138         141         144         146         148         150         154        143.96
     random            138         138         140         144         146         148         150         153        143.71
     diff                0           0           1           0           0           0           0           1          0.25
     distinct values: 42 static, 38 random
   utils_memcmp_not_constant_time (utils): 50630 static, 50269 random
     quantile           5%         10%         25%         50%         75%         90%         95%         99%          mean
     static            117         119         126         158         162         178         180         185        150.38
     random             67          69          70          73          89          92          93         100         77.87
     diff               50          50          56          85          73          86          87          85         72.51
     distinct values: 115 static, 68 random
   ```
   Medians: 144 and 144 for the constant-time function; 158 and 73, a difference of 85 ticks, for the other one.
   The class of each measurement is drawn at random (one bit), so the two counts are close to a half each and not
   equal; their sum is 100,899.
4. No. It says that on these two classes, on this machine and in this build, no difference larger than one tick
   is visible between the percentiles: nothing about other inputs, nothing about a leak smaller than the
   resolution. The claim "constant time" rests on Timecop and Binsec; this file is compatible with it.

## M14 - dudect, in two steps

1. The command was run in the image; it ended with
   `measurements only: 100899 measurements (101 batches) written to /work/own_utils_memcmp_not_constant_time_measurements.csv`.
   The classes are prepared in the function `prepare_inputs` of the generated harness: the buffer of the batch is
   filled with random bytes, one bit is drawn for each measurement, and the block of a measurement of class 0 is
   overwritten with zeros (`memset(..., 0x00, c->chunk_size)`). A batch of N = 1000 gives N - 1 = 999
   measurements: 101 x 999 = 100,899. The figures come from a container on an unprepared machine (M10): they show
   that the command works, and nothing else.
2. `expected/m14_dudect_utils_memcmp_not_constant_time.log`, last lines:
   ```
   meas:    0.01 M, not enough measurements (110 still to go).
   meas:    0.01 M, max t: +228.19, max tau: 2.19e+00, (5/tau)^2: 5.22e+00. Probably not constant time.
   statistics only: 11988 measurements read from /work/csv/utils_memcmp_not_constant_time_measurements.csv
   ```
   Verdict: leak ("Probably not constant time"), |t| = 228.19, given after 11,988 measurements: the tool stops at
   the first batch after which its threshold is exceeded. The first lines say `not enough measurements (... still
   to go)`: dudect draws no conclusion below 10,000 measurements.
3. `expected/m14_dudect_constant_time_memcmp.log`, last lines:
   ```
   meas:    0.03 M, max t:   +1.70, max tau: 1.01e-02, (5/tau)^2: 2.46e+05. For the moment, maybe constant time.
   statistics only: 100899 measurements read from /work/csv/constant_time_memcmp_measurements.csv
   ```
   Verdict: no evidence of a leak, |t| = 1.70. "For the moment, maybe": it is not a proof, only the absence of a
   difference between these two classes at this number of measurements. The thresholds are |t| > 10 ("probably
   not constant time") and |t| > 500 ("definitely not").
4. In the mode *measurements*, N is the size of a batch, fixed when the harness is compiled. In the mode
   *statistics* the same program reads the file batch by batch and updates the test after each one: it has to cut
   the file at the same places. The value of each target is the field `batch_size` of
   `ct_tests/entry_points/dudect/<module>_runs.json` (1000 for the fast functions, 100 or 20 for the slow ones).

## M15 - RTLF and the smallest difference of interest

| Function | Delta | Statistic | Threshold | Decision |
|---|---|---|---|---|
| `constant_time_memcmp` | 0.01 | 3.902 | 5.275 | Failed to reject |
| `constant_time_memcmp` | 6 | -Inf | -Inf | none: the script stops |
| `utils_memcmp_not_constant_time` | 0.01 | 1444.185 | 4.805 | Rejected |
| `utils_memcmp_not_constant_time` | 6 | 1342.998 | 4.805 | Rejected |

1. The null hypothesis is that no quantile of the two classes differs by more than Delta. *Rejected*: a
   difference was found (the classes are told apart). *Failed to reject*: the measurements are compatible with no
   difference larger than Delta; with probability at most alpha a test rejects when there is none.
2. `--alpha`: the type-1 error, the probability of reporting a difference when there is none. `--b`: the number
   of bootstrap samples from which the threshold is estimated. The bootstrap draws at random: `rtlf_seed.R` fixes
   the seed of R, so that a second run gives the same statistic and threshold. Without it the numbers move
   slightly from run to run, and a statistic close to its threshold can change side.
3. The statistic falls from 1444.185 to 1342.998, and the decision is the same: a difference of 50 to 87 ticks
   is far above 6. Delta is in the unit of the measurements, here ticks of the time-stamp counter.
4. `expected/m15_rtlf_delta6_constant_time_memcmp.log` ends with
   ```
   Test statistic: -Inf, Threshold: -Inf, Difference: NaN
   Error in if (test_adjusted > 0) { : missing value where TRUE/FALSE needed
   Execution halted
   ```
   The percentiles of the two classes differ by at most one tick (M13). With Delta = 6, no quantile of any
   bootstrap sample differs by Delta: the statistic is minus infinity, and the script fails on the comparison
   which follows. Counted as an *error*, it means that the difference is below Delta without any doubt: for this
   function it is the strongest "no difference" that the test can give, reported in the worst way.
5. The counter gives whole ticks: two quantiles are equal or differ by at least one. With Delta = 0.01 the test
   asks "is there any difference at all?", and the measurement process always has some (M16).

## M16 - What the tools say when there is nothing to find

1. `expected/m16_controls_quantile_difference.txt` (102 lines). The largest difference is 0 or 1 tick for the
   functions of less than a thousand ticks and 1 to 6 ticks for most of the others. The lines above 6:
   ```
   bike_polynomial_set_bits             aa-zero      1      72520     1221
   mlkem_byte_decode                    aa-zero      2       1910      316
   mlkem_byte_decode                    aa-random    2       1912      371
   mlkem_byte_decode                    aa-zero      3       1910      203
   sqisign_fp2_sqrt                     aa-zero      3     551406       14
   102 control files; largest differences: minimum 0, median 1, maximum 1221
   95th percentile of the largest differences, rounded up: 6 ticks
   ```
   The difference hardly grows with the duration: 1 tick at 65 ticks, 2 to 6 at 550,000. The four large values
   belong to two functions of medium duration.
2. 6 ticks: the value `A_ticks` of `ct_tests/rtlf_delta.json`. The first rule, written before the controls were
   collected, was Delta = A + B x median, with A the largest difference of the short controls and B the largest
   relative difference of the others: it gave A = 1 and B = 0.2, a fifth of the duration of a function, because
   of the four files above; a Delta of 20 % would have hidden every leak. It was replaced by the percentile
   before any verdict was computed. A threshold chosen after seeing the verdicts can be chosen to obtain them;
   fixed before, it cannot.
3. On `aa-zero/mlkem/mlkem_byte_decode_run1` (`expected/m16_dudect_control_mlkem_byte_decode_aa-zero_run1.log`,
   `expected/statistical_results.json`):

   | Tool | Result | Verdict |
   |---|---|---|
   | dudect | \|t\| = 10.16 after 42,957 measurements, "Probably not constant time" | leak |
   | RTLF, Delta = 0.01 | statistic 35.778, threshold 8.762 | Rejected: difference |
   | RTLF, Delta = 6 | statistic -53.359, threshold 3.829 | Failed to reject: no difference |

   Both classes are the all-zero input and the label is drawn at random: the first two verdicts are false alarms
   by construction. The third one is right, and for a reason which was fixed beforehand.
   (On the quiet control `aa-zero/utils/utils_secure_zero_run1`, dudect gives |t| = 1.83, no evidence.)
4. `quantile_difference.py` on this file: medians 1910 and 1910, largest difference 2. The measurements have two
   modes, around 1,910 and around 2,550 ticks; the upper one holds about 4 % of them (3.96 % of the class
   `static`, 4.11 % of the class `random` in this file). The boundary is just above the 95th percentile: the 96th
   percentile is 2,058 in one class and 2,550 in the other. A mean, even after the largest values are discarded,
   and a quantile test with Delta = 0.01 both feel this small difference of the shares. In the second collection
   the upper mode holds 5 %: the 95th percentile itself falls in one mode for one class (2,544) and between the
   modes for the other (2,228), hence the 316. A percentile which falls between two modes belongs to one or to
   the other according to the sample; it is a property of the sample, not of the input.
5. About five. RTLF with Delta = 0.01 reports a difference on 18 of the 96 control files on which it decides,
   where alpha allows about 5 (`ct_tests/results_statistical/controls.json`, and the book). A report of RTLF with
   Delta = 0.01 alone, on a function claimed constant time, is what the measurement process produces by itself
   nearly one time in five: it is a reason to look at the quantiles, not a finding.
6. For example: (a) read the verdict next to the A/A controls of the same session, and count only what exceeds
   the noise floor; (b) a report above the noise floor is a reason to measure again with other classes (identical,
   fixed against fixed) and to read the machine code, before calling it a leak; (c) report every verdict as it
   is, with the classes and the machine, and never as a proof of constant time.

## M17 - Leaks which the two classes do not exercise

1. | Target | dudect | Verdict |
   |---|---|---|
   | `symmetric_aes_sbox_not_constant_time` | \|t\| = 1.91, 100,899 measurements | no evidence |
   | `symmetric_chacha20_poly1305_decrypt_not_constant_time` | \|t\| = 1.42 | no evidence |
   | `symmetric_aes_gcm_decrypt_not_constant_time` | \|t\| = 1905.84, "Definitely not constant time" | leak |

   RTLF (Delta = 0.01) does not reject on the first two either (statistics 1.748 and 2.245, thresholds 4.55 and
   4.747). Timecop reports a leak in all three, and Binsec in the first and the third, the two on which it is gated
   (`ct_tests/results/symmetric.json`).
2. The table of 256 bytes spans four cache lines. The harness calls the function a thousand times per batch on a
   core where nothing else runs: after the first calls the four lines stay in the first-level cache, and a load
   takes the same time at index 0 and at a random index (`expected/m17_describe_missed.txt`: every percentile of
   the two classes is equal, median 65 ticks). The leak is not in the time of an isolated call: it is in *which
   line* is loaded, visible to an attacker who shares the cache and evicts or probes its lines between the
   accesses, and through the misses when the table is not cached. A timing test with these classes cannot see
   it; Timecop and Binsec, which look at the address, do.
3. The entry lists `sy_key`, `sy_nonce`, `sy_associated_data`, `sy_input` and `sy_tag` in `random_data`.
   Class `static`: all of them zero. The tag expected for this input is a fixed value which begins with the byte
   `0x15` (it can be computed with the library: the Poly1305 key is the first ChaCha20 block of the zero key, the
   message is the padded associated data and ciphertext followed by their lengths; the full tag is
   `15dd4046357bdbf09f0c27f3d93e83b4`, and the decryption accepts it). The submitted tag is zero: the comparison
   stops at byte 0. Class `random`: the submitted tag is random and unrelated to the expected one: the
   comparison stops at byte 0 with probability 255/256. Both classes stop at the first byte: the early exit is
   never exercised, the two distributions are the same (medians 2,507 and 2,507).
4. For a fixed key, nonce, associated data and ciphertext, with expected tag *t*: class A submits a tag whose
   first byte is wrong; class B submits a tag equal to *t* on its first 15 bytes and wrong on the last one (or
   equal to *t*). The harness has to compute the valid tag, which needs the key: this is a harness written for
   the function, not a generic one. The attacker chooses the ciphertext and the tag, not the key: the classes
   should differ in the tag only, which is also the attack (one byte at a time).
5. `static` is the faster class: median 15,411 ticks against 25,189. The comment names the early exit of the tag
   comparison, the table of the S-box and the branching multiplication of GHASH. The classes exercise the third:
   with an all-zero ciphertext and associated data, the state of GHASH stays zero while the data is absorbed
   (zero XOR zero, times the hash key), and the multiplication, which branches on the bits of its first operand,
   takes no branch on a zero operand; with random data it takes about half of them. The early exit is not seen:
   as in question 3, both classes submit a tag which is wrong at the first byte.
6. `tag-blind`: the candidate is all zero or random, against a fixed random tag: both stop at the first byte,
   no difference is expected (in a qualitative check in a container, the two classes had the same median).
   `tag-chosen`: the class `static` has its first 24 bytes right, the class `random` its first byte wrong: 25
   iterations against one, a clear difference is expected (and was seen in the same check). `tag-chosen` is the
   attacker, who keeps the bytes already found and varies the next one.
7. - Modular subtraction with a final correction: operands for which the correction is always taken (a < b)
     against operands for which it is never taken (a >= b). All-zero against random does it only by accident
     (this is the case of `prime_field_p256_add_not_constant_time`, which no statistical test reports).
   - Rejection sampler: seeds which accept at the first attempt against seeds which need several attempts (found
     by running the sampler beforehand), if the question is what the number of attempts reveals; or, to test the
     inside of one attempt, seeds with the same number of attempts and different candidates.
   - Decapsulation: a valid ciphertext against a ciphertext which fails the re-encryption check, for a fixed
     valid key (the class of the six targets with a secret mask); and, for the leaks of the decryption itself,
     two fixed keys or two values of one bit of the key, as in the evaluation of the toolchain.
