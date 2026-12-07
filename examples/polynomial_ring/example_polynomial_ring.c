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
