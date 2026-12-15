#include <main/constants.h>

#include "symmetric.h"
#include "../utils/utils.h"

// ChaCha20, Poly1305 and their combination as an authenticated encryption (RFC 8439)

static uint32_t symmetric_load_uint32_t_little_endian(const uint8_t bytes[4]) {
    return (uint32_t) bytes[0] | ((uint32_t) bytes[1] << 8u) | ((uint32_t) bytes[2] << 16u) | ((uint32_t) bytes[3] << 24u);
}

static void symmetric_store_uint32_t_little_endian(uint8_t bytes[4], uint32_t a) {
    for (uint8_t i = 0; i < 4; ++i)
        bytes[i] = (uint8_t) (a >> (8u * i));
}

static void symmetric_store_uint64_t_little_endian(uint8_t bytes[8], uint64_t a) {
    for (uint8_t i = 0; i < 8; ++i)
        bytes[i] = (uint8_t) (a >> (8u * i));
}

// ChaCha20

#define SYMMETRIC_CHACHA20_NUMBER_OF_DOUBLE_ROUNDS 10u

// n is a public constant, between 1 and 31
static uint32_t symmetric_chacha20_rotate_left(uint32_t a, uint8_t n) {
    return (a << n) | (a >> (32u - n));
}

// The quarter round acts on four words of the state with additions modulo 2^32, XORs,
// and rotations by amounts which are fixed by the specification:
// there is no table, no branch, and no operation whose duration depends on its operands.
static void symmetric_chacha20_quarter_round(uint32_t state[16], uint8_t a, uint8_t b, uint8_t c, uint8_t d) {
    state[a] += state[b];
    state[d] = symmetric_chacha20_rotate_left(state[d] ^ state[a], 16);
    state[c] += state[d];
    state[b] = symmetric_chacha20_rotate_left(state[b] ^ state[c], 12);
    state[a] += state[b];
    state[d] = symmetric_chacha20_rotate_left(state[d] ^ state[a], 8);
    state[c] += state[d];
    state[b] = symmetric_chacha20_rotate_left(state[b] ^ state[c], 7);
}

// the block function of ChaCha20: 64 bytes of keystream from the key, the block counter and the nonce.
// The key is secret; the counter and the nonce are public.
uint8_t symmetric_chacha20_block(uint8_t output[SYMMETRIC_CHACHA20_BLOCK_BYTE_SIZE],
                                 const uint8_t key[SYMMETRIC_CHACHA20_KEY_BYTE_SIZE], uint32_t counter,
                                 const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE]) {
    uint32_t initial_state[16], state[16];

    // the constant "expand 32-byte k"
    initial_state[0] = 0x61707865u;
    initial_state[1] = 0x3320646eu;
    initial_state[2] = 0x79622d32u;
    initial_state[3] = 0x6b206574u;
    for (uint8_t i = 0; i < 8; ++i)
        initial_state[4 + i] = symmetric_load_uint32_t_little_endian(key + 4 * i);
    initial_state[12] = counter;
    for (uint8_t i = 0; i < 3; ++i)
        initial_state[13 + i] = symmetric_load_uint32_t_little_endian(nonce + 4 * i);

    for (uint8_t i = 0; i < 16; ++i)
        state[i] = initial_state[i];
    for (uint8_t i = 0; i < SYMMETRIC_CHACHA20_NUMBER_OF_DOUBLE_ROUNDS; ++i) {
        // a round on the columns
        symmetric_chacha20_quarter_round(state, 0, 4, 8, 12);
        symmetric_chacha20_quarter_round(state, 1, 5, 9, 13);
        symmetric_chacha20_quarter_round(state, 2, 6, 10, 14);
        symmetric_chacha20_quarter_round(state, 3, 7, 11, 15);
        // a round on the diagonals
        symmetric_chacha20_quarter_round(state, 0, 5, 10, 15);
        symmetric_chacha20_quarter_round(state, 1, 6, 11, 12);
        symmetric_chacha20_quarter_round(state, 2, 7, 8, 13);
        symmetric_chacha20_quarter_round(state, 3, 4, 9, 14);
    }
    for (uint8_t i = 0; i < 16; ++i)
        symmetric_store_uint32_t_little_endian(output + 4 * i, state[i] + initial_state[i]);
    utils_secure_zero(initial_state, sizeof(initial_state));
    utils_secure_zero(state, sizeof(state));
    return SUCCESS;
}

