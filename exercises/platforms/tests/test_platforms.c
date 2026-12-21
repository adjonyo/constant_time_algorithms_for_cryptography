// Functional tests of the snippets of the series P.
#include <stdio.h>
#include "../platforms.h"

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
    uint32_t state = 0x9E3779B9u;
    int ok;

    // P1: the two compressions agree on all the coefficients, and with the definition
    ok = 1;
    for (uint32_t x = 0; x < 3329; x++) {
        uint8_t expected = (uint8_t) (((2 * 16 * x + 3329) / (2 * 3329)) & 15);     // round(16 x / q) mod 16
        ok &= ex_p01_compress((uint16_t) x) == expected && ex_p01_compress_mul((uint16_t) x) == expected;
    }
    check(ok, "P1 compression");

    // P2, P3
    ok = ex_p02_reduce(0xFFFFFFFFFFFFFFFFull) == (uint32_t) (0xFFFFFFFFFFFFFFFFull % 8380417u);
    ok &= ex_p02_quotient(1000000000007ull, 1000003ull) == 1000000000007ull / 1000003ull;
    ok &= ex_p03_mul_wide(0xFFFFFFFFu, 0xFFFFFFFFu) == 0xFFFFFFFE00000001ull;
    ok &= ex_p03_mul_low(0x10001u, 0x10001u) == 0x00020001u;
    ok &= ex_p03_mul_64(0x100000001ull, 0x100000001ull) == 0x0000000200000001ull;
    check(ok, "P2/P3 division and multiplication");

    // P4
    ok = 1;
    for (uint32_t i = 0; i < 1000; i++) {
        uint32_t x = next(&state), y = next(&state);
        ok &= ex_p04_select_ternary(1, x, y) == x && ex_p04_select_ternary(0, x, y) == y;
        ok &= ex_p04_select_mask(1, x, y) == x && ex_p04_select_mask(0, x, y) == y;
        uint32_t q = (y >> 2) | 1, v = (x >> 1) % (2 * q);
        ok &= ex_p04_reduce_once(v, q) == v % q;
    }
    check(ok, "P4 selections");

    // P5: each coefficient is 0 or (q + 1) / 2
    ok = 1;
    {
        uint8_t msg[32];
        int16_t r[256];
        for (uint32_t i = 0; i < 32; i++) {
            msg[i] = (uint8_t) next(&state);
        }
        msg[0] = 0x00;
        msg[1] = 0xFF;
        ex_p05_from_message(r, msg);
        for (uint32_t i = 0; i < 256; i++) {
            ok &= r[i] == (((msg[i / 8] >> (i % 8)) & 1) ? 1665 : 0);
        }
    }
    check(ok, "P5 message decoding");

    // P6: (a - b) + b = a modulo p, on the limit cases and on random values below p
    ok = 1;
    {
        const ex_p06_element_t p = {{0xffffffffu, 0xffffffffu, 0xffffffffu, 0, 0, 0, 1, 0xffffffffu}};
        const ex_p06_element_t zero = {{0}}, one = {{1}};
        ex_p06_element_t p_minus_one = p, a, b, c, d, e;
        p_minus_one.value[0] -= 1;
        // 0 - 1 = p - 1, and (p - 1) - (p - 1) = 0
        ex_p06_sub_mod(&c, &zero, &one);
        for (uint32_t i = 0; i < 8; i++) {
            ok &= c.value[i] == p_minus_one.value[i];
        }
        ex_p06_sub_mod(&c, &p_minus_one, &p_minus_one);
        for (uint32_t i = 0; i < 8; i++) {
            ok &= c.value[i] == 0;
        }
        for (uint32_t n = 0; n < 1000; n++) {
            for (uint32_t i = 0; i < 8; i++) {
                a.value[i] = next(&state);
                b.value[i] = next(&state);
            }
            a.value[7] >>= 1;       // below 2^255, hence below p
            b.value[7] >>= 1;
            ex_p06_sub_mod(&c, &a, &b);         // c = a - b
            ex_p06_sub_mod(&d, &zero, &b);      // d = -b
            ex_p06_sub_mod(&e, &c, &d);         // e = c + b = a
            for (uint32_t i = 0; i < 8; i++) {
                ok &= e.value[i] == a.value[i];
            }
            // the result is below p: subtracting p borrows
            ok &= ex_p06_sub_words(&e, &c, &p) == 1;
        }
    }
    check(ok, "P6 subtraction modulo p");

    // P7: the three shifts agree for all the amounts
    ok = 1;
    for (uint32_t s = 0; s < 32; s++) {
        uint32_t x = next(&state);
        ok &= ex_p07_shift_left(x, s) == x << s;
        ok &= ex_p07_shift_left_fixed(x, s) == x << s;
        ok &= ex_p07_rotate_left(x, s) == (s == 0 ? x : (x << s) | (x >> (32 - s)));
    }
    check(ok, "P7 shifts");

    // P8: on the architectures without the bit, the functions return 0 (they are not called on AArch64 here,
    // where the instruction traps on a processor without FEAT_DIT)
#if !defined(__aarch64__)
    check(ex_p08_dit_is_set() == 0 && ex_p08_dit_enable() == 0, "P8 data-independent timing");
#endif

    if (failures == 0) {
        printf("test_platforms: all tests passed\n");
    }
    return failures != 0;
}
