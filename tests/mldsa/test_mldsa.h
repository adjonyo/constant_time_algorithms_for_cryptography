#ifndef CT_ALGO_TEST_MLDSA_H
#define CT_ALGO_TEST_MLDSA_H

#include "../../src/mldsa/mldsa.h"

int8_t test_mldsa_montgomery_reduce();
int8_t test_mldsa_reduce();
int8_t test_mldsa_ntt_multiplication();

int8_t test_mldsa_power2round_equals_division();
int8_t test_mldsa_decompose_equals_division();
int8_t test_mldsa_hint();
int8_t test_mldsa_make_hint_pair();
int8_t test_mldsa_check_norm();

int8_t test_mldsa_mod_5();
int8_t test_mldsa_sample_in_ball();

int8_t test_mldsa_keygen_official_vectors();
int8_t test_mldsa_sign_official_vectors();
int8_t test_mldsa_verify_official_vectors();

int8_t test_mldsa_keygen_pair();
int8_t test_mldsa_sign_pair();

int8_t test_mldsa_round_trip();
int8_t test_mldsa_hedged_and_deterministic();
int8_t test_mldsa_tampering();
int8_t test_mldsa_malformed_hint();

#endif //CT_ALGO_TEST_MLDSA_H
