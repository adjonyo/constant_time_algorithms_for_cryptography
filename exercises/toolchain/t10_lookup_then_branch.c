#include "toolchain.h"

static const uint8_t EX_WEIGHTS[16] = {0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4};

// Number of the bytes of the key whose low half has an odd number of bits set.
uint8_t ex_lookup_then_branch(const uint8_t key[16]) {
    uint8_t count = 0;
    for (int i = 0; i < 16; i++) {
        uint8_t weight = EX_WEIGHTS[key[i] & 0x0F];
        if (weight & 1) {
            count++;
        }
    }
    return count;
}
