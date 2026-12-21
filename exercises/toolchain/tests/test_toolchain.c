// Functional tests of the functions of the chapter "The toolchain"
#include <string.h>
#include "../../algorithms/tests/test_common.h"
#include "../toolchain.h"
#include "../../common/toy.h"

int main(void) {
    // T5: a signature is accepted, its coefficients are below the bound, and z - challenge * s is a valid mask
    int attempts_total = 0;
    for (int t = 0; t < 2000; t++) {
        int8_t s[EX_SIGN_N]; uint8_t seed[16]; int32_t z[EX_SIGN_N];
        test_random_bytes(seed, 16);
        for (int i = 0; i < EX_SIGN_N; i++) s[i] = (int8_t) test_random();
        uint8_t attempts = ex_sign_with_aborts(z, s, seed, 1);
        CHECK(attempts != 0);
        attempts_total += attempts;
        for (int i = 0; i < EX_SIGN_N; i++) {
            CHECK(z[i] > -EX_SIGN_BOUND && z[i] < EX_SIGN_BOUND);
            CHECK(z[i] - s[i] >= -1024 && z[i] - s[i] < 1024);
        }
    }
    CHECK(attempts_total > 2000);                   // some attempts are rejected
    // T7
    uint8_t key[16], out[16], expected[16];
    test_random_bytes(key, 16);
    ex_toy_hash(expected, key, 16); ex_toy_hash(expected, expected, 16); ex_toy_hash(expected, expected, 16);
    ex_iterated_hash(out, key, 3);
    CHECK(memcmp(out, expected, 16) == 0);
    ex_iterated_hash(out, key, 0);
    CHECK(memcmp(out, key, 16) == 0);
    // T10
    memset(key, 0, 16); CHECK(ex_lookup_then_branch(key) == 0);
    memset(key, 0x17, 16); CHECK(ex_lookup_then_branch(key) == 16);
    key[3] = 0x33; CHECK(ex_lookup_then_branch(key) == 15);
    // T11
    uint8_t a[40], b[40];
    for (uint16_t len = 0; len <= 40; len++) {
        test_random_bytes(a, 40); memcpy(b, a, 40);
        CHECK(ex_tag_equal(a, b, len) == 1);
        if (len > 0) { b[test_random() % len] ^= 0x40; CHECK(ex_tag_equal(a, b, len) == 0); }
    }
    // T12, on a full block only: with a shorter record the function reads bytes which were never written
    // (this is the subject of the exercise)
    memset(a, 0, 16); a[2] = 1; a[15] = 9;
    CHECK(ex_count_nonzero(a, 16) == 2);
    return test_result("test_toolchain");
}
