#include "algorithms.h"

// Exercise A14: rewrite this function in constant time (sk is secret, ct is public,
// and whether the ciphertext is valid is secret).
void ex_kem_decaps(uint8_t key[16], const uint8_t sk[32], const uint8_t ct[32]) {
    ex_kem_decaps_not_constant_time(key, sk, ct);
}
