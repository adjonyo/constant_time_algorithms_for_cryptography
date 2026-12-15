#include <main/constants.h>

#include "symmetric.h"
#include "../utils/utils.h"

// AES (FIPS 197), encryption direction only: the counter mode, CTR_DRBG and GCM never decrypt a block.

// The secret-dependent building blocks used by the cipher, the counter mode and the generator:
// the constant-time ones, or their variable-time counterparts.
// Which of the two tables is used is a public choice of the caller.
typedef struct {
    uint8_t (*sbox)(uint8_t);
    uint8_t (*increment)(uint8_t *, uint8_t);
} symmetric_aes_operations_t;

// Arithmetic in GF(2^8)

// a * x in GF(2^8): shift, and subtract the modulus x^8 + x^4 + x^3 + x + 1 if the bit 8 is set
static uint8_t symmetric_aes_gf256_double(uint8_t a) {
    uint8_t mask = (uint8_t) utils_mask_uint32_t((uint32_t) a >> 7u);

    return (uint8_t) ((uint8_t) (a << 1u) ^ (uint8_t) (mask & 0x1Bu));
}

// a * b in GF(2^8), bit by bit: the same eight additions and doublings for all the inputs,
// each addition being masked by the corresponding bit of b
uint8_t symmetric_aes_gf256_multiply(uint8_t a, uint8_t b) {
    uint8_t product = 0;
    uint8_t mask;

    for (uint8_t i = 0; i < 8; ++i) {
        mask = (uint8_t) utils_mask_uint32_t(((uint32_t) b >> i) & 0x1u);
        product ^= (uint8_t) (a & mask);
        a = symmetric_aes_gf256_double(a);
    }
    return product;
}

// a^254 in GF(2^8): the inverse of a if a != 0, and 0 if a = 0, which is what the S-box needs.
// The exponent is public: the chain of 7 squarings and 4 multiplications is the same for all the inputs,
// and there is no special case for zero.
static uint8_t symmetric_aes_gf256_inverse(uint8_t a) {
    uint8_t a2, a3, a12, a15, a240, a252;

    a2 = symmetric_aes_gf256_multiply(a, a);
    a3 = symmetric_aes_gf256_multiply(a2, a);
    a12 = symmetric_aes_gf256_multiply(a3, a3);
    a12 = symmetric_aes_gf256_multiply(a12, a12);
    a15 = symmetric_aes_gf256_multiply(a12, a3);
    a240 = a15;
    for (uint8_t i = 0; i < 4; ++i)
        a240 = symmetric_aes_gf256_multiply(a240, a240);
    a252 = symmetric_aes_gf256_multiply(a240, a12);
    return symmetric_aes_gf256_multiply(a252, a2);
}

// S-box

static uint8_t symmetric_aes_rotate_left(uint8_t a, uint8_t n) {
    return (uint8_t) ((uint8_t) (a << n) | (uint8_t) (a >> (8u - n)));
}

// the S-box of AES, computed from its definition: no table, hence no address which depends on x
uint8_t symmetric_aes_sbox(uint8_t x) {
    uint8_t b = symmetric_aes_gf256_inverse(x);

    // affine map over GF(2)
    return (uint8_t) (b ^ symmetric_aes_rotate_left(b, 1) ^ symmetric_aes_rotate_left(b, 2)
                      ^ symmetric_aes_rotate_left(b, 3) ^ symmetric_aes_rotate_left(b, 4) ^ 0x63u);
}

// Counter

// counter = counter + 1 modulo 2^(8 len), most significant byte first.
// The carry is propagated through all the bytes, also when it is zero.
uint8_t symmetric_aes_ctr_increment(uint8_t *counter, uint8_t len) {
    uint16_t carry = 1;

    for (uint8_t i = len; i > 0; --i) {
        carry = (uint16_t) (carry + counter[i - 1]);
        counter[i - 1] = (uint8_t) carry;
        carry >>= 8u;
    }
    return SUCCESS;
}

static const symmetric_aes_operations_t symmetric_aes_constant_time_operations = {
        symmetric_aes_sbox, symmetric_aes_ctr_increment
};

// Key expansion

