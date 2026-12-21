// Functional tests of the functions of the chapter "Reading code": they compute what their comment says.
// (Whether they are constant time is another question: no functional test can answer it.)
#include <stdio.h>
#include <string.h>
#include "../reading.h"
#include "../../common/toy.h"

static int failures = 0;
#define CHECK(condition) do { if (!(condition)) { printf("FAILED: %s (line %d)\n", #condition, __LINE__); failures++; } } while (0)

static uint32_t state = 0x12345678u;
static uint32_t next_random(void) {
    state ^= state << 13; state ^= state >> 17; state ^= state << 5;
    return state;
}
static void random_bytes(uint8_t *out, size_t len) {
    for (size_t i = 0; i < len; i++) out[i] = (uint8_t) next_random();
}

// reference: Gaussian elimination written the natural way
static void row_echelon_reference(uint16_t m[EX_ROWS]) {
    int pivot_row = 0;
    for (int column = 0; column < 16 && pivot_row < EX_ROWS; column++) {
        uint16_t bit = (uint16_t) (1u << (15 - column));
        int index = -1;
        for (int row = pivot_row; row < EX_ROWS; row++) {
            if (m[row] & bit) { index = row; break; }
        }
        if (index < 0) continue;
        uint16_t t = m[index]; m[index] = m[pivot_row]; m[pivot_row] = t;
        for (int row = pivot_row + 1; row < EX_ROWS; row++) {
            if (m[row] & bit) m[row] ^= m[pivot_row];
        }
        pivot_row++;
    }
}

