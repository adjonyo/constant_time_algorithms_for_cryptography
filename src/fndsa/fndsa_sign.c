#include <main/constants.h>

#include "fndsa.h"
#include "fndsa_fft.h"
#include "../utils/utils.h"

// Constants of the Gaussian sampler, as bit patterns of doubles (Falcon specification, sections 3.9.3 and 3.13;
// the values are those of the reference implementation for n = 512)

// 1 / (2 sigma_max^2), sigma_max = 1.8205
#define FNDSA_INVERSE_2_SIGMA_MAX_SQUARED 0x3FC34F8BC183BBC2ull
// 1 / sigma, sigma = 165.7366171829776 (standard deviation of the signatures)
#define FNDSA_INVERSE_SIGMA 0x3F78B6C2DE64C7CAull
// sigma_min = 1.2778336969128337
#define FNDSA_SIGMA_MIN 0x3FF47201BF1F7A75ull
// ln(2) and 1 / ln(2)
#define FNDSA_LOG_2 0x3FE62E42FEFA39EFull
#define FNDSA_INVERSE_LOG_2 0x3FF71547652B82FEull
// 2^63
#define FNDSA_TWO_POWER_63 0x43E0000000000000ull
// 1 / q
#define FNDSA_INVERSE_MODULUS 0x3F1554E39097A782ull

// if the sampler is correct, a signature attempt fails with a small probability:
// this bound is only there to stop on an invalid secret key
#define FNDSA_SIGN_MAX_ATTEMPTS 64u

// Random bits

uint8_t fndsa_sampler_init(fndsa_sampler_t *sampler, const uint8_t *seed, size_t seed_len) {
    sampler->random_bytes = NULL;
    sampler->random_bytes_len = 0;
    sampler->position = 0;
    sha3_init(&sampler->shake, SHA3_SHAKE256_RATE);
    sha3_absorb(&sampler->shake, seed, seed_len);
    sha3_finalize(&sampler->shake, SHA3_DOMAIN_SHAKE);
    return SUCCESS;
}

uint8_t fndsa_sampler_init_with_random_bytes(fndsa_sampler_t *sampler, const uint8_t *random_bytes, size_t random_bytes_len) {
    if (random_bytes == NULL)
        return FAILURE;
    sampler->random_bytes = random_bytes;
    sampler->random_bytes_len = random_bytes_len;
    sampler->position = 0;
    sha3_init(&sampler->shake, SHA3_SHAKE256_RATE);
    return SUCCESS;
}

// the source of the bytes and the number of bytes already read are public
static void fndsa_sampler_get_bytes(fndsa_sampler_t *sampler, uint8_t *output, size_t output_len) {
    if (sampler->random_bytes == NULL) {
        sha3_squeeze(&sampler->shake, output, output_len);
        return;
    }
    for (size_t i = 0; i < output_len; ++i) {
        output[i] = 0;
        if (sampler->position < sampler->random_bytes_len)
            output[i] = sampler->random_bytes[sampler->position++];
    }
}

// Base sampler

#define FNDSA_RCDT_SIZE 18u

// Reverse cumulative distribution table of the half Gaussian of standard deviation sigma_max, scaled by 2^72
// (Falcon specification, table 3.1, RCDT). Each 72-bit entry is split in three 24-bit limbs, most significant first.
static const uint32_t fndsa_rcdt[FNDSA_RCDT_SIZE][3] = {
    {10745844u,  3068844u,  3741698u},
    { 5559083u,  1580863u,  8248194u},
    { 2260429u, 13669192u,  2736639u},
    {  708981u,  4421575u, 10046180u},
    {  169348u,  7122675u,  4136815u},
    {   30538u, 13063405u,  7650655u},
    {    4132u, 14505003u,  7826148u},
    {     417u, 16768101u, 11363290u},
    {      31u,  8444042u,  8086568u},
    {       1u, 12844466u,   265321u},
    {       0u,  1232676u, 13644283u},
    {       0u,    38047u,  9111839u},
    {       0u,      870u,  6138264u},
    {       0u,       14u, 12545723u},
    {       0u,        0u,  3104126u},
    {       0u,        0u,    28824u},
    {       0u,        0u,      198u},
    {       0u,        0u,        1u}
};

// BaseSampler (Falcon specification, algorithm 12):
// z0 is the number of entries of the table that are larger than a random 72-bit integer u.
// The sample is secret: the whole table is always scanned, and each comparison is the borrow of a subtraction.
int32_t fndsa_sampler_base(fndsa_sampler_t *sampler) {
    uint8_t random_bytes[9];
    uint32_t u0, u1, u2, borrow;
    int32_t z0 = 0;

    fndsa_sampler_get_bytes(sampler, random_bytes, sizeof(random_bytes));
    // u = u2 2^48 + u1 2^24 + u0, the first byte being the most significant one
    u2 = ((uint32_t) random_bytes[0] << 16u) | ((uint32_t) random_bytes[1] << 8u) | (uint32_t) random_bytes[2];
    u1 = ((uint32_t) random_bytes[3] << 16u) | ((uint32_t) random_bytes[4] << 8u) | (uint32_t) random_bytes[5];
    u0 = ((uint32_t) random_bytes[6] << 16u) | ((uint32_t) random_bytes[7] << 8u) | (uint32_t) random_bytes[8];

    for (uint8_t i = 0; i < FNDSA_RCDT_SIZE; ++i) {
        // borrow of u - table[i], limb by limb: it is 1 if and only if u < table[i]
        borrow = (u0 - fndsa_rcdt[i][2]) >> 31u;
        borrow = (u1 - fndsa_rcdt[i][1] - borrow) >> 31u;
        borrow = (u2 - fndsa_rcdt[i][0] - borrow) >> 31u;
        z0 += (int32_t) borrow;
    }
    utils_secure_zero(random_bytes, sizeof(random_bytes));
    return z0;
}

