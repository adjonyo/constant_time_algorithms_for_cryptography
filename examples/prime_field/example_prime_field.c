#include <stdio.h>
#include "../../main/constants.h"
#include "example_prime_field.h"

int8_t example_prime_field_p256_mul() {
    const prime_field_element_t a = {{2, 0, 0, 0, 0, 0, 0, 0}};
    prime_field_element_t a_montgomery, a_inv, product;

    printf("\n");
    printf("a                 = ");
    prime_field_print_element(&a);
    prime_field_p256_to_montgomery(&a_montgomery, &a);
    printf("\na * 2^256 mod p   = ");
    prime_field_print_element(&a_montgomery);
    prime_field_p256_inv(&a_inv, &a);
    printf("\na^(-1) mod p      = ");
    prime_field_print_element(&a_inv);
    prime_field_p256_mul(&product, &a, &a_inv);
    printf("\na * a^(-1) mod p  = ");
    prime_field_print_element(&product);
    printf("\n");

    return EXAMPLE_SUCCESS;
}

int8_t example_prime_field_25519_weak_representation() {
    const prime_field_element_t all_ones = {
            {0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu}
    };
    prime_field_element_t sum, reduced;

    printf("\n");
    printf("a = 2^256 - 1     = ");
    prime_field_print_element(&all_ones);
    prime_field_25519_add(&sum, &all_ones, &all_ones);
    printf("\na + a (weak)      = ");
    prime_field_print_element(&sum);
    prime_field_25519_reduce(&reduced, &sum);
    printf("\na + a (reduced)   = ");
    prime_field_print_element(&reduced);
    printf("\n");

    return EXAMPLE_SUCCESS;
}

int8_t example_prime_field_x25519() {
    const uint8_t base_point[32] = {9};
    uint8_t secret[32], public[32];

    for (uint8_t i = 0; i < 32; ++i)
        secret[i] = (uint8_t) (i + 1u);
    prime_field_x25519(public, secret, base_point);
    printf("\nsecret scalar = ");
    for (uint8_t i = 0; i < 32; ++i)
        printf("%02x", secret[i]);
    printf("\npublic key    = ");
    for (uint8_t i = 0; i < 32; ++i)
        printf("%02x", public[i]);
    printf("\n");

    return EXAMPLE_SUCCESS;
}

// the same operations with the variable-time and the constant-time versions:
// the amount of work of the first ones depends on the secret operands
int8_t example_prime_field_pairs() {
    const prime_field_element_t small = {{5, 0, 0, 0, 0, 0, 0, 0}};
    const prime_field_element_t all_ones = {
            {0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu}
    };
    const prime_field_element_t large = {
            {0xfffffffeu, 0xffffffffu, 0xffffffffu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000001u, 0xffffffffu}
    };
    const prime_field_element_t sparse_exponent = {{1, 0, 0, 0, 0, 0, 0, 0x80000000u}};
    prime_field_element_t c;

    printf("\nMontgomery multiplication modulo the prime of P-256: is the final subtraction executed?\n");
    prime_field_p256_montgomery_mul_not_constant_time(&c, &small, &small);
    printf("5 * 5:              variable time: %s    constant time: always computed, then selected\n",
           prime_field_not_constant_time_operation_count() ? "yes" : "no ");
    // look for an operand for which the subtraction is needed: whether it is depends on the value
    prime_field_element_t operand = large;
    for (uint16_t i = 0; i < 1000; ++i) {
        operand.value[3] = 0x9e3779b9u * (i + 1u);
        operand.value[7] = 0xfffffffeu - i; // smaller than p
        prime_field_p256_montgomery_mul_not_constant_time(&c, &operand, &operand);
        if (prime_field_not_constant_time_operation_count())
            break;
    }
    printf("a * a, a = ");
    prime_field_print_element(&operand);
    printf("\n                    variable time: %s    constant time: always computed, then selected\n",
           prime_field_not_constant_time_operation_count() ? "yes" : "no ");

    printf("\nComplete reduction modulo 2^255 - 19: number of subtractions of p\n");
    prime_field_25519_reduce_not_constant_time(&c, &small);
    printf("5:                  variable time: %d      constant time: 2 (computed), result selected\n",
           prime_field_not_constant_time_operation_count());
    prime_field_25519_reduce_not_constant_time(&c, &all_ones);
    printf("2^256 - 1:          variable time: %d      constant time: 2 (computed), result selected\n",
           prime_field_not_constant_time_operation_count());

    printf("\nExponentiation with a 256-bit secret exponent: number of multiplications (besides the 256 squarings)\n");
    prime_field_25519_pow_not_constant_time(&c, &small, &sparse_exponent);
    printf("exponent 2^255 + 1: variable time: %3d    constant time: 256\n", prime_field_not_constant_time_operation_count());
    prime_field_25519_pow_not_constant_time(&c, &small, &all_ones);
    printf("exponent 2^256 - 1: variable time: %3d    constant time: 256\n", prime_field_not_constant_time_operation_count());

    return EXAMPLE_SUCCESS;
}
