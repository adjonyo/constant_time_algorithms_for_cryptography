#include <string.h>
#include "ctw_bike.h"
#include "ctw_bike_data.h"

// Wrappers used by the constant-time tests of the module bike.
// They only adapt the arguments to what the harness generator accepts (integer arrays and scalars),
// and put the inputs in the domain of the functions with operations which are themselves constant time (masks).

#define POLYNOMIAL(a) ((bike_polynomial_t *) (a))
#define TOP_WORD_MASK ((1ull << (BIKE_BLOCK_BIT_SIZE % 64u)) - 1ull)

// the coefficients of index >= r of a polynomial are zero
static void clear_top_bits(uint64_t *a) {
    a[BIKE_BLOCK_WORD_SIZE - 1u] &= TOP_WORD_MASK;
}

// Arithmetic

uint8_t ctw_bike_polynomial_from_bytes(uint64_t *a, const uint8_t *bytes) {
    return bike_polynomial_from_bytes(POLYNOMIAL(a), bytes);
}

uint8_t ctw_bike_polynomial_to_bytes(uint8_t *bytes, uint64_t *a) {
    clear_top_bits(a);
    return bike_polynomial_to_bytes(bytes, POLYNOMIAL(a));
}

uint8_t ctw_bike_polynomial_add(uint64_t *c, uint64_t *a, uint64_t *b) {
    clear_top_bits(a);
    clear_top_bits(b);
    return bike_polynomial_add(POLYNOMIAL(c), POLYNOMIAL(a), POLYNOMIAL(b));
}

uint8_t ctw_bike_polynomial_multiply(uint64_t *c, uint64_t *a, uint64_t *b) {
    clear_top_bits(a);
    clear_top_bits(b);
    return bike_polynomial_multiply(POLYNOMIAL(c), POLYNOMIAL(a), POLYNOMIAL(b));
}

uint8_t ctw_bike_polynomial_multiply_not_constant_time(uint64_t *c, uint64_t *a, uint64_t *b) {
    clear_top_bits(a);
    clear_top_bits(b);
    return bike_polynomial_multiply_not_constant_time(POLYNOMIAL(c), POLYNOMIAL(a), POLYNOMIAL(b));
}

// k is public
uint8_t ctw_bike_polynomial_k_square(uint64_t *c, uint64_t *a, uint16_t k) {
    clear_top_bits(a);
    return bike_polynomial_k_square(POLYNOMIAL(c), POLYNOMIAL(a), k);
}

uint8_t ctw_bike_polynomial_invert(uint64_t *c, uint64_t *a) {
    clear_top_bits(a);
    return bike_polynomial_invert(POLYNOMIAL(c), POLYNOMIAL(a));
}

uint8_t ctw_bike_polynomial_invert_not_constant_time(uint64_t *c, uint64_t *a) {
    clear_top_bits(a);
    return bike_polynomial_invert_not_constant_time(POLYNOMIAL(c), POLYNOMIAL(a));
}

uint32_t ctw_bike_polynomial_weight(uint64_t *a) {
    clear_top_bits(a);
    return bike_polynomial_weight(POLYNOMIAL(a));
}

uint32_t ctw_bike_polynomial_weight_not_constant_time(uint64_t *a) {
    clear_top_bits(a);
    return bike_polynomial_weight_not_constant_time(POLYNOMIAL(a));
}

// Sampling

static void prf_init(sha3_context_t *prf, const uint8_t *seed) {
    sha3_init(prf, SHA3_SHAKE256_RATE);
    sha3_absorb(prf, seed, BIKE_SEED_BYTE_SIZE);
    sha3_finalize(prf, SHA3_DOMAIN_SHAKE);
}

// the d positions of h0, from a secret seed
uint8_t ctw_bike_sample_indices(uint32_t *indices, const uint8_t *seed) {
    sha3_context_t prf;

    prf_init(&prf, seed);
    return bike_sample_indices(indices, BIKE_BLOCK_WEIGHT, BIKE_BLOCK_BIT_SIZE, &prf);
}

uint8_t ctw_bike_sample_indices_not_constant_time(uint32_t *indices, const uint8_t *seed) {
    sha3_context_t prf;

    prf_init(&prf, seed);
    return bike_sample_indices_not_constant_time(indices, BIKE_BLOCK_WEIGHT, BIKE_BLOCK_BIT_SIZE, &prf);
}

