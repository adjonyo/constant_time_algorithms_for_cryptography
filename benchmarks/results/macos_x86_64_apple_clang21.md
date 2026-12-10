# Benchmark results

```
Machine: Intel(R) Core(TM) i9-9980HK CPU @ 2.40GHz, macOS 26.2, Apple clang version 21.0.0 (clang-2100.1.1.101)
Build: cmake Release (-O3 -DNDEBUG), run on 2026-12-10
# Measurement environment
#   operating system without access to the PMU from user code (macOS): only the wall-clock time is reported.
#   Turbo, the frequency governor and the pinning to a core cannot be controlled here: use these numbers to
#   compare implementations measured in the same run, not as absolute values.
#   wall clock                   CLOCK_MONOTONIC_RAW
#   protocol                     301 samples, each of about 200 microseconds, after a warm-up
#   reported                     5th percentile (p5) and median of the samples
#   cost of one measurement      62 ns (amortised over the calls of a sample)
# module bike: 32 implementations
# module binary_field: 33 implementations
```

5th percentile of the samples, in ns per call.

- **CT** is the constant-time implementation, **VT** its variable-time counterpart (`..._not_constant_time`).
- Each one is measured on two sets of inputs: **test** (the inputs of the constant-time tests: secret arrays set to zero, or the valid keys and ciphertexts of the wrappers) and **random** (secret arrays filled with pseudo-random bytes, which are not always meaningful inputs: a random byte string is not a valid key).
- **CT/VT** is the cost of constant time on that input: above 1 the constant-time version is slower.
- A constant-time function takes the same time on both inputs; a variable-time one does not, and its ratio is a property of the input as much as of the code.
- **spread** is the largest interquartile range of the four measurements, relative to the median: above a few percent, the measurement was disturbed.

## bike

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `bike_polynomial_from_bytes` | 2116.1 | - | - | 2117.5 | - | - | 0.7 % |
| `bike_polynomial_to_bytes` | 1644.3 | - | - | 1644.4 | - | - | 0.1 % |
| `bike_polynomial_add` | 57.9 | - | - | 57.9 | - | - | 0.7 % |
| `bike_word_multiply` | 138.4 | 88.1 | 1.57 | - | - | - | 0.5 % |
| `bike_polynomial_multiply` | 969.7 k | 10.9 k | 88.95 | 971.2 k | 1.91 M | 0.51 | 40.8 % |
| `bike_polynomial_k_square` | 24.8 k | - | - | 24.9 k | - | - | 3.6 % |
| `bike_polynomial_invert` | 16.13 M | 2696.6 | 5979.74 | 16.13 M | 5.31 M | 3.04 | 1.7 % |
| `bike_polynomial_weight` | 297.1 | 97.4 | 3.05 | 305.5 | 5624.8 | 0.05 | 1.0 % |
| `bike_sample_indices` | 8416.1 | 4845.4 | 1.74 | 8419.8 | 4850.5 | 1.74 | 0.4 % |
| `bike_polynomial_set_bits` | 15.8 k | 304.4 | 51.97 | 15.8 k | 254.0 | 62.32 | 0.4 % |
| `bike_hash_h` | 286.2 k | 10.8 k | 26.44 | 285.8 k | 10.9 k | 26.31 | 0.5 % |
| `bike_hash_l` | 29.9 k | - | - | 29.9 k | - | - | 0.1 % |
| `bike_hash_k` | 14.0 k | - | - | 14.0 k | - | - | 0.1 % |
| `bike_decoder_threshold` \* | 5.8 | 3.1 | 1.87 | - | - | - | 0.0 % |
| `bike_decoder_counters_at_least` | 265.8 k | 1.91 M | 0.14 | 265.8 k | 1.90 M | 0.14 | 3.5 % |
| `bike_decode` | 36.96 M | 31.18 M | 1.19 | 36.95 M | 31.18 M | 1.18 | 5.3 % |
| `bike_keygen` | 17.26 M | 12.58 M | 1.37 | 17.25 M | 12.53 M | 1.38 | 0.5 % |
| `bike_encapsulate` | 1.31 M | 96.7 k | 13.52 | 1.31 M | 94.4 k | 13.85 | 2.4 % |
| `bike_decapsulate` | 55.91 M | 41.91 M | 1.33 | 55.88 M | 34.30 M | 1.63 | 0.4 % |

