#include "algorithms.h"

// NOT CONSTANT TIME: branch on each bit of b, and on the bit of a which the doubling pushes out.
uint8_t ex_gf256_mul_not_constant_time(uint8_t a, uint8_t b) {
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