// secret positions, reduced to 13 bits (so smaller than r) with a mask
static void reduce_indices(uint32_t *reduced, const uint32_t *indices, uint16_t len) {
    for (uint16_t j = 0; j < len; ++j)
        reduced[j] = indices[j] & 0x1FFFu;
}

// only CTW_BIKE_SET_BITS_INDICES secret positions (the length of the list is public): with the t = 134 positions of
// an error, the path is longer than the maximal depth explored by Binsec in the toolchain (10^6 instructions)
uint8_t ctw_bike_polynomial_set_bits(uint64_t *a, const uint32_t *indices) {
    uint32_t reduced[CTW_BIKE_SET_BITS_INDICES];

    reduce_indices(reduced, indices, CTW_BIKE_SET_BITS_INDICES);
    return bike_polynomial_set_bits(POLYNOMIAL(a), reduced, CTW_BIKE_SET_BITS_INDICES, 0);
}

uint8_t ctw_bike_polynomial_set_bits_not_constant_time(uint64_t *a, const uint32_t *indices) {
    uint32_t reduced[BIKE_ERROR_WEIGHT];

    reduce_indices(reduced, indices, BIKE_ERROR_WEIGHT);
    return bike_polynomial_set_bits_not_constant_time(POLYNOMIAL(a), reduced, BIKE_ERROR_WEIGHT, 0);
}

// Hash functions

uint8_t ctw_bike_hash_h(uint64_t *e0, uint64_t *e1, const uint8_t *message) {
    return bike_hash_h(POLYNOMIAL(e0), POLYNOMIAL(e1), message);
}

uint8_t ctw_bike_hash_h_not_constant_time(uint64_t *e0, uint64_t *e1, const uint8_t *message) {
    return bike_hash_h_not_constant_time(POLYNOMIAL(e0), POLYNOMIAL(e1), message);
}

uint8_t ctw_bike_hash_l(uint8_t *output, uint64_t *e0, uint64_t *e1) {
    clear_top_bits(e0);
    clear_top_bits(e1);
    return bike_hash_l(output, POLYNOMIAL(e0), POLYNOMIAL(e1));
}

// Decoder

// the weight of a syndrome is smaller than 2^14
uint32_t ctw_bike_decoder_threshold(uint32_t weight) {
    return bike_decoder_threshold(weight & 0x3FFFu);
}

uint32_t ctw_bike_decoder_threshold_not_constant_time(uint32_t weight) {
    return bike_decoder_threshold_not_constant_time(weight & 0x3FFFu);
}

// secret syndrome, secret positions and secret threshold (smaller than 128)
uint8_t ctw_bike_decoder_counters_at_least(uint64_t *flags, uint64_t *syndrome, const uint32_t *indices, uint32_t threshold) {
    uint32_t reduced[BIKE_BLOCK_WEIGHT];

    clear_top_bits(syndrome);
    reduce_indices(reduced, indices, BIKE_BLOCK_WEIGHT);
    return bike_decoder_counters_at_least(POLYNOMIAL(flags), POLYNOMIAL(syndrome), reduced, threshold & 0x7Fu);
}

uint8_t ctw_bike_decoder_counters_at_least_not_constant_time(uint64_t *flags, uint64_t *syndrome, const uint32_t *indices,
                                                             uint32_t threshold) {
    uint32_t reduced[BIKE_BLOCK_WEIGHT];

    clear_top_bits(syndrome);
    reduce_indices(reduced, indices, BIKE_BLOCK_WEIGHT);
    return bike_decoder_counters_at_least_not_constant_time(POLYNOMIAL(flags), POLYNOMIAL(syndrome), reduced,
                                                            threshold & 0x7Fu);
}

static uint8_t ctw_public_key[BIKE_PUBLIC_KEY_BYTE_SIZE];
static uint8_t ctw_secret_key[BIKE_SECRET_KEY_BYTE_SIZE];
static uint8_t ctw_ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE];

// A valid instance for the decoder and the decapsulation: a key pair derived from the secret (seed, sigma) with the
// constant-time key generation, and a ciphertext of this key made with the constant-time encapsulation of a
// secret message. Everything is therefore derived from secret data.
static void make_instance(uint8_t *shared_secret, const uint8_t *seed, const uint8_t *sigma, const uint8_t *message) {
    bike_keygen(ctw_public_key, ctw_secret_key, seed, sigma);
    bike_encapsulate(ctw_ciphertext, shared_secret, ctw_public_key, message);
}

