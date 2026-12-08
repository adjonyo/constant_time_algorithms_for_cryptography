#include <stdio.h>
#include <time.h>
#include "../../main/constants.h"
#include "example_binary_field.h"


int8_t example_binary_field_print_macros() {
    printf("\n");
    printf("Binary field GF(2^%d)\n", BINARY_FIELD_DEGREE);
    printf("Binary field elements are represented using 2 uint%d_t \n", BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE);
    printf("The most significant word is masked with the value 0x%x\n", BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD);

    return EXAMPLE_SUCCESS;
}

int8_t example_binary_field_print_element_hex() {
    binary_field_element_t a;
    printf("\n");
    binary_field_set_to_zero(&a);//Didn't check on return code
    printf("zero element     = ");
    binary_field_print_element(&a);
    printf("\n");
    binary_field_set_to_one(&a);
    printf("unity element    = ");
    binary_field_print_element(&a);
    printf("\n");
    binary_field_set_to_all_ones(&a);
    printf("all ones element = ");
    binary_field_print_element(&a);
    printf("\n");
    binary_field_random_element_not_secure(&a);
    printf("random element   = ");
    binary_field_print_element(&a);
    printf("\n");

    return EXAMPLE_SUCCESS;
}

int8_t example_binary_field_print_element_binary() {

    binary_field_element_t a;
    printf("\n");

    binary_field_set_to_zero(&a);
    printf("zero element[hex]     = ");
    binary_field_print_element(&a);
    printf("\n");
    printf("zero element[bin]     = ");
    binary_field_print_element_binary(&a);
    printf("\n");

    binary_field_set_to_one(&a);
    printf("unity element[hex]    = ");
    binary_field_print_element(&a);
    printf("\n");
    printf("unity element[bin]    = ");
    binary_field_print_element_binary(&a);
    printf("\n");

    binary_field_set_to_all_ones(&a);
    printf("all ones element[hex] = ");
    binary_field_print_element(&a);
    printf("\n");
    printf("all ones element[bin] = ");
    binary_field_print_element_binary(&a);
    printf("\n");

    binary_field_random_element_not_secure(&a);
    printf("random element[hex]   = ");
    binary_field_print_element(&a);
    printf("\n");
    printf("random element[bin]   = ");
    binary_field_print_element_binary(&a);
    printf("\n");

    return EXAMPLE_SUCCESS;
}

int8_t example_binary_field_addition() {
    binary_field_element_t a;//init var after declaration
    binary_field_element_t b;
    binary_field_element_t c;

    binary_field_random_element_not_secure(&a);
    binary_field_random_element_not_secure(&b);
    binary_field_random_element_not_secure(&c); //Don't need.
    printf("\n");
    printf("a   = ");
    binary_field_print_element(&a);
    printf(" = ");
    binary_field_print_element_binary(&a);
    printf("b   = ");
    binary_field_print_element(&b);
    printf(" = ");
    binary_field_print_element_binary(&b);
    printf("a+b = ");
    binary_field_add(&c, &b, &a);
    binary_field_print_element(&c);
    printf(" = ");
    binary_field_print_element_binary(&c);

    return EXAMPLE_SUCCESS;
}

int8_t example_binary_field_carryless_multiplication_schoolbook() {
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_double_element_t c;

    binary_field_random_element_not_secure(&a);
    binary_field_random_element_not_secure(&b);
    printf("\n");
    printf("a   = ");
    binary_field_print_element(&a);
    printf(" = ");
    binary_field_print_element_binary(&a);
    printf("b   = ");
    binary_field_print_element(&b);
    printf(" = ");
    binary_field_print_element_binary(&b);
    printf("a*b = ");
    binary_field_carryless_multiplication_schoolbook(&c, &b, &a);
    binary_field_print_double_element(&c);
    printf(" = ");
    binary_field_print_double_element_binary(&c);

    return EXAMPLE_SUCCESS;
}


int8_t example_binary_field_carryless_multiplication_karatsuba() {
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_double_element_t c;

    binary_field_random_element_not_secure(&a);
    binary_field_random_element_not_secure(&b);
    printf("\n");
    printf("a   = ");
    binary_field_print_element(&a);
    printf(" = ");
    binary_field_print_element_binary(&a);
    printf("b   = ");
    binary_field_print_element(&b);
    printf(" = ");
    binary_field_print_element_binary(&b);
    printf("a*b = ");
    binary_field_carryless_multiplication_karatsuba(&c, &b, &a);
    binary_field_print_double_element(&c);
    printf(" = ");
    binary_field_print_double_element_binary(&c);

    return EXAMPLE_SUCCESS;
}

