#ifndef CT_ALGO_TEST_MLKEM_H
#define CT_ALGO_TEST_MLKEM_H

#include "../../src/mlkem/mlkem.h"

int8_t test_mlkem_sizes();
int8_t test_mlkem_byte_encode_then_decode();
int8_t test_mlkem_sample_ntt_is_in_range();
int8_t test_mlkem_pke_round_trip();

int8_t test_mlkem_keygen_known_answers();
int8_t test_mlkem_768_encaps_known_answer();
int8_t test_mlkem_768_decaps_known_answers();
int8_t test_mlkem_768_check_encapsulation_key();
int8_t test_mlkem_check_decapsulation_key();

int8_t test_mlkem_round_trip();
int8_t test_mlkem_implicit_rejection();


int8_t test_mlkem_keygen_and_encaps_pair();
int8_t test_mlkem_decaps_pair();

#endif //CT_ALGO_TEST_MLKEM_H
