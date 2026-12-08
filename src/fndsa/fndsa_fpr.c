#include <main/constants.h>

#include "fndsa_fpr.h"
#include "../utils/utils.h"

// All the operands of this file are secret: there is no branch, no table and no division,
// and the shifts by a secret amount are done by a barrel shifter (fixed shifts selected by masks).
// The only variable-time candidates left are the 32 x 32 -> 64 bits multiplications of fndsa_fpr_mul,
// which are constant time on current processors.

#define FNDSA_FPR_SIGN_SHIFT 63u
#define FNDSA_FPR_EXPONENT_SHIFT 52u
#define FNDSA_FPR_EXPONENT_MASK 0x7FFu
#define FNDSA_FPR_MANTISSA_MASK 0x000FFFFFFFFFFFFFull
// the leading one of the mantissa, which is not stored
#define FNDSA_FPR_IMPLICIT_BIT 0x0010000000000000ull
#define FNDSA_FPR_ABSOLUTE_VALUE_MASK 0x7FFFFFFFFFFFFFFFull
// x = mantissa * 2^(exponent - 1075), where mantissa includes the implicit bit
#define FNDSA_FPR_EXPONENT_BIAS 1075

// Masks

// return 0xFFFFFFFFFFFFFFFF if the least significant bit of bit is 1, 0 otherwise
static uint64_t fndsa_fpr_mask(uint64_t bit) {
    // the value barrier prevents the compiler from turning a masked selection into a branch
    return 0u - (uint64_t) utils_value_barrier_uint32_t((uint32_t) bit & 1u);
}

// return 1 if x != 0, 0 otherwise
static uint64_t fndsa_fpr_is_non_zero(uint64_t x) {
    return (x | (0u - x)) >> 63u;
}

// Shifts by a secret amount

// return x >> n, for 0 <= n < 64
// Constant time: the six fixed shifts by 1, 2, 4, ..., 32 are always computed, and each one is kept or
// discarded with a mask built from one bit of n.
uint64_t fndsa_fpr_shift_right(uint64_t x, uint32_t n) {
    for (uint8_t k = 0; k < 6; ++k)
        x ^= (x ^ (x >> (1u << k))) & fndsa_fpr_mask(n >> k);
    return x;
}

// return x << n, for 0 <= n < 64
uint64_t fndsa_fpr_shift_left(uint64_t x, uint32_t n) {
    for (uint8_t k = 0; k < 6; ++k)
        x ^= (x ^ (x << (1u << k))) & fndsa_fpr_mask(n >> k);
    return x;
}

// return x >> n, for 0 <= n < 64, where the least significant bit of the result is "sticky":
// it is set to 1 if one of the bits that were shifted out is 1 (this is what the rounding needs to know)
uint64_t fndsa_fpr_shift_right_sticky(uint64_t x, uint32_t n) {
    uint64_t shifted;

    for (uint8_t k = 0; k < 6; ++k) {
        shifted = (x >> (1u << k)) | fndsa_fpr_is_non_zero(x & ((1ull << (1u << k)) - 1u));
        x ^= (x ^ shifted) & fndsa_fpr_mask(n >> k);
    }
    return x;
}

// shift x to the left until its bit 63 is 1, and return the result; *shift is the number of positions.
// if x = 0 then the result is 0 and *shift = 63
uint64_t fndsa_fpr_normalize(uint64_t x, uint32_t *shift) {
    uint64_t mask;

    *shift = 0;
    for (int8_t k = 5; k >= 0; --k) {
        // shift by 2^k if the 2^k most significant bits are all zero
        mask = fndsa_fpr_mask(1u ^ fndsa_fpr_is_non_zero(x >> (64u - (1u << k))));
        x ^= (x ^ (x << (1u << k))) & mask;
        *shift += (uint32_t) mask & (1u << k);
    }
    return x;
}

// if the value is too large for a shift (> 63) then return 63
static uint32_t fndsa_fpr_clamp_shift(uint32_t n) {
    return (n | (uint32_t) fndsa_fpr_mask(fndsa_fpr_is_non_zero(n >> 6u))) & 63u;
}

// Decomposition and construction

static uint32_t fndsa_fpr_exponent(fndsa_fpr_t x) {
    return (uint32_t) (x >> FNDSA_FPR_EXPONENT_SHIFT) & FNDSA_FPR_EXPONENT_MASK;
}