// Bernoulli sampler

// high 64 bits of the 128-bit product a * b, from 32 x 32 -> 64 bits products
static uint64_t fndsa_mul_high_uint64_t(uint64_t a, uint64_t b) {
    uint64_t a0 = a & 0xFFFFFFFFu, a1 = a >> 32u, b0 = b & 0xFFFFFFFFu, b1 = b >> 32u;
    uint64_t middle = a0 * b1 + ((a0 * b0) >> 32u);
    uint64_t middle_2 = a1 * b0 + (middle & 0xFFFFFFFFu);

    return a1 * b1 + (middle >> 32u) + (middle_2 >> 32u);
}

#define FNDSA_EXP_POLYNOMIAL_SIZE 13u

// coefficients of a polynomial approximation of 2^63 exp(-x) on [0, ln 2], from FACCT (https://eprint.iacr.org/2018/1234);
// values of the Falcon specification, section 3.9.3
static const uint64_t fndsa_exp_polynomial[FNDSA_EXP_POLYNOMIAL_SIZE] = {
    0x00000004741183A3ull, 0x00000036548CFC06ull, 0x0000024FDCBF140Aull, 0x0000171D939DE045ull,
    0x0000D00CF58F6F84ull, 0x000680681CF796E3ull, 0x002D82D8305B0FEAull, 0x011111110E066FD0ull,
    0x0555555555070F00ull, 0x155555555581FF00ull, 0x400000000002B400ull, 0x7FFFFFFFFFFF4800ull,
    0x8000000000000000ull
};

// ApproxExp (Falcon specification, algorithm 13):
// return an approximation of 2^63 ccs exp(-x), for 0 <= x < ln 2 and 0 <= ccs <= 1:
// evaluation of the polynomial by the rule of Horner, in fixed point arithmetic with 63 fractional bits
static uint64_t fndsa_sampler_approx_exp(fndsa_fpr_t x, fndsa_fpr_t ccs) {
    uint64_t y = fndsa_exp_polynomial[0];
    // 2^64 x: the high half of the product by z is the product by x
    uint64_t z = (uint64_t) fndsa_fpr_trunc(fndsa_fpr_mul(x, FNDSA_TWO_POWER_63)) << 1u;

    fndsa_fpr_t scaled_ccs = fndsa_fpr_mul(ccs, FNDSA_TWO_POWER_63);
    uint64_t is_in_range = fndsa_fpr_is_less_than(scaled_ccs, FNDSA_TWO_POWER_63);

    for (uint8_t i = 1; i < FNDSA_EXP_POLYNOMIAL_SIZE; ++i)
        y = fndsa_exp_polynomial[i] - fndsa_mul_high_uint64_t(z, y);
    // 2^63 ccs, saturated to 2^63 - 1: ccs = 1 happens when sigma is exactly sigma_min, and 2^63 does not fit
    // in the signed 64-bit integer returned by the truncation (the selection is done with a mask)
    z = (uint64_t) fndsa_fpr_trunc(scaled_ccs);
    is_in_range = 0u - (uint64_t) utils_value_barrier_uint32_t((uint32_t) is_in_range);
    z = (z & is_in_range) | (0x7FFFFFFFFFFFFFFFull & ~is_in_range);
    return fndsa_mul_high_uint64_t(z << 1u, y);
}

// BerExp (Falcon specification, algorithm 14): return 1 with probability ccs * exp(-x), for x >= 0 and 0 < ccs <= 1
uint8_t fndsa_sampler_bernoulli_exp(fndsa_sampler_t *sampler, fndsa_fpr_t x, fndsa_fpr_t ccs) {
    uint8_t random_bytes[8];
    // x = s ln(2) + r with 0 <= r < ln(2): exp(-x) = 2^(-s) exp(-r)
    int64_t s = fndsa_fpr_trunc(fndsa_fpr_mul(x, FNDSA_INVERSE_LOG_2));
    fndsa_fpr_t r = fndsa_fpr_sub(x, fndsa_fpr_mul(fndsa_fpr_of(s), FNDSA_LOG_2));
    // s is limited to 63 (the probability is then negligible)
    uint32_t shift = utils_select_uint32_t(63u, (uint32_t) s, (uint32_t) utils_is_less_than_uint32_t(63u, (uint32_t) s));
    // z = 2^(64-s) ccs exp(-r), minus one so that it fits in 64 bits when s = 0
    uint64_t z = (fndsa_sampler_approx_exp(r, ccs) << 1u) - 1u;
    uint64_t w = 0;

    // the shift amount is secret: barrel shifter
    for (uint8_t k = 0; k < 6; ++k)
        z ^= (z ^ (z >> (1u << k))) & (0u - (uint64_t) utils_value_barrier_uint32_t((shift >> k) & 1u));

    // The result is the comparison w < z for a uniform 64-bit integer w.
    // The specification compares byte by byte, from the most significant one, and stops at the first difference
    // to save random bytes (it notes that this loop does not need to be constant time). Here the 8 bytes are always
    // drawn and compared, so that nothing at all depends on z; the result is the same, whatever the extra bytes are.
    fndsa_sampler_get_bytes(sampler, random_bytes, sizeof(random_bytes));
    for (uint8_t i = 0; i < 8; ++i)
        w = (w << 8u) | random_bytes[i];
    utils_secure_zero(random_bytes, sizeof(random_bytes));
    // borrow of the subtraction w - z
    return (uint8_t) ((w ^ ((w ^ z) | ((w - z) ^ z))) >> 63u);
}

