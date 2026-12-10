#ifndef CT_ALGO_CTW_BIKE_H
#define CT_ALGO_CTW_BIKE_H

#include <stdint.h>
#include "src/bike/bike.h"

// Wrappers used by the constant-time tests of the module bike (ct_tests/targets/bike.py).
// The polynomials are passed as arrays of BIKE_BLOCK_WORD_SIZE 64-bit words.

uint8_t ctw_bike_polynomial_from_bytes(uint64_t *a, const uint8_t *bytes);
uint8_t ctw_bike_polynomial_to_bytes(uint8_t *bytes, uint64_t *a);
uint8_t ctw_bike_polynomial_add(uint64_t *c, uint64_t *a, uint64_t *b);
uint8_t ctw_bike_polynomial_multiply(uint64_t *c, uint64_t *a, uint64_t *b);
uint8_t ctw_bike_polynomial_multiply_not_constant_time(uint64_t *c, uint64_t *a, uint64_t *b);
uint8_t ctw_bike_polynomial_k_square(uint64_t *c, uint64_t *a, uint16_t k);
uint8_t ctw_bike_polynomial_invert(uint64_t *c, uint64_t *a);
uint8_t ctw_bike_polynomial_invert_not_constant_time(uint64_t *c, uint64_t *a);
uint32_t ctw_bike_polynomial_weight(uint64_t *a);
uint32_t ctw_bike_polynomial_weight_not_constant_time(uint64_t *a);

#define CTW_BIKE_SET_BITS_INDICES 16u

uint8_t ctw_bike_sample_indices(uint32_t *indices, const uint8_t *seed);
uint8_t ctw_bike_sample_indices_not_constant_time(uint32_t *indices, const uint8_t *seed);
uint8_t ctw_bike_polynomial_set_bits(uint64_t *a, const uint32_t *indices);
uint8_t ctw_bike_polynomial_set_bits_not_constant_time(uint64_t *a, const uint32_t *indices);

uint8_t ctw_bike_hash_h(uint64_t *e0, uint64_t *e1, const uint8_t *message);
uint8_t ctw_bike_hash_h_not_constant_time(uint64_t *e0, uint64_t *e1, const uint8_t *message);
uint8_t ctw_bike_hash_l(uint8_t *output, uint64_t *e0, uint64_t *e1);

uint32_t ctw_bike_decoder_threshold(uint32_t weight);
uint32_t ctw_bike_decoder_threshold_not_constant_time(uint32_t weight);
uint8_t ctw_bike_decoder_counters_at_least(uint64_t *flags, uint64_t *syndrome, const uint32_t *indices, uint32_t threshold);
uint8_t ctw_bike_decoder_counters_at_least_not_constant_time(uint64_t *flags, uint64_t *syndrome, const uint32_t *indices,
                                                             uint32_t threshold);
uint8_t ctw_bike_decode(uint64_t *e0, uint64_t *e1, const uint8_t *seed, const uint8_t *sigma, const uint8_t *message);
uint8_t ctw_bike_decode_not_constant_time(uint64_t *e0, uint64_t *e1, const uint8_t *seed, const uint8_t *sigma,
                                          const uint8_t *message);

uint8_t ctw_bike_encapsulate(uint8_t *ciphertext, uint8_t *shared_secret, const uint8_t *message);
uint8_t ctw_bike_encapsulate_not_constant_time(uint8_t *ciphertext, uint8_t *shared_secret, const uint8_t *message);
uint8_t ctw_bike_decapsulate(uint8_t *shared_secrets, const uint8_t *seed, const uint8_t *sigma, const uint8_t *message);
uint8_t ctw_bike_decapsulate_not_constant_time(uint8_t *shared_secrets, const uint8_t *seed, const uint8_t *sigma,
                                               const uint8_t *message);

#endif //CT_ALGO_CTW_BIKE_H
