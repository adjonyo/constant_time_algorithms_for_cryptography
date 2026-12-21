#include <string.h>
#include "reading.h"
#include "../common/toy.h"

// Returns 1 if tag is the authentication tag of the message under the key, 0 otherwise.
// The protocol allows truncated tags: tag_len is between 4 and 16.
uint8_t ex_mac_verify(const uint8_t key[16], const uint8_t *msg, uint16_t len, const uint8_t *tag, uint16_t tag_len) {
    uint8_t expected[16];
    ex_toy_mac(expected, key, msg, len);
    return memcmp(expected, tag, tag_len) == 0;
}
