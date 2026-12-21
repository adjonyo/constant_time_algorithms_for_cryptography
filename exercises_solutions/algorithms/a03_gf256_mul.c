#include "exercises/algorithms/algorithms.h"
#include "src/utils/utils.h"

// Solution of the exercise A3. Each branch becomes a mask: r receives a or 0, and a receives its double,
// reduced or not. The masks are built behind the value barrier of the library.
uint8_t ex_gf256_mul(uint8_t a, uint8_t b) {
    uint32_t r = 0, x = a, y = b;
    for (int i = 0; i < 8; i++) {
        r ^= x & utils_mask_uint32_t(y & 1u);
        x = ((x << 1) & 0xFFu) ^ (0x1Bu & utils_mask_uint32_t((x >> 7) & 1u));
        y >>= 1;
    }
    return (uint8_t) r;
}
