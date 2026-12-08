#include <stdio.h>
#include <stdlib.h>
#include "../../main/constants.h"
#include "test_binary_field.h"

#define NUMBER_OF_TESTS 10

int8_t test_binary_field_is_zero_correctly_returns_zero() {
    binary_field_element_t a;
    binary_field_set_to_zero(&a);

    if (binary_field_is_zero(&a))
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;

}

int8_t test_binary_field_is_zero_correctly_returns_one() {
    binary_field_element_t a;
    binary_field_set_to_all_ones(&a);

    if (!binary_field_is_zero(&a))
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;

}

int8_t test_binary_field_ith_coefficient() {
    binary_field_element_t a;


    uint8_t test_result = 1;

    binary_field_set_to_all_ones(&a);
    for (uint8_t i = 0; i < BINARY_FIELD_DEGREE; ++ i) {
        if (binary_field_ith_coefficient(&a, i) == 0) {
            printf("Error: the bit should be 1, 0 was returned\n");
            printf("i = %d\n", i);
            binary_field_print_element_binary(&a);
            test_result = (uint8_t) (test_result & 0u);
        }
    }

    binary_field_set_to_zero(&a);
    for (uint8_t i = 0; i < BINARY_FIELD_DEGREE; ++ i) {
        if (binary_field_ith_coefficient(&a, i) == 1){
            printf("Error: the bit should be 0, 1 was returned\n");
            printf("i = %d\n", i);
            binary_field_print_element_binary(&a);
            test_result = (uint8_t) (test_result & 0u);
        }
    }

    if (test_result == 0)
        return TEST_FAILURE;
    else
        return TEST_SUCCESS;
}

int8_t test_binary_field_are_equal_correctly_returns_zero() {
    binary_field_element_t a, b;
    binary_field_random_element_not_secure(&a);
    binary_field_copy(&b, &a);

    if (binary_field_are_equal(&a, &b))
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;

}

int8_t test_binary_field_are_equal_correctly_returns_one() {
    binary_field_element_t a, b;
    binary_field_set_to_all_ones(&a);
    binary_field_set_to_one(&b);

    if (!binary_field_are_equal(&a, &b))
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;

}

int8_t test_compute_mask() {
    binary_field_element_t value;
    binary_field_element_t mask;

    for (uint8_t i = 0; i < BINARY_FIELD_DEGREE; ++i) {
        binary_field_set_to_all_ones(&value);
        binary_field_compute_mask(&mask, &value, i);
        if (!binary_field_are_equal(&mask, &value)) {
            printf("\n");
            printf("value = ");
            binary_field_print_element(&value);
            printf("\n");
            printf("bit   = %d\n", i);
            printf("mask  = ");
            binary_field_print_element(&mask);
            printf("\n");
            return TEST_FAILURE;
        }

        binary_field_set_to_zero(&value);
        binary_field_compute_mask(&mask, &value, i);
        if (!binary_field_are_equal(&mask, &value)) {
            printf("\n");
            printf("value = ");
            binary_field_print_element(&value);
            printf("\n");
            printf("bit   = %d\n", i);
            printf("mask  = ");
            binary_field_print_element(&mask);
            printf("\n");
            return TEST_FAILURE;
        }
    }

    binary_field_element_t ones;
    binary_field_element_t zeros;
    binary_field_set_to_all_ones(&ones);
    binary_field_set_to_zero(&zeros);

    for (uint8_t h = 0; h < BINARY_FIELD_NUMBER_OF_WORDS; ++h) {
        for (uint8_t i = 0; i < BINARY_FIELD_DEGREE; ++i) {
            binary_field_set_word_to_all_ones(&value, h);
            binary_field_compute_mask(&mask, &value, i);
            if (i >= h*BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE &&
                    i < (h+1)*BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE) {
                if (!binary_field_are_equal(&mask, &ones)) {
                    printf("\n");
                    printf("value = ");
                    binary_field_print_element(&value);
                    printf("\n");
                    printf("bit   = %d\n", i);
                    printf("mask  = ");
                    binary_field_print_element(&mask);
                    printf("\n");
                    return TEST_FAILURE;
                }
            }
            else {
                if (!binary_field_are_equal(&mask, &zeros)) {
                    printf("\n");
                    printf("value = ");
                    binary_field_print_element(&value);
                    printf("\n");
                    printf("bit   = %d\n", i);
                    printf("mask  = ");
                    binary_field_print_element(&mask);
                    printf("\n");
                    return TEST_FAILURE;
                }
            }
        }
    }

    return TEST_SUCCESS;
}

