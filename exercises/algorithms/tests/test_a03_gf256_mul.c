// A3: the function against its reference on the 65536 pairs of inputs
#include "test_common.h"
#include "../algorithms.h"

int main(void) {
    CHECK(ex_gf256_mul(0x57, 0x83) == 0xC1);        // the example of FIPS 197
    for (int a = 0; a < 256; a++) {
        for (int b = 0; b < 256; b++) {
            CHECK(ex_gf256_mul((uint8_t) a, (uint8_t) b) == ex_gf256_mul_not_constant_time((uint8_t) a, (uint8_t) b));
        }
    }
    return test_result("test_a03_gf256_mul");
}
