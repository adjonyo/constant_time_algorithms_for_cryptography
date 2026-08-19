
// =============================================
// ==    Classification: TII CONFIDENTIAL     ==
// =============================================
#include <stdlib.h>
#include <memory.h>
#include "../../src/binary_field/binary_field.h"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include "../../main/constants.h"
#include "benchmark_binary_field.h"

int8_t benchmark_binary_field_print_element()
{
    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_print_double_element()
{
    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_print_element_binary()
{
    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_print_double_element_binary()
{
    return BENCHMARK_SUCCESS;
}

// Initialization functions benchmark

int8_t benchmark_binary_field_double_set_from_hex_string()
{
    return BENCHMARK_SUCCESS;
}
int8_t benchmark_binary_field_set_from_hex_string()
{
    return BENCHMARK_SUCCESS;
}
int8_t benchmark_binary_field_set_to_zero()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;

    start = clock();
    binary_field_set_to_zero(&a);
    diff = clock() - start;
    printf("\n");
    printf("Binary field element set to zero executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_set_to_one()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;

    start = clock();
    binary_field_set_to_one(&a);
    diff = clock() - start;
    printf("\n");
    printf("Binary field element set to one executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_set_to_all_ones()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;

    start = clock();
    binary_field_set_to_all_ones(&a);
    diff = clock() - start;
    printf("\n");
    printf("Binary field element set all to one executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);
    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_set_word_to_all_ones()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    uint8_t word_position = 0;

    //measure time to set the first word bits to all one
    start = clock();
    binary_field_set_word_to_all_ones(&a, word_position);
    diff = clock() - start;
    printf("\n");
    printf("Binary field element set first word to one executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);

    //measure time to set the second word bits to all one
    word_position = 1;
    start = clock();
    binary_field_set_word_to_all_ones(&a, word_position);
    diff = clock() - start;
    printf("\n");
    printf("Binary field element set second word to one executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_random_element_not_secure()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;

    start = clock();
    binary_field_random_element_not_secure(&a);
    diff = clock() - start;
    printf("\n");
    printf("Create random binary field element executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);
    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_copy()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    binary_field_element_t b;

    start = clock();
    binary_field_copy(&b, &a);
    diff = clock() - start;
    printf("\n");
    printf("Copy binary field element executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);
    return BENCHMARK_SUCCESS;
}

// Get functions benchmark

int8_t benchmark_binary_field_ith_coefficient()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    uint8_t bit = 0;

    for (uint8_t i = 0; i <=22 ; ++i) {
        start = clock();
        bit = binary_field_ith_coefficient(&a, i);
        diff = clock() - start;
        printf("\n");
        printf("Binary field extract %d coefficient executed in:\t\t%.3lf ms\n", i, 1000 * diff / (double)CLOCKS_PER_SEC);
    }
    return BENCHMARK_SUCCESS;
}

// Comparison functions benchmark

int8_t benchmark_binary_field_is_zero()
{
    /*clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;

    binary_field_set_to_zero(&a);
    start = clock();
    binary_field_is_zero(&a);
    diff = clock() - start;
    printf("\n");
    printf("Check if binary field (zero) element is zero executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);
    binary_field_random_element_not_secure(&a);
    start = clock();
    binary_field_is_zero(&a);
    diff = clock() - start;
    printf("\n");
    printf("Check if binary field (random) element is zero executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);*/
    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_are_equal()
{
    /*clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    binary_field_element_t b;

    binary_field_random_element_not_secure(&a);
    binary_field_random_element_not_secure(&b);
    start = clock();
    binary_field_are_equal(&a, &b);
    diff = clock() - start;
    printf("\n");
    printf("Check if two binary field elements(not equal elements) are equal executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);
    binary_field_copy(&b, &a);
    start = clock();
    binary_field_are_equal(&a, &b);
    diff = clock() - start;
    printf("\n");
    printf("Check if two binary field elements(equal elements) are equal executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);*/
    return BENCHMARK_SUCCESS;
}
int8_t benchmark_binary_field_are_equal_double()
{
    /*clock_t start = 0;
    clock_t diff = 0;
    const binary_field_double_element_t a = {0x6a, 0x0f, 0x5b, 0x0};
    const binary_field_double_element_t b;
    const binary_field_double_element_t c = {0x6a,0x0f, 0x5b, 0x0};

    //binary_field_random_element_not_secure(&a);
    //binary_field_random_element_not_secure(&b);
    *//*
    a.value[3]=0x0;
    a.value[2]=0x5b;
    a.value[1]=0x0f;
    a.value[0]=0x6a;
     *//*
    start = clock();
    binary_field_are_equal_double(&a, &b);
    diff = clock() - start;
    printf("\n");
    printf("Check if two binary field elements(not equal elements) are equal executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);
    //binary_field_copy(&b, &a);
    *//*
    b.value[3]=0x0;
    b.value[2]=0x5b;
    b.value[1]=0x0f;
    b.value[0]=0x6a;
     *//*
    start = clock();
    binary_field_are_equal_double(&a, &c);
    diff = clock() - start;
    printf("\n");
    printf("Check if two binary field elements(equal elements) are equal executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);*/
    return BENCHMARK_SUCCESS;
}

// constant time branching benchmark
int8_t benchmark_binary_field_set_mask()
{
    /*clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t mask;
    uint8_t bit = 0;

    start = clock();
    binary_field_set_mask(&mask, bit);
    diff = clock() - start;
    printf("\n");
    printf("Set mask to all zeroes (because bit is 0) executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);
    bit = 0x1u;
    start = clock();
    binary_field_set_mask(&mask, bit);
    diff = clock() - start;
    printf("\n");
    printf("Set mask to all ones (because bit is 1) executed in:\t\t%.3lf ms\n", 1000 * diff / (double)CLOCKS_PER_SEC);*/
    return BENCHMARK_SUCCESS;
}
int8_t benchmark_binary_field_compute_mask()
{
    /*clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t mask;
    binary_field_element_t a;

    //instead, take a fix number of random elements and compute masks
    for (uint16_t i = 0x0; i <=0xffff ; ++i) {
        a.value[1] = i;
        for (uint16_t  j = 0x0; j <=0xffff ; ++j) {
            a.value[0] = j;
            for (uint8_t k = 0; k <=22 ; ++k) {
                start = clock();
                binary_field_compute_mask(&mask, &a, k);
                diff = clock() - start;
                printf("\n");
                printf("Compute mask according to the value of %dth bit executed in:\t\t%.3lf ms\n", k, 1000 * diff / (double)CLOCKS_PER_SEC);
            }
        }
    }*/
    return BENCHMARK_SUCCESS;
}
int8_t benchmark_binary_field_compute_mask_inverse()
{
    /*clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t mask;
    binary_field_element_t a;

    for (uint16_t i = 0x0; i <=0xffff ; ++i) {
        a.value[1] = i;
        for (uint16_t  j = 0x0; j <=0xffff ; ++j) {
            a.value[0] = j;
            for (uint8_t k = 0; k <=22 ; ++k) {
                start = clock();
                binary_field_compute_mask_inverse(&mask, &a, k);
                diff = clock() - start;
                printf("\n");
                printf("Compute mask according to the value of %dth bit executed in:\t\t%.3lf ms\n", k, 1000 * diff / (double)CLOCKS_PER_SEC);
            }
        }
    }*/
    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_conditional_assignment()
{
    /*clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t output_value;
    binary_field_element_t checking_value;
    binary_field_element_t adding_value;

    for (uint16_t i = 0x0; i <=0xffff ; ++i) {
        output_value.value[1] = i;
        checking_value.value[1] = i;
        adding_value.value[1] = i;
        for (uint16_t  j = 0x0; j <=0xffff ; ++j) {
            output_value.value[0] = j;
            checking_value.value[0] = j;
            adding_value.value[0] = j;
            for (uint8_t k = 0; k <=22 ; ++k) {
                start = clock();
                binary_field_conditional_assignment(&output_value, &checking_value, &adding_value, k);
                diff = clock() - start;
                printf("\n");
                printf("Binary field conditional assignment executed in:\t\t%.3lf ms\n",  1000 * diff / (double)CLOCKS_PER_SEC);
            }
        }
    }*/
    return BENCHMARK_SUCCESS;
}
// field operations benchmark

// c = a AND b, bitwise AND
int8_t benchmark_binary_field_and_standard()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;
    uint64_t number_of_iterations = 0x100;

    clock_t total_time = 0;
    for (uint64_t i = 0; i < number_of_iterations; ++i) {
        //Selecting random elements to avoid optimization by the compiler
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        start = clock();
        binary_field_and(&c, &a, &b);
        diff = clock() - start;
        total_time = total_time + diff;
    }
    printf("\n");
    printf("Binary field AND (standard benchmark ) executed in:\t\t%.3lf ms\n",  1000 * (total_time/number_of_iterations) / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_and_exponential()
{
    clock_t start =0;
    clock_t total_number_of_clocks = 0;
    uint64_t n, i, r;
    uint64_t number_of_iterations_inside_for_cycle = 0x100;
    uint64_t total_number_of_iterations = 0;
    double average_time_in_milliseconds;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;

    do {
        // initialize variables
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        start = clock();
        for (i = 0; i < number_of_iterations_inside_for_cycle; i +=2) {
            //we did two differents and to avoid optimization by the compiler
            binary_field_and(&c, &a, &b);
            binary_field_and(&a, &b, &c);
        }
        total_number_of_clocks = total_number_of_clocks + clock() - start;

        total_number_of_iterations += number_of_iterations_inside_for_cycle;
        number_of_iterations_inside_for_cycle <<= 1u;

    } while (total_number_of_clocks < TESTRUN_TIME_IN_SECONDS * CLOCKS_PER_SEC);

    average_time_in_milliseconds = ((double) total_number_of_clocks) / ((double) CLOCKS_PER_SEC * total_number_of_iterations);

    printf("\n");
    printf("Binary field AND (Exponential benchmark ) executed in:\t\t%.3lf ms\n",  1000 * average_time_in_milliseconds);

    return BENCHMARK_SUCCESS;
}

// c = a + b, in the field, bitwise XOR
int8_t benchmark_binary_field_add_standard()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;
    uint64_t number_of_iterations = 0x100;

    clock_t total_time = 0;
    for (uint64_t i = 0; i < number_of_iterations; ++i) {
        //Selecting random elements to avoid optimization by the compiler
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        start = clock();
        binary_field_add(&c, &a, &b);
        diff = clock() - start;
        total_time = total_time + diff;
    }
    printf("\n");
    printf("Binary field ADD (standard benchmark ) executed in:\t\t%.3lf ms\n",  1000 * (total_time/number_of_iterations) / (double)CLOCKS_PER_SEC);
    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_add_exponential()
{
    clock_t start =0;
    clock_t total_number_of_clocks = 0;
    uint64_t n, i, r;
    uint64_t number_of_iterations_inside_for_cycle = 0x100;
    uint64_t total_number_of_iterations = 0;
    double average_time_in_milliseconds;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;

    do {
        // initialize variables
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        start = clock();
        for (i = 0; i < number_of_iterations_inside_for_cycle; i +=2) {
            //we did two differents additions to avoid optimization by the compiler
            binary_field_add(&c, &a, &b);
            binary_field_add(&a, &b, &c);
        }
        total_number_of_clocks = total_number_of_clocks + clock() - start;

        total_number_of_iterations += number_of_iterations_inside_for_cycle;
        number_of_iterations_inside_for_cycle <<= 1u;

    } while (total_number_of_clocks < TESTRUN_TIME_IN_SECONDS * CLOCKS_PER_SEC);

    average_time_in_milliseconds = ((double) total_number_of_clocks) / ((double) CLOCKS_PER_SEC * total_number_of_iterations);

    printf("\n");
    printf("Binary field ADD (Exponential benchmark ) executed in:\t\t%.3lf ms\n",  1000 * average_time_in_milliseconds);

    return BENCHMARK_SUCCESS;
}

// c = a * b, as polynomials
int8_t benchmark_binary_field_carryless_multiplication_schoolbook_standard()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_double_element_t c;
    uint64_t number_of_iterations = 0x100;

    clock_t total_time = 0;
    for (uint64_t i = 0; i < number_of_iterations; ++i) {
        //Selecting random elements to avoid optimization by the compiler
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        start = clock();
        binary_field_carryless_multiplication_schoolbook(&c, &b, &a);
        diff = clock() - start;
        total_time = total_time + diff;
    }
    printf("\n");
    printf("Binary field carryless multiplication schoolbook method  (standard benchmark ) executed in:\t\t%.3lf ms\n",  1000 * (total_time/number_of_iterations) / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_carryless_multiplication_schoolbook_exponential()
{
    clock_t start =0;
    clock_t total_number_of_clocks = 0;
    uint64_t n, i, r;
    uint64_t number_of_iterations_inside_for_cycle = 0x100;
    uint64_t total_number_of_iterations = 0;
    double average_time_in_milliseconds;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;
    binary_field_double_element_t d;


    do {
        // initialize variables
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        binary_field_random_element_not_secure(&c);
        start = clock();
        for (i = 0; i < number_of_iterations_inside_for_cycle; i +=2) {
            //we did two differents multiplications to avoid optimization by the compiler
            binary_field_carryless_multiplication_schoolbook(&d, &b, &a);
            binary_field_carryless_multiplication_schoolbook(&d, &b, &c);
        }
        total_number_of_clocks = total_number_of_clocks + clock() - start;

        total_number_of_iterations += number_of_iterations_inside_for_cycle;
        number_of_iterations_inside_for_cycle <<= 1u;

    } while (total_number_of_clocks < TESTRUN_TIME_IN_SECONDS * CLOCKS_PER_SEC);

    average_time_in_milliseconds = ((double) total_number_of_clocks) / ((double) CLOCKS_PER_SEC * total_number_of_iterations);

    printf("\n");
    printf("Binary field carryless multiplication schoolbook method (Exponential benchmark ) executed in:\t\t%.3lf ms\n",  1000 * average_time_in_milliseconds);

    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_carryless_multiplication_karatsuba_standard()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_double_element_t c;
    uint64_t number_of_iterations = 0x100;

    clock_t total_time = 0;
    for (uint64_t i = 0; i < number_of_iterations; ++i) {
        //Selecting random elements to avoid optimization by the compiler
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        start = clock();
        binary_field_carryless_multiplication_karatsuba(&c, &b, &a);
        diff = clock() - start;
        total_time = total_time + diff;
    }
    printf("\n");
    printf("Binary field carryless multiplication karatsuba method  (standard benchmark ) executed in:\t\t%.3lf ms\n",  1000 * (total_time/number_of_iterations) / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_carryless_multiplication_karatsuba_exponential()
{
    clock_t start = 0;
    clock_t total_number_of_clocks = 0;
    uint64_t n, i, r;
    uint64_t number_of_iterations_inside_for_cycle = 0x100;
    uint64_t total_number_of_iterations = 0;
    double average_time_in_milliseconds;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;
    binary_field_double_element_t d;


    do {
        // initialize variables
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        binary_field_random_element_not_secure(&c);
        start = clock();
        for (i = 0; i < number_of_iterations_inside_for_cycle; i +=2) {
            //we did two differents multiplications to avoid optimization by the compiler
            binary_field_carryless_multiplication_karatsuba(&d, &b, &a);
            binary_field_carryless_multiplication_karatsuba(&d, &b, &c);
        }
        total_number_of_clocks = total_number_of_clocks + clock() - start;

        total_number_of_iterations += number_of_iterations_inside_for_cycle;
        number_of_iterations_inside_for_cycle <<= 1u;

    } while (total_number_of_clocks < TESTRUN_TIME_IN_SECONDS * CLOCKS_PER_SEC);

    average_time_in_milliseconds = ((double) total_number_of_clocks) / ((double) CLOCKS_PER_SEC * total_number_of_iterations);

    printf("\n");
    printf("Binary field carryless multiplication karatsuba method (Exponential benchmark ) executed in:\t\t%.3lf ms\n",  1000 * average_time_in_milliseconds);

    return BENCHMARK_SUCCESS;
}

// c = a mod irreducible polynomial
int8_t benchmark_binary_field_red_standard()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_double_element_t a;
    binary_field_element_t c;
    uint64_t number_of_iterations = 0x100;

    clock_t total_time = 0;
    for (uint64_t i = 0; i < number_of_iterations; ++i) {
        //Selecting random elements to avoid optimization by the compiler
        for (uint8_t j = 0; j <=3 ; j++) {
            a.value[j] = rand();
        }

        start = clock();
        binary_field_red(&c,&a);
        diff = clock() - start;
        total_time = total_time + diff;
    }
    printf("\n");
    printf("Binary field reduction mod x^23 + x^5 + 1 (standard benchmark ) executed in:\t\t%.3lf ms\n",  1000 * (total_time/number_of_iterations) / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_red_exponential()
{
    clock_t start = 0;
    clock_t total_number_of_clocks = 0;
    uint64_t n, i, r;
    uint64_t number_of_iterations_inside_for_cycle = 0x100;
    uint64_t total_number_of_iterations = 0;
    double average_time_in_milliseconds;
    binary_field_double_element_t a;
    binary_field_double_element_t b;
    binary_field_element_t c;


    do {
        // initialize variables
        for (uint8_t j = 0; j <=3 ; j++) {
            a.value[j] = rand();
            b.value[j] = rand();
        }
        start = clock();
        for (i = 0; i < number_of_iterations_inside_for_cycle; i +=2) {
            //we did two differents reductions to avoid optimization by the compiler
            binary_field_red(&c,&a);
            binary_field_red(&c,&b);
        }
        total_number_of_clocks = total_number_of_clocks + clock() - start;

        total_number_of_iterations += number_of_iterations_inside_for_cycle;
        number_of_iterations_inside_for_cycle <<= 1u;

    } while (total_number_of_clocks < TESTRUN_TIME_IN_SECONDS * CLOCKS_PER_SEC);

    average_time_in_milliseconds = ((double) total_number_of_clocks) / ((double) CLOCKS_PER_SEC * total_number_of_iterations);

    printf("\n");
    printf("Binary field reduction mod x^23 + x^5 + 1 (Exponential benchmark ) executed in:\t\t%.3lf ms\n",  1000 * average_time_in_milliseconds);

    return BENCHMARK_SUCCESS;
}

// c = a * b, in the field
int8_t benchmark_binary_field_mul_standard()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;
    uint64_t number_of_iterations = 0x100;

    clock_t total_time = 0;
    for (uint64_t i = 0; i < number_of_iterations; ++i) {
        //Selecting random elements to avoid optimization by the compiler
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        start = clock();
        binary_field_mul(&c, &b, &a);
        diff = clock() - start;
        total_time = total_time + diff;
    }
    printf("\n");
    printf("Binary field multiplication (standard benchmark) executed in:\t\t%.3lf ms\n",  1000 * (total_time/number_of_iterations) / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;
}

// c = a * b, in the field
int8_t benchmark_binary_field_mul_exponential()
{
    clock_t start = 0;
    clock_t total_number_of_clocks = 0;
    uint64_t n, i, r;
    uint64_t number_of_iterations_inside_for_cycle = 0x100;
    uint64_t total_number_of_iterations = 0;
    double average_time_in_milliseconds;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;
    binary_field_element_t d;


    do {
        // initialize variables
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        binary_field_random_element_not_secure(&c);
        start = clock();
        for (i = 0; i < number_of_iterations_inside_for_cycle; i +=2) {
            //we did two differents multiplications to avoid optimization by the compiler
            binary_field_mul(&d, &b, &a);
            binary_field_mul(&d, &b, &c);
        }
        total_number_of_clocks = total_number_of_clocks + clock() - start;

        total_number_of_iterations += number_of_iterations_inside_for_cycle;
        number_of_iterations_inside_for_cycle <<= 1u;

    } while (total_number_of_clocks < TESTRUN_TIME_IN_SECONDS * CLOCKS_PER_SEC);

    average_time_in_milliseconds = ((double) total_number_of_clocks) / ((double) CLOCKS_PER_SEC * total_number_of_iterations);

    printf("\n");
    printf("Binary field multiplication (exponential benchmark) executed in:\t\t%.3lf ms\n",  1000 * average_time_in_milliseconds);

    return BENCHMARK_SUCCESS;
}

// c = a^2, in the field
int8_t benchmark_binary_field_sqr_standard()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    binary_field_element_t c;
    uint64_t number_of_iterations = 0x100;

    clock_t total_time = 0;
    for (uint64_t i = 0; i < number_of_iterations; ++i) {
        //Selecting random elements to avoid optimization by the compiler
        binary_field_random_element_not_secure(&a);

        start = clock();
        binary_field_sqr(&c,&a);
        diff = clock() - start;
        total_time = total_time + diff;
    }
    printf("\n");
    printf("Binary field square (standard benchmark) executed in:\t\t%.3lf ms\n",  1000 * (total_time/number_of_iterations) / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;
}

// c = a^2, in the field
int8_t benchmark_binary_field_sqr_exponential()
{
    clock_t start = 0;
    clock_t total_number_of_clocks = 0;
    uint64_t n, i, r;
    uint64_t number_of_iterations_inside_for_cycle = 0x100;
    uint64_t total_number_of_iterations = 0;
    double average_time_in_milliseconds;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;


    do {
        // initialize variables
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        start = clock();
        for (i = 0; i < number_of_iterations_inside_for_cycle; i +=2) {
            //we did two differents squares to avoid optimization by the compiler
            binary_field_sqr(&c,&a);
            binary_field_sqr(&c,&b);
        }
        total_number_of_clocks = total_number_of_clocks + clock() - start;

        total_number_of_iterations += number_of_iterations_inside_for_cycle;
        number_of_iterations_inside_for_cycle <<= 1u;

    } while (total_number_of_clocks < TESTRUN_TIME_IN_SECONDS * CLOCKS_PER_SEC);

    average_time_in_milliseconds = ((double) total_number_of_clocks) / ((double) CLOCKS_PER_SEC * total_number_of_iterations);

    printf("\n");
    printf("Binary field square (exponential benchmark) executed in:\t\t%.3lf ms\n",  1000 * average_time_in_milliseconds);

    return BENCHMARK_SUCCESS;
}

//exponentiation using square and multiply method
int8_t benchmark_binary_field_square_multiply_standard()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    binary_field_element_t c;
    uint64_t number_of_iterations = 0x100;

    clock_t total_time = 0;
    for (uint64_t i = 0; i < number_of_iterations; ++i) {
        //Selecting random elements to avoid optimization by the compiler
        binary_field_random_element_not_secure(&a);

        start = clock();
        binary_field_square_multiply(&c, &a, rand());
        diff = clock() - start;
        total_time = total_time + diff;
    }
    printf("\n");
    printf("Binary field square and multiply exponentiation (standard benchmark) executed in:\t\t%.3lf ms\n",  1000 * (total_time/number_of_iterations) / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;
}

//exponentiation using square and multiply method
int8_t benchmark_binary_field_square_multiply_exponential()
{
    clock_t start = 0;
    clock_t total_number_of_clocks = 0;
    uint64_t n, i, r;
    uint64_t number_of_iterations_inside_for_cycle = 0x100;
    uint64_t total_number_of_iterations = 0;
    double average_time_in_milliseconds;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;


    do {
        // initialize variables
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        start = clock();
        for (i = 0; i < number_of_iterations_inside_for_cycle; i +=2) {
            //we did two differents squares to avoid optimization by the compiler
            binary_field_square_multiply(&c,&a, rand());
            binary_field_square_multiply(&c,&b, rand());
        }
        total_number_of_clocks = total_number_of_clocks + clock() - start;

        total_number_of_iterations += number_of_iterations_inside_for_cycle;
        number_of_iterations_inside_for_cycle <<= 1u;

    } while (total_number_of_clocks < TESTRUN_TIME_IN_SECONDS * CLOCKS_PER_SEC);

    average_time_in_milliseconds = ((double) total_number_of_clocks) / ((double) CLOCKS_PER_SEC * total_number_of_iterations);

    printf("\n");
    printf("Binary field square and multiply exponentiation (exponential benchmark) executed in:\t\t%.3lf ms\n",  1000 * average_time_in_milliseconds);

    return BENCHMARK_SUCCESS;
}

// c = a^-1, in the field
int8_t benchmark_binary_field_ac_inv_standard()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    binary_field_element_t c;
    uint64_t number_of_iterations = 0x100;

    clock_t total_time = 0;
    for (uint64_t i = 0; i < number_of_iterations; ++i) {
        //Selecting random elements to avoid optimization by the compiler
        binary_field_random_element_not_secure(&a);

        start = clock();
        binary_field_ac_inv(&c,&a);
        diff = clock() - start;
        total_time = total_time + diff;
    }
    printf("\n");
    printf("Binary field inversion with addition chain (standard benchmark) executed in:\t\t%.3lf ms\n",  1000 * (total_time/number_of_iterations) / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;
}

// c = a^-1, in the field
int8_t benchmark_binary_field_ac_inv_exponential()
{
    clock_t start = 0;
    clock_t total_number_of_clocks = 0;
    uint64_t n, i, r;
    uint64_t number_of_iterations_inside_for_cycle = 0x100;
    uint64_t total_number_of_iterations = 0;
    double average_time_in_milliseconds;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;


    do {
        // initialize variables
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        start = clock();
        for (i = 0; i < number_of_iterations_inside_for_cycle; i +=2) {
            //we did two differents inverses to avoid optimization by the compiler
            binary_field_ac_inv(&c,&a);
            binary_field_ac_inv(&c,&b);
        }
        total_number_of_clocks = total_number_of_clocks + clock() - start;

        total_number_of_iterations += number_of_iterations_inside_for_cycle;
        number_of_iterations_inside_for_cycle <<= 1u;

    } while (total_number_of_clocks < TESTRUN_TIME_IN_SECONDS * CLOCKS_PER_SEC);

    average_time_in_milliseconds = ((double) total_number_of_clocks) / ((double) CLOCKS_PER_SEC * total_number_of_iterations);

    printf("\n");
    printf("Binary field inversion with addition chain (exponential benchmark) executed in:\t\t%.3lf ms\n",  1000 * average_time_in_milliseconds);

    return BENCHMARK_SUCCESS;
}

//inverse with exponentiation: a^-1 = a^(2^23 - 2)
int8_t benchmark_binary_field_exponentiation_inv_standard()
{
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    binary_field_element_t c;
    uint64_t number_of_iterations = 0x100;

    clock_t total_time = 0;
    for (uint64_t i = 0; i < number_of_iterations; ++i) {
        //Selecting random elements to avoid optimization by the compiler
        binary_field_random_element_not_secure(&a);

        start = clock();
        binary_field_exponentiation_inv(&c,&a);
        diff = clock() - start;
        total_time = total_time + diff;
    }
    printf("\n");
    printf("Binary field inversion by exponentiation (standard benchmark) executed in:\t\t%.3lf ms\n",  1000 * (total_time/number_of_iterations) / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_exponentiation_inv_exponential()
{
    clock_t start = 0;
    clock_t total_number_of_clocks = 0;
    uint64_t n, i, r;
    uint64_t number_of_iterations_inside_for_cycle = 0x100;
    uint64_t total_number_of_iterations = 0;
    double average_time_in_milliseconds;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;


    do {
        // initialize variables
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        start = clock();
        for (i = 0; i < number_of_iterations_inside_for_cycle; i +=2) {
            //we did two differents inverses to avoid optimization by the compiler
            binary_field_exponentiation_inv(&c,&a);
            binary_field_exponentiation_inv(&c,&b);
        }
        total_number_of_clocks = total_number_of_clocks + clock() - start;

        total_number_of_iterations += number_of_iterations_inside_for_cycle;
        number_of_iterations_inside_for_cycle <<= 1u;

    } while (total_number_of_clocks < TESTRUN_TIME_IN_SECONDS * CLOCKS_PER_SEC);

    average_time_in_milliseconds = ((double) total_number_of_clocks) / ((double) CLOCKS_PER_SEC * total_number_of_iterations);

    printf("\n");
    printf("Binary field inversion by exponentiation (exponential benchmark) executed in:\t\t%.3lf ms\n",  1000 * average_time_in_milliseconds);

    return BENCHMARK_SUCCESS;
}

int8_t benchmark_binary_field_gcd_inv_standard(){
    clock_t start = 0;
    clock_t diff = 0;
    binary_field_element_t a;
    binary_field_element_t c;
    uint64_t number_of_iterations = 0x100;

    clock_t total_time = 0;
    for (uint64_t i = 0; i < number_of_iterations; ++i) {
        //Selecting random elements to avoid optimization by the compiler
        binary_field_random_element_not_secure(&a);

        start = clock();
        binary_field_gcd_inv(&c,&a);
        diff = clock() - start;
        total_time = total_time + diff;
    }
    printf("\n");
    printf("Binary field gcd inverse (standard benchmark) executed in:\t\t%.3lf ms\n",  1000 * (total_time/number_of_iterations) / (double)CLOCKS_PER_SEC);

    return BENCHMARK_SUCCESS;

}

int8_t benchmark_binary_field_gcd_inv_exponential(){
    clock_t start = 0;
    clock_t total_number_of_clocks = 0;
    uint64_t n, i, r;
    uint64_t number_of_iterations_inside_for_cycle = 0x100;
    uint64_t total_number_of_iterations = 0;
    double average_time_in_milliseconds;
    binary_field_element_t a;
    binary_field_element_t b;
    binary_field_element_t c;


    do {
        // initialize variables
        binary_field_random_element_not_secure(&a);
        binary_field_random_element_not_secure(&b);
        start = clock();
        for (i = 0; i < number_of_iterations_inside_for_cycle; i +=2) {
            //we did two differents inverses to avoid optimization by the compiler
            binary_field_gcd_inv(&c,&a);
            binary_field_gcd_inv(&c,&b);
        }
        total_number_of_clocks = total_number_of_clocks + clock() - start;

        total_number_of_iterations += number_of_iterations_inside_for_cycle;
        number_of_iterations_inside_for_cycle <<= 1u;

    } while (total_number_of_clocks < TESTRUN_TIME_IN_SECONDS * CLOCKS_PER_SEC);

    average_time_in_milliseconds = ((double) total_number_of_clocks) / ((double) CLOCKS_PER_SEC * total_number_of_iterations);

    printf("\n");
    printf("Binary field gcd inverse (exponential benchmark) executed in:\t\t%.3lf ms\n",  1000 * average_time_in_milliseconds);

    return BENCHMARK_SUCCESS;

}