// Sampler over the integers

// Sample z from the discrete Gaussian distribution of center mu and standard deviation sigma = 1 / inverse_sigma
// (SamplerZ: Falcon specification, algorithm 15, and Howe, Prest, Ricosset, Rossi, "Isochronous Gaussian Sampling:
// From Inception to Implementation", https://eprint.iacr.org/2019/1411).
// mu, sigma and the result are secret.
// The loop is a rejection loop: its number of iterations is not constant, and this is allowed. Each attempt uses
// fresh random bits, and the scaling factor ccs = sigma_min / sigma makes the acceptance probability of an attempt
// (almost) independent of mu, sigma and of the candidate: the number of iterations reveals nothing about them.
// This is the "isochronous" property proved in the paper above.
int32_t fndsa_sampler_z(fndsa_sampler_t *sampler, fndsa_fpr_t mu, fndsa_fpr_t inverse_sigma) {
    uint8_t random_byte;
    int64_t floor_mu = fndsa_fpr_floor(mu);
    // center in [0, 1)
    fndsa_fpr_t r = fndsa_fpr_sub(mu, fndsa_fpr_of(floor_mu));
    // 1 / (2 sigma^2)
    fndsa_fpr_t half_inverse_variance = fndsa_fpr_half(fndsa_fpr_sqr(inverse_sigma));
    fndsa_fpr_t ccs = fndsa_fpr_mul(inverse_sigma, FNDSA_SIGMA_MIN);
    fndsa_fpr_t x;
    int32_t z0, b, z;

    for (;;) {
        z0 = fndsa_sampler_base(sampler);
        fndsa_sampler_get_bytes(sampler, &random_byte, 1);
        b = random_byte & 1;
        // bimodal Gaussian: z = z0 + 1 if b = 1, z = -z0 if b = 0
        z = b + ((b << 1) - 1) * z0;
        // x = (z - r)^2 / (2 sigma^2) - z0^2 / (2 sigma_max^2), which is not negative
        x = fndsa_fpr_mul(fndsa_fpr_sqr(fndsa_fpr_sub(fndsa_fpr_of(z), r)), half_inverse_variance);
        x = fndsa_fpr_sub(x, fndsa_fpr_mul(fndsa_fpr_of((int64_t) z0 * z0), FNDSA_INVERSE_2_SIGMA_MAX_SQUARED));
        // the accept bit may be revealed (see above)
        if (fndsa_sampler_bernoulli_exp(sampler, x, ccs))
            return (int32_t) floor_mu + z;
    }
}

// Variable-time counterparts of the sampler

// BaseSampler written as a search in the table: the entries are decreasing, so the search stops at the first
// entry which is not larger than u.
// NOT CONSTANT TIME: the number of entries read, and the number of limbs compared for each entry, depend on the
// sample z0 (secret): the duration of the function is essentially z0. This is the leak exploited by the timing and
// cache attacks on Gaussian samplers (e.g. on BLISS).
int32_t fndsa_sampler_base_not_constant_time(fndsa_sampler_t *sampler) {
    uint8_t random_bytes[9];
    uint32_t u0, u1, u2;
    int32_t z0;

    fndsa_sampler_get_bytes(sampler, random_bytes, sizeof(random_bytes));
    u2 = ((uint32_t) random_bytes[0] << 16u) | ((uint32_t) random_bytes[1] << 8u) | (uint32_t) random_bytes[2];
    u1 = ((uint32_t) random_bytes[3] << 16u) | ((uint32_t) random_bytes[4] << 8u) | (uint32_t) random_bytes[5];
    u0 = ((uint32_t) random_bytes[6] << 16u) | ((uint32_t) random_bytes[7] << 8u) | (uint32_t) random_bytes[8];

    for (z0 = 0; z0 < (int32_t) FNDSA_RCDT_SIZE; ++z0) {
        // u >= table[z0]: comparison from the most significant limb, stopping at the first difference
        if (u2 != fndsa_rcdt[z0][0]) {
            if (u2 > fndsa_rcdt[z0][0])
                break;
        } else if (u1 != fndsa_rcdt[z0][1]) {
            if (u1 > fndsa_rcdt[z0][1])
                break;
        } else if (u0 >= fndsa_rcdt[z0][2]) {
            break;
        }
    }
    return z0;
}

// same as fndsa_sampler_approx_exp, with the variable-time floating-point functions and a branch for the saturation
static uint64_t fndsa_sampler_approx_exp_not_constant_time(fndsa_fpr_t x, fndsa_fpr_t ccs) {
    uint64_t y = fndsa_exp_polynomial[0];
    uint64_t z = (uint64_t) fndsa_fpr_trunc_not_constant_time(fndsa_fpr_mul_not_constant_time(x, FNDSA_TWO_POWER_63)) << 1u;
    fndsa_fpr_t scaled_ccs = fndsa_fpr_mul_not_constant_time(ccs, FNDSA_TWO_POWER_63);

    for (uint8_t i = 1; i < FNDSA_EXP_POLYNOMIAL_SIZE; ++i)
        y = fndsa_exp_polynomial[i] - fndsa_mul_high_uint64_t(z, y);
    if (fndsa_fpr_is_less_than_not_constant_time(scaled_ccs, FNDSA_TWO_POWER_63))
        z = (uint64_t) fndsa_fpr_trunc_not_constant_time(scaled_ccs);
    else
        z = 0x7FFFFFFFFFFFFFFFull;
    return fndsa_mul_high_uint64_t(z << 1u, y);
}

