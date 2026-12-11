#include <stdio.h>
#include <main/constants.h>

#include "../utils/utils.h"
#include "sqisign.h"
#include "sqisign_internal.h"

// GF(p) for the prime of SQIsign at NIST security level 1, p = 3 * 2^324 - 1 (326 bits).
// The elements are kept in Montgomery representation with R = 2^352, as integers in [0, p).
// Written from the specification of SQIsign (version 3.0, section 4.2); the inverse, the Legendre symbol and
// the square root are derived from the exponentiation a^((p - 3) / 4), as the specification prescribes.

// p
const sqisign_fp_t sqisign_fp_modulus = {
        {0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu,
         0xffffffffu, 0xffffffffu, 0x0000002fu}
};

// R mod p = Montgomery representation of 1
const sqisign_fp_t sqisign_fp_one = {
        {0x05555555u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
         0x00000000u, 0x00000000u, 0x00000010u}
};

// R^2 mod p
static const sqisign_fp_t sqisign_fp_r_squared = {
        {0x71c71c71u, 0x5571c71cu, 0x55555555u, 0x55555555u, 0x55555555u, 0x55555555u, 0x55555555u, 0x55555555u,
         0x55555555u, 0x55555555u, 0x00000025u}
};

// -p^(-1) mod 2^32
#define SQISIGN_FP_MINUS_INVERSE_OF_MODULUS 0x00000001u

uint32_t sqisign_operation_count = 0;

uint32_t sqisign_not_constant_time_operation_count(void) {
    return sqisign_operation_count;
}

// Print functions

// print the integer in [0, p) represented by a
void sqisign_fp_print(const sqisign_fp_t *a) {
    sqisign_fp_t plain;

    sqisign_fp_from_montgomery(&plain, a);
    printf("0x");
    for (int8_t i = SQISIGN_FP_NUMBER_OF_WORDS - 1; i >= 0; --i)
        printf("%08x", plain.value[i]);
}

// Integers of 352 bits

// c = a + b, the carry is returned
uint32_t sqisign_fp_add_words(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b) {
    uint64_t accumulator = 0;

    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i) {
        accumulator += (uint64_t) a->value[i] + b->value[i];
        c->value[i] = (uint32_t) accumulator;
        accumulator >>= 32u;
    }
    return (uint32_t) accumulator;
}

// c = a - b, the borrow is returned
uint32_t sqisign_fp_sub_words(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b) {
    uint64_t accumulator;
    uint32_t borrow = 0;

    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i) {
        accumulator = (uint64_t) a->value[i] - b->value[i] - borrow;
        c->value[i] = (uint32_t) accumulator;
        borrow = (uint32_t) (accumulator >> 63u);
    }
    return borrow;
}

// Conditional operations and comparisons

// if bit != 0 then b = a
uint8_t sqisign_fp_conditional_copy(sqisign_fp_t *b, const sqisign_fp_t *a, uint32_t bit) {
    uint32_t mask = utils_mask_uint32_t(bit);

    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i)
        b->value[i] ^= mask & (a->value[i] ^ b->value[i]);
    return SUCCESS;
}

// if bit != 0 then (a, b) = (b, a)
uint8_t sqisign_fp_conditional_swap(sqisign_fp_t *a, sqisign_fp_t *b, uint32_t bit) {
    uint32_t mask = utils_mask_uint32_t(bit);
    uint32_t tmp;

    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i) {
        tmp = mask & (a->value[i] ^ b->value[i]);
        a->value[i] ^= tmp;
        b->value[i] ^= tmp;
    }
    return SUCCESS;
}

// return 1 if a = 0, 0 otherwise
uint8_t sqisign_fp_is_zero(const sqisign_fp_t *a) {
    uint32_t accumulator = 0;

    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i)
        accumulator |= a->value[i];
    return (uint8_t) (0x1u ^ ((accumulator | (0u - accumulator)) >> 31u));
}

