#include <stdio.h>
#include <main/constants.h>
#include "binary_vector_space.h"
#include "../utils/utils.h"

// Matrix form checks

void binary_vector_space_print_binary_matrix(const binary_field_element_t *matrix, const uint16_t number_of_rows) {
    for (uint16_t i = 0; i < number_of_rows; ++i) {
        binary_field_print_element_binary(&matrix[i]);
    }
}

void binary_vector_space_print_binary_matrix_uint8_t(const uint8_t *matrix, const uint8_t number_of_rows) {
    for (uint8_t i = 0; i < number_of_rows; ++i) {
        for (int8_t j = 7; j >= 0; --j)
            printf("%d", (uint8_t) ((uint8_t) (matrix[i] >> (uint8_t) j) & 0x1u));
        printf("\n");
    }
}

int16_t binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t(const uint8_t *matrix, uint8_t number_of_rows) {
    // returns TRUE if the matrix is reduced in row echelon form
    // (NOT in _reduced_ row echelon form)
    // returns FALSE otherwise

    int8_t current_row_pivot = -1;
    uint8_t bit;
    uint8_t r,c;

    for (r = 0; r < number_of_rows; ++r) {
        for (c = 0; c < number_of_rows; ++c) {
            bit = (uint8_t) (matrix[r] >> c ) & 0x1u;
            if (bit == 1) {
                if (c <= current_row_pivot) {
                    return FALSE;
                } else {
                    current_row_pivot = c;
                    break;
                }
            }
        }
    }
    return TRUE;
}

int16_t binary_vector_space_has_row_echelon_form_not_constant_time(const binary_field_element_t *matrix, uint16_t number_of_rows) {
    // returns TRUE if the matrix is reduced in row echelon form
    // (NOT in _reduced_ row echelon form)
    // returns FALSE otherwise

    int16_t current_row_pivot = -1;
    uint8_t bit;
    uint16_t r,c;

    for (r = 0; r < number_of_rows; ++r) {
        for (c = 0; c < number_of_rows; ++c) {
            bit = binary_field_ith_coefficient(&matrix[r], c);
            if (bit == 1) {
                if (c <= current_row_pivot) {
                    return FALSE;
                } else {
                    current_row_pivot = c;
                    break;
                }
            }
        }
    }
    return TRUE;
}

int16_t binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t(const uint8_t *matrix, uint8_t number_of_rows) {
    // returns TRUE if the matrix is reduced in row echelon form
    // (NOT in _reduced_ row echelon form)
    // returns FALSE otherwise

    uint8_t number_of_columns = 8;
    int8_t current_row_pivot = -1;
    uint8_t bit;
    uint8_t r,c;

//    binary_vector_space_print_binary_matrix_uint8_t(matrix, number_of_rows);

    for (r = 0; r < number_of_rows; ++r) {
        for (c = 0; c < number_of_columns; ++c) {
            bit = (uint8_t) (matrix[r] >> c ) & 0x1u;
            if (bit == 1) {
                if (c <= current_row_pivot) {
                    return FALSE;
                } else {
                    current_row_pivot = c;
                    // check that remaining bits in the column c are 0
                    for (uint8_t j = 0; j < number_of_rows; ++j) {
                        if (j != r) {
                            bit = (uint8_t) (matrix[j] >> c) & 0x1u;
                            if (bit == 1) {
                                return FALSE;
                            }
                        }
                    }
                }
                break;
            }
        }
    }
    return TRUE;
}

int16_t binary_vector_space_has_reduced_row_echelon_form_not_constant_time(const binary_field_element_t *matrix, uint8_t number_of_rows) {
    // returns TRUE if the matrix is reduced in row echelon form
    // (NOT in _reduced_ row echelon form)
    // returns FALSE otherwise

    uint8_t number_of_columns = BINARY_FIELD_DEGREE;
    int8_t current_row_pivot = -1;
    uint8_t bit;
    uint8_t r,c;

    for (r = 0; r < number_of_rows; ++r) {
        for (c = 0; c < number_of_columns; ++c) {
            bit = binary_field_ith_coefficient(&matrix[r], c);
            if (bit == 1) {
                if (c <= current_row_pivot) {
                    return FALSE;
                } else {
                    current_row_pivot = c;
                    // check that remaining bits in the column c are 0
                    for (uint8_t j = 0; j < number_of_rows; ++j) {
                        if (j != r) {
                            bit = binary_field_ith_coefficient(&matrix[j], c);
                            if (bit == 1) {
                                return FALSE;
                            }
                        }
                    }
                }
                break;
            }
        }
    }
    return TRUE;
}

