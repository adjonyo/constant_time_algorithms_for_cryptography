#include <stdio.h>
#include <stdint.h>
#include <src/binary_field/binary_field.h>
#include <src/binary_vector_space/binary_vector_space.h>
#include "../../main/constants.h"
#include "example_binary_vector_space.h"

int8_t example_binary_vector_space_to_row_echelon_form() {
    uint8_t NROWS = 25;
    binary_field_element_t mat[NROWS];

    uint8_t dim = 0;

    // fill matrix
    for (uint8_t i = 0; i < NROWS; i++) {
        binary_field_random_element_not_secure(&mat[i]);
    }

    printf("\nNumber of rows    = %d\n", NROWS);
    printf("Number of coulmns = %d\n", BINARY_FIELD_DEGREE);
    printf("binary: A = \n");
    binary_vector_space_print_binary_matrix(mat, NROWS);

    dim = binary_vector_space_to_row_echelon_form(mat, NROWS);

    printf("binary: binary_vector_space_to_row_echelon_form(A) = \n");
    binary_vector_space_print_binary_matrix(mat, NROWS);
    printf("dimension = %d\n", dim);

    if (binary_vector_space_has_row_echelon_form_not_constant_time(mat, NROWS))
        return EXAMPLE_SUCCESS;
    else
        return EXAMPLE_FAILURE;
}

int8_t example_binary_vector_space_to_row_echelon_form_uint8_t() {
    uint8_t NROWS = 6;
    uint8_t mat[NROWS];

    uint8_t has_row_echelon_form = 0;

    // fill matrix
    mat[0] = 0x2F;
    mat[1] = 0x1E;
    mat[2] = 0x0F;
    mat[3] = 0x04;
    mat[4] = 0x02;
    mat[5] = 0x01;

    printf("\nNumber of rows    = %d\n", NROWS);
    printf("Number of coulmns = 8\n");
    printf("binary: A = \n");
    binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);

    has_row_echelon_form = binary_vector_space_to_row_echelon_form_uint8_t(mat, NROWS);

    printf("binary: binary_vector_space_to_row_echelon_form_uint8_t(A) = \n");
    binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    printf("dimension = %d\n", NROWS);

    if (binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t(mat, NROWS)) {
        return EXAMPLE_SUCCESS;
    } else {
        printf("Error! The matrix A has not row echelon form.\n");
        return EXAMPLE_FAILURE;
    }
}

int8_t example_binary_vector_space_to_reduced_row_echelon_form(){
    uint8_t NROWS = 6;
    binary_field_element_t mat[NROWS];

    uint8_t dim = 0;

    // fill matrix
    for (uint8_t i = 0; i < NROWS; i++) {
        binary_field_random_element_not_secure(&mat[i]);
    }

    printf("\nNumber of rows    = %d\n", NROWS);
    printf("Number of coulmns = %d\n", BINARY_FIELD_DEGREE);
    printf("binary: A = \n");
    binary_vector_space_print_binary_matrix(mat, NROWS);

    dim = binary_vector_space_to_reduced_row_echelon_form(mat, NROWS);

    printf("binary: binary_vector_space_to_reduced_row_echelon_form(A) = \n");
    binary_vector_space_print_binary_matrix(mat, NROWS);
    printf("dimension = %d\n", dim);

    if (binary_vector_space_has_reduced_row_echelon_form_not_constant_time(mat, NROWS))
        return EXAMPLE_SUCCESS;
    else
        return EXAMPLE_FAILURE;
}

