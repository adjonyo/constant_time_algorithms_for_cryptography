// =============================================
// ==    Classification: TII CONFIDENTIAL     ==
// =============================================

#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <main/constants.h>
#include <memory.h>

#include "binary_field.h"
#include <inttypes.h>
#include <stdint.h>


// Print functions

void binary_field_print_element(const binary_field_element_t *a) {
    printf("0x%04x ", a->value[1]);
    printf("%04x ", a->value[0]);
}

void binary_field_print_double_element(const binary_field_double_element_t *a) {
    printf("0x%04x ", a->value[3]);
    printf("%04x ", a->value[2]);
    printf("%04x ", a->value[1]);
    printf("%04x ", a->value[0]);
}

void print_binary_16bit_word(uint16_t w) {
    for (uint8_t i = 1; i <= 16; ++i) {
        printf("%x", (uint8_t) (w >> (16u - i)) & 0x1u);
    }

}

void binary_field_print_element_binary(const binary_field_element_t *a) {
    int8_t shift = BINARY_FIELD_DEGREE - 1;
    uint8_t current_word, partial_shift;

    while (shift >= 0) {
        current_word = shift / BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE;
        if (current_word == 0)
            partial_shift = shift;
        else
            partial_shift = shift % (current_word * BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE);//no need to time by current_word
        printf("%x", (uint8_t) (a->value[current_word] >> partial_shift) & 0x1u);
        shift--;

    }
    printf("\n");
}

void binary_field_print_double_element_binary(const binary_field_double_element_t *a) {
    int8_t shift = 2 * BINARY_FIELD_DEGREE - 2;
    uint8_t current_word, partial_shift;

    while (shift >= 0) {
        current_word = shift / BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE;
        if (current_word == 0)
            partial_shift = shift;
        else
            partial_shift = shift % (current_word * BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE);
        printf("%x", (uint8_t) (a->value[current_word] >> partial_shift) & 0x1u);
        shift--;

    }
    printf("\n");
}

// Initialization functions

static int x_hexdigit(int ch) {
    if (ch >= '0' && ch <= '9')
        return ch - '0';
    if (ch >= 'A' && ch <= 'F')
        return ch - 'A' + 10;
    if (ch >= 'a' && ch <= 'f')
        return ch - 'a' + 10;
    return -1;
}

uint8_t binary_field_set_from_hex_string(binary_field_element_t *result, const char *h) {

    size_t l = strlen(h);
    if (l > BINARY_FIELD_ELEMENT_BYTE_SIZE * 2) {
        return 0;
    }

    result->value[0] = (uint16_t) x_hexdigit((h[l-0-1]));
    result->value[0] = result->value[0] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-1-1])) << 4u);
    result->value[0] = result->value[0] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-2-1])) << 8u);
    result->value[0] = result->value[0] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-3-1])) << 12u);

    result->value[1] = (uint16_t) x_hexdigit((h[l-4-1]));
    result->value[1] = result->value[1] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-5-1])) << 4u);
    result->value[1] = result->value[1] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-6-1])) << 8u);
//    result->value[1] = result->value[1] ^ (uint16_t) ((uint16_t) x_hexdigit((h[7])) << 12u);

    result->value[1] = result->value[1] & BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;

    return 1;
}


// the input hex string must have length 12
uint8_t binary_field_double_set_from_hex_string(binary_field_double_element_t *result, const char *h) {

    size_t l = strlen(h);
    if (l > BINARY_FIELD_ELEMENT_BYTE_SIZE * 2) {
        return 0;
    }

    result->value[0] = (uint16_t) x_hexdigit((h[l-0-1]));
    result->value[0] = result->value[0] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-1-1])) << 4u);
    result->value[0] = result->value[0] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-2-1])) << 8u);
    result->value[0] = result->value[0] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-3-1])) << 12u);

    result->value[1] = (uint16_t) x_hexdigit((h[l-4-1]));
    result->value[1] = result->value[1] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-5-1])) << 4u);
    result->value[1] = result->value[1] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-6-1])) << 8u);
    result->value[1] = result->value[1] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-7-1])) << 12u);

    result->value[2] = (uint16_t) x_hexdigit((h[l-8-1]));
    result->value[2] = result->value[1] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-9-1])) << 4u);
    result->value[2] = result->value[1] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-10-1])) << 8u);
    result->value[2] = result->value[1] ^ (uint16_t) ((uint16_t) x_hexdigit((h[l-11-1])) << 12u);

//    result->value[3] = (uint16_t) x_hexdigit((h[4]));
//    result->value[3] = result->value[1] ^ (uint16_t) ((uint16_t) x_hexdigit((h[5])) << 4u);
//    result->value[3] = result->value[1] ^ (uint16_t) ((uint16_t) x_hexdigit((h[6])) << 8u);
//    result->value[3] = result->value[1] ^ (uint16_t) ((uint16_t) x_hexdigit((h[7])) << 12u);

