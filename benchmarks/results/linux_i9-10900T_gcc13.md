# Benchmark results

```
Machine: Lenovo ThinkStation 30DF, Intel(R) Core(TM) i9-10900T CPU @ 1.90GHz (10 cores, hyper-threading disabled in the firmware), 32 GB
System:  Ubuntu 24.04 LTS, Linux 6.8.0-149-generic, gcc 13.3.0, glibc 2.39
Build:   commit f1242f4 plus the module symmetric (working tree of 2026-12-15), cmake Release (-O3 -DNDEBUG), run on 2026-12-15
Run:     BENCH_CPU=3 BENCH_SAMPLE_US=1000 taskset -c 3 setarch -R ./main/ct-alg-executable benchmark-all
Details: benchmarks/BENCHMARK_MACHINE.md
# Measurement environment
#   running on logical CPU       3 (pinned)
#   frequency governor           performance
#   current frequency (kHz)      800000
#   base frequency (kHz)         1900000
#   turbo                        off
#   SMT (hyper-threading)        on
#   thread siblings of this CPU  3
#   isolated CPUs (isolcpus)     3-9
#   perf_event_paranoid          0
#   cycle counter                PMU (perf_event), this thread, user mode only
#   wall clock                   CLOCK_MONOTONIC_RAW
#   protocol                     301 samples, each of about 1000 microseconds, after a warm-up
#   reported                     5th percentile (p5) and median of the samples
#   cost of one measurement      2805 ns, 111 cycles (amortised over the calls of a sample)
```

5th percentile of the samples, in cycles per call.

- **CT** is the constant-time implementation, **VT** its variable-time counterpart (`..._not_constant_time`).
- Each one is measured on two sets of inputs: **test** (the inputs of the constant-time tests: secret arrays set to zero, or the valid keys and ciphertexts of the wrappers) and **random** (secret arrays filled with pseudo-random bytes, which are not always meaningful inputs: a random byte string is not a valid key).
- **CT/VT** is the cost of constant time on that input: above 1 the constant-time version is slower.
- A constant-time function takes the same time on both inputs; a variable-time one does not, and its ratio is a property of the input as much as of the code.
- **spread** is the largest interquartile range of the four measurements, relative to the median: above a few percent, the measurement was disturbed.

## bike

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `bike_polynomial_from_bytes` | 6328.2 | - | - | 6328.4 | - | - | 0.1 % |
| `bike_polynomial_to_bytes` | 5045.1 | - | - | 5043.6 | - | - | 0.0 % |
| `bike_polynomial_add` | 177.2 | - | - | 176.5 | - | - | 0.2 % |
| `bike_word_multiply` | 408.1 | 224.1 | 1.82 | - | - | - | 0.0 % |
| `bike_polynomial_multiply` | 2.83 M | 34.4 k | 82.40 | 2.83 M | 5.91 M | 0.48 | 0.0 % |
| `bike_polynomial_k_square` | 86.0 k | - | - | 86.0 k | - | - | 0.0 % |
| `bike_polynomial_invert` | 47.02 M | 7072.0 | 6648.75 | 47.02 M | 10.43 M | 4.51 | 0.0 % |
| `bike_polynomial_weight` | 711.6 | 614.9 | 1.16 | 711.6 | 16.9 k | 0.04 | 0.2 % |
| `bike_sample_indices` | 27.8 k | 18.7 k | 1.49 | 27.8 k | 18.7 k | 1.49 | 0.2 % |
| `bike_polynomial_set_bits` | 30.8 k | 822.4 | 37.40 | 30.8 k | 683.0 | 45.07 | 1.1 % |
| `bike_hash_h` | 565.4 k | 35.6 k | 15.90 | 565.4 k | 35.7 k | 15.83 | 10.5 % |
| `bike_hash_l` | 140.5 k | - | - | 140.5 k | - | - | 0.0 % |
| `bike_hash_k` | 67.4 k | - | - | 67.4 k | - | - | 0.0 % |
| `bike_decoder_threshold` \* | 13.0 | 7.0 | 1.86 | - | - | - | 9.5 % |
| `bike_decoder_counters_at_least` | 888.0 k | 5.76 M | 0.15 | 888.2 k | 5.77 M | 0.15 | 0.8 % |
| `bike_decode` | 108.83 M | 90.59 M | 1.20 | 108.83 M | 90.56 M | 1.20 | 0.0 % |
| `bike_keygen` | 50.20 M | 25.81 M | 1.94 | 50.20 M | 25.72 M | 1.95 | 0.0 % |
| `bike_encapsulate` | 3.62 M | 354.0 k | 10.23 | 3.62 M | 348.6 k | 10.39 | 0.1 % |
| `bike_decapsulate` | 165.42 M | 122.38 M | 1.35 | 165.40 M | 99.99 M | 1.65 | 0.0 % |

## binary_field

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `binary_field_is_zero` | 16.0 | 6.0 | 2.67 | 16.0 | 8.0 | 2.00 | 0.1 % |
| `binary_field_are_equal` | 18.1 | 7.0 | 2.58 | 18.1 | 5.0 | 3.62 | 0.0 % |
| `binary_field_set_mask` | 5.0 | - | - | - | - | - | 0.0 % |
| `binary_field_compute_mask` | 8.0 | - | - | 8.0 | - | - | 0.0 % |
| `binary_field_compute_mask_inverse` | 8.6 | - | - | 8.1 | - | - | 2.2 % |
| `binary_field_ith_coefficient` | 7.0 | - | - | 7.0 | - | - | 0.2 % |
| `binary_field_conditional_assignment` | 21.9 | 9.0 | 2.43 | 21.9 | 9.0 | 2.43 | 16.6 % |
| `binary_field_and` | 21.0 | - | - | 21.1 | - | - | 0.9 % |
| `binary_field_add` | 21.2 | - | - | 21.0 | - | - | 0.6 % |
| `binary_field_carryless_multiplication_schoolbook` \* | 246.1 | 78.8 | 3.12 | 244.8 | 78.8 | 3.11 | 0.5 % |
| `binary_field_carryless_multiplication_karatsuba` | 178.1 | - | - | 178.1 | - | - | 0.0 % |
| `binary_field_red` | 11.0 | 124.0 | 0.09 | 11.0 | 104.0 | 0.11 | 0.0 % |
| `binary_field_mul` | 189.2 | 183.1 | 1.03 | 189.1 | 182.6 | 1.04 | 1.4 % |
| `binary_field_mul_generator` | 189.3 | - | - | 189.1 | - | - | 0.1 % |
| `binary_field_carryless_squaring` | 15.8 | 9.0 | 1.75 | 16.4 | 9.0 | 1.81 | 0.0 % |
| `binary_field_sqr` | 20.1 | 90.4 | 0.22 | 20.1 | 98.7 | 0.20 | 0.0 % |
| `binary_field_square_multiply` | 4885.5 | 3041.8 | 1.61 | 4885.6 | 3041.9 | 1.61 | 0.0 % |
| `binary_field_ac_inv` | 1587.3 | - | - | 1595.8 | - | - | 0.3 % |
| `binary_field_exponentiation_inv` | 4883.8 | - | - | 4883.4 | - | - | 0.0 % |
| `binary_field_exponentiation_inv_not_constant_time` | 4510.9 | - | - | 4510.9 | - | - | 0.1 % |
| `binary_field_gcd_inv` | 667.6 | 18.0 | 37.09 | 667.7 | 884.6 | 0.75 | 8.2 % |
| `binary_field_deg` | 94.7 | 70.1 | 1.35 | 94.7 | 11.0 | 8.61 | 0.0 % |