## binary_field

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `binary_field_is_zero` | 6.9 | 3.1 | 2.24 | 7.0 | 2.8 | 2.47 | 0.9 % |
| `binary_field_are_equal` | 16.4 | 3.6 | 4.58 | 16.4 | 3.3 | 5.02 | 0.1 % |
| `binary_field_set_mask` | 2.7 | - | - | - | - | - | 0.0 % |
| `binary_field_compute_mask` | 3.1 | - | - | 3.1 | - | - | 0.0 % |
| `binary_field_compute_mask_inverse` | 3.5 | - | - | 3.5 | - | - | 0.0 % |
| `binary_field_ith_coefficient` | 3.1 | - | - | 3.1 | - | - | 0.0 % |
| `binary_field_conditional_assignment` | 9.6 | 3.1 | 3.09 | 9.6 | 3.1 | 3.10 | 9.1 % |
| `binary_field_and` | 3.6 | - | - | 3.6 | - | - | 0.8 % |
| `binary_field_add` | 3.7 | - | - | 3.7 | - | - | 2.7 % |
| `binary_field_carryless_multiplication_schoolbook` \* | 74.2 | 33.0 | 2.24 | 74.2 | 32.8 | 2.26 | 1.1 % |
| `binary_field_carryless_multiplication_karatsuba` | 52.5 | - | - | 52.5 | - | - | 0.0 % |
| `binary_field_red` | 10.6 | 72.9 | 0.15 | 10.6 | 69.8 | 0.15 | 1.1 % |
| `binary_field_mul` | 54.0 | 85.2 | 0.63 | 54.0 | 83.2 | 0.65 | 0.3 % |
| `binary_field_mul_generator` | 55.2 | - | - | 55.0 | - | - | 0.1 % |
| `binary_field_carryless_squaring` | 5.5 | 3.8 | 1.46 | 5.5 | 3.8 | 1.46 | 0.4 % |
| `binary_field_sqr` | 7.6 | 51.3 | 0.15 | 7.5 | 50.5 | 0.15 | 0.1 % |
| `binary_field_square_multiply` | 1467.7 | 916.4 | 1.60 | 1468.2 | 916.4 | 1.60 | 0.4 % |
| `binary_field_ac_inv` | 496.9 | - | - | 496.8 | - | - | 0.1 % |
| `binary_field_exponentiation_inv` | 1515.4 | - | - | 1514.8 | - | - | 0.0 % |
| `binary_field_exponentiation_inv_not_constant_time` | 1348.6 | - | - | 1348.9 | - | - | 0.1 % |
| `binary_field_gcd_inv` | 201.6 | 6.9 | 29.04 | 201.6 | 389.5 | 0.52 | 0.2 % |
| `binary_field_deg` | 18.6 | 12.0 | 1.55 | 18.6 | 3.8 | 4.90 | 0.8 % |

## binary_vector_space

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `binary_vector_space_to_row_echelon_form` | 1875.3 | 166.2 | 11.28 | 1874.4 | 62.5 | 30.00 | 5.1 % |
| `binary_vector_space_to_reduced_row_echelon_form` | 1910.7 | 168.1 | 11.36 | 1911.2 | 73.3 | 26.08 | 3.8 % |
| `binary_vector_space_to_systematic_form` | 370.3 | 20.1 | 18.46 | 370.2 | 28.1 | 13.15 | 5.4 % |
| `binary_vector_space_rank` | 1899.6 | 153.1 | 12.41 | 1899.9 | 47.0 | 40.38 | 7.6 % |
| `binary_vector_space_to_row_echelon_form_uint8_t` | 685.4 | - | - | 685.6 | - | - | 3.0 % |
| `binary_vector_space_to_reduced_row_echelon_form_uint8_t` | 724.8 | - | - | 725.8 | - | - | 2.9 % |
| `binary_vector_space_to_systematic_form_uint8_t` | 81.0 | - | - | 83.7 | - | - | 3.6 % |
| `binary_vector_space_has_row_echelon_form_not_constant_time` | - | 81.6 | - | - | 15.4 | - | 0.4 % |
| `binary_vector_space_has_reduced_row_echelon_form_not_constant_time` | - | 306.4 | - | - | 12.3 | - | 2.4 % |
| `binary_vector_space_is_systematic_not_constant_time` | - | 7.5 | - | - | 7.6 | - | 0.3 % |
| `binary_vector_space_matrix_mul` | 369.6 | 125.3 | 2.95 | 370.1 | 162.5 | 2.28 | 10.2 % |
| `binary_vector_space_zassenhaus` | 2059.3 | 146.9 | 14.01 | 2052.4 | 66.5 | 30.88 | 14.7 % |
| `binary_vector_space_fixed_weight_support` | 96.5 | 31.6 | 3.05 | 96.6 | 31.6 | 3.05 | 11.1 % |
| `binary_vector_space_fixed_weight_support_by_rejection_not_constant_time` | - | 139.6 | - | - | 53.6 | - | 0.0 % |
| `binary_vector_space_support_to_vector` | 270.3 | 118.2 | 2.29 | 270.4 | 115.2 | 2.35 | 0.9 % |
| `binary_vector_space_hamming_weight` | 7.3 | 9.3 | 0.79 | 7.3 | 29.7 | 0.25 | 6.5 % |