int main(void) {
    // R1
    uint8_t pin[6] = {1, 2, 3, 4, 5, 6}, typed[6] = {1, 2, 3, 4, 5, 6};
    CHECK(ex_pin_check(pin, typed, 6) == 1);
    typed[5] = 7;
    CHECK(ex_pin_check(pin, typed, 6) == 0);
    // R4: the example of FIPS 197, {57} * {83} = {c1}
    CHECK(ex_gf256_multiply(0x57, 0x83) == 0xC1);
    CHECK(ex_gf256_multiply(0x57, 0x13) == 0xFE);
    for (int a = 0; a < 256; a++) CHECK(ex_gf256_multiply((uint8_t) a, 1) == a && ex_gf256_multiply((uint8_t) a, 0) == 0);
    // R2: a^254 is the inverse of a
    for (int a = 1; a < 256; a++) CHECK(ex_gf256_multiply(ex_gf256_pow((uint8_t) a, 254), (uint8_t) a) == 1);
    CHECK(ex_gf256_pow(3, 0) == 1 && ex_gf256_pow(3, 1) == 3);
    // R3: S(0) = C on both halves
    uint8_t block[EX_BLOCK_BYTES] = {0x00, 0x01, 0x10, 0xFF, 0, 0, 0, 0}, round_key[EX_BLOCK_BYTES] = {0};
    ex_sbox_layer(block, round_key);
    CHECK(block[0] == 0xCC && block[1] == 0xC5 && block[2] == 0x5C && block[3] == 0x22);
    // R5
    uint8_t k[32] = {0};
    CHECK(ex_scalar_is_valid(k) == 0);
    k[0] = 1; CHECK(ex_scalar_is_valid(k) == 0);
    k[0] = 2; CHECK(ex_scalar_is_valid(k) == 1);
    k[0] = 0; k[7] = 1; CHECK(ex_scalar_is_valid(k) == 1);
    k[31] = 0x80; CHECK(ex_scalar_is_valid(k) == 0);
    // R6: modulo 2^32 only the low word of k matters
    for (int i = 0; i < 1000; i++) {
        uint32_t scalar[8], g = next_random();
        for (int j = 0; j < 8; j++) scalar[j] = (j < i % 9) ? next_random() : 0;
        CHECK(ex_scalar_mul(scalar, g) == scalar[0] * g);
    }
    // R7: 0x50EF7F19 & 0x7FFFFFFF = 1357872921 -> 872921 (the example of RFC 4226)
    uint8_t truncated[4] = {0x50, 0xEF, 0x7F, 0x19}, digits[7] = {0};
    ex_otp_digits(digits, truncated);
    CHECK(memcmp(digits, "872921", 6) == 0);
    // R8: RC5-32/12/16, first test vector of the paper of Rivest (key and plaintext zero)
    // is not available without the key schedule: check instead that the encryption is a permutation of the block
    uint32_t s[2 * (EX_RC5_ROUNDS + 1)], b0[2] = {1, 2}, b1[2] = {1, 3};
    for (int i = 0; i < 2 * (EX_RC5_ROUNDS + 1); i++) s[i] = next_random();
    ex_rc5_encrypt(b0, s); ex_rc5_encrypt(b1, s);
    CHECK(b0[0] != b1[0] || b0[1] != b1[1]);
    // R9: EX_WEIGHT distinct positions below EX_LENGTH
    for (int t = 0; t < 200; t++) {
        uint8_t seed[16]; uint16_t positions[EX_WEIGHT];
        random_bytes(seed, 16);
        ex_fixed_weight_positions(positions, seed);
        for (int i = 0; i < EX_WEIGHT; i++) {
            CHECK(positions[i] < EX_LENGTH);
            for (int j = 0; j < i; j++) CHECK(positions[i] != positions[j]);
        }
    }
    // R10
    uint8_t key[16], msg[40], tag[16];
    random_bytes(key, 16); random_bytes(msg, 40);
    ex_toy_mac(tag, key, msg, 40);
    CHECK(ex_mac_verify(key, msg, 40, tag, 16) == 1);
    CHECK(ex_mac_verify(key, msg, 40, tag, 4) == 1);
    tag[3] ^= 1;
    CHECK(ex_mac_verify(key, msg, 40, tag, 16) == 0);
    // R11
    uint8_t enc_key[16], mac_key[16], plain[40], cipher[40], opened[40];
    random_bytes(enc_key, 16); random_bytes(mac_key, 16); random_bytes(plain, 40);
    ex_toy_stream(cipher, 40, enc_key);
    for (int i = 0; i < 40; i++) cipher[i] ^= plain[i];
    ex_toy_mac(tag, mac_key, cipher, 40);
    CHECK(ex_aead_open(opened, enc_key, mac_key, cipher, 40, tag) == 1 && memcmp(opened, plain, 40) == 0);
    tag[0] ^= 0x80;
    CHECK(ex_aead_open(opened, enc_key, mac_key, cipher, 40, tag) == 0);
    // R12: deterministic, and sensitive to the key, to the message and to its length
    uint32_t mac_words[2] = {next_random(), next_random()};
    uint32_t t0 = ex_mac_blocks(mac_words, msg, 30);
    CHECK(t0 == ex_mac_blocks(mac_words, msg, 30));
    CHECK(t0 != ex_mac_blocks(mac_words, msg, 29) && t0 != ex_mac_blocks(mac_words, msg, 32));
    msg[29] ^= 1; CHECK(t0 != ex_mac_blocks(mac_words, msg, 30)); msg[29] ^= 1;
    mac_words[1] ^= 1; CHECK(t0 != ex_mac_blocks(mac_words, msg, 30));
    // R13
    for (int t = 0; t < 200; t++) {
        uint8_t rho[16]; uint16_t a[EX_COEFFS];
        random_bytes(rho, 16);
        uint16_t count = ex_expand_public(a, rho);
        CHECK(count <= EX_COEFFS);
        for (int i = 0; i < count; i++) CHECK(a[i] < EX_Q);
    }
    // R14: leading zero bytes are removed
    uint8_t shared[32], derived[16], expected[16];
    random_bytes(shared, 32);
    shared[0] = 0; shared[1] = 0; shared[2] = 7;
    ex_kdf(derived, shared);
    ex_toy_hash(expected, shared + 2, 30);
    CHECK(memcmp(derived, expected, 16) == 0);
    // R15
    uint8_t sk[32], ct[32], m[32], shared_key[16], decapsulated[16];
    random_bytes(sk, 32); random_bytes(m, 15); m[15] = 0x80;
    for (int i = 0; i < 16; i++) { ct[i] = m[i] ^ sk[i]; m[16 + i] = ct[i]; }
    ex_toy_hash(ct + 16, m, 16);
    ex_toy_hash(shared_key, m, 32);
    CHECK(ex_toy_kem_decaps(decapsulated, sk, ct) == 0 && memcmp(decapsulated, shared_key, 16) == 0);
    ct[20] ^= 1; CHECK(ex_toy_kem_decaps(decapsulated, sk, ct) == -2); ct[20] ^= 1;
    ct[15] ^= 1; CHECK(ex_toy_kem_decaps(decapsulated, sk, ct) == -1);
    // R16: against the reference, on random matrices of all ranks
    for (int t = 0; t < 20000; t++) {
        uint16_t a[EX_ROWS], b[EX_ROWS];
        for (int i = 0; i < EX_ROWS; i++) {
            a[i] = (uint16_t) next_random();
            if (t % 3 == 1) a[i] &= 0x00FF;
            if (t % 3 == 2) a[i] = (uint16_t) (a[i % 3] ^ (i < 3 ? 0 : a[(i + 1) % 3]));
            b[i] = a[i];
        }
        ex_matrix_row_echelon(a);
        row_echelon_reference(b);
        CHECK(memcmp(a, b, sizeof(a)) == 0);
        if (failures) break;
    }
    // R17
    int32_t z[EX_N] = {0};
    CHECK(ex_norm_check(z, 1000) == 0);
    z[EX_N - 1] = -999; CHECK(ex_norm_check(z, 1000) == 0);
    z[EX_N - 1] = -1000; CHECK(ex_norm_check(z, 1000) == 1);
    z[EX_N - 1] = 0; z[3] = 1000; CHECK(ex_norm_check(z, 1000) == 1);
    // R18
    uint8_t message[32]; int16_t poly[256];
    random_bytes(message, 32);
    ex_message_to_poly(poly, message);
    for (int i = 0; i < 256; i++) CHECK(poly[i] == (((message[i / 8] >> (i % 8)) & 1) ? 1665 : 0));

    printf("test_reading: %s\n", failures ? "FAILED" : "passed");
    return failures != 0;
}