// mantissa with its implicit bit: an integer in [2^52, 2^53) (meaningless if x = 0)
static uint64_t fndsa_fpr_mantissa(fndsa_fpr_t x) {
    return (x & FNDSA_FPR_MANTISSA_MASK) | FNDSA_FPR_IMPLICIT_BIT;
}

// return (-1)^sign * m * 2^exponent rounded to the nearest double, where m = 0 or 2^54 <= m < 2^55:
// m has two more bits than a mantissa, and its least significant bit is sticky
static fndsa_fpr_t fndsa_fpr_build(uint64_t sign, int32_t exponent, uint64_t m) {
    // biased exponent, minus one: the implicit bit of the mantissa is added to it below
    uint32_t e = (uint32_t) (exponent + FNDSA_FPR_EXPONENT_BIAS + 1);
    uint64_t x, last_bit, round_bit, sticky_bit;

    // the result is too small to be represented: return zero
    m &= ~fndsa_fpr_mask(e >> 31u);
    // the exponent field of zero is zero
    e &= (uint32_t) fndsa_fpr_mask(m >> 54u);

    x = (sign << FNDSA_FPR_SIGN_SHIFT) | (((uint64_t) e << FNDSA_FPR_EXPONENT_SHIFT) + (m >> 2u));
    // round to nearest, ties to even: add one if the two dropped bits are more than one half,
    // or exactly one half when the last kept bit is 1.
    // If the mantissa overflows, the carry goes into the exponent, which is the expected result.
    last_bit = (m >> 2u) & 1u;
    round_bit = (m >> 1u) & 1u;
    sticky_bit = m & 1u;
    return x + (round_bit & (sticky_bit | last_bit));
}

// Conversions

fndsa_fpr_t fndsa_fpr_scaled(int64_t i, int32_t scale) {
    uint64_t sign = (uint64_t) i >> 63u;
    // absolute value
    uint64_t m = ((uint64_t) i ^ (0u - sign)) + sign;
    uint32_t shift;

    m = fndsa_fpr_normalize(m, &shift);
    // from 64 to 55 bits
    m = (m >> 9u) | fndsa_fpr_is_non_zero(m & 0x1FFu);
    return fndsa_fpr_build(sign, scale - (int32_t) shift + 9, m);
}

fndsa_fpr_t fndsa_fpr_of(int64_t i) {
    return fndsa_fpr_scaled(i, 0);
}

// |x| = m * 2^(-(*shift)) where m < 2^63 is returned; *shift is clamped to 63, in which case |x| < 1/2
static uint64_t fndsa_fpr_to_fixed_point(fndsa_fpr_t x, uint32_t *shift) {
    uint32_t e = fndsa_fpr_exponent(x);
    uint64_t m = ((x << 10u) | (1ull << 62u)) & FNDSA_FPR_ABSOLUTE_VALUE_MASK;

    m &= fndsa_fpr_mask(fndsa_fpr_is_non_zero(e));
    *shift = fndsa_fpr_clamp_shift((uint32_t) (FNDSA_FPR_EXPONENT_BIAS + 10) - e);
    return m;
}

int64_t fndsa_fpr_rint(fndsa_fpr_t x) {
    uint64_t sign = x >> FNDSA_FPR_SIGN_SHIFT;
    uint32_t shift;
    uint64_t m = fndsa_fpr_to_fixed_point(x, &shift);
    uint64_t dropped, last_bit, round_bit, sticky_bit;

    // a shift of 64 or more (clamped to 63) means |x| < 1/4, which is rounded to zero
    m &= ~fndsa_fpr_mask(fndsa_fpr_is_non_zero(((uint32_t) (FNDSA_FPR_EXPONENT_BIAS + 10) - fndsa_fpr_exponent(x)) >> 6u));
    // bit 63: last bit of the integer part, bit 62: first dropped bit, bits 0 to 61: other dropped bits
    dropped = fndsa_fpr_shift_left(m, 63u - shift);
    last_bit = dropped >> 63u;
    round_bit = (dropped >> 62u) & 1u;
    sticky_bit = fndsa_fpr_is_non_zero(dropped & 0x3FFFFFFFFFFFFFFFull);

    m = fndsa_fpr_shift_right(m, shift) + (round_bit & (sticky_bit | last_bit));
    return (int64_t) ((m ^ (0u - sign)) + sign);
}