## classic_mceliece

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `classic_mceliece_gf_multiply` \* | 7.0 | 17.9 | 0.39 | - | - | - | 0.1 % |
| `classic_mceliece_gf_square` | 3.9 | - | - | - | - | - | 0.3 % |
| `classic_mceliece_gf_inverse` | 126.6 | 53.9 | 2.35 | - | - | - | 0.1 % |
| `classic_mceliece_extension_multiply` | 9457.9 | - | - | 9398.2 | - | - | 0.6 % |
| `classic_mceliece_polynomial_evaluate` | 967.7 | - | - | 970.4 | - | - | 0.7 % |
| `classic_mceliece_sort` | 1444.0 | 68.7 | 21.01 | 1444.8 | 68.7 | 21.02 | 0.7 % |
| `classic_mceliece_control_bits` | 48.37 M | 1.98 M | 24.44 | 48.38 M | 2.03 M | 23.80 | 0.5 % |
| `classic_mceliece_apply_control_bits` | 113.2 k | 58.0 k | 1.95 | 113.3 k | 292.3 k | 0.39 | 0.5 % |
| `classic_mceliece_support` | 142.7 k | 58.9 k | 2.42 | 142.8 k | 299.9 k | 0.48 | 0.5 % |
| `classic_mceliece_irreducible` | 1.70 M | 596.2 k | 2.85 | 1.67 M | 2.28 M | 0.73 | 0.4 % |
| `classic_mceliece_field_ordering` | 616.9 k | 5960.1 | 103.50 | 617.3 k | 4.80 M | 0.13 | 0.4 % |
| `classic_mceliece_matrix_generation` | 40.99 M | 9.22 M | 4.45 | 40.90 M | 22.89 M | 1.79 | 0.7 % |
| `classic_mceliece_fixed_weight` | 169.4 k | 723.5 | 234.18 | 169.5 k | 483.6 | 350.49 | 0.4 % |
| `classic_mceliece_encode` | 18.9 k | 12.2 k | 1.55 | 18.7 k | 1.49 M | 0.01 | 1.0 % |
| `classic_mceliece_berlekamp_massey` | 59.3 k | 96.5 k | 0.62 | 59.1 k | 133.2 k | 0.44 | 0.4 % |
| `classic_mceliece_decode` | 20.10 M | 6.12 M | 3.29 | 20.12 M | 5.91 M | 3.40 | 2.1 % |
| `classic_mceliece_keygen` | 419.90 M | 242.63 M | 1.73 | 171.35 M | 28.60 M | 5.99 | 0.3 % |
| `classic_mceliece_encapsulate` | 191.3 k | 7033.0 | 27.20 | 191.8 k | 79.4 k | 2.42 | 2.9 % |
| `classic_mceliece_decapsulate` | 40.29 M | 12.04 M | 3.35 | 40.30 M | 11.85 M | 3.40 | 0.8 % |

## fndsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `fndsa_fpr_shift_right` \* | 13.9 | 2.7 | 5.14 | - | - | - | 9.6 % |
| `fndsa_fpr_shift_left` \* | 13.9 | 2.7 | 5.14 | - | - | - | 8.8 % |
| `fndsa_fpr_shift_right_sticky` | 16.2 | 3.4 | 4.81 | - | - | - | 0.3 % |
| `fndsa_fpr_normalize` | 17.2 | 3.9 | 4.47 | - | - | - | 0.3 % |
| `fndsa_fpr_of` | 22.8 | 4.6 | 4.92 | - | - | - | 0.0 % |
| `fndsa_fpr_scaled` | 23.1 | 6.2 | 3.75 | - | - | - | 0.0 % |
| `fndsa_fpr_rint` | 36.7 | 1.5 | 23.82 | - | - | - | 1.9 % |
| `fndsa_fpr_floor` | 21.2 | 5.0 | 4.23 | - | - | - | 1.8 % |
| `fndsa_fpr_trunc` | 20.8 | 4.6 | 4.50 | - | - | - | 1.8 % |
| `fndsa_fpr_neg` | 1.9 | - | - | - | - | - | 0.0 % |
| `fndsa_fpr_half` | 2.3 | 1.9 | 1.20 | - | - | - | 0.4 % |
| `fndsa_fpr_double` | 1.9 | 1.9 | 1.00 | - | - | - | 0.0 % |
| `fndsa_fpr_add` | 47.7 | 11.6 | 4.11 | - | - | - | 0.9 % |
| `fndsa_fpr_sub` | 48.3 | 12.7 | 3.80 | - | - | - | 1.3 % |
| `fndsa_fpr_mul` | 15.4 | 10.4 | 1.48 | - | - | - | 0.0 % |
| `fndsa_fpr_sqr` | 15.8 | 8.9 | 1.78 | - | - | - | 0.0 % |
| `fndsa_fpr_div` | 134.5 | 69.7 | 1.93 | - | - | - | 0.1 % |
| `fndsa_fpr_sqrt` | 164.9 | 133.4 | 1.24 | - | - | - | 0.1 % |
| `fndsa_fpr_is_less_than` | 3.9 | 2.7 | 1.43 | - | - | - | 0.0 % |
| `fndsa_fft` | 4396.0 | - | - | 4395.8 | - | - | 0.6 % |
| `fndsa_inverse_fft` | 4699.0 | - | - | 4693.9 | - | - | 0.8 % |
| `fndsa_fft_neg` | 39.0 | - | - | 40.1 | - | - | 0.0 % |
| `fndsa_fft_adjoint` | 18.1 | - | - | 18.1 | - | - | 0.1 % |
| `fndsa_fft_add` | 799.9 | - | - | 799.0 | - | - | 0.6 % |
| `fndsa_fft_sub` | 807.6 | - | - | 808.2 | - | - | 1.1 % |
| `fndsa_fft_mul` | 1300.0 | - | - | 1293.3 | - | - | 0.8 % |
| `fndsa_fft_mul_adjoint` | 1305.1 | - | - | 1305.4 | - | - | 0.7 % |
| `fndsa_fft_div_self_adjoint` | 1357.0 | - | - | 1356.5 | - | - | 0.2 % |
| `fndsa_fft_mul_constant` | 275.5 | - | - | 276.3 | - | - | 0.1 % |
| `fndsa_fft_ldl` | 2411.9 | - | - | 2412.8 | - | - | 0.3 % |
| `fndsa_fft_split` | 1463.0 | - | - | 1466.1 | - | - | 1.0 % |
| `fndsa_fft_merge` | 1434.3 | - | - | 1430.4 | - | - | 0.8 % |
| `fndsa_mod_q_reduce` \* | 4.7 | 2.7 | 1.75 | - | - | - | 9.5 % |
| `fndsa_mod_q_add` \* | 12.9 | 11.0 | 1.18 | - | - | - | 0.1 % |
| `fndsa_mod_q_sub` \* | 12.8 | 10.7 | 1.19 | - | - | - | 0.1 % |
| `fndsa_mod_q_mul` \* | 14.3 | 11.9 | 1.20 | - | - | - | 0.1 % |
| `fndsa_mod_q_inverse` | 207.7 | 72.6 | 2.86 | - | - | - | 0.0 % |
| `fndsa_mod_q_center` \* | 8.1 | 6.2 | 1.31 | - | - | - | 0.1 % |
| `fndsa_ntt` | 25.2 k | - | - | 25.2 k | - | - | 2.1 % |
| `fndsa_inverse_ntt` | 26.0 k | - | - | 26.0 k | - | - | 0.3 % |
| `fndsa_decode_secret_key` | 5307.0 | 2.3 | 2297.39 | 5306.4 | 1.9 | 2749.45 | 0.1 % |
| `fndsa_encode_secret_key` | 5954.4 | 4275.9 | 1.39 | 5970.5 | 9.3 | 644.76 | 0.3 % |
| `fndsa_complete_secret_key` | 213.8 k | 70.7 k | 3.02 | 213.8 k | 139.7 k | 1.53 | 1.0 % |
| `fndsa_sampler_init` | 73.2 | - | - | 73.2 | - | - | 0.9 % |
| `fndsa_sampler_init_with_random_bytes` | 10.4 | - | - | 10.4 | - | - | 1.0 % |
| `fndsa_sampler_base` | 37.9 | 26.1 | 1.45 | 37.6 | 17.8 | 2.11 | 1.8 % |
| `fndsa_sampler_bernoulli_exp` | 403.5 | 257.5 | 1.57 | 404.0 | 251.9 | 1.60 | 1.0 % |
| `fndsa_sampler_z` | 759.9 | 468.9 | 1.62 | 1811.5 | 360.3 | 5.03 | 0.4 % |
| `fndsa_round_and_check_norm` | 39.9 k | 2386.6 | 16.72 | 39.3 k | 6.8 | 5828.52 | 1.7 % |
| `fndsa_sign` | 8.84 M | 8.18 M | 1.08 | 8.88 M | 8.17 M | 1.09 | 0.4 % |
| `fndsa_sign_with_sampler` | 8.84 M | 8.18 M | 1.08 | 8.84 M | 8.16 M | 1.08 | 0.6 % |
| `fndsa_solve_ntru_not_constant_time` | - | 82.35 M | - | - | 82.38 M | - | 0.5 % |
| `fndsa_keygen_not_constant_time` | - | 148.98 M | - | - | 150.33 M | - | 0.8 % |

