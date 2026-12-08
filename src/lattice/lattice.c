#include <main/constants.h>

#include "lattice.h"
#include "../utils/utils.h"

// Compression

// floor(2^34 / (2 * q)) + 1
#define LATTICE_COMPRESS_MULTIPLIER 2580335ull
#define LATTICE_COMPRESS_SHIFT 34u

// return round(2^d * x / q) mod 2^d, for x in [0, q) and 1 <= d <= 11, without any division
uint16_t lattice_compress(uint16_t x, uint8_t d) {
    // round(2^d * x / q) = floor((2^(d+1) * x + q) / (2 * q))
    uint64_t numerator = ((uint64_t) x << (d + 1u)) + POLYNOMIAL_RING_MODULUS;

    // the division by the constant 2q is replaced by a multiplication and a shift:
    // the result is exact for all the numerators smaller than 2^24
    numerator = (numerator * LATTICE_COMPRESS_MULTIPLIER) >> LATTICE_COMPRESS_SHIFT;
    return (uint16_t) (numerator & ((1u << d) - 1u));
}

// same as lattice_compress, but using the division operator of C.
// NOT CONSTANT TIME: depending on the compiler, on its options and on the target processor,
// the division by the constant q may be compiled as a division instruction,
// whose execution time depends on the value of the (secret) numerator.
uint16_t lattice_compress_not_constant_time(uint16_t x, uint8_t d) {
    uint32_t numerator = ((uint32_t) x << d) + POLYNOMIAL_RING_MODULUS / 2;

    return (uint16_t) ((numerator / POLYNOMIAL_RING_MODULUS) & ((1u << d) - 1u));
}

// return round(q * y / 2^d), for y in [0, 2^d) and 1 <= d <= 11
// the division by a power of two is a shift
uint16_t lattice_decompress(uint16_t y, uint8_t d) {
    return (uint16_t) (((uint32_t) y * POLYNOMIAL_RING_MODULUS + (1u << (d - 1u))) >> d);
}

// Message encoding

// each bit of the message is encoded as the coefficient 0 (bit 0) or (q+1)/2 (bit 1)
uint8_t lattice_message_to_polynomial(polynomial_ring_element_t *a, const uint8_t message[LATTICE_MESSAGE_BYTE_SIZE]) {
    uint32_t mask;

    for (uint16_t i = 0; i < LATTICE_MESSAGE_BYTE_SIZE; ++i) {
        for (uint8_t j = 0; j < 8; ++j) {
            // the value barrier inside utils_mask_uint32_t prevents the compiler from
            // recognising that the mask is all zeros or all ones, and from emitting a branch
            mask = utils_mask_uint32_t((uint32_t) (message[i] >> j) & 0x1u);
            a->coefficients[8 * i + j] = (int16_t) (mask & ((POLYNOMIAL_RING_MODULUS + 1) / 2));
        }
    }
    return SUCCESS;
}

// same as lattice_message_to_polynomial, with a branch on the bits of the message
// NOT CONSTANT TIME: this function is only used as a reference in the tests.
uint8_t lattice_message_to_polynomial_not_constant_time(polynomial_ring_element_t *a, const uint8_t message[LATTICE_MESSAGE_BYTE_SIZE]) {
    for (uint16_t i = 0; i < LATTICE_MESSAGE_BYTE_SIZE; ++i) {
        for (uint8_t j = 0; j < 8; ++j) {
            if ((message[i] >> j) & 0x1u)
                a->coefficients[8 * i + j] = (POLYNOMIAL_RING_MODULUS + 1) / 2;
            else
                a->coefficients[8 * i + j] = 0;
        }
    }
    return SUCCESS;
}

// each coefficient, in [0, q), is decoded as the bit 1 if it is closer to (q+1)/2 than to 0
uint8_t lattice_polynomial_to_message(uint8_t message[LATTICE_MESSAGE_BYTE_SIZE], const polynomial_ring_element_t *a) {
    for (uint16_t i = 0; i < LATTICE_MESSAGE_BYTE_SIZE; ++i) {
        message[i] = 0;
        for (uint8_t j = 0; j < 8; ++j)
            message[i] |= (uint8_t) (lattice_compress((uint16_t) a->coefficients[8 * i + j], 1) << j);
    }
    return SUCCESS;
}

// Sampling

