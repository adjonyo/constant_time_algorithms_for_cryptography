// prime_field_25519_add: does the one-cycle difference of the benchmark follow the input, or the place of the
// measurement loop in the code? Same harness (benchmarks/common/bench.h), same flags (-O3) as the benchmark.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <bench.h>
#include "ctw_prime_field.h"

static uint32_t c[8], zero_a[8], zero_b[8], rand_a[8], rand_b[8];

// (1) the layout of the generated benchmark: two loops, the first on the zero input, the second on the random one
static void two_loops_zero_then_random(void) {
    BENCH("experiment", "two loops: first loop", "ct", "zero", (void) ctw_prime_field_25519_add(c, zero_a, zero_b));
    BENCH("experiment", "two loops: second loop", "ct", "random", (void) ctw_prime_field_25519_add(c, rand_a, rand_b));
}

// (2) the same two loops with the inputs exchanged
static void two_loops_random_then_zero(void) {
    BENCH("experiment", "two loops, inputs exchanged: first loop", "ct", "random", (void) ctw_prime_field_25519_add(c, rand_a, rand_b));
    BENCH("experiment", "two loops, inputs exchanged: second loop", "ct", "zero", (void) ctw_prime_field_25519_add(c, zero_a, zero_b));
}

// (3) one loop, the same machine code for both inputs
static void __attribute__((noinline)) one_loop(const char *input, uint32_t *a, uint32_t *b) {
    BENCH("experiment", "one loop", "ct", input, (void) ctw_prime_field_25519_add(c, a, b));
}

static void same_loop(void) {
    one_loop("zero", zero_a, zero_b);
    one_loop("random", rand_a, rand_b);
    one_loop("zero", zero_a, zero_b);
    one_loop("random", rand_a, rand_b);
}

int main(void) {
    bench_environment();
    bench_fill(rand_a, sizeof(rand_a));
    bench_fill(rand_b, sizeof(rand_b));
    bench_run_aligned(two_loops_zero_then_random);
    bench_run_aligned(two_loops_random_then_zero);
    bench_run_aligned(same_loop);
    return 0;
}
