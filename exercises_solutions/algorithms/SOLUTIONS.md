# The algorithms of the book: corrections of the rewriting exercises

The corrections of the exercises which study a pair of functions of the library are in `SOLUTIONS_explain.md`.

Each rewriting exercise has its corrected function in this folder, in a file which has the name of the file of
the exercise (`a03_gf256_mul.c` replaces `exercises/algorithms/a03_gf256_mul.c`). From `exercises/`:

```bash
make SOLUTIONS=1 check                                                   # the tests, on the corrected functions
EX_SOLUTIONS=1 ./ct.sh timecop algorithms/entry_points/algorithms.json   # or binsec, or algorithms_O0.json
```

The tool outputs below were obtained in this way, with gcc 13.3 on x86-64, in the image of the toolchain, at
`-g -O2` and at `-g -O0`; they are recorded in `../toolchain_runs.json`. In all the entry points the secret
arguments are the ones named in the exercise. The ten corrected functions are reported secure by both tools in
both builds, and Binsec completes its exploration on each of them: on these binaries, the result holds for
all the values of the secret inputs (and for the public inputs fixed by the entry point).
They are corrections, not the only possible ones.

## A1 - Comparing two integers

File `a01_bytes_compare.c`. The bytes are read from the least significant one (the last of the array) to the
most significant one, all of them. For each pair of bytes, two bits say whether the first is smaller or
greater (the sign bit of the difference of two values below 256, computed in 32 bits); if the bytes differ,
these two bits replace the result accumulated so far, otherwise it is kept. The byte which decides in the end
is the most significant one which differs, as in the reference, without the loop knowing where it is.
Reading from the most significant byte also works, with a flag "a difference has already been seen" which masks
the later ones; the order chosen here needs no such flag.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 44 instructions
  [checkct:info] 36 / 36 control flow checks pass
  [checkct:info] 72 / 72 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 75 instructions
  [checkct:info] 36 / 36 control flow checks pass
  [checkct:info] 916 / 916 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_bytes_compare_not_constant_time (a01_bytes_compare_reference.c:6)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fa963a has control flow leak
  [checkct:result] Instruction 0x7ffff7fa9623 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 65 visited paths covering 35 instructions
  [checkct:info] 164 / 166 control flow checks pass
  [checkct:info] 264 / 264 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_bytes_compare_not_constant_time (a01_bytes_compare_reference.c:6)
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_bytes_compare_not_constant_time (a01_bytes_compare_reference.c:9)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fa95de has control flow leak
  [checkct:result] Instruction 0x7ffff7fa9605 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 65 visited paths covering 58 instructions
  [checkct:info] 164 / 166 control flow checks pass
  [checkct:info] 912 / 912 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

Binsec explores 65 paths of the reference with arrays of 32 bytes: for each of the 32 positions, a first
difference in one direction or in the other, and one path for equal arrays.

## A3 - A multiplication without branches

File `a03_gf256_mul.c`. Each `if` becomes a mask: `r ^= a & mask(b & 1)`, and the doubling is followed by
`^ (0x1B & mask(a >> 7))`. This is the carryless multiplication of the book followed by a reduction done on
the fly: the library separates the two steps (`binary_field_carryless_multiplication_schoolbook`, then
`binary_field_red`) because its field elements do not fit in one word.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 65 instructions
  [checkct:info] 75 / 75 control flow checks pass
  [checkct:info] 131 / 131 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 84 instructions
  [checkct:info] 76 / 76 control flow checks pass
  [checkct:info] 407 / 407 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 33 instructions
  [checkct:info] 11 / 11 control flow checks pass
  [checkct:info] 9 / 9 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_gf256_mul_not_constant_time (a03_gf256_mul_reference.c:7)
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_gf256_mul_not_constant_time (a03_gf256_mul_reference.c:10)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fa96d0 has control flow leak
  [checkct:result] Instruction 0x7ffff7fa96df has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 13312 visited paths covering 47 instructions
  [checkct:info] 48470 / 48472 control flow checks pass
  [checkct:info] 297300 / 297300 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

The reference is reported at `-O0` and not at `-O2`: gcc 13.3 translates its two short branches with
conditional moves (see R4). It is a function which is "not constant time, without a leak in this build".
The corrected function does not depend on this decision of the compiler: it is reported secure in both builds.

## A5 - A modular addition

