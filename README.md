# Constant-Time Algorithms for Mathematical Structures used in Cryptography

This library is a collection of C examples of constant-time algorithms 
for "low level cryptography".  
By "low level cryptography" we refer to the lower layers of cryptographic libraries, 
such as the finite field layer, the vector space layer, 
or simple integer routines as comparisons, copy, etc..


## Contents

The library contains source code, examples and tests of constant-time algorithms written in C. 
Here follows a short explanation of the folders content:
- `src`: the core of the constant-time algorithms;
- `main`: contains the `main.c` file generating the executable to run tests and examples;
- `tests`: contains tests for the modules in the `src` folder;
- `examples`: contains examples for the modules in the `src` folder;
- `book`: contains the latex source code to generate a book describing the algorithms in the `src` folder.

Each of the above folders is divided in the same modules. 
So, for example, the `binary_field` module is implemented in 
`src/binary_field`, tested in `tests/binary_fiels`, and 
illustrated by examples in `examples/binary_field`.

The modules are:
- building blocks: `utils`, `binary_field`, `prime_field`, `binary_vector_space`, `polynomial_ring`;
- post-quantum algorithms: `sha3`, `symmetric` (the symmetric primitives around them: AES, CTR_DRBG, AES-GCM, ChaCha20-Poly1305, SHA-2, HMAC, HKDF),
  `lattice`, `mlkem` (ML-KEM), `mldsa` (ML-DSA), `slhdsa` (SLH-DSA),
  `fndsa` (Falcon-512), `sqisign` (building blocks of SQIsign: fields, Montgomery curves, isogenies; not the signature scheme),
  `hqc` (HQC), `bike` (BIKE), `classic_mceliece` (Classic McEliece).

Every algorithm whose natural implementation leaks through its execution time exists in two versions:
the constant-time one, and a variable-time counterpart whose name ends with `_not_constant_time`.
The two are tested against each other, and shown side by side in the book.
The variable-time versions are there to be read and compared, never to be used with secrets.

The post-quantum modules are checked against official test vectors (`sqisign`, which is not a complete scheme,
against an independent big-integer implementation), but the library is meant for study:
it has no secure random generator (all randomness is passed as arguments),
and the timing measurements made on real hardware cover one machine and one pair of input classes only (see below).