//    result->value[1] = result->value[1] & BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;

    return 1;
}

uint8_t binary_field_set_to_zero(binary_field_element_t *a) {
    a->value[1] = 0x0;
    a->value[0] = 0x0;

    return SUCCESS;
}

uint8_t binary_field_set_to_one(binary_field_element_t *a) {
    a->value[1] = 0x0;
    a->value[0] = 0x1;

    return SUCCESS;
}

uint8_t binary_field_set_to_all_ones(binary_field_element_t *a) {
    a->value[1] = BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;
    a->value[0] = ((1u << BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE) - 1);

    return SUCCESS;
}

uint8_t binary_field_set_word_to_all_ones(binary_field_element_t *a, uint8_t word_position) {
    if (word_position == 1) {
        a->value[1] = BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;
        a->value[0] = 0x0u;
    } else if (word_position == 0) {
        a->value[1] = 0x0u;
        a->value[0] = ((1u << BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE) - 1);
    } else {
        return FAILURE;
    }

    return SUCCESS;
}

uint8_t binary_field_random_element_not_secure(binary_field_element_t *a) {
//    srand(time(NULL));
    a->value[1] = rand() & BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;
    a->value[0] = rand();

    return SUCCESS;
}

/*uint8_t binary_field_random_double_element_not_secure(binary_field_element_t *a) {
//    srand(time(NULL));
    a->value[3] = rand();
    a->value[2] = rand();
    a->value[1] = rand();
    a->value[0] = rand();

    return SUCCESS;
}*/

uint8_t binary_field_copy(binary_field_element_t *b, const binary_field_element_t *a) {
    b->value[1] = a->value[1];
    b->value[0] = a->value[0];

    return SUCCESS;
}

// Get functions

uint8_t binary_field_ith_coefficient(const binary_field_element_t *a, uint8_t j) {
    uint8_t bit;
    bit = (uint8_t) (a->value[j / BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE]
            >> (j % BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE)) & 0x1u;

    return bit;
}

// Comparison functions

// return 1 if a is 0, otherwise 0
uint8_t binary_field_is_zero(const binary_field_element_t *a) {
    uint8_t result = 0;
    uint16_t tmp_result = 0;
    uint8_t i = 0;
    // first, OR the word
    for (i = 0; i < BINARY_FIELD_NUMBER_OF_WORDS; ++i)
        tmp_result |= a->value[i];
    // second, OR the accumulated bits
    for (i = 0; i < BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE; ++i)
        result |= (uint8_t) (tmp_result >> i) & 0x1u;
    return (uint8_t) (result ^ 0x1u); // flip last bit
}

// return 1 if a equals b, otherwise 0
uint8_t binary_field_are_equal(const binary_field_element_t *a, const binary_field_element_t *b) {
    uint8_t result = 0;
    uint16_t tmp_result = 0;

    // first, OR the word
    for (uint8_t i = 0; i < BINARY_FIELD_NUMBER_OF_WORDS; ++i)
        tmp_result |= (uint16_t) (a->value[i] ^ b->value[i]);
    // second, OR the accumulated bits
    for (uint8_t i = 0; i < BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE; ++i) {
        result |= (uint8_t) (tmp_result >> i) & 0x1u;
    }
    return (uint8_t) (result ^ 0x1u); // flip bit
}

uint8_t binary_field_are_equal_double(const binary_field_double_element_t *a, const binary_field_double_element_t *b) {
    uint8_t result = 0;
    uint16_t tmp_result = 0;

    // first, OR the word
    for (uint8_t i = 0; i < BINARY_FIELD_DOUBLE_NUMBER_OF_WORDS; ++i)
        tmp_result |= (uint16_t) (a->value[i] ^ b->value[i]);
    // second, OR the accumulated bits
    for (uint8_t i = 0; i < BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE; ++i) {
        result |= (uint8_t) (tmp_result >> i) & 0x1u;
    }
    return (uint8_t) (result ^ 0x1u); // flip bit
}

// constant time branching

// set the mask to all ones if bit is 1, to all zeroes otherwise
uint8_t binary_field_set_mask(binary_field_element_t *mask, uint8_t bit) {
    uint16_t tmp_mask = -((uint16_t) bit);

    for (uint8_t i = 0; i < BINARY_FIELD_NUMBER_OF_WORDS; ++i) {
        mask->value[i] = tmp_mask;
    }
    return SUCCESS;
}

