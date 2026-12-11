#include "ctw_sqisign.h"
#include "ctw_sqisign_data.h"
#include "src/sqisign/sqisign.h"

#define FP(x) ((sqisign_fp_t *) (x))
#define FP2(x) ((sqisign_fp2_t *) (x))
#define POINT(x) ((sqisign_point_t *) (x))
#define CURVE(x) ((sqisign_curve_t *) (x))
#define ISOGENY(x) ((sqisign_isogeny4_t *) (x))

// the functions take elements of GF(p) in [0, p): the 27 most significant bits of each element are cleared
// (the mask is public), so that it is smaller than 2^325 < p
static void below_p(uint32_t *words, uint8_t number_of_elements) {
    for (uint8_t i = 0; i < number_of_elements; ++i)
        words[11 * i + 10] &= 0x1Fu;
}

#define B1(x) below_p(x, 1)
#define B2(x) below_p(x, 2)
#define B4(x) below_p(x, 4)

#define FP_BINARY(f) CTW_SQ_FP_BINARY(f) { B1(a); B1(b); return f(FP(c), FP(a), FP(b)); }
#define FP_UNARY(f) CTW_SQ_FP_UNARY(f) { B1(a); return f(FP(c), FP(a)); }
#define FP_TEST1(f) CTW_SQ_FP_TEST1(f) { B1(a); return f(FP(a)); }
#define FP_TEST2(f) CTW_SQ_FP_TEST2(f) { B1(a); B1(b); return f(FP(a), FP(b)); }
#define FP_COND(f) CTW_SQ_FP_COND(f) { B1(a); B1(b); return f(FP(a), FP(b), bit); }
#define FP2_BINARY(f) CTW_SQ_FP2_BINARY(f) { B2(a); B2(b); return f(FP2(c), FP2(a), FP2(b)); }
#define FP2_UNARY(f) CTW_SQ_FP2_UNARY(f) { B2(a); return f(FP2(c), FP2(a)); }
#define FP2_TEST1(f) CTW_SQ_FP2_TEST1(f) { B2(a); return f(FP2(a)); }
#define FP2_TEST2(f) CTW_SQ_FP2_TEST2(f) { B2(a); B2(b); return f(FP2(a), FP2(b)); }
#define FP2_COND(f) CTW_SQ_FP2_COND(f) { B2(a); B2(b); return f(FP2(a), FP2(b), bit); }

// the public curve and the basis (P, Q, P - Q) of its 2^324-torsion, or of its 2^8-torsion
typedef struct {
    sqisign_curve_t curve;
    sqisign_point_t p, q, p_minus_q;
} ctw_sqisign_basis_t;

static void ctw_sqisign_point(sqisign_point_t *p, const uint8_t *bytes) {
    sqisign_fp2_t x;

    sqisign_fp2_decode(&x, bytes);
    sqisign_point_from_x(p, &x);
}

static void ctw_sqisign_basis(ctw_sqisign_basis_t *basis) {
    sqisign_fp2_t a;

    sqisign_fp2_decode(&a, ctw_sqisign_curve_a);
    sqisign_curve_from_a(&basis->curve, &a);
    ctw_sqisign_point(&basis->p, ctw_sqisign_x_p);
    ctw_sqisign_point(&basis->q, ctw_sqisign_x_q);
    ctw_sqisign_point(&basis->p_minus_q, ctw_sqisign_x_p_minus_q);
}

// f = g^a for a secret a of e bits: square and multiply, the product is always computed and copied with a mask
// (the wrapper is under test with the function)
static void ctw_sqisign_power(sqisign_fp2_t *f, const sqisign_fp2_t *g, const uint32_t *a, uint16_t e) {
    sqisign_fp2_t power = *g, product;

    sqisign_fp2_set_small(f, 1);
    for (uint16_t i = 0; i < e; ++i) {
        sqisign_fp2_mul(&product, f, &power);
        sqisign_fp2_conditional_copy(f, &product, (a[i / 32] >> (i % 32u)) & 0x1u);
        sqisign_fp2_sqr(&power, &power);
    }
}

