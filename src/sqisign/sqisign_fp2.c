#include <stdio.h>
#include <main/constants.h>

#include "../utils/utils.h"
#include "sqisign.h"
#include "sqisign_internal.h"

// GF(p^2) = GF(p)[i] / (i^2 + 1), for p = 3 * 2^324 - 1 (specification of SQIsign, version 3.0, section 4.2).
// The additions, the multiplications and the inversion are sequences of operations of GF(p) which do not depend
// on the values: they have no variable-time counterpart. The square root, the comparison and the discrete
// logarithm have one.

void sqisign_fp2_print(const sqisign_fp2_t *a) {
    sqisign_fp_print(&a->re);
    printf(" + i * ");
    sqisign_fp_print(&a->im);
}

// Arithmetic

uint8_t sqisign_fp2_add(sqisign_fp2_t *c, const sqisign_fp2_t *a, const sqisign_fp2_t *b) {
    sqisign_fp_add(&c->re, &a->re, &b->re);
    sqisign_fp_add(&c->im, &a->im, &b->im);
    return SUCCESS;
}

uint8_t sqisign_fp2_sub(sqisign_fp2_t *c, const sqisign_fp2_t *a, const sqisign_fp2_t *b) {
    sqisign_fp_sub(&c->re, &a->re, &b->re);
    sqisign_fp_sub(&c->im, &a->im, &b->im);
    return SUCCESS;
}

uint8_t sqisign_fp2_neg(sqisign_fp2_t *c, const sqisign_fp2_t *a) {
    sqisign_fp_neg(&c->re, &a->re);
    sqisign_fp_neg(&c->im, &a->im);
    return SUCCESS;
}

// c = re - i * im = a^p (the Frobenius map)
uint8_t sqisign_fp2_conjugate(sqisign_fp2_t *c, const sqisign_fp2_t *a) {
    c->re = a->re;
    sqisign_fp_neg(&c->im, &a->im);
    return SUCCESS;
}

// c = (a0 b0 - a1 b1) + i ((a0 + a1)(b0 + b1) - a0 b0 - a1 b1): three multiplications in GF(p)
uint8_t sqisign_fp2_mul(sqisign_fp2_t *c, const sqisign_fp2_t *a, const sqisign_fp2_t *b) {
    sqisign_fp_t t0, t1, t2;

    sqisign_fp_add(&t0, &a->re, &a->im);
    sqisign_fp_add(&t1, &b->re, &b->im);
    sqisign_fp_mul(&t0, &t0, &t1);
    sqisign_fp_mul(&t1, &a->im, &b->im);
    sqisign_fp_mul(&t2, &a->re, &b->re);
    sqisign_fp_sub(&t0, &t0, &t1);
    sqisign_fp_sub(&c->im, &t0, &t2);
    sqisign_fp_sub(&c->re, &t2, &t1);
    return SUCCESS;
}

// c = (a0 + a1)(a0 - a1) + i (2 a0 a1): two multiplications in GF(p)
uint8_t sqisign_fp2_sqr(sqisign_fp2_t *c, const sqisign_fp2_t *a) {
    sqisign_fp_t sum, difference, product;

    sqisign_fp_add(&sum, &a->re, &a->im);
    sqisign_fp_sub(&difference, &a->re, &a->im);
    sqisign_fp_mul(&product, &a->re, &a->im);
    sqisign_fp_add(&c->im, &product, &product);
    sqisign_fp_mul(&c->re, &sum, &difference);
    return SUCCESS;
}

// c = (a0 - i a1) / (a0^2 + a1^2): one inversion in GF(p)
uint8_t sqisign_fp2_inv(sqisign_fp2_t *c, const sqisign_fp2_t *a) {
    sqisign_fp_t norm, t;

    sqisign_fp_sqr(&norm, &a->re);
    sqisign_fp_sqr(&t, &a->im);
    sqisign_fp_add(&norm, &norm, &t);
    sqisign_fp_inv(&norm, &norm);
    sqisign_fp_mul(&c->re, &a->re, &norm);
    sqisign_fp_mul(&t, &a->im, &norm);
    sqisign_fp_neg(&c->im, &t);
    return SUCCESS;
}

uint8_t sqisign_fp2_set_small(sqisign_fp2_t *c, uint32_t small) {
    sqisign_fp_set_small(&c->re, small);
    sqisign_fp_set_small(&c->im, 0);
    return SUCCESS;
}

// Comparisons and conditional operations

uint8_t sqisign_fp2_is_zero(const sqisign_fp2_t *a) {
    return sqisign_fp_is_zero(&a->re) & sqisign_fp_is_zero(&a->im);
}

