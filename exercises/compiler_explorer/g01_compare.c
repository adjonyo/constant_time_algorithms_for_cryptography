#include <stdint.h>

// Returns 1 if the two authentication tags are equal, 0 otherwise.
// expected_tag is the tag computed with the secret key; received_tag comes from the network.
uint8_t ex_g01_tags_equal(const uint8_t *expected_tag, const uint8_t *received_tag, uint32_t len) {
    for (uint32_t i = 0; i < len; i++) {
        if (expected_tag[i] != received_tag[i]) {
            return 0;
        }
    }
    return 1;
}

// The same comparison, which reads all the bytes and accumulates the differences.
uint8_t ex_g01_tags_equal_accumulate(const uint8_t *expected_tag, const uint8_t *received_tag, uint32_t len) {
    uint32_t difference = 0;
    for (uint32_t i = 0; i < len; i++) {
        difference |= (uint32_t) (expected_tag[i] ^ received_tag[i]);
    }
    // difference is below 256: the subtraction borrows from the bit 8 exactly when it is 0
    return (uint8_t) (((difference - 1) >> 8) & 1);
}
