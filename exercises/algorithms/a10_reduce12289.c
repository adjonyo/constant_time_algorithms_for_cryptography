#include "algorithms.h"

// Exercise A10: rewrite this function without the operators / and % (x is secret, x < 2^28).
uint16_t ex_reduce12289(uint32_t x) {
    return ex_reduce12289_not_constant_time(x);
}
