#ifndef CT_ALGO_TEST_SYMMETRIC_H
#define CT_ALGO_TEST_SYMMETRIC_H

#include "../../src/symmetric/symmetric.h"

int8_t test_symmetric_aes_gf256_multiply_pair();
int8_t test_symmetric_aes_sbox_pair();
int8_t test_symmetric_aes_known_answers();
int8_t test_symmetric_aes_pair();
int8_t test_symmetric_aes_ctr_increment_pair();
int8_t test_symmetric_aes_ctr_known_answers();
int8_t test_symmetric_aes_ctr_pair();
int8_t test_symmetric_ctr_drbg_known_answers();
int8_t test_symmetric_ctr_drbg_pair();
int8_t test_symmetric_gf128_multiply_pair();
int8_t test_symmetric_aes_gcm_known_answers();
int8_t test_symmetric_aes_gcm_rejects_forgeries();
int8_t test_symmetric_aes_gcm_pair();
int8_t test_symmetric_chacha20_known_answers();
int8_t test_symmetric_poly1305_known_answers();
int8_t test_symmetric_chacha20_poly1305_known_answers();
int8_t test_symmetric_chacha20_poly1305_pair();
int8_t test_symmetric_sha256_known_answers();
int8_t test_symmetric_sha512_known_answers();
int8_t test_symmetric_sha256_incremental_equals_one_shot();
int8_t test_symmetric_hmac_sha256_known_answers();
int8_t test_symmetric_hkdf_sha256_known_answers();

#endif //CT_ALGO_TEST_SYMMETRIC_H
