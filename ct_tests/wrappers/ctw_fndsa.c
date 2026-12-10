#include <src/fndsa/fndsa.h>
#include <src/fndsa/fndsa_fft.h>
#include <src/utils/utils.h>
#include "ctw_fndsa.h"
#include "ctw_fndsa_kat.h"

// Shifts

uint64_t ctw_fndsa_fpr_shift_right(uint64_t x, uint32_t n) { return fndsa_fpr_shift_right(x, n & 63u); }
uint64_t ctw_fndsa_fpr_shift_right_not_constant_time(uint64_t x, uint32_t n) { return fndsa_fpr_shift_right_not_constant_time(x, n & 63u); }
uint64_t ctw_fndsa_fpr_shift_left(uint64_t x, uint32_t n) { return fndsa_fpr_shift_left(x, n & 63u); }
uint64_t ctw_fndsa_fpr_shift_left_not_constant_time(uint64_t x, uint32_t n) { return fndsa_fpr_shift_left_not_constant_time(x, n & 63u); }
uint64_t ctw_fndsa_fpr_shift_right_sticky(uint64_t x, uint32_t n) { return fndsa_fpr_shift_right_sticky(x, n & 63u); }
uint64_t ctw_fndsa_fpr_shift_right_sticky_not_constant_time(uint64_t x, uint32_t n) { return fndsa_fpr_shift_right_sticky_not_constant_time(x, n & 63u); }

// the number of positions is added to the result so that it is not optimised away
uint64_t ctw_fndsa_fpr_normalize(uint64_t x) {
    uint32_t shift;

    return fndsa_fpr_normalize(x, &shift) + shift;
}

uint64_t ctw_fndsa_fpr_normalize_not_constant_time(uint64_t x) {
    uint32_t shift;

    return fndsa_fpr_normalize_not_constant_time(x, &shift) + shift;
}

// Arithmetic modulo q

uint16_t ctw_fndsa_mod_q_reduce(uint32_t x) { return fndsa_mod_q_reduce(x & 0x0FFFFFFFu); }
uint16_t ctw_fndsa_mod_q_reduce_not_constant_time(uint32_t x) { return fndsa_mod_q_reduce_not_constant_time(x & 0x0FFFFFFFu); }

#define CTW_FNDSA_BINARY(name) \
    uint16_t ctw_##name(uint16_t a, uint16_t b) { return name(fndsa_mod_q_reduce(a), fndsa_mod_q_reduce(b)); }
CTW_FNDSA_BINARY(fndsa_mod_q_add)
CTW_FNDSA_BINARY(fndsa_mod_q_add_not_constant_time)
CTW_FNDSA_BINARY(fndsa_mod_q_sub)
CTW_FNDSA_BINARY(fndsa_mod_q_sub_not_constant_time)
CTW_FNDSA_BINARY(fndsa_mod_q_mul)
CTW_FNDSA_BINARY(fndsa_mod_q_mul_not_constant_time)

uint16_t ctw_fndsa_mod_q_inverse(uint16_t a) { return fndsa_mod_q_inverse(fndsa_mod_q_reduce(a)); }
uint16_t ctw_fndsa_mod_q_inverse_not_constant_time(uint16_t a) { return fndsa_mod_q_inverse_not_constant_time(fndsa_mod_q_reduce(a)); }
int16_t ctw_fndsa_mod_q_center(uint16_t a) { return fndsa_mod_q_center(fndsa_mod_q_reduce(a)); }
int16_t ctw_fndsa_mod_q_center_not_constant_time(uint16_t a) { return fndsa_mod_q_center_not_constant_time(fndsa_mod_q_reduce(a)); }

uint8_t ctw_fndsa_ntt(uint16_t a[512]) {
    for (uint16_t i = 0; i < 512; ++i)
        a[i] = fndsa_mod_q_reduce(a[i]);
    return fndsa_ntt(a);
}

uint8_t ctw_fndsa_inverse_ntt(uint16_t a[512]) {
    for (uint16_t i = 0; i < 512; ++i)
        a[i] = fndsa_mod_q_reduce(a[i]);
    return fndsa_inverse_ntt(a);
}

// Sampler