// if j-th bit of a is 1 then mask is set to all ones, otherwise to all zeros
uint8_t binary_field_compute_mask(binary_field_element_t *mask, binary_field_element_t *a, uint8_t bit_position) {
    uint16_t tmp_mask = 0;
    uint8_t j;
    uint16_t bit;
    j = bit_position;

    uint8_t word_position;
    uint8_t relative_shift;

    word_position = bit_position / BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE;
    relative_shift = bit_position % BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE;
    bit = (uint16_t) (a->value[word_position] >> relative_shift) & 1u;
    tmp_mask = (uint16_t) (tmp_mask | (uint16_t) (-bit));
//
//    for (uint8_t i = 0; i < BINARY_FIELD_NUMBER_OF_WORDS;) {
//        // all ones or all zeros
//        bit = (uint16_t) (a->value[i] >> j) & 1u;
//        tmp_mask = (uint16_t) (tmp_mask | (uint16_t) (-bit));
//        i++;
//        j = (bit_position % (i * BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE)); // set j for next round
//    }
    for (uint8_t i = 0; i < BINARY_FIELD_NUMBER_OF_WORDS; ++i) {
        mask->value[i] = tmp_mask;
    }
    mask->value[BINARY_FIELD_NUMBER_OF_WORDS - 1] &= BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;

    return SUCCESS;
}

// if j-th bit of a is 0 then mask is set to all ones, otherwise to all zeros
uint8_t
binary_field_compute_mask_inverse(binary_field_element_t *mask, binary_field_element_t *a, uint8_t bit_position) {
    uint16_t tmp_mask = 0;
    uint8_t j;
    uint16_t bit;
    j = bit_position;

    uint8_t word_position;
    uint8_t relative_shift;

    word_position = bit_position / BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE;
    relative_shift = bit_position % BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE;
    bit = 0x1u - ((uint16_t) (a->value[word_position] >> relative_shift) & 1u);
    tmp_mask = (uint16_t) (tmp_mask | (uint16_t) (-bit));
//
//    for (uint8_t i = 0; i < BINARY_FIELD_NUMBER_OF_WORDS;) {
//        // all ones or all zeros
//        bit = (uint16_t) (a->value[i] >> j) & 1u;
//        tmp_mask = (uint16_t) (tmp_mask | (uint16_t) (-bit));
//        i++;
//        j = (bit_position % (i * BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE)); // set j for next round
//    }
    for (uint8_t i = 0; i < BINARY_FIELD_NUMBER_OF_WORDS; ++i) {
        mask->value[i] = tmp_mask;
    }
    mask->value[BINARY_FIELD_NUMBER_OF_WORDS - 1] &= BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;

    return SUCCESS;
}

// if j-th bit of checking_value is not 0 then output_value = output_value + adding_value, otherwise output_value remains the same
uint8_t
binary_field_conditional_assignment(binary_field_element_t *output_value,
                                    binary_field_element_t *checking_value,
                                    binary_field_element_t *adding_value,
                                    uint8_t bit_position) {

    binary_field_element_t mask;
    binary_field_element_t adding_value_masked;

    binary_field_compute_mask(&mask, checking_value, bit_position);
    binary_field_and(&adding_value_masked, adding_value, &mask);
    binary_field_add(output_value, output_value, &adding_value_masked);

    return SUCCESS;
}

// field operations

// c = a + b, in the field
uint8_t binary_field_and(binary_field_element_t *c, const binary_field_element_t *a, const binary_field_element_t *b) {
    c->value[0] = a->value[0] & b->value[0];
    c->value[1] = a->value[1] & b->value[1];

    return SUCCESS;
}

// c = a + b, in the field
uint8_t binary_field_add(binary_field_element_t *c, const binary_field_element_t *a, const binary_field_element_t *b) {
    c->value[0] = a->value[0] ^ b->value[0];
    c->value[1] = a->value[1] ^ b->value[1];

    return SUCCESS;
}

void multiply_16_bits_elements(uint16_t result[2], const uint16_t *input_a, const uint16_t *input_b) {
    /*
     *      1011 *
     *      0110 =
     *      ----
     *      0000
     *    1 011
     *   10 11
     *  000 0
     * ---------
     * 0011 1010
     */
    uint16_t shifted_a[2] = {0};
    shifted_a[0] = *input_a;
    uint16_t control_bit;
    uint16_t mask;
    result[0] = 0;
    result[1] = 0;
    for (uint16_t i = 0; i < BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE - 0x1u; i++) {
        control_bit = (uint16_t) (*input_b >> i) & 0x01u;
        mask = 0 - control_bit;
        //printf("mask = %x", mask);
        //printf(“%” PRIx64 “\n”, mask);
        result[0] = result[0] ^ (uint16_t) (shifted_a[0] & mask);
        result[1] = result[1] ^ (uint16_t) (shifted_a[1] & mask);

        // shift input_a to the left by 1 bit
        //        binary_field_element_double_length_shift_by_one(&shifted_a[0], &shifted_a[1]);
        uint16_t shifted_out_bit = shifted_a[0] >> (BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE - 0x1u);
        shifted_a[0] <<= 0x1u;
        shifted_a[1] <<= 0x1u;
        shifted_a[1] ^= shifted_out_bit;
    }
    control_bit = (uint16_t) (*input_b >> (BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE - 0x1u)) & 0x01u;
    mask = 0 - control_bit;
    result[0] = result[0] ^ (uint16_t) (shifted_a[0] & mask);
    result[1] = result[1] ^ (uint16_t) (shifted_a[1] & mask);
}

