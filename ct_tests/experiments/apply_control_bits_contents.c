// classic_mceliece_apply_control_bits: one measurement loop (the same machine code) and one pair of arrays (the same
// addresses) for four contents, in turn and several times: all zero, all random, zero values with random control
// bits, random values with zero control bits. PMU cycles of this thread, harness of the benchmarks.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <bench.h>
#include "src/classic_mceliece/classic_mceliece.h"

static uint16_t values[4096], values_random[4096];
static uint8_t cbits[5888], cbits_random[5888];

static void __attribute__((noinline)) one_loop(const char *input) {
    BENCH("experiment", "apply_control_bits, same loop, same arrays", "ct", input, (void) classic_mceliece_apply_control_bits(values, cbits));
}

static void same_loop(void) {
    for (int round = 0; round < 16; round++) {
        memset(values, 0, sizeof(values)); memset(cbits, 0, sizeof(cbits));
        one_loop("values zero, control bits zero");
        memcpy(values, values_random, sizeof(values)); memcpy(cbits, cbits_random, sizeof(cbits));
        one_loop("values random, control bits random");
        memset(values, 0, sizeof(values)); memcpy(cbits, cbits_random, sizeof(cbits));
        one_loop("values zero, control bits random");
        memcpy(values, values_random, sizeof(values)); memset(cbits, 0, sizeof(cbits));
        one_loop("values random, control bits zero");
    }
}

int main(void) {
    bench_environment();
    bench_fill(values_random, sizeof(values_random));
    bench_fill(cbits_random, sizeof(cbits_random));
    bench_run_aligned(same_loop);
    return 0;
}