int64_t fndsa_fpr_floor(fndsa_fpr_t x) {
    uint64_t sign = x >> FNDSA_FPR_SIGN_SHIFT;
    uint32_t shift;
    uint64_t m = fndsa_fpr_to_fixed_point(x, &shift);

    // two's complement, then arithmetic shift: the shift of a negative number rounds toward minus infinity.
    // The arithmetic shift is a logical shift of the complemented value.
    m = (m ^ (0u - sign)) + sign;
    sign = m >> 63u;
    m = fndsa_fpr_shift_right(m ^ (0u - sign), shift) ^ (0u - sign);
    return (int64_t) m;
}

int64_t fndsa_fpr_trunc(fndsa_fpr_t x) {
    uint64_t sign = x >> FNDSA_FPR_SIGN_SHIFT;
    uint32_t shift;
    uint64_t m = fndsa_fpr_to_fixed_point(x, &shift);

    m = fndsa_fpr_shift_right(m, shift);
    return (int64_t) ((m ^ (0u - sign)) + sign);
}

// Arithmetic

fndsa_fpr_t fndsa_fpr_neg(fndsa_fpr_t x) {
    return x ^ (1ull << FNDSA_FPR_SIGN_SHIFT);
}

// the exponent is decremented, except if x = 0
fndsa_fpr_t fndsa_fpr_half(fndsa_fpr_t x) {
    return x - (fndsa_fpr_is_non_zero(fndsa_fpr_exponent(x)) << FNDSA_FPR_EXPONENT_SHIFT);
}

// the exponent is incremented, except if x = 0
fndsa_fpr_t fndsa_fpr_double(fndsa_fpr_t x) {
    return x + (fndsa_fpr_is_non_zero(fndsa_fpr_exponent(x)) << FNDSA_FPR_EXPONENT_SHIFT);
}

fndsa_fpr_t fndsa_fpr_add(fndsa_fpr_t x, fndsa_fpr_t y) {
    uint64_t absolute_x = x & FNDSA_FPR_ABSOLUTE_VALUE_MASK, absolute_y = y & FNDSA_FPR_ABSOLUTE_VALUE_MASK;
    uint64_t swap, mask, x_mantissa, y_mantissa, subtract;
    uint32_t x_exponent, y_exponent, shift;

    // swap the operands so that |x| >= |y|; if |x| = |y|, x is the positive one (then x + (-x) = +0).
    // The comparison of the absolute values is the comparison of the bit patterns.
    swap = (absolute_x - absolute_y) >> 63u;
    swap |= (1u ^ fndsa_fpr_is_non_zero(absolute_x ^ absolute_y)) & (x >> FNDSA_FPR_SIGN_SHIFT);
    mask = fndsa_fpr_mask(swap) & (x ^ y);
    x ^= mask;
    y ^= mask;

    // mantissas with three extra bits; zero has no implicit bit
    x_exponent = fndsa_fpr_exponent(x);
    y_exponent = fndsa_fpr_exponent(y);
    x_mantissa = ((x & FNDSA_FPR_MANTISSA_MASK) | (fndsa_fpr_is_non_zero(x_exponent) << FNDSA_FPR_EXPONENT_SHIFT)) << 3u;
    y_mantissa = ((y & FNDSA_FPR_MANTISSA_MASK) | (fndsa_fpr_is_non_zero(y_exponent) << FNDSA_FPR_EXPONENT_SHIFT)) << 3u;

    // align y on the exponent of x
    y_mantissa = fndsa_fpr_shift_right_sticky(y_mantissa, fndsa_fpr_clamp_shift(x_exponent - y_exponent));

    // add if the signs are equal, subtract otherwise (the result is not negative, since |x| >= |y|)
    subtract = (x ^ y) >> FNDSA_FPR_SIGN_SHIFT;
    x_mantissa += (y_mantissa ^ (0u - subtract)) + subtract;

    // back to 55 bits
    x_mantissa = fndsa_fpr_normalize(x_mantissa, &shift);
    x_mantissa = (x_mantissa >> 9u) | fndsa_fpr_is_non_zero(x_mantissa & 0x1FFu);
    return fndsa_fpr_build(x >> FNDSA_FPR_SIGN_SHIFT,
                           (int32_t) x_exponent - FNDSA_FPR_EXPONENT_BIAS - 3 + 9 - (int32_t) shift, x_mantissa);
}

