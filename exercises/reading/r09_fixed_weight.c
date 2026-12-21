#include "reading.h"
#include "../common/toy.h"

// The positions of the EX_WEIGHT nonzero bits of an error vector of EX_LENGTH bits.
// In the decapsulation of a code-based scheme, the seed is derived from the decrypted message.
void ex_fixed_weight_positions(uint16_t positions[EX_WEIGHT], const uint8_t seed[16]) {
    uint8_t stream[2 * EX_CANDIDATES];
    ex_toy_stream(stream, sizeof(stream), seed);
    int count = 0;
    for (int i = 0; i < EX_CANDIDATES && count < EX_WEIGHT; i++) {
        uint16_t candidate = (uint16_t) ((stream[2 * i] | (stream[2 * i + 1] << 8)) & 0x07FF);
        if (candidate >= EX_LENGTH) {
            continue;                               // out of range: rejected
        }
        int duplicate = 0;
        for (int j = 0; j < count; j++) {
            if (positions[j] == candidate) {
                duplicate = 1;
            }
        }
        if (!duplicate) {
            positions[count++] = candidate;
        }
    }
    for (; count < EX_WEIGHT; count++) {
        positions[count] = 0;                       // not enough candidates (negligible probability)
    }
}