// return 1 if a = b, 0 otherwise
uint8_t sqisign_fp_are_equal(const sqisign_fp_t *a, const sqisign_fp_t *b) {
    uint32_t accumulator = 0;

    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i)
        accumulator |= a->value[i] ^ b->value[i];
    return (uint8_t) (0x1u ^ ((accumulator | (0u - accumulator)) >> 31u));
}

// Arithmetic

// c = a + b mod p
uint8_t sqisign_fp_add(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b) {
    sqisign_fp_t sum, sum_minus_p;
    uint32_t borrow;

    // a + b < 2p < 2^352: the addition does not overflow
    sqisign_fp_add_words(&sum, a, b);
    borrow = sqisign_fp_sub_words(&sum_minus_p, &sum, &sqisign_fp_modulus);
    // sum >= p if and only if the subtraction did not borrow
    sqisign_fp_conditional_copy(&sum, &sum_minus_p, 0x1u ^ borrow);
    *c = sum;
    return SUCCESS;
}

// c = a - b mod p
uint8_t sqisign_fp_sub(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b) {
    sqisign_fp_t difference, difference_plus_p;
    uint32_t borrow;

    borrow = sqisign_fp_sub_words(&difference, a, b);
    sqisign_fp_add_words(&difference_plus_p, &difference, &sqisign_fp_modulus);
    // a < b if and only if the subtraction borrowed
    sqisign_fp_conditional_copy(&difference, &difference_plus_p, borrow);
    *c = difference;
    return SUCCESS;
}

// c = -a mod p
uint8_t sqisign_fp_neg(sqisign_fp_t *c, const sqisign_fp_t *a) {
    const sqisign_fp_t zero = {{0}};

    // 0 - a borrows unless a = 0: the result is p - a, or 0
    return sqisign_fp_sub(c, &zero, a);
}

// c = a * b * 2^(-352) mod p
// Coarsely Integrated Operand Scanning (CIOS) Montgomery multiplication
uint8_t sqisign_fp_mul(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b) {
    uint32_t t[SQISIGN_FP_NUMBER_OF_WORDS + 2] = {0};
    sqisign_fp_t result, result_minus_p;
    uint64_t accumulator;
    uint32_t carry, m, borrow;

    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i) {
        // t = t + a * b[i]
        carry = 0;
        for (uint8_t j = 0; j < SQISIGN_FP_NUMBER_OF_WORDS; ++j) {
            accumulator = (uint64_t) a->value[j] * b->value[i] + t[j] + carry;
            t[j] = (uint32_t) accumulator;
            carry = (uint32_t) (accumulator >> 32u);
        }
        accumulator = (uint64_t) t[SQISIGN_FP_NUMBER_OF_WORDS] + carry;
        t[SQISIGN_FP_NUMBER_OF_WORDS] = (uint32_t) accumulator;
        t[SQISIGN_FP_NUMBER_OF_WORDS + 1] = (uint32_t) (accumulator >> 32u);

        // t = (t + m * p) / 2^32, where m is chosen so that the division is exact
        m = t[0] * SQISIGN_FP_MINUS_INVERSE_OF_MODULUS;
        accumulator = (uint64_t) m * sqisign_fp_modulus.value[0] + t[0];
        carry = (uint32_t) (accumulator >> 32u);
        for (uint8_t j = 1; j < SQISIGN_FP_NUMBER_OF_WORDS; ++j) {
            accumulator = (uint64_t) m * sqisign_fp_modulus.value[j] + t[j] + carry;
            t[j - 1] = (uint32_t) accumulator;
            carry = (uint32_t) (accumulator >> 32u);
        }
        accumulator = (uint64_t) t[SQISIGN_FP_NUMBER_OF_WORDS] + carry;
        t[SQISIGN_FP_NUMBER_OF_WORDS - 1] = (uint32_t) accumulator;
        t[SQISIGN_FP_NUMBER_OF_WORDS] = t[SQISIGN_FP_NUMBER_OF_WORDS + 1] + (uint32_t) (accumulator >> 32u);
    }

    // t < 2p: final conditional subtraction
    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i)
        result.value[i] = t[i];
    borrow = sqisign_fp_sub_words(&result_minus_p, &result, &sqisign_fp_modulus);
    sqisign_fp_conditional_copy(&result, &result_minus_p, t[SQISIGN_FP_NUMBER_OF_WORDS] | (0x1u ^ borrow));
    *c = result;
    return SUCCESS;
}