uint8_t sqisign_fp2_are_equal(const sqisign_fp2_t *a, const sqisign_fp2_t *b) {
    return sqisign_fp_are_equal(&a->re, &b->re) & sqisign_fp_are_equal(&a->im, &b->im);
}

uint8_t sqisign_fp2_conditional_copy(sqisign_fp2_t *b, const sqisign_fp2_t *a, uint32_t bit) {
    sqisign_fp_conditional_copy(&b->re, &a->re, bit);
    sqisign_fp_conditional_copy(&b->im, &a->im, bit);
    return SUCCESS;
}

uint8_t sqisign_fp2_conditional_swap(sqisign_fp2_t *a, sqisign_fp2_t *b, uint32_t bit) {
    sqisign_fp_conditional_swap(&a->re, &b->re, bit);
    sqisign_fp_conditional_swap(&a->im, &b->im, bit);
    return SUCCESS;
}

// return 1 if a < b, 0 otherwise: the imaginary parts are compared first, then the real parts,
// as integers in [0, p). Each comparison is the borrow of a subtraction
uint8_t sqisign_fp2_is_less_than(const sqisign_fp2_t *a, const sqisign_fp2_t *b) {
    sqisign_fp_t a_re, a_im, b_re, b_im, tmp;
    uint32_t im_is_less, im_is_equal, re_is_less;

    sqisign_fp_from_montgomery(&a_re, &a->re);
    sqisign_fp_from_montgomery(&a_im, &a->im);
    sqisign_fp_from_montgomery(&b_re, &b->re);
    sqisign_fp_from_montgomery(&b_im, &b->im);
    im_is_less = sqisign_fp_sub_words(&tmp, &a_im, &b_im);
    im_is_equal = sqisign_fp_are_equal(&a_im, &b_im);
    re_is_less = sqisign_fp_sub_words(&tmp, &a_re, &b_re);
    return (uint8_t) (im_is_less | (im_is_equal & re_is_less));
}

// Quadratic residues and square roots

// a is a square in GF(p^2) if and only if its norm a0^2 + a1^2 is a square in GF(p)
uint8_t sqisign_fp2_is_square(const sqisign_fp2_t *a) {
    sqisign_fp_t norm, t;

    sqisign_fp_sqr(&norm, &a->re);
    sqisign_fp_sqr(&t, &a->im);
    sqisign_fp_add(&norm, &norm, &t);
    return sqisign_fp_is_square(&norm);
}

// c = square root of a (algorithm Fp2SQRT of the specification, with selections instead of its two tests)
uint8_t sqisign_fp2_sqrt(sqisign_fp2_t *c, const sqisign_fp2_t *a) {
    sqisign_fp_t x0, x1, t0, t1, minus_x0;
    uint32_t is_first_form;

    // x0 = delta = sqrt(a0^2 + a1^2)
    sqisign_fp_sqr(&x0, &a->re);
    sqisign_fp_sqr(&x1, &a->im);
    sqisign_fp_add(&x0, &x0, &x1);
    sqisign_fp_sqrt(&x0, &x0);
    // if a1 = 0 then delta = a0 (delta = -a0 would give x0 = 0 below)
    sqisign_fp_conditional_copy(&x0, &a->re, sqisign_fp_is_zero(&a->im));
    // x0 = a0 + delta, t0 = 2 x0
    sqisign_fp_add(&x0, &x0, &a->re);
    sqisign_fp_add(&t0, &x0, &x0);
    // x1 = t0^((p - 3) / 4)
    sqisign_fp_exp3div4(&x1, &t0);
    // x0 = x0 * x1, x1 = a1 * x1, t1 = (2 x0)^2
    sqisign_fp_mul(&x0, &x0, &x1);
    sqisign_fp_mul(&x1, &x1, &a->im);
    sqisign_fp_add(&t1, &x0, &x0);
    sqisign_fp_sqr(&t1, &t1);
    // the root is x0 + i x1 if t1 = t0, and x1 - i x0 otherwise: both are computed, one is selected
    is_first_form = sqisign_fp_are_equal(&t0, &t1);
    sqisign_fp_neg(&minus_x0, &x0);
    c->re = x1;
    c->im = minus_x0;
    sqisign_fp_conditional_copy(&c->re, &x0, is_first_form);
    sqisign_fp_conditional_copy(&c->im, &x1, is_first_form);
    return SUCCESS;
}

// Encoding

uint8_t sqisign_fp2_encode(uint8_t bytes[SQISIGN_FP2_BYTE_SIZE], const sqisign_fp2_t *a) {
    sqisign_fp_encode(bytes, &a->re);
    sqisign_fp_encode(bytes + SQISIGN_FP_BYTE_SIZE, &a->im);
    return SUCCESS;
}

