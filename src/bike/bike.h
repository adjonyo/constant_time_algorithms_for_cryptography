#ifndef CT_ALGO_BIKE_H
#define CT_ALGO_BIKE_H

#include <stdint.h>
#include "../sha3/sha3.h"

// BIKE, round-4 specification (version 5.1), security level 1.
// The secret key is a pair (h0, h1) of sparse polynomials of GF(2)[x] / (x^r - 1),
// the public key is h = h1 * h0^-1, and a ciphertext hides an error (e0, e1) of weight t
// in c0 = e0 + e1 * h. The decapsulation recovers the error from the syndrome
// c0 * h0 = e0 * h0 + e1 * h1 with the Black-Gray-Flip decoder.

// DEFINITIONS

// r: size, in bits, of a block (h0, h1, h, e0, e1 and c0 are polynomials of degree < r)
#define BIKE_BLOCK_BIT_SIZE 12323u
#define BIKE_BLOCK_BYTE_SIZE ((BIKE_BLOCK_BIT_SIZE + 7u) / 8u)
#define BIKE_BLOCK_WORD_SIZE ((BIKE_BLOCK_BIT_SIZE + 63u) / 64u)
// d = w / 2: weight of h0 and of h1
#define BIKE_BLOCK_WEIGHT 71u
// t: weight of the error (e0, e1)
#define BIKE_ERROR_WEIGHT 134u
// l: size of the message, of sigma and of the shared secret
#define BIKE_MESSAGE_BYTE_SIZE 32u
#define BIKE_SEED_BYTE_SIZE 32u
#define BIKE_SHARED_SECRET_BYTE_SIZE 32u

// parameters of the Black-Gray-Flip decoder
#define BIKE_DECODER_ITERATIONS 5u
// tau: the gray positions are the ones whose counter is in [threshold - tau, threshold)
#define BIKE_DECODER_GRAY_GAP 3u
// threshold of the two masked iterations: (d + 1) / 2 + 1
#define BIKE_DECODER_MASKED_THRESHOLD ((BIKE_BLOCK_WEIGHT + 1u) / 2u + 1u)
// threshold(S) = max(floor(0.0069722 * S + 13.530), 36), where S is the weight of the syndrome
#define BIKE_DECODER_THRESHOLD_MINIMUM 36u

// public key: h
#define BIKE_PUBLIC_KEY_BYTE_SIZE BIKE_BLOCK_BYTE_SIZE
// secret key, in the format of the reference implementations:
// positions of the nonzero coefficients of h0, then of h1 (d 32-bit little-endian integers each),
// h0, h1, h (r bits each, as BIKE_BLOCK_BYTE_SIZE bytes), sigma
#define BIKE_SECRET_KEY_BYTE_SIZE (2u * 4u * BIKE_BLOCK_WEIGHT + 3u * BIKE_BLOCK_BYTE_SIZE + BIKE_MESSAGE_BYTE_SIZE)
// ciphertext: c0 (r bits), c1 (l bits)
#define BIKE_CIPHERTEXT_BYTE_SIZE (BIKE_BLOCK_BYTE_SIZE + BIKE_MESSAGE_BYTE_SIZE)

// Types

// an element of GF(2)[x] / (x^r - 1):
// the coefficient of x^i is the bit (i mod 64) of the word (i / 64); the bits of index >= r are zero
typedef struct {
    uint64_t words[BIKE_BLOCK_WORD_SIZE];
} bike_polynomial_t;

// Arithmetic in GF(2)[x] / (x^r - 1)

// the coefficient of x^i is the bit (i mod 8) of the byte (i / 8); the bits of index >= r are ignored
uint8_t bike_polynomial_from_bytes(bike_polynomial_t *a, const uint8_t bytes[BIKE_BLOCK_BYTE_SIZE]);
uint8_t bike_polynomial_to_bytes(uint8_t bytes[BIKE_BLOCK_BYTE_SIZE], const bike_polynomial_t *a);

// c = a + b
uint8_t bike_polynomial_add(bike_polynomial_t *c, const bike_polynomial_t *a, const bike_polynomial_t *b);

