#ifndef CT_ALGO_HQC_H
#define CT_ALGO_HQC_H

#include <stdint.h>
#include "../sha3/sha3.h"

// HQC (Hamming Quasi-Cyclic), a code-based key encapsulation mechanism.
//
// Version implemented: HQC-1 (security level 1, formerly called HQC-128) of the
// "HQC specifications v5.1" (https://pqc-hqc.org/doc/hqc_specifications_v5.1.pdf, 2026-11-09),
// i.e. the reference implementation v5.1.0 (https://gitlab.com/pqc-hqc/hqc, tag v5.1.0, 2026-10-26).
// It is NOT compatible with the round 3 / round 4 versions (PQClean, liboqs hqc-128) nor with v5.0.0:
// the weights, the field GF(2^8), the generator matrix of the Reed-Muller code, the samplers,
// the hash functions and the key formats are different.

// DEFINITIONS

// length of the vectors: the scheme works in GF(2)[x] / (x^n - 1)
#define HQC_N 17669u
// Reed-Solomon code [n1, k] over GF(2^8), correcting HQC_DELTA errors
#define HQC_N1 46u
#define HQC_K 16u
#define HQC_DELTA 15u
// duplicated Reed-Muller code: RM(1,7) of length 128, repeated HQC_MULTIPLICITY times
#define HQC_N2 384u
#define HQC_MULTIPLICITY 3u
// length of the concatenated code, in bits
#define HQC_N1N2 17664u
// weight of the secret vectors x and y
#define HQC_OMEGA 67u
// weight of the vectors r1 and r2 of the encryption
#define HQC_OMEGA_R 76u
// weight of the vector e of the encryption
#define HQC_OMEGA_E 76u

// GF(2^8) = GF(2)[x] / (x^8 + x^4 + x^3 + x + 1), with the primitive element alpha = x + 1
#define HQC_GF256_POLYNOMIAL 0x11Bu
#define HQC_GF256_ALPHA 0x03u

#define HQC_SEED_BYTE_SIZE 32u
#define HQC_SALT_BYTE_SIZE 16u

// a vector of n bits is stored in 277 words of 64 bits (the last word contains 5 bits), or in 2209 bytes
#define HQC_VECTOR_WORD_SIZE 277u
#define HQC_VECTOR_BYTE_SIZE 2209u
// a word of the concatenated code
#define HQC_CODEWORD_WORD_SIZE 276u
#define HQC_CODEWORD_BYTE_SIZE 2208u
// number of words of scratch memory used by the Karatsuba multiplication
#define HQC_KARATSUBA_SCRATCH_WORD_SIZE (4u * HQC_VECTOR_WORD_SIZE + 64u)

// encapsulation key: seed of h (32 bytes) and s (2209 bytes)
#define HQC_PUBLIC_KEY_BYTE_SIZE (HQC_SEED_BYTE_SIZE + HQC_VECTOR_BYTE_SIZE)
// decapsulation key: the seed from which everything is derived
#define HQC_SECRET_KEY_BYTE_SIZE HQC_SEED_BYTE_SIZE
// ciphertext: u (2209 bytes), v (2208 bytes) and the salt (16 bytes)
#define HQC_CIPHERTEXT_BYTE_SIZE (HQC_VECTOR_BYTE_SIZE + HQC_CODEWORD_BYTE_SIZE + HQC_SALT_BYTE_SIZE)
#define HQC_SHARED_SECRET_BYTE_SIZE 32u

// Types

// an element of GF(2)[x] / (x^n - 1): the coefficient of x^i is the bit (i mod 64) of words[i / 64].
// the bits of index >= n are always zero
typedef struct {
    uint64_t words[HQC_VECTOR_WORD_SIZE];
} hqc_vector_t;

// Every function whose constant-time form differs from the natural way of writing it has a sibling with the
// suffix _not_constant_time: same arguments and same output, written as in a textbook or in a reference
// implementation that does not care about side channels. The siblings are there to be compared with the
// constant-time versions (in the tests and in the book): they must not be used with secret data.

// GF(2^8)

// product in GF(2^8): carryless multiplication with masks, then reduction with masks (no table)
uint8_t hqc_gf256_multiply(uint8_t a, uint8_t b);
// natural version of hqc_gf256_multiply, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_gf256_multiply_not_constant_time(uint8_t a, uint8_t b);
// a^254, which is the inverse of a if a != 0, and 0 if a = 0
uint8_t hqc_gf256_inverse(uint8_t a);
// natural version of hqc_gf256_inverse, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_gf256_inverse_not_constant_time(uint8_t a);