// number_of_key_words is 4, 6 or 8 (public)
static void symmetric_aes_key_expansion_with(symmetric_aes_key_t *expanded_key, const uint8_t *key, uint8_t number_of_key_words,
                                             const symmetric_aes_operations_t *operations) {
    uint8_t *w = expanded_key->round_keys;
    uint8_t temp[4];
    uint8_t first;
    // the round constant is public: the powers of x in GF(2^8)
    uint8_t round_constant = 0x01u;

    expanded_key->number_of_rounds = (uint8_t) (number_of_key_words + 6u);
    for (uint8_t i = 0; i < 4u * number_of_key_words; ++i)
        w[i] = key[i];
    // the word i is the word i - number_of_key_words plus a function of the word i - 1; i is public
    for (uint8_t i = number_of_key_words; i < 4u * (expanded_key->number_of_rounds + 1u); ++i) {
        for (uint8_t j = 0; j < 4; ++j)
            temp[j] = w[4u * (i - 1u) + j];
        if (i % number_of_key_words == 0) {
            // rotate the word by one byte, apply the S-box to its four bytes, add the round constant
            first = temp[0];
            temp[0] = (uint8_t) (operations->sbox(temp[1]) ^ round_constant);
            temp[1] = operations->sbox(temp[2]);
            temp[2] = operations->sbox(temp[3]);
            temp[3] = operations->sbox(first);
            round_constant = symmetric_aes_gf256_double(round_constant);
        } else if (number_of_key_words > 6 && i % number_of_key_words == 4) {
            for (uint8_t j = 0; j < 4; ++j)
                temp[j] = operations->sbox(temp[j]);
        }
        for (uint8_t j = 0; j < 4; ++j)
            w[4u * i + j] = (uint8_t) (w[4u * (i - number_of_key_words) + j] ^ temp[j]);
    }
    utils_secure_zero(temp, sizeof(temp));
    utils_secure_zero(&first, sizeof(first));
}

static uint8_t symmetric_aes_key_expansion_checked(symmetric_aes_key_t *expanded_key, const uint8_t *key, uint16_t key_bit_size,
                                                   const symmetric_aes_operations_t *operations) {
    // the size of the key is public
    if (key_bit_size != 128 && key_bit_size != 192 && key_bit_size != 256)
        return FAILURE;
    symmetric_aes_key_expansion_with(expanded_key, key, (uint8_t) (key_bit_size / 32u), operations);
    return SUCCESS;
}

uint8_t symmetric_aes_key_expansion(symmetric_aes_key_t *expanded_key, const uint8_t *key, uint16_t key_bit_size) {
    return symmetric_aes_key_expansion_checked(expanded_key, key, key_bit_size, &symmetric_aes_constant_time_operations);
}

// Encryption of a block

// The state is an array of 16 bytes: the byte in row r and column c is state[r + 4 c].
// The position of each byte, the number of rounds and the round index are public; the values of the bytes are secret.
static void symmetric_aes_encrypt_block_with(uint8_t ciphertext[SYMMETRIC_AES_BLOCK_BYTE_SIZE],
                                             const uint8_t plaintext[SYMMETRIC_AES_BLOCK_BYTE_SIZE],
                                             const symmetric_aes_key_t *expanded_key,
                                             const symmetric_aes_operations_t *operations) {
    const uint8_t *round_key = expanded_key->round_keys;
    uint8_t state[SYMMETRIC_AES_BLOCK_BYTE_SIZE], shifted[SYMMETRIC_AES_BLOCK_BYTE_SIZE];
    uint8_t a[4];
    uint8_t all;

    for (uint8_t i = 0; i < 16; ++i)
        state[i] = (uint8_t) (plaintext[i] ^ round_key[i]);
    for (uint8_t round = 1; round <= expanded_key->number_of_rounds; ++round) {
        round_key += SYMMETRIC_AES_BLOCK_BYTE_SIZE;
        // SubBytes and ShiftRows: the row r is rotated by r positions to the left
        for (uint8_t c = 0; c < 4; ++c) {
            for (uint8_t r = 0; r < 4; ++r)
                shifted[r + 4u * c] = operations->sbox(state[r + 4u * ((c + r) % 4u)]);
        }
        // MixColumns, in all the rounds but the last: each column is multiplied by the matrix
        // whose rows are the rotations of (2, 3, 1, 1), where 2 and 3 are the elements x and x + 1 of GF(2^8)
        if (round < expanded_key->number_of_rounds) {
            for (uint8_t c = 0; c < 4; ++c) {
                for (uint8_t r = 0; r < 4; ++r)
                    a[r] = shifted[r + 4u * c];
                all = (uint8_t) (a[0] ^ a[1] ^ a[2] ^ a[3]);
                for (uint8_t r = 0; r < 4; ++r)
                    shifted[r + 4u * c] = (uint8_t) (a[r] ^ all ^ symmetric_aes_gf256_double((uint8_t) (a[r] ^ a[(r + 1u) % 4u])));
            }
        }
        // AddRoundKey
        for (uint8_t i = 0; i < 16; ++i)
            state[i] = (uint8_t) (shifted[i] ^ round_key[i]);
    }
    for (uint8_t i = 0; i < 16; ++i)
        ciphertext[i] = state[i];
    utils_secure_zero(state, sizeof(state));
    utils_secure_zero(shifted, sizeof(shifted));
    utils_secure_zero(a, sizeof(a));
    utils_secure_zero(&all, sizeof(all));
}

