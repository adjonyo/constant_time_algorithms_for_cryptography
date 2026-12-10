#include "ctw_hqc.h"
#include "ctw_hqc_data.h"

// hqc_vector_t is a structure which only contains an array of HQC_VECTOR_WORD_SIZE words
#define VECTOR(words) ((hqc_vector_t *) (words))
#define CONST_VECTOR(words) ((const hqc_vector_t *) (words))

// SHAKE256(seed), ready to be squeezed, as the scheme does with its secret seeds
static void ctw_hqc_xof(sha3_context_t *xof, const uint8_t seed[HQC_SEED_BYTE_SIZE]) {
    sha3_init(xof, SHA3_SHAKE256_RATE);
    sha3_absorb(xof, seed, HQC_SEED_BYTE_SIZE);
    sha3_finalize(xof, SHA3_DOMAIN_SHAKE);
}

// fixed values of the random inputs of the encapsulation, for the wrapper of the decapsulation
static const uint8_t ctw_hqc_message[HQC_K] = {
    0x1A, 0x9F, 0xBC, 0xBC, 0x8D, 0xA3, 0x6D, 0xFF, 0x2A, 0xBE, 0x20, 0x32, 0x96, 0x17, 0x0F, 0xDB
};
static const uint8_t ctw_hqc_salt[HQC_SALT_BYTE_SIZE] = {
    0xB7, 0x63, 0x31, 0xBA, 0xAC, 0xC5, 0x0F, 0xA4, 0x9A, 0x1D, 0xF7, 0xB2, 0x92, 0x82, 0xCC, 0x72
};

// weight used for the samplers alone. It is a public parameter of the samplers: with the weights of the scheme
// (67 and 76) the constant-time samplers execute more than 10^6 instructions, the maximal length of a path in
// the configuration of Binsec. The real weights are exercised, with Timecop, by the targets of the scheme.
#define CTW_HQC_WEIGHT 40u