uint8_t sqisign_fp2_decode(sqisign_fp2_t *a, const uint8_t bytes[SQISIGN_FP2_BYTE_SIZE]) {
    uint8_t re_is_canonical = sqisign_fp_decode(&a->re, bytes);
    uint8_t im_is_canonical = sqisign_fp_decode(&a->im, bytes + SQISIGN_FP_BYTE_SIZE);

    return re_is_canonical & im_is_canonical;
}

// Discrete logarithm in the group of 2^e-th roots of unity

// depth of the recursion for e <= 324
#define SQISIGN_DLOG_STACK_SIZE 12u

typedef struct {
    // f[k] and g[k]: a power of f and the inverse of the generator of the subgroup which contains it
    sqisign_fp2_t f[SQISIGN_DLOG_STACK_SIZE], g[SQISIGN_DLOG_STACK_SIZE];
    uint32_t *scalar;
    uint32_t is_valid;
} sqisign_dlog_t;

// Finds the bits [offset, offset + len) of the logarithm. Input: f[depth - 1] is in the subgroup of order 2^len
// generated by the inverse of g[depth - 1], and its logarithm is made of these bits.
// Each bit found is removed from all the pending values f[0], ..., f[depth - 2].
static void sqisign_fp2_dlog_2e_recursive(sqisign_dlog_t *dlog, uint16_t offset, uint16_t len, uint8_t depth) {
    sqisign_fp2_t one, product;
    uint32_t is_one, is_generator, bit;
    uint16_t right, left;

    if (len == 0)
        return;
    if (len == 1) {
        // f is 1 or -1 (the element of order 2, which is its own inverse): the bit is 0 or 1
        sqisign_fp2_set_small(&one, 1);
        is_one = sqisign_fp2_are_equal(&dlog->f[depth - 1], &one);
        is_generator = sqisign_fp2_are_equal(&dlog->f[depth - 1], &dlog->g[depth - 1]);
        dlog->is_valid &= is_one | is_generator;
        bit = 0x1u ^ is_one;
        dlog->scalar[offset / 32] |= bit << (offset % 32u);
        for (uint8_t k = 0; k + 1 < depth; ++k) {
            // f = f * g^(-bit): the product is always computed, and copied if the bit is 1
            sqisign_fp2_mul(&product, &dlog->f[k], &dlog->g[k]);
            sqisign_fp2_conditional_copy(&dlog->f[k], &product, bit);
            sqisign_fp2_sqr(&dlog->g[k], &dlog->g[k]);
        }
        return;
    }
    right = len / 2;
    left = (uint16_t) (len - right);
    // f^(2^left) has order at most 2^right: its logarithm is made of the right low bits
    dlog->f[depth] = dlog->f[depth - 1];
    dlog->g[depth] = dlog->g[depth - 1];
    for (uint16_t k = 0; k < left; ++k) {
        sqisign_fp2_sqr(&dlog->f[depth], &dlog->f[depth]);
        sqisign_fp2_sqr(&dlog->g[depth], &dlog->g[depth]);
    }
    sqisign_fp2_dlog_2e_recursive(dlog, offset, right, (uint8_t) (depth + 1));
    // the low bits have been removed from f[depth - 1], which now has order at most 2^left
    sqisign_fp2_dlog_2e_recursive(dlog, (uint16_t) (offset + right), left, depth);
}

// scalar = a in [0, 2^e) such that f = g^a; return 1 if it exists, 0 otherwise.
// The sequence of operations depends on e only
uint8_t sqisign_fp2_dlog_2e(uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS], const sqisign_fp2_t *f,
                            const sqisign_fp2_t *g_inverse, uint16_t e) {
    sqisign_dlog_t dlog;

    for (uint8_t i = 0; i < SQISIGN_SCALAR_NUMBER_OF_WORDS; ++i)
        scalar[i] = 0;
    dlog.f[0] = *f;
    dlog.g[0] = *g_inverse;
    dlog.scalar = scalar;
    dlog.is_valid = 1;
    sqisign_fp2_dlog_2e_recursive(&dlog, 0, e, 1);
    return (uint8_t) dlog.is_valid;
}

// Variable-time counterparts

