# Reading code: corrections

The four questions of the chapter are answered in the same order for each exercise: **classification**,
**location**, **what the attacker learns**, **what the tools report**.

The last answer is not a prediction here: it is the output of Timecop and Binsec, obtained with the entry
points `entry_points/reading.json` (`gcc -g -O2`) and `entry_points/reading_O0.json` (`gcc -g -O0`) of this
folder, gcc 13.3, x86-64, in the image of the toolchain. The secrets declared in these entry points are the ones
of the first answer. To run them again, from `exercises/`:

```bash
EX_SOLUTIONS=1 ./ct.sh timecop reading/entry_points/reading.json            # or binsec, or reading_O0.json
```

The verdicts are recorded in `../toolchain_runs.json`. A verdict is a property of the build which was tested,
not of the source.

## R1 - A PIN

1. `stored_pin` is secret. `typed_pin` is chosen by the user, who may be the attacker: public. The number of
   digits is public.
2. Line 6, `if (stored_pin[i] != typed_pin[i]) return 0;`: the loop stops at the first digit which differs.
   First rule (control flow).
3. The number of iterations is the number of leading digits which are right. The attacker tries the ten values of
   the first digit and keeps the one for which the function takes longer, then goes on with the second digit:
   at most 10 attempts for each digit, 60 in all, instead of up to 10^6 without the measurement. This is the
   attack of the section "Byte array comparison" of the book, on a smaller alphabet.
4. Both tools report the branch, in both builds.

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_pin_check (r01_pin_check.c:6)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7faad00 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 7 visited paths covering 30 instructions
  [checkct:info] 22 / 23 control flow checks pass
  [checkct:info] 38 / 38 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_pin_check (r01_pin_check.c:6)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fab4b8 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 7 visited paths covering 46 instructions
  [checkct:info] 22 / 23 control flow checks pass
  [checkct:info] 112 / 112 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

Binsec explores seven paths: the comparison can stop after each of the six digits, or not at all.

## R2 - An exponentiation

1. The exponent `e` is secret. The base `a` is public here (it would make no difference if it were secret).
2. Line 9, `if ((e >> i) & 1)`: the multiplication by `a` is executed only for the bits of `e` which are 1.
   First rule.
3. The function makes 8 squarings and one multiplication for each nonzero bit of `e`: 8 + HW(e) calls of the
   multiplication. The total time gives the Hamming weight of the exponent; an attacker who sees the sequence
   of the operations (through the cache, or through the branch predictor) reads the exponent bit by bit.
   This is the leak of the section "Square and multiply" (`binary_field_square_multiply_not_constant_time`).
   The exponentiations which the library uses for the inversion have a public, constant exponent
   (2^23 - 2 for the binary field): branching on the bits of a public value reveals nothing.
4. Both tools report line 9 in both builds. The branch cannot be turned into a conditional move by the
   compiler, since its body is a call.

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_gf256_pow (r02_gf256_pow.c:9)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7faad44 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 256 visited paths covering 60 instructions
  [checkct:info] 6123 / 6124 control flow checks pass
  [checkct:info] 3075 / 3075 memory access checks pass
  [checkct:info] 510 / 510 division checks pass
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_gf256_pow (r02_gf256_pow.c:9)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fab526 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 256 visited paths covering 86 instructions
  [checkct:info] 14794 / 14795 control flow checks pass
  [checkct:info] 52076 / 52076 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

Binsec explores 256 paths: one for each value of the exponent.

## R3 - A layer of S-boxes

1. `round_key` is secret. `state` holds the plaintext when the function is called (it may be known to the
   attacker) and a secret value when it returns: `x = state[i] ^ round_key[i]` is secret.
2. Line 11: `EX_SBOX4[x >> 4]` and `EX_SBOX4[x & 0x0F]` are two memory accesses whose address is computed from
   `x`. Second rule (memory access).
