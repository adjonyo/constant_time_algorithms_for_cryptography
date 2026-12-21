#include "exercises/algorithms/algorithms.h"
#include "src/utils/utils.h"

// values[i] <= values[j] after the call: the two values are exchanged with a mask when they are not in order
static void compare_exchange(uint16_t values[8], int i, int j) {
    uint32_t a = values[i], b = values[j];
    uint32_t swap = utils_mask_uint32_t((b - a) >> 31);     // all ones if b < a
    uint32_t difference = (a ^ b) & swap;
    values[i] = (uint16_t) (a ^ difference);
    values[j] = (uint16_t) (b ^ difference);
}

// Solution of the exercise A25: a sorting network. The sequence of the comparisons is fixed
// (odd-even transposition sort: 8 rounds, 28 comparators); only the exchanges depend on the values.
void ex_sort8(uint16_t values[8]) {
    for (int round = 0; round < 8; round++) {
        for (int i = round & 1; i + 1 < 8; i += 2) {
            compare_exchange(values, i, i + 1);
        }
    }
}
