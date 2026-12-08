#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../main/constants.h"
#include "test_lattice.h"

#define Q POLYNOMIAL_RING_MODULUS

// all the inputs x in [0, q), for all the values of d
int8_t test_lattice_compress_equals_division() {
    for (uint8_t d = 1; d <= 11; ++d) {
        for (uint16_t x = 0; x < Q; ++x) {
            if (lattice_compress(x, d) != lattice_compress_not_constant_time(x, d)) {
                printf("\nx = %d, d = %d\n", x, d);
                return TEST_FAILURE;
            }
        }
    }
    return TEST_SUCCESS;
}

// decompress(compress(x)) is close to x: the distance modulo q is at most round(q / 2^(d+1))
int8_t test_lattice_compress_then_decompress() {
    for (uint8_t d = 1; d <= 11; ++d) {
        int32_t bound = (Q + (1 << d)) >> (d + 1);
        for (uint16_t x = 0; x < Q; ++x) {
            int32_t y = lattice_decompress(lattice_compress(x, d), d);
            int32_t distance = abs(y - x);
            if (distance > Q / 2)
                distance = Q - distance;
            if (distance > bound) {
                printf("\nx = %d, d = %d, decompressed = %d\n", x, d, y);
                return TEST_FAILURE;
            }
        }
    }
    return TEST_SUCCESS;
}

static void random_message_not_secure(uint8_t message[LATTICE_MESSAGE_BYTE_SIZE]) {
    for (uint16_t i = 0; i < LATTICE_MESSAGE_BYTE_SIZE; ++i)
        message[i] = (uint8_t) rand();
}

