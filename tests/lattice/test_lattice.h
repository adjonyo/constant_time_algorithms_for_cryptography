#ifndef CT_ALGO_TEST_LATTICE_H
#define CT_ALGO_TEST_LATTICE_H

#include "../../src/lattice/lattice.h"

int8_t test_lattice_compress_equals_division();
int8_t test_lattice_compress_then_decompress();

int8_t test_lattice_message_to_polynomial();
int8_t test_lattice_message_round_trip();
int8_t test_lattice_message_round_trip_with_noise();

int8_t test_lattice_sample_centered_binomial();
int8_t test_lattice_sample_centered_binomial_eta3();
int8_t test_lattice_sample_gaussian();

int8_t test_lattice_implicit_rejection();


int8_t test_lattice_polynomial_to_message_pair();
int8_t test_lattice_sample_centered_binomial_pair();
int8_t test_lattice_implicit_rejection_pair();

#endif //CT_ALGO_TEST_LATTICE_H
