#include "algorithms.h"

// NOT CONSTANT TIME: the subtraction of p is executed only if needed.
uint64_t ex_mod_add61_not_constant_time(uint64_t a, uint64_t b) {
    uint64_t sum = a + b;
    if (sum >= EX_P61) {
        sum -= EX_P61;
    }
    return sum;
}
