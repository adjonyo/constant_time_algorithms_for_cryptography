#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "../../main/constants.h"
#include "test_binary_vector_space.h"

int8_t test_binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t() {
    uint8_t NROWS = 3;
    uint8_t mat[NROWS];
    uint8_t has_row_echelon_form;
    uint8_t result_test = 0;

    // fill matrix
    mat[0] = 0x02;
    mat[1] = 0x04;
    mat[2] = 0x10;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t(mat, NROWS);

    if (has_row_echelon_form == 1u)
        result_test = 1u;
    else {
        printf("Error, the matrix should be in row echelon form.");
        result_test = 0u;
    }

    // fill matrix
    mat[0] = 0x02;
    mat[1] = 0x01;
    mat[2] = 0x04;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t(mat, NROWS);

    if (has_row_echelon_form == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in row echelon form.");
        result_test = result_test & 0u;
    }

    if (result_test == 1)
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;

}

int8_t test_binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t() {
    uint8_t NROWS = 3;
    uint8_t mat[NROWS];
    uint8_t has_row_echelon_form;
    uint8_t result_test = 0;

    // fill matrix
    mat[0] = 0x02; // 00000010
    mat[1] = 0x04; // 00000100
    mat[2] = 0x10; // 00010000

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t(mat, NROWS);

    if (has_row_echelon_form == 1u)
        result_test = 1u;
    else {
        printf("Error, the matrix should be in row echelon form.");
        result_test = 0u;
    }

    // fill matrix
    mat[0] = 0x02; // 00000010
    mat[1] = 0x01; // 00000001
    mat[2] = 0x04; // 00000100

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t(mat, NROWS);

    if (has_row_echelon_form == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in row echelon form.");
        result_test = result_test & 0u;
    }

    // fill matrix
    mat[0] = 0x03; // 00000011
    mat[1] = 0x02; // 00000010
    mat[2] = 0x04; // 00000100

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t(mat, NROWS);

    if (has_row_echelon_form == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in row echelon form.");
        result_test = result_test & 0u;
    }


    // fill matrix
    mat[0] = 0x01; // 00000001
    mat[1] = 0x06; // 00000110
    mat[2] = 0x04; // 00000100

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t(mat, NROWS);

    if (has_row_echelon_form == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in row echelon form.");
        result_test = result_test & 0u;
    }


    // fill matrix
    mat[0] = 0x01; // 00000001
    mat[1] = 0x02; // 00000010
    mat[2] = 0x06; // 00000110

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t(mat, NROWS);

    if (has_row_echelon_form == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in row echelon form.");
        result_test = result_test & 0u;
    }

    NROWS = 6;
    uint8_t mat2[NROWS];
    // fill matrix
    mat2[0] = 0x11; // 00010001
    mat2[1] = 0x02; // 00000010
    mat2[2] = 0x14; // 00010100
    mat2[3] = 0x20; // 00100000
    mat2[4] = 0x40; // 01000000
    mat2[5] = 0x80; // 10000000

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat2, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t(mat2, NROWS);

    if (has_row_echelon_form == 1)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should be in row echelon form.");
        result_test = result_test & 0u;
    }

    if (result_test == 1)
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;
}

int8_t test_binary_vector_space_is_systematic_uint8_t() {
    uint8_t NROWS = 3;
    uint8_t mat[NROWS];
    uint8_t is_systematic;
    uint8_t result_test = 0;

    // fill matrix
    mat[0] = 0x01; // 00000001
    mat[1] = 0x02; // 00000010
    mat[2] = 0x04; // 00000100

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }
    is_systematic = binary_vector_space_is_systematic_not_constant_time_uint8_t(mat, NROWS);

    if (is_systematic == 1u)
        result_test = 1u;
    else {
        printf("Error, the matrix should be in systematic form.");
        result_test = 0u;
    }

    // fill matrix
    mat[0] = 0x02; // 00000010
    mat[1] = 0x01; // 00000001
    mat[2] = 0x04; // 00000100

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }
    is_systematic = binary_vector_space_is_systematic_not_constant_time_uint8_t(mat, NROWS);

    if (is_systematic == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in systematic form.");
        result_test = result_test & 0u;
    }

    // fill matrix
    mat[0] = 0x03; // 00000011
    mat[1] = 0x02; // 00000010
    mat[2] = 0x04; // 00000100

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }
    is_systematic = binary_vector_space_is_systematic_not_constant_time_uint8_t(mat, NROWS);

    if (is_systematic == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in systematic form.");
        result_test = result_test & 0u;
    }


    // fill matrix
    mat[0] = 0x01; // 00000001
    mat[1] = 0x06; // 00000110
    mat[2] = 0x04; // 00000100

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }
    is_systematic = binary_vector_space_is_systematic_not_constant_time_uint8_t(mat, NROWS);

    if (is_systematic == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in systematic form.");
        result_test = result_test & 0u;
    }


    // fill matrix
    mat[0] = 0x01; // 00000001
    mat[1] = 0x02; // 00000010
    mat[2] = 0x06; // 00000110

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }
    is_systematic = binary_vector_space_is_systematic_not_constant_time_uint8_t(mat, NROWS);

    if (is_systematic == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in systematic form.");
        result_test = result_test & 0u;
    }


    if (result_test == 1)
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;
}


int8_t test_binary_vector_space_has_row_echelon_form_not_constant_time() {
    uint8_t NROWS = 3;
    binary_field_element_t mat[NROWS];
    uint8_t has_row_echelon_form;
    uint8_t result_test = 0;

    // fill matrix
    // TODO: add function to set binary field element to hex string in binary_field.h
    mat[0].value[1] =0x0000; mat[0].value[0] =0x0002;
    mat[1].value[1] =0x0000; mat[1].value[0] =0x0004;
    mat[2].value[1] =0x0000; mat[2].value[0] =0x0010;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_row_echelon_form_not_constant_time(mat, NROWS);

    if (has_row_echelon_form == 1u)
        result_test = 1u;
    else {
        printf("Error, the matrix should be in row echelon form.");
        result_test = 0u;
    }

    // fill matrix
    // TODO: add function to set binary field element to hex string in binary_field.h
    mat[0].value[1] =0x0000; mat[0].value[0] =0x0002;
    mat[1].value[1] =0x0000; mat[1].value[0] =0x0001;
    mat[2].value[1] =0x0000; mat[2].value[0] =0x0010;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_row_echelon_form_not_constant_time(mat, NROWS);

    if (has_row_echelon_form == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in row echelon form.");
        result_test = result_test & 0u;
    }

    if (result_test == 1)
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;

}

