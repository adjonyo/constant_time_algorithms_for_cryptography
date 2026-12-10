#ifndef CT_ALGO_CTW_LATTICE_H
#define CT_ALGO_CTW_LATTICE_H

// Wrappers used by the constant-time tests (ct_tests) for the module lattice.

#include <stdint.h>

uint8_t ctw_lattice_message_to_polynomial(int16_t a[256], uint8_t message[32]);
uint8_t ctw_lattice_message_to_polynomial_not_constant_time(int16_t a[256], uint8_t message[32]);
uint8_t ctw_lattice_polynomial_to_message(uint8_t message[32], int16_t a[256]);
uint8_t ctw_lattice_polynomial_to_message_not_constant_time(uint8_t message[32], int16_t a[256]);
uint8_t ctw_lattice_sample_centered_binomial(int16_t a[256], uint8_t random_bytes[128]);
uint8_t ctw_lattice_sample_centered_binomial_not_constant_time(int16_t a[256], uint8_t random_bytes[128]);
uint8_t ctw_lattice_sample_centered_binomial_eta3(int16_t a[256], uint8_t random_bytes[192]);
uint8_t ctw_lattice_sample_centered_binomial_eta3_not_constant_time(int16_t a[256], uint8_t random_bytes[192]);
uint16_t ctw_lattice_compress(uint16_t x, uint8_t d);
uint16_t ctw_lattice_compress_not_constant_time(uint16_t x, uint8_t d);

#endif //CT_ALGO_CTW_LATTICE_H
