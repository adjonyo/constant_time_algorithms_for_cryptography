// A25: the function against its reference: the 256 inputs made of zeros and ones (a network which sorts them
// sorts everything: the zero-one principle), random inputs, and inputs with repeated and extreme values
#include <string.h>
#include "test_common.h"
#include "../algorithms.h"

static void compare(const uint16_t values[8]) {
    uint16_t a[8], b[8];
    memcpy(a, values, sizeof(a)); memcpy(b, values, sizeof(b));
    ex_sort8(a);
    ex_sort8_not_constant_time(b);
    CHECK(memcmp(a, b, sizeof(a)) == 0);
    for (int i = 1; i < 8; i++) CHECK(a[i - 1] <= a[i]);
}

int main(void) {
    uint16_t v[8];
    for (int code = 0; code < 256; code++) {
        for (int i = 0; i < 8; i++) v[i] = (uint16_t) ((code >> i) & 1);
        compare(v);
    }
    for (int t = 0; t < 200000; t++) {
        for (int i = 0; i < 8; i++) {
            v[i] = (uint16_t) test_random();
            if (t % 3 == 1) v[i] &= 3;
            if (t % 3 == 2 && (v[i] & 1)) v[i] = (v[i] & 2) ? 0xFFFF : 0;
        }
        compare(v);
    }
    return test_result("test_a25_sort8");
}
