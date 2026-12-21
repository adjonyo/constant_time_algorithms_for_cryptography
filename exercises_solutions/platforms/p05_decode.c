#include <stdint.h>

#define EX_P05_N 256
#define EX_P05_HALF_Q 1665

// The compiler does not know the value of this variable, and has to read it each time it is used.
static volatile uint32_t ex_p05_blocker = 0;

// Solution of P5: the bit of the message goes through a value barrier before it becomes a mask.
// The compiler can no longer prove that the mask is 0 or -1, and cannot replace the AND by a selection.
void ex_p05_from_message(int16_t r[EX_P05_N], const uint8_t msg[EX_P05_N / 8]) {
    for (uint32_t i = 0; i < EX_P05_N / 8; i++) {
        for (uint32_t j = 0; j < 8; j++) {
            uint32_t bit = ((uint32_t) (msg[i] >> j) & 1) ^ ex_p05_blocker;
            int16_t mask = (int16_t) (0 - bit);
            r[8 * i + j] = mask & EX_P05_HALF_Q;
        }
    }
}
