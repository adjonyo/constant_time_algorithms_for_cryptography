#include "ctw_mldsa.h"
#include "ctw_mldsa_keys.h"

// Polynomials: the harness passes an array of 256 coefficients

uint8_t ctw_mldsa_ntt(int32_t a[256]) {
    return mldsa_ntt((mldsa_polynomial_t *) a);
}

uint8_t ctw_mldsa_inverse_ntt(int32_t a[256]) {
    return mldsa_inverse_ntt((mldsa_polynomial_t *) a);
}

uint8_t ctw_mldsa_pointwise_multiply(int32_t c[256], const int32_t a[256], const int32_t b[256]) {
    return mldsa_pointwise_multiply((mldsa_polynomial_t *) c, (const mldsa_polynomial_t *) a,
                                    (const mldsa_polynomial_t *) b);
}

// Rounding: the two values of gamma2 (a public parameter) are exercised

int32_t ctw_mldsa_decompose(int32_t a0[2], int32_t a) {
    return mldsa_decompose(&a0[0], a, MLDSA_GAMMA2_88) + mldsa_decompose(&a0[1], a, MLDSA_GAMMA2_32);
}

int32_t ctw_mldsa_decompose_not_constant_time(int32_t a0[2], int32_t a) {
    return mldsa_decompose_not_constant_time(&a0[0], a, MLDSA_GAMMA2_88)
           + mldsa_decompose_not_constant_time(&a0[1], a, MLDSA_GAMMA2_32);
}

uint32_t ctw_mldsa_make_hint(int32_t a, int32_t b) {
    return mldsa_make_hint(a, b, MLDSA_GAMMA2_88) + mldsa_make_hint(a, b, MLDSA_GAMMA2_32);
}

uint32_t ctw_mldsa_make_hint_not_constant_time(int32_t a, int32_t b) {
    return mldsa_make_hint_not_constant_time(a, b, MLDSA_GAMMA2_88)
           + mldsa_make_hint_not_constant_time(a, b, MLDSA_GAMMA2_32);
}

uint32_t ctw_mldsa_check_norm(const int32_t a[256], int32_t bound) {
    return mldsa_check_norm((const mldsa_polynomial_t *) a, bound);
}

uint32_t ctw_mldsa_check_norm_not_constant_time(const int32_t a[256], int32_t bound) {
    return mldsa_check_norm_not_constant_time((const mldsa_polynomial_t *) a, bound);
}

// Sampling: the two values of eta (a public parameter) are exercised

int32_t ctw_mldsa_coefficient_from_half_byte(uint32_t b) {
    return mldsa_coefficient_from_half_byte(b, 2) + mldsa_coefficient_from_half_byte(b, 4);
}

int32_t ctw_mldsa_coefficient_from_half_byte_not_constant_time(uint32_t b) {
    return mldsa_coefficient_from_half_byte_not_constant_time(b, 2)
           + mldsa_coefficient_from_half_byte_not_constant_time(b, 4);
}

// ML-DSA-65: a commitment hash of 48 bytes, tau = 49
uint8_t ctw_mldsa_sample_in_ball(int32_t c[256], const uint8_t seed[48]) {
    return mldsa_sample_in_ball((mldsa_polynomial_t *) c, seed, mldsa_parameters_65.challenge_byte_size,
                                mldsa_parameters_65.tau);
}

uint8_t ctw_mldsa_sample_in_ball_not_constant_time(int32_t c[256], const uint8_t seed[48]) {
    return mldsa_sample_in_ball_not_constant_time((mldsa_polynomial_t *) c, seed,
                                                  mldsa_parameters_65.challenge_byte_size, mldsa_parameters_65.tau);
}

// Key generation (ML-DSA-65): the seed is the secret

uint8_t ctw_mldsa_keygen_internal(uint8_t *public_key, uint8_t *secret_key, const uint8_t seed[32]) {
    return mldsa_keygen_internal(public_key, secret_key, seed, &mldsa_parameters_65);
}

uint8_t ctw_mldsa_keygen_internal_not_constant_time(uint8_t *public_key, uint8_t *secret_key, const uint8_t seed[32]) {
    return mldsa_keygen_internal_not_constant_time(public_key, secret_key, seed, &mldsa_parameters_65);
}