## hqc

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `hqc_gf256_multiply` | 20.3 | 3.5 | 5.84 | - | - | - | 0.0 % |
| `hqc_gf256_inverse` | 225.6 | 2.3 | 97.65 | - | - | - | 0.1 % |
| `hqc_carryless_multiply_word` | 230.4 | 88.1 | 2.62 | - | - | - | 0.3 % |
| `hqc_vector_add` | 87.3 | - | - | 87.1 | - | - | 0.2 % |
| `hqc_vector_multiply` | 5.84 M | 20.8 k | 281.13 | 5.84 M | 3.86 M | 1.51 | 0.4 % |
| `hqc_vector_from_bytes` | 2645.5 | - | - | 2645.4 | - | - | 0.3 % |
| `hqc_vector_to_bytes` | 2033.7 | - | - | 2033.7 | - | - | 0.0 % |
| `hqc_reduce_modulo_n` \* | 5.4 | 1.8 | 3.07 | - | - | - | 4.4 % |
| `hqc_vector_from_support` | 85.0 k | 213.0 | 399.09 | 84.9 k | 123.1 | 689.70 | 0.9 % |
| `hqc_sample_fixed_weight_with_rejection` | 62.1 k | 1728.0 | 35.92 | 62.1 k | 1728.8 | 35.90 | 0.4 % |
| `hqc_sample_fixed_weight` | 51.0 k | 2452.3 | 20.79 | 51.0 k | 2448.5 | 20.83 | 2.3 % |
| `hqc_reed_solomon_encode` | 9361.4 | 118.8 | 78.77 | 9362.2 | 221.6 | 42.25 | 0.3 % |
| `hqc_reed_solomon_syndromes` | 25.7 k | 861.2 | 29.89 | 25.8 k | 4751.6 | 5.43 | 0.4 % |
| `hqc_reed_solomon_error_locator` | 21.8 k | 742.0 | 29.42 | 21.8 k | 1231.7 | 17.72 | 1.0 % |
| `hqc_reed_solomon_decode` | 64.4 k | 907.5 | 70.94 | 64.4 k | 7784.8 | 8.28 | 0.5 % |
| `hqc_reed_muller_encode` | 851.1 | 126.3 | 6.74 | 854.8 | 126.4 | 6.76 | 1.6 % |
| `hqc_reed_muller_decode` | 50.6 k | 24.7 k | 2.04 | 50.5 k | 24.6 k | 2.05 | 0.4 % |
| `hqc_code_encode` | 10.2 k | 252.1 | 40.58 | 10.2 k | 358.2 | 28.56 | 0.3 % |
| `hqc_code_decode` | 115.8 k | 25.6 k | 4.52 | 115.6 k | 32.6 k | 3.55 | 0.5 % |
| `hqc_pke_keygen` | 6.09 M | 97.6 k | 62.42 | 6.09 M | 98.7 k | 61.75 | 0.7 % |
| `hqc_pke_encrypt` | 12.00 M | 186.1 k | 64.47 | 12.00 M | 184.1 k | 65.18 | 0.5 % |
| `hqc_pke_decrypt` | 6.08 M | 110.6 k | 54.97 | 6.08 M | 110.4 k | 55.07 | 0.6 % |
| `hqc_kem_keygen` | 6.10 M | 99.6 k | 61.18 | 6.09 M | 99.2 k | 61.45 | 0.5 % |
| `hqc_kem_encapsulate` | 12.02 M | 208.6 k | 57.64 | 12.02 M | 206.7 k | 58.17 | 0.6 % |
| `hqc_kem_decapsulate` | 66.69 M | 18.99 M | 3.51 | 66.70 M | 19.00 M | 3.51 | 0.7 % |

## lattice

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `lattice_compress` \* | 7.8 | 6.9 | 1.12 | - | - | - | 0.1 % |
| `lattice_decompress` | 2.7 | - | - | - | - | - | 0.0 % |
| `lattice_message_to_polynomial` \* | 516.7 | 80.2 | 6.44 | 516.7 | 80.2 | 6.44 | 0.1 % |
| `lattice_polynomial_to_message` \* | 229.6 | 280.5 | 0.82 | 229.6 | 280.5 | 0.82 | 0.2 % |
| `lattice_sample_centered_binomial` | 199.6 | 161.4 | 1.24 | 196.3 | 161.5 | 1.22 | 3.0 % |
| `lattice_sample_centered_binomial_eta3` | 169.3 | 150.2 | 1.13 | 169.3 | 150.2 | 1.13 | 0.1 % |
| `lattice_sample_gaussian` | 5.0 | 8.1 | 0.62 | - | - | - | 0.2 % |
| `lattice_implicit_rejection` | 373.8 | 610.5 | 0.61 | 373.7 | 15.4 | 24.22 | 0.9 % |

## mldsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `mldsa_montgomery_reduce` | 2.3 | - | - | - | - | - | 0.0 % |
| `mldsa_reduce` | 1.9 | - | - | - | - | - | 0.0 % |
| `mldsa_freeze` \* | 2.3 | 2.7 | 0.86 | - | - | - | 0.9 % |
| `mldsa_center` \* | 2.3 | 3.1 | 0.75 | - | - | - | 0.4 % |
| `mldsa_ntt` | 2138.3 | - | - | 2138.9 | - | - | 0.3 % |
| `mldsa_inverse_ntt` | 2434.5 | - | - | 2434.3 | - | - | 0.6 % |
| `mldsa_pointwise_multiply` | 303.9 | - | - | 304.0 | - | - | 0.4 % |
| `mldsa_power2round` | 1.9 | 2.7 | 0.71 | - | - | - | 0.0 % |
| `mldsa_decompose` | 7.3 | 16.3 | 0.45 | - | - | - | 3.5 % |
| `mldsa_make_hint` | 11.2 | 27.8 | 0.40 | - | - | - | 0.1 % |
| `mldsa_check_norm` | 40.0 | 207.5 | 0.19 | 40.0 | 3.1 | 12.93 | 0.6 % |
| `mldsa_mod_5` \* | 1.9 | 2.3 | 0.84 | - | - | - | 0.4 % |
| `mldsa_coefficient_from_half_byte` \* | 5.0 | 5.4 | 0.93 | - | - | - | 4.1 % |
| `mldsa_sample_in_ball` | 25.2 k | 1192.6 | 21.14 | 25.2 k | 1208.0 | 20.90 | 0.9 % |
| `mldsa_keygen_internal` | 310.3 k | 312.0 k | 0.99 | 308.6 k | 310.1 k | 0.99 | 0.7 % |
| `mldsa_sign_internal` | 546.3 k | 507.1 k | 1.08 | 687.5 k | 513.7 k | 1.34 | 1.1 % |
| `mldsa_sign` | 1.39 M | 1.11 M | 1.24 | 1.25 M | 420.2 k | 2.97 | 0.7 % |

## mlkem

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `mlkem_byte_encode` | 1000.7 | - | - | 1000.7 | - | - | 0.1 % |
| `mlkem_byte_decode` | 745.0 | - | - | 745.0 | - | - | 0.9 % |
| `mlkem_sample_noise` | 1226.9 | - | - | 1231.8 | - | - | 4.7 % |
| `mlkem_pke_keygen` | 77.8 k | - | - | 77.8 k | - | - | 0.4 % |
| `mlkem_pke_encrypt` | 84.9 k | - | - | 84.9 k | - | - | 0.3 % |
| `mlkem_pke_decrypt` | 17.8 k | - | - | 17.8 k | - | - | 0.7 % |
| `mlkem_keygen_internal` | 86.2 k | 86.4 k | 1.00 | 86.8 k | 87.6 k | 0.99 | 0.3 % |
| `mlkem_encaps_internal` | 94.2 k | 93.2 k | 1.01 | 94.3 k | 93.2 k | 1.01 | 0.4 % |
| `mlkem_decaps_internal` | 122.0 k | 112.1 k | 1.09 | 122.0 k | 119.5 k | 1.02 | 0.5 % |
| `mlkem_decaps_internal__invalid_ciphertext` | 122.0 k | 120.1 k | 1.02 | 122.1 k | 119.6 k | 1.02 | 0.8 % |