// 1 / sigma_max = 1 / 1.8205, and 1 / 2
#define CTW_FNDSA_INVERSE_SIGMA_MAX 0x3FE193DCD8464F73ull
#define CTW_FNDSA_ONE_HALF 0x3FE0000000000000ull

uint8_t ctw_fndsa_sampler_init(const uint8_t seed[CTW_FNDSA_SEED_BYTES]) {
    fndsa_sampler_t sampler;

    return fndsa_sampler_init(&sampler, seed, CTW_FNDSA_SEED_BYTES);
}

uint8_t ctw_fndsa_sampler_init_with_random_bytes(const uint8_t random_bytes[CTW_FNDSA_SAMPLER_BYTES]) {
    fndsa_sampler_t sampler;

    return fndsa_sampler_init_with_random_bytes(&sampler, random_bytes, CTW_FNDSA_SAMPLER_BYTES);
}

int32_t ctw_fndsa_sampler_base(const uint8_t random_bytes[9]) {
    fndsa_sampler_t sampler;

    fndsa_sampler_init_with_random_bytes(&sampler, random_bytes, 9);
    return fndsa_sampler_base(&sampler);
}

int32_t ctw_fndsa_sampler_base_not_constant_time(const uint8_t random_bytes[9]) {
    fndsa_sampler_t sampler;

    fndsa_sampler_init_with_random_bytes(&sampler, random_bytes, 9);
    return fndsa_sampler_base_not_constant_time(&sampler);
}

// x = x_fixed_point / 2^10 is in [0, 64) and ccs = 1/2 + (ccs_offset mod 128) / 2^8 is in [1/2, 1)
uint8_t ctw_fndsa_sampler_bernoulli_exp(const uint8_t random_bytes[8], uint16_t x_fixed_point, uint8_t ccs_offset) {
    fndsa_sampler_t sampler;

    fndsa_sampler_init_with_random_bytes(&sampler, random_bytes, 8);
    return fndsa_sampler_bernoulli_exp(&sampler, fndsa_fpr_scaled(x_fixed_point, -10),
                                       fndsa_fpr_add(CTW_FNDSA_ONE_HALF, fndsa_fpr_scaled(ccs_offset & 0x7F, -8)));
}

uint8_t ctw_fndsa_sampler_bernoulli_exp_not_constant_time(const uint8_t random_bytes[8], uint16_t x_fixed_point, uint8_t ccs_offset) {
    fndsa_sampler_t sampler;

    fndsa_sampler_init_with_random_bytes(&sampler, random_bytes, 8);
    return fndsa_sampler_bernoulli_exp_not_constant_time(&sampler, fndsa_fpr_scaled(x_fixed_point, -10),
                                                         fndsa_fpr_add(CTW_FNDSA_ONE_HALF, fndsa_fpr_scaled(ccs_offset & 0x7F, -8)));
}

// mu = mu_fixed_point / 2^6 is in [-512, 512) and 1 / sigma = 1 / sigma_max + (sigma_offset mod 128) / 2^10,
// i.e. sigma is in [1.485, 1.8205], inside the range of the sampler.
// The random bytes cover two iterations of the sampler; after them the sampler reads zeros, and for these values
// of sigma an iteration made of zeros is always accepted: the function terminates whatever the secret inputs are.
int32_t ctw_fndsa_sampler_z(const uint8_t random_bytes[CTW_FNDSA_SAMPLER_BYTES], int16_t mu_fixed_point, uint8_t sigma_offset) {
    fndsa_sampler_t sampler;

    fndsa_sampler_init_with_random_bytes(&sampler, random_bytes, CTW_FNDSA_SAMPLER_BYTES);
    return fndsa_sampler_z(&sampler, fndsa_fpr_scaled(mu_fixed_point, -6),
                           fndsa_fpr_add(CTW_FNDSA_INVERSE_SIGMA_MAX, fndsa_fpr_scaled(sigma_offset & 0x7F, -10)));
}

int32_t ctw_fndsa_sampler_z_not_constant_time(const uint8_t random_bytes[CTW_FNDSA_SAMPLER_BYTES], int16_t mu_fixed_point, uint8_t sigma_offset) {
    fndsa_sampler_t sampler;

    fndsa_sampler_init_with_random_bytes(&sampler, random_bytes, CTW_FNDSA_SAMPLER_BYTES);
    return fndsa_sampler_z_not_constant_time(&sampler, fndsa_fpr_scaled(mu_fixed_point, -6),
                                             fndsa_fpr_add(CTW_FNDSA_INVERSE_SIGMA_MAX, fndsa_fpr_scaled(sigma_offset & 0x7F, -10)));
}