// GF(2)[x] / (x^n - 1)

// result[0] + 2^64 * result[1] = a * b in GF(2)[x], where a and b have degree at most 63
uint8_t hqc_carryless_multiply_word(uint64_t result[2], uint64_t a, uint64_t b);
// natural version of hqc_carryless_multiply_word, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_carryless_multiply_word_not_constant_time(uint64_t result[2], uint64_t a, uint64_t b);
// c = a + b
uint8_t hqc_vector_add(hqc_vector_t *c, const hqc_vector_t *a, const hqc_vector_t *b);
// c = a * b mod (x^n - 1), for any (dense or sparse) a and b
uint8_t hqc_vector_multiply(hqc_vector_t *c, const hqc_vector_t *a, const hqc_vector_t *b);
// natural version of hqc_vector_multiply, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_vector_multiply_not_constant_time(hqc_vector_t *c, const hqc_vector_t *a, const hqc_vector_t *b);
// read a vector of bit_size <= n bits; the other bits are set to zero
uint8_t hqc_vector_from_bytes(hqc_vector_t *a, const uint8_t *bytes, uint16_t bit_size);
// write the first byte_size bytes of a vector
uint8_t hqc_vector_to_bytes(uint8_t *bytes, const hqc_vector_t *a, uint16_t byte_size);

// Sampling

// return x mod n, for x < 2^24, without any division
uint32_t hqc_reduce_modulo_n(uint32_t x);
// natural version of hqc_reduce_modulo_n, NOT CONSTANT TIME (see hqc.c)
uint32_t hqc_reduce_modulo_n_not_constant_time(uint32_t x);
// set the bits of a whose positions are in support, without using the positions as addresses
uint8_t hqc_vector_from_support(hqc_vector_t *a, const uint32_t *support, uint16_t weight);
// natural version of hqc_vector_from_support, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_vector_from_support_not_constant_time(hqc_vector_t *a, const uint32_t *support, uint16_t weight);
// sample a uniform vector of the given weight from the output of an extendable output function,
// with rejections (used for the secret key). weight <= HQC_OMEGA_R
uint8_t hqc_sample_fixed_weight_with_rejection(hqc_vector_t *a, sha3_context_t *xof, uint16_t weight);
// natural version of hqc_sample_fixed_weight_with_rejection, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_sample_fixed_weight_with_rejection_not_constant_time(hqc_vector_t *a, sha3_context_t *xof, uint16_t weight);
// sample a vector of the given weight from 4 * weight bytes of the output of an extendable output function,
// without any rejection (used for the encryption). weight <= HQC_OMEGA_R
uint8_t hqc_sample_fixed_weight(hqc_vector_t *a, sha3_context_t *xof, uint16_t weight);
// natural version of hqc_sample_fixed_weight, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_sample_fixed_weight_not_constant_time(hqc_vector_t *a, sha3_context_t *xof, uint16_t weight);

// Reed-Solomon code

// systematic encoding: codeword = (30 bytes of redundancy, message)
uint8_t hqc_reed_solomon_encode(uint8_t codeword[HQC_N1], const uint8_t message[HQC_K]);
// natural version of hqc_reed_solomon_encode, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_reed_solomon_encode_not_constant_time(uint8_t codeword[HQC_N1], const uint8_t message[HQC_K]);
// syndromes[i] = value of the received word at alpha^(i + 1)
uint8_t hqc_reed_solomon_syndromes(uint8_t syndromes[2 * HQC_DELTA], const uint8_t received[HQC_N1]);
// natural version of hqc_reed_solomon_syndromes, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_reed_solomon_syndromes_not_constant_time(uint8_t syndromes[2 * HQC_DELTA], const uint8_t received[HQC_N1]);
// error locator polynomial, by the Berlekamp-Massey algorithm with a fixed number of iterations
uint8_t hqc_reed_solomon_error_locator(uint8_t sigma[HQC_DELTA + 1], const uint8_t syndromes[2 * HQC_DELTA]);
// natural version of hqc_reed_solomon_error_locator, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_reed_solomon_error_locator_not_constant_time(uint8_t sigma[HQC_DELTA + 1], const uint8_t syndromes[2 * HQC_DELTA]);
// correct up to HQC_DELTA errors and return the message
uint8_t hqc_reed_solomon_decode(uint8_t message[HQC_K], const uint8_t received[HQC_N1]);
// natural version of hqc_reed_solomon_decode, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_reed_solomon_decode_not_constant_time(uint8_t message[HQC_K], const uint8_t received[HQC_N1]);

