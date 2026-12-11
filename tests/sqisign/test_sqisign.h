#ifndef CT_ALGO_TEST_SQISIGN_H
#define CT_ALGO_TEST_SQISIGN_H

#include "../../src/sqisign/sqisign.h"

int8_t test_sqisign_fp_known_values();
int8_t test_sqisign_fp_boundary_values();
int8_t test_sqisign_fp_identities();
int8_t test_sqisign_fp_pair();

int8_t test_sqisign_fp2_known_values();
int8_t test_sqisign_fp2_identities();
int8_t test_sqisign_fp2_pair();

int8_t test_sqisign_dlog_known_values();
int8_t test_sqisign_dlog_pair();

int8_t test_sqisign_curve_known_values();
int8_t test_sqisign_curve_pair();
int8_t test_sqisign_ladder_known_values();
int8_t test_sqisign_ladder_boundary_values();
int8_t test_sqisign_ladder_pair();
int8_t test_sqisign_biscalar_mul_pair();

int8_t test_sqisign_isogeny_known_values();
int8_t test_sqisign_isogeny_kernel_goes_to_infinity();
int8_t test_sqisign_isogeny_chain_known_values();
int8_t test_sqisign_isogeny_chain_in_two_parts();
int8_t test_sqisign_isogeny_chain_and_its_dual();
int8_t test_sqisign_isogeny_chain_invalid_kernels();
int8_t test_sqisign_isogeny_pair();

#endif //CT_ALGO_TEST_SQISIGN_H