## binary_vector_space

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `binary_vector_space_to_row_echelon_form` | 4444.9 | 383.8 | 11.58 | 4445.4 | 150.3 | 29.58 | 0.4 % |
| `binary_vector_space_to_reduced_row_echelon_form` | 4528.4 | 383.8 | 11.80 | 4528.3 | 215.1 | 21.06 | 0.2 % |
| `binary_vector_space_to_systematic_form` | 1565.6 | 66.7 | 23.47 | 1565.5 | 83.5 | 18.76 | 0.1 % |
| `binary_vector_space_rank` | 4503.6 | 374.9 | 12.01 | 4505.1 | 122.0 | 36.91 | 0.1 % |
| `binary_vector_space_to_row_echelon_form_uint8_t` | 1676.3 | - | - | 1627.5 | - | - | 0.2 % |
| `binary_vector_space_to_reduced_row_echelon_form_uint8_t` | 1739.3 | - | - | 1739.8 | - | - | 0.1 % |
| `binary_vector_space_to_systematic_form_uint8_t` | 188.2 | - | - | 188.2 | - | - | 0.1 % |
| `binary_vector_space_has_row_echelon_form_not_constant_time` | - | 249.1 | - | - | 42.0 | - | 0.0 % |
| `binary_vector_space_has_reduced_row_echelon_form_not_constant_time` | - | 647.0 | - | - | 30.0 | - | 0.0 % |
| `binary_vector_space_is_systematic_not_constant_time` | - | 27.3 | - | - | 27.3 | - | 0.0 % |
| `binary_vector_space_matrix_mul` | 716.7 | 309.1 | 2.32 | 719.1 | 386.1 | 1.86 | 0.1 % |
| `binary_vector_space_zassenhaus` | 4621.2 | 465.7 | 9.92 | 4624.2 | 247.1 | 18.71 | 1.3 % |
| `binary_vector_space_fixed_weight_support` | 229.4 | 89.0 | 2.58 | 230.2 | 106.2 | 2.17 | 0.5 % |
| `binary_vector_space_fixed_weight_support_by_rejection_not_constant_time` | - | 270.1 | - | - | 134.1 | - | 8.5 % |
| `binary_vector_space_support_to_vector` | 672.2 | 276.3 | 2.43 | 672.8 | 274.5 | 2.45 | 0.3 % |
| `binary_vector_space_hamming_weight` | 44.0 | 24.1 | 1.83 | 44.0 | 57.2 | 0.77 | 0.0 % |

## classic_mceliece

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `classic_mceliece_gf_multiply` \* | 26.0 | 35.0 | 0.74 | - | - | - | 0.2 % |
| `classic_mceliece_gf_square` | 10.0 | - | - | - | - | - | 0.0 % |
| `classic_mceliece_gf_inverse` | 322.3 | 116.2 | 2.77 | - | - | - | 0.1 % |
| `classic_mceliece_extension_multiply` | 35.9 k | - | - | 35.9 k | - | - | 0.1 % |
| `classic_mceliece_polynomial_evaluate` | 1642.2 | - | - | 1642.2 | - | - | 0.0 % |
| `classic_mceliece_sort` | 4036.9 | 183.1 | 22.05 | 4038.1 | 183.1 | 22.06 | 1.2 % |
| `classic_mceliece_control_bits` | 131.39 M | 5.93 M | 22.17 | 131.35 M | 6.02 M | 21.82 | 0.8 % |
| `classic_mceliece_apply_control_bits` | 273.9 k | 137.0 k | 2.00 | 273.9 k | 760.2 k | 0.36 | 0.3 % |
| `classic_mceliece_support` | 290.8 k | 145.6 k | 2.00 | 290.8 k | 767.9 k | 0.38 | 0.3 % |
| `classic_mceliece_irreducible` | 4.80 M | 2.26 M | 2.12 | 4.80 M | 6.75 M | 0.71 | 0.1 % |
| `classic_mceliece_field_ordering` | 1.09 M | 25.7 k | 42.50 | 1.09 M | 6.28 M | 0.17 | 0.0 % |
| `classic_mceliece_matrix_generation` | 82.53 M | 20.52 M | 4.02 | 83.05 M | 45.86 M | 1.81 | 0.2 % |
| `classic_mceliece_fixed_weight` | 405.2 k | 4617.9 | 87.74 | 405.2 k | 2487.0 | 162.93 | 0.4 % |
| `classic_mceliece_encode` | 59.3 k | 30.2 k | 1.96 | 59.3 k | 5.54 M | 0.01 | 0.6 % |
| `classic_mceliece_berlekamp_massey` | 242.3 k | 123.8 k | 1.96 | 242.3 k | 558.1 k | 0.43 | 0.3 % |
| `classic_mceliece_decode` | 35.07 M | 18.96 M | 1.85 | 35.07 M | 18.33 M | 1.91 | 0.0 % |
| `classic_mceliece_keygen` | 878.70 M | 488.47 M | 1.80 | 379.85 M | 57.79 M | 6.57 | 0.4 % |
| `classic_mceliece_encapsulate` | 483.1 k | 20.2 k | 23.88 | 483.0 k | 276.5 k | 1.75 | 0.1 % |
| `classic_mceliece_decapsulate` | 70.18 M | 37.36 M | 1.88 | 70.18 M | 36.81 M | 1.91 | 0.0 % |

## fndsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `fndsa_fpr_shift_right` \* | 54.0 | 7.0 | 7.72 | - | - | - | 5.5 % |
| `fndsa_fpr_shift_left` \* | 51.0 | 6.0 | 8.50 | - | - | - | 11.1 % |
| `fndsa_fpr_shift_right_sticky` | 67.0 | 7.0 | 9.58 | - | - | - | 0.0 % |
| `fndsa_fpr_normalize` | 66.8 | 10.0 | 6.68 | - | - | - | 0.0 % |
| `fndsa_fpr_of` | 72.4 | 10.5 | 6.89 | - | - | - | 0.0 % |
| `fndsa_fpr_scaled` | 75.1 | 10.4 | 7.18 | - | - | - | 0.0 % |
| `fndsa_fpr_rint` | 119.1 | 6.0 | 19.86 | - | - | - | 0.2 % |
| `fndsa_fpr_floor` | 63.0 | 4.5 | 14.00 | - | - | - | 3.1 % |
| `fndsa_fpr_trunc` | 68.5 | 8.0 | 8.56 | - | - | - | 5.1 % |
| `fndsa_fpr_neg` | 5.0 | - | - | - | - | - | 0.0 % |
| `fndsa_fpr_half` | 4.1 | 6.0 | 0.68 | - | - | - | 0.0 % |
| `fndsa_fpr_double` | 4.0 | 5.0 | 0.80 | - | - | - | 0.0 % |
| `fndsa_fpr_add` | 156.1 | 25.0 | 6.24 | - | - | - | 0.0 % |
| `fndsa_fpr_sub` | 156.1 | 26.0 | 6.00 | - | - | - | 0.0 % |
| `fndsa_fpr_mul` | 35.1 | 19.0 | 1.85 | - | - | - | 0.0 % |
| `fndsa_fpr_sqr` | 36.0 | 13.0 | 2.77 | - | - | - | 0.0 % |
| `fndsa_fpr_div` | 357.0 | 116.0 | 3.08 | - | - | - | 0.1 % |
| `fndsa_fpr_sqrt` | 406.0 | 220.1 | 1.84 | - | - | - | 0.0 % |
| `fndsa_fpr_is_less_than` | 8.0 | 6.0 | 1.33 | - | - | - | 0.0 % |
| `fndsa_fft` | 13.3 k | - | - | 13.3 k | - | - | 0.1 % |
| `fndsa_inverse_fft` | 14.0 k | - | - | 14.0 k | - | - | 0.0 % |
| `fndsa_fft_neg` | 88.0 | - | - | 88.0 | - | - | 0.0 % |
| `fndsa_fft_adjoint` | 43.8 | - | - | 44.0 | - | - | 0.8 % |
| `fndsa_fft_add` | 2568.6 | - | - | 2567.2 | - | - | 0.0 % |
| `fndsa_fft_sub` | 2561.1 | - | - | 2563.8 | - | - | 5.6 % |
| `fndsa_fft_mul` | 3707.5 | - | - | 3707.6 | - | - | 0.0 % |
| `fndsa_fft_mul_adjoint` | 3723.9 | - | - | 3723.3 | - | - | 0.0 % |
| `fndsa_fft_div_self_adjoint` | 3418.4 | - | - | 3417.7 | - | - | 0.0 % |
| `fndsa_fft_mul_constant` | 630.6 | - | - | 631.1 | - | - | 0.0 % |
| `fndsa_fft_ldl` | 6566.8 | - | - | 6565.5 | - | - | 0.0 % |
| `fndsa_fft_split` | 4449.2 | - | - | 4447.3 | - | - | 0.1 % |
| `fndsa_fft_merge` | 4382.6 | - | - | 4381.7 | - | - | 0.0 % |
| `fndsa_mod_q_reduce` \* | 11.0 | 8.0 | 1.38 | - | - | - | 0.0 % |
| `fndsa_mod_q_add` \* | 30.4 | 23.4 | 1.30 | - | - | - | 0.0 % |
| `fndsa_mod_q_sub` \* | 29.9 | 23.2 | 1.29 | - | - | - | 0.4 % |
| `fndsa_mod_q_mul` \* | 33.7 | 25.3 | 1.33 | - | - | - | 0.0 % |
| `fndsa_mod_q_inverse` | 514.1 | 159.7 | 3.22 | - | - | - | 0.0 % |
| `fndsa_mod_q_center` \* | 20.0 | 15.0 | 1.33 | - | - | - | 0.0 % |
| `fndsa_ntt` | 58.5 k | - | - | 58.6 k | - | - | 0.0 % |
| `fndsa_inverse_ntt` | 58.4 k | - | - | 58.4 k | - | - | 0.0 % |
| `fndsa_decode_secret_key` | 13.7 k | 5.0 | 2744.21 | 13.7 k | 5.0 | 2739.84 | 0.1 % |
| `fndsa_encode_secret_key` | 11.7 k | 5358.2 | 2.18 | 11.7 k | 14.5 | 804.04 | 0.1 % |
| `fndsa_complete_secret_key` | 506.7 k | 161.9 k | 3.13 | 506.2 k | 325.7 k | 1.55 | 0.2 % |
| `fndsa_sampler_init` | 229.0 | - | - | 228.8 | - | - | 0.1 % |
| `fndsa_sampler_init_with_random_bytes` | 44.0 | - | - | 46.7 | - | - | 9.1 % |
| `fndsa_sampler_base` | 104.8 | 125.8 | 0.83 | 104.8 | 75.5 | 1.39 | 1.6 % |
| `fndsa_sampler_bernoulli_exp` | 1147.4 | 754.2 | 1.52 | 1145.6 | 706.7 | 1.62 | 0.3 % |
| `fndsa_sampler_z` | 2237.3 | 1269.0 | 1.76 | 5205.0 | 945.8 | 5.50 | 0.3 % |
| `fndsa_round_and_check_norm` | 125.2 k | 6180.1 | 20.26 | 125.2 k | 17.0 | 7364.96 | 0.1 % |
| `fndsa_sign` | 26.43 M | 24.26 M | 1.09 | 26.55 M | 24.22 M | 1.10 | 0.0 % |
| `fndsa_sign_with_sampler` | 26.43 M | 24.26 M | 1.09 | 26.42 M | 24.21 M | 1.09 | 0.4 % |
| `fndsa_solve_ntru_not_constant_time` | - | 212.03 M | - | - | 212.01 M | - | 0.1 % |
| `fndsa_keygen_not_constant_time` | - | 416.51 M | - | - | 420.44 M | - | 0.0 % |

