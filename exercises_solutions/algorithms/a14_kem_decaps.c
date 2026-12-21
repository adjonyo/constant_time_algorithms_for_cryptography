#include "exercises/algorithms/algorithms.h"
#include "exercises/common/toy.h"
#include "src/utils/utils.h"

// Solution of the exercise A14. The two conditions are computed on every ciphertext and combined in one bit;
// the input of the last hash is the message or z, selected with a mask; one hash is computed in both cases.
void ex_kem_decaps(uint8_t key[16], const uint8_t sk[32], const uint8_t ct[32]) {
    uint8_t m[32], check[16];
    uint32_t difference;

    for (int i = 0; i < 16; i++) {
        m[i] = ct[i] ^ sk[i];
        m[16 + i] = ct[i];
    }
    difference = (uint32_t) (m[15] ^ 0x80);         // the form of the message
    ex_toy_hash(check, m, 16);
    for (int i = 0; i < 16; i++) {
        difference |= (uint32_t) (check[i] ^ ct[16 + i]);   // the re-encryption
    }
    uint8_t invalid = (uint8_t) (1 ^ utils_is_zero_uint32_t(difference));
    utils_conditional_copy(m, sk + 16, 16, invalid);        // m = z when the ciphertext is not valid
    ex_toy_hash(key, m, 32);
    utils_secure_zero(m, sizeof(m));
    utils_secure_zero(check, sizeof(check));
}
