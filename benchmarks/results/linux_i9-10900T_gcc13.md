# Benchmark results

```
Machine: Lenovo ThinkStation 30DF, Intel(R) Core(TM) i9-10900T CPU @ 1.90GHz (10 cores, hyper-threading disabled in the firmware), 32 GB
System:  Ubuntu 24.04 LTS, Linux 6.8.0-149-generic, gcc 13.3.0, glibc 2.39
Build:   commit 236cc90 for the library (src/), with the wrappers and the generated benchmarks of the working tree of 2026-12-14, cmake Release (-O3 -DNDEBUG), run on 2026-12-14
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
#   cost of one measurement      2781 ns, 111 cycles (amortised over the calls of a sample)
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
| `bike_polynomial_from_bytes` | 6334.1 | - | - | 6333.5 | - | - | 0.1 % |
| `bike_polynomial_to_bytes` | 5035.8 | - | - | 5035.6 | - | - | 0.0 % |
| `bike_polynomial_add` | 217.1 | - | - | 217.1 | - | - | 0.0 % |
| `bike_word_multiply` | 408.1 | 224.1 | 1.82 | - | - | - | 0.0 % |
| `bike_polynomial_multiply` | 2.84 M | 34.4 k | 82.36 | 2.84 M | 5.96 M | 0.48 | 0.0 % |
| `bike_polynomial_k_square` | 86.1 k | - | - | 86.1 k | - | - | 0.0 % |
| `bike_polynomial_invert` | 47.04 M | 7165.8 | 6564.23 | 47.04 M | 10.45 M | 4.50 | 0.0 % |
| `bike_polynomial_weight` | 711.7 | 430.2 | 1.65 | 711.6 | 17.1 k | 0.04 | 0.3 % |
| `bike_sample_indices` | 26.1 k | 18.5 k | 1.41 | 26.1 k | 18.5 k | 1.41 | 0.1 % |
| `bike_polynomial_set_bits` | 33.7 k | 821.0 | 41.06 | 33.7 k | 682.5 | 49.36 | 0.5 % |
| `bike_hash_h` | 529.8 k | 35.9 k | 14.76 | 529.8 k | 36.0 k | 14.73 | 0.1 % |
| `bike_hash_l` | 137.8 k | - | - | 137.9 k | - | - | 0.0 % |
| `bike_hash_k` | 67.4 k | - | - | 67.4 k | - | - | 0.0 % |
| `bike_decoder_threshold` \* | 12.0 | 8.0 | 1.50 | - | - | - | 0.0 % |
| `bike_decoder_counters_at_least` | 900.3 k | 5.58 M | 0.16 | 900.3 k | 5.58 M | 0.16 | 0.1 % |
| `bike_decode` | 108.96 M | 90.55 M | 1.20 | 108.96 M | 90.56 M | 1.20 | 0.0 % |
| `bike_keygen` | 50.22 M | 25.89 M | 1.94 | 50.22 M | 25.80 M | 1.95 | 0.0 % |
| `bike_encapsulate` | 3.59 M | 354.6 k | 10.11 | 3.59 M | 349.1 k | 10.27 | 0.1 % |
| `bike_decapsulate` | 165.66 M | 122.35 M | 1.35 | 165.72 M | 99.95 M | 1.66 | 0.0 % |

## binary_field

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `binary_field_is_zero` | 16.0 | 5.0 | 3.21 | 16.0 | 7.0 | 2.29 | 0.1 % |
| `binary_field_are_equal` | 18.1 | 6.0 | 3.01 | 18.1 | 5.0 | 3.62 | 6.3 % |
| `binary_field_set_mask` | 6.0 | - | - | - | - | - | 0.0 % |
| `binary_field_compute_mask` | 8.0 | - | - | 8.0 | - | - | 0.0 % |
| `binary_field_compute_mask_inverse` | 8.2 | - | - | 8.2 | - | - | 2.8 % |
| `binary_field_ith_coefficient` | 8.0 | - | - | 8.0 | - | - | 0.0 % |
| `binary_field_conditional_assignment` | 21.9 | 8.0 | 2.74 | 21.9 | 9.0 | 2.43 | 0.1 % |
| `binary_field_and` | 21.2 | - | - | 21.4 | - | - | 0.0 % |
| `binary_field_add` | 21.2 | - | - | 21.2 | - | - | 1.9 % |
| `binary_field_carryless_multiplication_schoolbook` \* | 242.6 | 78.8 | 3.08 | 242.6 | 78.8 | 3.08 | 0.0 % |
| `binary_field_carryless_multiplication_karatsuba` | 178.1 | - | - | 178.1 | - | - | 0.0 % |
| `binary_field_red` | 11.0 | 130.0 | 0.08 | 11.0 | 131.0 | 0.08 | 21.5 % |
| `binary_field_mul` | 189.2 | 160.3 | 1.18 | 189.1 | 162.5 | 1.16 | 0.3 % |
| `binary_field_mul_generator` | 189.7 | - | - | 189.1 | - | - | 0.1 % |
| `binary_field_carryless_squaring` | 15.8 | 9.0 | 1.75 | 16.4 | 9.0 | 1.81 | 0.0 % |
| `binary_field_sqr` | 20.1 | 124.0 | 0.16 | 20.1 | 90.2 | 0.22 | 0.0 % |
| `binary_field_square_multiply` | 4882.1 | 3042.0 | 1.60 | 4886.7 | 3041.9 | 1.61 | 0.2 % |
| `binary_field_ac_inv` | 1597.4 | - | - | 1597.2 | - | - | 0.0 % |
| `binary_field_exponentiation_inv` | 4883.8 | - | - | 4883.2 | - | - | 0.0 % |
| `binary_field_exponentiation_inv_not_constant_time` | 4519.6 | - | - | 4519.6 | - | - | 0.0 % |
| `binary_field_gcd_inv` | 667.5 | 18.0 | 37.09 | 667.6 | 873.8 | 0.76 | 0.0 % |
| `binary_field_deg` | 94.7 | 73.0 | 1.30 | 94.7 | 11.0 | 8.61 | 0.0 % |

## binary_vector_space

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `binary_vector_space_to_row_echelon_form` | 4346.4 | 481.9 | 9.02 | 4347.0 | 148.5 | 29.27 | 0.5 % |
| `binary_vector_space_to_reduced_row_echelon_form` | 4430.0 | 484.9 | 9.14 | 4435.3 | 221.1 | 20.06 | 0.8 % |
| `binary_vector_space_to_systematic_form` | 1567.0 | 66.3 | 23.63 | 1567.1 | 83.4 | 18.79 | 0.0 % |
| `binary_vector_space_rank` | 4416.2 | 471.7 | 9.36 | 4404.4 | 121.1 | 36.38 | 0.6 % |
| `binary_vector_space_to_row_echelon_form_uint8_t` | 1566.3 | - | - | 1566.4 | - | - | 0.1 % |
| `binary_vector_space_to_reduced_row_echelon_form_uint8_t` | 1646.2 | - | - | 1646.5 | - | - | 0.1 % |
| `binary_vector_space_to_systematic_form_uint8_t` | 188.2 | - | - | 188.2 | - | - | 0.1 % |
| `binary_vector_space_has_row_echelon_form_not_constant_time` | - | 245.1 | - | - | 38.0 | - | 7.3 % |
| `binary_vector_space_has_reduced_row_echelon_form_not_constant_time` | - | 895.2 | - | - | 32.5 | - | 3.0 % |
| `binary_vector_space_is_systematic_not_constant_time` | - | 27.3 | - | - | 27.3 | - | 0.0 % |
| `binary_vector_space_matrix_mul` | 754.5 | 338.1 | 2.23 | 757.1 | 385.1 | 1.97 | 0.2 % |
| `binary_vector_space_zassenhaus` | 4539.6 | 556.3 | 8.16 | 4539.2 | 246.2 | 18.43 | 0.7 % |
| `binary_vector_space_fixed_weight_support` | 226.1 | 93.5 | 2.42 | 226.4 | 101.7 | 2.23 | 0.1 % |
| `binary_vector_space_fixed_weight_support_by_rejection_not_constant_time` | - | 269.1 | - | - | 132.0 | - | 11.9 % |
| `binary_vector_space_support_to_vector` | 672.2 | 271.4 | 2.48 | 671.4 | 269.8 | 2.49 | 0.1 % |
| `binary_vector_space_hamming_weight` | 44.0 | 23.0 | 1.91 | 44.0 | 46.8 | 0.94 | 0.0 % |

## classic_mceliece

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `classic_mceliece_gf_multiply` \* | 26.0 | 35.0 | 0.74 | - | - | - | 0.1 % |
| `classic_mceliece_gf_square` | 10.0 | - | - | - | - | - | 0.0 % |
| `classic_mceliece_gf_inverse` | 323.7 | 115.6 | 2.80 | - | - | - | 0.1 % |
| `classic_mceliece_extension_multiply` | 35.8 k | - | - | 35.8 k | - | - | 0.1 % |
| `classic_mceliece_polynomial_evaluate` | 1638.1 | - | - | 1637.9 | - | - | 0.0 % |
| `classic_mceliece_sort` | 4069.6 | 214.1 | 19.01 | 4059.5 | 214.1 | 18.97 | 1.1 % |
| `classic_mceliece_control_bits` | 134.65 M | 4.90 M | 27.45 | 134.58 M | 4.98 M | 27.03 | 0.1 % |
| `classic_mceliece_apply_control_bits` | 273.9 k | 161.2 k | 1.70 | 273.9 k | 763.9 k | 0.36 | 0.2 % |
| `classic_mceliece_support` | 290.8 k | 169.8 k | 1.71 | 290.8 k | 769.2 k | 0.38 | 0.3 % |
| `classic_mceliece_irreducible` | 4.80 M | 2.26 M | 2.12 | 4.80 M | 6.75 M | 0.71 | 0.0 % |
| `classic_mceliece_field_ordering` | 1.14 M | 24.7 k | 45.93 | 1.14 M | 6.28 M | 0.18 | 0.0 % |
| `classic_mceliece_matrix_generation` | 78.39 M | 20.60 M | 3.80 | 78.99 M | 45.81 M | 1.72 | 0.7 % |
| `classic_mceliece_fixed_weight` | 363.0 k | 4513.5 | 80.42 | 362.9 k | 2450.9 | 148.08 | 0.3 % |
| `classic_mceliece_encode` | 58.8 k | 29.7 k | 1.98 | 58.8 k | 5.74 M | 0.01 | 0.6 % |
| `classic_mceliece_berlekamp_massey` | 241.1 k | 122.8 k | 1.96 | 241.1 k | 558.0 k | 0.43 | 0.3 % |
| `classic_mceliece_decode` | 35.06 M | 18.96 M | 1.85 | 35.06 M | 18.33 M | 1.91 | 0.0 % |
| `classic_mceliece_keygen` | 849.97 M | 486.22 M | 1.75 | 372.30 M | 57.50 M | 6.47 | 0.4 % |
| `classic_mceliece_encapsulate` | 440.7 k | 19.7 k | 22.36 | 440.7 k | 289.4 k | 1.52 | 0.2 % |
| `classic_mceliece_decapsulate` | 70.16 M | 37.35 M | 1.88 | 70.16 M | 36.80 M | 1.91 | 0.0 % |

## fndsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `fndsa_fpr_shift_right` \* | 58.0 | 6.0 | 9.67 | - | - | - | 0.0 % |
| `fndsa_fpr_shift_left` \* | 51.0 | 7.0 | 7.29 | - | - | - | 0.0 % |
| `fndsa_fpr_shift_right_sticky` | 67.0 | 7.0 | 9.57 | - | - | - | 0.0 % |
| `fndsa_fpr_normalize` | 66.5 | 9.0 | 7.39 | - | - | - | 0.0 % |
| `fndsa_fpr_of` | 72.4 | 10.5 | 6.89 | - | - | - | 0.0 % |
| `fndsa_fpr_scaled` | 76.0 | 10.4 | 7.28 | - | - | - | 0.0 % |
| `fndsa_fpr_rint` | 114.0 | 6.0 | 19.01 | - | - | - | 1.7 % |
| `fndsa_fpr_floor` | 66.0 | 6.0 | 11.00 | - | - | - | 7.1 % |
| `fndsa_fpr_trunc` | 64.0 | 8.0 | 8.00 | - | - | - | 4.4 % |
| `fndsa_fpr_neg` | 5.0 | - | - | - | - | - | 0.0 % |
| `fndsa_fpr_half` | 6.0 | 5.0 | 1.20 | - | - | - | 0.0 % |
| `fndsa_fpr_double` | 4.0 | 5.0 | 0.80 | - | - | - | 0.0 % |
| `fndsa_fpr_add` | 154.1 | 27.0 | 5.71 | - | - | - | 0.0 % |
| `fndsa_fpr_sub` | 155.1 | 26.0 | 5.96 | - | - | - | 6.9 % |
| `fndsa_fpr_mul` | 35.1 | 19.0 | 1.85 | - | - | - | 0.0 % |
| `fndsa_fpr_sqr` | 36.1 | 13.0 | 2.77 | - | - | - | 0.0 % |
| `fndsa_fpr_div` | 357.9 | 127.1 | 2.82 | - | - | - | 19.1 % |
| `fndsa_fpr_sqrt` | 406.0 | 198.6 | 2.04 | - | - | - | 0.0 % |
| `fndsa_fpr_is_less_than` | 8.0 | 6.0 | 1.33 | - | - | - | 0.0 % |
| `fndsa_fft` | 13.2 k | - | - | 13.2 k | - | - | 0.0 % |
| `fndsa_inverse_fft` | 13.9 k | - | - | 13.9 k | - | - | 0.0 % |
| `fndsa_fft_neg` | 74.5 | - | - | 74.5 | - | - | 0.3 % |
| `fndsa_fft_adjoint` | 46.5 | - | - | 46.5 | - | - | 0.0 % |
| `fndsa_fft_add` | 2537.5 | - | - | 2538.0 | - | - | 0.0 % |
| `fndsa_fft_sub` | 2539.0 | - | - | 2539.5 | - | - | 0.0 % |
| `fndsa_fft_mul` | 3689.5 | - | - | 3691.2 | - | - | 0.0 % |
| `fndsa_fft_mul_adjoint` | 3713.4 | - | - | 3714.0 | - | - | 0.0 % |
| `fndsa_fft_div_self_adjoint` | 3514.2 | - | - | 3526.8 | - | - | 0.0 % |
| `fndsa_fft_mul_constant` | 630.2 | - | - | 630.9 | - | - | 0.0 % |
| `fndsa_fft_ldl` | 6664.9 | - | - | 6666.6 | - | - | 0.0 % |
| `fndsa_fft_split` | 4437.4 | - | - | 4437.5 | - | - | 0.1 % |
| `fndsa_fft_merge` | 4371.3 | - | - | 4371.4 | - | - | 0.0 % |
| `fndsa_mod_q_reduce` \* | 11.0 | 7.7 | 1.43 | - | - | - | 0.0 % |
| `fndsa_mod_q_add` \* | 30.1 | 26.0 | 1.16 | - | - | - | 0.2 % |
| `fndsa_mod_q_sub` \* | 29.4 | 24.0 | 1.22 | - | - | - | 3.9 % |
| `fndsa_mod_q_mul` \* | 33.1 | 26.1 | 1.27 | - | - | - | 0.1 % |
| `fndsa_mod_q_inverse` | 510.6 | 159.7 | 3.20 | - | - | - | 0.1 % |
| `fndsa_mod_q_center` \* | 18.6 | 17.0 | 1.10 | - | - | - | 0.1 % |
| `fndsa_ntt` | 59.7 k | - | - | 59.7 k | - | - | 0.1 % |
| `fndsa_inverse_ntt` | 58.8 k | - | - | 58.8 k | - | - | 0.0 % |
| `fndsa_decode_secret_key` | 13.5 k | 5.0 | 2701.99 | 13.5 k | 4.0 | 3377.41 | 0.0 % |
| `fndsa_encode_secret_key` | 11.7 k | 5361.6 | 2.18 | 11.7 k | 14.5 | 804.94 | 0.1 % |
| `fndsa_complete_secret_key` | 503.1 k | 162.8 k | 3.09 | 503.2 k | 328.0 k | 1.53 | 0.1 % |
| `fndsa_sampler_init` | 228.5 | - | - | 228.4 | - | - | 0.4 % |
| `fndsa_sampler_init_with_random_bytes` | 44.0 | - | - | 44.0 | - | - | 8.3 % |
| `fndsa_sampler_base` | 105.4 | 119.5 | 0.88 | 105.4 | 75.5 | 1.40 | 2.9 % |
| `fndsa_sampler_bernoulli_exp` | 1157.6 | 742.1 | 1.56 | 1157.3 | 707.8 | 1.64 | 1.4 % |
| `fndsa_sampler_z` | 2237.1 | 1270.0 | 1.76 | 5179.2 | 918.2 | 5.64 | 0.7 % |
| `fndsa_round_and_check_norm` | 118.4 k | 6162.2 | 19.21 | 118.4 k | 18.0 | 6575.81 | 0.7 % |
| `fndsa_sign` | 26.34 M | 24.16 M | 1.09 | 26.46 M | 24.13 M | 1.10 | 0.0 % |
| `fndsa_sign_with_sampler` | 26.33 M | 24.16 M | 1.09 | 26.33 M | 24.11 M | 1.09 | 0.0 % |
| `fndsa_solve_ntru_not_constant_time` | - | 211.89 M | - | - | 211.88 M | - | 0.1 % |
| `fndsa_keygen_not_constant_time` | - | 416.47 M | - | - | 420.22 M | - | 0.1 % |

## hqc

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `hqc_gf256_multiply` | 72.8 | 6.0 | 12.12 | - | - | - | 0.0 % |
| `hqc_gf256_inverse` | 676.7 | 6.0 | 112.79 | - | - | - | 0.5 % |
| `hqc_carryless_multiply_word` | 647.8 | 224.1 | 2.89 | - | - | - | 0.1 % |
| `hqc_vector_add` | 301.1 | - | - | 300.6 | - | - | 0.1 % |
| `hqc_vector_multiply` | 12.40 M | 53.8 k | 230.53 | 12.41 M | 12.03 M | 1.03 | 0.0 % |
| `hqc_vector_from_bytes` | 9083.2 | - | - | 9085.5 | - | - | 0.1 % |
| `hqc_vector_to_bytes` | 7208.7 | - | - | 7209.8 | - | - | 0.0 % |
| `hqc_reduce_modulo_n` \* | 13.0 | 4.0 | 3.25 | - | - | - | 0.0 % |
| `hqc_vector_from_support` | 189.3 k | 547.2 | 345.84 | 189.3 k | 421.1 | 449.39 | 0.5 % |
| `hqc_sample_fixed_weight_with_rejection` | 140.9 k | 6306.0 | 22.34 | 141.9 k | 6306.5 | 22.50 | 2.9 % |
| `hqc_sample_fixed_weight` | 117.2 k | 10.6 k | 11.00 | 117.2 k | 10.6 k | 11.09 | 1.0 % |
| `hqc_reed_solomon_encode` | 33.8 k | 288.4 | 117.28 | 33.8 k | 1652.7 | 20.47 | 0.1 % |
| `hqc_reed_solomon_syndromes` | 83.4 k | 1848.6 | 45.10 | 83.4 k | 15.0 k | 5.55 | 0.1 % |
| `hqc_reed_solomon_error_locator` | 67.7 k | 678.1 | 99.85 | 67.7 k | 2786.8 | 24.30 | 0.3 % |
| `hqc_reed_solomon_decode` | 209.8 k | 1884.0 | 111.37 | 210.0 k | 23.5 k | 8.93 | 3.0 % |
| `hqc_reed_muller_encode` | 1822.4 | 558.1 | 3.27 | 1824.5 | 552.5 | 3.30 | 0.0 % |
| `hqc_reed_muller_decode` | 198.7 k | 132.4 k | 1.50 | 198.7 k | 136.7 k | 1.45 | 0.0 % |
| `hqc_code_encode` | 35.7 k | 851.1 | 41.90 | 35.7 k | 2227.1 | 16.01 | 0.0 % |
| `hqc_code_decode` | 408.8 k | 129.4 k | 3.16 | 408.9 k | 155.0 k | 2.64 | 0.1 % |
| `hqc_pke_keygen` | 13.03 M | 268.1 k | 48.61 | 13.03 M | 269.8 k | 48.28 | 0.1 % |
| `hqc_pke_encrypt` | 25.59 M | 475.1 k | 53.85 | 25.59 M | 465.9 k | 54.93 | 0.1 % |
| `hqc_pke_decrypt` | 13.10 M | 341.2 k | 38.40 | 13.10 M | 340.7 k | 38.46 | 0.0 % |
| `hqc_kem_keygen` | 13.03 M | 274.2 k | 47.54 | 13.03 M | 273.3 k | 47.69 | 0.1 % |
| `hqc_kem_encapsulate` | 25.68 M | 563.4 k | 45.58 | 25.68 M | 560.0 k | 45.85 | 0.0 % |
| `hqc_kem_decapsulate` | 142.67 M | 41.20 M | 3.46 | 142.66 M | 41.22 M | 3.46 | 0.0 % |

## lattice

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `lattice_compress` \* | 14.3 | 15.5 | 0.93 | - | - | - | 0.1 % |
| `lattice_decompress` | 6.0 | - | - | - | - | - | 0.0 % |
| `lattice_message_to_polynomial` \* | 1485.1 | 325.2 | 4.57 | 1485.0 | 325.2 | 4.57 | 0.3 % |
| `lattice_polynomial_to_message` \* | 1091.7 | 1083.6 | 1.01 | 1104.9 | 1077.6 | 1.03 | 0.6 % |
| `lattice_sample_centered_binomial` | 497.6 | 429.6 | 1.16 | 497.6 | 431.1 | 1.15 | 0.5 % |
| `lattice_sample_centered_binomial_eta3` | 772.2 | 589.6 | 1.31 | 772.2 | 589.6 | 1.31 | 0.0 % |
| `lattice_sample_gaussian` | 10.0 | 19.0 | 0.53 | - | - | - | 0.0 % |
| `lattice_implicit_rejection` | 1576.2 | 1459.3 | 1.08 | 1576.1 | 13.0 | 121.24 | 0.8 % |

## mldsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `mldsa_montgomery_reduce` | 5.0 | - | - | - | - | - | 0.0 % |
| `mldsa_reduce` | 6.0 | - | - | - | - | - | 0.0 % |
| `mldsa_freeze` \* | 4.1 | 5.0 | 0.82 | - | - | - | 0.0 % |
| `mldsa_center` \* | 6.0 | 6.0 | 1.00 | - | - | - | 0.0 % |
| `mldsa_ntt` | 6991.9 | - | - | 6952.5 | - | - | 0.3 % |
| `mldsa_inverse_ntt` | 8374.2 | - | - | 8377.0 | - | - | 0.3 % |
| `mldsa_pointwise_multiply` | 1122.9 | - | - | 1121.6 | - | - | 0.5 % |
| `mldsa_power2round` | 4.1 | 7.0 | 0.58 | - | - | - | 0.0 % |
| `mldsa_decompose` | 18.0 | 40.0 | 0.45 | - | - | - | 0.0 % |
| `mldsa_make_hint` | 25.0 | 77.0 | 0.32 | - | - | - | 0.0 % |
| `mldsa_check_norm` | 198.1 | 481.5 | 0.41 | 198.1 | 8.0 | 24.76 | 0.9 % |
| `mldsa_mod_5` \* | 6.0 | 4.1 | 1.47 | - | - | - | 0.0 % |
| `mldsa_coefficient_from_half_byte` \* | 13.0 | 17.0 | 0.76 | - | - | - | 0.0 % |
| `mldsa_sample_in_ball` | 73.1 k | 4811.1 | 15.19 | 73.1 k | 4843.3 | 15.08 | 0.2 % |
| `mldsa_keygen_internal` | 1.21 M | 1.22 M | 0.99 | 1.21 M | 1.22 M | 0.99 | 0.2 % |
| `mldsa_sign_internal` | 2.21 M | 2.03 M | 1.09 | 2.78 M | 2.05 M | 1.36 | 0.1 % |
| `mldsa_sign` | 5.66 M | 4.55 M | 1.24 | 5.07 M | 1.67 M | 3.04 | 0.2 % |

## mlkem

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `mlkem_byte_encode` | 1553.6 | - | - | 1553.5 | - | - | 0.1 % |
| `mlkem_byte_decode` | 1800.5 | - | - | 1800.7 | - | - | 0.0 % |
| `mlkem_sample_noise` | 5183.5 | - | - | 5208.9 | - | - | 0.1 % |
| `mlkem_pke_keygen` | 251.2 k | - | - | 251.1 k | - | - | 0.1 % |
| `mlkem_pke_encrypt` | 274.3 k | - | - | 274.3 k | - | - | 0.1 % |
| `mlkem_pke_decrypt` | 47.6 k | - | - | 47.6 k | - | - | 0.1 % |
| `mlkem_keygen_internal` | 291.0 k | 291.5 k | 1.00 | 293.0 k | 293.9 k | 1.00 | 0.1 % |
| `mlkem_encaps_internal` | 319.1 k | 318.0 k | 1.00 | 318.8 k | 318.1 k | 1.00 | 0.1 % |
| `mlkem_decaps_internal` | 410.9 k | 369.9 k | 1.11 | 411.0 k | 406.9 k | 1.01 | 0.1 % |
| `mlkem_decaps_internal__invalid_ciphertext` | 411.1 k | 408.0 k | 1.01 | 411.0 k | 406.7 k | 1.01 | 0.1 % |

## polynomial_ring

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `polynomial_ring_montgomery_reduce` \* | 7.0 | 6.0 | 1.17 | - | - | - | 1.1 % |
| `polynomial_ring_barrett_reduce` | 5.0 | 7.0 | 0.71 | - | - | - | 0.0 % |
| `polynomial_ring_to_positive` \* | 5.0 | 4.1 | 1.23 | - | - | - | 0.0 % |
| `polynomial_ring_coefficient_mul` \* | 7.1 | 7.0 | 1.01 | - | - | - | 0.0 % |
| `polynomial_ring_add` | 512.1 | - | - | 514.9 | - | - | 0.4 % |
| `polynomial_ring_sub` | 514.8 | - | - | 515.1 | - | - | 0.5 % |
| `polynomial_ring_reduce` | 243.3 | - | - | 236.4 | - | - | 0.4 % |
| `polynomial_ring_to_canonical` | 283.9 | - | - | 284.0 | - | - | 0.1 % |
| `polynomial_ring_ntt` | 3555.6 | - | - | 3554.3 | - | - | 0.4 % |
| `polynomial_ring_inverse_ntt` | 5437.9 | - | - | 5438.1 | - | - | 0.1 % |
| `polynomial_ring_mul_ntt_domain` | 2498.6 | - | - | 2498.4 | - | - | 0.0 % |
| `polynomial_ring_mul` | 15.6 k | - | - | 15.6 k | - | - | 0.2 % |
| `polynomial_ring_are_equal` | 79.0 | 370.2 | 0.21 | 86.5 | 6.0 | 14.42 | 1.2 % |
| `polynomial_ring_mul_schoolbook` | 333.1 k | 2020.5 | 164.86 | 333.1 k | 356.9 k | 0.93 | 0.2 % |
| `polynomial_ring_cyclic_mul` \* | 234.4 | 234.4 | 1.00 | - | - | - | 0.0 % |
| `polynomial_ring_cyclic_mul_sparse_not_constant_time` | - | 28.5 | - | - | 28.5 | - | 0.1 % |

## prime_field

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `prime_field_add_words` | 17.0 | - | - | 17.0 | - | - | 0.0 % |
| `prime_field_sub_words` | 17.5 | - | - | 17.5 | - | - | 0.0 % |
| `prime_field_from_bytes` | 52.0 | - | - | 52.0 | - | - | 0.0 % |
| `prime_field_to_bytes` | 44.0 | - | - | 44.0 | - | - | 0.0 % |
| `prime_field_conditional_copy` | 9.0 | 7.3 | 1.23 | 9.0 | 7.0 | 1.29 | 0.0 % |
| `prime_field_conditional_swap` | 11.0 | 7.0 | 1.57 | 11.0 | 7.2 | 1.53 | 1.3 % |
| `prime_field_is_zero` | 7.0 | 8.0 | 0.88 | 7.0 | 6.0 | 1.17 | 0.0 % |
| `prime_field_are_equal` | 8.0 | 9.0 | 0.89 | 8.0 | 7.0 | 1.14 | 0.0 % |
| `prime_field_is_less_than_not_constant_time` | - | 12.0 | - | - | 7.3 | - | 0.0 % |
| `prime_field_p256_add` | 91.0 | 21.0 | 4.33 | 91.0 | 21.0 | 4.33 | 0.3 % |
| `prime_field_p256_sub` | 94.6 | 21.0 | 4.50 | 94.0 | 29.0 | 3.24 | 0.2 % |
| `prime_field_p256_montgomery_mul` | 317.0 | 279.3 | 1.14 | 317.0 | 279.4 | 1.13 | 0.0 % |
| `prime_field_p256_mul` | 635.5 | 561.1 | 1.13 | 635.3 | 589.0 | 1.08 | 0.1 % |
| `prime_field_p256_to_montgomery` | 316.9 | - | - | 316.9 | - | - | 0.0 % |
| `prime_field_p256_from_montgomery` | 319.8 | - | - | 319.8 | - | - | 0.1 % |
| `prime_field_p256_inv` | 122.2 k | - | - | 122.1 k | - | - | 0.0 % |
| `prime_field_25519_add` | 38.0 | 22.0 | 1.73 | 38.9 | 22.0 | 1.77 | 0.1 % |
| `prime_field_25519_sub` | 39.8 | 23.0 | 1.73 | 39.9 | 23.0 | 1.73 | 0.0 % |
| `prime_field_25519_mul` | 201.1 | 172.0 | 1.17 | 201.1 | 191.1 | 1.05 | 0.0 % |
| `prime_field_25519_reduce` | 52.4 | 15.0 | 3.49 | 52.4 | 23.0 | 2.28 | 0.0 % |
| `prime_field_25519_inv` | 103.3 k | - | - | 103.3 k | - | - | 0.0 % |
| `prime_field_25519_pow` | 105.5 k | 51.9 k | 2.03 | 105.5 k | 79.2 k | 1.33 | 0.0 % |
| `prime_field_gcd` | 45.7 k | 88.0 | 519.19 | 45.7 k | 13.6 k | 3.37 | 0.0 % |
| `prime_field_divsteps_inv` | 218.1 k | 37.0 | 5893.73 | 218.1 k | 93.9 k | 2.32 | 0.0 % |
| `prime_field_jump_divsteps_inv` | 25.0 k | 37.0 | 675.32 | 25.0 k | 94.9 k | 0.26 | 0.0 % |
| `prime_field_p256_divsteps_inv` | 25.0 k | 37.0 | 675.35 | 25.0 k | 94.8 k | 0.26 | 0.0 % |
| `prime_field_25519_divsteps_inv` | 25.1 k | 77.0 | 325.59 | 25.1 k | 93.5 k | 0.27 | 0.0 % |
| `prime_field_x25519` | 714.8 k | 652.9 k | 1.09 | 714.9 k | 652.9 k | 1.09 | 0.1 % |
| `prime_field_conditional_copy_blinded` | 30.5 | - | - | 30.5 | - | - | 0.0 % |
| `prime_field_conditional_swap_blinded` | 45.8 | - | - | 45.8 | - | - | 0.2 % |
| `prime_field_x25519_blinded` | 732.5 k | - | - | 732.5 k | - | - | 0.0 % |

## sha3

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sha3_keccak_f1600` | 3702.9 | - | - | 3703.0 | - | - | 0.0 % |
| `sha3_256` | 4189.6 | - | - | 4189.5 | - | - | 0.0 % |
| `sha3_384` | 4245.6 | - | - | 4245.4 | - | - | 0.0 % |
| `sha3_512` | 4311.1 | - | - | 4310.9 | - | - | 0.0 % |
| `sha3_shake128` | 4316.9 | - | - | 4317.2 | - | - | 0.0 % |
| `sha3_shake256` | 4317.5 | - | - | 4317.1 | - | - | 0.0 % |

