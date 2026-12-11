#ifndef CT_ALGO_SQISIGN_H
#define CT_ALGO_SQISIGN_H

#include <stdint.h>

// Building blocks of SQIsign, for the parameters of NIST security level 1 of the round-3 submission
// ("SQIsign, Algorithm specifications and supporting documentation", version 3.0, 1 September 2026,
// https://sqisign.org): the prime is p = 3 * 2^324 - 1.
// This module is NOT an implementation of the signature scheme: it contains the field arithmetic, the x-only
// arithmetic of Montgomery curves, the isogenies of degree 2 and 4, the chains of 4-isogenies and the discrete
// logarithm in the group of 2^e-th roots of unity. The quaternion side of the signature (ideals, lattice
// reduction, norm equations, ideal-to-isogeny translation) and the isogenies of dimension 2 are not implemented.
// It depends on the module utils only.

// DEFINITIONS

#define SQISIGN_FP_NUMBER_OF_WORDS 11u
// size of the canonical encoding of an element of GF(p): 326 bits
#define SQISIGN_FP_BYTE_SIZE 41u
#define SQISIGN_FP2_BYTE_SIZE 82u
// p + 1 = 3 * 2^324
#define SQISIGN_TORSION_EVEN_POWER 324u
// a scalar is an array of 11 words of 32 bits, least significant word first
#define SQISIGN_SCALAR_NUMBER_OF_WORDS 11u
#define SQISIGN_SCALAR_MAX_BIT_SIZE 352u
// maximal number of points evaluated by a chain of isogenies
#define SQISIGN_CHAIN_MAX_NUMBER_OF_POINTS 3u

// Types

// an element of GF(p), stored as 11 words of 32 bits, least significant word first.
// The value held is the Montgomery representation a * 2^352 mod p, always in [0, p)
typedef struct {
    uint32_t value[SQISIGN_FP_NUMBER_OF_WORDS];
} sqisign_fp_t;

// an element re + i * im of GF(p^2) = GF(p)[i] / (i^2 + 1)
typedef struct {
    sqisign_fp_t re, im;
} sqisign_fp2_t;

// a point of a Montgomery curve, known by its abscissa x = X / Z; the point at infinity is (1 : 0)
typedef struct {
    sqisign_fp2_t x, z;
} sqisign_point_t;

// the Montgomery curve C y^2 = C x^3 + A x^2 + C x, held as (A24 : C24) = (A + 2C : 4C)
typedef struct {
    sqisign_fp2_t a24, c24;
} sqisign_curve_t;

// constants of an isogeny of degree 4, computed with its codomain and used to evaluate it
typedef struct {
    sqisign_fp2_t k[3];
} sqisign_isogeny4_t;

// Print functions

void sqisign_fp_print(const sqisign_fp_t *a);
void sqisign_fp2_print(const sqisign_fp2_t *a);

// GF(p)
// Unless stated otherwise, the functions return SUCCESS and write the result through the first argument,
// which may be one of the operands.

