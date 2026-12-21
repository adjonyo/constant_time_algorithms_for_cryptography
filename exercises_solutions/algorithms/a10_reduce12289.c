#include "exercises/algorithms/algorithms.h"
#include "src/utils/utils.h"

// floor(2^40 / q)
#define EX_BARRETT_MULTIPLIER 89471204ull
#define EX_BARRETT_SHIFT 40u

// Solution of the exercise A10 (Barrett reduction). The quotient is estimated with a multiplication and a shift;
// the estimate is the quotient or the quotient minus one, so that one conditional subtraction, done with a mask,
// gives the remainder. The test checks the function on all the inputs.
uint16_t ex_reduce12289(uint32_t x) {
    uint32_t quotient = (uint32_t) (((uint64_t) x * EX_BARRETT_MULTIPLIER) >> EX_BARRETT_SHIFT);
    uint32_t r = x - quotient * EX_Q12289;          // in [0, 2q)
    uint32_t reduced = r - EX_Q12289;               // wraps around when r < q
    uint32_t keep = utils_mask_uint32_t(reduced >> 31);
    return (uint16_t) (reduced ^ ((r ^ reduced) & keep));
}
