#include <stdlib.h>
#include <stdio.h>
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
