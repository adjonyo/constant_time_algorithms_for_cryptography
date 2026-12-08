#ifndef CT_ALGO_BINARY_FIELD_H
#define CT_ALGO_BINARY_FIELD_H

#include <stdint.h>

// DEFINITIONS

#define BINARY_FIELD_DEGREE 23u
#define BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE 16u
#define BINARY_FIELD_NUMBER_OF_WORDS 2u
#define BINARY_FIELD_DOUBLE_NUMBER_OF_WORDS 2u
#define BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD ((1u << (BINARY_FIELD_DEGREE-BINARY_FIELD_UNDERLYING_TYPE_BIT_SIZE)) - 1u)
#define BINARY_FIELD_ELEMENT_BYTE_SIZE 3u //  (23 + 7) / 8
#define MULTIPLICATIVE_ORDER_GF_2_23 8388608
#define FACTOR1_OF_MULTIPLICATIVE_ORDER_GF_2_23 47
#define FACTOR2_OF_MULTIPLICATIVE_ORDER_GF_2_23 178481
#define ADDITION_CHAIN_LENGTH 29

// Types

// this structure can be used for the following field degrees:
// 17, 19, 23, 29, 31
// for field degree less than 17 it is better to use only one element
typedef struct {
    uint16_t value[2];
} binary_field_element_t;

typedef struct {
    uint16_t value[4];
} binary_field_double_element_t;

// Print functions

void binary_field_print_element(const binary_field_element_t *a);

void binary_field_print_double_element(const binary_field_double_element_t *a);

void binary_field_print_element_binary(const binary_field_element_t *a);

void binary_field_print_double_element_binary(const binary_field_double_element_t *a);

// Initialization function

uint8_t binary_field_double_set_from_hex_string(binary_field_double_element_t *result, const char *h);
uint8_t binary_field_set_from_hex_string(binary_field_element_t *result, const char *h);

uint8_t binary_field_set_to_zero(binary_field_element_t *a);

uint8_t binary_field_set_to_one(binary_field_element_t *a);

uint8_t binary_field_set_to_all_ones(binary_field_element_t *a);

uint8_t binary_field_set_word_to_all_ones(binary_field_element_t *a, uint8_t word_position);

uint8_t binary_field_random_element_not_secure(binary_field_element_t *a);
//uint8_t binary_field_random_double_element_not_secure(binary_field_element_t *a);

uint8_t binary_field_copy(binary_field_element_t *b, const binary_field_element_t *a);

// Get functions

uint8_t binary_field_ith_coefficient(const binary_field_element_t *a, uint8_t j);

// Comparison functions

uint8_t binary_field_is_zero(const binary_field_element_t *a);

uint8_t binary_field_are_equal(const binary_field_element_t *a, const binary_field_element_t *b);
uint8_t binary_field_are_equal_double(const binary_field_double_element_t *a, const binary_field_double_element_t *b);

// constant time branching
uint8_t binary_field_set_mask(binary_field_element_t *mask, uint8_t bit);
uint8_t binary_field_compute_mask(binary_field_element_t *mask, binary_field_element_t *a, uint8_t bit_position);
uint8_t binary_field_compute_mask_inverse(binary_field_element_t *mask, binary_field_element_t *a, uint8_t bit_position);

uint8_t binary_field_conditional_assignment(binary_field_element_t *output_value, binary_field_element_t *checking_value, binary_field_element_t *adding_value, uint8_t bit_position);

// field operations

// c = a AND b, bitwise AND
uint8_t binary_field_and(binary_field_element_t *c, const binary_field_element_t *a, const binary_field_element_t *b);

// c = a + b, in the field, bitwise XOR
uint8_t binary_field_add(binary_field_element_t *c, const binary_field_element_t *b, const binary_field_element_t *a);