// c = a + b
uint8_t sqisign_fp_add(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b);
// c = a - b
uint8_t sqisign_fp_sub(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b);
// c = -a
uint8_t sqisign_fp_neg(sqisign_fp_t *c, const sqisign_fp_t *a);
// c = a * b (Montgomery multiplication: the three values are Montgomery representations)
uint8_t sqisign_fp_mul(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b);
// c = a^2
uint8_t sqisign_fp_sqr(sqisign_fp_t *c, const sqisign_fp_t *a);
// c = Montgomery representation of the integer held by a, which must be in [0, p)
uint8_t sqisign_fp_to_montgomery(sqisign_fp_t *c, const sqisign_fp_t *a);
// c = the integer in [0, p) represented by a
uint8_t sqisign_fp_from_montgomery(sqisign_fp_t *c, const sqisign_fp_t *a);
// c = a small integer
uint8_t sqisign_fp_set_small(sqisign_fp_t *c, uint32_t small);
// canonical encoding: the integer in [0, p), 41 bytes, least significant byte first
uint8_t sqisign_fp_encode(uint8_t bytes[SQISIGN_FP_BYTE_SIZE], const sqisign_fp_t *a);
// return 1 if the bytes are the canonical encoding of an element, which is written in a;
// return 0 otherwise, and a = 0
uint8_t sqisign_fp_decode(sqisign_fp_t *a, const uint8_t bytes[SQISIGN_FP_BYTE_SIZE]);
// return 1 if a = 0, 0 otherwise
uint8_t sqisign_fp_is_zero(const sqisign_fp_t *a);
// return 1 if a = b, 0 otherwise
uint8_t sqisign_fp_are_equal(const sqisign_fp_t *a, const sqisign_fp_t *b);
// if bit != 0 then b = a
uint8_t sqisign_fp_conditional_copy(sqisign_fp_t *b, const sqisign_fp_t *a, uint32_t bit);
// if bit != 0 then (a, b) = (b, a)
uint8_t sqisign_fp_conditional_swap(sqisign_fp_t *a, sqisign_fp_t *b, uint32_t bit);
// c = a^((p - 3) / 4), the exponentiation from which the inverse, the Legendre symbol and the square root are derived
uint8_t sqisign_fp_exp3div4(sqisign_fp_t *c, const sqisign_fp_t *a);
// c = a^(-1) (the inverse of 0 is 0)
uint8_t sqisign_fp_inv(sqisign_fp_t *c, const sqisign_fp_t *a);
// return 1 if a is a square (0 is a square), 0 otherwise
uint8_t sqisign_fp_is_square(const sqisign_fp_t *a);
// c = a^((p + 1) / 4), which is a square root of a when a is a square
uint8_t sqisign_fp_sqrt(sqisign_fp_t *c, const sqisign_fp_t *a);

// GF(p^2)

uint8_t sqisign_fp2_add(sqisign_fp2_t *c, const sqisign_fp2_t *a, const sqisign_fp2_t *b);
uint8_t sqisign_fp2_sub(sqisign_fp2_t *c, const sqisign_fp2_t *a, const sqisign_fp2_t *b);
uint8_t sqisign_fp2_neg(sqisign_fp2_t *c, const sqisign_fp2_t *a);
// c = re - i * im, which is also a^p
uint8_t sqisign_fp2_conjugate(sqisign_fp2_t *c, const sqisign_fp2_t *a);
uint8_t sqisign_fp2_mul(sqisign_fp2_t *c, const sqisign_fp2_t *a, const sqisign_fp2_t *b);
uint8_t sqisign_fp2_sqr(sqisign_fp2_t *c, const sqisign_fp2_t *a);
// c = a^(-1) (the inverse of 0 is 0)
uint8_t sqisign_fp2_inv(sqisign_fp2_t *c, const sqisign_fp2_t *a);
// c = small
uint8_t sqisign_fp2_set_small(sqisign_fp2_t *c, uint32_t small);
uint8_t sqisign_fp2_is_zero(const sqisign_fp2_t *a);
uint8_t sqisign_fp2_are_equal(const sqisign_fp2_t *a, const sqisign_fp2_t *b);
uint8_t sqisign_fp2_conditional_copy(sqisign_fp2_t *b, const sqisign_fp2_t *a, uint32_t bit);
uint8_t sqisign_fp2_conditional_swap(sqisign_fp2_t *a, sqisign_fp2_t *b, uint32_t bit);
// return 1 if a is a square in GF(p^2), 0 otherwise
uint8_t sqisign_fp2_is_square(const sqisign_fp2_t *a);
// c = the square root of a chosen by the algorithm Fp2SQRT of the specification, when a is a square
// (when a is not a square, c is not a square root: test c^2 = a, or call sqisign_fp2_is_square)
uint8_t sqisign_fp2_sqrt(sqisign_fp2_t *c, const sqisign_fp2_t *a);
// return 1 if a < b for the order of the specification (imaginary parts first, then real parts, as integers
// in [0, p)), 0 otherwise
uint8_t sqisign_fp2_is_less_than(const sqisign_fp2_t *a, const sqisign_fp2_t *b);
// encoding of the real part followed by the encoding of the imaginary part
uint8_t sqisign_fp2_encode(uint8_t bytes[SQISIGN_FP2_BYTE_SIZE], const sqisign_fp2_t *a);
// return 1 if both parts are canonical encodings, 0 otherwise
uint8_t sqisign_fp2_decode(sqisign_fp2_t *a, const uint8_t bytes[SQISIGN_FP2_BYTE_SIZE]);

