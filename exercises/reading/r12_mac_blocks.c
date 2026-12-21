#include "reading.h"

static const uint32_t EX_BLOCK_CONSTANTS[4] = {0x9E3779B9u, 0x7F4A7C15u, 0xF39CC060u, 0x5CEDC834u};

static uint32_t ex_rotl32_by(uint32_t x, unsigned int n) {
    return (x << n) | (x >> (32u - n));
}

// A toy message authentication code. The message is processed by blocks of four bytes;
// a last block which is not complete is padded with the byte 0x80 and with zeros.
uint32_t ex_mac_blocks(const uint32_t key[2], const uint8_t *msg, uint16_t len) {
    uint32_t h = key[0];
    uint16_t blocks = len / 4;
    for (uint16_t i = 0; i < blocks; i++) {
        uint32_t m = (uint32_t) msg[4 * i] | ((uint32_t) msg[4 * i + 1] << 8)
                   | ((uint32_t) msg[4 * i + 2] << 16) | ((uint32_t) msg[4 * i + 3] << 24);
        h = ex_rotl32_by((h ^ m) + EX_BLOCK_CONSTANTS[i % 4], 7) * 0x01000193u;
    }
    if (len % 4 != 0) {
        uint32_t m = 0x80u << (8 * (len % 4));
        for (uint16_t i = 0; i < len % 4; i++) {
            m |= (uint32_t) msg[4 * blocks + i] << (8 * i);
        }
        h = ex_rotl32_by((h ^ m) + EX_BLOCK_CONSTANTS[blocks % 4], 7) * 0x01000193u;
    }
    return ex_rotl32_by(h ^ key[1], 13) + key[0];
}
