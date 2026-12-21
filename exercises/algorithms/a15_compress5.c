#include "algorithms.h"

// Exercise A15: rewrite this function without the operators / and % (x is secret, x in [0, q)).
uint8_t ex_compress5(uint16_t x) {
    return ex_compress5_not_constant_time(x);
}