// Discrete logarithm in the group of 2^e-th roots of unity, by the algorithm of Pohlig and Hellman:
// scalar = a in [0, 2^e) such that f = g^a, where g has order 2^e and g_inverse = g^(-1); e <= 324 is public.
// Return 1 if f is a power of g, 0 otherwise (the scalar is then meaningless)
uint8_t sqisign_fp2_dlog_2e(uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS], const sqisign_fp2_t *f,
                            const sqisign_fp2_t *g_inverse, uint16_t e);

// Montgomery curves, x-only arithmetic

// curve of affine coefficient a: (A24 : C24) = (a + 2 : 4)
uint8_t sqisign_curve_from_a(sqisign_curve_t *curve, const sqisign_fp2_t *a);
// a = A / C = (4 A24 - 2 C24) / C24
uint8_t sqisign_curve_to_a(sqisign_fp2_t *a, const sqisign_curve_t *curve);
// (A24 : C24) = (A24 / C24 : 1)
uint8_t sqisign_curve_normalize(sqisign_curve_t *curve);
// return 1 if a is the coefficient of an elliptic curve (a^2 != 4), 0 otherwise
uint8_t sqisign_curve_is_valid(const sqisign_fp2_t *a);
// j = 256 (A^2 - 3 C^2)^3 / (C^4 (A^2 - 4 C^2))
uint8_t sqisign_curve_j_invariant(sqisign_fp2_t *j, const sqisign_curve_t *curve);
// return 1 if x is the abscissa of a point of the curve defined over GF(p^2), 0 if it belongs to its twist
uint8_t sqisign_curve_has_point_with_x(const sqisign_curve_t *curve, const sqisign_fp2_t *x);

// p = (x : 1)
uint8_t sqisign_point_from_x(sqisign_point_t *p, const sqisign_fp2_t *x);
// p = (1 : 0)
uint8_t sqisign_point_set_to_infinity(sqisign_point_t *p);
// (X : Z) = (X / Z : 1); the point at infinity becomes (0 : 0)
uint8_t sqisign_point_normalize(sqisign_point_t *p);
// return 1 if p is the point at infinity, 0 otherwise
uint8_t sqisign_point_is_infinity(const sqisign_point_t *p);
// return 1 if p and q have the same abscissa (or are both the point at infinity), 0 otherwise
uint8_t sqisign_point_are_equal(const sqisign_point_t *p, const sqisign_point_t *q);
uint8_t sqisign_point_conditional_copy(sqisign_point_t *q, const sqisign_point_t *p, uint32_t bit);
uint8_t sqisign_point_conditional_swap(sqisign_point_t *p, sqisign_point_t *q, uint32_t bit);
// return 1 if p has order exactly 2, 0 otherwise
uint8_t sqisign_point_has_order_two(const sqisign_point_t *p, const sqisign_curve_t *curve);
// return 1 if p has order exactly 4, 0 otherwise
uint8_t sqisign_point_has_order_four(const sqisign_point_t *p, const sqisign_curve_t *curve);

// q = [2] p (xDBL)
uint8_t sqisign_xdbl(sqisign_point_t *q, const sqisign_point_t *p, const sqisign_curve_t *curve);
// r = p + q, where p_minus_q = p - q is neither the point at infinity nor (0 : 1) (xADD)
uint8_t sqisign_xadd(sqisign_point_t *r, const sqisign_point_t *p, const sqisign_point_t *q, const sqisign_point_t *p_minus_q);
// r = [2] p and s = p + q (xDBLADD)
uint8_t sqisign_xdbladd(sqisign_point_t *r, sqisign_point_t *s, const sqisign_point_t *p, const sqisign_point_t *q,
                        const sqisign_point_t *p_minus_q, const sqisign_curve_t *curve);
