// Exercise M9: how regular is the time of a piece of code which always does the same thing?
//
// The program times a fixed computation many times and prints the distribution of the samples.
// Nothing in the computation depends on an input: every difference between two samples comes from the machine.
//
// usage: m09_jitter [samples] [cpu]     (default: 200000 samples, not pinned; cpu: Linux only)
#include "m_clock.h"

// the seed is read from a volatile variable, so that the compiler cannot compute the result itself
static volatile uint64_t seed = 0x9E3779B97F4A7C15u;

static __attribute__((noinline)) uint64_t work(void) {
    uint64_t state = seed, sum = 0;
    for (int i = 0; i < 2000; i++) {
        sum += m_random(&state);
    }
    return sum;
}

int main(int argc, char **argv) {
    size_t samples = argc > 1 ? (size_t) strtoull(argv[1], NULL, 10) : 200000;
    if (samples < 1000) {
        samples = 1000;
    }
    if (argc > 2) {
        int cpu = atoi(argv[2]);
        printf("pinned to CPU %d: %s\n", cpu, m_pin(cpu) == 0 ? "yes" : "no (not supported or not allowed)");
    }
    uint64_t *ticks = malloc(samples * sizeof(uint64_t));
    volatile uint64_t sink = 0;
    if (ticks == NULL) {
        return 1;
    }
    for (int i = 0; i < 20000; i++) {   // warm-up
        sink += work();
    }
    uint64_t begin = m_nanoseconds();
    for (size_t i = 0; i < samples; i++) {
        uint64_t start = m_ticks();
        sink += work();
        ticks[i] = m_ticks() - start;
    }
    uint64_t elapsed = m_nanoseconds() - begin;
    qsort(ticks, samples, sizeof(uint64_t), m_compare_uint64);
    uint64_t median = m_percentile(ticks, samples, 50);
    size_t above_10_percent = 0, above_double = 0;
    for (size_t i = 0; i < samples; i++) {
        above_10_percent += ticks[i] > median + median / 10;
        above_double += ticks[i] > 2 * median;
    }
    printf("unit: %s; %zu samples in %.2f s\n", m_tick_unit(), samples, (double) elapsed / 1e9);
    printf("minimum %llu, 5%% %llu, median %llu, 95%% %llu, 99%% %llu, maximum %llu\n",
           (unsigned long long) ticks[0], (unsigned long long) m_percentile(ticks, samples, 5),
           (unsigned long long) median, (unsigned long long) m_percentile(ticks, samples, 95),
           (unsigned long long) m_percentile(ticks, samples, 99), (unsigned long long) ticks[samples - 1]);
    printf("samples more than 10%% above the median: %zu; more than twice the median: %zu\n", above_10_percent, above_double);
    free(ticks);
    return (int) (sink & 0);
}
