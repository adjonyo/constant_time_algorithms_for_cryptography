// =============================================
// ==    Classification: TII CONFIDENTIAL     ==
// =============================================

#ifndef CONSTANT_TIME_ALGORITHMS_FOR_CRYPTOGRAPHY_EXAMPLE_BINARY_FIELD_H
#define CONSTANT_TIME_ALGORITHMS_FOR_CRYPTOGRAPHY_EXAMPLE_BINARY_FIELD_H

#include "../../src/binary_field/binary_field.h"

int8_t example_binary_field_print_macros();
int8_t example_binary_field_print_element_hex();
int8_t example_binary_field_print_element_binary();

int8_t example_binary_field_addition();
int8_t example_binary_field_carryless_multiplication_schoolbook();
int8_t example_binary_field_carryless_multiplication_karatsuba();
int8_t example_binary_field_reduction();
int8_t example_binary_field_mul();
int8_t example_binary_field_sqr();
int8_t example_binary_field_print_primitive_element_pow();
int8_t example_binary_field_square_multiply();
int8_t example_binary_field_inv();
int8_t example_binary_field_deg();

#endif //CONSTANT_TIME_ALGORITHMS_FOR_CRYPTOGRAPHY_EXAMPLE_BINARY_FIELD_H