// BerExp exactly as in the Falcon specification (algorithm 14): the random bytes are compared with the bytes of z
// one at a time, from the most significant one, and the loop stops at the first difference.
// NOT CONSTANT TIME: branch on s > 63, shift of z by the secret amount s, and lazy comparison: the number of
// iterations (and of random bytes used) is the number of leading bytes that the random value shares with z.
// The specification accepts this last leak ("this loop does not need to be done in constant-time"): an iteration
// beyond the first one happens with probability 1/256 and reveals one byte of z, which itself depends on x.
// Because it uses fewer random bytes, the samples that follow in the same stream differ from those of
// fndsa_sampler_bernoulli_exp; the result of one call on the same bytes is the same.
uint8_t fndsa_sampler_bernoulli_exp_not_constant_time(fndsa_sampler_t *sampler, fndsa_fpr_t x, fndsa_fpr_t ccs) {
    int64_t s = fndsa_fpr_trunc_not_constant_time(fndsa_fpr_mul_not_constant_time(x, FNDSA_INVERSE_LOG_2));
    fndsa_fpr_t r = fndsa_fpr_sub_not_constant_time(x, fndsa_fpr_mul_not_constant_time(fndsa_fpr_of_not_constant_time(s), FNDSA_LOG_2));
    uint64_t z;
    uint8_t random_byte;
    int32_t w, i = 64;

    if (s > 63 || s < 0)
        s = 63;
    z = ((fndsa_sampler_approx_exp_not_constant_time(r, ccs) << 1u) - 1u) >> s;
    do {
        i -= 8;
        fndsa_sampler_get_bytes(sampler, &random_byte, 1);
        w = (int32_t) random_byte - (int32_t) ((z >> i) & 0xFFu);
    } while (w == 0 && i > 0);
    return w < 0;
}

// SamplerZ with the variable-time base sampler, Bernoulli sampler and floating-point functions.
// NOT CONSTANT TIME: everything that its components leak about the center mu, the standard deviation and the
// sample (branches and variable shifts of the floating-point functions, early exit of the table search, lazy
// comparison), plus the branch on the secret bit b.
int32_t fndsa_sampler_z_not_constant_time(fndsa_sampler_t *sampler, fndsa_fpr_t mu, fndsa_fpr_t inverse_sigma) {
    uint8_t random_byte;
    int64_t floor_mu = fndsa_fpr_floor_not_constant_time(mu);
    fndsa_fpr_t r = fndsa_fpr_sub_not_constant_time(mu, fndsa_fpr_of_not_constant_time(floor_mu));
    fndsa_fpr_t half_inverse_variance = fndsa_fpr_half_not_constant_time(fndsa_fpr_sqr_not_constant_time(inverse_sigma));
    fndsa_fpr_t ccs = fndsa_fpr_mul_not_constant_time(inverse_sigma, FNDSA_SIGMA_MIN);
    fndsa_fpr_t x;
    int32_t z0, z;

    for (;;) {
        z0 = fndsa_sampler_base_not_constant_time(sampler);
        fndsa_sampler_get_bytes(sampler, &random_byte, 1);
        if (random_byte & 1u)
            z = z0 + 1;
        else
            z = -z0;
        x = fndsa_fpr_mul_not_constant_time(fndsa_fpr_sqr_not_constant_time(fndsa_fpr_sub_not_constant_time(fndsa_fpr_of_not_constant_time(z), r)),
                                            half_inverse_variance);
        x = fndsa_fpr_sub_not_constant_time(x, fndsa_fpr_mul_not_constant_time(fndsa_fpr_of_not_constant_time((int64_t) z0 * z0),
                                                                              FNDSA_INVERSE_2_SIGMA_MAX_SQUARED));
        if (fndsa_sampler_bernoulli_exp_not_constant_time(sampler, x, ccs))
            return (int32_t) floor_mu + z;
    }
}

// Completion of the secret key

uint8_t fndsa_complete_secret_key(int8_t G[FNDSA_DEGREE], const int8_t f[FNDSA_DEGREE], const int8_t g[FNDSA_DEGREE],
                                  const int8_t F[FNDSA_DEGREE]) {
    uint16_t a[FNDSA_DEGREE], b[FNDSA_DEGREE], c[FNDSA_DEGREE];
    uint32_t invalid = 0;
    int32_t centered;

    // secret coefficients: from [-127, 127] to [0, q) with a mask
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        a[i] = (uint16_t) ((int32_t) f[i] + (int32_t) (FNDSA_MODULUS & utils_mask_uint32_t((uint32_t) (int32_t) f[i] >> 31u)));
        b[i] = (uint16_t) ((int32_t) g[i] + (int32_t) (FNDSA_MODULUS & utils_mask_uint32_t((uint32_t) (int32_t) g[i] >> 31u)));
        c[i] = (uint16_t) ((int32_t) F[i] + (int32_t) (FNDSA_MODULUS & utils_mask_uint32_t((uint32_t) (int32_t) F[i] >> 31u)));
    }
    fndsa_ntt(a);
    fndsa_ntt(b);
    fndsa_ntt(c);
    // f G - g F = q, hence G = g F / f mod q; the division is done value by value in the NTT domain
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        invalid |= (uint32_t) utils_is_zero_uint32_t(a[i]);
        b[i] = fndsa_mod_q_mul(fndsa_mod_q_mul(b[i], c[i]), fndsa_mod_q_inverse(a[i]));
    }
    fndsa_inverse_ntt(b);
    // the coefficients of G are small: its centered representative modulo q is G itself
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        centered = fndsa_mod_q_center(b[i]);
        invalid |= (uint32_t) utils_is_less_than_uint32_t(254u, (uint32_t) (centered + 127));
        G[i] = (int8_t) centered;
    }
    utils_secure_zero(a, sizeof(a));
    utils_secure_zero(b, sizeof(b));
    utils_secure_zero(c, sizeof(c));
    // the only thing revealed is whether the key is valid
    return (uint8_t) utils_is_zero_uint32_t(invalid);
}

