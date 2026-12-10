#ifndef CT_ALGO_CTW_BINARY_VECTOR_SPACE_H
#define CT_ALGO_CTW_BINARY_VECTOR_SPACE_H

// Wrappers used by the constant-time tests (ct_tests) for the module binary_vector_space.
// A matrix with CTW_BVS_ROWS rows is an array of 2 * CTW_BVS_ROWS words of 16 bits (two words for each row).

#include <stdint.h>

#define CTW_BVS_ROWS 6
#define CTW_BVS_WORDS (2 * CTW_BVS_ROWS)
#define CTW_BVS_WEIGHT 8
#define CTW_BVS_LENGTH 64

#define CTW_BVS_MATRIX(f) int16_t ctw_##f(uint16_t matrix[CTW_BVS_WORDS])

CTW_BVS_MATRIX(binary_vector_space_to_row_echelon_form);
CTW_BVS_MATRIX(binary_vector_space_to_row_echelon_form_not_constant_time);
CTW_BVS_MATRIX(binary_vector_space_to_reduced_row_echelon_form);
CTW_BVS_MATRIX(binary_vector_space_to_reduced_row_echelon_form_not_constant_time);
CTW_BVS_MATRIX(binary_vector_space_to_systematic_form);
CTW_BVS_MATRIX(binary_vector_space_to_systematic_form_not_constant_time);
CTW_BVS_MATRIX(binary_vector_space_rank);
CTW_BVS_MATRIX(binary_vector_space_rank_not_constant_time);
CTW_BVS_MATRIX(binary_vector_space_has_row_echelon_form_not_constant_time);
CTW_BVS_MATRIX(binary_vector_space_has_reduced_row_echelon_form_not_constant_time);
CTW_BVS_MATRIX(binary_vector_space_is_systematic_not_constant_time);
int16_t ctw_binary_vector_space_matrix_mul(uint16_t matrix[CTW_BVS_WORDS], uint16_t a[CTW_BVS_WORDS], uint16_t b[CTW_BVS_WORDS]);
int16_t ctw_binary_vector_space_matrix_mul_not_constant_time(uint16_t matrix[CTW_BVS_WORDS], uint16_t a[CTW_BVS_WORDS], uint16_t b[CTW_BVS_WORDS]);
int16_t ctw_binary_vector_space_zassenhaus(uint16_t u[3], uint16_t w[3]);
int16_t ctw_binary_vector_space_zassenhaus_not_constant_time(uint16_t u[3], uint16_t w[3]);
int16_t ctw_binary_vector_space_fixed_weight_support_by_rejection_not_constant_time(uint32_t random_words[4 * CTW_BVS_WEIGHT]);
int16_t ctw_binary_vector_space_support_to_vector(uint8_t vector[CTW_BVS_LENGTH / 8], uint32_t random_words[CTW_BVS_WEIGHT]);
int16_t ctw_binary_vector_space_support_to_vector_not_constant_time(uint8_t vector[CTW_BVS_LENGTH / 8], uint32_t random_words[CTW_BVS_WEIGHT]);

#endif //CT_ALGO_CTW_BINARY_VECTOR_SPACE_H
