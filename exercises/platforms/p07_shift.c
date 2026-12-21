#include <stdint.h>

// Shift of a public 32-bit value by a secret amount, between 0 and 31.
uint32_t ex_p07_shift_left(uint32_t x, uint32_t secret_amount) {
    return x << (secret_amount & 31);
}

// Rotation of a 32-bit value by a secret amount, between 0 and 31.
uint32_t ex_p07_rotate_left(uint32_t x, uint32_t secret_amount) {
    secret_amount &= 31;
    return (x << secret_amount) | (x >> ((32 - secret_amount) & 31));
}

// The same shift without a variable amount: each bit of the amount selects a shift by a constant.
uint32_t ex_p07_shift_left_fixed(uint32_t x, uint32_t secret_amount) {
    for (uint32_t k = 0; k < 5; k++) {
        uint32_t mask = 0 - ((secret_amount >> k) & 1);
        x ^= mask & (x ^ (x << (1u << k)));
    }
    return x;
}
