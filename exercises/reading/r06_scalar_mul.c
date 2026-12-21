#include "reading.h"

// k * g modulo 2^32 by the double-and-add method, for a private scalar k of 256 bits
// (eight words, least significant first) and a public value g.
// It stands for the scalar multiplication of an elliptic curve: "double" is acc + acc, "add" is acc + g.
uint32_t ex_scalar_mul(const uint32_t k[8], uint32_t g) {
    int words = 8;
    while (words > 0 && k[words - 1] == 0) {
        words--;                                    // skip the leading zero words
    }
    uint32_t acc = 0;
    for (int i = 32 * words - 1; i >= 0; i--) {
        uint32_t bit = (k[i / 32] >> (i % 32)) & 1u;
        acc = acc + acc;                            // double
        acc = acc + (g & (0u - bit));               // add g when the bit is set
    }
    return acc;
}
