#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../main/constants.h"
#include "test_sqisign.h"

// known-answer values computed by generate_sqisign_vectors.py with an independent big integer implementation
#include "sqisign_vectors.inc"

#define NUMBER_OF_TESTS 50
#define KAT_FP_COUNT (sizeof(sqisign_kat_fp) / sizeof(sqisign_kat_fp[0]))
#define KAT_FP2_COUNT (sizeof(sqisign_kat_fp2) / sizeof(sqisign_kat_fp2[0]))
#define CHECK(condition) do { if (!(condition)) { printf("(line %d) ", __LINE__); return TEST_FAILURE; } } while (0)

// Helpers

// uniform integer below 2^325 < p
static void random_fp_not_secure(sqisign_fp_t *a) {
    uint8_t bytes[SQISIGN_FP_BYTE_SIZE];

    for (uint8_t i = 0; i < SQISIGN_FP_BYTE_SIZE; ++i)
        bytes[i] = (uint8_t) (rand() >> 7);
    bytes[SQISIGN_FP_BYTE_SIZE - 1] &= 0x1Fu;
    sqisign_fp_decode(a, bytes);
}

static void random_fp2_not_secure(sqisign_fp2_t *a) {
    random_fp_not_secure(&a->re);
    random_fp_not_secure(&a->im);
}

static void random_scalar_not_secure(uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS], uint16_t bits) {
    for (uint8_t i = 0; i < SQISIGN_SCALAR_NUMBER_OF_WORDS; ++i) {
        scalar[i] = ((uint32_t) rand() << 17u) ^ ((uint32_t) rand() << 3u) ^ (uint32_t) rand();
        if (32u * i >= bits)
            scalar[i] = 0;
        else if (32u * (i + 1u) > bits)
            scalar[i] &= 0xFFFFFFFFu >> (32u - bits % 32u);
    }
}

static uint8_t fp_from_bytes(sqisign_fp_t *a, const uint8_t *bytes) {
    return sqisign_fp_decode(a, bytes);
}

static uint8_t fp_is(const sqisign_fp_t *a, const uint8_t *expected) {
    uint8_t bytes[SQISIGN_FP_BYTE_SIZE];

    sqisign_fp_encode(bytes, a);
    return memcmp(bytes, expected, SQISIGN_FP_BYTE_SIZE) == 0;
}

static uint8_t fp2_from_bytes(sqisign_fp2_t *a, const uint8_t *bytes) {
    return sqisign_fp2_decode(a, bytes);
}

static uint8_t fp2_is(const sqisign_fp2_t *a, const uint8_t *expected) {
    uint8_t bytes[SQISIGN_FP2_BYTE_SIZE];

    sqisign_fp2_encode(bytes, a);
    return memcmp(bytes, expected, SQISIGN_FP2_BYTE_SIZE) == 0;
}

// the abscissa X / Z of the point is the expected value
static uint8_t point_is(const sqisign_point_t *p, const uint8_t *expected) {
    sqisign_point_t normalized = *p;

    if (sqisign_point_is_infinity(p))
        return 0;
    sqisign_point_normalize(&normalized);
    return fp2_is(&normalized.x, expected);
}

static void point_from_bytes(sqisign_point_t *p, const uint8_t *bytes) {
    sqisign_fp2_t x;

    fp2_from_bytes(&x, bytes);
    sqisign_point_from_x(p, &x);
}

static uint8_t curve_is(const sqisign_curve_t *curve, const uint8_t *expected) {
    sqisign_fp2_t a;

    sqisign_curve_to_a(&a, curve);
    return fp2_is(&a, expected);
}

typedef struct {
    sqisign_curve_t curve;
    sqisign_point_t p, q, p_minus_q;
} test_basis_t;

// the curve of the known-answer tests and a basis (P, Q) of its 2^324-torsion
static void load_basis(test_basis_t *basis) {
    sqisign_fp2_t a;

    fp2_from_bytes(&a, sqisign_kat_curve_a);
    sqisign_curve_from_a(&basis->curve, &a);
    point_from_bytes(&basis->p, sqisign_kat_x_p);
    point_from_bytes(&basis->q, sqisign_kat_x_q);
    point_from_bytes(&basis->p_minus_q, sqisign_kat_x_p_minus_q);
}

static uint8_t points_are_identical(const sqisign_point_t *p, const sqisign_point_t *q) {
    return sqisign_fp2_are_equal(&p->x, &q->x) && sqisign_fp2_are_equal(&p->z, &q->z);
}

// GF(p)

int8_t test_sqisign_fp_known_values() {
    sqisign_fp_t a, b, c;

    for (uint8_t i = 0; i < KAT_FP_COUNT; ++i) {
        CHECK(fp_from_bytes(&a, sqisign_kat_fp[i][0]) && fp_from_bytes(&b, sqisign_kat_fp[i][1]));
        CHECK(fp_is(&a, sqisign_kat_fp[i][0]));
        sqisign_fp_add(&c, &a, &b);
        CHECK(fp_is(&c, sqisign_kat_fp[i][2]));
        sqisign_fp_sub(&c, &a, &b);
        CHECK(fp_is(&c, sqisign_kat_fp[i][3]));
        sqisign_fp_mul(&c, &a, &b);
        CHECK(fp_is(&c, sqisign_kat_fp[i][4]));
        sqisign_fp_neg(&c, &a);
        CHECK(fp_is(&c, sqisign_kat_fp[i][5]));
        sqisign_fp_inv(&c, &a);
        CHECK(fp_is(&c, sqisign_kat_fp[i][6]));
        sqisign_fp_sqr(&c, &a);
        sqisign_fp_sqrt(&c, &c);
        CHECK(fp_is(&c, sqisign_kat_fp[i][7]));
        CHECK(sqisign_fp_is_square(&a) == sqisign_kat_fp_is_square[i]);
        // results written over an operand
        c = a;
        sqisign_fp_mul(&c, &c, &b);
        CHECK(fp_is(&c, sqisign_kat_fp[i][4]));
        c = b;
        sqisign_fp_sub(&c, &a, &c);
        CHECK(fp_is(&c, sqisign_kat_fp[i][3]));
    }
    return TEST_SUCCESS;
}

