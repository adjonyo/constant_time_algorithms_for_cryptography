#ifndef CT_ALGO_MLDSA_H
#define CT_ALGO_MLDSA_H

#include <stddef.h>
#include <stdint.h>

// ML-DSA, the Module-Lattice-Based Digital Signature Algorithm of FIPS 204 (derived from CRYSTALS-Dilithium).
// The three parameter sets ML-DSA-44, ML-DSA-65 and ML-DSA-87 are supported:
// every function of the scheme takes the parameter set as its last argument.
// The library has no random generator: the functions take their randomness as an explicit argument,
// as the "internal" functions of the standard do.

// DEFINITIONS

// the polynomials are the elements of Z_q[X] / (X^256 + 1), with q = 2^23 - 2^13 + 1
#define MLDSA_DEGREE 256u
#define MLDSA_MODULUS 8380417
// number of bits dropped from the public vector t (Power2Round)
#define MLDSA_DROPPED_BITS 13u
// the two possible values of gamma2: (q - 1) / 88 for ML-DSA-44 and (q - 1) / 32 for ML-DSA-65 and ML-DSA-87
#define MLDSA_GAMMA2_88 95232
#define MLDSA_GAMMA2_32 261888

// dimensions of the largest parameter set (ML-DSA-87): the matrix A has k rows and l columns
#define MLDSA_MAX_K 8u
#define MLDSA_MAX_L 7u

#define MLDSA_SEED_BYTE_SIZE 32u
#define MLDSA_RANDOM_BYTE_SIZE 32u
// size of the message representative mu, of the hash tr of the public key and of the seed of the masks
#define MLDSA_HASH_BYTE_SIZE 64u
#define MLDSA_MAX_CHALLENGE_BYTE_SIZE 64u
#define MLDSA_MAX_CONTEXT_BYTE_SIZE 255u

#define MLDSA_44_PUBLIC_KEY_BYTE_SIZE 1312u
#define MLDSA_44_SECRET_KEY_BYTE_SIZE 2560u
#define MLDSA_44_SIGNATURE_BYTE_SIZE 2420u
#define MLDSA_65_PUBLIC_KEY_BYTE_SIZE 1952u
#define MLDSA_65_SECRET_KEY_BYTE_SIZE 4032u
#define MLDSA_65_SIGNATURE_BYTE_SIZE 3309u
#define MLDSA_87_PUBLIC_KEY_BYTE_SIZE 2592u
#define MLDSA_87_SECRET_KEY_BYTE_SIZE 4896u
#define MLDSA_87_SIGNATURE_BYTE_SIZE 4627u
#define MLDSA_MAX_PUBLIC_KEY_BYTE_SIZE MLDSA_87_PUBLIC_KEY_BYTE_SIZE
#define MLDSA_MAX_SECRET_KEY_BYTE_SIZE MLDSA_87_SECRET_KEY_BYTE_SIZE
#define MLDSA_MAX_SIGNATURE_BYTE_SIZE MLDSA_87_SIGNATURE_BYTE_SIZE

// the signing loop gives up after this number of rejected attempts (FIPS 204, appendix C:
// a signature needs more than 814 attempts with probability smaller than 2^-256)
#define MLDSA_MAX_SIGNING_ITERATIONS 814u

// number of bytes always read by mldsa_sample_in_ball: two blocks of SHAKE256, minus the 8 bytes of signs
#define MLDSA_SAMPLE_IN_BALL_BYTE_SIZE 264u

// Types

typedef struct {
    int32_t coefficients[MLDSA_DEGREE];
} mldsa_polynomial_t;

// a parameter set: all these values are public
typedef struct {
    // dimensions of the matrix A
    uint8_t k;
    uint8_t l;
    // the coefficients of the secret vectors s1 and s2 are in [-eta, eta]
    uint8_t eta;
    // number of bits of a packed coefficient of s1 or s2
    uint8_t eta_bits;
    // number of coefficients equal to 1 or -1 in the challenge polynomial c
    uint8_t tau;
    // beta = tau * eta
    uint16_t beta;
    // the coefficients of the mask y are in (-gamma1, gamma1]
    int32_t gamma1;
    // number of bits of a packed coefficient of y or z
    uint8_t gamma1_bits;
    // low-order rounding range
    int32_t gamma2;
    // number of bits of a packed coefficient of w1
    uint8_t w1_bits;
    // maximal number of ones in the hint
    uint8_t omega;
    // size of the commitment hash c~ (lambda / 4)
    uint8_t challenge_byte_size;
    uint16_t public_key_byte_size;
    uint16_t secret_key_byte_size;
    uint16_t signature_byte_size;
} mldsa_parameters_t;