## slhdsa

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `slhdsa_prf` | 4407.8 | - | - | 4407.4 | - | - | 0.0 % |
| `slhdsa_f` | 4397.6 | - | - | 4398.8 | - | - | 0.0 % |
| `slhdsa_h` | 4485.2 | - | - | 4484.5 | - | - | 0.0 % |
| `slhdsa_t` | 21.8 k | - | - | 21.8 k | - | - | 0.0 % |
| `slhdsa_base_2b` | 190.1 | - | - | 190.1 | - | - | 0.0 % |
| `slhdsa_base_2b_reference` | 850.7 | - | - | 851.5 | - | - | 0.1 % |
| `slhdsa_wots_message_to_digits` | 87.1 | - | - | 87.2 | - | - | 0.8 % |
| `slhdsa_chain` | 65.7 k | - | - | 65.7 k | - | - | 0.0 % |
| `slhdsa_wots_pk_gen` | 2.47 M | - | - | 2.47 M | - | - | 0.0 % |
| `slhdsa_wots_sign` | 1.27 M | - | - | 1.27 M | - | - | 0.0 % |
| `slhdsa_xmss_node` | 19.80 M | - | - | 19.80 M | - | - | 0.0 % |
| `slhdsa_xmss_sign` | 18.58 M | - | - | 18.58 M | - | - | 0.0 % |
| `slhdsa_fors_sk_gen` | 4401.4 | - | - | 4400.8 | - | - | 0.0 % |
| `slhdsa_fors_node` | 48.7 k | - | - | 48.7 k | - | - | 0.0 % |
| `slhdsa_fors_sign` | 26.85 M | - | - | 26.85 M | - | - | 0.0 % |
| `slhdsa_keygen_internal` | 19.80 M | - | - | 19.80 M | - | - | 0.0 % |
| `slhdsa_ht_sign` | 434.19 M | - | - | 434.33 M | - | - | 0.0 % |
| `slhdsa_sign_internal` | 482.20 M | - | - | 482.29 M | - | - | 0.0 % |
| `slhdsa_sign` | 482.66 M | - | - | 482.15 M | - | - | 0.0 % |

