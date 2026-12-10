#ifndef CTW_MLDSA_H
#define CTW_MLDSA_H

#include <stdint.h>
#include "src/mldsa/mldsa.h"

// Wrappers of the functions of the module mldsa for the constant-time tests (Timecop and Binsec):
// their arguments are plain integer arrays and integer scalars, as the harness generator requires.

// secret part of the secret key: everything after rho (K, tr, s1, s2, t0)
#define CTW_MLDSA_44_MASK_BYTE_SIZE (MLDSA_44_SECRET_KEY_BYTE_SIZE - 32u)
#define CTW_MLDSA_65_MASK_BYTE_SIZE (MLDSA_65_SECRET_KEY_BYTE_SIZE - 32u)
#define CTW_MLDSA_MESSAGE_BYTE_SIZE 32u
#define CTW_MLDSA_CONTEXT_BYTE_SIZE 8u

uint8_t ctw_mldsa_ntt(int32_t a[256]);
uint8_t ctw_mldsa_inverse_ntt(int32_t a[256]);
uint8_t ctw_mldsa_pointwise_multiply(int32_t c[256], const int32_t a[256], const int32_t b[256]);

int32_t ctw_mldsa_decompose(int32_t a0[2], int32_t a);
int32_t ctw_mldsa_decompose_not_constant_time(int32_t a0[2], int32_t a);
uint32_t ctw_mldsa_make_hint(int32_t a, int32_t b);
uint32_t ctw_mldsa_make_hint_not_constant_time(int32_t a, int32_t b);
uint32_t ctw_mldsa_check_norm(const int32_t a[256], int32_t bound);
uint32_t ctw_mldsa_check_norm_not_constant_time(const int32_t a[256], int32_t bound);

int32_t ctw_mldsa_coefficient_from_half_byte(uint32_t b);
int32_t ctw_mldsa_coefficient_from_half_byte_not_constant_time(uint32_t b);
uint8_t ctw_mldsa_sample_in_ball(int32_t c[256], const uint8_t seed[48]);
uint8_t ctw_mldsa_sample_in_ball_not_constant_time(int32_t c[256], const uint8_t seed[48]);

uint8_t ctw_mldsa_keygen_internal(uint8_t *public_key, uint8_t *secret_key, const uint8_t seed[32]);
uint8_t ctw_mldsa_keygen_internal_not_constant_time(uint8_t *public_key, uint8_t *secret_key, const uint8_t seed[32]);

uint8_t ctw_mldsa_sign_internal(uint8_t *signature, const uint8_t *secret_key_mask, const uint8_t *message,
                                const uint8_t random_bytes[32]);
uint8_t ctw_mldsa_sign_internal_not_constant_time(uint8_t *signature, const uint8_t *secret_key_mask,
                                                  const uint8_t *message, const uint8_t random_bytes[32]);
uint8_t ctw_mldsa_sign(uint8_t *signature, const uint8_t *secret_key_mask, const uint8_t *message,
                       const uint8_t *context, const uint8_t random_bytes[32]);
uint8_t ctw_mldsa_sign_not_constant_time(uint8_t *signature, const uint8_t *secret_key_mask, const uint8_t *message,
                                         const uint8_t *context, const uint8_t random_bytes[32]);

// same as ctw_mldsa_sign_internal, with ML-DSA-44 (smaller, for the symbolic execution)
uint8_t ctw_mldsa_44_sign_internal(uint8_t *signature, const uint8_t *secret_key_mask, const uint8_t *message,
                                   const uint8_t random_bytes[32]);

#endif //CTW_MLDSA_H