int8_t test_compute_mask_inverse() {
    binary_field_element_t ones;
    binary_field_element_t zeros;
    binary_field_element_t value;
    binary_field_element_t mask;

    binary_field_set_to_all_ones(&ones);
    binary_field_set_to_zero(&zeros);
    for (uint8_t i = 0; i < BINARY_FIELD_DEGREE; ++i) {
        binary_field_compute_mask_inverse(&mask, &ones, i);
        if (!binary_field_are_equal(&mask, &zeros)) {
            printf("\n");
            printf("value = ");
            binary_field_print_element(&zeros);
            printf("\n");
            printf("bit   = %d\n", i);
            printf("mask  = ");
            binary_field_print_element(&mask);
            printf("\n");
            return TEST_FAILURE;
        }

        binary_field_compute_mask_inverse(&mask, &zeros, i);
        if (!binary_field_are_equal(&mask, &ones)) {
            printf("\n");
            printf("value = ");
            binary_field_print_element(&ones);
            printf("\n");
            printf("bit   = %d\n", i);
            printf("mask  = ");
            binary_field_print_element(&mask);
            printf("\n");
            return TEST_FAILURE;
        }
    }

    for (uint8_t h = 0; h < BINARY_FIELD_NUMBER_OF_WORDS; ++h) {
        for (uint8_t i = 0; i < BINARY_FIELD_DEGREE; ++i) {
            binary_field_set_word_to_all_ones(&value, h);
            binary_field_compute_mask_inverse(&mask, &value, i);
            if (i >= h*BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE &&
                i < (h+1)*BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE) {
                if (!binary_field_are_equal(&mask, &zeros)) {
                    printf("\n");
                    printf("value = ");
                    binary_field_print_element(&value);
                    printf("\n");
                    printf("bit   = %d\n", i);
                    printf("mask  = ");
                    binary_field_print_element(&mask);
                    printf("\n");
                    return TEST_FAILURE;
                }
            }
            else {
                if (!binary_field_are_equal(&mask, &ones)) {
                    printf("\n");
                    printf("value = ");
                    binary_field_print_element(&value);
                    printf("\n");
                    printf("bit   = %d\n", i);
                    printf("mask  = ");
                    binary_field_print_element(&mask);
                    printf("\n");
                    return TEST_FAILURE;
                }
            }
        }
    }

    return TEST_SUCCESS;
}

int8_t test_binary_field_conditional_assignment() {
    binary_field_element_t expected_output_value, output_value;
    binary_field_element_t adding_value;
    binary_field_element_t checking_value;
    uint8_t bit_position;

    binary_field_set_to_one(&output_value);
    binary_field_set_to_zero(&expected_output_value);
    binary_field_set_to_one(&checking_value);
    binary_field_set_to_one(&adding_value);
    bit_position = 0;
    binary_field_conditional_assignment(&output_value, &checking_value, &adding_value, bit_position);
    if (!binary_field_are_equal(&expected_output_value, &output_value)) {
        printf("\nTEST 1\n");
        printf("output value    = ");
        binary_field_print_element(&output_value);
        printf("\n");
        printf("checking value  = ");
        binary_field_print_element(&checking_value);
        printf("\n");
        printf("adding value    = ");
        binary_field_print_element(&adding_value);
        printf("\n");
        printf("bit position = %d\n", bit_position);
        return TEST_FAILURE;
    }

//    binary_field_set_to_one(&adding_value);
    binary_field_copy(&expected_output_value, &output_value);
    bit_position = 1;
    binary_field_conditional_assignment(&output_value, &checking_value, &adding_value, bit_position);
    if (!binary_field_are_equal(&expected_output_value, &output_value)) {
        printf("\nTEST 2\n");
        printf("output value    = ");
        binary_field_print_element(&output_value);
        printf("\n");
        printf("checking value  = ");
        binary_field_print_element(&checking_value);
        printf("\n");
        printf("adding value    = ");
        binary_field_print_element(&adding_value);
        printf("\n");
        printf("bit position = %d\n", bit_position);
        return TEST_FAILURE;
    }
    return TEST_SUCCESS;

}