## hqc

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `hqc_gf256_multiply` | 71.5 | 5.0 | 14.30 | - | - | - | 0.0 % |
| `hqc_gf256_inverse` | 676.2 | 5.0 | 135.24 | - | - | - | 1.3 % |
| `hqc_carryless_multiply_word` | 648.1 | 224.1 | 2.89 | - | - | - | 0.0 % |
| `hqc_vector_add` | 239.5 | - | - | 240.5 | - | - | 0.1 % |
| `hqc_vector_multiply` | 12.42 M | 53.8 k | 231.00 | 12.42 M | 12.03 M | 1.03 | 0.0 % |
| `hqc_vector_from_bytes` | 9093.8 | - | - | 9094.8 | - | - | 0.1 % |
| `hqc_vector_to_bytes` | 7216.6 | - | - | 7217.0 | - | - | 0.0 % |
| `hqc_reduce_modulo_n` \* | 15.0 | 4.0 | 3.75 | - | - | - | 0.0 % |
| `hqc_vector_from_support` | 202.0 k | 557.5 | 362.31 | 202.0 k | 422.1 | 478.64 | 1.4 % |
| `hqc_sample_fixed_weight_with_rejection` | 144.4 k | 6296.9 | 22.94 | 144.4 k | 6305.4 | 22.90 | 1.0 % |
| `hqc_sample_fixed_weight` | 123.5 k | 10.4 k | 11.89 | 123.5 k | 10.4 k | 11.90 | 1.0 % |
| `hqc_reed_solomon_encode` | 33.5 k | 288.4 | 116.26 | 33.6 k | 1653.4 | 20.30 | 0.1 % |
| `hqc_reed_solomon_syndromes` | 83.3 k | 1843.5 | 45.21 | 83.4 k | 15.0 k | 5.55 | 0.1 % |
| `hqc_reed_solomon_error_locator` | 67.9 k | 684.7 | 99.22 | 67.9 k | 2786.8 | 24.38 | 0.1 % |
| `hqc_reed_solomon_decode` | 210.4 k | 2943.8 | 71.47 | 210.3 k | 23.5 k | 8.94 | 1.3 % |
| `hqc_reed_muller_encode` | 2007.0 | 558.1 | 3.60 | 2006.0 | 552.5 | 3.63 | 0.0 % |
| `hqc_reed_muller_decode` | 198.3 k | 132.7 k | 1.49 | 198.3 k | 139.3 k | 1.42 | 2.4 % |
| `hqc_code_encode` | 35.6 k | 851.1 | 41.81 | 35.6 k | 2225.7 | 15.98 | 0.1 % |
| `hqc_code_decode` | 408.8 k | 136.6 k | 2.99 | 408.8 k | 160.3 k | 2.55 | 0.2 % |
| `hqc_pke_keygen` | 13.06 M | 268.4 k | 48.65 | 13.06 M | 270.3 k | 48.30 | 0.0 % |
| `hqc_pke_encrypt` | 25.66 M | 467.7 k | 54.87 | 25.66 M | 464.8 k | 55.21 | 0.1 % |
| `hqc_pke_decrypt` | 13.11 M | 344.1 k | 38.11 | 13.12 M | 343.9 k | 38.15 | 0.0 % |
| `hqc_kem_keygen` | 13.05 M | 274.7 k | 47.51 | 13.05 M | 273.5 k | 47.72 | 0.0 % |
| `hqc_kem_encapsulate` | 25.74 M | 563.4 k | 45.69 | 25.74 M | 560.5 k | 45.92 | 0.1 % |
| `hqc_kem_decapsulate` | 142.92 M | 41.31 M | 3.46 | 142.95 M | 41.32 M | 3.46 | 0.1 % |

## lattice

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `lattice_compress` \* | 14.4 | 15.6 | 0.92 | - | - | - | 0.1 % |
| `lattice_decompress` | 6.0 | - | - | - | - | - | 0.0 % |
| `lattice_message_to_polynomial` \* | 1484.8 | 322.9 | 4.60 | 1485.1 | 322.9 | 4.60 | 0.7 % |
| `lattice_polynomial_to_message` \* | 1086.0 | 1080.0 | 1.01 | 1086.0 | 1080.0 | 1.01 | 0.0 % |
| `lattice_sample_centered_binomial` | 495.3 | 428.5 | 1.16 | 495.3 | 426.8 | 1.16 | 0.9 % |
| `lattice_sample_centered_binomial_eta3` | 772.3 | 589.6 | 1.31 | 772.3 | 589.6 | 1.31 | 0.0 % |
| `lattice_sample_gaussian` | 10.0 | 15.0 | 0.67 | - | - | - | 0.0 % |
| `lattice_implicit_rejection` | 1580.7 | 1467.5 | 1.08 | 1580.8 | 13.0 | 121.60 | 1.4 % |

## mldsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `mldsa_montgomery_reduce` | 5.0 | - | - | - | - | - | 0.0 % |
| `mldsa_reduce` | 5.0 | - | - | - | - | - | 0.0 % |
| `mldsa_freeze` \* | 6.0 | 6.0 | 1.00 | - | - | - | 0.0 % |
| `mldsa_center` \* | 6.0 | 6.0 | 1.00 | - | - | - | 0.0 % |
| `mldsa_ntt` | 6994.9 | - | - | 7005.7 | - | - | 0.3 % |
| `mldsa_inverse_ntt` | 8399.3 | - | - | 8409.5 | - | - | 0.1 % |
| `mldsa_pointwise_multiply` | 1197.9 | - | - | 1189.5 | - | - | 1.0 % |
| `mldsa_power2round` | 6.0 | 7.0 | 0.86 | - | - | - | 0.0 % |
| `mldsa_decompose` | 18.0 | 40.0 | 0.45 | - | - | - | 0.0 % |
| `mldsa_make_hint` | 25.0 | 77.0 | 0.32 | - | - | - | 0.0 % |
| `mldsa_check_norm` | 198.1 | 539.1 | 0.37 | 198.1 | 8.0 | 24.76 | 0.0 % |
| `mldsa_mod_5` \* | 5.0 | 6.0 | 0.83 | - | - | - | 0.0 % |
| `mldsa_coefficient_from_half_byte` \* | 14.0 | 15.0 | 0.93 | - | - | - | 7.0 % |
| `mldsa_sample_in_ball` | 72.4 k | 4813.3 | 15.05 | 72.5 k | 4846.3 | 14.97 | 0.4 % |
| `mldsa_keygen_internal` | 1.21 M | 1.22 M | 0.99 | 1.21 M | 1.22 M | 0.99 | 0.1 % |
| `mldsa_sign_internal` | 2.20 M | 2.02 M | 1.09 | 2.77 M | 2.05 M | 1.36 | 0.1 % |
| `mldsa_sign` | 5.65 M | 4.53 M | 1.25 | 5.07 M | 1.67 M | 3.04 | 0.1 % |

## mlkem

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `mlkem_byte_encode` | 1551.5 | - | - | 1550.4 | - | - | 0.1 % |
| `mlkem_byte_decode` | 1800.4 | - | - | 1800.4 | - | - | 0.0 % |
| `mlkem_sample_noise` | 5196.3 | - | - | 5195.4 | - | - | 0.3 % |
| `mlkem_pke_keygen` | 252.3 k | - | - | 252.6 k | - | - | 0.1 % |
| `mlkem_pke_encrypt` | 274.3 k | - | - | 274.3 k | - | - | 0.1 % |
| `mlkem_pke_decrypt` | 47.3 k | - | - | 47.3 k | - | - | 0.1 % |
| `mlkem_keygen_internal` | 291.9 k | 293.1 k | 1.00 | 293.7 k | 294.8 k | 1.00 | 0.1 % |
| `mlkem_encaps_internal` | 318.5 k | 317.4 k | 1.00 | 318.3 k | 317.6 k | 1.00 | 0.1 % |
| `mlkem_decaps_internal` | 411.2 k | 368.9 k | 1.11 | 410.8 k | 406.0 k | 1.01 | 0.1 % |
| `mlkem_decaps_internal__invalid_ciphertext` | 410.8 k | 407.3 k | 1.01 | 411.0 k | 406.0 k | 1.01 | 0.1 % |

## polynomial_ring

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `polynomial_ring_montgomery_reduce` \* | 7.0 | 7.0 | 1.00 | - | - | - | 0.0 % |
| `polynomial_ring_barrett_reduce` | 5.0 | 6.0 | 0.83 | - | - | - | 0.0 % |
| `polynomial_ring_to_positive` \* | 5.0 | 6.0 | 0.83 | - | - | - | 0.0 % |
| `polynomial_ring_coefficient_mul` \* | 7.0 | 7.0 | 1.00 | - | - | - | 0.3 % |
| `polynomial_ring_add` | 519.4 | - | - | 518.8 | - | - | 0.2 % |
| `polynomial_ring_sub` | 518.4 | - | - | 518.2 | - | - | 0.2 % |
| `polynomial_ring_reduce` | 236.1 | - | - | 244.1 | - | - | 3.2 % |
| `polynomial_ring_to_canonical` | 279.7 | - | - | 280.0 | - | - | 0.0 % |
| `polynomial_ring_ntt` | 3558.9 | - | - | 3554.6 | - | - | 0.1 % |
| `polynomial_ring_inverse_ntt` | 5433.5 | - | - | 5432.2 | - | - | 0.1 % |
| `polynomial_ring_mul_ntt_domain` | 2498.6 | - | - | 2498.4 | - | - | 0.0 % |
| `polynomial_ring_mul` | 15.6 k | - | - | 15.5 k | - | - | 0.2 % |
| `polynomial_ring_are_equal` | 87.7 | 546.7 | 0.16 | 87.9 | 7.0 | 12.56 | 0.6 % |
| `polynomial_ring_mul_schoolbook` | 333.1 k | 2023.2 | 164.66 | 333.1 k | 357.1 k | 0.93 | 0.1 % |
| `polynomial_ring_cyclic_mul` \* | 234.4 | 234.4 | 1.00 | - | - | - | 0.0 % |
| `polynomial_ring_cyclic_mul_sparse_not_constant_time` | - | 28.5 | - | - | 28.5 | - | 0.1 % |

