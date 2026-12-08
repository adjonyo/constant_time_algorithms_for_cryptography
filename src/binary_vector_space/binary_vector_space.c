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

// Zassenhaus algorithm

// set a row of the matrix from a 32-bit word (only the BINARY_FIELD_DEGREE least significant bits are used)
static void binary_vector_space_row_from_word(binary_field_element_t *row, uint32_t word) {
    row->value[0] = (uint16_t) word;
    row->value[1] = (uint16_t) (word >> BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE) & BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD;
}

static uint32_t binary_vector_space_row_to_word(const binary_field_element_t *row) {
    return (uint32_t) row->value[0] | ((uint32_t) row->value[1] << BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE);
}

// Compute a basis of the sum and a basis of the intersection of the subspaces U and W of GF(2)^length,
// generated by the vectors u[0], ..., u[number_of_u - 1] and w[0], ..., w[number_of_w - 1].
// The block matrix
//     | u  u |
//     | w  0 |
// is reduced to row echelon form with the constant-time Gaussian elimination.
// In the reduced matrix, the rows with a nonzero left half are a basis of U + W,
// and the right halves of the rows with a zero left half are a basis of the intersection.
// All the rows are scanned, and each of them is assigned to one of the two bases with a mask:
// neither the dimensions of the two subspaces nor the positions of the vectors are used in a branch.
int16_t binary_vector_space_zassenhaus(uint16_t *sum_basis, uint16_t *intersection_basis,
                                       uint8_t *sum_dimension, uint8_t *intersection_dimension,
                                       const uint16_t *u, uint8_t number_of_u,
                                       const uint16_t *w, uint8_t number_of_w, uint8_t length) {
    uint16_t number_of_rows = (uint16_t) (number_of_u + number_of_w);
    binary_field_element_t matrix[number_of_rows];
    uint32_t vector_mask = (1u << length) - 1u;
    uint32_t row, left, right, left_is_zero, right_is_zero;
    uint8_t dimension_of_sum = 0, dimension_of_intersection = 0;

    // the lengths and the numbers of generators are public
    if (length == 0 || length > BINARY_VECTOR_SPACE_ZASSENHAUS_MAXIMAL_LENGTH || number_of_rows == 0)
        return FAILURE;

    // the left half of a row is in the least significant bits, which are eliminated first
    for (uint8_t i = 0; i < number_of_u; ++i)
        binary_vector_space_row_from_word(&matrix[i], (u[i] & vector_mask) | ((u[i] & vector_mask) << length));
    for (uint8_t i = 0; i < number_of_w; ++i)
        binary_vector_space_row_from_word(&matrix[number_of_u + i], w[i] & vector_mask);

    binary_vector_space_to_row_echelon_form(matrix, number_of_rows);

    for (uint16_t i = 0; i < number_of_rows; ++i) {
        row = binary_vector_space_row_to_word(&matrix[i]);
        left = row & vector_mask;
        right = (row >> length) & vector_mask;
        left_is_zero = (uint32_t) utils_is_zero_uint32_t(left);
        right_is_zero = (uint32_t) utils_is_zero_uint32_t(right);

        // the left half is either a vector of the basis of the sum, or zero
        sum_basis[i] = (uint16_t) left;
        dimension_of_sum = (uint8_t) (dimension_of_sum + (0x1u ^ left_is_zero));

        // the right half is kept only if the left half is zero
        intersection_basis[i] = (uint16_t) (right & utils_mask_uint32_t(left_is_zero));
        dimension_of_intersection = (uint8_t) (dimension_of_intersection + (left_is_zero & (0x1u ^ right_is_zero)));
    }
    *sum_dimension = dimension_of_sum;
    *intersection_dimension = dimension_of_intersection;

    // the reduced matrix contains secret vectors
    utils_secure_zero(matrix, (uint16_t) sizeof(matrix));
    return SUCCESS;
}

// Matrices of given rank

// return the rank of the matrix (the matrix is not modified)
int16_t binary_vector_space_rank(const binary_field_element_t *matrix, uint16_t number_of_rows) {
    binary_field_element_t copy[number_of_rows];
    int16_t rank;

    for (uint16_t i = 0; i < number_of_rows; ++i)
        binary_field_copy(&copy[i], &matrix[i]);
    rank = binary_vector_space_to_row_echelon_form(copy, number_of_rows);
    utils_secure_zero(copy, (uint16_t) sizeof(copy));
    return rank;
}