## polynomial_ring

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `polynomial_ring_montgomery_reduce` \* | 2.3 | 2.7 | 0.86 | - | - | - | 0.0 % |
| `polynomial_ring_barrett_reduce` | 1.9 | 2.9 | 0.68 | - | - | - | 0.5 % |
| `polynomial_ring_to_positive` \* | 2.3 | 1.9 | 1.20 | - | - | - | 0.4 % |
| `polynomial_ring_coefficient_mul` \* | 1.7 | 3.5 | 0.50 | - | - | - | 0.0 % |
| `polynomial_ring_add` | 129.6 | - | - | 129.6 | - | - | 0.1 % |
| `polynomial_ring_sub` | 129.6 | - | - | 129.6 | - | - | 0.2 % |
| `polynomial_ring_reduce` | 57.5 | - | - | 57.5 | - | - | 0.9 % |
| `polynomial_ring_to_canonical` | 82.7 | - | - | 85.7 | - | - | 1.3 % |
| `polynomial_ring_ntt` | 1034.7 | - | - | 1026.8 | - | - | 0.2 % |
| `polynomial_ring_inverse_ntt` | 1592.2 | - | - | 1575.8 | - | - | 0.4 % |
| `polynomial_ring_mul_ntt_domain` | 860.8 | - | - | 860.8 | - | - | 0.1 % |
| `polynomial_ring_mul` | 4596.4 | - | - | 4590.9 | - | - | 0.3 % |
| `polynomial_ring_are_equal` | 14.3 | 158.4 | 0.09 | 14.3 | 3.1 | 4.62 | 11.9 % |
| `polynomial_ring_mul_schoolbook` | 88.5 k | 492.3 | 179.78 | 88.5 k | 144.6 k | 0.61 | 1.6 % |
| `polynomial_ring_cyclic_mul` \* | 81.5 | 84.0 | 0.97 | - | - | - | 5.1 % |
| `polynomial_ring_cyclic_mul_sparse_not_constant_time` | - | 12.0 | - | - | 12.0 | - | 0.1 % |

## prime_field

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `prime_field_add_words` | 6.0 | - | - | 5.8 | - | - | 0.0 % |
| `prime_field_sub_words` | 6.2 | - | - | 6.2 | - | - | 0.0 % |
| `prime_field_from_bytes` | 4.2 | - | - | 4.2 | - | - | 0.5 % |
| `prime_field_to_bytes` | 13.5 | - | - | 13.5 | - | - | 0.8 % |
| `prime_field_conditional_copy` | 6.9 | 2.7 | 2.57 | 6.9 | 2.7 | 2.57 | 9.6 % |
| `prime_field_conditional_swap` | 8.5 | 5.3 | 1.59 | 8.5 | 5.3 | 1.59 | 0.7 % |
| `prime_field_is_zero` | 2.7 | 6.3 | 0.43 | 2.7 | 2.7 | 1.00 | 5.8 % |
| `prime_field_are_equal` | 2.7 | 5.0 | 0.54 | 3.1 | 2.7 | 1.14 | 0.4 % |
| `prime_field_is_less_than_not_constant_time` | - | 8.1 | - | - | 3.1 | - | 0.0 % |
| `prime_field_p256_add` | 16.6 | 9.3 | 1.80 | 16.6 | 9.6 | 1.73 | 0.2 % |
| `prime_field_p256_sub` | 15.6 | 8.5 | 1.83 | 15.6 | 12.0 | 1.29 | 0.2 % |
| `prime_field_p256_montgomery_mul` | 98.4 | 92.8 | 1.06 | 96.2 | 91.2 | 1.05 | 1.8 % |
| `prime_field_p256_mul` | 197.1 | 180.1 | 1.09 | 193.6 | 183.1 | 1.06 | 0.2 % |
| `prime_field_p256_to_montgomery` | 96.0 | - | - | 96.1 | - | - | 2.1 % |
| `prime_field_p256_from_montgomery` | 99.7 | - | - | 97.9 | - | - | 1.9 % |
| `prime_field_p256_inv` | 37.1 k | - | - | 37.1 k | - | - | 1.7 % |
| `prime_field_25519_add` | 13.0 | 7.3 | 1.77 | 13.0 | 7.3 | 1.78 | 1.0 % |
| `prime_field_25519_sub` | 14.6 | 7.7 | 1.89 | 14.6 | 7.7 | 1.89 | 0.1 % |
| `prime_field_25519_mul` | 67.5 | 59.8 | 1.13 | 67.5 | 64.5 | 1.05 | 0.4 % |
| `prime_field_25519_reduce` | 19.0 | 6.2 | 3.07 | 19.0 | 8.9 | 2.14 | 0.3 % |
| `prime_field_25519_inv` | 35.1 k | - | - | 35.1 k | - | - | 0.1 % |
| `prime_field_25519_pow` | 37.4 k | 17.7 k | 2.11 | 37.4 k | 27.5 k | 1.36 | 0.5 % |
| `prime_field_x25519` | 244.7 k | 223.7 k | 1.09 | 245.7 k | 222.3 k | 1.11 | 0.3 % |