int8_t test_and_is_commutative() {
    binary_field_element_t a, b, ab, ba;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        binary_field_set_to_all_ones(&a);
        binary_field_random_element_not_secure(&b);

        binary_field_and(&ab, &a, &b);
        binary_field_and(&ba, &b, &a);

        if (!binary_field_are_equal(&ab, &ba)) {
            printf("\na   = ");
            binary_field_print_element(&a);
            printf("\nb   = ");
            binary_field_print_element(&b);
            printf("\na*b = ");
            binary_field_print_element(&ab);
            printf("\nb*a = ");
            binary_field_print_element(&ba);
            printf("\n");
            return TEST_FAILURE;
        }
    }

    return TEST_SUCCESS;
}

int8_t test_add_is_commutative() {
    binary_field_element_t a, b, ab, ba;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        binary_field_set_to_all_ones(&a);
        binary_field_random_element_not_secure(&b);

        binary_field_add(&ab, &a, &b);
        binary_field_add(&ba, &b, &a);

        if (!binary_field_are_equal(&ab, &ba)) {
            printf("\na   = ");
            binary_field_print_element(&a);
            printf("\nb   = ");
            binary_field_print_element(&b);
            printf("\na*b = ");
            binary_field_print_element(&ab);
            printf("\nb*a = ");
            binary_field_print_element(&ba);
            printf("\n");
            return TEST_FAILURE;
        }
    }

    return TEST_SUCCESS;
}

int8_t test_mul_schoolbook_is_commutative() {
    binary_field_element_t a, b;
    binary_field_double_element_t ab, ba;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        binary_field_set_to_all_ones(&a);
        binary_field_random_element_not_secure(&b);

        binary_field_carryless_multiplication_schoolbook(&ab, &a, &b);
        binary_field_carryless_multiplication_schoolbook(&ba, &b, &a);

        if (!binary_field_are_equal(&ab, &ba)) {
            printf("\na   = ");
            binary_field_print_element(&a);
            printf("\nb   = ");
            binary_field_print_element(&b);
            printf("\na*b = ");
            binary_field_print_double_element(&ab);
            printf("\nb*a = ");
            binary_field_print_double_element(&ba);
            printf("\n");
            return TEST_FAILURE;
        }
    }

    return TEST_SUCCESS;
}

int8_t test_mul_karatsuba_is_commutative() {
    binary_field_element_t a, b;
    binary_field_double_element_t ab, ba;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        binary_field_set_to_all_ones(&a);
        binary_field_random_element_not_secure(&b);

        binary_field_carryless_multiplication_karatsuba(&ab, &a, &b);
        binary_field_carryless_multiplication_karatsuba(&ba, &b, &a);

        if (!binary_field_are_equal(&ab, &ba)) {
            printf("\na   = ");
            binary_field_print_element(&a);
            printf("\nb   = ");
            binary_field_print_element(&b);
            printf("\na*b = ");
            binary_field_print_double_element(&ab);
            printf("\nb*a = ");
            binary_field_print_double_element(&ba);
            printf("\n");
            return TEST_FAILURE;
        }
    }

    return TEST_SUCCESS;
}

int8_t test_mul_schoolbook_equals_karatsuba() {
    binary_field_element_t a, b;
    binary_field_double_element_t ab_schoolbook, ab_karatsuba;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        binary_field_set_to_all_ones(&a);
        binary_field_random_element_not_secure(&b);
//        a.value[0] = 0xFF;
//        a.value[1] = 1;
//        b.value[0] = 1;
//        b.value[1] = 1;

        binary_field_carryless_multiplication_schoolbook(&ab_schoolbook, &b, &a);
        binary_field_carryless_multiplication_karatsuba(&ab_karatsuba, &b, &a);

        if (!binary_field_are_equal_double(&ab_schoolbook, &ab_karatsuba)) {
            printf("\na                = ");
            binary_field_print_element(&a);
            printf("\nb                = ");
            binary_field_print_element(&b);
            printf("\na*b [schoolbook] = ");
            binary_field_print_double_element(&ab_schoolbook);
            printf("\na*b [karatsuba]  = ");
            binary_field_print_double_element(&ab_karatsuba);
            printf("\n");
            return TEST_FAILURE;
        }
    }

    return TEST_SUCCESS;
}

