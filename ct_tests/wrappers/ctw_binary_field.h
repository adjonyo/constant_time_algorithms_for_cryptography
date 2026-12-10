#ifndef CT_ALGO_CTW_BINARY_FIELD_H
#define CT_ALGO_CTW_BINARY_FIELD_H

// Wrappers used by the constant-time tests (ct_tests): they give the functions of the module binary_field
// an interface made of arrays of integers only, as the harness generator of the toolchain requires.
// An element of the field is an array of 2 words of 16 bits, a double element an array of 4 words.

#include <stdint.h>

#define CTW_BF_UNARY(f) uint8_t ctw_##f(uint16_t c[2], uint16_t a[2])
#define CTW_BF_BINARY(f) uint8_t ctw_##f(uint16_t c[2], uint16_t a[2], uint16_t b[2])
#define CTW_BF_TEST1(f) uint8_t ctw_##f(uint16_t a[2])
#define CTW_BF_TEST2(f) uint8_t ctw_##f(uint16_t a[2], uint16_t b[2])
#define CTW_BF_WIDE(f) uint8_t ctw_##f(uint16_t c[4], uint16_t a[2], uint16_t b[2])
#define CTW_BF_WIDE1(f) uint8_t ctw_##f(uint16_t c[4], uint16_t a[2])
#define CTW_BF_NARROW(f) uint8_t ctw_##f(uint16_t c[2], uint16_t a[4])
#define CTW_BF_BIT(f) uint8_t ctw_##f(uint16_t c[2], uint16_t a[2], uint8_t bit_position)
#define CTW_BF_COND(f) uint8_t ctw_##f(uint16_t c[2], uint16_t a[2], uint16_t b[2], uint8_t bit_position)
#define CTW_BF_POW(f) uint8_t ctw_##f(uint16_t c[2], uint16_t a[2], uint32_t d)

CTW_BF_TEST1(binary_field_is_zero);
CTW_BF_TEST1(binary_field_is_zero_not_constant_time);
CTW_BF_TEST2(binary_field_are_equal);
CTW_BF_TEST2(binary_field_are_equal_not_constant_time);
CTW_BF_BINARY(binary_field_and);
CTW_BF_BINARY(binary_field_add);
CTW_BF_BIT(binary_field_compute_mask);
CTW_BF_BIT(binary_field_compute_mask_inverse);
CTW_BF_COND(binary_field_conditional_assignment);
CTW_BF_COND(binary_field_conditional_assignment_not_constant_time);
CTW_BF_WIDE(binary_field_carryless_multiplication_schoolbook);
CTW_BF_WIDE(binary_field_carryless_multiplication_schoolbook_not_constant_time);
CTW_BF_WIDE(binary_field_carryless_multiplication_karatsuba);
CTW_BF_NARROW(binary_field_red);
CTW_BF_NARROW(binary_field_red_not_constant_time);
CTW_BF_BINARY(binary_field_mul);
CTW_BF_BINARY(binary_field_mul_not_constant_time);
CTW_BF_WIDE1(binary_field_carryless_squaring);
CTW_BF_WIDE1(binary_field_carryless_squaring_not_constant_time);
CTW_BF_UNARY(binary_field_sqr);
CTW_BF_UNARY(binary_field_sqr_not_constant_time);
CTW_BF_UNARY(binary_field_mul_generator);
CTW_BF_POW(binary_field_square_multiply);
CTW_BF_POW(binary_field_square_multiply_not_constant_time);
CTW_BF_UNARY(binary_field_ac_inv);
CTW_BF_UNARY(binary_field_exponentiation_inv);
CTW_BF_UNARY(binary_field_exponentiation_inv_not_constant_time);
CTW_BF_UNARY(binary_field_gcd_inv);
CTW_BF_UNARY(binary_field_gcd_inv_not_constant_time);
uint8_t ctw_binary_field_deg(uint16_t a[2]);
uint8_t ctw_binary_field_deg_not_constant_time(uint16_t a[2]);
uint8_t ctw_binary_field_ith_coefficient(uint16_t a[2], uint8_t bit_position);
uint8_t ctw_binary_field_set_mask(uint16_t c[2], uint8_t bit);

#endif //CT_ALGO_CTW_BINARY_FIELD_H
