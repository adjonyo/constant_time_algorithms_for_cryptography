#include <main/constants.h>

#include "symmetric.h"
#include "../utils/utils.h"

// GCM (SP 800-38D): encryption in counter mode, authentication with the polynomial hash GHASH.
// The tag has 16 bytes.

// The secret-dependent building blocks used by the mode: the constant-time ones, or their variable-time counterparts.
// Which of the two tables is used is a public choice of the caller.
typedef struct {
    uint8_t (*encrypt_block)(uint8_t *, const uint8_t *, const symmetric_aes_key_t *);
    uint8_t (*ghash_update)(uint8_t *, const uint8_t *, const uint8_t *, size_t);
} symmetric_gcm_operations_t;

// Multiplication in GF(2^128)

static uint64_t symmetric_load_uint64_t(const uint8_t bytes[8]) {
    uint64_t a = 0;

    for (uint8_t i = 0; i < 8; ++i)
        a = (a << 8u) | bytes[i];
    return a;
}

static void symmetric_store_uint64_t(uint8_t bytes[8], uint64_t a) {
    for (uint8_t i = 0; i < 8; ++i)
        bytes[i] = (uint8_t) (a >> (56u - 8u * i));
}

// return
//  0xFFFFFFFFFFFFFFFF, if bit != 0
//  0x0000000000000000, if bit == 0
static uint64_t symmetric_mask_uint64_t(uint64_t bit) {
    uint64_t mask = utils_mask_uint32_t((uint32_t) bit);

    return mask | (mask << 32u);
}

// the polynomial x^128 + x^7 + x^2 + x + 1, without its leading term, in the bit order of GCM
#define SYMMETRIC_GF128_MODULUS 0xE100000000000000ull

// z = x * y in GF(2^128).
// In GCM the bit 0 of a block, the most significant bit of its first byte, is the coefficient of degree 0:
// multiplying by the indeterminate is a shift to the right.
// The 128 iterations do the same operations for all the inputs: the addition of v is masked by the current bit of x,
// and the reduction of v by the bit which the shift pushes out.
uint8_t symmetric_gf128_multiply(uint8_t z[16], const uint8_t x[16], const uint8_t y[16]) {
    uint64_t z_high = 0, z_low = 0;
    uint64_t v_high = symmetric_load_uint64_t(y), v_low = symmetric_load_uint64_t(y + 8);
    uint64_t mask;

    for (uint8_t i = 0; i < 128; ++i) {
        // z = z + v if the coefficient of degree i of x is 1
        mask = symmetric_mask_uint64_t(((uint64_t) x[i / 8u] >> (7u - i % 8u)) & 0x1u);
        z_high ^= v_high & mask;
        z_low ^= v_low & mask;
        // v = v * (the indeterminate), reduced
        mask = symmetric_mask_uint64_t(v_low & 0x1u);
        v_low = (v_low >> 1u) | (v_high << 63u);
        v_high = (v_high >> 1u) ^ (mask & SYMMETRIC_GF128_MODULUS);
    }
    symmetric_store_uint64_t(z, z_high);
    symmetric_store_uint64_t(z + 8, z_low);
    utils_secure_zero(&v_high, sizeof(v_high));
    utils_secure_zero(&v_low, sizeof(v_low));
    utils_secure_zero(&z_high, sizeof(z_high));
    utils_secure_zero(&z_low, sizeof(z_low));
    return SUCCESS;
}

// GHASH

// y = (y + block) * h for each block of 16 bytes of data; the last block is completed with zeros.
// h, the encryption of the zero block, is secret: who knows it can forge tags.
uint8_t symmetric_ghash_update(uint8_t y[16], const uint8_t h[16], const uint8_t *data, size_t data_len) {
    for (size_t offset = 0; offset < data_len; offset += 16) {
        for (size_t i = 0; i < 16 && offset + i < data_len; ++i)
            y[i] ^= data[offset + i];
        symmetric_gf128_multiply(y, y, h);
    }
    return SUCCESS;
}