// Signature

// A secret key must be valid to be used, and the harness can only give random bytes to a secret argument.
// The secret key of the official known-answer test is therefore combined with the secret argument key_mask in a way
// that does not change its value but makes every byte depend on the secret: mask ^ barrier(mask) = 0, and neither
// the compiler nor Valgrind (which tracks the secret through the two exclusive ors) can see that it is zero.
static void ctw_fndsa_secret_key(uint8_t secret_key[1281], const uint8_t key_mask[1281]) {
    for (uint16_t i = 0; i < 1281; ++i)
        secret_key[i] = (uint8_t) (ctw_fndsa_kat_secret_key[i] ^ key_mask[i] ^ (uint8_t) utils_value_barrier_uint32_t(key_mask[i]));
}

static const uint8_t ctw_fndsa_message[12] = {'c', 't', '_', 't', 'e', 's', 't', 's', ' ', 'm', 's', 'g'};
static const uint8_t ctw_fndsa_nonce[FNDSA_NONCE_BYTE_SIZE] = {0x6E, 0x6F, 0x6E, 0x63, 0x65};

uint8_t ctw_fndsa_sign(uint8_t signature[666], const uint8_t key_mask[1281], const uint8_t seed[CTW_FNDSA_SEED_BYTES]) {
    uint8_t secret_key[1281];

    ctw_fndsa_secret_key(secret_key, key_mask);
    return fndsa_sign(signature, secret_key, ctw_fndsa_message, sizeof(ctw_fndsa_message), ctw_fndsa_nonce, seed, CTW_FNDSA_SEED_BYTES);
}

uint8_t ctw_fndsa_sign_not_constant_time(uint8_t signature[666], const uint8_t key_mask[1281], const uint8_t seed[CTW_FNDSA_SEED_BYTES]) {
    uint8_t secret_key[1281];

    ctw_fndsa_secret_key(secret_key, key_mask);
    return fndsa_sign_not_constant_time(signature, secret_key, ctw_fndsa_message, sizeof(ctw_fndsa_message), ctw_fndsa_nonce, seed,
                                        CTW_FNDSA_SEED_BYTES);
}

uint8_t ctw_fndsa_sign_with_sampler(uint8_t signature[666], const uint8_t key_mask[1281], const uint8_t seed[CTW_FNDSA_SEED_BYTES]) {
    uint8_t secret_key[1281];
    fndsa_sampler_t sampler;

    ctw_fndsa_secret_key(secret_key, key_mask);
    fndsa_sampler_init(&sampler, seed, CTW_FNDSA_SEED_BYTES);
    return fndsa_sign_with_sampler(signature, secret_key, ctw_fndsa_message, sizeof(ctw_fndsa_message), ctw_fndsa_nonce, &sampler);
}

uint8_t ctw_fndsa_sign_with_sampler_not_constant_time(uint8_t signature[666], const uint8_t key_mask[1281],
                                                      const uint8_t seed[CTW_FNDSA_SEED_BYTES]) {
    uint8_t secret_key[1281];
    fndsa_sampler_t sampler;

    ctw_fndsa_secret_key(secret_key, key_mask);
    fndsa_sampler_init(&sampler, seed, CTW_FNDSA_SEED_BYTES);
    return fndsa_sign_with_sampler_not_constant_time(signature, secret_key, ctw_fndsa_message, sizeof(ctw_fndsa_message),
                                                     ctw_fndsa_nonce, &sampler);
}

uint8_t ctw_fndsa_solve_ntru_not_constant_time(int8_t F[512], int8_t G[512], const uint8_t key_mask[1281]) {
    uint8_t secret_key[1281];
    int8_t f[512], g[512], official_F[512];

    ctw_fndsa_secret_key(secret_key, key_mask);
    fndsa_decode_secret_key(f, g, official_F, secret_key);
    return fndsa_solve_ntru_not_constant_time(F, G, f, g);
}