// output = (input XOR keystream) AND mask, starting from the block number counter
static void symmetric_chacha20_with_mask(uint8_t *output, const uint8_t *input, size_t len,
                                         const uint8_t key[SYMMETRIC_CHACHA20_KEY_BYTE_SIZE], uint32_t counter,
                                         const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE], uint8_t mask) {
    uint8_t keystream[SYMMETRIC_CHACHA20_BLOCK_BYTE_SIZE];

    for (size_t offset = 0; offset < len; offset += SYMMETRIC_CHACHA20_BLOCK_BYTE_SIZE) {
        symmetric_chacha20_block(keystream, key, counter, nonce);
        counter++;
        // the last block may be shorter: the length is public
        for (size_t i = 0; i < SYMMETRIC_CHACHA20_BLOCK_BYTE_SIZE && offset + i < len; ++i)
            output[offset + i] = (uint8_t) ((uint8_t) (input[offset + i] ^ keystream[i]) & mask);
    }
    utils_secure_zero(keystream, sizeof(keystream));
}

uint8_t symmetric_chacha20(uint8_t *output, const uint8_t *input, size_t len,
                           const uint8_t key[SYMMETRIC_CHACHA20_KEY_BYTE_SIZE], uint32_t counter,
                           const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE]) {
    symmetric_chacha20_with_mask(output, input, len, key, counter, nonce, 0xFFu);
    return SUCCESS;
}

// Poly1305

// The authenticator evaluates a polynomial modulo p = 2^130 - 5: for each block, h = (h + block) * r mod p.
// An integer modulo p is stored in five limbs of 26 bits, so that the products of two limbs, and the sums of five
// of them, fit in 64 bits without carries.
#define SYMMETRIC_POLY1305_LIMB_MASK 0x3FFFFFFu

typedef struct {
    // the multiplier, and the multiplier times 5 (2^130 is 5 modulo p)
    uint32_t r[5];
    uint32_t r_times_5[5];
    // the accumulator
    uint32_t h[5];
    // the second half of the key, added to the result
    uint32_t s[4];
} symmetric_poly1305_context_t;

static void symmetric_poly1305_init(symmetric_poly1305_context_t *context, const uint8_t key[SYMMETRIC_POLY1305_KEY_BYTE_SIZE]) {
    // the specification clears 22 bits of r
    context->r[0] = symmetric_load_uint32_t_little_endian(key) & 0x3FFFFFFu;
    context->r[1] = (symmetric_load_uint32_t_little_endian(key + 3) >> 2u) & 0x3FFFF03u;
    context->r[2] = (symmetric_load_uint32_t_little_endian(key + 6) >> 4u) & 0x3FFC0FFu;
    context->r[3] = (symmetric_load_uint32_t_little_endian(key + 9) >> 6u) & 0x3F03FFFu;
    context->r[4] = (symmetric_load_uint32_t_little_endian(key + 12) >> 8u) & 0x00FFFFFu;
    for (uint8_t i = 0; i < 5; ++i) {
        context->r_times_5[i] = context->r[i] * 5u;
        context->h[i] = 0;
    }
    for (uint8_t i = 0; i < 4; ++i)
        context->s[i] = symmetric_load_uint32_t_little_endian(key + 16 + 4 * i);
}