fndsa_fpr_t fndsa_fpr_sub(fndsa_fpr_t x, fndsa_fpr_t y) {
    return fndsa_fpr_add(x, fndsa_fpr_neg(y));
}

fndsa_fpr_t fndsa_fpr_mul(fndsa_fpr_t x, fndsa_fpr_t y) {
    uint32_t x_exponent = fndsa_fpr_exponent(x), y_exponent = fndsa_fpr_exponent(y);
    uint64_t x_mantissa = fndsa_fpr_mantissa(x), y_mantissa = fndsa_fpr_mantissa(y);
    uint64_t x0 = x_mantissa & 0xFFFFFFFFu, x1 = x_mantissa >> 32u;
    uint64_t y0 = y_mantissa & 0xFFFFFFFFu, y1 = y_mantissa >> 32u;
    uint64_t middle, low, high, z, is_large;

    // 106-bit product of the mantissas, in [2^104, 2^106), from four 32 x 32 -> 64 bits products
    low = x0 * y0;
    middle = x0 * y1 + x1 * y0 + (low >> 32u);
    low = (low & 0xFFFFFFFFu) | (middle << 32u);
    high = x1 * y1 + (middle >> 32u);

    // keep the bits 50 to 105, and remember in the sticky bit if a dropped bit is not zero
    z = (high << 14u) | (low >> 50u);
    // z is in [2^54, 2^56): one more shift if it is not smaller than 2^55
    is_large = z >> 55u;
    z ^= (z ^ ((z >> 1u) | (z & 1u))) & fndsa_fpr_mask(is_large);
    z |= fndsa_fpr_is_non_zero(low & ((1ull << 50u) - 1u));

    // if one of the operands is zero then the result is zero
    z &= fndsa_fpr_mask(fndsa_fpr_is_non_zero(x_exponent) & fndsa_fpr_is_non_zero(y_exponent));
    return fndsa_fpr_build((x ^ y) >> FNDSA_FPR_SIGN_SHIFT,
                           (int32_t) (x_exponent + y_exponent + (uint32_t) is_large) - 2 * FNDSA_FPR_EXPONENT_BIAS + 50, z);
}

fndsa_fpr_t fndsa_fpr_sqr(fndsa_fpr_t x) {
    return fndsa_fpr_mul(x, x);
}

fndsa_fpr_t fndsa_fpr_div(fndsa_fpr_t x, fndsa_fpr_t y) {
    uint32_t x_exponent = fndsa_fpr_exponent(x), y_exponent = fndsa_fpr_exponent(y);
    uint64_t x_mantissa = fndsa_fpr_mantissa(x), y_mantissa = fndsa_fpr_mantissa(y);
    uint64_t is_smaller, bit, quotient = 0;

    // if the mantissa of x is smaller than the one of y, double it: then the quotient is in [1, 2)
    is_smaller = (x_mantissa - y_mantissa) >> 63u;
    x_mantissa += x_mantissa & fndsa_fpr_mask(is_smaller);

    // binary long division: 55 bits of quotient, always 55 iterations
    for (uint8_t i = 0; i < 55; ++i) {
        bit = 1u ^ ((x_mantissa - y_mantissa) >> 63u);
        x_mantissa -= y_mantissa & (0u - bit);
        quotient = (quotient << 1u) | bit;
        x_mantissa <<= 1u;
    }
    // the remainder is not zero: sticky bit
    quotient |= fndsa_fpr_is_non_zero(x_mantissa);

    quotient &= fndsa_fpr_mask(fndsa_fpr_is_non_zero(x_exponent));
    return fndsa_fpr_build((x ^ y) >> FNDSA_FPR_SIGN_SHIFT,
                           (int32_t) x_exponent - (int32_t) y_exponent - 54 - (int32_t) is_smaller, quotient);
}

