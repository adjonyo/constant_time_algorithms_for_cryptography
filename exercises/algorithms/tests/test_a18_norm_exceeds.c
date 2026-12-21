// A18: the function against its reference: one large coefficient at each position, of each sign, around the bound
#include <string.h>
#include "test_common.h"
#include "../algorithms.h"

int main(void) {
    int32_t z[EX_NORM_N];
    const int32_t bounds[] = {1, 2, 1000, 131072, (1 << 20) - 1, 1 << 20};
    for (unsigned int b = 0; b < sizeof(bounds) / sizeof(bounds[0]); b++) {
        int32_t bound = bounds[b];
        memset(z, 0, sizeof(z));
        CHECK(ex_norm_exceeds(z, bound) == 0);
        for (int position = 0; position < EX_NORM_N; position++) {
            for (int32_t delta = -2; delta <= 1; delta++) {
                for (int sign = -1; sign <= 1; sign += 2) {
                    int32_t value = bound + delta;
                    if (value < 0 || value >= (1 << 20)) continue;
                    memset(z, 0, sizeof(z));
                    z[position] = sign * value;
                    CHECK(ex_norm_exceeds(z, bound) == ex_norm_exceeds_not_constant_time(z, bound));
                    CHECK(ex_norm_exceeds(z, bound) == (value >= bound));
                }
            }
        }
        for (int t = 0; t < 20000; t++) {
            for (int i = 0; i < EX_NORM_N; i++) z[i] = (int32_t) (test_random() % (uint32_t) (2 * bound + 1)) - bound;
            if (t % 2) for (int i = 0; i < EX_NORM_N; i++) z[i] /= 2;
            CHECK(ex_norm_exceeds(z, bound) == ex_norm_exceeds_not_constant_time(z, bound));
        }
    }
    return test_result("test_a18_norm_exceeds");
}
