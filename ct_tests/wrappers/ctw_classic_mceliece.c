#include <string.h>
#include "ctw_classic_mceliece.h"

// Public data

// a public matrix T: Encode and Encap accept any matrix of this size. Only one byte out of 61 is set
// (the other ones are zero), so that filling it stays cheap for the symbolic engine
static uint8_t ctw_public_matrix[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE];

static void ctw_fill_public_matrix(void) {
    uint32_t state = 0x2545F491u;

    for (uint32_t i = 0; i < CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE; i += 61) {
        state = state * 1664525u + 1013904223u;
        ctw_public_matrix[i] = (uint8_t) (state >> 24u);
    }
}

// a real key pair, generated once from a fixed seed, and a valid ciphertext for it.
// All of this is computed from constants, before any secret (poisoned) value is used.
static uint8_t ctw_public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE];
static uint8_t ctw_secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE];
static uint8_t ctw_ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];
static uint8_t ctw_key_pair_is_generated = 0;

static void ctw_generate_key_pair(void) {
    uint8_t seed[CLASSIC_MCELIECE_SEED_BYTE_SIZE];
    uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE];
    uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE];
    uint8_t attempt = 0;

    if (ctw_key_pair_is_generated)
        return;
    for (uint8_t i = 0; i < CLASSIC_MCELIECE_SEED_BYTE_SIZE; ++i)
        seed[i] = i;
    classic_mceliece_keygen(ctw_public_key, ctw_secret_key, seed);
    do {
        for (uint16_t i = 0; i < sizeof(random_bytes); ++i)
            random_bytes[i] = (uint8_t) ((i * i + 7u * i + 1u) * (2u * attempt + 3u) >> 3u);
        attempt++;
    } while (classic_mceliece_encapsulate(ctw_ciphertext, shared_secret, ctw_public_key, random_bytes) == 0);
    ctw_key_pair_is_generated = 1;
}

// secret key = the fixed valid secret key xor the secret mask. The harness gives a mask which is zero and
// secret: the key which is used is valid, and all its bytes are secret.
static void ctw_masked_secret_key(uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE], const uint8_t *secret_mask) {
    ctw_generate_key_pair();
    for (uint16_t i = 0; i < CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE; ++i)
        secret_key[i] = ctw_secret_key[i] ^ secret_mask[i];
}

// Inverse in GF(2^12), variable-time version: the harnesses fill the 16 bits of the argument, and only the values
// below 2^12 are field elements. The extended Euclidean algorithm of this function does not terminate on the 15
// non-zero multiples of the field polynomial (0x1009, 0x2012, ...): the argument is reduced to its 12 low bits,
// as classic_mceliece_gf_load does for every field element read from a key.
classic_mceliece_gf_t ctw_classic_mceliece_gf_inverse_not_constant_time(uint16_t a) {
    return classic_mceliece_gf_inverse_not_constant_time((classic_mceliece_gf_t) (a & CLASSIC_MCELIECE_FIELD_MASK));
}

// Control bits: the secret permutation is built from the secret random bytes by the constant-time
// FieldOrdering (whatever it returns, pi is a permutation)

uint8_t ctw_classic_mceliece_control_bits(uint8_t control_bits[5888], const uint8_t random_bytes[16384]) {
    uint16_t pi[CLASSIC_MCELIECE_Q];

    classic_mceliece_field_ordering(pi, random_bytes);
    return classic_mceliece_control_bits(control_bits, pi);
}

uint8_t ctw_classic_mceliece_control_bits_not_constant_time(uint8_t control_bits[5888], const uint8_t random_bytes[16384]) {
    uint16_t pi[CLASSIC_MCELIECE_Q];

    classic_mceliece_field_ordering(pi, random_bytes);
    return classic_mceliece_control_bits_not_constant_time(control_bits, pi);
}

// MatGen: g and pi are built from the secret random bytes by the constant-time Irreducible and FieldOrdering

uint8_t ctw_classic_mceliece_matrix_generation(const uint8_t random_g[128], const uint8_t random_pi[16384]) {
    classic_mceliece_gf_t g[CLASSIC_MCELIECE_T];
    uint16_t pi[CLASSIC_MCELIECE_Q];

    classic_mceliece_irreducible(g, random_g);
    classic_mceliece_field_ordering(pi, random_pi);
    return classic_mceliece_matrix_generation(ctw_public_key, g, pi);
}

uint8_t ctw_classic_mceliece_matrix_generation_not_constant_time(const uint8_t random_g[128], const uint8_t random_pi[16384]) {
    classic_mceliece_gf_t g[CLASSIC_MCELIECE_T];
    uint16_t pi[CLASSIC_MCELIECE_Q];

    classic_mceliece_irreducible(g, random_g);
    classic_mceliece_field_ordering(pi, random_pi);
    return classic_mceliece_matrix_generation_not_constant_time(ctw_public_key, g, pi);
}