int8_t test_binary_vector_space_has_reduced_row_echelon_form_not_constant_time() {
    uint8_t NROWS = 3;
    binary_field_element_t mat[NROWS];
    uint8_t has_row_echelon_form;
    uint8_t result_test = 0;

    // fill matrix
    // TODO: add function to set binary field element to hex string in binary_field.h
    mat[0].value[1] =0x0000; mat[0].value[0] =0x0002;
    mat[1].value[1] =0x0000; mat[1].value[0] =0x0004;
    mat[2].value[1] =0x0000; mat[2].value[0] =0x0010;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_reduced_row_echelon_form_not_constant_time(mat, NROWS);

    if (has_row_echelon_form == 1u)
        result_test = 1u;
    else {
        printf("Error, the matrix should be in row echelon form.");
        result_test = 0u;
    }

    // fill matrix
    // TODO: add function to set binary field element to hex string in binary_field.h
    mat[0].value[1] =0x0000; mat[0].value[0] =0x0002;
    mat[1].value[1] =0x0000; mat[1].value[0] =0x0001;
    mat[2].value[1] =0x0000; mat[2].value[0] =0x0004;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_reduced_row_echelon_form_not_constant_time(mat, NROWS);

    if (has_row_echelon_form == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in row echelon form.");
        result_test = result_test & 0u;
    }

    // fill matrix
    // TODO: add function to set binary field element to hex string in binary_field.h
    mat[0].value[1] =0x0000; mat[0].value[0] =0x0003;
    mat[1].value[1] =0x0000; mat[1].value[0] =0x0002;
    mat[2].value[1] =0x0000; mat[2].value[0] =0x0004;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_reduced_row_echelon_form_not_constant_time(mat, NROWS);

    if (has_row_echelon_form == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in row echelon form.");
        result_test = result_test & 0u;
    }


    // fill matrix
    // TODO: add function to set binary field element to hex string in binary_field.h
    mat[0].value[1] =0x0000; mat[0].value[0] =0x0001;
    mat[1].value[1] =0x0000; mat[1].value[0] =0x0006;
    mat[2].value[1] =0x0000; mat[2].value[0] =0x0004;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_reduced_row_echelon_form_not_constant_time(mat, NROWS);

    if (has_row_echelon_form == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in row echelon form.");
        result_test = result_test & 0u;
    }


    // fill matrix
    // TODO: add function to set binary field element to hex string in binary_field.h
    mat[0].value[1] =0x0000; mat[0].value[0] =0x0001;
    mat[1].value[1] =0x0000; mat[1].value[0] =0x0002;
    mat[2].value[1] =0x0000; mat[2].value[0] =0x0006;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }
    has_row_echelon_form = binary_vector_space_has_reduced_row_echelon_form_not_constant_time(mat, NROWS);

    if (has_row_echelon_form == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in row echelon form.");
        result_test = result_test & 0u;
    }


    if (result_test == 1)
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;
}

int8_t test_binary_vector_space_is_systematic() {
    uint8_t NROWS = 3;
    binary_field_element_t mat[NROWS];
    uint8_t is_systematic;
    uint8_t result_test = 0;

    // fill matrix
    // TODO: add function to set binary field element to hex string in binary_field.h
    mat[0].value[1] =0x0000; mat[0].value[0] =0x0001;
    mat[1].value[1] =0x0000; mat[1].value[0] =0x0002;
    mat[2].value[1] =0x0000; mat[2].value[0] =0x0004;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }
    is_systematic = binary_vector_space_is_systematic_not_constant_time(mat, NROWS);

    if (is_systematic == 1u)
        result_test = 1u;
    else {
        printf("Error, the matrix should be in systematic form.");
        result_test = 0u;
    }

    // fill matrix
    // TODO: add function to set binary field element to hex string in binary_field.h
    mat[0].value[1] =0x0000; mat[0].value[0] =0x0002;
    mat[1].value[1] =0x0000; mat[1].value[0] =0x0001;
    mat[2].value[1] =0x0000; mat[2].value[0] =0x0004;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }
    is_systematic = binary_vector_space_is_systematic_not_constant_time(mat, NROWS);

    if (is_systematic == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in systematic form.");
        result_test = result_test & 0u;
    }

    // fill matrix
    // TODO: add function to set binary field element to hex string in binary_field.h
    mat[0].value[1] =0x0000; mat[0].value[0] =0x0003;
    mat[1].value[1] =0x0000; mat[1].value[0] =0x0002;
    mat[2].value[1] =0x0000; mat[2].value[0] =0x0004;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }
    is_systematic = binary_vector_space_is_systematic_not_constant_time(mat, NROWS);

    if (is_systematic == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in systematic form.");
        result_test = result_test & 0u;
    }


    // fill matrix
    // TODO: add function to set binary field element to hex string in binary_field.h
    mat[0].value[1] =0x0000; mat[0].value[0] =0x0001;
    mat[1].value[1] =0x0000; mat[1].value[0] =0x0006;
    mat[2].value[1] =0x0000; mat[2].value[0] =0x0004;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }
    is_systematic = binary_vector_space_is_systematic_not_constant_time(mat, NROWS);

    if (is_systematic == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in systematic form.");
        result_test = result_test & 0u;
    }


    // fill matrix
    // TODO: add function to set binary field element to hex string in binary_field.h
    mat[0].value[1] =0x0000; mat[0].value[0] =0x0001;
    mat[1].value[1] =0x0000; mat[1].value[0] =0x0002;
    mat[2].value[1] =0x0000; mat[2].value[0] =0x0006;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }
    is_systematic = binary_vector_space_is_systematic_not_constant_time(mat, NROWS);

    if (is_systematic == 0)
        result_test = result_test & 1u;
    else {
        printf("Error, the matrix should NOT be in systematic form.");
        result_test = result_test & 0u;
    }


    if (result_test == 1)
        return TEST_SUCCESS;
    else
        return TEST_FAILURE;
}


