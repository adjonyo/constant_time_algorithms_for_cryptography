#include "algorithms.h"

// Exercise A5: rewrite this function in constant time (a and b are secret, both in [0, p)).
uint64_t ex_mod_add61(uint64_t a, uint64_t b) {
    return ex_mod_add61_not_constant_time(a, b);
}
