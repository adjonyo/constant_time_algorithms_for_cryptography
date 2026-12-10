#ifndef CT_ALGO_CTW_SLHDSA_H
#define CT_ALGO_CTW_SLHDSA_H

#include <stdint.h>
#include "src/slhdsa/slhdsa.h"

// Wrappers of the functions of the module slhdsa for the constant-time tests, with SLH-DSA-SHAKE-128f.
// The arguments are the secret values (SK.seed, SK.prf, a secret hash input) and the output buffers.
// The public values (PK.seed, address, message, message digest, indices, context, additional randomness)
// are constants of ctw_slhdsa.c.

#define CTW_SLHDSA_N 16
#define CTW_SLHDSA_WOTS_LEN 35
#define CTW_SLHDSA_WOTS_BYTES 560
#define CTW_SLHDSA_XMSS_BYTES 608
#define CTW_SLHDSA_HT_BYTES 13376
#define CTW_SLHDSA_FORS_BYTES 3696
#define CTW_SLHDSA_SIG_BYTES 17088

uint8_t ctw_slhdsa_prf(uint8_t *output, const uint8_t *sk_seed);
uint8_t ctw_slhdsa_f(uint8_t *output, const uint8_t *input);
uint8_t ctw_slhdsa_h(uint8_t *output, const uint8_t *left, const uint8_t *right);
uint8_t ctw_slhdsa_t(uint8_t *output, const uint8_t *input);
uint8_t ctw_slhdsa_wots_message_to_digits(uint16_t *digits, const uint8_t *message);
uint8_t ctw_slhdsa_chain(uint8_t *output, const uint8_t *input);
uint8_t ctw_slhdsa_wots_pk_gen(uint8_t *pk, const uint8_t *sk_seed);
uint8_t ctw_slhdsa_wots_sign(uint8_t *signature, const uint8_t *sk_seed);
uint8_t ctw_slhdsa_xmss_node(uint8_t *node, const uint8_t *sk_seed, uint32_t height);
uint8_t ctw_slhdsa_xmss_sign(uint8_t *signature, const uint8_t *sk_seed);
uint8_t ctw_slhdsa_ht_sign(uint8_t *signature, const uint8_t *sk_seed);
uint8_t ctw_slhdsa_fors_sk_gen(uint8_t *sk, const uint8_t *sk_seed);
uint8_t ctw_slhdsa_fors_node(uint8_t *node, const uint8_t *sk_seed, uint32_t height);
uint8_t ctw_slhdsa_fors_sign(uint8_t *signature, const uint8_t *sk_seed);
uint8_t ctw_slhdsa_keygen_internal(uint8_t *pk, uint8_t *sk, const uint8_t *sk_seed, const uint8_t *sk_prf);
uint8_t ctw_slhdsa_sign_internal(uint8_t *signature, const uint8_t *sk_seed, const uint8_t *sk_prf);
uint8_t ctw_slhdsa_sign(uint8_t *signature, const uint8_t *sk_seed, const uint8_t *sk_prf);

#endif //CT_ALGO_CTW_SLHDSA_H
