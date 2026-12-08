#include <stdio.h>
#include <string.h>
#include "../../main/constants.h"
#include "example_hqc.h"

static void print_bytes(const char *name, const uint8_t *bytes, uint16_t size) {
    printf("%s", name);
    for (uint16_t i = 0; i < size; ++i)
        printf("%02x", bytes[i]);
    printf("\n");
}

// the positions of the nonzero coefficients (reading them like this is of course not constant time)
static uint16_t print_support(const hqc_vector_t *a, uint16_t max_printed) {
    uint16_t weight = 0;

    for (uint32_t i = 0; i < HQC_N; ++i) {
        if ((a->words[i / 64] >> (i % 64)) & 1u) {
            if (weight < max_printed)
                printf("%u ", i);
            ++weight;
        }
    }
    printf("...\n");
    return weight;
}

// the two samplers of vectors of fixed weight, fed by SHAKE256
int8_t example_hqc_sample_fixed_weight() {
    static hqc_vector_t a;
    sha3_context_t xof;
    uint8_t seed[HQC_SEED_BYTE_SIZE];
    uint16_t weight;

    for (uint8_t i = 0; i < HQC_SEED_BYTE_SIZE; ++i)
        seed[i] = i;
    sha3_init(&xof, SHA3_SHAKE256_RATE);
    sha3_absorb(&xof, seed, HQC_SEED_BYTE_SIZE);
    sha3_finalize(&xof, SHA3_DOMAIN_SHAKE);

    printf("\nvector of length n = %d\n", HQC_N);
    hqc_sample_fixed_weight_with_rejection(&a, &xof, HQC_OMEGA);
    printf("sampler with rejection (secret key), first positions: ");
    weight = print_support(&a, 12);
    printf("weight = %d (expected %d)\n", weight, HQC_OMEGA);
    if (weight != HQC_OMEGA)
        return EXAMPLE_FAILURE;

    hqc_sample_fixed_weight(&a, &xof, HQC_OMEGA_R);
    printf("sampler without rejection (encryption), first positions: ");
    weight = print_support(&a, 12);
    printf("weight = %d (expected %d)\n", weight, HQC_OMEGA_R);
    if (weight != HQC_OMEGA_R)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// encode 16 bytes into 17664 bits, add many errors, decode
int8_t example_hqc_concatenated_code() {
    static hqc_vector_t codeword;
    uint8_t message[HQC_K], decoded[HQC_K], reed_solomon_codeword[HQC_N1];
    uint8_t block[HQC_N2 / 8];
    uint32_t state = 12345, number_of_errors = 0;

    for (uint8_t i = 0; i < HQC_K; ++i)
        message[i] = (uint8_t) (0x11 * i);
    hqc_reed_solomon_encode(reed_solomon_codeword, message);
    hqc_code_encode(&codeword, message);

    printf("\n");
    print_bytes("message (16 bytes):               ", message, HQC_K);
    print_bytes("Reed-Solomon codeword (46 bytes): ", reed_solomon_codeword, HQC_N1);
    hqc_vector_to_bytes(block, &codeword, HQC_N2 / 8);
    print_bytes("first Reed-Muller block (3 times 128 bits):\n  ", block, HQC_N2 / 8);

    // flip about one bit out of five, with a small linear congruential generator
    for (uint32_t i = 0; i < HQC_N1N2; ++i) {
        state = 1664525u * state + 1013904223u;
        if ((state >> 16) % 5 == 0) {
            codeword.words[i / 64] ^= 1ull << (i % 64);
            ++number_of_errors;
        }
    }
    hqc_code_decode(decoded, &codeword);
    printf("%u bits out of %d are flipped\n", number_of_errors, HQC_N1N2);
    print_bytes("decoded message:                  ", decoded, HQC_K);

    if (memcmp(message, decoded, HQC_K) != 0)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

static uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE];
static uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE];