void multiply_7_bits_elements(uint16_t *result, const uint16_t *input_a, const uint16_t *input_b) {
    uint16_t x, y;
    x = *input_a;
    y = *input_b;
    *result = 0;

    for (uint16_t i = 0; i < 7; ++i) {
        *result = *result ^ (y * ((uint16_t) (x >> i) & 0x1u));
        y <<= 0x1u;
    }
}

// c = a * b, as polynomials, school book method
uint8_t binary_field_carryless_multiplication_schoolbook(binary_field_double_element_t *c, const binary_field_element_t *b,
                                                         const binary_field_element_t *a) {
    uint16_t tmp[2], tmp2[2];

    uint8_t verb = 0;

    c->value[0] = 0;
    c->value[1] = 0;
    c->value[2] = 0;
    c->value[3] = 0;

    multiply_16_bits_elements(&c->value[0], &a->value[0], &b->value[0]);
    multiply_16_bits_elements(tmp, &a->value[0], &b->value[1]);
    multiply_16_bits_elements(tmp2, &a->value[1], &b->value[0]);

    if (verb) {
        printf("\n");
        printf("a[1] a[0] = ");
        printf("                ");
        printf(" ");
        printf("                ");
        printf(" ");
        print_binary_16bit_word(a->value[1]);
        printf(" ");
        print_binary_16bit_word(a->value[0]);
        printf("\n");
        printf("b[1] b[0] = ");
        printf("                ");
        printf(" ");
        printf("                ");
        printf(" ");
        print_binary_16bit_word(b->value[1]);
        printf(" ");
        print_binary_16bit_word(b->value[0]);
        printf("\n");
        printf("\na[0]*b[0] = ");
        printf("                ");
        printf(" ");
        printf("                ");
        printf(" ");
        print_binary_16bit_word(c->value[1]);
        printf(" ");
        print_binary_16bit_word(c->value[0]);
        printf("\n");
        printf("a[0]*b[1] = ");
        printf("                ");
        printf(" ");
        print_binary_16bit_word(tmp[1]);
        printf(" ");
        print_binary_16bit_word(tmp[0]);
        printf(" ");
        printf("                ");
        printf("\n");
        printf("a[1]*b[0] = ");
        printf("                ");
        printf(" ");
        print_binary_16bit_word(tmp2[1]);
        printf(" ");
        print_binary_16bit_word(tmp2[0]);
        printf(" ");
        printf("                ");
        printf("\n");
    }
    tmp[0] ^= tmp2[0];
    tmp[1] ^= tmp2[1];
    multiply_7_bits_elements(&c->value[2], &a->value[1], &b->value[1]);

    if (verb) {
        printf("a[1]*b[1] = ");
        print_binary_16bit_word(c->value[3]);
        printf(" ");
        print_binary_16bit_word(c->value[2]);
        printf(" ");
        printf("                ");
        printf(" ");
        printf("                ");
        printf("\n");
    }

    c->value[1] ^= tmp[0];
    c->value[2] ^= tmp[1];

    if (verb) {
        printf("\na * b     = ");
        print_binary_16bit_word(c->value[3]);
        printf(" ");
        print_binary_16bit_word(c->value[2]);
        printf(" ");
        print_binary_16bit_word(c->value[1]);
        printf(" ");
        print_binary_16bit_word(c->value[0]);
        printf("\n");
    }

    return SUCCESS;
}