// sample the coefficients of a from the centered binomial distribution with eta = 2,
// i.e. each coefficient is (b0 + b1) - (b2 + b3), where b0, b1, b2, b3 are random bits
uint8_t lattice_sample_centered_binomial(polynomial_ring_element_t *a, const uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_RANDOM_BYTE_SIZE]) {
    uint32_t t, d;
    int16_t x, y;

    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE / 8; ++i) {
        // load 32 random bits
        t = (uint32_t) random_bytes[4 * i]
            | ((uint32_t) random_bytes[4 * i + 1] << 8u)
            | ((uint32_t) random_bytes[4 * i + 2] << 16u)
            | ((uint32_t) random_bytes[4 * i + 3] << 24u);
        // add the bits in pairs: each pair of bits of d contains b_(2k) + b_(2k+1)
        d = t & 0x55555555u;
        d += (t >> 1u) & 0x55555555u;

        for (uint8_t j = 0; j < 8; ++j) {
            x = (int16_t) ((d >> (4u * j)) & 0x3u);
            y = (int16_t) ((d >> (4u * j + 2u)) & 0x3u);
            a->coefficients[8 * i + j] = (int16_t) (x - y);
        }
    }
    return SUCCESS;
}

// sample the coefficients of a from the centered binomial distribution with eta = 3,
// i.e. each coefficient is (b0 + b1 + b2) - (b3 + b4 + b5), where b0, ..., b5 are random bits
uint8_t lattice_sample_centered_binomial_eta3(polynomial_ring_element_t *a, const uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_ETA3_RANDOM_BYTE_SIZE]) {
    uint32_t t, d;
    int16_t x, y;

    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE / 4; ++i) {
        // load 24 random bits
        t = (uint32_t) random_bytes[3 * i]
            | ((uint32_t) random_bytes[3 * i + 1] << 8u)
            | ((uint32_t) random_bytes[3 * i + 2] << 16u);
        // add the bits in groups of three: each group of 3 bits of d contains b_(3k) + b_(3k+1) + b_(3k+2)
        d = t & 0x00249249u;
        d += (t >> 1u) & 0x00249249u;
        d += (t >> 2u) & 0x00249249u;

        for (uint8_t j = 0; j < 4; ++j) {
            x = (int16_t) ((d >> (6u * j)) & 0x7u);
            y = (int16_t) ((d >> (6u * j + 3u)) & 0x7u);
            a->coefficients[4 * i + j] = (int16_t) (x - y);
        }
    }
    return SUCCESS;
}

// Cumulative distribution table of the discrete Gaussian distribution of standard deviation 2.8,
// with 15 bits of precision: the entry k is round(2^15 * Pr[|X| <= k]) - 1.
static const uint16_t lattice_gaussian_table[LATTICE_GAUSSIAN_TABLE_SIZE] = {
        4668, 13428, 20663, 25923, 29289, 31185, 32125, 32535, 32692, 32746, 32762, 32766, 32767
};

// sample an integer from a discrete Gaussian distribution of standard deviation 2.8,
// using 16 random bits and a full scan of the cumulative distribution table
int16_t lattice_sample_gaussian(uint16_t random_bits) {
    uint16_t sign = random_bits & 0x1u;
    uint16_t uniform = random_bits >> 1u;
    uint16_t sample = 0;

    // sample = number of entries of the table which are smaller than the 15 uniform bits.
    // The subtraction is negative, as a 16-bit integer, exactly when table[i] < uniform.
    for (uint8_t i = 0; i < LATTICE_GAUSSIAN_TABLE_SIZE; ++i)
        sample += (uint16_t) (lattice_gaussian_table[i] - uniform) >> 15u;

    // if sign = 1 then sample = -sample
    sample = (uint16_t) (((uint16_t) (0u - sign) ^ sample) + sign);
    return (int16_t) sample;
}

// same as lattice_sample_gaussian, but the scan of the table stops as soon as possible
// NOT CONSTANT TIME: the number of iterations is the absolute value of the (secret) output.
int16_t lattice_sample_gaussian_not_constant_time(uint16_t random_bits) {
    uint16_t sign = random_bits & 0x1u;
    uint16_t uniform = random_bits >> 1u;
    int16_t sample = 0;

    while (sample < (int16_t) LATTICE_GAUSSIAN_TABLE_SIZE && lattice_gaussian_table[sample] < uniform)
        sample++;
    if (sign)
        sample = (int16_t) -sample;
    return sample;
}

// Fujisaki-Okamoto transform

