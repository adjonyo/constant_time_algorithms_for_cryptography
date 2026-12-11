#ifndef CT_ALGO_CTW_SQISIGN_H
#define CT_ALGO_CTW_SQISIGN_H

// Wrappers used by the constant-time tests (ct_tests) for the module sqisign.
// The harnesses can only pass arrays and scalars of integer types: an element of GF(p) is an array of 11 words of
// 32 bits, an element of GF(p^2) an array of 22 words, a point or a curve an array of 44 words, the constants of an
// isogeny of degree 4 an array of 66 words. Every secret element is first reduced below 2^325 < p by a public mask.
// The scalar multiplications, the chain of isogenies and the discrete logarithm use the public curve, points and
// roots of unity of ctw_sqisign_data.h, with secret scalars.

#include <stdint.h>

#define CTW_SQ_FP_BINARY(f) uint8_t ctw_##f(uint32_t c[11], uint32_t a[11], uint32_t b[11])
#define CTW_SQ_FP_UNARY(f) uint8_t ctw_##f(uint32_t c[11], uint32_t a[11])
#define CTW_SQ_FP_TEST1(f) uint8_t ctw_##f(uint32_t a[11])
#define CTW_SQ_FP_TEST2(f) uint8_t ctw_##f(uint32_t a[11], uint32_t b[11])
#define CTW_SQ_FP_COND(f) uint8_t ctw_##f(uint32_t a[11], uint32_t b[11], uint32_t bit)
#define CTW_SQ_FP2_BINARY(f) uint8_t ctw_##f(uint32_t c[22], uint32_t a[22], uint32_t b[22])
#define CTW_SQ_FP2_UNARY(f) uint8_t ctw_##f(uint32_t c[22], uint32_t a[22])
#define CTW_SQ_FP2_TEST1(f) uint8_t ctw_##f(uint32_t a[22])
#define CTW_SQ_FP2_TEST2(f) uint8_t ctw_##f(uint32_t a[22], uint32_t b[22])
#define CTW_SQ_FP2_COND(f) uint8_t ctw_##f(uint32_t a[22], uint32_t b[22], uint32_t bit)

