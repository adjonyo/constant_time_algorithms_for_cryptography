# Benchmark results

```
Machine: Lenovo ThinkStation 30DF, Intel(R) Core(TM) i9-10900T CPU @ 1.90GHz (10 cores, hyper-threading disabled in the firmware), 32 GB
System:  Ubuntu 24.04 LTS, Linux 6.8.0-149-generic, gcc 13.3.0, glibc 2.39
Build:   commit 4c34dcb plus the sqisign module and the blinded conditional move, cmake Release (-O3 -DNDEBUG), run on 2026-12-11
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
#   cost of one measurement      2783 ns, 111 cycles (amortised over the calls of a sample)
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
| `bike_polynomial_from_bytes` | 6332.4 | - | - | 6334.9 | - | - | 0.1 % |
| `bike_polynomial_to_bytes` | 5036.6 | - | - | 5036.5 | - | - | 0.0 % |
| `bike_polynomial_add` | 171.5 | - | - | 172.6 | - | - | 0.2 % |
| `bike_word_multiply` | 408.1 | 224.1 | 1.82 | - | - | - | 0.0 % |
| `bike_polynomial_multiply` | 2.83 M | 34.4 k | 82.33 | 2.83 M | 5.94 M | 0.48 | 0.1 % |
| `bike_polynomial_k_square` | 86.2 k | - | - | 86.2 k | - | - | 0.0 % |
| `bike_polynomial_invert` | 47.05 M | 7078.6 | 6646.22 | 47.05 M | 10.46 M | 4.50 | 0.0 % |
| `bike_polynomial_weight` | 711.7 | 430.2 | 1.65 | 711.6 | 16.9 k | 0.04 | 1.0 % |
| `bike_sample_indices` | 27.8 k | 18.6 k | 1.50 | 27.8 k | 18.6 k | 1.49 | 0.2 % |
| `bike_polynomial_set_bits` | 31.8 k | 835.9 | 38.04 | 31.8 k | 683.3 | 46.47 | 2.1 % |
| `bike_hash_h` | 570.7 k | 36.3 k | 15.74 | 570.7 k | 36.3 k | 15.74 | 0.3 % |
| `bike_hash_l` | 137.9 k | - | - | 137.9 k | - | - | 0.0 % |
| `bike_hash_k` | 67.4 k | - | - | 67.4 k | - | - | 0.0 % |
| `bike_decoder_threshold` \* | 13.0 | 8.0 | 1.62 | - | - | - | 0.0 % |
| `bike_decoder_counters_at_least` | 889.7 k | 5.58 M | 0.16 | 889.7 k | 5.58 M | 0.16 | 0.1 % |
| `bike_decode` | 108.84 M | 90.60 M | 1.20 | 108.89 M | 90.58 M | 1.20 | 0.0 % |
| `bike_keygen` | 50.23 M | 25.88 M | 1.94 | 50.23 M | 25.79 M | 1.95 | 0.0 % |
| `bike_encapsulate` | 3.63 M | 354.9 k | 10.22 | 3.63 M | 349.5 k | 10.37 | 0.1 % |
| `bike_decapsulate` | 165.59 M | 122.33 M | 1.35 | 165.47 M | 99.93 M | 1.66 | 0.0 % |

## binary_field

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `binary_field_is_zero` | 16.0 | 5.0 | 3.20 | 16.0 | 7.0 | 2.29 | 0.0 % |
| `binary_field_are_equal` | 18.1 | 6.0 | 3.01 | 18.0 | 5.0 | 3.60 | 6.3 % |
| `binary_field_set_mask` | 5.0 | - | - | - | - | - | 0.0 % |
| `binary_field_compute_mask` | 8.0 | - | - | 8.0 | - | - | 0.0 % |
| `binary_field_compute_mask_inverse` | 8.2 | - | - | 8.1 | - | - | 2.8 % |
| `binary_field_ith_coefficient` | 7.0 | - | - | 7.0 | - | - | 0.0 % |
| `binary_field_conditional_assignment` | 21.9 | 8.0 | 2.74 | 21.9 | 8.0 | 2.74 | 0.1 % |
| `binary_field_and` | 21.3 | - | - | 21.0 | - | - | 0.9 % |
| `binary_field_add` | 21.2 | - | - | 21.2 | - | - | 1.9 % |
| `binary_field_carryless_multiplication_schoolbook` \* | 242.6 | 78.9 | 3.08 | 242.6 | 78.8 | 3.08 | 0.0 % |
| `binary_field_carryless_multiplication_karatsuba` | 178.1 | - | - | 178.1 | - | - | 0.0 % |
| `binary_field_red` | 11.0 | 100.0 | 0.11 | 11.0 | 104.0 | 0.11 | 0.3 % |
| `binary_field_mul` | 189.2 | 162.2 | 1.17 | 189.1 | 167.1 | 1.13 | 0.2 % |
| `binary_field_mul_generator` | 189.2 | - | - | 189.1 | - | - | 0.1 % |
| `binary_field_carryless_squaring` | 16.1 | 9.0 | 1.79 | 16.1 | 9.0 | 1.79 | 0.2 % |
| `binary_field_sqr` | 20.2 | 171.0 | 0.12 | 20.2 | 145.0 | 0.14 | 1.4 % |
| `binary_field_square_multiply` | 4882.0 | 3042.0 | 1.60 | 4886.9 | 3041.8 | 1.61 | 0.2 % |
| `binary_field_ac_inv` | 1589.9 | - | - | 1590.8 | - | - | 0.2 % |
| `binary_field_exponentiation_inv` | 4883.9 | - | - | 4883.6 | - | - | 0.0 % |
| `binary_field_exponentiation_inv_not_constant_time` | 4476.5 | - | - | 4476.9 | - | - | 0.0 % |
| `binary_field_gcd_inv` | 666.8 | 18.0 | 37.04 | 667.2 | 855.6 | 0.78 | 0.1 % |
| `binary_field_deg` | 94.7 | 70.0 | 1.35 | 94.7 | 11.0 | 8.61 | 0.0 % |

## binary_vector_space

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `binary_vector_space_to_row_echelon_form` | 4377.0 | 446.4 | 9.80 | 4377.1 | 147.8 | 29.61 | 3.1 % |
| `binary_vector_space_to_reduced_row_echelon_form` | 4438.8 | 447.7 | 9.92 | 4439.2 | 185.2 | 23.97 | 0.3 % |
| `binary_vector_space_to_systematic_form` | 1566.8 | 66.7 | 23.50 | 1566.8 | 83.3 | 18.80 | 0.1 % |
| `binary_vector_space_rank` | 4457.9 | 436.0 | 10.22 | 4455.1 | 121.0 | 36.81 | 0.3 % |
| `binary_vector_space_to_row_echelon_form_uint8_t` | 1627.0 | - | - | 1626.9 | - | - | 0.4 % |
| `binary_vector_space_to_reduced_row_echelon_form_uint8_t` | 1691.0 | - | - | 1691.6 | - | - | 0.5 % |
| `binary_vector_space_to_systematic_form_uint8_t` | 188.2 | - | - | 188.2 | - | - | 0.0 % |
| `binary_vector_space_has_row_echelon_form_not_constant_time` | - | 209.1 | - | - | 34.0 | - | 7.1 % |
| `binary_vector_space_has_reduced_row_echelon_form_not_constant_time` | - | 753.2 | - | - | 33.9 | - | 0.3 % |
| `binary_vector_space_is_systematic_not_constant_time` | - | 27.3 | - | - | 27.3 | - | 0.0 % |
| `binary_vector_space_matrix_mul` | 715.2 | 279.2 | 2.56 | 719.3 | 348.1 | 2.07 | 0.1 % |
| `binary_vector_space_zassenhaus` | 4562.6 | 526.0 | 8.67 | 4560.4 | 251.4 | 18.14 | 0.4 % |
| `binary_vector_space_fixed_weight_support` | 249.7 | 120.0 | 2.08 | 250.2 | 119.0 | 2.10 | 0.1 % |
| `binary_vector_space_fixed_weight_support_by_rejection_not_constant_time` | - | 298.1 | - | - | 114.0 | - | 0.0 % |
| `binary_vector_space_support_to_vector` | 708.7 | 289.8 | 2.45 | 707.9 | 288.8 | 2.45 | 0.7 % |
| `binary_vector_space_hamming_weight` | 44.0 | 22.0 | 2.00 | 44.0 | 46.0 | 0.96 | 0.0 % |

## classic_mceliece

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `classic_mceliece_gf_multiply` \* | 26.0 | 74.0 | 0.35 | - | - | - | 15.4 % |
| `classic_mceliece_gf_square` | 10.0 | - | - | - | - | - | 0.0 % |
| `classic_mceliece_gf_inverse` | 323.8 | 129.3 | 2.50 | - | - | - | 0.1 % |
| `classic_mceliece_extension_multiply` | 35.6 k | - | - | 35.5 k | - | - | 0.1 % |
| `classic_mceliece_polynomial_evaluate` | 1642.3 | - | - | 1642.3 | - | - | 0.0 % |
| `classic_mceliece_sort` | 4157.9 | 181.2 | 22.95 | 4146.9 | 181.2 | 22.89 | 0.1 % |
| `classic_mceliece_control_bits` | 131.97 M | 4.49 M | 29.37 | 131.97 M | 4.65 M | 28.39 | 0.1 % |
| `classic_mceliece_apply_control_bits` | 274.3 k | 134.1 k | 2.05 | 274.3 k | 768.3 k | 0.36 | 0.3 % |
| `classic_mceliece_support` | 291.2 k | 142.8 k | 2.04 | 291.3 k | 775.1 k | 0.38 | 0.2 % |
| `classic_mceliece_irreducible` | 4.82 M | 2.24 M | 2.15 | 4.81 M | 6.81 M | 0.71 | 0.0 % |
| `classic_mceliece_field_ordering` | 1.09 M | 25.7 k | 42.44 | 1.09 M | 8.32 M | 0.13 | 0.6 % |
| `classic_mceliece_matrix_generation` | 78.94 M | 20.53 M | 3.84 | 78.96 M | 46.86 M | 1.69 | 0.1 % |
| `classic_mceliece_fixed_weight` | 367.9 k | 4906.5 | 74.99 | 368.0 k | 2983.8 | 123.32 | 0.3 % |
| `classic_mceliece_encode` | 59.7 k | 30.2 k | 1.98 | 59.6 k | 5.47 M | 0.01 | 0.3 % |
| `classic_mceliece_berlekamp_massey` | 242.2 k | 122.8 k | 1.97 | 242.2 k | 561.8 k | 0.43 | 0.3 % |
| `classic_mceliece_decode` | 35.06 M | 18.97 M | 1.85 | 35.06 M | 18.34 M | 1.91 | 0.0 % |
| `classic_mceliece_keygen` | 852.06 M | 515.30 M | 1.65 | 371.18 M | 60.38 M | 6.15 | 0.1 % |
| `classic_mceliece_encapsulate` | 446.4 k | 20.0 k | 22.29 | 446.5 k | 275.9 k | 1.62 | 0.1 % |
| `classic_mceliece_decapsulate` | 70.16 M | 37.36 M | 1.88 | 70.16 M | 36.82 M | 1.91 | 0.0 % |

## fndsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `fndsa_fpr_shift_right` \* | 51.0 | 6.0 | 8.50 | - | - | - | 5.1 % |
| `fndsa_fpr_shift_left` \* | 54.0 | 6.0 | 9.00 | - | - | - | 1.1 % |
| `fndsa_fpr_shift_right_sticky` | 67.0 | 7.0 | 9.57 | - | - | - | 0.0 % |
| `fndsa_fpr_normalize` | 66.5 | 10.0 | 6.65 | - | - | - | 0.0 % |
| `fndsa_fpr_of` | 72.4 | 10.5 | 6.89 | - | - | - | 0.0 % |
| `fndsa_fpr_scaled` | 75.0 | 10.5 | 7.17 | - | - | - | 0.2 % |
| `fndsa_fpr_rint` | 131.0 | 6.0 | 21.84 | - | - | - | 7.6 % |
| `fndsa_fpr_floor` | 62.0 | 6.0 | 10.34 | - | - | - | 0.0 % |
| `fndsa_fpr_trunc` | 61.5 | 8.0 | 7.69 | - | - | - | 0.0 % |
| `fndsa_fpr_neg` | 5.0 | - | - | - | - | - | 0.0 % |
| `fndsa_fpr_half` | 6.0 | 6.0 | 1.00 | - | - | - | 0.0 % |
| `fndsa_fpr_double` | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `fndsa_fpr_add` | 155.3 | 26.0 | 5.97 | - | - | - | 0.0 % |
| `fndsa_fpr_sub` | 155.0 | 25.0 | 6.20 | - | - | - | 17.6 % |
| `fndsa_fpr_mul` | 35.1 | 19.0 | 1.85 | - | - | - | 0.0 % |
| `fndsa_fpr_sqr` | 36.1 | 13.0 | 2.77 | - | - | - | 0.0 % |
| `fndsa_fpr_div` | 357.8 | 126.0 | 2.84 | - | - | - | 7.8 % |
| `fndsa_fpr_sqrt` | 406.1 | 223.1 | 1.82 | - | - | - | 0.0 % |
| `fndsa_fpr_is_less_than` | 8.0 | 5.0 | 1.60 | - | - | - | 0.0 % |
| `fndsa_fft` | 13.3 k | - | - | 13.3 k | - | - | 0.1 % |
| `fndsa_inverse_fft` | 14.0 k | - | - | 14.0 k | - | - | 0.0 % |
| `fndsa_fft_neg` | 86.3 | - | - | 85.3 | - | - | 0.0 % |
| `fndsa_fft_adjoint` | 47.0 | - | - | 47.0 | - | - | 0.2 % |
| `fndsa_fft_add` | 2531.0 | - | - | 2531.4 | - | - | 0.0 % |
| `fndsa_fft_sub` | 2571.2 | - | - | 2572.5 | - | - | 0.0 % |
| `fndsa_fft_mul` | 3695.0 | - | - | 3694.7 | - | - | 0.0 % |
| `fndsa_fft_mul_adjoint` | 3706.3 | - | - | 3707.4 | - | - | 0.0 % |
| `fndsa_fft_div_self_adjoint` | 3465.1 | - | - | 3461.8 | - | - | 0.0 % |
| `fndsa_fft_mul_constant` | 636.8 | - | - | 638.3 | - | - | 0.2 % |
| `fndsa_fft_ldl` | 6592.2 | - | - | 6586.5 | - | - | 0.0 % |
| `fndsa_fft_split` | 4446.9 | - | - | 4447.2 | - | - | 0.0 % |
| `fndsa_fft_merge` | 4379.2 | - | - | 4376.5 | - | - | 0.1 % |
| `fndsa_mod_q_reduce` \* | 11.0 | 6.0 | 1.83 | - | - | - | 0.0 % |
| `fndsa_mod_q_add` \* | 29.0 | 25.9 | 1.12 | - | - | - | 0.4 % |
| `fndsa_mod_q_sub` \* | 27.9 | 25.8 | 1.08 | - | - | - | 3.9 % |
| `fndsa_mod_q_mul` \* | 32.0 | 28.1 | 1.14 | - | - | - | 0.3 % |
| `fndsa_mod_q_inverse` | 507.9 | 159.8 | 3.18 | - | - | - | 0.0 % |
| `fndsa_mod_q_center` \* | 18.3 | 13.5 | 1.36 | - | - | - | 0.0 % |
| `fndsa_ntt` | 58.8 k | - | - | 58.8 k | - | - | 0.0 % |
| `fndsa_inverse_ntt` | 58.9 k | - | - | 58.9 k | - | - | 0.0 % |
| `fndsa_decode_secret_key` | 12.7 k | 5.0 | 2530.07 | 12.6 k | 5.0 | 2529.41 | 0.0 % |
| `fndsa_encode_secret_key` | 11.6 k | 5362.5 | 2.16 | 11.6 k | 14.0 | 827.62 | 0.0 % |
| `fndsa_complete_secret_key` | 507.1 k | 162.5 k | 3.12 | 507.1 k | 324.8 k | 1.56 | 0.1 % |
| `fndsa_sampler_init` | 228.1 | - | - | 228.2 | - | - | 0.2 % |
| `fndsa_sampler_init_with_random_bytes` | 44.0 | - | - | 44.0 | - | - | 0.0 % |
| `fndsa_sampler_base` | 104.8 | 115.8 | 0.91 | 104.8 | 75.3 | 1.39 | 1.6 % |
| `fndsa_sampler_bernoulli_exp` | 1163.9 | 741.3 | 1.57 | 1155.4 | 706.3 | 1.64 | 0.2 % |
| `fndsa_sampler_z` | 2266.3 | 1241.6 | 1.83 | 5226.8 | 913.6 | 5.72 | 0.3 % |
| `fndsa_round_and_check_norm` | 141.3 k | 6159.4 | 22.94 | 140.8 k | 17.0 | 8279.67 | 1.3 % |
| `fndsa_sign` | 26.41 M | 24.17 M | 1.09 | 26.54 M | 24.14 M | 1.10 | 0.0 % |
| `fndsa_sign_with_sampler` | 26.41 M | 24.17 M | 1.09 | 26.40 M | 24.13 M | 1.09 | 0.0 % |
| `fndsa_solve_ntru_not_constant_time` | - | 211.63 M | - | - | 211.58 M | - | 0.0 % |
| `fndsa_keygen_not_constant_time` | - | 417.73 M | - | - | 421.53 M | - | 0.0 % |

## hqc

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `hqc_gf256_multiply` | 63.5 | 5.0 | 12.70 | - | - | - | 0.0 % |
| `hqc_gf256_inverse` | 686.2 | 5.0 | 137.24 | - | - | - | 0.9 % |
| `hqc_carryless_multiply_word` | 648.8 | 224.1 | 2.90 | - | - | - | 0.0 % |
| `hqc_vector_add` | 239.2 | - | - | 234.8 | - | - | 5.6 % |
| `hqc_vector_multiply` | 12.41 M | 53.8 k | 230.57 | 12.41 M | 12.03 M | 1.03 | 0.1 % |
| `hqc_vector_from_bytes` | 9086.1 | - | - | 9082.5 | - | - | 0.1 % |
| `hqc_vector_to_bytes` | 7207.6 | - | - | 7209.8 | - | - | 0.0 % |
| `hqc_reduce_modulo_n` \* | 12.7 | 5.0 | 2.53 | - | - | - | 0.0 % |
| `hqc_vector_from_support` | 242.2 k | 541.4 | 447.33 | 242.2 k | 421.1 | 575.23 | 1.5 % |
| `hqc_sample_fixed_weight_with_rejection` | 168.9 k | 6269.9 | 26.94 | 168.9 k | 6272.8 | 26.93 | 0.2 % |
| `hqc_sample_fixed_weight` | 144.4 k | 11.1 k | 12.97 | 144.4 k | 11.2 k | 12.95 | 0.4 % |
| `hqc_reed_solomon_encode` | 29.8 k | 288.3 | 103.43 | 29.8 k | 1653.9 | 18.04 | 0.0 % |
| `hqc_reed_solomon_syndromes` | 94.4 k | 1842.5 | 51.21 | 94.3 k | 15.0 k | 6.28 | 0.1 % |
| `hqc_reed_solomon_error_locator` | 71.5 k | 700.8 | 101.99 | 71.5 k | 2775.0 | 25.76 | 0.4 % |
| `hqc_reed_solomon_decode` | 225.2 k | 1927.6 | 116.81 | 225.2 k | 23.5 k | 9.60 | 0.5 % |
| `hqc_reed_muller_encode` | 1822.4 | 558.9 | 3.26 | 1822.5 | 552.5 | 3.30 | 0.0 % |
| `hqc_reed_muller_decode` | 199.3 k | 134.0 k | 1.49 | 199.3 k | 137.8 k | 1.45 | 0.0 % |
| `hqc_code_encode` | 31.7 k | 851.0 | 37.28 | 31.7 k | 2228.9 | 14.23 | 0.0 % |
| `hqc_code_decode` | 424.8 k | 136.0 k | 3.12 | 424.9 k | 161.6 k | 2.63 | 0.2 % |
| `hqc_pke_keygen` | 13.14 M | 268.4 k | 48.96 | 13.14 M | 270.4 k | 48.60 | 0.0 % |
| `hqc_pke_encrypt` | 25.78 M | 470.5 k | 54.79 | 25.77 M | 467.0 k | 55.19 | 0.1 % |
| `hqc_pke_decrypt` | 13.18 M | 343.7 k | 38.33 | 13.18 M | 343.3 k | 38.39 | 0.0 % |
| `hqc_kem_keygen` | 13.15 M | 274.7 k | 47.86 | 13.15 M | 273.6 k | 48.05 | 0.0 % |
| `hqc_kem_encapsulate` | 25.86 M | 565.5 k | 45.74 | 25.87 M | 562.0 k | 46.02 | 0.1 % |
| `hqc_kem_decapsulate` | 143.70 M | 41.52 M | 3.46 | 143.74 M | 41.52 M | 3.46 | 0.0 % |

## lattice

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `lattice_compress` \* | 14.3 | 16.1 | 0.89 | - | - | - | 0.1 % |
| `lattice_decompress` | 6.0 | - | - | - | - | - | 0.0 % |
| `lattice_message_to_polynomial` \* | 1485.4 | 324.2 | 4.58 | 1484.2 | 324.2 | 4.58 | 0.3 % |
| `lattice_polynomial_to_message` \* | 1092.1 | 1083.9 | 1.01 | 1101.9 | 1084.0 | 1.02 | 0.1 % |
| `lattice_sample_centered_binomial` | 497.6 | 425.3 | 1.17 | 497.6 | 424.7 | 1.17 | 0.4 % |
| `lattice_sample_centered_binomial_eta3` | 793.6 | 589.8 | 1.35 | 772.2 | 589.8 | 1.31 | 0.1 % |
| `lattice_sample_gaussian` | 10.0 | 19.0 | 0.53 | - | - | - | 0.0 % |
| `lattice_implicit_rejection` | 1576.7 | 1569.4 | 1.00 | 1576.7 | 13.0 | 121.28 | 0.0 % |

## mldsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `mldsa_montgomery_reduce` | 5.0 | - | - | - | - | - | 0.0 % |
| `mldsa_reduce` | 5.0 | - | - | - | - | - | 0.0 % |
| `mldsa_freeze` \* | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `mldsa_center` \* | 6.0 | 6.0 | 1.00 | - | - | - | 0.0 % |
| `mldsa_ntt` | 7024.9 | - | - | 7030.9 | - | - | 0.9 % |
| `mldsa_inverse_ntt` | 8373.2 | - | - | 8373.5 | - | - | 0.1 % |
| `mldsa_pointwise_multiply` | 1115.5 | - | - | 1117.4 | - | - | 0.7 % |
| `mldsa_power2round` | 5.0 | 7.0 | 0.71 | - | - | - | 0.0 % |
| `mldsa_decompose` | 18.1 | 42.0 | 0.43 | - | - | - | 0.0 % |
| `mldsa_make_hint` | 25.0 | 76.0 | 0.33 | - | - | - | 0.0 % |
| `mldsa_check_norm` | 198.1 | 539.2 | 0.37 | 198.1 | 8.0 | 24.76 | 0.0 % |
| `mldsa_mod_5` \* | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `mldsa_coefficient_from_half_byte` \* | 16.0 | 18.0 | 0.89 | - | - | - | 0.0 % |
| `mldsa_sample_in_ball` | 72.5 k | 4810.8 | 15.08 | 72.5 k | 4841.8 | 14.98 | 0.1 % |
| `mldsa_keygen_internal` | 1.22 M | 1.25 M | 0.97 | 1.22 M | 1.25 M | 0.98 | 0.1 % |
| `mldsa_sign_internal` | 2.21 M | 2.03 M | 1.09 | 2.79 M | 2.05 M | 1.36 | 0.1 % |
| `mldsa_sign` | 5.67 M | 4.56 M | 1.24 | 5.09 M | 1.67 M | 3.05 | 0.1 % |

## mlkem

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `mlkem_byte_encode` | 1615.5 | - | - | 1617.5 | - | - | 0.1 % |
| `mlkem_byte_decode` | 1800.5 | - | - | 1800.5 | - | - | 0.0 % |
| `mlkem_sample_noise` | 5201.1 | - | - | 5200.8 | - | - | 0.2 % |
| `mlkem_pke_keygen` | 251.0 k | - | - | 251.6 k | - | - | 0.1 % |
| `mlkem_pke_encrypt` | 272.6 k | - | - | 272.7 k | - | - | 0.1 % |
| `mlkem_pke_decrypt` | 48.1 k | - | - | 48.1 k | - | - | 0.1 % |
| `mlkem_keygen_internal` | 290.8 k | 288.9 k | 1.01 | 292.6 k | 290.4 k | 1.01 | 0.1 % |
| `mlkem_encaps_internal` | 317.8 k | 315.2 k | 1.01 | 317.2 k | 315.0 k | 1.01 | 0.1 % |
| `mlkem_decaps_internal` | 409.8 k | 366.2 k | 1.12 | 409.8 k | 402.8 k | 1.02 | 0.1 % |
| `mlkem_decaps_internal__invalid_ciphertext` | 409.7 k | 404.1 k | 1.01 | 409.3 k | 402.9 k | 1.02 | 0.1 % |

## polynomial_ring

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `polynomial_ring_montgomery_reduce` \* | 7.0 | 7.0 | 1.00 | - | - | - | 0.0 % |
| `polynomial_ring_barrett_reduce` | 4.2 | 7.0 | 0.60 | - | - | - | 0.0 % |
| `polynomial_ring_to_positive` \* | 6.0 | 5.0 | 1.20 | - | - | - | 0.0 % |
| `polynomial_ring_coefficient_mul` \* | 7.0 | 7.0 | 1.00 | - | - | - | 0.3 % |
| `polynomial_ring_add` | 501.9 | - | - | 501.1 | - | - | 0.1 % |
| `polynomial_ring_sub` | 502.3 | - | - | 502.0 | - | - | 0.0 % |
| `polynomial_ring_reduce` | 244.3 | - | - | 238.3 | - | - | 0.5 % |
| `polynomial_ring_to_canonical` | 283.2 | - | - | 282.3 | - | - | 1.2 % |
| `polynomial_ring_ntt` | 3553.3 | - | - | 3557.8 | - | - | 0.2 % |
| `polynomial_ring_inverse_ntt` | 5435.6 | - | - | 5435.2 | - | - | 0.1 % |
| `polynomial_ring_mul_ntt_domain` | 2515.4 | - | - | 2498.6 | - | - | 0.0 % |
| `polynomial_ring_mul` | 15.5 k | - | - | 15.5 k | - | - | 0.0 % |
| `polynomial_ring_are_equal` | 87.2 | 368.1 | 0.24 | 86.9 | 7.3 | 11.86 | 9.0 % |
| `polynomial_ring_mul_schoolbook` | 333.1 k | 2144.1 | 155.35 | 333.1 k | 357.0 k | 0.93 | 0.1 % |
| `polynomial_ring_cyclic_mul` \* | 234.4 | 234.4 | 1.00 | - | - | - | 0.0 % |
| `polynomial_ring_cyclic_mul_sparse_not_constant_time` | - | 28.5 | - | - | 28.5 | - | 0.1 % |

## prime_field

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `prime_field_add_words` | 17.0 | - | - | 17.0 | - | - | 0.0 % |
| `prime_field_sub_words` | 17.0 | - | - | 17.0 | - | - | 22.7 % |
| `prime_field_from_bytes` | 52.0 | - | - | 52.0 | - | - | 0.0 % |
| `prime_field_to_bytes` | 44.0 | - | - | 44.0 | - | - | 0.0 % |
| `prime_field_conditional_copy` | 9.0 | 7.0 | 1.29 | 9.0 | 7.0 | 1.29 | 0.0 % |
| `prime_field_conditional_swap` | 11.0 | 7.1 | 1.55 | 11.0 | 7.2 | 1.53 | 0.3 % |
| `prime_field_is_zero` | 7.0 | 7.3 | 0.95 | 7.0 | 7.3 | 0.95 | 8.3 % |
| `prime_field_are_equal` | 8.0 | 9.0 | 0.89 | 8.0 | 6.0 | 1.33 | 0.0 % |
| `prime_field_is_less_than_not_constant_time` | - | 11.0 | - | - | 8.0 | - | 0.0 % |
| `prime_field_p256_add` | 91.0 | 21.0 | 4.33 | 91.0 | 21.0 | 4.33 | 0.3 % |
| `prime_field_p256_sub` | 94.2 | 21.0 | 4.48 | 94.1 | 29.0 | 3.24 | 0.4 % |
| `prime_field_p256_montgomery_mul` | 317.0 | 279.4 | 1.13 | 317.0 | 279.4 | 1.13 | 0.0 % |
| `prime_field_p256_mul` | 635.2 | 561.1 | 1.13 | 635.2 | 589.0 | 1.08 | 0.1 % |
| `prime_field_p256_to_montgomery` | 317.0 | - | - | 317.0 | - | - | 0.0 % |
| `prime_field_p256_from_montgomery` | 319.8 | - | - | 320.0 | - | - | 0.0 % |
| `prime_field_p256_inv` | 122.1 k | - | - | 122.1 k | - | - | 0.0 % |
| `prime_field_25519_add` | 37.9 | 22.5 | 1.69 | 39.1 | 22.0 | 1.78 | 0.0 % |
| `prime_field_25519_sub` | 39.8 | 23.0 | 1.73 | 39.9 | 23.0 | 1.73 | 0.0 % |
| `prime_field_25519_mul` | 201.1 | 172.0 | 1.17 | 201.1 | 191.1 | 1.05 | 0.0 % |
| `prime_field_25519_reduce` | 52.4 | 15.0 | 3.49 | 52.4 | 23.0 | 2.28 | 0.0 % |
| `prime_field_25519_inv` | 103.3 k | - | - | 103.3 k | - | - | 0.0 % |
| `prime_field_25519_pow` | 105.5 k | 51.9 k | 2.03 | 105.5 k | 79.2 k | 1.33 | 0.0 % |
| `prime_field_gcd` | 45.7 k | 88.0 | 519.18 | 45.7 k | 13.5 k | 3.38 | 0.1 % |
| `prime_field_divsteps_inv` | 218.1 k | 37.0 | 5893.94 | 218.1 k | 93.9 k | 2.32 | 0.0 % |
| `prime_field_jump_divsteps_inv` | 25.0 k | 37.0 | 675.56 | 25.0 k | 94.9 k | 0.26 | 0.0 % |
| `prime_field_p256_divsteps_inv` | 25.0 k | 37.0 | 675.59 | 25.0 k | 94.8 k | 0.26 | 0.0 % |
| `prime_field_25519_divsteps_inv` | 25.1 k | 77.0 | 325.83 | 25.1 k | 93.6 k | 0.27 | 0.0 % |
| `prime_field_x25519` | 715.2 k | 652.2 k | 1.10 | 715.2 k | 650.9 k | 1.10 | 0.1 % |
| `prime_field_conditional_copy_blinded` | 30.0 | - | - | 30.0 | - | - | 0.0 % |
| `prime_field_conditional_swap_blinded` | 43.0 | - | - | 43.0 | - | - | 4.1 % |
| `prime_field_x25519_blinded` | 732.5 k | - | - | 732.5 k | - | - | 0.1 % |

## sha3

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sha3_keccak_f1600` | 3702.9 | - | - | 3705.5 | - | - | 0.0 % |
| `sha3_256` | 4182.4 | - | - | 4182.5 | - | - | 0.0 % |
| `sha3_384` | 4245.8 | - | - | 4245.7 | - | - | 0.0 % |
| `sha3_512` | 4310.2 | - | - | 4310.2 | - | - | 0.0 % |
| `sha3_shake128` | 4312.1 | - | - | 4317.1 | - | - | 0.0 % |
| `sha3_shake256` | 4316.8 | - | - | 4321.4 | - | - | 0.0 % |

## slhdsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `slhdsa_prf` | 4413.3 | - | - | 4411.2 | - | - | 0.0 % |
| `slhdsa_f` | 4403.4 | - | - | 4402.8 | - | - | 0.0 % |
| `slhdsa_h` | 4486.8 | - | - | 4486.9 | - | - | 0.0 % |
| `slhdsa_t` | 21.8 k | - | - | 21.8 k | - | - | 0.0 % |
| `slhdsa_base_2b` | 190.1 | - | - | 190.1 | - | - | 0.0 % |
| `slhdsa_base_2b_reference` | 851.2 | - | - | 850.4 | - | - | 0.1 % |
| `slhdsa_wots_message_to_digits` | 86.7 | - | - | 86.7 | - | - | 0.9 % |
| `slhdsa_chain` | 65.7 k | - | - | 65.7 k | - | - | 0.0 % |
| `slhdsa_wots_pk_gen` | 2.47 M | - | - | 2.47 M | - | - | 0.0 % |
| `slhdsa_wots_sign` | 1.27 M | - | - | 1.27 M | - | - | 0.0 % |
| `slhdsa_xmss_node` | 19.81 M | - | - | 19.81 M | - | - | 0.0 % |
| `slhdsa_xmss_sign` | 18.58 M | - | - | 18.58 M | - | - | 0.0 % |
| `slhdsa_fors_sk_gen` | 4404.5 | - | - | 4404.1 | - | - | 0.0 % |
| `slhdsa_fors_node` | 48.7 k | - | - | 48.7 k | - | - | 0.0 % |
| `slhdsa_fors_sign` | 26.88 M | - | - | 26.88 M | - | - | 0.0 % |
| `slhdsa_keygen_internal` | 19.81 M | - | - | 19.81 M | - | - | 0.0 % |
| `slhdsa_ht_sign` | 434.28 M | - | - | 434.40 M | - | - | 0.0 % |
| `slhdsa_sign_internal` | 482.33 M | - | - | 482.33 M | - | - | 0.0 % |
| `slhdsa_sign` | 482.36 M | - | - | 482.24 M | - | - | 0.0 % |

