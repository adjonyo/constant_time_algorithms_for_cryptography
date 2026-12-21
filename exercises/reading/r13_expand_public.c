#include "reading.h"
#include "../common/toy.h"

// Expansion of the seed rho of a public key into EX_COEFFS coefficients, uniform in [0, EX_Q),
// by rejection: a candidate of 12 bits which is not smaller than EX_Q is discarded.
// rho is sent with the public key. Returns the number of coefficients written.
uint16_t ex_expand_public(uint16_t a[EX_COEFFS], const uint8_t rho[16]) {
    uint8_t stream[4 * EX_COEFFS];
    ex_toy_stream(stream, sizeof(stream), rho);
    uint16_t count = 0;
    for (int i = 0; i < 2 * EX_COEFFS && count < EX_COEFFS; i++) {
        uint16_t candidate = (uint16_t) ((stream[2 * i] | (stream[2 * i + 1] << 8)) & 0x0FFF);
        if (candidate < EX_Q) {
            a[count++] = candidate;
        }
    }
    return count;
}