## sqisign

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sqisign_fp_add` | 80.0 | 27.0 | 2.96 | 80.0 | 27.0 | 2.96 | 0.0 % |
| `sqisign_fp_sub` | 78.0 | 27.5 | 2.84 | 78.0 | 41.0 | 1.90 | 0.0 % |
| `sqisign_fp_neg` | 83.0 | 18.0 | 4.61 | 82.9 | 15.0 | 5.53 | 0.0 % |
| `sqisign_fp_mul` | 586.9 | 554.5 | 1.06 | 585.2 | 554.4 | 1.06 | 0.6 % |
| `sqisign_fp_sqr` | 587.5 | - | - | 587.7 | - | - | 0.1 % |
| `sqisign_fp_to_montgomery` | 587.7 | - | - | 586.9 | - | - | 0.1 % |
| `sqisign_fp_from_montgomery` | 591.4 | - | - | 591.0 | - | - | 0.4 % |
| `sqisign_fp_set_small` | 585.6 | - | - | - | - | - | 0.5 % |
| `sqisign_fp_encode` | 732.9 | - | - | 732.8 | - | - | 0.2 % |
| `sqisign_fp_decode` | 815.8 | - | - | 816.1 | - | - | 0.1 % |
| `sqisign_fp_is_zero` | 8.0 | 9.0 | 0.89 | 8.0 | 8.0 | 1.00 | 0.0 % |
| `sqisign_fp_are_equal` | 10.5 | 13.0 | 0.81 | 10.0 | 7.0 | 1.43 | 0.2 % |
| `sqisign_fp_conditional_copy` | 17.0 | 22.0 | 0.77 | 17.0 | 22.0 | 0.77 | 0.0 % |
| `sqisign_fp_conditional_swap` | 20.0 | 22.0 | 0.91 | 20.0 | 22.0 | 0.91 | 0.0 % |
| `sqisign_fp_exp3div4` | 195.5 k | - | - | 195.5 k | - | - | 0.0 % |
| `sqisign_fp_inv` | 197.3 k | 680.9 | 289.81 | 197.3 k | 23.5 k | 8.39 | 0.2 % |
| `sqisign_fp_is_square` | 196.8 k | 604.6 | 325.43 | 196.7 k | 11.8 k | 16.68 | 0.1 % |
| `sqisign_fp_sqrt` | 196.1 k | - | - | 196.1 k | - | - | 0.0 % |
| `sqisign_fp2_add` | 161.8 | - | - | 161.9 | - | - | 0.1 % |
| `sqisign_fp2_sub` | 159.9 | - | - | 159.9 | - | - | 0.0 % |
| `sqisign_fp2_mul` | 2150.3 | - | - | 2149.2 | - | - | 0.1 % |
| `sqisign_fp2_neg` | 166.1 | - | - | 166.6 | - | - | 0.2 % |
| `sqisign_fp2_conjugate` | 100.9 | - | - | 100.9 | - | - | 0.1 % |
| `sqisign_fp2_sqr` | 1407.8 | - | - | 1408.1 | - | - | 0.2 % |
| `sqisign_fp2_inv` | 199.7 k | - | - | 199.7 k | - | - | 0.0 % |
| `sqisign_fp2_set_small` | 1178.8 | - | - | - | - | - | 0.1 % |
| `sqisign_fp2_is_zero` | 18.0 | - | - | 18.0 | - | - | 0.0 % |
| `sqisign_fp2_are_equal` | 23.0 | - | - | 23.0 | - | - | 0.0 % |
| `sqisign_fp2_conditional_copy` | 40.5 | - | - | 40.5 | - | - | 0.0 % |
| `sqisign_fp2_conditional_swap` | 42.0 | - | - | 42.0 | - | - | 0.0 % |
| `sqisign_fp2_is_square` | 198.6 k | - | - | 198.6 k | - | - | 0.0 % |
| `sqisign_fp2_sqrt` | 395.1 k | 197.9 k | 2.00 | 395.0 k | 396.0 k | 1.00 | 0.0 % |
| `sqisign_fp2_is_less_than` | 2437.3 | 2407.7 | 1.01 | 2437.8 | 1187.9 | 2.05 | 0.4 % |
| `sqisign_fp2_encode` | 1473.8 | - | - | 1475.9 | - | - | 0.2 % |
| `sqisign_fp2_decode` | 1572.6 | - | - | 1573.9 | - | - | 0.1 % |
| `sqisign_fp2_dlog_2e` | 10.23 M | 7.41 M | 1.38 | 10.23 M | 8.88 M | 1.15 | 0.0 % |
| `sqisign_fp2_dlog_2e_6_bits` | 83.8 k | 68.5 k | 1.22 | 83.8 k | 68.5 k | 1.22 | 0.0 % |
| `sqisign_curve_from_a` | 2536.7 | - | - | 2542.7 | - | - | 0.2 % |
| `sqisign_curve_to_a` | 202.4 k | - | - | 202.4 k | - | - | 0.0 % |
| `sqisign_curve_normalize` | 203.1 k | - | - | 203.1 k | - | - | 0.0 % |
| `sqisign_curve_is_valid` | 2689.8 | 1432.9 | 1.88 | 2690.7 | 1433.2 | 1.88 | 0.2 % |
| `sqisign_curve_j_invariant` | 214.8 k | - | - | 214.8 k | - | - | 0.0 % |
| `sqisign_curve_has_point_with_x` | 207.7 k | - | - | 207.7 k | - | - | 0.0 % |
| `sqisign_point_from_x` | 1193.7 | - | - | 1197.0 | - | - | 0.3 % |
| `sqisign_point_normalize` | 204.1 k | - | - | 204.1 k | - | - | 0.0 % |
| `sqisign_point_is_infinity` | 22.4 | - | - | 22.4 | - | - | 0.1 % |
| `sqisign_point_are_equal` | 4412.7 | 42.0 | 105.04 | 4411.8 | 4365.6 | 1.01 | 0.1 % |
| `sqisign_point_conditional_copy` | 74.0 | - | - | 74.0 | - | - | 0.5 % |
| `sqisign_point_conditional_swap` | 87.0 | - | - | 87.0 | - | - | 0.2 % |
| `sqisign_point_has_order_two` | 12.1 k | - | - | 12.1 k | - | - | 0.0 % |
| `sqisign_point_has_order_four` | 24.1 k | - | - | 24.1 k | - | - | 0.0 % |
| `sqisign_xdbl` | 12.1 k | - | - | 12.1 k | - | - | 0.0 % |
| `sqisign_xadd` | 12.4 k | - | - | 12.4 k | - | - | 0.0 % |
| `sqisign_xdbladd` | 24.2 k | - | - | 24.2 k | - | - | 0.0 % |
| `sqisign_xdbl_iter` | 60.3 k | - | - | 60.2 k | - | - | 0.0 % |
| `sqisign_ladder` | 7.84 M | 7.83 M | 1.00 | 7.84 M | 7.83 M | 1.00 | 0.0 % |
| `sqisign_ladder_4_bits` | 111.7 k | 111.4 k | 1.00 | 111.7 k | 111.4 k | 1.00 | 0.0 % |
| `sqisign_ladder3pt` | 7.87 M | 7.83 M | 1.00 | 7.87 M | 7.83 M | 1.00 | 0.0 % |
| `sqisign_ladder3pt_4_bits` | 109.7 k | 109.2 k | 1.00 | 109.6 k | 109.2 k | 1.00 | 0.0 % |
| `sqisign_biscalar_mul` | 12.20 M | 27.4 k | 445.17 | 12.20 M | 8.28 M | 1.47 | 0.0 % |
| `sqisign_biscalar_mul_2_bits` | 103.1 k | 27.4 k | 3.76 | 103.0 k | 75.7 k | 1.36 | 0.1 % |
| `sqisign_isogeny2_codomain` | 3009.4 | - | - | 3009.5 | - | - | 0.0 % |
| `sqisign_isogeny2_eval` | 9606.6 | - | - | 9610.8 | - | - | 0.1 % |
| `sqisign_isogeny4_codomain` | 7360.9 | - | - | 7360.3 | - | - | 0.0 % |
| `sqisign_isogeny4_eval` | 16.7 k | - | - | 16.7 k | - | - | 0.0 % |
| `sqisign_normalize_montgomery` | 251.3 k | 19.4 k | 12.95 | 251.3 k | 631.9 k | 0.40 | 0.0 % |
| `sqisign_curve_move_four_torsion` | 31.1 k | - | - | 31.1 k | - | - | 0.0 % |
| `sqisign_isogeny_chain` | 36.25 M | 36.62 M | 0.99 | 36.25 M | 36.62 M | 0.99 | 0.0 % |

## utils

| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |
|---|---:|---:|---:|---:|---:|---:|---:|
| `constant_time_memcmp` | 67.0 | 59.5 | 1.13 | 67.0 | 6.0 | 11.17 | 2.6 % |
| `utils_value_barrier_uint32_t` | 5.0 | - | - | - | - | - | 0.0 % |
| `utils_mask_uint32_t` \* | 4.0 | 4.0 | 1.00 | - | - | - | 0.0 % |
| `utils_select_uint32_t` \* | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `utils_is_zero_uint16_t` \* | 14.0 | 5.0 | 2.80 | - | - | - | 0.0 % |
| `utils_is_zero_uint32_t` \* | 4.0 | 4.0 | 1.00 | - | - | - | 0.0 % |
| `utils_are_equal_uint32_t` \* | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `utils_is_less_than_uint32_t` \* | 5.0 | 4.0 | 1.25 | - | - | - | 0.0 % |
| `utils_is_greater_than_uint8_t` \* | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `utils_is_greater_than_uint16_t` \* | 5.0 | 4.0 | 1.25 | - | - | - | 0.0 % |
| `utils_constant_time_conditional_assignment` \* | 5.0 | 5.0 | 1.00 | - | - | - | 0.0 % |
| `utils_conditional_copy` | 15.0 | 15.0 | 1.00 | 15.0 | 12.0 | 1.25 | 0.0 % |
| `utils_conditional_swap` | 17.0 | 12.0 | 1.42 | 17.0 | 11.0 | 1.55 | 0.0 % |
| `utils_lookup_uint8_t` | 250.0 | 5.0 | 50.01 | 250.1 | 5.0 | 50.01 | 0.0 % |
| `utils_secure_zero` | 33.0 | - | - | 33.0 | - | - | 0.0 % |
| `utils_zero_not_secure` | 8.0 | - | - | 8.0 | - | - | 0.0 % |

\* the variable-time source of this pair is translated by the compiler without a leak in the tested build (see the chapter on verification of the book).

535 implementations, 190 pairs.
