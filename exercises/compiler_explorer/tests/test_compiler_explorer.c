// Functional tests of the snippets of the series G: the variants of a function must return the same values.
#include <stdio.h>
#include <string.h>
#include "../compiler_explorer.h"

static int failures = 0;

static void check(int condition, const char *name) {
    if (!condition) {
        printf("FAILED: %s\n", name);
        failures++;
    }
}

static uint32_t next(uint32_t *state) {       // xorshift: test data only
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return *state;
}

int main(void) {
    uint32_t state = 0x12345678u;
    uint8_t a[16], b[16];
    int ok;

    // G1: the two comparisons agree, on equal tags and with a difference at each position
    ok = 1;
    for (uint32_t i = 0; i < 16; i++) {
        a[i] = (uint8_t) next(&state);
    }
    memcpy(b, a, 16);
    ok &= ex_g01_tags_equal(a, b, 16) == 1 && ex_g01_tags_equal_accumulate(a, b, 16) == 1;
    ok &= ex_g01_tags_equal(a, b, 0) == 1 && ex_g01_tags_equal_accumulate(a, b, 0) == 1;
    for (uint32_t i = 0; i < 16; i++) {
        for (uint32_t bit = 0; bit < 8; bit++) {
            b[i] ^= (uint8_t) (1u << bit);
            ok &= ex_g01_tags_equal(a, b, 16) == 0 && ex_g01_tags_equal_accumulate(a, b, 16) == 0;
            ok &= ex_g06_tags_differ(a, b) == 1;
            b[i] ^= (uint8_t) (1u << bit);
        }
    }
    ok &= ex_g06_tags_differ(a, b) == 0;
    check(ok, "G1/G6 tag comparisons");

    // G2: the table and the scan agree on all the inputs
    ok = 1;
    for (uint32_t s = 0; s < 256; s++) {
        for (uint32_t k = 0; k < 256; k++) {
            ok &= ex_g02_round((uint8_t) s, (uint8_t) k) == ex_g02_round_scan((uint8_t) s, (uint8_t) k);
        }
    }
    check(ok, "G2 round");

    // G3
    ok = ex_g03_otp(1234567890u) == 567890u && ex_g03_mod(1234567890u, 1000000u) == 567890u && ex_g03_otp(999999u) == 999999u;
    check(ok, "G3 digits");

    // G4: the four selections agree, the two comparisons agree
    ok = 1;
    for (uint32_t i = 0; i < 1000; i++) {
        uint32_t x = next(&state), y = next(&state);
        for (uint32_t bit = 0; bit < 2; bit++) {
            uint32_t expected = bit ? x : y;
            ok &= ex_g04_select_branch(bit, x, y) == expected && ex_g04_select_ternary(bit, x, y) == expected;
            ok &= ex_g04_select_mask(bit, x, y) == expected && ex_g04_select_multiply(bit, x, y) == expected;
        }
        ok &= ex_g04_less_than(x, y) == (uint32_t) (x < y) && ex_g04_less_than_mask(x, y) == (x < y ? 0xFFFFFFFFu : 0);
        ok &= ex_g04_less_than(x, x) == 0 && ex_g04_less_than_mask(x, x) == 0;
        // G5
        ok &= ex_g05_max(x, y) == (x > y ? x : y);
        int32_t v = (int32_t) (x >> 1) - (int32_t) (y >> 1);
        ok &= ex_g05_abs(v) == (v < 0 ? -v : v);
        uint32_t counter = x;
        ex_g05_conditional_add(&counter, y, 0);
        ok &= counter == x;
        ex_g05_conditional_add(&counter, y, 1);
        ok &= counter == x + y;
    }
    check(ok, "G4/G5 selections");

    // G6: the two derivations agree; the reduction
    ok = 1;
    {
        uint8_t key[32], nonce[32];
        for (uint32_t i = 0; i < 32; i++) {
            key[i] = (uint8_t) next(&state);
            nonce[i] = (uint8_t) next(&state);
        }
        ok &= ex_g06_derive(key, nonce) == ex_g06_derive_wiped(key, nonce);
        ok &= ex_g06_mod64(1000000000007ull, 1000003ull) == 1000000000007ull % 1000003ull;
    }
    check(ok, "G6 derivation");

    // G7: the two decodings agree, and give 0 or 1665
    ok = 1;
    {
        uint8_t msg[32];
        int16_t r1[256], r2[256];
        for (uint32_t i = 0; i < 32; i++) {
            msg[i] = (uint8_t) next(&state);
        }
        ex_g07_decode(r1, msg);
        ex_g07_decode_barrier(r2, msg);
        for (uint32_t i = 0; i < 256; i++) {
            int16_t expected = ((msg[i / 8] >> (i % 8)) & 1) ? 1665 : 0;
            ok &= r1[i] == expected && r2[i] == expected;
        }
    }
    check(ok, "G7 decoding");

    if (failures == 0) {
        printf("test_compiler_explorer: all tests passed\n");
    }
    return failures != 0;
}
