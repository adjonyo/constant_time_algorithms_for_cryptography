#include <stdint.h>

#define EX_P05_N 256
#define EX_P05_HALF_Q 1665

// Conversion of a 32-byte secret message into a polynomial, as in the reference implementation of Kyber
// before 2024: the coefficient i is 0 if the bit i of the message is 0, and (q + 1) / 2 if it is 1.
void ex_p05_from_message(int16_t r[EX_P05_N], const uint8_t msg[EX_P05_N / 8]) {
    for (uint32_t i = 0; i < EX_P05_N / 8; i++) {
        for (uint32_t j = 0; j < 8; j++) {
            int16_t mask = -(int16_t) ((msg[i] >> j) & 1);
            r[8 * i + j] = mask & EX_P05_HALF_Q;
        }
    }
}
