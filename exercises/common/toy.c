#include "toy.h"

static uint32_t rotl32(uint32_t x, unsigned int n) {
    return (x << n) | (x >> (32u - n));
}

static void toy_permute(uint32_t s[4]) {
    for (unsigned int round = 0; round < 8; round++) {
        s[0] += s[1]; s[1] = rotl32(s[1], 5) ^ s[0];
        s[2] += s[3]; s[3] = rotl32(s[3], 8) ^ s[2];
        s[0] = rotl32(s[0], 16) + s[3]; s[3] = rotl32(s[3], 13) ^ s[0];
        s[2] += s[1]; s[1] = rotl32(s[1], 7) ^ s[2];
        s[2] = rotl32(s[2], 16) ^ round;
    }
}

void ex_toy_hash(uint8_t out[16], const uint8_t *in, uint16_t len) {
    uint32_t s[4] = {0x746f7968u, 0x61736821u, 0x6e6f7421u, 0x73616665u};
    s[3] ^= len;
    for (uint16_t i = 0; i < len; i++) {
        s[(i >> 2) & 3u] ^= (uint32_t) in[i] << (8u * (i & 3u));
        if ((i & 15u) == 15u) {
            toy_permute(s);
        }
    }
    toy_permute(s);
    toy_permute(s);
    for (unsigned int i = 0; i < 16; i++) {
        out[i] = (uint8_t) (s[i >> 2] >> (8u * (i & 3u)));
    }
}

void ex_toy_stream(uint8_t *out, uint16_t len, const uint8_t seed[16]) {
    uint8_t block_input[18], block[16];
    for (unsigned int i = 0; i < 16; i++) {
        block_input[i] = seed[i];
    }
    for (uint16_t offset = 0, counter = 0; offset < len; offset += 16, counter++) {
        block_input[16] = (uint8_t) counter;
        block_input[17] = (uint8_t) (counter >> 8);
        ex_toy_hash(block, block_input, 18);
        for (uint16_t i = 0; i < 16 && offset + i < len; i++) {
            out[offset + i] = block[i];
        }
    }
}

void ex_toy_mac(uint8_t tag[16], const uint8_t key[16], const uint8_t *msg, uint16_t len) {
    uint8_t buffer[32];
    ex_toy_hash(buffer + 16, msg, len);
    for (unsigned int i = 0; i < 16; i++) {
        buffer[i] = key[i];
    }
    ex_toy_hash(tag, buffer, 32);
}
