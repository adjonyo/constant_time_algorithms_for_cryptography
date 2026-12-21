#include "reading.h"
#include "src/utils/utils.h"

// Row echelon form of a binary matrix of EX_ROWS rows and 16 columns (one uint16_t for each row,
// the leftmost column in the most significant bit). The matrix is a part of a private key.
void ex_matrix_row_echelon(uint16_t matrix[EX_ROWS]) {
    uint32_t pivot_row = 0;                         // number of pivots found so far
    for (int column = 0; column < 16; column++) {
        uint32_t column_bit = 15u - (uint32_t) column;
        // p = pivot_row, or EX_ROWS - 1 once every row has a pivot (nothing is left to do then)
        uint32_t p = pivot_row - (pivot_row >> 3);
        // index of the first row, at or below p, with a one in this column (p if there is none)
        uint32_t found = 0, index = p;
        for (uint32_t row = 0; row < EX_ROWS; row++) {
            uint32_t bit = ((uint32_t) matrix[row] >> column_bit) & 1u;
            uint32_t below = 1u ^ (uint32_t) utils_is_less_than_uint32_t(row, pivot_row);
            uint32_t take = bit & below & (1u ^ found);
            index = utils_select_uint32_t(row, index, take);
            found |= take;
        }
        // bring this row to the position of the pivot
        uint16_t t = matrix[index];
        matrix[index] = matrix[p];
        matrix[p] = t;
        // add the pivot row to the rows below it which have a one in this column
        for (uint32_t row = 0; row < EX_ROWS; row++) {
            uint32_t bit = ((uint32_t) matrix[row] >> column_bit) & 1u;
            uint32_t below = (uint32_t) utils_is_less_than_uint32_t(pivot_row, row);
            matrix[row] ^= (uint16_t) (matrix[p] & utils_mask_uint32_t(bit & below & found));
        }
        pivot_row += found;
    }
}
