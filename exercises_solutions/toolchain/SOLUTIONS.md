# The toolchain: corrections

All the outputs below come from runs made with `exercises/ct.sh`, in the image of the toolchain (gcc 13.3,
x86-64), with the flags of each entry point; the verdicts are recorded in `../toolchain_runs.json` and can be
checked again with `python3 exercises_solutions/tools/check_toolchain.py --only T1 T2 ...`.
The completed and corrected entry points and policies are in `entry_points/` here. To use one of them, from
`exercises/`: `EX_SOLUTIONS=1 ./ct.sh timecop toolchain/entry_points/t02_sbox_layer.json` (a file of this folder
is found first, and the outputs go to `exercises_solutions/build/ct/`).

Times in parentheses and instruction addresses are removed or vary from one run to the next.

## T1 - A first run

The entry point declares `stored_pin` secret (`secret_arguments`), fills `stored_pin` and `typed_pin` with
random bytes (`random_data`), and gives both arrays `DIGITS` = 6 bytes (`macro`); `digits` is initialised to
the same value and is public.

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
  at ex_pin_check (r01_pin_check.c:6)
```

The report is of the kind "conditional jump or move depends on uninitialised value(s)": a secret reaches a
branch (first rule), at line 6 of `r01_pin_check.c`, the `if` inside the loop.

The three steps in the generated harness (`timecop/ex_pin_check/ex_pin_check.c`):

```c
        poison(stored_pin, DIGITS * sizeof(uint8_t));                        // the secret is marked
	uint8_t ct_result = ex_pin_check(stored_pin, typed_pin, digits);     // the function is called
        unpoison(stored_pin, DIGITS * sizeof(uint8_t));                      // the secret is released
```

Before them, the harness draws the random bytes of the two arrays (`ct_randombytes`), and the whole is a loop
of `TIMECOP_ITERATIONS` iterations (1 by default). `poison` is the macro of Timecop which calls
`VALGRIND_MAKE_MEM_UNDEFINED`.

The run by hand, in `./ct.sh shell`:

```bash
cd /work/t01_pin_check
python3 /toolchain/ct-tools/tiicttools.py ct-tests \
    --entry_point /repo/exercises/toolchain/entry_points/t01_pin_check.json --tools timecop \
    --target_basename ex_pin_check --path_to_library /work/t01_pin_check/lib \
    --path_to_includes /repo /repo/exercises --libraries exercises \
    --base-dirs /repo/src /repo/exercises --additional_tool_options timeout=300
```

`timecop/timecop_report.json` is the report in the "code quality" format which a GitLab merge request
displays: one entry for each finding, with a severity (`critical`), a description
(`UninitCondition: Conditional jump or move depends on uninitialised value(s) (Control Flow Leak) [Timecop]`),
a fingerprint, and the location (`exercises/reading/r01_pin_check.c`, line 6). The complete report of Valgrind,
with the stack of calls, is `timecop/ex_pin_check/ex_pin_check.xml`.

## T2 - Writing an entry point

`entry_points/t02_sbox_layer.json`. The five fields:

```json
"initialization": ["uint8_t state[EX_BLOCK_BYTES] = {0}", "uint8_t round_key[EX_BLOCK_BYTES] = {0}"],
"function_call": "ex_sbox_layer(state, round_key);",
"return_type": "void",
"secret_arguments": ["round_key"],
"random_data": ["state", "round_key"],
```

```
gcc -g -O2, timecop: leak [memory-access]
  valgrind (timecop): 2 error(s) reported on secret (poisoned) data
  UninitValue: Use of uninitialised value of size 8
  at ex_sbox_layer (r03_sbox_layer.c:11)
```
```
gcc -g -O2, binsec: leak [memory-access]
  [checkct:result] Instruction 0x7ffff7faad82 has memory access leak
  [checkct:result] Program status is : insecure
  [checkct:info] 1 visited path covering 31 instructions
  [checkct:info] 11 / 11 control flow checks pass
  [checkct:info] 31 / 33 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

Both tools report a memory access at a secret address (second rule), at line 11: the two lookups in the table.
This is the answer to R3.

The call may only name the declared arguments: the generator of the harness reads the arguments of the call to
find their declarations, and stops on an expression such as `f(a & 0xFF)`. A function which needs prepared
inputs is tested through a small wrapper (`ct_tests/wrappers/` in the library).

## T3 - A leak which is not reported