// the random bytes are fixed here: a real application must use a cryptographic random generator
static void fixed_inputs(uint8_t seed[HQC_SEED_BYTE_SIZE], uint8_t message[HQC_K], uint8_t salt[HQC_SALT_BYTE_SIZE]) {
    for (uint8_t i = 0; i < HQC_SEED_BYTE_SIZE; ++i)
        seed[i] = (uint8_t) (0xA0 + i);
    for (uint8_t i = 0; i < HQC_K; ++i)
        message[i] = (uint8_t) (0x30 + 7 * i);
    for (uint8_t i = 0; i < HQC_SALT_BYTE_SIZE; ++i)
        salt[i] = (uint8_t) (0xF0 - 3 * i);
}

int8_t example_hqc_kem() {
    uint8_t seed[HQC_SEED_BYTE_SIZE], message[HQC_K], salt[HQC_SALT_BYTE_SIZE];
    uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE];
    uint8_t shared_secret_sender[HQC_SHARED_SECRET_BYTE_SIZE], shared_secret_receiver[HQC_SHARED_SECRET_BYTE_SIZE];

    fixed_inputs(seed, message, salt);
    printf("\nHQC-1: public key %d bytes, secret key %d bytes, ciphertext %d bytes, shared secret %d bytes\n",
           HQC_PUBLIC_KEY_BYTE_SIZE, HQC_SECRET_KEY_BYTE_SIZE, HQC_CIPHERTEXT_BYTE_SIZE, HQC_SHARED_SECRET_BYTE_SIZE);

    // receiver
    hqc_kem_keygen(public_key, secret_key, seed);
    print_bytes("secret key (seed):          ", secret_key, HQC_SECRET_KEY_BYTE_SIZE);
    print_bytes("public key (first bytes):   ", public_key, 32);
    // sender
    hqc_kem_encapsulate(shared_secret_sender, ciphertext, public_key, message, salt);
    print_bytes("ciphertext (first bytes):   ", ciphertext, 32);
    print_bytes("shared secret (sender):     ", shared_secret_sender, HQC_SHARED_SECRET_BYTE_SIZE);
    // receiver
    hqc_kem_decapsulate(shared_secret_receiver, secret_key, ciphertext);
    print_bytes("shared secret (receiver):   ", shared_secret_receiver, HQC_SHARED_SECRET_BYTE_SIZE);

    if (memcmp(shared_secret_sender, shared_secret_receiver, HQC_SHARED_SECRET_BYTE_SIZE) != 0)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// one flipped bit in the ciphertext: the decapsulation does not fail, it returns an unrelated secret
int8_t example_hqc_implicit_rejection() {
    uint8_t seed[HQC_SEED_BYTE_SIZE], message[HQC_K], salt[HQC_SALT_BYTE_SIZE];
    uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE];
    uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE], rejected[HQC_SHARED_SECRET_BYTE_SIZE];
    uint8_t status;

    fixed_inputs(seed, message, salt);
    hqc_kem_keygen(public_key, secret_key, seed);
    hqc_kem_encapsulate(shared_secret, ciphertext, public_key, message, salt);

    ciphertext[0] ^= 0x01;
    status = hqc_kem_decapsulate(rejected, secret_key, ciphertext);

    printf("\n");
    print_bytes("shared secret of the sender:            ", shared_secret, HQC_SHARED_SECRET_BYTE_SIZE);
    print_bytes("decapsulation of a modified ciphertext: ", rejected, HQC_SHARED_SECRET_BYTE_SIZE);
    printf("returned status: %d (SUCCESS = %d)\n", status, SUCCESS);

    if (status != SUCCESS || memcmp(shared_secret, rejected, HQC_SHARED_SECRET_BYTE_SIZE) == 0)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// PAIRS: the constant-time functions and their natural versions give the same results,
// but the work done by the natural versions depends on the secret data.
// The counts printed below are deduced from the inputs; no time is measured.

static uint16_t vector_weight(const hqc_vector_t *a) {
    uint16_t weight = 0;

    for (uint32_t i = 0; i < HQC_N; ++i)
        weight = (uint16_t) (weight + ((a->words[i / 64] >> (i % 64)) & 1u));
    return weight;
}

