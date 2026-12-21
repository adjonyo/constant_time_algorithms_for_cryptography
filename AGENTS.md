# AGENTS.md

## Build & Run

```bash
# 1. Regenerate main/main.c (required after adding tests/examples/benchmarks)
python create_main.py

# 2. Build (Release matters: the post-quantum tests are several times slower without optimisation)
mkdir -p build && cd build && cmake -DCMAKE_BUILD_TYPE=Release ../ && make

# 3. Run (from build/)
./main/ct-alg-executable test-all          # all tests
./main/ct-alg-executable test-unit          # unit tests only
./main/ct-alg-executable test-unit-binary_field  # single module
./main/ct-alg-executable example-all
./main/ct-alg-executable benchmark-all      # speed tests; test-perf is the same, test-perf-<module> one module
```

No external dependencies. Requires CMake >= 3.7 and a C compiler.

## Code Conventions

- **Return values are inverted from typical C:** source functions return `SUCCESS = 1`, `FAILURE = 0` (in `main/constants.h`). Test/example/benchmark functions return `SUCCESS = 0`, `FAILURE = 1` with `int8_t` return type.
- **Naming:** `<module>_<action>` (e.g. `binary_field_add`). Types use `_t` suffix. Macros are `UPPER_SNAKE_CASE`.
- **Function prefixes for auto-discovery:** new tests must start with `test_`, examples with `example_`, benchmarks with `benchmark_`. After adding any, re-run `create_main.py`.
- **Header guards:** `CT_ALGO_<MODULE>_H` pattern.
- **4-space indent, K&R brace style.**

## Pairs: every algorithm in two versions

The book is a good-practice guide: each algorithm is shown as a variable-time version and a constant-time version, and both live in the library.

- A constant-time function `f` whose natural implementation leaks has a sibling `f_not_constant_time` with the same signature and the same outputs, written the natural way. Its preceding comment starts with `// NOT CONSTANT TIME:` and says what leaks and through what.
- Every pair has a test (`test_<module>_..._pair`) comparing the two, exhaustively when the domain is small, and on valid and invalid inputs for decapsulation/signing.
- Functions whose obvious implementation is already constant time (XOR, NTT, hashing, ChaCha20, all of `slhdsa`) or that act on public data have no sibling.
- Variable-time functions may only be called by other variable-time functions, tests and examples.
- Every implementation, constant time or not, is a target of the Timecop/Binsec tests in `ct_tests/` (see `ct_tests/README.md`): after adding or changing a function, add or update its target in `ct_tests/targets/<module>.py`, run `python3 ct_tests/make_entry_point.py tree` (it regenerates the committed entry points of the four tools, `ct_tests/entry_points/`; the runs refuse a tree which is not up to date, `make_entry_point.py check`), then `./ct_tests/run.sh <module>` (needs Docker and the image `olivierkoffi/ct-fuzzing-toolchain:2026-12-21`, which contains the toolchain; a checkout of the toolchain in `../adjonyok-project` is used instead of the copy of the image when it exists), then `python3 ct_tests/save_harnesses.py gate build/ct <toolchain commit> <module>` (it saves the generated harnesses next to the entry points; `save_harnesses.py check` must pass before a commit), then `python3 ct_tests/make_evidence.py`.
- The statistical tools (dudect, RTLF) do not gate anything. Their input is the timing measurements saved in `ct_tests/measurements/`, collected on a dedicated machine with `ct_tests/measure_remote.sh` (never in a container or on a laptop); `./ct_tests/run_statistics.sh <module>|all` runs the two tools on the saved files, and `python3 ct_tests/make_statistical_evidence.py` generates the tables of the book. A function whose source changes must be measured again before its statistical results are quoted (see `ct_tests/measurements/README.md`).
- After adding or changing a pair, run `python3 book/make_catalogue.py` (regenerates the appendix `book/catalogue.tex` from the `NOT CONSTANT TIME` comments) and update the paired listings in the book (`style=notct` then `style=ct`).

## Architecture

Building-block modules under `src/`: `utils`, `binary_field` (GF(2^23) arithmetic), `prime_field` (256-bit Montgomery arithmetic, 2^255-19, X25519), `binary_vector_space` (Gaussian elimination, Zassenhaus, fixed-weight vectors, matrices of given rank), `polynomial_ring` (Z_q[x]/(x^256+1) with q = 3329, NTT). Post-quantum modules: `sha3` (SHA-3/SHAKE), `symmetric` (the symmetric primitives which surround the algorithms: AES-128/192/256, AES-CTR, the AES-256 CTR_DRBG of the NIST known answer tests, AES-GCM, ChaCha20-Poly1305, SHA-256/512, HMAC and HKDF), `lattice` (compression, sampling, message encoding), and one module per scheme: `mlkem`, `mldsa`, `slhdsa`, `fndsa`, `hqc`, `bike`, `classic_mceliece`. `sqisign` holds the building blocks of SQIsign 3.0 at level 1 (GF(p) and GF(p^2) for p = 3·2^324 − 1, x-only Montgomery curves, isogenies of degree 2 and 4, discrete logarithm in the 2^e-th roots of unity); it is not a signature scheme. Each module mirrors into `tests/`, `examples/` and `benchmarks/`. `main/main.c` is auto-generated by `create_main.py` — do not edit by hand.

