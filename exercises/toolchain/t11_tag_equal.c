#include "toolchain.h"

// Returns 1 if the two tags are equal, 0 otherwise. Short tags are compared in one pass;
// longer ones use the generic loop.
uint8_t ex_tag_equal(const uint8_t *a, const uint8_t *b, uint16_t len) {
    if (len <= 16) {
        uint8_t difference = 0;
        for (uint16_t i = 0; i < len; i++) {
            difference |= a[i] ^ b[i];
        }
        return (uint8_t) (1 ^ ((difference | (uint8_t) -difference) >> 7));
    }
    for (uint16_t i = 0; i < len; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}