int8_t example_binary_field_reduction() {
    binary_field_element_t c;
    binary_field_double_element_t a;

    binary_field_random_element_not_secure(&c);
    binary_field_carryless_multiplication_schoolbook(&a,&c,&c);

//    a.value[2] = 0x0u;
//    a.value[1] = 0x80u;
//    a.value[0] = 0x0u;

    binary_field_red(&c, &a);
    printf("\n");
    printf("a              = ");
    binary_field_print_double_element(&a);
    printf(" = ");
    binary_field_print_double_element_binary(&a);
    printf("a mod irr_poly =           ");
    binary_field_print_element(&c);
    printf(" =                       ");
    binary_field_print_element_binary(&c);

    return EXAMPLE_SUCCESS;
}

int8_t example_binary_field_mul() {
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;

    binary_field_random_element_not_secure(&a);
    binary_field_random_element_not_secure(&b);
    printf("\n");
    printf("a   = ");
    binary_field_print_element(&a);
    printf(" = ");
    binary_field_print_element_binary(&a);
    printf("b   = ");
    binary_field_print_element(&b);
    printf(" = ");
    binary_field_print_element_binary(&b);
    printf("a*b mod x^23 + x^5 + 1 = ");
    binary_field_mul(&c, &b, &a);
    binary_field_print_element(&c);
    printf(" = ");
    binary_field_print_element_binary(&c);

    return EXAMPLE_SUCCESS;
}

int8_t example_binary_field_sqr() {
    binary_field_element_t c;
    binary_field_element_t a;

    binary_field_random_element_not_secure(&a);
    printf("\n");
    printf("a              = ");
    binary_field_print_element(&a);
    printf(" = ");
    binary_field_print_element_binary(&a);
    //compute square
    binary_field_sqr(&c,&a);
    printf("a^2 mod x^23 + x^5 + 1 =           ");
    binary_field_print_element(&c);
    printf(" =                       ");
    binary_field_print_element_binary(&c);

    return EXAMPLE_SUCCESS;
}

//2^23 - 1 = 8388608 -1 = 178481 * 47
int8_t example_binary_field_print_primitive_element_pow() {
    binary_field_element_t a;
    binary_field_element_t c;

    binary_field_set_to_primitive_element(&a);
    printf("\n");
    printf("Generator =           ");
    binary_field_print_element(&a);
    printf(" =                       ");
    binary_field_print_element_binary(&a);


    //Printing all primitive element powers
    /*for (uint32_t i = 0; i <=8388609 ; i++) {
        binary_field_square_multiply(&c, &a, i);
        printf("\n");
        printf("Generator^%d=           ", i);
        binary_field_print_element(&c);
        printf(" =                       ");
        binary_field_print_element_binary(&c);
    }*/
    return EXAMPLE_SUCCESS;
}

int8_t example_binary_field_square_multiply() {
    binary_field_element_t c;
    binary_field_element_t a;
    uint32_t d = 8388608;

    //initialization
    binary_field_random_element_not_secure(&a);

    printf("\n");
    printf("a              = ");
    binary_field_print_element(&a);
    printf(" = ");
    binary_field_print_element_binary(&a);
    //compute c = a^d
    binary_field_square_multiply(&c, &a, d);
    printf("a^%d mod x^23 + x^5 + 1 =           ", d);
    binary_field_print_element(&c);
    printf(" =                       ");
    binary_field_print_element_binary(&c);

    return EXAMPLE_SUCCESS;
}

int8_t example_binary_field_inv() {
    binary_field_element_t ac_inv;
    binary_field_element_t a;
    binary_field_element_t exponentiation_inv;
    binary_field_element_t gcd_inv;
    binary_field_element_t product;

    binary_field_random_element_not_secure(&a);
    printf("\n");
    printf("a              = ");
    binary_field_print_element(&a);
    printf(" = ");
    binary_field_print_element_binary(&a);
    //compute ac_inv = a^-1
    binary_field_ac_inv(&ac_inv,&a);
    printf("a^-1 mod x^23 + x^5 + 1                        =           ");
    binary_field_print_element(&ac_inv);
    printf(" =                       ");
    binary_field_print_element_binary(&ac_inv);

    //test the inverse
    printf("\n");
    binary_field_mul(&product, &ac_inv, &a);
    printf("a * a^-1                                       =           ");
    binary_field_print_element(&product);
    printf(" =                       ");
    binary_field_print_element_binary(&product);

    //compare with inverse with exponentiation: a^-1 = a^(2^23 - 2)
    binary_field_exponentiation_inv(&exponentiation_inv, &a);
    printf("Inverse with exponentiation: a^-1 = a^(2^23 - 2)=           ");
    binary_field_print_element(&exponentiation_inv);
    printf(" =                       ");
    binary_field_print_element_binary(&exponentiation_inv);

    //compare with gcd inverse: a^-1 = a^(2^23 - 2)
    binary_field_gcd_inv(&gcd_inv, &a);
    printf("GCD inverse                                      =           ");
    binary_field_print_element(&gcd_inv);
    printf(" =                       ");
    binary_field_print_element_binary(&gcd_inv);

    return EXAMPLE_SUCCESS;
}


