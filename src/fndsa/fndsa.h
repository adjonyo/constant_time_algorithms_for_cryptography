#ifndef CT_ALGO_FNDSA_H
#define CT_ALGO_FNDSA_H

#include <stddef.h>
#include <stdint.h>
#include "../sha3/sha3.h"
#include "fndsa_fpr.h"

// Falcon-512, the signature scheme being standardised as FN-DSA (FIPS 206, not published yet).
// The implementation follows the Falcon specification v1.2 (round 3 of the NIST process),
// https://falcon-sign.info/falcon.pdf, with n = 512 and q = 12289.
//
// Secret key: small polynomials f, g, F, G of Z[x] / (x^n + 1) such that f G - g F = q.
// Public key: h = g / f mod q.
// Signature of a message: a random nonce and a polynomial s2 such that (s1, s2), with s1 = c - s2 h mod q,
// is short, where c is the hash of the nonce and of the message.
//
// What is secret: f, g, F, G and everything computed from them (the basis and the Gram matrix in FFT
// representation, the LDL tree), the seed of the sampler, the centers and standard deviations given to
// the Gaussian sampler, and its samples.
// What is public: h, the nonce, c, and the signature s2 (and s1, which anyone can recompute from it).

// DEFINITIONS

#define FNDSA_LOG_DEGREE 9u
#define FNDSA_DEGREE 512u
#define FNDSA_MODULUS 12289u

#define FNDSA_PUBLIC_KEY_BYTE_SIZE 897u
#define FNDSA_SECRET_KEY_BYTE_SIZE 1281u
#define FNDSA_NONCE_BYTE_SIZE 40u
// header byte, nonce, compressed s2 padded with zeros
#define FNDSA_SIGNATURE_BYTE_SIZE 666u
#define FNDSA_COMPRESSED_S2_BYTE_SIZE (FNDSA_SIGNATURE_BYTE_SIZE - 1u - FNDSA_NONCE_BYTE_SIZE)

#define FNDSA_PUBLIC_KEY_HEADER 0x09u
#define FNDSA_SECRET_KEY_HEADER 0x59u
#define FNDSA_SIGNATURE_HEADER 0x39u

// floor(beta^2): bound on the squared norm of (s1, s2)
#define FNDSA_NORM_BOUND 34034726u

// Types

// source of the random bytes of the Gaussian sampler: SHAKE256 of a seed, or, for known-answer tests,
// an array of bytes given by the caller
typedef struct {
    sha3_context_t shake;
    // NULL when the bytes come from SHAKE256
    const uint8_t *random_bytes;
    size_t random_bytes_len;
    size_t position;
} fndsa_sampler_t;

// Arithmetic modulo q (branch-free and division-free: usable on secret values)

// return x mod q, for x < 2^28
uint16_t fndsa_mod_q_reduce(uint32_t x);
// a, b in [0, q)
uint16_t fndsa_mod_q_add(uint16_t a, uint16_t b);
uint16_t fndsa_mod_q_sub(uint16_t a, uint16_t b);
uint16_t fndsa_mod_q_mul(uint16_t a, uint16_t b);
// return a^(q-2) = 1/a mod q (0 if a = 0)
uint16_t fndsa_mod_q_inverse(uint16_t a);
// representative in [-(q-1)/2, (q-1)/2] of a in [0, q)
int16_t fndsa_mod_q_center(uint16_t a);

// variable-time counterparts: operator %, comparisons and branches, extended Euclidean algorithm. NOT CONSTANT TIME
uint16_t fndsa_mod_q_reduce_not_constant_time(uint32_t x);
uint16_t fndsa_mod_q_add_not_constant_time(uint16_t a, uint16_t b);
uint16_t fndsa_mod_q_sub_not_constant_time(uint16_t a, uint16_t b);
uint16_t fndsa_mod_q_mul_not_constant_time(uint16_t a, uint16_t b);
uint16_t fndsa_mod_q_inverse_not_constant_time(uint16_t a);
int16_t fndsa_mod_q_center_not_constant_time(uint16_t a);

// number theoretic transform of a polynomial of Z_q[x] / (x^n + 1), in place; coefficients in [0, q)
uint8_t fndsa_ntt(uint16_t a[FNDSA_DEGREE]);
uint8_t fndsa_inverse_ntt(uint16_t a[FNDSA_DEGREE]);

// Encodings

// FAILURE if the header is wrong or if a coefficient is not in [0, q)
uint8_t fndsa_decode_public_key(uint16_t h[FNDSA_DEGREE], const uint8_t public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE]);
uint8_t fndsa_encode_public_key(uint8_t public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE], const uint16_t h[FNDSA_DEGREE]);

// f and g are encoded on 6 bits per coefficient, F on 8 bits; G is not stored.
// FAILURE if the header is wrong or if a coefficient is out of range
uint8_t fndsa_decode_secret_key(int8_t f[FNDSA_DEGREE], int8_t g[FNDSA_DEGREE], int8_t F[FNDSA_DEGREE],
                                const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE]);