3. In the model of the book the attacker sees the addresses: `x`, hence `round_key[i] = x ^ state[i]` for a
   known plaintext. In practice the granularity of a cache attack is the cache line (64 bytes on current
   processors). A table of 16 bytes fits in one line *if it does not straddle a boundary*, which nothing in
   the source guarantees, and attacks with a finer granularity than the line have been published; the rule is
   stated on addresses because the developer does not control what the attacker resolves. With the 256
   entries of the S-box of AES the table covers four lines, and each access gives the two top bits of its
   index; with the four tables of 1024 bytes of the usual fast implementations, four bits. This is the leak of
   the attacks on AES cited in the introduction of the book.
4. Both tools report the two accesses, in both builds.

```
gcc -g -O2, timecop: leak [memory-access]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitValue: Use of uninitialised value of size 8
    at ex_sbox_layer (r03_sbox_layer.c:11)
gcc -g -O2, binsec: leak [memory-access]
  [checkct:result] Instruction 0x7ffff7faad82 has memory access leak
  [checkct:result] Instruction 0x7ffff7faad8a has memory access leak
  [checkct:result] Program status is : insecure
  [checkct:info] 1 visited path covering 31 instructions
  [checkct:info] 11 / 11 control flow checks pass
  [checkct:info] 31 / 33 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: leak [memory-access]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitValue: Use of uninitialised value of size 8
    at ex_sbox_layer (r03_sbox_layer.c:11)
gcc -g -O0, binsec: leak [memory-access]
  [checkct:result] Instruction 0x7ffff7fab59d has memory access leak
  [checkct:result] Instruction 0x7ffff7fab5b6 has memory access leak
  [checkct:result] Program status is : insecure
  [checkct:info] 1 visited path covering 57 instructions
  [checkct:info] 12 / 12 control flow checks pass
  [checkct:info] 131 / 133 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

## R4 - Short branches

1. `a` (a byte of the state) and `b` (a byte of the key) are secret.
2. The source breaks the first rule twice: `if (b & 1)` (line 8) and `if (a & 0x80)` (line 11) test a bit
   of a secret.
3. If the branches are in the binary: the sequence of the bits of `b`, and of the bits which leave `a`.
4. The two builds differ.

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
    at ex_gf256_multiply (r04_gf256_multiply.c:8)
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_gf256_multiply (r04_gf256_multiply.c:11)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fab603 has control flow leak
  [checkct:result] Instruction 0x7ffff7fab612 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 13312 visited paths covering 47 instructions
  [checkct:info] 48470 / 48472 control flow checks pass
  [checkct:info] 297300 / 297300 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

At `-O0` both tools report the two branches. At `-O2`, gcc 13.3 computes both alternatives of each `if` and
selects with conditional moves and masks: neither tool reports anything, and Binsec proves that this binary
has one path for all the values of `a` and `b`.

A verdict "secure" on one build establishes that *this binary* has no leak which the tool can see. The
function is not constant time: nothing in the C language asks the compiler to translate a short `if` without a
jump, and another compiler, another version or another option may decide otherwise. The library calls such a
function "no leak in this build" and keeps it among the variable-time ones (see the paragraph "The compiler
removes some leaks" of the chapter on verification, and `symmetric_aes_gf256_multiply_not_constant_time`, which
is the same algorithm). The exercise A3 rewrites it.

## R5 - A validity check

1. The scalar `k` is secret.
2. Line 10. The loop is fine. The `return` statement is not: `&&` does not evaluate its right operand when
   the left one is false, and `||` does not evaluate its right operand when the left one is true. First rule:
   the operators `&&`, `||` and `?:` hide a branch.
3. Whether the top bit is set (then nothing else is evaluated), and, if it is not, whether `upper != 0`
   (then `k[0] > 1` is not evaluated). For a random scalar this is very little information; it is the
   pattern which matters, and the same line applied to a value with more structure leaks more.
   The comparisons which are skipped: `upper != 0` and `k[0] > 1` when the top bit is set; `k[0] > 1` when
   `upper != 0`.
4. Both tools report line 10, in both builds. Replace the logical operators with `&` and `|` on values
   which are 0 or 1 (computed with the constant-time comparisons of `utils`).

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_scalar_is_valid (r05_scalar_is_valid.c:10)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7faae04 has control flow leak
  [checkct:result] Instruction 0x7ffff7faae0d has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 3 visited paths covering 31 instructions
  [checkct:info] 22 / 24 control flow checks pass
  [checkct:info] 46 / 46 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_scalar_is_valid (r05_scalar_is_valid.c:10)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fab67b has control flow leak
  [checkct:result] Instruction 0x7ffff7fab681 has control flow leak
  [checkct:result] Instruction 0x7ffff7fab68c has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 4 visited paths covering 43 instructions
  [checkct:info] 41 / 44 control flow checks pass
  [checkct:info] 284 / 284 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

## R6 - Leading zeros

1. The scalar `k` is secret; `g` is public.
2. Line 8, `while (words > 0 && k[words - 1] == 0)`: the number of iterations of the main loop is 32 times the
   number of words which remain. First rule (a loop bound which depends on a secret).
3. The length of the scalar, with a granularity of 32 bits. The main loop itself is regular (one doubling and
   one masked addition for each bit), so nothing else leaks. This is enough when the scalar is the nonce of a
   signature: the attacks of Brumley and Tuveri, Minerva and TPM-Fail, cited in the section "Timing attacks" of
   the book, recover the private key from the bit length of the nonces of a few hundred to a few thousand
   signatures, with a lattice attack. A scalar with one leading zero word occurs once in 2^32 signatures
   here; real implementations leaked the length to the bit, which makes the attack practical.
   The corrected loop: `for (int i = 255; i >= 0; i--)`, without the `while`.
   The mask `0u - bit` is the idiom which the book warns about: a compiler which sees that `bit` is 0 or 1
   may turn `g & (0u - bit)` into a conditional addition. Build it with `utils_mask_uint32_t(bit)`, which
   contains a value barrier.
4. Both tools report line 8, in both builds; neither reports the mask in these builds.

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_scalar_mul (r06_scalar_mul.c:8)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7faae36 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 9 visited paths covering 39 instructions
  [checkct:info] 1179 / 1180 control flow checks pass
  [checkct:info] 1192 / 1192 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_scalar_mul (r06_scalar_mul.c:8)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fab6d6 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 9 visited paths covering 66 instructions
  [checkct:info] 1189 / 1190 control flow checks pass
  [checkct:info] 16283 / 16283 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

Binsec explores nine paths: zero to eight leading zero words.

## R7 - Decimal digits

1. `truncated` comes from an HMAC under a secret key: the code and its digits are secret until the password is
   used or expires.
2. Lines 8, 10 and 11: `code % 1000000u`, `code % 10u` and `code / 10u` apply `%` and `/` to a secret. Third
   rule (variable-time instruction), if the compiler emits a division instruction.
3. On a processor whose division time depends on its operands, the time depends on the code.
4. Neither tool reports anything, at `-O2` and at `-O0`: gcc 13.3 for x86-64 replaces the three divisions by
   constants with multiplications and shifts, even without optimisation.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 48 instructions
  [checkct:info] 9 / 9 control flow checks pass
  [checkct:info] 17 / 17 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 84 instructions
  [checkct:info] 10 / 10 control flow checks pass
  [checkct:info] 76 / 76 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

The language guarantees nothing here: whether a division by a constant becomes a multiplication depends on the
compiler, on its options (optimising for size, for instance) and on the target. This is KyberSlash. The
chapters on Compiler Explorer and on platforms show builds of this kind of function in which the division
instruction, or a call to a division routine, is there.

## R8 - Data-dependent rotations

1. The block (the plaintext, then the intermediate values) and the expanded key `s` are secret.
2. No branch on a secret, no secret index. The amounts of the rotations (lines 14 and 15, through
   `ex_rotl32`) are secret values. Third rule, on the processors where a shift or a rotation by a variable
   amount takes a time which depends on the amount.
3. On such a processor, information on the low five bits of the intermediate values, at each round.
   On x86-64 the shifts by a variable amount are in the list of the data operand independent timing
   instructions published by Intel (see the corrections P7 and P8); on processors without a barrel shifter
   the shift is a loop, and BearSSL's notes report variable-time shifts on some older processors. The corrections of the chapter on platforms give the sources
   and compile this kind of function for such targets.
4. Timecop follows branches and addresses only, and reports nothing. Binsec reports the two rotate
   instructions:

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: leak [variable-latency]
  [checkct:result] Instruction 0x7ffff7faaf1a has dividend leak
  [checkct:result] Instruction 0x7ffff7faaf24 has dividend leak
  [checkct:result] Program status is : insecure
  [checkct:info] 1 visited path covering 36 instructions
  [checkct:info] 15 / 15 control flow checks pass
  [checkct:info] 37 / 37 memory access checks pass
  [checkct:info] 0 / 2 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: leak [variable-latency]
  [checkct:result] Instruction 0x7ffff7fab839 has dividend leak
  [checkct:result] Program status is : insecure
  [checkct:info] 1 visited path covering 90 instructions
  [checkct:info] 40 / 40 control flow checks pass
  [checkct:info] 471 / 471 memory access checks pass
  [checkct:info] 0 / 1 division checks pass
```