// c = a^2
uint8_t sqisign_fp_sqr(sqisign_fp_t *c, const sqisign_fp_t *a) {
    return sqisign_fp_mul(c, a, a);
}

// c = a * 2^352 mod p
uint8_t sqisign_fp_to_montgomery(sqisign_fp_t *c, const sqisign_fp_t *a) {
    return sqisign_fp_mul(c, a, &sqisign_fp_r_squared);
}

// c = a * 2^(-352) mod p
uint8_t sqisign_fp_from_montgomery(sqisign_fp_t *c, const sqisign_fp_t *a) {
    const sqisign_fp_t one = {{1}};

    return sqisign_fp_mul(c, a, &one);
}

// c = small
uint8_t sqisign_fp_set_small(sqisign_fp_t *c, uint32_t small) {
    sqisign_fp_t plain = {{0}};

    plain.value[0] = small;
    return sqisign_fp_to_montgomery(c, &plain);
}

// Encoding

// canonical encoding: the integer in [0, p), least significant byte first
uint8_t sqisign_fp_encode(uint8_t bytes[SQISIGN_FP_BYTE_SIZE], const sqisign_fp_t *a) {
    sqisign_fp_t plain;

    sqisign_fp_from_montgomery(&plain, a);
    for (uint8_t i = 0; i < SQISIGN_FP_BYTE_SIZE; ++i)
        bytes[i] = (uint8_t) (plain.value[i / 4] >> (8u * (i % 4)));
    return SUCCESS;
}

// return 1 if the bytes encode an integer smaller than p, which is written in a; return 0 otherwise, and a = 0.
// The comparison with p is a subtraction, and the result is cleared with a mask: no branch on the value
uint8_t sqisign_fp_decode(sqisign_fp_t *a, const uint8_t bytes[SQISIGN_FP_BYTE_SIZE]) {
    sqisign_fp_t plain = {{0}}, tmp;
    uint32_t is_canonical, mask;

    for (uint8_t i = 0; i < SQISIGN_FP_BYTE_SIZE; ++i)
        plain.value[i / 4] |= (uint32_t) bytes[i] << (8u * (i % 4));
    is_canonical = sqisign_fp_sub_words(&tmp, &plain, &sqisign_fp_modulus);
    mask = utils_mask_uint32_t(is_canonical);
    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i)
        plain.value[i] &= mask;
    sqisign_fp_to_montgomery(a, &plain);
    return (uint8_t) is_canonical;
}

// Exponentiations with a public exponent
// The exponents are constants of the parameter set: the sequence of squarings and multiplications is fixed.

// c = a^(2^n - 1), for a public n >= 1
static void sqisign_fp_pow_all_ones(sqisign_fp_t *c, const sqisign_fp_t *a, uint16_t n) {
    sqisign_fp_t result = *a, tmp;
    uint16_t length = 1;
    int8_t top = 15;

    // invariant: result = a^(2^length - 1), where length is made of the bits of n read so far
    while (!((n >> top) & 0x1u))
        --top;
    for (int8_t i = (int8_t) (top - 1); i >= 0; --i) {
        // a^(2^(2 length) - 1) = (a^(2^length - 1))^(2^length) * a^(2^length - 1)
        tmp = result;
        for (uint16_t j = 0; j < length; ++j)
            sqisign_fp_sqr(&tmp, &tmp);
        sqisign_fp_mul(&result, &tmp, &result);
        length = (uint16_t) (2 * length);
        if ((n >> i) & 0x1u) {
            // a^(2^(length + 1) - 1) = (a^(2^length - 1))^2 * a
            sqisign_fp_sqr(&result, &result);
            sqisign_fp_mul(&result, &result, a);
            ++length;
        }
    }
    *c = result;
}

