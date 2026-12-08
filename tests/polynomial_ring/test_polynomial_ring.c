#include <stdio.h>
#include <stdlib.h>
#include "../../main/constants.h"
#include "test_polynomial_ring.h"

#define NUMBER_OF_TESTS 20
#define Q POLYNOMIAL_RING_MODULUS

// mathematical (non negative) remainder
static int32_t mod_q(int64_t a) {
    return (int32_t) (((a % Q) + Q) % Q);
}

// random polynomial with coefficients in (-q, q)
static void random_element_not_secure(polynomial_ring_element_t *a) {
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        a->coefficients[i] = (int16_t) (rand() % (2 * Q - 1) - (Q - 1));
}

int8_t test_polynomial_ring_montgomery_reduce() {
    // 2^(-16) mod q = 169
    const int64_t r_inverse = 169;
    int32_t a;
    int16_t result;

    if (mod_q(r_inverse * 65536) != 1)
        return TEST_FAILURE;
    // the whole range of valid inputs, with a step coprime with q and with 2^16
    for (a = -Q * 32768 + 1; a < Q * 32768; a += 97) {
        result = polynomial_ring_montgomery_reduce(a);
        if (result <= -Q || result >= Q || mod_q(result) != mod_q(a * r_inverse)) {
            printf("\na = %d, result = %d\n", a, result);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_polynomial_ring_barrett_reduce() {
    int16_t result;

    // all the 16-bit inputs
    for (int32_t a = INT16_MIN; a <= INT16_MAX; ++a) {
        result = polynomial_ring_barrett_reduce((int16_t) a);
        if (result < -(Q - 1) / 2 || result > (Q - 1) / 2 || mod_q(result) != mod_q(a)) {
            printf("\na = %d, result = %d\n", a, result);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_polynomial_ring_to_positive() {
    int16_t result;

    for (int16_t a = -Q + 1; a < Q; ++a) {
        result = polynomial_ring_to_positive(a);
        if (result < 0 || result >= Q || result != mod_q(a))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_polynomial_ring_ntt_then_inverse_ntt() {
    polynomial_ring_element_t a, b;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        random_element_not_secure(&a);
        b = a;
        polynomial_ring_ntt(&b);
        polynomial_ring_reduce(&b);
        polynomial_ring_inverse_ntt(&b);
        // the inverse transform multiplies by 2^16: remove this factor
        for (uint16_t j = 0; j < POLYNOMIAL_RING_DEGREE; ++j)
            b.coefficients[j] = polynomial_ring_montgomery_reduce(b.coefficients[j]);
        polynomial_ring_to_canonical(&a);
        polynomial_ring_to_canonical(&b);
        if (!polynomial_ring_are_equal(&a, &b))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// x^(n-1) * x = x^n = -1
int8_t test_polynomial_ring_mul_x_to_the_power_of_n() {
    polynomial_ring_element_t a = {{0}}, b = {{0}}, c, expected = {{0}};

    a.coefficients[POLYNOMIAL_RING_DEGREE - 1] = 1;
    b.coefficients[1] = 1;
    expected.coefficients[0] = Q - 1;

    polynomial_ring_mul(&c, &a, &b);
    if (!polynomial_ring_are_equal(&c, &expected))
        return TEST_FAILURE;
    polynomial_ring_mul_schoolbook(&c, &a, &b);
    if (!polynomial_ring_are_equal(&c, &expected))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_polynomial_ring_mul_equals_mul_schoolbook() {
    polynomial_ring_element_t a, b, c_ntt, c_schoolbook;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        random_element_not_secure(&a);
        random_element_not_secure(&b);
        polynomial_ring_mul(&c_ntt, &a, &b);
        polynomial_ring_mul_schoolbook(&c_schoolbook, &a, &b);
        if (!polynomial_ring_are_equal(&c_ntt, &c_schoolbook)) {
            printf("\nNTT multiplication:\n");
            polynomial_ring_print_element(&c_ntt);
            printf("\nschool book multiplication:\n");
            polynomial_ring_print_element(&c_schoolbook);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// lazy reduction: after the 7 layers of the transform, the coefficients are bounded by 8q
int8_t test_polynomial_ring_ntt_coefficients_are_bounded() {
    polynomial_ring_element_t a;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        random_element_not_secure(&a);
        polynomial_ring_ntt(&a);
        for (uint16_t j = 0; j < POLYNOMIAL_RING_DEGREE; ++j) {
            if (a.coefficients[j] <= -8 * Q || a.coefficients[j] >= 8 * Q)
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

static uint64_t random_cyclic_element_not_secure() {
    return (((uint64_t) rand() << 40u) ^ ((uint64_t) rand() << 20u) ^ (uint64_t) rand()) & POLYNOMIAL_RING_CYCLIC_MASK;
}

int8_t test_polynomial_ring_cyclic_mul_is_commutative() {
    for (uint16_t i = 0; i < 1000; ++i) {
        uint64_t a = random_cyclic_element_not_secure();
        uint64_t b = random_cyclic_element_not_secure();
        if (polynomial_ring_cyclic_mul(a, b) != polynomial_ring_cyclic_mul(b, a))
            return TEST_FAILURE;
        // multiplying by 1 is the identity, multiplying by x^60 * x is a full rotation
        if (polynomial_ring_cyclic_mul(a, 1) != a)
            return TEST_FAILURE;
        if (polynomial_ring_cyclic_mul(polynomial_ring_cyclic_mul(a, 1ull << 60u), 2) != a)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_polynomial_ring_cyclic_mul_equals_sparse() {
    uint8_t support[5];
    uint64_t a, b;

    for (uint16_t i = 0; i < 1000; ++i) {
        a = random_cyclic_element_not_secure();
        b = 0;
        // 5 distinct positions, one in each block of 12 coefficients
        for (uint8_t j = 0; j < 5; ++j) {
            support[j] = (uint8_t) (12 * j + rand() % 12);
            b |= 1ull << support[j];
        }
        if (polynomial_ring_cyclic_mul(a, b) != polynomial_ring_cyclic_mul_sparse_not_constant_time(a, support, 5))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// constant-time functions and their variable-time counterparts

int8_t test_polynomial_ring_reductions_pair() {
    // Barrett reduction and conversion to [0, q): identical outputs, on all the inputs
    for (int32_t a = INT16_MIN; a <= INT16_MAX; ++a) {
        if (polynomial_ring_barrett_reduce((int16_t) a) != polynomial_ring_barrett_reduce_not_constant_time((int16_t) a)) {
            printf("\nBarrett reduction of %d\n", a);
            return TEST_FAILURE;
        }
    }
    for (int16_t a = -Q + 1; a < Q; ++a) {
        if (polynomial_ring_to_positive(a) != polynomial_ring_to_positive_not_constant_time(a))
            return TEST_FAILURE;
    }
    // Montgomery reduction: the two outputs are in (-q, q) and in the same class modulo q
    for (int32_t a = -Q * 32768 + 1; a < Q * 32768; a += 97) {
        int16_t r1 = polynomial_ring_montgomery_reduce(a);
        int16_t r2 = polynomial_ring_montgomery_reduce_not_constant_time(a);
        if (r2 <= -Q || r2 >= Q || mod_q(r1) != mod_q(r2))
            return TEST_FAILURE;
    }
    for (int16_t a = -Q + 1; a < Q; a += 7) {
        for (int16_t b = -Q + 1; b < Q; b += 11) {
            if (mod_q(polynomial_ring_coefficient_mul(a, b)) != mod_q(polynomial_ring_coefficient_mul_not_constant_time(a, b)))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_polynomial_ring_are_equal_pair() {
    polynomial_ring_element_t a, b;

    random_element_not_secure(&a);
    b = a;
    if (polynomial_ring_are_equal(&a, &b) != polynomial_ring_are_equal_not_constant_time(&a, &b))
        return TEST_FAILURE;
    // a difference in each position
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i) {
        b.coefficients[i] ^= 1;
        if (polynomial_ring_are_equal(&a, &b) != 0 || polynomial_ring_are_equal_not_constant_time(&a, &b) != 0)
            return TEST_FAILURE;
        b.coefficients[i] ^= 1;
    }
    return TEST_SUCCESS;
}

int8_t test_polynomial_ring_mul_schoolbook_pair() {
    polynomial_ring_element_t a, b, c1, c2;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        random_element_not_secure(&a);
        random_element_not_secure(&b);
        // sparse polynomials with small coefficients, as the secrets of lattice-based schemes, and the zero polynomial
        if (i % 3 == 1) {
            for (uint16_t j = 0; j < POLYNOMIAL_RING_DEGREE; ++j)
                a.coefficients[j] = (int16_t) (rand() % 5 - 2);
        }
        if (i == 2) {
            for (uint16_t j = 0; j < POLYNOMIAL_RING_DEGREE; ++j)
                a.coefficients[j] = 0;
        }
        polynomial_ring_mul_schoolbook(&c1, &a, &b);
        polynomial_ring_mul_schoolbook_not_constant_time(&c2, &a, &b);
        if (!polynomial_ring_are_equal(&c1, &c2))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_polynomial_ring_cyclic_mul_pair() {
    for (uint16_t i = 0; i < 1000; ++i) {
        uint64_t a = random_cyclic_element_not_secure();
        uint64_t b = random_cyclic_element_not_secure();
        if (i == 0) b = 0;
        if (i == 1) b = POLYNOMIAL_RING_CYCLIC_MASK;
        if (polynomial_ring_cyclic_mul(a, b) != polynomial_ring_cyclic_mul_not_constant_time(a, b))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}
