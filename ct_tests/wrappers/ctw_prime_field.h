#ifndef CT_ALGO_CTW_PRIME_FIELD_H
#define CT_ALGO_CTW_PRIME_FIELD_H

// Wrappers used by the constant-time tests (ct_tests) for the module prime_field.
// An element is an array of 8 words of 32 bits.

#include <stdint.h>

#define CTW_PF_BINARY(f) uint8_t ctw_##f(uint32_t c[8], uint32_t a[8], uint32_t b[8])
#define CTW_PF_UNARY(f) uint8_t ctw_##f(uint32_t c[8], uint32_t a[8])
#define CTW_PF_TEST1(f) uint8_t ctw_##f(uint32_t a[8])
#define CTW_PF_TEST2(f) uint8_t ctw_##f(uint32_t a[8], uint32_t b[8])
#define CTW_PF_COND(f) uint8_t ctw_##f(uint32_t a[8], uint32_t b[8], uint32_t bit)

uint32_t ctw_prime_field_add_words(uint32_t c[8], uint32_t a[8], uint32_t b[8]);
uint32_t ctw_prime_field_sub_words(uint32_t c[8], uint32_t a[8], uint32_t b[8]);
CTW_PF_COND(prime_field_conditional_copy);
CTW_PF_COND(prime_field_conditional_copy_not_constant_time);
CTW_PF_COND(prime_field_conditional_swap);
CTW_PF_COND(prime_field_conditional_swap_not_constant_time);
CTW_PF_TEST1(prime_field_is_zero);
CTW_PF_TEST1(prime_field_is_zero_not_constant_time);
CTW_PF_TEST2(prime_field_are_equal);
CTW_PF_TEST2(prime_field_are_equal_not_constant_time);
CTW_PF_TEST2(prime_field_is_less_than_not_constant_time);
uint8_t ctw_prime_field_from_bytes(uint32_t a[8], uint8_t bytes[32]);
uint8_t ctw_prime_field_to_bytes(uint8_t bytes[32], uint32_t a[8]);
CTW_PF_BINARY(prime_field_p256_add);
CTW_PF_BINARY(prime_field_p256_add_not_constant_time);
CTW_PF_BINARY(prime_field_p256_sub);
CTW_PF_BINARY(prime_field_p256_sub_not_constant_time);
CTW_PF_BINARY(prime_field_p256_montgomery_mul);
CTW_PF_BINARY(prime_field_p256_montgomery_mul_not_constant_time);
CTW_PF_BINARY(prime_field_p256_mul);
CTW_PF_BINARY(prime_field_p256_mul_not_constant_time);
CTW_PF_UNARY(prime_field_p256_to_montgomery);
CTW_PF_UNARY(prime_field_p256_from_montgomery);
CTW_PF_UNARY(prime_field_p256_inv);
CTW_PF_BINARY(prime_field_25519_add);
CTW_PF_BINARY(prime_field_25519_add_not_constant_time);
CTW_PF_BINARY(prime_field_25519_sub);
CTW_PF_BINARY(prime_field_25519_sub_not_constant_time);
CTW_PF_BINARY(prime_field_25519_mul);
CTW_PF_BINARY(prime_field_25519_mul_not_constant_time);
CTW_PF_UNARY(prime_field_25519_reduce);
CTW_PF_UNARY(prime_field_25519_reduce_not_constant_time);
CTW_PF_UNARY(prime_field_25519_inv);
CTW_PF_BINARY(prime_field_25519_pow);
CTW_PF_BINARY(prime_field_25519_pow_not_constant_time);

CTW_PF_BINARY(prime_field_gcd);
CTW_PF_BINARY(prime_field_gcd_not_constant_time);
CTW_PF_UNARY(prime_field_divsteps_inv);
CTW_PF_UNARY(prime_field_divsteps_inv_not_constant_time);
CTW_PF_UNARY(prime_field_jump_divsteps_inv);
CTW_PF_UNARY(prime_field_jump_divsteps_inv_not_constant_time);
CTW_PF_UNARY(prime_field_p256_divsteps_inv);
CTW_PF_UNARY(prime_field_p256_divsteps_inv_not_constant_time);
CTW_PF_UNARY(prime_field_25519_divsteps_inv);
CTW_PF_UNARY(prime_field_25519_divsteps_inv_not_constant_time);

CTW_PF_COND(prime_field_conditional_copy_blinded);
CTW_PF_COND(prime_field_conditional_swap_blinded);

#endif //CT_ALGO_CTW_PRIME_FIELD_H