// NOT CONSTANT TIME: branches on the signs of the secret coefficients, divisions (operator %, Euclidean inversion)
// on the secret values of the NTT, return at the first value of f which is not invertible or at the first
// coefficient of G which is out of range; the secret temporaries are not erased.
// When it fails, the content of G is not specified (the constant-time version always fills it).
uint8_t fndsa_complete_secret_key_not_constant_time(int8_t G[FNDSA_DEGREE], const int8_t f[FNDSA_DEGREE],
                                                    const int8_t g[FNDSA_DEGREE], const int8_t F[FNDSA_DEGREE]) {
    uint16_t a[FNDSA_DEGREE], b[FNDSA_DEGREE], c[FNDSA_DEGREE];
    int16_t centered;

    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        a[i] = (uint16_t) (f[i] < 0 ? f[i] + (int32_t) FNDSA_MODULUS : f[i]);
        b[i] = (uint16_t) (g[i] < 0 ? g[i] + (int32_t) FNDSA_MODULUS : g[i]);
        c[i] = (uint16_t) (F[i] < 0 ? F[i] + (int32_t) FNDSA_MODULUS : F[i]);
    }
    fndsa_ntt(a);
    fndsa_ntt(b);
    fndsa_ntt(c);
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        if (a[i] == 0)
            return FAILURE;
        b[i] = fndsa_mod_q_mul_not_constant_time(fndsa_mod_q_mul_not_constant_time(b[i], c[i]),
                                                 fndsa_mod_q_inverse_not_constant_time(a[i]));
    }
    fndsa_inverse_ntt(b);
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        centered = fndsa_mod_q_center_not_constant_time(b[i]);
        if (centered < -127 || centered > 127)
            return FAILURE;
        G[i] = (int8_t) centered;
    }
    return SUCCESS;
}

// Fast Fourier sampling

// Sample (z0, z1) close to the target (t0, t1), for the lattice whose Gram matrix is [[g00, g01], [adj(g01), g11]]
// (Falcon specification, algorithm 11, ffSampling). All the polynomials have degree n = 2^logn and are in FFT
// representation. On output, t0 and t1 are replaced by z0 and z1; g01 and g11 are overwritten.
//
// The specification first computes a tree (the LDL tree of the Gram matrix of the secret basis) and stores it with
// the secret key. Here the tree is computed on the fly during the sampling ("dynamic" variant of the reference
// implementation): at each node, the Gram matrix is decomposed as L D adj(L), the two diagonal elements d00 and d11
// are split in two halves and give the Gram matrices [[d_0, d_1], [adj(d_1), d_0]] of the two children.
// The recursion always has the same shape (the degree is public): 2n leaves for a tree of degree n.
//
// tmp must have room for 5 * n values.
// constant_time is a public flag: if it is 0, the leaves call fndsa_sampler_z_not_constant_time.
static void fndsa_ffsampling(fndsa_sampler_t *sampler, fndsa_fpr_t *t0, fndsa_fpr_t *t1,
                             const fndsa_fpr_t *g00, fndsa_fpr_t *g01, fndsa_fpr_t *g11, uint8_t logn, fndsa_fpr_t *tmp,
                             uint8_t constant_time) {
    uint16_t n = (uint16_t) (1u << logn), hn = n >> 1u;
    // halves of the target
    fndsa_fpr_t *half_0 = tmp, *half_1 = tmp + hn;
    // Gram matrix of a child; the same area then receives the merged z1
    fndsa_fpr_t *child_g00 = tmp + n, *child_g01 = child_g00 + hn, *child_g11 = child_g01 + hn;
    fndsa_fpr_t *z1 = tmp + n;
    fndsa_fpr_t *child_tmp = child_g11 + hn;
    fndsa_fpr_t inverse_sigma, difference;

    if (logn == 0) {
        // leaf: the two coordinates are sampled over the integers, with standard deviation sigma / sqrt(g00)
        inverse_sigma = fndsa_fpr_mul(fndsa_fpr_sqrt(g00[0]), FNDSA_INVERSE_SIGMA);
        // constant_time is a public flag: it selects the sampler of the variable-time signature
        if (constant_time) {
            t0[0] = fndsa_fpr_of(fndsa_sampler_z(sampler, t0[0], inverse_sigma));
            t1[0] = fndsa_fpr_of(fndsa_sampler_z(sampler, t1[0], inverse_sigma));
        } else {
            t0[0] = fndsa_fpr_of(fndsa_sampler_z_not_constant_time(sampler, t0[0], inverse_sigma));
            t1[0] = fndsa_fpr_of(fndsa_sampler_z_not_constant_time(sampler, t1[0], inverse_sigma));
        }
        return;
    }

    // g01 = l10, g11 = d11 (and d00 = g00)
    fndsa_fft_ldl(g00, g01, g11, logn);

    // right child: sample z1 close to t1, with the Gram matrix built from d11
    fndsa_fft_split(child_g00, child_g01, g11, logn);
    for (uint16_t j = 0; j < hn; ++j)
        child_g11[j] = child_g00[j];
    fndsa_fft_split(half_0, half_1, t1, logn);
    fndsa_ffsampling(sampler, half_0, half_1, child_g00, child_g01, child_g11, logn - 1u, child_tmp, constant_time);
    fndsa_fft_merge(z1, half_0, half_1, logn);

    // t0 = t0 + (t1 - z1) * l10, and t1 = z1
    for (uint16_t j = 0; j < n; ++j) {
        difference = fndsa_fpr_sub(t1[j], z1[j]);
        t1[j] = z1[j];
        z1[j] = difference;
    }
    fndsa_fft_mul(z1, g01, logn);
    fndsa_fft_add(t0, z1, logn);

    // left child: sample z0 close to the new t0, with the Gram matrix built from d00
    fndsa_fft_split(child_g00, child_g01, g00, logn);
    for (uint16_t j = 0; j < hn; ++j)
        child_g11[j] = child_g00[j];
    fndsa_fft_split(half_0, half_1, t0, logn);
    fndsa_ffsampling(sampler, half_0, half_1, child_g00, child_g01, child_g11, logn - 1u, child_tmp, constant_time);
    fndsa_fft_merge(t0, half_0, half_1, logn);
}

