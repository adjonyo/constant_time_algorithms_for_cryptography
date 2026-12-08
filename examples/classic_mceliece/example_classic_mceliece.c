#include <stdio.h>
#include <string.h>
#include "../../main/constants.h"
#include "example_classic_mceliece.h"

// the key pair is generated once, and used by the two last examples
static uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE];
static uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE];
static uint8_t key_pair_is_generated = 0;

// The library has no random generator: the seed is a constant here. A real seed must be 32 secret random bytes.
static void generate_key_pair() {
    uint8_t seed[CLASSIC_MCELIECE_SEED_BYTE_SIZE];

    if (!key_pair_is_generated) {
        for (uint8_t i = 0; i < CLASSIC_MCELIECE_SEED_BYTE_SIZE; ++i)
            seed[i] = i;
        classic_mceliece_keygen(public_key, secret_key, seed);
        key_pair_is_generated = 1;
    }
}

// fill the random bytes of an attempt of FixedWeight with constants which depend on the number of the attempt
static void fill_random_bytes(uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE], uint8_t attempt) {
    for (uint16_t i = 0; i < CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE; ++i)
        random_bytes[i] = (uint8_t) ((i * i + 7u * i + 1u) * (2u * attempt + 3u) >> 3u);
}

static void print_bytes(const char *name, const uint8_t *bytes, uint16_t len) {
    printf("%s", name);
    for (uint16_t i = 0; i < len; ++i)
        printf("%02x", bytes[i]);
    printf("\n");
}

int8_t example_classic_mceliece_gf_arithmetic() {
    const classic_mceliece_gf_t a = 0x9A7, b = 0x02B;
    classic_mceliece_gf_t inverse = classic_mceliece_gf_inverse(a);

    printf("\nGF(2^12) = GF(2)[z] / (z^12 + z^3 + 1)\n");
    printf("a = 0x%03x, b = 0x%03x\n", a, b);
    printf("a + b  = 0x%03x\n", a ^ b);
    printf("a * b  = 0x%03x\n", classic_mceliece_gf_multiply(a, b));
    printf("a^2    = 0x%03x\n", classic_mceliece_gf_square(a));
    printf("a^(-1) = 0x%03x, a * a^(-1) = 0x%03x\n", inverse, classic_mceliece_gf_multiply(a, inverse));
    return EXAMPLE_SUCCESS;
}

// a permutation is sorted, which gives its inverse, and it is written as control bits of a Benes network
int8_t example_classic_mceliece_sort() {
    static uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE];
    uint64_t pairs[16];
    uint16_t pi[CLASSIC_MCELIECE_Q], values[CLASSIC_MCELIECE_Q];
    uint16_t ones = 0;
    int8_t status = EXAMPLE_SUCCESS;

    // pi[i] = 5 i + 3 mod 16
    printf("\npi           = ");
    for (uint16_t i = 0; i < 16; ++i) {
        pairs[i] = ((uint64_t) ((5u * i + 3u) % 16u) << 16u) | i;
        printf("%2d ", (int) (pairs[i] >> 16u));
    }
    // sorting the pairs (pi[i], i) with the sorting network gives the pairs (j, inverse of pi at j)
    classic_mceliece_sort(pairs, 16);
    printf("\ninverse of pi = ");
    for (uint16_t i = 0; i < 16; ++i)
        printf("%2d ", (int) (pairs[i] & 0xFFFFu));
    printf("\n");

    // pi[i] = 5 i + 3 mod 4096
    for (uint16_t i = 0; i < CLASSIC_MCELIECE_Q; ++i) {
        pi[i] = (uint16_t) ((5u * i + 3u) % CLASSIC_MCELIECE_Q);
        values[i] = i;
    }
    classic_mceliece_control_bits(control_bits, pi);
    classic_mceliece_apply_control_bits(values, control_bits);
    for (uint16_t i = 0; i < CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE; ++i)
        for (uint8_t j = 0; j < 8; ++j)
            ones += (control_bits[i] >> j) & 0x1u;
    printf("i -> 5 i + 3 mod 4096: %d control bits, %d of them are 1\n", (int) (8 * CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE), ones);
    printf("the Benes network maps (0, 1, 2, 3, ...) to (%d, %d, %d, %d, ...)\n", values[0], values[1], values[2], values[3]);
    if (memcmp(values, pi, sizeof(pi)) != 0)
        status = EXAMPLE_FAILURE;
    return status;
}