// last step of the decapsulation:
// if the received ciphertext and the re-encrypted one differ then shared_secret = rejection_secret.
// Neither the comparison nor the selection reveal whether the two ciphertexts are equal.
uint8_t lattice_implicit_rejection(uint8_t shared_secret[LATTICE_SHARED_SECRET_BYTE_SIZE],
                                   const uint8_t rejection_secret[LATTICE_SHARED_SECRET_BYTE_SIZE],
                                   const uint8_t *ciphertext, const uint8_t *reencrypted_ciphertext,
                                   uint16_t ciphertext_byte_size) {
    // different is 0 if the two ciphertexts are equal, nonzero otherwise
    uint8_t different = (uint8_t) constant_time_memcmp(ciphertext, reencrypted_ciphertext, ciphertext_byte_size);

    utils_conditional_copy(shared_secret, rejection_secret, LATTICE_SHARED_SECRET_BYTE_SIZE, different);
    return SUCCESS;
}

// Variable-time counterparts

// NOT CONSTANT TIME: each coefficient is decoded with a division by q (see lattice_compress_not_constant_time).
// This is the first of the two divisions of the KyberSlash attack.
uint8_t lattice_polynomial_to_message_not_constant_time(uint8_t message[LATTICE_MESSAGE_BYTE_SIZE], const polynomial_ring_element_t *a) {
    for (uint16_t i = 0; i < LATTICE_MESSAGE_BYTE_SIZE; ++i) {
        message[i] = 0;
        for (uint8_t j = 0; j < 8; ++j)
            message[i] |= (uint8_t) (lattice_compress_not_constant_time((uint16_t) a->coefficients[8 * i + j], 1) << j);
    }
    return SUCCESS;
}

// value of (b0 + b1) - (b2 + b3), indexed by the 4 bits b3 b2 b1 b0
static const int8_t lattice_centered_binomial_table[16] = {0, 1, 1, 2, -1, 0, 0, 1, -1, 0, 0, 1, -2, -1, -1, 0};

// NOT CONSTANT TIME: the 4 secret random bits of each coefficient are used as the index of a table.
uint8_t lattice_sample_centered_binomial_not_constant_time(polynomial_ring_element_t *a, const uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_RANDOM_BYTE_SIZE]) {
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE / 2; ++i) {
        a->coefficients[2 * i] = lattice_centered_binomial_table[random_bytes[i] & 0x0Fu];
        a->coefficients[2 * i + 1] = lattice_centered_binomial_table[random_bytes[i] >> 4u];
    }
    return SUCCESS;
}

// value of (b0 + b1 + b2) - (b3 + b4 + b5), indexed by the 6 bits b5 ... b0
static const int8_t lattice_centered_binomial_eta3_table[64] = {
         0,  1,  1,  2,  1,  2,  2,  3, -1,  0,  0,  1,  0,  1,  1,  2,
        -1,  0,  0,  1,  0,  1,  1,  2, -2, -1, -1,  0, -1,  0,  0,  1,
        -1,  0,  0,  1,  0,  1,  1,  2, -2, -1, -1,  0, -1,  0,  0,  1,
        -2, -1, -1,  0, -1,  0,  0,  1, -3, -2, -2, -1, -2, -1, -1,  0
};

// NOT CONSTANT TIME: the 6 secret random bits of each coefficient are used as the index of a table.
uint8_t lattice_sample_centered_binomial_eta3_not_constant_time(polynomial_ring_element_t *a, const uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_ETA3_RANDOM_BYTE_SIZE]) {
    uint32_t t;

    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE / 4; ++i) {
        t = (uint32_t) random_bytes[3 * i]
            | ((uint32_t) random_bytes[3 * i + 1] << 8u)
            | ((uint32_t) random_bytes[3 * i + 2] << 16u);
        for (uint8_t j = 0; j < 4; ++j)
            a->coefficients[4 * i + j] = lattice_centered_binomial_eta3_table[(t >> (6u * j)) & 0x3Fu];
    }
    return SUCCESS;
}

// NOT CONSTANT TIME: the comparison stops at the first byte which differs, and its result is used in a branch.
// The execution time reveals whether the ciphertext is valid, and, if it is not, how many of its leading bytes are:
// this is the oracle that the Fujisaki-Okamoto transform is meant to remove.
uint8_t lattice_implicit_rejection_not_constant_time(uint8_t shared_secret[LATTICE_SHARED_SECRET_BYTE_SIZE],
                                                     const uint8_t rejection_secret[LATTICE_SHARED_SECRET_BYTE_SIZE],
                                                     const uint8_t *ciphertext, const uint8_t *reencrypted_ciphertext,
                                                     uint16_t ciphertext_byte_size) {
    if (utils_memcmp_not_constant_time(ciphertext, reencrypted_ciphertext, ciphertext_byte_size) != 0) {
        for (uint8_t i = 0; i < LATTICE_SHARED_SECRET_BYTE_SIZE; ++i)
            shared_secret[i] = rejection_secret[i];
    }
    return SUCCESS;
}
