#include "ctw_lattice.h"
#include "src/lattice/lattice.h"

#define P(x) ((polynomial_ring_element_t *) (x))

uint8_t ctw_lattice_message_to_polynomial(int16_t a[256], uint8_t message[32]) { return lattice_message_to_polynomial(P(a), message); }
uint8_t ctw_lattice_message_to_polynomial_not_constant_time(int16_t a[256], uint8_t message[32]) { return lattice_message_to_polynomial_not_constant_time(P(a), message); }

// the coefficients are brought to [0, q) with the constant-time functions before the decoding
uint8_t ctw_lattice_polynomial_to_message(uint8_t message[32], int16_t a[256]) {
    polynomial_ring_to_canonical(P(a));
    return lattice_polynomial_to_message(message, P(a));
}

uint8_t ctw_lattice_polynomial_to_message_not_constant_time(uint8_t message[32], int16_t a[256]) {
    polynomial_ring_to_canonical(P(a));
    return lattice_polynomial_to_message_not_constant_time(message, P(a));
}

uint8_t ctw_lattice_sample_centered_binomial(int16_t a[256], uint8_t random_bytes[128]) { return lattice_sample_centered_binomial(P(a), random_bytes); }
uint8_t ctw_lattice_sample_centered_binomial_not_constant_time(int16_t a[256], uint8_t random_bytes[128]) { return lattice_sample_centered_binomial_not_constant_time(P(a), random_bytes); }
uint8_t ctw_lattice_sample_centered_binomial_eta3(int16_t a[256], uint8_t random_bytes[192]) { return lattice_sample_centered_binomial_eta3(P(a), random_bytes); }
uint8_t ctw_lattice_sample_centered_binomial_eta3_not_constant_time(int16_t a[256], uint8_t random_bytes[192]) { return lattice_sample_centered_binomial_eta3_not_constant_time(P(a), random_bytes); }

// the input of the compression is a coefficient in [0, q): an arbitrary 16-bit value is first reduced in constant time
static uint16_t canonical(uint16_t x) {
    return (uint16_t) polynomial_ring_to_positive(polynomial_ring_barrett_reduce((int16_t) x));
}

uint16_t ctw_lattice_compress(uint16_t x, uint8_t d) { return lattice_compress(canonical(x), d); }
uint16_t ctw_lattice_compress_not_constant_time(uint16_t x, uint8_t d) { return lattice_compress_not_constant_time(canonical(x), d); }