// h = (h + block + high_bit * 2^128) * r modulo p, not completely reduced: the limbs stay below 2^26 plus a small carry.
// All the inputs go through the same additions, multiplications, shifts and masks:
// the carries are computed and added whether they are zero or not.
static void symmetric_poly1305_block(symmetric_poly1305_context_t *context, const uint8_t block[16], uint32_t high_bit) {
    const uint32_t *r = context->r, *r5 = context->r_times_5;
    uint32_t h[5];
    uint64_t d[5];
    uint64_t carry;

    h[0] = context->h[0] + (symmetric_load_uint32_t_little_endian(block) & SYMMETRIC_POLY1305_LIMB_MASK);
    h[1] = context->h[1] + ((symmetric_load_uint32_t_little_endian(block + 3) >> 2u) & SYMMETRIC_POLY1305_LIMB_MASK);
    h[2] = context->h[2] + ((symmetric_load_uint32_t_little_endian(block + 6) >> 4u) & SYMMETRIC_POLY1305_LIMB_MASK);
    h[3] = context->h[3] + ((symmetric_load_uint32_t_little_endian(block + 9) >> 6u) & SYMMETRIC_POLY1305_LIMB_MASK);
    h[4] = context->h[4] + ((symmetric_load_uint32_t_little_endian(block + 12) >> 8u) | (high_bit << 24u));

    // schoolbook product; the terms of degree 5 and more are folded with 2^130 = 5
    d[0] = (uint64_t) h[0] * r[0] + (uint64_t) h[1] * r5[4] + (uint64_t) h[2] * r5[3] + (uint64_t) h[3] * r5[2] + (uint64_t) h[4] * r5[1];
    d[1] = (uint64_t) h[0] * r[1] + (uint64_t) h[1] * r[0] + (uint64_t) h[2] * r5[4] + (uint64_t) h[3] * r5[3] + (uint64_t) h[4] * r5[2];
    d[2] = (uint64_t) h[0] * r[2] + (uint64_t) h[1] * r[1] + (uint64_t) h[2] * r[0] + (uint64_t) h[3] * r5[4] + (uint64_t) h[4] * r5[3];
    d[3] = (uint64_t) h[0] * r[3] + (uint64_t) h[1] * r[2] + (uint64_t) h[2] * r[1] + (uint64_t) h[3] * r[0] + (uint64_t) h[4] * r5[4];
    d[4] = (uint64_t) h[0] * r[4] + (uint64_t) h[1] * r[3] + (uint64_t) h[2] * r[2] + (uint64_t) h[3] * r[1] + (uint64_t) h[4] * r[0];

    // propagation of the carries
    carry = 0;
    for (uint8_t i = 0; i < 5; ++i) {
        d[i] += carry;
        carry = d[i] >> 26u;
        context->h[i] = (uint32_t) d[i] & SYMMETRIC_POLY1305_LIMB_MASK;
    }
    // the carry out of the last limb has weight 2^130 = 5
    carry = context->h[0] + carry * 5u;
    context->h[0] = (uint32_t) carry & SYMMETRIC_POLY1305_LIMB_MASK;
    context->h[1] += (uint32_t) (carry >> 26u);

    utils_secure_zero(h, sizeof(h));
    utils_secure_zero(d, sizeof(d));
    utils_secure_zero(&carry, sizeof(carry));
}

// absorb data; if the last block is incomplete it is completed with zeros.
// In the authenticated encryption every block, completed or not, receives the bit 2^128.
static void symmetric_poly1305_update_padded(symmetric_poly1305_context_t *context, const uint8_t *data, size_t data_len) {
    uint8_t block[16];

    for (size_t offset = 0; offset < data_len; offset += 16) {
        for (size_t i = 0; i < 16; ++i)
            block[i] = 0;
        for (size_t i = 0; i < 16 && offset + i < data_len; ++i)
            block[i] = data[offset + i];
        symmetric_poly1305_block(context, block, 1);
    }
    utils_secure_zero(block, sizeof(block));
}