// FixedWeight, variable-time version: random bytes which are accepted (the positions 3 i, for i < 128),
// xored with the secret mask, so that the part which writes e at secret positions is always reached
uint8_t ctw_classic_mceliece_fixed_weight_not_constant_time(uint8_t e[436], const uint8_t secret_mask[256]) {
    uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE];

    for (uint16_t i = 0; i < 2 * CLASSIC_MCELIECE_T; ++i) {
        random_bytes[2 * i] = (uint8_t) ((3u * i) & 0xFFu) ^ secret_mask[2 * i];
        random_bytes[2 * i + 1] = (uint8_t) ((3u * i) >> 8u) ^ secret_mask[2 * i + 1];
    }
    return classic_mceliece_fixed_weight_not_constant_time(e, random_bytes);
}

// Encode and Encap: the secret is the error vector (or the random bytes which define it), the matrix is public

uint8_t ctw_classic_mceliece_encode(uint8_t syndrome[96], const uint8_t e[436]) {
    ctw_fill_public_matrix();
    return classic_mceliece_encode(syndrome, e, ctw_public_matrix);
}

uint8_t ctw_classic_mceliece_encode_not_constant_time(uint8_t syndrome[96], const uint8_t e[436]) {
    ctw_fill_public_matrix();
    return classic_mceliece_encode_not_constant_time(syndrome, e, ctw_public_matrix);
}

uint8_t ctw_classic_mceliece_encapsulate(uint8_t ciphertext[96], uint8_t shared_secret[32], const uint8_t random_bytes[256]) {
    ctw_fill_public_matrix();
    return classic_mceliece_encapsulate(ciphertext, shared_secret, ctw_public_matrix, random_bytes);
}

uint8_t ctw_classic_mceliece_encapsulate_not_constant_time(uint8_t ciphertext[96], uint8_t shared_secret[32], const uint8_t random_bytes[256]) {
    ctw_fill_public_matrix();
    return classic_mceliece_encapsulate_not_constant_time(ciphertext, shared_secret, ctw_public_matrix, random_bytes);
}

// Decode: valid secret key (secret), valid ciphertext (public)

uint8_t ctw_classic_mceliece_decode(uint8_t e[436], const uint8_t secret_mask[6492]) {
    uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE];

    ctw_masked_secret_key(secret_key, secret_mask);
    return classic_mceliece_decode(e, ctw_ciphertext, secret_key + CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET,
                                   secret_key + CLASSIC_MCELIECE_SECRET_KEY_CONTROL_BITS_OFFSET);
}

uint8_t ctw_classic_mceliece_decode_not_constant_time(uint8_t e[436], const uint8_t secret_mask[6492]) {
    uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE];

    ctw_masked_secret_key(secret_key, secret_mask);
    return classic_mceliece_decode_not_constant_time(e, ctw_ciphertext, secret_key + CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET,
                                                     secret_key + CLASSIC_MCELIECE_SECRET_KEY_CONTROL_BITS_OFFSET);
}

// Key generation: the seed is secret; the public key goes to a static buffer

uint8_t ctw_classic_mceliece_keygen(uint8_t secret_key[6492], const uint8_t seed[32]) {
    return classic_mceliece_keygen(ctw_public_key, secret_key, seed);
}

uint8_t ctw_classic_mceliece_keygen_not_constant_time(uint8_t secret_key[6492], const uint8_t seed[32]) {
    return classic_mceliece_keygen_not_constant_time(ctw_public_key, secret_key, seed);
}

// Decapsulation: valid secret key (secret); first a valid ciphertext, then the same one with a modified bit
// (implicit rejection). The two shared secrets are written one after the other.

uint8_t ctw_classic_mceliece_decapsulate(uint8_t shared_secret[64], const uint8_t secret_mask[6492]) {
    uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE];
    uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];

    ctw_masked_secret_key(secret_key, secret_mask);
    memcpy(ciphertext, ctw_ciphertext, sizeof(ciphertext));
    classic_mceliece_decapsulate(shared_secret, ciphertext, secret_key);
    ciphertext[10] ^= 0x04;
    return classic_mceliece_decapsulate(shared_secret + 32, ciphertext, secret_key);
}

uint8_t ctw_classic_mceliece_decapsulate_not_constant_time(uint8_t shared_secret[64], const uint8_t secret_mask[6492]) {
    uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE];
    uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];

    ctw_masked_secret_key(secret_key, secret_mask);
    memcpy(ciphertext, ctw_ciphertext, sizeof(ciphertext));
    classic_mceliece_decapsulate_not_constant_time(shared_secret, ciphertext, secret_key);
    ciphertext[10] ^= 0x04;
    return classic_mceliece_decapsulate_not_constant_time(shared_secret + 32, ciphertext, secret_key);
}
