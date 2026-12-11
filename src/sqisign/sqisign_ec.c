#include <main/constants.h>

#include "../utils/utils.h"
#include "sqisign.h"
#include "sqisign_internal.h"

// Montgomery curves over GF(p^2) in x-only projective coordinates (specification of SQIsign, version 3.0,
// section 4.4.1). The double-scalar multiplication in variable time follows the Euclidean chain of
// Costello and Smith, "Montgomery curves and their arithmetic", algorithm 9.

// Curves

// (A24 : C24) = (a + 2 : 4)
uint8_t sqisign_curve_from_a(sqisign_curve_t *curve, const sqisign_fp2_t *a) {
    sqisign_fp2_t two;

    sqisign_fp2_set_small(&two, 2);
    sqisign_fp2_add(&curve->a24, a, &two);
    sqisign_fp2_set_small(&curve->c24, 4);
    return SUCCESS;
}

// (A : C) = (4 A24 - 2 C24 : C24)
static void sqisign_curve_to_a_and_c(sqisign_fp2_t *a, sqisign_fp2_t *c, const sqisign_curve_t *curve) {
    sqisign_fp2_t t;

    sqisign_fp2_add(&t, &curve->a24, &curve->a24);
    sqisign_fp2_sub(&t, &t, &curve->c24);
    sqisign_fp2_add(a, &t, &t);
    *c = curve->c24;
}

// a = A / C
uint8_t sqisign_curve_to_a(sqisign_fp2_t *a, const sqisign_curve_t *curve) {
    sqisign_fp2_t c;

    sqisign_curve_to_a_and_c(a, &c, curve);
    sqisign_fp2_inv(&c, &c);
    sqisign_fp2_mul(a, a, &c);
    return SUCCESS;
}

// (A24 : C24) = (A24 / C24 : 1)
uint8_t sqisign_curve_normalize(sqisign_curve_t *curve) {
    sqisign_fp2_t inverse;

    sqisign_fp2_inv(&inverse, &curve->c24);
    sqisign_fp2_mul(&curve->a24, &curve->a24, &inverse);
    sqisign_fp2_set_small(&curve->c24, 1);
    return SUCCESS;
}

// return 1 if a^2 != 4, 0 otherwise: the curve is singular for a = 2 and a = -2
uint8_t sqisign_curve_is_valid(const sqisign_fp2_t *a) {
    sqisign_fp2_t a_squared, four;

    sqisign_fp2_sqr(&a_squared, a);
    sqisign_fp2_set_small(&four, 4);
    return 0x1u ^ sqisign_fp2_are_equal(&a_squared, &four);
}

// j = 256 (A^2 - 3 C^2)^3 / (C^4 (A^2 - 4 C^2))
uint8_t sqisign_curve_j_invariant(sqisign_fp2_t *j, const sqisign_curve_t *curve) {
    sqisign_fp2_t a, c, a_squared, c_squared, numerator, denominator, t;

    sqisign_curve_to_a_and_c(&a, &c, curve);
    sqisign_fp2_sqr(&a_squared, &a);
    sqisign_fp2_sqr(&c_squared, &c);
    // t = A^2 - 3 C^2, denominator = A^2 - 4 C^2
    sqisign_fp2_sub(&t, &a_squared, &c_squared);
    sqisign_fp2_sub(&t, &t, &c_squared);
    sqisign_fp2_sub(&t, &t, &c_squared);
    sqisign_fp2_sub(&denominator, &t, &c_squared);
    sqisign_fp2_sqr(&numerator, &t);
    sqisign_fp2_mul(&numerator, &numerator, &t);
    // numerator = 256 t^3
    for (uint8_t i = 0; i < 8; ++i)
        sqisign_fp2_add(&numerator, &numerator, &numerator);
    sqisign_fp2_sqr(&c_squared, &c_squared);
    sqisign_fp2_mul(&denominator, &denominator, &c_squared);
    sqisign_fp2_inv(&denominator, &denominator);
    sqisign_fp2_mul(j, &numerator, &denominator);
    return SUCCESS;
}

