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

// masks and selection

uint32_t utils_value_barrier_uint32_t(uint32_t a);
uint32_t utils_mask_uint32_t(uint32_t bit);
uint32_t utils_select_uint32_t(uint32_t a, uint32_t b, uint32_t bit);

// comparison of 32-bit words

int8_t utils_is_zero_uint32_t(uint32_t a);
int8_t utils_are_equal_uint32_t(uint32_t a, uint32_t b);
int8_t utils_is_less_than_uint32_t(uint32_t a, uint32_t b);

// conditional copy and swap of byte arrays

void utils_conditional_copy(uint8_t *destination, const uint8_t *source, uint16_t len, uint8_t bit);
void utils_conditional_swap(uint8_t *a, uint8_t *b, uint16_t len, uint8_t bit);

// lookup table

uint8_t utils_lookup_uint8_t(const uint8_t *table, uint16_t table_len, uint16_t secret_index);

// memory cleaning

void utils_secure_zero(void *buffer, uint16_t len);

// Variable-time counterparts
// Each function below has the same inputs and outputs as the constant-time function with the same name
// (without the suffix), and is written in the natural way. They are here to be compared, not to be used.

int8_t utils_memcmp_not_constant_time(const void *in_a, const void *in_b, uint16_t len);
uint32_t utils_mask_uint32_t_not_constant_time(uint32_t bit);
uint32_t utils_select_uint32_t_not_constant_time(uint32_t a, uint32_t b, uint32_t bit);
int8_t utils_is_zero_uint16_t_not_constant_time(uint16_t a);
int8_t utils_is_zero_uint32_t_not_constant_time(uint32_t a);
int8_t utils_are_equal_uint32_t_not_constant_time(uint32_t a, uint32_t b);
int8_t utils_is_less_than_uint32_t_not_constant_time(uint32_t a, uint32_t b);
int8_t utils_is_greater_than_uint8_t_not_constant_time(uint8_t a, uint8_t b);
int8_t utils_is_greater_than_uint16_t_not_constant_time(uint16_t a, uint16_t b);
void utils_conditional_copy_not_constant_time(uint8_t *destination, const uint8_t *source, uint16_t len, uint8_t bit);
void utils_conditional_swap_not_constant_time(uint8_t *a, uint8_t *b, uint16_t len, uint8_t bit);
uint8_t utils_lookup_uint8_t_not_constant_time(const uint8_t *table, uint16_t table_len, uint16_t secret_index);
void utils_zero_not_secure(void *buffer, uint16_t len);

// number of bytes read by the last call to utils_memcmp_not_constant_time (for the examples)
uint16_t utils_memcmp_not_constant_time_bytes_read(void);

#endif //CT_ALGO_UTILS_IS_GREATER_THAN_H
