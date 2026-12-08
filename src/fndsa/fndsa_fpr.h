#ifndef CT_ALGO_FNDSA_FPR_H
#define CT_ALGO_FNDSA_FPR_H

#include <stdint.h>

// Emulation of the IEEE-754 binary64 type ("double") with integer operations only.
//
// The signature generation of Falcon computes with floating-point numbers that depend on the secret key.
// The execution time of the native floating-point instructions is not guaranteed to be independent
// of the operands on all the processors (and some processors have no such instructions at all),
// so the library uses its own implementation, written with masks, following
// T. Pornin, "New Efficient, Constant-Time Implementations of Falcon", https://eprint.iacr.org/2019/893
//
// A value is the 64-bit pattern of the corresponding double:
//   bit 63: sign, bits 52 to 62: biased exponent, bits 0 to 51: mantissa (without its leading one).
// The rounding is the default one of IEEE-754 (to nearest, ties to even), so that the results are
// bit for bit those of a conforming hardware.
// Restrictions: infinities, NaN and subnormal numbers are not supported (a result which is too small
// becomes zero); they never occur in Falcon.

// Types

typedef uint64_t fndsa_fpr_t;

// DEFINITIONS

#define FNDSA_FPR_ZERO 0x0000000000000000ull
#define FNDSA_FPR_ONE 0x3FF0000000000000ull

// Shifts by a secret amount (the amounts come from the exponents of the operands)

// return x >> n, for 0 <= n < 64
uint64_t fndsa_fpr_shift_right(uint64_t x, uint32_t n);
uint64_t fndsa_fpr_shift_right_not_constant_time(uint64_t x, uint32_t n);
// return x << n, for 0 <= n < 64
uint64_t fndsa_fpr_shift_left(uint64_t x, uint32_t n);
uint64_t fndsa_fpr_shift_left_not_constant_time(uint64_t x, uint32_t n);
// return x >> n, for 0 <= n < 64, where the least significant bit of the result is also set
// if one of the bits that were shifted out is 1 ("sticky" bit, for the rounding)
uint64_t fndsa_fpr_shift_right_sticky(uint64_t x, uint32_t n);
uint64_t fndsa_fpr_shift_right_sticky_not_constant_time(uint64_t x, uint32_t n);
// shift x to the left until its bit 63 is 1; *shift is the number of positions (63 if x = 0)
uint64_t fndsa_fpr_normalize(uint64_t x, uint32_t *shift);
uint64_t fndsa_fpr_normalize_not_constant_time(uint64_t x, uint32_t *shift);

// Conversions

// return the double equal to i (rounded if i has more than 53 significant bits)
fndsa_fpr_t fndsa_fpr_of(int64_t i);

// return the double equal to i * 2^scale
fndsa_fpr_t fndsa_fpr_scaled(int64_t i, int32_t scale);

// round x to the nearest integer (ties to even), for |x| < 2^63
int64_t fndsa_fpr_rint(fndsa_fpr_t x);

// largest integer smaller than or equal to x, for |x| < 2^63
int64_t fndsa_fpr_floor(fndsa_fpr_t x);

// round x toward zero, for |x| < 2^63
int64_t fndsa_fpr_trunc(fndsa_fpr_t x);

// Arithmetic

fndsa_fpr_t fndsa_fpr_neg(fndsa_fpr_t x);
fndsa_fpr_t fndsa_fpr_half(fndsa_fpr_t x);
fndsa_fpr_t fndsa_fpr_double(fndsa_fpr_t x);
fndsa_fpr_t fndsa_fpr_add(fndsa_fpr_t x, fndsa_fpr_t y);
fndsa_fpr_t fndsa_fpr_sub(fndsa_fpr_t x, fndsa_fpr_t y);
fndsa_fpr_t fndsa_fpr_mul(fndsa_fpr_t x, fndsa_fpr_t y);
fndsa_fpr_t fndsa_fpr_sqr(fndsa_fpr_t x);
// y must not be zero
fndsa_fpr_t fndsa_fpr_div(fndsa_fpr_t x, fndsa_fpr_t y);
// x must not be negative
fndsa_fpr_t fndsa_fpr_sqrt(fndsa_fpr_t x);

// Comparison

// return 1 if x < y, 0 otherwise
uint8_t fndsa_fpr_is_less_than(fndsa_fpr_t x, fndsa_fpr_t y);

// Variable-time counterparts: same results, bit for bit, written with branches, variable shifts and early exits.
// NOT CONSTANT TIME: see the comment of each function in fndsa_fpr.c. (fndsa_fpr_neg has no counterpart: flipping
// the sign bit is naturally constant time.)

fndsa_fpr_t fndsa_fpr_of_not_constant_time(int64_t i);
fndsa_fpr_t fndsa_fpr_scaled_not_constant_time(int64_t i, int32_t scale);
int64_t fndsa_fpr_rint_not_constant_time(fndsa_fpr_t x);
int64_t fndsa_fpr_floor_not_constant_time(fndsa_fpr_t x);
int64_t fndsa_fpr_trunc_not_constant_time(fndsa_fpr_t x);
fndsa_fpr_t fndsa_fpr_half_not_constant_time(fndsa_fpr_t x);
fndsa_fpr_t fndsa_fpr_double_not_constant_time(fndsa_fpr_t x);
fndsa_fpr_t fndsa_fpr_add_not_constant_time(fndsa_fpr_t x, fndsa_fpr_t y);
fndsa_fpr_t fndsa_fpr_sub_not_constant_time(fndsa_fpr_t x, fndsa_fpr_t y);
fndsa_fpr_t fndsa_fpr_mul_not_constant_time(fndsa_fpr_t x, fndsa_fpr_t y);
fndsa_fpr_t fndsa_fpr_sqr_not_constant_time(fndsa_fpr_t x);
fndsa_fpr_t fndsa_fpr_div_not_constant_time(fndsa_fpr_t x, fndsa_fpr_t y);
fndsa_fpr_t fndsa_fpr_sqrt_not_constant_time(fndsa_fpr_t x);
uint8_t fndsa_fpr_is_less_than_not_constant_time(fndsa_fpr_t x, fndsa_fpr_t y);

#endif //CT_ALGO_FNDSA_FPR_H
