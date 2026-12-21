#ifndef CT_ALGO_EXERCISES_PLATFORMS_H
#define CT_ALGO_EXERCISES_PLATFORMS_H

#include <stdint.h>

// P1
uint8_t ex_p01_compress(uint16_t x);
uint8_t ex_p01_compress_mul(uint16_t x);

// P2
uint32_t ex_p02_reduce(uint64_t secret);
uint64_t ex_p02_quotient(uint64_t secret, uint64_t divisor);

// P3
uint64_t ex_p03_mul_wide(uint32_t a, uint32_t b);
uint32_t ex_p03_mul_low(uint32_t a, uint32_t b);
uint64_t ex_p03_mul_64(uint64_t a, uint64_t b);

// P4
uint32_t ex_p04_select_ternary(uint32_t bit, uint32_t a, uint32_t b);
uint32_t ex_p04_select_mask(uint32_t bit, uint32_t a, uint32_t b);
uint32_t ex_p04_reduce_once(uint32_t x, uint32_t q);

// P5
void ex_p05_from_message(int16_t r[256], const uint8_t msg[32]);

// P6
typedef struct {
    uint32_t value[8];
} ex_p06_element_t;
uint32_t ex_p06_add_words(ex_p06_element_t *c, const ex_p06_element_t *a, const ex_p06_element_t *b);
uint32_t ex_p06_sub_words(ex_p06_element_t *c, const ex_p06_element_t *a, const ex_p06_element_t *b);
void ex_p06_conditional_copy(ex_p06_element_t *b, const ex_p06_element_t *a, uint32_t bit);
void ex_p06_sub_mod(ex_p06_element_t *c, const ex_p06_element_t *a, const ex_p06_element_t *b);
void ex_p06_sub_mod_words(uint32_t c[8], const uint32_t a[8], const uint32_t b[8]);

// P7
uint32_t ex_p07_shift_left(uint32_t x, uint32_t secret_amount);
uint32_t ex_p07_rotate_left(uint32_t x, uint32_t secret_amount);
uint32_t ex_p07_shift_left_fixed(uint32_t x, uint32_t secret_amount);

// P8
uint32_t ex_p08_dit_is_set(void);
uint32_t ex_p08_dit_enable(void);

#endif
