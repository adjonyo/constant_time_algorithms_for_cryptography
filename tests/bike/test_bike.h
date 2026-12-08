#ifndef CT_ALGO_TEST_BIKE_H
#define CT_ALGO_TEST_BIKE_H

#include "../../src/bike/bike.h"

int8_t test_bike_polynomial_bytes();
int8_t test_bike_word_multiply();
int8_t test_bike_polynomial_multiply();
int8_t test_bike_polynomial_k_square();
int8_t test_bike_polynomial_invert();
int8_t test_bike_polynomial_weight();

int8_t test_bike_sample_indices_pair();
int8_t test_bike_polynomial_set_bits();
int8_t test_bike_hash_h();

int8_t test_bike_decoder_threshold_equals_division();
int8_t test_bike_decoder_counters_at_least();
int8_t test_bike_decode();
int8_t test_bike_decode_pair();
int8_t test_bike_decode_failure();

int8_t test_bike_kat_keygen();
int8_t test_bike_kat_encapsulate();
int8_t test_bike_kat_decapsulate();
int8_t test_bike_kat_secret_key_format();

int8_t test_bike_round_trip();
int8_t test_bike_implicit_rejection();

int8_t test_bike_word_multiply_pair();
int8_t test_bike_polynomial_multiply_pair();
int8_t test_bike_polynomial_invert_pair();
int8_t test_bike_polynomial_weight_pair();
int8_t test_bike_polynomial_set_bits_pair();
int8_t test_bike_hash_h_pair();
int8_t test_bike_decoder_counters_at_least_pair();
int8_t test_bike_keygen_encapsulate_pair();
int8_t test_bike_decapsulate_pair();

#endif //CT_ALGO_TEST_BIKE_H