int8_t example_binary_vector_space_to_reduced_row_echelon_form_uint8_t() {
    uint8_t NROWS = 6;
    uint8_t mat[NROWS];

    uint8_t has_reduced_row_echelon_form = 0;

    // fill matrix
    mat[0] = 0x2F;
    mat[1] = 0x1E;
    mat[2] = 0x0F;
    mat[3] = 0x04;
    mat[4] = 0x02;
    mat[5] = 0x01;

    printf("\nNumber of rows    = %d\n", NROWS);
    printf("Number of coulmns = 8\n");
    printf("binary: A = \n");
    binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);

    has_reduced_row_echelon_form = binary_vector_space_to_reduced_row_echelon_form_uint8_t(mat, NROWS);

    printf("binary: binary_vector_space_to_reduced_row_echelon_form_uint8_t(A) = \n");
    binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    printf("dimension = %d\n", NROWS);

    if (binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t(mat, NROWS)) {
        return EXAMPLE_SUCCESS;
    } else {
        printf("Error! The matrix A has not reduced row echelon form.\n");
        return EXAMPLE_FAILURE;
    }
}

int8_t example_binary_vector_space_to_systematic_form_uint8_t() {
    uint8_t NROWS = 6;
    uint8_t mat[NROWS];

    uint8_t is_systematic = 0;

    // fill matrix
    mat[0] = 0x2F;
    mat[1] = 0x1E;
    mat[2] = 0x0F;
    mat[3] = 0x04;
    mat[4] = 0x02;
    mat[5] = 0x01;

    printf("\nNumber of rows    = %d\n", NROWS);
    printf("Number of coulmns = 8\n");
    printf("binary: A = \n");
    binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);

    is_systematic = binary_vector_space_to_systematic_form_uint8_t(mat, NROWS);

    if (is_systematic) {
        printf("binary: binary_vector_space_to_systematic_form(A) = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
        printf("dimension = %d\n", NROWS);
        return EXAMPLE_SUCCESS;
    } else {
        printf("Error! The matrix A cannot be converted to systematic form.\n");
        return EXAMPLE_FAILURE;
    }
}

