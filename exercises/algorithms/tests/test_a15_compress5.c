// A15: the function against its reference and against the definition, for the q possible inputs
#include "test_common.h"
#include "../algorithms.h"

int main(void) {
    for (uint32_t x = 0; x < EX_Q7681; x++) {
        CHECK(ex_compress5((uint16_t) x) == ex_compress5_not_constant_time((uint16_t) x));
        // round(32 x / q) mod 32, with exact integer arithmetic: floor((64 x + q) / (2 q))
        CHECK(ex_compress5((uint16_t) x) == ((64 * x + EX_Q7681) / (2 * EX_Q7681)) % 32);
    }
    return test_result("test_a15_compress5");
}
