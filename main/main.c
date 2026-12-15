#include <stdio.h>
#include <string.h>
#include "../tests/prime_field/test_prime_field.h"
#include "../examples/prime_field/example_prime_field.h"
#include "../benchmarks/prime_field/benchmark_prime_field_functions.h"
#include "../tests/slhdsa/test_slhdsa.h"
#include "../examples/slhdsa/example_slhdsa.h"
#include "../benchmarks/slhdsa/benchmark_slhdsa_functions.h"
#include "../tests/symmetric/test_symmetric.h"
#include "../examples/symmetric/example_symmetric.h"
#include "../benchmarks/symmetric/benchmark_symmetric_functions.h"
#include "../tests/sha3/test_sha3.h"
#include "../examples/sha3/example_sha3.h"
#include "../benchmarks/sha3/benchmark_sha3_functions.h"
#include "../tests/bike/test_bike.h"
#include "../examples/bike/example_bike.h"
#include "../benchmarks/bike/benchmark_bike_functions.h"
#include "../tests/polynomial_ring/test_polynomial_ring.h"
#include "../examples/polynomial_ring/example_polynomial_ring.h"
#include "../benchmarks/polynomial_ring/benchmark_polynomial_ring_functions.h"
#include "../tests/utils/test_utils.h"
#include "../examples/utils/example_utils.h"
#include "../benchmarks/utils/benchmark_utils_functions.h"
#include "../tests/fndsa/test_fndsa.h"
#include "../examples/fndsa/example_fndsa.h"
#include "../benchmarks/fndsa/benchmark_fndsa_functions.h"
#include "../tests/lattice/test_lattice.h"
#include "../examples/lattice/example_lattice.h"
#include "../benchmarks/lattice/benchmark_lattice_functions.h"
#include "../tests/mlkem/test_mlkem.h"
#include "../examples/mlkem/example_mlkem.h"
#include "../benchmarks/mlkem/benchmark_mlkem_functions.h"
#include "../tests/hqc/test_hqc.h"
#include "../examples/hqc/example_hqc.h"
#include "../benchmarks/hqc/benchmark_hqc_functions.h"
#include "../tests/mldsa/test_mldsa.h"
#include "../examples/mldsa/example_mldsa.h"
#include "../benchmarks/mldsa/benchmark_mldsa_functions.h"
#include "../tests/classic_mceliece/test_classic_mceliece.h"
#include "../examples/classic_mceliece/example_classic_mceliece.h"
#include "../benchmarks/classic_mceliece/benchmark_classic_mceliece_functions.h"
#include "../tests/binary_field/test_binary_field.h"
#include "../examples/binary_field/example_binary_field.h"
#include "../benchmarks/binary_field/benchmark_binary_field_functions.h"
#include "../benchmarks/binary_field/benchmark_binary_field.h"
#include "../tests/binary_vector_space/test_binary_vector_space.h"
#include "../examples/binary_vector_space/example_binary_vector_space.h"
#include "../benchmarks/binary_vector_space/benchmark_binary_vector_space_functions.h"
#include "../benchmarks/binary_vector_space/benchmark_binary_vector_space.h"
#include "../tests/sqisign/test_sqisign.h"
#include "../examples/sqisign/example_sqisign.h"
#include "../benchmarks/sqisign/benchmark_sqisign_functions.h"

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
               "    test-unit-prime_field -> To run unit tests for the module: prime_field.\n"
               "    test-unit-slhdsa -> To run unit tests for the module: slhdsa.\n"
               "    test-unit-symmetric -> To run unit tests for the module: symmetric.\n"
               "    test-unit-sha3 -> To run unit tests for the module: sha3.\n"
               "    test-unit-bike -> To run unit tests for the module: bike.\n"
               "    test-unit-polynomial_ring -> To run unit tests for the module: polynomial_ring.\n"
               "    test-unit-utils -> To run unit tests for the module: utils.\n"
               "    test-unit-fndsa -> To run unit tests for the module: fndsa.\n"
               "    test-unit-lattice -> To run unit tests for the module: lattice.\n"
               "    test-unit-mlkem -> To run unit tests for the module: mlkem.\n"
               "    test-unit-hqc -> To run unit tests for the module: hqc.\n"
               "    test-unit-mldsa -> To run unit tests for the module: mldsa.\n"
               "    test-unit-classic_mceliece -> To run unit tests for the module: classic_mceliece.\n"
               "    test-unit-binary_field -> To run unit tests for the module: binary_field.\n"
               "    test-unit-binary_vector_space -> To run unit tests for the module: binary_vector_space.\n"
               "    test-unit-sqisign -> To run unit tests for the module: sqisign.\n"
               "    test-perf -> To run all speed tests (the benchmarks of every implementation; not part of test-all).\n"
               "    test-perf-bike -> To run speed tests for the module: bike.\n"
               "    test-perf-binary_field -> To run speed tests for the module: binary_field.\n"
               "    test-perf-binary_vector_space -> To run speed tests for the module: binary_vector_space.\n"
               "    test-perf-classic_mceliece -> To run speed tests for the module: classic_mceliece.\n"
               "    test-perf-fndsa -> To run speed tests for the module: fndsa.\n"
               "    test-perf-hqc -> To run speed tests for the module: hqc.\n"
               "    test-perf-lattice -> To run speed tests for the module: lattice.\n"
               "    test-perf-mldsa -> To run speed tests for the module: mldsa.\n"
               "    test-perf-mlkem -> To run speed tests for the module: mlkem.\n"
               "    test-perf-polynomial_ring -> To run speed tests for the module: polynomial_ring.\n"
               "    test-perf-prime_field -> To run speed tests for the module: prime_field.\n"
               "    test-perf-sha3 -> To run speed tests for the module: sha3.\n"
               "    test-perf-slhdsa -> To run speed tests for the module: slhdsa.\n"
               "    test-perf-sqisign -> To run speed tests for the module: sqisign.\n"
               "    test-perf-symmetric -> To run speed tests for the module: symmetric.\n"
               "    test-perf-utils -> To run speed tests for the module: utils.\n"
               "    example-all -> To run all examples.\n"
               "    example-prime_field -> To print examples for the module: prime_field.\n"
               "    example-slhdsa -> To print examples for the module: slhdsa.\n"
               "    example-symmetric -> To print examples for the module: symmetric.\n"
               "    example-sha3 -> To print examples for the module: sha3.\n"
               "    example-bike -> To print examples for the module: bike.\n"
               "    example-polynomial_ring -> To print examples for the module: polynomial_ring.\n"
               "    example-utils -> To print examples for the module: utils.\n"
               "    example-fndsa -> To print examples for the module: fndsa.\n"
               "    example-lattice -> To print examples for the module: lattice.\n"
               "    example-mlkem -> To print examples for the module: mlkem.\n"
               "    example-hqc -> To print examples for the module: hqc.\n"
               "    example-mldsa -> To print examples for the module: mldsa.\n"
               "    example-classic_mceliece -> To print examples for the module: classic_mceliece.\n"
               "    example-binary_field -> To print examples for the module: binary_field.\n"
               "    example-binary_vector_space -> To print examples for the module: binary_vector_space.\n"
               "    example-sqisign -> To print examples for the module: sqisign.\n"
               "    benchmark-all -> To run all benchmarks.\n"
               "    benchmark-bike -> To print benchmarks for the module: bike.\n"
               "    benchmark-binary_field -> To print benchmarks for the module: binary_field.\n"
               "    benchmark-binary_vector_space -> To print benchmarks for the module: binary_vector_space.\n"
               "    benchmark-classic_mceliece -> To print benchmarks for the module: classic_mceliece.\n"
               "    benchmark-fndsa -> To print benchmarks for the module: fndsa.\n"
               "    benchmark-hqc -> To print benchmarks for the module: hqc.\n"
               "    benchmark-lattice -> To print benchmarks for the module: lattice.\n"
               "    benchmark-mldsa -> To print benchmarks for the module: mldsa.\n"
               "    benchmark-mlkem -> To print benchmarks for the module: mlkem.\n"
               "    benchmark-polynomial_ring -> To print benchmarks for the module: polynomial_ring.\n"
               "    benchmark-prime_field -> To print benchmarks for the module: prime_field.\n"
               "    benchmark-sha3 -> To print benchmarks for the module: sha3.\n"
               "    benchmark-slhdsa -> To print benchmarks for the module: slhdsa.\n"
               "    benchmark-sqisign -> To print benchmarks for the module: sqisign.\n"
               "    benchmark-symmetric -> To print benchmarks for the module: symmetric.\n"
               "    benchmark-utils -> To print benchmarks for the module: utils.\n"
               , argv[0]);
        printf("\n");
    }
    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-prime_field") == 0)) {
        printf("\nEXECUTING ALL prime_field EXAMPLES: \n");

        printf("\n===== example_prime_field.h Examples ===== \n\n");

        printf("\nExecuting example_prime_field_p256_mul... ");
        result = (int16_t) example_prime_field_p256_mul();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_prime_field_25519_weak_representation... ");
        result = (int16_t) example_prime_field_25519_weak_representation();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_prime_field_x25519... ");
        result = (int16_t) example_prime_field_x25519();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_prime_field_pairs... ");
        result = (int16_t) example_prime_field_pairs();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-slhdsa") == 0)) {
        printf("\nEXECUTING ALL slhdsa EXAMPLES: \n");

        printf("\n===== example_slhdsa.h Examples ===== \n\n");

        printf("\nExecuting example_slhdsa_parameter_sets... ");
        result = (int16_t) example_slhdsa_parameter_sets();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_slhdsa_wots_chains... ");
        result = (int16_t) example_slhdsa_wots_chains();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_slhdsa_sign_and_verify... ");
        result = (int16_t) example_slhdsa_sign_and_verify();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-symmetric") == 0)) {
        printf("\nEXECUTING ALL symmetric EXAMPLES: \n");

        printf("\n===== example_symmetric.h Examples ===== \n\n");

        printf("\nExecuting example_symmetric_aes_sbox_two_ways... ");
        result = (int16_t) example_symmetric_aes_sbox_two_ways();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_symmetric_ctr_drbg_seeds_a_key_generation... ");
        result = (int16_t) example_symmetric_ctr_drbg_seeds_a_key_generation();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_symmetric_mlkem_then_aes_gcm... ");
        result = (int16_t) example_symmetric_mlkem_then_aes_gcm();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_symmetric_mlkem_then_chacha20_poly1305... ");
        result = (int16_t) example_symmetric_mlkem_then_chacha20_poly1305();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_symmetric_tag_comparison_leak... ");
        result = (int16_t) example_symmetric_tag_comparison_leak();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-sha3") == 0)) {
        printf("\nEXECUTING ALL sha3 EXAMPLES: \n");

        printf("\n===== example_sha3.h Examples ===== \n\n");

        printf("\nExecuting example_sha3_256... ");
        result = (int16_t) example_sha3_256();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_sha3_shake128_incremental... ");
        result = (int16_t) example_sha3_shake128_incremental();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-bike") == 0)) {
        printf("\nEXECUTING ALL bike EXAMPLES: \n");

        printf("\n===== example_bike.h Examples ===== \n\n");

        printf("\nExecuting example_bike_sample_indices... ");
        result = (int16_t) example_bike_sample_indices();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_bike_decoder... ");
        result = (int16_t) example_bike_decoder();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_bike_key_encapsulation... ");
        result = (int16_t) example_bike_key_encapsulation();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_bike_implicit_rejection... ");
        result = (int16_t) example_bike_implicit_rejection();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_bike_pairs... ");
        result = (int16_t) example_bike_pairs();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-polynomial_ring") == 0)) {
        printf("\nEXECUTING ALL polynomial_ring EXAMPLES: \n");

        printf("\n===== example_polynomial_ring.h Examples ===== \n\n");

        printf("\nExecuting example_polynomial_ring_reductions... ");
        result = (int16_t) example_polynomial_ring_reductions();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_polynomial_ring_mul... ");
        result = (int16_t) example_polynomial_ring_mul();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_polynomial_ring_ntt... ");
        result = (int16_t) example_polynomial_ring_ntt();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_polynomial_ring_cyclic_mul... ");
        result = (int16_t) example_polynomial_ring_cyclic_mul();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_polynomial_ring_pairs... ");
        result = (int16_t) example_polynomial_ring_pairs();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-utils") == 0)) {
        printf("\nEXECUTING ALL utils EXAMPLES: \n");

        printf("\n===== example_utils.h Examples ===== \n\n");

        printf("\nExecuting example_utils_mask_and_select... ");
        result = (int16_t) example_utils_mask_and_select();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_utils_comparisons... ");
        result = (int16_t) example_utils_comparisons();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_utils_constant_time_memcmp... ");
        result = (int16_t) example_utils_constant_time_memcmp();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_utils_conditional_copy_and_swap... ");
        result = (int16_t) example_utils_conditional_copy_and_swap();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_utils_lookup... ");
        result = (int16_t) example_utils_lookup();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_utils_secure_zero... ");
        result = (int16_t) example_utils_secure_zero();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_utils_pairs... ");
        result = (int16_t) example_utils_pairs();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-fndsa") == 0)) {
        printf("\nEXECUTING ALL fndsa EXAMPLES: \n");

        printf("\n===== example_fndsa.h Examples ===== \n\n");

        printf("\nExecuting example_fndsa_emulated_floating_point... ");
        result = (int16_t) example_fndsa_emulated_floating_point();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_fndsa_sampler_z... ");
        result = (int16_t) example_fndsa_sampler_z();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_fndsa_compress... ");
        result = (int16_t) example_fndsa_compress();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_fndsa_keygen_sign_verify... ");
        result = (int16_t) example_fndsa_keygen_sign_verify();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_fndsa_signature_norm... ");
        result = (int16_t) example_fndsa_signature_norm();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_fndsa_pairs... ");
        result = (int16_t) example_fndsa_pairs();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-lattice") == 0)) {
        printf("\nEXECUTING ALL lattice EXAMPLES: \n");

        printf("\n===== example_lattice.h Examples ===== \n\n");

        printf("\nExecuting example_lattice_compress... ");
        result = (int16_t) example_lattice_compress();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_lattice_sample_gaussian... ");
        result = (int16_t) example_lattice_sample_gaussian();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_lattice_sample_centered_binomial... ");
        result = (int16_t) example_lattice_sample_centered_binomial();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_lattice_message_encoding... ");
        result = (int16_t) example_lattice_message_encoding();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_lattice_implicit_rejection... ");
        result = (int16_t) example_lattice_implicit_rejection();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_lattice_pairs... ");
        result = (int16_t) example_lattice_pairs();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-mlkem") == 0)) {
        printf("\nEXECUTING ALL mlkem EXAMPLES: \n");

        printf("\n===== example_mlkem.h Examples ===== \n\n");

        printf("\nExecuting example_mlkem_768_key_exchange... ");
        result = (int16_t) example_mlkem_768_key_exchange();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_mlkem_768_implicit_rejection... ");
        result = (int16_t) example_mlkem_768_implicit_rejection();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_mlkem_768_pairs... ");
        result = (int16_t) example_mlkem_768_pairs();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-hqc") == 0)) {
        printf("\nEXECUTING ALL hqc EXAMPLES: \n");

        printf("\n===== example_hqc.h Examples ===== \n\n");

        printf("\nExecuting example_hqc_sample_fixed_weight... ");
        result = (int16_t) example_hqc_sample_fixed_weight();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_hqc_concatenated_code... ");
        result = (int16_t) example_hqc_concatenated_code();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_hqc_kem... ");
        result = (int16_t) example_hqc_kem();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_hqc_implicit_rejection... ");
        result = (int16_t) example_hqc_implicit_rejection();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_hqc_pairs... ");
        result = (int16_t) example_hqc_pairs();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-mldsa") == 0)) {
        printf("\nEXECUTING ALL mldsa EXAMPLES: \n");

        printf("\n===== example_mldsa.h Examples ===== \n\n");

        printf("\nExecuting example_mldsa_decompose... ");
        result = (int16_t) example_mldsa_decompose();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_mldsa_sample_in_ball... ");
        result = (int16_t) example_mldsa_sample_in_ball();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_mldsa_sign_and_verify... ");
        result = (int16_t) example_mldsa_sign_and_verify();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_mldsa_parameter_sets... ");
        result = (int16_t) example_mldsa_parameter_sets();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_mldsa_pairs... ");
        result = (int16_t) example_mldsa_pairs();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-classic_mceliece") == 0)) {
        printf("\nEXECUTING ALL classic_mceliece EXAMPLES: \n");

        printf("\n===== example_classic_mceliece.h Examples ===== \n\n");

        printf("\nExecuting example_classic_mceliece_gf_arithmetic... ");
        result = (int16_t) example_classic_mceliece_gf_arithmetic();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_classic_mceliece_sort... ");
        result = (int16_t) example_classic_mceliece_sort();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_classic_mceliece_fixed_weight... ");
        result = (int16_t) example_classic_mceliece_fixed_weight();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_classic_mceliece_kem... ");
        result = (int16_t) example_classic_mceliece_kem();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_classic_mceliece_implicit_rejection... ");
        result = (int16_t) example_classic_mceliece_implicit_rejection();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_classic_mceliece_pairs... ");
        result = (int16_t) example_classic_mceliece_pairs();
        total_failed += result;
        print_example_result(result);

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

        printf("\nExecuting example_binary_field_carryless_squaring... ");
        result = (int16_t) example_binary_field_carryless_squaring();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_inv_three_methods... ");
        result = (int16_t) example_binary_field_inv_three_methods();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_field_pairs... ");
        result = (int16_t) example_binary_field_pairs();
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

        printf("\nExecuting example_binary_vector_space_zassenhaus... ");
        result = (int16_t) example_binary_vector_space_zassenhaus();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_vector_space_fixed_weight_vector... ");
        result = (int16_t) example_binary_vector_space_fixed_weight_vector();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_vector_space_random_matrix_of_rank... ");
        result = (int16_t) example_binary_vector_space_random_matrix_of_rank();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_binary_vector_space_pairs... ");
        result = (int16_t) example_binary_vector_space_pairs();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-sqisign") == 0)) {
        printf("\nEXECUTING ALL sqisign EXAMPLES: \n");

        printf("\n===== example_sqisign.h Examples ===== \n\n");

        printf("\nExecuting example_sqisign_field... ");
        result = (int16_t) example_sqisign_field();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_sqisign_isogeny_walk... ");
        result = (int16_t) example_sqisign_isogeny_walk();
        total_failed += result;
        print_example_result(result);

        printf("\nExecuting example_sqisign_pairs... ");
        result = (int16_t) example_sqisign_pairs();
        total_failed += result;
        print_example_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-prime_field") == 0)) {
        printf("\nEXECUTING ALL prime_field TESTS: \n");

        printf("\n===== test_prime_field.h Tests ===== \n\n");

        printf("Executing test_prime_field_conditional_copy_and_swap... ");
        result = (int16_t) test_prime_field_conditional_copy_and_swap();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_bytes_round_trip... ");
        result = (int16_t) test_prime_field_bytes_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_p256_known_values... ");
        result = (int16_t) test_prime_field_p256_known_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_p256_add_then_sub... ");
        result = (int16_t) test_prime_field_p256_add_then_sub();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_p256_montgomery_round_trip... ");
        result = (int16_t) test_prime_field_p256_montgomery_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_p256_mul_is_commutative_and_distributive... ");
        result = (int16_t) test_prime_field_p256_mul_is_commutative_and_distributive();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_p256_inv... ");
        result = (int16_t) test_prime_field_p256_inv();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_25519_known_values... ");
        result = (int16_t) test_prime_field_25519_known_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_25519_edge_values... ");
        result = (int16_t) test_prime_field_25519_edge_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_25519_mul_is_commutative_and_distributive... ");
        result = (int16_t) test_prime_field_25519_mul_is_commutative_and_distributive();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_25519_inv... ");
        result = (int16_t) test_prime_field_25519_inv();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_x25519_rfc7748_vector... ");
        result = (int16_t) test_prime_field_x25519_rfc7748_vector();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_x25519_known_value... ");
        result = (int16_t) test_prime_field_x25519_known_value();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_x25519_diffie_hellman... ");
        result = (int16_t) test_prime_field_x25519_diffie_hellman();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_comparisons_pair... ");
        result = (int16_t) test_prime_field_comparisons_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_p256_pair... ");
        result = (int16_t) test_prime_field_p256_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_25519_pair... ");
        result = (int16_t) test_prime_field_25519_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_25519_pow_pair... ");
        result = (int16_t) test_prime_field_25519_pow_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_x25519_pair... ");
        result = (int16_t) test_prime_field_x25519_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_gcd... ");
        result = (int16_t) test_prime_field_gcd();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_divsteps_inv... ");
        result = (int16_t) test_prime_field_divsteps_inv();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_divsteps_inv_small_modulus... ");
        result = (int16_t) test_prime_field_divsteps_inv_small_modulus();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_divsteps_pair... ");
        result = (int16_t) test_prime_field_divsteps_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_conditional_copy_swap_blinded... ");
        result = (int16_t) test_prime_field_conditional_copy_swap_blinded();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_prime_field_x25519_blinded... ");
        result = (int16_t) test_prime_field_x25519_blinded();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-slhdsa") == 0)) {
        printf("\nEXECUTING ALL slhdsa TESTS: \n");

        printf("\n===== test_slhdsa.h Tests ===== \n\n");

        printf("Executing test_slhdsa_parameters... ");
        result = (int16_t) test_slhdsa_parameters();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_slhdsa_address... ");
        result = (int16_t) test_slhdsa_address();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_slhdsa_base_2b... ");
        result = (int16_t) test_slhdsa_base_2b();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_slhdsa_wots_message_to_digits... ");
        result = (int16_t) test_slhdsa_wots_message_to_digits();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_slhdsa_chain... ");
        result = (int16_t) test_slhdsa_chain();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_slhdsa_wots_round_trip... ");
        result = (int16_t) test_slhdsa_wots_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_slhdsa_xmss_round_trip... ");
        result = (int16_t) test_slhdsa_xmss_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_slhdsa_fors_round_trip... ");
        result = (int16_t) test_slhdsa_fors_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_slhdsa_keygen_acvp... ");
        result = (int16_t) test_slhdsa_keygen_acvp();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_slhdsa_sign_internal_acvp... ");
        result = (int16_t) test_slhdsa_sign_internal_acvp();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_slhdsa_sign_external_acvp... ");
        result = (int16_t) test_slhdsa_sign_external_acvp();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_slhdsa_verify_acvp... ");
        result = (int16_t) test_slhdsa_verify_acvp();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_slhdsa_round_trip_and_tampering... ");
        result = (int16_t) test_slhdsa_round_trip_and_tampering();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-symmetric") == 0)) {
        printf("\nEXECUTING ALL symmetric TESTS: \n");

        printf("\n===== test_symmetric.h Tests ===== \n\n");

        printf("Executing test_symmetric_aes_gf256_multiply_pair... ");
        result = (int16_t) test_symmetric_aes_gf256_multiply_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_aes_sbox_pair... ");
        result = (int16_t) test_symmetric_aes_sbox_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_aes_known_answers... ");
        result = (int16_t) test_symmetric_aes_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_aes_pair... ");
        result = (int16_t) test_symmetric_aes_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_aes_ctr_increment_pair... ");
        result = (int16_t) test_symmetric_aes_ctr_increment_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_aes_ctr_known_answers... ");
        result = (int16_t) test_symmetric_aes_ctr_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_aes_ctr_pair... ");
        result = (int16_t) test_symmetric_aes_ctr_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_ctr_drbg_known_answers... ");
        result = (int16_t) test_symmetric_ctr_drbg_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_ctr_drbg_pair... ");
        result = (int16_t) test_symmetric_ctr_drbg_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_gf128_multiply_pair... ");
        result = (int16_t) test_symmetric_gf128_multiply_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_aes_gcm_known_answers... ");
        result = (int16_t) test_symmetric_aes_gcm_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_aes_gcm_rejects_forgeries... ");
        result = (int16_t) test_symmetric_aes_gcm_rejects_forgeries();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_aes_gcm_pair... ");
        result = (int16_t) test_symmetric_aes_gcm_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_chacha20_known_answers... ");
        result = (int16_t) test_symmetric_chacha20_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_poly1305_known_answers... ");
        result = (int16_t) test_symmetric_poly1305_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_chacha20_poly1305_known_answers... ");
        result = (int16_t) test_symmetric_chacha20_poly1305_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_chacha20_poly1305_pair... ");
        result = (int16_t) test_symmetric_chacha20_poly1305_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_sha256_known_answers... ");
        result = (int16_t) test_symmetric_sha256_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_sha512_known_answers... ");
        result = (int16_t) test_symmetric_sha512_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_sha256_incremental_equals_one_shot... ");
        result = (int16_t) test_symmetric_sha256_incremental_equals_one_shot();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_hmac_sha256_known_answers... ");
        result = (int16_t) test_symmetric_hmac_sha256_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_symmetric_hkdf_sha256_known_answers... ");
        result = (int16_t) test_symmetric_hkdf_sha256_known_answers();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-sha3") == 0)) {
        printf("\nEXECUTING ALL sha3 TESTS: \n");

        printf("\n===== test_sha3.h Tests ===== \n\n");

        printf("Executing test_sha3_256_empty_message... ");
        result = (int16_t) test_sha3_256_empty_message();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sha3_256_known_answers... ");
        result = (int16_t) test_sha3_256_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sha3_384_known_answers... ");
        result = (int16_t) test_sha3_384_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sha3_512_known_answers... ");
        result = (int16_t) test_sha3_512_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sha3_shake128_known_answers... ");
        result = (int16_t) test_sha3_shake128_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sha3_shake256_known_answers... ");
        result = (int16_t) test_sha3_shake256_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sha3_incremental_equals_one_shot... ");
        result = (int16_t) test_sha3_incremental_equals_one_shot();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-bike") == 0)) {
        printf("\nEXECUTING ALL bike TESTS: \n");

        printf("\n===== test_bike.h Tests ===== \n\n");

        printf("Executing test_bike_polynomial_bytes... ");
        result = (int16_t) test_bike_polynomial_bytes();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_word_multiply... ");
        result = (int16_t) test_bike_word_multiply();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_polynomial_multiply... ");
        result = (int16_t) test_bike_polynomial_multiply();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_polynomial_k_square... ");
        result = (int16_t) test_bike_polynomial_k_square();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_polynomial_invert... ");
        result = (int16_t) test_bike_polynomial_invert();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_polynomial_weight... ");
        result = (int16_t) test_bike_polynomial_weight();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_sample_indices_pair... ");
        result = (int16_t) test_bike_sample_indices_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_polynomial_set_bits... ");
        result = (int16_t) test_bike_polynomial_set_bits();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_hash_h... ");
        result = (int16_t) test_bike_hash_h();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_decoder_threshold_equals_division... ");
        result = (int16_t) test_bike_decoder_threshold_equals_division();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_decoder_counters_at_least... ");
        result = (int16_t) test_bike_decoder_counters_at_least();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_decode... ");
        result = (int16_t) test_bike_decode();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_decode_pair... ");
        result = (int16_t) test_bike_decode_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_decode_failure... ");
        result = (int16_t) test_bike_decode_failure();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_kat_keygen... ");
        result = (int16_t) test_bike_kat_keygen();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_kat_encapsulate... ");
        result = (int16_t) test_bike_kat_encapsulate();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_kat_decapsulate... ");
        result = (int16_t) test_bike_kat_decapsulate();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_kat_secret_key_format... ");
        result = (int16_t) test_bike_kat_secret_key_format();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_round_trip... ");
        result = (int16_t) test_bike_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_implicit_rejection... ");
        result = (int16_t) test_bike_implicit_rejection();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_word_multiply_pair... ");
        result = (int16_t) test_bike_word_multiply_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_polynomial_multiply_pair... ");
        result = (int16_t) test_bike_polynomial_multiply_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_polynomial_invert_pair... ");
        result = (int16_t) test_bike_polynomial_invert_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_polynomial_weight_pair... ");
        result = (int16_t) test_bike_polynomial_weight_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_polynomial_set_bits_pair... ");
        result = (int16_t) test_bike_polynomial_set_bits_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_hash_h_pair... ");
        result = (int16_t) test_bike_hash_h_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_decoder_counters_at_least_pair... ");
        result = (int16_t) test_bike_decoder_counters_at_least_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_keygen_encapsulate_pair... ");
        result = (int16_t) test_bike_keygen_encapsulate_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_bike_decapsulate_pair... ");
        result = (int16_t) test_bike_decapsulate_pair();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-polynomial_ring") == 0)) {
        printf("\nEXECUTING ALL polynomial_ring TESTS: \n");

        printf("\n===== test_polynomial_ring.h Tests ===== \n\n");

        printf("Executing test_polynomial_ring_montgomery_reduce... ");
        result = (int16_t) test_polynomial_ring_montgomery_reduce();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_polynomial_ring_barrett_reduce... ");
        result = (int16_t) test_polynomial_ring_barrett_reduce();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_polynomial_ring_to_positive... ");
        result = (int16_t) test_polynomial_ring_to_positive();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_polynomial_ring_ntt_then_inverse_ntt... ");
        result = (int16_t) test_polynomial_ring_ntt_then_inverse_ntt();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_polynomial_ring_mul_x_to_the_power_of_n... ");
        result = (int16_t) test_polynomial_ring_mul_x_to_the_power_of_n();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_polynomial_ring_mul_equals_mul_schoolbook... ");
        result = (int16_t) test_polynomial_ring_mul_equals_mul_schoolbook();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_polynomial_ring_ntt_coefficients_are_bounded... ");
        result = (int16_t) test_polynomial_ring_ntt_coefficients_are_bounded();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_polynomial_ring_cyclic_mul_is_commutative... ");
        result = (int16_t) test_polynomial_ring_cyclic_mul_is_commutative();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_polynomial_ring_cyclic_mul_equals_sparse... ");
        result = (int16_t) test_polynomial_ring_cyclic_mul_equals_sparse();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_polynomial_ring_reductions_pair... ");
        result = (int16_t) test_polynomial_ring_reductions_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_polynomial_ring_are_equal_pair... ");
        result = (int16_t) test_polynomial_ring_are_equal_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_polynomial_ring_mul_schoolbook_pair... ");
        result = (int16_t) test_polynomial_ring_mul_schoolbook_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_polynomial_ring_cyclic_mul_pair... ");
        result = (int16_t) test_polynomial_ring_cyclic_mul_pair();
        total_failed += result;
        print_test_result(result);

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

        printf("Executing test_utils_mask_uint32_t... ");
        result = (int16_t) test_utils_mask_uint32_t();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_select_uint32_t... ");
        result = (int16_t) test_utils_select_uint32_t();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_is_zero_uint32_t... ");
        result = (int16_t) test_utils_is_zero_uint32_t();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_are_equal_uint32_t... ");
        result = (int16_t) test_utils_are_equal_uint32_t();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_is_less_than_uint32_t... ");
        result = (int16_t) test_utils_is_less_than_uint32_t();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_conditional_copy... ");
        result = (int16_t) test_utils_conditional_copy();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_conditional_swap... ");
        result = (int16_t) test_utils_conditional_swap();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_lookup_uint8_t... ");
        result = (int16_t) test_utils_lookup_uint8_t();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_secure_zero... ");
        result = (int16_t) test_utils_secure_zero();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_memcmp_pair... ");
        result = (int16_t) test_utils_memcmp_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_mask_and_select_pair... ");
        result = (int16_t) test_utils_mask_and_select_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_comparisons_pair... ");
        result = (int16_t) test_utils_comparisons_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_conditional_copy_and_swap_pair... ");
        result = (int16_t) test_utils_conditional_copy_and_swap_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_utils_lookup_pair... ");
        result = (int16_t) test_utils_lookup_pair();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-fndsa") == 0)) {
        printf("\nEXECUTING ALL fndsa TESTS: \n");

        printf("\n===== test_fndsa.h Tests ===== \n\n");

        printf("Executing test_fndsa_fpr_arithmetic_equals_native... ");
        result = (int16_t) test_fndsa_fpr_arithmetic_equals_native();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_fpr_sqrt_is_correctly_rounded... ");
        result = (int16_t) test_fndsa_fpr_sqrt_is_correctly_rounded();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_fpr_conversions_equal_native... ");
        result = (int16_t) test_fndsa_fpr_conversions_equal_native();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_fft_round_trip... ");
        result = (int16_t) test_fndsa_fft_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_fft_multiplication... ");
        result = (int16_t) test_fndsa_fft_multiplication();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_fft_split_merge_adjoint... ");
        result = (int16_t) test_fndsa_fft_split_merge_adjoint();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_mod_q_reduce_equals_division... ");
        result = (int16_t) test_fndsa_mod_q_reduce_equals_division();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_mod_q_arithmetic... ");
        result = (int16_t) test_fndsa_mod_q_arithmetic();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_ntt_multiplication... ");
        result = (int16_t) test_fndsa_ntt_multiplication();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_public_key_encoding... ");
        result = (int16_t) test_fndsa_public_key_encoding();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_secret_key_encoding... ");
        result = (int16_t) test_fndsa_secret_key_encoding();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_compress_round_trip... ");
        result = (int16_t) test_fndsa_compress_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_decompress_rejects_invalid_encodings... ");
        result = (int16_t) test_fndsa_decompress_rejects_invalid_encodings();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_hash_to_point_official_vector... ");
        result = (int16_t) test_fndsa_hash_to_point_official_vector();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_verify_official_kat... ");
        result = (int16_t) test_fndsa_verify_official_kat();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_verify_rejects_tampering... ");
        result = (int16_t) test_fndsa_verify_rejects_tampering();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sampler_z_official_vectors... ");
        result = (int16_t) test_fndsa_sampler_z_official_vectors();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sampler_base_distribution... ");
        result = (int16_t) test_fndsa_sampler_base_distribution();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sampler_bernoulli_exp_probability... ");
        result = (int16_t) test_fndsa_sampler_bernoulli_exp_probability();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sampler_z_mean_and_variance... ");
        result = (int16_t) test_fndsa_sampler_z_mean_and_variance();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_complete_secret_key_official_vector... ");
        result = (int16_t) test_fndsa_complete_secret_key_official_vector();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sign_official_vector... ");
        result = (int16_t) test_fndsa_sign_official_vector();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sign_then_verify_with_official_key... ");
        result = (int16_t) test_fndsa_sign_then_verify_with_official_key();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sign_is_deterministic... ");
        result = (int16_t) test_fndsa_sign_is_deterministic();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sign_rejects_invalid_secret_key... ");
        result = (int16_t) test_fndsa_sign_rejects_invalid_secret_key();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_signature_norm_statistics... ");
        result = (int16_t) test_fndsa_signature_norm_statistics();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_solve_ntru_official_keys... ");
        result = (int16_t) test_fndsa_solve_ntru_official_keys();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_keygen_round_trip... ");
        result = (int16_t) test_fndsa_keygen_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_fpr_shifts_pair... ");
        result = (int16_t) test_fndsa_fpr_shifts_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_fpr_arithmetic_pair... ");
        result = (int16_t) test_fndsa_fpr_arithmetic_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_fpr_conversions_pair... ");
        result = (int16_t) test_fndsa_fpr_conversions_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_mod_q_arithmetic_pair... ");
        result = (int16_t) test_fndsa_mod_q_arithmetic_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_secret_key_encoding_pair... ");
        result = (int16_t) test_fndsa_secret_key_encoding_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_complete_secret_key_pair... ");
        result = (int16_t) test_fndsa_complete_secret_key_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sampler_base_pair... ");
        result = (int16_t) test_fndsa_sampler_base_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sampler_bernoulli_exp_pair... ");
        result = (int16_t) test_fndsa_sampler_bernoulli_exp_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sampler_z_pair... ");
        result = (int16_t) test_fndsa_sampler_z_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_round_and_check_norm_pair... ");
        result = (int16_t) test_fndsa_round_and_check_norm_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sign_not_constant_time_official_vector... ");
        result = (int16_t) test_fndsa_sign_not_constant_time_official_vector();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_fndsa_sign_pair... ");
        result = (int16_t) test_fndsa_sign_pair();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-lattice") == 0)) {
        printf("\nEXECUTING ALL lattice TESTS: \n");

        printf("\n===== test_lattice.h Tests ===== \n\n");

        printf("Executing test_lattice_compress_equals_division... ");
        result = (int16_t) test_lattice_compress_equals_division();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_lattice_compress_then_decompress... ");
        result = (int16_t) test_lattice_compress_then_decompress();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_lattice_message_to_polynomial... ");
        result = (int16_t) test_lattice_message_to_polynomial();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_lattice_message_round_trip... ");
        result = (int16_t) test_lattice_message_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_lattice_message_round_trip_with_noise... ");
        result = (int16_t) test_lattice_message_round_trip_with_noise();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_lattice_sample_centered_binomial... ");
        result = (int16_t) test_lattice_sample_centered_binomial();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_lattice_sample_centered_binomial_eta3... ");
        result = (int16_t) test_lattice_sample_centered_binomial_eta3();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_lattice_sample_gaussian... ");
        result = (int16_t) test_lattice_sample_gaussian();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_lattice_implicit_rejection... ");
        result = (int16_t) test_lattice_implicit_rejection();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_lattice_polynomial_to_message_pair... ");
        result = (int16_t) test_lattice_polynomial_to_message_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_lattice_sample_centered_binomial_pair... ");
        result = (int16_t) test_lattice_sample_centered_binomial_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_lattice_implicit_rejection_pair... ");
        result = (int16_t) test_lattice_implicit_rejection_pair();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-mlkem") == 0)) {
        printf("\nEXECUTING ALL mlkem TESTS: \n");

        printf("\n===== test_mlkem.h Tests ===== \n\n");

        printf("Executing test_mlkem_sizes... ");
        result = (int16_t) test_mlkem_sizes();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mlkem_byte_encode_then_decode... ");
        result = (int16_t) test_mlkem_byte_encode_then_decode();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mlkem_sample_ntt_is_in_range... ");
        result = (int16_t) test_mlkem_sample_ntt_is_in_range();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mlkem_pke_round_trip... ");
        result = (int16_t) test_mlkem_pke_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mlkem_keygen_known_answers... ");
        result = (int16_t) test_mlkem_keygen_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mlkem_768_encaps_known_answer... ");
        result = (int16_t) test_mlkem_768_encaps_known_answer();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mlkem_768_decaps_known_answers... ");
        result = (int16_t) test_mlkem_768_decaps_known_answers();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mlkem_768_check_encapsulation_key... ");
        result = (int16_t) test_mlkem_768_check_encapsulation_key();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mlkem_check_decapsulation_key... ");
        result = (int16_t) test_mlkem_check_decapsulation_key();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mlkem_round_trip... ");
        result = (int16_t) test_mlkem_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mlkem_implicit_rejection... ");
        result = (int16_t) test_mlkem_implicit_rejection();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mlkem_keygen_and_encaps_pair... ");
        result = (int16_t) test_mlkem_keygen_and_encaps_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mlkem_decaps_pair... ");
        result = (int16_t) test_mlkem_decaps_pair();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-hqc") == 0)) {
        printf("\nEXECUTING ALL hqc TESTS: \n");

        printf("\n===== test_hqc.h Tests ===== \n\n");

        printf("Executing test_hqc_gf256_multiply_all_inputs... ");
        result = (int16_t) test_hqc_gf256_multiply_all_inputs();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_gf256_inverse_all_inputs... ");
        result = (int16_t) test_hqc_gf256_inverse_all_inputs();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_carryless_multiply_word... ");
        result = (int16_t) test_hqc_carryless_multiply_word();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_vector_multiply... ");
        result = (int16_t) test_hqc_vector_multiply();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_vector_bytes_round_trip... ");
        result = (int16_t) test_hqc_vector_bytes_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_reduce_modulo_n_all_inputs... ");
        result = (int16_t) test_hqc_reduce_modulo_n_all_inputs();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_vector_from_support... ");
        result = (int16_t) test_hqc_vector_from_support();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_sample_fixed_weight... ");
        result = (int16_t) test_hqc_sample_fixed_weight();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_sample_official_vectors... ");
        result = (int16_t) test_hqc_sample_official_vectors();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_reed_solomon_official_vectors... ");
        result = (int16_t) test_hqc_reed_solomon_official_vectors();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_reed_solomon_corrects_errors... ");
        result = (int16_t) test_hqc_reed_solomon_corrects_errors();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_reed_muller_all_messages_with_noise... ");
        result = (int16_t) test_hqc_reed_muller_all_messages_with_noise();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_code_official_vector... ");
        result = (int16_t) test_hqc_code_official_vector();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_code_round_trip_with_noise... ");
        result = (int16_t) test_hqc_code_round_trip_with_noise();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_pke_official_vector... ");
        result = (int16_t) test_hqc_pke_official_vector();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_pke_round_trip... ");
        result = (int16_t) test_hqc_pke_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_kem_official_intermediate_values... ");
        result = (int16_t) test_hqc_kem_official_intermediate_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_kem_official_known_answer_tests... ");
        result = (int16_t) test_hqc_kem_official_known_answer_tests();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_kem_round_trip... ");
        result = (int16_t) test_hqc_kem_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_kem_implicit_rejection... ");
        result = (int16_t) test_hqc_kem_implicit_rejection();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_reed_solomon_pair... ");
        result = (int16_t) test_hqc_reed_solomon_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_reed_muller_pair... ");
        result = (int16_t) test_hqc_reed_muller_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_code_pair... ");
        result = (int16_t) test_hqc_code_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_pke_pair... ");
        result = (int16_t) test_hqc_pke_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_hqc_kem_pair... ");
        result = (int16_t) test_hqc_kem_pair();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-mldsa") == 0)) {
        printf("\nEXECUTING ALL mldsa TESTS: \n");

        printf("\n===== test_mldsa.h Tests ===== \n\n");

        printf("Executing test_mldsa_montgomery_reduce... ");
        result = (int16_t) test_mldsa_montgomery_reduce();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_reduce... ");
        result = (int16_t) test_mldsa_reduce();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_ntt_multiplication... ");
        result = (int16_t) test_mldsa_ntt_multiplication();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_power2round_equals_division... ");
        result = (int16_t) test_mldsa_power2round_equals_division();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_decompose_equals_division... ");
        result = (int16_t) test_mldsa_decompose_equals_division();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_hint... ");
        result = (int16_t) test_mldsa_hint();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_make_hint_pair... ");
        result = (int16_t) test_mldsa_make_hint_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_check_norm... ");
        result = (int16_t) test_mldsa_check_norm();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_mod_5... ");
        result = (int16_t) test_mldsa_mod_5();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_sample_in_ball... ");
        result = (int16_t) test_mldsa_sample_in_ball();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_keygen_official_vectors... ");
        result = (int16_t) test_mldsa_keygen_official_vectors();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_sign_official_vectors... ");
        result = (int16_t) test_mldsa_sign_official_vectors();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_verify_official_vectors... ");
        result = (int16_t) test_mldsa_verify_official_vectors();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_keygen_pair... ");
        result = (int16_t) test_mldsa_keygen_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_sign_pair... ");
        result = (int16_t) test_mldsa_sign_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_round_trip... ");
        result = (int16_t) test_mldsa_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_hedged_and_deterministic... ");
        result = (int16_t) test_mldsa_hedged_and_deterministic();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_tampering... ");
        result = (int16_t) test_mldsa_tampering();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_mldsa_malformed_hint... ");
        result = (int16_t) test_mldsa_malformed_hint();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-classic_mceliece") == 0)) {
        printf("\nEXECUTING ALL classic_mceliece TESTS: \n");

        printf("\n===== test_classic_mceliece.h Tests ===== \n\n");

        printf("Executing test_classic_mceliece_gf_multiply... ");
        result = (int16_t) test_classic_mceliece_gf_multiply();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_gf_square... ");
        result = (int16_t) test_classic_mceliece_gf_square();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_gf_inverse... ");
        result = (int16_t) test_classic_mceliece_gf_inverse();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_extension_multiply... ");
        result = (int16_t) test_classic_mceliece_extension_multiply();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_sort... ");
        result = (int16_t) test_classic_mceliece_sort();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_control_bits... ");
        result = (int16_t) test_classic_mceliece_control_bits();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_field_ordering... ");
        result = (int16_t) test_classic_mceliece_field_ordering();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_irreducible... ");
        result = (int16_t) test_classic_mceliece_irreducible();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_matrix_generation_failure... ");
        result = (int16_t) test_classic_mceliece_matrix_generation_failure();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_fixed_weight... ");
        result = (int16_t) test_classic_mceliece_fixed_weight();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_berlekamp_massey... ");
        result = (int16_t) test_classic_mceliece_berlekamp_massey();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_kat_keygen... ");
        result = (int16_t) test_classic_mceliece_kat_keygen();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_kat_keygen_from_final_seed... ");
        result = (int16_t) test_classic_mceliece_kat_keygen_from_final_seed();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_kat_encapsulate... ");
        result = (int16_t) test_classic_mceliece_kat_encapsulate();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_kat_decapsulate... ");
        result = (int16_t) test_classic_mceliece_kat_decapsulate();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_kat_error_vector... ");
        result = (int16_t) test_classic_mceliece_kat_error_vector();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_round_trip... ");
        result = (int16_t) test_classic_mceliece_round_trip();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_decode... ");
        result = (int16_t) test_classic_mceliece_decode();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_implicit_rejection... ");
        result = (int16_t) test_classic_mceliece_implicit_rejection();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_permutation_pairs... ");
        result = (int16_t) test_classic_mceliece_permutation_pairs();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_field_ordering_pair... ");
        result = (int16_t) test_classic_mceliece_field_ordering_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_irreducible_pair... ");
        result = (int16_t) test_classic_mceliece_irreducible_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_matrix_generation_pair... ");
        result = (int16_t) test_classic_mceliece_matrix_generation_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_encode_pair... ");
        result = (int16_t) test_classic_mceliece_encode_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_berlekamp_massey_pair... ");
        result = (int16_t) test_classic_mceliece_berlekamp_massey_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_decode_pair... ");
        result = (int16_t) test_classic_mceliece_decode_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_keygen_pair... ");
        result = (int16_t) test_classic_mceliece_keygen_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_classic_mceliece_kem_pair... ");
        result = (int16_t) test_classic_mceliece_kem_pair();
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

        printf("Executing test_binary_field_sqr_equals_mul... ");
        result = (int16_t) test_binary_field_sqr_equals_mul();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_square_multiply... ");
        result = (int16_t) test_binary_field_square_multiply();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_deg... ");
        result = (int16_t) test_binary_field_deg();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_gcd_inv_equals_ac_inv... ");
        result = (int16_t) test_binary_field_gcd_inv_equals_ac_inv();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_comparisons_pair... ");
        result = (int16_t) test_binary_field_comparisons_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_conditional_assignment_pair... ");
        result = (int16_t) test_binary_field_conditional_assignment_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_mul_pair... ");
        result = (int16_t) test_binary_field_mul_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_sqr_pair... ");
        result = (int16_t) test_binary_field_sqr_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_square_multiply_pair... ");
        result = (int16_t) test_binary_field_square_multiply_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_deg_pair... ");
        result = (int16_t) test_binary_field_deg_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_field_gcd_inv_pair... ");
        result = (int16_t) test_binary_field_gcd_inv_pair();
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

        printf("Executing test_binary_vector_space_fixed_weight_vector_has_the_expected_weight... ");
        result = (int16_t) test_binary_vector_space_fixed_weight_vector_has_the_expected_weight();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_fixed_weight_support_with_collisions... ");
        result = (int16_t) test_binary_vector_space_fixed_weight_support_with_collisions();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_hamming_weight... ");
        result = (int16_t) test_binary_vector_space_hamming_weight();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_zassenhaus_known_values... ");
        result = (int16_t) test_binary_vector_space_zassenhaus_known_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_zassenhaus_dimension_formula... ");
        result = (int16_t) test_binary_vector_space_zassenhaus_dimension_formula();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_zassenhaus_special_cases... ");
        result = (int16_t) test_binary_vector_space_zassenhaus_special_cases();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_rank... ");
        result = (int16_t) test_binary_vector_space_rank();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_matrix_mul_by_identity... ");
        result = (int16_t) test_binary_vector_space_matrix_mul_by_identity();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_random_matrix_of_rank_not_secure... ");
        result = (int16_t) test_binary_vector_space_random_matrix_of_rank_not_secure();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_elimination_pair... ");
        result = (int16_t) test_binary_vector_space_elimination_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_systematic_form_pair... ");
        result = (int16_t) test_binary_vector_space_systematic_form_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_matrix_mul_pair... ");
        result = (int16_t) test_binary_vector_space_matrix_mul_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_zassenhaus_pair... ");
        result = (int16_t) test_binary_vector_space_zassenhaus_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_fixed_weight_pair... ");
        result = (int16_t) test_binary_vector_space_fixed_weight_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_binary_vector_space_fixed_weight_by_rejection... ");
        result = (int16_t) test_binary_vector_space_fixed_weight_by_rejection();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-sqisign") == 0)) {
        printf("\nEXECUTING ALL sqisign TESTS: \n");

        printf("\n===== test_sqisign.h Tests ===== \n\n");

        printf("Executing test_sqisign_fp_known_values... ");
        result = (int16_t) test_sqisign_fp_known_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_fp_boundary_values... ");
        result = (int16_t) test_sqisign_fp_boundary_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_fp_identities... ");
        result = (int16_t) test_sqisign_fp_identities();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_fp_pair... ");
        result = (int16_t) test_sqisign_fp_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_fp2_known_values... ");
        result = (int16_t) test_sqisign_fp2_known_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_fp2_identities... ");
        result = (int16_t) test_sqisign_fp2_identities();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_fp2_pair... ");
        result = (int16_t) test_sqisign_fp2_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_dlog_known_values... ");
        result = (int16_t) test_sqisign_dlog_known_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_dlog_pair... ");
        result = (int16_t) test_sqisign_dlog_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_curve_known_values... ");
        result = (int16_t) test_sqisign_curve_known_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_curve_pair... ");
        result = (int16_t) test_sqisign_curve_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_ladder_known_values... ");
        result = (int16_t) test_sqisign_ladder_known_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_ladder_boundary_values... ");
        result = (int16_t) test_sqisign_ladder_boundary_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_ladder_pair... ");
        result = (int16_t) test_sqisign_ladder_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_biscalar_mul_pair... ");
        result = (int16_t) test_sqisign_biscalar_mul_pair();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_isogeny_known_values... ");
        result = (int16_t) test_sqisign_isogeny_known_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_isogeny_kernel_goes_to_infinity... ");
        result = (int16_t) test_sqisign_isogeny_kernel_goes_to_infinity();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_isogeny_chain_known_values... ");
        result = (int16_t) test_sqisign_isogeny_chain_known_values();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_isogeny_chain_in_two_parts... ");
        result = (int16_t) test_sqisign_isogeny_chain_in_two_parts();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_isogeny_chain_and_its_dual... ");
        result = (int16_t) test_sqisign_isogeny_chain_and_its_dual();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_isogeny_chain_invalid_kernels... ");
        result = (int16_t) test_sqisign_isogeny_chain_invalid_kernels();
        total_failed += result;
        print_test_result(result);

        printf("Executing test_sqisign_isogeny_pair... ");
        result = (int16_t) test_sqisign_isogeny_pair();
        total_failed += result;
        print_test_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-bike") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-bike") == 0)) {
        printf("\nEXECUTING ALL bike BENCHMARKS: \n");

        printf("\n===== benchmark_bike_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_bike_functions... ");
        result = (int16_t) benchmark_bike_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-binary_field") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-binary_field") == 0)) {
        printf("\nEXECUTING ALL binary_field BENCHMARKS: \n");

        printf("\n===== benchmark_binary_field_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_binary_field_functions... ");
        result = (int16_t) benchmark_binary_field_functions();
        total_failed += result;
        print_benchmark_result(result);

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

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-binary_vector_space") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-binary_vector_space") == 0)) {
        printf("\nEXECUTING ALL binary_vector_space BENCHMARKS: \n");

        printf("\n===== benchmark_binary_vector_space_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_binary_vector_space_functions... ");
        result = (int16_t) benchmark_binary_vector_space_functions();
        total_failed += result;
        print_benchmark_result(result);

        printf("\n===== benchmark_binary_vector_space.h Benchmarks ===== \n\n");

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-classic_mceliece") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-classic_mceliece") == 0)) {
        printf("\nEXECUTING ALL classic_mceliece BENCHMARKS: \n");

        printf("\n===== benchmark_classic_mceliece_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_classic_mceliece_functions... ");
        result = (int16_t) benchmark_classic_mceliece_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-fndsa") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-fndsa") == 0)) {
        printf("\nEXECUTING ALL fndsa BENCHMARKS: \n");

        printf("\n===== benchmark_fndsa_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_fndsa_functions... ");
        result = (int16_t) benchmark_fndsa_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-hqc") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-hqc") == 0)) {
        printf("\nEXECUTING ALL hqc BENCHMARKS: \n");

        printf("\n===== benchmark_hqc_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_hqc_functions... ");
        result = (int16_t) benchmark_hqc_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-lattice") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-lattice") == 0)) {
        printf("\nEXECUTING ALL lattice BENCHMARKS: \n");

        printf("\n===== benchmark_lattice_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_lattice_functions... ");
        result = (int16_t) benchmark_lattice_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-mldsa") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-mldsa") == 0)) {
        printf("\nEXECUTING ALL mldsa BENCHMARKS: \n");

        printf("\n===== benchmark_mldsa_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_mldsa_functions... ");
        result = (int16_t) benchmark_mldsa_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-mlkem") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-mlkem") == 0)) {
        printf("\nEXECUTING ALL mlkem BENCHMARKS: \n");

        printf("\n===== benchmark_mlkem_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_mlkem_functions... ");
        result = (int16_t) benchmark_mlkem_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-polynomial_ring") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-polynomial_ring") == 0)) {
        printf("\nEXECUTING ALL polynomial_ring BENCHMARKS: \n");

        printf("\n===== benchmark_polynomial_ring_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_polynomial_ring_functions... ");
        result = (int16_t) benchmark_polynomial_ring_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-prime_field") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-prime_field") == 0)) {
        printf("\nEXECUTING ALL prime_field BENCHMARKS: \n");

        printf("\n===== benchmark_prime_field_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_prime_field_functions... ");
        result = (int16_t) benchmark_prime_field_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-sha3") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-sha3") == 0)) {
        printf("\nEXECUTING ALL sha3 BENCHMARKS: \n");

        printf("\n===== benchmark_sha3_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_sha3_functions... ");
        result = (int16_t) benchmark_sha3_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-slhdsa") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-slhdsa") == 0)) {
        printf("\nEXECUTING ALL slhdsa BENCHMARKS: \n");

        printf("\n===== benchmark_slhdsa_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_slhdsa_functions... ");
        result = (int16_t) benchmark_slhdsa_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-sqisign") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-sqisign") == 0)) {
        printf("\nEXECUTING ALL sqisign BENCHMARKS: \n");

        printf("\n===== benchmark_sqisign_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_sqisign_functions... ");
        result = (int16_t) benchmark_sqisign_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-symmetric") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-symmetric") == 0)) {
        printf("\nEXECUTING ALL symmetric BENCHMARKS: \n");

        printf("\n===== benchmark_symmetric_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_symmetric_functions... ");
        result = (int16_t) benchmark_symmetric_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-utils") == 0
            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-utils") == 0)) {
        printf("\nEXECUTING ALL utils BENCHMARKS: \n");

        printf("\n===== benchmark_utils_functions.h Benchmarks ===== \n\n");

        printf("\nExecuting benchmark_utils_functions... ");
        result = (int16_t) benchmark_utils_functions();
        total_failed += result;
        print_benchmark_result(result);

    }

    if (total_failed > 0) {
        printf("\n=== OVERALL SCORE: %d FAILURES ===\n", total_failed);
    } else {
        printf("\n=== OVERALL SCORE: NO FAILURES === \n");
    }
    return 0;
}