static const symmetric_gcm_operations_t symmetric_gcm_constant_time_operations = {
        symmetric_aes_encrypt_block, symmetric_ghash_update
};

// The mode

// the block which closes the input of GHASH: the two lengths, in bits, as integers of 64 bits
static void symmetric_gcm_lengths_block(uint8_t block[16], size_t first_len, size_t second_len) {
    symmetric_store_uint64_t(block, (uint64_t) first_len * 8u);
    symmetric_store_uint64_t(block + 8, (uint64_t) second_len * 8u);
}

// compute the key h of GHASH and the first counter block j0. The initialisation vector is public.
static void symmetric_gcm_setup(uint8_t h[16], uint8_t j0[16], const symmetric_aes_key_t *expanded_key,
                                const uint8_t *iv, size_t iv_len, const symmetric_gcm_operations_t *operations) {
    uint8_t block[16] = {0};

    operations->encrypt_block(h, block, expanded_key);
    for (uint8_t i = 0; i < 16; ++i)
        j0[i] = 0;
    if (iv_len == SYMMETRIC_GCM_IV_BYTE_SIZE) {
        for (uint8_t i = 0; i < SYMMETRIC_GCM_IV_BYTE_SIZE; ++i)
            j0[i] = iv[i];
        j0[15] = 1;
    } else {
        operations->ghash_update(j0, h, iv, iv_len);
        symmetric_gcm_lengths_block(block, 0, iv_len);
        operations->ghash_update(j0, h, block, 16);
    }
}

// tag = GHASH(associated data, ciphertext, lengths) + encryption of j0
static void symmetric_gcm_tag(uint8_t tag[SYMMETRIC_GCM_TAG_BYTE_SIZE], const symmetric_aes_key_t *expanded_key,
                              const uint8_t h[16], const uint8_t j0[16],
                              const uint8_t *associated_data, size_t associated_data_len,
                              const uint8_t *ciphertext, size_t len, const symmetric_gcm_operations_t *operations) {
    uint8_t s[16] = {0};
    uint8_t block[16];

    operations->ghash_update(s, h, associated_data, associated_data_len);
    operations->ghash_update(s, h, ciphertext, len);
    symmetric_gcm_lengths_block(block, associated_data_len, len);
    operations->ghash_update(s, h, block, 16);
    operations->encrypt_block(block, j0, expanded_key);
    for (uint8_t i = 0; i < 16; ++i)
        tag[i] = (uint8_t) (s[i] ^ block[i]);
    utils_secure_zero(s, sizeof(s));
    utils_secure_zero(block, sizeof(block));
}

// output = (input XOR keystream) AND mask. The counter starts from j0 + 1, and only its last 32 bits are incremented.
// The counter is public.
static void symmetric_gcm_ctr(uint8_t *output, const uint8_t *input, size_t len, const symmetric_aes_key_t *expanded_key,
                              const uint8_t j0[16], uint8_t mask, const symmetric_gcm_operations_t *operations) {
    uint8_t counter[16], keystream[16];

    for (uint8_t i = 0; i < 16; ++i)
        counter[i] = j0[i];
    for (size_t offset = 0; offset < len; offset += 16) {
        symmetric_aes_ctr_increment(counter + 12, 4);
        operations->encrypt_block(keystream, counter, expanded_key);
        for (size_t i = 0; i < 16 && offset + i < len; ++i)
            output[offset + i] = (uint8_t) ((uint8_t) (input[offset + i] ^ keystream[i]) & mask);
    }
    utils_secure_zero(keystream, sizeof(keystream));
}

