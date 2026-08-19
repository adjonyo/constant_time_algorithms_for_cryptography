// =============================================
// ==    Classification: TII CONFIDENTIAL     ==
// =============================================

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

#endif //CT_ALGO_TEST_UTILS_IS_GREATER_THAN_H