Every implementation is tested with Timecop and Binsec through the
[ct-fuzzing-toolchain](https://gitlab.com/adjonyok-group/adjonyok-project) (see `ct_tests/README.md`):
the constant-time versions must be reported secure, and the variable-time ones must be reported as leaking.
The results hold for the tested build (`gcc -g -O2`, x86-64); the output of the tools for each function is in the
appendix "Evidence" of the book. The toolchain is described in
[Systematic Timing Leakage Analysis of NIST PQDSS Candidates: Tooling and Lessons Learned](https://arxiv.org/abs/2509.04010).

The entry points given to the toolchain for each tool, and the harnesses which it generated from them, are kept
in `ct_tests/entry_points/` so that they can be read and run by hand.

The statistical tools of the toolchain, dudect and RTLF, were also run, on execution times measured on a dedicated
machine for every target (`ct_tests/measurements/`), together with control measurements in which the two classes
of inputs are identical. They do not gate anything; their verdicts, including the constant-time functions on which
they report a difference and what a second look at each of them shows, are in
`ct_tests/results_statistical/SUMMARY.md` and in the book (section "Statistical measurements").

Other folders (such as `venv`) are not relevant to understand and contribute to the project.

### Tested platforms

The library has been tested with the following platforms:
1. macOS Catalina Version 10.15.5
2. ...
...

## Repository location

To clone the git repository run 

```
git clone https://bitbucket.org/tiicrypto/constant_time_algorithms_for_cryptography.git
```

## To compile

Before compiling.
- Open a terminal
- Navigate into the project folder `constant_time_algorithms_for_cryptography`
- Run the command
```
python create_main.py
```

This command needs to be run every time a new test or example is added to the library. 
The commands scans through all the modules and all the tests/examples inside the modules.
It generates or updates the file `main.c` in the `main` folder.

## To build

The library uses the CMake build system. 
CMake is a customizable and portable build system that 
allows compilation for various platforms. 
Please read through the instructions below to build.

### From command line

To build the project from the command line, follow the instructions below:

```
cd constant_time_algorithms_for_cryptogrpahy
mkdir build
cd build
cmake ../
make install
```

### From Clion

#### Add Cmake profile

To add a cmake profile:
- Click on `Clion -> Preferences...`
- Navigate to `Build, Execution, Deployment/CMake`
- Click on th `+` icon to add a new cmake profile
- Then add, for example, `Name: Debug` and `Build type: Debug`
- Click `Apply` and `Ok`

#### Add configuration

To add a configuration:
- Click on `Run -> Edit Configurations...`
- Under CMakeApplications, select `ct-algo-executable`, and make sure that the following fields are set correctly
  - `Name: ct-algo-executable`
  - `Target: ct-algo-executable`
  - `Executable: ct-algo-executable`
  -`Program arguments:` can contain at least the following options
    - it can be empty
    - `test-all`
    - `example-all`

#### Run the project
    
To run the project:
- Click `Run -> Run 'ct-algo-executable'`

#### Add external tool

To run the `python create_main.py` automatically, 
create an external tool, following the instructions at: 
https://www.jetbrains.com/help/clion/configuring-third-party-tools.html?_ga=2.126733391.352661078.1604146995-1351616801.1604146995#run-local-external-tool

under the sections:
- "Add a local external tool"
- "Run a local external tool"

## To execute

To display a menu listing the available arguments:
```
$ cd build/main
$ ./ct-alg-executable
```

To run basic unit tests:
```
$ cd build/main
$ ./ct-alg-executable test-unit
```

To run basic unit tests for one single module (e.g. the `binary_field` module:
```
$ cd build/main
$ ./ct-alg-executable test-unit-binary-field
```

To run speed tests (TODO: not available yet:

```
$ cd build/main
$ ./ct-alg-executable test-perf
```

To run all tests:

```
$ cd build/main
$ ./ct-alg-executable test-all
```

To run all examples
```
$ cd build/main
$ ./ct-alg-executable example-all
```

## To contribute to the project

To add a new source module called `my_new_module` into the project:
- create a folder `my_new_module` under the `src` folder
- create a `CMakeLists.txt` file under `src/my_new_module`
- copy the content of another `CMakeLists.txt` file under another module in the `src` folder, e.g. from `src/binary_fiels/CMakeLists.txt`
- create the new `.c` and `.h` files, using the following naming convention:
  - `my_new_module.c` or `my_new_module_<name>.c` for source files
  - `my_new_module.h` or `my_new_module_<name>.h` for source files 
- before compiling and running the project, run the `python create_main.py` command to generate a new main file 
including the new module.

To add a test function `test_my_new_module_test_1()` corresponding to a function in the `my_new_module.h` file:
- If not existing, create a folder `my_new_module` under the `tests` folder
- create a `CMakeLists.txt` file under `tests/my_new_module`
- copy the content of another `CMakeLists.txt` file under another module in the `tests` folder, e.g. from `tests/binary_fiels/CMakeLists.txt`
- create the new `.c` and `.h` files, using the following naming convention:
  - `test_my_new_module.c` or `test_my_new_module_<name>.c` for source files
  - `test_my_new_module.h` or `test_my_new_module_<name>.h` for source files
- before compiling and running the project, run the `python create_main.py` command to generate a new main file 
including the new test.
   
IMPORTANT NOTE: notice that each test function _must_ have a name that starts with `test_`, 
otherwise the `create_main.py` python script will not include it in the `main.c` file.

To add an example function `example_my_new_module_example_1()` corresponding to a function in the `my_new_module.h` file 
follow similar instructions as above (for creating a new test).

IMPORTANT NOTE: notice that each example function _must_ have a name that starts with `example_`, 
otherwise the `create_main.py` python script will not include it in the `main.c` file.


## Book

The folder `book` contains the source code to generate either 
a PDF or an HTML book describing the algorithms used in the library.
To generate such book, please refer to the `README.md` file contained in the `book` folder.