// q = [2^n] p, for a public n
uint8_t sqisign_xdbl_iter(sqisign_point_t *q, const sqisign_point_t *p, const sqisign_curve_t *curve, uint16_t n);
// q = [scalar] p, for a secret scalar of (public) size bits <= 352 (Montgomery ladder).
// p is the difference of the additions: it must be neither the point at infinity nor (0 : 1)
uint8_t sqisign_ladder(sqisign_point_t *q, const sqisign_point_t *p, const uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                       uint16_t bits, const sqisign_curve_t *curve);
// r = p + [scalar] q, from p, q and p - q (three-point ladder)
uint8_t sqisign_ladder3pt(sqisign_point_t *r, const sqisign_point_t *p, const sqisign_point_t *q, const sqisign_point_t *p_minus_q,
                          const uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS], uint16_t bits, const sqisign_curve_t *curve);
// r = [m] p + [n] q, from p, q and p - q, for two secret scalars smaller than 2^bits (LadderBiscalar).
// The algorithm replaces an even scalar s by s - 1 modulo 2^bits: when a scalar is zero, the result is correct
// only if the order of p and q divides 2^bits (the use of the specification: a basis of the 2^bits-torsion).
// Return 1 if the formulas apply (no coordinate of p, q, p - q, p + q is zero), 0 otherwise
uint8_t sqisign_biscalar_mul(sqisign_point_t *r, const sqisign_point_t *p, const sqisign_point_t *q, const sqisign_point_t *p_minus_q,
                             const uint32_t m[SQISIGN_SCALAR_NUMBER_OF_WORDS], const uint32_t n[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                             uint16_t bits, const sqisign_curve_t *curve);

// Isogenies

// isogeny of degree 2 whose kernel is generated by the point of order 2 kernel != (0 : 1): its codomain
uint8_t sqisign_isogeny2_codomain(sqisign_curve_t *codomain, const sqisign_point_t *kernel);
// image of p by the isogeny of degree 2 of kernel <kernel>
uint8_t sqisign_isogeny2_eval(sqisign_point_t *image, const sqisign_point_t *p, const sqisign_point_t *kernel);
// isogeny of degree 4 whose kernel is generated by the point of order 4 kernel, with [2] kernel != (0 : 1):
// its codomain and the constants of its evaluation (FourIsogenyCodomain)
uint8_t sqisign_isogeny4_codomain(sqisign_curve_t *codomain, sqisign_isogeny4_t *isogeny, const sqisign_point_t *kernel);
// image of p (FourIsogenyEval)
uint8_t sqisign_isogeny4_eval(sqisign_point_t *image, const sqisign_point_t *p, const sqisign_isogeny4_t *isogeny);
// canonical Montgomery coefficient of a curve, from one of its points of order 4, p != (+-1 : 1): the largest of
// its six Montgomery coefficients (NormalizeMontgomery). Return 1 on success, 0 if the point is not valid
uint8_t sqisign_normalize_montgomery(sqisign_fp2_t *a, const sqisign_point_t *p);
// model of the curve in which the point of order 4 four_torsion is above (0 : 1), that is has abscissa 1,
// and images of number_of_points points in this model
uint8_t sqisign_curve_move_four_torsion(sqisign_curve_t *new_curve, sqisign_point_t *points, uint8_t number_of_points,
                                        const sqisign_point_t *four_torsion, const sqisign_curve_t *curve);
// Chain of length / 2 - 1 isogenies of degree 4 (TwoIsogenyChain): kernel is a point of order 2^length of curve,
// length is even, public, 4 <= length <= 324, and [2^(length - 1)] kernel != (0 : 1).
// The isogeny has degree 2^(length - 2) and kernel <[4] kernel>.
// codomain = its codomain, in the model given by the formulas; points = images of number_of_points <= 3 points
// (in place); four_torsion = image of kernel, a point of order 4 of the codomain;
// normalized_a = canonical coefficient of the codomain (another model of the same curve).
// Return 1 if the kernel is valid, 0 otherwise
uint8_t sqisign_isogeny_chain(sqisign_fp2_t *normalized_a, sqisign_curve_t *codomain, sqisign_point_t *points,
                              uint8_t number_of_points, sqisign_point_t *four_torsion, const sqisign_point_t *kernel,
                              const sqisign_curve_t *curve, uint16_t length);

// Variable-time counterparts
// Each function below has the same inputs and outputs as the constant-time function with the same name
// (without the suffix), and is written in the natural way. They are here to be compared, not to be used.

uint8_t sqisign_fp_add_not_constant_time(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b);
uint8_t sqisign_fp_sub_not_constant_time(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b);
uint8_t sqisign_fp_neg_not_constant_time(sqisign_fp_t *c, const sqisign_fp_t *a);
uint8_t sqisign_fp_mul_not_constant_time(sqisign_fp_t *c, const sqisign_fp_t *a, const sqisign_fp_t *b);
uint8_t sqisign_fp_is_zero_not_constant_time(const sqisign_fp_t *a);
uint8_t sqisign_fp_are_equal_not_constant_time(const sqisign_fp_t *a, const sqisign_fp_t *b);
uint8_t sqisign_fp_conditional_copy_not_constant_time(sqisign_fp_t *b, const sqisign_fp_t *a, uint32_t bit);
uint8_t sqisign_fp_conditional_swap_not_constant_time(sqisign_fp_t *a, sqisign_fp_t *b, uint32_t bit);
uint8_t sqisign_fp_inv_not_constant_time(sqisign_fp_t *c, const sqisign_fp_t *a);
uint8_t sqisign_fp_is_square_not_constant_time(const sqisign_fp_t *a);
uint8_t sqisign_fp2_sqrt_not_constant_time(sqisign_fp2_t *c, const sqisign_fp2_t *a);
uint8_t sqisign_fp2_is_less_than_not_constant_time(const sqisign_fp2_t *a, const sqisign_fp2_t *b);
uint8_t sqisign_fp2_dlog_2e_not_constant_time(uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS], const sqisign_fp2_t *f,
                                              const sqisign_fp2_t *g_inverse, uint16_t e);
