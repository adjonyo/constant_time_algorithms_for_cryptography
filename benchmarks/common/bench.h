#ifndef CT_ALGO_BENCH_H
#define CT_ALGO_BENCH_H

#include <stdint.h>

// Measurement harness shared by all the benchmarks. It applies the rules of the performance measurement
// workshop (see benchmarks/workshop_material/performance_measurement_notes.pdf):
// - CPU cycles are read from the performance monitoring unit (PMU) of the processor, for this thread only and in
//   user mode only, and never from RDTSC, which is a wall clock. The wall-clock time is reported next to them;
// - the code is called before it is measured (warm-up of the caches, of the branch predictor and of the clock);
// - one sample is a batch of calls, long enough for the cost of reading the counters to be amortised and shorter
//   than the period of the timer interrupt, so that most samples are not interrupted ("many short counts");
// - hundreds of samples are taken; their 5th percentile and their median are reported, and neither the mean (which
//   includes the disturbed samples) nor the bare minimum (which catches lucky flukes);
// - the benchmarks run on a stack aligned on a page, so that the result does not depend on the length of the
//   name of the executable, of its arguments and of the environment;
// - the configuration of the machine which matters (frequency governor, turbo, SMT, pinning) is printed.
//
// Environment variables:
//   BENCH_CPU=<n>       pin the process to the logical CPU n (Linux)
//   BENCH_CSV=<file>    append the results to <file> in CSV format
//   BENCH_SAMPLE_US=<n> target duration of one sample in microseconds (default 200)
//   BENCH_SAMPLES=<n>   number of samples (default 301)
//   BENCH_FILTER=<text> run only the benchmarks whose name contains <text>

#define BENCH_MAX_SAMPLES 1001

typedef struct {
    const char *module;
    const char *name;
    const char *kind;
    const char *input;
    uint8_t phase;
    uint8_t skipped;
    uint64_t batch;
    uint64_t calls;
    uint32_t sample;
    uint32_t samples;
    uint64_t start_ns, start_cycles, start_instructions;
    uint64_t warmup_start_ns;
    double ns[BENCH_MAX_SAMPLES];
    double cycles[BENCH_MAX_SAMPLES];
    double instructions[BENCH_MAX_SAMPLES];
} bench_t;

// print the configuration of the machine and open the counters (done once, at the first call)
void bench_environment(void);

// start the measurement of one function: kind is "ct", "leak" or "no-leak-in-this-build",
// input names the set of inputs ("test" or "random")
void bench_start(bench_t *bench, const char *module, const char *name, const char *kind, const char *input);

// return 1 while the statement has to be executed bench->batch times, 0 when the measurement is finished
// (the result is then printed)
uint8_t bench_continue(bench_t *bench);

// BENCH(module, name, kind, input, statement): measure the statement
#define BENCH(module, name, kind, input, statement)                       \
    do {                                                                  \
        bench_t bench_state;                                              \
        bench_start(&bench_state, module, name, kind, input);             \
        while (bench_continue(&bench_state)) {                            \
            for (uint64_t bench_i = 0; bench_i < bench_state.batch; ++bench_i) { \
                statement;                                                \
            }                                                             \
        }                                                                 \
    } while (0)

// BENCH_PROBE(result, statement): execute the statement once in a child process, and set result to 1 if it
// ends normally within 30 seconds, to 0 if it crashes or does not end. It is used before a function is measured
// on pseudo-random inputs, which may not be valid inputs for it
int bench_probe_begin(void);
uint8_t bench_probe_end(int pid);
void bench_probe_exit(void);
#define BENCH_PROBE(result, statement)                                    \
    do {                                                                  \
        int bench_pid = bench_probe_begin();                              \
        if (bench_pid == 0) {                                             \
            statement;                                                    \
            bench_probe_exit();                                           \
        }                                                                 \
        (result) = bench_probe_end(bench_pid);                            \
    } while (0)

// report that a function cannot be measured on the pseudo-random inputs
void bench_not_applicable(const char *module, const char *name, const char *kind, const char *input);

// call the function on a stack whose pointer is aligned on a page (4096 bytes)
void bench_run_aligned(void (*function)(void));

// deterministic pseudo-random bytes for the inputs (not secure: xorshift)
void bench_fill(void *buffer, uint32_t byte_size);

#endif //CT_ALGO_BENCH_H
