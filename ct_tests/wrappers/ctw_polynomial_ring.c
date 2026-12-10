#include "ctw_polynomial_ring.h"
#include "src/polynomial_ring/polynomial_ring.h"

#define P(x) ((polynomial_ring_element_t *) (x))

// bring arbitrary 16-bit coefficients to the interval expected by the functions, with the constant-time reduction
static void reduce(int16_t *a) {
    polynomial_ring_reduce(P(a));
}

uint8_t ctw_polynomial_ring_add(int16_t c[256], int16_t a[256], int16_t b[256]) { reduce(a); reduce(b); return polynomial_ring_add(P(c), P(a), P(b)); }
uint8_t ctw_polynomial_ring_sub(int16_t c[256], int16_t a[256], int16_t b[256]) { reduce(a); reduce(b); return polynomial_ring_sub(P(c), P(a), P(b)); }
uint8_t ctw_polynomial_ring_reduce(int16_t a[256]) { return polynomial_ring_reduce(P(a)); }
uint8_t ctw_polynomial_ring_to_canonical(int16_t a[256]) { return polynomial_ring_to_canonical(P(a)); }
uint8_t ctw_polynomial_ring_are_equal(int16_t a[256], int16_t b[256]) { return polynomial_ring_are_equal(P(a), P(b)); }
uint8_t ctw_polynomial_ring_are_equal_not_constant_time(int16_t a[256], int16_t b[256]) { return polynomial_ring_are_equal_not_constant_time(P(a), P(b)); }
uint8_t ctw_polynomial_ring_ntt(int16_t a[256]) { reduce(a); return polynomial_ring_ntt(P(a)); }
uint8_t ctw_polynomial_ring_inverse_ntt(int16_t a[256]) { reduce(a); return polynomial_ring_inverse_ntt(P(a)); }
uint8_t ctw_polynomial_ring_mul_ntt_domain(int16_t c[256], int16_t a[256], int16_t b[256]) { reduce(a); reduce(b); return polynomial_ring_mul_ntt_domain(P(c), P(a), P(b)); }
uint8_t ctw_polynomial_ring_mul(int16_t c[256], int16_t a[256], int16_t b[256]) { reduce(a); reduce(b); return polynomial_ring_mul(P(c), P(a), P(b)); }
uint8_t ctw_polynomial_ring_mul_schoolbook(int16_t c[256], int16_t a[256], int16_t b[256]) { reduce(a); reduce(b); return polynomial_ring_mul_schoolbook(P(c), P(a), P(b)); }
uint8_t ctw_polynomial_ring_mul_schoolbook_not_constant_time(int16_t c[256], int16_t a[256], int16_t b[256]) { reduce(a); reduce(b); return polynomial_ring_mul_schoolbook_not_constant_time(P(c), P(a), P(b)); }

uint64_t ctw_polynomial_ring_cyclic_mul(uint64_t a, uint64_t b) {
    return polynomial_ring_cyclic_mul(a & POLYNOMIAL_RING_CYCLIC_MASK, b & POLYNOMIAL_RING_CYCLIC_MASK);
}

uint64_t ctw_polynomial_ring_cyclic_mul_not_constant_time(uint64_t a, uint64_t b) {
    return polynomial_ring_cyclic_mul_not_constant_time(a & POLYNOMIAL_RING_CYCLIC_MASK, b & POLYNOMIAL_RING_CYCLIC_MASK);
}

// the positions of the sparse polynomial are secret; they are brought below 32 with a public mask
uint64_t ctw_polynomial_ring_cyclic_mul_sparse_not_constant_time(uint64_t a, uint8_t support[5]) {
    for (uint8_t i = 0; i < 5; ++i)
        support[i] &= 0x1Fu;
    return polynomial_ring_cyclic_mul_sparse_not_constant_time(a & POLYNOMIAL_RING_CYCLIC_MASK, support, 5);
}
