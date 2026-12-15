#ifndef CT_ALGO_CTW_CLASSIC_MCELIECE_H
#define CT_ALGO_CTW_CLASSIC_MCELIECE_H

#include <stdint.h>
#include "src/classic_mceliece/classic_mceliece.h"

// Wrappers used by the constant-time tests of the module classic_mceliece (ct_tests/targets/classic_mceliece.py).
// They only build structurally valid inputs around the function under test; see the comments in the .c file.

classic_mceliece_gf_t ctw_classic_mceliece_gf_inverse_not_constant_time(uint16_t a);
uint8_t ctw_classic_mceliece_control_bits(uint8_t control_bits[5888], const uint8_t random_bytes[16384]);
uint8_t ctw_classic_mceliece_control_bits_not_constant_time(uint8_t control_bits[5888], const uint8_t random_bytes[16384]);
uint8_t ctw_classic_mceliece_matrix_generation(const uint8_t random_g[128], const uint8_t random_pi[16384]);
uint8_t ctw_classic_mceliece_matrix_generation_not_constant_time(const uint8_t random_g[128], const uint8_t random_pi[16384]);
uint8_t ctw_classic_mceliece_fixed_weight_not_constant_time(uint8_t e[436], const uint8_t secret_mask[256]);
uint8_t ctw_classic_mceliece_encode(uint8_t syndrome[96], const uint8_t e[436]);
uint8_t ctw_classic_mceliece_encode_not_constant_time(uint8_t syndrome[96], const uint8_t e[436]);
uint8_t ctw_classic_mceliece_decode(uint8_t e[436], const uint8_t secret_mask[6492]);
uint8_t ctw_classic_mceliece_decode_not_constant_time(uint8_t e[436], const uint8_t secret_mask[6492]);
uint8_t ctw_classic_mceliece_keygen(uint8_t secret_key[6492], const uint8_t seed[32]);
uint8_t ctw_classic_mceliece_keygen_not_constant_time(uint8_t secret_key[6492], const uint8_t seed[32]);
uint8_t ctw_classic_mceliece_encapsulate(uint8_t ciphertext[96], uint8_t shared_secret[32], const uint8_t random_bytes[256]);
uint8_t ctw_classic_mceliece_encapsulate_not_constant_time(uint8_t ciphertext[96], uint8_t shared_secret[32], const uint8_t random_bytes[256]);
uint8_t ctw_classic_mceliece_decapsulate(uint8_t shared_secret[64], const uint8_t secret_mask[6492]);
uint8_t ctw_classic_mceliece_decapsulate_not_constant_time(uint8_t shared_secret[64], const uint8_t secret_mask[6492]);

#endif //CT_ALGO_CTW_CLASSIC_MCELIECE_H
