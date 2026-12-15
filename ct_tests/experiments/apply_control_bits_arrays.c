// classic_mceliece_apply_control_bits: one measurement loop (the same machine code) on four inputs, in turn and
// several times: all zero, all random, zero values with random control bits, random values with zero control bits.
// PMU cycles of this thread, harness of the benchmarks (benchmarks/common/bench.h). The inputs stay in the L1 cache.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <bench.h>
#include "src/classic_mceliece/classic_mceliece.h"

static uint16_t values_zero[4096], values_random[4096];
static uint8_t cbits_zero[5888], cbits_random[5888];

static void __attribute__((noinline)) one_loop(const char *input, uint16_t *values, const uint8_t *cbits) {
    BENCH("experiment", "apply_control_bits: one loop", "ct", input, (void) classic_mceliece_apply_control_bits(values, cbits));
}

static void same_loop(void) {
    for (int round = 0; round < 3; round++) {
        memset(values_zero, 0, sizeof(values_zero));
        one_loop("values zero, control bits zero", values_zero, cbits_zero);
        one_loop("values random, control bits random", values_random, cbits_random);
        memset(values_zero, 0, sizeof(values_zero));
        one_loop("values zero, control bits random", values_zero, cbits_random);
        one_loop("values random, control bits zero", values_random, cbits_zero);
    }
}

int main(void) {
    bench_environment();
    bench_fill(values_random, sizeof(values_random));
    bench_fill(cbits_random, sizeof(cbits_random));
    bench_run_aligned(same_loop);
    return 0;
}