// product = a * b in GF(2)[x]: product[0] holds the coefficients of x^0..x^63, product[1] the ones of x^64..x^126
uint8_t bike_word_multiply(uint64_t product[2], uint64_t a, uint64_t b);

// same as bike_word_multiply, with a branch on each bit of b
uint8_t bike_word_multiply_not_constant_time(uint64_t product[2], uint64_t a, uint64_t b);

// c = a * b mod (x^r - 1)
uint8_t bike_polynomial_multiply(bike_polynomial_t *c, const bike_polynomial_t *a, const bike_polynomial_t *b);

// same as bike_polynomial_multiply, with one addition of a shifted copy of b per nonzero coefficient of a
uint8_t bike_polynomial_multiply_not_constant_time(bike_polynomial_t *c, const bike_polynomial_t *a,
                                                   const bike_polynomial_t *b);

// c = a^(2^k) mod (x^r - 1); k is public
uint8_t bike_polynomial_k_square(bike_polynomial_t *c, const bike_polynomial_t *a, uint16_t k);

// c = a^-1 mod (x^r - 1), for a of odd weight (other than r)
uint8_t bike_polynomial_invert(bike_polynomial_t *c, const bike_polynomial_t *a);

// same as bike_polynomial_invert, with the extended Euclidean algorithm; return FAILURE if a is not invertible
uint8_t bike_polynomial_invert_not_constant_time(bike_polynomial_t *c, const bike_polynomial_t *a);

// return the number of nonzero coefficients of a
uint32_t bike_polynomial_weight(const bike_polynomial_t *a);

// same as bike_polynomial_weight, with one loop iteration per nonzero coefficient
uint32_t bike_polynomial_weight_not_constant_time(const bike_polynomial_t *a);

// Sampling of words of fixed weight

// Algorithm 3 of the specification (WSHAKE256-PRF), without the initialisation of SHAKE256:
// write weight distinct indices of [0, length) from 4 * weight bytes squeezed from prf
uint8_t bike_sample_indices(uint32_t *indices, uint16_t weight, uint32_t length, sha3_context_t *prf);

// same as bike_sample_indices, with an early exit in the search of duplicates and a branch
uint8_t bike_sample_indices_not_constant_time(uint32_t *indices, uint16_t weight, uint32_t length,
                                              sha3_context_t *prf);

// a = sum of x^(indices[j] - offset), over the indices such that offset <= indices[j] < offset + r
uint8_t bike_polynomial_set_bits(bike_polynomial_t *a, const uint32_t *indices, uint16_t indices_len, uint32_t offset);

// same as bike_polynomial_set_bits, writing each bit directly at its position
uint8_t bike_polynomial_set_bits_not_constant_time(bike_polynomial_t *a, const uint32_t *indices,
                                                   uint16_t indices_len, uint32_t offset);

// Hash functions

// (e0, e1) = H(message): the error of weight t
uint8_t bike_hash_h(bike_polynomial_t *e0, bike_polynomial_t *e1, const uint8_t message[BIKE_MESSAGE_BYTE_SIZE]);

// same as bike_hash_h, with the variable-time sampler and the direct writing of the bits
uint8_t bike_hash_h_not_constant_time(bike_polynomial_t *e0, bike_polynomial_t *e1,
                                      const uint8_t message[BIKE_MESSAGE_BYTE_SIZE]);

// output = L(e0, e1)
uint8_t bike_hash_l(uint8_t output[BIKE_MESSAGE_BYTE_SIZE], const bike_polynomial_t *e0, const bike_polynomial_t *e1);

// shared_secret = K(message, ciphertext)
uint8_t bike_hash_k(uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE],
                    const uint8_t message[BIKE_MESSAGE_BYTE_SIZE],
                    const uint8_t ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE]);

// Decoder

// return max(floor(0.0069722 * syndrome_weight + 13.530), 36), for syndrome_weight < 2^14, without any division
uint32_t bike_decoder_threshold(uint32_t syndrome_weight);

