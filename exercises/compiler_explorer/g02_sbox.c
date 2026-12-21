#include <stdint.h>

// The S-box of a toy cipher on 4-bit words.
static const uint8_t ex_g02_sbox[16] = {
    0xC, 0x5, 0x6, 0xB, 0x9, 0x0, 0xA, 0xD, 0x3, 0xE, 0xF, 0x8, 0x4, 0x7, 0x1, 0x2
};

// One round of the toy cipher on one byte: add the round key, substitute the two halves of the byte.
uint8_t ex_g02_round(uint8_t state, uint8_t round_key) {
    uint8_t x = state ^ round_key;
    return (uint8_t) ((ex_g02_sbox[x >> 4] << 4) | ex_g02_sbox[x & 0xF]);
}

// The same round without a table: the 16 entries are all read, and one is kept with a mask.
uint8_t ex_g02_round_scan(uint8_t state, uint8_t round_key) {
    uint8_t x = state ^ round_key;
    uint8_t high = 0, low = 0;
    for (uint32_t i = 0; i < 16; i++) {
        // 0xFF when i is the index which is looked for, 0x00 otherwise
        uint8_t mask_high = (uint8_t) ((((uint32_t) (x >> 4) ^ i) - 1) >> 24);
        uint8_t mask_low = (uint8_t) ((((uint32_t) (x & 0xF) ^ i) - 1) >> 24);
        high |= ex_g02_sbox[i] & mask_high;
        low |= ex_g02_sbox[i] & mask_low;
    }
    return (uint8_t) ((high << 4) | low);
}
