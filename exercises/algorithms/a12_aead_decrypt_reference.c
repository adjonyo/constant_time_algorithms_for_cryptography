#include <string.h>
#include "algorithms.h"
#include "../common/toy.h"

// NOT CONSTANT TIME: comparison of the tags with an early exit (memcmp), and a branch on its result.
uint8_t ex_aead_decrypt_not_constant_time(uint8_t *plain, const uint8_t enc_key[16], const uint8_t mac_key[16],
                                          const uint8_t *cipher, uint16_t len, const uint8_t tag[16]) {
    uint8_t expected[16];
    ex_toy_mac(expected, mac_key, cipher, len);
    if (memcmp(expected, tag, 16) != 0) {
        memset(plain, 0, len);
        return 0;
    }
    ex_toy_stream(plain, len, enc_key);
    for (uint16_t i = 0; i < len; i++) {
        plain[i] ^= cipher[i];
    }
    return 1;
}