static void symmetric_aes_gcm_encrypt_with(uint8_t *ciphertext, uint8_t tag[SYMMETRIC_GCM_TAG_BYTE_SIZE],
                                           const symmetric_aes_key_t *expanded_key, const uint8_t *iv, size_t iv_len,
                                           const uint8_t *associated_data, size_t associated_data_len,
                                           const uint8_t *plaintext, size_t len,
                                           const symmetric_gcm_operations_t *operations) {
    uint8_t h[16], j0[16];

    symmetric_gcm_setup(h, j0, expanded_key, iv, iv_len, operations);
    symmetric_gcm_ctr(ciphertext, plaintext, len, expanded_key, j0, 0xFFu, operations);
    symmetric_gcm_tag(tag, expanded_key, h, j0, associated_data, associated_data_len, ciphertext, len, operations);
    utils_secure_zero(h, sizeof(h));
}

uint8_t symmetric_aes_gcm_encrypt(uint8_t *ciphertext, uint8_t tag[SYMMETRIC_GCM_TAG_BYTE_SIZE],
                                  const symmetric_aes_key_t *expanded_key, const uint8_t *iv, size_t iv_len,
                                  const uint8_t *associated_data, size_t associated_data_len,
                                  const uint8_t *plaintext, size_t len) {
    symmetric_aes_gcm_encrypt_with(ciphertext, tag, expanded_key, iv, iv_len, associated_data, associated_data_len,
                                   plaintext, len, &symmetric_gcm_constant_time_operations);
    return SUCCESS;
}

// The tag is verified before anything is decrypted, and the result of the verification is never used in a branch:
// the comparison reads the 16 bytes of the two tags, and each byte of the output is masked with the result.
// With a wrong tag the output is all zeros, and the function has executed the same instructions as with a valid one.
uint8_t symmetric_aes_gcm_decrypt(uint8_t *plaintext, const symmetric_aes_key_t *expanded_key,
                                  const uint8_t *iv, size_t iv_len,
                                  const uint8_t *associated_data, size_t associated_data_len,
                                  const uint8_t *ciphertext, size_t len, const uint8_t tag[SYMMETRIC_GCM_TAG_BYTE_SIZE]) {
    uint8_t h[16], j0[16], expected_tag[SYMMETRIC_GCM_TAG_BYTE_SIZE];
    uint8_t different;
    uint32_t valid_mask;

    symmetric_gcm_setup(h, j0, expanded_key, iv, iv_len, &symmetric_gcm_constant_time_operations);
    symmetric_gcm_tag(expected_tag, expanded_key, h, j0, associated_data, associated_data_len, ciphertext, len,
                      &symmetric_gcm_constant_time_operations);
    // different is 0 if the two tags are equal, nonzero otherwise
    different = (uint8_t) constant_time_memcmp(tag, expected_tag, SYMMETRIC_GCM_TAG_BYTE_SIZE);
    valid_mask = ~utils_mask_uint32_t(different);
    symmetric_gcm_ctr(plaintext, ciphertext, len, expanded_key, j0, (uint8_t) valid_mask,
                      &symmetric_gcm_constant_time_operations);
    utils_secure_zero(h, sizeof(h));
    utils_secure_zero(expected_tag, sizeof(expected_tag));
    // SUCCESS is 1 and FAILURE is 0
    return (uint8_t) (valid_mask & SUCCESS);
}

// Variable-time counterparts

// NOT CONSTANT TIME: this is the multiplication as the specification of GCM writes it, with two branches per
// iteration: one on a bit of x, one on the bit of v which the shift pushes out. The sequence of taken branches
// (visible to a branch predictor) is the operand x, and the number of additions is its weight.
// In GHASH the operands are the hash key h and the running state: both are secret.
uint8_t symmetric_gf128_multiply_not_constant_time(uint8_t z[16], const uint8_t x[16], const uint8_t y[16]) {
    uint64_t z_high = 0, z_low = 0;
    uint64_t v_high = symmetric_load_uint64_t(y), v_low = symmetric_load_uint64_t(y + 8);

    for (uint8_t i = 0; i < 128; ++i) {
        if ((x[i / 8u] >> (7u - i % 8u)) & 0x1u) {
            z_high ^= v_high;
            z_low ^= v_low;
        }
        if (v_low & 0x1u) {
            v_low = (v_low >> 1u) | (v_high << 63u);
            v_high = (v_high >> 1u) ^ SYMMETRIC_GF128_MODULUS;
        } else {
            v_low = (v_low >> 1u) | (v_high << 63u);
            v_high = v_high >> 1u;
        }
    }
    symmetric_store_uint64_t(z, z_high);
    symmetric_store_uint64_t(z + 8, z_low);
    return SUCCESS;
}

