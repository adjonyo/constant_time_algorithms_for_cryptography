#include <string.h>
#include "algorithms.h"
#include "../common/toy.h"

// NOT CONSTANT TIME: branch on the form of the decrypted message, comparison with an early exit (memcmp),
// branch on its result, and a different computation for the valid and for the invalid ciphertexts.
void ex_kem_decaps_not_constant_time(uint8_t key[16], const uint8_t sk[32], const uint8_t ct[32]) {
    uint8_t m[32], check[16];
    int valid;

    for (int i = 0; i < 16; i++) {
        m[i] = ct[i] ^ sk[i];
        m[16 + i] = ct[i];
    }
    valid = (m[15] == 0x80);
    if (valid) {
        ex_toy_hash(check, m, 16);
        valid = (memcmp(check, ct + 16, 16) == 0);
    }
    if (!valid) {
        memcpy(m, sk + 16, 16);                     // implicit rejection: z takes the place of the message
    }
    ex_toy_hash(key, m, 32);
}