int8_t example_classic_mceliece_fixed_weight() {
    uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE];
    uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE];
    uint8_t attempt = 0;
    uint16_t weight = 0;

    printf("\n");
    // rejection sampling: each attempt uses new random bytes
    fill_random_bytes(random_bytes, attempt);
    while (classic_mceliece_fixed_weight(e, random_bytes) == FAILURE) {
        printf("attempt %d: rejected\n", attempt);
        attempt++;
        if (attempt == 50)
            return EXAMPLE_FAILURE;
        fill_random_bytes(random_bytes, attempt);
    }
    printf("attempt %d: accepted\npositions of the errors: ", attempt);
    for (uint16_t i = 0; i < CLASSIC_MCELIECE_N; ++i) {
        if ((e[i / 8] >> (i % 8)) & 0x1u) {
            printf("%d ", i);
            weight++;
        }
    }
    printf("\nweight = %d\n", weight);
    return weight == CLASSIC_MCELIECE_T ? EXAMPLE_SUCCESS : EXAMPLE_FAILURE;
}

int8_t example_classic_mceliece_kem() {
    uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE];
    uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];
    uint8_t shared_secret_sender[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE];
    uint8_t shared_secret_receiver[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE];
    uint8_t attempt = 0;

    generate_key_pair();
    printf("\npublic key: %d bytes, secret key: %d bytes, ciphertext: %d bytes\n", (int) CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE,
           (int) CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE, (int) CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE);
    print_bytes("public key (first bytes)  = ", public_key, 32);
    print_bytes("Goppa polynomial (first)  = ", secret_key + CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET, 32);

    // the sender tries again, with new random bytes, when the encapsulation rejects them
    fill_random_bytes(random_bytes, attempt);
    while (classic_mceliece_encapsulate(ciphertext, shared_secret_sender, public_key, random_bytes) == FAILURE) {
        attempt++;
        if (attempt == 50)
            return EXAMPLE_FAILURE;
        fill_random_bytes(random_bytes, attempt);
    }
    classic_mceliece_decapsulate(shared_secret_receiver, ciphertext, secret_key);

    print_bytes("ciphertext (first bytes)  = ", ciphertext, 32);
    print_bytes("shared secret (sender)    = ", shared_secret_sender, sizeof(shared_secret_sender));
    print_bytes("shared secret (receiver)  = ", shared_secret_receiver, sizeof(shared_secret_receiver));
    if (memcmp(shared_secret_sender, shared_secret_receiver, sizeof(shared_secret_sender)) != 0)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// a modified ciphertext is not reported as an error: the receiver gets another, unrelated, shared secret
int8_t example_classic_mceliece_implicit_rejection() {
    uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE];
    uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];
    uint8_t shared_secret_sender[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE];
    uint8_t shared_secret_receiver[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE];
    uint8_t attempt = 0;

    generate_key_pair();
    fill_random_bytes(random_bytes, attempt);
    while (classic_mceliece_encapsulate(ciphertext, shared_secret_sender, public_key, random_bytes) == FAILURE) {
        attempt++;
        if (attempt == 50)
            return EXAMPLE_FAILURE;
        fill_random_bytes(random_bytes, attempt);
    }
    // one bit of the ciphertext is modified
    ciphertext[10] ^= 0x04;
    classic_mceliece_decapsulate(shared_secret_receiver, ciphertext, secret_key);

    printf("\none bit of the ciphertext is modified\n");
    print_bytes("shared secret (sender)    = ", shared_secret_sender, sizeof(shared_secret_sender));
    print_bytes("shared secret (receiver)  = ", shared_secret_receiver, sizeof(shared_secret_receiver));
    if (memcmp(shared_secret_sender, shared_secret_receiver, sizeof(shared_secret_sender)) == 0)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// Constant-time and variable-time versions of the same functions, on the same inputs. The numbers of