int8_t test_sqisign_fp_boundary_values() {
    // p, p + 1 and 2^328 - 1 are not canonical; p - 1 is
    uint8_t bytes[SQISIGN_FP_BYTE_SIZE];
    sqisign_fp_t zero, one, minus_one, a, b, c;

    memset(bytes, 0xFF, SQISIGN_FP_BYTE_SIZE);
    CHECK(!sqisign_fp_decode(&a, bytes) && sqisign_fp_is_zero(&a));
    bytes[SQISIGN_FP_BYTE_SIZE - 1] = 0x2F;
    CHECK(!sqisign_fp_decode(&a, bytes) && sqisign_fp_is_zero(&a));
    bytes[0] = 0xFE;
    CHECK(sqisign_fp_decode(&minus_one, bytes) && !sqisign_fp_is_zero(&minus_one));
    memset(bytes, 0, SQISIGN_FP_BYTE_SIZE);
    bytes[SQISIGN_FP_BYTE_SIZE - 1] = 0x30;
    CHECK(!sqisign_fp_decode(&a, bytes) && sqisign_fp_is_zero(&a));
    bytes[SQISIGN_FP_BYTE_SIZE - 1] = 0;
    CHECK(sqisign_fp_decode(&zero, bytes) && sqisign_fp_is_zero(&zero));

    sqisign_fp_set_small(&one, 1);
    CHECK(!sqisign_fp_is_zero(&one) && sqisign_fp_are_equal(&one, &one) && !sqisign_fp_are_equal(&one, &minus_one));
    // (p - 1) + 1 = 0, 0 - 1 = p - 1, -0 = 0, (p - 1)^2 = 1
    sqisign_fp_add(&c, &minus_one, &one);
    CHECK(sqisign_fp_is_zero(&c));
    sqisign_fp_sub(&c, &zero, &one);
    CHECK(sqisign_fp_are_equal(&c, &minus_one));
    sqisign_fp_neg(&c, &zero);
    CHECK(sqisign_fp_is_zero(&c));
    sqisign_fp_neg(&c, &one);
    CHECK(sqisign_fp_are_equal(&c, &minus_one));
    sqisign_fp_sqr(&c, &minus_one);
    CHECK(sqisign_fp_are_equal(&c, &one));
    // the inverse of 0 is 0, 1 and -1 are their own inverses
    sqisign_fp_inv(&c, &zero);
    CHECK(sqisign_fp_is_zero(&c));
    sqisign_fp_inv(&c, &minus_one);
    CHECK(sqisign_fp_are_equal(&c, &minus_one));
    sqisign_fp_inv(&c, &one);
    CHECK(sqisign_fp_are_equal(&c, &one));
    // p = 3 mod 4: -1 is not a square, 0 and 1 are
    CHECK(sqisign_fp_is_square(&zero) && sqisign_fp_is_square(&one) && !sqisign_fp_is_square(&minus_one));
    // Montgomery representation round trip
    sqisign_fp_from_montgomery(&a, &minus_one);
    sqisign_fp_to_montgomery(&b, &a);
    CHECK(sqisign_fp_are_equal(&b, &minus_one) && a.value[0] == 0xFFFFFFFEu && a.value[10] == 0x2Fu);

    // conditional copy and swap
    a = one;
    b = minus_one;
    sqisign_fp_conditional_swap(&a, &b, 0);
    CHECK(sqisign_fp_are_equal(&a, &one) && sqisign_fp_are_equal(&b, &minus_one));
    sqisign_fp_conditional_swap(&a, &b, 1);
    CHECK(sqisign_fp_are_equal(&a, &minus_one) && sqisign_fp_are_equal(&b, &one));
    sqisign_fp_conditional_copy(&a, &b, 0);
    CHECK(sqisign_fp_are_equal(&a, &minus_one));
    sqisign_fp_conditional_copy(&a, &b, 0x80000000u);
    CHECK(sqisign_fp_are_equal(&a, &one));
    return TEST_SUCCESS;
}

int8_t test_sqisign_fp_identities() {
    sqisign_fp_t a, b, c, t0, t1, one;

    sqisign_fp_set_small(&one, 1);
    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        random_fp_not_secure(&a);
        random_fp_not_secure(&b);
        random_fp_not_secure(&c);
        // (a + b) - b = a
        sqisign_fp_add(&t0, &a, &b);
        sqisign_fp_sub(&t0, &t0, &b);
        CHECK(sqisign_fp_are_equal(&t0, &a));
        // a (b + c) = a b + a c, a b = b a
        sqisign_fp_add(&t0, &b, &c);
        sqisign_fp_mul(&t0, &a, &t0);
        sqisign_fp_mul(&t1, &a, &b);
        sqisign_fp_mul(&c, &a, &c);
        sqisign_fp_add(&c, &t1, &c);
        CHECK(sqisign_fp_are_equal(&t0, &c));
        sqisign_fp_mul(&t0, &b, &a);
        CHECK(sqisign_fp_are_equal(&t0, &t1));
        // a * a^(-1) = 1
        sqisign_fp_inv(&t0, &a);
        sqisign_fp_mul(&t0, &t0, &a);
        CHECK(sqisign_fp_are_equal(&t0, &one) || sqisign_fp_is_zero(&a));
        // a^2 is a square, -a^2 is not, and the root of a^2 is a or -a
        sqisign_fp_sqr(&t0, &a);
        sqisign_fp_neg(&t1, &t0);
        CHECK(sqisign_fp_is_square(&t0) && !sqisign_fp_is_square(&t1));
        sqisign_fp_sqrt(&t1, &t0);
        sqisign_fp_neg(&c, &a);
        CHECK(sqisign_fp_are_equal(&t1, &a) || sqisign_fp_are_equal(&t1, &c));
        // the Legendre symbol is multiplicative
        sqisign_fp_mul(&t0, &a, &b);
        CHECK(sqisign_fp_is_square(&t0) == (sqisign_fp_is_square(&a) == sqisign_fp_is_square(&b)));
    }
    return TEST_SUCCESS;
}

static uint8_t fp_pair_agrees(const sqisign_fp_t *a, const sqisign_fp_t *b) {
    sqisign_fp_t c, d, e, f;

    sqisign_fp_add(&c, a, b);
    sqisign_fp_add_not_constant_time(&d, a, b);
    if (!sqisign_fp_are_equal(&c, &d))
        return 0;
    sqisign_fp_sub(&c, a, b);
    sqisign_fp_sub_not_constant_time(&d, a, b);
    if (!sqisign_fp_are_equal(&c, &d))
        return 0;
    sqisign_fp_neg(&c, a);
    sqisign_fp_neg_not_constant_time(&d, a);
    if (!sqisign_fp_are_equal(&c, &d))
        return 0;
    sqisign_fp_mul(&c, a, b);
    sqisign_fp_mul_not_constant_time(&d, a, b);
    if (!sqisign_fp_are_equal(&c, &d))
        return 0;
    sqisign_fp_inv(&c, a);
    sqisign_fp_inv_not_constant_time(&d, a);
    if (!sqisign_fp_are_equal(&c, &d))
        return 0;
    if (sqisign_fp_is_square(a) != sqisign_fp_is_square_not_constant_time(a))
        return 0;
    if (sqisign_fp_is_zero(a) != sqisign_fp_is_zero_not_constant_time(a))
        return 0;
    if (sqisign_fp_are_equal(a, b) != sqisign_fp_are_equal_not_constant_time(a, b))
        return 0;
    for (uint32_t bit = 0; bit < 2; ++bit) {
        c = *a, d = *b, e = *a, f = *b;
        sqisign_fp_conditional_swap(&c, &d, bit);
        sqisign_fp_conditional_swap_not_constant_time(&e, &f, bit);
        if (!sqisign_fp_are_equal(&c, &e) || !sqisign_fp_are_equal(&d, &f))
            return 0;
        sqisign_fp_conditional_copy(&c, &d, bit);
        sqisign_fp_conditional_copy_not_constant_time(&e, &f, bit);
        if (!sqisign_fp_are_equal(&c, &e))
            return 0;
    }
    return 1;
}

int8_t test_sqisign_fp_pair() {
    sqisign_fp_t a, b;

    // boundary values of the known-answer tests (0, 1, p - 1, ...), then random values
    for (uint8_t i = 0; i < KAT_FP_COUNT; ++i) {
        fp_from_bytes(&a, sqisign_kat_fp[i][0]);
        fp_from_bytes(&b, sqisign_kat_fp[i][1]);
        CHECK(fp_pair_agrees(&a, &b) && fp_pair_agrees(&b, &a) && fp_pair_agrees(&a, &a));
    }
    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        random_fp_not_secure(&a);
        random_fp_not_secure(&b);
        CHECK(fp_pair_agrees(&a, &b));
    }
    return TEST_SUCCESS;
}

// GF(p^2)

