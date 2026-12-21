// Exercise M4: the first calls of a function are not like the following ones.
//
// The program times every call of a constant-time comparison of two buffers, from the very first one,
// and prints the first calls next to the median of the calls made once the processor is warm.
//
// usage: m04_warmup [calls]        (default: 20000)
#include "m_clock.h"

#define LEN 4096

// constant-time comparison: reads all the bytes, whatever they are
static __attribute__((noinline)) uint8_t compare(const uint8_t *a, const uint8_t *b, size_t len) {
    uint8_t difference = 0;
    for (size_t i = 0; i < len; i++) {
        difference |= a[i] ^ b[i];
    }
    return difference;
}

int main(int argc, char **argv) {
    size_t calls = argc > 1 ? (size_t) strtoull(argv[1], NULL, 10) : 20000;
    if (calls < 100) {
        calls = 100;
    }
    uint8_t *a = calloc(LEN, 1), *b = calloc(LEN, 1);
    uint64_t *ticks = malloc(calls * sizeof(uint64_t));
    volatile uint8_t sink = 0;
    if (a == NULL || b == NULL || ticks == NULL) {
        return 1;
    }
    for (size_t i = 0; i < calls; i++) {
        uint64_t start = m_ticks();
        sink |= compare(a, b, LEN);
        ticks[i] = m_ticks() - start;
    }
    printf("unit: %s; %zu calls of a comparison of %d bytes\n", m_tick_unit(), calls, LEN);
    for (size_t i = 0; i < 8; i++) {
        printf("call %zu: %llu\n", i + 1, (unsigned long long) ticks[i]);
    }
    size_t half = calls / 2;
    qsort(ticks + half, calls - half, sizeof(uint64_t), m_compare_uint64);
    printf("second half of the calls: 5th percentile %llu, median %llu, 95th percentile %llu\n",
           (unsigned long long) m_percentile(ticks + half, calls - half, 5),
           (unsigned long long) m_percentile(ticks + half, calls - half, 50),
           (unsigned long long) m_percentile(ticks + half, calls - half, 95));
    free(a);
    free(b);
    free(ticks);
    return sink;
}
