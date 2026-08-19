// =============================================
// ==    Classification: TII CONFIDENTIAL     ==
// =============================================

#ifndef CT_ALGO_UTILS_IS_GREATER_THAN_H
#define CT_ALGO_UTILS_IS_GREATER_THAN_H

#include <stdint.h>

// byte array comparison

int8_t constant_time_memcmp(const void * in_a, const void * in_b, uint16_t len);

// conditional assignment

int8_t utils_conditional_assignment(uint8_t a, uint8_t b, uint8_t c, uint8_t j);
int8_t utils_constant_time_conditional_assignment(uint8_t a, uint8_t b, uint8_t c, uint8_t j);

// is zero

int8_t utils_is_zero_uint16_t(uint16_t a);

// is greater than

int8_t utils_is_greater_than_uint8_t(uint8_t a, uint8_t b);
int8_t utils_is_greater_than_uint16_t(uint16_t a, uint16_t b);

#endif //CT_ALGO_UTILS_IS_GREATER_THAN_H