// return 1 if x^3 + (A / C) x^2 + x is a square: it has the same class as C x (C x^2 + A x + C)
uint8_t sqisign_curve_has_point_with_x(const sqisign_curve_t *curve, const sqisign_fp2_t *x) {
    sqisign_fp2_t a, c, t;

    sqisign_curve_to_a_and_c(&a, &c, curve);
    sqisign_fp2_mul(&t, &c, x);
    sqisign_fp2_add(&t, &t, &a);
    sqisign_fp2_mul(&t, &t, x);
    sqisign_fp2_add(&t, &t, &c);
    sqisign_fp2_mul(&t, &t, x);
    sqisign_fp2_mul(&t, &t, &c);
    return sqisign_fp2_is_square(&t);
}

// Points

uint8_t sqisign_point_from_x(sqisign_point_t *p, const sqisign_fp2_t *x) {
    p->x = *x;
    sqisign_fp2_set_small(&p->z, 1);
    return SUCCESS;
}

uint8_t sqisign_point_set_to_infinity(sqisign_point_t *p) {
    sqisign_fp2_set_small(&p->x, 1);
    sqisign_fp2_set_small(&p->z, 0);
    return SUCCESS;
}

// (X : Z) = (X / Z : 1)
uint8_t sqisign_point_normalize(sqisign_point_t *p) {
    sqisign_fp2_t inverse;

    sqisign_fp2_inv(&inverse, &p->z);
    sqisign_fp2_mul(&p->x, &p->x, &inverse);
    sqisign_fp2_mul(&p->z, &p->z, &inverse);
    return SUCCESS;
}

uint8_t sqisign_point_is_infinity(const sqisign_point_t *p) {
    return sqisign_fp2_is_zero(&p->z);
}

// return 1 if one of the two coordinates is zero: the point is the point at infinity or (0 : 1)
static uint8_t sqisign_point_has_zero_coordinate(const sqisign_point_t *p) {
    return sqisign_fp2_is_zero(&p->x) | sqisign_fp2_is_zero(&p->z);
}

// return 1 if both points are the point at infinity, or if none is and X_P Z_Q = X_Q Z_P
uint8_t sqisign_point_are_equal(const sqisign_point_t *p, const sqisign_point_t *q) {
    sqisign_fp2_t t0, t1;
    uint8_t p_is_infinity = sqisign_point_is_infinity(p);
    uint8_t q_is_infinity = sqisign_point_is_infinity(q);

    sqisign_fp2_mul(&t0, &p->x, &q->z);
    sqisign_fp2_mul(&t1, &q->x, &p->z);
    return (uint8_t) ((p_is_infinity & q_is_infinity)
                      | ((0x1u ^ p_is_infinity) & (0x1u ^ q_is_infinity) & sqisign_fp2_are_equal(&t0, &t1)));
}

uint8_t sqisign_point_conditional_copy(sqisign_point_t *q, const sqisign_point_t *p, uint32_t bit) {
    sqisign_fp2_conditional_copy(&q->x, &p->x, bit);
    sqisign_fp2_conditional_copy(&q->z, &p->z, bit);
    return SUCCESS;
}

uint8_t sqisign_point_conditional_swap(sqisign_point_t *p, sqisign_point_t *q, uint32_t bit) {
    sqisign_fp2_conditional_swap(&p->x, &q->x, bit);
    sqisign_fp2_conditional_swap(&p->z, &q->z, bit);
    return SUCCESS;
}

// return 1 if p is not the point at infinity and [2] p is
uint8_t sqisign_point_has_order_two(const sqisign_point_t *p, const sqisign_curve_t *curve) {
    sqisign_point_t doubled;

    sqisign_xdbl(&doubled, p, curve);
    return (uint8_t) ((0x1u ^ sqisign_point_is_infinity(p)) & sqisign_point_is_infinity(&doubled));
}

// return 1 if [2] p is not the point at infinity and [4] p is
uint8_t sqisign_point_has_order_four(const sqisign_point_t *p, const sqisign_curve_t *curve) {
    sqisign_point_t doubled;

    sqisign_xdbl(&doubled, p, curve);
    return sqisign_point_has_order_two(&doubled, curve);
}

// Differential arithmetic

// q = [2] p (algorithm xDBL)
uint8_t sqisign_xdbl(sqisign_point_t *q, const sqisign_point_t *p, const sqisign_curve_t *curve) {
    sqisign_fp2_t t0, t1, t2;

    sqisign_fp2_add(&t0, &p->x, &p->z);
    sqisign_fp2_sqr(&t0, &t0);
    sqisign_fp2_sub(&t1, &p->x, &p->z);
    sqisign_fp2_sqr(&t1, &t1);
    sqisign_fp2_sub(&t2, &t0, &t1);
    sqisign_fp2_mul(&t1, &t1, &curve->c24);
    sqisign_fp2_mul(&q->x, &t0, &t1);
    sqisign_fp2_mul(&t0, &t2, &curve->a24);
    sqisign_fp2_add(&t0, &t0, &t1);
    sqisign_fp2_mul(&q->z, &t0, &t2);
    return SUCCESS;
}

