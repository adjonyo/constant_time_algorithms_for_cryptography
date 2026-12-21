// A14: the function against its reference, on valid ciphertexts and on the three kinds of invalid ones
#include <string.h>
#include "test_common.h"
#include "../algorithms.h"
#include "../../common/toy.h"

int main(void) {
    uint8_t sk[32], ct[32], m[32], key[16], key_a[16], key_b[16], rejection[16];
    for (int t = 0; t < 4000; t++) {
        test_random_bytes(sk, 32); test_random_bytes(m, 15); m[15] = 0x80;
        for (int i = 0; i < 16; i++) { ct[i] = m[i] ^ sk[i]; m[16 + i] = ct[i]; }
        ex_toy_hash(ct + 16, m, 16);
        ex_toy_hash(key, m, 32);
        ex_kem_decaps(key_a, sk, ct);
        ex_kem_decaps_not_constant_time(key_b, sk, ct);
        CHECK(memcmp(key_a, key, 16) == 0 && memcmp(key_b, key, 16) == 0);

        switch (t % 3) {
        case 0: ct[15] ^= (uint8_t) (1u << (t % 8)); break;             // the message is not well formed
        case 1: ct[16 + t % 16] ^= (uint8_t) (1u << (t % 8)); break;    // the second part does not match
        default: ct[t % 15] ^= 1; break;                                // another message, well formed
        }
        memcpy(m, sk + 16, 16); memcpy(m + 16, ct, 16);
        ex_toy_hash(rejection, m, 32);
        ex_kem_decaps(key_a, sk, ct);
        ex_kem_decaps_not_constant_time(key_b, sk, ct);
        CHECK(memcmp(key_a, rejection, 16) == 0 && memcmp(key_b, rejection, 16) == 0);
    }
    return test_result("test_a14_kem_decaps");
}