uint8_t fndsa_encode_secret_key(uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                                const int8_t f[FNDSA_DEGREE], const int8_t g[FNDSA_DEGREE], const int8_t F[FNDSA_DEGREE]);
// same results, with branches on the coefficients and a return at the first error. NOT CONSTANT TIME
// (when they fail, the content of the output is not specified)
uint8_t fndsa_decode_secret_key_not_constant_time(int8_t f[FNDSA_DEGREE], int8_t g[FNDSA_DEGREE], int8_t F[FNDSA_DEGREE],
                                                  const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE]);
uint8_t fndsa_encode_secret_key_not_constant_time(uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                                                  const int8_t f[FNDSA_DEGREE], const int8_t g[FNDSA_DEGREE], const int8_t F[FNDSA_DEGREE]);

// compression of s2 (public data): sign, 7 low bits, then the high bits in unary; the output is padded with zeros.
// FAILURE if a coefficient is not in [-2047, 2047] or if the encoding does not fit in output_len bytes
uint8_t fndsa_compress(uint8_t *output, size_t output_len, const int16_t s[FNDSA_DEGREE]);
// FAILURE if the encoding is not the unique valid one (including non-zero padding)
uint8_t fndsa_decompress(int16_t s[FNDSA_DEGREE], const uint8_t *input, size_t input_len);

// Hashing

// c = HashToPoint(nonce || message): coefficients in [0, q), from SHAKE256 with rejection (public data)
uint8_t fndsa_hash_to_point(uint16_t c[FNDSA_DEGREE], const uint8_t nonce[FNDSA_NONCE_BYTE_SIZE],
                            const uint8_t *message, size_t message_len);

// Verification (public data only)

// return SUCCESS if the squared norm of (s1, s2), with s1 = c - s2 h mod q, is at most FNDSA_NORM_BOUND
uint8_t fndsa_verify_point(const uint16_t h[FNDSA_DEGREE], const uint16_t c[FNDSA_DEGREE], const int16_t s2[FNDSA_DEGREE]);

// signature = header byte 0x39 || nonce (40 bytes) || compressed s2, either padded with zeros to
// FNDSA_SIGNATURE_BYTE_SIZE bytes (the format produced by fndsa_sign), or without any padding byte.
// Return SUCCESS if the signature is valid.
uint8_t fndsa_verify(const uint8_t public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE], const uint8_t *message, size_t message_len,
                     const uint8_t *signature, size_t signature_len);

// Gaussian sampler

// the random bytes of the sampler are the output of SHAKE256(seed)
uint8_t fndsa_sampler_init(fndsa_sampler_t *sampler, const uint8_t *seed, size_t seed_len);
// the random bytes of the sampler are read from the given array (which must outlive the sampler), in this order:
// 9 bytes for the base sampler (a 72-bit integer, most significant byte first), 1 byte for the sign,
// 8 bytes for the Bernoulli sampler (a 64-bit integer, most significant byte first), for each attempt.
// (The variable-time Bernoulli sampler reads only 1 to 8 of these last bytes, as the specification does.)
// When the array is exhausted, the missing bytes are read as zeros. Only meant for known-answer tests.
uint8_t fndsa_sampler_init_with_random_bytes(fndsa_sampler_t *sampler, const uint8_t *random_bytes, size_t random_bytes_len);
// sample z0 >= 0 from the half Gaussian distribution of standard deviation sigma_max = 1.8205
int32_t fndsa_sampler_base(fndsa_sampler_t *sampler);
// return 1 with probability ccs * exp(-x), for x >= 0 and 0 < ccs <= 1
uint8_t fndsa_sampler_bernoulli_exp(fndsa_sampler_t *sampler, fndsa_fpr_t x, fndsa_fpr_t ccs);
// sample an integer from the discrete Gaussian distribution of center mu and standard deviation sigma,
// given inverse_sigma = 1 / sigma, for sigma in [sigma_min, sigma_max] = [1.2778, 1.8205]
int32_t fndsa_sampler_z(fndsa_sampler_t *sampler, fndsa_fpr_t mu, fndsa_fpr_t inverse_sigma);

// Variable-time counterparts of the sampler, as in the specification. NOT CONSTANT TIME
// table search that stops at the first entry not larger than the random value: same sample from the same 9 bytes
int32_t fndsa_sampler_base_not_constant_time(fndsa_sampler_t *sampler);
// lazy comparison, byte by byte, that stops at the first difference: it reads 1 to 8 random bytes instead of 8,
// and gives the same result as fndsa_sampler_bernoulli_exp on the same bytes
uint8_t fndsa_sampler_bernoulli_exp_not_constant_time(fndsa_sampler_t *sampler, fndsa_fpr_t x, fndsa_fpr_t ccs);
// same sample as fndsa_sampler_z when the random bytes of each iteration are the same (the constant-time version
// reads 18 bytes per iteration, this one 11 to 18)
int32_t fndsa_sampler_z_not_constant_time(fndsa_sampler_t *sampler, fndsa_fpr_t mu, fndsa_fpr_t inverse_sigma);