// multiplication in GF(2^8): masks against tables of logarithms
static uint8_t pair_gf256_multiply(uint8_t a, uint8_t b) {
    uint8_t constant_time = hqc_gf256_multiply(a, b);
    uint8_t variable_time = hqc_gf256_multiply_not_constant_time(a, b);

    // the natural version returns at once if an operand is zero, otherwise it reads log[a], log[b] and exp[...]
    printf("  %02x * %02x: constant time %02x, variable time %02x; table entries read by the variable-time version: %d",
           a, b, constant_time, variable_time, (a == 0 || b == 0) ? 0 : 3);
    if (a != 0 && b != 0)
        printf(" (at the secret addresses log[0x%02x], log[0x%02x])", a, b);
    printf("\n");
    return constant_time == variable_time;
}

// multiplication of a sparse secret vector by a dense public one
static uint8_t pair_vector_multiply(const hqc_vector_t *sparse, const hqc_vector_t *dense, const char *name) {
    static hqc_vector_t constant_time, variable_time;

    hqc_vector_multiply(&constant_time, sparse, dense);
    hqc_vector_multiply_not_constant_time(&variable_time, sparse, dense);
    printf("  %s: products %s; shifted additions done by the variable-time version: %d (the weight of the secret),\n"
           "      at word offsets and with shift amounts given by the secret positions; first positions: ",
           name, memcmp(&constant_time, &variable_time, sizeof(hqc_vector_t)) == 0 ? "equal" : "DIFFERENT",
           vector_weight(sparse));
    print_support(sparse, 6);
    return memcmp(&constant_time, &variable_time, sizeof(hqc_vector_t)) == 0;
}

// Reed-Solomon decoding of a codeword with errors at the given positions
static uint8_t pair_reed_solomon_decode(const uint8_t codeword[HQC_N1], const uint8_t *positions, uint8_t number_of_errors) {
    uint8_t received[HQC_N1], constant_time[HQC_K], variable_time[HQC_K];
    uint8_t last_position = 0;

    memcpy(received, codeword, HQC_N1);
    for (uint8_t i = 0; i < number_of_errors; ++i) {
        received[positions[i]] ^= (uint8_t) (0x21 + i);
        if (positions[i] > last_position)
            last_position = positions[i];
    }
    hqc_reed_solomon_decode(constant_time, received);
    hqc_reed_solomon_decode_not_constant_time(variable_time, received);
    printf("  %2d errors: decoded messages %s; variable-time version: ", number_of_errors,
           memcmp(constant_time, variable_time, HQC_K) == 0 ? "equal" : "DIFFERENT");
    // the natural decoder stops after the syndromes if they are zero; otherwise its search of the roots
    // tries the positions in order and stops at the last error
    if (number_of_errors == 0)
        printf("returns after the syndromes, no error locator, no search\n");
    else
        printf("search of the roots stopped after %d positions out of %d\n", last_position + 1, HQC_N1);
    return memcmp(constant_time, variable_time, HQC_K) == 0
           && memcmp(constant_time, codeword + HQC_N1 - HQC_K, HQC_K) == 0;
}

// decapsulation of a ciphertext, by the two versions. reference is the valid ciphertext: when the modification
// is small, the decrypted message is still the right one, and the re-encrypted ciphertext is the valid one
static uint8_t pair_decapsulate(const uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE], const uint8_t *received,
                                const uint8_t *reference, const char *name) {
    uint8_t constant_time[HQC_SHARED_SECRET_BYTE_SIZE], variable_time[HQC_SHARED_SECRET_BYTE_SIZE];
    uint16_t compared = 0;

    hqc_kem_decapsulate(constant_time, secret_key, received);
    hqc_kem_decapsulate_not_constant_time(variable_time, secret_key, received);
    // number of bytes read by a comparison that stops at the first difference
    while (compared < HQC_CIPHERTEXT_BYTE_SIZE && received[compared] == reference[compared])
        ++compared;
    if (compared < HQC_CIPHERTEXT_BYTE_SIZE)
        ++compared;
    printf("  %s\n", name);
    print_bytes("    constant time: ", constant_time, HQC_SHARED_SECRET_BYTE_SIZE);
    print_bytes("    variable time: ", variable_time, HQC_SHARED_SECRET_BYTE_SIZE);
    printf("    variable-time version: memcmp reads %d bytes out of %d, rejection key %s\n", compared,
           HQC_CIPHERTEXT_BYTE_SIZE, memcmp(received, reference, HQC_CIPHERTEXT_BYTE_SIZE) == 0 ? "not computed" : "computed");
    return memcmp(constant_time, variable_time, HQC_SHARED_SECRET_BYTE_SIZE) == 0;
}

