#include <main/constants.h>

#include "sqisign.h"
#include "sqisign_internal.h"

// Isogenies of degree 2 and 4 between Montgomery curves, and chains of isogenies of degree 4
// (specification of SQIsign, version 3.0, section 4.4.3). The specification only uses the degree 4;
// the isogeny of degree 2 (formulas of the earlier versions) is given for completeness.
// The formulas are sequences of field operations which do not depend on the values. The choice of the
// canonical Montgomery coefficient is the only step whose natural implementation branches on the values.

// Degree 2

// codomain of the isogeny of kernel <(X : Z)>, a point of order 2 other than (0 : 1): (A24 : C24) = (Z^2 - X^2 : Z^2)
uint8_t sqisign_isogeny2_codomain(sqisign_curve_t *codomain, const sqisign_point_t *kernel) {
    sqisign_fp2_t x_squared;

    sqisign_fp2_sqr(&x_squared, &kernel->x);
    sqisign_fp2_sqr(&codomain->c24, &kernel->z);
    sqisign_fp2_sub(&codomain->a24, &codomain->c24, &x_squared);
    return SUCCESS;
}

// image of p = (X_P : Z_P): (X_P (X X_P - Z Z_P) : Z_P (Z X_P - X Z_P))
uint8_t sqisign_isogeny2_eval(sqisign_point_t *image, const sqisign_point_t *p, const sqisign_point_t *kernel) {
    sqisign_fp2_t t0, t1, t2, t3;

    sqisign_fp2_add(&t0, &kernel->x, &kernel->z);
    sqisign_fp2_sub(&t1, &kernel->x, &kernel->z);
    sqisign_fp2_add(&t2, &p->x, &p->z);
    sqisign_fp2_sub(&t3, &p->x, &p->z);
    sqisign_fp2_mul(&t0, &t0, &t3);
    sqisign_fp2_mul(&t1, &t1, &t2);
    sqisign_fp2_add(&t2, &t0, &t1);
    sqisign_fp2_sub(&t3, &t0, &t1);
    sqisign_fp2_mul(&image->x, &p->x, &t2);
    sqisign_fp2_mul(&image->z, &p->z, &t3);
    return SUCCESS;
}

// Degree 4

// codomain of the isogeny of kernel <(X : Z)>, a point of order 4 (algorithm FourIsogenyCodomain):
// (A24 : C24) = ((Z^2 + X^2)(Z^2 - X^2) : Z^4), with the constants (4 Z^2, X - Z, X + Z) of the evaluation
uint8_t sqisign_isogeny4_codomain(sqisign_curve_t *codomain, sqisign_isogeny4_t *isogeny, const sqisign_point_t *kernel) {
    sqisign_fp2_t c0, t0, t3, t4;

    sqisign_fp2_sqr(&c0, &kernel->z);
    sqisign_fp2_sub(&isogeny->k[1], &kernel->x, &kernel->z);
    sqisign_fp2_add(&isogeny->k[2], &kernel->x, &kernel->z);
    sqisign_fp2_sqr(&t0, &kernel->x);
    sqisign_fp2_add(&t3, &c0, &t0);
    sqisign_fp2_sub(&t4, &c0, &t0);
    sqisign_fp2_mul(&codomain->a24, &t3, &t4);
    sqisign_fp2_sqr(&codomain->c24, &c0);
    sqisign_fp2_add(&c0, &c0, &c0);
    sqisign_fp2_add(&isogeny->k[0], &c0, &c0);
    return SUCCESS;
}

// image of p (algorithm FourIsogenyEval)
uint8_t sqisign_isogeny4_eval(sqisign_point_t *image, const sqisign_point_t *p, const sqisign_isogeny4_t *isogeny) {
    sqisign_fp2_t t0, t1, x, z;

    sqisign_fp2_add(&t0, &p->x, &p->z);
    sqisign_fp2_sub(&t1, &p->x, &p->z);
    sqisign_fp2_mul(&x, &t0, &isogeny->k[1]);
    sqisign_fp2_mul(&z, &t1, &isogeny->k[2]);
    sqisign_fp2_mul(&t0, &t0, &t1);
    sqisign_fp2_mul(&t0, &t0, &isogeny->k[0]);
    sqisign_fp2_add(&t1, &x, &z);
    sqisign_fp2_sub(&z, &x, &z);
    sqisign_fp2_sqr(&t1, &t1);
    sqisign_fp2_sqr(&z, &z);
    sqisign_fp2_add(&x, &t0, &t1);
    sqisign_fp2_sub(&t0, &t0, &z);
    sqisign_fp2_mul(&image->x, &x, &t1);
    sqisign_fp2_mul(&image->z, &z, &t0);
    return SUCCESS;
}