int8_t test_binary_field_reduction_x_to_the_power_of_m() {
    binary_field_element_t c, c_expected;
    binary_field_double_element_t a;

//    binary_field_random_element_not_secure(&c);
//    binary_field_carryless_multiplication_schoolbook(&a,&c,&c);

    a.value[2] = 0x0u;
    a.value[1] = 0x80u;
    a.value[0] = 0x0u;
    binary_field_double_set_from_hex_string(&a, "000000800000");
    binary_field_set_from_hex_string(&c_expected, "000021");

    binary_field_red(&c, &a);

    if (!binary_field_are_equal(&c, &c_expected)) {
        printf("\n");
        printf("a              = ");
        binary_field_print_double_element(&a);
        printf(" = ");
        binary_field_print_double_element_binary(&a);
        printf("c              =           ");
        binary_field_print_element(&c);
        printf(" =                       ");
        binary_field_print_element_binary(&c);
        printf("c_expected     =           ");
        binary_field_print_element(&c_expected);
        printf(" =                       ");
        binary_field_print_element_binary(&c_expected);
//TODO: test not passing
        return EXAMPLE_FAILURE;
    }

    return EXAMPLE_SUCCESS;
}

int8_t test_binary_field_inv() {

    binary_field_element_t a;
    binary_field_element_t ac_inv, inv_exponentiation, gcd_inv;

    //initialize a
    binary_field_random_element_not_secure(&a);
    //perform inversions twice
    binary_field_ac_inv(&ac_inv, &a);
    binary_field_ac_inv(&ac_inv, &ac_inv);
    binary_field_exponentiation_inv(&inv_exponentiation, &a);
    binary_field_exponentiation_inv(&inv_exponentiation, &inv_exponentiation);
    binary_field_gcd_inv(&gcd_inv, &a);
    binary_field_gcd_inv(&gcd_inv, &gcd_inv);


    if (!binary_field_are_equal(&ac_inv, &a) || !binary_field_are_equal(&inv_exponentiation, &a) || !binary_field_are_equal(&gcd_inv, &a)) {
        printf("\na                = ");
        binary_field_print_element(&a);
        printf("\nretrieve a [addition chain inversion] = ");
        binary_field_print_element(&ac_inv);
        printf("\nretrieve a [exponentiation inversion]  = ");
        binary_field_print_element(&inv_exponentiation);
        printf("\n");
        printf("\nretrieve a [gcd inversion]  = ");
        binary_field_print_element(&gcd_inv);
        printf("\n");
        return TEST_FAILURE;
    }

    return TEST_SUCCESS;
}

int8_t test_mul_is_commutative() {
    binary_field_element_t a, b;
    binary_field_element_t ab, ba;

    for (uint16_t i = 0; i < NUMBER_OF_TESTS; ++i) {
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);

        binary_field_mul(&ab, &a, &b);
        binary_field_mul(&ba, &b, &a);

        if (!binary_field_are_equal(&ab, &ba)) {
            printf("\na   = ");
            binary_field_print_element(&a);
            printf("\nb   = ");
            binary_field_print_element(&b);
            printf("\na*b = ");
            binary_field_print_element(&ab);
            printf("\nb*a = ");
            binary_field_print_element(&ba);
            printf("\n");
            return TEST_FAILURE;
        }
    }

    return TEST_SUCCESS;
}