fndsa_fpr_t fndsa_fpr_sqrt(fndsa_fpr_t x) {
    uint32_t x_exponent = fndsa_fpr_exponent(x);
    uint64_t x_mantissa = fndsa_fpr_mantissa(x);
    // x = mantissa * 2^(exponent - 1075): the exponent of 2 is odd when the biased exponent is even
    uint32_t is_odd = (x_exponent + 1u) & 1u;
    uint64_t remainder = 0, root = 0, trial, bit;

    // make the exponent of 2 even: the mantissa is now in [2^52, 2^54)
    x_mantissa += x_mantissa & fndsa_fpr_mask(is_odd);

    // integer square root of mantissa * 2^56, in [2^54, 2^55), computed digit by digit:
    // each iteration consumes two bits of the operand and produces one bit of the root
    for (uint8_t i = 0; i < 55; ++i) {
        remainder <<= 2u;
        // the loop counter is public
        if (i < 27)
            remainder |= (x_mantissa >> (52u - 2u * i)) & 3u;
        trial = (root << 2u) | 1u;
        bit = 1u ^ ((remainder - trial) >> 63u);
        remainder -= trial & (0u - bit);
        root = (root << 1u) | bit;
    }
    root |= fndsa_fpr_is_non_zero(remainder);

    root &= fndsa_fpr_mask(fndsa_fpr_is_non_zero(x_exponent));
    // half of the (even) exponent exponent - 1075 - is_odd, minus the 28 = 56 / 2 extra bits of the root
    return fndsa_fpr_build(0, (int32_t) ((x_exponent + 1u - is_odd) >> 1u) - (FNDSA_FPR_EXPONENT_BIAS + 1) / 2 - 28, root);
}

// Comparison

uint8_t fndsa_fpr_is_less_than(fndsa_fpr_t x, fndsa_fpr_t y) {
    uint64_t x_sign = x >> FNDSA_FPR_SIGN_SHIFT, y_sign = y >> FNDSA_FPR_SIGN_SHIFT;
    // from sign and magnitude to two's complement (both zeros become 0): the order is the one of signed integers
    uint64_t a = ((x & FNDSA_FPR_ABSOLUTE_VALUE_MASK) ^ (0u - x_sign)) + x_sign;
    uint64_t b = ((y & FNDSA_FPR_ABSOLUTE_VALUE_MASK) ^ (0u - y_sign)) + y_sign;
    uint64_t difference = a - b;

    // sign of a - b, corrected when the subtraction overflows
    return (uint8_t) ((difference ^ ((a ^ b) & (difference ^ a))) >> 63u);
}

// Variable-time counterparts
//
// The functions below compute exactly the same results as the functions above (same algorithms, same rounding),
// written the way a software floating-point library is usually written: shifts by a variable amount, branches on
// the signs, on the exponents and on the special cases, loops that stop as soon as possible.

// NOT CONSTANT TIME: the shift amount n (secret: it comes from the exponents of the operands) is given to the
// shift instruction of the processor, whose duration depends on n on some processors (no barrel shifter),
// and which compilers may replace by a loop or a call on small targets.
uint64_t fndsa_fpr_shift_right_not_constant_time(uint64_t x, uint32_t n) {
    return x >> n;
}

// NOT CONSTANT TIME: same leak as fndsa_fpr_shift_right_not_constant_time (instruction timing depending on n).
uint64_t fndsa_fpr_shift_left_not_constant_time(uint64_t x, uint32_t n) {
    return x << n;
}

// NOT CONSTANT TIME: variable shift by the secret amount n, and branches on n and on the value of the bits
// that are shifted out.
uint64_t fndsa_fpr_shift_right_sticky_not_constant_time(uint64_t x, uint32_t n) {
    uint64_t dropped;

    if (n == 0)
        return x;
    dropped = x & ((1ull << n) - 1u);
    x >>= n;
    if (dropped != 0)
        x |= 1u;
    return x;
}

// NOT CONSTANT TIME: the number of iterations of the loop is the number of leading zeros of x (secret: after a
// subtraction it tells how many bits cancelled, i.e. how close the two operands were).
uint64_t fndsa_fpr_normalize_not_constant_time(uint64_t x, uint32_t *shift) {
    *shift = 0;
    if (x == 0) {
        *shift = 63;
        return 0;
    }
    while ((x >> 63u) == 0) {
        x <<= 1u;
        (*shift)++;
    }
    return x;
}

// same as fndsa_fpr_build, with branches on the special cases and on the rounding direction
static fndsa_fpr_t fndsa_fpr_build_not_constant_time(uint64_t sign, int32_t exponent, uint64_t m) {
    int32_t e = exponent + FNDSA_FPR_EXPONENT_BIAS + 1;
    uint64_t x, low;

    // zero, or too small to be represented
    if (m == 0 || e < 0)
        return sign << FNDSA_FPR_SIGN_SHIFT;
    x = (sign << FNDSA_FPR_SIGN_SHIFT) | (((uint64_t) e << FNDSA_FPR_EXPONENT_SHIFT) + (m >> 2u));
    // round to nearest, ties to even
    low = m & 7u;
    if (low == 3 || low == 6 || low == 7)
        x++;
    return x;
}