// Canonical model of a curve

// (A : C) = (2 (a^4 + b^4) : a^4 - b^4) (algorithm ComputeMontCoeff)
static void sqisign_montgomery_coefficient(sqisign_fp2_t *numerator, sqisign_fp2_t *denominator, const sqisign_fp2_t *a,
                                           const sqisign_fp2_t *b) {
    sqisign_fp2_t a4, b4;

    sqisign_fp2_sqr(&a4, a);
    sqisign_fp2_sqr(&a4, &a4);
    sqisign_fp2_sqr(&b4, b);
    sqisign_fp2_sqr(&b4, &b4);
    sqisign_fp2_sub(denominator, &a4, &b4);
    sqisign_fp2_add(numerator, &a4, &b4);
    sqisign_fp2_add(numerator, numerator, numerator);
}

// c = i * a
static void sqisign_fp2_mul_by_i(sqisign_fp2_t *c, const sqisign_fp2_t *a) {
    sqisign_fp_t re = a->re;

    sqisign_fp_neg(&c->re, &a->im);
    c->im = re;
}

// numerators and denominators of the three Montgomery coefficients attached to the point of order 4 (X : Z)
// (the three others are their opposites)
static void sqisign_three_montgomery_coefficients(sqisign_fp2_t numerators[3], sqisign_fp2_t denominators[3],
                                                  const sqisign_point_t *p) {
    sqisign_fp2_t a, b, i_times_b, u, v;

    sqisign_fp2_add(&a, &p->x, &p->z);
    sqisign_fp2_sub(&b, &p->x, &p->z);
    sqisign_fp2_mul_by_i(&i_times_b, &b);
    sqisign_montgomery_coefficient(&numerators[0], &denominators[0], &a, &b);
    sqisign_fp2_add(&u, &a, &b);
    sqisign_fp2_sub(&v, &a, &b);
    sqisign_montgomery_coefficient(&numerators[1], &denominators[1], &u, &v);
    sqisign_fp2_add(&u, &a, &i_times_b);
    sqisign_fp2_sub(&v, &a, &i_times_b);
    sqisign_montgomery_coefficient(&numerators[2], &denominators[2], &u, &v);
}

// a = the largest of the six Montgomery coefficients of the curve, computed from one of its points of order 4
// (algorithm NormalizeMontgomery). The three inversions are batched; the maximum is found with a constant-time
// comparison and a conditional copy for each candidate. Return 0 if a denominator is zero
uint8_t sqisign_normalize_montgomery(sqisign_fp2_t *a, const sqisign_point_t *p) {
    sqisign_fp2_t numerators[3], denominators[3], candidates[6], product_01, product_012, inverse, t, largest;
    uint8_t is_valid;

    sqisign_three_montgomery_coefficients(numerators, denominators, p);
    // inversion of the three denominators with one inversion
    sqisign_fp2_mul(&product_01, &denominators[0], &denominators[1]);
    sqisign_fp2_mul(&product_012, &product_01, &denominators[2]);
    is_valid = 0x1u ^ sqisign_fp2_is_zero(&product_012);
    sqisign_fp2_inv(&inverse, &product_012);
    sqisign_fp2_mul(&t, &inverse, &denominators[2]);
    sqisign_fp2_mul(&candidates[2], &inverse, &product_01);
    sqisign_fp2_mul(&candidates[1], &t, &denominators[0]);
    sqisign_fp2_mul(&candidates[0], &t, &denominators[1]);
    for (uint8_t i = 0; i < 3; ++i) {
        sqisign_fp2_mul(&candidates[i], &candidates[i], &numerators[i]);
        sqisign_fp2_neg(&candidates[i + 3], &candidates[i]);
    }
    largest = candidates[0];
    for (uint8_t i = 1; i < 6; ++i)
        sqisign_fp2_conditional_copy(&largest, &candidates[i], sqisign_fp2_is_less_than(&largest, &candidates[i]));
    *a = largest;
    return is_valid;
}