// c = a * b, as polynomials
uint8_t binary_field_carryless_multiplication_schoolbook(binary_field_double_element_t *c, const binary_field_element_t *b, const binary_field_element_t *a);
uint8_t binary_field_carryless_multiplication_karatsuba(binary_field_double_element_t *c, const binary_field_element_t *b, const binary_field_element_t *a);

// c = a mod irreducible polynomial
uint8_t binary_field_red(binary_field_element_t *c, const binary_field_double_element_t *a);

// c = a * b, in the field
uint8_t binary_field_mul(binary_field_element_t *c, const binary_field_element_t *b, const binary_field_element_t *a);

// c = a^2, as polynomials
uint8_t binary_field_carryless_squaring(binary_field_double_element_t *c, const binary_field_element_t *a);

// c = a^2, in the field
uint8_t binary_field_sqr(binary_field_element_t *c, const binary_field_element_t *a);

//Set the value of a to the primitive element
uint8_t binary_field_set_to_primitive_element(binary_field_element_t *a);

//multiply finite field element a by a generator
//c = a*generator in GF(2^23)
uint8_t binary_field_mul_generator(binary_field_element_t *c, const binary_field_element_t *a);

//Compute c = a^d, for an integer d, using a constant-time square and multiply method.
uint8_t binary_field_square_multiply(binary_field_element_t *c, const binary_field_element_t *a, uint32_t d);

// Compute c = a^-1, in the field using addition chain exponentiation
uint8_t binary_field_ac_inv(binary_field_element_t *c, const binary_field_element_t *a);

//inverse using square and multiply exponentiation: a^-1 = a^(2^23 - 2)
uint8_t binary_field_exponentiation_inv(binary_field_element_t *c, const binary_field_element_t *a);

//take a binary field element a and returning its degree in deg
uint8_t binary_field_deg(uint8_t *deg, const binary_field_element_t *a);

//inverse using the constant-time gcd of Bernstein and Yang (the inverse of 0 is 0)
uint8_t binary_field_gcd_inv(binary_field_element_t *c, const binary_field_element_t *a);


// Variable-time counterparts
// Each function below has the same inputs and outputs as the constant-time function with the same name
// (without the suffix), and is written in the natural way. They are here to be compared, not to be used.

uint8_t binary_field_is_zero_not_constant_time(const binary_field_element_t *a);
uint8_t binary_field_are_equal_not_constant_time(const binary_field_element_t *a, const binary_field_element_t *b);
uint8_t binary_field_conditional_assignment_not_constant_time(binary_field_element_t *output_value, binary_field_element_t *checking_value, binary_field_element_t *adding_value, uint8_t bit_position);
uint8_t binary_field_carryless_multiplication_schoolbook_not_constant_time(binary_field_double_element_t *c, const binary_field_element_t *b, const binary_field_element_t *a);
uint8_t binary_field_red_not_constant_time(binary_field_element_t *c, const binary_field_double_element_t *a);
uint8_t binary_field_mul_not_constant_time(binary_field_element_t *c, const binary_field_element_t *b, const binary_field_element_t *a);
uint8_t binary_field_carryless_squaring_not_constant_time(binary_field_double_element_t *c, const binary_field_element_t *a);
uint8_t binary_field_sqr_not_constant_time(binary_field_element_t *c, const binary_field_element_t *a);
uint8_t binary_field_square_multiply_not_constant_time(binary_field_element_t *c, const binary_field_element_t *a, uint32_t d);
uint8_t binary_field_exponentiation_inv_not_constant_time(binary_field_element_t *c, const binary_field_element_t *a);
uint8_t binary_field_deg_not_constant_time(uint8_t *deg, const binary_field_element_t *a);
uint8_t binary_field_gcd_inv_not_constant_time(binary_field_element_t *c, const binary_field_element_t *a);

// number of field multiplications executed by the last call to binary_field_square_multiply_not_constant_time,
// and number of iterations of the last call to binary_field_gcd_inv_not_constant_time (for the examples)
uint16_t binary_field_not_constant_time_operation_count(void);

#endif //CT_ALGO_BINARY_FIELD_H
