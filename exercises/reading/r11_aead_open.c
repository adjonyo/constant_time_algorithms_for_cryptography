#include "reading.h"
#include "../common/toy.h"

// Authenticated decryption (encrypt-then-MAC): plain = cipher XOR keystream(enc_key),
// and tag must be the MAC of the ciphertext under mac_key. Returns 1 if the tag is valid, 0 otherwise.
uint8_t ex_aead_open(uint8_t *plain, const uint8_t enc_key[16], const uint8_t mac_key[16],
                     const uint8_t *cipher, uint16_t len, const uint8_t tag[16]) {
    uint8_t expected[16];
    uint8_t difference = 0;

    ex_toy_stream(plain, len, enc_key);
    for (uint16_t i = 0; i < len; i++) {
        plain[i] ^= cipher[i];
    }
    ex_toy_mac(expected, mac_key, cipher, len);
    for (int i = 0; i < 16; i++) {
        difference |= expected[i] ^ tag[i];
    }
    if (difference != 0) {
        return 0;
    }
    return 1;
}
