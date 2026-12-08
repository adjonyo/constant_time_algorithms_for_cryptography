#ifndef CT_ALGO_TEST_POLYNOMIAL_RING_H
#define CT_ALGO_TEST_POLYNOMIAL_RING_H

#include "../../src/polynomial_ring/polynomial_ring.h"

int8_t test_polynomial_ring_montgomery_reduce();
int8_t test_polynomial_ring_barrett_reduce();
int8_t test_polynomial_ring_to_positive();

int8_t test_polynomial_ring_ntt_then_inverse_ntt();
int8_t test_polynomial_ring_mul_x_to_the_power_of_n();
int8_t test_polynomial_ring_mul_equals_mul_schoolbook();
int8_t test_polynomial_ring_ntt_coefficients_are_bounded();

int8_t test_polynomial_ring_cyclic_mul_is_commutative();
int8_t test_polynomial_ring_cyclic_mul_equals_sparse();


int8_t test_polynomial_ring_reductions_pair();
int8_t test_polynomial_ring_are_equal_pair();
int8_t test_polynomial_ring_mul_schoolbook_pair();
int8_t test_polynomial_ring_cyclic_mul_pair();

#endif //CT_ALGO_TEST_POLYNOMIAL_RING_H
