#ifndef CT_ALGO_TEST_SLHDSA_H
#define CT_ALGO_TEST_SLHDSA_H

#include "../../src/slhdsa/slhdsa.h"

int8_t test_slhdsa_parameters();
int8_t test_slhdsa_address();
int8_t test_slhdsa_base_2b();
int8_t test_slhdsa_wots_message_to_digits();

int8_t test_slhdsa_chain();
int8_t test_slhdsa_wots_round_trip();
int8_t test_slhdsa_xmss_round_trip();
int8_t test_slhdsa_fors_round_trip();

int8_t test_slhdsa_keygen_acvp();
int8_t test_slhdsa_sign_internal_acvp();
int8_t test_slhdsa_sign_external_acvp();
int8_t test_slhdsa_verify_acvp();

int8_t test_slhdsa_round_trip_and_tampering();

#endif //CT_ALGO_TEST_SLHDSA_H
