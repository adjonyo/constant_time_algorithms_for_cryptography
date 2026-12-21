#include "algorithms.h"

// Exercise A1: rewrite this function in constant time (a and b are secret, len is public).
int8_t ex_bytes_compare(const uint8_t *a, const uint8_t *b, uint16_t len) {
    return ex_bytes_compare_not_constant_time(a, b, len);
}