// operations are computed here from the inputs: they are what an attacker measuring the time would learn.
int8_t example_classic_mceliece_pairs() {
    const classic_mceliece_gf_t a = 0x9A7, multipliers[2] = {0x001, 0xFFF};
    uint64_t sorted[2][16], network[16], insertion[16];
    uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE];
    uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE], decoded[2][CLASSIC_MCELIECE_ERROR_BYTE_SIZE];
    uint8_t syndrome[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];
    uint8_t found[2];
    uint16_t count, last;
    int8_t status = EXAMPLE_SUCCESS;

    // 1. multiplication in GF(2^12): the version with branches adds a once for each bit 1 of b
    printf("\nmultiplication in GF(2^12), a = 0x%03x\n", a);
    for (uint8_t k = 0; k < 2; ++k) {
        const classic_mceliece_gf_t b = multipliers[k];
        count = 0;
        for (uint8_t i = 0; i < CLASSIC_MCELIECE_M; ++i)
            count += (b >> i) & 0x1u;
        printf("b = 0x%03x: masks 0x%03x (always 12 masked additions), branches 0x%03x (%d additions)\n", b,
               classic_mceliece_gf_multiply(a, b), classic_mceliece_gf_multiply_not_constant_time(a, b), count);
        if (classic_mceliece_gf_multiply(a, b) != classic_mceliece_gf_multiply_not_constant_time(a, b))
            status = EXAMPLE_FAILURE;
    }

    // 2. sorting 16 integers: the insertion sort moves one element for each inversion of the input
    for (uint16_t i = 0; i < 16; ++i) {
        sorted[0][i] = i;
        sorted[1][i] = (5u * i + 3u) % 16u;
    }
    printf("sorting 16 integers\n");
    for (uint8_t k = 0; k < 2; ++k) {
        count = 0;
        for (uint16_t i = 0; i < 16; ++i)
            for (uint16_t j = 0; j < i; ++j)
                count += sorted[k][j] > sorted[k][i];
        memcpy(network, sorted[k], sizeof(network));
        memcpy(insertion, sorted[k], sizeof(insertion));
        classic_mceliece_sort(network, 16);
        classic_mceliece_sort_not_constant_time(insertion, 16);
        printf("input %s: same result = %s; network: the same compare-exchanges for all inputs; insertion sort: %d moves\n",
               k == 0 ? "already sorted" : "5 i + 3 mod 16", memcmp(network, insertion, sizeof(network)) == 0 ? "yes" : "NO", count);
        if (memcmp(network, insertion, sizeof(network)) != 0)
            status = EXAMPLE_FAILURE;
    }

    // 3. decoding: the textbook decoder stops looking for roots of the locator when it has found t of them
    generate_key_pair();
    printf("decoding t = %d errors among n = %d positions\n", (int) CLASSIC_MCELIECE_T, (int) CLASSIC_MCELIECE_N);
    for (uint8_t k = 0; k < 2; ++k) {
        // first vector: the errors are at the positions 0, 1, ..., 63; second one: random positions
        for (uint16_t i = 0; i < CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE; ++i)
            random_bytes[i] = (uint8_t) (i % 2 == 0 ? i / 2 : 0);
        if (k == 1) {
            uint8_t attempt = 0;
            fill_random_bytes(random_bytes, attempt);
            while (classic_mceliece_fixed_weight(e, random_bytes) == FAILURE && attempt < 50)
                fill_random_bytes(random_bytes, ++attempt);
        }
        if (classic_mceliece_fixed_weight(e, random_bytes) == FAILURE)
            return EXAMPLE_FAILURE;
        classic_mceliece_encode(syndrome, e, public_key);
        found[0] = classic_mceliece_decode(decoded[0], syndrome, secret_key + CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET,
                                           secret_key + CLASSIC_MCELIECE_SECRET_KEY_CONTROL_BITS_OFFSET);
        found[1] = classic_mceliece_decode_not_constant_time(decoded[1], syndrome, secret_key + CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET,
                                                             secret_key + CLASSIC_MCELIECE_SECRET_KEY_CONTROL_BITS_OFFSET);
        last = 0;
        for (uint16_t i = 0; i < CLASSIC_MCELIECE_N; ++i)
            if ((e[i / 8] >> (i % 8)) & 0x1u)
                last = i;
        printf("last error at position %4d: same result = %s; evaluations of the locator: %d (constant time), %d (early exit)\n",
               last, (found[0] == 1 && found[1] == 1 && memcmp(decoded[0], decoded[1], sizeof(e)) == 0 && memcmp(decoded[0], e, sizeof(e)) == 0) ? "yes" : "NO",
               (int) CLASSIC_MCELIECE_N, last + 1);
        if (found[0] != 1 || found[1] != 1 || memcmp(decoded[0], e, sizeof(e)) != 0 || memcmp(decoded[1], e, sizeof(e)) != 0)
            status = EXAMPLE_FAILURE;
    }
    return status;
}
