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
// masks and selection

// values close to the boundaries, where carries and borrows are most likely to go wrong
static const uint32_t test_utils_edge_values[] = {
        0x00000000u, 0x00000001u, 0x00000002u, 0x0000FFFFu, 0x00010000u,
        0x7FFFFFFEu, 0x7FFFFFFFu, 0x80000000u, 0x80000001u, 0xFFFFFFFEu, 0xFFFFFFFFu
};
#define TEST_UTILS_NUMBER_OF_EDGE_VALUES (sizeof(test_utils_edge_values) / sizeof(test_utils_edge_values[0]))
#define TEST_UTILS_NUMBER_OF_RANDOM_TESTS 10000

static uint32_t test_utils_random_uint32_t() {
    return ((uint32_t) rand() << 17u) ^ ((uint32_t) rand() << 3u) ^ (uint32_t) rand();
}

int8_t test_utils_mask_uint32_t() {
    for (uint16_t i = 0; i < TEST_UTILS_NUMBER_OF_EDGE_VALUES; ++i) {
        uint32_t a = test_utils_edge_values[i];
        if (utils_mask_uint32_t(a) != (a ? 0xFFFFFFFFu : 0u))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_utils_select_uint32_t() {
    for (uint16_t i = 0; i < TEST_UTILS_NUMBER_OF_RANDOM_TESTS; ++i) {
        uint32_t a = test_utils_random_uint32_t();
        uint32_t b = test_utils_random_uint32_t();
        if (utils_select_uint32_t(a, b, 1) != a || utils_select_uint32_t(a, b, 0) != b)
            return TEST_FAILURE;
        if (utils_select_uint32_t(a, b, 0x80000000u) != a)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// comparison of 32-bit words

int8_t test_utils_is_zero_uint32_t() {
    for (uint16_t i = 0; i < TEST_UTILS_NUMBER_OF_EDGE_VALUES; ++i) {
        uint32_t a = test_utils_edge_values[i];
        if (utils_is_zero_uint32_t(a) != (a == 0))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_utils_are_equal_uint32_t() {
    for (uint16_t i = 0; i < TEST_UTILS_NUMBER_OF_EDGE_VALUES; ++i) {
        for (uint16_t j = 0; j < TEST_UTILS_NUMBER_OF_EDGE_VALUES; ++j) {
            uint32_t a = test_utils_edge_values[i];
            uint32_t b = test_utils_edge_values[j];
            if (utils_are_equal_uint32_t(a, b) != (a == b))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_utils_is_less_than_uint32_t() {
    for (uint16_t i = 0; i < TEST_UTILS_NUMBER_OF_EDGE_VALUES; ++i) {
        for (uint16_t j = 0; j < TEST_UTILS_NUMBER_OF_EDGE_VALUES; ++j) {
            uint32_t a = test_utils_edge_values[i];
            uint32_t b = test_utils_edge_values[j];
            if (utils_is_less_than_uint32_t(a, b) != (a < b)) {
                printf("\n%x < %x\n", a, b);
                return TEST_FAILURE;
            }
        }
    }
    for (uint16_t i = 0; i < TEST_UTILS_NUMBER_OF_RANDOM_TESTS; ++i) {
        uint32_t a = test_utils_random_uint32_t();
        uint32_t b = test_utils_random_uint32_t();
        if (utils_is_less_than_uint32_t(a, b) != (a < b))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// conditional copy and swap

int8_t test_utils_conditional_copy() {
    uint8_t a[5] = {1, 2, 3, 4, 5};
    const uint8_t b[5] = {9, 8, 7, 6, 5};
    const uint8_t original_a[5] = {1, 2, 3, 4, 5};

    utils_conditional_copy(a, b, 5, 0);
    if (memcmp(a, original_a, 5) != 0)
        return TEST_FAILURE;
    utils_conditional_copy(a, b, 5, 1);
    if (memcmp(a, b, 5) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_utils_conditional_swap() {
    uint8_t a[5] = {1, 2, 3, 4, 5};
    uint8_t b[5] = {9, 8, 7, 6, 5};
    const uint8_t original_a[5] = {1, 2, 3, 4, 5};
    const uint8_t original_b[5] = {9, 8, 7, 6, 5};

    utils_conditional_swap(a, b, 5, 0);
    if (memcmp(a, original_a, 5) != 0 || memcmp(b, original_b, 5) != 0)
        return TEST_FAILURE;
    utils_conditional_swap(a, b, 5, 1);
    if (memcmp(a, original_b, 5) != 0 || memcmp(b, original_a, 5) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// lookup table

int8_t test_utils_lookup_uint8_t() {
    uint8_t table[256];

    for (uint16_t i = 0; i < 256; ++i)
        table[i] = (uint8_t) (7u * i + 3u);
    for (uint16_t i = 0; i < 256; ++i) {
        if (utils_lookup_uint8_t(table, 256, i) != table[i])
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// memory cleaning

int8_t test_utils_secure_zero() {
    uint8_t secret[32];

    for (uint8_t i = 0; i < 32; ++i)
        secret[i] = (uint8_t) (i + 1u);
    utils_secure_zero(secret, 32);
    for (uint8_t i = 0; i < 32; ++i) {
        if (secret[i] != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// constant-time functions and their variable-time counterparts

int8_t test_utils_memcmp_pair() {
    uint8_t a[64], b[64];

    for (uint16_t i = 0; i < 64; ++i)
        a[i] = b[i] = (uint8_t) rand();
    if ((constant_time_memcmp(a, b, 64) != 0) != (utils_memcmp_not_constant_time(a, b, 64) != 0))
        return TEST_FAILURE;
    // a difference in each position, including the first and the last one
    for (uint16_t i = 0; i < 64; ++i) {
        b[i] ^= 0x01u;
        if (constant_time_memcmp(a, b, 64) == 0 || utils_memcmp_not_constant_time(a, b, 64) == 0)
            return TEST_FAILURE;
        // the variable-time version has read i + 1 bytes: this is the leak
        if (utils_memcmp_not_constant_time_bytes_read() != i + 1)
            return TEST_FAILURE;
        b[i] ^= 0x01u;
    }
    if (constant_time_memcmp(a, b, 0) != 0 || utils_memcmp_not_constant_time(a, b, 0) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_utils_mask_and_select_pair() {
    for (uint16_t i = 0; i < TEST_UTILS_NUMBER_OF_EDGE_VALUES; ++i) {
        for (uint16_t j = 0; j < TEST_UTILS_NUMBER_OF_EDGE_VALUES; ++j) {
            uint32_t a = test_utils_edge_values[i];
            uint32_t b = test_utils_edge_values[j];
            if (utils_mask_uint32_t(a) != utils_mask_uint32_t_not_constant_time(a))
                return TEST_FAILURE;
            if (utils_select_uint32_t(a, b, a) != utils_select_uint32_t_not_constant_time(a, b, a)
                || utils_select_uint32_t(a, b, b) != utils_select_uint32_t_not_constant_time(a, b, b))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_utils_comparisons_pair() {
    for (uint16_t i = 0; i < TEST_UTILS_NUMBER_OF_EDGE_VALUES; ++i) {
        for (uint16_t j = 0; j < TEST_UTILS_NUMBER_OF_EDGE_VALUES; ++j) {
            uint32_t a = test_utils_edge_values[i];
            uint32_t b = test_utils_edge_values[j];
            if (utils_is_zero_uint32_t(a) != utils_is_zero_uint32_t_not_constant_time(a)
                || utils_are_equal_uint32_t(a, b) != utils_are_equal_uint32_t_not_constant_time(a, b)
                || utils_is_less_than_uint32_t(a, b) != utils_is_less_than_uint32_t_not_constant_time(a, b))
                return TEST_FAILURE;
        }
    }
    for (uint32_t i = 0; i < TEST_UTILS_NUMBER_OF_RANDOM_TESTS; ++i) {
        uint32_t a = test_utils_random_uint32_t();
        uint32_t b = test_utils_random_uint32_t();
        if (utils_is_less_than_uint32_t(a, b) != utils_is_less_than_uint32_t_not_constant_time(a, b))
            return TEST_FAILURE;
    }
    // exhaustive for the small operands
    for (uint16_t a = 0; a < 256; ++a) {
        for (uint16_t b = 0; b < 256; ++b) {
            if (utils_is_greater_than_uint8_t((uint8_t) a, (uint8_t) b)
                != utils_is_greater_than_uint8_t_not_constant_time((uint8_t) a, (uint8_t) b))
                return TEST_FAILURE;
        }
    }
    for (uint32_t a = 0; a < 65536; a += 251) {
        if (utils_is_zero_uint16_t((uint16_t) a) != utils_is_zero_uint16_t_not_constant_time((uint16_t) a))
            return TEST_FAILURE;
        for (uint32_t b = 0; b < 65536; b += 257) {
            if (utils_is_greater_than_uint16_t((uint16_t) a, (uint16_t) b)
                != utils_is_greater_than_uint16_t_not_constant_time((uint16_t) a, (uint16_t) b))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_utils_conditional_copy_and_swap_pair() {
    uint8_t a1[16], b1[16], a2[16], b2[16];

    for (uint8_t bit = 0; bit < 2; ++bit) {
        for (uint8_t i = 0; i < 16; ++i) {
            a1[i] = a2[i] = (uint8_t) rand();
            b1[i] = b2[i] = (uint8_t) rand();
        }
        utils_conditional_swap(a1, b1, 16, bit);
        utils_conditional_swap_not_constant_time(a2, b2, 16, bit);
        if (memcmp(a1, a2, 16) != 0 || memcmp(b1, b2, 16) != 0)
            return TEST_FAILURE;
        utils_conditional_copy(a1, b1, 16, bit);
        utils_conditional_copy_not_constant_time(a2, b2, 16, bit);
        if (memcmp(a1, a2, 16) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_utils_lookup_pair() {
    uint8_t table[256];

    for (uint16_t i = 0; i < 256; ++i)
        table[i] = (uint8_t) rand();
    for (uint16_t i = 0; i < 256; ++i) {
        if (utils_lookup_uint8_t(table, 256, i) != utils_lookup_uint8_t_not_constant_time(table, 256, i))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}
