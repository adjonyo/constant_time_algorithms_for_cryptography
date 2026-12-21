#include <stdint.h>

// Four ways of writing "return a if bit is 1, b if bit is 0" (bit is secret and is 0 or 1).

uint32_t ex_g04_select_branch(uint32_t bit, uint32_t a, uint32_t b) {
    if (bit) {
        return a;
    }
    return b;
}

uint32_t ex_g04_select_ternary(uint32_t bit, uint32_t a, uint32_t b) {
    return bit ? a : b;
}

uint32_t ex_g04_select_mask(uint32_t bit, uint32_t a, uint32_t b) {
    uint32_t mask = 0 - bit;            // 0x00000000 or 0xFFFFFFFF
    return b ^ (mask & (a ^ b));
}

uint32_t ex_g04_select_multiply(uint32_t bit, uint32_t a, uint32_t b) {
    return bit * a + (1 - bit) * b;
}

// 1 if a < b, 0 otherwise: the bit itself has to be computed without a branch.
uint32_t ex_g04_less_than(uint32_t a, uint32_t b) {
    return a < b;
}

// 0xFFFFFFFF if a < b, 0 otherwise.
uint32_t ex_g04_less_than_mask(uint32_t a, uint32_t b) {
    return 0 - (uint32_t) (a < b);
}