// Signature

// a = FFT of the polynomial with small integer coefficients, negated if negate = 1 (public flag)
static void fndsa_small_to_fft(fndsa_fpr_t a[FNDSA_DEGREE], const int8_t small[FNDSA_DEGREE], uint8_t negate) {
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i)
        a[i] = fndsa_fpr_of(negate ? -(int64_t) small[i] : (int64_t) small[i]);
    fndsa_fft(a, FNDSA_LOG_DEGREE);
}

// utils_secure_zero takes a 16-bit length
static void fndsa_secure_zero_fpr(fndsa_fpr_t *a, size_t count) {
    for (size_t i = 0; i < count; i += FNDSA_DEGREE)
        utils_secure_zero(a + i, (uint16_t) (FNDSA_DEGREE * sizeof(fndsa_fpr_t)));
}

// Last step of a signature attempt: s1 = c - round(v0) and s2 = -round(v1), and test of the norm of (s1, s2).
// Return SUCCESS if all the coefficients fit in 16 bits and if the squared norm is at most FNDSA_NORM_BOUND.
// v0 and v1 are secret until the attempt is accepted. Constant time: all the coefficients are rounded with
// fndsa_fpr_rint, the range test and the squared norm are accumulated without branch, and a single bit comes out.
uint8_t fndsa_round_and_check_norm(int16_t s2[FNDSA_DEGREE], const uint16_t c[FNDSA_DEGREE],
                                   const fndsa_fpr_t v0[FNDSA_DEGREE], const fndsa_fpr_t v1[FNDSA_DEGREE]) {
    int64_t s1_coefficient, s2_coefficient;
    uint64_t norm = 0, out_of_range = 0;

    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        s1_coefficient = (int64_t) c[i] - fndsa_fpr_rint(v0[i]);
        s2_coefficient = -fndsa_fpr_rint(v1[i]);
        // a coefficient x fits in 16 bits if and only if x + 2^15 is in [0, 2^16)
        out_of_range |= ((uint64_t) s1_coefficient + 32768u) >> 16u;
        out_of_range |= ((uint64_t) s2_coefficient + 32768u) >> 16u;
        s1_coefficient = (int16_t) (uint16_t) (uint64_t) s1_coefficient;
        s2_coefficient = (int16_t) (uint16_t) (uint64_t) s2_coefficient;
        s2[i] = (int16_t) s2_coefficient;
        norm += (uint64_t) (s1_coefficient * s1_coefficient) + (uint64_t) (s2_coefficient * s2_coefficient);
    }
    // norm < 2^41: FNDSA_NORM_BOUND - norm is negative (bit 63 set) if and only if the norm is too large.
    // The result is computed without branch; only this accept bit of the attempt is revealed, by the caller.
    out_of_range |= ((uint64_t) FNDSA_NORM_BOUND - norm) >> 63u;
    return (uint8_t) (1u ^ (uint32_t) ((out_of_range | (0u - out_of_range)) >> 63u));
}

// NOT CONSTANT TIME: return at the first coefficient which is out of range and as soon as the partial squared norm
// exceeds the bound: the time of a rejection reveals where (which coefficients of the rejected s1, s2 are large);
// the rounding also uses the variable-time fndsa_fpr_rint_not_constant_time.
// When it fails, only the first coefficients of s2 are written.
uint8_t fndsa_round_and_check_norm_not_constant_time(int16_t s2[FNDSA_DEGREE], const uint16_t c[FNDSA_DEGREE],
                                                     const fndsa_fpr_t v0[FNDSA_DEGREE], const fndsa_fpr_t v1[FNDSA_DEGREE]) {
    int64_t s1_coefficient, s2_coefficient;
    uint64_t norm = 0;

    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        s1_coefficient = (int64_t) c[i] - fndsa_fpr_rint_not_constant_time(v0[i]);
        s2_coefficient = -fndsa_fpr_rint_not_constant_time(v1[i]);
        if (s1_coefficient < -32768 || s1_coefficient > 32767 || s2_coefficient < -32768 || s2_coefficient > 32767)
            return FAILURE;
        s2[i] = (int16_t) s2_coefficient;
        norm += (uint64_t) (s1_coefficient * s1_coefficient) + (uint64_t) (s2_coefficient * s2_coefficient);
        if (norm > FNDSA_NORM_BOUND)
            return FAILURE;
    }
    return SUCCESS;
}

