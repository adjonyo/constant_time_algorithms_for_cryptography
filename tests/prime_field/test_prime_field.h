#ifndef CT_ALGO_TEST_PRIME_FIELD_H
#define CT_ALGO_TEST_PRIME_FIELD_H

#include "../../src/prime_field/prime_field.h"

int8_t test_prime_field_conditional_copy_and_swap();
int8_t test_prime_field_bytes_round_trip();

int8_t test_prime_field_p256_known_values();
int8_t test_prime_field_p256_add_then_sub();
int8_t test_prime_field_p256_montgomery_round_trip();
int8_t test_prime_field_p256_mul_is_commutative_and_distributive();
int8_t test_prime_field_p256_inv();

int8_t test_prime_field_25519_known_values();
int8_t test_prime_field_25519_edge_values();
int8_t test_prime_field_25519_mul_is_commutative_and_distributive();
int8_t test_prime_field_25519_inv();

int8_t test_prime_field_x25519_rfc7748_vector();
int8_t test_prime_field_x25519_known_value();
int8_t test_prime_field_x25519_diffie_hellman();


int8_t test_prime_field_comparisons_pair();
int8_t test_prime_field_p256_pair();
int8_t test_prime_field_25519_pair();
int8_t test_prime_field_25519_pow_pair();
int8_t test_prime_field_x25519_pair();
int8_t test_prime_field_gcd();
int8_t test_prime_field_divsteps_inv();
int8_t test_prime_field_divsteps_inv_small_modulus();
int8_t test_prime_field_divsteps_pair();
int8_t test_prime_field_conditional_copy_swap_blinded();
int8_t test_prime_field_x25519_blinded();

#endif //CT_ALGO_TEST_PRIME_FIELD_H
