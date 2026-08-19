// ======================================
// == Classification: TII UNCLASSIFIED ==
// ======================================

#include <stdio.h>
#include <string.h>
#include "../tests/utils/test_utils.h"
#include "../tests/binary_field/test_binary_field.h"
#include "../examples/binary_field/example_binary_field.h"
#include "../benchmarks/binary_field/benchmark_binary_field.h"
#include "../tests/binary_vector_space/test_binary_vector_space.h"
#include "../examples/binary_vector_space/example_binary_vector_space.h"
#include "../benchmarks/binary_vector_space/benchmark_binary_vector_space.h"

static void print_test_result(int result) {
    if (result == 0) {
        printf("PASS\n");
    } else {
        printf("*** FAILED ***\n");
    }
}


static void print_example_result(int result) {
    if (result == 0) {
        printf("EXAMPLE ENDED SUCCESSFULLY\n");
    } else {
        printf("*** EXAMPLE FAILED ***\n");
    }
}


static void print_benchmark_result(int result) {
    if (result == 0) {
        printf("BENCHMARK ENDED SUCCESSFULLY\n");
    } else {
        printf("*** BENCHMARK FAILED ***\n");
    }
}

int main(int argc, char **argv) {
    int16_t result = 0;
    int16_t total_failed = 0;
    if (argc <= 1 || (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        printf("Constant-Time Algorithms for Crypto - follow the instruction below to use.\n");
        printf("Usage: %s <arguments>, where you select one of:\n"
               "    test-all -> To run all tests.\n"
               "    test-unit -> To run all unit tests.\n"
               "    test-unit-.DS_Store -> To run unit tests for the module: .DS_Store.\n"
               "    test-unit-utils -> To run unit tests for the module: utils.\n"
               "    test-unit-binary_field -> To run unit tests for the module: binary_field.\n"
               "    test-unit-binary_vector_space -> To run unit tests for the module: binary_vector_space.\n"
               "    example-all -> To run all examples.\n"
               "    example-binary_field -> To print examples for the module: binary_field.\n"
               "    example-binary_vector_space -> To print examples for the module: binary_vector_space.\n"
               "    benchmark-all -> To run all benchmarks.\n"
               "    benchmark-binary_field -> To print benchmarks for the module: binary_field.\n"
               "    benchmark-binary_vector_space -> To print benchmarks for the module: binary_vector_space.\n"
               , argv[0]);
        printf("\n");
    }
    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-binary_field") == 0)) {
        printf("\nEXECUTING ALL binary_field EXAMPLES: \n");

        printf("\n===== example_binary_field.h Examples ===== \n\n");

        printf("\nExecuting example_binary_field_print_macros... ");
        result = (int16_t) example_binary_field_print_macros();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_print_element_hex... ");
        result = (int16_t) example_binary_field_print_element_hex();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_print_element_binary... ");
        result = (int16_t) example_binary_field_print_element_binary();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_addition... ");
        result = (int16_t) example_binary_field_addition();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_carryless_multiplication_schoolbook... ");
        result = (int16_t) example_binary_field_carryless_multiplication_schoolbook();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_carryless_multiplication_karatsuba... ");
        result = (int16_t) example_binary_field_carryless_multiplication_karatsuba();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_reduction... ");
        result = (int16_t) example_binary_field_reduction();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_mul... ");
        result = (int16_t) example_binary_field_mul();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_sqr... ");
        result = (int16_t) example_binary_field_sqr();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_print_primitive_element_pow... ");
        result = (int16_t) example_binary_field_print_primitive_element_pow();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_square_multiply... ");
        result = (int16_t) example_binary_field_square_multiply();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_inv... ");
        result = (int16_t) example_binary_field_inv();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_deg... ");
        result = (int16_t) example_binary_field_deg();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-binary_vector_space") == 0)) {
        printf("\nEXECUTING ALL binary_vector_space EXAMPLES: \n");

        printf("\n===== example_binary_vector_space.h Examples ===== \n\n");

        printf("\nExecuting example_binary_vector_space_to_row_echelon_form... ");
        result = (int16_t) example_binary_vector_space_to_row_echelon_form();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_vector_space_to_row_echelon_form_uint8_t... ");
        result = (int16_t) example_binary_vector_space_to_row_echelon_form_uint8_t();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_vector_space_to_reduced_row_echelon_form... ");
        result = (int16_t) example_binary_vector_space_to_reduced_row_echelon_form();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_vector_space_to_reduced_row_echelon_form_uint8_t... ");
        result = (int16_t) example_binary_vector_space_to_reduced_row_echelon_form_uint8_t();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_vector_space_to_systematic_form_uint8_t... ");
        result = (int16_t) example_binary_vector_space_to_systematic_form_uint8_t();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_vector_space_to_systematic_form... ");
        result = (int16_t) example_binary_vector_space_to_systematic_form();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-.DS_Store") == 0)) {
        printf("\nEXECUTING ALL .DS_Store TESTS: \n");

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-utils") == 0)) {
        printf("\nEXECUTING ALL utils TESTS: \n");

        printf("\n===== test_utils.h Tests ===== \n\n");

        printf("Executing test_constant_time_memcmp_with_null_pointer... ");
        result = (int16_t) test_constant_time_memcmp_with_null_pointer();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_constant_time_memcmp_with_known_values_1... ");
        result = (int16_t) test_constant_time_memcmp_with_known_values_1();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_constant_time_memcmp_with_known_values_2... ");
        result = (int16_t) test_constant_time_memcmp_with_known_values_2();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_constant_time_memcmp_with_random_input... ");
        result = (int16_t) test_constant_time_memcmp_with_random_input();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_constant_time_memcmp_inequality... ");
        result = (int16_t) test_constant_time_memcmp_inequality();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_constant_time_conditional_assignment... ");
        result = (int16_t) test_constant_time_conditional_assignment();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_is_greater_than_uint8_t... ");
        result = (int16_t) test_utils_is_greater_than_uint8_t();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_is_greater_than_uint16_t... ");
        result = (int16_t) test_utils_is_greater_than_uint16_t();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-binary_field") == 0)) {
        printf("\nEXECUTING ALL binary_field TESTS: \n");

        printf("\n===== test_binary_field.h Tests ===== \n\n");

        printf("Executing test_binary_field_is_zero_correctly_returns_zero... ");
        result = (int16_t) test_binary_field_is_zero_correctly_returns_zero();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_is_zero_correctly_returns_one... ");
        result = (int16_t) test_binary_field_is_zero_correctly_returns_one();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_are_equal_correctly_returns_zero... ");
        result = (int16_t) test_binary_field_are_equal_correctly_returns_zero();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_are_equal_correctly_returns_one... ");
        result = (int16_t) test_binary_field_are_equal_correctly_returns_one();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_ith_coefficient... ");
        result = (int16_t) test_binary_field_ith_coefficient();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_compute_mask... ");
        result = (int16_t) test_compute_mask();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_compute_mask_inverse... ");
        result = (int16_t) test_compute_mask_inverse();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_conditional_assignment... ");
        result = (int16_t) test_binary_field_conditional_assignment();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_and_is_commutative... ");
        result = (int16_t) test_and_is_commutative();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_add_is_commutative... ");
        result = (int16_t) test_add_is_commutative();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mul_schoolbook_is_commutative... ");
        result = (int16_t) test_mul_schoolbook_is_commutative();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mul_karatsuba_is_commutative... ");
        result = (int16_t) test_mul_karatsuba_is_commutative();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mul_schoolbook_equals_karatsuba... ");
        result = (int16_t) test_mul_schoolbook_equals_karatsuba();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_reduction_x_to_the_power_of_m... ");
        result = (int16_t) test_binary_field_reduction_x_to_the_power_of_m();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_inv... ");
        result = (int16_t) test_binary_field_inv();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mul_is_commutative... ");
        result = (int16_t) test_mul_is_commutative();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-binary_vector_space") == 0)) {
        printf("\nEXECUTING ALL binary_vector_space TESTS: \n");

        printf("\n===== test_binary_vector_space.h Tests ===== \n\n");

        printf("Executing test_binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t... ");
        result = (int16_t) test_binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t... ");
        result = (int16_t) test_binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_is_systematic_uint8_t... ");
        result = (int16_t) test_binary_vector_space_is_systematic_uint8_t();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_has_row_echelon_form_not_constant_time... ");
        result = (int16_t) test_binary_vector_space_has_row_echelon_form_not_constant_time();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_has_reduced_row_echelon_form_not_constant_time... ");
        result = (int16_t) test_binary_vector_space_has_reduced_row_echelon_form_not_constant_time();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_is_systematic... ");
        result = (int16_t) test_binary_vector_space_is_systematic();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_less_than_columns_not_systematic... ");
        result = (int16_t) test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_less_than_columns_not_systematic();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_less_than_columns_systematic... ");
        result = (int16_t) test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_less_than_columns_systematic();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_greater_than_columns_dimension_equals_number_of_columns... ");
        result = (int16_t) test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_greater_than_columns_dimension_equals_number_of_columns();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_greater_than_columns_dimension_less_than_number_of_columns... ");
        result = (int16_t) test_binary_vector_space_to_reduced_row_echelon_form_uint8_t_rows_greater_than_columns_dimension_less_than_number_of_columns();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_to_row_echelon_form_uint8_t_rows_less_than_columns_not_perfect_diagonal... ");
        result = (int16_t) test_binary_vector_space_to_row_echelon_form_uint8_t_rows_less_than_columns_not_perfect_diagonal();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_to_row_echelon_form_uint8_t_rows_less_than_columns_perfect_diagonal... ");
        result = (int16_t) test_binary_vector_space_to_row_echelon_form_uint8_t_rows_less_than_columns_perfect_diagonal();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_to_row_echelon_form_uint8_t_rows_greater_than_columns_not_perfect_diagonal... ");
        result = (int16_t) test_binary_vector_space_to_row_echelon_form_uint8_t_rows_greater_than_columns_not_perfect_diagonal();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_to_row_echelon_form_uint8_t_rows_greater_than_columns_perfect_diagonal... ");
        result = (int16_t) test_binary_vector_space_to_row_echelon_form_uint8_t_rows_greater_than_columns_perfect_diagonal();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_to_row_echelon_form_rows_greater_than_columns... ");
        result = (int16_t) test_binary_vector_space_to_row_echelon_form_rows_greater_than_columns();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_to_row_echelon_form_rows_less_than_columns... ");
        result = (int16_t) test_binary_vector_space_to_row_echelon_form_rows_less_than_columns();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_to_reduced_row_echelon_form... ");
        result = (int16_t) test_binary_vector_space_to_reduced_row_echelon_form();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-binary_field") == 0)) {
        printf("\nEXECUTING ALL binary_field BENCHMARKS: \n");

        printf("\n===== benchmark_binary_field.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_binary_field_print_element... ");
        result = (int16_t) benchmark_binary_field_print_element();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_print_double_element... ");
        result = (int16_t) benchmark_binary_field_print_double_element();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_print_element_binary... ");
        result = (int16_t) benchmark_binary_field_print_element_binary();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_print_double_element_binary... ");
        result = (int16_t) benchmark_binary_field_print_double_element_binary();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_double_set_from_hex_string... ");
        result = (int16_t) benchmark_binary_field_double_set_from_hex_string();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_set_from_hex_string... ");
        result = (int16_t) benchmark_binary_field_set_from_hex_string();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_set_to_zero... ");
        result = (int16_t) benchmark_binary_field_set_to_zero();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_set_to_one... ");
        result = (int16_t) benchmark_binary_field_set_to_one();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_set_to_all_ones... ");
        result = (int16_t) benchmark_binary_field_set_to_all_ones();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_set_word_to_all_ones... ");
        result = (int16_t) benchmark_binary_field_set_word_to_all_ones();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_random_element_not_secure... ");
        result = (int16_t) benchmark_binary_field_random_element_not_secure();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_copy... ");
        result = (int16_t) benchmark_binary_field_copy();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_ith_coefficient... ");
        result = (int16_t) benchmark_binary_field_ith_coefficient();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_is_zero... ");
        result = (int16_t) benchmark_binary_field_is_zero();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_are_equal... ");
        result = (int16_t) benchmark_binary_field_are_equal();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_are_equal_double... ");
        result = (int16_t) benchmark_binary_field_are_equal_double();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_set_mask... ");
        result = (int16_t) benchmark_binary_field_set_mask();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_compute_mask... ");
        result = (int16_t) benchmark_binary_field_compute_mask();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_compute_mask_inverse... ");
        result = (int16_t) benchmark_binary_field_compute_mask_inverse();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_conditional_assignment... ");
        result = (int16_t) benchmark_binary_field_conditional_assignment();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_and_standard... ");
        result = (int16_t) benchmark_binary_field_and_standard();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_and_exponential... ");
        result = (int16_t) benchmark_binary_field_and_exponential();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_add_standard... ");
        result = (int16_t) benchmark_binary_field_add_standard();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_add_exponential... ");
        result = (int16_t) benchmark_binary_field_add_exponential();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_carryless_multiplication_schoolbook_standard... ");
        result = (int16_t) benchmark_binary_field_carryless_multiplication_schoolbook_standard();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_carryless_multiplication_schoolbook_exponential... ");
        result = (int16_t) benchmark_binary_field_carryless_multiplication_schoolbook_exponential();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_carryless_multiplication_karatsuba_standard... ");
        result = (int16_t) benchmark_binary_field_carryless_multiplication_karatsuba_standard();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_carryless_multiplication_karatsuba_exponential... ");
        result = (int16_t) benchmark_binary_field_carryless_multiplication_karatsuba_exponential();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_red_standard... ");
        result = (int16_t) benchmark_binary_field_red_standard();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_red_exponential... ");
        result = (int16_t) benchmark_binary_field_red_exponential();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_mul_standard... ");
        result = (int16_t) benchmark_binary_field_mul_standard();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_mul_exponential... ");
        result = (int16_t) benchmark_binary_field_mul_exponential();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_sqr_standard... ");
        result = (int16_t) benchmark_binary_field_sqr_standard();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_sqr_exponential... ");
        result = (int16_t) benchmark_binary_field_sqr_exponential();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_square_multiply_standard... ");
        result = (int16_t) benchmark_binary_field_square_multiply_standard();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_square_multiply_exponential... ");
        result = (int16_t) benchmark_binary_field_square_multiply_exponential();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_ac_inv_standard... ");
        result = (int16_t) benchmark_binary_field_ac_inv_standard();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_ac_inv_exponential... ");
        result = (int16_t) benchmark_binary_field_ac_inv_exponential();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_exponentiation_inv_standard... ");
        result = (int16_t) benchmark_binary_field_exponentiation_inv_standard();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_exponentiation_inv_exponential... ");
        result = (int16_t) benchmark_binary_field_exponentiation_inv_exponential();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_gcd_inv_standard... ");
        result = (int16_t) benchmark_binary_field_gcd_inv_standard();
        total_failed += result;
        print_benchmark_result(result);

        printf("\nExecuting benchmark_binary_field_gcd_inv_exponential... ");
        result = (int16_t) benchmark_binary_field_gcd_inv_exponential();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-binary_vector_space") == 0)) {
        printf("\nEXECUTING ALL binary_vector_space BENCHMARKS: \n");

        printf("\n===== benchmark_binary_vector_space.h Benchmarks ===== \n\n");

    }

    if (total_failed > 0) {
        printf("\n=== OVERALL SCORE: %d FAILURES ===\n", total_failed);
    } else {
        printf("\n=== OVERALL SCORE: NO FAILURES === \n");
    }
    return 0;
}