// c = a * b, as polynomials, Karatsuba method
uint8_t binary_field_carryless_multiplication_karatsuba(binary_field_double_element_t *c, const binary_field_element_t *b,
                                              const binary_field_element_t *a) {
    uint16_t aLbL[2] = {0};
    uint16_t aHbH[2] = {0};
    uint16_t a0_plus_a1_times_b0_plus_b1[2] = {0};

    uint16_t a0_plus_a1, b0_plus_b1;
    uint8_t verb = 0;

    c->value[0] = 0;
    c->value[1] = 0;
    c->value[2] = 0;
    c->value[3] = 0;

    // aL * bL
    multiply_16_bits_elements(aLbL, &a->value[0], &b->value[0]);

    // aH * bH
    multiply_7_bits_elements(&aHbH[0], &a->value[1], &b->value[1]);

    // al * bL + aH * bH - (aL + aH) * (bL + bH)
    a0_plus_a1 = a->value[0] ^ a->value[1];
    b0_plus_b1 = b->value[0] ^ b->value[1];
    multiply_16_bits_elements(a0_plus_a1_times_b0_plus_b1, &a0_plus_a1, &b0_plus_b1);

    c->value[0] = aLbL[0];
    c->value[1] = aLbL[1] ^ aLbL[0] ^ aHbH[0] ^ a0_plus_a1_times_b0_plus_b1[0];
    c->value[2] = aHbH[0] ^ aLbL[1] ^ aHbH[1] ^ a0_plus_a1_times_b0_plus_b1[1];
    c->value[3] = aHbH[1]; // notice that this will always be 0 for GF(2^23)


    if (verb) {
        printf("\n");
        printf("a[0] b[0]                                       = ");
        printf("                ");
        printf(" ");
        printf("                ");
        printf(" ");
        print_binary_16bit_word(aLbL[1]);
        printf(" ");
        print_binary_16bit_word(aLbL[0]);
        printf("\n");
        printf("a[0] b[0] << 32                                 = ");
        printf("                ");
        printf(" ");
        print_binary_16bit_word(aLbL[1]);
        printf(" ");
        print_binary_16bit_word(aLbL[0]);
        printf("                ");
        printf("\n");
        printf("a[1] b[1] << 32                                 = ");
        printf("                ");
        printf(" ");
        print_binary_16bit_word(aHbH[1]);
        printf(" ");
        print_binary_16bit_word(aHbH[0]);
        printf("                ");
        printf("\n");
        printf("a[0]*b[0] + a[1]*b[1] - (a[0]+a[1])*(b[0]+b[1]) = ");
        printf("                ");
        printf(" ");
        print_binary_16bit_word(a0_plus_a1_times_b0_plus_b1[1]);
        printf(" ");
        print_binary_16bit_word(a0_plus_a1_times_b0_plus_b1[0]);
        printf("                ");
        printf("\n");
        printf("a[1] b[1]                                       = ");
        print_binary_16bit_word(aHbH[1]);
        printf(" ");
        print_binary_16bit_word(aHbH[0]);
        printf("                ");
        printf(" ");
        printf("                ");
        printf("\n");
    }
    return SUCCESS;
}