int8_t test_binary_field_sqr_equals_mul() {
    binary_field_element_t a, square, product;

    for (uint16_t i = 0; i < 1000; ++i) {
        binary_field_random_element_not_secure(&a);
        binary_field_sqr(&square, &a);
        binary_field_mul(&product, &a, &a);
        if (!binary_field_are_equal(&square, &product)) {
            printf("\na = ");
            binary_field_print_element(&a);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_binary_field_square_multiply() {
    binary_field_element_t a, power, expected, unity;

    binary_field_set_to_one(&unity);
    for (uint16_t i = 0; i < 100; ++i) {
        binary_field_random_element_not_secure(&a);
        a.value[0] |= 0x1u; // a != 0

        // a^5 = a * a * a * a * a
        binary_field_mul(&expected, &a, &a);
        binary_field_mul(&expected, &expected, &a);
        binary_field_mul(&expected, &expected, &a);
        binary_field_mul(&expected, &expected, &a);
        binary_field_square_multiply(&power, &a, 5);
        if (!binary_field_are_equal(&power, &expected))
            return TEST_FAILURE;

        // a^(2^23 - 1) = 1
        binary_field_square_multiply(&power, &a, MULTIPLICATIVE_ORDER_GF_2_23 - 1);
        if (!binary_field_are_equal(&power, &unity))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_binary_field_deg() {
    binary_field_element_t a;
    uint8_t deg;

    for (uint8_t i = 0; i < BINARY_FIELD_DEGREE; ++i) {
        // a = x^i + (random terms of lower degree)
        uint32_t word = ((uint32_t) rand() & ((1u << i) - 1u)) | (1u << i);
        a.value[0] = (uint16_t) word;
        a.value[1] = (uint16_t) (word >> 16u);
        deg = 0xFFu;
        binary_field_deg(&deg, &a);
        if (deg != i) {
            printf("\nexpected degree %d, computed degree %d\n", i, deg);
            return TEST_FAILURE;
        }
    }
    binary_field_set_to_zero(&a);
    binary_field_deg(&deg, &a);
    if (deg != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_binary_field_gcd_inv_equals_ac_inv() {
    binary_field_element_t a, ac_inv, gcd_inv, product, unity;

    binary_field_set_to_one(&unity);
    for (uint16_t i = 0; i < 2000; ++i) {
        binary_field_random_element_not_secure(&a);
        a.value[1] |= (uint16_t) (i & 0x1u); // a != 0 for odd i
        a.value[0] |= (uint16_t) ((i + 1u) & 0x1u); // a != 0 for even i
        binary_field_ac_inv(&ac_inv, &a);
        binary_field_gcd_inv(&gcd_inv, &a);
        binary_field_mul(&product, &a, &gcd_inv);
        if (!binary_field_are_equal(&ac_inv, &gcd_inv) || !binary_field_are_equal(&product, &unity)) {
            printf("\na                          = ");
            binary_field_print_element(&a);
            printf("\naddition chain inversion   = ");
            binary_field_print_element(&ac_inv);
            printf("\ngcd inversion              = ");
            binary_field_print_element(&gcd_inv);
            printf("\n");
            return TEST_FAILURE;
        }
    }

    // the inverse of one is one, the inverse of zero is defined as zero
    binary_field_gcd_inv(&gcd_inv, &unity);
    if (!binary_field_are_equal(&gcd_inv, &unity))
        return TEST_FAILURE;
    binary_field_set_to_zero(&a);
    binary_field_gcd_inv(&gcd_inv, &a);
    if (!binary_field_is_zero(&gcd_inv))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// constant-time functions and their variable-time counterparts

#define NUMBER_OF_PAIR_TESTS 2000

static void edge_element(binary_field_element_t *a, uint16_t i) {
    // zero, one, x^22, all ones, then random elements
    const uint32_t edges[4] = {0x000000u, 0x000001u, 0x400000u, 0x7FFFFFu};

    if (i < 4) {
        a->value[0] = (uint16_t) edges[i];
        a->value[1] = (uint16_t) (edges[i] >> 16u);
    } else {
        binary_field_random_element_not_secure(a);
    }
}

int8_t test_binary_field_comparisons_pair() {
    binary_field_element_t a, b;

    for (uint16_t i = 0; i < NUMBER_OF_PAIR_TESTS; ++i) {
        edge_element(&a, i);
        edge_element(&b, (uint16_t) (i / 4));
        if (binary_field_is_zero(&a) != binary_field_is_zero_not_constant_time(&a)
            || binary_field_are_equal(&a, &b) != binary_field_are_equal_not_constant_time(&a, &b)
            || binary_field_are_equal(&a, &a) != binary_field_are_equal_not_constant_time(&a, &a))
            return TEST_FAILURE;
        // elements which differ in the high word only, or in the low word only
        b = a;
        b.value[1] ^= 0x1u;
        if (binary_field_are_equal(&a, &b) != binary_field_are_equal_not_constant_time(&a, &b))
            return TEST_FAILURE;
        b = a;
        b.value[0] ^= 0x8000u;
        if (binary_field_are_equal(&a, &b) != binary_field_are_equal_not_constant_time(&a, &b))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_binary_field_conditional_assignment_pair() {
    binary_field_element_t output1, output2, checking, adding;

    for (uint16_t i = 0; i < 200; ++i) {
        binary_field_random_element_not_secure(&checking);
        binary_field_random_element_not_secure(&adding);
        for (uint8_t bit = 0; bit < BINARY_FIELD_DEGREE; ++bit) {
            binary_field_random_element_not_secure(&output1);
            output2 = output1;
            binary_field_conditional_assignment(&output1, &checking, &adding, bit);
            binary_field_conditional_assignment_not_constant_time(&output2, &checking, &adding, bit);
            if (!binary_field_are_equal(&output1, &output2))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_binary_field_mul_pair() {
    binary_field_element_t a, b, c1, c2;
    binary_field_double_element_t d1, d2;

    for (uint16_t i = 0; i < NUMBER_OF_PAIR_TESTS; ++i) {
        edge_element(&a, i);
        edge_element(&b, (uint16_t) (i / 4));
        binary_field_carryless_multiplication_schoolbook(&d1, &a, &b);
        binary_field_carryless_multiplication_schoolbook_not_constant_time(&d2, &a, &b);
        if (!binary_field_are_equal_double(&d1, &d2))
            return TEST_FAILURE;
        binary_field_red(&c1, &d1);
        binary_field_red_not_constant_time(&c2, &d1);
        if (!binary_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
        binary_field_mul(&c1, &a, &b);
        binary_field_mul_not_constant_time(&c2, &a, &b);
        if (!binary_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_binary_field_sqr_pair() {
    binary_field_element_t a, c1, c2;
    binary_field_double_element_t d1, d2;

    for (uint16_t i = 0; i < NUMBER_OF_PAIR_TESTS; ++i) {
        edge_element(&a, i);
        binary_field_carryless_squaring(&d1, &a);
        binary_field_carryless_squaring_not_constant_time(&d2, &a);
        if (!binary_field_are_equal_double(&d1, &d2))
            return TEST_FAILURE;
        binary_field_sqr(&c1, &a);
        binary_field_sqr_not_constant_time(&c2, &a);
        if (!binary_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_binary_field_square_multiply_pair() {
    binary_field_element_t a, c1, c2;
    const uint32_t exponents[6] = {0, 1, 2, 0x555555u, 0x7FFFFFu, MULTIPLICATIVE_ORDER_GF_2_23 - 2};

    for (uint16_t i = 0; i < 100; ++i) {
        edge_element(&a, i);
        for (uint8_t j = 0; j < 8; ++j) {
            uint32_t d = j < 6 ? exponents[j] : ((uint32_t) rand() & 0xFFFFFFu);
            binary_field_square_multiply(&c1, &a, d);
            binary_field_square_multiply_not_constant_time(&c2, &a, d);
            if (!binary_field_are_equal(&c1, &c2))
                return TEST_FAILURE;
        }
        binary_field_exponentiation_inv(&c1, &a);
        binary_field_exponentiation_inv_not_constant_time(&c2, &a);
        if (!binary_field_are_equal(&c1, &c2))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_binary_field_deg_pair() {
    binary_field_element_t a;
    uint8_t deg1, deg2;

    for (uint16_t i = 0; i < NUMBER_OF_PAIR_TESTS; ++i) {
        edge_element(&a, i);
        // random degree: clear a random number of high coefficients
        if (i >= 4) {
            uint32_t word = ((uint32_t) a.value[0] | ((uint32_t) a.value[1] << 16u)) >> (rand() % 24);
            a.value[0] = (uint16_t) word;
            a.value[1] = (uint16_t) (word >> 16u);
        }
        binary_field_deg(&deg1, &a);
        binary_field_deg_not_constant_time(&deg2, &a);
        if (deg1 != deg2)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_binary_field_gcd_inv_pair() {
    binary_field_element_t a, c1, c2;

    for (uint16_t i = 0; i < NUMBER_OF_PAIR_TESTS; ++i) {
        edge_element(&a, i);
        binary_field_gcd_inv(&c1, &a);
        binary_field_gcd_inv_not_constant_time(&c2, &a);
        if (!binary_field_are_equal(&c1, &c2)) {
            printf("\na = ");
            binary_field_print_element(&a);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}