int8_t test_sqisign_fp2_known_values() {
    sqisign_fp2_t x, y, c;

    for (uint8_t i = 0; i < KAT_FP2_COUNT; ++i) {
        CHECK(fp2_from_bytes(&x, sqisign_kat_fp2[i][0]) && fp2_from_bytes(&y, sqisign_kat_fp2[i][1]));
        sqisign_fp2_mul(&c, &x, &y);
        CHECK(fp2_is(&c, sqisign_kat_fp2[i][2]));
        c = y;
        sqisign_fp2_mul(&c, &x, &c);
        CHECK(fp2_is(&c, sqisign_kat_fp2[i][2]));
        sqisign_fp2_sqr(&c, &x);
        CHECK(fp2_is(&c, sqisign_kat_fp2[i][3]));
        // the root chosen by the specification for x^2
        sqisign_fp2_sqrt(&c, &c);
        CHECK(fp2_is(&c, sqisign_kat_fp2[i][5]));
        sqisign_fp2_inv(&c, &x);
        CHECK(fp2_is(&c, sqisign_kat_fp2[i][4]));
        CHECK(sqisign_fp2_is_square(&x) == sqisign_kat_fp2_is_square[i]);
        sqisign_fp2_sqrt(&c, &x);
        CHECK(fp2_is(&c, sqisign_kat_fp2[i][6]));
        sqisign_fp2_sqr(&c, &c);
        CHECK(sqisign_fp2_are_equal(&c, &x) == sqisign_kat_fp2_is_square[i]);
        CHECK(sqisign_fp2_is_less_than(&x, &y) == sqisign_kat_fp2_is_less_than[i]);
        CHECK(!sqisign_fp2_is_less_than(&x, &x));
    }
    return TEST_SUCCESS;
}

int8_t test_sqisign_fp2_identities() {
    uint8_t bytes[SQISIGN_FP2_BYTE_SIZE];
    sqisign_fp2_t a, b, c, t0, t1, one, i_unit, minus_one;

    sqisign_fp2_set_small(&one, 1);
    sqisign_fp2_neg(&minus_one, &one);
    sqisign_fp2_set_small(&i_unit, 0);
    i_unit.im = one.re;
    // i^2 = -1, and the square root of -1 is i or -i
    sqisign_fp2_sqr(&t0, &i_unit);
    CHECK(sqisign_fp2_are_equal(&t0, &minus_one));
    sqisign_fp2_sqrt(&t0, &minus_one);
    sqisign_fp2_sqr(&t0, &t0);
    CHECK(sqisign_fp2_are_equal(&t0, &minus_one) && sqisign_fp2_is_square(&minus_one));
    // the square root of 0 is 0, the inverse of 0 is 0
    sqisign_fp2_set_small(&c, 0);
    sqisign_fp2_sqrt(&t0, &c);
    CHECK(sqisign_fp2_is_zero(&t0));
    sqisign_fp2_inv(&t0, &c);
    CHECK(sqisign_fp2_is_zero(&t0) && !sqisign_fp2_is_zero(&i_unit));
    // a non-canonical imaginary part is rejected
    memset(bytes, 0, SQISIGN_FP2_BYTE_SIZE);
    bytes[SQISIGN_FP2_BYTE_SIZE - 1] = 0x30;
    CHECK(!sqisign_fp2_decode(&c, bytes));

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        random_fp2_not_secure(&a);
        random_fp2_not_secure(&b);
        random_fp2_not_secure(&c);
        // distributivity and commutativity
        sqisign_fp2_add(&t0, &b, &c);
        sqisign_fp2_mul(&t0, &a, &t0);
        sqisign_fp2_mul(&t1, &a, &b);
        sqisign_fp2_mul(&c, &c, &a);
        sqisign_fp2_add(&c, &t1, &c);
        CHECK(sqisign_fp2_are_equal(&t0, &c));
        // a^2 = a * a, a * a^(-1) = 1, (a - b) + b = a, -(-a) = a
        sqisign_fp2_sqr(&t0, &a);
        sqisign_fp2_mul(&t1, &a, &a);
        CHECK(sqisign_fp2_are_equal(&t0, &t1));
        sqisign_fp2_inv(&t1, &a);
        sqisign_fp2_mul(&t1, &t1, &a);
        CHECK(sqisign_fp2_are_equal(&t1, &one));
        sqisign_fp2_sub(&t1, &a, &b);
        sqisign_fp2_add(&t1, &t1, &b);
        CHECK(sqisign_fp2_are_equal(&t1, &a));
        // the root of a^2 is a or -a; a * conjugate(a) is in GF(p) and is a square in GF(p^2)
        sqisign_fp2_sqrt(&t1, &t0);
        sqisign_fp2_neg(&c, &a);
        CHECK(sqisign_fp2_are_equal(&t1, &a) || sqisign_fp2_are_equal(&t1, &c));
        sqisign_fp2_conjugate(&t1, &a);
        sqisign_fp2_mul(&t1, &t1, &a);
        CHECK(sqisign_fp_is_zero(&t1.im) && sqisign_fp2_is_square(&t1));
        // squares of real and of purely imaginary elements (the special case of the algorithm)
        sqisign_fp2_set_small(&c, 0);
        c.re = a.re;
        sqisign_fp2_sqrt(&t0, &c);
        sqisign_fp2_sqr(&t0, &t0);
        CHECK(sqisign_fp2_are_equal(&t0, &c));
        c.im = a.re;
        sqisign_fp2_set_small(&t1, 0);
        c.re = t1.re;
        sqisign_fp2_sqr(&c, &c);
        sqisign_fp2_sqrt(&t0, &c);
        sqisign_fp2_sqr(&t0, &t0);
        CHECK(sqisign_fp2_are_equal(&t0, &c));
        // the order is total and strict
        CHECK(sqisign_fp2_is_less_than(&a, &b) + sqisign_fp2_is_less_than(&b, &a) == 1);
        // encoding round trip
        sqisign_fp2_encode(bytes, &a);
        CHECK(sqisign_fp2_decode(&t0, bytes) && sqisign_fp2_are_equal(&t0, &a));
        // conditional operations
        t0 = a, t1 = b;
        sqisign_fp2_conditional_swap(&t0, &t1, 1);
        CHECK(sqisign_fp2_are_equal(&t0, &b) && sqisign_fp2_are_equal(&t1, &a));
        sqisign_fp2_conditional_copy(&t0, &t1, 0);
        CHECK(sqisign_fp2_are_equal(&t0, &b));
        sqisign_fp2_conditional_copy(&t0, &t1, 1);
        CHECK(sqisign_fp2_are_equal(&t0, &a));
    }
    return TEST_SUCCESS;
}

int8_t test_sqisign_fp2_pair() {
    sqisign_fp2_t x, y, c, d;

    for (uint16_t i = 0; i < KAT_FP2_COUNT + NUMBER_OF_TESTS; ++i) {
        if (i < KAT_FP2_COUNT) {
            fp2_from_bytes(&x, sqisign_kat_fp2[i][0]);
            fp2_from_bytes(&y, sqisign_kat_fp2[i][1]);
        } else {
            random_fp2_not_secure(&x);
            random_fp2_not_secure(&y);
            // equal imaginary parts one time out of two: the real parts decide
            if (i & 1u)
                y.im = x.im;
        }
        // squares and non-squares: the two versions return the same value in both cases
        sqisign_fp2_sqrt(&c, &x);
        sqisign_fp2_sqrt_not_constant_time(&d, &x);
        CHECK(sqisign_fp2_are_equal(&c, &d));
        sqisign_fp2_sqr(&c, &y);
        sqisign_fp2_sqrt(&d, &c);
        sqisign_fp2_sqrt_not_constant_time(&c, &c);
        CHECK(sqisign_fp2_are_equal(&c, &d));
        CHECK(sqisign_fp2_is_less_than(&x, &y) == sqisign_fp2_is_less_than_not_constant_time(&x, &y));
        CHECK(sqisign_fp2_is_less_than(&y, &x) == sqisign_fp2_is_less_than_not_constant_time(&y, &x));
        CHECK(!sqisign_fp2_is_less_than_not_constant_time(&x, &x));
    }
    return TEST_SUCCESS;
}