// matrix = a * b, where a has number_of_rows rows and number_of_rows_of_b columns,
// and b has number_of_rows_of_b rows.
// Row i of the product is the sum of the rows of b selected by the bits of row i of a:
// all the rows of b are read, and each of them is added or not with a mask.
int16_t binary_vector_space_matrix_mul(binary_field_element_t *matrix, const binary_field_element_t *a,
                                       uint16_t number_of_rows, const binary_field_element_t *b,
                                       uint8_t number_of_rows_of_b) {
    binary_field_element_t mask, tmp, result;

    for (uint16_t i = 0; i < number_of_rows; ++i) {
        binary_field_set_to_zero(&result);
        for (uint8_t j = 0; j < number_of_rows_of_b; ++j) {
            binary_field_set_mask(&mask, binary_field_ith_coefficient(&a[i], j));
            binary_field_and(&tmp, &b[j], &mask);
            binary_field_add(&result, &result, &tmp);
        }
        binary_field_copy(&matrix[i], &result);
    }
    return SUCCESS;
}

// generate a random matrix with number_of_rows rows, number_of_columns columns and the given rank,
// as the product of a matrix with rank columns and a matrix with rank rows, both of rank rank.
// The two factors are generated by rejection: the number of attempts is variable,
// but each attempt uses fresh randomness, and the only information which is used in a branch
// is the bit "the rank of the candidate is the expected one", computed in constant time.
// The random generator is NOT cryptographically secure.
int16_t binary_vector_space_random_matrix_of_rank_not_secure(binary_field_element_t *matrix, uint16_t number_of_rows,
                                                             uint8_t number_of_columns, uint8_t rank) {
    binary_field_element_t a[number_of_rows];
    binary_field_element_t b[rank + 1u];
    binary_field_element_t mask;
    uint32_t a_mask = (1u << rank) - 1u;
    uint32_t b_mask = (uint32_t) ((1ull << number_of_columns) - 1ull);

    // the parameters are public
    if (number_of_columns > BINARY_FIELD_DEGREE || rank > number_of_columns || rank > number_of_rows)
        return FAILURE;

    do {
        for (uint16_t i = 0; i < number_of_rows; ++i) {
            binary_field_random_element_not_secure(&a[i]);
            binary_vector_space_row_from_word(&mask, a_mask);
            binary_field_and(&a[i], &a[i], &mask);
        }
    } while (binary_vector_space_rank(a, number_of_rows) != rank);

    do {
        for (uint8_t i = 0; i < rank; ++i) {
            binary_field_random_element_not_secure(&b[i]);
            binary_vector_space_row_from_word(&mask, b_mask);
            binary_field_and(&b[i], &b[i], &mask);
        }
    } while (rank > 0 && binary_vector_space_rank(b, rank) != rank);

    binary_vector_space_matrix_mul(matrix, a, number_of_rows, b, rank);

    utils_secure_zero(a, (uint16_t) sizeof(a));
    utils_secure_zero(b, (uint16_t) sizeof(b));
    return SUCCESS;
}

// Variable-time counterparts

// Textbook Gaussian elimination on rows stored in 32-bit words, column 0 being the least significant bit.
// If reduced is not 0, the entries above the pivots are eliminated too. Return the rank.
// NOT CONSTANT TIME: the search of the pivot stops at the first row which has a 1 in the column,
// a column without pivot is skipped, two rows are swapped only if needed,
// and a row is added to another one only if the entry to eliminate is 1.
// The sequence of these decisions reveals the content of the matrix.
static int16_t binary_vector_space_eliminate_not_constant_time(uint32_t *rows, uint16_t number_of_rows,
                                                               uint8_t number_of_columns, uint8_t reduced) {
    uint16_t rank = 0;
    uint32_t tmp;

    for (uint8_t col = 0; col < number_of_columns && rank < number_of_rows; ++col) {
        uint16_t pivot = rank;

        while (pivot < number_of_rows && ((rows[pivot] >> col) & 0x1u) == 0)
            pivot++;
        if (pivot == number_of_rows)
            continue;
        if (pivot != rank) {
            tmp = rows[rank];
            rows[rank] = rows[pivot];
            rows[pivot] = tmp;
        }
        for (uint16_t i = reduced ? 0 : (uint16_t) (rank + 1); i < number_of_rows; ++i) {
            if (i != rank && ((rows[i] >> col) & 0x1u))
                rows[i] ^= rows[rank];
        }
        rank++;
    }
    return (int16_t) rank;
}

static int16_t binary_vector_space_eliminate_matrix_not_constant_time(binary_field_element_t *matrix,
                                                                      uint16_t number_of_rows, uint8_t reduced) {
    uint32_t rows[number_of_rows];
    int16_t rank;

    for (uint16_t i = 0; i < number_of_rows; ++i)
        rows[i] = binary_vector_space_row_to_word(&matrix[i]);
    rank = binary_vector_space_eliminate_not_constant_time(rows, number_of_rows, BINARY_FIELD_DEGREE, reduced);
    for (uint16_t i = 0; i < number_of_rows; ++i)
        binary_vector_space_row_from_word(&matrix[i], rows[i]);
    return rank;
}

