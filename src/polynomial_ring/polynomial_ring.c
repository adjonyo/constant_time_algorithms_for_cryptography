#include <stdio.h>
#include <main/constants.h>

#include "polynomial_ring.h"

// zetas[i] = 17^(bit_reverse_7(i)) * 2^16 mod q, where 17 is a primitive 256-th root of unity modulo q
static const int16_t polynomial_ring_zetas[128] = {
        -1044, -758, -359, -1517, 1493, 1422, 287, 202,
        -171, 622, 1577, 182, 962, -1202, -1474, 1468,
        573, -1325, 264, 383, -829, 1458, -1602, -130,
        -681, 1017, 732, 608, -1542, 411, -205, -1571,
        1223, 652, -552, 1015, -1293, 1491, -282, -1544,
        516, -8, -320, -666, -1618, -1162, 126, 1469,
        -853, -90, -271, 830, 107, -1421, -247, -951,
        -398, 961, -1508, -725, 448, -1065, 677, -1275,
        -1103, 430, 555, 843, -1251, 871, 1550, 105,
        422, 587, 177, -235, -291, -460, 1574, 1653,
        -246, 778, 1159, -147, -777, 1483, -602, 1119,
        -1590, 644, -872, 349, 418, 329, -156, -75,
        817, 1097, 603, 610, 1322, -1285, -1465, 384,
        -1215, -136, 1218, -1335, -874, 220, -1187, -1659,
        -1185, -1530, -1278, 794, -1510, -854, -870, 478,
        -108, -308, 996, 991, 958, -1460, 1522, 1628
};

// Print functions

void polynomial_ring_print_element(const polynomial_ring_element_t *a) {
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i) {
        printf("%5d ", a->coefficients[i]);
        if (i % 16 == 15)
            printf("\n");
    }
}

// Coefficient arithmetic

// return a * 2^(-16) mod q, in the interval (-q, q), for |a| < q * 2^15
int16_t polynomial_ring_montgomery_reduce(int32_t a) {
    int16_t t;

    // t = a * q^(-1) mod 2^16, so that a - t * q is a multiple of 2^16
    t = (int16_t) ((int16_t) a * POLYNOMIAL_RING_INVERSE_OF_MODULUS);
    t = (int16_t) ((a - (int32_t) t * POLYNOMIAL_RING_MODULUS) >> 16);
    return t;
}

// return a mod q, in the interval [-(q-1)/2, (q-1)/2]
int16_t polynomial_ring_barrett_reduce(int16_t a) {
    int16_t t;
    // v = round(2^26 / q)
    const int16_t v = ((1 << 26) + POLYNOMIAL_RING_MODULUS / 2) / POLYNOMIAL_RING_MODULUS;

    // t = round(a / q)
    t = (int16_t) (((int32_t) v * a + (1 << 25)) >> 26);
    t = (int16_t) (t * POLYNOMIAL_RING_MODULUS);
    return (int16_t) (a - t);
}

// return a mod q, in the interval [0, q), for a in (-q, q)
int16_t polynomial_ring_to_positive(int16_t a) {
    // a >> 15 is all ones if a is negative, all zeros otherwise
    return (int16_t) (a + ((a >> 15) & POLYNOMIAL_RING_MODULUS));
}

// return a * b * 2^(-16) mod q
int16_t polynomial_ring_coefficient_mul(int16_t a, int16_t b) {
    return polynomial_ring_montgomery_reduce((int32_t) a * b);
}

// Polynomial arithmetic

// c = a + b, without modular reduction
uint8_t polynomial_ring_add(polynomial_ring_element_t *c, const polynomial_ring_element_t *a, const polynomial_ring_element_t *b) {
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        c->coefficients[i] = (int16_t) (a->coefficients[i] + b->coefficients[i]);
    return SUCCESS;
}

// c = a - b, without modular reduction
uint8_t polynomial_ring_sub(polynomial_ring_element_t *c, const polynomial_ring_element_t *a, const polynomial_ring_element_t *b) {
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        c->coefficients[i] = (int16_t) (a->coefficients[i] - b->coefficients[i]);
    return SUCCESS;
}

