#ifndef CT_ALGO_EXERCISES_READING_H
#define CT_ALGO_EXERCISES_READING_H

#include <stdint.h>
#include <stddef.h>

// The functions of the chapter "Reading code" of the exercises: one file for each exercise.
// Whether each of them is constant time is the question of the exercise.

#define EX_BLOCK_BYTES 8
#define EX_RC5_ROUNDS 12
#define EX_LENGTH 1500
#define EX_WEIGHT 12
#define EX_CANDIDATES 48
#define EX_COEFFS 32
#define EX_Q 3329
#define EX_ROWS 8
#define EX_N 64

uint8_t ex_pin_check(const uint8_t *stored_pin, const uint8_t *typed_pin, uint16_t digits);
uint8_t ex_gf256_pow(uint8_t a, uint8_t e);
uint8_t ex_gf256_multiply(uint8_t a, uint8_t b);
void ex_sbox_layer(uint8_t state[EX_BLOCK_BYTES], const uint8_t round_key[EX_BLOCK_BYTES]);
uint8_t ex_scalar_is_valid(const uint8_t k[32]);
uint32_t ex_scalar_mul(const uint32_t k[8], uint32_t g);
void ex_otp_digits(uint8_t digits[6], const uint8_t truncated[4]);
void ex_rc5_encrypt(uint32_t block[2], const uint32_t s[2 * (EX_RC5_ROUNDS + 1)]);
void ex_fixed_weight_positions(uint16_t positions[EX_WEIGHT], const uint8_t seed[16]);
uint8_t ex_mac_verify(const uint8_t key[16], const uint8_t *msg, uint16_t len, const uint8_t *tag, uint16_t tag_len);
uint8_t ex_aead_open(uint8_t *plain, const uint8_t enc_key[16], const uint8_t mac_key[16],
                     const uint8_t *cipher, uint16_t len, const uint8_t tag[16]);
uint32_t ex_mac_blocks(const uint32_t key[2], const uint8_t *msg, uint16_t len);
uint16_t ex_expand_public(uint16_t a[EX_COEFFS], const uint8_t rho[16]);
void ex_kdf(uint8_t key[16], const uint8_t shared_secret[32]);
int8_t ex_toy_kem_decaps(uint8_t key[16], const uint8_t sk[32], const uint8_t ct[32]);
void ex_matrix_row_echelon(uint16_t matrix[EX_ROWS]);
uint8_t ex_norm_check(const int32_t z[EX_N], int32_t bound);
void ex_message_to_poly(int16_t poly[256], const uint8_t msg[32]);

#endif
