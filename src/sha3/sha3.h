#ifndef CT_ALGO_SHA3_H
#define CT_ALGO_SHA3_H

#include <stddef.h>
#include <stdint.h>

// DEFINITIONS

// rate, in bytes, of the sponge functions: 200 - 2 * (security level in bytes)
#define SHA3_SHAKE128_RATE 168u
#define SHA3_SHAKE256_RATE 136u
#define SHA3_256_RATE 136u
#define SHA3_384_RATE 104u
#define SHA3_512_RATE 72u

// domain separation bytes
#define SHA3_DOMAIN_SHA3 0x06u
#define SHA3_DOMAIN_SHAKE 0x1Fu

// Types

typedef struct {
    uint64_t state[25];
    // rate of the sponge, in bytes
    uint16_t rate;
    // number of bytes absorbed in, or squeezed from, the current block
    uint16_t position;
} sha3_context_t;

// Permutation

// the permutation Keccak-f[1600]
void sha3_keccak_f1600(uint64_t state[25]);

// Sponge

uint8_t sha3_init(sha3_context_t *context, uint16_t rate);
uint8_t sha3_absorb(sha3_context_t *context, const uint8_t *input, size_t input_len);
// pad the message and switch to the squeezing phase
uint8_t sha3_finalize(sha3_context_t *context, uint8_t domain);
uint8_t sha3_squeeze(sha3_context_t *context, uint8_t *output, size_t output_len);

// Hash functions and extendable output functions

uint8_t sha3_256(uint8_t output[32], const uint8_t *input, size_t input_len);
uint8_t sha3_384(uint8_t output[48], const uint8_t *input, size_t input_len);
uint8_t sha3_512(uint8_t output[64], const uint8_t *input, size_t input_len);
uint8_t sha3_shake128(uint8_t *output, size_t output_len, const uint8_t *input, size_t input_len);
uint8_t sha3_shake256(uint8_t *output, size_t output_len, const uint8_t *input, size_t input_len);

#endif //CT_ALGO_SHA3_H
