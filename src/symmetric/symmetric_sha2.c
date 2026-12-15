#include <main/constants.h>

#include "symmetric.h"
#include "../utils/utils.h"

// SHA-256 and SHA-512 (FIPS 180-4), HMAC (FIPS 198-1) and HKDF (RFC 5869) with SHA-256.
// The compression functions are made of additions modulo 2^32 or 2^64, XOR, AND, NOT, and rotations and shifts
// by public amounts; the tables of constants are read at public positions.
// What depends on the input is its length, through the number of blocks: the length is public.

// SHA-256

static const uint32_t symmetric_sha256_constants[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

// n is a public constant, between 1 and 31
static uint32_t symmetric_sha256_rotate_right(uint32_t a, uint8_t n) {
    return (a >> n) | (a << (32u - n));
}

// the compression function of SHA-256: update the state with a block of 64 bytes.
// The 64 rounds are the same for all the inputs: there is no branch and no table lookup which depends on the data.
static void symmetric_sha256_compress(uint32_t state[8], const uint8_t block[SYMMETRIC_SHA256_BLOCK_BYTE_SIZE]) {
    uint32_t w[64];
    uint32_t v[8];
    uint32_t t1, t2, s0, s1, choice, majority;

    // message schedule
    for (uint8_t i = 0; i < 16; ++i)
        w[i] = ((uint32_t) block[4 * i] << 24u) | ((uint32_t) block[4 * i + 1] << 16u)
               | ((uint32_t) block[4 * i + 2] << 8u) | (uint32_t) block[4 * i + 3];
    for (uint8_t i = 16; i < 64; ++i) {
        s0 = symmetric_sha256_rotate_right(w[i - 15], 7) ^ symmetric_sha256_rotate_right(w[i - 15], 18) ^ (w[i - 15] >> 3u);
        s1 = symmetric_sha256_rotate_right(w[i - 2], 17) ^ symmetric_sha256_rotate_right(w[i - 2], 19) ^ (w[i - 2] >> 10u);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    for (uint8_t i = 0; i < 8; ++i)
        v[i] = state[i];
    for (uint8_t i = 0; i < 64; ++i) {
        s1 = symmetric_sha256_rotate_right(v[4], 6) ^ symmetric_sha256_rotate_right(v[4], 11) ^ symmetric_sha256_rotate_right(v[4], 25);
        // each bit of v[4] chooses between the bits of v[5] and v[6]: a selection written with AND and XOR
        choice = (v[4] & v[5]) ^ (~v[4] & v[6]);
        t1 = v[7] + s1 + choice + symmetric_sha256_constants[i] + w[i];
        s0 = symmetric_sha256_rotate_right(v[0], 2) ^ symmetric_sha256_rotate_right(v[0], 13) ^ symmetric_sha256_rotate_right(v[0], 22);
        majority = (v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]);
        t2 = s0 + majority;
        for (uint8_t j = 7; j > 0; --j)
            v[j] = v[j - 1];
        v[4] += t1;
        v[0] = t1 + t2;
    }
    for (uint8_t i = 0; i < 8; ++i)
        state[i] += v[i];

    utils_secure_zero(w, sizeof(w));
    utils_secure_zero(v, sizeof(v));
    utils_secure_zero(&t1, sizeof(t1));
    utils_secure_zero(&t2, sizeof(t2));
}

uint8_t symmetric_sha256_init(symmetric_sha256_context_t *context) {
    static const uint32_t initial_state[8] = {
            0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au, 0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
    };

    for (uint8_t i = 0; i < 8; ++i)
        context->state[i] = initial_state[i];
    context->byte_size = 0;
    return SUCCESS;
}

// the position in the current block depends on the number of bytes received so far, which is public
uint8_t symmetric_sha256_update(symmetric_sha256_context_t *context, const uint8_t *input, size_t input_len) {
    uint8_t position = (uint8_t) (context->byte_size % SYMMETRIC_SHA256_BLOCK_BYTE_SIZE);

    for (size_t i = 0; i < input_len; ++i) {
        context->block[position] = input[i];
        position++;
        if (position == SYMMETRIC_SHA256_BLOCK_BYTE_SIZE) {
            symmetric_sha256_compress(context->state, context->block);
            position = 0;
        }
    }
    context->byte_size += input_len;
    return SUCCESS;
}

// padding: a bit 1, zeros, and the length of the message in bits as an integer of 64 bits
uint8_t symmetric_sha256_final(symmetric_sha256_context_t *context, uint8_t digest[SYMMETRIC_SHA256_BYTE_SIZE]) {
    uint64_t bit_size = context->byte_size * 8u;
    uint8_t position = (uint8_t) (context->byte_size % SYMMETRIC_SHA256_BLOCK_BYTE_SIZE);

    context->block[position] = 0x80u;
    position++;
    // if the length does not fit in this block, complete it and start another one
    if (position > SYMMETRIC_SHA256_BLOCK_BYTE_SIZE - 8u) {
        for (; position < SYMMETRIC_SHA256_BLOCK_BYTE_SIZE; ++position)
            context->block[position] = 0;
        symmetric_sha256_compress(context->state, context->block);
        position = 0;
    }
    for (; position < SYMMETRIC_SHA256_BLOCK_BYTE_SIZE - 8u; ++position)
        context->block[position] = 0;
    for (uint8_t i = 0; i < 8; ++i)
        context->block[SYMMETRIC_SHA256_BLOCK_BYTE_SIZE - 8u + i] = (uint8_t) (bit_size >> (56u - 8u * i));
    symmetric_sha256_compress(context->state, context->block);

    for (uint8_t i = 0; i < 8; ++i) {
        for (uint8_t j = 0; j < 4; ++j)
            digest[4 * i + j] = (uint8_t) (context->state[i] >> (24u - 8u * j));
    }
    utils_secure_zero(context, sizeof(*context));
    return SUCCESS;
}

uint8_t symmetric_sha256(uint8_t digest[SYMMETRIC_SHA256_BYTE_SIZE], const uint8_t *input, size_t input_len) {
    symmetric_sha256_context_t context;

    symmetric_sha256_init(&context);
    symmetric_sha256_update(&context, input, input_len);
    symmetric_sha256_final(&context, digest);
    return SUCCESS;
}

// SHA-512

static const uint64_t symmetric_sha512_constants[80] = {
        0x428a2f98d728ae22ull, 0x7137449123ef65cdull, 0xb5c0fbcfec4d3b2full, 0xe9b5dba58189dbbcull,
        0x3956c25bf348b538ull, 0x59f111f1b605d019ull, 0x923f82a4af194f9bull, 0xab1c5ed5da6d8118ull,
        0xd807aa98a3030242ull, 0x12835b0145706fbeull, 0x243185be4ee4b28cull, 0x550c7dc3d5ffb4e2ull,
        0x72be5d74f27b896full, 0x80deb1fe3b1696b1ull, 0x9bdc06a725c71235ull, 0xc19bf174cf692694ull,
        0xe49b69c19ef14ad2ull, 0xefbe4786384f25e3ull, 0x0fc19dc68b8cd5b5ull, 0x240ca1cc77ac9c65ull,
        0x2de92c6f592b0275ull, 0x4a7484aa6ea6e483ull, 0x5cb0a9dcbd41fbd4ull, 0x76f988da831153b5ull,
        0x983e5152ee66dfabull, 0xa831c66d2db43210ull, 0xb00327c898fb213full, 0xbf597fc7beef0ee4ull,
        0xc6e00bf33da88fc2ull, 0xd5a79147930aa725ull, 0x06ca6351e003826full, 0x142929670a0e6e70ull,
        0x27b70a8546d22ffcull, 0x2e1b21385c26c926ull, 0x4d2c6dfc5ac42aedull, 0x53380d139d95b3dfull,
        0x650a73548baf63deull, 0x766a0abb3c77b2a8ull, 0x81c2c92e47edaee6ull, 0x92722c851482353bull,
        0xa2bfe8a14cf10364ull, 0xa81a664bbc423001ull, 0xc24b8b70d0f89791ull, 0xc76c51a30654be30ull,
        0xd192e819d6ef5218ull, 0xd69906245565a910ull, 0xf40e35855771202aull, 0x106aa07032bbd1b8ull,
        0x19a4c116b8d2d0c8ull, 0x1e376c085141ab53ull, 0x2748774cdf8eeb99ull, 0x34b0bcb5e19b48a8ull,
        0x391c0cb3c5c95a63ull, 0x4ed8aa4ae3418acbull, 0x5b9cca4f7763e373ull, 0x682e6ff3d6b2b8a3ull,
        0x748f82ee5defb2fcull, 0x78a5636f43172f60ull, 0x84c87814a1f0ab72ull, 0x8cc702081a6439ecull,
        0x90befffa23631e28ull, 0xa4506cebde82bde9ull, 0xbef9a3f7b2c67915ull, 0xc67178f2e372532bull,
        0xca273eceea26619cull, 0xd186b8c721c0c207ull, 0xeada7dd6cde0eb1eull, 0xf57d4f7fee6ed178ull,
        0x06f067aa72176fbaull, 0x0a637dc5a2c898a6ull, 0x113f9804bef90daeull, 0x1b710b35131c471bull,
        0x28db77f523047d84ull, 0x32caab7b40c72493ull, 0x3c9ebe0a15c9bebcull, 0x431d67c49c100d4cull,
        0x4cc5d4becb3e42b6ull, 0x597f299cfc657e2aull, 0x5fcb6fab3ad6faecull, 0x6c44198c4a475817ull
};

// n is a public constant, between 1 and 63
static uint64_t symmetric_sha512_rotate_right(uint64_t a, uint8_t n) {
    return (a >> n) | (a << (64u - n));
}

// the compression function of SHA-512: the structure of SHA-256 with words of 64 bits and 80 rounds
static void symmetric_sha512_compress(uint64_t state[8], const uint8_t block[SYMMETRIC_SHA512_BLOCK_BYTE_SIZE]) {
    uint64_t w[80];
    uint64_t v[8];
    uint64_t t1, t2, s0, s1, choice, majority;

    for (uint8_t i = 0; i < 16; ++i) {
        w[i] = 0;
        for (uint8_t j = 0; j < 8; ++j)
            w[i] = (w[i] << 8u) | block[8 * i + j];
    }
    for (uint8_t i = 16; i < 80; ++i) {
        s0 = symmetric_sha512_rotate_right(w[i - 15], 1) ^ symmetric_sha512_rotate_right(w[i - 15], 8) ^ (w[i - 15] >> 7u);
        s1 = symmetric_sha512_rotate_right(w[i - 2], 19) ^ symmetric_sha512_rotate_right(w[i - 2], 61) ^ (w[i - 2] >> 6u);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    for (uint8_t i = 0; i < 8; ++i)
        v[i] = state[i];
    for (uint8_t i = 0; i < 80; ++i) {
        s1 = symmetric_sha512_rotate_right(v[4], 14) ^ symmetric_sha512_rotate_right(v[4], 18) ^ symmetric_sha512_rotate_right(v[4], 41);
        choice = (v[4] & v[5]) ^ (~v[4] & v[6]);
        t1 = v[7] + s1 + choice + symmetric_sha512_constants[i] + w[i];
        s0 = symmetric_sha512_rotate_right(v[0], 28) ^ symmetric_sha512_rotate_right(v[0], 34) ^ symmetric_sha512_rotate_right(v[0], 39);
        majority = (v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]);
        t2 = s0 + majority;
        for (uint8_t j = 7; j > 0; --j)
            v[j] = v[j - 1];
        v[4] += t1;
        v[0] = t1 + t2;
    }
    for (uint8_t i = 0; i < 8; ++i)
        state[i] += v[i];

    utils_secure_zero(w, sizeof(w));
    utils_secure_zero(v, sizeof(v));
    utils_secure_zero(&t1, sizeof(t1));
    utils_secure_zero(&t2, sizeof(t2));
}

uint8_t symmetric_sha512(uint8_t digest[SYMMETRIC_SHA512_BYTE_SIZE], const uint8_t *input, size_t input_len) {
    uint64_t state[8] = {
            0x6a09e667f3bcc908ull, 0xbb67ae8584caa73bull, 0x3c6ef372fe94f82bull, 0xa54ff53a5f1d36f1ull,
            0x510e527fade682d1ull, 0x9b05688c2b3e6c1full, 0x1f83d9abfb41bd6bull, 0x5be0cd19137e2179ull
    };
    uint8_t block[SYMMETRIC_SHA512_BLOCK_BYTE_SIZE];
    uint64_t bit_size = (uint64_t) input_len * 8u;
    size_t offset = 0;
    uint8_t position = 0;

    // the complete blocks
    for (; offset + SYMMETRIC_SHA512_BLOCK_BYTE_SIZE <= input_len; offset += SYMMETRIC_SHA512_BLOCK_BYTE_SIZE)
        symmetric_sha512_compress(state, input + offset);
    // the rest of the message, and the padding: a bit 1, zeros, and the length in bits as an integer of 128 bits
    for (; offset + position < input_len; ++position)
        block[position] = input[offset + position];
    block[position] = 0x80u;
    position++;
    if (position > SYMMETRIC_SHA512_BLOCK_BYTE_SIZE - 16u) {
        for (; position < SYMMETRIC_SHA512_BLOCK_BYTE_SIZE; ++position)
            block[position] = 0;
        symmetric_sha512_compress(state, block);
        position = 0;
    }
    for (; position < SYMMETRIC_SHA512_BLOCK_BYTE_SIZE - 8u; ++position)
        block[position] = 0;
    for (uint8_t i = 0; i < 8; ++i)
        block[SYMMETRIC_SHA512_BLOCK_BYTE_SIZE - 8u + i] = (uint8_t) (bit_size >> (56u - 8u * i));
    symmetric_sha512_compress(state, block);

    for (uint8_t i = 0; i < 8; ++i) {
        for (uint8_t j = 0; j < 8; ++j)
            digest[8 * i + j] = (uint8_t) (state[i] >> (56u - 8u * j));
    }
    utils_secure_zero(state, sizeof(state));
    utils_secure_zero(block, sizeof(block));
    return SUCCESS;
}

// HMAC

// HMAC(key, message) = H((key XOR opad) || H((key XOR ipad) || message)), with the key completed with zeros
// to the size of a block. The key is secret, its length is public.
typedef struct {
    symmetric_sha256_context_t inner;
    uint8_t outer_key[SYMMETRIC_SHA256_BLOCK_BYTE_SIZE];
} symmetric_hmac_sha256_context_t;

static void symmetric_hmac_sha256_init(symmetric_hmac_sha256_context_t *context, const uint8_t *key, size_t key_len) {
    uint8_t block[SYMMETRIC_SHA256_BLOCK_BYTE_SIZE] = {0};

    // a key longer than a block is replaced by its hash: a decision on the public length
    if (key_len > SYMMETRIC_SHA256_BLOCK_BYTE_SIZE) {
        symmetric_sha256(block, key, key_len);
    } else {
        for (size_t i = 0; i < key_len; ++i)
            block[i] = key[i];
    }
    for (uint8_t i = 0; i < SYMMETRIC_SHA256_BLOCK_BYTE_SIZE; ++i) {
        context->outer_key[i] = (uint8_t) (block[i] ^ 0x5Cu);
        block[i] ^= 0x36u;
    }
    symmetric_sha256_init(&context->inner);
    symmetric_sha256_update(&context->inner, block, SYMMETRIC_SHA256_BLOCK_BYTE_SIZE);
    utils_secure_zero(block, sizeof(block));
}

static void symmetric_hmac_sha256_update(symmetric_hmac_sha256_context_t *context, const uint8_t *message, size_t message_len) {
    symmetric_sha256_update(&context->inner, message, message_len);
}

static void symmetric_hmac_sha256_final(symmetric_hmac_sha256_context_t *context, uint8_t mac[SYMMETRIC_SHA256_BYTE_SIZE]) {
    symmetric_sha256_context_t outer;
    uint8_t inner_digest[SYMMETRIC_SHA256_BYTE_SIZE];

    symmetric_sha256_final(&context->inner, inner_digest);
    symmetric_sha256_init(&outer);
    symmetric_sha256_update(&outer, context->outer_key, SYMMETRIC_SHA256_BLOCK_BYTE_SIZE);
    symmetric_sha256_update(&outer, inner_digest, SYMMETRIC_SHA256_BYTE_SIZE);
    symmetric_sha256_final(&outer, mac);
    utils_secure_zero(context, sizeof(*context));
    utils_secure_zero(inner_digest, sizeof(inner_digest));
}

uint8_t symmetric_hmac_sha256(uint8_t mac[SYMMETRIC_SHA256_BYTE_SIZE], const uint8_t *key, size_t key_len,
                              const uint8_t *message, size_t message_len) {
    symmetric_hmac_sha256_context_t context;

    symmetric_hmac_sha256_init(&context, key, key_len);
    symmetric_hmac_sha256_update(&context, message, message_len);
    symmetric_hmac_sha256_final(&context, mac);
    return SUCCESS;
}

// HKDF

// Extract: pseudorandom_key = HMAC(salt, secret). Expand: the output is the concatenation of the blocks
// T(i) = HMAC(pseudorandom_key, T(i - 1) || info || i), for i = 1, 2, ...
// The secret is an input of the hash function only: the lengths, the salt and info are public.
uint8_t symmetric_hkdf_sha256(uint8_t *output, size_t output_len, const uint8_t *secret, size_t secret_len,
                              const uint8_t *salt, size_t salt_len, const uint8_t *info, size_t info_len) {
    symmetric_hmac_sha256_context_t context;
    uint8_t pseudorandom_key[SYMMETRIC_SHA256_BYTE_SIZE];
    uint8_t block[SYMMETRIC_SHA256_BYTE_SIZE];
    uint8_t counter = 0;

    if (output_len > SYMMETRIC_HKDF_SHA256_MAXIMAL_OUTPUT_BYTE_SIZE)
        return FAILURE;
    // an empty salt is, by definition of HMAC, the same as a salt of zeros
    symmetric_hmac_sha256(pseudorandom_key, salt, salt_len, secret, secret_len);
    for (size_t offset = 0; offset < output_len; offset += SYMMETRIC_SHA256_BYTE_SIZE) {
        symmetric_hmac_sha256_init(&context, pseudorandom_key, SYMMETRIC_SHA256_BYTE_SIZE);
        if (counter > 0)
            symmetric_hmac_sha256_update(&context, block, SYMMETRIC_SHA256_BYTE_SIZE);
        symmetric_hmac_sha256_update(&context, info, info_len);
        counter++;
        symmetric_hmac_sha256_update(&context, &counter, 1);
        symmetric_hmac_sha256_final(&context, block);
        for (size_t i = 0; i < SYMMETRIC_SHA256_BYTE_SIZE && offset + i < output_len; ++i)
            output[offset + i] = block[i];
    }
    utils_secure_zero(pseudorandom_key, sizeof(pseudorandom_key));
    utils_secure_zero(block, sizeof(block));
    return SUCCESS;
}