File `a05_mod_add61.c`. `sum - p` is always computed, in 64 bits: it wraps around exactly when `sum < p`,
and its top bit is then 1 (the two operands are below 2^62). This bit selects `sum` or `sum - p` with
`reduced ^ ((sum ^ reduced) & mask)`.

The mask has 64 bits and `utils_mask_uint32_t` returns 32: the mask is `low | (low << 32)`.
Writing `0 - (uint64_t) borrow` would compute the same value, and would let the compiler see that the mask is
derived from a bit: it may then replace the masked selection with a conditional jump on the borrow. This is
what Apple Clang 21 did, at `-O3`, with the masked copy which ended the subtraction modulo p of an earlier
version of the library (last paragraphs of the section "Results" of the chapter on verification); gcc did not,
and the tools, run on the gcc build, saw nothing. The function of the library now builds its mask behind a
barrier.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 53 instructions
  [checkct:info] 7 / 7 control flow checks pass
  [checkct:info] 20 / 20 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 73 instructions
  [checkct:info] 7 / 7 control flow checks pass
  [checkct:info] 47 / 47 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_mod_add61_not_constant_time (a05_mod_add61_reference.c:6)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fa9765 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 2 visited paths covering 21 instructions
  [checkct:info] 5 / 6 control flow checks pass
  [checkct:info] 12 / 12 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_mod_add61_not_constant_time (a05_mod_add61_reference.c:6)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fa97a7 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 2 visited paths covering 30 instructions
  [checkct:info] 5 / 6 control flow checks pass
  [checkct:info] 27 / 27 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

The entry point gives the function any two words of 64 bits, not only elements of [0, p): the verdict covers
more inputs than the function is specified for.

## A8 - The pivot row

File `a08_row_echelon.c`. For each column, a first pass over all the rows computes: `found` (is there a row,
at or below the position of the pivot, with a one in this column?), a mask for each row which is all ones for
the first such row, the value of that row (`pivot_value`, accumulated with the masks) and the value of the row
which is at the position of the pivot (`old_value`, accumulated with the mask of `row == pivot_row`).
A second pass rewrites every row: the row which was taken receives `old_value`, the row at the position of the
pivot receives `pivot_value`, and the rows below, with a one in the column, receive the sum with `pivot_value`.
`pivot_row` is secret and is only ever compared, with the constant-time comparisons of `utils`, never used as
an index. The loops run over the 16 columns and the 8 rows whatever the rank.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 176 instructions
  [checkct:info] 3668 / 3668 control flow checks pass
  [checkct:info] 8681 / 8681 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 232 instructions
  [checkct:info] 3957 / 3957 control flow checks pass
  [checkct:info] 26559 / 26559 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_row_echelon_not_constant_time (a08_row_echelon_reference.c:11)
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_row_echelon_not_constant_time (a08_row_echelon_reference.c:23)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fa9987 has control flow leak
  [checkct:result] Instruction 0x7ffff7fa99d6 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 49023 visited paths covering 77 instructions
  [checkct:info] 298146 / 298148 control flow checks pass
  [checkct:info] 632853 / 632853 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_row_echelon_not_constant_time (a08_row_echelon_reference.c:11)
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_row_echelon_not_constant_time (a08_row_echelon_reference.c:23)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fa9a27 has control flow leak
  [checkct:result] Instruction 0x7ffff7fa9abf has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 27916 visited paths covering 117 instructions
  [checkct:info] 274621 / 274623 control flow checks pass
  [checkct:info] 1270793 / 1270793 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
