#include "exercises/algorithms/algorithms.h"
#include "src/utils/utils.h"

// Solution of the exercise A18. All the coefficients are read; the absolute value is computed with the mask
// of the sign, and the comparison is the sign bit of a subtraction. The results are accumulated with an OR.
uint8_t ex_norm_exceeds(const int32_t z[EX_NORM_N], int32_t bound) {
    uint32_t exceeds = 0;
    for (int i = 0; i < EX_NORM_N; i++) {
        uint32_t value = (uint32_t) z[i];
        uint32_t sign = utils_mask_uint32_t(value >> 31);   // all ones if z[i] < 0
        uint32_t absolute = (value ^ sign) - sign;          // < 2^20
        // absolute >= bound  <=>  (bound - 1) - absolute is negative
        exceeds |= ((uint32_t) bound - 1u - absolute) >> 31;
    }
    return (uint8_t) exceeds;
}