// c = a mod irreducible polynomial = x^23 + x^5 + 1
// TODO
uint8_t binary_field_red(binary_field_element_t *c, const binary_field_double_element_t *a) {
/*
m = 23
w = 16
e = 5
a[0] = a15 a14 a13 a12 a11 a10 a09 a08 a07 a06 a05 a04 a03 a02 a01 a00
a[1] = a31 a30 a29 a28 a27 a26 a25 a24 a23 a22 a21 a20 a19 a18 a17 a16
a[2] = 000 000 000 a44 a43 a42 a41 a40 a39 a38 a37 a36 a35 a34 a33 a32

a[1] % (2^(m-w)-1)                     = |000 000 000 000 000 000 000 000 000 a22 a21 a20 a19 a18 a17 a16|

t1 = a[1] >> (m-w)                     = |000 000 000 000 000 000 000 a31 a30 a29 a28 a27 a26 a25 a24 a23|
t2 = (a[2] % (2^(m-w)-1)) << (w-m % w) = |a38 a37 a36 a35 a34 a33 a32 000 000 000 000 000 000 000 000 000|
t3 = a[2] >> (m-w)                     = |000 000 000 000 000 000 000 000 000:000 a44 a43 a42 a41 a40 a39| = t6 >> e

t1 ^ t2 ^ t3 = (a44,...,a23) * x^0

t4 =                                   = |000 000 000 000 000 000 000 a26 a25 a24 a23 000 000 000 000 000|
t5 =                                   = |000 000 a31 a30 a29 a28 a27 000 000 000 000 000 000 000 000 000|

t4 = t1 << e                           = |000 000 a31 a30 a29 a28 a27 a26 a25 a24 a23 000 000 000 000 000|
t5 = t2 << e                           = |a33 a32 000 000 000 000 000 000 000 000 000 000 000 000 000 000|
t6 = a[2] >> ((m-w)-e)                 = |000 000 000 000 000 a44 a43 a42 a41:a40 a39 a38 a37 a36 a35 a34|

t4 ^ t5 ^ t6 = (a44,...,a23) * x^5

t7 = a[2] >> ((w-m) % w)               = |000 000 000 000 000 000 000 000 000 000 000 000 a44 a43 a42 a41|

t7 = (a44,...,a41) * x^0

t8 = t7 << e                           = |000 000 000 000 000 000 000 a44 a43 a42 a41 000 000 000 000 000|

t8 = (a44,...,a41) * x^5
               2w                                  m                           w                                           e                   0
                                                   :                           |                                                               |
               |a31 a30 a29 a28 a27 a26 a25 a24 a23:a22 a21 a20 a19 a18 a17 a16|a15 a14 a13 a12 a11 a10 a09 a08 a07 a06 a05 a04 a03 a02 a01 a00| ^
               |                                   :                           |                                                               |
t1 =           |                                   :                           |000 000 000 000 000 000 000 a31 a30 a29 a28 a27 a26 a25 a24 a23| ^
t2 =           |                                   :                           |a38 a37 a36 a35 a34 a33 a32 000 000 000 000 000 000 000 000 000| ^
t3 =           |000 000 000 000 000 000 000 000 000:000 a44 a43 a42 a41 a40 a39|                                                               | ^
               |                                   :                           |                                                               |
t4 = t1 << e = |                                   :                           |000 000 a31 a30 a29 a28 a27 a26 a25 a24 a23 000 000 000 000 000| ^
t5 = t2 << e = |                                   :                           |a33 a32 000 000 000 000 000 000 000 000 000 000 000 000 000 000| ^
t6 =           |000 000 000 000 000 a44 a43 a42 a41:a40 a39 a38 a37 a36 a35 a34|                                                               | ^
t7 =           |                                   :                           |000 000 000 000 000 000 000 000 000 000 000 000 a44 a43 a42 a41| ^
t8 =           |                                   :                           |000 000 000 000 000 000 000 a44 a43 a42 a41 000 000 000 000 000| ^
               |000 000 000 000 000 000 000 000 000:        c[1]               |                              c[0]                             |

 */

    uint8_t verb = 0;

    uint16_t t1 = a->value[1] >> 7u;
    uint16_t t2 = (a->value[2] & 0x7Fu) << 9u;
    uint16_t t3 = (a->value[2] >> 7u);
    uint16_t t4 = t1 << 5u;
    uint16_t t5 = t2 << 5u;
    uint16_t t6 = (a->value[2] >> 2u);
    uint16_t t7 = (a->value[2] >> 9u);
    uint16_t t8 = t7 << 5u;

    c->value[0] = (uint16_t) ((uint16_t) ((uint16_t) ((uint16_t) ((uint16_t) (a->value[0] ^ t1) ^ t2) ^ t4) ^ t5) ^ t7) ^ t8;
    c->value[1] = (uint16_t) ((uint16_t) (a->value[1] ^ t3) ^ t6) & 0x7Fu;

    if (verb) {
        printf("\n");
        printf("in[2] =  |");
        print_binary_16bit_word(a->value[2]);
        printf("|\n");
        printf("in[1]|in[0] =  |");
        print_binary_16bit_word(a->value[1]);
        printf("|");
        print_binary_16bit_word(a->value[0]);
        printf("| ^ \n\n");
        printf("t1 =           |                |");
        print_binary_16bit_word(t1);
        printf("| ^ \n");

        printf("t2 =           |                |");
        print_binary_16bit_word(t2);
        printf("| ^ \n");

        printf("t3 =           |");
        print_binary_16bit_word(t3);
        printf("|                | ^ \n\n");

        printf("t4 = t1 << e = |                |");
        print_binary_16bit_word(t4);
        printf("| ^ \n");
        printf("t5 = t2 << e = |                |");
        print_binary_16bit_word(t5);
        printf("| ^ \n");
        printf("t6 =           |");
        print_binary_16bit_word(t6);
        printf("|                | ^ \n\n");

        printf("t7 =           |                |");
        print_binary_16bit_word(t7);
        printf("| ^ \n");
        printf("t8 =           |                |");
        print_binary_16bit_word(t8);
        printf("| ^ \n");

        printf("out[1]|out[0] =|");
        print_binary_16bit_word(c->value[1]);
        printf("|");
        print_binary_16bit_word(c->value[0]);
        printf("\n");

    }

    return SUCCESS;
}

// c = a * b, in the field
uint8_t binary_field_mul(binary_field_element_t *c, const binary_field_element_t *b, const binary_field_element_t *a) {
    binary_field_double_element_t result;
    //Do carryless multiplication
    binary_field_carryless_multiplication_karatsuba(&result, b, a);
    //Do reduction
    binary_field_red(c, &result);
    return SUCCESS;
}

// c = a^2, in the field
uint8_t binary_field_sqr(binary_field_element_t *c, const binary_field_element_t *a) {
    binary_field_mul(c,a, a);
    return SUCCESS;
}