`main/constants.h` defines `SUCCESS`/`FAILURE`/`TEST_SUCCESS`/etc. used everywhere.

## Exercises

- `exercises/` holds the exercises of the last part of the book: `text/*.tex` (included by `book/exercises.tex`; one identifier per exercise, a letter and a number, written `\begin{exercise}{R3}{2}{Title}`) and the material, one folder per chapter (`reading`, `algorithms`, `toolchain`, `compiler_explorer`, `platforms`, `measurement`). `exercises_solutions/` holds the corrections, with the same sub-folders; it is **not** part of the book, and the text of the exercises does not point to it.
- Neither folder is built by CMake or scanned by `create_main.py`. They have their own `exercises/Makefile` (`make check`; `SOLUTIONS=1` puts a file of `exercises_solutions/<series>/` in place of the file of the same name) and `exercises/ct.sh`, which runs Timecop, Binsec or the gate on their code (`EX_SOLUTIONS=1` for the corrections).
- After a change there: `python3 exercises_solutions/check.py` (text, JSON, builds, tests, sanitizers, saved assembly excerpts); `--gcc`, `--toolchain` (every recorded Timecop/Binsec/gate verdict of `exercises_solutions/toolchain_runs.json` is checked again, in Docker), `--statistics` and `--online` (Compiler Explorer) run the slower checks. A verdict, an output or an assembly excerpt quoted in an exercise or in a correction must come from a run; record it in the manifest of its kind.

## Gotchas

- `create_main.py` picks up `.DS_Store` files via `file(GLOB)`, creating phantom menu entries. Not harmful but noisy.
- Some `test_*` functions return `int` instead of `int8_t` — inconsistency in `tests/utils/test_utils.h`.
- Functions that are intentionally variable-time carry the suffix `_not_constant_time`; `binary_field_set_to_primitive_element` is still marked TODO.
- The row-reduction routines share one constant-time core (`binary_vector_space_eliminate`) which reads and writes the pivot row with full scans; do not reintroduce a direct `matrix[row]` access (Timecop and Binsec report it).
- The scheme modules take all randomness as explicit arguments (seeds, messages, random bytes); the library has no secure random generator.
- Official test vectors are embedded in the test files (ML-KEM's are in `tests/mlkem/mlkem_vectors.inc`, a `.inc` so that `create_main.py` does not scan it).
- `sqisign` has no official vectors: its expected values are generated by `python3 tests/sqisign/generate_sqisign_vectors.py` (big-integer reference in `tests/sqisign/sqisign_reference.py`), which writes `tests/sqisign/sqisign_vectors.inc` and the public data of the constant-time wrappers, `ct_tests/wrappers/ctw_sqisign_data.h`. Its source is split in four files (`sqisign_fp.c`, `sqisign_fp2.c`, `sqisign_ec.c`, `sqisign_isogeny.c`) with one public header.
- Benchmarks: every implementation has a generated benchmark (`benchmarks/<module>/benchmark_<module>_functions.c`, from `python3 benchmarks/generate_benchmarks.py`, which reads `ct_tests/targets/`), built on the harness `benchmarks/common/bench.{h,c}` (PMU cycles on Linux, wall clock on macOS, warm-up, many short samples, 5th percentile and median). See `benchmarks/README.md`. Harness functions are named `bench_*`, not `benchmark_*`, so that `create_main.py` does not take them for benchmarks. The older `benchmarks/binary_field/benchmark_binary_field.c` uses `clock()`.
- Only the sub-folders of `benchmarks/` which have a `CMakeLists.txt` are built; `benchmarks/results/` is data. The folder `local/` at the repository root is git-ignored: it holds material which is not distributed (workshop material, reference papers) and must never be committed.
- A constant-time function measured by the benchmarks must take the same time on its two input sets (`test` and `random`), unless it uses rejection sampling. A difference is a leak introduced by the compiler until proved otherwise: Apple Clang 21 turned the masked copy of `prime_field_p256_sub` into a branch, which is why the masks of `prime_field` go through a value barrier (`prime_field_mask`). Build masks with `utils_mask_uint32_t` or an equivalent barrier, never with a bare `0 - bit`.
