#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../main/constants.h"
#include "test_prime_field.h"

#define NUMBER_OF_TESTS 200

static const prime_field_element_t zero = {{0, 0, 0, 0, 0, 0, 0, 0}};
static const prime_field_element_t one = {{1, 0, 0, 0, 0, 0, 0, 0}};

static const prime_field_element_t p256 = {
        {0xffffffffu, 0xffffffffu, 0xffffffffu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000001u, 0xffffffffu}
};
static const prime_field_element_t p25519 = {
        {0xffffffedu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0x7fffffffu}
};

static void random_element_not_secure(prime_field_element_t *a) {
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i)
        a->value[i] = ((uint32_t) rand() << 17u) ^ ((uint32_t) rand() << 3u) ^ (uint32_t) rand();
}

// random integer in [0, p256)
static void random_p256_element_not_secure(prime_field_element_t *a) {
    random_element_not_secure(a);
    a->value[7] &= 0x7fffffffu;
}

int8_t test_prime_field_conditional_copy_and_swap() {
    prime_field_element_t a, b, original_a, original_b;

    random_element_not_secure(&a);
    random_element_not_secure(&b);
    original_a = a;
    original_b = b;

    prime_field_conditional_swap(&a, &b, 0);
    if (!prime_field_are_equal(&a, &original_a) || !prime_field_are_equal(&b, &original_b))
        return TEST_FAILURE;
    prime_field_conditional_swap(&a, &b, 1);
    if (!prime_field_are_equal(&a, &original_b) || !prime_field_are_equal(&b, &original_a))
        return TEST_FAILURE;
    prime_field_conditional_copy(&a, &b, 0);
    if (!prime_field_are_equal(&a, &original_b))
        return TEST_FAILURE;
    prime_field_conditional_copy(&a, &b, 1);
    if (!prime_field_are_equal(&a, &original_a))
        return TEST_FAILURE;
    if (prime_field_is_zero(&one) || !prime_field_is_zero(&zero))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_prime_field_bytes_round_trip() {
    prime_field_element_t a, b;
    uint8_t bytes[PRIME_FIELD_ELEMENT_BYTE_SIZE];

    random_element_not_secure(&a);
    prime_field_to_bytes(bytes, &a);
    prime_field_from_bytes(&b, bytes);
    if (!prime_field_are_equal(&a, &b) || bytes[0] != (uint8_t) a.value[0])
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Generic prime

// values computed with an independent big integer implementation
int8_t test_prime_field_p256_known_values() {
    const prime_field_element_t a = {
            {0x1e7ea419u, 0x51c9bc70u, 0x80a4df5au, 0xf38b2ffcu, 0x8306d03bu, 0xa5aec797u, 0xdc28ff90u, 0xf3f49249u}
    };
    const prime_field_element_t b = {
            {0x1a466884u, 0xe255accbu, 0x39292d22u, 0xe5121482u, 0x99dd251du, 0x9f199504u, 0x8e7aa6e9u, 0x6bad6be2u}
    };
    const prime_field_element_t a_times_b = {
            {0x5baf8e06u, 0x4fef9d47u, 0x85050e8du, 0xa7968757u, 0x1d823e62u, 0xc42da37fu, 0xe9a92d09u, 0x9d1f59adu}
    };
    const prime_field_element_t a_plus_b = {
            {0x38c50c9eu, 0x341f693bu, 0xb9ce0c7du, 0xd89d447du, 0x1ce3f559u, 0x44c85c9cu, 0x6aa3a679u, 0x5fa1fe2du}
    };
    const prime_field_element_t a_minus_b = {
            {0x04383b95u, 0x6f740fa5u, 0x477bb237u, 0x0e791b7au, 0xe929ab1eu, 0x06953292u, 0x4dae58a7u, 0x88472667u}
    };
    const prime_field_element_t b_minus_a = {
            {0xfbc7c46au, 0x908bf05au, 0xb8844dc8u, 0xf186e486u, 0x16d654e1u, 0xf96acd6du, 0xb251a759u, 0x77b8d997u}
    };
    prime_field_element_t c;

    prime_field_p256_mul(&c, &a, &b);
    if (!prime_field_are_equal(&c, &a_times_b)) {
        printf("\na * b = ");
        prime_field_print_element(&c);
        return TEST_FAILURE;
    }
    prime_field_p256_add(&c, &a, &b);
    if (!prime_field_are_equal(&c, &a_plus_b))
        return TEST_FAILURE;
    prime_field_p256_sub(&c, &a, &b);
    if (!prime_field_are_equal(&c, &a_minus_b))
        return TEST_FAILURE;
    prime_field_p256_sub(&c, &b, &a);
    if (!prime_field_are_equal(&c, &b_minus_a))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_prime_field_p256_add_then_sub() {
    prime_field_element_t a, b, c, p_minus_one;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        random_p256_element_not_secure(&a);
        random_p256_element_not_secure(&b);
        prime_field_p256_add(&c, &a, &b);
        prime_field_p256_sub(&c, &c, &b);
        if (!prime_field_are_equal(&c, &a))
            return TEST_FAILURE;
    }

    // (p - 1) + 1 = 0 and 0 - 1 = p - 1
    prime_field_sub_words(&p_minus_one, &p256, &one);
    prime_field_p256_add(&c, &p_minus_one, &one);
    if (!prime_field_is_zero(&c))
        return TEST_FAILURE;
    prime_field_p256_sub(&c, &zero, &one);
    if (!prime_field_are_equal(&c, &p_minus_one))
        return TEST_FAILURE;
    // (p - 1) + (p - 1) = p - 2
    prime_field_p256_add(&c, &p_minus_one, &p_minus_one);
    prime_field_p256_add(&c, &c, &one);
    if (!prime_field_are_equal(&c, &p_minus_one))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_prime_field_p256_montgomery_round_trip() {
    prime_field_element_t a, b;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        random_p256_element_not_secure(&a);
        prime_field_p256_to_montgomery(&b, &a);
        prime_field_p256_from_montgomery(&b, &b);
        if (!prime_field_are_equal(&a, &b))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_prime_field_p256_mul_is_commutative_and_distributive() {
    prime_field_element_t a, b, c, ab, ba, left, right, tmp, p_minus_one;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        random_p256_element_not_secure(&a);
        random_p256_element_not_secure(&b);
        random_p256_element_not_secure(&c);

        prime_field_p256_mul(&ab, &a, &b);
        prime_field_p256_mul(&ba, &b, &a);
        if (!prime_field_are_equal(&ab, &ba))
            return TEST_FAILURE;

        // a * (b + c) = a * b + a * c
        prime_field_p256_add(&tmp, &b, &c);
        prime_field_p256_mul(&left, &a, &tmp);
        prime_field_p256_mul(&tmp, &a, &c);
        prime_field_p256_add(&right, &ab, &tmp);
        if (!prime_field_are_equal(&left, &right))
            return TEST_FAILURE;
    }

    // (p - 1) * (p - 1) = (-1) * (-1) = 1
    prime_field_sub_words(&p_minus_one, &p256, &one);
    prime_field_p256_mul(&ab, &p_minus_one, &p_minus_one);
    if (!prime_field_are_equal(&ab, &one))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_prime_field_p256_inv() {
    prime_field_element_t a, a_inv, product;

    for (uint16_t i = 0; i < 20; ++i) {
        random_p256_element_not_secure(&a);
        a.value[0] |= 0x1u; // a != 0
        prime_field_p256_inv(&a_inv, &a);
        prime_field_p256_mul(&product, &a, &a_inv);
        if (!prime_field_are_equal(&product, &one)) {
            printf("\na * a^(-1) = ");
            prime_field_print_element(&product);
            return TEST_FAILURE;
        }
    }
    prime_field_p256_inv(&a_inv, &zero);
    if (!prime_field_is_zero(&a_inv))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Special prime

// values computed with an independent big integer implementation
int8_t test_prime_field_25519_known_values() {
    const prime_field_element_t a = {
            {0xc5e818fau, 0x96263ae6u, 0x70eb9a0au, 0x3d6c51e3u, 0x00a61f93u, 0x9d3c7decu, 0x14aa4e71u, 0x1c593af5u}
    };
    const prime_field_element_t b = {
            {0x5071950eu, 0x35d14880u, 0x65b00a2du, 0x406329bcu, 0x59001ac9u, 0xfadb8908u, 0xffb88309u, 0xede7bd0cu}
    };
    const prime_field_element_t a_times_b = {
            {0xcbdbd958u, 0xaf78fb64u, 0xc939a658u, 0x549bbd66u, 0x5f62c937u, 0xbc2a7adeu, 0x6bf55589u, 0x475e5fabu}
    };
    const prime_field_element_t a_plus_b = {
            {0x1659ae2eu, 0xcbf78367u, 0xd69ba437u, 0x7dcf7b9fu, 0x59a63a5cu, 0x981806f4u, 0x1462d17bu, 0x0a40f802u}
    };
    const prime_field_element_t a_minus_b = {
            {0x757683c6u, 0x6054f266u, 0x0b3b8fddu, 0xfd092827u, 0xa7a604c9u, 0xa260f4e3u, 0x14f1cb67u, 0x2e717de8u}
    };
    prime_field_element_t c;

    prime_field_25519_mul(&c, &a, &b);
    prime_field_25519_reduce(&c, &c);
    if (!prime_field_are_equal(&c, &a_times_b)) {
        printf("\na * b = ");
        prime_field_print_element(&c);
        return TEST_FAILURE;
    }
    prime_field_25519_add(&c, &a, &b);
    prime_field_25519_reduce(&c, &c);
    if (!prime_field_are_equal(&c, &a_plus_b))
        return TEST_FAILURE;
    prime_field_25519_sub(&c, &a, &b);
    prime_field_25519_reduce(&c, &c);
    if (!prime_field_are_equal(&c, &a_minus_b))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_prime_field_25519_edge_values() {
    const prime_field_element_t all_ones = {
            {0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu}
    };
    // 2^256 - 1 = 2p + 37, 2 * 37 = 74, 37 * 37 = 1369
    const prime_field_element_t thirty_seven = {{37, 0, 0, 0, 0, 0, 0, 0}};
    const prime_field_element_t seventy_four = {{74, 0, 0, 0, 0, 0, 0, 0}};
    const prime_field_element_t thirty_seven_squared = {{1369, 0, 0, 0, 0, 0, 0, 0}};
    prime_field_element_t c, p_minus_one;

    prime_field_25519_reduce(&c, &all_ones);
    if (!prime_field_are_equal(&c, &thirty_seven))
        return TEST_FAILURE;
    prime_field_25519_reduce(&c, &p25519);
    if (!prime_field_is_zero(&c))
        return TEST_FAILURE;

    // the largest inputs, which produce the largest carries
    prime_field_25519_add(&c, &all_ones, &all_ones);
    prime_field_25519_reduce(&c, &c);
    if (!prime_field_are_equal(&c, &seventy_four))
        return TEST_FAILURE;
    prime_field_25519_mul(&c, &all_ones, &all_ones);
    prime_field_25519_reduce(&c, &c);
    if (!prime_field_are_equal(&c, &thirty_seven_squared))
        return TEST_FAILURE;

    // 0 - 1 = p - 1, and 0 - (2^256 - 1) = -37 = p - 37
    prime_field_sub_words(&p_minus_one, &p25519, &one);
    prime_field_25519_sub(&c, &zero, &one);
    prime_field_25519_reduce(&c, &c);
    if (!prime_field_are_equal(&c, &p_minus_one))
        return TEST_FAILURE;
    prime_field_25519_sub(&c, &zero, &all_ones);
    prime_field_25519_add(&c, &c, &thirty_seven);
    prime_field_25519_reduce(&c, &c);
    if (!prime_field_is_zero(&c))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_prime_field_25519_mul_is_commutative_and_distributive() {
    prime_field_element_t a, b, c, ab, ba, left, right, tmp;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        random_element_not_secure(&a);
        random_element_not_secure(&b);
        random_element_not_secure(&c);

        prime_field_25519_mul(&ab, &a, &b);
        prime_field_25519_mul(&ba, &b, &a);
        if (!prime_field_are_equal(&ab, &ba))
            return TEST_FAILURE;

        // a * (b - c) = a * b - a * c
        prime_field_25519_sub(&tmp, &b, &c);
        prime_field_25519_mul(&left, &a, &tmp);
        prime_field_25519_mul(&tmp, &a, &c);
        prime_field_25519_sub(&right, &ab, &tmp);
        prime_field_25519_reduce(&left, &left);
        prime_field_25519_reduce(&right, &right);
        if (!prime_field_are_equal(&left, &right))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_prime_field_25519_inv() {
    prime_field_element_t a, a_inv, product;

    for (uint16_t i = 0; i < 20; ++i) {
        random_element_not_secure(&a);
        a.value[1] |= 0x1u; // a != 0 mod p
        prime_field_25519_inv(&a_inv, &a);
        prime_field_25519_mul(&product, &a, &a_inv);
        prime_field_25519_reduce(&product, &product);
        if (!prime_field_are_equal(&product, &one))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Elliptic curve scalar multiplication

// first test vector of Section 5.2 of RFC 7748
int8_t test_prime_field_x25519_rfc7748_vector() {
    const uint8_t scalar[32] = {0xa5, 0x46, 0xe3, 0x6b, 0xf0, 0x52, 0x7c, 0x9d, 0x3b, 0x16, 0x15, 0x4b, 0x82, 0x46, 0x5e, 0xdd,
                                0x62, 0x14, 0x4c, 0x0a, 0xc1, 0xfc, 0x5a, 0x18, 0x50, 0x6a, 0x22, 0x44, 0xba, 0x44, 0x9a, 0xc4};
    const uint8_t u[32] = {0xe6, 0xdb, 0x68, 0x67, 0x58, 0x30, 0x30, 0xdb, 0x35, 0x94, 0xc1, 0xa4, 0x24, 0xb1, 0x5f, 0x7c,
                           0x72, 0x66, 0x24, 0xec, 0x26, 0xb3, 0x35, 0x3b, 0x10, 0xa9, 0x03, 0xa6, 0xd0, 0xab, 0x1c, 0x4c};
    const uint8_t expected[32] = {0xc3, 0xda, 0x55, 0x37, 0x9d, 0xe9, 0xc6, 0x90, 0x8e, 0x94, 0xea, 0x4d, 0xf2, 0x8d, 0x08, 0x4f,
                                  0x32, 0xec, 0xcf, 0x03, 0x49, 0x1c, 0x71, 0xf7, 0x54, 0xb4, 0x07, 0x55, 0x77, 0xa2, 0x85, 0x52};
    uint8_t output[32];

    prime_field_x25519(output, scalar, u);
    if (memcmp(output, expected, 32) != 0) {
        printf("\noutput = ");
        for (uint8_t i = 0; i < 32; ++i)
            printf("%02x", output[i]);
        printf("\n");
        return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// value computed with an independent implementation; the u-coordinate has its highest bit set
int8_t test_prime_field_x25519_known_value() {
    const uint8_t scalar[32] = {0xc0, 0x27, 0xae, 0x2d, 0x95, 0x93, 0xea, 0x48, 0x9e, 0x0c, 0xbc, 0xba, 0xec, 0xd8, 0x2e, 0xcc,
                                0xff, 0x3b, 0xd9, 0xfb, 0xcb, 0x84, 0xd7, 0xf5, 0x0c, 0x72, 0x42, 0x19, 0x34, 0xdb, 0xf0, 0x48};
    const uint8_t u[32] = {0xf6, 0x75, 0x3e, 0xe9, 0xf0, 0x80, 0xcd, 0x9d, 0xf5, 0xcd, 0xdd, 0x67, 0x96, 0x89, 0x04, 0x10,
                           0x4c, 0xea, 0xfa, 0xb8, 0x66, 0x85, 0xf8, 0xee, 0xfe, 0xde, 0x11, 0x94, 0xa2, 0xea, 0x32, 0xe0};
    const uint8_t expected[32] = {0x0b, 0x81, 0x17, 0x6c, 0xa0, 0x10, 0x78, 0xce, 0x06, 0xac, 0xf3, 0x94, 0xf8, 0xfd, 0x04, 0x75,
                                  0x7b, 0x59, 0xdb, 0x88, 0x18, 0x11, 0x92, 0x36, 0x2b, 0xbd, 0xa9, 0xe8, 0xeb, 0x1f, 0x7a, 0x4f};
    uint8_t output[32];

    prime_field_x25519(output, scalar, u);
    if (memcmp(output, expected, 32) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Alice and Bob compute the same shared secret
int8_t test_prime_field_x25519_diffie_hellman() {
    const uint8_t base_point[32] = {9};
    uint8_t alice_secret[32], bob_secret[32], alice_public[32], bob_public[32], alice_shared[32], bob_shared[32];

    for (uint8_t i = 0; i < 32; ++i) {
        alice_secret[i] = (uint8_t) rand();
        bob_secret[i] = (uint8_t) rand();
    }
    prime_field_x25519(alice_public, alice_secret, base_point);
    prime_field_x25519(bob_public, bob_secret, base_point);
    prime_field_x25519(alice_shared, alice_secret, bob_public);
    prime_field_x25519(bob_shared, bob_secret, alice_public);
    if (memcmp(alice_shared, bob_shared, 32) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// constant-time functions and their variable-time counterparts

static const prime_field_element_t all_ones_element = {
        {0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu}
};

int8_t test_prime_field_comparisons_pair() {
    prime_field_element_t a, b, a1, b1, a2, b2;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        random_element_not_secure(&a);
        random_element_not_secure(&b);
        // every fourth test, the two elements differ in a single word
        if (i % 4 == 0) {
            b = a;
            b.value[i % PRIME_FIELD_NUMBER_OF_WORDS] ^= 0x10u;
        }
        if (prime_field_are_equal(&a, &b) != prime_field_are_equal_not_constant_time(&a, &b)
            || prime_field_are_equal(&a, &a) != prime_field_are_equal_not_constant_time(&a, &a)
            || prime_field_is_zero(&a) != prime_field_is_zero_not_constant_time(&a))
            return TEST_FAILURE;
        for (uint32_t bit = 0; bit < 2; ++bit) {
            a1 = a2 = a;
            b1 = b2 = b;
            prime_field_conditional_swap(&a1, &b1, bit);
            prime_field_conditional_swap_not_constant_time(&a2, &b2, bit);
            if (!prime_field_are_equal(&a1, &a2) || !prime_field_are_equal(&b1, &b2))
                return TEST_FAILURE;
            prime_field_conditional_copy(&b1, &a, bit);
            prime_field_conditional_copy_not_constant_time(&b2, &a, bit);
            if (!prime_field_are_equal(&b1, &b2))
                return TEST_FAILURE;
        }
    }
    if (prime_field_is_zero(&zero) != prime_field_is_zero_not_constant_time(&zero))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_prime_field_p256_pair() {
    prime_field_element_t a, b, c1, c2, p_minus_one;

    prime_field_sub_words(&p_minus_one, &p256, &one);
    for (uint16_t i = 0; i < NUMBER_OF_TESTS + 4; ++i) {
        random_p256_element_not_secure(&a);
        random_p256_element_not_secure(&b);
        // the extreme values: 0 and p - 1
        if (i == 0) { a = zero; b = zero; }
        if (i == 1) { a = p_minus_one; b = p_minus_one; }
        if (i == 2) { a = zero; b = p_minus_one; }
        if (i == 3) { a = p_minus_one; b = one; }

        prime_field_p256_add(&c1, &a, &b);
        prime_field_p256_add_not_constant_time(&c2, &a, &b);
        if (!prime_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
        prime_field_p256_sub(&c1, &a, &b);
        prime_field_p256_sub_not_constant_time(&c2, &a, &b);
        if (!prime_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
        prime_field_p256_montgomery_mul(&c1, &a, &b);
        prime_field_p256_montgomery_mul_not_constant_time(&c2, &a, &b);
        if (!prime_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
        prime_field_p256_mul(&c1, &a, &b);
        prime_field_p256_mul_not_constant_time(&c2, &a, &b);
        if (!prime_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_prime_field_25519_pair() {
    prime_field_element_t a, b, c1, c2;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS + 4; ++i) {
        random_element_not_secure(&a);
        random_element_not_secure(&b);
        // the values which produce the largest carries and borrows
        if (i == 0) { a = all_ones_element; b = all_ones_element; }
        if (i == 1) { a = zero; b = all_ones_element; }
        if (i == 2) { a = p25519; b = p25519; }
        if (i == 3) { a = zero; b = one; }

        // the weak representatives of the two versions are compared after the complete reduction
        prime_field_25519_add(&c1, &a, &b);
        prime_field_25519_add_not_constant_time(&c2, &a, &b);
        prime_field_25519_reduce(&c1, &c1);
        prime_field_25519_reduce_not_constant_time(&c2, &c2);
        if (!prime_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
        prime_field_25519_sub(&c1, &a, &b);
        prime_field_25519_sub_not_constant_time(&c2, &a, &b);
        prime_field_25519_reduce(&c1, &c1);
        prime_field_25519_reduce_not_constant_time(&c2, &c2);
        if (!prime_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
        prime_field_25519_mul(&c1, &a, &b);
        prime_field_25519_mul_not_constant_time(&c2, &a, &b);
        prime_field_25519_reduce(&c1, &c1);
        prime_field_25519_reduce_not_constant_time(&c2, &c2);
        if (!prime_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
        prime_field_25519_reduce(&c1, &a);
        prime_field_25519_reduce_not_constant_time(&c2, &a);
        if (!prime_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_prime_field_25519_pow_pair() {
    prime_field_element_t a, exponent, c1, c2, inverse;
    // p - 2
    const prime_field_element_t p_minus_two = {
            {0xffffffebu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0x7fffffffu}
    };

    for (uint16_t i = 0; i < 12; ++i) {
        random_element_not_secure(&a);
        random_element_not_secure(&exponent);
        if (i == 0) exponent = zero;
        if (i == 1) exponent = one;
        if (i == 2) exponent = all_ones_element;
        prime_field_25519_pow(&c1, &a, &exponent);
        prime_field_25519_pow_not_constant_time(&c2, &a, &exponent);
        prime_field_25519_reduce(&c1, &c1);
        prime_field_25519_reduce(&c2, &c2);
        if (!prime_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
    }
    // a^(p-2) is the inverse of a
    random_element_not_secure(&a);
    prime_field_25519_pow(&c1, &a, &p_minus_two);
    prime_field_25519_inv(&inverse, &a);
    prime_field_25519_reduce(&c1, &c1);
    prime_field_25519_reduce(&inverse, &inverse);
    if (!prime_field_are_equal(&c1, &inverse))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_prime_field_x25519_pair() {
    uint8_t scalar[32], u[32], output1[32], output2[32];

    for (uint8_t i = 0; i < 6; ++i) {
        for (uint8_t j = 0; j < 32; ++j) {
            scalar[j] = (uint8_t) rand();
            u[j] = (uint8_t) rand();
        }
        // the base point, and the points 0 and 1, which are of small order
        if (i < 3) {
            memset(u, 0, 32);
            u[0] = (uint8_t) (i == 0 ? 9 : i - 1);
        }
        prime_field_x25519(output1, scalar, u);
        prime_field_x25519_not_constant_time(output2, scalar, u);
        if (memcmp(output1, output2, 32) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Division steps (Bernstein-Yang)

static const prime_field_element_t test_p256_modulus = {
        {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000001u, 0xFFFFFFFFu}
};

static void small_element(prime_field_element_t *a, uint32_t low, uint32_t high) {
    *a = zero;
    a->value[0] = low;
    a->value[1] = high;
}

static uint64_t gcd_uint64_t(uint64_t a, uint64_t b) {
    uint64_t t;
    while (b != 0) {
        t = a % b;
        a = b;
        b = t;
    }
    return a;
}

// the gcd of integers of 64 bits is compared with Euclid's algorithm, then gcd(a * c, b * c) is checked
// to be a multiple of c for integers of 256 bits
int8_t test_prime_field_gcd() {
    prime_field_element_t a, b, c, d;
    uint64_t x, y, expected;

    for (uint16_t i = 0; i < 300; ++i) {
        random_element_not_secure(&a);
        random_element_not_secure(&b);
        x = (((uint64_t) a.value[1] << 32u) | a.value[0]) | 0x1u;
        y = ((uint64_t) b.value[1] << 32u) | b.value[0];
        if (i % 3 == 0)
            y = (y >> 40u) * (x >> 44u | 0x1u); // a common factor is likely
        if (i % 50 == 0)
            y = 0;
        small_element(&a, (uint32_t) x, (uint32_t) (x >> 32u));
        small_element(&b, (uint32_t) y, (uint32_t) (y >> 32u));
        expected = gcd_uint64_t(x, y);
        small_element(&d, (uint32_t) expected, (uint32_t) (expected >> 32u));
        prime_field_gcd(&c, &a, &b);
        if (!prime_field_are_equal(&c, &d))
            return TEST_FAILURE;
        prime_field_gcd_not_constant_time(&c, &a, &b);
        if (!prime_field_are_equal(&c, &d))
            return TEST_FAILURE;
    }
    // full size: gcd(p, a) = 1 for the prime p of P-256, gcd(a, a) = a and gcd(a, 0) = a
    for (uint16_t i = 0; i < 50; ++i) {
        random_p256_element_not_secure(&a);
        a.value[0] |= 0x1u;
        prime_field_gcd(&c, &test_p256_modulus, &a);
        if (!prime_field_are_equal(&c, &one))
            return TEST_FAILURE;
        prime_field_gcd(&c, &a, &a);
        if (!prime_field_are_equal(&c, &a))
            return TEST_FAILURE;
        prime_field_gcd(&c, &a, &zero);
        if (!prime_field_are_equal(&c, &a))
            return TEST_FAILURE;
        random_element_not_secure(&b);
        prime_field_gcd(&c, &a, &b);
        prime_field_gcd_not_constant_time(&d, &a, &b);
        if (!prime_field_are_equal(&c, &d))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// the three inversions by division steps are compared with the inversion by exponentiation (Fermat),
// for the two primes, on random values and on the boundary values
int8_t test_prime_field_divsteps_inv() {
    prime_field_element_t a, expected, result, p_minus_one, product;

    prime_field_sub_words(&p_minus_one, &test_p256_modulus, &one);
    for (uint16_t i = 0; i < 200; ++i) {
        random_p256_element_not_secure(&a);
        if (i == 0) a = zero;
        if (i == 1) a = one;
        if (i == 2) a = p_minus_one;
        if (i == 3) small_element(&a, 2, 0);
        prime_field_p256_inv(&expected, &a);
        prime_field_divsteps_inv(&result, &a, &test_p256_modulus);
        if (!prime_field_are_equal(&result, &expected))
            return TEST_FAILURE;
        prime_field_jump_divsteps_inv(&result, &a, &test_p256_modulus);
        if (!prime_field_are_equal(&result, &expected))
            return TEST_FAILURE;
        prime_field_p256_divsteps_inv(&result, &a);
        if (!prime_field_are_equal(&result, &expected))
            return TEST_FAILURE;
    }
    // 2^255 - 19: the inputs are any integers below 2^256, the output is fully reduced
    for (uint16_t i = 0; i < 200; ++i) {
        random_element_not_secure(&a);
        if (i == 0) a = zero;
        if (i == 1) a = one;
        if (i == 2) for (uint8_t j = 0; j < PRIME_FIELD_NUMBER_OF_WORDS; ++j) a.value[j] = 0xFFFFFFFFu;
        prime_field_25519_inv(&expected, &a);
        prime_field_25519_reduce(&expected, &expected);
        prime_field_25519_divsteps_inv(&result, &a);
        if (!prime_field_are_equal(&result, &expected))
            return TEST_FAILURE;
        prime_field_25519_mul(&product, &result, &a);
        prime_field_25519_reduce(&product, &product);
        prime_field_25519_reduce(&expected, &a);
        if (!prime_field_is_zero(&expected) && !prime_field_are_equal(&product, &one))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// exhaustive test with small odd moduli, prime or not: a * a^(-1) = 1 mod m for all the a coprime to m
int8_t test_prime_field_divsteps_inv_small_modulus() {
    const uint32_t moduli[6] = {3, 5, 255, 257, 1001, 65537};
    prime_field_element_t a, m, inverse, jump;

    for (uint8_t k = 0; k < 6; ++k) {
        small_element(&m, moduli[k], 0);
        for (uint32_t x = 0; x < moduli[k] && x < 3000; ++x) {
            small_element(&a, x, 0);
            prime_field_divsteps_inv(&inverse, &a, &m);
            prime_field_jump_divsteps_inv(&jump, &a, &m);
            if (!prime_field_are_equal(&inverse, &jump))
                return TEST_FAILURE;
            if (gcd_uint64_t(x, moduli[k]) != 1)
                continue;
            if (inverse.value[0] >= moduli[k] || ((uint64_t) inverse.value[0] * x) % moduli[k] != 1 % moduli[k])
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// each constant-time function and its variable-time counterpart give the same result
int8_t test_prime_field_divsteps_pair() {
    prime_field_element_t a, x, y;

    for (uint16_t i = 0; i < 100; ++i) {
        random_p256_element_not_secure(&a);
        if (i == 0) a = zero;
        if (i == 1) a = one;
        prime_field_divsteps_inv(&x, &a, &test_p256_modulus);
        prime_field_divsteps_inv_not_constant_time(&y, &a, &test_p256_modulus);
        if (!prime_field_are_equal(&x, &y))
            return TEST_FAILURE;
        prime_field_jump_divsteps_inv(&x, &a, &test_p256_modulus);
        prime_field_jump_divsteps_inv_not_constant_time(&y, &a, &test_p256_modulus);
        if (!prime_field_are_equal(&x, &y))
            return TEST_FAILURE;
        prime_field_p256_divsteps_inv(&x, &a);
        prime_field_p256_divsteps_inv_not_constant_time(&y, &a);
        if (!prime_field_are_equal(&x, &y))
            return TEST_FAILURE;
        random_element_not_secure(&a);
        prime_field_25519_divsteps_inv(&x, &a);
        prime_field_25519_divsteps_inv_not_constant_time(&y, &a);
        if (!prime_field_are_equal(&x, &y))
            return TEST_FAILURE;
        // the variable-time version stops as soon as g = 0: fewer than 741 steps
        if (prime_field_not_constant_time_operation_count() > 741)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Blinded conditional move and swap (Santos-Scott)

// same results as the masked versions, for bit = 0, bit = 1 and other nonzero values of bit,
// over many calls (the blinding value changes at each call), and when the two arguments are the same element
int8_t test_prime_field_conditional_copy_swap_blinded() {
    const uint32_t bits[6] = {0, 1, 2, 0x80000000u, 0xFFFFFFFFu, 0x00010000u};
    prime_field_element_t a, b, a_expected, b_expected, a_initial, b_initial;

    for (uint16_t i = 0; i < 2000; ++i) {
        random_element_not_secure(&a);
        random_element_not_secure(&b);
        if (i == 0) a = zero;
        if (i == 1) for (uint8_t j = 0; j < PRIME_FIELD_NUMBER_OF_WORDS; ++j) a.value[j] = b.value[j] = 0xFFFFFFFFu;
        if (i == 2) b = a;
        a_initial = a;
        b_initial = b;

        a_expected = a;
        b_expected = b;
        prime_field_conditional_copy(&b_expected, &a_expected, bits[i % 6]);
        prime_field_conditional_copy_blinded(&b, &a, bits[i % 6]);
        if (!prime_field_are_equal(&b, &b_expected) || !prime_field_are_equal(&a, &a_initial))
            return TEST_FAILURE;

        a = a_initial;
        b = b_initial;
        a_expected = a;
        b_expected = b;
        prime_field_conditional_swap(&a_expected, &b_expected, bits[i % 6]);
        prime_field_conditional_swap_blinded(&a, &b, bits[i % 6]);
        if (!prime_field_are_equal(&a, &a_expected) || !prime_field_are_equal(&b, &b_expected))
            return TEST_FAILURE;

        // the same element twice: it must not change
        a = a_initial;
        prime_field_conditional_swap_blinded(&a, &a, bits[i % 6]);
        prime_field_conditional_copy_blinded(&a, &a, bits[i % 6]);
        if (!prime_field_are_equal(&a, &a_initial))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// X25519 with the blinded swap gives the same output as X25519
int8_t test_prime_field_x25519_blinded() {
    uint8_t scalar[PRIME_FIELD_ELEMENT_BYTE_SIZE], point[PRIME_FIELD_ELEMENT_BYTE_SIZE];
    uint8_t expected[PRIME_FIELD_ELEMENT_BYTE_SIZE], output[PRIME_FIELD_ELEMENT_BYTE_SIZE];

    for (uint16_t i = 0; i < 20; ++i) {
        for (uint8_t j = 0; j < PRIME_FIELD_ELEMENT_BYTE_SIZE; ++j) {
            scalar[j] = (uint8_t) rand();
            point[j] = (uint8_t) rand();
        }
        if (i == 0)
            for (uint8_t j = 0; j < PRIME_FIELD_ELEMENT_BYTE_SIZE; ++j)
                point[j] = (uint8_t) (j == 0 ? 9 : 0); // the base point
        prime_field_x25519(expected, scalar, point);
        prime_field_x25519_blinded(output, scalar, point);
        for (uint8_t j = 0; j < PRIME_FIELD_ELEMENT_BYTE_SIZE; ++j)
            if (output[j] != expected[j])
                return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}
