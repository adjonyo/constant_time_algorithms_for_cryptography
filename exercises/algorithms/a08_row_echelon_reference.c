#include "algorithms.h"

// NOT CONSTANT TIME: textbook Gaussian elimination. The search of the pivot stops at the first row which has one,
// the rows are swapped and added according to the entries of the matrix, and the loop ends when the rank is reached.
void ex_row_echelon_not_constant_time(uint16_t matrix[EX_MATRIX_ROWS]) {
    int pivot_row = 0;
    for (int column = 0; column < 16 && pivot_row < EX_MATRIX_ROWS; column++) {
        uint16_t bit = (uint16_t) (1u << (15 - column));
        int index = -1;
        for (int row = pivot_row; row < EX_MATRIX_ROWS; row++) {
            if (matrix[row] & bit) {
                index = row;
                break;
            }
        }
        if (index < 0) {
            continue;
        }
        uint16_t t = matrix[index];
        matrix[index] = matrix[pivot_row];
        matrix[pivot_row] = t;
        for (int row = pivot_row + 1; row < EX_MATRIX_ROWS; row++) {
            if (matrix[row] & bit) {
                matrix[row] ^= matrix[pivot_row];
            }
        }
        pivot_row++;
    }
}