// NOT CONSTANT TIME: every block is multiplied by the hash key with the branching multiplication.
uint8_t symmetric_ghash_update_not_constant_time(uint8_t y[16], const uint8_t h[16], const uint8_t *data, size_t data_len) {
    for (size_t offset = 0; offset < data_len; offset += 16) {
        for (size_t i = 0; i < 16 && offset + i < data_len; ++i)
            y[i] ^= data[offset + i];
        symmetric_gf128_multiply_not_constant_time(y, y, h);
    }
    return SUCCESS;
}

static const symmetric_gcm_operations_t symmetric_gcm_variable_time_operations = {
        symmetric_aes_encrypt_block_not_constant_time, symmetric_ghash_update_not_constant_time
};

// NOT CONSTANT TIME: the blocks are encrypted with the table of the S-box read at secret addresses (cache timing),
// and the tag is computed with the branching multiplication in GF(2^128).
uint8_t symmetric_aes_gcm_encrypt_not_constant_time(uint8_t *ciphertext, uint8_t tag[SYMMETRIC_GCM_TAG_BYTE_SIZE],
                                                    const symmetric_aes_key_t *expanded_key, const uint8_t *iv, size_t iv_len,
                                                    const uint8_t *associated_data, size_t associated_data_len,
                                                    const uint8_t *plaintext, size_t len) {
    symmetric_aes_gcm_encrypt_with(ciphertext, tag, expanded_key, iv, iv_len, associated_data, associated_data_len,
                                   plaintext, len, &symmetric_gcm_variable_time_operations);
    return SUCCESS;
}

// NOT CONSTANT TIME: the comparison of the tags stops at the first byte which differs, and its result is used in a
// branch. The execution time reveals how many leading bytes of the submitted tag are correct: an attacker who can
// submit forgeries finds the valid tag of a ciphertext of their choice one byte at a time, with at most 256 trials
// per byte. In addition, the expected tag is computed with the table of the S-box and the branching multiplication.
uint8_t symmetric_aes_gcm_decrypt_not_constant_time(uint8_t *plaintext, const symmetric_aes_key_t *expanded_key,
                                                    const uint8_t *iv, size_t iv_len,
                                                    const uint8_t *associated_data, size_t associated_data_len,
                                                    const uint8_t *ciphertext, size_t len,
                                                    const uint8_t tag[SYMMETRIC_GCM_TAG_BYTE_SIZE]) {
    uint8_t h[16], j0[16], expected_tag[SYMMETRIC_GCM_TAG_BYTE_SIZE];

    symmetric_gcm_setup(h, j0, expanded_key, iv, iv_len, &symmetric_gcm_variable_time_operations);
    symmetric_gcm_tag(expected_tag, expanded_key, h, j0, associated_data, associated_data_len, ciphertext, len,
                      &symmetric_gcm_variable_time_operations);
    if (utils_memcmp_not_constant_time(tag, expected_tag, SYMMETRIC_GCM_TAG_BYTE_SIZE) != 0) {
        for (size_t i = 0; i < len; ++i)
            plaintext[i] = 0;
        return FAILURE;
    }
    symmetric_gcm_ctr(plaintext, ciphertext, len, expanded_key, j0, 0xFFu, &symmetric_gcm_variable_time_operations);
    return SUCCESS;
}
