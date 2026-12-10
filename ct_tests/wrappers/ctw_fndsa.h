#ifndef CT_ALGO_CTW_FNDSA_H
#define CT_ALGO_CTW_FNDSA_H

// Wrappers used by the constant-time tests (ct_tests) of the module fndsa. They give the functions an interface
// made of integers and arrays of integers, restrict the secret inputs to the domain of the function (without any
// branch on them), and keep the public data (message, nonce, sampler state) out of the secret arguments.

#include <stddef.h>
#include <stdint.h>

#define CTW_FNDSA_SAMPLER_BYTES 36
#define CTW_FNDSA_SEED_BYTES 32

// shifts: the amount is reduced to [0, 63]
uint64_t ctw_fndsa_fpr_shift_right(uint64_t x, uint32_t n);
uint64_t ctw_fndsa_fpr_shift_right_not_constant_time(uint64_t x, uint32_t n);
uint64_t ctw_fndsa_fpr_shift_left(uint64_t x, uint32_t n);
uint64_t ctw_fndsa_fpr_shift_left_not_constant_time(uint64_t x, uint32_t n);
uint64_t ctw_fndsa_fpr_shift_right_sticky(uint64_t x, uint32_t n);
uint64_t ctw_fndsa_fpr_shift_right_sticky_not_constant_time(uint64_t x, uint32_t n);
uint64_t ctw_fndsa_fpr_normalize(uint64_t x);
uint64_t ctw_fndsa_fpr_normalize_not_constant_time(uint64_t x);

// arithmetic modulo q: the operands are first reduced to [0, q) (or to [0, 2^28) for the reduction)
uint16_t ctw_fndsa_mod_q_reduce(uint32_t x);
uint16_t ctw_fndsa_mod_q_reduce_not_constant_time(uint32_t x);
uint16_t ctw_fndsa_mod_q_add(uint16_t a, uint16_t b);
uint16_t ctw_fndsa_mod_q_add_not_constant_time(uint16_t a, uint16_t b);
uint16_t ctw_fndsa_mod_q_sub(uint16_t a, uint16_t b);
uint16_t ctw_fndsa_mod_q_sub_not_constant_time(uint16_t a, uint16_t b);
uint16_t ctw_fndsa_mod_q_mul(uint16_t a, uint16_t b);
uint16_t ctw_fndsa_mod_q_mul_not_constant_time(uint16_t a, uint16_t b);
uint16_t ctw_fndsa_mod_q_inverse(uint16_t a);
uint16_t ctw_fndsa_mod_q_inverse_not_constant_time(uint16_t a);
int16_t ctw_fndsa_mod_q_center(uint16_t a);
int16_t ctw_fndsa_mod_q_center_not_constant_time(uint16_t a);
uint8_t ctw_fndsa_ntt(uint16_t a[512]);
uint8_t ctw_fndsa_inverse_ntt(uint16_t a[512]);

// sampler: the random bytes are given explicitly (they are the secret), the center and the standard deviation are
// built from secret integers so that they are in the range of the sampler
uint8_t ctw_fndsa_sampler_init(const uint8_t seed[CTW_FNDSA_SEED_BYTES]);
uint8_t ctw_fndsa_sampler_init_with_random_bytes(const uint8_t random_bytes[CTW_FNDSA_SAMPLER_BYTES]);
int32_t ctw_fndsa_sampler_base(const uint8_t random_bytes[9]);
int32_t ctw_fndsa_sampler_base_not_constant_time(const uint8_t random_bytes[9]);
uint8_t ctw_fndsa_sampler_bernoulli_exp(const uint8_t random_bytes[8], uint16_t x_fixed_point, uint8_t ccs_offset);
uint8_t ctw_fndsa_sampler_bernoulli_exp_not_constant_time(const uint8_t random_bytes[8], uint16_t x_fixed_point, uint8_t ccs_offset);
int32_t ctw_fndsa_sampler_z(const uint8_t random_bytes[CTW_FNDSA_SAMPLER_BYTES], int16_t mu_fixed_point, uint8_t sigma_offset);
int32_t ctw_fndsa_sampler_z_not_constant_time(const uint8_t random_bytes[CTW_FNDSA_SAMPLER_BYTES], int16_t mu_fixed_point, uint8_t sigma_offset);

// signature with the secret key of the official known-answer test number 0: the key is made secret through
// key_mask (see ctw_fndsa.c); the message and the nonce are public constants
uint8_t ctw_fndsa_sign(uint8_t signature[666], const uint8_t key_mask[1281], const uint8_t seed[CTW_FNDSA_SEED_BYTES]);
uint8_t ctw_fndsa_sign_not_constant_time(uint8_t signature[666], const uint8_t key_mask[1281], const uint8_t seed[CTW_FNDSA_SEED_BYTES]);
uint8_t ctw_fndsa_sign_with_sampler(uint8_t signature[666], const uint8_t key_mask[1281], const uint8_t seed[CTW_FNDSA_SEED_BYTES]);
uint8_t ctw_fndsa_sign_with_sampler_not_constant_time(uint8_t signature[666], const uint8_t key_mask[1281], const uint8_t seed[CTW_FNDSA_SEED_BYTES]);

// f and g of the same key, made secret in the same way
uint8_t ctw_fndsa_solve_ntru_not_constant_time(int8_t F[512], int8_t G[512], const uint8_t key_mask[1281]);

#endif //CT_ALGO_CTW_FNDSA_H