// reduce all the coefficients of a to the interval [-(q-1)/2, (q-1)/2]
uint8_t polynomial_ring_reduce(polynomial_ring_element_t *a) {
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        a->coefficients[i] = polynomial_ring_barrett_reduce(a->coefficients[i]);
    return SUCCESS;
}

// reduce all the coefficients of a to the interval [0, q)
uint8_t polynomial_ring_to_canonical(polynomial_ring_element_t *a) {
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        a->coefficients[i] = polynomial_ring_to_positive(polynomial_ring_barrett_reduce(a->coefficients[i]));
    return SUCCESS;
}

// return 1 if a = b, 0 otherwise (coefficients are compared as integers)
uint8_t polynomial_ring_are_equal(const polynomial_ring_element_t *a, const polynomial_ring_element_t *b) {
    uint16_t accumulator = 0;

    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        accumulator |= (uint16_t) (a->coefficients[i] ^ b->coefficients[i]);
    return (uint8_t) (0x1u ^ ((uint16_t) (accumulator | (uint16_t) (0u - accumulator)) >> 15u));
}

// c = a * b mod (x^n + 1), with the school book method
// the coefficients of a and b have to be in (-q, q); the coefficients of c are in [0, q)
uint8_t polynomial_ring_mul_schoolbook(polynomial_ring_element_t *c, const polynomial_ring_element_t *a, const polynomial_ring_element_t *b) {
    int16_t accumulator[2 * POLYNOMIAL_RING_DEGREE] = {0};
    int16_t product;

    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i) {
        for (uint16_t j = 0; j < POLYNOMIAL_RING_DEGREE; ++j) {
            // product = a_i * b_j mod q: the product by 2^32 mod q cancels the two factors 2^(-16)
            product = polynomial_ring_coefficient_mul(
                    polynomial_ring_coefficient_mul(a->coefficients[i], b->coefficients[j]),
                    POLYNOMIAL_RING_MONTGOMERY_FACTOR_SQUARED);
            accumulator[i + j] = polynomial_ring_barrett_reduce((int16_t) (accumulator[i + j] + product));
        }
    }
    // x^n = -1
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i) {
        product = polynomial_ring_barrett_reduce((int16_t) (accumulator[i] - accumulator[i + POLYNOMIAL_RING_DEGREE]));
        c->coefficients[i] = polynomial_ring_to_positive(product);
    }
    return SUCCESS;
}

// in-place number theoretic transform
// input in standard order, output in bit-reversed order
// if the input coefficients are bounded by q in absolute value, the output ones are bounded by 8q
uint8_t polynomial_ring_ntt(polynomial_ring_element_t *a) {
    uint16_t length, start, j, k = 1;
    int16_t t, zeta;

    for (length = 128; length >= 2; length >>= 1u) {
        for (start = 0; start < POLYNOMIAL_RING_DEGREE; start = j + length) {
            zeta = polynomial_ring_zetas[k++];
            for (j = start; j < start + length; ++j) {
                // Cooley-Tukey butterfly, without any modular reduction of the sum and of the difference
                t = polynomial_ring_coefficient_mul(zeta, a->coefficients[j + length]);
                a->coefficients[j + length] = (int16_t) (a->coefficients[j] - t);
                a->coefficients[j] = (int16_t) (a->coefficients[j] + t);
            }
        }
    }
    return SUCCESS;
}

// in-place inverse number theoretic transform, with multiplication by 2^16
// input in bit-reversed order, output in standard order
uint8_t polynomial_ring_inverse_ntt(polynomial_ring_element_t *a) {
    uint16_t length, start, j, k = 127;
    int16_t t, zeta;
    // 2^32 / 128 mod q
    const int16_t f = 1441;

    for (length = 2; length <= 128; length <<= 1u) {
        for (start = 0; start < POLYNOMIAL_RING_DEGREE; start = j + length) {
            zeta = polynomial_ring_zetas[k--];
            for (j = start; j < start + length; ++j) {
                // Gentleman-Sande butterfly
                t = a->coefficients[j];
                a->coefficients[j] = polynomial_ring_barrett_reduce((int16_t) (t + a->coefficients[j + length]));
                a->coefficients[j + length] = (int16_t) (a->coefficients[j + length] - t);
                a->coefficients[j + length] = polynomial_ring_coefficient_mul(zeta, a->coefficients[j + length]);
            }
        }
    }
    for (j = 0; j < POLYNOMIAL_RING_DEGREE; ++j)
        a->coefficients[j] = polynomial_ring_coefficient_mul(a->coefficients[j], f);
    return SUCCESS;
}

