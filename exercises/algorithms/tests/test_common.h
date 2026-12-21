#ifndef CT_ALGO_EXERCISES_TEST_COMMON_H
#define CT_ALGO_EXERCISES_TEST_COMMON_H

#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

// what the tests of the exercises share: a counter of failures and a small pseudo-random generator
static int failures = 0;
#define CHECK(condition) do { if (!(condition)) { if (failures < 5) printf("FAILED: %s (line %d)\n", #condition, __LINE__); failures++; } } while (0)

static uint32_t test_state = 0x2545F491u;
static inline uint32_t test_random(void) {
    test_state ^= test_state << 13; test_state ^= test_state >> 17; test_state ^= test_state << 5;
    return test_state;
}
static inline void test_random_bytes(uint8_t *out, size_t len) {
    for (size_t i = 0; i < len; i++) out[i] = (uint8_t) test_random();
}
static inline int test_result(const char *name) {
    printf("%s: %s\n", name, failures ? "FAILED" : "passed");
    return failures != 0;
}

#endif
