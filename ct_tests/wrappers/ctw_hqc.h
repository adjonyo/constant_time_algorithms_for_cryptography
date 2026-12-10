#ifndef CT_ALGO_CTW_HQC_H
#define CT_ALGO_CTW_HQC_H

#include <stdint.h>
#include "src/hqc/hqc.h"

// Wrappers of the functions of src/hqc for the constant-time tests (Timecop and Binsec).
// The harnesses can only pass arrays and scalars of integer types: a vector (hqc_vector_t) is passed as
// an array of HQC_VECTOR_WORD_SIZE words, and the extendable output function is created from a seed.
// Every wrapper exists for the constant-time function and, when there is one, for its variable-time sibling.

#define CTW_HQC_DECLARE(S) \
    uint8_t ctw_hqc_vector_multiply##S(uint64_t *c, uint64_t *a, const uint64_t *b); \
    uint8_t ctw_hqc_vector_from_support##S(uint64_t *a, const uint32_t *raw_positions); \
    uint8_t ctw_hqc_sample_fixed_weight_with_rejection##S(uint64_t *a, const uint8_t *seed); \
    uint8_t ctw_hqc_sample_fixed_weight##S(uint64_t *a, const uint8_t *seed); \
    uint8_t ctw_hqc_reed_muller_encode##S(uint64_t *codeword, const uint8_t *message); \
    uint8_t ctw_hqc_reed_muller_decode##S(uint8_t *message, uint64_t *received); \
    uint8_t ctw_hqc_code_encode##S(uint64_t *codeword, const uint8_t *message); \
    uint8_t ctw_hqc_code_decode##S(uint8_t *message, uint64_t *received); \
    uint8_t ctw_hqc_pke_encrypt##S(uint64_t *u, uint64_t *v, const uint8_t *message, const uint8_t *theta); \
    uint8_t ctw_hqc_pke_decrypt##S(uint8_t *message, const uint8_t *decryption_key); \
    uint8_t ctw_hqc_kem_encapsulate##S(uint8_t *shared_secret, uint8_t *ciphertext, const uint8_t *message, const uint8_t *salt); \
    uint8_t ctw_hqc_kem_decapsulate##S(uint8_t *shared_secret, uint8_t *rejected_shared_secret, const uint8_t *seed);

CTW_HQC_DECLARE()
CTW_HQC_DECLARE(_not_constant_time)

uint8_t ctw_hqc_vector_add(uint64_t *c, const uint64_t *a, const uint64_t *b);
uint8_t ctw_hqc_vector_from_bytes(uint64_t *a, const uint8_t *bytes);
uint8_t ctw_hqc_vector_to_bytes(uint8_t *bytes, const uint64_t *a);

#endif //CT_ALGO_CTW_HQC_H