extern const mldsa_parameters_t mldsa_parameters_44;
extern const mldsa_parameters_t mldsa_parameters_65;
extern const mldsa_parameters_t mldsa_parameters_87;

// Arithmetic modulo q

// return a * 2^-32 mod q, in (-q, q), for |a| < 2^31 * q
int32_t mldsa_montgomery_reduce(int64_t a);

// return a representative of a mod q in [-6283008, 6283008], for a <= 2^31 - 2^22 - 1
int32_t mldsa_reduce(int32_t a);

// return a mod q in [0, q), for a <= 2^31 - 2^22 - 1
int32_t mldsa_freeze(int32_t a);
// variable-time sibling of mldsa_freeze (same output): NOT CONSTANT TIME, see the comment in mldsa.c
int32_t mldsa_freeze_not_constant_time(int32_t a);

// return a mod q in [-(q-1)/2, (q-1)/2], for a <= 2^31 - 2^22 - 1
int32_t mldsa_center(int32_t a);
// variable-time sibling of mldsa_center (same output): NOT CONSTANT TIME, see the comment in mldsa.c
int32_t mldsa_center_not_constant_time(int32_t a);

// Number theoretic transform

// in place forward transform: input coefficients in (-q, q), output coefficients in (-9q, 9q)
uint8_t mldsa_ntt(mldsa_polynomial_t *a);

// in place inverse transform, including a multiplication by 2^32:
// input coefficients in (-q, q), output coefficients in (-q, q)
uint8_t mldsa_inverse_ntt(mldsa_polynomial_t *a);

// c = a * b * 2^-32, coefficient by coefficient (product of two polynomials in the NTT domain)
uint8_t mldsa_pointwise_multiply(mldsa_polynomial_t *c, const mldsa_polynomial_t *a, const mldsa_polynomial_t *b);

// Rounding (the inputs are in [0, q); no division is used)

// write a = a1 * 2^13 + a0, with a0 in (-2^12, 2^12]: return a1 and set *a0
int32_t mldsa_power2round(int32_t *a0, int32_t a);
// variable-time sibling of mldsa_power2round (same output): NOT CONSTANT TIME, see the comment in mldsa.c
int32_t mldsa_power2round_not_constant_time(int32_t *a0, int32_t a);

// write a = a1 * 2 * gamma2 + a0, with a0 in (-gamma2, gamma2], except that
// a1 = (q - 1) / (2 * gamma2) is replaced by a1 = 0, a0 = a0 - 1: return a1 (HighBits) and set *a0 (LowBits)
int32_t mldsa_decompose(int32_t *a0, int32_t a, int32_t gamma2);
// variable-time sibling of mldsa_decompose (same output): NOT CONSTANT TIME, see the comment in mldsa.c
int32_t mldsa_decompose_not_constant_time(int32_t *a0, int32_t a, int32_t gamma2);

// MakeHint: return 1 if the high bits of a and b differ, 0 otherwise (a and b in [0, q)).
// In the signature, a = w - c * s2 and b = w - c * s2 + c * t0: this is MakeHint(-c * t0, b) of FIPS 204
uint32_t mldsa_make_hint(int32_t a, int32_t b, int32_t gamma2);
// variable-time sibling of mldsa_make_hint (same output): NOT CONSTANT TIME, see the comment in mldsa.c
uint32_t mldsa_make_hint_not_constant_time(int32_t a, int32_t b, int32_t gamma2);

// return the high bits of r, corrected by the hint. The inputs are public: NOT CONSTANT TIME
int32_t mldsa_use_hint_not_constant_time(uint32_t hint, int32_t r, int32_t gamma2);

// return 1 if the absolute value of a coefficient of a is greater than or equal to bound, 0 otherwise.
// The coefficients must be in [-(q-1)/2, (q-1)/2]
uint32_t mldsa_check_norm(const mldsa_polynomial_t *a, int32_t bound);
// variable-time sibling of mldsa_check_norm (same output): NOT CONSTANT TIME, see the comment in mldsa.c
uint32_t mldsa_check_norm_not_constant_time(const mldsa_polynomial_t *a, int32_t bound);

// Sampling

// return b mod 5, for b in [0, 256), without any division
uint32_t mldsa_mod_5(uint32_t b);
// variable-time sibling of mldsa_mod_5 (same output): NOT CONSTANT TIME, see the comment in mldsa.c
uint32_t mldsa_mod_5_not_constant_time(uint32_t b);

