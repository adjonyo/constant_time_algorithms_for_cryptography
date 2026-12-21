#include "exercises/algorithms/algorithms.h"
#include "exercises/common/toy.h"
#include "src/utils/utils.h"

// Solution of the exercise A12. The tag is verified first, by a comparison which reads all its bytes;
// the result is a mask, which is applied to the plaintext: no branch, and nothing but zeros in the output
// when the tag is not valid.
uint8_t ex_aead_decrypt(uint8_t *plain, const uint8_t enc_key[16], const uint8_t mac_key[16],
                        const uint8_t *cipher, uint16_t len, const uint8_t tag[16]) {
    uint8_t expected[16];
    uint32_t difference = 0;

    ex_toy_mac(expected, mac_key, cipher, len);
    for (int i = 0; i < 16; i++) {
        difference |= (uint32_t) (expected[i] ^ tag[i]);
    }
    uint32_t valid = (uint32_t) utils_is_zero_uint32_t(difference);    // 1 or 0
    uint8_t mask = (uint8_t) utils_mask_uint32_t(valid);

    ex_toy_stream(plain, len, enc_key);
    for (uint16_t i = 0; i < len; i++) {
        plain[i] = (uint8_t) ((plain[i] ^ cipher[i]) & mask);
    }
    utils_secure_zero(expected, sizeof(expected));
    return (uint8_t) valid;
}