// Signature. The secret key must be a valid one: it is a constant test key, whose secret part (everything
// after the public seed rho: K, tr, s1, s2, t0) is XORed with a mask given by the harness. The mask is zero
// and marked as secret: the key which is used is the test key, and it is secret for the tools.
// rho stays public: it is part of the public key.

static void ctw_mldsa_secret_key(uint8_t *secret_key, const uint8_t *test_key, const uint8_t *mask, uint16_t byte_size) {
    for (uint16_t i = 0; i < 32; ++i)
        secret_key[i] = test_key[i];
    for (uint16_t i = 32; i < byte_size; ++i)
        secret_key[i] = (uint8_t) (test_key[i] ^ mask[i - 32]);
}

uint8_t ctw_mldsa_sign_internal(uint8_t *signature, const uint8_t *secret_key_mask, const uint8_t *message,
                                const uint8_t random_bytes[32]) {
    uint8_t secret_key[MLDSA_65_SECRET_KEY_BYTE_SIZE];

    ctw_mldsa_secret_key(secret_key, ctw_mldsa_65_secret_key, secret_key_mask, MLDSA_65_SECRET_KEY_BYTE_SIZE);
    return mldsa_sign_internal(signature, secret_key, message, CTW_MLDSA_MESSAGE_BYTE_SIZE, random_bytes,
                               &mldsa_parameters_65);
}

uint8_t ctw_mldsa_sign_internal_not_constant_time(uint8_t *signature, const uint8_t *secret_key_mask,
                                                  const uint8_t *message, const uint8_t random_bytes[32]) {
    uint8_t secret_key[MLDSA_65_SECRET_KEY_BYTE_SIZE];

    ctw_mldsa_secret_key(secret_key, ctw_mldsa_65_secret_key, secret_key_mask, MLDSA_65_SECRET_KEY_BYTE_SIZE);
    return mldsa_sign_internal_not_constant_time(signature, secret_key, message, CTW_MLDSA_MESSAGE_BYTE_SIZE,
                                                 random_bytes, &mldsa_parameters_65);
}

uint8_t ctw_mldsa_sign(uint8_t *signature, const uint8_t *secret_key_mask, const uint8_t *message,
                       const uint8_t *context, const uint8_t random_bytes[32]) {
    uint8_t secret_key[MLDSA_65_SECRET_KEY_BYTE_SIZE];

    ctw_mldsa_secret_key(secret_key, ctw_mldsa_65_secret_key, secret_key_mask, MLDSA_65_SECRET_KEY_BYTE_SIZE);
    return mldsa_sign(signature, secret_key, message, CTW_MLDSA_MESSAGE_BYTE_SIZE, context,
                      CTW_MLDSA_CONTEXT_BYTE_SIZE, random_bytes, &mldsa_parameters_65);
}

uint8_t ctw_mldsa_sign_not_constant_time(uint8_t *signature, const uint8_t *secret_key_mask, const uint8_t *message,
                                         const uint8_t *context, const uint8_t random_bytes[32]) {
    uint8_t secret_key[MLDSA_65_SECRET_KEY_BYTE_SIZE];

    ctw_mldsa_secret_key(secret_key, ctw_mldsa_65_secret_key, secret_key_mask, MLDSA_65_SECRET_KEY_BYTE_SIZE);
    return mldsa_sign_not_constant_time(signature, secret_key, message, CTW_MLDSA_MESSAGE_BYTE_SIZE, context,
                                        CTW_MLDSA_CONTEXT_BYTE_SIZE, random_bytes, &mldsa_parameters_65);
}

uint8_t ctw_mldsa_44_sign_internal(uint8_t *signature, const uint8_t *secret_key_mask, const uint8_t *message,
                                   const uint8_t random_bytes[32]) {
    uint8_t secret_key[MLDSA_44_SECRET_KEY_BYTE_SIZE];

    ctw_mldsa_secret_key(secret_key, ctw_mldsa_44_secret_key, secret_key_mask, MLDSA_44_SECRET_KEY_BYTE_SIZE);
    return mldsa_sign_internal(signature, secret_key, message, CTW_MLDSA_MESSAGE_BYTE_SIZE, random_bytes,
                               &mldsa_parameters_44);
}