int8_t example_binary_field_deg() {
    binary_field_element_t a;
    uint8_t deg = 0;


    binary_field_random_element_not_secure(&a);
    //binary_field_deg(&deg, &a);
    printf("\n");
    printf("a              = ");
    binary_field_print_element(&a);
    printf(" = ");
    binary_field_print_element_binary(&a);

    binary_field_deg(&deg, &a);
    printf("\n");
    printf("deg(a)              = %d\n", deg);


    return EXAMPLE_SUCCESS;
}

int8_t example_binary_field_carryless_squaring() {
    binary_field_element_t a, square;
    binary_field_double_element_t double_square;

    binary_field_set_from_hex_string(&a, "00000d"); // x^3 + x^2 + 1
    binary_field_carryless_squaring(&double_square, &a);
    binary_field_sqr(&square, &a);

    printf("\n");
    printf("a                         = ");
    binary_field_print_element_binary(&a);
    printf("a^2, as a polynomial      = ");
    binary_field_print_double_element_binary(&double_square);
    printf("a^2, in the field         = ");
    binary_field_print_element_binary(&square);

    return EXAMPLE_SUCCESS;
}

// the three inversion methods return the same element
int8_t example_binary_field_inv_three_methods() {
    binary_field_element_t a, ac_inv, exponentiation_inv, gcd_inv, product;

    binary_field_set_from_hex_string(&a, "183c55");
    binary_field_ac_inv(&ac_inv, &a);
    binary_field_exponentiation_inv(&exponentiation_inv, &a);
    binary_field_gcd_inv(&gcd_inv, &a);
    binary_field_mul(&product, &a, &gcd_inv);

    printf("\n");
    printf("a                                 = ");
    binary_field_print_element(&a);
    printf("\na^(-1) [addition chain]           = ");
    binary_field_print_element(&ac_inv);
    printf("\na^(-1) [square and multiply]      = ");
    binary_field_print_element(&exponentiation_inv);
    printf("\na^(-1) [constant-time gcd]        = ");
    binary_field_print_element(&gcd_inv);
    printf("\na * a^(-1)                        = ");
    binary_field_print_element(&product);
    printf("\n");

    if (binary_field_are_equal(&ac_inv, &gcd_inv) && binary_field_are_equal(&ac_inv, &exponentiation_inv))
        return EXAMPLE_SUCCESS;
    else
        return EXAMPLE_FAILURE;
}

// the same operations with the variable-time and the constant-time versions:
// the amount of work of the first ones depends on the secret
int8_t example_binary_field_pairs() {
    binary_field_element_t a, c1, c2;
    const uint32_t exponents[3] = {0x000001u, 0x0F0F0Fu, 0x7FFFFFu};
    const char *inputs[3] = {"000002", "183c55", "7fffff"};

    binary_field_set_from_hex_string(&a, "183c55");
    printf("\nExponentiation a^d: number of field multiplications\n");
    printf("exponent d    variable time    constant time    same result\n");
    for (uint8_t i = 0; i < 3; ++i) {
        binary_field_square_multiply_not_constant_time(&c1, &a, exponents[i]);
        binary_field_square_multiply(&c2, &a, exponents[i]);
        printf("0x%06x      %2d               24               %s\n", exponents[i],
               binary_field_not_constant_time_operation_count(), binary_field_are_equal(&c1, &c2) ? "yes" : "NO");
    }

    printf("\nInversion: number of iterations of the Euclidean algorithm\n");
    printf("input a       variable time    constant time    same result\n");
    for (uint8_t i = 0; i < 3; ++i) {
        binary_field_set_from_hex_string(&a, inputs[i]);
        binary_field_gcd_inv_not_constant_time(&c1, &a);
        binary_field_gcd_inv(&c2, &a);
        printf("0x%s      %2d               45               %s\n", inputs[i],
               binary_field_not_constant_time_operation_count(), binary_field_are_equal(&c1, &c2) ? "yes" : "NO");
    }

    return EXAMPLE_SUCCESS;
}
