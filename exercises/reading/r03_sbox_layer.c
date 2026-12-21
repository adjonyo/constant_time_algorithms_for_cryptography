#include "reading.h"

// The 4-bit S-box of the block cipher PRESENT
static const uint8_t EX_SBOX4[16] = {0xC, 0x5, 0x6, 0xB, 0x9, 0x0, 0xA, 0xD, 0x3, 0xE, 0xF, 0x8, 0x4, 0x7, 0x1, 0x2};

// First layer of a block cipher: the round key is added to the state (the plaintext),
// and the S-box is applied to each half of each byte.
void ex_sbox_layer(uint8_t state[EX_BLOCK_BYTES], const uint8_t round_key[EX_BLOCK_BYTES]) {
    for (int i = 0; i < EX_BLOCK_BYTES; i++) {
        uint8_t x = state[i] ^ round_key[i];
        state[i] = (uint8_t) ((EX_SBOX4[x >> 4] << 4) | EX_SBOX4[x & 0x0F]);
    }
}