// NOT CONSTANT TIME: the two tests of the algorithm Fp2SQRT are branches. When the imaginary part is zero, the
// first square root is not computed: the execution time reveals that the operand is in GF(p). The second branch
// reveals which of the two forms of the root is the right one.
uint8_t sqisign_fp2_sqrt_not_constant_time(sqisign_fp2_t *c, const sqisign_fp2_t *a) {
    sqisign_fp_t x0, x1, t0, t1;

    if (sqisign_fp_is_zero_not_constant_time(&a->im)) {
        x0 = a->re;
    } else {
        sqisign_fp_sqr(&x0, &a->re);
        sqisign_fp_sqr(&x1, &a->im);
        sqisign_fp_add(&x0, &x0, &x1);
        sqisign_fp_sqrt(&x0, &x0);
    }
    sqisign_fp_add(&x0, &x0, &a->re);
    sqisign_fp_add(&t0, &x0, &x0);
    sqisign_fp_exp3div4(&x1, &t0);
    sqisign_fp_mul(&x0, &x0, &x1);
    sqisign_fp_mul(&x1, &x1, &a->im);
    sqisign_fp_add(&t1, &x0, &x0);
    sqisign_fp_sqr(&t1, &t1);
    if (sqisign_fp_are_equal_not_constant_time(&t0, &t1)) {
        c->re = x0;
        c->im = x1;
    } else {
        c->re = x1;
        sqisign_fp_neg(&c->im, &x0);
    }
    return SUCCESS;
}

// NOT CONSTANT TIME: the comparison starts from the most significant word of the imaginary parts and stops
// at the first difference.
uint8_t sqisign_fp2_is_less_than_not_constant_time(const sqisign_fp2_t *a, const sqisign_fp2_t *b) {
    sqisign_fp_t a_re, a_im, b_re, b_im;

    sqisign_fp_from_montgomery(&a_im, &a->im);
    sqisign_fp_from_montgomery(&b_im, &b->im);
    if (sqisign_fp_words_are_less_than_not_constant_time(&a_im, &b_im))
        return 1;
    if (sqisign_fp_words_are_less_than_not_constant_time(&b_im, &a_im))
        return 0;
    sqisign_fp_from_montgomery(&a_re, &a->re);
    sqisign_fp_from_montgomery(&b_re, &b->re);
    return sqisign_fp_words_are_less_than_not_constant_time(&a_re, &b_re);
}

// NOT CONSTANT TIME: see sqisign_fp2_dlog_2e_not_constant_time.
static uint8_t sqisign_fp2_dlog_2e_recursive_not_constant_time(sqisign_dlog_t *dlog, uint16_t offset, uint16_t len, uint8_t depth) {
    sqisign_fp2_t one;
    uint16_t right, left;

    if (len == 0)
        return 1;
    if (len == 1) {
        sqisign_fp2_set_small(&one, 1);
        if (!sqisign_fp2_are_equal(&dlog->f[depth - 1], &one)) {
            if (!sqisign_fp2_are_equal(&dlog->f[depth - 1], &dlog->g[depth - 1]))
                return 0;
            dlog->scalar[offset / 32] |= 0x1u << (offset % 32u);
            for (uint8_t k = 0; k + 1 < depth; ++k) {
                sqisign_fp2_mul(&dlog->f[k], &dlog->f[k], &dlog->g[k]);
                ++sqisign_operation_count;
            }
        }
        for (uint8_t k = 0; k + 1 < depth; ++k)
            sqisign_fp2_sqr(&dlog->g[k], &dlog->g[k]);
        return 1;
    }
    right = len / 2;
    left = (uint16_t) (len - right);
    dlog->f[depth] = dlog->f[depth - 1];
    dlog->g[depth] = dlog->g[depth - 1];
    for (uint16_t k = 0; k < left; ++k) {
        sqisign_fp2_sqr(&dlog->f[depth], &dlog->f[depth]);
        sqisign_fp2_sqr(&dlog->g[depth], &dlog->g[depth]);
    }
    if (!sqisign_fp2_dlog_2e_recursive_not_constant_time(dlog, offset, right, (uint8_t) (depth + 1)))
        return 0;
    return sqisign_fp2_dlog_2e_recursive_not_constant_time(dlog, (uint16_t) (offset + right), left, depth);
}

// NOT CONSTANT TIME: branch on each bit of the logarithm: the multiplications which remove a bit from the pending
// values are executed only when the bit is 1. The execution time reveals the Hamming weight of the logarithm,
// and the sequence of operations reveals its bits. Early exit when the value is not a power of the generator.
uint8_t sqisign_fp2_dlog_2e_not_constant_time(uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS], const sqisign_fp2_t *f,
                                              const sqisign_fp2_t *g_inverse, uint16_t e) {
    sqisign_dlog_t dlog;

    sqisign_operation_count = 0;
    for (uint8_t i = 0; i < SQISIGN_SCALAR_NUMBER_OF_WORDS; ++i)
        scalar[i] = 0;
    dlog.f[0] = *f;
    dlog.g[0] = *g_inverse;
    dlog.scalar = scalar;
    dlog.is_valid = 1;
    return sqisign_fp2_dlog_2e_recursive_not_constant_time(&dlog, 0, e, 1);
}
