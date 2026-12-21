#include "reading.h"

// Encoding of a message of 32 bytes as a polynomial with 256 coefficients:
// the bit 0 becomes the coefficient 0, the bit 1 the coefficient 1665 = (q + 1) / 2, with q = 3329.
void ex_message_to_poly(int16_t poly[256], const uint8_t msg[32]) {
    for (int i = 0; i < 32; i++) {
        for (int j = 0; j < 8; j++) {
            int16_t mask = (int16_t) -((msg[i] >> j) & 1);
            poly[8 * i + j] = mask & 1665;
        }
    }
}
