#include "exercises/algorithms/algorithms.h"

// floor(2^32 / q) + 1
#define EX_COMPRESS_MULTIPLIER 559168ull
#define EX_COMPRESS_SHIFT 32u

// Solution of the exercise A15. The division by the constant q is a multiplication and a shift.
// The numerator is smaller than 2^18, and the test checks the result for the q possible inputs.
uint8_t ex_compress5(uint16_t x) {
    uint64_t numerator = ((uint64_t) x << 5) + EX_Q7681 / 2;
    return (uint8_t) (((numerator * EX_COMPRESS_MULTIPLIER) >> EX_COMPRESS_SHIFT) & 31u);
}