//Set the value of a to the primitive element
// TODO: rework to constant time
uint8_t binary_field_set_to_primitive_element(binary_field_element_t *a) {

    binary_field_element_t c;
    binary_field_element_t unity;
    uint32_t d = 0;
    uint16_t boolean = 0;
    //binary_field_element_t tmp;
    binary_field_element_t boolean_t;
    binary_field_element_t no_boolean_t;
    binary_field_element_t boolean_times_generator;
    binary_field_element_t no_boolean_times_a;
    binary_field_element_t generator;

    //initialization
    binary_field_set_to_one(&unity);
    binary_field_set_to_zero(a);

    //constant time
    for (uint32_t i = 1; i <MULTIPLICATIVE_ORDER_GF_2_23 ; i++) {
            //set a to i
            generator.value[1] = (i >> 16) & BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;
            generator.value[0] = i & ((1 << 16) - 1);
            //compute a^47 and a^178481
            d = 47;
            binary_field_square_multiply(&c, &generator, FACTOR1_OF_MULTIPLICATIVE_ORDER_GF_2_23);
            boolean = binary_field_are_equal(&c, &unity)^1;
            d = 178481;
            binary_field_square_multiply(&c, &generator, FACTOR2_OF_MULTIPLICATIVE_ORDER_GF_2_23);
            boolean &= (binary_field_are_equal(&c, &unity)^1);
            //printf("Boolean out %d \n", boolean);

            //store the generator in a tmp and continue the loop
            boolean_t.value[1] = 0x0000;
            boolean_t.value[0] = boolean;
            no_boolean_t.value[1] = 0x0000;
            no_boolean_t.value[0] = 1-boolean;
            //set tmp to zero
            //binary_field_set_to_zero(&tmp);
            //a = boolean *generator + (1-boolean)a
            binary_field_mul(&boolean_times_generator, &boolean_t, &generator);
            binary_field_mul(&no_boolean_times_a, &no_boolean_t, a);
            binary_field_add(a, &boolean_times_generator, &no_boolean_times_a);
        /*if ((i == 8388607)||(i == 8388606)){
            printf("boolean = %d", boolean);
            binary_field_print_element(&no_boolean_t);
            binary_field_print_element(&boolean_t);
            printf("\n");
        }*/
        }
    return SUCCESS;
}

//multiply finite field element a by a generator
//c = a*0x0000 0002  in GF(2^23)
uint8_t binary_field_mul_generator(binary_field_element_t *c, const binary_field_element_t *a) {
    binary_field_element_t generator;
    //binary_field_set_to_primitive_element(&generator);//cost
    generator.value[1] = 0x0000;
    generator.value[0] = 0x0002;

    binary_field_mul(c, &generator, a);
    return SUCCESS;
}

//Compute c = a^d, for an integer d, using square and multiply method.
// TODO: rework this function to constant time
uint8_t binary_field_square_multiply(binary_field_element_t *c, const binary_field_element_t *a, uint32_t d) {
    binary_field_element_t temp1;
    binary_field_element_t temp2;

    //initialization
    binary_field_set_to_one(&temp1);
    binary_field_copy(&temp2, a);

    for (uint8_t i = 0; i <= BINARY_FIELD_DEGREE; i++) {
        if (d & (1<<i)){
            //multiply
            binary_field_mul(&temp1,&temp1, &temp2);
        }
        //square
        binary_field_sqr(&temp2,&temp2);
    }
    binary_field_copy(c, &temp1);

    return SUCCESS;
}

