#ifndef CT_ALGO_TEST_HQC_H
#define CT_ALGO_TEST_HQC_H

#include "../../src/hqc/hqc.h"

int8_t test_hqc_gf256_multiply_all_inputs();
int8_t test_hqc_gf256_inverse_all_inputs();

int8_t test_hqc_carryless_multiply_word();
int8_t test_hqc_vector_multiply();
int8_t test_hqc_vector_bytes_round_trip();

int8_t test_hqc_reduce_modulo_n_all_inputs();
int8_t test_hqc_vector_from_support();
int8_t test_hqc_sample_fixed_weight();
int8_t test_hqc_sample_official_vectors();

int8_t test_hqc_reed_solomon_official_vectors();
int8_t test_hqc_reed_solomon_corrects_errors();
int8_t test_hqc_reed_muller_all_messages_with_noise();
int8_t test_hqc_code_official_vector();
int8_t test_hqc_code_round_trip_with_noise();

int8_t test_hqc_pke_official_vector();
int8_t test_hqc_pke_round_trip();

int8_t test_hqc_kem_official_intermediate_values();
int8_t test_hqc_kem_official_known_answer_tests();
int8_t test_hqc_kem_round_trip();
int8_t test_hqc_kem_implicit_rejection();

int8_t test_hqc_reed_solomon_pair();
int8_t test_hqc_reed_muller_pair();
int8_t test_hqc_code_pair();
int8_t test_hqc_pke_pair();
int8_t test_hqc_kem_pair();

#endif //CT_ALGO_TEST_HQC_H