static uint32_t load_index(const uint8_t *bytes) {
    return (uint32_t) bytes[0] | ((uint32_t) bytes[1] << 8u) | ((uint32_t) bytes[2] << 16u) | ((uint32_t) bytes[3] << 24u);
}

// syndrome of the ciphertext and secret key in the form expected by the decoder
static void make_decoder_input(bike_polynomial_t *syndrome, bike_polynomial_t *h0, bike_polynomial_t *h1,
                               uint32_t *h0_indices, uint32_t *h1_indices) {
    bike_polynomial_t c0;

    for (uint16_t j = 0; j < BIKE_BLOCK_WEIGHT; ++j) {
        h0_indices[j] = load_index(ctw_secret_key + 4u * j);
        h1_indices[j] = load_index(ctw_secret_key + 4u * (BIKE_BLOCK_WEIGHT + j));
    }
    bike_polynomial_from_bytes(h0, ctw_secret_key + 8u * BIKE_BLOCK_WEIGHT);
    bike_polynomial_from_bytes(h1, ctw_secret_key + 8u * BIKE_BLOCK_WEIGHT + BIKE_BLOCK_BYTE_SIZE);
    bike_polynomial_from_bytes(&c0, ctw_ciphertext);
    bike_polynomial_multiply(syndrome, &c0, h0);
}

uint8_t ctw_bike_decode(uint64_t *e0, uint64_t *e1, const uint8_t *seed, const uint8_t *sigma, const uint8_t *message) {
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE];
    uint32_t h0_indices[BIKE_BLOCK_WEIGHT], h1_indices[BIKE_BLOCK_WEIGHT];
    bike_polynomial_t syndrome, h0, h1;

    make_instance(shared_secret, seed, sigma, message);
    make_decoder_input(&syndrome, &h0, &h1, h0_indices, h1_indices);
    return bike_decode(POLYNOMIAL(e0), POLYNOMIAL(e1), &syndrome, &h0, &h1, h0_indices, h1_indices);
}

uint8_t ctw_bike_decode_not_constant_time(uint64_t *e0, uint64_t *e1, const uint8_t *seed, const uint8_t *sigma,
                                          const uint8_t *message) {
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE];
    uint32_t h0_indices[BIKE_BLOCK_WEIGHT], h1_indices[BIKE_BLOCK_WEIGHT];
    bike_polynomial_t syndrome, h0, h1;

    make_instance(shared_secret, seed, sigma, message);
    make_decoder_input(&syndrome, &h0, &h1, h0_indices, h1_indices);
    return bike_decode_not_constant_time(POLYNOMIAL(e0), POLYNOMIAL(e1), &syndrome, &h0, &h1, h0_indices, h1_indices);
}

// Key encapsulation mechanism

// secret message, fixed public key
uint8_t ctw_bike_encapsulate(uint8_t *ciphertext, uint8_t *shared_secret, const uint8_t *message) {
    return bike_encapsulate(ciphertext, shared_secret, ctw_bike_public_key, message);
}

uint8_t ctw_bike_encapsulate_not_constant_time(uint8_t *ciphertext, uint8_t *shared_secret, const uint8_t *message) {
    return bike_encapsulate_not_constant_time(ciphertext, shared_secret, ctw_bike_public_key, message);
}

// decapsulation of a valid ciphertext (first 32 bytes of shared_secrets),
// then of the same ciphertext with one bit of c1 flipped (implicit rejection, last 32 bytes)
uint8_t ctw_bike_decapsulate(uint8_t *shared_secrets, const uint8_t *seed, const uint8_t *sigma, const uint8_t *message) {
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE];

    make_instance(shared_secret, seed, sigma, message);
    bike_decapsulate(shared_secrets, ctw_ciphertext, ctw_secret_key);
    ctw_ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE - 1u] ^= 0x01u;
    return bike_decapsulate(shared_secrets + BIKE_SHARED_SECRET_BYTE_SIZE, ctw_ciphertext, ctw_secret_key);
}

uint8_t ctw_bike_decapsulate_not_constant_time(uint8_t *shared_secrets, const uint8_t *seed, const uint8_t *sigma,
                                               const uint8_t *message) {
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE];

    make_instance(shared_secret, seed, sigma, message);
    bike_decapsulate_not_constant_time(shared_secrets, ctw_ciphertext, ctw_secret_key);
    ctw_ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE - 1u] ^= 0x01u;
    return bike_decapsulate_not_constant_time(shared_secrets + BIKE_SHARED_SECRET_BYTE_SIZE, ctw_ciphertext, ctw_secret_key);
}
