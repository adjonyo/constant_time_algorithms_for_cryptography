#ifndef CT_ALGO_EXERCISES_COMPILER_EXPLORER_H
#define CT_ALGO_EXERCISES_COMPILER_EXPLORER_H

#include <stdint.h>

// G1
uint8_t ex_g01_tags_equal(const uint8_t *expected_tag, const uint8_t *received_tag, uint32_t len);
uint8_t ex_g01_tags_equal_accumulate(const uint8_t *expected_tag, const uint8_t *received_tag, uint32_t len);

// G2
uint8_t ex_g02_round(uint8_t state, uint8_t round_key);
uint8_t ex_g02_round_scan(uint8_t state, uint8_t round_key);

// G3
uint32_t ex_g03_otp(uint32_t secret_code);
uint32_t ex_g03_mod(uint32_t secret_code, uint32_t modulus);

// G4
uint32_t ex_g04_select_branch(uint32_t bit, uint32_t a, uint32_t b);
uint32_t ex_g04_select_ternary(uint32_t bit, uint32_t a, uint32_t b);
uint32_t ex_g04_select_mask(uint32_t bit, uint32_t a, uint32_t b);
uint32_t ex_g04_select_multiply(uint32_t bit, uint32_t a, uint32_t b);
uint32_t ex_g04_less_than(uint32_t a, uint32_t b);
uint32_t ex_g04_less_than_mask(uint32_t a, uint32_t b);

// G5
int32_t ex_g05_abs(int32_t x);
uint32_t ex_g05_max(uint32_t a, uint32_t b);
void ex_g05_conditional_add(uint32_t *counter, uint32_t delta, uint32_t bit);

// G6
uint32_t ex_g06_derive(const uint8_t *master_key, const uint8_t *nonce);
uint32_t ex_g06_derive_wiped(const uint8_t *master_key, const uint8_t *nonce);
int ex_g06_tags_differ(const uint8_t *a, const uint8_t *b);
uint64_t ex_g06_mod64(uint64_t secret, uint64_t modulus);

// G7
void ex_g07_decode(int16_t r[256], const uint8_t msg[32]);
void ex_g07_decode_barrier(int16_t r[256], const uint8_t msg[32]);

#endif
