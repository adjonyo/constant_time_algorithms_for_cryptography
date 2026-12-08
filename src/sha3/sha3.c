#include <main/constants.h>

#include "sha3.h"

// Permutation

#define SHA3_NUMBER_OF_ROUNDS 24u

static const uint64_t sha3_round_constants[SHA3_NUMBER_OF_ROUNDS] = {
        0x0000000000000001ull, 0x0000000000008082ull, 0x800000000000808aull,
        0x8000000080008000ull, 0x000000000000808bull, 0x0000000080000001ull,
        0x8000000080008081ull, 0x8000000000008009ull, 0x000000000000008aull,
        0x0000000000000088ull, 0x0000000080008009ull, 0x000000008000000aull,
        0x000000008000808bull, 0x800000000000008bull, 0x8000000000008089ull,
        0x8000000000008003ull, 0x8000000000008002ull, 0x8000000000000080ull,
        0x000000000000800aull, 0x800000008000000aull, 0x8000000080008081ull,
        0x8000000000008080ull, 0x0000000080000001ull, 0x8000000080008008ull
};

// rotation offsets of the step rho: the lane (x, y) is stored at the index x + 5 * y
static const uint8_t sha3_rotation_offsets[25] = {
         0u,  1u, 62u, 28u, 27u,
        36u, 44u,  6u, 55u, 20u,
         3u, 10u, 43u, 25u, 39u,
        41u, 45u, 15u, 21u,  8u,
        18u,  2u, 61u, 56u, 14u
};

// rotation by a public amount, 0 <= n < 64
static uint64_t sha3_rotate_left(uint64_t a, uint8_t n) {
    return (a << n) | (a >> ((64u - n) & 63u));
}

// the permutation Keccak-f[1600]
// Every step is made of XOR, AND, NOT and rotations by public amounts:
// there is no branch and no table lookup which depends on the state.
void sha3_keccak_f1600(uint64_t state[25]) {
    uint64_t c[5], d[5], b[25];

    for (uint8_t round = 0; round < SHA3_NUMBER_OF_ROUNDS; ++round) {
        // theta: add to each lane the parities of two neighbouring columns
        for (uint8_t x = 0; x < 5; ++x)
            c[x] = state[x] ^ state[x + 5] ^ state[x + 10] ^ state[x + 15] ^ state[x + 20];
        for (uint8_t x = 0; x < 5; ++x)
            d[x] = c[(x + 4) % 5] ^ sha3_rotate_left(c[(x + 1) % 5], 1);
        for (uint8_t i = 0; i < 25; ++i)
            state[i] ^= d[i % 5];

        // rho and pi: rotate each lane, and move it to a new position
        for (uint8_t x = 0; x < 5; ++x) {
            for (uint8_t y = 0; y < 5; ++y)
                b[y + 5 * ((2 * x + 3 * y) % 5)] = sha3_rotate_left(state[x + 5 * y], sha3_rotation_offsets[x + 5 * y]);
        }

        // chi: the only nonlinear step
        for (uint8_t y = 0; y < 5; ++y) {
            for (uint8_t x = 0; x < 5; ++x)
                state[x + 5 * y] = b[x + 5 * y] ^ (~b[(x + 1) % 5 + 5 * y] & b[(x + 2) % 5 + 5 * y]);
        }

        // iota
        state[0] ^= sha3_round_constants[round];
    }
}

// Sponge

// XOR a byte into the state, at the given byte position
static void sha3_xor_byte(sha3_context_t *context, uint16_t position, uint8_t byte) {
    context->state[position / 8u] ^= (uint64_t) byte << (8u * (position % 8u));
}

uint8_t sha3_init(sha3_context_t *context, uint16_t rate) {
    for (uint8_t i = 0; i < 25; ++i)
        context->state[i] = 0;
    context->rate = rate;
    context->position = 0;
    return SUCCESS;
}

// the positions and the lengths are public: only the content of the input is secret
uint8_t sha3_absorb(sha3_context_t *context, const uint8_t *input, size_t input_len) {
    for (size_t i = 0; i < input_len; ++i) {
        sha3_xor_byte(context, context->position, input[i]);
        context->position++;
        if (context->position == context->rate) {
            sha3_keccak_f1600(context->state);
            context->position = 0;
        }
    }
    return SUCCESS;
}

// pad the message and switch to the squeezing phase
uint8_t sha3_finalize(sha3_context_t *context, uint8_t domain) {
    sha3_xor_byte(context, context->position, domain);
    sha3_xor_byte(context, (uint16_t) (context->rate - 1u), 0x80u);
    // the first call to squeeze will apply the permutation
    context->position = context->rate;
    return SUCCESS;
}

uint8_t sha3_squeeze(sha3_context_t *context, uint8_t *output, size_t output_len) {
    for (size_t i = 0; i < output_len; ++i) {
        if (context->position == context->rate) {
            sha3_keccak_f1600(context->state);
            context->position = 0;
        }
        output[i] = (uint8_t) (context->state[context->position / 8u] >> (8u * (context->position % 8u)));
        context->position++;
    }
    return SUCCESS;
}

// Hash functions and extendable output functions

static void sha3_one_shot(uint8_t *output, size_t output_len, const uint8_t *input, size_t input_len,
                          uint16_t rate, uint8_t domain) {
    sha3_context_t context;
    volatile uint64_t *state = context.state;

    sha3_init(&context, rate);
    sha3_absorb(&context, input, input_len);
    sha3_finalize(&context, domain);
    sha3_squeeze(&context, output, output_len);
    // the state may contain secret data
    for (uint8_t i = 0; i < 25; ++i)
        state[i] = 0;
}

uint8_t sha3_256(uint8_t output[32], const uint8_t *input, size_t input_len) {
    sha3_one_shot(output, 32, input, input_len, SHA3_256_RATE, SHA3_DOMAIN_SHA3);
    return SUCCESS;
}

uint8_t sha3_384(uint8_t output[48], const uint8_t *input, size_t input_len) {
    sha3_one_shot(output, 48, input, input_len, SHA3_384_RATE, SHA3_DOMAIN_SHA3);
    return SUCCESS;
}

uint8_t sha3_512(uint8_t output[64], const uint8_t *input, size_t input_len) {
    sha3_one_shot(output, 64, input, input_len, SHA3_512_RATE, SHA3_DOMAIN_SHA3);
    return SUCCESS;
}

uint8_t sha3_shake128(uint8_t *output, size_t output_len, const uint8_t *input, size_t input_len) {
    sha3_one_shot(output, output_len, input, input_len, SHA3_SHAKE128_RATE, SHA3_DOMAIN_SHAKE);
    return SUCCESS;
}

uint8_t sha3_shake256(uint8_t *output, size_t output_len, const uint8_t *input, size_t input_len) {
    sha3_one_shot(output, output_len, input, input_len, SHA3_SHAKE256_RATE, SHA3_DOMAIN_SHAKE);
    return SUCCESS;
}