// Discrete logarithm

int8_t test_sqisign_dlog_known_values() {
    uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS];
    sqisign_fp2_t f, g_inverse;

    for (uint8_t i = 0; i < SQISIGN_KAT_DLOG_COUNT; ++i) {
        fp2_from_bytes(&g_inverse, sqisign_kat_dlog[i][0]);
        fp2_from_bytes(&f, sqisign_kat_dlog[i][1]);
        CHECK(sqisign_fp2_dlog_2e(scalar, &f, &g_inverse, sqisign_kat_dlog_e[i]) == 1);
        CHECK(memcmp(scalar, sqisign_kat_dlog_scalar[i], sizeof(scalar)) == 0);
    }
    // an element which is not in the subgroup of order 2^128
    fp2_from_bytes(&g_inverse, sqisign_kat_dlog_generator_inverse_128);
    fp2_from_bytes(&f, sqisign_kat_dlog_not_in_subgroup);
    CHECK(sqisign_fp2_dlog_2e(scalar, &f, &g_inverse, 128) == 0);
    return TEST_SUCCESS;
}

int8_t test_sqisign_dlog_pair() {
    uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS], other[SQISIGN_SCALAR_NUMBER_OF_WORDS];
    sqisign_fp2_t f, g, g_inverse, power;

    for (uint8_t i = 0; i < SQISIGN_KAT_DLOG_COUNT; ++i) {
        fp2_from_bytes(&g_inverse, sqisign_kat_dlog[i][0]);
        fp2_from_bytes(&f, sqisign_kat_dlog[i][1]);
        CHECK(sqisign_fp2_dlog_2e_not_constant_time(other, &f, &g_inverse, sqisign_kat_dlog_e[i]) == 1);
        CHECK(memcmp(other, sqisign_kat_dlog_scalar[i], sizeof(other)) == 0);
    }
    fp2_from_bytes(&g_inverse, sqisign_kat_dlog_generator_inverse_128);
    fp2_from_bytes(&f, sqisign_kat_dlog_not_in_subgroup);
    CHECK(sqisign_fp2_dlog_2e_not_constant_time(other, &f, &g_inverse, 128) == 0);

    // random logarithms of 128 bits: f = g^a is computed by square and multiply
    sqisign_fp2_inv(&g, &g_inverse);
    for (uint8_t i = 0; i < 10; ++i) {
        random_scalar_not_secure(scalar, 128);
        sqisign_fp2_set_small(&f, 1);
        power = g;
        for (uint16_t j = 0; j < 128; ++j) {
            if ((scalar[j / 32] >> (j % 32)) & 1u)
                sqisign_fp2_mul(&f, &f, &power);
            sqisign_fp2_sqr(&power, &power);
        }
        CHECK(sqisign_fp2_dlog_2e(other, &f, &g_inverse, 128) == 1 && memcmp(other, scalar, sizeof(scalar)) == 0);
        CHECK(sqisign_fp2_dlog_2e_not_constant_time(other, &f, &g_inverse, 128) == 1 && memcmp(other, scalar, sizeof(scalar)) == 0);
    }
    return TEST_SUCCESS;
}

// Curves

int8_t test_sqisign_curve_known_values() {
    test_basis_t basis;
    sqisign_point_t r, s, order_two, order_four, infinity;
    sqisign_fp2_t a, j, x, two;
    sqisign_curve_t normalized;

    load_basis(&basis);
    fp2_from_bytes(&a, sqisign_kat_curve_a);
    CHECK(curve_is(&basis.curve, sqisign_kat_curve_a) && sqisign_curve_is_valid(&a));
    sqisign_curve_j_invariant(&j, &basis.curve);
    CHECK(fp2_is(&j, sqisign_kat_curve_j));
    // the j-invariant does not depend on the projective representation of the curve
    normalized = basis.curve;
    sqisign_curve_normalize(&normalized);
    sqisign_curve_j_invariant(&j, &normalized);
    CHECK(fp2_is(&j, sqisign_kat_curve_j) && curve_is(&normalized, sqisign_kat_curve_a));
    // the curves of coefficients 2 and -2 are singular
    sqisign_fp2_set_small(&two, 2);
    CHECK(!sqisign_curve_is_valid(&two));
    sqisign_fp2_neg(&two, &two);
    CHECK(!sqisign_curve_is_valid(&two));

    sqisign_xdbl(&r, &basis.p, &basis.curve);
    CHECK(point_is(&r, sqisign_kat_x_2p));
    sqisign_xadd(&s, &basis.p, &basis.q, &basis.p_minus_q);
    CHECK(point_is(&s, sqisign_kat_x_p_plus_q));
    sqisign_xdbladd(&r, &s, &basis.p, &basis.q, &basis.p_minus_q, &basis.curve);
    CHECK(point_is(&r, sqisign_kat_x_2p) && point_is(&s, sqisign_kat_x_p_plus_q));
    // with the normalized curve
    sqisign_xdbladd(&r, &s, &basis.p, &basis.q, &basis.p_minus_q, &normalized);
    CHECK(point_is(&r, sqisign_kat_x_2p) && point_is(&s, sqisign_kat_x_p_plus_q));

    // points of the curve and of its twist
    fp2_from_bytes(&x, sqisign_kat_x_p);
    CHECK(sqisign_curve_has_point_with_x(&basis.curve, &x));
    fp2_from_bytes(&x, sqisign_kat_x_on_twist);
    CHECK(!sqisign_curve_has_point_with_x(&basis.curve, &x));

    // orders: P has order 2^324
    sqisign_xdbl_iter(&order_two, &basis.p, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 1);
    sqisign_xdbl_iter(&order_four, &basis.p, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 2);
    CHECK(point_is(&order_two, sqisign_kat_x_order_two) && point_is(&order_four, sqisign_kat_x_order_four));
    CHECK(sqisign_point_has_order_two(&order_two, &basis.curve) && !sqisign_point_has_order_four(&order_two, &basis.curve));
    CHECK(sqisign_point_has_order_four(&order_four, &basis.curve) && !sqisign_point_has_order_two(&order_four, &basis.curve));
    CHECK(!sqisign_point_has_order_two(&basis.p, &basis.curve) && !sqisign_point_has_order_four(&basis.p, &basis.curve));
    sqisign_xdbl(&r, &order_two, &basis.curve);
    CHECK(sqisign_point_is_infinity(&r));
    // the point at infinity: its double is itself, it has neither order 2 nor 4
    sqisign_point_set_to_infinity(&infinity);
    sqisign_xdbl(&s, &infinity, &basis.curve);
    CHECK(sqisign_point_is_infinity(&s) && sqisign_point_are_equal(&r, &infinity));
    CHECK(!sqisign_point_has_order_two(&infinity, &basis.curve) && !sqisign_point_has_order_four(&infinity, &basis.curve));
    // the point (0 : 1) has order 2
    sqisign_fp2_set_small(&x, 0);
    sqisign_point_from_x(&r, &x);
    CHECK(sqisign_point_has_order_two(&r, &basis.curve));
    // equality is projective
    sqisign_xdbl(&r, &basis.p, &basis.curve);
    s = r;
    sqisign_point_normalize(&s);
    CHECK(sqisign_point_are_equal(&r, &s) && !points_are_identical(&r, &s) && !sqisign_point_are_equal(&r, &basis.p));
    CHECK(!sqisign_point_are_equal(&r, &infinity) && !sqisign_point_are_equal(&infinity, &r));
    return TEST_SUCCESS;
}