// NOT CONSTANT TIME: see binary_vector_space_eliminate_not_constant_time.
// The row echelon form of a matrix is not unique: this function and its constant-time counterpart
// return the same rank and two matrices with the same row space, but not necessarily the same matrix.
int16_t binary_vector_space_to_row_echelon_form_not_constant_time(binary_field_element_t *matrix, uint16_t number_of_rows) {
    return binary_vector_space_eliminate_matrix_not_constant_time(matrix, number_of_rows, 0);
}

// NOT CONSTANT TIME: see binary_vector_space_eliminate_not_constant_time.
// The reduced row echelon form is unique: the output is the same as the one of the constant-time counterpart.
int16_t binary_vector_space_to_reduced_row_echelon_form_not_constant_time(binary_field_element_t *matrix, uint16_t number_of_rows) {
    return binary_vector_space_eliminate_matrix_not_constant_time(matrix, number_of_rows, 1);
}

// Return 1 if the matrix has been reduced to systematic form (pivots on the diagonal), 0 otherwise.
// NOT CONSTANT TIME: the search of a row with a 1 on the diagonal stops at the first one,
// the function returns as soon as a pivot is missing, and rows are added only where needed.
// When the matrix is not systematic, the content of the output differs from the one of the constant-time counterpart.
int16_t binary_vector_space_to_systematic_form_not_constant_time(binary_field_element_t *matrix, uint16_t number_of_rows) {
    uint32_t rows[number_of_rows];
    uint32_t tmp;
    int16_t is_systematic = 1;

    for (uint16_t i = 0; i < number_of_rows; ++i)
        rows[i] = binary_vector_space_row_to_word(&matrix[i]);
    for (uint16_t row = 0; row < number_of_rows && is_systematic; ++row) {
        uint16_t pivot = row;

        while (pivot < number_of_rows && ((rows[pivot] >> row) & 0x1u) == 0)
            pivot++;
        if (pivot == number_of_rows) {
            is_systematic = 0;
            break;
        }
        tmp = rows[row];
        rows[row] = rows[pivot];
        rows[pivot] = tmp;
        for (uint16_t k = 0; k < number_of_rows; ++k) {
            if (k != row && ((rows[k] >> row) & 0x1u))
                rows[k] ^= rows[row];
        }
    }
    for (uint16_t i = 0; i < number_of_rows; ++i)
        binary_vector_space_row_from_word(&matrix[i], rows[i]);
    return is_systematic;
}

// NOT CONSTANT TIME: see binary_vector_space_eliminate_not_constant_time.
int16_t binary_vector_space_rank_not_constant_time(const binary_field_element_t *matrix, uint16_t number_of_rows) {
    uint32_t rows[number_of_rows];

    for (uint16_t i = 0; i < number_of_rows; ++i)
        rows[i] = binary_vector_space_row_to_word(&matrix[i]);
    return binary_vector_space_eliminate_not_constant_time(rows, number_of_rows, BINARY_FIELD_DEGREE, 0);
}

// NOT CONSTANT TIME: branch on each entry of a; a row of b is read and added only where the entry is 1.
int16_t binary_vector_space_matrix_mul_not_constant_time(binary_field_element_t *matrix, const binary_field_element_t *a,
                                                         uint16_t number_of_rows, const binary_field_element_t *b,
                                                         uint8_t number_of_rows_of_b) {
    binary_field_element_t result;

    for (uint16_t i = 0; i < number_of_rows; ++i) {
        binary_field_set_to_zero(&result);
        for (uint8_t j = 0; j < number_of_rows_of_b; ++j) {
            if (binary_field_ith_coefficient(&a[i], j))
                binary_field_add(&result, &result, &b[j]);
        }
        binary_field_copy(&matrix[i], &result);
    }
    return SUCCESS;
}