// Common code of fndsa_sign_with_sampler (constant_time = 1) and fndsa_sign_with_sampler_not_constant_time
// (constant_time = 0). The flag is public: it only selects which version of the secret-dependent steps is called.
static uint8_t fndsa_sign_core(uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                               const uint8_t *message, size_t message_len, const uint8_t nonce[FNDSA_NONCE_BYTE_SIZE],
                               fndsa_sampler_t *sampler, uint8_t constant_time) {
    int8_t f[FNDSA_DEGREE], g[FNDSA_DEGREE], F[FNDSA_DEGREE], G[FNDSA_DEGREE];
    uint16_t c[FNDSA_DEGREE];
    int16_t s2[FNDSA_DEGREE];
    // secret basis B = [[g, -f], [G, -F]] in FFT representation
    fndsa_fpr_t b00[FNDSA_DEGREE], b01[FNDSA_DEGREE], b10[FNDSA_DEGREE], b11[FNDSA_DEGREE];
    fndsa_fpr_t c_fft[FNDSA_DEGREE];
    fndsa_fpr_t g00[FNDSA_DEGREE], g01[FNDSA_DEGREE], g11[FNDSA_DEGREE];
    fndsa_fpr_t t0[FNDSA_DEGREE], t1[FNDSA_DEGREE];
    fndsa_fpr_t tmp[5u * FNDSA_DEGREE];
    uint8_t status = FAILURE, valid;

    if (constant_time) {
        valid = fndsa_decode_secret_key(f, g, F, secret_key);
        valid &= fndsa_complete_secret_key(G, f, g, F);
    } else {
        valid = fndsa_decode_secret_key_not_constant_time(f, g, F, secret_key) == SUCCESS
                && fndsa_complete_secret_key_not_constant_time(G, f, g, F) == SUCCESS;
    }

    // an invalid key is reported; this reveals nothing about a valid key
    if (valid == SUCCESS) {
        fndsa_small_to_fft(b00, g, 0);
        fndsa_small_to_fft(b01, f, 1);
        fndsa_small_to_fft(b10, G, 0);
        fndsa_small_to_fft(b11, F, 1);

        // c is public
        fndsa_hash_to_point(c, nonce, message, message_len);
        for (uint16_t i = 0; i < FNDSA_DEGREE; ++i)
            c_fft[i] = fndsa_fpr_of(c[i]);
        fndsa_fft(c_fft, FNDSA_LOG_DEGREE);
        fndsa_fft_mul_constant(c_fft, FNDSA_INVERSE_MODULUS, FNDSA_LOG_DEGREE);

        // Rejection loop: an attempt is restarted if the vector is too long or if its encoding is too large.
        // The number of attempts is allowed to vary: each attempt uses fresh random bits, and the sampled vectors,
        // accepted or not, have a distribution which does not depend on the secret basis.
        for (uint8_t attempt = 0; attempt < FNDSA_SIGN_MAX_ATTEMPTS && status == FAILURE; ++attempt) {
            // Gram matrix G = B adj(B) of the basis
            for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
                g00[i] = b00[i];
                g01[i] = b00[i];
                g11[i] = b10[i];
                t0[i] = b01[i];
                t1[i] = b11[i];
            }
            // g00 = b00 adj(b00) + b01 adj(b01)
            fndsa_fft_mul_adjoint(g00, b00, FNDSA_LOG_DEGREE);
            fndsa_fft_mul_adjoint(t0, b01, FNDSA_LOG_DEGREE);
            fndsa_fft_add(g00, t0, FNDSA_LOG_DEGREE);
            // g11 = b10 adj(b10) + b11 adj(b11)
            fndsa_fft_mul_adjoint(g11, b10, FNDSA_LOG_DEGREE);
            fndsa_fft_mul_adjoint(t1, b11, FNDSA_LOG_DEGREE);
            fndsa_fft_add(g11, t1, FNDSA_LOG_DEGREE);
            // g01 = b00 adj(b10) + b01 adj(b11)
            for (uint16_t i = 0; i < FNDSA_DEGREE; ++i)
                t0[i] = b01[i];
            fndsa_fft_mul_adjoint(g01, b10, FNDSA_LOG_DEGREE);
            fndsa_fft_mul_adjoint(t0, b11, FNDSA_LOG_DEGREE);
            fndsa_fft_add(g01, t0, FNDSA_LOG_DEGREE);

            // target (t0, t1) = (c, 0) B^(-1) = (c b11 / q, -c b01 / q), since det(B) = f G - g F = q
            for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
                t0[i] = c_fft[i];
                t1[i] = fndsa_fpr_neg(c_fft[i]);
            }
            fndsa_fft_mul(t0, b11, FNDSA_LOG_DEGREE);
            fndsa_fft_mul(t1, b01, FNDSA_LOG_DEGREE);

            // (z0, z1): lattice point close to the target, in the coordinates of the basis
            fndsa_ffsampling(sampler, t0, t1, g00, g01, g11, FNDSA_LOG_DEGREE, tmp, constant_time);

            // (c, 0) - (z0, z1) B = (c - z0 b00 - z1 b10, -z0 b01 - z1 b11) = (s1, s2)
            for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
                g00[i] = t0[i];
                g01[i] = t1[i];
            }
            fndsa_fft_mul(g00, b00, FNDSA_LOG_DEGREE);
            fndsa_fft_mul(g01, b10, FNDSA_LOG_DEGREE);
            fndsa_fft_add(g00, g01, FNDSA_LOG_DEGREE);
            fndsa_fft_mul(t0, b01, FNDSA_LOG_DEGREE);
            fndsa_fft_mul(t1, b11, FNDSA_LOG_DEGREE);
            fndsa_fft_add(t0, t1, FNDSA_LOG_DEGREE);
            fndsa_inverse_fft(g00, FNDSA_LOG_DEGREE);
            fndsa_inverse_fft(t0, FNDSA_LOG_DEGREE);

            // rounding, range and norm: only the accept bit of the attempt is revealed by the constant-time version
            if (constant_time)
                valid = fndsa_round_and_check_norm(s2, c, g00, t0);
            else
                valid = fndsa_round_and_check_norm_not_constant_time(s2, c, g00, t0);
            if (valid == SUCCESS) {
                // from now on s2 is the signature, or a rejected candidate that is no more sensitive
                status = fndsa_compress(signature + 1u + FNDSA_NONCE_BYTE_SIZE, FNDSA_COMPRESSED_S2_BYTE_SIZE, s2);
            }
        }
        if (status == SUCCESS) {
            signature[0] = FNDSA_SIGNATURE_HEADER;
            for (uint16_t i = 0; i < FNDSA_NONCE_BYTE_SIZE; ++i)
                signature[1u + i] = nonce[i];
        }
    }

    utils_secure_zero(f, sizeof(f));
    utils_secure_zero(g, sizeof(g));
    utils_secure_zero(F, sizeof(F));
    utils_secure_zero(G, sizeof(G));
    utils_secure_zero(s2, sizeof(s2));
    fndsa_secure_zero_fpr(b00, FNDSA_DEGREE);
    fndsa_secure_zero_fpr(b01, FNDSA_DEGREE);
    fndsa_secure_zero_fpr(b10, FNDSA_DEGREE);
    fndsa_secure_zero_fpr(b11, FNDSA_DEGREE);
    fndsa_secure_zero_fpr(g00, FNDSA_DEGREE);
    fndsa_secure_zero_fpr(g01, FNDSA_DEGREE);
    fndsa_secure_zero_fpr(g11, FNDSA_DEGREE);
    fndsa_secure_zero_fpr(t0, FNDSA_DEGREE);
    fndsa_secure_zero_fpr(t1, FNDSA_DEGREE);
    fndsa_secure_zero_fpr(tmp, 5u * FNDSA_DEGREE);
    return status;
}

