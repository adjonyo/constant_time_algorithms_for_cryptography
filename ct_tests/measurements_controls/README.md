# A/A control measurements

Timing measurements in which the two classes are the same: collected like the measurements of the targets
(`../measurements/README.md`: same machine, same session, same source, same toolchain, same sizes, same core),
with one statement of the harness changed so that both classes get the same kind of input.

| Variant | Class `static` | Class `random` |
|---|---|---|
| `aa-zero` | all zero | all zero |
| `aa-random` | random | random |

Seventeen constant-time functions, chosen by their median only (from 65 ticks to 550,000, all with a complete
collection of 100,899 measurements), each variant three times: 102 files,
`<variant>/<module>/<target>_run<k>_measurements.csv.gz`. `index.csv` lists them (columns of
`../measurements/index.csv`, plus `variant` and `run`).

No function can have a timing which depends on the class in these files: the class is a label drawn at random.
What difference they show between the quantiles of the two classes is the noise floor of the measurement process.
`python3 ct_tests/make_delta.py` reads this directory and writes `../rtlf_delta.json`: the rule, its value, and the
difference of each file. The list of the functions and a first rule were fixed before the collection; the first
rule had to be replaced when the controls were seen, before any verdict was computed (see the docstring of
`make_delta.py`): four files show a difference of 203 to 1221 ticks between two identical classes, because the
measurements of `mlkem_byte_decode` and of `bike_polynomial_set_bits` have several modes.
`./ct_tests/run_statistics_collection.sh controls` runs dudect and RTLF on these files
(`../results_statistical/controls.json`): what the tools report when there is nothing to find.
`python3 ct_tests/describe_measurements.py --collection ct_tests/measurements_controls` prints one line per file.

Command, on the machine (see `../measure_remote.sh again`):

```bash
python3 repo/ct_tests/measure_on_machine.py . --core 3 --cap 60 --out controls --variants aa-zero aa-random --repeat 3 \
    --targets fndsa_fpr_neg polynomial_ring_barrett_reduce lattice_compress utils_secure_zero fndsa_fpr_scaled \
    binary_field_mul_generator classic_mceliece_gf_inverse sqisign_fp_encode mlkem_byte_decode classic_mceliece_sort \
    mldsa_ntt slhdsa_f prime_field_jump_divsteps_inv bike_polynomial_set_bits prime_field_25519_inv \
    sqisign_fp_is_square sqisign_fp2_sqrt
```
