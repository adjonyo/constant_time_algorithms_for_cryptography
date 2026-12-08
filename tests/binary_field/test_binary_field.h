#ifndef CT_ALGO_TEST_BINARY_FIELD_H
#define CT_ALGO_TEST_BINARY_FIELD_H

#include "../../src/binary_field/binary_field.h"

int8_t test_binary_field_is_zero_correctly_returns_zero();
int8_t test_binary_field_is_zero_correctly_returns_one();
int8_t test_binary_field_are_equal_correctly_returns_zero();
int8_t test_binary_field_are_equal_correctly_returns_one();

int8_t test_binary_field_ith_coefficient();

int8_t test_compute_mask();
int8_t test_compute_mask_inverse();
int8_t test_binary_field_conditional_assignment();

int8_t test_and_is_commutative();
int8_t test_add_is_commutative();

int8_t test_mul_schoolbook_is_commutative();
int8_t test_mul_karatsuba_is_commutative();
int8_t test_mul_schoolbook_equals_karatsuba();

int8_t test_binary_field_reduction_x_to_the_power_of_m();
int8_t test_binary_field_inv();
int8_t test_mul_is_commutative();

int8_t test_binary_field_sqr_equals_mul();
int8_t test_binary_field_square_multiply();
int8_t test_binary_field_deg();
int8_t test_binary_field_gcd_inv_equals_ac_inv();


int8_t test_binary_field_comparisons_pair();
int8_t test_binary_field_conditional_assignment_pair();
int8_t test_binary_field_mul_pair();
int8_t test_binary_field_sqr_pair();
int8_t test_binary_field_square_multiply_pair();
int8_t test_binary_field_deg_pair();
int8_t test_binary_field_gcd_inv_pair();

#endif //CT_ALGO_TEST_BINARY_FIELD_H