int16_t binary_vector_space_is_systematic_not_constant_time_uint8_t(const uint8_t *matrix, uint8_t number_of_rows) {
    // returns TRUE if the matrix is in systematic form
    // returns FALSE otherwise

    uint8_t bit;
    uint8_t r,c;

    for (r = 0; r < number_of_rows; ++r) {
        for (c = 0; c < number_of_rows; ++c) {
            bit = (uint8_t) (matrix[r] >> c ) & 0x1u;
            if (((c == r) && (bit == 0)) || ((c != r) && (bit == 1))) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

int16_t binary_vector_space_is_systematic_not_constant_time(const binary_field_element_t *matrix, uint8_t number_of_rows) {
    // returns TRUE if the matrix is in systematic form
    // returns FALSE otherwise

    uint8_t bit;
    uint8_t r,c;

    for (r = 0; r < number_of_rows; ++r) {
        for (c = 0; c < number_of_rows; ++c) {
            bit = binary_field_ith_coefficient(&matrix[r], c);
            if (((c == r) && (bit == 0)) || ((c != r) && (bit == 1))) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

// Gaussian reductions

// TODO: this nonconstant-time version is not working
/*
int16_t
binary_vector_space_to_reduced_row_echelon_form_uint8_t_not_constant_time(uint8_t *matrix, uint8_t number_of_rows) {

    uint8_t number_of_columns = 8;
    uint8_t min_nrows_ncols;

    uint8_t k;
    uint8_t row;

    uint8_t is_systematic = 1;
    uint8_t bit;

    if (number_of_rows < number_of_columns)
        min_nrows_ncols = number_of_rows;
    else
        min_nrows_ncols = number_of_columns;

    for (row = 0; row < min_nrows_ncols; row++) {

        for (k = row + 1; k < number_of_rows; k++) {
            // if m[r][j] ^ m[k][j] != 0 then m[r] = m[r] + m[k]
            bit = (uint8_t) ((uint8_t) ((uint8_t) (matrix[row] ^ matrix[k]) >> row) & 0x1u);
            if (bit != 0)
                matrix[row] = matrix[row] ^ matrix[k];
        }

        bit = (uint8_t) ((uint8_t) (matrix[row] >> row) & 0x1u);
        if (bit == 0)
            is_systematic = 0;

        for (k = 0; k < number_of_rows; k++) {
            if (k != row) {
                // if m[k][j] != 0 then m[k] = m[k] + m[r]
                bit = (uint8_t) ((uint8_t) (matrix[k] >> row) & 0x1u);
                if (bit != 0)
                    matrix[k] = matrix[k] ^ matrix[row];
            }
        }
    }

    return is_systematic;

}
*/

int16_t binary_vector_space_to_reduced_row_echelon_form_uint8_t(uint8_t *matrix, uint8_t number_of_rows) {
    uint8_t number_of_columns = 8;
    uint8_t bit1, bit2;
    uint8_t mask1, mask2, mask3;
    uint16_t col;
    uint16_t row = 0;
    uint16_t i;
    uint16_t safe_row;
    uint8_t at_end;
    uint8_t pivot_col_position[number_of_rows];
    uint8_t pivot_row_position[number_of_rows];
    uint8_t verb = 0;

    for (i = 0; i < number_of_rows; ++i) {
        pivot_col_position[i] = 0;
        pivot_row_position[i] = 0;
    }
    for (col = 0; col < number_of_columns; ++col) {
        // When all the pivots have been found, row is equal to number_of_rows, which is not a valid index:
        // in this case the last row is accessed instead, and all the masks below leave the matrix unchanged.
        at_end = (uint8_t) utils_is_zero_uint16_t(row ^ number_of_rows);
        safe_row = (uint16_t) (row - at_end);

        for (i = 0; i < number_of_rows; ++i) {

            mask1 = -(0x1u - ((uint8_t) (matrix[safe_row] >> col) & 0x1u));
            mask2 = -((uint8_t) (matrix[i] >> col) & 0x1u);
            mask3 = -(utils_is_greater_than_uint8_t(i, row));

            matrix[safe_row] = matrix[safe_row] ^ (uint8_t) ((uint8_t) ((uint8_t) (matrix[i] & mask1) & mask2) & mask3);
            matrix[i] = matrix[i] ^ (uint8_t) ((uint8_t) (matrix[safe_row] & mask2) & mask3);
        }

        bit1 = (uint8_t) (matrix[safe_row] >> col) & 0x1u;
        // if all the pivots have been found, the stored position is not modified
        at_end = (uint8_t) (0u - at_end);
        pivot_col_position[safe_row] = (uint8_t) ((uint8_t) (pivot_col_position[safe_row] & at_end) | (uint8_t) ((col * bit1) & (uint8_t) ~at_end));
        pivot_row_position[safe_row] = safe_row;
        bit1 = 0x1u - bit1;

        // check if row-number_of_rows is 0, i.e. if row reached the end of the matrix
        bit2 = utils_is_zero_uint16_t(row ^ number_of_rows);

        // increase if the pivot is 1 and row has not reached the end of the matrix
        row = row + ((uint8_t) ((uint8_t) ((uint8_t) (bit1 & bit2) ^ bit1) ^ bit2) ^ 0x1u);
    }

    if (verb) {
        for (i = 0; i < number_of_rows; ++i) {
            printf("pivot_row_position[%d] = %d\n", i, pivot_row_position[i]);
            printf("pivot_col_position[%d] = %d\n", i, pivot_col_position[i]);
        }
        printf("m = \n");
        binary_vector_space_print_binary_matrix_uint8_t(matrix, number_of_rows);
        printf("\n");
    }

    for  (uint16_t j = 0; j < number_of_rows; ++j) {
        for (i = 0; i < number_of_rows; ++i) {
            if (verb) {
                printf("\ncurrent pivot position = %d \n", pivot_col_position[j]);
                printf("row_%d vs row_%d ", i, j);
                printf("m = \n");
                binary_vector_space_print_binary_matrix_uint8_t(matrix, number_of_rows);
                printf("\n");
            }
//            if ((i < pivot_row_position[j]) && (((matrix[i].value >> pivot_col_position[j]) & 0x1u) == 1)) {
//                matrix[i].value = matrix[i].value ^ matrix[pivot_row_position[j]].value;
//            }
            mask1 = -utils_is_greater_than_uint16_t(pivot_row_position[j], i);
            mask1 = mask1 & matrix[pivot_row_position[j]];
            mask2 = -((uint8_t) (matrix[i] >> pivot_col_position[j]) & 0x1u);
            matrix[i] = matrix[i] ^ (uint8_t) (mask1 & mask2);
        }
    }

    return row;
}

int16_t binary_vector_space_to_reduced_row_echelon_form(binary_field_element_t *matrix, uint16_t number_of_rows) {
    uint8_t number_of_columns = BINARY_FIELD_DEGREE;
    uint8_t bit1, bit2;
    binary_field_element_t mask1, mask2, mask3, mask2_and_mask3, tmp;
    uint16_t col;
    uint16_t row = 0;
    uint16_t i;
    uint16_t safe_row;
    uint8_t at_end;
    uint8_t pivot_col_position[number_of_rows];
    uint8_t pivot_row_position[number_of_rows];
    uint8_t verb = 0;

    for (i = 0; i < number_of_rows; ++i) {
        pivot_col_position[i] = 0;
        pivot_row_position[i] = 0;
    }
    for (col = 0; col < number_of_columns; ++col) {
        // When all the pivots have been found, row is equal to number_of_rows, which is not a valid index:
        // in this case the last row is accessed instead, and all the masks below leave the matrix unchanged.
        at_end = (uint8_t) utils_is_zero_uint16_t(row ^ number_of_rows);
        safe_row = (uint16_t) (row - at_end);

        for (i = 0; i < number_of_rows; ++i) {

            binary_field_compute_mask_inverse(&mask1, &matrix[safe_row], col); // not is_zero(m[r,c])
            binary_field_compute_mask(&mask2, &matrix[i], col); // is_zero(m[i,c])
            bit1 = utils_is_greater_than_uint16_t(i, row);
            binary_field_set_mask(&mask3, bit1);

            binary_field_and(&mask2_and_mask3, &mask2, &mask3);
            binary_field_and(&tmp, &mask2_and_mask3, &mask1);
            binary_field_and(&tmp, &matrix[i], &tmp);
            binary_field_add(&matrix[safe_row], &matrix[safe_row], &tmp);

            binary_field_and(&tmp, &matrix[safe_row], &mask2_and_mask3);
            binary_field_add(&matrix[i], &matrix[i], &tmp);
        }

        bit1 = binary_field_ith_coefficient(&matrix[safe_row], col);
        // if all the pivots have been found, the stored position is not modified
        at_end = (uint8_t) (0u - at_end);
        pivot_col_position[safe_row] = (uint8_t) ((uint8_t) (pivot_col_position[safe_row] & at_end) | (uint8_t) ((col * bit1) & (uint8_t) ~at_end));
        pivot_row_position[safe_row] = safe_row;
        bit1 = 0x1u - bit1;

        // check if row-number_of_rows is 0, i.e. if row reached the end of the matrix
        bit2 = utils_is_zero_uint16_t(row ^ number_of_rows);

        // increase if the pivot is 1 and row has not reached the end of the matrix
        row = row + ((uint16_t) ((uint16_t) ((uint16_t) (bit1 & bit2) ^ bit1) ^ bit2) ^ 0x1u);
    }

    if (verb) {
        for (i = 0; i < number_of_rows; ++i) {
            printf("pivot_row_position[%d] = %d\n", i, pivot_row_position[i]);
            printf("pivot_col_position[%d] = %d\n", i, pivot_col_position[i]);
        }
        printf("m = \n");
        binary_vector_space_print_binary_matrix(matrix, number_of_rows);
        printf("\n");
    }

    for  (uint16_t j = 0; j < number_of_rows; ++j) {
        for (i = 0; i < number_of_rows; ++i) {
            if (verb) {
//                printf("\ncurrent pivot position = %d \n", pivot_col_position[j]);
//                printf("row_%d vs row_%d ", i, j);
//                printf("m = \n");
//                binary_vector_space_print_binary_matrix(matrix, number_of_rows);
//                printf("\n");
            }
//            if ((i < pivot_row_position[j]) && (((matrix[i].value >> pivot_col_position[j]) & 0x1u) == 1)) {
//                matrix[i].value = matrix[i].value ^ matrix[pivot_row_position[j]].value;
//            }
            bit1 = utils_is_greater_than_uint16_t(pivot_row_position[j], i);
            binary_field_set_mask(&mask1, bit1);
            binary_field_and(&mask1, &mask1, &matrix[pivot_row_position[j]]);
            bit2 = binary_field_ith_coefficient(&matrix[i], pivot_col_position[j]);
            binary_field_set_mask(&mask2, bit2);
            binary_field_and(&mask1, &mask1, &mask2);
            binary_field_add(&matrix[i], &matrix[i], &mask1);
        }
    }

    return row;
}

// reduces the matrix to row echelon form using gaussian elimination
// returns SUCCESS if the matrix is full rank (which means invertible if the matrix is square)
int16_t binary_vector_space_to_row_echelon_form_uint8_t(uint8_t *matrix, uint8_t number_of_rows) {

    uint8_t number_of_columns = 8;
    uint8_t bit1;
    uint8_t bit2;
    uint8_t mask1;
    uint8_t mask2;
    uint8_t mask3;
    uint8_t col = 0;
    uint8_t row = 0;
    uint8_t i = 0;
    uint16_t safe_row;
    uint8_t at_end;

    for (col = 0; col < number_of_columns; ++col) {
        // When all the pivots have been found, row is equal to number_of_rows, which is not a valid index:
        // in this case the last row is accessed instead, and all the masks below leave the matrix unchanged.
        at_end = (uint8_t) utils_is_zero_uint16_t(row ^ number_of_rows);
        safe_row = (uint16_t) (row - at_end);

        for (i = 0; i < number_of_rows; ++i) {

            mask1 = -(0x1u - ((uint8_t) (matrix[safe_row] >> col) & 0x1u));
            mask2 = -((uint8_t) (matrix[i] >> col) & 0x1u);
            mask3 = -(utils_is_greater_than_uint8_t(i, row));

            matrix[safe_row] = matrix[safe_row] ^ (uint8_t) ((uint8_t) ((uint8_t) (matrix[i] & mask1) & mask2) & mask3);
            matrix[i] = matrix[i] ^ (uint8_t) ((uint8_t) (matrix[safe_row] & mask2) & mask3);
        }

        bit1 = 0x1u - ((uint8_t) (matrix[safe_row] >> col) & 0x1u);
        // check if row-number_of_rows is 0, i.e. if row reached the end of the matrix
        // bit2 = utils_is_greater_than_uint8_t(row, number_of_rows); // equivalent
        bit2 = utils_is_zero_uint16_t(row ^ number_of_rows);

        // increase if the pivot is 1 and row has not reached the end of the matrix
        row = row + ((uint8_t) ((uint8_t) ((uint8_t) (bit1 & bit2) ^ bit1) ^ bit2) ^ 0x1u);
    }

    return SUCCESS;
}

// reduces the matrix to row echelon form using gaussian elimination
// returns the rank of the matrix
int16_t binary_vector_space_to_row_echelon_form(binary_field_element_t *matrix, uint16_t number_of_rows) {
    uint8_t number_of_columns = BINARY_FIELD_DEGREE;
    uint8_t bit1, bit2;
    binary_field_element_t mask1, mask2, mask3, mask2_and_mask3, tmp;
    uint16_t col;
    uint16_t row = 0;
    uint16_t i;
    uint16_t safe_row;
    uint8_t at_end;
    uint8_t pivot_col_position[number_of_rows];
    uint8_t pivot_row_position[number_of_rows];
    uint8_t verb = 0;

    for (i = 0; i < number_of_rows; ++i) {
        pivot_col_position[i] = 0;
        pivot_row_position[i] = 0;
    }
    for (col = 0; col < number_of_columns; ++col) {
        // When all the pivots have been found, row is equal to number_of_rows, which is not a valid index:
        // in this case the last row is accessed instead, and all the masks below leave the matrix unchanged.
        at_end = (uint8_t) utils_is_zero_uint16_t(row ^ number_of_rows);
        safe_row = (uint16_t) (row - at_end);

        for (i = 0; i < number_of_rows; ++i) {

            binary_field_compute_mask_inverse(&mask1, &matrix[safe_row], col); // not is_zero(m[r,c])
            binary_field_compute_mask(&mask2, &matrix[i], col); // is_zero(m[i,c])
            bit1 = utils_is_greater_than_uint16_t(i, row);
            binary_field_set_mask(&mask3, bit1);

            binary_field_and(&mask2_and_mask3, &mask2, &mask3);
            binary_field_and(&tmp, &mask2_and_mask3, &mask1);
            binary_field_and(&tmp, &matrix[i], &tmp);
            binary_field_add(&matrix[safe_row], &matrix[safe_row], &tmp);

            binary_field_and(&tmp, &matrix[safe_row], &mask2_and_mask3);
            binary_field_add(&matrix[i], &matrix[i], &tmp);
        }

        bit1 = binary_field_ith_coefficient(&matrix[safe_row], col);
        // if all the pivots have been found, the stored position is not modified
        at_end = (uint8_t) (0u - at_end);
        pivot_col_position[safe_row] = (uint8_t) ((uint8_t) (pivot_col_position[safe_row] & at_end) | (uint8_t) ((col * bit1) & (uint8_t) ~at_end));
        pivot_row_position[safe_row] = safe_row;
        bit1 = 0x1u - bit1;

        // check if row-number_of_rows is 0, i.e. if row reached the end of the matrix
        bit2 = utils_is_zero_uint16_t(row ^ number_of_rows);

        // increase if the pivot is 1 and row has not reached the end of the matrix
        row = row + ((uint16_t) ((uint16_t) ((uint16_t) (bit1 & bit2) ^ bit1) ^ bit2) ^ 0x1u);
    }

    if (verb) {
        for (i = 0; i < number_of_rows; ++i) {
            printf("pivot_row_position[%d] = %d\n", i, pivot_row_position[i]);
            printf("pivot_col_position[%d] = %d\n", i, pivot_col_position[i]);
        }
        printf("m = \n");
        binary_vector_space_print_binary_matrix(matrix, number_of_rows);
        printf("\n");
    }

    return row;
}


int16_t binary_vector_space_to_systematic_form_uint8_t(uint8_t *matrix, uint8_t number_of_rows) {
    // If the matrix cannot be reduced to systematic form, returns 0, 1 otherwise
    // algorithm adapted from ClassicMcEliece (Bernstein - McBits)

    uint16_t k;
    uint16_t row;
    uint8_t mask;
    uint8_t is_systematic = 1;
    uint8_t bit;

    uint8_t verb = 0;

    if (verb) {
        printf("\nA = \n");
        binary_vector_space_print_binary_matrix_uint8_t(matrix, number_of_rows);
    }

    for (row = 0; row < number_of_rows; row++) {
//        printf("\nrow = %d\n", row);
        for (k = row + 1; k < number_of_rows; k++) {
            // if m[r][j] ^ m[k][j] != 0 then m[r] = m[r] + m[k]
            bit = (uint8_t) ((uint8_t) ((uint8_t) (matrix[row] ^ matrix[k]) >> row) & 0x1u);
            mask = -bit;
            matrix[row] = (uint8_t) matrix[row] ^ (uint8_t) (matrix[k] & mask);

            if (verb) {
                printf("\nk = %d\n", k);
                printf("A = \n");
                binary_vector_space_print_binary_matrix_uint8_t(matrix, number_of_rows);
            }
        }

        bit = (uint8_t) ((uint8_t) (matrix[row] >> row) & 0x1u);
        is_systematic = is_systematic & bit;

        // if m[k][j] != 0 then m[k] = m[k] + m[r]
        // put 0 in column row and in the rows before row
        for (k = 0; k < row; k++) {
            mask = -( (uint8_t) (matrix[k] >> row) & 0x1u);
            mask = matrix[row] & mask;
            matrix[k] = matrix[k] ^ mask;
        }

        // put 0 in column row and in the rows after row
        for (k = row + 1; k < number_of_rows; k++) {
            mask = -( (uint8_t) (matrix[k] >> row) & 0x1u);
            mask = matrix[row] & mask;
            matrix[k] = matrix[k] ^ mask;

            if (verb) {
                printf("\nk = %d\n", k);
                printf("A = \n");
                binary_vector_space_print_binary_matrix_uint8_t(matrix, number_of_rows);
            }
        }
    }

    return is_systematic;
}

int16_t binary_vector_space_to_systematic_form(binary_field_element_t *matrix, uint16_t number_of_rows){
    // If the matrix cannot be reduced to systematic form, returns 0, 1 otherwise
    // algorithm adapted from ClassicMcEliece (Bernstein - McBits)

    uint16_t number_of_columns = BINARY_FIELD_DEGREE;
    uint16_t min_nrows_ncols; 

    uint16_t k;
    uint16_t row;
    binary_field_element_t mask;
    uint8_t is_systematic = 1;
    binary_field_element_t checking_value;

    uint8_t verb = 0;

    min_nrows_ncols = number_of_rows;

    if (verb) {
        printf("\nA = \n");
        binary_vector_space_print_binary_matrix(matrix, number_of_rows);
    }

    for (row = 0; row < number_of_rows; row++) {
        if (verb) { printf("\nrow = %d\n", row); }
        for (k = row + 1; k < number_of_rows; k++) {

            // if m[r][j] ^ m[k][j] != 0 then m[r] = m[r] + m[k]
            binary_field_add(&checking_value, &matrix[row], &matrix[k]);
            binary_field_compute_mask(&mask, &checking_value, row);
            binary_field_and(&mask, &matrix[k], &mask);
            binary_field_add(&matrix[row], &matrix[row], &mask);
//            binary_field_conditional_assignment(&matrix[row], &checking_value, &matrix[k], row);

            if (verb) {
                printf("\nk = %d\n", k);
                printf("A = \n");
                binary_vector_space_print_binary_matrix(matrix, number_of_rows);
            }
        }

        if (binary_field_ith_coefficient(&matrix[row], row) == 0) {
            if (verb) {printf("Error! The matrix is not systematic!");}
            is_systematic = 0;
        }

        // if m[k][j] != 0 then m[k] = m[k] + m[r]
        // put 0 in column row and in the rows before row
        for (k = 0; k < row; k++) {
//            binary_field_conditional_assignment(&matrix[k], &matrix[k], &matrix[row], row);
            binary_field_compute_mask(&mask, &matrix[k], row);
            binary_field_and(&mask, &matrix[row], &mask);
            binary_field_add(&matrix[k], &matrix[k], &mask);
        }

        // put 0 in column row and in the rows after row
        for (k = row + 1; k < number_of_rows; k++) {
            binary_field_compute_mask(&mask, &matrix[k], row);
            binary_field_and(&mask, &matrix[row], &mask);
            binary_field_add(&matrix[k], &matrix[k], &mask);

            if (verb) {
                printf("\nk = %d\n", k);
                printf("A = \n");
                binary_vector_space_print_binary_matrix(matrix, number_of_rows);
            }
        }
    }

    return is_systematic;
}

// Vectors of given Hamming weight

// compute the positions of the nonzero coordinates of a random vector of the given length and Hamming weight,
// using one 32-bit random word for each position.
// The number of random words and the sequence of operations do not depend on the random values:
// there is no rejection of the positions which are sampled twice.
int16_t binary_vector_space_fixed_weight_support(uint32_t *support, uint16_t weight, uint32_t length, const uint32_t *random_words) {
    uint32_t found, mask;

    // support[i] is sampled in the interval [i, length)
    for (uint16_t i = 0; i < weight; ++i) {
        // map the random word to [0, length - i) with a multiplication and a shift, instead of a modular reduction
        support[i] = i + (uint32_t) (((uint64_t) random_words[i] * (length - i)) >> 32u);
    }

    // from the last position to the first one:
    // if support[i] is equal to one of the following positions, replace it with i
    for (int32_t i = (int32_t) weight - 1; i >= 0; --i) {
        found = 0;
        for (uint16_t j = (uint16_t) (i + 1); j < weight; ++j)
            found |= (uint32_t) utils_are_equal_uint32_t(support[j], support[i]);
        mask = utils_mask_uint32_t(found);
        support[i] = (mask & (uint32_t) i) ^ (~mask & support[i]);
    }
    return SUCCESS;
}

// set to 1 the coordinates of the vector (of length bits, stored in an array of bytes) listed in the support.
// For each byte of the vector, the whole support is scanned: writing directly vector[support[i] / 8]
// would use secret values as memory addresses.
int16_t binary_vector_space_support_to_vector(uint8_t *vector, uint32_t length, const uint32_t *support, uint16_t weight) {
    uint8_t byte, mask;

    for (uint32_t i = 0; i < (length + 7u) / 8u; ++i) {
        byte = 0;
        for (uint16_t j = 0; j < weight; ++j) {
            // if the j-th position falls in the i-th byte then set the corresponding bit
            mask = (uint8_t) (0u - (uint8_t) utils_are_equal_uint32_t(support[j] >> 3u, i));
            byte |= (uint8_t) (mask & (uint8_t) (1u << (support[j] & 0x7u)));
        }
        vector[i] = byte;
    }
    return SUCCESS;
}

// return the Hamming weight of a vector of length bits, stored in an array of bytes
uint32_t binary_vector_space_hamming_weight(const uint8_t *vector, uint32_t length) {
    uint32_t weight = 0;
    uint8_t byte;

    for (uint32_t i = 0; i < (length + 7u) / 8u; ++i) {
        // sum the bits in pairs, then in groups of 4, then in groups of 8
        byte = vector[i];
        byte = (uint8_t) ((byte & 0x55u) + ((byte >> 1u) & 0x55u));
        byte = (uint8_t) ((byte & 0x33u) + ((byte >> 2u) & 0x33u));
        byte = (uint8_t) ((byte & 0x0Fu) + ((byte >> 4u) & 0x0Fu));
        weight += byte;
    }
    return weight;
}