## prime_field

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `prime_field_add_words` | 17.0 | - | - | 17.0 | - | - | 0.0 % |
| `prime_field_sub_words` | 17.5 | - | - | 17.5 | - | - | 0.0 % |
| `prime_field_from_bytes` | 52.0 | - | - | 52.0 | - | - | 0.0 % |
| `prime_field_to_bytes` | 44.0 | - | - | 44.0 | - | - | 0.0 % |
| `prime_field_conditional_copy` | 9.0 | 6.0 | 1.50 | 9.0 | 8.0 | 1.12 | 0.0 % |
| `prime_field_conditional_swap` | 11.0 | 7.7 | 1.43 | 11.0 | 7.7 | 1.43 | 0.2 % |
| `prime_field_is_zero` | 8.0 | 7.0 | 1.14 | 7.0 | 6.0 | 1.17 | 0.0 % |
| `prime_field_are_equal` | 8.0 | 9.0 | 0.89 | 8.0 | 6.0 | 1.33 | 0.0 % |
| `prime_field_is_less_than_not_constant_time` | - | 11.0 | - | - | 6.0 | - | 0.0 % |
| `prime_field_p256_add` | 91.0 | 21.0 | 4.33 | 91.0 | 21.0 | 4.33 | 0.3 % |
| `prime_field_p256_sub` | 94.6 | 21.0 | 4.50 | 94.0 | 29.0 | 3.24 | 0.3 % |
| `prime_field_p256_montgomery_mul` | 317.0 | 279.3 | 1.13 | 316.9 | 279.4 | 1.13 | 0.1 % |
| `prime_field_p256_mul` | 635.5 | 561.1 | 1.13 | 635.5 | 588.9 | 1.08 | 0.1 % |
| `prime_field_p256_to_montgomery` | 316.8 | - | - | 317.0 | - | - | 0.0 % |
| `prime_field_p256_from_montgomery` | 319.8 | - | - | 319.8 | - | - | 0.1 % |
| `prime_field_p256_inv` | 122.2 k | - | - | 122.2 k | - | - | 0.0 % |
| `prime_field_25519_add` | 38.0 | 22.0 | 1.73 | 38.9 | 22.0 | 1.77 | 0.1 % |
| `prime_field_25519_sub` | 39.8 | 23.0 | 1.73 | 39.9 | 23.0 | 1.73 | 0.0 % |
| `prime_field_25519_mul` | 201.1 | 172.0 | 1.17 | 201.0 | 191.0 | 1.05 | 0.0 % |
| `prime_field_25519_reduce` | 52.4 | 15.0 | 3.49 | 52.3 | 23.0 | 2.27 | 0.0 % |
| `prime_field_25519_inv` | 103.3 k | - | - | 103.3 k | - | - | 0.0 % |
| `prime_field_25519_pow` | 105.5 k | 51.9 k | 2.03 | 105.5 k | 79.2 k | 1.33 | 0.0 % |
| `prime_field_gcd` | 45.7 k | 88.0 | 519.19 | 45.7 k | 13.6 k | 3.37 | 0.0 % |
| `prime_field_divsteps_inv` | 218.2 k | 37.0 | 5894.43 | 218.1 k | 93.9 k | 2.32 | 0.0 % |
| `prime_field_jump_divsteps_inv` | 25.0 k | 37.0 | 675.29 | 25.0 k | 94.9 k | 0.26 | 0.0 % |
| `prime_field_p256_divsteps_inv` | 25.0 k | 37.0 | 675.41 | 25.0 k | 94.8 k | 0.26 | 0.0 % |
| `prime_field_25519_divsteps_inv` | 25.1 k | 77.0 | 325.56 | 25.1 k | 93.6 k | 0.27 | 0.0 % |
| `prime_field_x25519` | 715.4 k | 652.0 k | 1.10 | 715.4 k | 652.6 k | 1.10 | 0.1 % |
| `prime_field_conditional_copy_blinded` | 30.5 | - | - | 30.5 | - | - | 0.0 % |
| `prime_field_conditional_swap_blinded` | 45.8 | - | - | 45.8 | - | - | 0.0 % |
| `prime_field_x25519_blinded` | 732.7 k | - | - | 732.7 k | - | - | 0.0 % |

