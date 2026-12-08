#include <stdio.h>
#include <string.h>
#include "../../main/constants.h"
#include "example_bike.h"

static uint8_t public_key[BIKE_PUBLIC_KEY_BYTE_SIZE];
static uint8_t secret_key[BIKE_SECRET_KEY_BYTE_SIZE];
static uint8_t ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE];

static void fill(uint8_t *bytes, uint16_t len, uint8_t start) {
    for (uint16_t i = 0; i < len; ++i)
        bytes[i] = (uint8_t) (start + 29u * i);
}

static void print_bytes(const char *name, const uint8_t *bytes, uint16_t len) {
    printf("%s", name);
    for (uint16_t i = 0; i < len; ++i)
        printf("%02x", bytes[i]);
    printf("\n");
}

// the positions of the nonzero coefficients of a polynomial of weight 71, as for h0
int8_t example_bike_sample_indices() {
    uint8_t seed[BIKE_SEED_BYTE_SIZE];
    uint32_t indices[BIKE_BLOCK_WEIGHT];
    bike_polynomial_t h0;
    sha3_context_t prf;

    fill(seed, BIKE_SEED_BYTE_SIZE, 1);
    sha3_init(&prf, SHA3_SHAKE256_RATE);
    sha3_absorb(&prf, seed, BIKE_SEED_BYTE_SIZE);
    sha3_finalize(&prf, SHA3_DOMAIN_SHAKE);
    bike_sample_indices(indices, BIKE_BLOCK_WEIGHT, BIKE_BLOCK_BIT_SIZE, &prf);
    bike_polynomial_set_bits(&h0, indices, BIKE_BLOCK_WEIGHT, 0);

    printf("\n%d distinct positions in [0, %d):\n", BIKE_BLOCK_WEIGHT, BIKE_BLOCK_BIT_SIZE);
    for (uint16_t i = 0; i < BIKE_BLOCK_WEIGHT; ++i)
        printf("%5u%s", indices[i], (i % 12u == 11u) ? "\n" : " ");
    printf("\nweight of the polynomial = %u\n", bike_polynomial_weight(&h0));

    return (bike_polynomial_weight(&h0) == BIKE_BLOCK_WEIGHT) ? EXAMPLE_SUCCESS : EXAMPLE_FAILURE;
}

// decoding of the syndrome of an error of weight t
int8_t example_bike_decoder() {
    uint8_t seed[BIKE_SEED_BYTE_SIZE], message[BIKE_MESSAGE_BYTE_SIZE];
    uint32_t h0_indices[BIKE_BLOCK_WEIGHT], h1_indices[BIKE_BLOCK_WEIGHT];
    bike_polynomial_t h0, h1, e0, e1, decoded_e0, decoded_e1, syndrome, product, flags;
    sha3_context_t prf;
    uint32_t weight;
    uint8_t is_decoded;

    // secret key
    fill(seed, BIKE_SEED_BYTE_SIZE, 2);
    sha3_init(&prf, SHA3_SHAKE256_RATE);
    sha3_absorb(&prf, seed, BIKE_SEED_BYTE_SIZE);
    sha3_finalize(&prf, SHA3_DOMAIN_SHAKE);
    bike_sample_indices(h0_indices, BIKE_BLOCK_WEIGHT, BIKE_BLOCK_BIT_SIZE, &prf);
    bike_sample_indices(h1_indices, BIKE_BLOCK_WEIGHT, BIKE_BLOCK_BIT_SIZE, &prf);
    bike_polynomial_set_bits(&h0, h0_indices, BIKE_BLOCK_WEIGHT, 0);
    bike_polynomial_set_bits(&h1, h1_indices, BIKE_BLOCK_WEIGHT, 0);

    // error and syndrome
    fill(message, BIKE_MESSAGE_BYTE_SIZE, 3);
    bike_hash_h(&e0, &e1, message);
    bike_polynomial_multiply(&syndrome, &e0, &h0);
    bike_polynomial_multiply(&product, &e1, &h1);
    bike_polynomial_add(&syndrome, &syndrome, &product);

    weight = bike_polynomial_weight(&syndrome);
    printf("\nweight of the error (e0, e1)      = %u + %u\n", bike_polynomial_weight(&e0), bike_polynomial_weight(&e1));
    printf("weight of the syndrome            = %u (out of %d)\n", weight, BIKE_BLOCK_BIT_SIZE);
    printf("threshold of the first iteration  = %u\n", bike_decoder_threshold(weight));
    bike_decoder_counters_at_least(&flags, &syndrome, h0_indices, bike_decoder_threshold(weight));
    printf("positions of e0 above it          = %u\n", bike_polynomial_weight(&flags));

    bike_decode(&decoded_e0, &decoded_e1, &syndrome, &h0, &h1, h0_indices, h1_indices);
    is_decoded = memcmp(&e0, &decoded_e0, sizeof(e0)) == 0 && memcmp(&e1, &decoded_e1, sizeof(e1)) == 0;
    printf("error recovered by the decoder    = %s\n", is_decoded ? "yes" : "no");

    return is_decoded ? EXAMPLE_SUCCESS : EXAMPLE_FAILURE;
}

