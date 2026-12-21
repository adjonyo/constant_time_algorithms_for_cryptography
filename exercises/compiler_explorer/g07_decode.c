#include <stdint.h>

#define EX_G07_N 256
#define EX_G07_HALF_Q 1665

// Message decoding of a lattice-based encryption: the bit i of the secret message becomes the coefficient i
// of a polynomial, 0 for a bit 0 and (q + 1) / 2 for a bit 1.
void ex_g07_decode(int16_t r[EX_G07_N], const uint8_t msg[EX_G07_N / 8]) {
    for (uint32_t i = 0; i < EX_G07_N / 8; i++) {
        for (uint32_t j = 0; j < 8; j++) {
            int16_t mask = -(int16_t) ((msg[i] >> j) & 1);
            r[8 * i + j] = mask & EX_G07_HALF_Q;
        }
    }
}

// The compiler does not know the value of this variable, and has to read it each time it is used.
static volatile uint32_t ex_g07_blocker = 0;

// The same function, the bit going through a value barrier before it becomes a mask.
void ex_g07_decode_barrier(int16_t r[EX_G07_N], const uint8_t msg[EX_G07_N / 8]) {
    for (uint32_t i = 0; i < EX_G07_N / 8; i++) {
        for (uint32_t j = 0; j < 8; j++) {
            uint32_t bit = ((uint32_t) (msg[i] >> j) & 1) ^ ex_g07_blocker;
            int16_t mask = (int16_t) (0 - bit);
            r[8 * i + j] = mask & EX_G07_HALF_Q;
        }
    }
}
