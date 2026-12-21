#include "algorithms.h"

// NOT CONSTANT TIME: division of a secret numerator by the constant q.
uint8_t ex_compress5_not_constant_time(uint16_t x) {
    return (uint8_t) (((((uint32_t) x << 5) + EX_Q7681 / 2) / EX_Q7681) & 31u);
}