#define CTW_SQISIGN_DEFINE(S) \
    FP_BINARY(sqisign_fp_add##S) \
    FP_BINARY(sqisign_fp_sub##S) \
    FP_BINARY(sqisign_fp_mul##S) \
    FP_UNARY(sqisign_fp_neg##S) \
    FP_UNARY(sqisign_fp_inv##S) \
    FP_TEST1(sqisign_fp_is_zero##S) \
    FP_TEST1(sqisign_fp_is_square##S) \
    FP_TEST2(sqisign_fp_are_equal##S) \
    FP_COND(sqisign_fp_conditional_copy##S) \
    FP_COND(sqisign_fp_conditional_swap##S) \
    FP2_UNARY(sqisign_fp2_sqrt##S) \
    FP2_TEST2(sqisign_fp2_is_less_than##S) \
    FP2_TEST1(sqisign_curve_is_valid##S) \
    /* logarithm of g^a, for a secret a: the value is in the subgroup, as in the scheme */ \
    static uint8_t ctw_sqisign_dlog##S(uint32_t *scalar, const uint32_t *secret_scalar, const uint8_t *generator, \
                                       const uint8_t *generator_inverse, uint16_t e) { \
        sqisign_fp2_t f, g, g_inverse; \
        sqisign_fp2_decode(&g, generator); \
        sqisign_fp2_decode(&g_inverse, generator_inverse); \
        ctw_sqisign_power(&f, &g, secret_scalar, e); \
        return sqisign_fp2_dlog_2e##S(scalar, &f, &g_inverse, e); \
    } \
    uint8_t ctw_sqisign_fp2_dlog_2e##S(uint32_t scalar[11], uint32_t secret_scalar[11]) { \
        return ctw_sqisign_dlog##S(scalar, secret_scalar, ctw_sqisign_generator, ctw_sqisign_generator_inverse, \
                                   SQISIGN_TORSION_EVEN_POWER); \
    } \
    uint8_t ctw_sqisign_fp2_dlog_2e_6_bits##S(uint32_t scalar[11], uint32_t secret_scalar[11]) { \
        return ctw_sqisign_dlog##S(scalar, secret_scalar, ctw_sqisign_generator_order_64, \
                                   ctw_sqisign_generator_inverse_order_64, 6); \
    } \
    uint8_t ctw_sqisign_point_are_equal##S(uint32_t p[44], uint32_t q[44]) { \
        B4(p); B4(q); \
        return sqisign_point_are_equal##S(POINT(p), POINT(q)); \
    } \
    /* scalar multiplications of the public points by secret scalars */ \
    static uint8_t ctw_sqisign_ladder_bits##S(uint32_t *q, const uint32_t *scalar, uint16_t bits) { \
        ctw_sqisign_basis_t basis; \
        ctw_sqisign_basis(&basis); \
        return sqisign_ladder##S(POINT(q), &basis.p, scalar, bits, &basis.curve); \
    } \
    uint8_t ctw_sqisign_ladder##S(uint32_t q[44], uint32_t scalar[11]) { \
        return ctw_sqisign_ladder_bits##S(q, scalar, SQISIGN_TORSION_EVEN_POWER); \
    } \
    uint8_t ctw_sqisign_ladder_4_bits##S(uint32_t q[44], uint32_t scalar[11]) { \
        return ctw_sqisign_ladder_bits##S(q, scalar, 4); \
    } \
    static uint8_t ctw_sqisign_ladder3pt_bits##S(uint32_t *r, const uint32_t *scalar, uint16_t bits) { \
        ctw_sqisign_basis_t basis; \
        ctw_sqisign_basis(&basis); \
        return sqisign_ladder3pt##S(POINT(r), &basis.p, &basis.q, &basis.p_minus_q, scalar, bits, &basis.curve); \
    } \
    uint8_t ctw_sqisign_ladder3pt##S(uint32_t r[44], uint32_t scalar[11]) { \
        return ctw_sqisign_ladder3pt_bits##S(r, scalar, SQISIGN_TORSION_EVEN_POWER); \
    } \
    uint8_t ctw_sqisign_ladder3pt_4_bits##S(uint32_t r[44], uint32_t scalar[11]) { \
        return ctw_sqisign_ladder3pt_bits##S(r, scalar, 4); \
    } \
    static uint8_t ctw_sqisign_biscalar_mul_bits##S(uint32_t *r, const uint32_t *m, const uint32_t *n, uint16_t bits) { \
        ctw_sqisign_basis_t basis; \
        ctw_sqisign_basis(&basis); \
        return sqisign_biscalar_mul##S(POINT(r), &basis.p, &basis.q, &basis.p_minus_q, m, n, bits, &basis.curve); \
    } \
    uint8_t ctw_sqisign_biscalar_mul##S(uint32_t r[44], uint32_t m[11], uint32_t n[11]) { \
        return ctw_sqisign_biscalar_mul_bits##S(r, m, n, SQISIGN_TORSION_EVEN_POWER); \
    } \
    uint8_t ctw_sqisign_biscalar_mul_2_bits##S(uint32_t r[44], uint32_t m[11], uint32_t n[11]) { \
        return ctw_sqisign_biscalar_mul_bits##S(r, m, n, 2); \
    } \
    uint8_t ctw_sqisign_normalize_montgomery##S(uint32_t a[22], uint32_t p[44]) { \
        B4(p); \
        return sqisign_normalize_montgomery##S(FP2(a), POINT(p)); \
    } \
    /* chain of 161 isogenies of degree 4 whose kernel is generated by the secret point K = P + [2 s] Q: */ \
    /* K is computed by the constant-time three-point ladder; it has order 2^324 and is not above (0 : 1), */ \
    /* whatever the secret scalar s. The image of Q is computed with the chain */ \
    uint8_t ctw_sqisign_isogeny_chain##S(uint32_t normalized_a[22], uint32_t codomain[44], uint32_t scalar[11]) { \
        ctw_sqisign_basis_t basis; \
        sqisign_point_t kernel, four_torsion, image; \
        uint32_t doubled[11]; \
        doubled[0] = scalar[0] << 1u; \
        for (uint8_t i = 1; i < 11; ++i) \
            doubled[i] = (scalar[i] << 1u) | (scalar[i - 1] >> 31u); \
        ctw_sqisign_basis(&basis); \
        sqisign_ladder3pt(&kernel, &basis.p, &basis.q, &basis.p_minus_q, doubled, SQISIGN_TORSION_EVEN_POWER, &basis.curve); \
        image = basis.q; \
        return sqisign_isogeny_chain##S(FP2(normalized_a), CURVE(codomain), &image, 1, &four_torsion, &kernel, &basis.curve, \
                                        SQISIGN_TORSION_EVEN_POWER); \
    }

