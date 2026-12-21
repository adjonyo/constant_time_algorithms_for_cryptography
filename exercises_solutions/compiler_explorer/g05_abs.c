#include <stdint.h>

// Solution of G5: the three functions without a branch in the source.

// The compiler does not know the value of this variable, and has to read it each time it is used.
static volatile uint32_t ex_g05_blocker = 0;

// Absolute value: sign is 0 or -1 (arithmetic shift of a signed value, as all the usual compilers implement it).
int32_t ex_g05_abs(int32_t x) {
    uint32_t sign = 0 - ((uint32_t) x >> 31);
    return (int32_t) (((uint32_t) x ^ sign) - sign);
}

// The largest of two values: the borrow of b - a is 1 exactly when a > b.
uint32_t ex_g05_max(uint32_t a, uint32_t b) {
    uint32_t a_is_larger = (uint32_t) (((uint64_t) b - a) >> 63);
    uint32_t mask = 0 - (a_is_larger ^ ex_g05_blocker);
    return b ^ (mask & (a ^ b));
}

// The counter is always read and always written; delta is added or not with a mask.
void ex_g05_conditional_add(uint32_t *counter, uint32_t delta, uint32_t bit) {
    uint32_t is_set = (bit | (0 - bit)) >> 31;
    uint32_t mask = 0 - (is_set ^ ex_g05_blocker);
    *counter += delta & mask;
}
