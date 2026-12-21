#include <stdint.h>

// Solution of P7. The first two functions are the ones of the exercise: they are kept to be compared.

// Shift of a public 32-bit value by a secret amount, between 0 and 31.
uint32_t ex_p07_shift_left(uint32_t x, uint32_t secret_amount) {
    return x << (secret_amount & 31);
}

// Rotation of a 32-bit value by a secret amount, between 0 and 31.
uint32_t ex_p07_rotate_left(uint32_t x, uint32_t secret_amount) {
    secret_amount &= 31;
    return (x << secret_amount) | (x >> ((32 - secret_amount) & 31));
}

// The compiler does not know the value of this variable, and has to read it each time it is used.
static volatile uint32_t ex_p07_blocker = 0;

// Five shifts by a constant, each one kept or not with a mask which the compiler cannot recognise:
// the bit of the amount goes through a value barrier. Without the barrier, clang 18.1 turns each
// step back into a shift by 0 or 2^k, which is a shift by a secret amount.
uint32_t ex_p07_shift_left_fixed(uint32_t x, uint32_t secret_amount) {
    uint32_t mask;
    mask = 0 - ((secret_amount & 1) ^ ex_p07_blocker);
    x ^= mask & (x ^ (x << 1));
    mask = 0 - (((secret_amount >> 1) & 1) ^ ex_p07_blocker);
    x ^= mask & (x ^ (x << 2));
    mask = 0 - (((secret_amount >> 2) & 1) ^ ex_p07_blocker);
    x ^= mask & (x ^ (x << 4));
    mask = 0 - (((secret_amount >> 3) & 1) ^ ex_p07_blocker);
    x ^= mask & (x ^ (x << 8));
    mask = 0 - (((secret_amount >> 4) & 1) ^ ex_p07_blocker);
    x ^= mask & (x ^ (x << 16));
    return x;
}
