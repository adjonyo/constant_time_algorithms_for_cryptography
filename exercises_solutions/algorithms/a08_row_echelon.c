#include "exercises/algorithms/algorithms.h"
#include "src/utils/utils.h"

// Solution of the exercise A8. No row is read or written at an index which depends on the matrix:
// the candidate row and the row at the position of the pivot are read by scanning all the rows with masks,
// and all the rows are rewritten. The loops run over all the columns and all the rows.
void ex_row_echelon(uint16_t matrix[EX_MATRIX_ROWS]) {
    uint32_t pivot_row = 0;                         // number of pivots found so far (secret)
    for (int column = 0; column < 16; column++) {
        uint32_t column_bit = 15u - (uint32_t) column;
        uint32_t found = 0;                         // 1 once a row with a one in this column has been taken
        uint32_t taken_mask[EX_MATRIX_ROWS];        // all ones for the row which is taken
        uint32_t pivot_value = 0;                   // the row which is taken
        uint32_t old_value = 0;                     // the row which is at the position of the pivot

        for (uint32_t row = 0; row < EX_MATRIX_ROWS; row++) {
            uint32_t value = matrix[row];
            uint32_t bit = (value >> column_bit) & 1u;
            uint32_t below = 1u ^ (uint32_t) utils_is_less_than_uint32_t(row, pivot_row);
            uint32_t take = bit & below & (1u ^ found);
            taken_mask[row] = utils_mask_uint32_t(take);
            pivot_value |= value & taken_mask[row];
            old_value |= value & utils_mask_uint32_t((uint32_t) utils_are_equal_uint32_t(row, pivot_row));
            found |= take;
        }
        uint32_t found_mask = utils_mask_uint32_t(found);
        for (uint32_t row = 0; row < EX_MATRIX_ROWS; row++) {
            uint32_t value = matrix[row];
            // the swap: the taken row receives the old row of the pivot, then the position of the pivot receives the taken row
            value ^= (value ^ old_value) & taken_mask[row];
            uint32_t at_pivot = utils_mask_uint32_t((uint32_t) utils_are_equal_uint32_t(row, pivot_row)) & found_mask;
            value ^= (value ^ pivot_value) & at_pivot;
            // the elimination: the pivot row is added to the rows below it which have a one in this column
            uint32_t bit = (value >> column_bit) & 1u;
            uint32_t below = (uint32_t) utils_is_less_than_uint32_t(pivot_row, row);
            value ^= pivot_value & utils_mask_uint32_t(bit & below) & found_mask;
            matrix[row] = (uint16_t) value;
        }
        pivot_row += found;
    }
}
