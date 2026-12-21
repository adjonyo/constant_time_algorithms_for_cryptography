#include "reading.h"

static uint32_t ex_rotl32(uint32_t x, uint32_t n) {
    n &= 31u;
    return (x << n) | (x >> ((32u - n) & 31u));
}

// Encryption of one block (two words) with the block cipher RC5-32, with EX_RC5_ROUNDS rounds.
// s is the expanded key: 2 * (EX_RC5_ROUNDS + 1) words.
void ex_rc5_encrypt(uint32_t block[2], const uint32_t s[2 * (EX_RC5_ROUNDS + 1)]) {
    uint32_t a = block[0] + s[0];
    uint32_t b = block[1] + s[1];
    for (int i = 1; i <= EX_RC5_ROUNDS; i++) {
        a = ex_rotl32(a ^ b, b) + s[2 * i];
        b = ex_rotl32(b ^ a, a) + s[2 * i + 1];
    }
    block[0] = a;
    block[1] = b;
}