int8_t example_hqc_pairs() {
    static hqc_vector_t sparse, dense;
    static uint8_t bytes[HQC_VECTOR_BYTE_SIZE], modified_ciphertext[HQC_CIPHERTEXT_BYTE_SIZE];
    const uint8_t error_positions[HQC_DELTA] = {3, 7, 12, 40, 1, 5, 9, 14, 18, 22, 26, 30, 33, 36, 45};
    sha3_context_t xof;
    uint8_t seed[HQC_SEED_BYTE_SIZE], message[HQC_K], salt[HQC_SALT_BYTE_SIZE];
    uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE], shared_secret[HQC_SHARED_SECRET_BYTE_SIZE];
    uint8_t codeword[HQC_N1];
    uint8_t ok = 1;

    fixed_inputs(seed, message, salt);

    printf("\n1. Multiplication in GF(2^8): masks / tables of logarithms\n");
    ok &= pair_gf256_multiply(0x57, 0x83);
    ok &= pair_gf256_multiply(0x57, 0x00);

    printf("2. Multiplication modulo x^n - 1: dense Karatsuba (always the same operations) / sparse times dense\n");
    sha3_init(&xof, SHA3_SHAKE256_RATE);
    sha3_absorb(&xof, seed, HQC_SEED_BYTE_SIZE);
    sha3_finalize(&xof, SHA3_DOMAIN_SHAKE);
    sha3_squeeze(&xof, bytes, HQC_VECTOR_BYTE_SIZE);
    hqc_vector_from_bytes(&dense, bytes, HQC_N);
    hqc_sample_fixed_weight_with_rejection(&sparse, &xof, HQC_OMEGA);
    ok &= pair_vector_multiply(&sparse, &dense, "secret of weight 67");
    hqc_sample_fixed_weight(&sparse, &xof, HQC_OMEGA_R);
    ok &= pair_vector_multiply(&sparse, &dense, "secret of weight 76");

    printf("3. Reed-Solomon decoding: fixed number of masked steps / textbook decoder with early exits\n");
    hqc_reed_solomon_encode(codeword, message);
    ok &= pair_reed_solomon_decode(codeword, error_positions, 0);
    ok &= pair_reed_solomon_decode(codeword, error_positions, 3);
    ok &= pair_reed_solomon_decode(codeword, error_positions, 4);
    ok &= pair_reed_solomon_decode(codeword, error_positions, HQC_DELTA);

    printf("4. Decapsulation: full comparison and selection by a mask / memcmp and if\n");
    hqc_kem_keygen(public_key, secret_key, seed);
    hqc_kem_encapsulate(shared_secret, ciphertext, public_key, message, salt);
    ok &= pair_decapsulate(secret_key, ciphertext, ciphertext, "valid ciphertext");
    memcpy(modified_ciphertext, ciphertext, HQC_CIPHERTEXT_BYTE_SIZE);
    modified_ciphertext[10] ^= 0x01;
    ok &= pair_decapsulate(secret_key, modified_ciphertext, ciphertext, "ciphertext with a bit flipped in the byte 10");
    modified_ciphertext[10] ^= 0x01;
    modified_ciphertext[4000] ^= 0x01;
    ok &= pair_decapsulate(secret_key, modified_ciphertext, ciphertext, "ciphertext with a bit flipped in the byte 4000");

    if (!ok)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}
