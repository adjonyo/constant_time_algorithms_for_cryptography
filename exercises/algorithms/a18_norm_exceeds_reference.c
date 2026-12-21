#include "algorithms.h"

// NOT CONSTANT TIME: early exit at the first large coefficient; conditional expression on the sign of a coefficient.
uint8_t ex_norm_exceeds_not_constant_time(const int32_t z[EX_NORM_N], int32_t bound) {
    for (int i = 0; i < EX_NORM_N; i++) {
        int32_t absolute = z[i] < 0 ? -z[i] : z[i];
        if (absolute >= bound) {
            return 1;
        }
    }
    return 0;
}
