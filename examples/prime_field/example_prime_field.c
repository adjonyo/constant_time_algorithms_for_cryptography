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
