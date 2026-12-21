#include "exercises/algorithms/algorithms.h"
#include "src/utils/utils.h"

// Solution of the exercise A5. The subtraction is always computed; its borrow says which of the two values to keep.
uint64_t ex_mod_add61(uint64_t a, uint64_t b) {
    uint64_t sum = a + b;                           // < 2^62: no overflow
    uint64_t reduced = sum - EX_P61;                // wraps around when sum < p
    uint32_t borrow = (uint32_t) (reduced >> 63);   // 1 if sum < p
    uint64_t low = utils_mask_uint32_t(borrow);     // 0 or 0xFFFFFFFF, behind the value barrier
    uint64_t mask = low | (low << 32);
    return reduced ^ ((sum ^ reduced) & mask);      // sum if borrow, reduced otherwise
}
