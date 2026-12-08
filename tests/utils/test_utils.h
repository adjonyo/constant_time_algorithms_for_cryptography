#ifndef CT_ALGO_TEST_UTILS_IS_GREATER_THAN_H
#define CT_ALGO_TEST_UTILS_IS_GREATER_THAN_H

// byte array

int test_constant_time_memcmp_with_null_pointer();
int test_constant_time_memcmp_with_known_values_1();
int test_constant_time_memcmp_with_known_values_2();
int test_constant_time_memcmp_with_random_input();
int test_constant_time_memcmp_inequality();

// conditional assignment

int8_t test_constant_time_conditional_assignment();

// is greater than

int8_t test_utils_is_greater_than_uint8_t();
int8_t test_utils_is_greater_than_uint16_t();

// masks and selection

int8_t test_utils_mask_uint32_t();
int8_t test_utils_select_uint32_t();

// comparison of 32-bit words

int8_t test_utils_is_zero_uint32_t();
int8_t test_utils_are_equal_uint32_t();
int8_t test_utils_is_less_than_uint32_t();

// conditional copy and swap

int8_t test_utils_conditional_copy();
int8_t test_utils_conditional_swap();

// lookup table

int8_t test_utils_lookup_uint8_t();

// memory cleaning

int8_t test_utils_secure_zero();

// constant-time functions and their variable-time counterparts

int8_t test_utils_memcmp_pair();
int8_t test_utils_mask_and_select_pair();
int8_t test_utils_comparisons_pair();
int8_t test_utils_conditional_copy_and_swap_pair();
int8_t test_utils_lookup_pair();

#endif //CT_ALGO_TEST_UTILS_IS_GREATER_THAN_H
