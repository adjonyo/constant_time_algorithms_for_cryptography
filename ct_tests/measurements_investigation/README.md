# Measurements made to look at a difference

Same format as `../measurements_controls/` (`<variant>/<module>/<target>_run<k>_measurements.csv.gz`, `index.csv`
with the columns `variant` and `run`). Same machine, same source, same toolchain and same session as
`../measurements/` (see its README for the collection, and for the table of the variants).

The eight constant-time targets are the ones which the first collection (2026-12-11) left unexplained:
`classic_mceliece_apply_control_bits`, `lattice_message_to_polynomial`, `hqc_code_encode`,
`sqisign_normalize_montgomery`, `mlkem_pke_encrypt`, `fndsa_complete_secret_key`, `classic_mceliece_encode`,
`hqc_reed_solomon_syndromes`.

| Runs | Collection | Targets | Variants |
|---|---|---|---|
| 1, 2 | `environment.txt` | the eight targets | `standard`, `aa-zero`, `aa-random`, `fixed-random`, `ones`, `rewrite-random` |
| 3, 4, 5 | `environment_2.txt` | `classic_mceliece_apply_control_bits` | `standard`, `fixed-random`, `recopy-random`, `rewrite-random` |
| 6, 7, 8, 9 | `environment_3.txt` | `classic_mceliece_apply_control_bits` | `fixed-fixed`, `recopy-random`, `aa-random` |
| 1, 2 | `environment_5.txt` (2026-12-15, source of the module `symmetric`) | `symmetric_aes_encrypt_block`, `symmetric_aes_ctr` | `standard`, `aa-zero`, `aa-random`, `recopy-random`, `fixed-fixed` |
| 1, 2 | `environment_6.txt` (2026-12-15) | `utils_lookup_uint8_t`, `slhdsa_chain`, `sqisign_fp2_sqrt` | `standard`, `aa-zero`, `aa-random`, `recopy-random`, `fixed-fixed` |
| 1, 2, 3 | `environment_4.txt` | `fndsa_fft_add`, `fndsa_fft_sub`, `fndsa_fft_mul_adjoint`, `fndsa_fft_div_self_adjoint`, `fndsa_round_and_check_norm`, `hqc_reed_solomon_encode` | `standard`, `aa-zero`, `aa-random`, `fixed-random`, `fixed-fixed`, `recopy-random` |

The six targets of the last line are the other constant-time targets which a tool reports above the noise floor
in the collection of 2026-12-14 (outside of the values which are public by design).
The two collections of 2026-12-15 were made from the working tree which contains the module `symmetric`
(digest `97515c3b65d23f86`; the functions of the other modules are unchanged, but the library is another binary).
The four collections of 2026-12-14 were made one after the other, from copies of the same working tree; the runs
of the second and of the third were renumbered when the files were put in this directory (they were runs 1 to 3
and 1 to 4 on the machine).

Two more variants are used here (`VARIANTS` in `ct_tests/measure_on_machine.py`):

| Variant | Class `static` | Class `random` |
|---|---|---|
| `recopy-random` | one random block, drawn once (as `fixed-random`) | random, each block copied out and copied back: both classes are written last by a `memcpy` of the same size |
| `fixed-fixed` | one random block, drawn once | another random block, drawn once: two different fixed inputs |

```bash
python3 ct_tests/describe_measurements.py --collection ct_tests/measurements_investigation   # one line per file
./ct_tests/run_statistics_collection.sh investigation      # dudect and RTLF: ../results_statistical/investigation.json
```

What these files show is told in the book (section "Statistical measurements") and summarised in
`../results_statistical/SUMMARY.md`. In short:

- **The harness prepares the two classes differently, and this alone is measurable.** Before a batch it fills
  the whole buffer with random bytes (a `read` of `/dev/urandom`), then writes the blocks of the class `static`
  a second time (`memset`). On the four FFT functions of FN-DSA, whose inputs are 256 bytes, the upper quantiles
  of the two classes differ by 4 to 17 ticks with the standard classes, and by the same amount when the class
  `static` is a fixed random block (`fixed-random`): the zeros are not the cause. The difference disappears
  (at most 3 ticks, as in the A/A files) as soon as the two classes are written last in the same way
  (`recopy-random`, `fixed-fixed`).
- `classic_mceliece_apply_control_bits` is about 20 ticks faster, out of 274,000, on the class `static`, with the
  zeros, with a fixed random block and with a block of 0xFF. The difference is absent between two fixed blocks
  and in the A/A files. About half of it disappears when the random blocks are written a second time
  (`rewrite-random`, `recopy-random`); the other half (8 to 13 ticks), between an input which is repeated and
  inputs which are new each time, is not explained. The experiments of `../experiments/` measure the same function
  with the performance counters, on one pair of arrays: no dependence on the content.
- `fndsa_round_and_check_norm` has two modes 7,000 ticks apart, which move from one run to the next; its A/A files
  show differences of thousands of ticks at some percentile. With the standard classes the class `static` is 5 to
  28 ticks faster in the three runs; with `recopy-random` the sign is no longer constant (+25, +8, -4).
- `utils_lookup_uint8_t`, `slhdsa_chain` and `sqisign_fp2_sqrt`, which RTLF alone reported above the noise floor on
  2026-12-14, measured again one day later: medians equal within 2 ticks with the standard classes. Nothing is
  reported on `sqisign_fp2_sqrt`; `utils_lookup_uint8_t` is not reported above the noise floor with the standard
  classes (dudect reports one `recopy-random` file, |t| = 11.1, with equal medians); `slhdsa_chain` is reported
  again by RTLF above the noise floor, with the standard classes and also with `fixed-fixed` and `recopy-random`.
- The seven other targets of the first collection, `hqc_reed_solomon_encode`, and the two targets of the module
  `symmetric` which RTLF reports above the noise floor (`symmetric_aes_encrypt_block`, `symmetric_aes_ctr`: medians of
  the two classes equal within 3 ticks in all the files), show nothing which their own A/A files do not show.

The harnesses of the variants are saved in `../entry_points/dudect/harness_variants/`. They were not copied from
the machine: they are derived from the saved harness of the target by the function which the collection script
applies (`variant_source` in `ct_tests/measure_on_machine.py`), which gives, on the control measurements, exactly
the files which were compiled on the machine.
