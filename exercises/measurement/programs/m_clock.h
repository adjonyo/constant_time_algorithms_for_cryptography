#ifndef CT_ALGO_EXERCISES_M_CLOCK_H
#define CT_ALGO_EXERCISES_M_CLOCK_H

// Clocks and small helpers shared by the programs of the exercises on timing measurements.
// Everything is static: each program is compiled alone, from one C file.

#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#if defined(__x86_64__) || defined(__i386__)
#include <x86intrin.h>
#define M_HAS_TSC 1
#else
#define M_HAS_TSC 0
#endif

#ifdef __linux__
#include <sched.h>
#endif

// wall clock, in nanoseconds (a clock which is never adjusted)
static inline uint64_t m_nanoseconds(void) {
    struct timespec t;
#ifdef CLOCK_MONOTONIC_RAW
    clock_gettime(CLOCK_MONOTONIC_RAW, &t);
#else
    clock_gettime(CLOCK_MONOTONIC, &t);
#endif
    return (uint64_t) t.tv_sec * 1000000000u + (uint64_t) t.tv_nsec;
}

// time-stamp counter of the processor on x86 (as dudect reads it); the wall clock elsewhere
static inline uint64_t m_ticks(void) {
#if M_HAS_TSC
    _mm_mfence();
    return __rdtsc();
#else
    return m_nanoseconds();
#endif
}

static inline const char *m_tick_unit(void) {
    return M_HAS_TSC ? "TSC ticks" : "nanoseconds";
}

// pin the process to one logical CPU; returns 0 on success
static inline int m_pin(int cpu) {
#ifdef __linux__
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    return sched_setaffinity(0, sizeof(set), &set);
#else
    (void) cpu;
    return -1;
#endif
}

// a small pseudo-random generator (xorshift64*): enough to draw classes and inputs, not for cryptography
static inline uint64_t m_random(uint64_t *state) {
    *state ^= *state >> 12;
    *state ^= *state << 25;
    *state ^= *state >> 27;
    return *state * 0x2545F4914F6CDD1Du;
}

static inline int m_compare_uint64(const void *a, const void *b) {
    uint64_t x = *(const uint64_t *) a, y = *(const uint64_t *) b;
    return (x > y) - (x < y);
}

// the q-th percentile of n sorted values
static inline uint64_t m_percentile(const uint64_t *sorted, size_t n, unsigned q) {
    size_t i = (size_t) (((uint64_t) q * n) / 100);
    return sorted[i < n ? i : n - 1];
}

#endif