// Model of the curve in which the point of order 4 (X4 : Z4) has abscissa 1.
// With T = [2] (X4 : Z4) = (XT : ZT), the isomorphism is x -> (x - x_T) / (x_4 - x_T), and the new curve is
// (A24 : C24) = (X4^4 : X4^4 - Z4^4): it is the second of the Montgomery coefficients of NormalizeMontgomery.
// After a chain of isogenies, the kernel of the dual isogeny is above (0 : 1); in the model built from the image
// of the kernel generator, it is not any more.
uint8_t sqisign_curve_move_four_torsion(sqisign_curve_t *new_curve, sqisign_point_t *points, uint8_t number_of_points,
                                        const sqisign_point_t *four_torsion, const sqisign_curve_t *curve) {
    sqisign_point_t doubled;
    sqisign_fp2_t x4, z4, scale, t0, t1;

    sqisign_xdbl(&doubled, four_torsion, curve);
    // scale = X4 ZT - XT Z4
    sqisign_fp2_mul(&t0, &four_torsion->x, &doubled.z);
    sqisign_fp2_mul(&t1, &doubled.x, &four_torsion->z);
    sqisign_fp2_sub(&scale, &t0, &t1);
    for (uint8_t i = 0; i < number_of_points; ++i) {
        // (X : Z) -> ((X ZT - XT Z) Z4 : Z (X4 ZT - XT Z4))
        sqisign_fp2_mul(&t0, &points[i].x, &doubled.z);
        sqisign_fp2_mul(&t1, &doubled.x, &points[i].z);
        sqisign_fp2_sub(&t0, &t0, &t1);
        sqisign_fp2_mul(&points[i].x, &t0, &four_torsion->z);
        sqisign_fp2_mul(&points[i].z, &points[i].z, &scale);
    }
    sqisign_fp2_sqr(&x4, &four_torsion->x);
    sqisign_fp2_sqr(&x4, &x4);
    sqisign_fp2_sqr(&z4, &four_torsion->z);
    sqisign_fp2_sqr(&z4, &z4);
    new_curve->a24 = x4;
    sqisign_fp2_sub(&new_curve->c24, &x4, &z4);
    return SUCCESS;
}

// Chains

// depth of the strategy for a kernel of order at most 2^324
#define SQISIGN_CHAIN_STACK_SIZE 12u

// Chain of isogenies of degree 4 (algorithm TwoIsogenyChain). The kernel of each step is obtained from the
// points kept on a stack, by the balanced strategy of the specification: the stack, the numbers of doublings
// and the number of steps depend on the length only, which is public.
// The validity of the kernel is accumulated in a bit, without early exit
uint8_t sqisign_isogeny_chain(sqisign_fp2_t *normalized_a, sqisign_curve_t *codomain, sqisign_point_t *points,
                              uint8_t number_of_points, sqisign_point_t *four_torsion, const sqisign_point_t *kernel,
                              const sqisign_curve_t *curve, uint16_t length) {
    sqisign_point_t stack[SQISIGN_CHAIN_STACK_SIZE], doubled, quadrupled;
    uint16_t orders[SQISIGN_CHAIN_STACK_SIZE], number_of_doublings;
    sqisign_curve_t current_curve = *curve;
    sqisign_isogeny4_t isogeny;
    uint8_t is_valid = 1;
    int8_t top = 0;

    // stack[k] is a point of order 2^orders[k]
    stack[0] = *kernel;
    orders[0] = length;
    for (uint16_t step = 0; step + 1 < length / 2; ++step) {
        // bring a point of order 4 at the top of the stack
        while (orders[top] != 2) {
            ++top;
            number_of_doublings = (uint16_t) (orders[top - 1] / 4 * 2 + orders[top - 1] % 2);
            orders[top] = (uint16_t) (orders[top - 1] - number_of_doublings);
            sqisign_xdbl_iter(&stack[top], &stack[top - 1], &current_curve, number_of_doublings);
        }
        if (step == 0) {
            // the kernel must have order 2^length, and must not be above the point (0 : 1)
            sqisign_xdbl(&doubled, &stack[top], &current_curve);
            sqisign_xdbl(&quadrupled, &doubled, &current_curve);
            is_valid &= (0x1u ^ sqisign_point_is_infinity(&doubled)) & sqisign_point_is_infinity(&quadrupled);
            is_valid &= 0x1u ^ sqisign_fp2_is_zero(&doubled.x);
        }
        sqisign_isogeny4_codomain(&current_curve, &isogeny, &stack[top]);
        for (int8_t k = 0; k < top; ++k) {
            sqisign_isogeny4_eval(&stack[k], &stack[k], &isogeny);
            orders[k] = (uint16_t) (orders[k] - 2);
        }
        for (uint8_t k = 0; k < number_of_points; ++k)
            sqisign_isogeny4_eval(&points[k], &points[k], &isogeny);
        --top;
    }
    // what remains of the kernel generator is a point of order 4 of the codomain
    *codomain = current_curve;
    *four_torsion = stack[0];
    is_valid &= sqisign_normalize_montgomery(normalized_a, &stack[0]);
    return is_valid;
}