uint8_t fndsa_sign(uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                   const uint8_t *message, size_t message_len, const uint8_t nonce[FNDSA_NONCE_BYTE_SIZE],
                   const uint8_t *seed, size_t seed_len) {
    fndsa_sampler_t sampler;
    uint8_t status;

    fndsa_sampler_init(&sampler, seed, seed_len);
    status = fndsa_sign_core(signature, secret_key, message, message_len, nonce, &sampler, 1);
    utils_secure_zero(&sampler, sizeof(sampler));
    return status;
}

uint8_t fndsa_sign_with_sampler(uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                                const uint8_t *message, size_t message_len, const uint8_t nonce[FNDSA_NONCE_BYTE_SIZE],
                                fndsa_sampler_t *sampler) {
    return fndsa_sign_core(signature, secret_key, message, message_len, nonce, sampler, 1);
}

// Signature with the variable-time version of the secret-dependent steps: decoding of the secret key with early
// exit, completion of G with divisions, sampler over the integers of the specification (table search with early
// exit, lazy Bernoulli comparison, variable-time floating point), rounding and norm test with early exit.
// NOT CONSTANT TIME: see the comment of each of these functions. The FFT, the LDL decomposition and the fast
// Fourier sampling are shared with the constant-time signature and still use the constant-time emulated doubles.
// The signature is valid, but it is not the one of fndsa_sign for the same seed: the lazy Bernoulli comparison
// uses fewer random bytes, so the two samplers do not read the same bytes after the first sample.
uint8_t fndsa_sign_not_constant_time(uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                                     const uint8_t *message, size_t message_len, const uint8_t nonce[FNDSA_NONCE_BYTE_SIZE],
                                     const uint8_t *seed, size_t seed_len) {
    fndsa_sampler_t sampler;

    fndsa_sampler_init(&sampler, seed, seed_len);
    return fndsa_sign_core(signature, secret_key, message, message_len, nonce, &sampler, 0);
}

// NOT CONSTANT TIME: see fndsa_sign_not_constant_time. With explicit random bytes, the sampler reads them exactly
// as the specification does (9 + 1 + the bytes of the lazy comparison for each iteration).
uint8_t fndsa_sign_with_sampler_not_constant_time(uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE],
                                                  const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                                                  const uint8_t *message, size_t message_len,
                                                  const uint8_t nonce[FNDSA_NONCE_BYTE_SIZE], fndsa_sampler_t *sampler) {
    return fndsa_sign_core(signature, secret_key, message, message_len, nonce, sampler, 0);
}
