#include <stdio.h>
#include "../../main/constants.h"
#include "example_polynomial_ring.h"

int8_t example_polynomial_ring_reductions() {
    const int16_t a = 3000, b = 2000;

    printf("\n");
    printf("q                             = %d\n", POLYNOMIAL_RING_MODULUS);
    printf("a                             = %d\n", a);
    printf("b                             = %d\n", b);
    printf("a + b (not reduced)           = %d\n", a + b);
    printf("a + b (Barrett reduction)     = %d\n", polynomial_ring_barrett_reduce((int16_t) (a + b)));
    printf("a + b (in [0, q))             = %d\n",
           polynomial_ring_to_positive(polynomial_ring_barrett_reduce((int16_t) (a + b))));
    printf("a * b * 2^(-16) (Montgomery)  = %d\n", polynomial_ring_coefficient_mul(a, b));

    return EXAMPLE_SUCCESS;
}

// (1 + x) * (1 + x^255) = 1 + x + x^255 + x^256 = x + x^255
int8_t example_polynomial_ring_mul() {
    polynomial_ring_element_t a = {{0}}, b = {{0}}, c;

    a.coefficients[0] = 1;
    a.coefficients[1] = 1;
    b.coefficients[0] = 1;
    b.coefficients[255] = 1;
    polynomial_ring_mul(&c, &a, &b);
    printf("\n(1 + x) * (1 + x^255) mod (x^256 + 1) =\n");
    polynomial_ring_print_element(&c);

    return EXAMPLE_SUCCESS;
}

// the transform of the polynomial 1 is the constant 1 in each of the 128 factors
int8_t example_polynomial_ring_ntt() {
    polynomial_ring_element_t a = {{0}};

    a.coefficients[0] = 1;
    polynomial_ring_ntt(&a);
    printf("\nNTT(1), first 16 coefficients:\n");
    for (uint8_t i = 0; i < 16; ++i)
        printf("%5d ", a.coefficients[i]);
    printf("\n");

    polynomial_ring_inverse_ntt(&a);
    // the inverse transform multiplies by 2^16: remove the factor
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        a.coefficients[i] = polynomial_ring_montgomery_reduce(a.coefficients[i]);
    polynomial_ring_to_canonical(&a);
    printf("inverse NTT, first 16 coefficients:\n");
    for (uint8_t i = 0; i < 16; ++i)
        printf("%5d ", a.coefficients[i]);
    printf("\n");

    if (a.coefficients[0] == 1 && a.coefficients[1] == 0)
        return EXAMPLE_SUCCESS;
    else
        return EXAMPLE_FAILURE;
}

// (x^60 + 1) * (x + 1) = x^61 + x^60 + x + 1 = x^60 + x mod (x^61 - 1)
int8_t example_polynomial_ring_cyclic_mul() {
    const uint64_t a = (1ull << 60u) | 1ull;
    const uint64_t b = 0x3ull;
    const uint8_t support_of_b[2] = {0, 1};
    uint64_t dense, sparse;

    dense = polynomial_ring_cyclic_mul(a, b);
    sparse = polynomial_ring_cyclic_mul_sparse_not_constant_time(a, support_of_b, 2);
    printf("\na                        = 0x%016llx\n", (unsigned long long) a);
    printf("b                        = 0x%016llx\n", (unsigned long long) b);
    printf("a * b mod (x^61 - 1)     = 0x%016llx\n", (unsigned long long) dense);
    printf("same, sparse reference   = 0x%016llx\n", (unsigned long long) sparse);

    if (dense == sparse && dense == ((1ull << 60u) | 2ull))
        return EXAMPLE_SUCCESS;
    else
        return EXAMPLE_FAILURE;
}

// the school book multiplication which skips the zero coefficients: its amount of work
// reveals how many coefficients of the secret are zero
int8_t example_polynomial_ring_pairs() {
    polynomial_ring_element_t dense, sparse = {{0}}, c1, c2;

    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        dense.coefficients[i] = (int16_t) (1 + (i * 7) % 3000);
    printf("\nschool book multiplication of a secret polynomial by a dense one: products of coefficients computed\n");
    printf("nonzero coefficients of the secret    variable time    constant time    same result\n");
    for (uint16_t weight = 0; weight <= 256; weight += 64) {
        for (uint16_t i = 0; i < weight; ++i)
            sparse.coefficients[i] = (int16_t) ((i % 2) ? 1 : -1);
        polynomial_ring_mul_schoolbook_not_constant_time(&c1, &sparse, &dense);
        polynomial_ring_mul_schoolbook(&c2, &sparse, &dense);
        printf("%3d                                   %5d            65536            %s\n", weight,
               polynomial_ring_not_constant_time_operation_count(), polynomial_ring_are_equal(&c1, &c2) ? "yes" : "NO");
    }
    printf("\nreduction of 5000 modulo q: with the operator %% = %d, with the Barrett reduction = %d\n",
           polynomial_ring_barrett_reduce_not_constant_time(5000), polynomial_ring_barrett_reduce(5000));

    return EXAMPLE_SUCCESS;
}
