# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Build commands, code conventions and known gotchas live in AGENTS.md, imported here. The sections below only add what it does not cover.

@AGENTS.md

## Running

- The executable is built at `build/main/ct-alg-executable` (it only lands in a `bin/` directory after `make install`). Running it with no argument prints the menu of available selectors.
- The finest granularity is one module (`test-unit-<module>`, `example-<module>`, `benchmark-<module>`). There is no selector for a single test function; to isolate one, run its module and read the `Executing test_xxx...` line.
- The process **always exits 0**. Failures are only visible in the output: `*** FAILED ***` after a test and `=== OVERALL SCORE: N FAILURES ===` at the end. Grep for those rather than checking the exit status.
- There is no linter or formatter configured. `src/` modules compile with `-Werror`; tests, examples and benchmarks do not (and currently emit warnings).
- All tests currently pass. Running the suite under `-fsanitize=address,undefined` (pass it through `-DCMAKE_C_FLAGS`) is a quick way to catch out-of-bounds indexing in the masked algorithms.

## How the pieces fit together

**Auto-discovery is by directory name and header text, not by registration.**

- The top-level `CMakeLists.txt` globs every entry of `src/`, `tests/`, `examples/`, `benchmarks/` and calls `add_subdirectory` on it. Each directory's name becomes its CMake target: `<module>` (object library) for `src/`, and `test_<module>`, `example_<module>`, `benchmark_<module>` for the others. All `src/` object libraries are merged into one static library, which `main/` links together with every test/example/benchmark library.
- Adding a module therefore means creating `src/<module>/` with its own `CMakeLists.txt` (copy an existing one — they are identical and derive the target name from the folder), and optionally the mirrored folders under `tests/`, `examples/`, `benchmarks/`.
- `create_main.py` generates `main/main.c` by scanning the `.h` files in those mirrored folders. Any header line containing `test_`, `example_` or `benchmark_` is treated as a prototype and must match `name();` on a single line: no parameters (not even `void`), no such prefix in comments or macros other than the upper-case header guard. A line that breaks this crashes the script or generates a bad call.
- `create_main.py` must be run from the repository root (it uses relative paths) and overwrites the tracked `main/main.c`; commit the regenerated file along with the new tests.
- Includes resolve from the repository root (`#include <main/constants.h>`) or relatively between modules (`#include "../binary_field/binary_field.h"`).

**Module dependencies:** `utils` ← `binary_field` ← `binary_vector_space`; `utils` ← `polynomial_ring` ← `lattice` ← `mlkem` (which also uses `sha3`); `prime_field` is self-contained; the other scheme modules (`mldsa`, `slhdsa`, `fndsa`, `hqc`, `bike`, `classic_mceliece`) depend only on `utils` and `sha3` and carry their own arithmetic. `sqisign` depends only on `utils` (its prime has 326 bits, so it carries its own 11-word Montgomery arithmetic instead of using `prime_field`).

- `binary_field` implements GF(2^23) with reduction polynomial `x^23 + x^5 + 1`. An element is `binary_field_element_t` (two `uint16_t` words, top word masked to 7 bits); unreduced products use `binary_field_double_element_t` (four words). Multiplication is carryless multiply (schoolbook or Karatsuba) followed by `binary_field_red`. Functions write their result through the first pointer argument and return the `SUCCESS`/`FAILURE` status.
- `binary_vector_space` treats a matrix as an array of rows, each row being either a `binary_field_element_t` (up to 23 columns) or a `uint8_t` (`_uint8_t` suffixed variants, 8 columns). Functions that leak timing carry `_not_constant_time` in their name; keep that naming for any new variable-time helper.
- `prime_field` stores 256-bit integers as eight `uint32_t` words. The `p256` functions take and return values in [0, p); the `25519` functions accept and return any value below 2^256 (weak reduction) and need `prime_field_25519_reduce` before comparing or serialising. The module also has the constant-time gcd and modular inversion by division steps of Bernstein and Yang (`prime_field_gcd`, `prime_field_divsteps_inv`, and the batched `prime_field_jump_divsteps_inv`, the fastest inversion of the library): they take the modulus as an argument (odd, public), run a fixed 741 steps valid for values below 2^256, and must not be given an early exit.
- `polynomial_ring` coefficients are signed `int16_t` representatives that are not always in [0, q); check each function's comment for the range it expects and returns. `/` and `%` must not be applied to coefficients (use the Montgomery/Barrett helpers).
- `sqisign` keeps elements of GF(p), p = 3·2^324 − 1, as eleven `uint32_t` words in Montgomery representation (R = 2^352), always in [0, p); `sqisign_fp_encode`/`sqisign_fp_decode` convert to and from the canonical 41-byte form. Points are x-only `(X : Z)`, curves are `(A24 : C24) = (A + 2C : 4C)`. Differential additions need a difference which is neither the point at infinity nor `(0 : 1)`, and a chain of isogenies rejects a kernel above `(0 : 1)` (`sqisign_curve_move_four_torsion` changes the model).
- Constant-time code is built from mask primitives rather than branches: `binary_field_set_mask` / `binary_field_compute_mask` / `binary_field_conditional_assignment` and the `utils_*` comparison helpers. New secret-dependent logic should reuse these instead of `if` on secret data.

## Book

`book/` is a LaTeX book describing the algorithms in `src/`. Entry point `book/main.tex`; `introduction.tex`, then three parts: `chapters.tex` (building blocks, one chapter per module), `pqc.tex` (post-quantum algorithms; it `\input`s `lattices.tex`), `verification.tex`, `performance.tex` (benchmark machine, method, and the constant-time versus variable-time comparison; its tables `performance_summary.tex` and `performance_tables.tex` are generated by `benchmarks/make_book_tables.py` from `benchmarks/results/linux_i9-10900T_gcc13.csv`) and `practices.tex` (checklist), then the appendices `catalogue.tex` (generated by `book/make_catalogue.py`) and `evidence.tex` (generated, with `evidence_summary.tex`, `evidence_noleak.tex` and `evidence_suppressions.tex`, by `ct_tests/make_evidence.py` from `ct_tests/results/*.json`), which must not be edited by hand. Each algorithm appears as a red `style=notct` listing (the `_not_constant_time` function) followed by a green `style=ct` listing. The listings are copies of the library code, so when a function in `src/` changes, the matching listing must be updated by hand. Avoid square brackets inside `lstlisting` captions (they break the build). From `book/`:

```bash
pdflatex -output-directory=build main.tex && bibtex build/main.aux \
  && pdflatex -output-directory=build main.tex && pdflatex -output-directory=build main.tex
make4ht -d website -a debug main.tex "index=2,3"   # multi-page HTML; drop the last argument for a single page
```

`TCHES2019_3_12.pdf` at the repository root is a reference paper.
