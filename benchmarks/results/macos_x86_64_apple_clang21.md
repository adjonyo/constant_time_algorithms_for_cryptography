# Benchmark results

```
Machine: Intel(R) Core(TM) i9-9980HK CPU @ 2.40GHz, macOS 26.2, Apple clang version 21.0.0 (clang-2100.1.1.101)
Build: cmake Release (-O3 -DNDEBUG), run on 2026-12-11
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
| `bike_polynomial_from_bytes` | 2118.1 | - | - | 2117.8 | - | - | 26.6 % |
| `bike_polynomial_to_bytes` | 1644.3 | - | - | 1644.2 | - | - | 22.1 % |
| `bike_polynomial_add` | 61.0 | - | - | 61.0 | - | - | 40.5 % |
| `bike_word_multiply` | 138.5 | 88.2 | 1.57 | - | - | - | 34.2 % |
| `bike_polynomial_multiply` | 973.3 k | 10.9 k | 89.06 | 972.8 k | 1.92 M | 0.51 | 35.7 % |
| `bike_polynomial_k_square` | 25.1 k | - | - | 25.1 k | - | - | 43.4 % |
| `bike_polynomial_invert` | 16.36 M | 2709.9 | 6038.11 | 16.22 M | 5.25 M | 3.09 | 8.8 % |
| `bike_polynomial_weight` | 305.5 | 97.4 | 3.14 | 305.6 | 6179.8 | 0.05 | 2.0 % |
| `bike_sample_indices` | 7785.1 | 4886.5 | 1.59 | 7785.4 | 4886.7 | 1.59 | 1.2 % |
| `bike_polynomial_set_bits` | 13.9 k | 300.5 | 46.16 | 13.9 k | 254.8 | 54.44 | 1.4 % |
| `bike_hash_h` | 250.7 k | 10.9 k | 23.08 | 250.7 k | 11.0 k | 22.89 | 1.7 % |
| `bike_hash_l` | 30.0 k | - | - | 30.0 k | - | - | 1.7 % |
| `bike_hash_k` | 14.0 k | - | - | 14.0 k | - | - | 0.6 % |
| `bike_decoder_threshold` \* | 5.8 | 3.1 | 1.87 | - | - | - | 1.3 % |
| `bike_decoder_counters_at_least` | 266.1 k | 1.91 M | 0.14 | 265.8 k | 1.91 M | 0.14 | 21.1 % |
| `bike_decode` | 36.97 M | 31.11 M | 1.19 | 36.92 M | 31.10 M | 1.19 | 1.4 % |
| `bike_keygen` | 17.22 M | 12.46 M | 1.38 | 17.22 M | 12.42 M | 1.39 | 0.7 % |
| `bike_encapsulate` | 1.28 M | 96.8 k | 13.18 | 1.27 M | 94.5 k | 13.49 | 0.7 % |
| `bike_decapsulate` | 56.07 M | 42.17 M | 1.33 | 56.10 M | 34.51 M | 1.63 | 0.4 % |

## binary_field

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `binary_field_is_zero` | 6.9 | 3.1 | 2.25 | 7.0 | 2.9 | 2.45 | 3.8 % |
| `binary_field_are_equal` | 16.4 | 3.6 | 4.58 | 16.4 | 3.3 | 5.02 | 0.1 % |
| `binary_field_set_mask` | 2.7 | - | - | - | - | - | 0.0 % |
| `binary_field_compute_mask` | 3.1 | - | - | 3.1 | - | - | 0.0 % |
| `binary_field_compute_mask_inverse` | 3.5 | - | - | 3.5 | - | - | 0.0 % |
| `binary_field_ith_coefficient` | 3.2 | - | - | 3.2 | - | - | 0.3 % |
| `binary_field_conditional_assignment` | 9.6 | 3.1 | 3.08 | 9.6 | 3.3 | 2.91 | 4.0 % |
| `binary_field_and` | 3.6 | - | - | 3.7 | - | - | 1.4 % |
| `binary_field_add` | 3.6 | - | - | 3.7 | - | - | 0.8 % |
| `binary_field_carryless_multiplication_schoolbook` \* | 74.2 | 33.0 | 2.25 | 74.2 | 33.0 | 2.25 | 1.1 % |
| `binary_field_carryless_multiplication_karatsuba` | 52.5 | - | - | 52.5 | - | - | 0.0 % |
| `binary_field_red` | 10.6 | 65.9 | 0.16 | 10.6 | 64.4 | 0.16 | 0.2 % |
| `binary_field_mul` | 53.9 | 84.8 | 0.64 | 54.0 | 83.2 | 0.65 | 0.9 % |
| `binary_field_mul_generator` | 55.2 | - | - | 55.2 | - | - | 0.1 % |
| `binary_field_carryless_squaring` | 5.5 | 3.8 | 1.46 | 5.5 | 3.8 | 1.46 | 0.4 % |
| `binary_field_sqr` | 7.5 | 51.3 | 0.15 | 7.6 | 50.5 | 0.15 | 1.7 % |
| `binary_field_square_multiply` | 1467.7 | 916.0 | 1.60 | 1467.8 | 909.4 | 1.61 | 0.1 % |
| `binary_field_ac_inv` | 496.9 | - | - | 496.8 | - | - | 0.1 % |
| `binary_field_exponentiation_inv` | 1515.2 | - | - | 1515.3 | - | - | 0.1 % |
| `binary_field_exponentiation_inv_not_constant_time` | 1339.5 | - | - | 1348.4 | - | - | 0.1 % |
| `binary_field_gcd_inv` | 201.6 | 6.9 | 29.04 | 201.6 | 389.6 | 0.52 | 0.1 % |
| `binary_field_deg` | 18.6 | 12.0 | 1.55 | 18.6 | 4.2 | 4.39 | 0.1 % |

## binary_vector_space

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `binary_vector_space_to_row_echelon_form` | 1906.4 | 152.3 | 12.52 | 1904.2 | 63.2 | 30.12 | 2.6 % |
| `binary_vector_space_to_reduced_row_echelon_form` | 1941.7 | 153.4 | 12.66 | 1940.4 | 73.2 | 26.49 | 4.0 % |
| `binary_vector_space_to_systematic_form` | 368.4 | 19.5 | 18.92 | 368.5 | 28.4 | 12.99 | 4.3 % |
| `binary_vector_space_rank` | 1933.2 | 152.3 | 12.69 | 1933.8 | 50.5 | 38.26 | 43.0 % |
| `binary_vector_space_to_row_echelon_form_uint8_t` | 695.8 | - | - | 695.7 | - | - | 47.1 % |
| `binary_vector_space_to_reduced_row_echelon_form_uint8_t` | 736.6 | - | - | 737.0 | - | - | 3.5 % |
| `binary_vector_space_to_systematic_form_uint8_t` | 75.2 | - | - | 76.7 | - | - | 0.8 % |
| `binary_vector_space_has_row_echelon_form_not_constant_time` | - | 79.5 | - | - | 15.8 | - | 0.2 % |
| `binary_vector_space_has_reduced_row_echelon_form_not_constant_time` | - | 294.8 | - | - | 12.0 | - | 4.3 % |
| `binary_vector_space_is_systematic_not_constant_time` | - | 7.6 | - | - | 7.6 | - | 0.1 % |
| `binary_vector_space_matrix_mul` | 366.9 | 126.3 | 2.91 | 367.2 | 166.2 | 2.21 | 0.3 % |
| `binary_vector_space_zassenhaus` | 1979.4 | 150.4 | 13.16 | 1979.6 | 67.3 | 29.42 | 2.0 % |
| `binary_vector_space_fixed_weight_support` | 95.6 | 32.4 | 2.95 | 95.6 | 32.4 | 2.95 | 2.1 % |
| `binary_vector_space_fixed_weight_support_by_rejection_not_constant_time` | - | 139.6 | - | - | 53.6 | - | 0.4 % |
| `binary_vector_space_support_to_vector` | 274.2 | 117.0 | 2.34 | 274.8 | 113.2 | 2.43 | 0.8 % |
| `binary_vector_space_hamming_weight` | 7.3 | 8.9 | 0.83 | 7.3 | 30.1 | 0.24 | 0.7 % |

## classic_mceliece

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `classic_mceliece_gf_multiply` \* | 6.9 | 17.9 | 0.38 | - | - | - | 13.7 % |
| `classic_mceliece_gf_square` | 3.9 | - | - | - | - | - | 0.0 % |
| `classic_mceliece_gf_inverse` | 126.6 | 53.9 | 2.35 | - | - | - | 0.1 % |
| `classic_mceliece_extension_multiply` | 9398.5 | - | - | 9400.0 | - | - | 0.6 % |
| `classic_mceliece_polynomial_evaluate` | 967.6 | - | - | 970.3 | - | - | 0.6 % |
| `classic_mceliece_sort` | 1499.5 | 68.7 | 21.82 | 1500.7 | 68.7 | 21.84 | 1.7 % |
| `classic_mceliece_control_bits` | 48.37 M | 2.04 M | 23.68 | 48.42 M | 2.10 M | 23.06 | 3.2 % |
| `classic_mceliece_apply_control_bits` | 113.7 k | 57.7 k | 1.97 | 113.7 k | 294.8 k | 0.39 | 0.5 % |
| `classic_mceliece_support` | 160.0 k | 59.1 k | 2.71 | 160.0 k | 296.6 k | 0.54 | 2.5 % |
| `classic_mceliece_irreducible` | 1.68 M | 593.9 k | 2.84 | 1.68 M | 2.28 M | 0.74 | 0.6 % |
| `classic_mceliece_field_ordering` | 619.4 k | 5960.7 | 103.91 | 619.4 k | 4.80 M | 0.13 | 0.9 % |
| `classic_mceliece_matrix_generation` | 39.99 M | 9.23 M | 4.33 | 40.13 M | 23.24 M | 1.73 | 14.4 % |
| `classic_mceliece_fixed_weight` | 168.3 k | 789.9 | 213.06 | 168.3 k | 533.3 | 315.57 | 0.5 % |
| `classic_mceliece_encode` | 18.7 k | 12.1 k | 1.55 | 18.9 k | 1.58 M | 0.01 | 2.5 % |
| `classic_mceliece_berlekamp_massey` | 59.4 k | 96.5 k | 0.62 | 59.4 k | 133.6 k | 0.45 | 1.1 % |
| `classic_mceliece_decode` | 20.23 M | 6.10 M | 3.32 | 20.35 M | 5.88 M | 3.46 | 13.3 % |
| `classic_mceliece_keygen` | 410.28 M | 241.07 M | 1.70 | 169.49 M | 28.08 M | 6.04 | 25.9 % |
| `classic_mceliece_encapsulate` | 190.6 k | 6794.2 | 28.05 | 191.0 k | 84.4 k | 2.26 | 49.6 % |
| `classic_mceliece_decapsulate` | 40.50 M | 11.99 M | 3.38 | 40.54 M | 11.80 M | 3.44 | 8.4 % |

## fndsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `fndsa_fpr_shift_right` \* | 13.9 | 2.7 | 5.14 | - | - | - | 7.8 % |
| `fndsa_fpr_shift_left` \* | 13.9 | 2.7 | 5.16 | - | - | - | 8.8 % |
| `fndsa_fpr_shift_right_sticky` | 16.2 | 3.4 | 4.81 | - | - | - | 0.3 % |
| `fndsa_fpr_normalize` | 17.3 | 5.0 | 3.45 | - | - | - | 3.6 % |
| `fndsa_fpr_of` | 22.8 | 6.2 | 3.69 | - | - | - | 0.0 % |
| `fndsa_fpr_scaled` | 23.1 | 6.2 | 3.75 | - | - | - | 0.0 % |
| `fndsa_fpr_rint` | 35.7 | 1.9 | 18.51 | - | - | - | 3.9 % |
| `fndsa_fpr_floor` | 20.5 | 4.2 | 4.83 | - | - | - | 8.4 % |
| `fndsa_fpr_trunc` | 20.3 | 3.5 | 5.85 | - | - | - | 2.7 % |
| `fndsa_fpr_neg` | 1.9 | - | - | - | - | - | 0.0 % |
| `fndsa_fpr_half` | 2.3 | 2.3 | 1.00 | - | - | - | 0.0 % |
| `fndsa_fpr_double` | 1.9 | 1.9 | 1.00 | - | - | - | 0.0 % |
| `fndsa_fpr_add` | 47.3 | 11.6 | 4.09 | - | - | - | 0.9 % |
| `fndsa_fpr_sub` | 48.5 | 12.7 | 3.81 | - | - | - | 1.3 % |
| `fndsa_fpr_mul` | 15.4 | 10.8 | 1.43 | - | - | - | 0.1 % |
| `fndsa_fpr_sqr` | 15.8 | 9.3 | 1.71 | - | - | - | 0.0 % |
| `fndsa_fpr_div` | 134.1 | 69.6 | 1.93 | - | - | - | 0.1 % |
| `fndsa_fpr_sqrt` | 163.1 | 133.3 | 1.22 | - | - | - | 0.5 % |
| `fndsa_fpr_is_less_than` | 3.9 | 3.1 | 1.25 | - | - | - | 0.0 % |
| `fndsa_fft` | 4389.7 | - | - | 4377.0 | - | - | 0.1 % |
| `fndsa_inverse_fft` | 4689.6 | - | - | 4690.9 | - | - | 0.8 % |
| `fndsa_fft_neg` | 33.2 | - | - | 33.2 | - | - | 1.0 % |
| `fndsa_fft_adjoint` | 15.8 | - | - | 15.8 | - | - | 5.1 % |
| `fndsa_fft_add` | 797.0 | - | - | 796.0 | - | - | 17.6 % |
| `fndsa_fft_sub` | 815.2 | - | - | 810.9 | - | - | 32.4 % |
| `fndsa_fft_mul` | 1298.6 | - | - | 1298.2 | - | - | 42.1 % |
| `fndsa_fft_mul_adjoint` | 1305.3 | - | - | 1306.0 | - | - | 40.9 % |
| `fndsa_fft_div_self_adjoint` | 1356.8 | - | - | 1356.6 | - | - | 14.5 % |
| `fndsa_fft_mul_constant` | 276.2 | - | - | 276.2 | - | - | 0.6 % |
| `fndsa_fft_ldl` | 2413.1 | - | - | 2414.3 | - | - | 31.5 % |
| `fndsa_fft_split` | 1459.3 | - | - | 1461.3 | - | - | 1.5 % |
| `fndsa_fft_merge` | 1432.2 | - | - | 1431.0 | - | - | 45.7 % |
| `fndsa_mod_q_reduce` \* | 4.6 | 2.7 | 1.71 | - | - | - | 23.2 % |
| `fndsa_mod_q_add` \* | 12.8 | 11.0 | 1.16 | - | - | - | 40.3 % |
| `fndsa_mod_q_sub` \* | 13.0 | 10.9 | 1.19 | - | - | - | 2.4 % |
| `fndsa_mod_q_mul` \* | 14.6 | 12.0 | 1.22 | - | - | - | 1.5 % |
| `fndsa_mod_q_inverse` | 207.7 | 72.6 | 2.86 | - | - | - | 1.1 % |
| `fndsa_mod_q_center` \* | 8.1 | 6.2 | 1.31 | - | - | - | 42.5 % |
| `fndsa_ntt` | 25.5 k | - | - | 25.7 k | - | - | 23.1 % |
| `fndsa_inverse_ntt` | 26.0 k | - | - | 26.0 k | - | - | 48.9 % |
| `fndsa_decode_secret_key` | 5356.6 | 1.9 | 2775.46 | 5357.7 | 1.9 | 2776.00 | 5.7 % |
| `fndsa_encode_secret_key` | 6369.9 | 4325.5 | 1.47 | 6326.1 | 8.9 | 708.41 | 47.9 % |
| `fndsa_complete_secret_key` | 213.6 k | 70.8 k | 3.02 | 213.5 k | 147.5 k | 1.45 | 34.7 % |
| `fndsa_sampler_init` | 73.2 | - | - | 73.3 | - | - | 1.5 % |
| `fndsa_sampler_init_with_random_bytes` | 10.4 | - | - | 10.4 | - | - | 0.4 % |
| `fndsa_sampler_base` | 38.0 | 25.9 | 1.47 | 37.9 | 17.7 | 2.14 | 4.0 % |
| `fndsa_sampler_bernoulli_exp` | 402.2 | 257.9 | 1.56 | 402.3 | 251.8 | 1.60 | 49.3 % |
| `fndsa_sampler_z` | 761.2 | 476.1 | 1.60 | 1815.7 | 363.9 | 4.99 | 57.3 % |
| `fndsa_round_and_check_norm` | 38.2 k | 2387.9 | 16.01 | 38.2 k | 6.8 | 5662.28 | 1.5 % |
| `fndsa_sign` | 8.81 M | 8.19 M | 1.08 | 8.85 M | 8.15 M | 1.09 | 15.0 % |
| `fndsa_sign_with_sampler` | 8.81 M | 8.16 M | 1.08 | 8.83 M | 8.14 M | 1.08 | 17.2 % |
| `fndsa_solve_ntru_not_constant_time` | - | 80.41 M | - | - | 80.15 M | - | 15.7 % |
| `fndsa_keygen_not_constant_time` | - | 146.53 M | - | - | 147.86 M | - | 0.5 % |

## hqc

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `hqc_gf256_multiply` | 20.1 | 3.5 | 5.81 | - | - | - | 0.6 % |
| `hqc_gf256_inverse` | 225.6 | 2.3 | 97.67 | - | - | - | 0.1 % |
| `hqc_carryless_multiply_word` | 231.3 | 88.1 | 2.62 | - | - | - | 0.1 % |
| `hqc_vector_add` | 87.7 | - | - | 87.4 | - | - | 0.2 % |
| `hqc_vector_multiply` | 5.38 M | 20.7 k | 259.35 | 5.38 M | 3.86 M | 1.39 | 0.7 % |
| `hqc_vector_from_bytes` | 2646.8 | - | - | 2646.4 | - | - | 0.1 % |
| `hqc_vector_to_bytes` | 2034.5 | - | - | 2034.5 | - | - | 0.0 % |
| `hqc_reduce_modulo_n` \* | 5.4 | 1.9 | 2.80 | - | - | - | 0.0 % |
| `hqc_vector_from_support` | 83.9 k | 212.8 | 394.43 | 83.8 k | 123.3 | 679.75 | 1.0 % |
| `hqc_sample_fixed_weight_with_rejection` | 61.4 k | 1728.2 | 35.51 | 61.4 k | 1728.2 | 35.52 | 0.5 % |
| `hqc_sample_fixed_weight` | 50.1 k | 2445.4 | 20.48 | 50.1 k | 2439.2 | 20.54 | 1.3 % |
| `hqc_reed_solomon_encode` | 9193.4 | 118.8 | 77.37 | 9192.6 | 220.5 | 41.69 | 0.8 % |
| `hqc_reed_solomon_syndromes` | 25.1 k | 612.8 | 41.02 | 25.1 k | 4731.3 | 5.31 | 2.8 % |
| `hqc_reed_solomon_error_locator` | 21.6 k | 741.9 | 29.08 | 21.6 k | 1245.2 | 17.33 | 53.5 % |
| `hqc_reed_solomon_decode` | 63.9 k | 900.1 | 70.99 | 63.9 k | 7788.7 | 8.20 | 0.6 % |
| `hqc_reed_muller_encode` | 840.4 | 128.2 | 6.56 | 879.3 | 128.1 | 6.86 | 0.9 % |
| `hqc_reed_muller_decode` | 49.4 k | 24.7 k | 2.00 | 49.5 k | 24.7 k | 2.00 | 0.7 % |
| `hqc_code_encode` | 10.1 k | 251.8 | 39.95 | 10.1 k | 357.4 | 28.19 | 0.5 % |
| `hqc_code_decode` | 116.3 k | 25.6 k | 4.54 | 116.2 k | 32.5 k | 3.58 | 1.1 % |
| `hqc_pke_keygen` | 5.63 M | 94.2 k | 59.79 | 5.64 M | 95.1 k | 59.24 | 0.7 % |
| `hqc_pke_encrypt` | 11.08 M | 178.2 k | 62.18 | 11.08 M | 176.8 k | 62.67 | 0.9 % |
| `hqc_pke_decrypt` | 5.62 M | 107.1 k | 52.50 | 5.62 M | 106.9 k | 52.57 | 0.8 % |
| `hqc_kem_keygen` | 5.64 M | 96.1 k | 58.65 | 5.64 M | 95.7 k | 58.92 | 0.6 % |
| `hqc_kem_encapsulate` | 11.10 M | 201.0 k | 55.24 | 11.10 M | 199.0 k | 55.77 | 36.7 % |
| `hqc_kem_decapsulate` | 61.61 M | 17.59 M | 3.50 | 61.61 M | 17.59 M | 3.50 | 3.6 % |

## lattice

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `lattice_compress` \* | 7.8 | 6.9 | 1.12 | - | - | - | 0.1 % |
| `lattice_decompress` | 2.7 | - | - | - | - | - | 0.0 % |
| `lattice_message_to_polynomial` \* | 540.8 | 80.2 | 6.74 | 540.9 | 80.2 | 6.74 | 0.0 % |
| `lattice_polynomial_to_message` \* | 229.6 | 280.5 | 0.82 | 226.6 | 287.2 | 0.79 | 0.9 % |
| `lattice_sample_centered_binomial` | 199.3 | 160.3 | 1.24 | 199.2 | 161.6 | 1.23 | 2.9 % |
| `lattice_sample_centered_binomial_eta3` | 169.2 | 174.7 | 0.97 | 169.2 | 174.7 | 0.97 | 0.5 % |
| `lattice_sample_gaussian` | 5.0 | 8.1 | 0.62 | - | - | - | 0.2 % |
| `lattice_implicit_rejection` | 373.0 | 611.2 | 0.61 | 372.9 | 15.4 | 24.17 | 0.8 % |

## mldsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `mldsa_montgomery_reduce` | 2.4 | - | - | - | - | - | 0.0 % |
| `mldsa_reduce` | 1.9 | - | - | - | - | - | 0.0 % |
| `mldsa_freeze` \* | 2.3 | 2.7 | 0.86 | - | - | - | 0.0 % |
| `mldsa_center` \* | 2.3 | 2.8 | 0.82 | - | - | - | 0.0 % |
| `mldsa_ntt` | 2121.1 | - | - | 2116.8 | - | - | 0.3 % |
| `mldsa_inverse_ntt` | 2402.3 | - | - | 2412.2 | - | - | 0.2 % |
| `mldsa_pointwise_multiply` | 304.7 | - | - | 305.0 | - | - | 0.3 % |
| `mldsa_power2round` | 1.8 | 2.7 | 0.66 | - | - | - | 1.1 % |
| `mldsa_decompose` | 7.3 | 17.2 | 0.43 | - | - | - | 0.1 % |
| `mldsa_make_hint` | 9.6 | 30.1 | 0.32 | - | - | - | 0.2 % |
| `mldsa_check_norm` | 40.0 | 206.7 | 0.19 | 40.0 | 3.1 | 12.93 | 0.3 % |
| `mldsa_mod_5` \* | 1.9 | 1.9 | 1.00 | - | - | - | 1.0 % |
| `mldsa_coefficient_from_half_byte` \* | 6.2 | 6.2 | 1.00 | - | - | - | 6.3 % |
| `mldsa_sample_in_ball` | 25.1 k | 1165.8 | 21.53 | 25.1 k | 1167.5 | 21.54 | 0.3 % |
| `mldsa_keygen_internal` | 310.7 k | 311.9 k | 1.00 | 309.4 k | 309.9 k | 1.00 | 0.5 % |
| `mldsa_sign_internal` | 546.7 k | 504.8 k | 1.08 | 687.6 k | 511.7 k | 1.34 | 0.9 % |
| `mldsa_sign` | 1.39 M | 1.11 M | 1.26 | 1.25 M | 419.3 k | 2.99 | 0.6 % |

## mlkem

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `mlkem_byte_encode` | 1000.2 | - | - | 1001.5 | - | - | 0.2 % |
| `mlkem_byte_decode` | 744.9 | - | - | 744.8 | - | - | 0.9 % |
| `mlkem_sample_noise` | 1230.0 | - | - | 1235.5 | - | - | 0.3 % |
| `mlkem_pke_keygen` | 78.6 k | - | - | 78.6 k | - | - | 0.4 % |
| `mlkem_pke_encrypt` | 84.4 k | - | - | 84.4 k | - | - | 0.3 % |
| `mlkem_pke_decrypt` | 18.1 k | - | - | 18.2 k | - | - | 0.4 % |
| `mlkem_keygen_internal` | 87.0 k | 86.9 k | 1.00 | 87.7 k | 88.1 k | 1.00 | 0.4 % |
| `mlkem_encaps_internal` | 93.8 k | 92.9 k | 1.01 | 93.8 k | 93.0 k | 1.01 | 0.6 % |
| `mlkem_decaps_internal` | 121.9 k | 112.2 k | 1.09 | 121.8 k | 119.7 k | 1.02 | 0.6 % |
| `mlkem_decaps_internal__invalid_ciphertext` | 121.7 k | 120.2 k | 1.01 | 121.8 k | 119.7 k | 1.02 | 0.4 % |

## polynomial_ring

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `polynomial_ring_montgomery_reduce` \* | 1.9 | 2.7 | 0.71 | - | - | - | 3.0 % |
| `polynomial_ring_barrett_reduce` | 1.9 | 3.1 | 0.62 | - | - | - | 5.2 % |
| `polynomial_ring_to_positive` \* | 1.9 | 1.9 | 1.00 | - | - | - | 0.0 % |
| `polynomial_ring_coefficient_mul` \* | 2.3 | 3.5 | 0.67 | - | - | - | 0.4 % |
| `polynomial_ring_add` | 124.4 | - | - | 124.1 | - | - | 1.1 % |
| `polynomial_ring_sub` | 121.5 | - | - | 121.6 | - | - | 0.3 % |
| `polynomial_ring_reduce` | 54.4 | - | - | 54.4 | - | - | 0.0 % |
| `polynomial_ring_to_canonical` | 82.0 | - | - | 82.8 | - | - | 3.6 % |
| `polynomial_ring_ntt` | 1031.6 | - | - | 1029.9 | - | - | 0.3 % |
| `polynomial_ring_inverse_ntt` | 1572.0 | - | - | 1572.4 | - | - | 0.7 % |
| `polynomial_ring_mul_ntt_domain` | 855.3 | - | - | 855.2 | - | - | 0.3 % |
| `polynomial_ring_mul` | 4541.5 | - | - | 4577.7 | - | - | 0.1 % |
| `polynomial_ring_are_equal` | 14.3 | 158.4 | 0.09 | 14.3 | 3.3 | 4.35 | 5.7 % |
| `polynomial_ring_mul_schoolbook` | 88.5 k | 485.5 | 182.27 | 88.5 k | 141.4 k | 0.63 | 1.6 % |
| `polynomial_ring_cyclic_mul` \* | 81.8 | 89.3 | 0.92 | - | - | - | 0.8 % |
| `polynomial_ring_cyclic_mul_sparse_not_constant_time` | - | 12.0 | - | - | 12.0 | - | 0.0 % |

## prime_field

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `prime_field_add_words` | 5.8 | - | - | 6.0 | - | - | 0.0 % |
| `prime_field_sub_words` | 6.2 | - | - | 6.2 | - | - | 0.3 % |
| `prime_field_from_bytes` | 4.2 | - | - | 4.2 | - | - | 0.2 % |
| `prime_field_to_bytes` | 13.5 | - | - | 13.5 | - | - | 0.3 % |
| `prime_field_conditional_copy` | 6.9 | 2.7 | 2.57 | 6.9 | 2.7 | 2.57 | 0.0 % |
| `prime_field_conditional_swap` | 8.5 | 5.3 | 1.59 | 8.5 | 5.3 | 1.59 | 0.0 % |
| `prime_field_is_zero` | 2.7 | 6.7 | 0.40 | 2.7 | 2.8 | 0.96 | 8.8 % |
| `prime_field_are_equal` | 2.7 | 5.0 | 0.54 | 2.7 | 3.1 | 0.87 | 8.8 % |
| `prime_field_is_less_than_not_constant_time` | - | 8.1 | - | - | 3.1 | - | 1.8 % |
| `prime_field_p256_add` | 16.6 | 9.3 | 1.79 | 16.6 | 9.3 | 1.80 | 0.2 % |
| `prime_field_p256_sub` | 15.6 | 8.5 | 1.83 | 15.6 | 12.0 | 1.29 | 0.4 % |
| `prime_field_p256_montgomery_mul` | 98.4 | 92.4 | 1.06 | 96.2 | 90.9 | 1.06 | 0.2 % |
| `prime_field_p256_mul` | 193.6 | 179.9 | 1.08 | 197.2 | 180.2 | 1.09 | 1.7 % |
| `prime_field_p256_to_montgomery` | 96.1 | - | - | 96.1 | - | - | 0.1 % |
| `prime_field_p256_from_montgomery` | 99.7 | - | - | 99.7 | - | - | 0.1 % |
| `prime_field_p256_inv` | 37.7 k | - | - | 37.1 k | - | - | 0.2 % |
| `prime_field_25519_add` | 13.0 | 7.3 | 1.77 | 13.0 | 7.3 | 1.77 | 0.2 % |
| `prime_field_25519_sub` | 14.6 | 7.5 | 1.94 | 14.2 | 7.7 | 1.85 | 0.6 % |
| `prime_field_25519_mul` | 67.5 | 59.9 | 1.13 | 67.5 | 64.5 | 1.05 | 0.5 % |
| `prime_field_25519_reduce` | 18.8 | 6.2 | 3.04 | 18.8 | 8.9 | 2.11 | 1.3 % |
| `prime_field_25519_inv` | 35.1 k | - | - | 35.1 k | - | - | 0.3 % |
| `prime_field_25519_pow` | 37.4 k | 17.7 k | 2.11 | 37.3 k | 27.5 k | 1.36 | 0.5 % |
| `prime_field_gcd` | 17.3 k | 17.0 | 1021.64 | 17.3 k | 4073.7 | 4.26 | 0.3 % |
| `prime_field_divsteps_inv` | 49.2 k | 14.3 | 3439.74 | 49.2 k | 20.3 k | 2.43 | 0.3 % |
| `prime_field_jump_divsteps_inv` | 8638.9 | 15.0 | 574.40 | 8640.0 | 20.6 k | 0.42 | 0.5 % |
| `prime_field_p256_divsteps_inv` | 8641.6 | 15.0 | 574.57 | 8641.6 | 20.5 k | 0.42 | 0.5 % |
| `prime_field_25519_divsteps_inv` | 8654.5 | 19.7 | 439.99 | 8659.4 | 20.2 k | 0.43 | 0.3 % |
| `prime_field_x25519` | 245.8 k | 223.1 k | 1.10 | 244.7 k | 223.7 k | 1.09 | 0.4 % |

## sha3

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sha3_keccak_f1600` | 661.8 | - | - | 662.0 | - | - | 0.5 % |
| `sha3_256` | 845.9 | - | - | 846.0 | - | - | 0.2 % |
| `sha3_384` | 869.8 | - | - | 869.8 | - | - | 0.2 % |
| `sha3_512` | 894.0 | - | - | 894.0 | - | - | 0.2 % |
| `sha3_shake128` | 893.7 | - | - | 893.7 | - | - | 0.3 % |
| `sha3_shake256` | 894.5 | - | - | 894.2 | - | - | 0.2 % |

## slhdsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `slhdsa_prf` | 941.9 | - | - | 942.3 | - | - | 1.1 % |
| `slhdsa_f` | 938.6 | - | - | 938.7 | - | - | 0.1 % |
| `slhdsa_h` | 981.4 | - | - | 982.2 | - | - | 0.5 % |
| `slhdsa_t` | 4659.2 | - | - | 4658.7 | - | - | 0.6 % |
| `slhdsa_base_2b` | 73.3 | - | - | 73.3 | - | - | 0.1 % |
| `slhdsa_base_2b_reference` | 312.3 | - | - | 312.3 | - | - | 0.1 % |
| `slhdsa_wots_message_to_digits` | 88.3 | - | - | 88.3 | - | - | 0.5 % |
| `slhdsa_chain` | 13.9 k | - | - | 13.9 k | - | - | 0.3 % |
| `slhdsa_wots_pk_gen` | 522.0 k | - | - | 522.0 k | - | - | 0.4 % |
| `slhdsa_wots_sign` | 268.3 k | - | - | 268.3 k | - | - | 0.4 % |
| `slhdsa_xmss_node` | 4.19 M | - | - | 4.19 M | - | - | 0.9 % |
| `slhdsa_xmss_sign` | 3.93 M | - | - | 3.93 M | - | - | 0.8 % |
| `slhdsa_fors_sk_gen` | 938.1 | - | - | 938.1 | - | - | 0.2 % |
| `slhdsa_fors_node` | 10.4 k | - | - | 10.4 k | - | - | 0.1 % |
| `slhdsa_fors_sign` | 5.74 M | - | - | 5.74 M | - | - | 0.7 % |
| `slhdsa_keygen_internal` | 4.19 M | - | - | 4.19 M | - | - | 0.9 % |
| `slhdsa_ht_sign` | 92.04 M | - | - | 92.09 M | - | - | 0.5 % |
| `slhdsa_sign_internal` | 102.21 M | - | - | 102.21 M | - | - | 0.3 % |
| `slhdsa_sign` | 102.30 M | - | - | 102.20 M | - | - | 1.1 % |