uint8_t symmetric_aes_encrypt_block(uint8_t ciphertext[SYMMETRIC_AES_BLOCK_BYTE_SIZE],
                                    const uint8_t plaintext[SYMMETRIC_AES_BLOCK_BYTE_SIZE],
                                    const symmetric_aes_key_t *expanded_key) {
    symmetric_aes_encrypt_block_with(ciphertext, plaintext, expanded_key, &symmetric_aes_constant_time_operations);
    return SUCCESS;
}

// Counter mode (SP 800-38A)

// The counter block is public in the counter mode: it is sent with the ciphertext, or agreed in advance.
static void symmetric_aes_ctr_with(uint8_t *output, const uint8_t *input, size_t len, const symmetric_aes_key_t *expanded_key,
                                   const uint8_t counter_block[SYMMETRIC_AES_BLOCK_BYTE_SIZE],
                                   const symmetric_aes_operations_t *operations) {
    uint8_t counter[SYMMETRIC_AES_BLOCK_BYTE_SIZE], keystream[SYMMETRIC_AES_BLOCK_BYTE_SIZE];

    for (uint8_t i = 0; i < 16; ++i)
        counter[i] = counter_block[i];
    for (size_t offset = 0; offset < len; offset += SYMMETRIC_AES_BLOCK_BYTE_SIZE) {
        symmetric_aes_encrypt_block_with(keystream, counter, expanded_key, operations);
        operations->increment(counter, SYMMETRIC_AES_BLOCK_BYTE_SIZE);
        // the last block may be shorter: the length is public
        for (size_t i = 0; i < SYMMETRIC_AES_BLOCK_BYTE_SIZE && offset + i < len; ++i)
            output[offset + i] = (uint8_t) (input[offset + i] ^ keystream[i]);
    }
    utils_secure_zero(keystream, sizeof(keystream));
}

uint8_t symmetric_aes_ctr(uint8_t *output, const uint8_t *input, size_t len, const symmetric_aes_key_t *expanded_key,
                          const uint8_t counter_block[SYMMETRIC_AES_BLOCK_BYTE_SIZE]) {
    symmetric_aes_ctr_with(output, input, len, expanded_key, counter_block, &symmetric_aes_constant_time_operations);
    return SUCCESS;
}

// CTR_DRBG (SP 800-90A, section 10.2.1), with AES-256 and without derivation function

// CTR_DRBG_Update: replace the key and v by the encryption of the next three values of the counter v,
// to which provided_data (48 bytes, or NULL) is added. Here v is secret: it is half of the state of the generator.
static void symmetric_ctr_drbg_update_with(symmetric_ctr_drbg_t *drbg, const uint8_t *provided_data,
                                           const symmetric_aes_operations_t *operations) {
    symmetric_aes_key_t expanded_key;
    uint8_t temp[SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE];

    symmetric_aes_key_expansion_with(&expanded_key, drbg->key, 8, operations);
    for (uint8_t i = 0; i < 3; ++i) {
        operations->increment(drbg->v, SYMMETRIC_AES_BLOCK_BYTE_SIZE);
        symmetric_aes_encrypt_block_with(temp + SYMMETRIC_AES_BLOCK_BYTE_SIZE * i, drbg->v, &expanded_key, operations);
    }
    if (provided_data != NULL) {
        for (uint8_t i = 0; i < SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE; ++i)
            temp[i] ^= provided_data[i];
    }
    for (uint8_t i = 0; i < SYMMETRIC_CTR_DRBG_KEY_BYTE_SIZE; ++i)
        drbg->key[i] = temp[i];
    for (uint8_t i = 0; i < SYMMETRIC_AES_BLOCK_BYTE_SIZE; ++i)
        drbg->v[i] = temp[SYMMETRIC_CTR_DRBG_KEY_BYTE_SIZE + i];
    utils_secure_zero(&expanded_key, sizeof(expanded_key));
    utils_secure_zero(temp, sizeof(temp));
}

