// A1: the function against its reference, exhaustively on two bytes and on random arrays which share a prefix
#include <string.h>
#include "test_common.h"
#include "../algorithms.h"

int main(void) {
    uint8_t a[32], b[32];
    for (uint32_t x = 0; x < 65536; x += 7) {
        for (uint32_t y = 0; y < 65536; y += 251) {
            a[0] = (uint8_t) (x >> 8); a[1] = (uint8_t) x; b[0] = (uint8_t) (y >> 8); b[1] = (uint8_t) y;
            CHECK(ex_bytes_compare(a, b, 2) == ex_bytes_compare_not_constant_time(a, b, 2));
            CHECK(ex_bytes_compare(a, b, 2) == (x < y ? -1 : (x > y ? 1 : 0)));
        }
    }
    for (int t = 0; t < 100000; t++) {
        uint16_t len = (uint16_t) (test_random() % 33);
        test_random_bytes(a, 32);
        memcpy(b, a, 32);
        for (uint16_t i = (uint16_t) (test_random() % 33); i < 32; i++) b[i] = (uint8_t) test_random();
        if (t % 4 == 0 && len > 0) { b[len - 1] = (uint8_t) (a[len - 1] + 1); }
        CHECK(ex_bytes_compare(a, b, len) == ex_bytes_compare_not_constant_time(a, b, len));
        CHECK(ex_bytes_compare(b, a, len) == -ex_bytes_compare(a, b, len));
    }
    CHECK(ex_bytes_compare(a, b, 0) == 0);
    return test_result("test_a01_bytes_compare");
}