## sha3

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sha3_keccak_f1600` | 3702.9 | - | - | 3702.6 | - | - | 0.0 % |
| `sha3_256` | 4182.1 | - | - | 4182.1 | - | - | 0.0 % |
| `sha3_384` | 4245.6 | - | - | 4245.1 | - | - | 0.0 % |
| `sha3_512` | 4309.4 | - | - | 4311.4 | - | - | 0.0 % |
| `sha3_shake128` | 4316.4 | - | - | 4316.9 | - | - | 0.1 % |
| `sha3_shake256` | 4316.3 | - | - | 4312.8 | - | - | 0.1 % |

## slhdsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `slhdsa_prf` | 4408.7 | - | - | 4408.4 | - | - | 0.0 % |
| `slhdsa_f` | 4400.0 | - | - | 4398.7 | - | - | 0.0 % |
| `slhdsa_h` | 4490.7 | - | - | 4491.0 | - | - | 0.0 % |
| `slhdsa_t` | 21.7 k | - | - | 21.7 k | - | - | 0.0 % |
| `slhdsa_base_2b` | 190.0 | - | - | 190.1 | - | - | 0.0 % |
| `slhdsa_base_2b_reference` | 853.3 | - | - | 859.4 | - | - | 4.4 % |
| `slhdsa_wots_message_to_digits` | 87.0 | - | - | 87.0 | - | - | 1.3 % |
| `slhdsa_chain` | 65.7 k | - | - | 65.7 k | - | - | 0.0 % |
| `slhdsa_wots_pk_gen` | 2.47 M | - | - | 2.47 M | - | - | 0.0 % |
| `slhdsa_wots_sign` | 1.27 M | - | - | 1.27 M | - | - | 0.0 % |
| `slhdsa_xmss_node` | 19.83 M | - | - | 19.83 M | - | - | 0.0 % |
| `slhdsa_xmss_sign` | 18.60 M | - | - | 18.60 M | - | - | 0.0 % |
| `slhdsa_fors_sk_gen` | 4409.6 | - | - | 4414.6 | - | - | 0.1 % |
| `slhdsa_fors_node` | 48.7 k | - | - | 48.7 k | - | - | 0.3 % |
| `slhdsa_fors_sign` | 26.87 M | - | - | 26.87 M | - | - | 0.0 % |
| `slhdsa_keygen_internal` | 19.83 M | - | - | 19.83 M | - | - | 0.0 % |
| `slhdsa_ht_sign` | 434.55 M | - | - | 434.68 M | - | - | 0.0 % |
| `slhdsa_sign_internal` | 482.65 M | - | - | 482.65 M | - | - | 0.0 % |
| `slhdsa_sign` | 482.68 M | - | - | 482.56 M | - | - | 0.0 % |

## sqisign

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sqisign_fp_add` | 80.0 | 27.0 | 2.96 | 80.0 | 27.0 | 2.96 | 0.0 % |
| `sqisign_fp_sub` | 78.0 | 27.5 | 2.83 | 78.0 | 44.2 | 1.76 | 0.4 % |
| `sqisign_fp_neg` | 83.1 | 18.0 | 4.61 | 83.1 | 15.0 | 5.54 | 0.0 % |
| `sqisign_fp_mul` | 586.9 | 554.8 | 1.06 | 585.2 | 554.4 | 1.06 | 0.6 % |
| `sqisign_fp_sqr` | 587.2 | - | - | 587.7 | - | - | 0.1 % |
| `sqisign_fp_to_montgomery` | 587.0 | - | - | 587.1 | - | - | 0.3 % |
| `sqisign_fp_from_montgomery` | 591.1 | - | - | 591.3 | - | - | 0.3 % |
| `sqisign_fp_set_small` | 585.6 | - | - | - | - | - | 0.4 % |
| `sqisign_fp_encode` | 742.1 | - | - | 742.0 | - | - | 0.2 % |
| `sqisign_fp_decode` | 816.1 | - | - | 816.4 | - | - | 0.1 % |
| `sqisign_fp_is_zero` | 8.0 | 9.0 | 0.89 | 8.0 | 8.0 | 1.00 | 0.0 % |
| `sqisign_fp_are_equal` | 10.5 | 13.0 | 0.81 | 10.0 | 7.0 | 1.43 | 0.2 % |
| `sqisign_fp_conditional_copy` | 17.0 | 22.0 | 0.77 | 17.0 | 22.0 | 0.77 | 0.0 % |
| `sqisign_fp_conditional_swap` | 20.0 | 22.0 | 0.91 | 20.0 | 22.0 | 0.91 | 0.0 % |
| `sqisign_fp_exp3div4` | 195.5 k | - | - | 195.5 k | - | - | 0.0 % |
| `sqisign_fp_inv` | 197.3 k | 680.9 | 289.83 | 197.3 k | 23.6 k | 8.38 | 0.3 % |
| `sqisign_fp_is_square` | 196.7 k | 604.7 | 325.32 | 196.7 k | 11.8 k | 16.69 | 0.1 % |
| `sqisign_fp_sqrt` | 196.1 k | - | - | 196.1 k | - | - | 0.0 % |
| `sqisign_fp2_add` | 161.9 | - | - | 161.9 | - | - | 0.1 % |
| `sqisign_fp2_sub` | 159.9 | - | - | 159.9 | - | - | 0.0 % |
| `sqisign_fp2_mul` | 2151.8 | - | - | 2150.6 | - | - | 0.2 % |
| `sqisign_fp2_neg` | 166.1 | - | - | 166.6 | - | - | 0.2 % |
| `sqisign_fp2_conjugate` | 100.8 | - | - | 100.8 | - | - | 0.1 % |
| `sqisign_fp2_sqr` | 1410.7 | - | - | 1408.4 | - | - | 0.2 % |
| `sqisign_fp2_inv` | 199.8 k | - | - | 199.8 k | - | - | 0.0 % |
| `sqisign_fp2_set_small` | 1179.6 | - | - | - | - | - | 0.2 % |
| `sqisign_fp2_is_zero` | 18.1 | - | - | 18.1 | - | - | 0.0 % |
| `sqisign_fp2_are_equal` | 23.0 | - | - | 23.0 | - | - | 0.0 % |
| `sqisign_fp2_conditional_copy` | 36.0 | - | - | 36.0 | - | - | 0.0 % |
| `sqisign_fp2_conditional_swap` | 42.0 | - | - | 42.0 | - | - | 0.0 % |
| `sqisign_fp2_is_square` | 198.6 k | - | - | 198.6 k | - | - | 0.0 % |
| `sqisign_fp2_sqrt` | 395.0 k | 197.9 k | 2.00 | 395.0 k | 396.0 k | 1.00 | 0.0 % |
| `sqisign_fp2_is_less_than` | 2436.5 | 2407.4 | 1.01 | 2437.3 | 1188.2 | 2.05 | 0.4 % |
| `sqisign_fp2_encode` | 1491.2 | - | - | 1488.7 | - | - | 0.5 % |
| `sqisign_fp2_decode` | 1602.9 | - | - | 1573.6 | - | - | 0.1 % |
| `sqisign_fp2_dlog_2e` | 10.25 M | 7.41 M | 1.38 | 10.25 M | 8.88 M | 1.15 | 0.0 % |
| `sqisign_fp2_dlog_2e_6_bits` | 83.8 k | 68.5 k | 1.22 | 83.8 k | 68.6 k | 1.22 | 0.0 % |
| `sqisign_curve_from_a` | 2539.2 | - | - | 2541.1 | - | - | 0.2 % |
| `sqisign_curve_to_a` | 202.4 k | - | - | 202.4 k | - | - | 0.0 % |
| `sqisign_curve_normalize` | 203.1 k | - | - | 203.1 k | - | - | 0.0 % |
| `sqisign_curve_is_valid` | 2690.8 | 1433.3 | 1.88 | 2690.3 | 1431.9 | 1.88 | 0.1 % |
| `sqisign_curve_j_invariant` | 214.8 k | - | - | 214.8 k | - | - | 0.0 % |
| `sqisign_curve_has_point_with_x` | 207.7 k | - | - | 207.7 k | - | - | 0.0 % |
| `sqisign_point_from_x` | 1198.5 | - | - | 1193.1 | - | - | 0.1 % |
| `sqisign_point_normalize` | 204.0 k | - | - | 204.0 k | - | - | 0.0 % |
| `sqisign_point_is_infinity` | 20.4 | - | - | 20.4 | - | - | 0.1 % |
| `sqisign_point_are_equal` | 4375.5 | 42.0 | 104.15 | 4374.8 | 4309.9 | 1.02 | 0.1 % |
| `sqisign_point_conditional_copy` | 74.0 | - | - | 74.0 | - | - | 0.5 % |
| `sqisign_point_conditional_swap` | 87.0 | - | - | 87.0 | - | - | 0.2 % |
| `sqisign_point_has_order_two` | 12.1 k | - | - | 12.1 k | - | - | 0.0 % |
| `sqisign_point_has_order_four` | 24.1 k | - | - | 24.1 k | - | - | 0.0 % |
| `sqisign_xdbl` | 12.1 k | - | - | 12.1 k | - | - | 0.0 % |
| `sqisign_xadd` | 12.4 k | - | - | 12.4 k | - | - | 0.0 % |
| `sqisign_xdbladd` | 24.2 k | - | - | 24.2 k | - | - | 0.0 % |
| `sqisign_xdbl_iter` | 60.2 k | - | - | 60.2 k | - | - | 0.0 % |
| `sqisign_ladder` | 7.84 M | 7.83 M | 1.00 | 7.84 M | 7.83 M | 1.00 | 0.0 % |
| `sqisign_ladder_4_bits` | 111.7 k | 111.4 k | 1.00 | 111.7 k | 111.4 k | 1.00 | 0.0 % |
| `sqisign_ladder3pt` | 7.87 M | 7.83 M | 1.00 | 7.87 M | 7.83 M | 1.00 | 0.0 % |
| `sqisign_ladder3pt_4_bits` | 109.6 k | 109.2 k | 1.00 | 109.6 k | 109.1 k | 1.00 | 0.0 % |
| `sqisign_biscalar_mul` | 12.20 M | 27.4 k | 444.83 | 12.20 M | 8.28 M | 1.47 | 0.0 % |
| `sqisign_biscalar_mul_2_bits` | 103.1 k | 27.4 k | 3.76 | 103.1 k | 75.7 k | 1.36 | 0.1 % |
| `sqisign_isogeny2_codomain` | 3007.2 | - | - | 3007.4 | - | - | 0.1 % |
| `sqisign_isogeny2_eval` | 9617.5 | - | - | 9618.2 | - | - | 0.0 % |
| `sqisign_isogeny4_codomain` | 7357.9 | - | - | 7357.3 | - | - | 0.0 % |
| `sqisign_isogeny4_eval` | 16.7 k | - | - | 16.7 k | - | - | 0.1 % |
| `sqisign_normalize_montgomery` | 251.3 k | 19.4 k | 12.95 | 251.3 k | 631.7 k | 0.40 | 0.0 % |
| `sqisign_curve_move_four_torsion` | 31.1 k | - | - | 31.1 k | - | - | 0.0 % |
| `sqisign_isogeny_chain` | 36.27 M | 36.63 M | 0.99 | 36.27 M | 36.63 M | 0.99 | 0.0 % |