// r = p + q, from p, q and p - q (algorithm xADD)
uint8_t sqisign_xadd(sqisign_point_t *r, const sqisign_point_t *p, const sqisign_point_t *q, const sqisign_point_t *p_minus_q) {
    sqisign_fp2_t t0, t1, t2, t3;

    sqisign_fp2_add(&t0, &p->x, &p->z);
    sqisign_fp2_sub(&t1, &p->x, &p->z);
    sqisign_fp2_add(&t2, &q->x, &q->z);
    sqisign_fp2_sub(&t3, &q->x, &q->z);
    sqisign_fp2_mul(&t0, &t0, &t3);
    sqisign_fp2_mul(&t1, &t1, &t2);
    sqisign_fp2_add(&t2, &t0, &t1);
    sqisign_fp2_sub(&t3, &t0, &t1);
    sqisign_fp2_sqr(&t2, &t2);
    sqisign_fp2_sqr(&t3, &t3);
    sqisign_fp2_mul(&t2, &p_minus_q->z, &t2);
    sqisign_fp2_mul(&r->z, &p_minus_q->x, &t3);
    r->x = t2;
    return SUCCESS;
}

// r = [2] p and s = p + q, from p, q and p - q (algorithm xDBLADD).
// The results are written at the end: r and s may be p and q
uint8_t sqisign_xdbladd(sqisign_point_t *r, sqisign_point_t *s, const sqisign_point_t *p, const sqisign_point_t *q,
                        const sqisign_point_t *p_minus_q, const sqisign_curve_t *curve) {
    sqisign_fp2_t t0, t1, t2, rx, rz, sx, sz;

    sqisign_fp2_add(&t0, &p->x, &p->z);
    sqisign_fp2_sub(&t1, &p->x, &p->z);
    sqisign_fp2_sqr(&rx, &t0);
    sqisign_fp2_sub(&t2, &q->x, &q->z);
    sqisign_fp2_add(&sx, &q->x, &q->z);
    sqisign_fp2_mul(&t0, &t0, &t2);
    sqisign_fp2_sqr(&rz, &t1);
    sqisign_fp2_mul(&t1, &t1, &sx);
    sqisign_fp2_sub(&t2, &rx, &rz);
    sqisign_fp2_mul(&rz, &rz, &curve->c24);
    sqisign_fp2_mul(&rx, &rx, &rz);
    sqisign_fp2_mul(&sx, &curve->a24, &t2);
    sqisign_fp2_sub(&sz, &t0, &t1);
    sqisign_fp2_add(&rz, &rz, &sx);
    sqisign_fp2_add(&sx, &t0, &t1);
    sqisign_fp2_mul(&rz, &rz, &t2);
    sqisign_fp2_sqr(&sz, &sz);
    sqisign_fp2_sqr(&sx, &sx);
    sqisign_fp2_mul(&sz, &sz, &p_minus_q->x);
    sqisign_fp2_mul(&sx, &sx, &p_minus_q->z);
    r->x = rx;
    r->z = rz;
    s->x = sx;
    s->z = sz;
    return SUCCESS;
}

// q = [2^n] p
uint8_t sqisign_xdbl_iter(sqisign_point_t *q, const sqisign_point_t *p, const sqisign_curve_t *curve, uint16_t n) {
    *q = *p;
    for (uint16_t i = 0; i < n; ++i)
        sqisign_xdbl(q, q, curve);
    return SUCCESS;
}

// Scalar multiplications

// bit i of a scalar, for a public position i
static uint32_t sqisign_scalar_bit(const uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS], uint16_t i) {
    return (scalar[i / 32] >> (i % 32u)) & 0x1u;
}