The entry point declares `g` secret, and `k`, the scalar, public.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
```
```
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 9 visited paths covering 39 instructions
  [checkct:info] 1187 / 1187 control flow checks pass
  [checkct:info] 1192 / 1192 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

Both tools answer "secure", and both are right about the question they were asked: the loop bound depends on
`k`, which they were told is public (Binsec explores the nine possible lengths as public alternatives), and `g`
is only added and masked. With the scalar declared secret (`entry_points/t03_scalar_mul.json` here):

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
  at ex_scalar_mul (r06_scalar_mul.c:8)
```
```
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7faae36 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 9 visited paths covering 39 instructions
  [checkct:info] 1179 / 1180 control flow checks pass
  [checkct:info] 1192 / 1192 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

The sentences of the book: "a leak on an input which was declared public is not reported" (section on AI
agents), and "the secret inputs of each target are the ones named in its description: a mistake in a
description is a mistake in the result" (paragraph "What the results do not say"). The declaration of the
secrets is the part of the test which a human has to review.

## T4 - A report which is not a leak

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
  at ex_expand_public (r13_expand_public.c:13)
```
```
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7faad64 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 0 visited path covering 218 instructions
  [checkct:info] 1109 / 1110 control flow checks pass
  [checkct:info] 1555 / 1555 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
```

Line 13 is `if (candidate < EX_Q)`, the rejection. The tool is not wrong: it was told that `rho` is secret,
and a branch does depend on it. The declaration is wrong. `rho` is public, so the right correction is in the
entry point (remove `rho` from `secret_arguments`), not in the function (there is nothing to fix) and not in
the policy (a suppression is for a value which is derived from secrets and public nevertheless; here the input
itself is public).
(Binsec spent its whole time limit on this target after reporting the leak: the exploration forks at each
candidate.)

With an empty list of secrets, Timecop runs and reports nothing (nothing is poisoned), and Binsec does not
run: the script which the toolchain generates contains the line `secret global` followed by nothing, which
Binsec rejects ("Parse error"). A target without secret cannot be given to Binsec with this version of the
toolchain; it also has nothing to prove.

## T5 - A public bit computed from secrets

1. `if (!rejected)` (line 28) is the only branch which depends on a secret: `rejected` is computed from `z`,
   hence from `s` and from the seed. The loops have public bounds and the test of each coefficient is done with
   masks. It is not a violation: the scheme publishes whether an attempt is accepted (the signature is output
   or not), each attempt uses a fresh mask, and one bit is revealed for the whole attempt (items of the
   checklist: "Rejection sampling of a secret is acceptable only on fresh randomness, and only if a single
   accept bit is revealed"; "Inside a rejected attempt, everything is secret").
2. Timecop reports that branch, and Binsec too:

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
  at ex_sign_with_aborts (t05_sign_with_aborts.c:28)
```
```
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fab189 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 4 visited paths covering 283 instructions
  [checkct:info] 1222 / 1223 control flow checks pass
  [checkct:info] 2144 / 2144 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
```

3. The gate fails: the report prints `Verdict: **FAIL**`, the reason
   `timecop/ex_sign_with_aborts[default]: 1 unsuppressed finding(s) (1 new)`, the line of the target
   (`ct | insecure | FINDING`), and the finding with its class (`control-flow`), its location
   (`t05_sign_with_aborts.c:28`) and its status (`new`). The exit code is 1.
4. `entry_points/t05_policy.json` here adds:

```json
"suppressions": [{
  "id": "sign-with-aborts-accept-bit",
  "tool": "timecop",
  "target": "ex_sign_with_aborts",
  "function": "ex_sign_with_aborts",
  "leak_class": "control-flow",
  "reason": "Signature with aborts: the single bit 'rejected' (computed over all the coefficients without branch) decides whether the attempt is output. Each attempt uses a fresh mask, and the number of attempts is public by design.",
  "reviewed_by": "the reader"
}]
```

   The gate then prints `Verdict: **PASS**`; the target is shown as `OBS` with one suppressed finding, and the
   finding has the status `suppressed` with the identifier of the suppression. Exit code 0.