## sqisign

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sqisign_fp_add` | 80.0 | 27.0 | 2.96 | 80.0 | 27.0 | 2.96 | 0.0 % |
| `sqisign_fp_sub` | 79.0 | 27.5 | 2.87 | 79.0 | 41.0 | 1.93 | 0.1 % |
| `sqisign_fp_neg` | 82.9 | 18.0 | 4.61 | 82.8 | 15.0 | 5.52 | 0.0 % |
| `sqisign_fp_mul` | 587.0 | 554.8 | 1.06 | 585.3 | 554.5 | 1.06 | 0.7 % |
| `sqisign_fp_sqr` | 587.4 | - | - | 587.4 | - | - | 0.0 % |
| `sqisign_fp_to_montgomery` | 587.6 | - | - | 587.2 | - | - | 0.1 % |
| `sqisign_fp_from_montgomery` | 592.2 | - | - | 591.2 | - | - | 0.2 % |
| `sqisign_fp_set_small` | 586.1 | - | - | - | - | - | 0.5 % |
| `sqisign_fp_encode` | 732.8 | - | - | 732.8 | - | - | 0.2 % |
| `sqisign_fp_decode` | 816.2 | - | - | 816.4 | - | - | 0.2 % |
| `sqisign_fp_is_zero` | 8.0 | 9.0 | 0.89 | 8.0 | 7.0 | 1.14 | 0.0 % |
| `sqisign_fp_are_equal` | 10.0 | 13.0 | 0.77 | 10.0 | 6.0 | 1.67 | 0.0 % |
| `sqisign_fp_conditional_copy` | 17.0 | 22.0 | 0.77 | 17.0 | 22.0 | 0.77 | 0.0 % |
| `sqisign_fp_conditional_swap` | 20.0 | 22.0 | 0.91 | 20.0 | 22.0 | 0.91 | 0.0 % |
| `sqisign_fp_exp3div4` | 195.5 k | - | - | 195.5 k | - | - | 0.0 % |
| `sqisign_fp_inv` | 197.4 k | 680.9 | 289.86 | 197.4 k | 23.5 k | 8.41 | 0.3 % |
| `sqisign_fp_is_square` | 196.7 k | 604.8 | 325.34 | 196.8 k | 11.8 k | 16.68 | 0.1 % |
| `sqisign_fp_sqrt` | 196.1 k | - | - | 196.1 k | - | - | 0.0 % |
| `sqisign_fp2_add` | 161.8 | - | - | 161.9 | - | - | 0.1 % |
| `sqisign_fp2_sub` | 160.0 | - | - | 159.9 | - | - | 0.0 % |
| `sqisign_fp2_mul` | 2142.3 | - | - | 2142.3 | - | - | 0.1 % |
| `sqisign_fp2_neg` | 167.0 | - | - | 166.9 | - | - | 0.1 % |
| `sqisign_fp2_conjugate` | 100.9 | - | - | 100.9 | - | - | 0.1 % |
| `sqisign_fp2_sqr` | 1416.2 | - | - | 1417.0 | - | - | 0.1 % |
| `sqisign_fp2_inv` | 199.8 k | - | - | 199.8 k | - | - | 0.0 % |
| `sqisign_fp2_set_small` | 1182.0 | - | - | - | - | - | 0.0 % |
| `sqisign_fp2_is_zero` | 20.2 | - | - | 20.2 | - | - | 2.8 % |
| `sqisign_fp2_are_equal` | 23.0 | - | - | 23.0 | - | - | 0.0 % |
| `sqisign_fp2_conditional_copy` | 40.4 | - | - | 40.5 | - | - | 0.0 % |
| `sqisign_fp2_conditional_swap` | 42.4 | - | - | 42.3 | - | - | 0.0 % |
| `sqisign_fp2_is_square` | 198.7 k | - | - | 198.7 k | - | - | 0.0 % |
| `sqisign_fp2_sqrt` | 395.1 k | 197.9 k | 2.00 | 395.1 k | 396.0 k | 1.00 | 0.0 % |
| `sqisign_fp2_is_less_than` | 2440.0 | 2408.3 | 1.01 | 2436.5 | 1187.9 | 2.05 | 0.3 % |
| `sqisign_fp2_encode` | 1474.0 | - | - | 1474.8 | - | - | 0.2 % |
| `sqisign_fp2_decode` | 1572.3 | - | - | 1574.4 | - | - | 0.2 % |
| `sqisign_fp2_dlog_2e` | 10.26 M | 7.42 M | 1.38 | 10.26 M | 8.89 M | 1.15 | 0.0 % |
| `sqisign_fp2_dlog_2e_6_bits` | 84.0 k | 68.6 k | 1.22 | 84.0 k | 68.6 k | 1.22 | 0.0 % |
| `sqisign_curve_from_a` | 2541.5 | - | - | 2539.6 | - | - | 0.2 % |
| `sqisign_curve_to_a` | 202.4 k | - | - | 202.4 k | - | - | 0.0 % |
| `sqisign_curve_normalize` | 203.1 k | - | - | 203.1 k | - | - | 0.0 % |
| `sqisign_curve_is_valid` | 2695.2 | 1440.2 | 1.87 | 2694.6 | 1441.4 | 1.87 | 0.1 % |
| `sqisign_curve_j_invariant` | 214.8 k | - | - | 214.8 k | - | - | 0.0 % |
| `sqisign_curve_has_point_with_x` | 207.7 k | - | - | 207.7 k | - | - | 0.1 % |
| `sqisign_point_from_x` | 1198.1 | - | - | 1197.1 | - | - | 0.1 % |
| `sqisign_point_normalize` | 204.1 k | - | - | 204.1 k | - | - | 0.0 % |
| `sqisign_point_is_infinity` | 22.9 | - | - | 22.7 | - | - | 0.1 % |
| `sqisign_point_are_equal` | 4420.6 | 42.0 | 105.23 | 4420.2 | 4381.6 | 1.01 | 0.0 % |
| `sqisign_point_conditional_copy` | 73.5 | - | - | 73.5 | - | - | 0.1 % |
| `sqisign_point_conditional_swap` | 86.5 | - | - | 86.5 | - | - | 0.2 % |
| `sqisign_point_has_order_two` | 12.1 k | - | - | 12.1 k | - | - | 0.0 % |
| `sqisign_point_has_order_four` | 24.2 k | - | - | 24.2 k | - | - | 0.0 % |
| `sqisign_xdbl` | 12.2 k | - | - | 12.2 k | - | - | 0.0 % |
| `sqisign_xadd` | 12.4 k | - | - | 12.4 k | - | - | 0.0 % |
| `sqisign_xdbladd` | 24.2 k | - | - | 24.2 k | - | - | 0.0 % |
| `sqisign_xdbl_iter` | 60.3 k | - | - | 60.3 k | - | - | 0.0 % |
| `sqisign_ladder` | 7.86 M | 7.84 M | 1.00 | 7.86 M | 7.84 M | 1.00 | 0.0 % |
| `sqisign_ladder_4_bits` | 111.8 k | 111.5 k | 1.00 | 111.8 k | 111.5 k | 1.00 | 0.0 % |
| `sqisign_ladder3pt` | 7.88 M | 7.84 M | 1.00 | 7.88 M | 7.84 M | 1.00 | 0.0 % |
| `sqisign_ladder3pt_4_bits` | 109.7 k | 109.2 k | 1.00 | 109.7 k | 109.2 k | 1.00 | 0.0 % |
| `sqisign_biscalar_mul` | 12.20 M | 27.4 k | 445.15 | 12.20 M | 8.28 M | 1.47 | 0.0 % |
| `sqisign_biscalar_mul_2_bits` | 103.2 k | 27.4 k | 3.76 | 103.2 k | 75.7 k | 1.36 | 0.0 % |
| `sqisign_isogeny2_codomain` | 3016.5 | - | - | 3018.0 | - | - | 0.1 % |
| `sqisign_isogeny2_eval` | 9615.7 | - | - | 9618.0 | - | - | 0.1 % |
| `sqisign_isogeny4_codomain` | 7368.2 | - | - | 7367.8 | - | - | 0.1 % |
| `sqisign_isogeny4_eval` | 16.7 k | - | - | 16.7 k | - | - | 0.0 % |
| `sqisign_normalize_montgomery` | 251.4 k | 19.4 k | 12.93 | 251.3 k | 631.8 k | 0.40 | 0.1 % |
| `sqisign_curve_move_four_torsion` | 31.2 k | - | - | 31.2 k | - | - | 0.0 % |
| `sqisign_isogeny_chain` | 36.31 M | 36.68 M | 0.99 | 36.31 M | 36.68 M | 0.99 | 0.0 % |

## utils

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `constant_time_memcmp` | 67.0 | 94.5 | 0.71 | 67.0 | 7.0 | 9.57 | 0.0 % |
| `utils_value_barrier_uint32_t` | 4.0 | - | - | - | - | - | 0.0 % |
| `utils_mask_uint32_t` \* | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `utils_select_uint32_t` \* | 7.0 | 5.0 | 1.40 | - | - | - | 0.0 % |
| `utils_is_zero_uint16_t` \* | 14.0 | 5.0 | 2.80 | - | - | - | 0.0 % |
| `utils_is_zero_uint32_t` \* | 5.0 | 4.0 | 1.25 | - | - | - | 0.0 % |
| `utils_are_equal_uint32_t` \* | 6.0 | 4.0 | 1.50 | - | - | - | 0.0 % |
| `utils_is_less_than_uint32_t` \* | 4.0 | 5.0 | 0.80 | - | - | - | 0.0 % |
| `utils_is_greater_than_uint8_t` \* | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `utils_is_greater_than_uint16_t` \* | 4.0 | 5.0 | 0.80 | - | - | - | 0.0 % |
| `utils_constant_time_conditional_assignment` \* | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `utils_conditional_copy` | 15.0 | 10.0 | 1.50 | 15.0 | 10.0 | 1.50 | 0.0 % |
| `utils_conditional_swap` | 17.0 | 11.0 | 1.55 | 17.0 | 11.0 | 1.55 | 0.0 % |
| `utils_lookup_uint8_t` | 250.2 | 5.0 | 50.03 | 250.2 | 5.0 | 50.03 | 0.0 % |
| `utils_secure_zero` | 38.0 | - | - | 38.0 | - | - | 0.0 % |
| `utils_zero_not_secure` | 9.0 | - | - | 9.0 | - | - | 0.0 % |

\* the variable-time source of this pair is translated by the compiler without a leak in the tested build (see the chapter on verification of the book).

535 implementations, 190 pairs.
