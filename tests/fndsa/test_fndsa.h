#ifndef CT_ALGO_TEST_FNDSA_H
#define CT_ALGO_TEST_FNDSA_H

#include "../../src/fndsa/fndsa.h"
#include "../../src/fndsa/fndsa_fft.h"

int8_t test_fndsa_fpr_arithmetic_equals_native();
int8_t test_fndsa_fpr_sqrt_is_correctly_rounded();
int8_t test_fndsa_fpr_conversions_equal_native();

int8_t test_fndsa_fft_round_trip();
int8_t test_fndsa_fft_multiplication();
int8_t test_fndsa_fft_split_merge_adjoint();

int8_t test_fndsa_mod_q_reduce_equals_division();
int8_t test_fndsa_mod_q_arithmetic();
int8_t test_fndsa_ntt_multiplication();

int8_t test_fndsa_public_key_encoding();
int8_t test_fndsa_secret_key_encoding();
int8_t test_fndsa_compress_round_trip();
int8_t test_fndsa_decompress_rejects_invalid_encodings();

int8_t test_fndsa_hash_to_point_official_vector();
int8_t test_fndsa_verify_official_kat();
int8_t test_fndsa_verify_rejects_tampering();

int8_t test_fndsa_sampler_z_official_vectors();
int8_t test_fndsa_sampler_base_distribution();
int8_t test_fndsa_sampler_bernoulli_exp_probability();
int8_t test_fndsa_sampler_z_mean_and_variance();

int8_t test_fndsa_complete_secret_key_official_vector();
int8_t test_fndsa_sign_official_vector();
int8_t test_fndsa_sign_then_verify_with_official_key();
int8_t test_fndsa_sign_is_deterministic();
int8_t test_fndsa_sign_rejects_invalid_secret_key();
int8_t test_fndsa_signature_norm_statistics();

int8_t test_fndsa_solve_ntru_official_keys();
int8_t test_fndsa_keygen_round_trip();

int8_t test_fndsa_fpr_shifts_pair();
int8_t test_fndsa_fpr_arithmetic_pair();
int8_t test_fndsa_fpr_conversions_pair();
int8_t test_fndsa_mod_q_arithmetic_pair();
int8_t test_fndsa_secret_key_encoding_pair();
int8_t test_fndsa_complete_secret_key_pair();
int8_t test_fndsa_sampler_base_pair();
int8_t test_fndsa_sampler_bernoulli_exp_pair();
int8_t test_fndsa_sampler_z_pair();
int8_t test_fndsa_round_and_check_norm_pair();
int8_t test_fndsa_sign_not_constant_time_official_vector();
int8_t test_fndsa_sign_pair();

#endif //CT_ALGO_TEST_FNDSA_H
