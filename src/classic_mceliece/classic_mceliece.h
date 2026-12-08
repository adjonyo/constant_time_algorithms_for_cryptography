#ifndef CT_ALGO_CLASSIC_MCELIECE_H
#define CT_ALGO_CLASSIC_MCELIECE_H

#include <stdint.h>

// Classic McEliece, parameter set mceliece348864 (NIST round-4 / ISO submission, version of 2022-10-23).
// The names FieldOrdering, Irreducible, MatGen, FixedWeight, Encode, Decode, SeededKeyGen, Encap and Decap
// used in the comments are the names of the algorithms of the specification.

// DEFINITIONS

// m: the field is GF(2^m) = GF(2)[z] / (z^12 + z^3 + 1)
#define CLASSIC_MCELIECE_M 12u
// q = 2^m: size of the field
#define CLASSIC_MCELIECE_Q 4096u
// n: length of the code
#define CLASSIC_MCELIECE_N 3488u
// t: degree of the Goppa polynomial, and number of errors which are corrected
#define CLASSIC_MCELIECE_T 64u
#define CLASSIC_MCELIECE_FIELD_MASK 0x0FFFu

// the public key is the matrix T, of m*t = 768 rows and n - m*t = 2720 columns, stored row by row
#define CLASSIC_MCELIECE_PUBLIC_KEY_ROWS (CLASSIC_MCELIECE_M * CLASSIC_MCELIECE_T)
#define CLASSIC_MCELIECE_PUBLIC_KEY_ROW_BYTE_SIZE ((CLASSIC_MCELIECE_N - CLASSIC_MCELIECE_PUBLIC_KEY_ROWS) / 8u)
#define CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE (CLASSIC_MCELIECE_PUBLIC_KEY_ROWS * CLASSIC_MCELIECE_PUBLIC_KEY_ROW_BYTE_SIZE)

#define CLASSIC_MCELIECE_SEED_BYTE_SIZE 32u
// the t coefficients g_0, ..., g_(t-1) of the monic Goppa polynomial, two bytes each
#define CLASSIC_MCELIECE_GOPPA_POLYNOMIAL_BYTE_SIZE (2u * CLASSIC_MCELIECE_T)
// (2m - 1) * 2^(m-1) control bits of the Benes network
#define CLASSIC_MCELIECE_BENES_LAYERS (2u * CLASSIC_MCELIECE_M - 1u)
#define CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE (CLASSIC_MCELIECE_BENES_LAYERS * CLASSIC_MCELIECE_Q / 16u)
// a vector of n bits: the error vector e, or the string s used by the implicit rejection
#define CLASSIC_MCELIECE_ERROR_BYTE_SIZE (CLASSIC_MCELIECE_N / 8u)

// secret key = delta (32 bytes) | pivots (8 bytes) | g (128 bytes) | control bits (5888 bytes) | s (436 bytes)
#define CLASSIC_MCELIECE_SECRET_KEY_PIVOTS_OFFSET CLASSIC_MCELIECE_SEED_BYTE_SIZE
#define CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET (CLASSIC_MCELIECE_SECRET_KEY_PIVOTS_OFFSET + 8u)
#define CLASSIC_MCELIECE_SECRET_KEY_CONTROL_BITS_OFFSET (CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET + CLASSIC_MCELIECE_GOPPA_POLYNOMIAL_BYTE_SIZE)
#define CLASSIC_MCELIECE_SECRET_KEY_S_OFFSET (CLASSIC_MCELIECE_SECRET_KEY_CONTROL_BITS_OFFSET + CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE)
#define CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE (CLASSIC_MCELIECE_SECRET_KEY_S_OFFSET + CLASSIC_MCELIECE_ERROR_BYTE_SIZE)

#define CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE (CLASSIC_MCELIECE_PUBLIC_KEY_ROWS / 8u)
#define CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE 32u

// random bytes consumed by the parts of the key generation: 16 bits per coefficient, 32 bits per field element
#define CLASSIC_MCELIECE_IRREDUCIBLE_RANDOM_BYTE_SIZE (2u * CLASSIC_MCELIECE_T)
#define CLASSIC_MCELIECE_FIELD_ORDERING_RANDOM_BYTE_SIZE (4u * CLASSIC_MCELIECE_Q)
// random bytes consumed by one attempt of FixedWeight: tau = 2t integers of 16 bits
#define CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE (4u * CLASSIC_MCELIECE_T)

// Types

