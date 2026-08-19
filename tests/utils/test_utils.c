// =============================================
// ==    Classification: TII CONFIDENTIAL     ==
// =============================================

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "../../main/constants.h"
#include "src/utils/utils.h"
#include "test_utils.h"

// byte arrays

/* test with null pointer */
int test_constant_time_memcmp_with_null_pointer() {
    if (constant_time_memcmp(NULL, NULL, 0) == memcmp(NULL, NULL, 0))
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;
}

/* test equality */
int test_constant_time_memcmp_with_known_values_1() {
    const unsigned char a1[] = {1};
    const unsigned char b1[] = {1};
    if (constant_time_memcmp(a1, b1, 1) == memcmp(a1, b1, 1))
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;
}

int test_constant_time_memcmp_with_known_values_2() {
    const unsigned char a1[] = {4, 3, 3, 4};
    const unsigned char b1[] = {4, 3, 3, 4};
    if ((constant_time_memcmp(a1, b1, 2) == memcmp(a1, b1, 2)) &&
        (constant_time_memcmp(a1, b1, 4) == memcmp(a1, b1, 4)))
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;
}

/* test with random input */
int test_constant_time_memcmp_with_random_input() {
    srand(time(NULL));

    const uint16_t LEN = 65535;
    unsigned char ar[LEN] = {};
    unsigned char br[LEN] = {};
    for (int i = 0; i < LEN; ++i) {
        unsigned char n = rand() ^ 0xFF;
        ar[i] = n;
        br[i] = n;
    }
    if (constant_time_memcmp(ar, br, LEN) == memcmp(ar, br, LEN))
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;
}

/* test inequality */
int test_constant_time_memcmp_inequality() {
    unsigned char a[] = {0, 1, 2, 3, 4, 5, 6};
    unsigned char b[] = {0, 1, 2, 3, 4, 5, 7};

    if (constant_time_memcmp(a, b, 7) && memcmp(a, b, 7) != 0)
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;
}

// conditional assignment

int8_t test_constant_time_conditional_assignment(){

    uint8_t c = 10;
    uint8_t output1, output2;
    for (uint8_t a = 0; a < UINT8_MAX; ++a) {
        for (uint8_t b = 0; b < UINT8_MAX; ++b) {
            for (uint8_t j = 0; j < 8; ++j) {
                output1 = utils_conditional_assignment(a, b, c, j);
                output2 = utils_constant_time_conditional_assignment(a, b, c, j);
                if (output1 != output2) {
                    printf("\n");
                    printf("a = %d\n", a);
                    printf("b = %d\n", b);
                    printf("c = %d\n", c);
                    printf("j = %d\n", j);
                    printf("non-constant time output = %d\n", output1);
                    printf("constant time output     = %d\n", output2);
                    return TEST_FAILURE;
                }
            }
        }
    }
    return TEST_SUCCESS;
}

// is greater than

int8_t test_utils_is_greater_than_uint8_t() {
    uint8_t a, b;
    int8_t result;

    for (a = 0; a < UINT8_MAX; a++) {
        for (b = 0; b < UINT8_MAX; b++) {
            result = utils_is_greater_than_uint8_t(a, b);
            if (result != (a > b)) {
                printf("\n%x > %x = %d\n", a, b, result);
                return TEST_FAILURE;
            }
        }
    }

    return TEST_SUCCESS;
}

int8_t test_utils_is_greater_than_uint16_t() {
    uint16_t a, b;
    int16_t result;

//    for (a = 0; a < UINT16_MAX; a++) {
//        for (b = 0; b < UINT16_MAX; b++) {
    for (a = 0; a < UINT8_MAX; a++) {
        for (b = 0; b < UINT8_MAX; b++) {
            result = (int16_t) utils_is_greater_than_uint16_t(a * a, b * b);
            if (result != (a * a > b * b)) {
                printf("\n%x > %x = %d\n", a * a, b * b, result);
                return TEST_FAILURE;
            }
        }
    }

    return TEST_SUCCESS;
}