#ifndef CT_ALGO_CTW_MLKEM_H
#define CT_ALGO_CTW_MLKEM_H

// Wrappers used by the constant-time tests (ct_tests) for the module mlkem, with the parameter set ML-KEM-768.
// The wrappers take only the secret material as arguments; the public data (encapsulation key, ciphertext)
// are constants defined in ctw_mlkem_data.h.
// The secret decryption key has to be a valid one. The harness can only fill a secret argument with zeros or with
// random bytes, so the wrappers take a secret argument key_mask, which the harness leaves at zero, and XOR it into
// the valid key: for Timecop the key is then the valid one, and it is poisoned; for Binsec it is an arbitrary
// symbolic secret.

#include <stdint.h>
#include "ctw_mlkem_data.h"

uint8_t ctw_mlkem_byte_encode(uint8_t bytes[384], int16_t a[256]);
uint8_t ctw_mlkem_byte_decode(int16_t a[256], uint8_t bytes[384]);
uint8_t ctw_mlkem_sample_noise(int16_t a[256], uint8_t sigma[32]);
uint8_t ctw_mlkem_pke_keygen(uint8_t d[32]);
uint8_t ctw_mlkem_pke_encrypt(uint8_t message[32], uint8_t randomness[32]);
uint8_t ctw_mlkem_pke_decrypt(uint8_t message[32], uint8_t key_mask[1152]);
uint8_t ctw_mlkem_keygen_internal(uint8_t d[32], uint8_t z[32]);
uint8_t ctw_mlkem_keygen_internal_not_constant_time(uint8_t d[32], uint8_t z[32]);
uint8_t ctw_mlkem_encaps_internal(uint8_t shared_secret[32], uint8_t message[32]);
uint8_t ctw_mlkem_encaps_internal_not_constant_time(uint8_t shared_secret[32], uint8_t message[32]);
uint8_t ctw_mlkem_decaps_internal(uint8_t shared_secret[32], uint8_t key_mask[1152], uint8_t z[32]);
uint8_t ctw_mlkem_decaps_internal_not_constant_time(uint8_t shared_secret[32], uint8_t key_mask[1152], uint8_t z[32]);
uint8_t ctw_mlkem_decaps_internal_invalid_ciphertext(uint8_t shared_secret[32], uint8_t key_mask[1152], uint8_t z[32]);
uint8_t ctw_mlkem_decaps_internal_not_constant_time_invalid_ciphertext(uint8_t shared_secret[32], uint8_t key_mask[1152], uint8_t z[32]);

#endif //CT_ALGO_CTW_MLKEM_H
