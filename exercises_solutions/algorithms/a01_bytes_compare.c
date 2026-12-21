#include "exercises/algorithms/algorithms.h"

// Solution of the exercise A1. The bytes are read from the least significant one to the most significant one,
// all of them: a difference found later (in a more significant byte) replaces the result found so far.
int8_t ex_bytes_compare(const uint8_t *a, const uint8_t *b, uint16_t len) {
    uint32_t less = 0, greater = 0;
    for (uint16_t i = len; i > 0; i--) {
        uint32_t x = a[i - 1], y = b[i - 1];
        uint32_t x_less = (x - y) >> 31;            // 1 if x < y: the subtraction of two bytes borrows
        uint32_t x_greater = (y - x) >> 31;         // 1 if x > y
        uint32_t keep = 1u ^ (x_less | x_greater);  // 1 if the two bytes are equal
        less = (less & keep) | x_less;
        greater = (greater & keep) | x_greater;
    }
    return (int8_t) ((int32_t) greater - (int32_t) less);
}
