#include "algorithms.h"

// NOT CONSTANT TIME: insertion sort. The inner loop stops according to a comparison of secret values.
void ex_sort8_not_constant_time(uint16_t values[8]) {
    for (int i = 1; i < 8; i++) {
        uint16_t v = values[i];
        int j = i;
        while (j > 0 && values[j - 1] > v) {
            values[j] = values[j - 1];
            j--;
        }
        values[j] = v;
    }
}
