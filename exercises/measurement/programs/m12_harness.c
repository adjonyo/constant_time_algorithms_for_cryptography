// Exercises M12 and M17: a small measurement harness, in the manner of the one of dudect.
//
// It measures one function on two classes of inputs, whose labels are "static" and "random", and writes one
// line "class,ticks" per measurement: the format of the files of ct_tests/measurements/, which dudect
// (statistics only) and RTLF read. As in dudect, the inputs of a batch are prepared first, then the calls
// are timed in order; the class of each measurement is drawn at random.
//
// usage: m12_harness <experiment> <measurements> <output file> [cpu]
//
//   experiment     function measured                 class "static"                  class "random"
//   aa-zero        constant-time comparison          a = b = 0                       a = b = 0  (the same class)
//   aa-random      constant-time comparison          a, b random                     a, b random (the same class)
//   early-exit     comparison with an early exit     a = b = 0                       a, b random
//   tag-blind      early exit, against a fixed tag   candidate tag all zero          candidate tag random
//   tag-chosen     early exit, against a fixed tag   the first 24 bytes are right    the first byte is wrong
//
// In the two "tag" experiments a is a fixed tag, which stands for the secret, and b is the candidate.
#include "m_clock.h"

#include <string.h>

#define LEN 32
#define BATCH 1000

// constant time: the two buffers are read completely
static __attribute__((noinline)) uint8_t compare_constant_time(const uint8_t *a, const uint8_t *b, size_t len) {
    uint8_t difference = 0;
    for (size_t i = 0; i < len; i++) {
        difference |= a[i] ^ b[i];
    }
    return difference;
}

// NOT CONSTANT TIME: returns at the first byte which differs
static __attribute__((noinline)) uint8_t compare_early_exit(const uint8_t *a, const uint8_t *b, size_t len) {
    for (size_t i = 0; i < len; i++) {
        if (a[i] != b[i]) {
            return 1;
        }
    }
    return 0;
}

typedef uint8_t (*compare_t)(const uint8_t *, const uint8_t *, size_t);

enum { AA_ZERO, AA_RANDOM, EARLY_EXIT, TAG_BLIND, TAG_CHOSEN, EXPERIMENTS };
static const char *const names[EXPERIMENTS] = {"aa-zero", "aa-random", "early-exit", "tag-blind", "tag-chosen"};

static void fill_random(uint8_t *out, size_t len, uint64_t *state) {
    for (size_t i = 0; i < len; i++) {
        out[i] = (uint8_t) (m_random(state) >> 32);
    }
}

// the two inputs of one measurement of the given class (0: "static", 1: "random")
static void prepare(uint8_t *a, uint8_t *b, int experiment, int class, const uint8_t *tag, uint64_t *state) {
    memset(a, 0, LEN);
    memset(b, 0, LEN);
    switch (experiment) {
    case AA_ZERO:
        break;
    case AA_RANDOM:
        fill_random(a, LEN, state);
        fill_random(b, LEN, state);
        break;
    case EARLY_EXIT:
        if (class == 1) {
            fill_random(a, LEN, state);
            fill_random(b, LEN, state);
        }
        break;
    case TAG_BLIND:
        memcpy(a, tag, LEN);
        if (class == 1) {
            fill_random(b, LEN, state);
        }
        break;
    default:   // TAG_CHOSEN
        memcpy(a, tag, LEN);
        fill_random(b, LEN, state);
        if (class == 0) {
            memcpy(b, tag, 24);
            b[24] = (uint8_t) (tag[24] ^ 1);
        } else {
            b[0] = (uint8_t) (tag[0] ^ 1);
        }
        break;
    }
}

int main(int argc, char **argv) {
    int experiment = -1;
    for (int i = 0; argc > 1 && i < EXPERIMENTS; i++) {
        if (strcmp(argv[1], names[i]) == 0) {
            experiment = i;
        }
    }
    if (argc < 4 || experiment < 0) {
        fprintf(stderr, "usage: %s <aa-zero|aa-random|early-exit|tag-blind|tag-chosen> <measurements> <output file> [cpu]\n", argv[0]);
        return 1;
    }
    size_t measurements = (size_t) strtoull(argv[2], NULL, 10);
    FILE *out = fopen(argv[3], "w");
    if (out == NULL) {
        perror(argv[3]);
        return 1;
    }
    if (argc > 4) {
        int cpu = atoi(argv[4]);
        fprintf(stderr, "pinned to CPU %d: %s\n", cpu, m_pin(cpu) == 0 ? "yes" : "no (not supported or not allowed)");
    }
    // the function is called through a volatile pointer, so that the compiler cannot specialise it for the inputs
    compare_t volatile function = (experiment == AA_ZERO || experiment == AA_RANDOM) ? compare_constant_time : compare_early_exit;
    uint64_t state = m_nanoseconds() | 1;
    static uint8_t a[BATCH][LEN], b[BATCH][LEN];
    static uint8_t class[BATCH];
    static uint64_t ticks[BATCH];
    uint8_t tag[LEN];
    volatile uint8_t sink = 0;
    fill_random(tag, LEN, &state);

    for (int i = 0; i < 100000; i++) {   // warm-up, on inputs of both kinds
        prepare(a[0], b[0], experiment, i & 1, tag, &state);
        sink |= function(a[0], b[0], LEN);
    }
    size_t written = 0;
    while (written < measurements) {
        for (int i = 0; i < BATCH; i++) {
            class[i] = (uint8_t) ((m_random(&state) >> 40) & 1);
            prepare(a[i], b[i], experiment, class[i], tag, &state);
        }
        for (int i = 0; i < BATCH; i++) {
            uint64_t start = m_ticks();
            sink |= function(a[i], b[i], LEN);
            ticks[i] = m_ticks() - start;
        }
        for (int i = 0; i < BATCH && written < measurements; i++, written++) {
            fprintf(out, "%s,%llu\n", class[i] ? "random" : "static", (unsigned long long) ticks[i]);
        }
    }
    fclose(out);
    fprintf(stderr, "%s: %zu measurements (%s) written to %s\n", names[experiment], written, m_tick_unit(), argv[3]);
    return sink & 0;
}