// q = [scalar] p: Montgomery ladder (algorithm Ladder).
// Invariant: R1 - R0 = p. Each step computes ([2] R0, R0 + R1) or (R0 + R1, [2] R1): the two points are swapped
// before the step according to the bit, with a mask, and the swap which would undo it is merged with the next one
uint8_t sqisign_ladder(sqisign_point_t *q, const sqisign_point_t *p, const uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                       uint16_t bits, const sqisign_curve_t *curve) {
    sqisign_point_t r0, r1;
    uint32_t bit, previous_bit = 0;

    sqisign_point_set_to_infinity(&r0);
    r1 = *p;
    for (int16_t i = (int16_t) (bits - 1); i >= 0; --i) {
        bit = sqisign_scalar_bit(scalar, (uint16_t) i);
        sqisign_point_conditional_swap(&r0, &r1, bit ^ previous_bit);
        sqisign_xdbladd(&r0, &r1, &r0, &r1, p, curve);
        previous_bit = bit;
    }
    sqisign_point_conditional_swap(&r0, &r1, previous_bit);
    *q = r0;
    return SUCCESS;
}

// r = p + [scalar] q: three-point ladder (algorithm Ladder3pt).
// Invariant: x0 = [2^i] q, x1 = p + [scalar mod 2^i] q, x2 = x1 - x0. If the bit is 1 then x1 = x1 + x0,
// otherwise x2 = x2 + x0: the points x1 and x2 are swapped with a mask around the same step
uint8_t sqisign_ladder3pt(sqisign_point_t *r, const sqisign_point_t *p, const sqisign_point_t *q, const sqisign_point_t *p_minus_q,
                          const uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS], uint16_t bits, const sqisign_curve_t *curve) {
    sqisign_point_t x0 = *q, x1 = *p, x2 = *p_minus_q;
    uint32_t bit;

    for (uint16_t i = 0; i < bits; ++i) {
        bit = sqisign_scalar_bit(scalar, i);
        sqisign_point_conditional_swap(&x1, &x2, 0x1u ^ bit);
        sqisign_xdbladd(&x0, &x1, &x0, &x1, &x2, curve);
        sqisign_point_conditional_swap(&x1, &x2, 0x1u ^ bit);
    }
    *r = x1;
    return SUCCESS;
}

