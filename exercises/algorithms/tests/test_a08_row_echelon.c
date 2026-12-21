// A8: the function against its reference, on all the matrices whose rows take four values, and on random matrices of all ranks
#include <string.h>
#include "test_common.h"
#include "../algorithms.h"

static void compare(const uint16_t matrix[EX_MATRIX_ROWS]) {
    uint16_t a[EX_MATRIX_ROWS], b[EX_MATRIX_ROWS];
    memcpy(a, matrix, sizeof(a));
    memcpy(b, matrix, sizeof(b));
    ex_row_echelon(a);
    ex_row_echelon_not_constant_time(b);
    CHECK(memcmp(a, b, sizeof(a)) == 0);
}

int main(void) {
    uint16_t m[EX_MATRIX_ROWS];
    const uint16_t rows[4] = {0x0000, 0x8001, 0x4002, 0xC001};
    for (uint32_t code = 0; code < 65536; code++) {
        for (int i = 0; i < EX_MATRIX_ROWS; i++) m[i] = rows[(code >> (2 * i)) & 3u];
        compare(m);
    }
    for (int t = 0; t < 200000; t++) {
        for (int i = 0; i < EX_MATRIX_ROWS; i++) {
            m[i] = (uint16_t) test_random();
            if (t % 4 == 1) m[i] &= 0x00FF;                         // no pivot in the first columns
            if (t % 4 == 2 && i >= 3) m[i] = (uint16_t) (m[i % 3] ^ m[(i + 1) % 3]);   // rank at most 3
            if (t % 4 == 3) m[i] &= (uint16_t) test_random() & (uint16_t) test_random();   // sparse
        }
        compare(m);
    }
    memset(m, 0, sizeof(m)); compare(m);
    memset(m, 0xFF, sizeof(m)); compare(m);
    return test_result("test_a08_row_echelon");
}