int8_t example_bike_key_encapsulation() {
    uint8_t seed[BIKE_SEED_BYTE_SIZE], sigma[BIKE_MESSAGE_BYTE_SIZE], message[BIKE_MESSAGE_BYTE_SIZE];
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE], decapsulated[BIKE_SHARED_SECRET_BYTE_SIZE];

    // in a real use, these three values come from a random generator
    fill(seed, BIKE_SEED_BYTE_SIZE, 4);
    fill(sigma, BIKE_MESSAGE_BYTE_SIZE, 5);
    fill(message, BIKE_MESSAGE_BYTE_SIZE, 6);

    bike_keygen(public_key, secret_key, seed, sigma);
    bike_encapsulate(ciphertext, shared_secret, public_key, message);
    bike_decapsulate(decapsulated, ciphertext, secret_key);

    printf("\npublic key: %d bytes, secret key: %d bytes, ciphertext: %d bytes\n",
           BIKE_PUBLIC_KEY_BYTE_SIZE, BIKE_SECRET_KEY_BYTE_SIZE, BIKE_CIPHERTEXT_BYTE_SIZE);
    print_bytes("public key (first bytes)   = ", public_key, 32);
    print_bytes("ciphertext (first bytes)   = ", ciphertext, 32);
    print_bytes("shared secret (sender)     = ", shared_secret, BIKE_SHARED_SECRET_BYTE_SIZE);
    print_bytes("shared secret (receiver)   = ", decapsulated, BIKE_SHARED_SECRET_BYTE_SIZE);

    if (memcmp(shared_secret, decapsulated, BIKE_SHARED_SECRET_BYTE_SIZE) != 0)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// a modified ciphertext gives another shared secret, derived from sigma, and no error
int8_t example_bike_implicit_rejection() {
    uint8_t seed[BIKE_SEED_BYTE_SIZE], sigma[BIKE_MESSAGE_BYTE_SIZE], message[BIKE_MESSAGE_BYTE_SIZE];
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE], decapsulated[BIKE_SHARED_SECRET_BYTE_SIZE];
    uint8_t rejection_secret[BIKE_SHARED_SECRET_BYTE_SIZE];

    fill(seed, BIKE_SEED_BYTE_SIZE, 7);
    fill(sigma, BIKE_MESSAGE_BYTE_SIZE, 8);
    fill(message, BIKE_MESSAGE_BYTE_SIZE, 9);

    bike_keygen(public_key, secret_key, seed, sigma);
    bike_encapsulate(ciphertext, shared_secret, public_key, message);

    // one bit of c0 is flipped
    ciphertext[100] ^= 0x04u;
    bike_decapsulate(decapsulated, ciphertext, secret_key);
    bike_hash_k(rejection_secret, sigma, ciphertext);

    printf("\n");
    print_bytes("shared secret of the sender             = ", shared_secret, BIKE_SHARED_SECRET_BYTE_SIZE);
    print_bytes("decapsulation of a modified ciphertext  = ", decapsulated, BIKE_SHARED_SECRET_BYTE_SIZE);
    print_bytes("K(sigma, modified ciphertext)           = ", rejection_secret, BIKE_SHARED_SECRET_BYTE_SIZE);

    if (memcmp(shared_secret, decapsulated, BIKE_SHARED_SECRET_BYTE_SIZE) == 0)
        return EXAMPLE_FAILURE;
    if (memcmp(rejection_secret, decapsulated, BIKE_SHARED_SECRET_BYTE_SIZE) != 0)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// number of nonzero bits of a word, i.e. number of additions executed by bike_word_multiply_not_constant_time
static uint32_t word_weight(uint64_t b) {
    uint32_t weight = 0;

    for (uint8_t i = 0; i < 64; ++i)
        weight += (uint32_t) ((b >> i) & 0x1u);
    return weight;
}

// number of equal bytes read by a comparison which stops at the first difference
static uint32_t first_differing_byte(const uint8_t *a, const uint8_t *b, uint32_t len) {
    uint32_t i = 0;

    while (i < len && a[i] == b[i])
        i++;
    return i;
}

