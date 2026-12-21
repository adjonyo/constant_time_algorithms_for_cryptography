#include "reading.h"

// Product of a and b in GF(2^8) = GF(2)[x] / (x^8 + x^4 + x^3 + x + 1), the field of AES.
// In the cipher which uses it, a is a byte of the state and b a byte of the key.
uint8_t ex_gf256_multiply(uint8_t a, uint8_t b) {
    uint8_t r = 0;
    for (int i = 0; i < 8; i++) {
        if (b & 1) {
            r ^= a;
        }
        if (a & 0x80) {
            a = (uint8_t) ((a << 1) ^ 0x1b);
        } else {
            a = (uint8_t) (a << 1);
        }
        b >>= 1;
    }
    return r;
}
