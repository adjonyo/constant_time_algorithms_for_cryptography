#ifndef CT_ALGO_EXERCISES_ALGORITHMS_H
#define CT_ALGO_EXERCISES_ALGORITHMS_H

#include <stdint.h>

// The functions of the chapter "The algorithms of the book" of the exercises.
// For each exercise the file aNN_<name>_reference.c holds the natural, variable-time implementation
// (f_not_constant_time), which is the specification, and the file aNN_<name>.c holds the function f
// which the reader rewrites in constant time. As distributed, f only calls its reference.

// A1: comparison of two big-endian integers of len bytes: -1 if a < b, 0 if a = b, 1 if a > b
int8_t ex_bytes_compare(const uint8_t *a, const uint8_t *b, uint16_t len);
int8_t ex_bytes_compare_not_constant_time(const uint8_t *a, const uint8_t *b, uint16_t len);

// A3: product in GF(2^8) = GF(2)[x] / (x^8 + x^4 + x^3 + x + 1)
uint8_t ex_gf256_mul(uint8_t a, uint8_t b);
uint8_t ex_gf256_mul_not_constant_time(uint8_t a, uint8_t b);

// A5: (a + b) mod p for p = 2^61 - 1 and a, b in [0, p)
#define EX_P61 ((1ull << 61) - 1ull)
uint64_t ex_mod_add61(uint64_t a, uint64_t b);
uint64_t ex_mod_add61_not_constant_time(uint64_t a, uint64_t b);

// A8: row echelon form of a binary matrix of EX_MATRIX_ROWS rows and 16 columns
// (one uint16_t for each row, the leftmost column in the most significant bit)
#define EX_MATRIX_ROWS 8
void ex_row_echelon(uint16_t matrix[EX_MATRIX_ROWS]);
void ex_row_echelon_not_constant_time(uint16_t matrix[EX_MATRIX_ROWS]);

// A10: x mod q for q = 12289 and x < 2^28
#define EX_Q12289 12289u
uint16_t ex_reduce12289(uint32_t x);
uint16_t ex_reduce12289_not_constant_time(uint32_t x);

// A12: authenticated decryption (encrypt-then-MAC with the toy primitives of common/toy.h).
// Returns 1 and writes the plaintext if the tag is valid; returns 0 and fills plain with zeros otherwise.
uint8_t ex_aead_decrypt(uint8_t *plain, const uint8_t enc_key[16], const uint8_t mac_key[16],
                        const uint8_t *cipher, uint16_t len, const uint8_t tag[16]);
uint8_t ex_aead_decrypt_not_constant_time(uint8_t *plain, const uint8_t enc_key[16], const uint8_t mac_key[16],
                                          const uint8_t *cipher, uint16_t len, const uint8_t tag[16]);

// A14: decapsulation of the toy key encapsulation mechanism of the chapter "Reading code", with implicit rejection:
// key = H(m || c1) if the ciphertext is valid, H(z || c1) otherwise. Nothing else is returned.
void ex_kem_decaps(uint8_t key[16], const uint8_t sk[32], const uint8_t ct[32]);
void ex_kem_decaps_not_constant_time(uint8_t key[16], const uint8_t sk[32], const uint8_t ct[32]);

// A15: round(2^5 * x / q) mod 2^5 for q = 7681 and x in [0, q)
#define EX_Q7681 7681u
uint8_t ex_compress5(uint16_t x);
uint8_t ex_compress5_not_constant_time(uint16_t x);

// A18: 1 if a coefficient of z has an absolute value >= bound, 0 otherwise;
// the coefficients are in (-2^20, 2^20) and 0 < bound <= 2^20
#define EX_NORM_N 64
uint8_t ex_norm_exceeds(const int32_t z[EX_NORM_N], int32_t bound);
uint8_t ex_norm_exceeds_not_constant_time(const int32_t z[EX_NORM_N], int32_t bound);

// A25: sorts eight values in increasing order
void ex_sort8(uint16_t values[8]);
void ex_sort8_not_constant_time(uint16_t values[8]);

#endif