// c = a^((p - 3) / 4) = a^(3 * 2^322 - 1) = (a^(2^322 - 1))^3 * a^2
uint8_t sqisign_fp_exp3div4(sqisign_fp_t *c, const sqisign_fp_t *a) {
    sqisign_fp_t y, y_cubed, a_squared;

    sqisign_fp_pow_all_ones(&y, a, SQISIGN_TORSION_EVEN_POWER - 2);
    sqisign_fp_sqr(&y_cubed, &y);
    sqisign_fp_mul(&y_cubed, &y_cubed, &y);
    sqisign_fp_sqr(&a_squared, a);
    sqisign_fp_mul(c, &y_cubed, &a_squared);
    return SUCCESS;
}

// c = a^(-1) = a^(p - 2) = (a^((p - 3) / 4))^4 * a (the inverse of 0 is 0)
uint8_t sqisign_fp_inv(sqisign_fp_t *c, const sqisign_fp_t *a) {
    sqisign_fp_t h;

    sqisign_fp_exp3div4(&h, a);
    sqisign_fp_sqr(&h, &h);
    sqisign_fp_sqr(&h, &h);
    sqisign_fp_mul(c, &h, a);
    return SUCCESS;
}

// Legendre symbol: a^((p - 1) / 2) = (a^((p - 3) / 4))^2 * a is 1 for a nonzero square, -1 for a non-square.
// return 1 if a is a square (0 included), 0 otherwise
uint8_t sqisign_fp_is_square(const sqisign_fp_t *a) {
    sqisign_fp_t h;

    sqisign_fp_exp3div4(&h, a);
    sqisign_fp_sqr(&h, &h);
    sqisign_fp_mul(&h, &h, a);
    return sqisign_fp_are_equal(&h, &sqisign_fp_one) | sqisign_fp_is_zero(a);
}

// c = a^((p + 1) / 4) = a^((p - 3) / 4) * a: a square root of a when a is a square (p = 3 mod 4)
uint8_t sqisign_fp_sqrt(sqisign_fp_t *c, const sqisign_fp_t *a) {
    sqisign_fp_t h;

    sqisign_fp_exp3div4(&h, a);
    sqisign_fp_mul(c, &h, a);
    return SUCCESS;
}

// Variable-time counterparts

// return 1 if a < b, as integers
// NOT CONSTANT TIME: the comparison starts from the most significant word and stops at the first difference.
uint8_t sqisign_fp_words_are_less_than_not_constant_time(const sqisign_fp_t *a, const sqisign_fp_t *b) {
    for (int8_t i = SQISIGN_FP_NUMBER_OF_WORDS - 1; i >= 0; --i) {
        if (a->value[i] < b->value[i])
            return 1;
        if (a->value[i] > b->value[i])
            return 0;
    }
    return 0;
}

// a = a / 2, as integers
void sqisign_fp_shift_right(sqisign_fp_t *a) {
    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS - 1; ++i)
        a->value[i] = (a->value[i] >> 1u) | (a->value[i + 1] << 31u);
    a->value[SQISIGN_FP_NUMBER_OF_WORDS - 1] >>= 1u;
}

// NOT CONSTANT TIME: branch on the secret bit.
uint8_t sqisign_fp_conditional_copy_not_constant_time(sqisign_fp_t *b, const sqisign_fp_t *a, uint32_t bit) {
    if (bit)
        *b = *a;
    return SUCCESS;
}

// NOT CONSTANT TIME: branch on the secret bit.
uint8_t sqisign_fp_conditional_swap_not_constant_time(sqisign_fp_t *a, sqisign_fp_t *b, uint32_t bit) {
    sqisign_fp_t tmp;

    if (bit) {
        tmp = *a;
        *a = *b;
        *b = tmp;
    }
    return SUCCESS;
}

// NOT CONSTANT TIME: the loop stops at the first word which is not zero.
uint8_t sqisign_fp_is_zero_not_constant_time(const sqisign_fp_t *a) {
    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i) {
        if (a->value[i] != 0)
            return 0;
    }
    return 1;
}