int8_t test_sqisign_curve_pair() {
    test_basis_t basis;
    sqisign_point_t points[5];
    sqisign_fp2_t a;

    load_basis(&basis);
    for (uint32_t small = 0; small < 5; ++small) {
        sqisign_fp2_set_small(&a, small);
        CHECK(sqisign_curve_is_valid(&a) == sqisign_curve_is_valid_not_constant_time(&a));
        sqisign_fp2_neg(&a, &a);
        CHECK(sqisign_curve_is_valid(&a) == sqisign_curve_is_valid_not_constant_time(&a));
        a.im = a.re;
        CHECK(sqisign_curve_is_valid(&a) == sqisign_curve_is_valid_not_constant_time(&a));
    }
    for (uint8_t i = 0; i < 10; ++i) {
        random_fp2_not_secure(&a);
        CHECK(sqisign_curve_is_valid(&a) == 1 && sqisign_curve_is_valid_not_constant_time(&a) == 1);
    }
    // P, [2] P in two representations, the point at infinity in two representations
    points[0] = basis.p;
    sqisign_xdbl(&points[1], &basis.p, &basis.curve);
    points[2] = points[1];
    sqisign_point_normalize(&points[2]);
    sqisign_point_set_to_infinity(&points[3]);
    sqisign_xdbl_iter(&points[4], &basis.p, &basis.curve, SQISIGN_TORSION_EVEN_POWER);
    for (uint8_t i = 0; i < 5; ++i) {
        for (uint8_t k = 0; k < 5; ++k) {
            CHECK(sqisign_point_are_equal(&points[i], &points[k]) == sqisign_point_are_equal_not_constant_time(&points[i], &points[k]));
            CHECK(sqisign_point_are_equal(&points[i], &points[k]) == ((i == k) || (i * k == 2) || (i + k == 7)));
        }
    }
    return TEST_SUCCESS;
}

int8_t test_sqisign_ladder_known_values() {
    test_basis_t basis;
    sqisign_point_t r;

    load_basis(&basis);
    for (uint8_t i = 0; i < SQISIGN_KAT_SCALAR_COUNT; ++i) {
        const uint32_t *m = sqisign_kat_scalar_m[i], *n = sqisign_kat_scalar_n[i];
        uint8_t m_is_zero = 1;

        for (uint8_t k = 0; k < SQISIGN_SCALAR_NUMBER_OF_WORDS; ++k)
            m_is_zero &= (m[k] == 0);
        sqisign_ladder(&r, &basis.p, m, SQISIGN_TORSION_EVEN_POWER, &basis.curve);
        CHECK(m_is_zero ? sqisign_point_is_infinity(&r) : point_is(&r, sqisign_kat_multiples[i][0]));
        // more bits than needed
        sqisign_ladder(&r, &basis.p, m, SQISIGN_SCALAR_MAX_BIT_SIZE, &basis.curve);
        CHECK(m_is_zero ? sqisign_point_is_infinity(&r) : point_is(&r, sqisign_kat_multiples[i][0]));
        sqisign_ladder3pt(&r, &basis.p, &basis.q, &basis.p_minus_q, m, SQISIGN_TORSION_EVEN_POWER, &basis.curve);
        CHECK(point_is(&r, sqisign_kat_multiples[i][1]));
        CHECK(sqisign_biscalar_mul(&r, &basis.p, &basis.q, &basis.p_minus_q, m, n, SQISIGN_TORSION_EVEN_POWER, &basis.curve) == 1);
        CHECK(point_is(&r, sqisign_kat_multiples[i][2]));
    }
    return TEST_SUCCESS;
}

int8_t test_sqisign_ladder_boundary_values() {
    uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS] = {0}, zero[SQISIGN_SCALAR_NUMBER_OF_WORDS] = {0};
    test_basis_t basis;
    sqisign_point_t r, s, infinity, origin;
    sqisign_fp2_t x;

    load_basis(&basis);
    sqisign_point_set_to_infinity(&infinity);
    sqisign_fp2_set_small(&x, 0);
    sqisign_point_from_x(&origin, &x);
    // [0] P = infinity, [1] P = P, [2^324] P = infinity, [2^324 + 1] P = P
    sqisign_ladder(&r, &basis.p, scalar, SQISIGN_TORSION_EVEN_POWER, &basis.curve);
    CHECK(sqisign_point_is_infinity(&r));
    scalar[0] = 1;
    sqisign_ladder(&r, &basis.p, scalar, 1, &basis.curve);
    CHECK(sqisign_point_are_equal(&r, &basis.p));
    scalar[SQISIGN_TORSION_EVEN_POWER / 32] = 1u << (SQISIGN_TORSION_EVEN_POWER % 32);
    sqisign_ladder(&r, &basis.p, scalar, SQISIGN_TORSION_EVEN_POWER + 1, &basis.curve);
    CHECK(sqisign_point_are_equal(&r, &basis.p));
    scalar[0] = 0;
    sqisign_ladder(&r, &basis.p, scalar, SQISIGN_TORSION_EVEN_POWER + 1, &basis.curve);
    CHECK(sqisign_point_is_infinity(&r));
    // P + [0] Q = P, P + [1] Q = P + Q, [1] P + [0] Q = P, [0] P + [0] Q = infinity
    sqisign_ladder3pt(&r, &basis.p, &basis.q, &basis.p_minus_q, zero, SQISIGN_TORSION_EVEN_POWER, &basis.curve);
    CHECK(sqisign_point_are_equal(&r, &basis.p));
    memset(scalar, 0, sizeof(scalar));
    scalar[0] = 1;
    sqisign_ladder3pt(&r, &basis.p, &basis.q, &basis.p_minus_q, scalar, SQISIGN_TORSION_EVEN_POWER, &basis.curve);
    CHECK(point_is(&r, sqisign_kat_x_p_plus_q));
    CHECK(sqisign_biscalar_mul(&r, &basis.p, &basis.q, &basis.p_minus_q, scalar, zero, SQISIGN_TORSION_EVEN_POWER, &basis.curve));
    CHECK(sqisign_point_are_equal(&r, &basis.p));
    CHECK(sqisign_biscalar_mul(&r, &basis.p, &basis.q, &basis.p_minus_q, scalar, scalar, SQISIGN_TORSION_EVEN_POWER, &basis.curve));
    CHECK(point_is(&r, sqisign_kat_x_p_plus_q));
    CHECK(sqisign_biscalar_mul(&r, &basis.p, &basis.q, &basis.p_minus_q, zero, zero, SQISIGN_TORSION_EVEN_POWER, &basis.curve));
    CHECK(sqisign_point_is_infinity(&r));
    // the formulas of the double-scalar multiplication do not apply to a point with a zero coordinate
    CHECK(!sqisign_biscalar_mul(&r, &infinity, &basis.q, &basis.q, scalar, scalar, 8, &basis.curve));
    CHECK(!sqisign_biscalar_mul(&r, &basis.p, &origin, &basis.p_minus_q, scalar, scalar, 8, &basis.curve));
    // the ladder is a group homomorphism: [m] ([2] P) = [2] ([m] P)
    random_scalar_not_secure(scalar, SQISIGN_TORSION_EVEN_POWER);
    sqisign_xdbl(&r, &basis.p, &basis.curve);
    sqisign_ladder(&r, &r, scalar, SQISIGN_TORSION_EVEN_POWER, &basis.curve);
    sqisign_ladder(&s, &basis.p, scalar, SQISIGN_TORSION_EVEN_POWER, &basis.curve);
    sqisign_xdbl(&s, &s, &basis.curve);
    CHECK(sqisign_point_are_equal(&r, &s));
    return TEST_SUCCESS;
}