## sha3

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sha3_keccak_f1600` | 662.0 | - | - | 661.9 | - | - | 1.1 % |
| `sha3_256` | 845.8 | - | - | 846.1 | - | - | 0.9 % |
| `sha3_384` | 870.1 | - | - | 869.9 | - | - | 0.2 % |
| `sha3_512` | 893.8 | - | - | 893.9 | - | - | 0.3 % |
| `sha3_shake128` | 893.7 | - | - | 893.9 | - | - | 0.2 % |
| `sha3_shake256` | 894.3 | - | - | 894.3 | - | - | 0.3 % |

## slhdsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `slhdsa_prf` | 942.1 | - | - | 941.9 | - | - | 0.2 % |
| `slhdsa_f` | 938.8 | - | - | 938.8 | - | - | 0.2 % |
| `slhdsa_h` | 979.4 | - | - | 979.0 | - | - | 0.4 % |
| `slhdsa_t` | 4658.1 | - | - | 4657.8 | - | - | 0.2 % |
| `slhdsa_base_2b` | 73.3 | - | - | 73.3 | - | - | 0.6 % |
| `slhdsa_base_2b_reference` | 312.2 | - | - | 313.4 | - | - | 0.1 % |
| `slhdsa_wots_message_to_digits` | 88.3 | - | - | 88.3 | - | - | 1.3 % |
| `slhdsa_chain` | 13.9 k | - | - | 13.9 k | - | - | 0.2 % |
| `slhdsa_wots_pk_gen` | 522.3 k | - | - | 522.1 k | - | - | 0.6 % |
| `slhdsa_wots_sign` | 268.5 k | - | - | 268.6 k | - | - | 0.4 % |
| `slhdsa_xmss_node` | 4.18 M | - | - | 4.19 M | - | - | 0.5 % |
| `slhdsa_xmss_sign` | 3.93 M | - | - | 3.93 M | - | - | 0.4 % |
| `slhdsa_fors_sk_gen` | 940.0 | - | - | 939.7 | - | - | 0.9 % |
| `slhdsa_fors_node` | 10.4 k | - | - | 10.4 k | - | - | 0.5 % |
| `slhdsa_fors_sign` | 5.74 M | - | - | 5.74 M | - | - | 0.6 % |
| `slhdsa_keygen_internal` | 4.18 M | - | - | 4.19 M | - | - | 0.3 % |
| `slhdsa_ht_sign` | 92.02 M | - | - | 92.08 M | - | - | 0.3 % |
| `slhdsa_sign_internal` | 102.28 M | - | - | 102.32 M | - | - | 0.4 % |
| `slhdsa_sign` | 102.24 M | - | - | 102.29 M | - | - | 0.4 % |

## utils

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `constant_time_memcmp` | 15.7 | 28.1 | 0.56 | 15.7 | 3.5 | 4.52 | 0.2 % |
| `utils_value_barrier_uint32_t` | 1.9 | - | - | - | - | - | 0.0 % |
| `utils_mask_uint32_t` \* | 2.3 | 1.9 | 1.20 | - | - | - | 0.0 % |
| `utils_select_uint32_t` \* | 1.9 | 1.9 | 1.00 | - | - | - | 0.0 % |
| `utils_is_zero_uint16_t` \* | 5.8 | 1.9 | 2.99 | - | - | - | 0.0 % |
| `utils_is_zero_uint32_t` \* | 1.9 | 1.9 | 1.00 | - | - | - | 1.5 % |
| `utils_are_equal_uint32_t` \* | 1.5 | 2.3 | 0.67 | - | - | - | 0.0 % |
| `utils_is_less_than_uint32_t` \* | 1.9 | 2.3 | 0.84 | - | - | - | 0.0 % |
| `utils_is_greater_than_uint8_t` \* | 1.5 | 2.3 | 0.67 | - | - | - | 0.0 % |
| `utils_is_greater_than_uint16_t` \* | 1.9 | 2.3 | 0.84 | - | - | - | 0.0 % |
| `utils_constant_time_conditional_assignment` \* | 1.9 | 1.9 | 1.00 | - | - | - | 0.0 % |
| `utils_conditional_copy` | 7.7 | 4.2 | 1.82 | 7.7 | 4.2 | 1.82 | 0.9 % |
| `utils_conditional_swap` | 6.6 | 4.6 | 1.42 | 7.3 | 4.6 | 1.58 | 0.0 % |
| `utils_lookup_uint8_t` | 60.2 | 1.9 | 31.17 | 60.2 | 1.9 | 31.18 | 0.1 % |
| `utils_secure_zero` | 13.1 | - | - | 13.1 | - | - | 0.5 % |
| `utils_zero_not_secure` | 8.1 | - | - | 8.1 | - | - | 0.0 % |

\* the variable-time source of this pair is translated by the compiler without a leak in the tested build (see the chapter on verification of the book).

430 implementations, 161 pairs.