5. No: the new early exit would be a control-flow report of Timecop in the function `ex_sign_with_aborts`,
   which is exactly what the suppression accepts. A suppression hides every report of its class in its
   function. The consequences: keep the function which tests a public bit as small as possible, and away from
   the code which handles the secrets. The library does this: the rejection conditions are computed, without
   branch, in functions of their own, which return a bit to the caller, and only the caller branches (see the
   paragraph on the norm test of FN-DSA and the encapsulation of Classic McEliece in "The tools found leaks
   which the review had missed"). A suppression may also name a line, at the price of breaking at each edit.

## T6 - Reading the answer of Binsec

```
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7faa790 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 7 visited paths covering 30 instructions
  [checkct:info] 22 / 23 control flow checks pass
  [checkct:info] 38 / 38 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

1. Seven paths: the comparison stops at the first, second, ..., sixth digit, or goes to the end. With
   `DIGITS` = 8 (`entry_points/t06_pin_check_8.json`), nine:

```
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7faad00 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 9 visited paths covering 30 instructions
  [checkct:info] 28 / 29 control flow checks pass
  [checkct:info] 48 / 48 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

2. `binsec/binsec_report.json` gives, for the finding, the description
   `Control flow leak detected at: /repo/exercises/reading/r01_pin_check.c:6 [binsec]` and the location
   (line 6): the toolchain has translated the address of the instruction into a source line with the debug
   information (`-g`).
3. The script ends with

```
secret global stored_pin
public global typed_pin
halt at <exit>
explore all
```

   Both arrays are replaced with symbols. For the secret one, Binsec follows two executions which may differ;
   the public one has the same unknown value in both. Binsec therefore answers for all the typed PINs, not for
   one.
4. The check which fails is the one of the conditional jump of the comparison, the instruction which is
   reported. The other checks are on jumps whose condition depends on public values only (the counter of the
   loop).

## T7 - Unknown

1. Ten iterations:

```
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 160 instructions
  [checkct:info] 805 / 805 control flow checks pass
  [checkct:info] 1252 / 1252 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

   The log gives `max path depth 10483`: one path of 10,483 instructions.
2. Five thousand iterations (`entry_points/t07_iterated_hash_long.json`):

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
```
```
gcc -g -O2, binsec: unknown
  - 1 paths have reached the maximal depth and have been cut (-sse-depth)
  [checkct:result] Program status is : unknown
  [checkct:info] 0 visited path covering 156 instructions
  [checkct:info] 76623 / 76623 control flow checks pass
  [checkct:info] 116857 / 116857 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
  - 1 paths have reached the maximal depth and have been cut (-sse-depth)
```

   Timecop runs the function to its end and reports nothing. Binsec stops after 1,000,000 instructions
   and answers `unknown`.
3. About 1,050 instructions for each iteration (10,483 for ten, a part of which is outside the loop): the limit
   is reached a little above 950 iterations. Check:

```
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 160 instructions
  [checkct:info] 75205 / 75205 control flow checks pass
  [checkct:info] 114712 / 114712 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```
```
gcc -g -O2, binsec: unknown
  - 1 paths have reached the maximal depth and have been cut (-sse-depth)
  [checkct:result] Program status is : unknown
  [checkct:info] 0 visited path covering 156 instructions
  [checkct:info] 76623 / 76623 control flow checks pass
  [checkct:info] 116857 / 116857 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
  - 1 paths have reached the maximal depth and have been cut (-sse-depth)
```

4. `unknown` says nothing about the function: not that it leaks, not that it does not. Every check which Binsec
   made before it stopped passed, and this is not a proof. The gate counts an `unknown` on a constant-time
   target as a failure (`unknown_is_failure`). The library gates such targets with Timecop only, records the
   output of Binsec without counting it as a success, and relies on the fact that their building blocks, which
   are short enough, are proved by Binsec. Here the building block is one application of the hash: proving
   the function for a small number of iterations, as in point 1, and testing the long one with Timecop is the
   same approach.

## T8 - Testing the test

1. Before A1 is done, `ex_bytes_compare` is its reference:

```
gate, timecop (functions as distributed)
## Verdict: **FAIL**
- timecop/ex_bytes_compare[default]: 2 unsuppressed finding(s) (2 new)
| Tool | Target | Expect | Tool status | Result | Open (new) | Known | Suppressed | Notes |
| timecop | `ex_bytes_compare` | ct | insecure | **FINDING** | 2 (2) | 0 | 0 |  |
| timecop | `ex_bytes_compare_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
```
```
gate, binsec (functions as distributed)
## Verdict: **FAIL**
- binsec/ex_bytes_compare[default]: 2 unsuppressed finding(s) (2 new)
| Tool | Target | Expect | Tool status | Result | Open (new) | Known | Suppressed | Notes |
| binsec | `ex_bytes_compare` | ct | insecure | **FINDING** | 2 (2) | 0 | 0 |  |
| binsec | `ex_bytes_compare_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
```

   The gate fails because the target which is expected constant time is reported; the negative control is
   reported too, as expected, and does not count against the verdict.
2. With the corrected function (`EX_SOLUTIONS=1`):

```
gate, timecop (corrected functions)
## Verdict: **PASS**
| Tool | Target | Expect | Tool status | Result | Open (new) | Known | Suppressed | Notes |
| timecop | `ex_bytes_compare` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_bytes_compare_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
```
```
gate, binsec (corrected functions)
## Verdict: **PASS**
| Tool | Target | Expect | Tool status | Result | Open (new) | Known | Suppressed | Notes |
| binsec | `ex_bytes_compare` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_bytes_compare_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
```

3. The pair of A3, with the corrected function:

```
gate, timecop (corrected functions)
## Verdict: **FAIL**
- NEGATIVE CONTROL timecop/ex_gf256_mul_not_constant_time: expected ['control-flow'] but got none; the pipeline is not detecting leaks
| Tool | Target | Expect | Tool status | Result | Open (new) | Known | Suppressed | Notes |
| timecop | `ex_gf256_mul` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_gf256_mul_not_constant_time` | leak | secure | **CONTROL BROKEN** | 0 (0) | 0 | 0 |  |
## Limits
- TIMECOP only sees the path taken by the concrete inputs of each harness run.
- TIMECOP without the variable-latency Valgrind patch does not report div/idiv on secrets.
- BINSEC results hold up to the exploration bound; UNKNOWN is never reported as secure.
- Neither tool models cache-line timing, speculative execution, power or EM leakage.
- Results are valid for the compiler, flags and build variant listed above only.
- AI triage text is advisory: the gate verdict comes from tool output and the reviewed policy.
```

   The gate fails although the function is correct: the negative control `ex_gf256_mul_not_constant_time` is
   expected to leak, and in this build (gcc 13.3, `-O2`) the tools do not report it. For the gate this means
   that the test may be blind. Here the test is not blind, the compiler has removed the leak: the reference is
   a function "without a leak in this build" (`no-leak-in-this-build` in `ct_tests/README.md`). Its place in a
   policy is `expect: ct` for this build, with its claim recorded elsewhere, and a second run on a build
   without optimisation, where both tools do report it (see A3). It cannot be a negative control.
4. A gate which only checks "nothing is reported" passes when the tool did not run, when the harness did not
   call the function, or when the secrets were not declared: T3 is such a test, which passes without testing
   what matters. A negative control is a function which is known to leak, declared with the same secrets: if
   the tools do not report it, the gate fails.

## T9 - Two builds

| Function | Timecop `-O2` | Binsec `-O2` | Timecop `-O0` | Binsec `-O0` |
|---|---|---|---|---|
| `ex_gf256_multiply` (R4) | secure | secure | leak (control-flow) | leak (control-flow) |
| `ex_otp_digits` (R7) | secure | secure | secure | secure |
| `ex_aead_open` (R11) | secure | secure | leak (control-flow) | unknown |
| `ex_norm_check` (R17) | leak (control-flow) | leak (control-flow) | leak (control-flow) | leak (control-flow) |

(`entry_points/t09_O0.json` is the copy with `-g -O0`.)

- `ex_gf256_multiply` (R4): the two short `if`, each with one assignment, are translated without a jump at
  `-O2`.
- `ex_aead_open` (R11): `if (difference != 0) return 0; return 1;` becomes a flag-setting instruction at
  `-O2`. At `-O0` Timecop reports the branch, and Binsec does not conclude.
- `ex_otp_digits` (R7) is reported in neither build: the divisions by constants are multiplications in both.
- `ex_norm_check` (R17) is reported in both builds: an early exit cannot be compiled away.

None of the four is acceptable as it is in a library: R17 leaks in every build; R4 and R11 are free of leaks
only by a decision of the compiler; R7 uses `/` and `%` on a secret, and is "without a leak in this build" in
both builds, which is still a property of the builds and not of the source. A function of this last kind is the
most deceptive: the two builds agree, and a third one (another compiler, `-Os`, another processor) can contain
the division. The chapter on platforms shows such builds.

## T10 - What Timecop does not follow

The function breaks two rules: a load at a secret address (line 9) and a branch on the value which was
loaded, which depends on the secret (line 10). At `-O0`:

```
gcc -g -O0, timecop: leak [memory-access]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitValue: Use of uninitialised value of size 8
  at ex_lookup_then_branch (t10_lookup_then_branch.c:9)
```
```
gcc -g -O0, binsec: leak [control-flow, memory-access]
  [checkct:result] Instruction 0x7ffff7fabfa5 has memory access leak
  [checkct:result] Instruction 0x7ffff7fabfb5 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 5952 visited paths covering 42 instructions
  [checkct:info] 23818 / 23819 control flow checks pass
  [checkct:info] 119132 / 119133 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
  [checkct:warning] Exploration is incomplete
```

Timecop reports the memory access only; Binsec reports both (and stops at its time limit: the exploration
forks at each of the 16 branches). The book explains it in the section on Timecop and in "The two tools do not
see the same things": once Valgrind has reported that the address of a load is undefined, it treats the value
which was loaded as defined, and the branch on it is not reported.

At `-O2` (`entry_points/t10_lookup_O2.json`):

```
gcc -g -O2, timecop: leak [memory-access]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitValue: Use of uninitialised value of size 8
  at ex_lookup_then_branch (t10_lookup_then_branch.c:10)
```
```
gcc -g -O2, binsec: leak [memory-access]
  [checkct:result] Instruction 0x7ffff7fab7de has memory access leak
  [checkct:result] Program status is : insecure
  [checkct:info] 1 visited path covering 28 instructions
  [checkct:info] 19 / 19 control flow checks pass
  [checkct:info] 23 / 24 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

The compiler has replaced `if (weight & 1) count++` with an addition of the bit: the branch is not in this
binary, and both tools report the memory access only.

Consequence: when Timecop reports a memory access, removing the table lookup is not the end of the correction.
Everything computed from the loaded value was hidden from the tool; run it again after the correction, and
run Binsec when the function is short enough.

## T11 - The inputs which the harness fixes

With `LEN` = 16, the entry point of the exercise:

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
```
```
gcc -g -O2, binsec: secure
  [checkct:result] Program status is : secure
  [checkct:info] 1 visited path covering 46 instructions
  [checkct:info] 21 / 21 control flow checks pass
  [checkct:info] 40 / 40 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

Both are right about what they tested, the call with `len` = 16, and wrong about the function: for a length
above 16 it uses a loop with an early exit. With `LEN` = 32 (`entry_points/t11_tag_equal_32.json`):

```
gcc -g -O2, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
  at ex_tag_equal (t11_tag_equal.c:14)
```
```
gcc -g -O2, binsec: leak [control-flow]
  [checkct:result] Instruction 0x7ffff7fab828 has control flow leak
  [checkct:result] Program status is : insecure
  [checkct:info] 33 visited paths covering 46 instructions
  [checkct:info] 100 / 101 control flow checks pass
  [checkct:info] 168 / 168 memory access checks pass
  [checkct:info] 0 / 0 division checks pass
```

Binsec explores all the paths for all the values of the *secret* inputs, and of the public inputs which are
left symbolic (here `b`). `len` is initialised by the entry point: it is a constant of the harness, and the
branch `if (len <= 16)` has one outcome. The proof is "for the binary which was analysed and for the public
inputs which were fixed" (section on Binsec).

Rule: the public inputs which select a code path (lengths, parameter sets, modes, flags) must be listed, and
each value which leads to different code needs its own target. For a function with a threshold: one target
on each side, and one at the threshold.

## T12 - A report without a secret

```
gcc -g -O0, timecop: leak [control-flow]
  valgrind (timecop): 1 error(s) reported on secret (poisoned) data
  UninitCondition: Conditional jump or move depends on uninitialised value(s)
  at ex_count_nonzero (t12_count_nonzero.c:11)
```

Line 11 is `if (block[i] != 0)`. The entry point calls the function with `len` = 12: the first loop writes 12
bytes of `block`, and the second one reads 16. The last four bytes were never written. Timecop recognises a
secret as *uninitialised memory*: it cannot tell a value which was marked secret from a value which really is
uninitialised, and Valgrind reports both. The report is a real bug, of another kind: the function returns a
result which depends on what was on the stack.

The correction: initialise the block (`uint8_t block[16] = {0};`), or count over `len` bytes only.

Such a report must never be suppressed: it is not a public value which the tool takes for a secret, it is an
undefined value, and the result of the function is wrong. It also shows that the reports of the tool depend
on the build: with `-g -O2` (`entry_points/t12_count_nonzero_O2.json`) nothing is reported, the compiler having
translated the count without a conditional jump, and the bug is still there.

```
gcc -g -O2, timecop: secure
  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
```

The address sanitizer does not see this bug (the bytes are inside the array: the tests of the exercises pass
under it); it takes a tool which tracks uninitialised memory, which is what Valgrind's memory checker, hence
Timecop, does, when the binary branches on such a value.

## T13 - A gate for the exercises

1. `entry_points/t13_policy.json`. The ten rewritten functions are `expect: ct`. Seven references are negative
   controls (`expect: leak`) with the class `control-flow` for Timecop and, except for one, for Binsec. The
   reference of A12 names Timecop only: Binsec does not conclude on it at `-O2` (see A12), and a class which
   is expected and not reported would make the gate fail. The three references which the tools do not report
   in this build (`ex_gf256_mul_not_constant_time`, `ex_reduce12289_not_constant_time`,
   `ex_compress5_not_constant_time`) are `expect: ct`, as the library does for its targets
   `no-leak-in-this-build`: in this build the tools must report them secure, and a change of this verdict is
   something to look at.
2. With the corrected functions:

```
gate, timecop (corrected functions)
## Verdict: **PASS**
| Tool | Target | Expect | Tool status | Result | Open (new) | Known | Suppressed | Notes |
| timecop | `ex_bytes_compare` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_bytes_compare_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| timecop | `ex_gf256_mul` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_gf256_mul_not_constant_time` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_mod_add61` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_mod_add61_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| timecop | `ex_row_echelon` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_row_echelon_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| timecop | `ex_reduce12289` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_reduce12289_not_constant_time` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_aead_decrypt` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_aead_decrypt_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| timecop | `ex_kem_decaps` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_kem_decaps_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| timecop | `ex_compress5` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_compress5_not_constant_time` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_norm_exceeds` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_norm_exceeds_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| timecop | `ex_sort8` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_sort8_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
```
```
gate, binsec (corrected functions)
## Verdict: **PASS**
| Tool | Target | Expect | Tool status | Result | Open (new) | Known | Suppressed | Notes |
| binsec | `ex_bytes_compare` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_bytes_compare_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| binsec | `ex_gf256_mul` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_gf256_mul_not_constant_time` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_mod_add61` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_mod_add61_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| binsec | `ex_row_echelon` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_row_echelon_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 | Exploration incomplete: timeout has left (at least) 32 pending paths (-sse-timeout) |
| binsec | `ex_reduce12289` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_reduce12289_not_constant_time` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_aead_decrypt` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_aead_decrypt_not_constant_time` | leak | unknown | **CONTROL OK** | 0 (0) | 0 | 0 | Exploration incomplete: 2 SMT solver queries remain unsolved (-fml-solver-timeout) |
| binsec | `ex_kem_decaps` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_kem_decaps_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 | Exploration incomplete: 1 SMT solver queries remain unsolved (-fml-solver-timeout) |
| binsec | `ex_compress5` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_compress5_not_constant_time` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_norm_exceeds` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_norm_exceeds_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| binsec | `ex_sort8` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| binsec | `ex_sort8_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 | Exploration incomplete: timeout has left (at least) 6 pending paths (-sse-timeout) |
```

   With the functions as distributed (each one calls its reference):

```
gate, timecop (functions as distributed)
## Verdict: **FAIL**
- timecop/ex_bytes_compare[default]: 2 unsuppressed finding(s) (2 new)
- timecop/ex_mod_add61[default]: 1 unsuppressed finding(s) (1 new)
- timecop/ex_row_echelon[default]: 2 unsuppressed finding(s) (2 new)
- timecop/ex_aead_decrypt[default]: 1 unsuppressed finding(s) (1 new)
- timecop/ex_kem_decaps[default]: 1 unsuppressed finding(s) (1 new)
- timecop/ex_norm_exceeds[default]: 1 unsuppressed finding(s) (1 new)
- timecop/ex_sort8[default]: 1 unsuppressed finding(s) (1 new)
| Tool | Target | Expect | Tool status | Result | Open (new) | Known | Suppressed | Notes |
| timecop | `ex_bytes_compare` | ct | insecure | **FINDING** | 2 (2) | 0 | 0 |  |
| timecop | `ex_bytes_compare_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| timecop | `ex_gf256_mul` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_gf256_mul_not_constant_time` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_mod_add61` | ct | insecure | **FINDING** | 1 (1) | 0 | 0 |  |
| timecop | `ex_mod_add61_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| timecop | `ex_row_echelon` | ct | insecure | **FINDING** | 2 (2) | 0 | 0 |  |
| timecop | `ex_row_echelon_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| timecop | `ex_reduce12289` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_reduce12289_not_constant_time` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_aead_decrypt` | ct | insecure | **FINDING** | 1 (1) | 0 | 0 |  |
| timecop | `ex_aead_decrypt_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| timecop | `ex_kem_decaps` | ct | insecure | **FINDING** | 1 (1) | 0 | 0 |  |
| timecop | `ex_kem_decaps_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| timecop | `ex_compress5` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_compress5_not_constant_time` | ct | secure | **PASS** | 0 (0) | 0 | 0 |  |
| timecop | `ex_norm_exceeds` | ct | insecure | **FINDING** | 1 (1) | 0 | 0 |  |
| timecop | `ex_norm_exceeds_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
| timecop | `ex_sort8` | ct | insecure | **FINDING** | 1 (1) | 0 | 0 |  |
| timecop | `ex_sort8_not_constant_time` | leak | insecure | **CONTROL OK** | 0 (0) | 0 | 0 |  |
```

   Seven functions make the gate fail. Three do not, although they only call their reference:
   `ex_gf256_mul`, `ex_reduce12289` and `ex_compress5`, whose references have no leak in this build. For
   these three, the gate cannot tell the exercise done from the exercise not done: the tools check a binary,
   and the two binaries are equally free of reported leaks. What makes the rewritten version better is a
   property of the source (no branch, no `/`, no `%` on a secret), which is checked by reading it, and
   which matters for the builds which were not tested.
   In the report of Binsec, the reference of A12 has the tool status `unknown` and the result `CONTROL OK`:
   a negative control is not required to be proved, only not to be reported secure by a tool which is
   expected to see it.
3. ERROR is the verdict when the output of a tool cannot be used: the tool did not run, its report is missing,
   empty or truncated, the harness did not compile. "No output" must not be read as "no finding": a gate which
   returned PASS in these cases would pass whenever the test is broken. The policy keeps `error_is_failure`
   and `unknown_is_failure` set.
4. Not executed here: there is no continuous integration attached to the exercises. The description follows
   the templates of the toolchain (`templates/ct-toolchain.yml`, and section 9 of `ct-tools/ct_agent/README.md`).
   - A job `build_lib` which compiles the shared library with the flags of the entry point and keeps it as an
     artefact.
   - Two jobs `ct_timecop` and `ct_binsec` which extend `.tii_dast_codequality`, with `TOOL_NAME` set to the
     tool and `OTHER_TOOLCHAIN_ARGS` to the options of the toolchain (`--entry_point ... --path_to_library ...
     --path_to_includes ... --libraries exercises --base-dirs ...`, plus `--binsec_features control-flow
     memory-access divisor dividend` for Binsec). Each keeps its output directory (`timecop/`, `binsec/`) as an
     artefact, and its report is shown in the merge request.
   - A job `ct_gate` which extends `.tii_dast_ct_gate`, with `needs: [build_lib, ct_timecop, ct_binsec]`,
     `CT_GATE_TOOLS: 'timecop binsec'` and `CT_GATE_ARGS` giving the entry point, the policy, the source
     directories and the library. It needs the output directories of the two tool jobs (what it parses) and the
     library (to translate the addresses reported by Binsec into source lines). It fails the pipeline on FAIL
     and on ERROR, and keeps `ct_results/` as an artefact in all cases.
5. The policy is code which decides what the pipeline accepts: a suppression or a change of `expect` can turn
   a failing gate into a passing one without any change of the library. It is modified by the maintainers of
   the library only, in a commit of its own, reviewed like the code; each suppression names a function and a
   class and gives a reason which the reviewer can check against the specification. An agent, or a contributor,
   who writes code must not be able to make its own gate pass by editing the policy: the gate runs in the
   pipeline, on the policy of the protected branch.