// functions which exist in two versions
#define CTW_SQISIGN_DECLARE(S) \
    CTW_SQ_FP_BINARY(sqisign_fp_add##S); \
    CTW_SQ_FP_BINARY(sqisign_fp_sub##S); \
    CTW_SQ_FP_BINARY(sqisign_fp_mul##S); \
    CTW_SQ_FP_UNARY(sqisign_fp_neg##S); \
    CTW_SQ_FP_UNARY(sqisign_fp_inv##S); \
    CTW_SQ_FP_TEST1(sqisign_fp_is_zero##S); \
    CTW_SQ_FP_TEST1(sqisign_fp_is_square##S); \
    CTW_SQ_FP_TEST2(sqisign_fp_are_equal##S); \
    CTW_SQ_FP_COND(sqisign_fp_conditional_copy##S); \
    CTW_SQ_FP_COND(sqisign_fp_conditional_swap##S); \
    CTW_SQ_FP2_UNARY(sqisign_fp2_sqrt##S); \
    CTW_SQ_FP2_TEST2(sqisign_fp2_is_less_than##S); \
    uint8_t ctw_sqisign_fp2_dlog_2e##S(uint32_t scalar[11], uint32_t secret_scalar[11]); \
    uint8_t ctw_sqisign_fp2_dlog_2e_6_bits##S(uint32_t scalar[11], uint32_t secret_scalar[11]); \
    CTW_SQ_FP2_TEST1(sqisign_curve_is_valid##S); \
    uint8_t ctw_sqisign_point_are_equal##S(uint32_t p[44], uint32_t q[44]); \
    uint8_t ctw_sqisign_ladder##S(uint32_t q[44], uint32_t scalar[11]); \
    uint8_t ctw_sqisign_ladder_4_bits##S(uint32_t q[44], uint32_t scalar[11]); \
    uint8_t ctw_sqisign_ladder3pt##S(uint32_t r[44], uint32_t scalar[11]); \
    uint8_t ctw_sqisign_ladder3pt_4_bits##S(uint32_t r[44], uint32_t scalar[11]); \
    uint8_t ctw_sqisign_biscalar_mul##S(uint32_t r[44], uint32_t m[11], uint32_t n[11]); \
    uint8_t ctw_sqisign_biscalar_mul_2_bits##S(uint32_t r[44], uint32_t m[11], uint32_t n[11]); \
    uint8_t ctw_sqisign_normalize_montgomery##S(uint32_t a[22], uint32_t p[44]); \
    uint8_t ctw_sqisign_isogeny_chain##S(uint32_t normalized_a[22], uint32_t codomain[44], uint32_t scalar[11]);

CTW_SQISIGN_DECLARE()
CTW_SQISIGN_DECLARE(_not_constant_time)

// functions without variable-time sibling
CTW_SQ_FP_UNARY(sqisign_fp_sqr);
CTW_SQ_FP_UNARY(sqisign_fp_to_montgomery);
CTW_SQ_FP_UNARY(sqisign_fp_from_montgomery);
CTW_SQ_FP_UNARY(sqisign_fp_exp3div4);
CTW_SQ_FP_UNARY(sqisign_fp_sqrt);
uint8_t ctw_sqisign_fp_set_small(uint32_t c[11], uint32_t small);
uint8_t ctw_sqisign_fp_encode(uint8_t bytes[41], uint32_t a[11]);
uint8_t ctw_sqisign_fp_decode(uint32_t a[11], uint8_t bytes[41]);
CTW_SQ_FP2_BINARY(sqisign_fp2_add);
CTW_SQ_FP2_BINARY(sqisign_fp2_sub);
CTW_SQ_FP2_BINARY(sqisign_fp2_mul);
CTW_SQ_FP2_UNARY(sqisign_fp2_neg);
CTW_SQ_FP2_UNARY(sqisign_fp2_conjugate);
CTW_SQ_FP2_UNARY(sqisign_fp2_sqr);
CTW_SQ_FP2_UNARY(sqisign_fp2_inv);
CTW_SQ_FP2_TEST1(sqisign_fp2_is_zero);
CTW_SQ_FP2_TEST1(sqisign_fp2_is_square);
CTW_SQ_FP2_TEST2(sqisign_fp2_are_equal);
CTW_SQ_FP2_COND(sqisign_fp2_conditional_copy);
CTW_SQ_FP2_COND(sqisign_fp2_conditional_swap);
uint8_t ctw_sqisign_fp2_set_small(uint32_t c[22], uint32_t small);
uint8_t ctw_sqisign_fp2_encode(uint8_t bytes[82], uint32_t a[22]);
uint8_t ctw_sqisign_fp2_decode(uint32_t a[22], uint8_t bytes[82]);
uint8_t ctw_sqisign_curve_from_a(uint32_t curve[44], uint32_t a[22]);
uint8_t ctw_sqisign_curve_to_a(uint32_t a[22], uint32_t curve[44]);
uint8_t ctw_sqisign_curve_normalize(uint32_t curve[44]);
uint8_t ctw_sqisign_curve_j_invariant(uint32_t j[22], uint32_t curve[44]);
uint8_t ctw_sqisign_curve_has_point_with_x(uint32_t curve[44], uint32_t x[22]);
uint8_t ctw_sqisign_point_from_x(uint32_t p[44], uint32_t x[22]);
uint8_t ctw_sqisign_point_set_to_infinity(uint32_t p[44]);
uint8_t ctw_sqisign_point_normalize(uint32_t p[44]);
uint8_t ctw_sqisign_point_is_infinity(uint32_t p[44]);
uint8_t ctw_sqisign_point_conditional_copy(uint32_t q[44], uint32_t p[44], uint32_t bit);
uint8_t ctw_sqisign_point_conditional_swap(uint32_t p[44], uint32_t q[44], uint32_t bit);
uint8_t ctw_sqisign_point_has_order_two(uint32_t p[44], uint32_t curve[44]);
uint8_t ctw_sqisign_point_has_order_four(uint32_t p[44], uint32_t curve[44]);
uint8_t ctw_sqisign_xdbl(uint32_t q[44], uint32_t p[44], uint32_t curve[44]);
uint8_t ctw_sqisign_xadd(uint32_t r[44], uint32_t p[44], uint32_t q[44], uint32_t p_minus_q[44]);
uint8_t ctw_sqisign_xdbladd(uint32_t r[44], uint32_t s[44], uint32_t p[44], uint32_t q[44], uint32_t p_minus_q[44], uint32_t curve[44]);
uint8_t ctw_sqisign_xdbl_iter(uint32_t q[44], uint32_t p[44], uint32_t curve[44]);
uint8_t ctw_sqisign_isogeny2_codomain(uint32_t codomain[44], uint32_t kernel[44]);
uint8_t ctw_sqisign_isogeny2_eval(uint32_t image[44], uint32_t p[44], uint32_t kernel[44]);
uint8_t ctw_sqisign_isogeny4_codomain(uint32_t codomain[44], uint32_t isogeny[66], uint32_t kernel[44]);
uint8_t ctw_sqisign_isogeny4_eval(uint32_t image[44], uint32_t p[44], uint32_t isogeny[66]);
uint8_t ctw_sqisign_curve_move_four_torsion(uint32_t new_curve[44], uint32_t point[44], uint32_t four_torsion[44], uint32_t curve[44]);

#endif //CT_ALGO_CTW_SQISIGN_H
