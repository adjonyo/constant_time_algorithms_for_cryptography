#ifndef CT_ALGO_LATTICE_H
#define CT_ALGO_LATTICE_H

#include <stdint.h>
#include "../polynomial_ring/polynomial_ring.h"

// DEFINITIONS

#define LATTICE_MESSAGE_BYTE_SIZE (POLYNOMIAL_RING_DEGREE / 8u)
// number of random bytes needed to sample a polynomial from the centered binomial distribution with eta = 2
#define LATTICE_CENTERED_BINOMIAL_RANDOM_BYTE_SIZE (POLYNOMIAL_RING_DEGREE / 2u)
// number of entries of the cumulative distribution table of the discrete Gaussian distribution
#define LATTICE_GAUSSIAN_TABLE_SIZE 13u

// Compression

// return round(2^d * x / q) mod 2^d, for x in [0, q) and 1 <= d <= 11, without any division
uint16_t lattice_compress(uint16_t x, uint8_t d);

// same as lattice_compress, but using the division operator of C
uint16_t lattice_compress_not_constant_time(uint16_t x, uint8_t d);

// return round(q * y / 2^d), for y in [0, 2^d) and 1 <= d <= 11
uint16_t lattice_decompress(uint16_t y, uint8_t d);

// Message encoding

// each bit of the message is encoded as the coefficient 0 (bit 0) or (q+1)/2 (bit 1)
uint8_t lattice_message_to_polynomial(polynomial_ring_element_t *a, const uint8_t message[LATTICE_MESSAGE_BYTE_SIZE]);

// same as lattice_message_to_polynomial, with a branch on the bits of the message
uint8_t lattice_message_to_polynomial_not_constant_time(polynomial_ring_element_t *a, const uint8_t message[LATTICE_MESSAGE_BYTE_SIZE]);

// each coefficient, in [0, q), is decoded as the bit 1 if it is closer to (q+1)/2 than to 0
uint8_t lattice_polynomial_to_message(uint8_t message[LATTICE_MESSAGE_BYTE_SIZE], const polynomial_ring_element_t *a);

// Sampling

// sample the coefficients of a from the centered binomial distribution with eta = 2,
// i.e. each coefficient is (b0 + b1) - (b2 + b3), where b0, b1, b2, b3 are random bits
uint8_t lattice_sample_centered_binomial(polynomial_ring_element_t *a, const uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_RANDOM_BYTE_SIZE]);

// same, with eta = 3: each coefficient is (b0 + b1 + b2) - (b3 + b4 + b5), and 6 random bits are used for each of them
#define LATTICE_CENTERED_BINOMIAL_ETA3_RANDOM_BYTE_SIZE (3u * POLYNOMIAL_RING_DEGREE / 4u)
uint8_t lattice_sample_centered_binomial_eta3(polynomial_ring_element_t *a, const uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_ETA3_RANDOM_BYTE_SIZE]);

// sample an integer from a discrete Gaussian distribution of standard deviation 2.8,
// using 16 random bits and a full scan of the cumulative distribution table
int16_t lattice_sample_gaussian(uint16_t random_bits);

// same as lattice_sample_gaussian, but the scan of the table stops as soon as possible
int16_t lattice_sample_gaussian_not_constant_time(uint16_t random_bits);

// Fujisaki-Okamoto transform

#define LATTICE_SHARED_SECRET_BYTE_SIZE 32u

// last step of the decapsulation:
// if the received ciphertext and the re-encrypted one differ then shared_secret = rejection_secret
uint8_t lattice_implicit_rejection(uint8_t shared_secret[LATTICE_SHARED_SECRET_BYTE_SIZE],
                                   const uint8_t rejection_secret[LATTICE_SHARED_SECRET_BYTE_SIZE],
                                   const uint8_t *ciphertext, const uint8_t *reencrypted_ciphertext,
                                   uint16_t ciphertext_byte_size);

// Variable-time counterparts
// Each function below has the same inputs and outputs as the constant-time function with the same name
// (without the suffix), and is written in the natural way. They are here to be compared, not to be used.
// (lattice_compress_not_constant_time, lattice_message_to_polynomial_not_constant_time and
// lattice_sample_gaussian_not_constant_time are declared above, next to their constant-time versions.)

uint8_t lattice_polynomial_to_message_not_constant_time(uint8_t message[LATTICE_MESSAGE_BYTE_SIZE], const polynomial_ring_element_t *a);
uint8_t lattice_sample_centered_binomial_not_constant_time(polynomial_ring_element_t *a, const uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_RANDOM_BYTE_SIZE]);
uint8_t lattice_sample_centered_binomial_eta3_not_constant_time(polynomial_ring_element_t *a, const uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_ETA3_RANDOM_BYTE_SIZE]);
uint8_t lattice_implicit_rejection_not_constant_time(uint8_t shared_secret[LATTICE_SHARED_SECRET_BYTE_SIZE],
                                                     const uint8_t rejection_secret[LATTICE_SHARED_SECRET_BYTE_SIZE],
                                                     const uint8_t *ciphertext, const uint8_t *reencrypted_ciphertext,
                                                     uint16_t ciphertext_byte_size);

#endif //CT_ALGO_LATTICE_H
