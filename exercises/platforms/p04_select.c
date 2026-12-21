#include <stdint.h>

// Returns a if bit is 1 and b if bit is 0, written with the conditional operator.
uint32_t ex_p04_select_ternary(uint32_t bit, uint32_t a, uint32_t b) {
    return bit ? a : b;
}

// The same selection with a mask.
uint32_t ex_p04_select_mask(uint32_t bit, uint32_t a, uint32_t b) {
    uint32_t mask = 0 - bit;
    return b ^ (mask & (a ^ b));
}

// Conditional subtraction of a modular addition: returns x - q if x >= q, x otherwise (x < 2q < 2^31).
uint32_t ex_p04_reduce_once(uint32_t x, uint32_t q) {
    if (x >= q) {
        x -= q;
    }
    return x;
}
