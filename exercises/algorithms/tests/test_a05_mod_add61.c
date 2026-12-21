// A5: the function against its reference, on the boundary values and on random values
#include "test_common.h"
#include "../algorithms.h"

static uint64_t random_element(void) {
    uint64_t x = ((uint64_t) test_random() << 32) | test_random();
    return (x & EX_P61) % EX_P61;
}

int main(void) {
    const uint64_t edge[] = {0, 1, 2, EX_P61 / 2, EX_P61 / 2 + 1, EX_P61 - 2, EX_P61 - 1, 1ull << 60, (1ull << 60) - 1, 0xFFFFFFFFull, 1ull << 32};
    const int edges = (int) (sizeof(edge) / sizeof(edge[0]));
    for (int i = 0; i < edges; i++) {
        for (int j = 0; j < edges; j++) {
            CHECK(ex_mod_add61(edge[i], edge[j]) == ex_mod_add61_not_constant_time(edge[i], edge[j]));
            CHECK(ex_mod_add61(edge[i], edge[j]) < EX_P61);
        }
    }
    CHECK(ex_mod_add61(EX_P61 - 1, 1) == 0);
    for (int t = 0; t < 1000000; t++) {
        uint64_t a = random_element(), b = random_element();
        if (t % 3 == 0) b = EX_P61 - a - (uint64_t) (t % 2);        // sums equal to p and to p - 1
        if (b >= EX_P61) b = 0;
        CHECK(ex_mod_add61(a, b) == ex_mod_add61_not_constant_time(a, b));
    }
    return test_result("test_a05_mod_add61");
}
