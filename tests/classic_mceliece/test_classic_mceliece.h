#ifndef CT_ALGO_TEST_CLASSIC_MCELIECE_H
#define CT_ALGO_TEST_CLASSIC_MCELIECE_H

#include "../../src/classic_mceliece/classic_mceliece.h"

int8_t test_classic_mceliece_gf_multiply();
int8_t test_classic_mceliece_gf_square();
int8_t test_classic_mceliece_gf_inverse();
int8_t test_classic_mceliece_extension_multiply();

int8_t test_classic_mceliece_sort();
int8_t test_classic_mceliece_control_bits();

int8_t test_classic_mceliece_field_ordering();
int8_t test_classic_mceliece_irreducible();
int8_t test_classic_mceliece_matrix_generation_failure();

int8_t test_classic_mceliece_fixed_weight();
int8_t test_classic_mceliece_berlekamp_massey();

int8_t test_classic_mceliece_kat_keygen();
int8_t test_classic_mceliece_kat_keygen_from_final_seed();
int8_t test_classic_mceliece_kat_encapsulate();
int8_t test_classic_mceliece_kat_decapsulate();
int8_t test_classic_mceliece_kat_error_vector();

int8_t test_classic_mceliece_round_trip();
int8_t test_classic_mceliece_decode();
int8_t test_classic_mceliece_implicit_rejection();

int8_t test_classic_mceliece_permutation_pairs();
int8_t test_classic_mceliece_field_ordering_pair();
int8_t test_classic_mceliece_irreducible_pair();
int8_t test_classic_mceliece_matrix_generation_pair();
int8_t test_classic_mceliece_encode_pair();
int8_t test_classic_mceliece_berlekamp_massey_pair();
int8_t test_classic_mceliece_decode_pair();
int8_t test_classic_mceliece_keygen_pair();
int8_t test_classic_mceliece_kem_pair();

#endif //CT_ALGO_TEST_CLASSIC_MCELIECE_H
