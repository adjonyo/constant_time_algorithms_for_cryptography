#include <stdio.h>
#include <stdint.h>
#include "../../main/constants.h"
#include "example_utils.h"

static void print_bytes(const char *label, const uint8_t *bytes, uint16_t len) {
    printf("%s", label);
    for (uint16_t i = 0; i < len; ++i)
        printf("%02x ", bytes[i]);
    printf("\n");
}

int8_t example_utils_mask_and_select() {
    const uint32_t a = 0xAAAAAAAAu, b = 0x55555555u;

    printf("\n");
    printf("mask(0)         = 0x%08x\n", utils_mask_uint32_t(0));
    printf("mask(1)         = 0x%08x\n", utils_mask_uint32_t(1));
    printf("mask(0x80)      = 0x%08x\n", utils_mask_uint32_t(0x80));
    printf("a               = 0x%08x\n", a);
    printf("b               = 0x%08x\n", b);
    printf("select(a, b, 1) = 0x%08x\n", utils_select_uint32_t(a, b, 1));
    printf("select(a, b, 0) = 0x%08x\n", utils_select_uint32_t(a, b, 0));

    return EXAMPLE_SUCCESS;
}

int8_t example_utils_comparisons() {
    const uint32_t values[4] = {0, 1, 0x7FFFFFFFu, 0xFFFFFFFFu};

    printf("\n");
    printf("         a          b   a == 0   a == b   a < b\n");
    for (uint8_t i = 0; i < 4; ++i) {
        for (uint8_t j = 0; j < 4; ++j) {
            printf("0x%08x 0x%08x        %d        %d       %d\n", values[i], values[j],
                   utils_is_zero_uint32_t(values[i]),
                   utils_are_equal_uint32_t(values[i], values[j]),
                   utils_is_less_than_uint32_t(values[i], values[j]));
        }
    }
    printf("\n200 > 100 (8-bit operands) = %d\n", utils_is_greater_than_uint8_t(200, 100));
    printf("100 > 200 (8-bit operands) = %d\n", utils_is_greater_than_uint8_t(100, 200));

    return EXAMPLE_SUCCESS;
}

int8_t example_utils_constant_time_memcmp() {
    const uint8_t a[4] = {1, 2, 3, 4};
    const uint8_t b[4] = {1, 2, 3, 4};
    const uint8_t c[4] = {9, 2, 3, 4};
    const uint8_t d[4] = {1, 2, 3, 9};

    printf("\n");
    print_bytes("a = ", a, 4);
    print_bytes("b = ", b, 4);
    print_bytes("c = ", c, 4);
    print_bytes("d = ", d, 4);
    // the result is 0 for equal arrays, and a nonzero value otherwise:
    // unlike memcmp, the position of the first difference has no influence on the execution
    printf("constant_time_memcmp(a, b) = %d\n", constant_time_memcmp(a, b, 4) != 0);
    printf("constant_time_memcmp(a, c) = %d\n", constant_time_memcmp(a, c, 4) != 0);
    printf("constant_time_memcmp(a, d) = %d\n", constant_time_memcmp(a, d, 4) != 0);

    return EXAMPLE_SUCCESS;
}

int8_t example_utils_conditional_copy_and_swap() {
    uint8_t a[4] = {0x11, 0x22, 0x33, 0x44};
    uint8_t b[4] = {0xAA, 0xBB, 0xCC, 0xDD};

    printf("\n");
    print_bytes("a                        = ", a, 4);
    print_bytes("b                        = ", b, 4);
    utils_conditional_swap(a, b, 4, 0);
    print_bytes("a after swap with bit 0  = ", a, 4);
    utils_conditional_swap(a, b, 4, 1);
    print_bytes("a after swap with bit 1  = ", a, 4);
    print_bytes("b after swap with bit 1  = ", b, 4);
    utils_conditional_copy(a, b, 4, 1);
    print_bytes("a after copy with bit 1  = ", a, 4);

    return EXAMPLE_SUCCESS;
}

int8_t example_utils_lookup() {
    const uint8_t table[8] = {10, 20, 30, 40, 50, 60, 70, 80};

    printf("\n");
    print_bytes("table           = ", table, 8);
    // the 8 entries are read for each lookup
    for (uint16_t secret_index = 0; secret_index < 8; secret_index += 3)
        printf("lookup(table, %d) = %02x\n", secret_index, utils_lookup_uint8_t(table, 8, secret_index));

    return EXAMPLE_SUCCESS;
}

int8_t example_utils_secure_zero() {
    uint8_t secret[8] = {1, 2, 3, 4, 5, 6, 7, 8};

    printf("\n");
    print_bytes("secret             = ", secret, 8);
    utils_secure_zero(secret, 8);
    print_bytes("after secure_zero  = ", secret, 8);

    return EXAMPLE_SUCCESS;
}

// the same comparison with the two versions: the variable-time one reads a number of bytes
// which depends on the position of the first difference, i.e. on how much of a guess is correct
int8_t example_utils_pairs() {
    const uint8_t secret[8] = {'p', 'a', 's', 's', 'w', 'o', 'r', 'd'};
    const char *guesses[4] = {"xxxxxxxx", "pxxxxxxx", "passxxxx", "password"};

    printf("\nsecret = \"password\"\n");
    printf("guess       variable time: result, bytes read    constant time: result, bytes read\n");
    for (uint8_t i = 0; i < 4; ++i) {
        int8_t variable = utils_memcmp_not_constant_time(secret, guesses[i], 8);
        int8_t constant = constant_time_memcmp(secret, guesses[i], 8);
        printf("%s    %d, %d                                 %d, 8\n", guesses[i], variable != 0,
               utils_memcmp_not_constant_time_bytes_read(), constant != 0);
    }
    printf("The number of bytes read by the variable-time version tells the attacker how many leading\n");
    printf("characters of the guess are correct: the secret can be found one character at a time.\n");

    return EXAMPLE_SUCCESS;
}