// c = a * b * 2^(-16) mod (x^2 - zeta), for polynomials of degree 1
static void polynomial_ring_mul_degree_one(int16_t c[2], const int16_t a[2], const int16_t b[2], int16_t zeta) {
    c[0] = polynomial_ring_coefficient_mul(a[1], b[1]);
    c[0] = polynomial_ring_coefficient_mul(c[0], zeta);
    c[0] = (int16_t) (c[0] + polynomial_ring_coefficient_mul(a[0], b[0]));
    c[1] = polynomial_ring_coefficient_mul(a[0], b[1]);
    c[1] = (int16_t) (c[1] + polynomial_ring_coefficient_mul(a[1], b[0]));
}

// c = a * b * 2^(-16), for a and b in the NTT domain
uint8_t polynomial_ring_mul_ntt_domain(polynomial_ring_element_t *c, const polynomial_ring_element_t *a, const polynomial_ring_element_t *b) {
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE / 4; ++i) {
        polynomial_ring_mul_degree_one(&c->coefficients[4 * i], &a->coefficients[4 * i], &b->coefficients[4 * i],
                                       polynomial_ring_zetas[64 + i]);
        polynomial_ring_mul_degree_one(&c->coefficients[4 * i + 2], &a->coefficients[4 * i + 2], &b->coefficients[4 * i + 2],
                                       (int16_t) (-polynomial_ring_zetas[64 + i]));
    }
    return SUCCESS;
}

// c = a * b mod (x^n + 1), with the number theoretic transform
// the coefficients of a and b have to be in (-q, q); the coefficients of c are in [0, q)
uint8_t polynomial_ring_mul(polynomial_ring_element_t *c, const polynomial_ring_element_t *a, const polynomial_ring_element_t *b) {
    polynomial_ring_element_t a_ntt = *a, b_ntt = *b;

    polynomial_ring_ntt(&a_ntt);
    polynomial_ring_ntt(&b_ntt);
    polynomial_ring_reduce(&a_ntt);
    polynomial_ring_reduce(&b_ntt);
    polynomial_ring_mul_ntt_domain(c, &a_ntt, &b_ntt);
    // the factor 2^16 of the inverse transform cancels the factor 2^(-16) of the product
    polynomial_ring_inverse_ntt(c);
    polynomial_ring_to_canonical(c);
    return SUCCESS;
}

// Binary cyclic ring

// return a * b mod (x^61 - 1), for binary polynomials a and b of degree less than 61
// All the 61 coefficients of b are scanned: for each of them a rotation of a is
// either added or not to the result, by means of a mask.
uint64_t polynomial_ring_cyclic_mul(uint64_t a, uint64_t b) {
    uint64_t result = 0;
    uint64_t mask;

    for (uint8_t i = 0; i < POLYNOMIAL_RING_CYCLIC_DEGREE; ++i) {
        mask = 0ull - ((b >> i) & 0x1ull);
        result ^= a & mask;
        // a = a * x mod (x^61 - 1), i.e. a rotation of the 61 coefficients
        a = ((a << 1u) | (a >> (POLYNOMIAL_RING_CYCLIC_DEGREE - 1u))) & POLYNOMIAL_RING_CYCLIC_MASK;
    }
    return result;
}

// return a * b mod (x^61 - 1), where b = sum of x^support[i] is given by the list of its nonzero terms
// NOT CONSTANT TIME: the shift amounts are the positions of the nonzero coefficients of b.
// This function is only used as a reference in the tests.
uint64_t polynomial_ring_cyclic_mul_sparse_not_constant_time(uint64_t a, const uint8_t *support, uint8_t weight) {
    uint64_t result = 0;

    for (uint8_t i = 0; i < weight; ++i) {
        result ^= ((a << support[i]) | (a >> (POLYNOMIAL_RING_CYCLIC_DEGREE - support[i]))) & POLYNOMIAL_RING_CYCLIC_MASK;
    }
    return result;
}