int8_t test_sqisign_ladder_pair() {
    uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS];
    const uint16_t sizes[4] = {1, 31, 200, SQISIGN_TORSION_EVEN_POWER};
    test_basis_t basis;
    sqisign_point_t r, s;

    load_basis(&basis);
    for (uint8_t i = 0; i < 12; ++i) {
        uint16_t bits = sizes[i % 4];

        random_scalar_not_secure(scalar, bits);
        if (i == 0)
            scalar[0] = 0;
        // the two versions execute the same field operations: the projective coordinates are identical
        sqisign_ladder(&r, &basis.p, scalar, bits, &basis.curve);
        sqisign_ladder_not_constant_time(&s, &basis.p, scalar, bits, &basis.curve);
        CHECK(points_are_identical(&r, &s));
        sqisign_ladder3pt(&r, &basis.p, &basis.q, &basis.p_minus_q, scalar, bits, &basis.curve);
        sqisign_ladder3pt_not_constant_time(&s, &basis.p, &basis.q, &basis.p_minus_q, scalar, bits, &basis.curve);
        CHECK(points_are_identical(&r, &s));
    }
    for (uint8_t i = 0; i < SQISIGN_KAT_SCALAR_COUNT; ++i) {
        sqisign_ladder(&r, &basis.q, sqisign_kat_scalar_n[i], SQISIGN_TORSION_EVEN_POWER, &basis.curve);
        sqisign_ladder_not_constant_time(&s, &basis.q, sqisign_kat_scalar_n[i], SQISIGN_TORSION_EVEN_POWER, &basis.curve);
        CHECK(points_are_identical(&r, &s));
    }
    return TEST_SUCCESS;
}

int8_t test_sqisign_biscalar_mul_pair() {
    uint32_t m[SQISIGN_SCALAR_NUMBER_OF_WORDS], n[SQISIGN_SCALAR_NUMBER_OF_WORDS];
    const uint16_t sizes[4] = {6, 33, 128, SQISIGN_TORSION_EVEN_POWER};
    test_basis_t basis;
    sqisign_point_t r, s, infinity, origin;
    sqisign_fp2_t x;

    load_basis(&basis);
    // the known-answer values, which contain all the parities, equal scalars and zero scalars
    for (uint8_t i = 0; i < SQISIGN_KAT_SCALAR_COUNT; ++i) {
        CHECK(sqisign_biscalar_mul_not_constant_time(&s, &basis.p, &basis.q, &basis.p_minus_q, sqisign_kat_scalar_m[i],
                                                     sqisign_kat_scalar_n[i], SQISIGN_TORSION_EVEN_POWER, &basis.curve) == 1);
        CHECK(point_is(&s, sqisign_kat_multiples[i][2]));
    }
    for (uint8_t i = 0; i < 24; ++i) {
        uint16_t bits = sizes[i % 4];
        sqisign_point_t p, q, p_minus_q;

        // a basis of the 2^bits-torsion
        sqisign_xdbl_iter(&p, &basis.p, &basis.curve, SQISIGN_TORSION_EVEN_POWER - bits);
        sqisign_xdbl_iter(&q, &basis.q, &basis.curve, SQISIGN_TORSION_EVEN_POWER - bits);
        sqisign_xdbl_iter(&p_minus_q, &basis.p_minus_q, &basis.curve, SQISIGN_TORSION_EVEN_POWER - bits);
        random_scalar_not_secure(m, bits);
        random_scalar_not_secure(n, bits);
        // the four combinations of parities, and a zero scalar from time to time
        m[0] = (m[0] & ~1u) | ((i >> 2) & 1u);
        n[0] = (n[0] & ~1u) | ((i >> 3) & 1u);
        if (i == 20)
            memset(m, 0, sizeof(m));
        if (i == 21)
            memset(n, 0, sizeof(n));
        CHECK(sqisign_biscalar_mul(&r, &p, &q, &p_minus_q, m, n, bits, &basis.curve) == 1);
        CHECK(sqisign_biscalar_mul_not_constant_time(&s, &p, &q, &p_minus_q, m, n, bits, &basis.curve) == 1);
        CHECK(sqisign_point_are_equal(&r, &s));
        // a homomorphism: [m] ([2] P) + [n] ([2] Q) = [2] ([m] P + [n] Q), for scalars which are not zero
        if (i < 20) {
            sqisign_point_t p2, q2, p_minus_q2;

            sqisign_xdbl(&p2, &p, &basis.curve);
            sqisign_xdbl(&q2, &q, &basis.curve);
            sqisign_xdbl(&p_minus_q2, &p_minus_q, &basis.curve);
            CHECK(sqisign_biscalar_mul(&s, &p2, &q2, &p_minus_q2, m, n, bits, &basis.curve) == 1);
            sqisign_xdbl(&r, &r, &basis.curve);
            CHECK(sqisign_point_are_equal(&r, &s));
        }
    }
    // both scalars are zero
    memset(m, 0, sizeof(m));
    CHECK(sqisign_biscalar_mul_not_constant_time(&s, &basis.p, &basis.q, &basis.p_minus_q, m, m, 64, &basis.curve) == 1);
    CHECK(sqisign_point_is_infinity(&s));
    // invalid points are rejected by both versions
    sqisign_point_set_to_infinity(&infinity);
    sqisign_fp2_set_small(&x, 0);
    sqisign_point_from_x(&origin, &x);
    CHECK(!sqisign_biscalar_mul_not_constant_time(&s, &infinity, &basis.q, &basis.q, m, m, 8, &basis.curve));
    CHECK(!sqisign_biscalar_mul_not_constant_time(&s, &basis.p, &origin, &basis.p_minus_q, m, m, 8, &basis.curve));
    return TEST_SUCCESS;
}

// Isogenies

