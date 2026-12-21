#include <stdint.h>

#define EX_P01_Q 3329

// Compression of a coefficient x of [0, q) to 4 bits: round(16 x / q) mod 16.
// x is a coefficient of the decrypted message polynomial: it is secret.
uint8_t ex_p01_compress(uint16_t x) {
    uint32_t t = ((uint32_t) x << 4) + EX_P01_Q / 2;
    return (uint8_t) ((t / EX_P01_Q) & 15);
}

// The same function without the operator /: the quotient is obtained with a multiplication and a shift.
// 80636 = ceil(2^28 / q). The product can exceed 32 bits: what is lost is a multiple of 16 in the quotient,
// which the mask removes. The test checks that the result is the same for all x in [0, q).
uint8_t ex_p01_compress_mul(uint16_t x) {
    uint32_t t = ((uint32_t) x << 4) + EX_P01_Q / 2;
    return (uint8_t) (((t * 80636) >> 28) & 15);
}