// NOT CONSTANT TIME: the loop stops at the first word which differs.
uint8_t sqisign_fp_are_equal_not_constant_time(const sqisign_fp_t *a, const sqisign_fp_t *b) {
    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i) {
        if (a->value[i] != b->value[i])
            return 0;
    }
    return 1;
}

// c = a + b mod p
// NOT CONSTANT TIME: branch on the comparison of the sum with p; the subtraction is executed or not.
uint8_t sqisign_fp_add_not_constant_time(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b) {
    sqisign_fp_add_words(c, a, b);
    if (!sqisign_fp_words_are_less_than_not_constant_time(c, &sqisign_fp_modulus))
        sqisign_fp_sub_words(c, c, &sqisign_fp_modulus);
    return SUCCESS;
}

// c = a - b mod p
// NOT CONSTANT TIME: branch on the borrow; the addition of p is executed or not.
uint8_t sqisign_fp_sub_not_constant_time(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b) {
    uint32_t borrow = sqisign_fp_sub_words(c, a, b);

    if (borrow)
        sqisign_fp_add_words(c, c, &sqisign_fp_modulus);
    return SUCCESS;
}

// c = -a mod p
// NOT CONSTANT TIME: branch on a = 0 (with an early exit of the test), since p - 0 is not a reduced value.
uint8_t sqisign_fp_neg_not_constant_time(sqisign_fp_t *c, const sqisign_fp_t *a) {
    if (sqisign_fp_is_zero_not_constant_time(a)) {
        *c = *a;
        return SUCCESS;
    }
    sqisign_fp_sub_words(c, &sqisign_fp_modulus, a);
    return SUCCESS;
}

// c = a * b * 2^(-352) mod p
// NOT CONSTANT TIME: the final subtraction of p is executed only when the result is not smaller than p.
uint8_t sqisign_fp_mul_not_constant_time(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b) {
    uint32_t t[SQISIGN_FP_NUMBER_OF_WORDS + 2] = {0};
    sqisign_fp_t result;
    uint64_t accumulator;
    uint32_t carry, m;

    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i) {
        carry = 0;
        for (uint8_t j = 0; j < SQISIGN_FP_NUMBER_OF_WORDS; ++j) {
            accumulator = (uint64_t) a->value[j] * b->value[i] + t[j] + carry;
            t[j] = (uint32_t) accumulator;
            carry = (uint32_t) (accumulator >> 32u);
        }
        accumulator = (uint64_t) t[SQISIGN_FP_NUMBER_OF_WORDS] + carry;
        t[SQISIGN_FP_NUMBER_OF_WORDS] = (uint32_t) accumulator;
        t[SQISIGN_FP_NUMBER_OF_WORDS + 1] = (uint32_t) (accumulator >> 32u);

        m = t[0] * SQISIGN_FP_MINUS_INVERSE_OF_MODULUS;
        accumulator = (uint64_t) m * sqisign_fp_modulus.value[0] + t[0];
        carry = (uint32_t) (accumulator >> 32u);
        for (uint8_t j = 1; j < SQISIGN_FP_NUMBER_OF_WORDS; ++j) {
            accumulator = (uint64_t) m * sqisign_fp_modulus.value[j] + t[j] + carry;
            t[j - 1] = (uint32_t) accumulator;
            carry = (uint32_t) (accumulator >> 32u);
        }
        accumulator = (uint64_t) t[SQISIGN_FP_NUMBER_OF_WORDS] + carry;
        t[SQISIGN_FP_NUMBER_OF_WORDS - 1] = (uint32_t) accumulator;
        t[SQISIGN_FP_NUMBER_OF_WORDS] = t[SQISIGN_FP_NUMBER_OF_WORDS + 1] + (uint32_t) (accumulator >> 32u);
    }

    for (uint8_t i = 0; i < SQISIGN_FP_NUMBER_OF_WORDS; ++i)
        result.value[i] = t[i];
    // final subtraction, only if needed
    if (t[SQISIGN_FP_NUMBER_OF_WORDS] || !sqisign_fp_words_are_less_than_not_constant_time(&result, &sqisign_fp_modulus))
        sqisign_fp_sub_words(&result, &result, &sqisign_fp_modulus);
    *c = result;
    return SUCCESS;
}