// constant-time functions and their variable-time siblings, on the same inputs:
// same results, but the work done by the variable-time ones depends on the secret
int8_t example_bike_pairs() {
    const uint64_t a = 0x0123456789ABCDEFull, sparse_b = 0x0000000100000001ull, dense_b = 0xFFFFFFFFFFFFFFFEull;
    uint64_t product[2], other_product[2];
    uint8_t seed[BIKE_SEED_BYTE_SIZE], sigma[BIKE_MESSAGE_BYTE_SIZE], message[BIKE_MESSAGE_BYTE_SIZE];
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE], decapsulated[BIKE_SHARED_SECRET_BYTE_SIZE];
    uint8_t other_decapsulated[BIKE_SHARED_SECRET_BYTE_SIZE];
    static uint8_t bytes[BIKE_BLOCK_BYTE_SIZE], other_bytes[BIKE_BLOCK_BYTE_SIZE];
    bike_polynomial_t h, h0, e0, e1, expected_e0, expected_e1, c, other_c;
    uint8_t is_same, status = EXAMPLE_SUCCESS;

    // 1. multiplication of two words
    printf("\n1. word multiplication: additions executed by the variable-time version (the other always does 64)\n");
    bike_word_multiply(product, a, sparse_b);
    bike_word_multiply_not_constant_time(other_product, a, sparse_b);
    is_same = product[0] == other_product[0] && product[1] == other_product[1];
    printf("   b = %016llx: %2u additions, same product: %s\n", (unsigned long long) sparse_b, word_weight(sparse_b),
           is_same ? "yes" : "no");
    status |= !is_same;
    bike_word_multiply(product, a, dense_b);
    bike_word_multiply_not_constant_time(other_product, a, dense_b);
    is_same = product[0] == other_product[0] && product[1] == other_product[1];
    printf("   b = %016llx: %2u additions, same product: %s\n", (unsigned long long) dense_b, word_weight(dense_b),
           is_same ? "yes" : "no");
    status |= !is_same;

    // 2. multiplication of polynomials: h0 (sparse, secret) or h (dense) as first operand
    fill(seed, BIKE_SEED_BYTE_SIZE, 10);
    fill(sigma, BIKE_MESSAGE_BYTE_SIZE, 11);
    fill(message, BIKE_MESSAGE_BYTE_SIZE, 12);
    bike_keygen(public_key, secret_key, seed, sigma);
    bike_polynomial_from_bytes(&h, public_key);
    bike_polynomial_from_bytes(&h0, secret_key + 8u * BIKE_BLOCK_WEIGHT);
    printf("2. polynomial multiplication a * h: shifted additions of h executed by the variable-time version\n");
    printf("   (the constant-time one always does the same 6561 word multiplications)\n");
    bike_polynomial_multiply(&c, &h0, &h);
    bike_polynomial_multiply_not_constant_time(&other_c, &h0, &h);
    is_same = memcmp(&c, &other_c, sizeof(c)) == 0;
    printf("   a = h0: %4u additions, at the %u secret positions of h0, same product: %s\n",
           bike_polynomial_weight(&h0), bike_polynomial_weight(&h0), is_same ? "yes" : "no");
    status |= !is_same;
    bike_polynomial_multiply(&c, &h, &h);
    bike_polynomial_multiply_not_constant_time(&other_c, &h, &h);
    is_same = memcmp(&c, &other_c, sizeof(c)) == 0;
    printf("   a = h : %4u additions, same product: %s\n", bike_polynomial_weight(&h), is_same ? "yes" : "no");
    status |= !is_same;

    // 3. decapsulation of a valid and of a modified ciphertext
    bike_encapsulate(ciphertext, shared_secret, public_key, message);
    printf("3. decapsulation: both versions return the same shared secret\n");
    for (uint8_t n = 0; n < 2; ++n) {
        if (n == 1)
            ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE - 1u] ^= 0x01u;
        bike_decapsulate(decapsulated, ciphertext, secret_key);
        bike_decapsulate_not_constant_time(other_decapsulated, ciphertext, secret_key);
        is_same = memcmp(decapsulated, other_decapsulated, BIKE_SHARED_SECRET_BYTE_SIZE) == 0;
        printf("   %s ciphertext:\n", (n == 0) ? "valid" : "modified");
        print_bytes("     constant time = ", decapsulated, BIKE_SHARED_SECRET_BYTE_SIZE);
        print_bytes("     variable time = ", other_decapsulated, BIKE_SHARED_SECRET_BYTE_SIZE);
        status |= !is_same;

        // what the final memcmp of the variable-time version sees: e' (here the error of the sender, since only
        // c1 is modified) against H(m'), with m' = c1 xor L(e')
        bike_hash_h(&e0, &e1, message);
        bike_hash_l(decapsulated, &e0, &e1);
        for (uint8_t i = 0; i < BIKE_MESSAGE_BYTE_SIZE; ++i)
            decapsulated[i] ^= ciphertext[BIKE_BLOCK_BYTE_SIZE + i];
        bike_hash_h(&expected_e0, &expected_e1, decapsulated);
        bike_polynomial_to_bytes(bytes, &e0);
        bike_polynomial_to_bytes(other_bytes, &expected_e0);
        printf("     memcmp(e0', H(m')) stops after %u bytes out of %d; the constant-time comparison reads them all\n",
               first_differing_byte(bytes, other_bytes, BIKE_BLOCK_BYTE_SIZE), BIKE_BLOCK_BYTE_SIZE);
    }
    return (int8_t) status;
}
