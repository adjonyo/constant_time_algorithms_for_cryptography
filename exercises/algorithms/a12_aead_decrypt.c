#include "algorithms.h"

// Exercise A12: rewrite this function in constant time (the two keys are secret; the ciphertext, the tag and
// the length are public; whether the tag is valid becomes public when the function returns).
uint8_t ex_aead_decrypt(uint8_t *plain, const uint8_t enc_key[16], const uint8_t mac_key[16],
                        const uint8_t *cipher, uint16_t len, const uint8_t tag[16]) {
    return ex_aead_decrypt_not_constant_time(plain, enc_key, mac_key, cipher, len, tag);
}