// same as bike_decoder_threshold, but using the division operator and a branch
uint32_t bike_decoder_threshold_not_constant_time(uint32_t syndrome_weight);

// The counter of the position j is the number of indices k such that the coefficient of x^(j + k mod r)
// of the syndrome is nonzero (number of unsatisfied parity checks).
// The coefficient of x^j of flags is 1 if and only if the counter of j is >= threshold (threshold < 128).
uint8_t bike_decoder_counters_at_least(bike_polynomial_t *flags, const bike_polynomial_t *syndrome,
                                       const uint32_t indices[BIKE_BLOCK_WEIGHT], uint32_t threshold);

// same as bike_decoder_counters_at_least, one position at a time, reading the syndrome at the secret positions
uint8_t bike_decoder_counters_at_least_not_constant_time(bike_polynomial_t *flags, const bike_polynomial_t *syndrome,
                                                         const uint32_t indices[BIKE_BLOCK_WEIGHT],
                                                         uint32_t threshold);

// Black-Gray-Flip decoder: find (e0, e1) such that e0 * h0 + e1 * h1 = syndrome.
// If the decoder fails, then (e0, e1) = (0, 0).
uint8_t bike_decode(bike_polynomial_t *e0, bike_polynomial_t *e1, const bike_polynomial_t *syndrome,
                    const bike_polynomial_t *h0, const bike_polynomial_t *h1,
                    const uint32_t h0_indices[BIKE_BLOCK_WEIGHT], const uint32_t h1_indices[BIKE_BLOCK_WEIGHT]);

// same as bike_decode, with integer counters, flips applied one by one and an exit as soon as the syndrome is zero
uint8_t bike_decode_not_constant_time(bike_polynomial_t *e0, bike_polynomial_t *e1, const bike_polynomial_t *syndrome,
                                      const bike_polynomial_t *h0, const bike_polynomial_t *h1,
                                      const uint32_t h0_indices[BIKE_BLOCK_WEIGHT],
                                      const uint32_t h1_indices[BIKE_BLOCK_WEIGHT]);

// Key encapsulation mechanism

// (h0, h1) is derived from seed, and sigma is the value returned by the decapsulation of an invalid ciphertext
uint8_t bike_keygen(uint8_t public_key[BIKE_PUBLIC_KEY_BYTE_SIZE], uint8_t secret_key[BIKE_SECRET_KEY_BYTE_SIZE],
                    const uint8_t seed[BIKE_SEED_BYTE_SIZE], const uint8_t sigma[BIKE_MESSAGE_BYTE_SIZE]);

// message is the random value m of the specification
uint8_t bike_encapsulate(uint8_t ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE],
                         uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE],
                         const uint8_t public_key[BIKE_PUBLIC_KEY_BYTE_SIZE],
                         const uint8_t message[BIKE_MESSAGE_BYTE_SIZE]);

uint8_t bike_decapsulate(uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE],
                         const uint8_t ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE],
                         const uint8_t secret_key[BIKE_SECRET_KEY_BYTE_SIZE]);

// Variable-time key encapsulation mechanism: same outputs, built on the _not_constant_time functions,
// the decapsulation ending with memcmp and a branch

uint8_t bike_keygen_not_constant_time(uint8_t public_key[BIKE_PUBLIC_KEY_BYTE_SIZE],
                                      uint8_t secret_key[BIKE_SECRET_KEY_BYTE_SIZE],
                                      const uint8_t seed[BIKE_SEED_BYTE_SIZE],
                                      const uint8_t sigma[BIKE_MESSAGE_BYTE_SIZE]);

uint8_t bike_encapsulate_not_constant_time(uint8_t ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE],
                                           uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE],
                                           const uint8_t public_key[BIKE_PUBLIC_KEY_BYTE_SIZE],
                                           const uint8_t message[BIKE_MESSAGE_BYTE_SIZE]);

uint8_t bike_decapsulate_not_constant_time(uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE],
                                           const uint8_t ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE],
                                           const uint8_t secret_key[BIKE_SECRET_KEY_BYTE_SIZE]);

#endif //CT_ALGO_BIKE_H