// Variable-time counterparts

// NOT CONSTANT TIME: early exit when a denominator is zero, and the maximum of the six coefficients is found with
// comparisons which stop at the first difference and a branch on each result: the execution reveals which of
// the six models is the canonical one, and how close the coefficients are to each other.
uint8_t sqisign_normalize_montgomery_not_constant_time(sqisign_fp2_t *a, const sqisign_point_t *p) {
    sqisign_fp2_t numerators[3], denominators[3], candidates[6], largest;

    sqisign_three_montgomery_coefficients(numerators, denominators, p);
    for (uint8_t i = 0; i < 3; ++i) {
        if (sqisign_fp_is_zero_not_constant_time(&denominators[i].re) && sqisign_fp_is_zero_not_constant_time(&denominators[i].im))
            return 0;
        sqisign_fp2_inv(&candidates[i], &denominators[i]);
        sqisign_fp2_mul(&candidates[i], &candidates[i], &numerators[i]);
        sqisign_fp2_neg(&candidates[i + 3], &candidates[i]);
    }
    largest = candidates[0];
    for (uint8_t i = 1; i < 6; ++i) {
        if (sqisign_fp2_is_less_than_not_constant_time(&largest, &candidates[i]))
            largest = candidates[i];
    }
    *a = largest;
    return 1;
}

// NOT CONSTANT TIME: early exits on the validity of the kernel, and variable-time choice of the canonical
// coefficient of the codomain (see sqisign_normalize_montgomery_not_constant_time).
uint8_t sqisign_isogeny_chain_not_constant_time(sqisign_fp2_t *normalized_a, sqisign_curve_t *codomain, sqisign_point_t *points,
                                                uint8_t number_of_points, sqisign_point_t *four_torsion,
                                                const sqisign_point_t *kernel, const sqisign_curve_t *curve, uint16_t length) {
    sqisign_point_t stack[SQISIGN_CHAIN_STACK_SIZE], doubled, quadrupled;
    uint16_t orders[SQISIGN_CHAIN_STACK_SIZE], number_of_doublings;
    sqisign_curve_t current_curve = *curve;
    sqisign_isogeny4_t isogeny;
    int8_t top = 0;

    stack[0] = *kernel;
    orders[0] = length;
    for (uint16_t step = 0; step + 1 < length / 2; ++step) {
        while (orders[top] != 2) {
            ++top;
            number_of_doublings = (uint16_t) (orders[top - 1] / 4 * 2 + orders[top - 1] % 2);
            orders[top] = (uint16_t) (orders[top - 1] - number_of_doublings);
            sqisign_xdbl_iter(&stack[top], &stack[top - 1], &current_curve, number_of_doublings);
        }
        if (step == 0) {
            sqisign_xdbl(&doubled, &stack[top], &current_curve);
            if (sqisign_fp_is_zero_not_constant_time(&doubled.z.re) && sqisign_fp_is_zero_not_constant_time(&doubled.z.im))
                return 0;
            if (sqisign_fp_is_zero_not_constant_time(&doubled.x.re) && sqisign_fp_is_zero_not_constant_time(&doubled.x.im))
                return 0;
            sqisign_xdbl(&quadrupled, &doubled, &current_curve);
            if (!(sqisign_fp_is_zero_not_constant_time(&quadrupled.z.re) && sqisign_fp_is_zero_not_constant_time(&quadrupled.z.im)))
                return 0;
        }
        sqisign_isogeny4_codomain(&current_curve, &isogeny, &stack[top]);
        for (int8_t k = 0; k < top; ++k) {
            sqisign_isogeny4_eval(&stack[k], &stack[k], &isogeny);
            orders[k] = (uint16_t) (orders[k] - 2);
        }
        for (uint8_t k = 0; k < number_of_points; ++k)
            sqisign_isogeny4_eval(&points[k], &points[k], &isogeny);
        --top;
    }
    *codomain = current_curve;
    *four_torsion = stack[0];
    return sqisign_normalize_montgomery_not_constant_time(normalized_a, &stack[0]);
}