// NOT CONSTANT TIME: branches on the sign and on i = 0, and normalisation loop whose length is the number of
// leading zeros of |i| (the samples of the Gaussian sampler go through this function).
fndsa_fpr_t fndsa_fpr_scaled_not_constant_time(int64_t i, int32_t scale) {
    uint64_t sign = 0, m = (uint64_t) i;
    uint32_t shift;

    if (i == 0)
        return FNDSA_FPR_ZERO;
    if (i < 0) {
        sign = 1;
        m = 0u - m;
    }
    m = fndsa_fpr_normalize_not_constant_time(m, &shift);
    m = (m >> 9u) | ((m & 0x1FFu) != 0 ? 1u : 0u);
    return fndsa_fpr_build_not_constant_time(sign, scale - (int32_t) shift + 9, m);
}

// NOT CONSTANT TIME: see fndsa_fpr_scaled_not_constant_time.
fndsa_fpr_t fndsa_fpr_of_not_constant_time(int64_t i) {
    return fndsa_fpr_scaled_not_constant_time(i, 0);
}

// NOT CONSTANT TIME: branches on the exponent of x (early return for zero and for small values), variable shift
// by an amount derived from the exponent, branches on the rounding direction and on the sign.
int64_t fndsa_fpr_rint_not_constant_time(fndsa_fpr_t x) {
    int32_t e = (int32_t) fndsa_fpr_exponent(x);
    int32_t shift = FNDSA_FPR_EXPONENT_BIAS + 10 - e;
    uint64_t m = fndsa_fpr_mantissa(x) << 10u, dropped;

    // zero, or |x| < 1/4 (a negative shift means |x| >= 2^63, which is not supported)
    if (e == 0 || shift > 63 || shift < 0)
        return 0;
    dropped = m << (63 - shift);
    m >>= shift;
    // first dropped bit, then the other dropped bits or the parity of the result
    if (((dropped >> 62u) & 1u) != 0 && ((dropped & 0x3FFFFFFFFFFFFFFFull) != 0 || (dropped >> 63u) != 0))
        m++;
    if ((x >> FNDSA_FPR_SIGN_SHIFT) != 0)
        return -(int64_t) m;
    return (int64_t) m;
}

// NOT CONSTANT TIME: branches on the exponent, on the sign and on the fractional part of x, and variable shift.
int64_t fndsa_fpr_floor_not_constant_time(fndsa_fpr_t x) {
    int32_t e = (int32_t) fndsa_fpr_exponent(x);
    int32_t shift = FNDSA_FPR_EXPONENT_BIAS + 10 - e;
    uint64_t m = fndsa_fpr_mantissa(x) << 10u, integer_part;

    if (e == 0)
        return 0;
    if (shift > 63 || shift < 0)
        shift = 63;
    integer_part = m >> shift;
    if ((x >> FNDSA_FPR_SIGN_SHIFT) == 0)
        return (int64_t) integer_part;
    // negative number: one more if the fractional part is not zero
    if ((m & ((1ull << shift) - 1u)) != 0)
        integer_part++;
    return -(int64_t) integer_part;
}

// NOT CONSTANT TIME: branches on the exponent and on the sign of x, and variable shift.
int64_t fndsa_fpr_trunc_not_constant_time(fndsa_fpr_t x) {
    int32_t e = (int32_t) fndsa_fpr_exponent(x);
    int32_t shift = FNDSA_FPR_EXPONENT_BIAS + 10 - e;
    uint64_t m = fndsa_fpr_mantissa(x) << 10u;

    if (e == 0)
        return 0;
    if (shift > 63 || shift < 0)
        shift = 63;
    m >>= shift;
    if ((x >> FNDSA_FPR_SIGN_SHIFT) != 0)
        return -(int64_t) m;
    return (int64_t) m;
}

// NOT CONSTANT TIME: branch on x = 0.
fndsa_fpr_t fndsa_fpr_half_not_constant_time(fndsa_fpr_t x) {
    if (fndsa_fpr_exponent(x) == 0)
        return x;
    return x - (1ull << FNDSA_FPR_EXPONENT_SHIFT);
}