// CTR_DRBG_Instantiate: the seed is the entropy, to which the personalization string is added if there is one
static void symmetric_ctr_drbg_instantiate_with(symmetric_ctr_drbg_t *drbg,
                                                const uint8_t entropy[SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE],
                                                const uint8_t *personalization,
                                                const symmetric_aes_operations_t *operations) {
    uint8_t seed_material[SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE];

    for (uint8_t i = 0; i < SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE; ++i)
        seed_material[i] = entropy[i];
    // whether there is a personalization string is public
    if (personalization != NULL) {
        for (uint8_t i = 0; i < SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE; ++i)
            seed_material[i] ^= personalization[i];
    }
    for (uint8_t i = 0; i < SYMMETRIC_CTR_DRBG_KEY_BYTE_SIZE; ++i)
        drbg->key[i] = 0;
    for (uint8_t i = 0; i < SYMMETRIC_AES_BLOCK_BYTE_SIZE; ++i)
        drbg->v[i] = 0;
    symmetric_ctr_drbg_update_with(drbg, seed_material, operations);
    drbg->reseed_counter = 1;
    utils_secure_zero(seed_material, sizeof(seed_material));
}

// CTR_DRBG_Generate: the output is the encryption of the successive values of the counter v.
// The state is then replaced, so that a later compromise of the state does not reveal this output.
static void symmetric_ctr_drbg_generate_with(symmetric_ctr_drbg_t *drbg, uint8_t *output, size_t output_len,
                                             const symmetric_aes_operations_t *operations) {
    symmetric_aes_key_t expanded_key;
    uint8_t block[SYMMETRIC_AES_BLOCK_BYTE_SIZE];

    symmetric_aes_key_expansion_with(&expanded_key, drbg->key, 8, operations);
    for (size_t offset = 0; offset < output_len; offset += SYMMETRIC_AES_BLOCK_BYTE_SIZE) {
        operations->increment(drbg->v, SYMMETRIC_AES_BLOCK_BYTE_SIZE);
        symmetric_aes_encrypt_block_with(block, drbg->v, &expanded_key, operations);
        // the number of requested bytes is public
        for (size_t i = 0; i < SYMMETRIC_AES_BLOCK_BYTE_SIZE && offset + i < output_len; ++i)
            output[offset + i] = block[i];
    }
    symmetric_ctr_drbg_update_with(drbg, NULL, operations);
    drbg->reseed_counter++;
    utils_secure_zero(&expanded_key, sizeof(expanded_key));
    utils_secure_zero(block, sizeof(block));
}

uint8_t symmetric_ctr_drbg_instantiate(symmetric_ctr_drbg_t *drbg, const uint8_t entropy[SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE],
                                       const uint8_t *personalization) {
    symmetric_ctr_drbg_instantiate_with(drbg, entropy, personalization, &symmetric_aes_constant_time_operations);
    return SUCCESS;
}

uint8_t symmetric_ctr_drbg_generate(symmetric_ctr_drbg_t *drbg, uint8_t *output, size_t output_len) {
    symmetric_ctr_drbg_generate_with(drbg, output, output_len, &symmetric_aes_constant_time_operations);
    return SUCCESS;
}

// Variable-time counterparts