#define CTW_HQC_DEFINE(S) \
    /* c = a * b: a is the secret operand (any vector of n bits), b is public */ \
    uint8_t ctw_hqc_vector_multiply##S(uint64_t *c, uint64_t *a, const uint64_t *b) { \
        hqc_vector_t dense; \
        /* both operands must have n bits: the unused bits of the last word are cleared */ \
        a[HQC_VECTOR_WORD_SIZE - 1] &= 0x1Fu; \
        for (uint16_t i = 0; i < HQC_VECTOR_WORD_SIZE; ++i) \
            dense.words[i] = b[i]; \
        dense.words[HQC_VECTOR_WORD_SIZE - 1] &= 0x1Fu; \
        return hqc_vector_multiply##S(VECTOR(c), CONST_VECTOR(a), &dense); \
    } \
    /* the positions must be smaller than n: each of them is derived from 32 secret bits by a multiplication */ \
    /* and a shift, as the sampler without rejection does (no division, no branch) */ \
    uint8_t ctw_hqc_vector_from_support##S(uint64_t *a, const uint32_t *raw_positions) { \
        uint32_t support[HQC_OMEGA_R]; \
        for (uint16_t i = 0; i < HQC_OMEGA_R; ++i) \
            support[i] = (uint32_t) (((uint64_t) raw_positions[i] * HQC_N) >> 32u); \
        return hqc_vector_from_support##S(VECTOR(a), support, HQC_OMEGA_R); \
    } \
    /* sampler of the vectors x and y of the secret key, from a secret seed */ \
    uint8_t ctw_hqc_sample_fixed_weight_with_rejection##S(uint64_t *a, const uint8_t *seed) { \
        sha3_context_t xof; \
        ctw_hqc_xof(&xof, seed); \
        return hqc_sample_fixed_weight_with_rejection##S(VECTOR(a), &xof, CTW_HQC_WEIGHT); \
    } \
    /* sampler of the vectors r1, r2 and e of the encryption, from a secret seed */ \
    uint8_t ctw_hqc_sample_fixed_weight##S(uint64_t *a, const uint8_t *seed) { \
        sha3_context_t xof; \
        ctw_hqc_xof(&xof, seed); \
        return hqc_sample_fixed_weight##S(VECTOR(a), &xof, CTW_HQC_WEIGHT); \
    } \
    uint8_t ctw_hqc_reed_muller_encode##S(uint64_t *codeword, const uint8_t *message) { \
        return hqc_reed_muller_encode##S(VECTOR(codeword), message); \
    } \
    uint8_t ctw_hqc_reed_muller_decode##S(uint8_t *message, uint64_t *received) { \
        received[HQC_CODEWORD_WORD_SIZE] = 0; \
        return hqc_reed_muller_decode##S(message, CONST_VECTOR(received)); \
    } \
    uint8_t ctw_hqc_code_encode##S(uint64_t *codeword, const uint8_t *message) { \
        return hqc_code_encode##S(VECTOR(codeword), message); \
    } \
    uint8_t ctw_hqc_code_decode##S(uint8_t *message, uint64_t *received) { \
        received[HQC_CODEWORD_WORD_SIZE] = 0; \
        return hqc_code_decode##S(message, CONST_VECTOR(received)); \
    } \
    /* encryption of a secret message with the secret randomness theta, for a fixed public key */ \
    uint8_t ctw_hqc_pke_encrypt##S(uint64_t *u, uint64_t *v, const uint8_t *message, const uint8_t *theta) { \
        return hqc_pke_encrypt##S(VECTOR(u), VECTOR(v), ctw_hqc_public_key, message, theta); \
    } \
    /* decryption of a fixed ciphertext with a secret decryption key (any 32 bytes are a valid key). */ \
    /* The ciphertext was not made for this key: the decoders receive a word with many errors */ \
    uint8_t ctw_hqc_pke_decrypt##S(uint8_t *message, const uint8_t *decryption_key) { \
        hqc_vector_t u, v; \
        hqc_vector_from_bytes(&u, ctw_hqc_ciphertext, HQC_N); \
        hqc_vector_from_bytes(&v, ctw_hqc_ciphertext + HQC_VECTOR_BYTE_SIZE, HQC_N1N2); \
        return hqc_pke_decrypt##S(message, decryption_key, &u, &v); \
    } \
    /* encapsulation with the secret random values (message, salt), for a fixed public key */ \
    uint8_t ctw_hqc_kem_encapsulate##S(uint8_t *shared_secret, uint8_t *ciphertext, const uint8_t *message, const uint8_t *salt) { \
        return hqc_kem_encapsulate##S(shared_secret, ciphertext, ctw_hqc_public_key, message, salt); \
    } \
    /* decapsulation with a secret key. The ciphertext must be valid for this key, which is itself secret: */ \
    /* the wrapper generates the key pair from the secret seed and encapsulates to it (with the constant-time */ \
    /* functions), then decapsulates the valid ciphertext, and the same ciphertext with one bit flipped */ \
    uint8_t ctw_hqc_kem_decapsulate##S(uint8_t *shared_secret, uint8_t *rejected_shared_secret, const uint8_t *seed) { \
        uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE], secret_key[HQC_SECRET_KEY_BYTE_SIZE]; \
        uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE], encapsulated[HQC_SHARED_SECRET_BYTE_SIZE]; \
        hqc_kem_keygen(public_key, secret_key, seed); \
        hqc_kem_encapsulate(encapsulated, ciphertext, public_key, ctw_hqc_message, ctw_hqc_salt); \
        hqc_kem_decapsulate##S(shared_secret, secret_key, ciphertext); \
        ciphertext[10] ^= 0x01u; \
        return hqc_kem_decapsulate##S(rejected_shared_secret, secret_key, ciphertext); \
    }

CTW_HQC_DEFINE()
CTW_HQC_DEFINE(_not_constant_time)

// functions without variable-time sibling

uint8_t ctw_hqc_vector_add(uint64_t *c, const uint64_t *a, const uint64_t *b) {
    return hqc_vector_add(VECTOR(c), CONST_VECTOR(a), CONST_VECTOR(b));
}

uint8_t ctw_hqc_vector_from_bytes(uint64_t *a, const uint8_t *bytes) {
    return hqc_vector_from_bytes(VECTOR(a), bytes, HQC_N);
}

uint8_t ctw_hqc_vector_to_bytes(uint8_t *bytes, const uint64_t *a) {
    return hqc_vector_to_bytes(bytes, CONST_VECTOR(a), HQC_VECTOR_BYTE_SIZE);
}