int8_t test_sqisign_isogeny_known_values() {
    test_basis_t basis;
    sqisign_point_t kernel, image, doubled;
    sqisign_curve_t codomain;
    sqisign_isogeny4_t isogeny;
    sqisign_fp2_t a, j0, j1, x;

    load_basis(&basis);
    // degree 2, kernel [2^323] P
    sqisign_xdbl_iter(&kernel, &basis.p, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 1);
    sqisign_isogeny2_codomain(&codomain, &kernel);
    CHECK(curve_is(&codomain, sqisign_kat_isogeny2_codomain_a));
    sqisign_isogeny2_eval(&image, &basis.q, &kernel);
    CHECK(point_is(&image, sqisign_kat_isogeny2_image_of_q));
    sqisign_curve_to_a(&a, &codomain);
    sqisign_point_normalize(&image);
    CHECK(sqisign_curve_is_valid(&a) && sqisign_curve_has_point_with_x(&codomain, &image.x));
    // an isogeny is a group homomorphism: the image of [2] Q is the double of the image of Q
    sqisign_xdbl(&doubled, &basis.q, &basis.curve);
    sqisign_isogeny2_eval(&doubled, &doubled, &kernel);
    sqisign_xdbl(&image, &image, &codomain);
    CHECK(sqisign_point_are_equal(&doubled, &image));

    // degree 4, kernel [2^322] P
    sqisign_xdbl_iter(&kernel, &basis.p, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 2);
    sqisign_isogeny4_codomain(&codomain, &isogeny, &kernel);
    CHECK(curve_is(&codomain, sqisign_kat_isogeny4_codomain_a));
    sqisign_isogeny4_eval(&image, &basis.q, &isogeny);
    CHECK(point_is(&image, sqisign_kat_isogeny4_image_of_q));
    sqisign_xdbl(&doubled, &basis.q, &basis.curve);
    sqisign_isogeny4_eval(&doubled, &doubled, &isogeny);
    sqisign_xdbl(&image, &image, &codomain);
    CHECK(sqisign_point_are_equal(&doubled, &image));
    // the curves are not isomorphic to the starting one
    sqisign_curve_j_invariant(&j0, &basis.curve);
    sqisign_curve_j_invariant(&j1, &codomain);
    CHECK(!sqisign_fp2_are_equal(&j0, &j1));

    // canonical coefficient of the curve, from the point of order 4 [2^322] Q: it is a model of the same curve
    fp2_from_bytes(&x, sqisign_kat_x_order_four_q);
    sqisign_point_from_x(&kernel, &x);
    CHECK(sqisign_normalize_montgomery(&a, &kernel) == 1 && fp2_is(&a, sqisign_kat_normalized_a));
    sqisign_curve_from_a(&codomain, &a);
    sqisign_curve_j_invariant(&j1, &codomain);
    CHECK(sqisign_fp2_are_equal(&j0, &j1));
    // the points (1 : 1) and (1 : -1), above (0 : 1), are not accepted
    sqisign_fp2_set_small(&x, 1);
    sqisign_point_from_x(&kernel, &x);
    CHECK(sqisign_normalize_montgomery(&a, &kernel) == 0);
    return TEST_SUCCESS;
}

int8_t test_sqisign_isogeny_kernel_goes_to_infinity() {
    test_basis_t basis;
    sqisign_point_t kernel, image, doubled, three;
    sqisign_curve_t codomain;
    sqisign_isogeny4_t isogeny;
    const uint32_t scalar_three[SQISIGN_SCALAR_NUMBER_OF_WORDS] = {3};

    load_basis(&basis);
    sqisign_xdbl_iter(&kernel, &basis.q, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 1);
    sqisign_isogeny2_eval(&image, &kernel, &kernel);
    CHECK(sqisign_point_is_infinity(&image));
    // a point of order 4 above the kernel goes to a point of order 2
    sqisign_xdbl_iter(&doubled, &basis.q, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 2);
    sqisign_isogeny2_codomain(&codomain, &kernel);
    sqisign_isogeny2_eval(&image, &doubled, &kernel);
    CHECK(sqisign_point_has_order_two(&image, &codomain));

    // degree 4: the four points of the kernel go to infinity
    sqisign_xdbl_iter(&kernel, &basis.q, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 2);
    sqisign_isogeny4_codomain(&codomain, &isogeny, &kernel);
    sqisign_isogeny4_eval(&image, &kernel, &isogeny);
    CHECK(sqisign_point_is_infinity(&image));
    sqisign_xdbl(&doubled, &kernel, &basis.curve);
    sqisign_isogeny4_eval(&image, &doubled, &isogeny);
    CHECK(sqisign_point_is_infinity(&image));
    sqisign_ladder(&three, &kernel, scalar_three, 2, &basis.curve);
    sqisign_isogeny4_eval(&image, &three, &isogeny);
    CHECK(sqisign_point_is_infinity(&image));
    // P keeps its order: [2^323] of its image is not infinity, [2^324] is
    sqisign_isogeny4_eval(&image, &basis.p, &isogeny);
    sqisign_xdbl_iter(&image, &image, &codomain, SQISIGN_TORSION_EVEN_POWER - 1);
    CHECK(sqisign_point_has_order_two(&image, &codomain));
    return TEST_SUCCESS;
}

int8_t test_sqisign_isogeny_chain_known_values() {
    test_basis_t basis;
    sqisign_point_t kernel, point, four_torsion;
    sqisign_curve_t codomain, model;
    sqisign_fp2_t normalized_a, j0, j1;

    load_basis(&basis);
    // kernel P of order 2^324, and the image of Q
    point = basis.q;
    CHECK(sqisign_isogeny_chain(&normalized_a, &codomain, &point, 1, &four_torsion, &basis.p, &basis.curve,
                                SQISIGN_TORSION_EVEN_POWER) == 1);
    CHECK(curve_is(&codomain, sqisign_kat_chain_long_codomain_a) && point_is(&point, sqisign_kat_chain_long_image_of_q));
    CHECK(fp2_is(&normalized_a, sqisign_kat_chain_long_normalized_a));
    CHECK(sqisign_point_has_order_four(&four_torsion, &codomain));
    // the canonical coefficient is another model of the codomain
    sqisign_curve_from_a(&model, &normalized_a);
    sqisign_curve_j_invariant(&j0, &codomain);
    sqisign_curve_j_invariant(&j1, &model);
    CHECK(sqisign_fp2_are_equal(&j0, &j1));

    // kernel [2^316] P of order 2^8, and the image of [2^316] Q
    sqisign_xdbl_iter(&kernel, &basis.p, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 8);
    sqisign_xdbl_iter(&point, &basis.q, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 8);
    CHECK(sqisign_isogeny_chain(&normalized_a, &codomain, &point, 1, &four_torsion, &kernel, &basis.curve, 8) == 1);
    CHECK(curve_is(&codomain, sqisign_kat_chain_short_codomain_a) && point_is(&point, sqisign_kat_chain_short_image_of_q));
    CHECK(fp2_is(&normalized_a, sqisign_kat_chain_short_normalized_a));
    return TEST_SUCCESS;
}

// E / <[4] K> is computed in one chain, and in two chains: E -> E / <[2^(h + 2)] K> -> E / <[4] K>
int8_t test_sqisign_isogeny_chain_in_two_parts() {
    const uint16_t length = 64, splits[3] = {2, 30, 58};
    test_basis_t basis;
    sqisign_point_t kernel, first_kernel, generator, four_torsion;
    sqisign_curve_t codomain, middle, other;
    sqisign_fp2_t a, other_a, j0, j1;

    load_basis(&basis);
    sqisign_xdbl_iter(&kernel, &basis.q, &basis.curve, SQISIGN_TORSION_EVEN_POWER - length);
    CHECK(sqisign_isogeny_chain(&a, &codomain, NULL, 0, &four_torsion, &kernel, &basis.curve, length) == 1);
    sqisign_curve_j_invariant(&j0, &codomain);
    for (uint8_t i = 0; i < 3; ++i) {
        uint16_t h = splits[i];

        sqisign_xdbl_iter(&first_kernel, &kernel, &basis.curve, h);
        generator = kernel;
        CHECK(sqisign_isogeny_chain(&other_a, &middle, &generator, 1, &four_torsion, &first_kernel, &basis.curve,
                                    (uint16_t) (length - h)) == 1);
        // the image of K has order 2^(h + 2)
        CHECK(sqisign_isogeny_chain(&other_a, &other, NULL, 0, &four_torsion, &generator, &middle, (uint16_t) (h + 2)) == 1);
        sqisign_curve_j_invariant(&j1, &other);
        CHECK(sqisign_fp2_are_equal(&j0, &j1));
        // the canonical coefficient does not depend on the path
        CHECK(sqisign_fp2_are_equal(&a, &other_a));
    }
    return TEST_SUCCESS;
}