// NOT CONSTANT TIME: the elimination is the variable-time one, and the two bases are written at the beginning
// of the output arrays, by loops whose bounds are the (secret) dimensions of the two subspaces.
// The vectors of the bases may differ from the ones of the constant-time counterpart; they generate the same subspaces.
int16_t binary_vector_space_zassenhaus_not_constant_time(uint16_t *sum_basis, uint16_t *intersection_basis,
                                                         uint8_t *sum_dimension, uint8_t *intersection_dimension,
                                                         const uint16_t *u, uint8_t number_of_u,
                                                         const uint16_t *w, uint8_t number_of_w, uint8_t length) {
    uint16_t number_of_rows = (uint16_t) (number_of_u + number_of_w);
    uint32_t rows[number_of_rows];
    uint32_t vector_mask = (1u << length) - 1u;
    uint8_t dimension_of_sum = 0, dimension_of_intersection = 0;
    int16_t rank;

    if (length == 0 || length > BINARY_VECTOR_SPACE_ZASSENHAUS_MAXIMAL_LENGTH || number_of_rows == 0)
        return FAILURE;
    for (uint8_t i = 0; i < number_of_u; ++i)
        rows[i] = (u[i] & vector_mask) | ((u[i] & vector_mask) << length);
    for (uint8_t i = 0; i < number_of_w; ++i)
        rows[number_of_u + i] = w[i] & vector_mask;

    rank = binary_vector_space_eliminate_not_constant_time(rows, number_of_rows, (uint8_t) (2 * length), 0);

    for (uint16_t i = 0; i < number_of_rows; ++i)
        sum_basis[i] = intersection_basis[i] = 0;
    for (int16_t i = 0; i < rank; ++i) {
        if (rows[i] & vector_mask)
            sum_basis[dimension_of_sum++] = (uint16_t) (rows[i] & vector_mask);
        else
            intersection_basis[dimension_of_intersection++] = (uint16_t) (rows[i] >> length);
    }
    *sum_dimension = dimension_of_sum;
    *intersection_dimension = dimension_of_intersection;
    return SUCCESS;
}

// Same algorithm as binary_vector_space_fixed_weight_support, written in the natural way.
// NOT CONSTANT TIME: the search of a repeated position stops at the first match, and the replacement is a branch.
// The execution time reveals whether two positions collide, and where.
int16_t binary_vector_space_fixed_weight_support_not_constant_time(uint32_t *support, uint16_t weight, uint32_t length, const uint32_t *random_words) {
    for (uint16_t i = 0; i < weight; ++i)
        support[i] = i + (uint32_t) (((uint64_t) random_words[i] * (length - i)) >> 32u);

    for (int32_t i = (int32_t) weight - 1; i >= 0; --i) {
        for (uint16_t j = (uint16_t) (i + 1); j < weight; ++j) {
            if (support[j] == support[i]) {
                support[i] = (uint32_t) i;
                break;
            }
        }
    }
    return SUCCESS;
}

// The historical way of sampling a vector of given weight: a position is sampled, and it is rejected if it has
// already been sampled.
// NOT CONSTANT TIME: the number of random words consumed, and hence the execution time, depends on the number
// of rejections. When the random words are derived from a secret (as in the decapsulation of HQC and BIKE,
// where they are derived from the decrypted message), this number is a function of the secret:
// this is the leak exploited by Guo et al., "Don't reject this", 2022.
// The remainder is also computed with a division, on a secret-derived value.
int16_t binary_vector_space_fixed_weight_support_by_rejection_not_constant_time(uint32_t *support, uint16_t weight, uint32_t length,
                                                                                const uint32_t *random_words,
                                                                                uint16_t number_of_random_words,
                                                                                uint16_t *number_of_random_words_used) {
    uint16_t count = 0, used = 0;

    while (count < weight) {
        uint32_t position;
        uint8_t already_present = 0;

        if (used == number_of_random_words) {
            *number_of_random_words_used = used;
            return FAILURE;
        }
        position = random_words[used++] % length;
        for (uint16_t j = 0; j < count; ++j) {
            if (support[j] == position) {
                already_present = 1;
                break;
            }
        }
        if (!already_present)
            support[count++] = position;
    }
    *number_of_random_words_used = used;
    return SUCCESS;
}

// NOT CONSTANT TIME: the secret positions are used as memory addresses and as amounts of a shift.
int16_t binary_vector_space_support_to_vector_not_constant_time(uint8_t *vector, uint32_t length, const uint32_t *support, uint16_t weight) {
    for (uint32_t i = 0; i < (length + 7u) / 8u; ++i)
        vector[i] = 0;
    for (uint16_t j = 0; j < weight; ++j)
        vector[support[j] / 8u] |= (uint8_t) (1u << (support[j] % 8u));
    return SUCCESS;
}

// NOT CONSTANT TIME: the inner loop clears the lowest bit which is set, until the byte is zero:
// its number of iterations is the weight of the byte.
uint32_t binary_vector_space_hamming_weight_not_constant_time(const uint8_t *vector, uint32_t length) {
    uint32_t weight = 0;
    uint8_t byte;

    for (uint32_t i = 0; i < (length + 7u) / 8u; ++i) {
        byte = vector[i];
        while (byte) {
            byte &= (uint8_t) (byte - 1u);
            weight++;
        }
    }
    return weight;
}