## symmetric

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `symmetric_aes_gf256_multiply` \* | 99.0 | 22.0 | 4.50 | - | - | - | 0.0 % |
| `symmetric_aes_sbox` | 1067.8 | 5.0 | 213.56 | - | - | - | 0.0 % |
| `symmetric_aes_key_expansion` | 57.3 k | 1565.6 | 36.58 | 57.3 k | 1565.6 | 36.61 | 0.0 % |
| `symmetric_aes_encrypt_block` | 300.8 k | 4958.9 | 60.66 | 300.8 k | 4959.4 | 60.65 | 0.0 % |
| `symmetric_aes_ctr_increment` | 29.4 | 7.1 | 4.12 | 29.4 | 7.1 | 4.13 | 0.6 % |
| `symmetric_aes_ctr` | 788.1 k | 11.9 k | 66.32 | 787.7 k | 11.9 k | 66.25 | 0.1 % |
| `symmetric_ctr_drbg` | 2.36 M | 36.0 k | 65.75 | 2.36 M | 36.0 k | 65.64 | 0.1 % |
| `symmetric_gf128_multiply` | 2099.0 | 701.1 | 2.99 | 2100.5 | 716.1 | 2.93 | 1.6 % |
| `symmetric_ghash_update` | 6421.2 | 2210.3 | 2.91 | 6397.8 | 7238.8 | 0.88 | 0.3 % |
| `symmetric_aes_gcm_encrypt` | 1.29 M | 23.3 k | 55.16 | 1.29 M | 23.3 k | 55.15 | 0.0 % |
| `symmetric_aes_gcm_decrypt` | 1.29 M | 13.1 k | 98.30 | 1.29 M | 13.1 k | 98.53 | 0.1 % |
| `symmetric_aes_gcm_round_trip` | 2.52 M | 45.4 k | 55.46 | 2.52 M | 45.2 k | 55.63 | 0.0 % |
| `symmetric_chacha20_block` | 633.2 | - | - | 631.6 | - | - | 0.5 % |
| `symmetric_chacha20` | 1505.5 | - | - | 1505.5 | - | - | 0.0 % |
| `symmetric_poly1305` | 684.3 | - | - | 686.5 | - | - | 0.2 % |
| `symmetric_chacha20_poly1305_encrypt` | 2556.1 | - | - | 2546.4 | - | - | 0.1 % |
| `symmetric_chacha20_poly1305_decrypt` | 2612.2 | 1796.3 | 1.45 | 2610.7 | 1794.7 | 1.45 | 0.1 % |
| `symmetric_chacha20_poly1305_round_trip` | 5178.5 | 5127.9 | 1.01 | 5183.3 | 5127.6 | 1.01 | 0.1 % |
| `symmetric_sha256` | 3028.2 | - | - | 3027.9 | - | - | 0.1 % |
| `symmetric_sha512` | 2476.4 | - | - | 2475.8 | - | - | 0.0 % |
| `symmetric_hmac_sha256` | 7961.6 | - | - | 7963.0 | - | - | 0.0 % |
| `symmetric_hkdf_sha256` | 19.7 k | - | - | 19.7 k | - | - | 0.1 % |

## utils

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `constant_time_memcmp` | 69.0 | 54.0 | 1.28 | 68.0 | 7.0 | 9.72 | 4.9 % |
| `utils_value_barrier_uint32_t` | 5.0 | - | - | - | - | - | 0.0 % |
| `utils_mask_uint32_t` \* | 6.0 | 5.0 | 1.20 | - | - | - | 0.0 % |
| `utils_select_uint32_t` \* | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `utils_is_zero_uint16_t` \* | 14.0 | 4.0 | 3.50 | - | - | - | 0.0 % |
| `utils_is_zero_uint32_t` \* | 6.0 | 5.0 | 1.20 | - | - | - | 0.0 % |
| `utils_are_equal_uint32_t` \* | 5.0 | 4.0 | 1.25 | - | - | - | 0.0 % |
| `utils_is_less_than_uint32_t` \* | 6.0 | 5.0 | 1.20 | - | - | - | 0.0 % |
| `utils_is_greater_than_uint8_t` \* | 5.0 | 4.0 | 1.25 | - | - | - | 0.0 % |
| `utils_is_greater_than_uint16_t` \* | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `utils_constant_time_conditional_assignment` \* | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `utils_conditional_copy` | 15.0 | 11.0 | 1.36 | 15.0 | 10.0 | 1.50 | 12.1 % |
| `utils_conditional_swap` | 17.0 | 11.0 | 1.55 | 17.0 | 11.0 | 1.55 | 0.0 % |
| `utils_lookup_uint8_t` | 250.6 | 5.0 | 50.12 | 250.6 | 5.0 | 50.12 | 0.0 % |
| `utils_secure_zero` | 33.0 | - | - | 33.0 | - | - | 0.0 % |
| `utils_zero_not_secure` | 7.0 | - | - | 7.0 | - | - | 0.0 % |

\* the variable-time source of this pair is translated by the compiler without a leak in the tested build (see the chapter on verification of the book).

571 implementations, 204 pairs.
