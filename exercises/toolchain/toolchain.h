#ifndef CT_ALGO_EXERCISES_TOOLCHAIN_H
#define CT_ALGO_EXERCISES_TOOLCHAIN_H

#include <stdint.h>

// The functions which are specific to the chapter "The toolchain" of the exercises
// (the other targets of this chapter are the functions of reading/ and of algorithms/).

#define EX_SIGN_N 8
#define EX_SIGN_BOUND 896
uint8_t ex_sign_with_aborts(int32_t z[EX_SIGN_N], const int8_t s[EX_SIGN_N], const uint8_t seed[16], int32_t challenge);
void ex_iterated_hash(uint8_t out[16], const uint8_t key[16], uint32_t iterations);
uint8_t ex_lookup_then_branch(const uint8_t key[16]);
uint8_t ex_tag_equal(const uint8_t *a, const uint8_t *b, uint16_t len);
uint8_t ex_count_nonzero(const uint8_t *in, uint16_t len);

#endif
