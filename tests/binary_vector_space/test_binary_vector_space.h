// =============================================
// ==    Classification: TII CONFIDENTIAL     ==
// =============================================

#ifndef CT_ALGO_TEST_BINARY_VECTOR_SPACE_H
#define CT_ALGO_TEST_BINARY_VECTOR_SPACE_H

#include "../../src/binary_vector_space/binary_vector_space.h"

int8_t test_binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t();
int8_t test_binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t();
int8_t test_binary_vector_space_is_systematic_uint8_t();

int8_t test_binary_vector_space_has_row_echelon_form_not_constant_time();
int8_t test_binary_vector_space_has_reduced_row_echelon_form_not_constant_time();
int8_t test_binary_vector_space_is_systematic();

int8_t test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_less_than_columns_not_systematic();
int8_t test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_less_than_columns_systematic();
int8_t test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_greater_than_columns_dimension_equals_number_of_columns();
int8_t test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_greater_than_columns_dimension_less_than_number_of_columns();

int8_t test_binary_vector_space_to_row_echelon_form_uint8_t_rows_less_than_columns_not_perfect_diagonal();
int8_t test_binary_vector_space_to_row_echelon_form_uint8_t_rows_less_than_columns_perfect_diagonal();
int8_t test_binary_vector_space_to_row_echelon_form_uint8_t_rows_greater_than_columns_not_perfect_diagonal();
int8_t test_binary_vector_space_to_row_echelon_form_uint8_t_rows_greater_than_columns_perfect_diagonal();

int8_t test_binary_vector_space_to_row_echelon_form_rows_greater_than_columns();
int8_t test_binary_vector_space_to_row_echelon_form_rows_less_than_columns();

int8_t test_binary_vector_space_to_reduced_row_echelon_form();


#endif //CT_ALGO_TEST_BINARY_VECTOR_SPACE_H