uint8_t sqisign_curve_is_valid_not_constant_time(const sqisign_fp2_t *a);
uint8_t sqisign_point_are_equal_not_constant_time(const sqisign_point_t *p, const sqisign_point_t *q);
uint8_t sqisign_ladder_not_constant_time(sqisign_point_t *q, const sqisign_point_t *p, const uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                                         uint16_t bits, const sqisign_curve_t *curve);
uint8_t sqisign_ladder3pt_not_constant_time(sqisign_point_t *r, const sqisign_point_t *p, const sqisign_point_t *q,
                                            const sqisign_point_t *p_minus_q, const uint32_t scalar[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                                            uint16_t bits, const sqisign_curve_t *curve);
uint8_t sqisign_biscalar_mul_not_constant_time(sqisign_point_t *r, const sqisign_point_t *p, const sqisign_point_t *q,
                                               const sqisign_point_t *p_minus_q, const uint32_t m[SQISIGN_SCALAR_NUMBER_OF_WORDS],
                                               const uint32_t n[SQISIGN_SCALAR_NUMBER_OF_WORDS], uint16_t bits,
                                               const sqisign_curve_t *curve);
uint8_t sqisign_normalize_montgomery_not_constant_time(sqisign_fp2_t *a, const sqisign_point_t *p);
uint8_t sqisign_isogeny_chain_not_constant_time(sqisign_fp2_t *normalized_a, sqisign_curve_t *codomain, sqisign_point_t *points,
                                                uint8_t number_of_points, sqisign_point_t *four_torsion,
                                                const sqisign_point_t *kernel, const sqisign_curve_t *curve, uint16_t length);

// number of data-dependent operations of the last call to one of the variable-time functions (for the examples):
// iterations of the Euclidean algorithms (inversion, Legendre symbol, double-scalar multiplication),
// multiplications of the discrete logarithm
uint32_t sqisign_not_constant_time_operation_count(void);

#endif //CT_ALGO_SQISIGN_H