// Compute c = a^-1, in the field using addition chain exponentiation
//addition chain is [1, 2, 3, 6, 12, 24, 30, 60, 63, 126, 252, 504, 1008, 2016, 2046, 4092, 4095, 8190, 16380, 32760, 65520, 131040, 262080, 524160, 1048320, 2096640, 4193280, 8386560, 8388606]
//chain length is 29
// TODO: compute the number of operations: 22 squares and 6 multiplications
uint8_t binary_field_ac_inv(binary_field_element_t *c, const binary_field_element_t *a) {
    binary_field_element_t temp[ADDITION_CHAIN_LENGTH-2]={0}; // temp length is ADDITION_CHAIN_LENGTH-2 because there is no need to store a, and we send the result directly in c

    binary_field_sqr(&temp[0], a);
    binary_field_mul(&temp[1], &temp[0], a);
    binary_field_sqr(&temp[2], &temp[1]);
    binary_field_sqr(&temp[3], &temp[2]);
    binary_field_sqr(&temp[4], &temp[3]);
    binary_field_mul(&temp[5], &temp[4], &temp[2]);
    binary_field_sqr(&temp[6], &temp[5]);
    binary_field_mul(&temp[7], &temp[6], &temp[1]);
    binary_field_sqr(&temp[8], &temp[7]);
    binary_field_sqr(&temp[9], &temp[8]);
    binary_field_sqr(&temp[10], &temp[9]);
    binary_field_sqr(&temp[11], &temp[10]);
    binary_field_sqr(&temp[12], &temp[11]);
    binary_field_mul(&temp[13], &temp[12], &temp[5]);
    binary_field_sqr(&temp[14], &temp[13]);
    binary_field_mul(&temp[15], &temp[14], &temp[1]);
    binary_field_sqr(&temp[16], &temp[15]);
    binary_field_sqr(&temp[17], &temp[16]);
    binary_field_sqr(&temp[18], &temp[17]);
    binary_field_sqr(&temp[19], &temp[18]);
    binary_field_sqr(&temp[20], &temp[19]);
    binary_field_sqr(&temp[21], &temp[20]);
    binary_field_sqr(&temp[22], &temp[21]);
    binary_field_sqr(&temp[23], &temp[22]);
    binary_field_sqr(&temp[24], &temp[23]);
    binary_field_sqr(&temp[25], &temp[24]);
    binary_field_sqr(&temp[26], &temp[25]);
    binary_field_mul(c, &temp[26], &temp[13]);

    return SUCCESS;
}

//inverse using square and multiply exponentiation: a^-1 = a^(2^23 - 2)
// TODO: rework binary_field_square_multiply to constant time
// TODO: compute the number of operations: 22 squares and 23 multiplications
uint8_t binary_field_exponentiation_inv(binary_field_element_t *c, const binary_field_element_t *a) {

    binary_field_square_multiply(c, a, MULTIPLICATIVE_ORDER_GF_2_23-2);

    return SUCCESS;
}
//take a binary field element a and returning its degree in deg
// TODO: work it constant time
uint8_t binary_field_deg(uint8_t *deg, const binary_field_element_t *a) {
    //first 16 bits
    for (uint8_t i = 0; i <BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE ; ++i) {
        if ((a->value[0])&(1<<i)){
            *deg = i;
        }
    }
    // Remaining bits
    for (uint8_t i = 0; i <BINARY_FIELD_DEGREE - BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE ; ++i) {
        if ((a->value[1])&(1<<i)){
            *deg = i+BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE;
        }
    }

    return SUCCESS;
}

//inverse using gcd
// TODO: rework to constant time, read Fast constant-timegcd computation and modular inversionDaniel J. Bernstein & al
uint8_t binary_field_gcd_inv(binary_field_element_t *c, const binary_field_element_t *a) {
    // TODO
    /*INPUT: A nonzero binary polynomial a of degree at most m − 1.
    OUTPUT: a−1 mod f .
    1. u ← a, v ← f .
    2. g1 ← 1, g2 ← 0.
    3. While u 	= 1 do
        3.1 j ← deg(u) − deg(v).
        3.2 If j < 0 then: u ↔ v, g1 ↔ g2, j ← − j.
        3.3 u ← u + z j v.
        3.4 g1 ← g1 + z jg2.
    4. Return(g1).*/
    //f =x^23 + x^5 + 1 = 0x0000 0000 0100 0000 0000 0000 0001 0001
    binary_field_element_t u;
    binary_field_element_t v;
    binary_field_element_t g1;
    binary_field_element_t g2;
    binary_field_element_t unity;
    binary_field_element_t temp;
    binary_field_element_t x_power_j;
    uint8_t deg_u = 0;
    uint8_t deg_v = 0;
    uint8_t j = 0;
    uint32_t word = 0;

    //initialization
    binary_field_set_to_one(&unity);
    binary_field_copy(&u,a);
    v.value[1]=0x0011;
    v.value[0]=0x0040;
    binary_field_set_to_one(&g1);
    binary_field_set_to_zero(&g2);

    while (binary_field_are_equal(&u, &unity)){
        binary_field_deg(&deg_u, &u);
        binary_field_deg(&deg_v, &v);
        j = deg_u-deg_v;
        if (j<0){
            binary_field_copy(&temp, &u);
            binary_field_copy(&u, &v);
            binary_field_copy(&v, &temp);
            binary_field_copy(&temp, &g1);
            binary_field_copy(&g1, &g2);
            binary_field_copy(&g2, &temp);
            j = -j;
        }
        word=1<<j;
        x_power_j.value[1]=(word >> 16) & BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;
        x_power_j.value[0]=word & ((1 << 16) - 1);
        binary_field_mul(&temp,&x_power_j, &v);
        binary_field_add(&u, &u, &temp);

        binary_field_mul(&temp,&x_power_j, &g2);
        binary_field_add(c, &g1, &temp);
    }

    return SUCCESS;
}

