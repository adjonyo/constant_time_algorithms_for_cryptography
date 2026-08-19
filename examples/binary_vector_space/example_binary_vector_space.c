// =============================================
// ==    Classification: TII CONFIDENTIAL     ==
// =============================================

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