## utils

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `constant_time_memcmp` | 15.6 | 28.1 | 0.55 | 15.7 | 3.5 | 4.52 | 0.9 % |
| `utils_value_barrier_uint32_t` | 1.5 | - | - | - | - | - | 16.2 % |
| `utils_mask_uint32_t` \* | 1.9 | 1.9 | 1.00 | - | - | - | 0.5 % |
| `utils_select_uint32_t` \* | 1.9 | 1.9 | 1.00 | - | - | - | 0.0 % |
| `utils_is_zero_uint16_t` \* | 5.8 | 1.9 | 2.99 | - | - | - | 1.0 % |
| `utils_is_zero_uint32_t` \* | 1.9 | 1.9 | 1.00 | - | - | - | 4.1 % |
| `utils_are_equal_uint32_t` \* | 1.9 | 2.3 | 0.84 | - | - | - | 0.0 % |
| `utils_is_less_than_uint32_t` \* | 1.9 | 2.3 | 0.84 | - | - | - | 0.0 % |
| `utils_is_greater_than_uint8_t` \* | 1.9 | 2.3 | 0.84 | - | - | - | 20.4 % |
| `utils_is_greater_than_uint16_t` \* | 1.9 | 2.3 | 0.84 | - | - | - | 0.0 % |
| `utils_constant_time_conditional_assignment` \* | 1.9 | 1.9 | 1.00 | - | - | - | 1.0 % |
| `utils_conditional_copy` | 7.7 | 4.2 | 1.82 | 8.1 | 4.2 | 1.91 | 6.4 % |
| `utils_conditional_swap` | 6.6 | 4.6 | 1.42 | 7.3 | 4.6 | 1.58 | 13.4 % |
| `utils_lookup_uint8_t` | 60.2 | 1.8 | 33.61 | 60.2 | 1.8 | 33.61 | 2.2 % |
| `utils_secure_zero` | 13.1 | - | - | 13.1 | - | - | 2.3 % |
| `utils_zero_not_secure` | 7.7 | - | - | 6.9 | - | - | 12.4 % |

\* the variable-time source of this pair is translated by the compiler without a leak in the tested build (see the chapter on verification of the book).

440 implementations, 166 pairs.
