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

// set the words from a hex string (most significant digit first), reading the digits from the last one.
// The digits which are not in the string are set to zero.
static void binary_field_words_from_hex_string(uint16_t *words, uint8_t number_of_words, const char *h, size_t length) {
    for (uint8_t i = 0; i < number_of_words; ++i)
        words[i] = 0;
    for (size_t i = 0; i < length && i < 4u * number_of_words; ++i)
        words[i / 4u] ^= (uint16_t) ((uint16_t) x_hexdigit(h[length - 1u - i]) << (4u * (i % 4u)));
}

// the input hex string must have length at most 6
uint8_t binary_field_set_from_hex_string(binary_field_element_t *result, const char *h) {

    size_t l = strlen(h);
    if (l > BINARY_FIELD_ELEMENT_BYTE_SIZE * 2) {
        return 0;
    }

    binary_field_words_from_hex_string(result->value, 2, h, l);
    result->value[1] = result->value[1] & BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;

    return 1;
}


// the input hex string must have length at most 12
uint8_t binary_field_double_set_from_hex_string(binary_field_double_element_t *result, const char *h) {

    size_t l = strlen(h);
    if (l > BINARY_FIELD_ELEMENT_BYTE_SIZE * 4) {
        return 0;
    }

    binary_field_words_from_hex_string(result->value, 4, h, l);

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

// insert a zero bit between each pair of consecutive bits of a 16-bit word:
// (b15 ... b1 b0) -> (0 b15 ... 0 b1 0 b0)
static uint32_t binary_field_spread_bits(uint16_t word) {
    uint32_t x = word;
    x = (x | (x << 8u)) & 0x00FF00FFu;
    x = (x | (x << 4u)) & 0x0F0F0F0Fu;
    x = (x | (x << 2u)) & 0x33333333u;
    x = (x | (x << 1u)) & 0x55555555u;
    return x;
}

// c = a^2, as polynomials.
// Squaring a binary polynomial is a linear operation: (sum a_i x^i)^2 = sum a_i x^(2i),
// i.e. it is enough to insert a zero between each pair of consecutive coefficients.
uint8_t binary_field_carryless_squaring(binary_field_double_element_t *c, const binary_field_element_t *a) {
    uint32_t low = binary_field_spread_bits(a->value[0]);
    uint32_t high = binary_field_spread_bits(a->value[1]);

    c->value[0] = (uint16_t) low;
    c->value[1] = (uint16_t) (low >> 16u);
    c->value[2] = (uint16_t) high;
    c->value[3] = (uint16_t) (high >> 16u);

    return SUCCESS;
}

// c = a^2, in the field
uint8_t binary_field_sqr(binary_field_element_t *c, const binary_field_element_t *a) {
    binary_field_double_element_t result;
    binary_field_carryless_squaring(&result, a);
    binary_field_red(c, &result);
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
//The multiplication is always computed, and its result is kept or discarded with a mask,
//so that the sequence of field operations does not depend on the exponent d.
uint8_t binary_field_square_multiply(binary_field_element_t *c, const binary_field_element_t *a, uint32_t d) {
    binary_field_element_t temp1;
    binary_field_element_t temp2;
    binary_field_element_t product;
    uint16_t mask;

    //initialization
    binary_field_set_to_one(&temp1);
    binary_field_copy(&temp2, a);

    for (uint8_t i = 0; i <= BINARY_FIELD_DEGREE; i++) {
        //multiply (always)
        binary_field_mul(&product, &temp1, &temp2);
        //keep the product only if the i-th bit of d is 1
        mask = (uint16_t) (0u - (uint16_t) ((d >> i) & 0x1u));
        for (uint8_t j = 0; j < BINARY_FIELD_NUMBER_OF_WORDS; ++j) {
            temp1.value[j] ^= (uint16_t) (mask & (uint16_t) (temp1.value[j] ^ product.value[j]));
        }
        //square
        binary_field_sqr(&temp2, &temp2);
    }
    binary_field_copy(c, &temp1);

    return SUCCESS;
}

// Compute c = a^-1, in the field using addition chain exponentiation
//addition chain is [1, 2, 3, 6, 12, 24, 30, 60, 63, 126, 252, 504, 1008, 2016, 2046, 4092, 4095, 8190, 16380, 32760, 65520, 131040, 262080, 524160, 1048320, 2096640, 4193280, 8386560, 8388606]
//chain length is 29
// number of operations: 22 squares and 6 multiplications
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
// number of operations: 24 squares and 24 multiplications (see binary_field_square_multiply)
uint8_t binary_field_exponentiation_inv(binary_field_element_t *c, const binary_field_element_t *a) {

    binary_field_square_multiply(c, a, MULTIPLICATIVE_ORDER_GF_2_23-2);

    return SUCCESS;
}
//take a binary field element a and returning its degree in deg
//all the bits are scanned, and the degree is updated with a mask: deg(0) is defined as 0
uint8_t binary_field_deg(uint8_t *deg, const binary_field_element_t *a) {
    uint8_t result = 0;
    uint8_t mask;

    for (uint8_t i = 0; i < BINARY_FIELD_DEGREE; ++i) {
        // all ones if the i-th coefficient of a is 1
        mask = (uint8_t) (0u - binary_field_ith_coefficient(a, i));
        // if the i-th coefficient is 1 then result = i
        result = (uint8_t) ((uint8_t) (result & (uint8_t) ~mask) | (uint8_t) (i & mask));
    }
    *deg = result;

    return SUCCESS;
}

//inverse using gcd
//Constant-time extended gcd from "Fast constant-time gcd computation and modular inversion",
//D. J. Bernstein and B.-Y. Yang, TCHES 2019(3).
//The algorithm performs exactly 2*m-1 "division steps" on the reversed polynomials,
//each step being a conditional swap followed by an elimination: no branch, no degree computation.
//The inverse of zero is defined as zero.
uint8_t binary_field_gcd_inv(binary_field_element_t *c, const binary_field_element_t *a) {
    // irreducible polynomial x^23 + x^5 + 1, with the order of the coefficients reversed
    uint32_t f = 0x840001u;
    uint32_t g = 0;
    uint32_t v = 0;
    uint32_t r = 1;
    uint32_t swap, g0, t, result = 0;
    int32_t delta = 1;
    int32_t delta_mask;

    // g = x^(m-1) * a(1/x): the input with the order of the coefficients reversed
    for (uint8_t i = 0; i < BINARY_FIELD_DEGREE; ++i) {
        g |= (uint32_t) binary_field_ith_coefficient(a, i) << (BINARY_FIELD_DEGREE - 1u - i);
    }

    for (uint8_t i = 0; i < 2u * BINARY_FIELD_DEGREE - 1u; ++i) {
        v <<= 1u;

        // swap = 1...1 if delta > 0 and g(0) != 0, 0...0 otherwise
        swap = (uint32_t) (((uint32_t) (-delta)) >> 31u) & (g & 0x1u);
        swap = 0u - swap;

        // if swap then delta = -delta
        delta_mask = (int32_t) swap;
        delta = (delta ^ delta_mask) - delta_mask;
        delta = delta + 1;

        // if swap then (f, g) = (g, f) and (v, r) = (r, v)
        t = swap & (f ^ g);
        f ^= t;
        g ^= t;
        t = swap & (v ^ r);
        v ^= t;
        r ^= t;

        // g = (g - g(0) * f) / x, r = r - g(0) * v
        g0 = 0u - (g & 0x1u);
        g = (g ^ (g0 & f)) >> 1u;
        r = r ^ (g0 & v);
    }

    // c = x^(m-1) * v(1/x)
    for (uint8_t i = 0; i < BINARY_FIELD_DEGREE; ++i) {
        result |= ((v >> (BINARY_FIELD_DEGREE - 1u - i)) & 0x1u) << i;
    }
    c->value[0] = (uint16_t) result;
    c->value[1] = (uint16_t) (result >> BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE) & BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;

    return SUCCESS;
}

// Variable-time counterparts

static uint16_t binary_field_operation_count = 0;

uint16_t binary_field_not_constant_time_operation_count(void) {
    return binary_field_operation_count;
}

// NOT CONSTANT TIME: the loop stops at the first word which is not zero.
uint8_t binary_field_is_zero_not_constant_time(const binary_field_element_t *a) {
    for (uint8_t i = 0; i < BINARY_FIELD_NUMBER_OF_WORDS; ++i) {
        if (a->value[i] != 0)
            return 0;
    }
    return 1;
}

// NOT CONSTANT TIME: the operator && does not evaluate its second operand when the first one is false.
// The execution time reveals whether the low words of the two elements are equal.
uint8_t binary_field_are_equal_not_constant_time(const binary_field_element_t *a, const binary_field_element_t *b) {
    return (a->value[0] == b->value[0]) && (a->value[1] == b->value[1]);
}

// NOT CONSTANT TIME: branch on a bit of checking_value; the addition is executed or not.
uint8_t binary_field_conditional_assignment_not_constant_time(binary_field_element_t *output_value,
                                                              binary_field_element_t *checking_value,
                                                              binary_field_element_t *adding_value,
                                                              uint8_t bit_position) {
    if (binary_field_ith_coefficient(checking_value, bit_position))
        binary_field_add(output_value, output_value, adding_value);
    return SUCCESS;
}

// c = a * b, as polynomials: shift and add
// NOT CONSTANT TIME: branch on each bit of b; a shifted copy of a is added only for the bits equal to 1.
// The sequence of branches reveals b, and the number of additions reveals its Hamming weight.
uint8_t binary_field_carryless_multiplication_schoolbook_not_constant_time(binary_field_double_element_t *c,
                                                                           const binary_field_element_t *b,
                                                                           const binary_field_element_t *a) {
    uint64_t x = (uint64_t) a->value[0] | ((uint64_t) a->value[1] << 16u);
    uint32_t y = (uint32_t) b->value[0] | ((uint32_t) b->value[1] << 16u);
    uint64_t product = 0;

    for (uint8_t i = 0; i < BINARY_FIELD_DEGREE; ++i) {
        if ((y >> i) & 0x1u)
            product ^= x << i;
    }
    c->value[0] = (uint16_t) product;
    c->value[1] = (uint16_t) (product >> 16u);
    c->value[2] = (uint16_t) (product >> 32u);
    c->value[3] = (uint16_t) (product >> 48u);
    return SUCCESS;
}

// c = a mod x^23 + x^5 + 1: long division
// NOT CONSTANT TIME: branch on each coefficient of degree 23 or more;
// the irreducible polynomial is subtracted only where the coefficient is 1.
uint8_t binary_field_red_not_constant_time(binary_field_element_t *c, const binary_field_double_element_t *a) {
    const uint64_t irreducible_polynomial = 0x800021u;
    uint64_t x = (uint64_t) a->value[0] | ((uint64_t) a->value[1] << 16u)
                 | ((uint64_t) a->value[2] << 32u) | ((uint64_t) a->value[3] << 48u);

    for (int8_t i = 63; i >= (int8_t) BINARY_FIELD_DEGREE; --i) {
        if ((x >> i) & 0x1u)
            x ^= irreducible_polynomial << (i - (int8_t) BINARY_FIELD_DEGREE);
    }
    c->value[0] = (uint16_t) x;
    c->value[1] = (uint16_t) (x >> 16u);
    return SUCCESS;
}

// NOT CONSTANT TIME: see the two functions it calls.
uint8_t binary_field_mul_not_constant_time(binary_field_element_t *c, const binary_field_element_t *b, const binary_field_element_t *a) {
    binary_field_double_element_t result;

    binary_field_carryless_multiplication_schoolbook_not_constant_time(&result, b, a);
    binary_field_red_not_constant_time(c, &result);
    return SUCCESS;
}

// the square of a byte, as a binary polynomial: a zero is inserted between each pair of consecutive bits
static const uint16_t binary_field_squaring_table[256] = {
        0x0000, 0x0001, 0x0004, 0x0005, 0x0010, 0x0011, 0x0014, 0x0015,
        0x0040, 0x0041, 0x0044, 0x0045, 0x0050, 0x0051, 0x0054, 0x0055,
        0x0100, 0x0101, 0x0104, 0x0105, 0x0110, 0x0111, 0x0114, 0x0115,
        0x0140, 0x0141, 0x0144, 0x0145, 0x0150, 0x0151, 0x0154, 0x0155,
        0x0400, 0x0401, 0x0404, 0x0405, 0x0410, 0x0411, 0x0414, 0x0415,
        0x0440, 0x0441, 0x0444, 0x0445, 0x0450, 0x0451, 0x0454, 0x0455,
        0x0500, 0x0501, 0x0504, 0x0505, 0x0510, 0x0511, 0x0514, 0x0515,
        0x0540, 0x0541, 0x0544, 0x0545, 0x0550, 0x0551, 0x0554, 0x0555,
        0x1000, 0x1001, 0x1004, 0x1005, 0x1010, 0x1011, 0x1014, 0x1015,
        0x1040, 0x1041, 0x1044, 0x1045, 0x1050, 0x1051, 0x1054, 0x1055,
        0x1100, 0x1101, 0x1104, 0x1105, 0x1110, 0x1111, 0x1114, 0x1115,
        0x1140, 0x1141, 0x1144, 0x1145, 0x1150, 0x1151, 0x1154, 0x1155,
        0x1400, 0x1401, 0x1404, 0x1405, 0x1410, 0x1411, 0x1414, 0x1415,
        0x1440, 0x1441, 0x1444, 0x1445, 0x1450, 0x1451, 0x1454, 0x1455,
        0x1500, 0x1501, 0x1504, 0x1505, 0x1510, 0x1511, 0x1514, 0x1515,
        0x1540, 0x1541, 0x1544, 0x1545, 0x1550, 0x1551, 0x1554, 0x1555,
        0x4000, 0x4001, 0x4004, 0x4005, 0x4010, 0x4011, 0x4014, 0x4015,
        0x4040, 0x4041, 0x4044, 0x4045, 0x4050, 0x4051, 0x4054, 0x4055,
        0x4100, 0x4101, 0x4104, 0x4105, 0x4110, 0x4111, 0x4114, 0x4115,
        0x4140, 0x4141, 0x4144, 0x4145, 0x4150, 0x4151, 0x4154, 0x4155,
        0x4400, 0x4401, 0x4404, 0x4405, 0x4410, 0x4411, 0x4414, 0x4415,
        0x4440, 0x4441, 0x4444, 0x4445, 0x4450, 0x4451, 0x4454, 0x4455,
        0x4500, 0x4501, 0x4504, 0x4505, 0x4510, 0x4511, 0x4514, 0x4515,
        0x4540, 0x4541, 0x4544, 0x4545, 0x4550, 0x4551, 0x4554, 0x4555,
        0x5000, 0x5001, 0x5004, 0x5005, 0x5010, 0x5011, 0x5014, 0x5015,
        0x5040, 0x5041, 0x5044, 0x5045, 0x5050, 0x5051, 0x5054, 0x5055,
        0x5100, 0x5101, 0x5104, 0x5105, 0x5110, 0x5111, 0x5114, 0x5115,
        0x5140, 0x5141, 0x5144, 0x5145, 0x5150, 0x5151, 0x5154, 0x5155,
        0x5400, 0x5401, 0x5404, 0x5405, 0x5410, 0x5411, 0x5414, 0x5415,
        0x5440, 0x5441, 0x5444, 0x5445, 0x5450, 0x5451, 0x5454, 0x5455,
        0x5500, 0x5501, 0x5504, 0x5505, 0x5510, 0x5511, 0x5514, 0x5515,
        0x5540, 0x5541, 0x5544, 0x5545, 0x5550, 0x5551, 0x5554, 0x5555
};

// c = a^2, as polynomials, with a table
// NOT CONSTANT TIME: the bytes of the secret element are used as indices of a table.
// Which entries are read can be observed through the cache.
uint8_t binary_field_carryless_squaring_not_constant_time(binary_field_double_element_t *c, const binary_field_element_t *a) {
    c->value[0] = binary_field_squaring_table[a->value[0] & 0xFFu];
    c->value[1] = binary_field_squaring_table[a->value[0] >> 8u];
    c->value[2] = binary_field_squaring_table[a->value[1] & 0xFFu];
    c->value[3] = binary_field_squaring_table[a->value[1] >> 8u];
    return SUCCESS;
}

// NOT CONSTANT TIME: see the two functions it calls.
uint8_t binary_field_sqr_not_constant_time(binary_field_element_t *c, const binary_field_element_t *a) {
    binary_field_double_element_t result;

    binary_field_carryless_squaring_not_constant_time(&result, a);
    binary_field_red_not_constant_time(c, &result);
    return SUCCESS;
}

// c = a^d, square and multiply
// NOT CONSTANT TIME: branch on each bit of the exponent d; the multiplication is executed only for the bits equal to 1.
// The sequence of squarings and multiplications reveals the exponent (the attack of Kocher).
uint8_t binary_field_square_multiply_not_constant_time(binary_field_element_t *c, const binary_field_element_t *a, uint32_t d) {
    binary_field_element_t temp1;
    binary_field_element_t temp2;

    binary_field_operation_count = 0;
    binary_field_set_to_one(&temp1);
    binary_field_copy(&temp2, a);

    for (uint8_t i = 0; i <= BINARY_FIELD_DEGREE; i++) {
        if (d & (1u << i)) {
            binary_field_mul(&temp1, &temp1, &temp2);
            binary_field_operation_count++;
        }
        binary_field_sqr(&temp2, &temp2);
    }
    binary_field_copy(c, &temp1);

    return SUCCESS;
}

// NOT CONSTANT TIME in general: see binary_field_square_multiply_not_constant_time.
// Here the exponent 2^23 - 2 is a public constant, so that this particular use does not leak:
// the function is the counterpart of binary_field_exponentiation_inv only for the sake of completeness.
uint8_t binary_field_exponentiation_inv_not_constant_time(binary_field_element_t *c, const binary_field_element_t *a) {
    binary_field_square_multiply_not_constant_time(c, a, MULTIPLICATIVE_ORDER_GF_2_23 - 2);
    return SUCCESS;
}

// NOT CONSTANT TIME: the coefficients are scanned from the top, and the loop stops at the first one which is 1.
// The number of iterations reveals the degree.
uint8_t binary_field_deg_not_constant_time(uint8_t *deg, const binary_field_element_t *a) {
    *deg = 0;
    for (int8_t i = (int8_t) BINARY_FIELD_DEGREE - 1; i >= 0; --i) {
        if (binary_field_ith_coefficient(a, (uint8_t) i)) {
            *deg = (uint8_t) i;
            break;
        }
    }
    return SUCCESS;
}

// degree of a polynomial stored in a 32-bit word (0 for the zero polynomial)
static int8_t binary_field_word_degree(uint32_t x) {
    int8_t degree = 0;

    while (x > 1) {
        x >>= 1u;
        degree++;
    }
    return degree;
}

// c = a^(-1), with the extended Euclidean algorithm for binary polynomials
// (Hankerson, Menezes, Vanstone, Guide to elliptic curve cryptography, Algorithm 2.48). The inverse of 0 is 0.
// NOT CONSTANT TIME: the number of iterations of the loop, the branch which swaps the polynomials,
// the computation of the degrees and the amounts of the shifts all depend on the secret input.
uint8_t binary_field_gcd_inv_not_constant_time(binary_field_element_t *c, const binary_field_element_t *a) {
    uint32_t u = (uint32_t) a->value[0] | ((uint32_t) a->value[1] << 16u);
    uint32_t v = 0x800021u; // x^23 + x^5 + 1
    uint32_t g1 = 1, g2 = 0, tmp;
    int8_t j;

    binary_field_operation_count = 0;
    if (u == 0) {
        binary_field_set_to_zero(c);
        return SUCCESS;
    }
    while (u != 1) {
        binary_field_operation_count++;
        j = (int8_t) (binary_field_word_degree(u) - binary_field_word_degree(v));
        if (j < 0) {
            tmp = u; u = v; v = tmp;
            tmp = g1; g1 = g2; g2 = tmp;
            j = (int8_t) -j;
        }
        u ^= v << j;
        g1 ^= g2 << j;
    }
    c->value[0] = (uint16_t) g1;
    c->value[1] = (uint16_t) (g1 >> 16u) & BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;
    return SUCCESS;
}
