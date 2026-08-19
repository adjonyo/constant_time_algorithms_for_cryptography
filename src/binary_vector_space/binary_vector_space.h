// =============================================
// ==    Classification: TII CONFIDENTIAL     ==
// =============================================

#ifndef CT_ALGO_BINARY_VECTOR_SPACE_H
#define CT_ALGO_BINARY_VECTOR_SPACE_H

#include "../binary_field/binary_field.h"

void binary_vector_space_print_binary_matrix(const binary_field_element_t *matrix, const uint16_t number_of_rows);
void binary_vector_space_print_binary_matrix_uint8_t(const uint8_t *matrix, const uint8_t number_of_rows);

int16_t binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t(const uint8_t *matrix, uint8_t number_of_rows);
int16_t binary_vector_space_has_row_echelon_form_not_constant_time(const binary_field_element_t *matrix, uint16_t number_of_rows);

int16_t binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t(const uint8_t *matrix, uint8_t number_of_rows);
int16_t binary_vector_space_has_reduced_row_echelon_form_not_constant_time(const binary_field_element_t *matrix, uint8_t number_of_rows);

int16_t binary_vector_space_is_systematic_not_constant_time_uint8_t(const uint8_t *matrix, uint8_t number_of_rows);
int16_t binary_vector_space_is_systematic_not_constant_time(const binary_field_element_t *matrix, uint8_t number_of_rows);

int16_t binary_vector_space_to_reduced_row_echelon_form_uint8_t_not_constant_time(uint8_t *matrix, uint8_t number_of_rows);
int16_t binary_vector_space_to_reduced_row_echelon_form_uint8_t(uint8_t *matrix, uint8_t number_of_rows);
int16_t binary_vector_space_to_reduced_row_echelon_form(binary_field_element_t *matrix, uint16_t number_of_rows);

int16_t binary_vector_space_to_row_echelon_form_uint8_t(uint8_t *matrix, uint8_t number_of_rows);
int16_t binary_vector_space_to_row_echelon_form(binary_field_element_t *matrix, uint16_t number_of_rows);

int16_t binary_vector_space_to_systematic_form_uint8_t(uint8_t *matrix, uint8_t number_of_rows);
int16_t binary_vector_space_to_systematic_form(binary_field_element_t *matrix, uint16_t number_of_rows);

#endif //CT_ALGO_BINARY_VECTOR_SPACE_H
