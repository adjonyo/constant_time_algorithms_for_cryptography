#include "reading.h"

// Rejection test of a signature with aborts: returns 1 when a coefficient of the candidate z
// has an absolute value which reaches the bound (the attempt is then rejected), 0 otherwise.
// The coefficients are in (-2^20, 2^20); the bound is a parameter of the scheme.
uint8_t ex_norm_check(const int32_t z[EX_N], int32_t bound) {
    for (int i = 0; i < EX_N; i++) {
        int32_t absolute = z[i] < 0 ? -z[i] : z[i];
        if (absolute >= bound) {
            return 1;
        }
    }
    return 0;
}