// destination = source, reduced modulo 2^bits
static void sqisign_scalar_copy_bits(uint32_t destination[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                                     const uint32_t source[SQISIGN_SCALAR_NUMBER_OF_WORDS], uint16_t bits) {
    for (uint8_t i = 0; i < SQISIGN_SCALAR_NUMBER_OF_WORDS; ++i) {
        if (32u * (i + 1u) <= bits)
            destination[i] = source[i];
        else if (32u * i >= bits)
            destination[i] = 0;
        else
            destination[i] = source[i] & (0xFFFFFFFFu >> (32u - (bits % 32u)));
    }
}

// if bit != 0 then (a, b) = (b, a)
static void sqisign_scalar_conditional_swap(uint32_t a[SQISIGN_SCALAR_NUMBER_OF_WORDS], uint32_t b[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                                            uint32_t bit) {
    uint32_t mask = utils_mask_uint32_t(bit);
    uint32_t tmp;

    for (uint8_t i = 0; i < SQISIGN_SCALAR_NUMBER_OF_WORDS; ++i) {
        tmp = mask & (a[i] ^ b[i]);
        a[i] ^= tmp;
        b[i] ^= tmp;
    }
}

// odd = scalar if it is odd, scalar - 1 mod 2^bits otherwise
static void sqisign_scalar_make_odd(uint32_t odd[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                                    const uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS], uint16_t bits) {
    uint32_t reduced[SQISIGN_SCALAR_NUMBER_OF_WORDS], decremented[SQISIGN_SCALAR_NUMBER_OF_WORDS];
    uint32_t mask, borrow = 1;
    uint64_t accumulator;

    sqisign_scalar_copy_bits(reduced, scalar, bits);
    for (uint8_t i = 0; i < SQISIGN_SCALAR_NUMBER_OF_WORDS; ++i) {
        accumulator = (uint64_t) reduced[i] - borrow;
        decremented[i] = (uint32_t) accumulator;
        borrow = (uint32_t) (accumulator >> 63u);
    }
    sqisign_scalar_copy_bits(decremented, decremented, bits);
    mask = utils_mask_uint32_t(reduced[0] & 0x1u);
    for (uint8_t i = 0; i < SQISIGN_SCALAR_NUMBER_OF_WORDS; ++i)
        odd[i] = decremented[i] ^ (mask & (decremented[i] ^ reduced[i]));
}

// a = a / 2
static void sqisign_scalar_shift_right(uint32_t a[SQISIGN_SCALAR_NUMBER_OF_WORDS]) {
    for (uint8_t i = 0; i < SQISIGN_SCALAR_NUMBER_OF_WORDS - 1; ++i)
        a[i] = (a[i] >> 1u) | (a[i + 1] << 31u);
    a[SQISIGN_SCALAR_NUMBER_OF_WORDS - 1] >>= 1u;
}

// r = [m] p + [n] q, from p, q and p - q (algorithm LadderBiscalar).
// The two scalars are made odd and recoded into 2 bits per step; each step computes one doubling and two
// differential additions on three points R0, R1, R2 whose differences are p, q, p + q or p - q.
// Which points are doubled and added is chosen by masked selections: the sequence of operations depends on the
// number of bits only
uint8_t sqisign_biscalar_mul(sqisign_point_t *r, const sqisign_point_t *p, const sqisign_point_t *q, const sqisign_point_t *p_minus_q,
                             const uint32_t m[SQISIGN_SCALAR_NUMBER_OF_WORDS], const uint32_t n[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                             uint16_t bits, const sqisign_curve_t *curve) {
    uint32_t k[SQISIGN_SCALAR_NUMBER_OF_WORDS], l[SQISIGN_SCALAR_NUMBER_OF_WORDS];
    uint8_t recoding[2 * SQISIGN_SCALAR_MAX_BIT_SIZE];
    sqisign_point_t r0, r1, r2, t0, t1, t2, difference_1a, difference_1b, difference_2a, difference_2b;
    uint32_t m_is_odd = m[0] & 0x1u, n_is_odd = n[0] & 0x1u;
    uint32_t sigma0, sigma1, exactly_one_is_even, previous_sigma0 = 0, tmp, h;
    uint32_t current_k, current_l, next_k, next_l;
    uint8_t is_valid;

    is_valid = 0x1u ^ (sqisign_point_has_zero_coordinate(p) | sqisign_point_has_zero_coordinate(q)
                       | sqisign_point_has_zero_coordinate(p_minus_q));

    // sigma = (1, 0) if m is even and n is odd, (0, 1) otherwise
    exactly_one_is_even = m_is_odd ^ n_is_odd;
    sigma0 = (0x1u ^ m_is_odd) & exactly_one_is_even;
    sigma1 = ((0x1u ^ n_is_odd) & exactly_one_is_even) | (0x1u ^ exactly_one_is_even);
    sqisign_scalar_make_odd(k, m, bits);
    sqisign_scalar_make_odd(l, n, bits);

    // recoding: k holds the scalar designated by sigma0, l the other one
    for (uint16_t i = 0; i < bits; ++i) {
        sqisign_scalar_conditional_swap(k, l, sigma0 ^ previous_sigma0);
        current_k = 0;
        current_l = 0;
        if (i != bits - 1) {
            current_k = k[0] & 0x1u;
            current_l = l[0] & 0x1u;
            sqisign_scalar_shift_right(k);
            sqisign_scalar_shift_right(l);
        }
        next_k = k[0] & 0x1u;
        next_l = l[0] & 0x1u;
        recoding[2 * i] = (uint8_t) (current_k ^ next_k);
        recoding[2 * i + 1] = (uint8_t) (current_l ^ next_l);
        // sigma0 and sigma1 are exchanged if the second bit is 1
        previous_sigma0 = sigma0;
        tmp = utils_mask_uint32_t(recoding[2 * i + 1]) & (sigma0 ^ sigma1);
        sigma0 ^= tmp;
        sigma1 ^= tmp;
    }

    // R0 = infinity, (R1, R2) = (p, q) or (q, p), then R2 = p + q
    sqisign_point_set_to_infinity(&r0);
    r1 = *p;
    sqisign_point_conditional_copy(&r1, q, sigma0);
    r2 = *q;
    sqisign_point_conditional_copy(&r2, p, sigma0);
    difference_1a = r1;
    difference_1b = r2;
    sqisign_xadd(&r2, &r1, &r2, p_minus_q);
    is_valid &= 0x1u ^ sqisign_point_has_zero_coordinate(&r2);
    difference_2a = r2;
    difference_2b = *p_minus_q;

    for (int16_t i = (int16_t) (bits - 1); i >= 0; --i) {
        h = (uint32_t) recoding[2 * i] + recoding[2 * i + 1];
        // T0 = [2] R_h
        t0 = r0;
        sqisign_point_conditional_copy(&t0, &r1, h & 0x1u);
        sqisign_point_conditional_copy(&t0, &r2, h >> 1u);
        sqisign_xdbl(&t0, &t0, curve);
        // T1 = R_b + R_(b + 1), where b is the second bit
        t1 = r0;
        sqisign_point_conditional_copy(&t1, &r1, recoding[2 * i + 1]);
        t2 = r1;
        sqisign_point_conditional_copy(&t2, &r2, recoding[2 * i + 1]);
        sqisign_point_conditional_swap(&difference_1a, &difference_1b, recoding[2 * i + 1]);
        sqisign_xadd(&t1, &t1, &t2, &difference_1a);
        // T2 = R0 + R2
        sqisign_xadd(&t2, &r0, &r2, &difference_2a);
        sqisign_point_conditional_swap(&difference_2a, &difference_2b, h & 0x1u);
        r0 = t0;
        r1 = t1;
        r2 = t2;
    }

    // the result is R0, R1 or R2 when 0, 1 or 2 of the scalars are odd
    *r = r0;
    sqisign_point_conditional_copy(r, &r1, exactly_one_is_even);
    sqisign_point_conditional_copy(r, &r2, m_is_odd & n_is_odd);
    return is_valid;
}

// Variable-time counterparts

// NOT CONSTANT TIME: the two forbidden values are compared one after the other, with an early exit, and each
// comparison stops at the first word which differs.
uint8_t sqisign_curve_is_valid_not_constant_time(const sqisign_fp2_t *a) {
    sqisign_fp2_t two, minus_two;

    sqisign_fp2_set_small(&two, 2);
    if (sqisign_fp_are_equal_not_constant_time(&a->re, &two.re) && sqisign_fp_is_zero_not_constant_time(&a->im))
        return 0;
    sqisign_fp2_neg(&minus_two, &two);
    if (sqisign_fp_are_equal_not_constant_time(&a->re, &minus_two.re) && sqisign_fp_is_zero_not_constant_time(&a->im))
        return 0;
    return 1;
}

// NOT CONSTANT TIME: branches on the points at infinity, then comparisons with an early exit.
uint8_t sqisign_point_are_equal_not_constant_time(const sqisign_point_t *p, const sqisign_point_t *q) {
    sqisign_fp2_t t0, t1;

    if (sqisign_fp_is_zero_not_constant_time(&p->z.re) && sqisign_fp_is_zero_not_constant_time(&p->z.im))
        return sqisign_fp_is_zero_not_constant_time(&q->z.re) && sqisign_fp_is_zero_not_constant_time(&q->z.im);
    if (sqisign_fp_is_zero_not_constant_time(&q->z.re) && sqisign_fp_is_zero_not_constant_time(&q->z.im))
        return 0;
    sqisign_fp2_mul(&t0, &p->x, &q->z);
    sqisign_fp2_mul(&t1, &q->x, &p->z);
    return sqisign_fp_are_equal_not_constant_time(&t0.re, &t1.re) && sqisign_fp_are_equal_not_constant_time(&t0.im, &t1.im);
}

// NOT CONSTANT TIME: branch on each bit of the scalar. The two branches execute the same operations on different
// variables: the leak is in the branch predictor and in the memory accesses rather than in the total time.
uint8_t sqisign_ladder_not_constant_time(sqisign_point_t *q, const sqisign_point_t *p, const uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                                         uint16_t bits, const sqisign_curve_t *curve) {
    sqisign_point_t r0, r1;

    sqisign_point_set_to_infinity(&r0);
    r1 = *p;
    for (int16_t i = (int16_t) (bits - 1); i >= 0; --i) {
        if (sqisign_scalar_bit(scalar, (uint16_t) i))
            sqisign_xdbladd(&r1, &r0, &r1, &r0, p, curve);
        else
            sqisign_xdbladd(&r0, &r1, &r0, &r1, p, curve);
    }
    *q = r0;
    return SUCCESS;
}

// NOT CONSTANT TIME: branch on each bit of the scalar, which chooses the point which receives the addition.
uint8_t sqisign_ladder3pt_not_constant_time(sqisign_point_t *r, const sqisign_point_t *p, const sqisign_point_t *q,
                                            const sqisign_point_t *p_minus_q, const uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                                            uint16_t bits, const sqisign_curve_t *curve) {
    sqisign_point_t x0 = *q, x1 = *p, x2 = *p_minus_q;

    for (uint16_t i = 0; i < bits; ++i) {
        if (sqisign_scalar_bit(scalar, i))
            sqisign_xdbladd(&x0, &x1, &x0, &x1, &x2, curve);
        else
            sqisign_xdbladd(&x0, &x2, &x0, &x2, &x1, curve);
    }
    *r = x1;
    return SUCCESS;
}

// r = [m] p + [n] q
// NOT CONSTANT TIME: Euclidean chain on the two scalars. Invariant: the result is [s0] x0 + [s1] x1, and
// xd = x0 - x1. The number of iterations, and in each of them the comparisons and the parities of s0 and s1
// which choose the operation, depend on the scalars; the final ladder has the length of what remains of s1.
uint8_t sqisign_biscalar_mul_not_constant_time(sqisign_point_t *r, const sqisign_point_t *p, const sqisign_point_t *q,
                                               const sqisign_point_t *p_minus_q, const uint32_t m[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                                               const uint32_t n[SQISIGN_SCALAR_NUMBER_OF_WORDS], uint16_t bits,
                                               const sqisign_curve_t *curve) {
    const sqisign_fp_t one = {{1}};
    sqisign_fp_t s0, s1, quarter, tmp;
    sqisign_point_t x0 = *p, x1 = *q, xd = *p_minus_q, saved;

    sqisign_operation_count = 0;
    if (sqisign_point_has_zero_coordinate(p) || sqisign_point_has_zero_coordinate(q) || sqisign_point_has_zero_coordinate(p_minus_q))
        return 0;
    sqisign_xadd(&saved, p, q, p_minus_q);
    if (sqisign_point_has_zero_coordinate(&saved))
        return 0;
    sqisign_scalar_copy_bits(s0.value, m, bits);
    sqisign_scalar_copy_bits(s1.value, n, bits);
    while (!sqisign_fp_is_zero_not_constant_time(&s0)) {
        if (sqisign_fp_words_are_less_than_not_constant_time(&s1, &s0)) {
            tmp = s0;
            s0 = s1;
            s1 = tmp;
            saved = x0;
            x0 = x1;
            x1 = saved;
        }
        quarter = s1;
        sqisign_fp_shift_right(&quarter);
        sqisign_fp_shift_right(&quarter);
        if (sqisign_fp_words_are_less_than_not_constant_time(&quarter, &s0)) {
            // s1 < 4 s0: (s0, s1) = (s0, s1 - s0) and (x0, x1) = (x0 + x1, x1)
            sqisign_fp_sub_words(&s1, &s1, &s0);
            saved = x0;
            sqisign_xadd(&x0, &x1, &x0, &xd);
            xd = saved;
        } else if (((s0.value[0] ^ s1.value[0]) & 0x1u) == 0) {
            // same parity: (s0, s1) = (s0, (s1 - s0) / 2) and (x0, x1) = (x0 + x1, [2] x1)
            sqisign_fp_sub_words(&s1, &s1, &s0);
            sqisign_fp_shift_right(&s1);
            sqisign_xadd(&x0, &x1, &x0, &xd);
            sqisign_xdbl(&x1, &x1, curve);
        } else if ((s1.value[0] & 0x1u) == 0) {
            // s1 is even: (s0, s1) = (s0, s1 / 2) and (x0, x1) = (x0, [2] x1)
            sqisign_fp_shift_right(&s1);
            sqisign_xadd(&xd, &x1, &xd, &x0);
            sqisign_xdbl(&x1, &x1, curve);
        } else {
            // s0 is even: (s0, s1) = (s0 / 2, s1) and (x0, x1) = ([2] x0, x1)
            sqisign_fp_shift_right(&s0);
            sqisign_xadd(&xd, &x0, &xd, &x1);
            sqisign_xdbl(&x0, &x0, curve);
        }
        ++sqisign_operation_count;
    }
    // the result is [s1] x1
    if (sqisign_fp_is_zero_not_constant_time(&s1)) {
        sqisign_point_set_to_infinity(r);
        return 1;
    }
    while ((s1.value[0] & 0x1u) == 0) {
        sqisign_fp_shift_right(&s1);
        sqisign_xdbl(&x1, &x1, curve);
    }
    if (!sqisign_fp_are_equal_not_constant_time(&s1, &one))
        sqisign_ladder_not_constant_time(&x1, &x1, s1.value, bits, curve);
    *r = x1;
    return 1;
}