// NOT CONSTANT TIME: there is one branch per bit of b, and one per doubling of a.
// The sequence of taken branches (visible to a branch predictor) is b itself, and the reductions reveal bits of a.
uint8_t symmetric_aes_gf256_multiply_not_constant_time(uint8_t a, uint8_t b) {
    uint8_t product = 0;

    for (uint8_t i = 0; i < 8; ++i) {
        if ((b >> i) & 0x1u)
            product ^= a;
        if (a & 0x80u)
            a = (uint8_t) ((uint8_t) (a << 1u) ^ 0x1Bu);
        else
            a = (uint8_t) (a << 1u);
    }
    return product;
}

static const uint8_t symmetric_aes_sbox_table[256] = {
        0x63, 0x7C, 0x77, 0x7B, 0xF2, 0x6B, 0x6F, 0xC5, 0x30, 0x01, 0x67, 0x2B, 0xFE, 0xD7, 0xAB, 0x76,
        0xCA, 0x82, 0xC9, 0x7D, 0xFA, 0x59, 0x47, 0xF0, 0xAD, 0xD4, 0xA2, 0xAF, 0x9C, 0xA4, 0x72, 0xC0,
        0xB7, 0xFD, 0x93, 0x26, 0x36, 0x3F, 0xF7, 0xCC, 0x34, 0xA5, 0xE5, 0xF1, 0x71, 0xD8, 0x31, 0x15,
        0x04, 0xC7, 0x23, 0xC3, 0x18, 0x96, 0x05, 0x9A, 0x07, 0x12, 0x80, 0xE2, 0xEB, 0x27, 0xB2, 0x75,
        0x09, 0x83, 0x2C, 0x1A, 0x1B, 0x6E, 0x5A, 0xA0, 0x52, 0x3B, 0xD6, 0xB3, 0x29, 0xE3, 0x2F, 0x84,
        0x53, 0xD1, 0x00, 0xED, 0x20, 0xFC, 0xB1, 0x5B, 0x6A, 0xCB, 0xBE, 0x39, 0x4A, 0x4C, 0x58, 0xCF,
        0xD0, 0xEF, 0xAA, 0xFB, 0x43, 0x4D, 0x33, 0x85, 0x45, 0xF9, 0x02, 0x7F, 0x50, 0x3C, 0x9F, 0xA8,
        0x51, 0xA3, 0x40, 0x8F, 0x92, 0x9D, 0x38, 0xF5, 0xBC, 0xB6, 0xDA, 0x21, 0x10, 0xFF, 0xF3, 0xD2,
        0xCD, 0x0C, 0x13, 0xEC, 0x5F, 0x97, 0x44, 0x17, 0xC4, 0xA7, 0x7E, 0x3D, 0x64, 0x5D, 0x19, 0x73,
        0x60, 0x81, 0x4F, 0xDC, 0x22, 0x2A, 0x90, 0x88, 0x46, 0xEE, 0xB8, 0x14, 0xDE, 0x5E, 0x0B, 0xDB,
        0xE0, 0x32, 0x3A, 0x0A, 0x49, 0x06, 0x24, 0x5C, 0xC2, 0xD3, 0xAC, 0x62, 0x91, 0x95, 0xE4, 0x79,
        0xE7, 0xC8, 0x37, 0x6D, 0x8D, 0xD5, 0x4E, 0xA9, 0x6C, 0x56, 0xF4, 0xEA, 0x65, 0x7A, 0xAE, 0x08,
        0xBA, 0x78, 0x25, 0x2E, 0x1C, 0xA6, 0xB4, 0xC6, 0xE8, 0xDD, 0x74, 0x1F, 0x4B, 0xBD, 0x8B, 0x8A,
        0x70, 0x3E, 0xB5, 0x66, 0x48, 0x03, 0xF6, 0x0E, 0x61, 0x35, 0x57, 0xB9, 0x86, 0xC1, 0x1D, 0x9E,
        0xE1, 0xF8, 0x98, 0x11, 0x69, 0xD9, 0x8E, 0x94, 0x9B, 0x1E, 0x87, 0xE9, 0xCE, 0x55, 0x28, 0xDF,
        0x8C, 0xA1, 0x89, 0x0D, 0xBF, 0xE6, 0x42, 0x68, 0x41, 0x99, 0x2D, 0x0F, 0xB0, 0x54, 0xBB, 0x16
};

