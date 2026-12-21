# Exercises

The exercises of the book (part "Exercises") and the material they use. The statements are printed in the
book; this folder holds the code which the reader reads, compiles, tests and gives to the tools.

## Layout

| Path | Chapter of the book | Content |
|---|---|---|
| `text/` | | the LaTeX source of the six chapters, included by `book/exercises.tex` |
| `reading/` | Reading code (R) | one short C function for each exercise: is it constant time? |
| `algorithms/` | The algorithms of the book (A) | variable-time references (`*_reference.c`), the functions to rewrite in constant time, their tests, and the entry points of the toolchain for them |
| `toolchain/` | The toolchain (T) | entry points and policies to run, to complete or to correct, and the functions which are specific to this chapter |
| `compiler_explorer/` | Reading the assembly with Compiler Explorer (G) | snippets to paste into https://godbolt.org |
| `platforms/` | Platforms and compilers (P) | snippets to compile for several processors and with several compilers |
| `measurement/` | Timing measurements (M) | scripts which read the settings of a Linux machine, and small measurement programs |
| `common/` | | toy primitives (a hash, a stream, a MAC: not cryptographic) used by several exercises |
| `ct.sh`, `tools/` | | runs Timecop, Binsec or the gate of the ct-fuzzing-toolchain on the code of this folder |
| `Makefile` | | builds everything and runs the tests |
| `check.py` | | checks the folder: text, JSON files, build, tests, sanitizers |

An exercise is named by a letter and a number (R6, A14, T3, ...). Its files start with the same identifier in
lower case, on two digits: `reading/r06_scalar_mul.c`, `algorithms/a14_kem_decaps.c`,
`toolchain/entry_points/t03_scalar_mul.json`.

## Requirements

| For | You need |
|---|---|
| all the chapters | a C compiler (gcc or clang), `make`, Python 3 |
| the chapter on the toolchain, and the verification of the rewriting exercises | Docker and the image of the ct-fuzzing-toolchain, [`olivierkoffi/ct-fuzzing-toolchain`](https://hub.docker.com/r/olivierkoffi/ct-fuzzing-toolchain) (see below) |
| the chapter on Compiler Explorer and a part of the chapter on platforms | a web browser |
| the first half of the chapter on measurements | a Linux machine on which you may change settings as root (not a virtual machine, not a container); the programs also compile and run on macOS, where they only show the wall clock |
| the second half of the chapter on measurements | Docker and the image of the toolchain: the statistical tools are run on the measurements saved in `../ct_tests/measurements*/` |

## Building and testing

```bash
cd exercises
make check          # compiles the code of the exercises with the library of the book (../src) and runs the tests
make build/native/test_a03_gf256_mul && ./build/native/test_a03_gf256_mul      # one test
make CFLAGS="-O1 -g -fsanitize=address,undefined" BUILD=build/sanitizer check   # under the sanitizers
python3 check.py    # everything above, plus the text and the JSON files (add --gcc for gcc in the image)
```

The outputs go to `build/`, which git ignores. Nothing of this folder is built by the CMake project of the
library, and `create_main.py` does not look at it: the tests of the exercises are separate programs.

The functions to rewrite (`algorithms/aNN_<name>.c`) call their variable-time reference as distributed, so the
tests pass before any exercise is done. They must still pass afterwards.

## Running the tools

`ct.sh` needs the Docker image of the toolchain (`olivierkoffi/ct-fuzzing-toolchain:2026-12-21` by default, variable `CT_IMAGE`)
(`docker pull olivierkoffi/ct-fuzzing-toolchain:2026-12-21`), which contains the tools and the toolchain itself, as the
constant-time tests of the library do (`../ct_tests/README.md`). When a checkout of the toolchain project is found
(`../../adjonyok-project` by default, variable `CT_TOOLCHAIN`), it is used instead of the copy of the image.

```bash
./ct.sh timecop toolchain/entry_points/t01_pin_check.json          # all the targets of the entry point
./ct.sh binsec  algorithms/entry_points/algorithms.json ex_gf256_mul ex_gf256_mul_not_constant_time
./ct.sh gate timecop toolchain/entry_points/t05_sign.json toolchain/entry_points/t05_policy.json
./ct.sh shell                                                       # a shell in the image, to run the commands by hand
```

The script compiles, in the image, the library of the book and every C file of this folder (`<series>/*.c`)
into one shared library, with the compiler flags written in the entry point, and runs the tool on the targets.
For each target it prints the verdict (`secure`, `leak` with the classes, or `unknown`) and the lines of the
report which matter. Everything the toolchain wrote (the generated harness, the Valgrind report, the log of
Binsec, the report of the gate) is in `build/ct/<name of the entry point>/`.

`ct.sh` compiles with gcc. The chapter on platforms also tests builds made with the clang of the image:
`platforms/run_clang.sh` does the same for the files of `platforms/`, with the compiler named in the entry point.

A target of an entry point can only name the declared arguments in its `function_call`: write
`f(a, b, len);`, not `f(a & 0xFF, b, len);`.

The results printed in the book and in the corrections were obtained with gcc 13.3, `-g -O2` (or `-g -O0`
where stated), x86-64, in the image of the toolchain. Another compiler, version or option can give other
results: this is the subject of the chapter on platforms.
