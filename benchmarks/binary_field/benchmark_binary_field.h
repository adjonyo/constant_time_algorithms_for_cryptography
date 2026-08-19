// =============================================
// ==    Classification: TII CONFIDENTIAL     ==
// =============================================

#ifndef CONSTANT_TIME_ALGORITHMS_FOR_CRYPTOGRAPHY_BENCHMARK_BINARY_FIELD_H
#define CONSTANT_TIME_ALGORITHMS_FOR_CRYPTOGRAPHY_BENCHMARK_BINARY_FIELD_H

#include "../../src/binary_field/binary_field.h"

// DEFINITIONS

#define TESTRUN_TIME_IN_SECONDS 1

// Print functions benchmark

int8_t benchmark_binary_field_print_element();

int8_t benchmark_binary_field_print_double_element();

int8_t benchmark_binary_field_print_element_binary();

int8_t benchmark_binary_field_print_double_element_binary();

// Initialization functions benchmark

int8_t benchmark_binary_field_double_set_from_hex_string();
int8_t benchmark_binary_field_set_from_hex_string();

int8_t benchmark_binary_field_set_to_zero();

int8_t benchmark_binary_field_set_to_one();

int8_t benchmark_binary_field_set_to_all_ones();

int8_t benchmark_binary_field_set_word_to_all_ones();

int8_t benchmark_binary_field_random_element_not_secure();

int8_t benchmark_binary_field_copy();

// Get functions benchmark

int8_t benchmark_binary_field_ith_coefficient();

// Comparison functions benchmark

int8_t benchmark_binary_field_is_zero();

int8_t benchmark_binary_field_are_equal();
int8_t benchmark_binary_field_are_equal_double();

// constant time branching benchmark
int8_t benchmark_binary_field_set_mask();
int8_t benchmark_binary_field_compute_mask();
int8_t benchmark_binary_field_compute_mask_inverse();

int8_t benchmark_binary_field_conditional_assignment();

// field operations benchmark

// c = a AND b, bitwise AND
int8_t benchmark_binary_field_and_standard();
int8_t benchmark_binary_field_and_exponential();

// c = a + b, in the field, bitwise XOR
int8_t benchmark_binary_field_add_standard();
int8_t benchmark_binary_field_add_exponential();

// c = a * b, as polynomials
int8_t benchmark_binary_field_carryless_multiplication_schoolbook_standard();
int8_t benchmark_binary_field_carryless_multiplication_schoolbook_exponential();
int8_t benchmark_binary_field_carryless_multiplication_karatsuba_standard();
int8_t benchmark_binary_field_carryless_multiplication_karatsuba_exponential();

// c = a mod irreducible polynomial
int8_t benchmark_binary_field_red_standard();
int8_t benchmark_binary_field_red_exponential();

// c = a * b, in the field
int8_t benchmark_binary_field_mul_standard();
int8_t benchmark_binary_field_mul_exponential();

// c = a^2, in the field
int8_t benchmark_binary_field_sqr_standard();
int8_t benchmark_binary_field_sqr_exponential();

//exponentiation using square and multiply method
int8_t benchmark_binary_field_square_multiply_standard();
int8_t benchmark_binary_field_square_multiply_exponential();

// c = a^-1, in the field
int8_t benchmark_binary_field_ac_inv_standard();
int8_t benchmark_binary_field_ac_inv_exponential();

//inverse with exponentiation: a^-1 = a^(2^23 - 2)
int8_t benchmark_binary_field_exponentiation_inv_standard();
int8_t benchmark_binary_field_exponentiation_inv_exponential();

//gcd inverse
int8_t benchmark_binary_field_gcd_inv_standard();
int8_t benchmark_binary_field_gcd_inv_exponential();


#endif //CONSTANT_TIME_ALGORITHMS_FOR_CRYPTOGRAPHY_BENCHMARK_BINARY_FIELD_H