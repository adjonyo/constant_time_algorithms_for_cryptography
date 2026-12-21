#include "toolchain.h"

// Number of nonzero bytes of a public record of at most 16 bytes. The record is copied in a block of 16 bytes first.
uint8_t ex_count_nonzero(const uint8_t *in, uint16_t len) {
    uint8_t block[16];
    uint8_t count = 0;
    for (uint16_t i = 0; i < len && i < 16; i++) {
        block[i] = in[i];
    }
    for (int i = 0; i < 16; i++) {
        if (block[i] != 0) {
            count++;
        }
    }
    return count;
}