CTW_SQISIGN_DEFINE()
CTW_SQISIGN_DEFINE(_not_constant_time)

// functions without variable-time sibling

FP_UNARY(sqisign_fp_sqr)
FP_UNARY(sqisign_fp_to_montgomery)
FP_UNARY(sqisign_fp_from_montgomery)
FP_UNARY(sqisign_fp_exp3div4)
FP_UNARY(sqisign_fp_sqrt)
uint8_t ctw_sqisign_fp_set_small(uint32_t c[11], uint32_t small) { return sqisign_fp_set_small(FP(c), small); }
uint8_t ctw_sqisign_fp_encode(uint8_t bytes[41], uint32_t a[11]) { B1(a); return sqisign_fp_encode(bytes, FP(a)); }
uint8_t ctw_sqisign_fp_decode(uint32_t a[11], uint8_t bytes[41]) { return sqisign_fp_decode(FP(a), bytes); }
FP2_BINARY(sqisign_fp2_add)
FP2_BINARY(sqisign_fp2_sub)
FP2_BINARY(sqisign_fp2_mul)
FP2_UNARY(sqisign_fp2_neg)
FP2_UNARY(sqisign_fp2_conjugate)
FP2_UNARY(sqisign_fp2_sqr)
FP2_UNARY(sqisign_fp2_inv)
FP2_TEST1(sqisign_fp2_is_zero)
FP2_TEST1(sqisign_fp2_is_square)
FP2_TEST2(sqisign_fp2_are_equal)
FP2_COND(sqisign_fp2_conditional_copy)
FP2_COND(sqisign_fp2_conditional_swap)
uint8_t ctw_sqisign_fp2_set_small(uint32_t c[22], uint32_t small) { return sqisign_fp2_set_small(FP2(c), small); }
uint8_t ctw_sqisign_fp2_encode(uint8_t bytes[82], uint32_t a[22]) { B2(a); return sqisign_fp2_encode(bytes, FP2(a)); }
uint8_t ctw_sqisign_fp2_decode(uint32_t a[22], uint8_t bytes[82]) { return sqisign_fp2_decode(FP2(a), bytes); }