// x = x / 2 mod p, for x in [0, p)
static void sqisign_fp_halve_not_constant_time(sqisign_fp_t *x) {
    if (x->value[0] & 0x1u)
        sqisign_fp_add_words(x, x, &sqisign_fp_modulus);
    sqisign_fp_shift_right(x);
}

// c = a^(-1) mod p (the inverse of 0 is 0)
// NOT CONSTANT TIME: binary extended Euclidean algorithm. The number of iterations, and in each of them the
// branches on the parity of u and v and on the comparison of u with v, depend on the value to invert.
uint8_t sqisign_fp_inv_not_constant_time(sqisign_fp_t *c, const sqisign_fp_t *a) {
    const sqisign_fp_t one = {{1}};
    sqisign_fp_t u, v = sqisign_fp_modulus, x1 = one, x2 = {{0}};

    sqisign_operation_count = 0;
    sqisign_fp_from_montgomery(&u, a);
    if (sqisign_fp_is_zero_not_constant_time(&u)) {
        *c = u;
        return SUCCESS;
    }
    // invariants: x1 * a = u mod p and x2 * a = v mod p
    while (!sqisign_fp_are_equal_not_constant_time(&u, &one) && !sqisign_fp_are_equal_not_constant_time(&v, &one)) {
        while (!(u.value[0] & 0x1u)) {
            sqisign_fp_shift_right(&u);
            sqisign_fp_halve_not_constant_time(&x1);
        }
        while (!(v.value[0] & 0x1u)) {
            sqisign_fp_shift_right(&v);
            sqisign_fp_halve_not_constant_time(&x2);
        }
        if (!sqisign_fp_words_are_less_than_not_constant_time(&u, &v)) {
            sqisign_fp_sub_words(&u, &u, &v);
            sqisign_fp_sub_not_constant_time(&x1, &x1, &x2);
        } else {
            sqisign_fp_sub_words(&v, &v, &u);
            sqisign_fp_sub_not_constant_time(&x2, &x2, &x1);
        }
        ++sqisign_operation_count;
    }
    if (sqisign_fp_are_equal_not_constant_time(&u, &one))
        sqisign_fp_to_montgomery(c, &x1);
    else
        sqisign_fp_to_montgomery(c, &x2);
    return SUCCESS;
}

// return 1 if a is a square (0 included), 0 otherwise
// NOT CONSTANT TIME: Jacobi symbol by the binary algorithm. The number of iterations, the branches on the parity
// and on the comparisons, and the changes of sign depend on the value.
uint8_t sqisign_fp_is_square_not_constant_time(const sqisign_fp_t *a) {
    sqisign_fp_t x, n = sqisign_fp_modulus, tmp;
    uint8_t is_negative = 0;

    sqisign_operation_count = 0;
    sqisign_fp_from_montgomery(&x, a);
    if (sqisign_fp_is_zero_not_constant_time(&x))
        return 1;
    while (!sqisign_fp_is_zero_not_constant_time(&x)) {
        while (!(x.value[0] & 0x1u)) {
            sqisign_fp_shift_right(&x);
            // (2 / n) = -1 if and only if n = 3 or 5 mod 8
            if ((n.value[0] & 0x7u) == 3 || (n.value[0] & 0x7u) == 5)
                is_negative ^= 1u;
        }
        if (sqisign_fp_words_are_less_than_not_constant_time(&x, &n)) {
            // quadratic reciprocity
            tmp = x;
            x = n;
            n = tmp;
            if ((x.value[0] & 0x3u) == 3 && (n.value[0] & 0x3u) == 3)
                is_negative ^= 1u;
        }
        sqisign_fp_sub_words(&x, &x, &n);
        ++sqisign_operation_count;
    }
    // p is prime: the loop ends with n = 1
    return (uint8_t) (0x1u ^ is_negative);
}