```

The function of R16 is reported for its memory accesses (see the corrections of the chapter "Reading code");
the textbook reference is reported for its branches.

## A10 - A reduction modulo 12289

File `a10_reduce12289.c`, with k = 40 and m = floor(2^40 / q) = 89471204.

Bound. Write 2^40 = m q + e with 0 <= e < q. For x < 2^28, x m / 2^40 = x / q - x e / (q 2^40), and
x e / (q 2^40) < x / 2^40 < 2^-12 < 1. The estimate floor(x m / 2^40) is therefore the quotient floor(x / q)
or the quotient minus one, and r = x - estimate * q is in [0, 2q). One subtraction of q, kept or not according
to its borrow, gives the remainder. The product x m is below 2^55: it fits in 64 bits.
The test compares the function with the operator `%` on all the values below 2^24, around all the multiples of
q below 2^28, and on one value out of 97 in between.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 52 instructions
  [checkct:info] 7 / 7 control flow checks pass
  [checkct:info] 19 / 19 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 72 instructions
  [checkct:info] 7 / 7 control flow checks pass
  [checkct:info] 42 / 42 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 21 instructions
  [checkct:info] 3 / 3 control flow checks pass
  [checkct:info] 8 / 8 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 26 instructions
  [checkct:info] 3 / 3 control flow checks pass
  [checkct:info] 12 / 12 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

The reference is not reported, at `-O2` or at `-O0`: for this target gcc 13.3 replaces the remainder by the
constant with a multiplication, a shift and a subtraction in both builds, and the binary has no division
instruction. The operator `%` is not acceptable on a secret nevertheless. What a compiler emits for it
depends on the compiler, on the option (optimisation for size) and on the target (processors without a
multiplier of the needed width, where a routine of the runtime library is called): this is KyberSlash, and the
subject of the chapter on platforms. A11 looks at the same situation in the library, where one function of this
kind is reported and two are not.

## A12 - Verify, then decrypt

File `a12_aead_decrypt.c`. The tag of the ciphertext is computed and compared with the received one by
accumulating the XOR of all the bytes; `utils_is_zero_uint32_t` turns the accumulator into one bit, which is
returned, and `utils_mask_uint32_t` into a mask of a byte. The keystream is always generated, and every byte of
the output is `(keystream ^ cipher) & mask`: the plaintext, or zeros. There is no branch on the result.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 352 instructions
  [checkct:info] 534 / 534 control flow checks pass
  [checkct:info] 886 / 886 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 511 instructions
  [checkct:info] 1284 / 1284 control flow checks pass
  [checkct:info] 15213 / 15213 memory access checks pass
  [checkct:info] 1344 / 1344 division checks pass
```

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_aead_decrypt_not_constant_time (a12_aead_decrypt_reference.c:10)
gcc -g -O2, binsec: unknown
  [checkct:result] Program status is : unknown
  [checkct:info] 0 visited path covering 194 instructions
  [checkct:info] 244 / 245 control flow checks pass
  [checkct:info] 396 / 396 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 3 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at bcmp (vg_replace_strmem.c:1229)
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_aead_decrypt_not_constant_time (a12_aead_decrypt_reference.c:10)
gcc -g -O0, binsec: leak [memory-access]
  [checkct:result] Instruction 0x7ffff7d88704 has memory access leak
  [checkct:result] Instruction 0x7ffff7d88708 has memory access leak
  [checkct:result] Program status is : insecure
  [checkct:info] 1 visited path covering 680 instructions
  [checkct:info] 1249 / 1251 control flow checks pass
  [checkct:info] 14904 / 14906 memory access checks pass
  [checkct:info] 1344 / 1344 division checks pass
  [checkct:warning] Exploration is incomplete
```

The reference already avoided the second problem of R11: it verifies before it decrypts, and releases no
unauthenticated plaintext. What it lacked was the first one, the comparison (`memcmp`) and the branch on its
result. Timecop reports it inside the function which Valgrind substitutes for `memcmp`; Binsec does not
conclude at `-O2` and reports a memory access in the C library at `-O0`.

## A14 - Implicit rejection

File `a14_kem_decaps.c`. The two conditions (the form of the message, and the equality of `H(m)` with the second
half of the ciphertext) are accumulated in one word, with XOR and OR, on every ciphertext: the hash of the
message is computed even when its form is wrong. One bit `invalid` is derived from it, and
`utils_conditional_copy` replaces the message with `z` under this bit, in constant time. One last hash gives
the key in both cases. The intermediate values are cleaned.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 283 instructions
  [checkct:info] 260 / 260 control flow checks pass
  [checkct:info] 471 / 471 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 444 instructions
  [checkct:info] 661 / 661 control flow checks pass
  [checkct:info] 7946 / 7946 memory access checks pass
  [checkct:info] 672 / 672 division checks pass
```

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_kem_decaps_not_constant_time (a14_kem_decaps_reference.c:16)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fa9e22 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 3 visited paths covering 170 instructions
  [checkct:info] 449 / 451 control flow checks pass
  [checkct:info] 730 / 730 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_kem_decaps_not_constant_time (a14_kem_decaps_reference.c:16)
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_kem_decaps_not_constant_time (a14_kem_decaps_reference.c:20)
gcc -g -O0, binsec: leak [control-flow, memory-access]
  [checkct:result] Instruction 0x7ffff7fa9fe1 has control flow leak
  [checkct:result] Instruction 0x7ffff7d88704 has memory access leak
  [checkct:result] Instruction 0x7ffff7d88708 has memory access leak
  [checkct:result] Program status is : insecure
  [checkct:info] 2 visited paths covering 566 instructions
  [checkct:info] 893 / 896 control flow checks pass
  [checkct:info] 11107 / 11109 memory access checks pass
  [checkct:info] 1056 / 1056 division checks pass
  [checkct:warning] Exploration is incomplete