int8_t test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_less_than_columns_not_systematic() {
    uint8_t NROWS = 3;
    uint8_t mat[NROWS];

    // fill matrix: the rref of this matrix should not be systematic
    mat[0] = 0x0F;
    mat[1] = 0x07;
    mat[2] = 0x1F;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    uint8_t dim = binary_vector_space_to_reduced_row_echelon_form_uint8_t(mat, NROWS);

    if (VERB == 1) {
        printf("binary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    if (binary_vector_space_is_systematic_not_constant_time_uint8_t(mat, NROWS)) {
        printf("The matrix is systematic, while it should not be.\n");
        return TEST_FAILURE;
    } else {
        if (VERB == 1) {
            printf("The matrix is NOT systematic.\n");
        }
        return TEST_SUCCESS;
    }
}

int8_t test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_less_than_columns_systematic() {
    uint8_t NROWS = 4;
    uint8_t mat[NROWS];

    // fill matrix: the rref of this matrix should be systematic
    mat[0] = 0x0E;
    mat[1] = 0x16;
    mat[2] = 0x17;
    mat[3] = 0x0D;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    uint8_t dim = binary_vector_space_to_reduced_row_echelon_form_uint8_t(mat, NROWS);

    if (VERB == 1) {
        printf("binary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    if (binary_vector_space_is_systematic_not_constant_time_uint8_t(mat, NROWS)) {
        if (VERB == 1) {
            printf("The matrix is systematic.\n");
        }
        return TEST_SUCCESS;
    } else {
        printf("The matrix is NOT systematic, while it should be.\n");
        return TEST_FAILURE;
    }
}

int8_t test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_greater_than_columns_dimension_equals_number_of_columns() {
    uint8_t NROWS = 10;
    uint8_t mat[NROWS];

    uint8_t dim = 0;

    // fill matrix
    mat[0] = 0xFF;
    mat[1] = 0xF7;
    mat[2] = 0xF3;
    mat[3] = 0xF1;
    mat[4] = 0x7F;
    mat[5] = 0x3F;
    mat[6] = 0x1F;
    mat[7] = 0x0F;
    mat[8] = 0x2F;
    mat[9] = 0x4F;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    dim = binary_vector_space_to_reduced_row_echelon_form_uint8_t(mat, NROWS);

    if (VERB == 1) {
        printf("binary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    if (binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t(mat, NROWS)) {
        if (VERB == 1) {
            printf("The matrix is systematic.\n");
        }
        if (dim == 8) {
            return TEST_SUCCESS;
        } else {
            printf("The matrix dimension shoud be 8, %d was found instead.\n", dim);
            return TEST_FAILURE;
        }
    } else {
        printf("The matrix is NOT systematic, while it should be.\n");
        return TEST_FAILURE;
    }
}

int8_t test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_greater_than_columns_dimension_less_than_number_of_columns() {
    uint8_t NROWS = 10;
    uint8_t mat[NROWS];

    // fill matrix
    mat[0] = 0xFF;
    mat[1] = 0x00;
    mat[2] = 0x00;
    mat[3] = 0x00;
    mat[4] = 0x00;
    mat[5] = 0x00;
    mat[6] = 0x00;
    mat[7] = 0x00;
    mat[8] = 0x00;
    mat[9] = 0x00;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    uint8_t dim = binary_vector_space_to_reduced_row_echelon_form_uint8_t(mat, NROWS);

    if (VERB == 1) {
        printf("binary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    if (binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t(mat, NROWS)) {
        if (VERB == 1) {
            printf("The matrix is in reduced row echelon form\n");
        }
        if (dim < 8) {
            if (VERB == 1) {
                printf("The matrix has dimension less than 8\n");
            }
            return TEST_SUCCESS;
        } else {
            printf("The matrix should have dimension less than 8, but %d was found.\n", dim);
            return TEST_FAILURE;
        }
    } else {
        printf("The matrix is not in reduced row echelon form\n");
        return TEST_FAILURE;
    }
}

// TODO: uncomment once the nonconstant-time version works
/*
int8_t test_binary_vector_space_compare_to_reduced_row_echelon_uint8_t_constantime_vs_nonconstantime() {
    uint8_t NROWS_LONG = 10;
    uint8_t mat1[NROWS_LONG];
    uint8_t mat2[NROWS_LONG];

    uint8_t NROWS_SHORT = 4;
    uint8_t mat3[NROWS_SHORT];
    uint8_t mat4[NROWS_SHORT];

    uint8_t dim1, dim2;

    // TEST with matrix of NROWS_LONG

    // initialize two identical matrices
    srand(time(NULL));
    for (uint8_t i = 0; i < NROWS_LONG; ++i) {
        mat1[i] = rand();
        mat2[i] = mat1[i];
    }

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat1, NROWS_LONG);

        printf("\nbinary: B = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat2, NROWS_LONG);
    }

    dim1 = binary_vector_space_to_reduced_row_echelon_form_uint8_t(mat1, NROWS_LONG);
    dim2 = binary_vector_space_to_reduced_row_echelon_form_uint8_t_not_constant_time(mat2, NROWS_LONG);

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat1, NROWS_LONG);
        printf("Dimension = %d\n", dim1);

        printf("\nbinary: B = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat2, NROWS_LONG);
        printf("Dimension = %d\n", dim2);
    }

    for (uint8_t i = 0; i < NROWS_LONG; ++i) {
        if (mat2[i] != mat1[i]) {
            printf("\nbinary: A = \n");
            binary_vector_space_print_binary_matrix_uint8_t(mat1, NROWS_LONG);

            printf("\nbinary: B = \n");
            binary_vector_space_print_binary_matrix_uint8_t(mat2, NROWS_LONG);

            return TEST_FAILURE;
        }
    }

    // TEST with matrix of NROWS_SHORT

    // initialize two identical matrices
    srand(time(NULL));
    for (uint8_t i = 0; i < NROWS_SHORT; ++i) {
        mat3[i] = rand();
        mat4[i] = mat3[i];
    }

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat3, NROWS_SHORT);

        printf("\nbinary: B = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat4, NROWS_SHORT);
    }

    dim1 = binary_vector_space_to_reduced_row_echelon_form_uint8_t(mat3, NROWS_SHORT);
    dim2 = binary_vector_space_to_reduced_row_echelon_form_uint8_t_not_constant_time(mat4, NROWS_SHORT);

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat3, NROWS_SHORT);
        printf("Is systematic = %d\n", dim1);

        printf("\nbinary: B = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat4, NROWS_SHORT);
        printf("Is systematic = %d\n", dim2);
    }

    for (uint8_t i = 0; i < NROWS_SHORT; ++i) {
        if (mat2[i] != mat1[i]) {
            printf("\nbinary: A = \n");
            binary_vector_space_print_binary_matrix_uint8_t(mat3, NROWS_SHORT);

            printf("\nbinary: B = \n");
            binary_vector_space_print_binary_matrix_uint8_t(mat4, NROWS_SHORT);

            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}
*/

int8_t test_binary_vector_space_to_row_echelon_form_uint8_t_rows_less_than_columns_not_perfect_diagonal() {
    uint8_t NROWS = 3;
    uint8_t mat[NROWS];

    uint8_t has_row_echelon_form = 0;

    // fill matrix
    mat[0] = 0x0F;
    mat[1] = 0x07;
    mat[2] = 0x1F;

    mat[0] = 0xF0;
    mat[1] = 0x58;
    mat[2] = 0xAC;

//    10011100110100111110000
//    01100101100011101011000
//    00101101100010110101100

//    00011111101100000001011
//    01011011011000000001000
//    10110001010110001011100

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    binary_vector_space_to_row_echelon_form_uint8_t(mat, NROWS);
    has_row_echelon_form = binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t(mat, NROWS);

    if (VERB == 1) {
        printf("binary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    if (has_row_echelon_form) {
        if (VERB == 1) { printf("The matrix has row echelon form.\n"); }
        return TEST_SUCCESS;
    } else {
        if (VERB == 1) { printf("The matrix has NOT row echelon form.\n"); }
        return TEST_FAILURE;
    }
}

int8_t test_binary_vector_space_to_row_echelon_form_uint8_t_rows_less_than_columns_perfect_diagonal() {
    uint8_t NROWS = 4;
    uint8_t mat[NROWS];

    uint8_t has_row_echelon_form = 0;

    // fill matrix
    mat[0] = 0x0E;
    mat[1] = 0x16;
    mat[2] = 0x17;
    mat[3] = 0x0D;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    binary_vector_space_to_row_echelon_form_uint8_t(mat, NROWS);
    has_row_echelon_form = binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t(mat, NROWS);

    if (VERB == 1) {
        printf("binary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    if (has_row_echelon_form) {
        if (VERB == 1) { printf("The matrix has row echelon form.\n"); }
        return TEST_SUCCESS;
    } else {
        if (VERB == 1) { printf("The matrix has NOT row echelon form.\n"); }
        return TEST_FAILURE;
    }
}

int8_t test_binary_vector_space_to_row_echelon_form_uint8_t_rows_greater_than_columns_perfect_diagonal() {
    uint8_t NROWS = 10;
    uint8_t mat[NROWS];

    uint8_t dim = 0;
    uint8_t has_row_echelon_form = 0;

    // fill matrix
    mat[0] = 0xFF;
    mat[1] = 0xF7;
    mat[2] = 0xF3;
    mat[3] = 0xF1;
    mat[4] = 0x7F;
    mat[5] = 0x3F;
    mat[6] = 0x1F;
    mat[7] = 0x0F;
    mat[8] = 0x2F;
    mat[9] = 0x4F;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    binary_vector_space_to_row_echelon_form_uint8_t(mat, NROWS);
    has_row_echelon_form = binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t(mat, NROWS);

    if (VERB == 1) {
        printf("binary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    if (has_row_echelon_form) {
        if (VERB == 1) { printf("The matrix has row echelon form.\n"); }
        return TEST_SUCCESS;
    } else {
        if (VERB == 1) { printf("The matrix has NOT row echelon form.\n"); }
        return TEST_FAILURE;
    }
}

int8_t test_binary_vector_space_to_row_echelon_form_uint8_t_rows_greater_than_columns_not_perfect_diagonal() {
    uint8_t NROWS = 10;
    uint8_t mat[NROWS];

    uint8_t has_row_echelon_form;

    // fill matrix
    mat[0] = 0xFF;
    mat[1] = 0x00;
//    mat[0] = 0x01;
//    mat[1] = 0x02;
    mat[2] = 0x00;
    mat[3] = 0x00;
    mat[4] = 0x00;
    mat[5] = 0x00;
    mat[6] = 0x00;
    mat[7] = 0x00;
    mat[8] = 0x00;
    mat[9] = 0x00;

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    binary_vector_space_to_row_echelon_form_uint8_t(mat, NROWS);
    has_row_echelon_form = binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t(mat, NROWS);

    if (VERB == 1) {
        printf("binary: A = \n");
        binary_vector_space_print_binary_matrix_uint8_t(mat, NROWS);
    }

    if (has_row_echelon_form) {
        if (VERB == 1) { printf("The matrix has row echelon form.\n"); }
        return TEST_SUCCESS;
    } else {
        if (VERB == 1) { printf("The matrix has NOT row echelon form.\n"); }
        return TEST_FAILURE;
    }
}

int8_t test_binary_vector_space_to_row_echelon_form_rows_greater_than_columns() {

    uint8_t NROWS = 30;
    uint16_t rank;
    binary_field_element_t mat[NROWS];

    uint8_t has_row_echelon_form;

    // fill matrix
    for (uint8_t i = 0; i < NROWS; i++) {
        binary_field_random_element_not_secure(&mat[i]);
    }

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }

    rank = binary_vector_space_to_row_echelon_form(mat, NROWS);
    has_row_echelon_form = binary_vector_space_has_row_echelon_form_not_constant_time(mat, NROWS);

    if (VERB == 1) {
        printf("binary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
        printf("Rank(A) = %d\n", rank);
    }

    if (has_row_echelon_form) {
        if (VERB == 1) { printf("The matrix has row echelon form.\n"); }
        return TEST_SUCCESS;
    } else {
        if (VERB == 1) { printf("The matrix has NOT row echelon form.\n"); }
        return TEST_FAILURE;
    }
}

int8_t test_binary_vector_space_to_row_echelon_form_rows_less_than_columns() {

    uint8_t NROWS = 5;
    uint16_t rank;
    binary_field_element_t mat[NROWS];

    uint8_t has_row_echelon_form;

    // fill matrix
    for (uint8_t i = 0; i < NROWS; i++) {
        binary_field_random_element_not_secure(&mat[i]);
    }

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }

    rank = binary_vector_space_to_row_echelon_form(mat, NROWS);
    has_row_echelon_form = binary_vector_space_has_row_echelon_form_not_constant_time(mat, NROWS);

    if (VERB == 1) {
        printf("binary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
        printf("Rank(A) = %d\n", rank);
    }

    if (has_row_echelon_form) {
        if (VERB == 1) { printf("The matrix has row echelon form.\n"); }
        return TEST_SUCCESS;
    } else {
        if (VERB == 1) { printf("The matrix has NOT row echelon form.\n"); }
        return TEST_FAILURE;
    }
}

int8_t test_binary_vector_space_to_reduced_row_echelon_form() {

    uint8_t NROWS = 6;
    binary_field_element_t mat[NROWS];

    uint8_t dim = 0;

    // fill matrix
    for (uint8_t i = 0; i < NROWS; i++) {
        binary_field_random_element_not_secure(&mat[i]);
    }
//    binary_field_set_to_all_ones(&mat[0]);
//    binary_field_add(&mat[1], &mat[1], &mat[0]);

    if (VERB == 1) {
        printf("\nbinary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);
    }

    dim = binary_vector_space_to_reduced_row_echelon_form(mat, NROWS);

    if (VERB == 1) {
        printf("binary: A = \n");
        binary_vector_space_print_binary_matrix(mat, NROWS);

        printf("dimension = %d\n", dim);
    }

    if (binary_vector_space_has_reduced_row_echelon_form_not_constant_time(mat, NROWS)) {
        if (VERB == 1) { printf("The matrix has reduced row echelon form.\n"); }
        return TEST_SUCCESS;
    } else {
        if (VERB == 1) { printf("The matrix has NOT reduced row echelon form.\n"); }
        return TEST_FAILURE;
    }
}


// Vectors of given Hamming weight

#define TEST_VECTOR_LENGTH 1000u
#define TEST_VECTOR_WEIGHT 40u
#define TEST_VECTOR_BYTE_SIZE ((TEST_VECTOR_LENGTH + 7u) / 8u)

int8_t test_binary_vector_space_fixed_weight_vector_has_the_expected_weight() {
    uint32_t random_words[TEST_VECTOR_WEIGHT];
    uint32_t support[TEST_VECTOR_WEIGHT];
    uint8_t vector[TEST_VECTOR_BYTE_SIZE];

    for (uint16_t i = 0; i < 500; ++i) {
        for (uint16_t j = 0; j < TEST_VECTOR_WEIGHT; ++j)
            random_words[j] = ((uint32_t) rand() << 17u) ^ ((uint32_t) rand() << 3u) ^ (uint32_t) rand();
        binary_vector_space_fixed_weight_support(support, TEST_VECTOR_WEIGHT, TEST_VECTOR_LENGTH, random_words);
        for (uint16_t j = 0; j < TEST_VECTOR_WEIGHT; ++j) {
            if (support[j] >= TEST_VECTOR_LENGTH)
                return TEST_FAILURE;
        }
        binary_vector_space_support_to_vector(vector, TEST_VECTOR_LENGTH, support, TEST_VECTOR_WEIGHT);
        if (binary_vector_space_hamming_weight(vector, TEST_VECTOR_LENGTH) != TEST_VECTOR_WEIGHT) {
            printf("\nweight = %d\n", binary_vector_space_hamming_weight(vector, TEST_VECTOR_LENGTH));
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// the worst cases: all the random words are equal
int8_t test_binary_vector_space_fixed_weight_support_with_collisions() {
    uint32_t random_words[TEST_VECTOR_WEIGHT];
    uint32_t support[TEST_VECTOR_WEIGHT];
    uint8_t vector[TEST_VECTOR_BYTE_SIZE];
    const uint32_t values[3] = {0x00000000u, 0x80000000u, 0xFFFFFFFFu};

    for (uint8_t k = 0; k < 3; ++k) {
        for (uint16_t j = 0; j < TEST_VECTOR_WEIGHT; ++j)
            random_words[j] = values[k];
        binary_vector_space_fixed_weight_support(support, TEST_VECTOR_WEIGHT, TEST_VECTOR_LENGTH, random_words);
        binary_vector_space_support_to_vector(vector, TEST_VECTOR_LENGTH, support, TEST_VECTOR_WEIGHT);
        if (binary_vector_space_hamming_weight(vector, TEST_VECTOR_LENGTH) != TEST_VECTOR_WEIGHT)
            return TEST_FAILURE;
    }

    // weight equal to the length: the only possible vector is the all ones vector
    binary_vector_space_fixed_weight_support(support, 8, 8, random_words);
    binary_vector_space_support_to_vector(vector, 8, support, 8);
    if (vector[0] != 0xFFu)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_binary_vector_space_hamming_weight() {
    const uint8_t vector[4] = {0x00u, 0xFFu, 0x01u, 0xA5u};

    if (binary_vector_space_hamming_weight(vector, 32) != 13)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Zassenhaus algorithm

static void test_row_from_word(binary_field_element_t *row, uint32_t word) {
    row->value[0] = (uint16_t) word;
    row->value[1] = (uint16_t) (word >> 16u) & BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;
}

// rank of a list of vectors, computed with the function of the library
static int16_t test_rank_of_vectors(const uint16_t *vectors, uint8_t number_of_vectors) {
    binary_field_element_t matrix[number_of_vectors];

    for (uint8_t i = 0; i < number_of_vectors; ++i)
        test_row_from_word(&matrix[i], vectors[i]);
    return binary_vector_space_rank(matrix, number_of_vectors);
}

// return 1 if the vector belongs to the subspace generated by the given vectors
static uint8_t test_is_in_span(uint16_t vector, const uint16_t *generators, uint8_t number_of_generators) {
    uint16_t extended[number_of_generators + 1];

    for (uint8_t i = 0; i < number_of_generators; ++i)
        extended[i] = generators[i];
    extended[number_of_generators] = vector;
    return test_rank_of_vectors(extended, (uint8_t) (number_of_generators + 1))
           == test_rank_of_vectors(generators, number_of_generators);
}

// the example of the book: the first coordinate of a vector is its least significant bit
//   U = <10100, 01101, 00011>, W = <11001, 00110, 00011>
//   U + W has dimension 4, the intersection is <11001, 00011>
int8_t test_binary_vector_space_zassenhaus_known_values() {
    const uint16_t u[3] = {0x05, 0x16, 0x18};
    const uint16_t w[3] = {0x13, 0x0C, 0x18};
    const uint16_t expected_intersection[2] = {0x13, 0x18};
    uint16_t sum_basis[6], intersection_basis[6];
    uint8_t sum_dimension, intersection_dimension;

    if (binary_vector_space_zassenhaus(sum_basis, intersection_basis, &sum_dimension, &intersection_dimension,
                                       u, 3, w, 3, 5) != SUCCESS)
        return TEST_FAILURE;
    if (sum_dimension != 4 || intersection_dimension != 2) {
        printf("\ndim(U + W) = %d, dim(U cap W) = %d\n", sum_dimension, intersection_dimension);
        return TEST_FAILURE;
    }
    // the computed basis of the intersection generates the expected subspace
    if (test_rank_of_vectors(intersection_basis, 6) != 2)
        return TEST_FAILURE;
    for (uint8_t i = 0; i < 2; ++i) {
        if (!test_is_in_span(expected_intersection[i], intersection_basis, 6))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_binary_vector_space_zassenhaus_dimension_formula() {
    const uint8_t length = 11;
    uint16_t u[6], w[6], all[12];
    uint16_t sum_basis[12], intersection_basis[12];
    uint8_t sum_dimension, intersection_dimension;

    for (uint16_t t = 0; t < 300; ++t) {
        uint8_t number_of_u = (uint8_t) (1 + rand() % 6);
        uint8_t number_of_w = (uint8_t) (1 + rand() % 6);
        uint8_t number_of_rows = (uint8_t) (number_of_u + number_of_w);

        // vectors with few nonzero coordinates, so that nontrivial intersections are frequent
        for (uint8_t i = 0; i < number_of_u; ++i)
            all[i] = u[i] = (uint16_t) (rand() & rand() & 0x7FF);
        for (uint8_t i = 0; i < number_of_w; ++i)
            all[number_of_u + i] = w[i] = (uint16_t) (rand() & rand() & 0x7FF);
        // every third test, W shares a vector with U
        if (t % 3 == 0)
            all[number_of_u] = w[0] = (uint16_t) (u[0] ^ u[number_of_u - 1]);

        if (binary_vector_space_zassenhaus(sum_basis, intersection_basis, &sum_dimension, &intersection_dimension,
                                           u, number_of_u, w, number_of_w, length) != SUCCESS)
            return TEST_FAILURE;

        // dim(U) + dim(W) = dim(U + W) + dim(U cap W)
        int16_t dimension_of_u = test_rank_of_vectors(u, number_of_u);
        int16_t dimension_of_w = test_rank_of_vectors(w, number_of_w);
        if (sum_dimension != test_rank_of_vectors(all, number_of_rows)
            || dimension_of_u + dimension_of_w != sum_dimension + intersection_dimension) {
            printf("\ndim(U) = %d, dim(W) = %d, dim(U + W) = %d, dim(U cap W) = %d\n",
                   dimension_of_u, dimension_of_w, sum_dimension, intersection_dimension);
            return TEST_FAILURE;
        }
        // the two bases are made of linearly independent vectors
        if (test_rank_of_vectors(sum_basis, number_of_rows) != sum_dimension
            || test_rank_of_vectors(intersection_basis, number_of_rows) != intersection_dimension)
            return TEST_FAILURE;
        for (uint8_t i = 0; i < number_of_rows; ++i) {
            // each vector of the basis of the sum is in U + W
            if (!test_is_in_span(sum_basis[i], all, number_of_rows))
                return TEST_FAILURE;
            // each vector of the basis of the intersection is both in U and in W
            if (!test_is_in_span(intersection_basis[i], u, number_of_u)
                || !test_is_in_span(intersection_basis[i], w, number_of_w))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_binary_vector_space_zassenhaus_special_cases() {
    const uint16_t u[2] = {0x3, 0x5};
    const uint16_t disjoint[2] = {0x8, 0x10};
    const uint16_t zero[1] = {0};
    uint16_t sum_basis[4], intersection_basis[4];
    uint8_t sum_dimension, intersection_dimension;

    // U and U: the sum and the intersection are both U
    binary_vector_space_zassenhaus(sum_basis, intersection_basis, &sum_dimension, &intersection_dimension, u, 2, u, 2, 5);
    if (sum_dimension != 2 || intersection_dimension != 2)
        return TEST_FAILURE;
    // subspaces with trivial intersection
    binary_vector_space_zassenhaus(sum_basis, intersection_basis, &sum_dimension, &intersection_dimension, u, 2, disjoint, 2, 5);
    if (sum_dimension != 4 || intersection_dimension != 0)
        return TEST_FAILURE;
    // the zero subspace
    binary_vector_space_zassenhaus(sum_basis, intersection_basis, &sum_dimension, &intersection_dimension, u, 2, zero, 1, 5);
    if (sum_dimension != 2 || intersection_dimension != 0)
        return TEST_FAILURE;
    // the vectors are too long to fit twice in a row of the matrix
    if (binary_vector_space_zassenhaus(sum_basis, intersection_basis, &sum_dimension, &intersection_dimension,
                                       u, 2, u, 2, BINARY_VECTOR_SPACE_ZASSENHAUS_MAXIMAL_LENGTH + 1) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Matrices of given rank

int8_t test_binary_vector_space_rank() {
    binary_field_element_t matrix[4], copy[4];

    // rows 0, 1, 2 are independent, row 3 is the sum of rows 0 and 1
    test_row_from_word(&matrix[0], 0x000003);
    test_row_from_word(&matrix[1], 0x400100);
    test_row_from_word(&matrix[2], 0x000101);
    test_row_from_word(&matrix[3], 0x400103);
    for (uint8_t i = 0; i < 4; ++i)
        copy[i] = matrix[i];

    if (binary_vector_space_rank(matrix, 4) != 3 || binary_vector_space_rank(matrix, 3) != 3
        || binary_vector_space_rank(matrix, 1) != 1)
        return TEST_FAILURE;
    // the matrix is not modified
    for (uint8_t i = 0; i < 4; ++i) {
        if (!binary_field_are_equal(&matrix[i], &copy[i]))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_binary_vector_space_matrix_mul_by_identity() {
    binary_field_element_t identity[BINARY_FIELD_DEGREE], a[10], product[10];

    for (uint8_t i = 0; i < BINARY_FIELD_DEGREE; ++i)
        test_row_from_word(&identity[i], 1u << i);
    for (uint8_t i = 0; i < 10; ++i)
        binary_field_random_element_not_secure(&a[i]);

    binary_vector_space_matrix_mul(product, a, 10, identity, BINARY_FIELD_DEGREE);
    for (uint8_t i = 0; i < 10; ++i) {
        if (!binary_field_are_equal(&product[i], &a[i]))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_binary_vector_space_random_matrix_of_rank_not_secure() {
    const uint8_t sizes[4][2] = {{6, 23}, {23, 23}, {30, 10}, {12, 16}};
    binary_field_element_t matrix[30];

    for (uint8_t s = 0; s < 4; ++s) {
        uint8_t number_of_rows = sizes[s][0];
        uint8_t number_of_columns = sizes[s][1];
        uint8_t maximal_rank = number_of_rows < number_of_columns ? number_of_rows : number_of_columns;

        for (uint8_t rank = 0; rank <= maximal_rank; ++rank) {
            if (binary_vector_space_random_matrix_of_rank_not_secure(matrix, number_of_rows, number_of_columns, rank) != SUCCESS)
                return TEST_FAILURE;
            if (binary_vector_space_rank(matrix, number_of_rows) != rank) {
                printf("\n%d x %d matrix, expected rank %d, computed rank %d\n", number_of_rows, number_of_columns,
                       rank, binary_vector_space_rank(matrix, number_of_rows));
                return TEST_FAILURE;
            }
            // no entry outside the first number_of_columns columns
            for (uint8_t i = 0; i < number_of_rows; ++i) {
                uint32_t word = (uint32_t) matrix[i].value[0] | ((uint32_t) matrix[i].value[1] << 16u);
                if (word >> number_of_columns)
                    return TEST_FAILURE;
            }
        }
    }
    // a rank larger than the number of columns is not possible
    if (binary_vector_space_random_matrix_of_rank_not_secure(matrix, 30, 10, 11) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// constant-time functions and their variable-time counterparts

int8_t test_binary_vector_space_elimination_pair() {
    binary_field_element_t m1[30], m2[30], m3[60];

    for (uint16_t t = 0; t < 200; ++t) {
        uint8_t number_of_rows = (uint8_t) (1 + rand() % 30);
        uint8_t rank = (uint8_t) (rand() % ((number_of_rows < 23 ? number_of_rows : 23) + 1));

        // matrices of all the ranks, from 0 to the maximum
        binary_vector_space_random_matrix_of_rank_not_secure(m1, number_of_rows, BINARY_FIELD_DEGREE, rank);
        for (uint8_t i = 0; i < number_of_rows; ++i)
            m2[i] = m3[i] = m3[number_of_rows + i] = m1[i];

        if (binary_vector_space_rank(m1, number_of_rows) != rank
            || binary_vector_space_rank_not_constant_time(m1, number_of_rows) != rank)
            return TEST_FAILURE;

        // the reduced row echelon form is unique
        if (binary_vector_space_to_reduced_row_echelon_form(m1, number_of_rows) != rank
            || binary_vector_space_to_reduced_row_echelon_form_not_constant_time(m2, number_of_rows) != rank)
            return TEST_FAILURE;
        for (uint8_t i = 0; i < number_of_rows; ++i) {
            if (!binary_field_are_equal(&m1[i], &m2[i])) {
                printf("\n%d rows, rank %d, row %d differs\n", number_of_rows, rank, i);
                return TEST_FAILURE;
            }
        }

        // the row echelon form is not unique: the two outputs have the same rank and the same row space
        for (uint8_t i = 0; i < number_of_rows; ++i)
            m1[i] = m2[i] = m3[i];
        if (binary_vector_space_to_row_echelon_form(m1, number_of_rows) != rank
            || binary_vector_space_to_row_echelon_form_not_constant_time(m2, number_of_rows) != rank)
            return TEST_FAILURE;
        if (!binary_vector_space_has_row_echelon_form_not_constant_time(m2, number_of_rows))
            return TEST_FAILURE;
        for (uint8_t i = 0; i < number_of_rows; ++i) {
            m3[i] = m1[i];
            m3[number_of_rows + i] = m2[i];
        }
        if (binary_vector_space_rank(m3, (uint16_t) (2 * number_of_rows)) != rank)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_binary_vector_space_systematic_form_pair() {
    binary_field_element_t m1[23], m2[23];
    uint16_t number_of_systematic = 0, number_of_not_systematic = 0;

    for (uint16_t t = 0; t < 400; ++t) {
        uint8_t number_of_rows = (uint8_t) (1 + rand() % 23);
        int16_t s1, s2;

        for (uint8_t i = 0; i < number_of_rows; ++i) {
            binary_field_random_element_not_secure(&m1[i]);
            m2[i] = m1[i];
        }
        s1 = binary_vector_space_to_systematic_form(m1, number_of_rows);
        s2 = binary_vector_space_to_systematic_form_not_constant_time(m2, number_of_rows);
        if (s1 != s2)
            return TEST_FAILURE;
        if (s1) {
            number_of_systematic++;
            // the systematic form is unique
            for (uint8_t i = 0; i < number_of_rows; ++i) {
                if (!binary_field_are_equal(&m1[i], &m2[i]))
                    return TEST_FAILURE;
            }
        } else {
            number_of_not_systematic++;
        }
    }
    // both outcomes have been tested
    if (number_of_systematic == 0 || number_of_not_systematic == 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_binary_vector_space_matrix_mul_pair() {
    binary_field_element_t a[12], b[23], c1[12], c2[12];

    for (uint16_t t = 0; t < 100; ++t) {
        for (uint8_t i = 0; i < 12; ++i)
            binary_field_random_element_not_secure(&a[i]);
        for (uint8_t i = 0; i < 23; ++i)
            binary_field_random_element_not_secure(&b[i]);
        // a zero row and an all ones row
        binary_field_set_to_zero(&a[0]);
        binary_field_set_to_all_ones(&a[1]);
        binary_vector_space_matrix_mul(c1, a, 12, b, 23);
        binary_vector_space_matrix_mul_not_constant_time(c2, a, 12, b, 23);
        for (uint8_t i = 0; i < 12; ++i) {
            if (!binary_field_are_equal(&c1[i], &c2[i]))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_binary_vector_space_zassenhaus_pair() {
    const uint8_t length = 11;
    uint16_t u[6], w[6];
    uint16_t sum1[12], intersection1[12], sum2[12], intersection2[12], both[24];
    uint8_t ds1, di1, ds2, di2;

    for (uint16_t t = 0; t < 300; ++t) {
        uint8_t number_of_u = (uint8_t) (1 + rand() % 6);
        uint8_t number_of_w = (uint8_t) (1 + rand() % 6);
        uint8_t n = (uint8_t) (number_of_u + number_of_w);

        for (uint8_t i = 0; i < number_of_u; ++i)
            u[i] = (uint16_t) (rand() & rand() & 0x7FF);
        for (uint8_t i = 0; i < number_of_w; ++i)
            w[i] = (uint16_t) (rand() & rand() & 0x7FF);
        if (t % 3 == 0)
            w[0] = (uint16_t) (u[0] ^ u[number_of_u - 1]);
        if (t % 7 == 0)
            u[0] = 0;

        if (binary_vector_space_zassenhaus(sum1, intersection1, &ds1, &di1, u, number_of_u, w, number_of_w, length) != SUCCESS
            || binary_vector_space_zassenhaus_not_constant_time(sum2, intersection2, &ds2, &di2, u, number_of_u, w, number_of_w, length) != SUCCESS)
            return TEST_FAILURE;
        if (ds1 != ds2 || di1 != di2)
            return TEST_FAILURE;
        // the two bases of the sum generate the same subspace, and so do the two bases of the intersection
        for (uint8_t i = 0; i < n; ++i) {
            both[i] = sum1[i];
            both[n + i] = sum2[i];
        }
        if (test_rank_of_vectors(both, (uint8_t) (2 * n)) != ds1)
            return TEST_FAILURE;
        for (uint8_t i = 0; i < n; ++i) {
            both[i] = intersection1[i];
            both[n + i] = intersection2[i];
        }
        if (test_rank_of_vectors(both, (uint8_t) (2 * n)) != di1)
            return TEST_FAILURE;
    }
    if (binary_vector_space_zassenhaus_not_constant_time(sum2, intersection2, &ds2, &di2, u, 2, w, 2, 12) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_binary_vector_space_fixed_weight_pair() {
    uint32_t random_words[TEST_VECTOR_WEIGHT];
    uint32_t support1[TEST_VECTOR_WEIGHT], support2[TEST_VECTOR_WEIGHT];
    uint8_t vector1[TEST_VECTOR_BYTE_SIZE], vector2[TEST_VECTOR_BYTE_SIZE];

    for (uint16_t i = 0; i < 500; ++i) {
        // a small length makes the repeated positions frequent
        uint32_t length = (i % 2) ? TEST_VECTOR_LENGTH : 2 * TEST_VECTOR_WEIGHT;

        for (uint16_t j = 0; j < TEST_VECTOR_WEIGHT; ++j)
            random_words[j] = ((uint32_t) rand() << 17u) ^ ((uint32_t) rand() << 3u) ^ (uint32_t) rand();
        // the worst case: all the positions collide
        if (i < 3) {
            for (uint16_t j = 0; j < TEST_VECTOR_WEIGHT; ++j)
                random_words[j] = i == 0 ? 0u : (i == 1 ? 0xFFFFFFFFu : 0x80000000u);
        }
        binary_vector_space_fixed_weight_support(support1, TEST_VECTOR_WEIGHT, length, random_words);
        binary_vector_space_fixed_weight_support_not_constant_time(support2, TEST_VECTOR_WEIGHT, length, random_words);
        for (uint16_t j = 0; j < TEST_VECTOR_WEIGHT; ++j) {
            if (support1[j] != support2[j])
                return TEST_FAILURE;
        }
        binary_vector_space_support_to_vector(vector1, length, support1, TEST_VECTOR_WEIGHT);
        binary_vector_space_support_to_vector_not_constant_time(vector2, length, support2, TEST_VECTOR_WEIGHT);
        if (memcmp(vector1, vector2, (length + 7u) / 8u) != 0)
            return TEST_FAILURE;
        if (binary_vector_space_hamming_weight(vector1, length) != binary_vector_space_hamming_weight_not_constant_time(vector1, length))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// the rejection sampler gives a vector of the right weight, and consumes a variable number of random words
int8_t test_binary_vector_space_fixed_weight_by_rejection() {
    uint32_t random_words[4 * TEST_VECTOR_WEIGHT];
    uint32_t support[TEST_VECTOR_WEIGHT];
    uint8_t vector[TEST_VECTOR_BYTE_SIZE];
    uint16_t used, minimum = 0xFFFF, maximum = 0;
    const uint32_t length = 3 * TEST_VECTOR_WEIGHT;

    for (uint16_t i = 0; i < 300; ++i) {
        for (uint16_t j = 0; j < 4 * TEST_VECTOR_WEIGHT; ++j)
            random_words[j] = ((uint32_t) rand() << 17u) ^ ((uint32_t) rand() << 3u) ^ (uint32_t) rand();
        if (binary_vector_space_fixed_weight_support_by_rejection_not_constant_time(
                support, TEST_VECTOR_WEIGHT, length, random_words, 4 * TEST_VECTOR_WEIGHT, &used) != SUCCESS)
            continue;
        binary_vector_space_support_to_vector(vector, length, support, TEST_VECTOR_WEIGHT);
        if (binary_vector_space_hamming_weight(vector, length) != TEST_VECTOR_WEIGHT || used < TEST_VECTOR_WEIGHT)
            return TEST_FAILURE;
        if (used < minimum) minimum = used;
        if (used > maximum) maximum = used;
    }
    // the number of random words consumed is not constant: this is what leaks
    if (minimum == maximum)
        return TEST_FAILURE;
    // not enough random words
    for (uint16_t j = 0; j < TEST_VECTOR_WEIGHT; ++j)
        random_words[j] = 7;
    if (binary_vector_space_fixed_weight_support_by_rejection_not_constant_time(
            support, TEST_VECTOR_WEIGHT, length, random_words, TEST_VECTOR_WEIGHT, &used) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}