int8_t example_binary_vector_space_to_systematic_form() {
    uint8_t NROWS = 3;
    binary_field_element_t mat[NROWS];

    uint8_t is_systematic = 0;

    // fill matrix
//    for (uint8_t i = 0; i < NROWS; i++) {
//        binary_field_random_element_not_secure(&mat[i]);
//    }
//    binary_field_random_element_not_secure(&mat[2]);
    mat[2].value[0] = 0xFFFC; mat[2].value[1] = 0x007F; // TODO: when available, use the correct api
    binary_field_set_to_one(&mat[0]);
    binary_field_set_to_all_ones(&mat[1]);

    printf("\nNumber of rows    = %d\n", NROWS);
    printf("Number of coulmns = %d\n", BINARY_FIELD_DEGREE);
    printf("binary: A = \n");
    binary_vector_space_print_binary_matrix(mat, NROWS);

    is_systematic = binary_vector_space_to_systematic_form(mat, NROWS);

    if (is_systematic) {
        printf("binary: binary_vector_space_to_systematic_form(A) = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
        printf("dimension = %d\n", NROWS);
        return EXAMPLE_SUCCESS;
    } else {
        printf("Error! The matrix A cannot be converted to systematic form.\n");
        return EXAMPLE_FAILURE;
    }
}
// print the length least significant bits of a vector, first coordinate first
static void example_print_vector(uint16_t vector, uint8_t length) {
    printf("[");
    for (uint8_t i = 0; i < length; ++i)
        printf("%d%s", (vector >> i) & 0x1u, i + 1 < length ? " " : "");
    printf("]\n");
}

// the example of the book
int8_t example_binary_vector_space_zassenhaus() {
    const uint8_t length = 5;
    const uint16_t u[3] = {0x05, 0x16, 0x18}; // 10100, 01101, 00011
    const uint16_t w[3] = {0x13, 0x0C, 0x18}; // 11001, 00110, 00011
    uint16_t sum_basis[6], intersection_basis[6];
    uint8_t sum_dimension, intersection_dimension;

    printf("\nU is generated by\n");
    for (uint8_t i = 0; i < 3; ++i)
        example_print_vector(u[i], length);
    printf("W is generated by\n");
    for (uint8_t i = 0; i < 3; ++i)
        example_print_vector(w[i], length);

    binary_vector_space_zassenhaus(sum_basis, intersection_basis, &sum_dimension, &intersection_dimension,
                                   u, 3, w, 3, length);

    // this is an example: here the bases are printed by skipping the zero entries,
    // which is not something to do when the dimensions are secret
    printf("basis of U + W (dimension %d)\n", sum_dimension);
    for (uint8_t i = 0; i < 6; ++i)
        if (sum_basis[i] != 0)
            example_print_vector(sum_basis[i], length);
    printf("basis of the intersection of U and W (dimension %d)\n", intersection_dimension);
    for (uint8_t i = 0; i < 6; ++i)
        if (intersection_basis[i] != 0)
            example_print_vector(intersection_basis[i], length);

    if (sum_dimension == 4 && intersection_dimension == 2)
        return EXAMPLE_SUCCESS;
    else
        return EXAMPLE_FAILURE;
}

int8_t example_binary_vector_space_fixed_weight_vector() {
    const uint32_t length = 64;
    const uint16_t weight = 8;
    // with these random words the first two positions collide
    const uint32_t random_words[8] = {0x40000000u, 0x3F000000u, 0x12345678u, 0x9ABCDEF0u,
                                      0xFFFFFFFFu, 0x00000001u, 0x80000000u, 0xC0000000u};
    uint32_t support[8];
    uint8_t vector[8];

    binary_vector_space_fixed_weight_support(support, weight, length, random_words);
    binary_vector_space_support_to_vector(vector, length, support, weight);

    printf("\nlength = %d, weight = %d\n", length, weight);
    printf("support = ");
    for (uint8_t i = 0; i < weight; ++i)
        printf("%d ", support[i]);
    printf("\nvector  = ");
    for (uint8_t i = 0; i < length; ++i)
        printf("%d", (vector[i / 8] >> (i % 8)) & 0x1u);
    printf("\nHamming weight = %d\n", binary_vector_space_hamming_weight(vector, length));

    if (binary_vector_space_hamming_weight(vector, length) == weight)
        return EXAMPLE_SUCCESS;
    else
        return EXAMPLE_FAILURE;
}

int8_t example_binary_vector_space_random_matrix_of_rank() {
    const uint8_t number_of_rows = 8, number_of_columns = 12, rank = 3;
    binary_field_element_t matrix[8];
    int16_t computed_rank;

    binary_vector_space_random_matrix_of_rank_not_secure(matrix, number_of_rows, number_of_columns, rank);
    printf("\nrandom matrix with %d rows, %d columns and rank %d\n", number_of_rows, number_of_columns, rank);
    printf("(a row is printed with its last column first)\n");
    binary_vector_space_print_binary_matrix(matrix, number_of_rows);
    computed_rank = binary_vector_space_rank(matrix, number_of_rows);
    printf("rank computed with the Gaussian elimination = %d\n", computed_rank);

    if (computed_rank == rank)
        return EXAMPLE_SUCCESS;
    else
        return EXAMPLE_FAILURE;
}

// sampling a vector of weight 8 and length 32 from two different seeds:
// the rejection sampler consumes a number of random words which depends on the seed
int8_t example_binary_vector_space_pairs() {
    uint32_t random_words[64];
    uint32_t support[8];
    uint16_t used;

    printf("\nvector of weight 8 and length 32: number of random words consumed\n");
    printf("seed    with rejection (variable time)    without rejection (constant time)\n");
    for (uint32_t seed = 1; seed <= 4; ++seed) {
        // a small pseudorandom generator, to have reproducible "random" words
        uint32_t state = seed * 0x9E3779B9u;
        for (uint8_t i = 0; i < 64; ++i) {
            state = state * 1664525u + 1013904223u;
            random_words[i] = (state >> 9u) ^ (state << 23u); // the low bits of this generator are not random
        }
        binary_vector_space_fixed_weight_support_by_rejection_not_constant_time(support, 8, 32, random_words, 64, &used);
        printf("%d       %2d                                 8\n", seed, used);
        binary_vector_space_fixed_weight_support(support, 8, 32, random_words);
    }
    printf("When the seed is derived from a secret, the first column is a function of the secret.\n");

    return EXAMPLE_SUCCESS;
}
