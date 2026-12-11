#ifndef CT_ALGO_SQISIGN_INTERNAL_H
#define CT_ALGO_SQISIGN_INTERNAL_H

#include <stdint.h>
#include "sqisign.h"

// Internal functions and constants shared by the files of the module

// p, and the Montgomery representation of 1
extern const sqisign_fp_t sqisign_fp_modulus;
extern const sqisign_fp_t sqisign_fp_one;

// c = a + b, as integers of 352 bits, the carry is returned
uint32_t sqisign_fp_add_words(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b);
// c = a - b, as integers of 352 bits, the borrow is returned
uint32_t sqisign_fp_sub_words(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b);
// return 1 if a < b, as integers of 352 bits (variable time)
uint8_t sqisign_fp_words_are_less_than_not_constant_time(const sqisign_fp_t *a, const sqisign_fp_t *b);

// counter of the data-dependent operations of the variable-time functions (see sqisign.h)// a = a / 2, as integers of 352 bits
void sqisign_fp_shift_right(sqisign_fp_t *a);

extern uint32_t sqisign_operation_count;

#endif //CT_ALGO_SQISIGN_INTERNAL_H