// tag = (h mod p) + s mod 2^128.
// The accumulator is first brought below 2^130, then to [0, p): h - p is computed, and it replaces h if it is
// not negative. The selection is made with a mask, and not with a comparison followed by a branch.
static void symmetric_poly1305_final(symmetric_poly1305_context_t *context, uint8_t tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE]) {
    uint32_t *h = context->h;
    uint32_t g[5];
    uint32_t carry, mask;
    uint32_t words[4];
    uint64_t sum;

    // complete propagation of the carries. The first pass may produce a carry out of the last limb,
    // which is folded into the first one; the second pass cannot: h < 2^130
    for (uint8_t pass = 0; pass < 2; ++pass) {
        carry = 0;
        for (uint8_t i = 0; i < 5; ++i) {
            h[i] += carry;
            carry = h[i] >> 26u;
            h[i] &= SYMMETRIC_POLY1305_LIMB_MASK;
        }
        h[0] += carry * 5u;
    }

    // g = h + 5 modulo 2^130: the carry out of the last limb is 1 if and only if h >= p, and then g = h - p
    carry = 5;
    for (uint8_t i = 0; i < 5; ++i) {
        g[i] = h[i] + carry;
        carry = g[i] >> 26u;
        g[i] &= SYMMETRIC_POLY1305_LIMB_MASK;
    }
    mask = utils_mask_uint32_t(carry);
    for (uint8_t i = 0; i < 5; ++i)
        h[i] = (h[i] & ~mask) | (g[i] & mask);

    // h modulo 2^128, as four words of 32 bits
    words[0] = h[0] | (h[1] << 26u);
    words[1] = (h[1] >> 6u) | (h[2] << 20u);
    words[2] = (h[2] >> 12u) | (h[3] << 14u);
    words[3] = (h[3] >> 18u) | (h[4] << 8u);
    // tag = h + s modulo 2^128
    sum = 0;
    for (uint8_t i = 0; i < 4; ++i) {
        sum += (uint64_t) words[i] + context->s[i];
        symmetric_store_uint32_t_little_endian(tag + 4 * i, (uint32_t) sum);
        sum >>= 32u;
    }

    utils_secure_zero(context, sizeof(*context));
    utils_secure_zero(g, sizeof(g));
    utils_secure_zero(words, sizeof(words));
    utils_secure_zero(&sum, sizeof(sum));
}

// The key is secret and must be used for one message only; the length of the message is public.
uint8_t symmetric_poly1305(uint8_t tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE], const uint8_t *message, size_t len,
                           const uint8_t key[SYMMETRIC_POLY1305_KEY_BYTE_SIZE]) {
    symmetric_poly1305_context_t context;
    uint8_t block[16] = {0};
    size_t offset = 0;

    symmetric_poly1305_init(&context, key);
    // the complete blocks receive the bit 2^128
    for (; offset + 16 <= len; offset += 16)
        symmetric_poly1305_block(&context, message + offset, 1);
    // an incomplete block receives a byte 1 after its last byte
    if (offset < len) {
        for (size_t i = 0; offset + i < len; ++i)
            block[i] = message[offset + i];
        block[len - offset] = 1;
        symmetric_poly1305_block(&context, block, 0);
    }
    symmetric_poly1305_final(&context, tag);
    utils_secure_zero(block, sizeof(block));
    return SUCCESS;
}

// Authenticated encryption

// tag = Poly1305(associated data, ciphertext, lengths), each part completed with zeros to a multiple of 16 bytes.
// The key of Poly1305 is the beginning of the block 0 of the keystream: a new one for each nonce.
static void symmetric_chacha20_poly1305_tag(uint8_t tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE],
                                            const uint8_t key[SYMMETRIC_CHACHA20_KEY_BYTE_SIZE],
                                            const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE],
                                            const uint8_t *associated_data, size_t associated_data_len,
                                            const uint8_t *ciphertext, size_t len) {
    symmetric_poly1305_context_t context;
    uint8_t block[SYMMETRIC_CHACHA20_BLOCK_BYTE_SIZE];

    symmetric_chacha20_block(block, key, 0, nonce);
    symmetric_poly1305_init(&context, block);
    symmetric_poly1305_update_padded(&context, associated_data, associated_data_len);
    symmetric_poly1305_update_padded(&context, ciphertext, len);
    symmetric_store_uint64_t_little_endian(block, (uint64_t) associated_data_len);
    symmetric_store_uint64_t_little_endian(block + 8, (uint64_t) len);
    symmetric_poly1305_block(&context, block, 1);
    symmetric_poly1305_final(&context, tag);
    utils_secure_zero(block, sizeof(block));
}