// return the coefficient of [-eta, eta] encoded by the half byte b: 2 - (b mod 5) if eta = 2, 4 - b if eta = 4.
// b must be smaller than 15 (eta = 2) or 9 (eta = 4)
int32_t mldsa_coefficient_from_half_byte(uint32_t b, uint8_t eta);
// variable-time sibling of mldsa_coefficient_from_half_byte (same output): NOT CONSTANT TIME, see the comment in mldsa.c
int32_t mldsa_coefficient_from_half_byte_not_constant_time(uint32_t b, uint8_t eta);

// sample the challenge polynomial c, with tau coefficients in {-1, 1} and the others equal to 0,
// from the commitment hash c~ (the seed). Exactly MLDSA_SAMPLE_IN_BALL_BYTE_SIZE bytes of SHAKE256 are
// processed: return FAILURE if they are not enough (probability smaller than 2^-250), SUCCESS otherwise
uint8_t mldsa_sample_in_ball(mldsa_polynomial_t *c, const uint8_t *seed, uint8_t seed_byte_size, uint8_t tau);
// variable-time sibling of mldsa_sample_in_ball (same output): NOT CONSTANT TIME, see the comment in mldsa.c
uint8_t mldsa_sample_in_ball_not_constant_time(mldsa_polynomial_t *c, const uint8_t *seed, uint8_t seed_byte_size,
                                               uint8_t tau);

// The signature scheme

// ML-DSA.KeyGen_internal: derive a key pair from a 32-byte seed (which must be uniformly random and kept secret)
uint8_t mldsa_keygen_internal(uint8_t *public_key, uint8_t *secret_key, const uint8_t seed[MLDSA_SEED_BYTE_SIZE],
                              const mldsa_parameters_t *parameters);
// variable-time sibling of mldsa_keygen_internal (same output): NOT CONSTANT TIME, see the comment in mldsa.c
uint8_t mldsa_keygen_internal_not_constant_time(uint8_t *public_key, uint8_t *secret_key,
                                                const uint8_t seed[MLDSA_SEED_BYTE_SIZE],
                                                const mldsa_parameters_t *parameters);

// ML-DSA.Sign_internal: sign the formatted message M'.
// random_bytes is rnd: 32 fresh random bytes (hedged variant) or 32 zero bytes (deterministic variant).
// Return FAILURE if no signature was found after MLDSA_MAX_SIGNING_ITERATIONS attempts
uint8_t mldsa_sign_internal(uint8_t *signature, const uint8_t *secret_key,
                            const uint8_t *formatted_message, size_t formatted_message_byte_size,
                            const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE],
                            const mldsa_parameters_t *parameters);
// variable-time sibling of mldsa_sign_internal (same signature, byte for byte): NOT CONSTANT TIME
uint8_t mldsa_sign_internal_not_constant_time(uint8_t *signature, const uint8_t *secret_key,
                                              const uint8_t *formatted_message, size_t formatted_message_byte_size,
                                              const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE],
                                              const mldsa_parameters_t *parameters);

// ML-DSA.Verify_internal: return SUCCESS if the signature of the formatted message M' is valid, FAILURE otherwise
uint8_t mldsa_verify_internal(const uint8_t *signature, const uint8_t *public_key,
                              const uint8_t *formatted_message, size_t formatted_message_byte_size,
                              const mldsa_parameters_t *parameters);

// ML-DSA.Sign ("pure" version, without pre-hash), with the randomness as an argument:
// sign M' = 0 || context_byte_size || context || message. The context has at most 255 bytes
uint8_t mldsa_sign(uint8_t *signature, const uint8_t *secret_key,
                   const uint8_t *message, size_t message_byte_size,
                   const uint8_t *context, size_t context_byte_size,
                   const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE],
                   const mldsa_parameters_t *parameters);
// variable-time sibling of mldsa_sign (same signature, byte for byte): NOT CONSTANT TIME
uint8_t mldsa_sign_not_constant_time(uint8_t *signature, const uint8_t *secret_key,
                                     const uint8_t *message, size_t message_byte_size,
                                     const uint8_t *context, size_t context_byte_size,
                                     const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE],
                                     const mldsa_parameters_t *parameters);

// ML-DSA.Verify ("pure" version): return SUCCESS if the signature is valid, FAILURE otherwise
uint8_t mldsa_verify(const uint8_t *signature, const uint8_t *public_key,
                     const uint8_t *message, size_t message_byte_size,
                     const uint8_t *context, size_t context_byte_size,
                     const mldsa_parameters_t *parameters);

#endif //CT_ALGO_MLDSA_H
