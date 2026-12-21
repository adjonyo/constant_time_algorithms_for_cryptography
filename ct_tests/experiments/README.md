# Two experiments on the benchmark machine

Small programs written to decide whether a difference seen in the measurements comes from the input of a
function or from the measurement. They use the harness of the benchmarks (`benchmarks/common/bench.h`: CPU cycles
of the thread read from the PMU, 301 samples of about one millisecond, 5th percentile and median) and are run like
the benchmarks, on the isolated core (`benchmarks/BENCHMARK_MACHINE.md`). They are not part of the build.

```bash
R=<copy of this repository>
gcc -O3 -DNDEBUG -I$R -I$R/ct_tests/wrappers -I$R/benchmarks/common -o add_loop add_25519_measurement_loop.c \
    $R/benchmarks/common/bench.c $R/ct_tests/wrappers/ctw_prime_field.c $R/src/*/*.c -lm
gcc -O2 -DNDEBUG -I$R -I$R/ct_tests/wrappers -I$R/benchmarks/common -o contents apply_control_bits_contents.c \
    $R/benchmarks/common/bench.c $R/src/*/*.c -lm
BENCH_CPU=3 BENCH_SAMPLE_US=1000 taskset -c 3 setarch -R ./add_loop
```

Results of 2026-12-14 (gcc 13.3.0, the machine and the source of `ct_tests/measurements/`), CPU cycles per call,
5th percentile. The outputs of the two programs are the `.txt` files of this directory.

## `add_25519_measurement_loop.c`: `prime_field_25519_add`, 38 cycles on one input and 39 on the other

In the reference benchmark this function took 37.9 cycles on the all-zero input and 39.1 on the random one, in
every run. Its machine code at `-O3` is a straight line of `mov`, `add`, `shr`, `neg` and `and`, without a branch,
a conditional move or an instruction whose duration depends on its operands. The benchmark measures the two
inputs in two different loops (two expansions of the macro `BENCH`).

| Measurement | Input | Cycles |
|---|---|---|
| two loops, first loop | zero | 37.9 |
| two loops, second loop | random | 39.2 |
| the same two loops, inputs exchanged: first loop | random | 37.9 |
| the same two loops, inputs exchanged: second loop | zero | 39.2 |
| one loop (the same machine code for both inputs), four measurements in turn | zero, random, zero, random | 46.4, 46.2, 46.4, 38.0 |

The difference follows the loop and not the input: it is a property of the place of the measurement loop in the
code. In a single loop the two inputs take the same time three times out of four, and the fourth measurement, on
the same code and the same input as the second one, is 8 cycles shorter: at this scale the time of a call is not
determined by the input.

## `apply_control_bits_contents.c` and `apply_control_bits_arrays.c`: `classic_mceliece_apply_control_bits`

dudect reports this function, 20 cycles slower out of 274,000 on random inputs than on zero inputs
(`ct_tests/measurements_investigation/`). Its machine code (`gcc -O2`) has three conditional jumps, which are the
loop counters, one conditional move on the number of the layer, and no instruction whose duration depends on the
values or on the control bits.

`apply_control_bits_contents.c` measures the function in one loop, on one pair of arrays (the same code and the
same addresses), whose content is changed between the measurements: 16 rounds of the four contents.

| Content of the values | Content of the control bits | Mean of the 16 measurements | Standard deviation | Smallest, largest |
|---|---|---|---|---|
| zero | zero | 273,922.8 | 39.1 | 273,872.3, 273,993.3 |
| random | random | 273,919.9 | 23.4 | 273,886.2, 273,977.0 |
| zero | random | 273,913.2 | 21.6 | 273,862.8, 273,947.2 |
| random | zero | 273,921.7 | 22.7 | 273,878.0, 273,962.5 |

The four means are within 10 cycles of each other, less than the variation between two measurements of the same
content: no dependence on the content is visible.

`apply_control_bits_arrays.c` is the first version of the experiment, with two arrays of values (one zero, one
random) and two arrays of control bits. There the time followed the array of values, whatever the control bits:
about 273,905 cycles with one array and 273,850 with the other (three rounds). The two arrays have the same
content class in `apply_control_bits_contents.c` and no such difference: what changed the time by 55 cycles was the
address of the array. It is kept as a reminder that the placement of the data moves the time of this function by
more than the difference which was being looked for.

## Declassification and the false alarms of Timecop

`declassification/declassification.c` supports the section "Can Timecop be made complete?" of the book. A
rejection sampler of secret values is run under Valgrind (the tool behind Timecop) with its input poisoned, in
six variants chosen at compile time; `declassification/run.sh` builds and runs them in the image of the toolchain
(`gcc -g -O2`), and `declassification/results.txt` is its output.

| Variant | What changes | Reported |
|---|---|---|
| 0 | no declassification | the branch on the accept bit (line 51): a false alarm |
| 1 | the accept bit is declassified | nothing |
| 2 | as 1, plus a branch on an accepted value | that branch (line 72): the real leak is still found |
| 3 | the candidate is declassified instead of the accept bit | nothing: the real leak of variant 2 is missed |
| 4 | a branch on the parity of twice a secret, which is always 0 | the branch (line 84): a false alarm of the taint tracking |
| 5 | as 4, with the parity declassified | nothing |

## What a run of Timecop without report does not cover

`taint_loss/taint_loss.c` supports the section "Can Timecop be made sound?" of the book: small functions run
under Valgrind with their secret input poisoned, in eight variants; `taint_loss/run.sh` builds and runs them in the
image of the toolchain (`gcc -g -O2`), and `taint_loss/results.txt` is its output.

| Variant | What is run | Reported |
|---|---|---|
| 0 | a table lookup at a secret index, then a branch on the value read | the lookup (line 45) only: the branch is missed |
| 1 | the lookup replaced by a masked scan, the branch kept | the branch (line 64) |
| 2 | lookup and branch both replaced | nothing |
| 3 | a branch on a secret, true for one value out of 2^32 | the branch (line 74), although that direction is not taken |
| 4 | a branch on a secret reached for a public length above 16 only, length 16 | nothing |
| 5 | as 4, length 17 | the branch (line 89) |
| 6 | a division of a secret by a secret | nothing (third rule) |
| 7 | as 0, with the value read from the table poisoned again | the lookup (line 45) and the branch (line 64) |

The branches call a function (`extra_work`): in a first version their body was a simple `return 1`, GCC compiled
them without a conditional jump, and the variants 1, 3 and 5 were reported clean, rightly for that binary.
