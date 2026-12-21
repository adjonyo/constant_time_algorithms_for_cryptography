#include "algorithms.h"

// NOT CONSTANT TIME: the loop stops at the first byte which differs, and branches on the order of the two bytes.
int8_t ex_bytes_compare_not_constant_time(const uint8_t *a, const uint8_t *b, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        if (a[i] < b[i]) {
            return -1;
        }
        if (a[i] > b[i]) {
            return 1;
        }
    }
    return 0;
}