// NOT CONSTANT TIME: the secret byte x is used as an address in the table of the S-box.
// The table spans several lines of the cache: which line is loaded, hence the high bits of x, is visible to an
// attacker who shares the cache, and it changes the time of the access. In AES, x is a byte of the state,
// that is, in the first round, a byte of the plaintext XOR a byte of the key.
uint8_t symmetric_aes_sbox_not_constant_time(uint8_t x) {
    return symmetric_aes_sbox_table[x];
}

// NOT CONSTANT TIME: the loop stops at the first byte which does not produce a carry.
// The number of iterations is the number of trailing bytes of the counter equal to 0xFF, plus one.
// It matters when the counter is secret, as the value v of CTR_DRBG is.
uint8_t symmetric_aes_ctr_increment_not_constant_time(uint8_t *counter, uint8_t len) {
    for (uint8_t i = len; i > 0; --i) {
        if (counter[i - 1] == 0xFFu) {
            counter[i - 1] = 0x00u;
        } else {
            counter[i - 1]++;
            break;
        }
    }
    return SUCCESS;
}

static const symmetric_aes_operations_t symmetric_aes_variable_time_operations = {
        symmetric_aes_sbox_not_constant_time, symmetric_aes_ctr_increment_not_constant_time
};

// NOT CONSTANT TIME: the bytes of the key, and of the round keys derived from it, are used as addresses
// in the table of the S-box (cache timing).
uint8_t symmetric_aes_key_expansion_not_constant_time(symmetric_aes_key_t *expanded_key, const uint8_t *key, uint16_t key_bit_size) {
    return symmetric_aes_key_expansion_checked(expanded_key, key, key_bit_size, &symmetric_aes_variable_time_operations);
}

// NOT CONSTANT TIME: in every round, the sixteen bytes of the state are used as addresses in the table of the S-box
// (cache timing). In the first round the state is the plaintext XOR the key, and in the last round the output of the
// table is the ciphertext XOR the last round key: an attacker who knows the plaintext or the ciphertext, and
// observes which lines of the table are loaded, learns bits of the key.
uint8_t symmetric_aes_encrypt_block_not_constant_time(uint8_t ciphertext[SYMMETRIC_AES_BLOCK_BYTE_SIZE],
                                                      const uint8_t plaintext[SYMMETRIC_AES_BLOCK_BYTE_SIZE],
                                                      const symmetric_aes_key_t *expanded_key) {
    symmetric_aes_encrypt_block_with(ciphertext, plaintext, expanded_key, &symmetric_aes_variable_time_operations);
    return SUCCESS;
}

// NOT CONSTANT TIME: every block of the keystream is computed with the table of the S-box read at secret addresses
// (cache timing). The inputs of the cipher, the successive values of the counter, are known to the attacker.
uint8_t symmetric_aes_ctr_not_constant_time(uint8_t *output, const uint8_t *input, size_t len,
                                            const symmetric_aes_key_t *expanded_key,
                                            const uint8_t counter_block[SYMMETRIC_AES_BLOCK_BYTE_SIZE]) {
    symmetric_aes_ctr_with(output, input, len, expanded_key, counter_block, &symmetric_aes_variable_time_operations);
    return SUCCESS;
}

// NOT CONSTANT TIME: the key of the generator is expanded, and the counter v is encrypted, with the table of the
// S-box read at secret addresses (cache timing); the increment of v stops at the first byte without carry.
uint8_t symmetric_ctr_drbg_instantiate_not_constant_time(symmetric_ctr_drbg_t *drbg,
                                                         const uint8_t entropy[SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE],
                                                         const uint8_t *personalization) {
    symmetric_ctr_drbg_instantiate_with(drbg, entropy, personalization, &symmetric_aes_variable_time_operations);
    return SUCCESS;
}

// NOT CONSTANT TIME: the key of the generator is expanded, and the counter v is encrypted, with the table of the
// S-box read at secret addresses (cache timing); the increment of v stops at the first byte without carry.
// The key and v are the whole state: who recovers them predicts all the following outputs, and the blocks of
// output are themselves the ciphertexts which help the recovery.
uint8_t symmetric_ctr_drbg_generate_not_constant_time(symmetric_ctr_drbg_t *drbg, uint8_t *output, size_t output_len) {
    symmetric_ctr_drbg_generate_with(drbg, output, output_len, &symmetric_aes_variable_time_operations);
    return SUCCESS;
}