At `-O2` the two addresses are the two instructions `rol %cl, ...` of the loop (one at `-O0`, where the rotation
is a function which is not inlined). Binsec classes them as `dividend leak` and counts them in its "division
checks" (none passes): the checks which the toolchain enables for the third
rule (`divisor`, `dividend`) cover this instruction, whose count is a secret here. We did not look further into
how Binsec models the rotation; the shifts by a secret amount of the library
(`fndsa_fpr_shift_left_not_constant_time`) are not reported by it.
The verdict of the tool is "insecure" although the instruction is constant time on the processor where the tool
runs: the tool applies a policy, not a model of one processor.

## R9 - A vector of given weight

1. The seed is derived from the decrypted message: secret, and so are the stream, the candidates and the
   positions.
2. Three places, all first rule: line 12 (`if (candidate >= EX_LENGTH) continue;`, the rejection of a
   candidate), lines 16-17 (the search of a duplicate, whose length is `count` and whose test compares secret
   positions), line 21 (`if (!duplicate)`). The condition `count < EX_WEIGHT` of the outer loop makes the number
   of candidates which are consumed depend on all of them.
3. The number of rejected candidates and of duplicates, which is a function of the seed, hence of the
   decrypted message. In a decapsulation the attacker chooses the ciphertext and observes the time for many
   ciphertexts: this is the attack on the fixed-weight sampler of HQC and BIKE (Guo et al., cited in the
   chapter on code-based schemes).
   During a key generation the seed is fresh randomness, used once, and the rejected candidates are
   independent of the accepted ones: the checklist of the book accepts rejection sampling in that case, and
   only if a single accept bit is revealed (items "Rejection sampling of a secret is acceptable only on fresh
   randomness" and "Never reject on randomness derived from a secret").
4. Both tools report it in both builds.

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_fixed_weight_positions (r09_fixed_weight.c:12)
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_fixed_weight_positions (r09_fixed_weight.c:21)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7faafaa has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 0 visited path covering 247 instructions
  [checkct:info] 749 / 757 control flow checks pass
  [checkct:info] 1048 / 1048 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_fixed_weight_positions (r09_fixed_weight.c:12)
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_fixed_weight_positions (r09_fixed_weight.c:17)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fab99e has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 0 visited path covering 387 instructions
  [checkct:info] 1665 / 1675 control flow checks pass
  [checkct:info] 19184 / 19184 memory access checks pass
  [checkct:info] 1728 / 1728 division checks pass
  [checkct:warning] Exploration is incomplete
```

Timecop reports lines 12 and 21 at `-O2` and lines 12 and 17 at `-O0`: after the first report on a value, it
does not report the later uses of the same value in the same way in the two builds. One report is enough to
reject the function. Binsec stops at the first leak without exploring all the paths ("exploration is
incomplete").

## R10 - A tag

1. The key is secret, and so is `expected`, the valid tag of a message chosen by the attacker: whoever knows it
   can forge. `msg`, `tag` and the two lengths are public.
2. Line 10: `memcmp` stops at the first byte which differs. First rule, inside a function of the C library.
3. The number of leading bytes of `tag` which are right. The attacker sends the same message with the 256
   values of the first byte of the tag, keeps the one which takes longer, and goes on: at most 256 x 16 = 4096
   messages for a tag of 16 bytes, instead of 2^128. That the tag sent is public does not help: the secret is the
   other operand.
4. Timecop reports it in both builds, in the function which Valgrind substitutes for `memcmp`:

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at bcmp (vg_replace_strmem.c:1229)
gcc -g -O2, binsec: unknown
  [checkct:result] Program status is : unknown
  [checkct:info] 2 visited paths covering 437 instructions
  [checkct:info] 256 / 257 control flow checks pass
  [checkct:info] 446 / 448 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at bcmp (vg_replace_strmem.c:1229)
gcc -g -O0, binsec: leak [memory-access]
  [checkct:result] Instruction 0x7ffff7d88704 has memory access leak
  [checkct:result] Instruction 0x7ffff7d88708 has memory access leak
  [checkct:result] Program status is : insecure
  [checkct:info] 2 visited paths covering 570 instructions
  [checkct:info] 667 / 668 control flow checks pass
  [checkct:info] 8099 / 8101 memory access checks pass
  [checkct:info] 768 / 768 division checks pass
  [checkct:warning] Exploration is incomplete
```

Binsec does not conclude at `-O2` (verdict unknown: the exploration of the comparison routine of the C library is
not completed) and reports memory accesses in the C library at `-O0`. A report in a library function has to
be read with its call stack: the leak is in the caller, which gave it a secret.

## R11 - Decrypt, then verify

1. The two keys are secret; `cipher`, `tag` and `len` are public; `plain` is secret; `expected` and
   `difference` are secret until the function returns, and the returned value (valid or not) is public.
2. `if (difference != 0)` (line 19) branches on a value computed from secrets. It is not a violation of the
   constant-time policy: the only thing it reveals is whether the tag is valid, which the function returns.
   The comparison itself reads all the bytes. It is still better to return `difference == 0` computed without
   a branch, which removes the report and the need to explain it (exercise A12).
3. Through the time: nothing more than the returned value. The second problem is elsewhere: the function
   decrypts first, and leaves the plaintext in the output buffer when the tag is not valid. A caller which
   ignores the returned value, or which looks at the buffer, uses unauthenticated plaintext; with a stream
   cipher the attacker controls it bit by bit. No tool of the book reports this. The order must be: compute
   the tag of the ciphertext, compare, and only then decrypt, or decrypt and mask the output with the result
   (section "GCM" of the book, and the item "no plaintext released before the verification" of the checklist of
   the chapter on symmetric primitives).
4. At `-O2` nothing is reported: gcc translates the last lines without a jump. At `-O0` Timecop reports
   the branch of line 19, and Binsec does not conclude.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 283 instructions
  [checkct:info] 516 / 516 control flow checks pass
  [checkct:info] 853 / 853 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_aead_open (r11_aead_open.c:19)
gcc -g -O0, binsec: unknown
  [checkct:result] Program status is : unknown
  [checkct:info] 2 visited paths covering 436 instructions
  [checkct:info] 1262 / 1263 control flow checks pass
  [checkct:info] 15035 / 15035 memory access checks pass
  [checkct:info] 1344 / 1344 division checks pass
  [checkct:warning] Exploration is incomplete
```

## R12 - A message authentication code

1. The key and the message are secret; the length is public.
2. No rule is broken.
   - The two loops run `blocks` and `len % 4` times: public.
   - `if (len % 4 != 0)` tests the length: public.
   - `EX_BLOCK_CONSTANTS[i % 4]` and `[blocks % 4]`: the index is a counter and the number of blocks, both public.
   - `len / 4` and `len % 4`: operands public (and the divisor is a power of two).
   - The shifts are by constants or by amounts computed from `len` and from loop counters; the rotations are by
     constants.
   - The multiplication by the constant `0x01000193` has a secret operand: word multiplications are assumed
     constant time in this book, which holds on the mainstream processors and not on all the small ones
     (section "Instructions with a variable execution time").
3. The length of the message, which was public.
4. Neither tool reports anything, in both builds, with the key and the message declared secret.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 82 instructions
  [checkct:info] 14 / 14 control flow checks pass
  [checkct:info] 53 / 53 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 166 instructions
  [checkct:info] 24 / 24 control flow checks pass
  [checkct:info] 285 / 285 memory access checks pass
  [checkct:info] 18 / 18 division checks pass
```

## R13 - Rejection, again

1. Nothing is secret: `rho` is sent with the public key, and the coefficients are computed from it by anybody.
2. No rule is broken. The branch `if (candidate < EX_Q)` and the loop bound depend on `rho` only.
3. Nothing which is not already public.
4. With no secret argument nothing can be reported, and nothing is:

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: not run (the script generated for a target without secret is rejected by Binsec)
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: not run (the script generated for a target without secret is rejected by Binsec)
```

The function has the structure of the one of R9, line for line. What separates them is not in the code: it is
the status of the seed. This is the expansion of the matrix A of ML-KEM (and of ML-DSA) from the public seed
rho, by rejection (`SampleNTT`). The sentence of the checklist: "Rejection sampling of a secret is acceptable
only on fresh randomness, and only if a single accept bit is revealed" - here the value is not even a secret.
Declaring `rho` secret in the entry point produces a report, which is the subject of T4; Binsec cannot be run
on an entry point without a secret (T4 as well).

## R14 - The length of a secret

1. The shared secret is secret, and so is the number of its leading zero bytes.
2. Line 8, `while (start < 31 && shared_secret[start] == 0)`: first rule. And line 11: the length given to
   the hash, `32 - start`, is a secret. The hash is constant time with respect to the content of its input, and
   its time depends on the length, which is fine when the length is public. Here it is not.
3. Whether the shared secret starts with zero bytes, and how many: one byte with probability 1/256. An
   attacker who can make a server reuse its Diffie-Hellman key and who learns, for chosen public values, whether
   the most significant byte of the shared secret is zero, recovers the shared secret of a recorded session by
   solving a hidden number problem. This is the Raccoon attack on TLS-DH (Merget, Brinkmann, Aviram, Somorovsky,
   Mittmann and Schwenk, USENIX Security 2021), in which the leak was the second one: the time of the hash of
   a shorter input.
   The sentence of the book on the length of a hashed message assumes that the length is public. A length is
   public when the protocol makes it so, not because it is a length.
4. Both tools report the loop in both builds; the second leak is a consequence of the first and is not reported
   separately.

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_kdf (r14_kdf.c:8)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fab340 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 32 visited paths covering 139 instructions
  [checkct:info] 2498 / 2499 control flow checks pass
  [checkct:info] 3879 / 3879 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_kdf (r14_kdf.c:8)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fabf29 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 32 visited paths covering 263 instructions
  [checkct:info] 6581 / 6582 control flow checks pass
  [checkct:info] 81487 / 81487 memory access checks pass
  [checkct:info] 7872 / 7872 division checks pass
```

Binsec explores 32 paths: 0 to 31 leading zero bytes.

## R15 - A decapsulation

1. `sk` is secret; `ct` is public, and chosen by the attacker; `m`, `check` and the key are secret. Whether
   the ciphertext is valid, and why it is not, are secret too: they are functions of `sk` and of `ct`.
2. Line 17, `if (m[15] != 0x80) return -1;`, tests a byte of the decrypted message, before the hash is
   computed: first rule, and an early exit. Line 24, `if (difference != 0) return -2;`, tests the result of the
   re-encryption check. And the two failures are told apart by the returned value.
3. The attacker observes: the returned value (0, -1 or -2), and the time (no hash for -1, one for -2, two for
   0). Attack on `sk[15]`: submit 256 ciphertexts which differ in `c1[15]` only. `m[15] = c1[15] ^ sk[15]` is
   equal to `0x80` for exactly one of them, for which the function returns -2 (or 0) instead of -1, and takes
   longer: `sk[15] = c1[15] ^ 0x80`. The returned value alone is enough; with a caller which hides the error
   code, the time is.
   The Fujisaki-Okamoto transform requires the decapsulation to behave in the same way on all the ciphertexts:
   the same computations, no error, and for an invalid ciphertext a key derived from a secret value `z` and from
   the ciphertext (implicit rejection), which the attacker cannot tell from a real one. `z` is there for this.
   (This toy scheme has other weaknesses, as its encryption is an XOR with the key: the exercise is about the
   decapsulation.)
4. Both tools report it in both builds.

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_toy_kem_decaps (r15_kem_decaps.c:17)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fab3ab has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 3 visited paths covering 181 instructions
  [checkct:info] 209 / 211 control flow checks pass
  [checkct:info] 356 / 356 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_toy_kem_decaps (r15_kem_decaps.c:17)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fabfe2 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 3 visited paths covering 319 instructions
  [checkct:info] 588 / 590 control flow checks pass
  [checkct:info] 7289 / 7289 memory access checks pass
  [checkct:info] 672 / 672 division checks pass
  [checkct:warning] Exploration is incomplete
```

Timecop reports line 17 only: the harness gives a random ciphertext, the function returns -1 at once, and the
second branch is not executed. A dynamic tool sees the path of its inputs.

## R16 - Gaussian elimination

1. The matrix is secret, and everything computed from it: `found`, `index`, `pivot_row`, `p`.
2. Lines 22 to 24, the exchange `t = matrix[index]; matrix[index] = matrix[p]; matrix[p] = t;`: `index` is the
   position of the first row which has a one in the current column, and `p` the number of pivots found so
   far. Both are secret, and both are used as addresses. So is `matrix[p]` at line 29. Second rule.
3. For each column, which row holds the pivot and how many pivots were found before: the position of the
   pivots is information on the matrix (and its rank profile says, for a parity-check matrix, which columns are
   dependent). Everything else in the function is constant time, which makes this leak easy to miss: it is the
   one which the tools found in an earlier version of the library (paragraph "The tools found leaks which
   the review had missed" of the chapter on verification).
4. Both tools report memory accesses, in both builds.

```
gcc -g -O2, timecop: leak [memory-access]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitValue: Use of uninitialised value of size 8
    at ex_matrix_row_echelon (r16_row_echelon.c:22)
  UninitValue: Use of uninitialised value of size 8
    at ex_matrix_row_echelon (r16_row_echelon.c:23)
gcc -g -O2, binsec: leak [memory-access]
  [checkct:result] Instruction 0x7ffff7fab4f6 has memory access leak
  [checkct:result] Instruction 0x7ffff7fab505 has memory access leak
  [checkct:result] Instruction 0x7ffff7fab4fe has memory access leak
  [checkct:result] Instruction 0x7ffff7fab532 has memory access leak
  ... 5 leaking instruction(s) reported in total
  [checkct:result] Program status is : insecure
  [checkct:info] 1 visited path covering 141 instructions
  [checkct:info] 2067 / 2067 control flow checks pass
  [checkct:info] 4734 / 4739 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: leak [memory-access]
  valgrind (timecop): 5 error(s) reported on secret (poisoned) data
  UninitValue: Use of uninitialised value of size 8
    at ex_matrix_row_echelon (r16_row_echelon.c:22)
  UninitValue: Use of uninitialised value of size 8
    at ex_matrix_row_echelon (r16_row_echelon.c:23)
  UninitValue: Use of uninitialised value of size 8
    at ex_matrix_row_echelon (r16_row_echelon.c:24)
  UninitValue: Use of uninitialised value of size 8
    at ex_matrix_row_echelon (r16_row_echelon.c:29)
gcc -g -O0, binsec: leak [memory-access]
  [checkct:result] Instruction 0x7ffff7fac14e has memory access leak
  [checkct:result] Instruction 0x7ffff7fac174 has memory access leak
  [checkct:result] Instruction 0x7ffff7fac171 has memory access leak
  [checkct:result] Instruction 0x7ffff7fac189 has memory access leak
  ... 5 leaking instruction(s) reported in total
  [checkct:result] Program status is : insecure
  [checkct:info] 1 visited path covering 216 instructions
  [checkct:info] 2100 / 2100 control flow checks pass
  [checkct:info] 15831 / 15836 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

## R17 - A norm

1. The coefficients of `z` are secret: in a rejected attempt they depend on the secret key, without the mask
   hiding it. The bound is public. The result (accepted or rejected) is public.
2. Line 9, `if (absolute >= bound) return 1;`: an early exit, first rule. Line 8, the conditional expression
   `z[i] < 0 ? -z[i] : z[i]`, is a branch on the sign of a secret in the source.
3. The early exit reveals the index of the first coefficient which is too large. The result of the test is
   public; where it failed is not (item "Inside a rejected attempt, everything is secret: which condition
   failed, where, and by how much" of the checklist). The conditional expression would reveal the signs of the
   coefficients.
4. Both tools report line 9 in both builds. The conditional expression is not reported in these builds.

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_norm_check (r17_norm_check.c:9)
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fab5a4 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 65 visited paths covering 29 instructions
  [checkct:info] 195 / 196 control flow checks pass
  [checkct:info] 264 / 264 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
    at ex_norm_check (r17_norm_check.c:9)
gcc -g -O0, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fac283 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 65 visited paths covering 41 instructions
  [checkct:info] 196 / 197 control flow checks pass
  [checkct:info] 974 / 974 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

A compiler can remove the second leak (and does here); it cannot remove the first one, since leaving the loop
early changes the number of iterations. Binsec explores 65 paths: an exit at each of the 64 coefficients, or
none.

## R18 - A mask

1. The message is secret (it is the value from which the shared key is derived).
2. The source breaks no rule: `mask` is 0 or -1, computed by a shift, an AND and a negation.
3. Nothing, if the binary follows the source.
4. In these two builds it does: neither tool reports anything.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 33 instructions
  [checkct:info] 291 / 291 control flow checks pass
  [checkct:info] 519 / 519 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
gcc -g -O0, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
gcc -g -O0, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 54 instructions
  [checkct:info] 324 / 324 control flow checks pass
  [checkct:info] 3499 / 3499 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

This says nothing about another compiler. `(msg[i] >> j) & 1` is visibly 0 or 1, so the compiler knows that
`mask` is 0 or -1 and that `mask & 1665` is "1665 if the bit is set, 0 otherwise". It may translate this as it
likes, including with a conditional jump on the bit. Clangover is the case where a compiler did: several
versions of Clang compiled this function of the reference implementation of Kyber into a branch on the bits of
the message, and the secret key was recovered from the timing of the decapsulation. The corrections of the
chapter on platforms show the assembly.

The countermeasure is the value barrier: the bit goes through an operation which the compiler cannot see
through, so that it cannot deduce that the mask has two values.

```c
#include "src/utils/utils.h"

void ex_message_to_poly(int16_t poly[256], const uint8_t msg[32]) {
    for (int i = 0; i < 32; i++) {
        for (int j = 0; j < 8; j++) {
            uint32_t mask = utils_mask_uint32_t((uint32_t) (msg[i] >> j) & 1u);
            poly[8 * i + j] = (int16_t) (mask & 1665u);
        }
    }
}
```

This is what `lattice_message_to_polynomial` of the library does. A barrier makes the transformation unlikely,
not impossible: the binary still has to be checked.
