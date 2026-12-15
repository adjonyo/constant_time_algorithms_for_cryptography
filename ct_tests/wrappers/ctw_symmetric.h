#ifndef CT_ALGO_CTW_SYMMETRIC_H
#define CT_ALGO_CTW_SYMMETRIC_H

#include <stdint.h>
#include "src/symmetric/symmetric.h"

// Wrappers of the functions of src/symmetric for the constant-time tests (Timecop and Binsec).
// The harnesses can only pass arrays and scalars of integer types: the expanded key of AES (symmetric_aes_key_t)
// and the state of the generator (symmetric_ctr_drbg_t) are built inside the wrappers from an array of bytes,
// with the functions of the same version as the function under test. The key is an AES-256 key.
// All the lengths are public constants.
// Every wrapper exists for the constant-time function and for its variable-time sibling.

#define CTW_SYMMETRIC_LEN 40u
#define CTW_SYMMETRIC_ASSOCIATED_DATA_LEN 20u
#define CTW_SYMMETRIC_DRBG_OUTPUT_LEN 48u

#define CTW_SYMMETRIC_DECLARE(S) \
    uint8_t ctw_symmetric_aes_key_expansion##S(uint8_t *round_keys, const uint8_t *key); \
    uint8_t ctw_symmetric_aes_encrypt_block##S(uint8_t *ciphertext, const uint8_t *plaintext, const uint8_t *key); \
    uint8_t ctw_symmetric_aes_ctr##S(uint8_t *output, const uint8_t *input, const uint8_t *key, const uint8_t *counter_block); \
    uint8_t ctw_symmetric_ctr_drbg##S(uint8_t *output, const uint8_t *entropy); \
    uint8_t ctw_symmetric_aes_gcm_encrypt##S(uint8_t *ciphertext, uint8_t *tag, const uint8_t *key, const uint8_t *iv, \
                                            const uint8_t *associated_data, const uint8_t *plaintext); \
    uint8_t ctw_symmetric_aes_gcm_decrypt##S(uint8_t *plaintext, const uint8_t *key, const uint8_t *iv, \
                                            const uint8_t *associated_data, const uint8_t *ciphertext, const uint8_t *tag); \
    uint8_t ctw_symmetric_aes_gcm_round_trip##S(uint8_t *decrypted, const uint8_t *key, const uint8_t *iv, \
                                               const uint8_t *associated_data, const uint8_t *plaintext); \
    uint8_t ctw_symmetric_chacha20_poly1305_round_trip##S(uint8_t *decrypted, const uint8_t *key, const uint8_t *nonce, \
                                                         const uint8_t *associated_data, const uint8_t *plaintext);

CTW_SYMMETRIC_DECLARE()
CTW_SYMMETRIC_DECLARE(_not_constant_time)

#endif //CT_ALGO_CTW_SYMMETRIC_H
