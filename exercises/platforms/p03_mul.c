#include <stdint.h>

// Product of two secret 32-bit words, with a 64-bit result: the inner step of a multiplication of big integers.
uint64_t ex_p03_mul_wide(uint32_t a, uint32_t b) {
    return (uint64_t) a * b;
}

// Product of two secret 32-bit words, of which only the low 32 bits are kept.
uint32_t ex_p03_mul_low(uint32_t a, uint32_t b) {
    return a * b;
}

// Product of two secret 64-bit words, low 64 bits.
uint64_t ex_p03_mul_64(uint64_t a, uint64_t b) {
    return a * b;
}