uint8_t ctw_sqisign_curve_from_a(uint32_t curve[44], uint32_t a[22]) { B2(a); return sqisign_curve_from_a(CURVE(curve), FP2(a)); }
uint8_t ctw_sqisign_curve_to_a(uint32_t a[22], uint32_t curve[44]) { B4(curve); return sqisign_curve_to_a(FP2(a), CURVE(curve)); }
uint8_t ctw_sqisign_curve_normalize(uint32_t curve[44]) { B4(curve); return sqisign_curve_normalize(CURVE(curve)); }
uint8_t ctw_sqisign_curve_j_invariant(uint32_t j[22], uint32_t curve[44]) { B4(curve); return sqisign_curve_j_invariant(FP2(j), CURVE(curve)); }
uint8_t ctw_sqisign_curve_has_point_with_x(uint32_t curve[44], uint32_t x[22]) {
    B4(curve); B2(x);
    return sqisign_curve_has_point_with_x(CURVE(curve), FP2(x));
}
uint8_t ctw_sqisign_point_from_x(uint32_t p[44], uint32_t x[22]) { B2(x); return sqisign_point_from_x(POINT(p), FP2(x)); }
uint8_t ctw_sqisign_point_set_to_infinity(uint32_t p[44]) { return sqisign_point_set_to_infinity(POINT(p)); }
uint8_t ctw_sqisign_point_normalize(uint32_t p[44]) { B4(p); return sqisign_point_normalize(POINT(p)); }
uint8_t ctw_sqisign_point_is_infinity(uint32_t p[44]) { B4(p); return sqisign_point_is_infinity(POINT(p)); }
uint8_t ctw_sqisign_point_conditional_copy(uint32_t q[44], uint32_t p[44], uint32_t bit) {
    B4(p); B4(q);
    return sqisign_point_conditional_copy(POINT(q), POINT(p), bit);
}
uint8_t ctw_sqisign_point_conditional_swap(uint32_t p[44], uint32_t q[44], uint32_t bit) {
    B4(p); B4(q);
    return sqisign_point_conditional_swap(POINT(p), POINT(q), bit);
}
uint8_t ctw_sqisign_point_has_order_two(uint32_t p[44], uint32_t curve[44]) {
    B4(p); B4(curve);
    return sqisign_point_has_order_two(POINT(p), CURVE(curve));
}
uint8_t ctw_sqisign_point_has_order_four(uint32_t p[44], uint32_t curve[44]) {
    B4(p); B4(curve);
    return sqisign_point_has_order_four(POINT(p), CURVE(curve));
}
uint8_t ctw_sqisign_xdbl(uint32_t q[44], uint32_t p[44], uint32_t curve[44]) {
    B4(p); B4(curve);
    return sqisign_xdbl(POINT(q), POINT(p), CURVE(curve));
}
uint8_t ctw_sqisign_xadd(uint32_t r[44], uint32_t p[44], uint32_t q[44], uint32_t p_minus_q[44]) {
    B4(p); B4(q); B4(p_minus_q);
    return sqisign_xadd(POINT(r), POINT(p), POINT(q), POINT(p_minus_q));
}
uint8_t ctw_sqisign_xdbladd(uint32_t r[44], uint32_t s[44], uint32_t p[44], uint32_t q[44], uint32_t p_minus_q[44], uint32_t curve[44]) {
    B4(p); B4(q); B4(p_minus_q); B4(curve);
    return sqisign_xdbladd(POINT(r), POINT(s), POINT(p), POINT(q), POINT(p_minus_q), CURVE(curve));
}
// five doublings (the number of doublings is public)
uint8_t ctw_sqisign_xdbl_iter(uint32_t q[44], uint32_t p[44], uint32_t curve[44]) {
    B4(p); B4(curve);
    return sqisign_xdbl_iter(POINT(q), POINT(p), CURVE(curve), 5);
}
uint8_t ctw_sqisign_isogeny2_codomain(uint32_t codomain[44], uint32_t kernel[44]) {
    B4(kernel);
    return sqisign_isogeny2_codomain(CURVE(codomain), POINT(kernel));
}
uint8_t ctw_sqisign_isogeny2_eval(uint32_t image[44], uint32_t p[44], uint32_t kernel[44]) {
    B4(p); B4(kernel);
    return sqisign_isogeny2_eval(POINT(image), POINT(p), POINT(kernel));
}
uint8_t ctw_sqisign_isogeny4_codomain(uint32_t codomain[44], uint32_t isogeny[66], uint32_t kernel[44]) {
    B4(kernel);
    return sqisign_isogeny4_codomain(CURVE(codomain), ISOGENY(isogeny), POINT(kernel));
}
uint8_t ctw_sqisign_isogeny4_eval(uint32_t image[44], uint32_t p[44], uint32_t isogeny[66]) {
    B4(p); below_p(isogeny, 6);
    return sqisign_isogeny4_eval(POINT(image), POINT(p), ISOGENY(isogeny));
}
uint8_t ctw_sqisign_curve_move_four_torsion(uint32_t new_curve[44], uint32_t point[44], uint32_t four_torsion[44], uint32_t curve[44]) {
    B4(point); B4(four_torsion); B4(curve);
    return sqisign_curve_move_four_torsion(CURVE(new_curve), POINT(point), 1, POINT(four_torsion), CURVE(curve));
}
