#ifndef CT_ALGO_TEST_SHA3_H
#define CT_ALGO_TEST_SHA3_H

#include "../../src/sha3/sha3.h"

int8_t test_sha3_256_empty_message();
int8_t test_sha3_256_known_answers();
int8_t test_sha3_384_known_answers();
int8_t test_sha3_512_known_answers();
int8_t test_sha3_shake128_known_answers();
int8_t test_sha3_shake256_known_answers();
int8_t test_sha3_incremental_equals_one_shot();

#endif //CT_ALGO_TEST_SHA3_H
