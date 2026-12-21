// A10: the function against its reference: all the values below 2^24, the neighbours of all the multiples of q
// below 2^28, and one value out of 97 in between
#include "test_common.h"
#include "../algorithms.h"

int main(void) {
    for (uint32_t x = 0; x < (1u << 24); x++) {
        CHECK(ex_reduce12289(x) == ex_reduce12289_not_constant_time(x));
    }
    for (uint32_t multiple = EX_Q12289; multiple < (1u << 28); multiple += EX_Q12289) {
        for (uint32_t x = multiple - 2; x <= multiple + 2 && x < (1u << 28); x++) {
            CHECK(ex_reduce12289(x) == ex_reduce12289_not_constant_time(x));
        }
    }
    for (uint32_t x = 1u << 24; x < (1u << 28); x += 97) {
        CHECK(ex_reduce12289(x) == ex_reduce12289_not_constant_time(x));
    }
    CHECK(ex_reduce12289((1u << 28) - 1) == ((1u << 28) - 1) % EX_Q12289);
    return test_result("test_a10_reduce12289");
}
