#ifndef CT_ALGO_POLYNOMIAL_RING_H
#define CT_ALGO_POLYNOMIAL_RING_H

#include <stdint.h>

// DEFINITIONS

// The ring Z_q[x] / (x^n + 1), with n = 256 and q = 3329 (the ring of ML-KEM)
#define POLYNOMIAL_RING_DEGREE 256u
#define POLYNOMIAL_RING_MODULUS 3329
// q^(-1) mod 2^16, as a signed 16-bit integer
#define POLYNOMIAL_RING_INVERSE_OF_MODULUS (-3327)
// 2^16 mod q
#define POLYNOMIAL_RING_MONTGOMERY_FACTOR 2285
// 2^32 mod q
#define POLYNOMIAL_RING_MONTGOMERY_FACTOR_SQUARED 1353

// The ring GF(2)[x] / (x^n - 1), with n = 61
#define POLYNOMIAL_RING_CYCLIC_DEGREE 61u
#define POLYNOMIAL_RING_CYCLIC_MASK ((1ull << POLYNOMIAL_RING_CYCLIC_DEGREE) - 1ull)

// Types

typedef struct {
    int16_t coefficients[POLYNOMIAL_RING_DEGREE];
} polynomial_ring_element_t;

// Print functions

void polynomial_ring_print_element(const polynomial_ring_element_t *a);

// Coefficient arithmetic

// return a * 2^(-16) mod q, in the interval (-q, q), for |a| < q * 2^15
int16_t polynomial_ring_montgomery_reduce(int32_t a);

// return a mod q, in the interval [-(q-1)/2, (q-1)/2]
int16_t polynomial_ring_barrett_reduce(int16_t a);

// return a mod q, in the interval [0, q), for a in (-q, q)
int16_t polynomial_ring_to_positive(int16_t a);

// return a * b * 2^(-16) mod q
int16_t polynomial_ring_coefficient_mul(int16_t a, int16_t b);

// Polynomial arithmetic

// c = a + b, without modular reduction
uint8_t polynomial_ring_add(polynomial_ring_element_t *c, const polynomial_ring_element_t *a, const polynomial_ring_element_t *b);

// c = a - b, without modular reduction
uint8_t polynomial_ring_sub(polynomial_ring_element_t *c, const polynomial_ring_element_t *a, const polynomial_ring_element_t *b);

// reduce all the coefficients of a to the interval [-(q-1)/2, (q-1)/2]
uint8_t polynomial_ring_reduce(polynomial_ring_element_t *a);

// reduce all the coefficients of a to the interval [0, q)
uint8_t polynomial_ring_to_canonical(polynomial_ring_element_t *a);

// return 1 if a = b, 0 otherwise (coefficients are compared as integers)
uint8_t polynomial_ring_are_equal(const polynomial_ring_element_t *a, const polynomial_ring_element_t *b);

// c = a * b mod (x^n + 1), with the school book method
uint8_t polynomial_ring_mul_schoolbook(polynomial_ring_element_t *c, const polynomial_ring_element_t *a, const polynomial_ring_element_t *b);

// in-place number theoretic transform
uint8_t polynomial_ring_ntt(polynomial_ring_element_t *a);

// in-place inverse number theoretic transform, with multiplication by 2^16
uint8_t polynomial_ring_inverse_ntt(polynomial_ring_element_t *a);

// c = a * b * 2^(-16), for a and b in the NTT domain
uint8_t polynomial_ring_mul_ntt_domain(polynomial_ring_element_t *c, const polynomial_ring_element_t *a, const polynomial_ring_element_t *b);

// c = a * b mod (x^n + 1), with the number theoretic transform
uint8_t polynomial_ring_mul(polynomial_ring_element_t *c, const polynomial_ring_element_t *a, const polynomial_ring_element_t *b);

// Binary cyclic ring

// return a * b mod (x^61 - 1), for binary polynomials a and b of degree less than 61
uint64_t polynomial_ring_cyclic_mul(uint64_t a, uint64_t b);

// return a * b mod (x^61 - 1), where b = sum of x^support[i] is given by the list of its nonzero terms
uint64_t polynomial_ring_cyclic_mul_sparse_not_constant_time(uint64_t a, const uint8_t *support, uint8_t weight);

// Variable-time counterparts
// Each function below has the same inputs as the constant-time function with the same name (without the suffix),
// and is written in the natural way. They are here to be compared, not to be used.
// The outputs are the same, except for polynomial_ring_montgomery_reduce and polynomial_ring_coefficient_mul:
// their counterparts return a value in the same class modulo q, which may be a different representative in (-q, q).

int16_t polynomial_ring_montgomery_reduce_not_constant_time(int32_t a);
int16_t polynomial_ring_barrett_reduce_not_constant_time(int16_t a);
int16_t polynomial_ring_to_positive_not_constant_time(int16_t a);
int16_t polynomial_ring_coefficient_mul_not_constant_time(int16_t a, int16_t b);
uint8_t polynomial_ring_are_equal_not_constant_time(const polynomial_ring_element_t *a, const polynomial_ring_element_t *b);
uint8_t polynomial_ring_mul_schoolbook_not_constant_time(polynomial_ring_element_t *c, const polynomial_ring_element_t *a, const polynomial_ring_element_t *b);
uint64_t polynomial_ring_cyclic_mul_not_constant_time(uint64_t a, uint64_t b);

// number of products of coefficients computed by the last call to polynomial_ring_mul_schoolbook_not_constant_time
uint32_t polynomial_ring_not_constant_time_operation_count(void);

#endif //CT_ALGO_POLYNOMIAL_RING_H