// phi: E -> E' = E / <[4] P>, then the isogeny of E' whose kernel is generated by [4] phi(Q): its kernel is the image
// of the 2^(n - 2)-torsion of E, so that the composition is the multiplication by 2^(n - 2), and the last curve is E
int8_t test_sqisign_isogeny_chain_and_its_dual() {
    const uint16_t lengths[3] = {4, 62, SQISIGN_TORSION_EVEN_POWER};
    test_basis_t basis;
    sqisign_point_t kernel, point, four_torsion, other_four_torsion, doubled;
    sqisign_curve_t codomain, model, back;
    sqisign_fp2_t a, j0, j1, j2;

    load_basis(&basis);
    sqisign_curve_j_invariant(&j0, &basis.curve);
    for (uint8_t i = 0; i < 3; ++i) {
        uint16_t length = lengths[i];

        sqisign_xdbl_iter(&kernel, &basis.p, &basis.curve, SQISIGN_TORSION_EVEN_POWER - length);
        sqisign_xdbl_iter(&point, &basis.q, &basis.curve, SQISIGN_TORSION_EVEN_POWER - length);
        CHECK(sqisign_isogeny_chain(&a, &codomain, &point, 1, &four_torsion, &kernel, &basis.curve, length) == 1);
        sqisign_curve_j_invariant(&j1, &codomain);
        CHECK(!sqisign_fp2_are_equal(&j0, &j1));
        // in the model given by the formulas, the kernel of the dual is above (0 : 1): the chain refuses it
        sqisign_xdbl_iter(&doubled, &point, &codomain, (uint16_t) (length - 1));
        CHECK(sqisign_fp2_is_zero(&doubled.x) && !sqisign_point_is_infinity(&doubled));
        CHECK(sqisign_isogeny_chain(&a, &back, NULL, 0, &other_four_torsion, &point, &codomain, length) == 0);
        // change of model: the image of the kernel generator goes above (0 : 1)
        CHECK(sqisign_curve_move_four_torsion(&model, &point, 1, &four_torsion, &codomain) == SUCCESS);
        sqisign_curve_j_invariant(&j2, &model);
        CHECK(sqisign_fp2_are_equal(&j1, &j2));
        CHECK(sqisign_isogeny_chain(&a, &back, NULL, 0, &other_four_torsion, &point, &model, length) == 1);
        sqisign_curve_j_invariant(&j2, &back);
        CHECK(sqisign_fp2_are_equal(&j0, &j2));
    }
    return TEST_SUCCESS;
}

int8_t test_sqisign_isogeny_chain_invalid_kernels() {
    test_basis_t basis;
    sqisign_point_t kernel, four_torsion, infinity;
    sqisign_curve_t codomain, model;
    sqisign_fp2_t a;

    load_basis(&basis);
    // a point of order 2^9 or 2^7 given as a point of order 2^8
    sqisign_xdbl_iter(&kernel, &basis.p, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 9);
    CHECK(sqisign_isogeny_chain(&a, &codomain, NULL, 0, &four_torsion, &kernel, &basis.curve, 8) == 0);
    CHECK(sqisign_isogeny_chain_not_constant_time(&a, &codomain, NULL, 0, &four_torsion, &kernel, &basis.curve, 8) == 0);
    sqisign_xdbl_iter(&kernel, &basis.p, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 7);
    CHECK(sqisign_isogeny_chain(&a, &codomain, NULL, 0, &four_torsion, &kernel, &basis.curve, 8) == 0);
    CHECK(sqisign_isogeny_chain_not_constant_time(&a, &codomain, NULL, 0, &four_torsion, &kernel, &basis.curve, 8) == 0);
    // the point at infinity
    sqisign_point_set_to_infinity(&infinity);
    CHECK(sqisign_isogeny_chain(&a, &codomain, NULL, 0, &four_torsion, &infinity, &basis.curve, 8) == 0);
    CHECK(sqisign_isogeny_chain_not_constant_time(&a, &codomain, NULL, 0, &four_torsion, &infinity, &basis.curve, 8) == 0);
    // a kernel above (0 : 1): in the model where [2^322] P has abscissa 1, P is above (0 : 1)
    sqisign_xdbl_iter(&four_torsion, &basis.p, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 2);
    sqisign_xdbl_iter(&kernel, &basis.p, &basis.curve, SQISIGN_TORSION_EVEN_POWER - 8);
    sqisign_curve_move_four_torsion(&model, &kernel, 1, &four_torsion, &basis.curve);
    CHECK(sqisign_isogeny_chain(&a, &codomain, NULL, 0, &four_torsion, &kernel, &model, 8) == 0);
    CHECK(sqisign_isogeny_chain_not_constant_time(&a, &codomain, NULL, 0, &four_torsion, &kernel, &model, 8) == 0);
    return TEST_SUCCESS;
}

int8_t test_sqisign_isogeny_pair() {
    const uint16_t lengths[4] = {4, 8, 62, SQISIGN_TORSION_EVEN_POWER};
    test_basis_t basis;
    sqisign_point_t kernel, points[2], other_points[2], four_torsion, other_four_torsion;
    sqisign_curve_t codomain, other_codomain;
    sqisign_fp2_t a, other_a, x;

    load_basis(&basis);
    for (uint8_t i = 0; i < 8; ++i) {
        uint16_t length = lengths[i % 4];

        // kernel P or Q
        sqisign_xdbl_iter(&kernel, i < 4 ? &basis.p : &basis.q, &basis.curve, SQISIGN_TORSION_EVEN_POWER - length);
        points[0] = other_points[0] = i < 4 ? basis.q : basis.p;
        points[1] = other_points[1] = basis.p_minus_q;
        CHECK(sqisign_isogeny_chain(&a, &codomain, points, 2, &four_torsion, &kernel, &basis.curve, length) == 1);
        CHECK(sqisign_isogeny_chain_not_constant_time(&other_a, &other_codomain, other_points, 2, &other_four_torsion, &kernel,
                                                      &basis.curve, length) == 1);
        CHECK(sqisign_fp2_are_equal(&a, &other_a) && points_are_identical(&four_torsion, &other_four_torsion));
        CHECK(sqisign_fp2_are_equal(&codomain.a24, &other_codomain.a24) && sqisign_fp2_are_equal(&codomain.c24, &other_codomain.c24));
        CHECK(points_are_identical(&points[0], &other_points[0]) && points_are_identical(&points[1], &other_points[1]));
        // the canonical coefficient from each point of order 4 which is at hand
        CHECK(sqisign_normalize_montgomery(&a, &four_torsion) == 1);
        CHECK(sqisign_normalize_montgomery_not_constant_time(&other_a, &four_torsion) == 1 && sqisign_fp2_are_equal(&a, &other_a));
    }
    // invalid points: (1 : 1), (1 : -1), (1 : i) give a zero denominator
    sqisign_fp2_set_small(&x, 1);
    sqisign_point_from_x(&kernel, &x);
    CHECK(sqisign_normalize_montgomery_not_constant_time(&a, &kernel) == 0 && sqisign_normalize_montgomery(&a, &kernel) == 0);
    sqisign_fp2_neg(&kernel.z, &kernel.z);
    CHECK(sqisign_normalize_montgomery_not_constant_time(&a, &kernel) == 0 && sqisign_normalize_montgomery(&a, &kernel) == 0);
    sqisign_fp2_set_small(&kernel.z, 0);
    kernel.z.im = kernel.x.re;
    CHECK(sqisign_normalize_montgomery_not_constant_time(&a, &kernel) == 0 && sqisign_normalize_montgomery(&a, &kernel) == 0);
    return TEST_SUCCESS;
}
