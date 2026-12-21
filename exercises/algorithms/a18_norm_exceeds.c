#include "algorithms.h"

// Exercise A18: rewrite this function in constant time (z is secret, the bound is public).
uint8_t ex_norm_exceeds(const int32_t z[EX_NORM_N], int32_t bound) {
    return ex_norm_exceeds_not_constant_time(z, bound);
}