int8_t test_lattice_message_to_polynomial() {
    uint8_t message[LATTICE_MESSAGE_BYTE_SIZE];
    polynomial_ring_element_t a, b;

    for (uint16_t i = 0; i < 100; ++i) {
        random_message_not_secure(message);
        lattice_message_to_polynomial(&a, message);
        lattice_message_to_polynomial_not_constant_time(&b, message);
        if (!polynomial_ring_are_equal(&a, &b))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_lattice_message_round_trip() {
    uint8_t message[LATTICE_MESSAGE_BYTE_SIZE], decoded[LATTICE_MESSAGE_BYTE_SIZE];
    polynomial_ring_element_t a;

    for (uint16_t i = 0; i < 100; ++i) {
        random_message_not_secure(message);
        lattice_message_to_polynomial(&a, message);
        lattice_polynomial_to_message(decoded, &a);
        if (memcmp(message, decoded, LATTICE_MESSAGE_BYTE_SIZE) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// the message is recovered if a noise smaller than q/4 is added to each coefficient
int8_t test_lattice_message_round_trip_with_noise() {
    uint8_t message[LATTICE_MESSAGE_BYTE_SIZE], decoded[LATTICE_MESSAGE_BYTE_SIZE];
    polynomial_ring_element_t a;

    for (uint16_t i = 0; i < 100; ++i) {
        random_message_not_secure(message);
        lattice_message_to_polynomial(&a, message);
        for (uint16_t j = 0; j < POLYNOMIAL_RING_DEGREE; ++j) {
            int16_t noise = (int16_t) (rand() % (2 * 831 + 1) - 831);
            a.coefficients[j] = (int16_t) (a.coefficients[j] + noise);
        }
        polynomial_ring_to_canonical(&a);
        lattice_polynomial_to_message(decoded, &a);
        if (memcmp(message, decoded, LATTICE_MESSAGE_BYTE_SIZE) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_lattice_sample_centered_binomial() {
    uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_RANDOM_BYTE_SIZE];
    polynomial_ring_element_t a;
    // expected probabilities of -2, -1, 0, 1, 2, multiplied by 16
    const int32_t expected[5] = {1, 4, 6, 4, 1};
    int32_t count[5] = {0};
    const int32_t number_of_polynomials = 400;
    const int32_t number_of_samples = number_of_polynomials * (int32_t) POLYNOMIAL_RING_DEGREE;

    // all zeros: all the coefficients are 0; 0x33 = 0b00110011: b0 + b1 = 2 and b2 + b3 = 0
    memset(random_bytes, 0, sizeof(random_bytes));
    lattice_sample_centered_binomial(&a, random_bytes);
    for (uint16_t j = 0; j < POLYNOMIAL_RING_DEGREE; ++j) {
        if (a.coefficients[j] != 0)
            return TEST_FAILURE;
    }
    memset(random_bytes, 0x33, sizeof(random_bytes));
    lattice_sample_centered_binomial(&a, random_bytes);
    for (uint16_t j = 0; j < POLYNOMIAL_RING_DEGREE; ++j) {
        if (a.coefficients[j] != 2)
            return TEST_FAILURE;
    }

    // the empirical distribution is close to the expected one
    for (int32_t i = 0; i < number_of_polynomials; ++i) {
        for (uint16_t j = 0; j < LATTICE_CENTERED_BINOMIAL_RANDOM_BYTE_SIZE; ++j)
            random_bytes[j] = (uint8_t) (rand() >> 7);
        lattice_sample_centered_binomial(&a, random_bytes);
        for (uint16_t j = 0; j < POLYNOMIAL_RING_DEGREE; ++j) {
            if (a.coefficients[j] < -2 || a.coefficients[j] > 2)
                return TEST_FAILURE;
            count[a.coefficients[j] + 2]++;
        }
    }
    for (uint8_t k = 0; k < 5; ++k) {
        // tolerance: 1% of the number of samples
        if (abs(16 * count[k] - expected[k] * number_of_samples) > 16 * number_of_samples / 100) {
            printf("\nvalue %d sampled %d times out of %d\n", k - 2, count[k], number_of_samples);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// all the 2^16 inputs
int8_t test_lattice_sample_gaussian() {
    int32_t count[2 * LATTICE_GAUSSIAN_TABLE_SIZE + 1] = {0};
    int32_t sum = 0;
    int64_t sum_of_squares = 0;

    for (uint32_t random_bits = 0; random_bits < 65536; ++random_bits) {
        int16_t sample = lattice_sample_gaussian((uint16_t) random_bits);
        if (sample != lattice_sample_gaussian_not_constant_time((uint16_t) random_bits))
            return TEST_FAILURE;
        if (sample < -(int16_t) LATTICE_GAUSSIAN_TABLE_SIZE || sample > (int16_t) LATTICE_GAUSSIAN_TABLE_SIZE)
            return TEST_FAILURE;
        count[sample + (int16_t) LATTICE_GAUSSIAN_TABLE_SIZE]++;
        sum += sample;
        sum_of_squares += (int64_t) sample * sample;
    }
    // the distribution is symmetric, hence its mean is zero
    for (uint8_t k = 1; k <= LATTICE_GAUSSIAN_TABLE_SIZE; ++k) {
        if (count[LATTICE_GAUSSIAN_TABLE_SIZE - k] != count[LATTICE_GAUSSIAN_TABLE_SIZE + k])
            return TEST_FAILURE;
    }
    if (sum != 0)
        return TEST_FAILURE;
    // the variance is close to 2.8^2 = 7.84
    if (sum_of_squares < (int64_t) (7.74 * 65536) || sum_of_squares > (int64_t) (7.94 * 65536)) {
        printf("\nvariance = %f\n", (double) sum_of_squares / 65536);
        return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_lattice_implicit_rejection() {
    uint8_t ciphertext[768], reencrypted_ciphertext[768];
    uint8_t shared_secret[LATTICE_SHARED_SECRET_BYTE_SIZE], rejection_secret[LATTICE_SHARED_SECRET_BYTE_SIZE];
    uint8_t expected[LATTICE_SHARED_SECRET_BYTE_SIZE];

    for (uint16_t i = 0; i < 768; ++i)
        ciphertext[i] = (uint8_t) rand();
    for (uint16_t i = 0; i < LATTICE_SHARED_SECRET_BYTE_SIZE; ++i) {
        expected[i] = (uint8_t) (i + 1u);
        rejection_secret[i] = (uint8_t) (0xF0u ^ i);
    }

    // equal ciphertexts: the shared secret is kept
    memcpy(reencrypted_ciphertext, ciphertext, 768);
    memcpy(shared_secret, expected, LATTICE_SHARED_SECRET_BYTE_SIZE);
    lattice_implicit_rejection(shared_secret, rejection_secret, ciphertext, reencrypted_ciphertext, 768);
    if (memcmp(shared_secret, expected, LATTICE_SHARED_SECRET_BYTE_SIZE) != 0)
        return TEST_FAILURE;

    // a difference of a single bit, in the first, in a middle or in the last byte: the shared secret is replaced
    const uint16_t positions[3] = {0, 400, 767};
    for (uint8_t k = 0; k < 3; ++k) {
        for (uint8_t bit = 0; bit < 8; ++bit) {
            memcpy(reencrypted_ciphertext, ciphertext, 768);
            reencrypted_ciphertext[positions[k]] ^= (uint8_t) (1u << bit);
            memcpy(shared_secret, expected, LATTICE_SHARED_SECRET_BYTE_SIZE);
            lattice_implicit_rejection(shared_secret, rejection_secret, ciphertext, reencrypted_ciphertext, 768);
            if (memcmp(shared_secret, rejection_secret, LATTICE_SHARED_SECRET_BYTE_SIZE) != 0)
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_lattice_sample_centered_binomial_eta3() {
    uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_ETA3_RANDOM_BYTE_SIZE];
    polynomial_ring_element_t a;
    // expected probabilities of -3, ..., 3, multiplied by 64
    const int32_t expected[7] = {1, 6, 15, 20, 15, 6, 1};
    int32_t count[7] = {0};
    const int32_t number_of_polynomials = 400;
    const int32_t number_of_samples = number_of_polynomials * (int32_t) POLYNOMIAL_RING_DEGREE;

    // two coefficients with a known value: the six bits of a coefficient are b0 b1 b2 b3 b4 b5, least significant first
    memset(random_bytes, 0, sizeof(random_bytes));
    random_bytes[0] = 0x07; // b0 = b1 = b2 = 1, b3 = b4 = b5 = 0: coefficient 3
    random_bytes[1] = 0x0E; // bits 9, 10, 11 = 1: second coefficient is 0 - 3 = -3
    lattice_sample_centered_binomial_eta3(&a, random_bytes);
    if (a.coefficients[0] != 3 || a.coefficients[1] != -3 || a.coefficients[2] != 0)
        return TEST_FAILURE;

    for (int32_t i = 0; i < number_of_polynomials; ++i) {
        for (uint16_t j = 0; j < LATTICE_CENTERED_BINOMIAL_ETA3_RANDOM_BYTE_SIZE; ++j)
            random_bytes[j] = (uint8_t) (rand() >> 7);
        lattice_sample_centered_binomial_eta3(&a, random_bytes);
        for (uint16_t j = 0; j < POLYNOMIAL_RING_DEGREE; ++j) {
            if (a.coefficients[j] < -3 || a.coefficients[j] > 3)
                return TEST_FAILURE;
            count[a.coefficients[j] + 3]++;
        }
    }
    for (uint8_t k = 0; k < 7; ++k) {
        // tolerance: 1% of the number of samples
        if (abs(64 * count[k] - expected[k] * number_of_samples) > 64 * number_of_samples / 100) {
            printf("\nvalue %d sampled %d times out of %d\n", k - 3, count[k], number_of_samples);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// constant-time functions and their variable-time counterparts
// (the pairs for the compression, the encoding of the message and the Gaussian sampler are tested above)

int8_t test_lattice_polynomial_to_message_pair() {
    polynomial_ring_element_t a;
    uint8_t m1[LATTICE_MESSAGE_BYTE_SIZE], m2[LATTICE_MESSAGE_BYTE_SIZE];

    // all the values of a coefficient, in all the positions of a byte
    for (uint16_t x = 0; x < Q; ++x) {
        for (uint16_t j = 0; j < POLYNOMIAL_RING_DEGREE; ++j)
            a.coefficients[j] = (int16_t) ((x + 13 * j) % Q);
        lattice_polynomial_to_message(m1, &a);
        lattice_polynomial_to_message_not_constant_time(m2, &a);
        if (memcmp(m1, m2, LATTICE_MESSAGE_BYTE_SIZE) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_lattice_sample_centered_binomial_pair() {
    uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_ETA3_RANDOM_BYTE_SIZE];
    polynomial_ring_element_t a, b;

    for (uint16_t i = 0; i < 260; ++i) {
        for (uint16_t j = 0; j < sizeof(random_bytes); ++j)
            random_bytes[j] = (uint8_t) (rand() >> 7);
        // all the values of a byte, in all the positions
        if (i < 256)
            memset(random_bytes, (int) i, sizeof(random_bytes));
        lattice_sample_centered_binomial(&a, random_bytes);
        lattice_sample_centered_binomial_not_constant_time(&b, random_bytes);
        if (!polynomial_ring_are_equal(&a, &b))
            return TEST_FAILURE;
        lattice_sample_centered_binomial_eta3(&a, random_bytes);
        lattice_sample_centered_binomial_eta3_not_constant_time(&b, random_bytes);
        if (!polynomial_ring_are_equal(&a, &b))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_lattice_implicit_rejection_pair() {
    uint8_t c1[768], c2[768], k1[32], k2[32], rejection[32];

    for (uint16_t i = 0; i < 768; ++i)
        c1[i] = c2[i] = (uint8_t) rand();
    for (uint8_t i = 0; i < 32; ++i)
        rejection[i] = (uint8_t) rand();
    // equal ciphertexts, then a difference in the first, in a middle and in the last byte
    for (uint8_t t = 0; t < 4; ++t) {
        const uint16_t positions[4] = {0, 0, 400, 767};
        if (t > 0)
            c2[positions[t]] ^= 0x40u;
        memset(k1, 0xAA, 32);
        memset(k2, 0xAA, 32);
        lattice_implicit_rejection(k1, rejection, c1, c2, 768);
        lattice_implicit_rejection_not_constant_time(k2, rejection, c1, c2, 768);
        if (memcmp(k1, k2, 32) != 0)
            return TEST_FAILURE;
        if (t > 0)
            c2[positions[t]] ^= 0x40u;
    }
    return TEST_SUCCESS;
}