// Duplicated Reed-Muller code

// each byte of the message is encoded as HQC_MULTIPLICITY copies of a word of RM(1,7)
uint8_t hqc_reed_muller_encode(hqc_vector_t *codeword, const uint8_t message[HQC_N1]);
// natural version of hqc_reed_muller_encode, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_reed_muller_encode_not_constant_time(hqc_vector_t *codeword, const uint8_t message[HQC_N1]);
// decoding by Hadamard transform
uint8_t hqc_reed_muller_decode(uint8_t message[HQC_N1], const hqc_vector_t *received);
// natural version of hqc_reed_muller_decode, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_reed_muller_decode_not_constant_time(uint8_t message[HQC_N1], const hqc_vector_t *received);

// Concatenated code

uint8_t hqc_code_encode(hqc_vector_t *codeword, const uint8_t message[HQC_K]);
// natural version of hqc_code_encode, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_code_encode_not_constant_time(hqc_vector_t *codeword, const uint8_t message[HQC_K]);
uint8_t hqc_code_decode(uint8_t message[HQC_K], const hqc_vector_t *received);
// natural version of hqc_code_decode, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_code_decode_not_constant_time(uint8_t message[HQC_K], const hqc_vector_t *received);

// Public key encryption

// deterministic key generation from a seed. The decryption key is a seed of the secret vectors x and y.
uint8_t hqc_pke_keygen(uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                       uint8_t decryption_key[HQC_SEED_BYTE_SIZE],
                       const uint8_t seed[HQC_SEED_BYTE_SIZE]);
// natural version of hqc_pke_keygen, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_pke_keygen_not_constant_time(uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                                         uint8_t decryption_key[HQC_SEED_BYTE_SIZE],
                                         const uint8_t seed[HQC_SEED_BYTE_SIZE]);
// (u, v) = (r1 + h * r2, encode(message) + truncate(s * r2 + e)), where (r2, e, r1) is derived from theta
uint8_t hqc_pke_encrypt(hqc_vector_t *u, hqc_vector_t *v,
                        const uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                        const uint8_t message[HQC_K],
                        const uint8_t theta[HQC_SEED_BYTE_SIZE]);
// natural version of hqc_pke_encrypt, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_pke_encrypt_not_constant_time(hqc_vector_t *u, hqc_vector_t *v,
                                          const uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                                          const uint8_t message[HQC_K],
                                          const uint8_t theta[HQC_SEED_BYTE_SIZE]);
// message = decode(v - truncate(u * y))
uint8_t hqc_pke_decrypt(uint8_t message[HQC_K],
                        const uint8_t decryption_key[HQC_SEED_BYTE_SIZE],
                        const hqc_vector_t *u, const hqc_vector_t *v);
// natural version of hqc_pke_decrypt, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_pke_decrypt_not_constant_time(uint8_t message[HQC_K],
                                          const uint8_t decryption_key[HQC_SEED_BYTE_SIZE],
                                          const hqc_vector_t *u, const hqc_vector_t *v);

// Key encapsulation mechanism
// The library has no random generator: the random bytes are arguments of the functions.

// seed must be 32 uniformly random bytes; the secret key is the seed itself
uint8_t hqc_kem_keygen(uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                       uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE],
                       const uint8_t seed[HQC_SEED_BYTE_SIZE]);
// natural version of hqc_kem_keygen, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_kem_keygen_not_constant_time(uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                                         uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE],
                                         const uint8_t seed[HQC_SEED_BYTE_SIZE]);
// message and salt must be uniformly random bytes
uint8_t hqc_kem_encapsulate(uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE],
                            uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE],
                            const uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                            const uint8_t message[HQC_K],
                            const uint8_t salt[HQC_SALT_BYTE_SIZE]);
// natural version of hqc_kem_encapsulate, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_kem_encapsulate_not_constant_time(uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE],
                                              uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE],
                                              const uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                                              const uint8_t message[HQC_K],
                                              const uint8_t salt[HQC_SALT_BYTE_SIZE]);
// implicit rejection: an invalid ciphertext gives a pseudorandom shared secret, and the function returns SUCCESS
uint8_t hqc_kem_decapsulate(uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE],
                            const uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE],
                            const uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE]);
// natural version of hqc_kem_decapsulate, NOT CONSTANT TIME (see hqc.c)
uint8_t hqc_kem_decapsulate_not_constant_time(uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE],
                                              const uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE],
                                              const uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE]);

#endif //CT_ALGO_HQC_H