// NOT CONSTANT TIME: branch on x = 0.
fndsa_fpr_t fndsa_fpr_double_not_constant_time(fndsa_fpr_t x) {
    if (fndsa_fpr_exponent(x) == 0)
        return x;
    return x + (1ull << FNDSA_FPR_EXPONENT_SHIFT);
}

// NOT CONSTANT TIME: branches on the comparison of |x| and |y|, on their signs and on zero operands; variable
// shift by the difference of the exponents; normalisation loop whose length is the number of cancelled bits.
fndsa_fpr_t fndsa_fpr_add_not_constant_time(fndsa_fpr_t x, fndsa_fpr_t y) {
    uint64_t absolute_x = x & FNDSA_FPR_ABSOLUTE_VALUE_MASK, absolute_y = y & FNDSA_FPR_ABSOLUTE_VALUE_MASK;
    uint64_t x_mantissa, y_mantissa, t;
    uint32_t x_exponent, y_exponent, difference, shift;

    // |x| >= |y|; if |x| = |y|, x is the positive one
    if (absolute_x < absolute_y || (absolute_x == absolute_y && (x >> FNDSA_FPR_SIGN_SHIFT) != 0)) {
        t = x;
        x = y;
        y = t;
    }
    x_exponent = fndsa_fpr_exponent(x);
    y_exponent = fndsa_fpr_exponent(y);
    x_mantissa = (x & FNDSA_FPR_MANTISSA_MASK) << 3u;
    y_mantissa = (y & FNDSA_FPR_MANTISSA_MASK) << 3u;
    if (x_exponent != 0)
        x_mantissa |= FNDSA_FPR_IMPLICIT_BIT << 3u;
    if (y_exponent != 0)
        y_mantissa |= FNDSA_FPR_IMPLICIT_BIT << 3u;

    difference = x_exponent - y_exponent;
    if (difference > 63)
        difference = 63;
    y_mantissa = fndsa_fpr_shift_right_sticky_not_constant_time(y_mantissa, difference);

    if (((x ^ y) >> FNDSA_FPR_SIGN_SHIFT) != 0)
        x_mantissa -= y_mantissa;
    else
        x_mantissa += y_mantissa;
    if (x_mantissa == 0)
        return (x >> FNDSA_FPR_SIGN_SHIFT) << FNDSA_FPR_SIGN_SHIFT;

    x_mantissa = fndsa_fpr_normalize_not_constant_time(x_mantissa, &shift);
    x_mantissa = (x_mantissa >> 9u) | ((x_mantissa & 0x1FFu) != 0 ? 1u : 0u);
    return fndsa_fpr_build_not_constant_time(x >> FNDSA_FPR_SIGN_SHIFT,
                                             (int32_t) x_exponent - FNDSA_FPR_EXPONENT_BIAS - 3 + 9 - (int32_t) shift, x_mantissa);
}

// NOT CONSTANT TIME: see fndsa_fpr_add_not_constant_time.
fndsa_fpr_t fndsa_fpr_sub_not_constant_time(fndsa_fpr_t x, fndsa_fpr_t y) {
    return fndsa_fpr_add_not_constant_time(x, fndsa_fpr_neg(y));
}

// NOT CONSTANT TIME: early return when an operand is zero, branches on the size of the product and on the
// dropped bits (rounding).
fndsa_fpr_t fndsa_fpr_mul_not_constant_time(fndsa_fpr_t x, fndsa_fpr_t y) {
    uint32_t x_exponent = fndsa_fpr_exponent(x), y_exponent = fndsa_fpr_exponent(y);
    uint64_t x_mantissa = fndsa_fpr_mantissa(x), y_mantissa = fndsa_fpr_mantissa(y);
    uint64_t x0 = x_mantissa & 0xFFFFFFFFu, x1 = x_mantissa >> 32u;
    uint64_t y0 = y_mantissa & 0xFFFFFFFFu, y1 = y_mantissa >> 32u;
    uint64_t sign = (x ^ y) >> FNDSA_FPR_SIGN_SHIFT, middle, low, high, z;
    int32_t exponent = (int32_t) (x_exponent + y_exponent) - 2 * FNDSA_FPR_EXPONENT_BIAS + 50;

    if (x_exponent == 0 || y_exponent == 0)
        return sign << FNDSA_FPR_SIGN_SHIFT;

    low = x0 * y0;
    middle = x0 * y1 + x1 * y0 + (low >> 32u);
    low = (low & 0xFFFFFFFFu) | (middle << 32u);
    high = x1 * y1 + (middle >> 32u);

    z = (high << 14u) | (low >> 50u);
    if ((z >> 55u) != 0) {
        z = (z >> 1u) | (z & 1u);
        exponent++;
    }
    if ((low & ((1ull << 50u) - 1u)) != 0)
        z |= 1u;
    return fndsa_fpr_build_not_constant_time(sign, exponent, z);
}