```

At `-O0` Binsec does not complete its exploration of the reference (a query of the solver is not answered in
time): it always reports the control flow, and in some runs a memory access in the comparison routine of the C
library as well.

This is the structure of the decapsulation of ML-KEM: decrypt, re-encrypt, compare in constant time, and select
between the key and the rejection key with a mask (`lattice_implicit_rejection`). ML-KEM computes both keys
and selects the result; here the input of the hash is selected, which is equivalent and costs one hash less.
In both, whether the ciphertext was valid appears nowhere.

## A15 - A compression for another modulus

File `a15_compress5.c`, with the multiplier 559168 = floor(2^32 / 7681) + 1 and a shift of 32.
The numerator `32 x + 3840` is below 2^18. With m = ceil(2^32 / q), floor(n m / 2^32) = floor(n / q) for all
n below 2^32 / (m q - 2^32) (the classical criterion for the division by an invariant integer); here
m q - 2^32 = 2112, and the bound, about 2^21, is above 2^18. The argument is not what is to be trusted: the
test checks the 7681 inputs, against the reference and against the definition computed with exact integers.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 20 instructions
  [checkct:info] 3 / 3 control flow checks pass
  [checkct:info] 8 / 8 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 27 instructions
  [checkct:info] 3 / 3 control flow checks pass
  [checkct:info] 14 / 14 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 20 instructions
  [checkct:info] 3 / 3 control flow checks pass
  [checkct:info] 8 / 8 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 27 instructions
  [checkct:info] 3 / 3 control flow checks pass
  [checkct:info] 12 / 12 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

The reference is not reported in either build, for the same reason as in A10, and is not acceptable for the
same reason: the division instruction is absent because this compiler, for this target, chose a
multiplication.

## A18 - The norm of a candidate signature

File `a18_norm_exceeds.c`. For each coefficient: the mask of its sign (`utils_mask_uint32_t(value >> 31)`), the
absolute value `(value ^ sign) - sign`, and the sign bit of `(bound - 1) - absolute`, which is 1 exactly when
the absolute value reaches the bound (both are below 2^20 + 1, so the subtraction does not overflow). The bits
are accumulated with an OR over the 64 coefficients, and the result is returned once.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 62 instructions
  [checkct:info] 323 / 323 control flow checks pass
  [checkct:info] 530 / 530 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 77 instructions
  [checkct:info] 324 / 324 control flow checks pass
  [checkct:info] 2256 / 2256 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_norm_exceeds_not_constant_time (a18_norm_exceeds_reference.c:7)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fa9f64 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 65 visited paths covering 29 instructions
  [checkct:info] 195 / 196 control flow checks pass
  [checkct:info] 264 / 264 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_norm_exceeds_not_constant_time (a18_norm_exceeds_reference.c:7)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7faa185 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 65 visited paths covering 41 instructions
  [checkct:info] 196 / 197 control flow checks pass
  [checkct:info] 974 / 974 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

## A25 - A sorting network

File `a25_sort8.c`: odd-even transposition sort, 8 rounds, 28 compare-and-exchange steps. A step computes the
mask of `b < a` (the sign bit of `b - a` in 32 bits, for two values of 16 bits) and exchanges the two values
with `(a ^ b) & mask`. The sequence of the positions which are compared is fixed; only the values move.
Networks with fewer steps exist for eight inputs (19 is the minimum); Classic McEliece sorts thousands of
values with a network of Batcher's kind (section on Classic McEliece of the book).

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 72 instructions
  [checkct:info] 151 / 151 control flow checks pass
  [checkct:info] 381 / 381 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 125 instructions
  [checkct:info] 188 / 188 control flow checks pass
  [checkct:info] 1626 / 1626 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_sort8_not_constant_time (a25_sort8_reference.c:8)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7faa046 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 19716 visited paths covering 35 instructions
  [checkct:info] 81758 / 81759 control flow checks pass
  [checkct:info] 124092 / 124092 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_sort8_not_constant_time (a25_sort8_reference.c:8)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7faa323 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 11848 visited paths covering 64 instructions
  [checkct:info] 50875 / 50876 control flow checks pass
  [checkct:info] 308745 / 308745 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
```