// Signature

// G = g F / f mod q; FAILURE if f is not invertible modulo q or if G does not fit in 8 bits
uint8_t fndsa_complete_secret_key(int8_t G[FNDSA_DEGREE], const int8_t f[FNDSA_DEGREE], const int8_t g[FNDSA_DEGREE],
                                  const int8_t F[FNDSA_DEGREE]);
// same result, with divisions and early exits. NOT CONSTANT TIME
uint8_t fndsa_complete_secret_key_not_constant_time(int8_t G[FNDSA_DEGREE], const int8_t f[FNDSA_DEGREE],
                                                    const int8_t g[FNDSA_DEGREE], const int8_t F[FNDSA_DEGREE]);

// s1 = c - round(v0), s2 = -round(v1) for polynomials v0, v1 with floating-point coefficients; return SUCCESS if the
// coefficients of s1 and s2 fit in 16 bits and if the squared norm of (s1, s2) is at most FNDSA_NORM_BOUND.
// The constant-time version reveals only this bit; the other one returns at the first failure.
uint8_t fndsa_round_and_check_norm(int16_t s2[FNDSA_DEGREE], const uint16_t c[FNDSA_DEGREE],
                                   const fndsa_fpr_t v0[FNDSA_DEGREE], const fndsa_fpr_t v1[FNDSA_DEGREE]);
uint8_t fndsa_round_and_check_norm_not_constant_time(int16_t s2[FNDSA_DEGREE], const uint16_t c[FNDSA_DEGREE],
                                                     const fndsa_fpr_t v0[FNDSA_DEGREE], const fndsa_fpr_t v1[FNDSA_DEGREE]);

// Deterministic signature: the nonce (which must be random and never reused with another seed) and the seed
// of the sampler (which must be random and secret) are given by the caller, since the library has no random generator.
// The sampler draws its random bits from SHAKE256(seed), whereas the reference implementation uses a ChaCha20-based
// generator: the signatures are valid and interoperable, but not bit-identical to those of the reference implementation.
uint8_t fndsa_sign(uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                   const uint8_t *message, size_t message_len, const uint8_t nonce[FNDSA_NONCE_BYTE_SIZE],
                   const uint8_t *seed, size_t seed_len);

// same as fndsa_sign, with a sampler initialised by the caller
uint8_t fndsa_sign_with_sampler(uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                                const uint8_t *message, size_t message_len, const uint8_t nonce[FNDSA_NONCE_BYTE_SIZE],
                                fndsa_sampler_t *sampler);

// Same flow as fndsa_sign / fndsa_sign_with_sampler, calling the variable-time version of each secret-dependent step
// (key decoding, completion of G, sampler over the integers, rounding and norm test). NOT CONSTANT TIME.
// The signatures are valid but differ from those of fndsa_sign for the same seed, because the variable-time sampler
// reads fewer random bytes. With the explicit random bytes of the official signature trace, read exactly as in the
// specification, fndsa_sign_with_sampler_not_constant_time produces the official signature.
uint8_t fndsa_sign_not_constant_time(uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                                     const uint8_t *message, size_t message_len, const uint8_t nonce[FNDSA_NONCE_BYTE_SIZE],
                                     const uint8_t *seed, size_t seed_len);
uint8_t fndsa_sign_with_sampler_not_constant_time(uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE],
                                                  const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                                                  const uint8_t *message, size_t message_len,
                                                  const uint8_t nonce[FNDSA_NONCE_BYTE_SIZE], fndsa_sampler_t *sampler);

// Key generation

// Solve f G - g F = q in Z[x] / (x^n + 1) for small F and G (NTRUSolve, followed by the reduction of the solution).
// FAILURE if f or g has an even resultant with x^n + 1 (i.e. an even sum of coefficients), if the resultants are
// not coprime, or if the coefficients of the solution do not fit in [-127, 127]. NOT CONSTANT TIME.
uint8_t fndsa_solve_ntru_not_constant_time(int8_t F[FNDSA_DEGREE], int8_t G[FNDSA_DEGREE],
                                           const int8_t f[FNDSA_DEGREE], const int8_t g[FNDSA_DEGREE]);

// Deterministic key generation from a seed (which must be random and secret).
// NOT CONSTANT TIME: see fndsa_keygen.c. The keys are valid Falcon-512 keys, but they are not the ones that the
// reference implementation derives from the same seed (the sampling of f and g and the random generator differ).
// FAILURE if no key was found after a (large) number of attempts, which does not happen in practice.
uint8_t fndsa_keygen_not_constant_time(uint8_t public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE], uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                                       const uint8_t *seed, size_t seed_len);

#endif //CT_ALGO_FNDSA_H