// an element of GF(2^12): the bit i is the coefficient of z^i
typedef uint16_t classic_mceliece_gf_t;

// Arithmetic in GF(2^12)

classic_mceliece_gf_t classic_mceliece_gf_multiply(classic_mceliece_gf_t a, classic_mceliece_gf_t b);
classic_mceliece_gf_t classic_mceliece_gf_square(classic_mceliece_gf_t a);
// return a^(-1), and 0 if a = 0
classic_mceliece_gf_t classic_mceliece_gf_inverse(classic_mceliece_gf_t a);

// Polynomials over GF(2^12)

// out = a * b in GF(2^12)[y] / (y^64 + y^3 + y + z); out may be a or b
uint8_t classic_mceliece_extension_multiply(classic_mceliece_gf_t out[CLASSIC_MCELIECE_T],
                                            const classic_mceliece_gf_t a[CLASSIC_MCELIECE_T],
                                            const classic_mceliece_gf_t b[CLASSIC_MCELIECE_T]);

// return f(a), where f = f[0] + f[1] y + ... + f[t] y^t, with Horner's rule
classic_mceliece_gf_t classic_mceliece_polynomial_evaluate(const classic_mceliece_gf_t f[CLASSIC_MCELIECE_T + 1],
                                                          classic_mceliece_gf_t a);

// Sorting and permutations

// sort len integers in increasing order with a sorting network (Batcher's merge exchange):
// the sequence of compared positions depends only on len
uint8_t classic_mceliece_sort(uint64_t *values, uint16_t len);

// control bits of the Benes network which computes the permutation pi of {0, ..., 4095}
uint8_t classic_mceliece_control_bits(uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE],
                                      const uint16_t pi[CLASSIC_MCELIECE_Q]);

// apply the Benes network to an array of 4096 values:
// if the control bits are the ones of pi then the new values[i] is the old values[pi[i]]
uint8_t classic_mceliece_apply_control_bits(uint16_t values[CLASSIC_MCELIECE_Q],
                                            const uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE]);

// support (alpha_0, ..., alpha_(n-1)) of the Goppa code, from the control bits stored in the secret key
uint8_t classic_mceliece_support(classic_mceliece_gf_t alpha[CLASSIC_MCELIECE_N],
                                 const uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE]);

// Parts of the key generation

// Irreducible: g_0, ..., g_(t-1) such that y^t + g_(t-1) y^(t-1) + ... + g_0 is the minimal polynomial of
// the element beta of GF(2^12)[y] / (y^64 + y^3 + y + z) defined by the random bytes.
// return FAILURE if this polynomial is not of degree t
uint8_t classic_mceliece_irreducible(classic_mceliece_gf_t g[CLASSIC_MCELIECE_T],
                                     const uint8_t random_bytes[CLASSIC_MCELIECE_IRREDUCIBLE_RANDOM_BYTE_SIZE]);

// FieldOrdering: permutation pi which sorts the q integers of 32 bits defined by the random bytes.
// return FAILURE if two of these integers are equal
uint8_t classic_mceliece_field_ordering(uint16_t pi[CLASSIC_MCELIECE_Q],
                                        const uint8_t random_bytes[CLASSIC_MCELIECE_FIELD_ORDERING_RANDOM_BYTE_SIZE]);

// MatGen: public key T such that (I | T) is the systematic form of the parity check matrix of the Goppa code
// defined by g and by the support alpha_i = bit reversal of pi[i].
// return FAILURE if the parity check matrix has no systematic form
uint8_t classic_mceliece_matrix_generation(uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                           const classic_mceliece_gf_t g[CLASSIC_MCELIECE_T],
                                           const uint16_t pi[CLASSIC_MCELIECE_Q]);

// Parts of the encapsulation and of the decapsulation

// FixedWeight, one attempt: vector e of n bits and weight t.
// return FAILURE if the random bytes are rejected: the caller has to try again with new random bytes
uint8_t classic_mceliece_fixed_weight(uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                      const uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE]);

// Encode: syndrome = (I | T) e
uint8_t classic_mceliece_encode(uint8_t syndrome[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                const uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                const uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE]);

// Berlekamp-Massey: locator = y^t * C(1/y), where C is the connection polynomial of the 2t syndromes
uint8_t classic_mceliece_berlekamp_massey(classic_mceliece_gf_t locator[CLASSIC_MCELIECE_T + 1],
                                          const classic_mceliece_gf_t syndromes[2 * CLASSIC_MCELIECE_T]);

