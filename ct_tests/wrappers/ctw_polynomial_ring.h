#ifndef CT_ALGO_CTW_POLYNOMIAL_RING_H
#define CT_ALGO_CTW_POLYNOMIAL_RING_H

// Wrappers used by the constant-time tests (ct_tests) for the module polynomial_ring.
// A polynomial is an array of 256 coefficients of 16 bits.

#include <stdint.h>

uint8_t ctw_polynomial_ring_add(int16_t c[256], int16_t a[256], int16_t b[256]);
uint8_t ctw_polynomial_ring_sub(int16_t c[256], int16_t a[256], int16_t b[256]);
uint8_t ctw_polynomial_ring_reduce(int16_t a[256]);
uint8_t ctw_polynomial_ring_to_canonical(int16_t a[256]);
uint8_t ctw_polynomial_ring_are_equal(int16_t a[256], int16_t b[256]);
uint8_t ctw_polynomial_ring_are_equal_not_constant_time(int16_t a[256], int16_t b[256]);
uint8_t ctw_polynomial_ring_ntt(int16_t a[256]);
uint8_t ctw_polynomial_ring_inverse_ntt(int16_t a[256]);
uint8_t ctw_polynomial_ring_mul_ntt_domain(int16_t c[256], int16_t a[256], int16_t b[256]);
uint8_t ctw_polynomial_ring_mul(int16_t c[256], int16_t a[256], int16_t b[256]);
uint8_t ctw_polynomial_ring_mul_schoolbook(int16_t c[256], int16_t a[256], int16_t b[256]);
uint8_t ctw_polynomial_ring_mul_schoolbook_not_constant_time(int16_t c[256], int16_t a[256], int16_t b[256]);
uint64_t ctw_polynomial_ring_cyclic_mul(uint64_t a, uint64_t b);
uint64_t ctw_polynomial_ring_cyclic_mul_not_constant_time(uint64_t a, uint64_t b);
uint64_t ctw_polynomial_ring_cyclic_mul_sparse_not_constant_time(uint64_t a, uint8_t support[5]);

#endif //CT_ALGO_CTW_POLYNOMIAL_RING_H