uint8_t symmetric_chacha20_poly1305_encrypt(uint8_t *ciphertext, uint8_t tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE],
                                            const uint8_t key[SYMMETRIC_CHACHA20_KEY_BYTE_SIZE],
                                            const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE],
                                            const uint8_t *associated_data, size_t associated_data_len,
                                            const uint8_t *plaintext, size_t len) {
    symmetric_chacha20(ciphertext, plaintext, len, key, 1, nonce);
    symmetric_chacha20_poly1305_tag(tag, key, nonce, associated_data, associated_data_len, ciphertext, len);
    return SUCCESS;
}

// The tag is verified before anything is decrypted, and the result of the verification is never used in a branch:
// the comparison reads the 16 bytes of the two tags, and each byte of the output is masked with the result.
// With a wrong tag the output is all zeros, and the function has executed the same instructions as with a valid one.
uint8_t symmetric_chacha20_poly1305_decrypt(uint8_t *plaintext, const uint8_t key[SYMMETRIC_CHACHA20_KEY_BYTE_SIZE],
                                            const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE],
                                            const uint8_t *associated_data, size_t associated_data_len,
                                            const uint8_t *ciphertext, size_t len,
                                            const uint8_t tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE]) {
    uint8_t expected_tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE];
    uint8_t different;
    uint32_t valid_mask;

    symmetric_chacha20_poly1305_tag(expected_tag, key, nonce, associated_data, associated_data_len, ciphertext, len);
    // different is 0 if the two tags are equal, nonzero otherwise
    different = (uint8_t) constant_time_memcmp(tag, expected_tag, SYMMETRIC_POLY1305_TAG_BYTE_SIZE);
    valid_mask = ~utils_mask_uint32_t(different);
    symmetric_chacha20_with_mask(plaintext, ciphertext, len, key, 1, nonce, (uint8_t) valid_mask);
    utils_secure_zero(expected_tag, sizeof(expected_tag));
    // SUCCESS is 1 and FAILURE is 0
    return (uint8_t) (valid_mask & SUCCESS);
}

// Variable-time counterparts

// NOT CONSTANT TIME: the comparison of the tags stops at the first byte which differs, and its result is used in a
// branch. The execution time reveals how many leading bytes of the submitted tag are correct: an attacker who can
// submit forgeries finds the valid tag of a ciphertext of their choice one byte at a time.
// The cipher and the authenticator are the ones of the constant-time version: only the verification differs.
uint8_t symmetric_chacha20_poly1305_decrypt_not_constant_time(uint8_t *plaintext,
                                                              const uint8_t key[SYMMETRIC_CHACHA20_KEY_BYTE_SIZE],
                                                              const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE],
                                                              const uint8_t *associated_data, size_t associated_data_len,
                                                              const uint8_t *ciphertext, size_t len,
                                                              const uint8_t tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE]) {
    uint8_t expected_tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE];

    symmetric_chacha20_poly1305_tag(expected_tag, key, nonce, associated_data, associated_data_len, ciphertext, len);
    if (utils_memcmp_not_constant_time(tag, expected_tag, SYMMETRIC_POLY1305_TAG_BYTE_SIZE) != 0) {
        for (size_t i = 0; i < len; ++i)
            plaintext[i] = 0;
        return FAILURE;
    }
    symmetric_chacha20(plaintext, ciphertext, len, key, 1, nonce);
    return SUCCESS;
}