// Decode: vector e of weight t such that (I | T) e = syndrome, from the Goppa polynomial and the control bits.
// return 1 if such a vector was found and 0 otherwise: this bit is SECRET, the caller must not branch on it
uint8_t classic_mceliece_decode(uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                const uint8_t syndrome[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                const uint8_t goppa_polynomial[CLASSIC_MCELIECE_GOPPA_POLYNOMIAL_BYTE_SIZE],
                                const uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE]);

// Key encapsulation mechanism

// SeededKeyGen: key pair defined by the seed delta
uint8_t classic_mceliece_keygen(uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE],
                                const uint8_t seed[CLASSIC_MCELIECE_SEED_BYTE_SIZE]);

// Encap, one attempt.
// return FAILURE if the random bytes are rejected by FixedWeight: the caller has to try again with new random bytes
uint8_t classic_mceliece_encapsulate(uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                     uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE],
                                     const uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                     const uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE]);

// Decap, with implicit rejection
uint8_t classic_mceliece_decapsulate(uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE],
                                     const uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                     const uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE]);

// Variable-time versions
//
// Same inputs and same outputs as the functions of the same name without the suffix, written in the natural
// way: branches, early exits and memory addresses depend on secret data. They are provided to be compared
// with the constant-time versions, and must not be used on secrets. The comment of each one, in the .c
// file, says what leaks and how.

classic_mceliece_gf_t classic_mceliece_gf_multiply_not_constant_time(classic_mceliece_gf_t a, classic_mceliece_gf_t b);
classic_mceliece_gf_t classic_mceliece_gf_inverse_not_constant_time(classic_mceliece_gf_t a);
uint8_t classic_mceliece_sort_not_constant_time(uint64_t *values, uint16_t len);
uint8_t classic_mceliece_control_bits_not_constant_time(uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE],
                                                        const uint16_t pi[CLASSIC_MCELIECE_Q]);
uint8_t classic_mceliece_apply_control_bits_not_constant_time(uint16_t values[CLASSIC_MCELIECE_Q],
                                                              const uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE]);
uint8_t classic_mceliece_support_not_constant_time(classic_mceliece_gf_t alpha[CLASSIC_MCELIECE_N],
                                                   const uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE]);
// when it returns FAILURE, g is not written
uint8_t classic_mceliece_irreducible_not_constant_time(classic_mceliece_gf_t g[CLASSIC_MCELIECE_T],
                                                       const uint8_t random_bytes[CLASSIC_MCELIECE_IRREDUCIBLE_RANDOM_BYTE_SIZE]);
// when it returns FAILURE, pi is only partially written
uint8_t classic_mceliece_field_ordering_not_constant_time(uint16_t pi[CLASSIC_MCELIECE_Q],
                                                          const uint8_t random_bytes[CLASSIC_MCELIECE_FIELD_ORDERING_RANDOM_BYTE_SIZE]);
uint8_t classic_mceliece_matrix_generation_not_constant_time(uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                                             const classic_mceliece_gf_t g[CLASSIC_MCELIECE_T],
                                                             const uint16_t pi[CLASSIC_MCELIECE_Q]);
uint8_t classic_mceliece_fixed_weight_not_constant_time(uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                                        const uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE]);
uint8_t classic_mceliece_encode_not_constant_time(uint8_t syndrome[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                                  const uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                                  const uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE]);
uint8_t classic_mceliece_berlekamp_massey_not_constant_time(classic_mceliece_gf_t locator[CLASSIC_MCELIECE_T + 1],
                                                            const classic_mceliece_gf_t syndromes[2 * CLASSIC_MCELIECE_T]);
uint8_t classic_mceliece_decode_not_constant_time(uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                                  const uint8_t syndrome[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                                  const uint8_t goppa_polynomial[CLASSIC_MCELIECE_GOPPA_POLYNOMIAL_BYTE_SIZE],
                                                  const uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE]);
uint8_t classic_mceliece_keygen_not_constant_time(uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                                  uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE],
                                                  const uint8_t seed[CLASSIC_MCELIECE_SEED_BYTE_SIZE]);
uint8_t classic_mceliece_encapsulate_not_constant_time(uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                                       uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE],
                                                       const uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                                       const uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE]);
uint8_t classic_mceliece_decapsulate_not_constant_time(uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE],
                                                       const uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                                       const uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE]);

#endif //CT_ALGO_CLASSIC_MCELIECE_H
