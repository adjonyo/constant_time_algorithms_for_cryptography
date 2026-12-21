#include "algorithms.h"

// Exercise A3: rewrite this function in constant time (a and b are secret).
uint8_t ex_gf256_mul(uint8_t a, uint8_t b) {
    return ex_gf256_mul_not_constant_time(a, b);
}