// NOT CONSTANT TIME: see fndsa_fpr_mul_not_constant_time.
fndsa_fpr_t fndsa_fpr_sqr_not_constant_time(fndsa_fpr_t x) {
    return fndsa_fpr_mul_not_constant_time(x, x);
}

// NOT CONSTANT TIME: early return when x = 0, one branch per bit of the quotient, and the long division stops as
// soon as the remainder is zero: the number of iterations reveals how many bits the exact quotient has.
fndsa_fpr_t fndsa_fpr_div_not_constant_time(fndsa_fpr_t x, fndsa_fpr_t y) {
    uint32_t x_exponent = fndsa_fpr_exponent(x), y_exponent = fndsa_fpr_exponent(y);
    uint64_t x_mantissa = fndsa_fpr_mantissa(x), y_mantissa = fndsa_fpr_mantissa(y);
    uint64_t sign = (x ^ y) >> FNDSA_FPR_SIGN_SHIFT, quotient = 0;
    int32_t exponent = (int32_t) x_exponent - (int32_t) y_exponent - 54;

    if (x_exponent == 0)
        return sign << FNDSA_FPR_SIGN_SHIFT;
    if (x_mantissa < y_mantissa) {
        x_mantissa <<= 1u;
        exponent--;
    }
    for (uint8_t i = 0; i < 55; ++i) {
        quotient <<= 1u;
        if (x_mantissa >= y_mantissa) {
            x_mantissa -= y_mantissa;
            quotient |= 1u;
        }
        x_mantissa <<= 1u;
        // exact division: the remaining bits of the quotient are zero
        if (x_mantissa == 0) {
            quotient <<= 54u - i;
            break;
        }
    }
    if (x_mantissa != 0)
        quotient |= 1u;
    return fndsa_fpr_build_not_constant_time(sign, exponent, quotient);
}

// NOT CONSTANT TIME: early return when x = 0, branch on the parity of the exponent, and one branch per bit of
// the root (the pattern of taken branches is the root itself).
fndsa_fpr_t fndsa_fpr_sqrt_not_constant_time(fndsa_fpr_t x) {
    uint32_t x_exponent = fndsa_fpr_exponent(x);
    uint64_t x_mantissa = fndsa_fpr_mantissa(x);
    uint64_t remainder = 0, root = 0, trial;

    if (x_exponent == 0)
        return FNDSA_FPR_ZERO;
    // make the exponent of 2 even
    if ((x_exponent & 1u) == 0) {
        x_mantissa <<= 1u;
        x_exponent--;
    }
    for (uint8_t i = 0; i < 55; ++i) {
        remainder <<= 2u;
        if (i < 27)
            remainder |= (x_mantissa >> (52u - 2u * i)) & 3u;
        trial = (root << 2u) | 1u;
        root <<= 1u;
        if (remainder >= trial) {
            remainder -= trial;
            root |= 1u;
        }
    }
    if (remainder != 0)
        root |= 1u;
    return fndsa_fpr_build_not_constant_time(0, (int32_t) ((x_exponent + 1u) >> 1u) - (FNDSA_FPR_EXPONENT_BIAS + 1) / 2 - 28, root);
}

// NOT CONSTANT TIME: branches on the signs of x and y and on zero operands.
uint8_t fndsa_fpr_is_less_than_not_constant_time(fndsa_fpr_t x, fndsa_fpr_t y) {
    uint64_t absolute_x = x & FNDSA_FPR_ABSOLUTE_VALUE_MASK, absolute_y = y & FNDSA_FPR_ABSOLUTE_VALUE_MASK;
    uint64_t x_sign = x >> FNDSA_FPR_SIGN_SHIFT, y_sign = y >> FNDSA_FPR_SIGN_SHIFT;

    // the two zeros are equal
    if (absolute_x == 0 && absolute_y == 0)
        return 0;
    if (x_sign != y_sign)
        return (uint8_t) x_sign;
    if (x_sign != 0)
        return absolute_x > absolute_y;
    return absolute_x < absolute_y;
}
