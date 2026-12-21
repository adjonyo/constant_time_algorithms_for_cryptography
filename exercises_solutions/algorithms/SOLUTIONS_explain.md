# The algorithms of the book: solutions of the "read and explain" exercises

Exercises A2, A4, A6, A7, A9, A11, A13, A16, A17, A19, A20, A21, A22, A23, A24 and A26 of the chapter
"The algorithms of the book" (`exercises/text/algorithms/aNN.tex`).

Conventions used below.

- All the tool outputs are quoted from `ct_tests/results/<module>.json` (field `capture` of `tools.timecop`,
  `tools.binsec`, `unoptimised.*` and `binsec_attempt`). They hold for the build of the book: GCC 13.3, `-g -O2`,
  x86-64, in the image of the toolchain; the lines marked `-O0` are the second run recorded for the targets
  declared `no-leak-in-this-build`. The same captures are printed in the appendix of the book (`book/evidence.tex`).
- "Line N" is a line of the source file of the library at the time the results were recorded; the text of the line
  is given each time, so that the answer can be checked if the file has moved.
- The three rules are the ones of `book/introduction.tex` (label `sec:three_rules`): 1 control flow, 2 memory access,
  3 variable-time instruction.
- When an explanation is an argument of the author of the solution, and not a fact recorded in the repository,
  it is introduced by "Explanation:" or "Argument:".


## A2 - The mask and the value barrier

Sources: `src/utils/utils.c` (functions `utils_value_barrier_uint32_t`, `utils_mask_uint32_t`,
`utils_mask_uint32_t_not_constant_time`), `book/chapters.tex` (sections `sec:branching`, `sec:compiler`),
`ct_tests/targets/utils.py`, `ct_tests/results/utils.json`.

1. Rule 1. `return bit ? 0xFFFFFFFFu : 0x00000000u;` (`utils.c:182`) uses the conditional operator `?:`, which the
   statement of the rule lists among the operators which hide a branch. The comment of the function says it:
   "the conditional expression is usually compiled as a branch on the secret bit, or the compiler is at least free
   to do so". The secret is `bit` (the only argument; `secret = ['a']` in the target, `a` being the name of the
   variable of the harness).

2. `(bit | (0u - bit)) >> 31u`:

   | `bit` | `0u - bit` | `bit \| (0u - bit)` | result |
   |---|---|---|---|
   | `0` | `0x00000000` | `0x00000000` | 0 |
   | `1` | `0xFFFFFFFF` | `0xFFFFFFFF` | 1 |
   | `6` | `0xFFFFFFFA` | `0xFFFFFFFE` | 1 |
   | `0x80000000` | `0x80000000` | `0x80000000` | 1 |

   The most significant bit of `bit | -bit` is 1 exactly when `bit` is not zero. `0u - bit` alone is a mask only
   when `bit` is 0 or 1 (for 6 it is `0xFFFFFFFA`): the function accepts any value and first maps the nonzero ones
   to 1.

3. Before the barrier the compiler can prove that `is_non_zero` is 0 or 1 (it is a word shifted right by 31), hence
   that `0u - is_non_zero` is all zeros or all ones, hence that `b ^ (mask & (a ^ b))` is a selection between `a`
   and `b`. It is then allowed to compile the selection as it considers best: a conditional move, or a conditional
   jump (section `sec:compiler`; the Clangover case is exactly this). The barrier XORs the value with a `volatile`
   variable which is always zero: the output is equal to the input, but the compiler has to assume that it can be
   any 32-bit value, and `0u - value` is then no longer a recognisable mask. Cost: one load of the volatile variable
   and one XOR at each call.

4. Recorded outputs.

   `utils_mask_uint32_t` (claim `ct`), `-O2`: Timecop secure, Binsec secure.
   ```
   valgrind (timecop): 0 error(s) reported on secret (poisoned) data
   [checkct:result] Program status is : secure (0.219)
   [checkct:info] 1 visited path covering 28 instructions
   [checkct:info] 5 / 5 control flow checks pass
   [checkct:info] 12 / 12 memory access checks pass
   ```
   `utils_mask_uint32_t_not_constant_time` (claim `no-leak-in-this-build`, reason "conditional expression on the
   secret"), `-O2`: Timecop secure, Binsec secure.
   ```
   valgrind (timecop): 0 error(s) reported on secret (poisoned) data
   [checkct:result] Program status is : secure (0.368)
   [checkct:info] 1 visited path covering 16 instructions
   [checkct:info] 3 / 3 control flow checks pass
   [checkct:info] 8 / 8 memory access checks pass
   ```
   The same function at `-O0`: Timecop insecure, Binsec insecure.
   ```
   valgrind (timecop): 1 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at utils_mask_uint32_t_not_constant_time (utils.c:182)
   [checkct:result] Instruction 0x7ffff7fae5dd has control flow leak (0.152s)
   [checkct:result] Program status is : insecure (0.161)
   [checkct:info] 2 visited paths covering 22 instructions
   [checkct:info] 5 / 6 control flow checks pass
   ```
   The barrier itself, `utils_value_barrier_uint32_t`, is a target too, reported secure by both tools.
   A good prediction is therefore "secure / insecure" for the pair only if one predicts the `-O0` build; at `-O2`
   the answer is "secure / secure", with one path for each.

5. No. The source breaks rule 1; what has been established is that *this binary* (GCC 13.3, `-O2`, x86-64) contains
   no conditional jump on the bit: Binsec explored a single path and all its control-flow checks pass. Without
   optimisation the same source gives a binary with the jump. The property belongs to the build and not to the
   function (table "Variable-time function, secure at -O2" of `sec:toolchain_results`, file
   `book/evidence_noleak.tex`); nothing guarantees it for another compiler, version, option or target.
   `utils_mask_uint32_t` does not depend on this. Note that the policy (`ct_tests/entry_points/policy/utils.json`)
   lists the variable-time function with `"expect": "ct"`: for the gate, a `no-leak-in-this-build` target must be
   reported secure on the build which is tested.


## A4 - Three inversions and a public exponent

Sources: `src/binary_field/binary_field.c`, `book/chapters.tex` (`sec:inversion`, `sec:square_and_multiply`,
`sec:gcd_inversion`, `sec:school_book`), `ct_tests/targets/binary_field.py`, `ct_tests/results/binary_field.json`.

1. `binary_field_exponentiation_inv_not_constant_time` is
   `binary_field_square_multiply_not_constant_time(c, a, MULTIPLICATIVE_ORDER_GF_2_23 - 2)`. Its target is declared
   `ct`, with `secret = ['a']` and the note: "The exponent 2^23 - 2 of this exponentiation is a public constant: the
   branches on its bits do not depend on a secret, and both tools are expected to report the function as secure."
   Recorded: Timecop secure, Binsec secure.
   ```
   valgrind (timecop): 0 error(s) reported on secret (poisoned) data
   [checkct:result] Program status is : secure (0.653)
   [checkct:info] 1 visited path covering 355 instructions
   [checkct:info] 1351 / 1351 control flow checks pass
   ```
   `binary_field_square_multiply_not_constant_time` is declared `leak` with `secret = ['a', 'd']`, reason "branch on
   each bit of the secret exponent". Recorded: Timecop insecure, Binsec insecure.
   ```
   valgrind (timecop): 1 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at binary_field_square_multiply_not_constant_time (binary_field.c:1092)
   [checkct:result] Instruction 0x7ffff7f8851d has control flow leak (0.389s)
   [checkct:result] Program status is : insecure (300.325)
   [checkct:info] 107906 visited paths covering 347 instructions
   ```
   Line 1092 is `if (d & (1u << i)) {`. The machine code is the same in the two targets; the only difference is the
   declaration of what is secret. In the first target `d` is a constant of the program, and the branch is on a public
   value: "constant time" is a statement about a function *and* a classification of its inputs. This is why the
   function exists "only for the sake of completeness" (its comment), and why the inversion by addition chain
   (`binary_field_ac_inv`) has no counterpart at all.

2. The four leaks of the comment: "the number of iterations of the loop, the branch which swaps the polynomials,
   the computation of the degrees and the amounts of the shifts all depend on the secret input".

   | leak | line | rule | what is learnt |
   |---|---|---|---|
   | number of iterations | `while (u != 1)` (1150), and the special case `if (u == 0)` (1146) | 1 | the number of steps of Euclid's algorithm on `a`; whether `a = 0` |
   | swap | `if (j < 0)` | 1 | at each step, which of `u`, `v` has the larger degree |
   | degrees | `while (x > 1)` in `binary_field_word_degree` (1128) | 1 | the degree of `u` and of `v` at each step |
   | shifts | `u ^= v << j; g1 ^= g2 << j;` | 3 | `j`, the difference of the degrees, on a processor whose shift takes a time which depends on the amount |

   The sequence of the degrees is the sequence of the quotients of the Euclidean algorithm: it determines `a`.
   Timecop: insecure.
   ```
   valgrind (timecop): 9 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at binary_field_gcd_inv_not_constant_time (binary_field.c:1146)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at binary_field_gcd_inv_not_constant_time (binary_field.c:1150)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at binary_field_word_degree (binary_field.c:1128)
   ```
   The three lines are the test of zero, the condition of the loop, and the loop which computes a degree.
   Binsec: insecure, four leaking instructions, all of the class control flow, exploration incomplete.
   ```
   [checkct:result] Instruction 0x7ffff7f88605 has control flow leak (0.359s)
   [checkct:result] Instruction 0x7ffff7f88616 has control flow leak (0.360s)
   [checkct:result] Instruction 0x7ffff7f8864a has control flow leak (0.376s)
   [checkct:result] Instruction 0x7ffff7f88689 has control flow leak (0.410s)
   [checkct:result] Program status is : insecure (300.227)
   [checkct:info] 338577 / 338581 control flow checks pass
   [checkct:info] 24 / 24 memory access checks pass
   ```
   The leak which neither tool reports is the fourth one, the shift by a secret amount: no finding of the class
   variable-latency is recorded for this target. Explanation: the tools report conditional jumps, addresses and (for the
   patched Valgrind and for Binsec) divisions; the shift instruction of x86-64 takes a time which does not depend on
   its count, and it is not among the instructions which they flag. The leak exists only on processors without a
   barrel shifter (`sec:variable_time_instructions`); see also A20.

3. `2 * BINARY_FIELD_DEGREE - 1 = 45` iterations, for all the inputs. The test "delta > 0 and g(0) = 1" is
   `swap = (uint32_t) (((uint32_t) (-delta)) >> 31u) & (g & 0x1u); swap = 0u - swap;` (the sign bit of `-delta`,
   ANDed with the lowest bit of `g`, turned into a mask). The swap is `t = swap & (f ^ g); f ^= t; g ^= t;` and the same
   for `(v, r)`; the conditional negation of `delta` is `delta = (delta ^ delta_mask) - delta_mask;`. Both tools
   report the function secure (Binsec: "1 visited path covering 111 instructions").

4. Target declared `no-leak-in-this-build`, reason: "branch on each bit of an operand: the optimising compiler
   replaces it with a conditional move". At `-O2`: Timecop secure, Binsec secure ("1 visited path covering 37
   instructions"). At `-O0`: Timecop insecure, Binsec insecure.
   ```
   valgrind (timecop): 1 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at binary_field_carryless_multiplication_schoolbook_not_constant_time (binary_field.c:988)
   [checkct:result] Instruction 0x7ffff7f7b879 has control flow leak (0.143s)
   [checkct:result] Program status is : insecure (300.121)
   [checkct:info] 312388 visited paths covering 112 instructions
   [checkct:info] 1561958 / 1561959 control flow checks pass
   [checkct:warning] Exploration is incomplete:
   ```
   Line 988 is `if ((y >> i) & 0x1u)`. At `-O0` the `if` is a conditional jump executed 23 times: each of the 2^23
   values of the operand `b` is a different path, and Binsec visits as many of them as it can in its 300 seconds
   (312388), after having found the leak in 0.143 s. At `-O2` there is no jump on the operand left in the binary:
   one path covers all the inputs. As in A2, the verdict "secure" belongs to the `-O2` build only.


## A6 - Seven hundred and forty-one steps

Sources: `src/prime_field/prime_field.c` (`PRIME_FIELD_DIVSTEPS`, `prime_field_divsteps_inv`, `prime_field_gcd`,
their counterparts and `prime_field_wide_is_non_zero_not_constant_time`), `book/chapters.tex`
(`sec:prime_field_divsteps`), `ct_tests/targets/prime_field.py`, `ct_tests/results/prime_field.json`.

1. floor((49 * 256 + 57) / 17) = floor(12601 / 17) = 741 (17 * 741 = 12597), and
   floor((49 * 255 + 57) / 17) = floor(12552 / 17) = 738 (17 * 738 = 12546). The bound depends on the size of the
   inputs only, which is public. The number of steps actually needed depends on `a`: stopping at `g = 0` would reveal
   it. Once `g = 0`: `g_is_odd` is the zero mask, so `swap` is zero, `f` and `d` are not touched, `g` is halved and
   remains 0, and `delta` is incremented; `e` is still halved modulo `m`
   (`prime_field_add_masked_half_mod(&e, &e, &d, g_is_odd, m)`), which does not matter because the result is read
   from `d` and from the sign of `f`. The remaining steps are executed for their time, not for their result.

2. Branches of `prime_field_divsteps_inv_not_constant_time` which depend on `a`:

   | line | text | what it depends on |
   |---|---|---|
   | 1013 | `if (a->value[i] != 0)` in `prime_field_wide_is_non_zero_not_constant_time` | condition of `while (...)`: is `g` zero; the helper itself stops at the first nonzero word |
   | 1055 | `if (delta > 0 && (g.value[0] & 0x1u)) {` | sign of `delta` and parity of `g` |
   | 1065 | `if (g.value[0] & 0x1u) {` | parity of `g` |
   | 1075 | `if (f.value[PRIME_FIELD_WIDE_NUMBER_OF_WORDS - 1] >> 31u)` | sign of the final `f` |

   All of them break rule 1. Timecop: insecure, four reports, exactly these lines.
   ```
   valgrind (timecop): 4 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at prime_field_wide_is_non_zero_not_constant_time (prime_field.c:1013)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at prime_field_divsteps_inv_not_constant_time (prime_field.c:1055)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at prime_field_divsteps_inv_not_constant_time (prime_field.c:1065)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at prime_field_divsteps_inv_not_constant_time (prime_field.c:1075)
   ```
   The first report is in the helper which tests whether `g` is zero, i.e. in the condition of the loop.

3. Argument (not in the book). A step is one of three maps, chosen by the two tests:
   swap and add, `(f, g) -> (g, (g - f) / 2)`; add, `(f, g) -> (f, (g + f) / 2)`; neither, `(f, g) -> (f, g / 2)`.
   Each is linear and invertible over the rationals. An attacker who knows the sequence of the branches knows the
   matrix `M` of the product of the `n` steps, with `2^n (f_n, g_n) = M (f_0, g_0)`. The final state is known:
   `g_n = 0` and `f_n = 1` or `-1` (the last branch, line 1075, even tells which). Hence
   `(f_0, g_0) = 2^n M^(-1) (f_n, 0)`, and `g_0 = a`. (The first component must give the public modulus, which is
   a check.) The sequence of the branches is therefore equivalent to `a`. The total time alone reveals less: the
   number of steps (between 501 and 559 for 20 000 random inputs modulo the prime of P-256, 530 on average,
   according to the section) and, since the swap costs more, roughly the number of swaps.

4. The function would execute a number of steps equal to the first index at which `g = 0`: a function of `a`, which is
   visible in the total time. The masks hide which of the three maps is applied at each step, not how many steps there
   are. The extreme case is `a = 0`: `g` is zero from the start and the loop does not run at all (the section gives
   15 ns for the variable-time function on this input, against about 20 microseconds for a random one). This is why
   the section says that an implementation "must not replace [the bound] by a test on g", and why the comment in the
   repository instructions says that the functions "must not be given an early exit".

5. `prime_field_gcd_not_constant_time` is the same loop without `d` and `e`, and it returns `|f|`; in its target both
   operands are secret (`secret = ['a', 'b']`), whereas the inversion has a secret `a` and a public modulus.
   Timecop: insecure, three reports.
   ```
   valgrind (timecop): 3 error(s) reported on secret (poisoned) data
       at prime_field_wide_is_non_zero_not_constant_time (prime_field.c:1013)
       at prime_field_gcd_not_constant_time (prime_field.c:1027)
       at prime_field_gcd_not_constant_time (prime_field.c:1034)
   ```
   (three `UninitCondition` reports; lines 1027 and 1034 are the two tests of the step; there is no final test of
   the sign, because the absolute value is computed by `prime_field_wide_absolute_value`).
   Binsec on the constant-time inversion: one path.
   ```
   [checkct:result] Program status is : secure (3.919)
   [checkct:info] 1 visited path covering 410 instructions
   [checkct:info] 78577 / 78577 control flow checks pass
   [checkct:info] 319593 / 319593 memory access checks pass
   ```
   Binsec on the variable-time inversion: the leak is found in 0.228 s, and the exploration does not end.
   ```
   [checkct:result] Instruction 0x7ffff7fa1a74 has control flow leak (0.228s)
   [checkct:result] Instruction 0x7ffff7fa1c53 has control flow leak (36.592s)
   [checkct:result] Program status is : insecure (300.186)
   [checkct:info] 13 visited paths covering 377 instructions
   [checkct:warning] Exploration is incomplete:
   ```
   (note of the tool: "Exploration incomplete: timeout has left (at least) 36 pending paths (-sse-timeout)").
   Each step forks on the secret, several hundred times: the number of paths is out of reach. A verdict
   *insecure* does not need a complete exploration, one leaking instruction is enough; a verdict *secure* does.
   `prime_field_jump_divsteps_inv_not_constant_time` simply calls `prime_field_divsteps_inv_not_constant_time`, and
   has the same four reports.


## A7 - A swap which the tools cannot tell from another

Sources: `src/prime_field/prime_field.c` (`prime_field_conditional_swap`, `prime_field_conditional_swap_blinded`
and the long comment above `PRIME_FIELD_BLINDING_INCREMENT`), `book/chapters.tex` (`sec:blinded_cswap`, `sec:cswap`),
`ct_tests/targets/prime_field.py`, `ct_tests/results/prime_field.json`.

1. With `t = first[i]`, `s = second[i]`, `v = r (t + s)`, `c0 = (~bit) & (r + 1)`, `c1 = bit + r`, all modulo 2^32:
   - `bit = 0`: `~bit` is all ones, so `c0 = r + 1` and `c1 = r`.
     `first = (r + 1) t + r s - r (t + s) = t`, `second = (r + 1) s + r t - r (t + s) = s`: no exchange.
   - `bit = 1`: `~bit = 0xFFFFFFFE` clears the lowest bit of `r + 1`; `c0 = r` if and only if `r + 1` is odd, i.e.
     `r` even; `c1 = r + 1`. `first = r t + (r + 1) s - r (t + s) = s`, `second = r s + (r + 1) t - r (t + s) = t`:
     exchange.

   `r` must be even for `(~bit) & (r + 1)` to be equal to `(1 - bit) + r`, and so that adding the bit changes the
   lowest bit only, without carry. `r` is a counter which starts at 0 and is incremented by
   `PRIME_FIELD_BLINDING_INCREMENT = 0x5aa5a55a`, an even constant: it is always even. The line
   `bit = (bit | (0u - bit)) >> 31u;` first maps the argument to 0 or 1.

2. In the Hamming distance model, the power consumed depends on the number of bits which change in a register or in
   a memory cell. The masked swap (a) amplifies the secret bit into a word of 32 zeros or 32 ones, and all the values
   computed from it differ in many bits; (b) when the bit is 0, writes back the value which was already in memory, so
   that no bit of the cell changes. In the blinded swap: (a) is removed by `c0` and `c1`, which differ from `r` in one
   bit whatever the secret; (b) is removed by the two writes through the `volatile` pointers,
   `first[i] = aux = c0 * t + c1 * s; first[i] = aux - v;` (and the same for `second`): the first write never writes
   back the old value. `r` is not a secret: it is a counter, public and predictable; the paper and the comment say that
   no random generator is needed, and that a race between threads changes `r` and not the result.

3. No: the masked swap obeys the three rules, and its execution time does not depend on the bit. Recorded verdicts:

   | target | claim | Timecop | Binsec |
   |---|---|---|---|
   | `prime_field_conditional_swap` | ct | secure | secure, "1 visited path covering 44 instructions", "6 / 6 control flow checks pass" |
   | `prime_field_conditional_swap_not_constant_time` | leak | insecure, 1 error at `prime_field.c:509` (`if (bit) {`) | insecure, "Instruction 0x7ffff7f9f516 has control flow leak", "2 visited paths" |
   | `prime_field_conditional_swap_blinded` | ct | secure | secure, "1 visited path covering 63 instructions", "12 / 12 control flow checks pass" |

   The two tools give the same answer for the masked and for the blinded swap: they test time (branches, addresses),
   not power. The note of the target says so: "Hardened against power analysis (Santos and Scott, ePrint 2025/935):
   Timecop and Binsec test the timing only." The claim about power rests on the paper (simulation of a Cortex-M0,
   measurements on a Cortex-M4, as summarised in the paragraph "What is and is not established"), and, for this
   library, on the inspection of the binary of question 4. The library does not measure it.

4. For each word the loop must contain five multiplications and four writes for a swap (three and two for a move),
   and no branch: 40 multiplications and 32 writes for the swap of eight words, which the section reports for GCC 13.3
   and Apple Clang 21 at `-O3`. `volatile` forces the compiler to perform both writes of each word and to keep the
   intermediate value, so that it has nothing to gain by simplifying the blinding away (without it, the authors of the
   paper observed that Clang removes `r`). `noinline` keeps the compiler from learning, in the caller, that the bit is
   0 or 1. None of this is guaranteed by the C standard: the check is to be repeated for each compiler, version and
   target.

5. On the processors whose multiplication takes a time which depends on its operands (the section
   `sec:variable_time_instructions` names the Arm Cortex-M3 and some older processors): the blinded swap multiplies
   the secret words `t` and `s`, where the masked swap only XORs and ANDs them.


## A9 - Three samplers of a vector of given weight

Sources: `src/binary_vector_space/binary_vector_space.c`, `book/chapters.tex` (`sec:gen_vector_with_given_weight`),
`ct_tests/targets/binary_vector_space.py`, `ct_tests/results/binary_vector_space.json`.

Classification: the random words are secret (`secret = ['random_words']`, and `['rejection_words']` for the wrapper of
the sampler by rejection); `weight` and `length` are public (8 and 64 in the targets).

| function | line | rule | what is learnt | Timecop | Binsec | removed by |
|---|---|---|---|---|---|---|
| by rejection | 873: `position = random_words[used++] % length;` | 3 | the value of the random word, through the time of the division | `UninitValue: Variable-latency instruction operand of size 8 is secret/uninitialised` at line 873 | two `dividend leak`, `0 / 2 division checks pass` | `i + ((uint64_t) random_words[i] * (length - i)) >> 32`: multiplication and shift |
| by rejection | 875: `if (support[j] == position) {` ... `break;` | 1 | whether the position is already in the support, and at which index | `UninitCondition` at line 875 | `control flow leak` | comparison with all the following positions, accumulated with OR |
| by rejection | `while (count < weight)` with `if (!already_present) support[count++] = position;` | 1 | the number of rejections = number of random words consumed (also returned in `number_of_random_words_used`) | (no separate line in the capture) | (same) | exactly `weight` words, one per position |
| without rejection, natural | 843: `if (support[j] == support[i]) {` ... `break;` | 1 | whether two positions collide, and where | `UninitCondition` at line 843, 1 error | `control flow leak`, `11668 visited paths` | full scan, then `support[i] = (mask & i) ^ (~mask & support[i])` |

1. The three constructs are the first three rows. The class which the other sampler does not have is the
   variable-time instruction (the division of `%`): Timecop calls it "Variable-latency instruction operand ... is
   secret", Binsec "dividend leak" and counts it in the "division checks". Captures:
   ```
   valgrind (timecop): 3 error(s) reported on secret (poisoned) data
     UninitValue: Variable-latency instruction operand of size 8 is secret/uninitialised
       at binary_vector_space_fixed_weight_support_by_rejection_not_constant_time (binary_vector_space.c:873)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at binary_vector_space_fixed_weight_support_by_rejection_not_constant_time (binary_vector_space.c:875)
   [checkct:result] Instruction 0x7ffff7f8a7d3 has dividend leak (0.220s)
   [checkct:result] Instruction 0x7ffff7f8a80a has dividend leak (0.221s)
   [checkct:result] Instruction 0x7ffff7f8a81a has control flow leak (0.221s)
   [checkct:result] Program status is : insecure (300.218)
   [checkct:info] 0 / 2 division checks pass
   ```
   Here the divisor `length` is a variable, and the compiler cannot replace the division by a multiplication:
   compare with A11.

2. Line 843: the search of a repeated position stops at the first match, and the replacement is a branch. The time
   "reveals whether two positions collide, and where" (comment of the function).
   ```
   valgrind (timecop): 1 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at binary_vector_space_fixed_weight_support_not_constant_time (binary_vector_space.c:843)
   [checkct:result] Instruction 0x7ffff7f8a783 has control flow leak (0.175s)
   [checkct:result] Program status is : insecure (300.146)
   ```

3. Acceptable when the randomness is fresh and never used again: the number of rejections is then independent of the
   positions which are kept, and each rejected value is thrown away. Example: the key generation (the vectors `x`, `y`
   of HQC are specified with a rejection, see A23). Not acceptable when the random words are derived deterministically
   from a secret that the attacker can influence and replay: in the decapsulation of a KEM built with the
   Fujisaki-Okamoto transform, the vector is derived from the decrypted message, so that the time is a function of the
   message, and an attacker who submits chosen ciphertexts learns something about the result of the decryption. This is
   the attack of Guo et al. on HQC and BIKE (section, and comment of the function).

4. Last column of the table. The price is that the distribution is not exactly uniform (the multiplication has a small
   bias, and replacing a repeated position by `i` is not a uniform choice): the deviation has to be taken into account
   in the security analysis of the scheme, by its designers. The constant-time function is reported secure by both tools
   ("1 visited path covering 129 instructions", "171 / 171 control flow checks pass", "0 / 0 division checks pass").


## A11 - Three functions with the same operator

Sources: `src/polynomial_ring/polynomial_ring.c`, `book/chapters.tex` (`sec:variable_time_instructions`,
`sec:montgomery_reduction`, `sec:barrett_reduction`), `book/lattices.tex` (`sec:kyberslash`),
`ct_tests/targets/polynomial_ring.py`, `ct_tests/results/polynomial_ring.json`.

1. Rule 3: `%` is a division, and the time of the division instruction depends on its operands on most processors.
   A constant divisor does not help because nothing in the language says how `a % 3329` is computed: a compiler
   *usually* replaces it by a multiplication and shifts, "but whether it does so depends on the compiler, on its
   options and on the target processor" (`sec:variable_time_instructions`).

2. `polynomial_ring_montgomery_reduce_not_constant_time`, claim `no-leak-in-this-build`, reason "the operator % on a
   secret value". `-O2`: Timecop secure, Binsec secure; `-O0`: Timecop secure, Binsec secure.
   ```
   -O2  [checkct:result] Program status is : secure (0.231)
        [checkct:info] 1 visited path covering 28 instructions
        [checkct:info] 0 / 0 division checks pass
   -O0  [checkct:result] Program status is : secure (0.241)
        [checkct:info] 1 visited path covering 37 instructions
        [checkct:info] 0 / 0 division checks pass
   ```
   `polynomial_ring_coefficient_mul_not_constant_time` (which calls the previous one): the same four verdicts
   ("covering 36 instructions" at `-O2`, "58 instructions" at `-O0`, "0 / 0 division checks pass" in both).
   The line is "0 / 0 division checks pass": Binsec had no division to check on the path, in either build (compare
   with "0 / 2 division checks pass" for the sampler by rejection of A9, where the two divisions are there). The compiler has replaced the division by the constant `q` with a multiplication by a precomputed inverse
   and shifts; GCC does this even at `-O0`. Timecop, whose Valgrind is patched to report variable-latency
   instructions with a secret operand, reports nothing either ("0 error(s)").

3. `polynomial_ring_barrett_reduce_not_constant_time`, claim `leak`, reason "the operator % on a secret value, and
   branches on the remainder", note of the target: "In this build the operator % is compiled as a multiplication: the
   tools report the two branches on the remainder only." Timecop: insecure; Binsec: insecure.
   ```
   valgrind (timecop): 1 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at polynomial_ring_barrett_reduce_not_constant_time (polynomial_ring.c:268)
   [checkct:result] Instruction 0x7ffff7f9f9d5 has control flow leak (0.225s)
   [checkct:result] Program status is : insecure (0.258)
   [checkct:info] 2 visited paths covering 30 instructions
   [checkct:info] 5 / 6 control flow checks pass
   [checkct:info] 0 / 0 division checks pass
   ```
   So the `%` is not reported here either (same compiler, same transformation), and what the tools find is the
   correction of the remainder: rule 1. The function has two `if` (lines 268 and 270), and there is **one** report:
   Timecop names line 268 (`if (r > (POLYNOMIAL_RING_MODULUS - 1) / 2)`), and Binsec finds one leaking instruction and
   two paths. Explanation (a hypothesis, to be checked): the compiler has translated one of the two `if` without a
   jump, a conditional move for instance, or has merged them. To check it, disassemble the function in the library of
   the build (`objdump -d`, or Compiler Explorer with GCC 13.3 `-O2`) and count the conditional jumps. The note of the
   target, which speaks of "the two branches", is therefore slightly more than what the capture shows.

4. Because the verdict is a property of two binaries, not of the source. The functions break rule 3, and another
   compiler, another version, another option (optimising for size, for instance) or another target may emit a division
   instruction. This is not hypothetical: KyberSlash (`sec:kyberslash`) is exactly a division of a secret numerator by
   the constant `q` which some builds of the reference implementation of Kyber turned into a division instruction,
   in the decoding of the message (KyberSlash1) and in the compression (KyberSlash2). `sec:toolchain_results`
   says of the whole group: "These functions are not constant time by construction".

5. `polynomial_ring_montgomery_reduce`: with `t = a * q^(-1) mod 2^16`, the difference `a - t * q` is a multiple of
   2^16 and is shifted right by 16: two multiplications, one subtraction, one shift, result in `(-q, q)`.
   `polynomial_ring_barrett_reduce`: the quotient is approximated by `(a * v) >> 26` with `v = 20159`, the rounded
   value of `2^26 / q`, and `a - quotient * q` is returned: a multiplication and a shift in place of the division; the
   only `/` is in the definition of the constant `v`, on public constants, evaluated by the compiler.
   Both are reported secure by both tools.


## A13 - A table, and a function which needs none

Sources: `src/symmetric/symmetric_aes.c`, `src/sha3/`, `book/symmetric.tex` (`sec:symmetric_aes`, `sec:sha3`),
`ct_tests/targets/symmetric.py`, `ct_tests/targets/sha3.py`, `ct_tests/results/symmetric.json`,
`ct_tests/results/sha3.json`.

1. Rule 2: `return symmetric_aes_sbox_table[x];` (`symmetric_aes.c:342`) uses the secret byte `x` as an index. In the
   first round the index is a byte of the plaintext XOR a byte of the key. The table has 256 bytes and spans several
   lines of the cache: an attacker who shares the cache sees which line was loaded, "hence the high bits of x"
   (comment of the function), and, knowing the plaintext, the corresponding bits of the byte of the key. (With lines
   of 64 bytes and a table aligned on a line, these are the two high bits of each byte at each access; the attacks
   quoted in the section were on implementations with larger tables, which reveal more.)

2. `symmetric_aes_sbox` computes the S-box from its definition: the inverse in GF(2^8), `a^254`, with a fixed chain
   of 11 calls of the masked multiplication `symmetric_aes_gf256_multiply` (function
   `symmetric_aes_gf256_inverse`), followed by the affine map (XORs of rotations by fixed amounts). No table, hence no
   address which depends on `x`. No special case because `0^254 = 0`: the convention "0 is sent to 0" comes out of the
   formula.

3. The key expansion applies the S-box to bytes of the key itself (`operations->sbox(temp[1])`, ...). With the table,
   the bytes of the key, and of the round keys derived from it, are used as addresses. Recorded for
   `symmetric_aes_key_expansion_not_constant_time`: Timecop insecure ("5 error(s)", at
   `symmetric_aes_sbox_not_constant_time (symmetric_aes.c:342)`), Binsec insecure ("memory access leak",
   "1954 / 1955 memory access checks pass").

4. `symmetric_aes_sbox` (claim ct): Timecop secure; Binsec secure.
   ```
   valgrind (timecop): 0 error(s) reported on secret (poisoned) data
   [checkct:result] Program status is : secure (0.561)
   [checkct:info] 1 visited path covering 118 instructions
   [checkct:info] 1367 / 1367 memory access checks pass
   ```
   `symmetric_aes_sbox_not_constant_time` (claim leak, reason "S-box of AES read in a table at secret addresses"):
   Timecop insecure; Binsec insecure. The two lines which locate the leak:
   ```
   UninitValue: Use of uninitialised value of size 8
     at symmetric_aes_sbox_not_constant_time (symmetric_aes.c:342)
   [checkct:result] Instruction 0x7ffff7fa6c7f has memory access leak (0.410s)
   ```
   (and "8 / 9 memory access checks pass"). The class is memory access: Timecop words it as the *use* of an
   uninitialised (i.e. poisoned) value as an address, where a branch is a "Conditional jump or move".
   `symmetric_aes_encrypt_block` is gated with Timecop only (secure, 0 error): Binsec answers *unknown*,
   ```
   [checkct:result] Program status is : unknown (5.803)
   [checkct:info] 165111 / 165111 control flow checks pass
   [checkct:info] 275458 / 275458 memory access checks pass
   [checkct:warning] Exploration is incomplete:
                     - 1 paths have reached the maximal depth and have been cut (-sse-depth)
   ```
   because the path is longer than the limit of 1 000 000 instructions of the toolchain (the computed S-box is slow).
   What makes it acceptable, according to the note of the target: "The building blocks symmetric_aes_gf256_multiply,
   symmetric_aes_sbox and symmetric_aes_key_expansion are proved by Binsec separately"; the rest of a round acts on
   public positions. An *unknown* is not counted as secure: the claim on the whole block rests on Timecop, i.e. on one
   execution.

5. Because the natural implementation is already constant time: the five steps of Keccak-f are XORs, ANDs, NOTs and
   rotations by amounts fixed by the specification, "with no addition, no table and no decision" (`sec:sha3`).
   Operation by operation: XOR, AND, NOT obey the three rules on all the processors; a rotation could break rule 3
   only if its amount were secret, and the amounts are constants; the indices of the state are loop counters, so
   rule 2 is not concerned; the round constants are read at a public index; there is no data-dependent branch.
   The repository instructions state the convention: functions "whose obvious implementation is already constant
   time ... have no sibling". Recorded: the six targets of `sha3` are secure for both tools, for instance
   `sha3_keccak_f1600`: "1 visited path covering 180 instructions", "2308 / 2308 control flow checks pass".

6. The number of blocks which are absorbed, the position inside the last block and the padding depend on the length
   of the input; the number of blocks squeezed depends on the length of the output. Rule 1 forbids a *secret* value in
   the condition of a loop: here the length is declared public (`# The input is secret; its length is public.`,
   `size_t msg_size = 64` is not in the list of the secrets), and the section says "a hash function reveals the length
   of its input, and the length must therefore be public". This is a requirement on the caller: in the algorithms of the
   book the secret inputs of the hash functions have a fixed size.


## A16 - A branch which the compiler removes, and a table of sixteen bytes

Sources: `src/lattice/lattice.c`, `book/lattices.tex` (`sec:message_encoding`, `sec:cbd`),
`ct_tests/targets/lattice.py`, `ct_tests/results/lattice.json`.

1 and 3. Recorded verdicts:

   | function | claim | tool | `-O2` | `-O0` |
   |---|---|---|---|---|
   | `lattice_message_to_polynomial_not_constant_time` | no-leak-in-this-build ("branch on each bit of the message") | Timecop | secure | insecure, 1 error at `lattice.c:61` |
   | | | Binsec | secure, "1 visited path covering 38 instructions" | insecure, "169788 visited paths", exploration incomplete |
   | `lattice_polynomial_to_message_not_constant_time` | no-leak-in-this-build ("division of a secret numerator by the constant q (KyberSlash1)") | Timecop | secure | secure |
   | | | Binsec | secure, "0 / 0 division checks pass" | secure, "0 / 0 division checks pass" |

   Captures at `-O0` for the encoding:
   ```
   valgrind (timecop): 1 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at lattice_message_to_polynomial_not_constant_time (lattice.c:61)
   [checkct:result] Instruction 0x7ffff7f93d6e has control flow leak (0.175s)
   [checkct:result] Program status is : insecure (300.147)
   [checkct:info] 169788 visited paths covering 73 instructions
   [checkct:warning] Exploration is incomplete:
   ```
   Line 61 is `if ((message[i] >> j) & 0x1u)`. The branch is taken or not for each of the 256 bits of the message:
   a complete exploration has 2^256 paths, one for each message.

2. In both cases the binary differs from what the source suggests, in opposite directions: the three rules, read on
   the source, predict neither. The property belongs to the binary which is produced by one compiler with one set of
   options, and it has to be checked there. The line of the constant-time function which is there because of
   Clangover is `mask = utils_mask_uint32_t((uint32_t) (message[i] >> j) & 0x1u);`, with its comment: "the value
   barrier inside utils_mask_uint32_t prevents the compiler from recognising that the mask is all zeros or all ones,
   and from emitting a branch" (see A2). The reference implementation had `mask = -(int16_t)((msg[i] >> j) & 1)`,
   which Clang 15 to 18 compiled into a branch.

3. (verdicts above.) Both tools report the function secure in both builds: there is no division instruction on the
   secret in either binary. This does not make it safe: the source applies `/` to a secret numerator
   (`lattice_compress_not_constant_time`: `numerator / POLYNOMIAL_RING_MODULUS`), and "depending on the compiler, on
   its options and on the target processor, the division by the constant q may be compiled as a division instruction"
   (comment). This is the same situation as in A11, and the same source as the one of KyberSlash1.

4. Secret: `random_bytes`, the output of the pseudorandom function on the secret seed, and the coefficients computed
   from them, which are the coefficients of the secret `s`, of the noise `e`, or of `y`, `e_1`, `e_2` in the
   encryption. Rule 2, at the two lines
   `a->coefficients[2 * i] = lattice_centered_binomial_table[random_bytes[i] & 0x0Fu];` (204) and
   `a->coefficients[2 * i + 1] = lattice_centered_binomial_table[random_bytes[i] >> 4u];` (205).
   ```
   valgrind (timecop): 2 error(s) reported on secret (poisoned) data
     UninitValue: Use of uninitialised value of size 8
       at lattice_sample_centered_binomial_not_constant_time (lattice.c:204)
     UninitValue: Use of uninitialised value of size 8
       at lattice_sample_centered_binomial_not_constant_time (lattice.c:205)
   [checkct:result] Instruction 0x7ffff7f9b197 has memory access leak (0.206s)
   [checkct:result] Program status is : insecure (0.227)
   [checkct:info] 520 / 522 memory access checks pass
   ```
   Two reasons (arguments; the section only says that the table "would be a lookup at a secret index"):
   (a) the tools, and the model of `sec:three_rules`, are stated on *addresses*: two executions which differ in the
   secret access different addresses, whatever the size of a cache line, and attacks finer than a cache line exist;
   (b) nothing places a table of 16 bytes inside one line: it is where the linker puts it, and if it straddles the
   boundary between two lines, which line is loaded reveals a bit of each index. The safety of the lookup would
   depend on the layout of one binary on one processor, which is what the constant-time version avoids.

5. `lattice_sample_centered_binomial` loads 32 random bits, adds the bits in pairs in parallel
   (`d = t & 0x55555555u; d += (t >> 1u) & 0x55555555u;`), and for each coefficient subtracts two fields of two bits
   (`x - y`): a fixed number of random bits, only shifts by public amounts, ANDs, an addition and a subtraction.
   Recorded: secure for both tools ("1 visited path covering 62 instructions").


## A17 - The decapsulation, value by value

Sources: `src/mlkem/mlkem.c`, `src/lattice/lattice.c`, `book/pqc.tex` (`sec:mlkem_secrets`, `sec:mlkem_decapsulation`,
`sec:fo_transform`), `ct_tests/targets/mlkem.py`, `ct_tests/wrappers/ctw_mlkem.h`,
`ct_tests/entry_points/policy/mlkem.json`, `ct_tests/results/mlkem.json`.

1. Classification.

   | value | secret? | why |
   |---|---|---|
   | ciphertext `c` | public, chosen by the attacker | it travels on the wire; an attacker submits the ciphertexts of their choice |
   | `s` (decryption key) | secret | long-term key |
   | `m' = Decrypt(s, c)` | secret | it depends on `s` and on `c`: learning anything about it for chosen `c` is the plaintext-checking oracle of `sec:fo_transform` |
   | `h = H(public key)` | public | hash of a public value, stored in the decapsulation key |
   | `(K', r') = G(m' \|\| h)` | secret | `K'` is the shared secret; `r'` determines `m'` |
   | `z` | secret | random value of the key, input of the rejection key |
   | rejection key `J(z \|\| c)` | secret | it is the output when the ciphertext is invalid |
   | `c' = Encrypt(pk, m', r')` | secret | never published; it is a function of `m'` |
   | result of `c == c'` | secret | it tells whether the ciphertext is valid, which is the oracle |
   | which of `K'` and the rejection key is returned | secret | same bit |

   Public as well: the encapsulation key, the parameter set, all the lengths.

2. Leaks listed by the comment of `mlkem_decaps_internal_not_constant_time`:

   | leak | where | rule |
   |---|---|---|
   | decoding of the message with a division by `q` (KyberSlash1) | `lattice_polynomial_to_message_not_constant_time` -> `lattice_compress_not_constant_time` | 3 |
   | encoding of the message with a branch on its bits (Clangover) | `lattice_message_to_polynomial_not_constant_time` | 1 |
   | noise sampled with a table | `lattice_sample_centered_binomial_not_constant_time` | 2 |
   | compression with a division by `q` (KyberSlash2) | `lattice_compress_not_constant_time` | 3 |
   | comparison with an early exit | `utils_memcmp_not_constant_time` | 1 |
   | rejection key computed only when the ciphertexts differ | `if (utils_memcmp_not_constant_time(...) != 0) { ... }` in the function itself | 1 |

3. Valid ciphertext (target `mlkem_decaps_internal_not_constant_time`): Timecop insecure, three distinct lines.
   ```
   valgrind (timecop): 7 error(s) reported on secret (poisoned) data
     UninitValue: Use of uninitialised value of size 8
       at lattice_sample_centered_binomial_not_constant_time (lattice.c:204)
     UninitValue: Use of uninitialised value of size 8
       at lattice_sample_centered_binomial_not_constant_time (lattice.c:205)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at utils_memcmp_not_constant_time (utils.c:169)
   ```
   Ciphertext with one bit flipped (target `..._not_constant_time__invalid_ciphertext`): two lines.
   ```
   valgrind (timecop): 6 error(s) reported on secret (poisoned) data
     UninitValue: Use of uninitialised value of size 8
       at lattice_sample_centered_binomial_not_constant_time (lattice.c:204)
     UninitValue: Use of uninitialised value of size 8
       at lattice_sample_centered_binomial_not_constant_time (lattice.c:205)
   ```
   Missing from both: the two divisions and the branch on the bits of the message. Reason 1, the compiler: in this
   build these three constructs are compiled without a division instruction and without a jump; the three functions
   are the targets `lattice_compress_not_constant_time`, `lattice_polynomial_to_message_not_constant_time` and
   `lattice_message_to_polynomial_not_constant_time`, all `no-leak-in-this-build` (A16). The binary does not have
   these leaks; the source does.
   Missing from the second one only: the early exit of the comparison (and the branch on its result is in neither).
   Reason 2, the tool: the note of the target says "Timecop reports the table-based sampler only: Valgrind considers
   the values read from the table as defined, so that the taint is lost, and the early exit of the comparison, which
   happens in the first part of the ciphertext, is not reported". Explanation: the noise is read from the table, so
   that after the report on the address the noise is "defined" for Valgrind; the first part `u` of the re-encrypted
   ciphertext is computed from this noise and from public values only, and the comparison of a modified ciphertext stops
   inside it. For a valid ciphertext the comparison goes on to the second part `v`, which contains the encoding of
   `m'`, still tainted: the branch at `utils.c:169` (`if (a[i] != b[i])`) is then reported. The leak is there in both
   executions; a tool which follows one execution and loses the taint sees it in one of them. Timecop is not sound
   (`sec:timecop`).
   Binsec is not gating on these targets (the path of a decapsulation is longer than its depth); run without gating it
   answers *insecure* with two "memory access leak" on both, with the warning "1 paths have reached the maximal depth
   and have been cut".

4. `mlkem_keygen_internal`, claim ct: Timecop insecure, gate PASS, both findings `suppressed`.
   ```
   valgrind (timecop): 4 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at mlkem_sample_ntt (mlkem.c:132)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at mlkem_sample_ntt (mlkem.c:134)
   ```
   The lines are `if (d1 < POLYNOMIAL_RING_MODULUS)` and
   `if (d2 < POLYNOMIAL_RING_MODULUS && count < POLYNOMIAL_RING_DEGREE)` of `mlkem_sample_ntt`: the rejection sampling of
   the public matrix `A` from the seed `rho`. In the key generation `(rho, sigma) = G(d || k)`: `rho` is computed from
   the secret seed `d`, hence tainted, and it is then written in the encapsulation key, hence public (`sigma` is the
   secret half). Timecop cannot know that a value computed from a secret is public by design (`sec:timecop`: "the
   public seed stored in a secret key" is one of its typical false alarms). In the decapsulation `rho` is read from the
   encapsulation key, which is not poisoned: the secrets of the target are `key_mask`, a mask XORed into the 1152 bytes
   of the decryption key, and `z`. Recorded for `mlkem_decaps_internal`: Timecop secure, 0 error.

5. The suppression `MLKEM-1` names: the tool (`timecop`), the targets (`mlkem_*keygen*`), the function
   (`mlkem_sample_ntt`), the class (`control-flow`) and a reason ("Rejection sampling of the public matrix A: the seed
   rho of the public matrix is derived from the secret seed d, and it is then published in the encapsulation key. ...").
   It does not name a line, nor the argument of the function. It would therefore hide any branch on a tainted value
   inside `mlkem_sample_ntt` during a key generation: for instance a key generation which, by mistake, passed the
   secret seed `sigma` (or `d`) to `mlkem_sample_ntt` instead of `rho`, or which also sampled the secret polynomials
   with this function. The rejections would then be on secret values, and the gate would still pass.
   A suppression is an assertion of the reviewers about the data which reach a function; it has to be read again when
   the callers of that function change.


## A19 - What the policy of ML-DSA accepts

Sources: `src/mldsa/mldsa.c`, `book/pqc.tex` (`sec:mldsa_rejection`, `sec:mldsa_operations`,
`sec:mldsa_implementation`), `ct_tests/entry_points/policy/mldsa.json`, `ct_tests/results/mldsa.json`.

1. The six suppressions (all for Timecop, class control-flow) fall in four groups.

   | group (identifiers) | target(s) | function, line reported | value branched on | why it is public |
   |---|---|---|---|---|
   | accept bit of the signature (`mldsa-sign-internal-rejected`, `mldsa-sign-rejected`) | `mldsa_sign_internal`, `mldsa_sign` | `mldsa_sign_mu`, line 1070: `if (rejected == 0) {` | the bit `rejected`, the OR of the four rejection conditions | "Each attempt uses a fresh mask, and the number of attempts is public by design of the scheme"; the conditions are "all of them evaluated in constant time" |
   | value which is part of the signature (`mldsa-sign-internal-hint`, `mldsa-sign-hint`) | the same two | `mldsa_hint_pack_not_constant_time`, line 424: `if (hint[i][j] != 0)` | the hint `h` | "it is encoded (HintBitPack) only once the attempt is accepted, and is then public" |
   | rejection sampling of secret values (`mldsa-keygen-expand-s`) | `mldsa_keygen_internal` | `mldsa_sample_bounded`, lines 556 and 559: `if (half_byte < bound)` | the accept bit of a half byte of SHAKE256(rho' \|\| nonce) | "a rejected half byte is discarded and is independent of the accepted ones" |
   | public seed derived from the secret seed (`mldsa-keygen-expand-a`) | `mldsa_keygen_internal` | `mldsa_sample_uniform_not_constant_time`, line 483: `if (t < Q)` | the candidate coefficients of the matrix `A`, expanded from `rho` | `rho` "is derived from the secret seed but is published in the public key" |

   Captures: `mldsa_sign_internal`,
   ```
   valgrind (timecop): 2 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at mldsa_sign_mu (mldsa.c:1070)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at mldsa_hint_pack_not_constant_time (mldsa.c:424)
   ```
   `mldsa_keygen_internal`,
   ```
   valgrind (timecop): 7 error(s) reported on secret (poisoned) data
       at mldsa_sample_uniform_not_constant_time (mldsa.c:483)
       at mldsa_sample_bounded (mldsa.c:556)
       at mldsa_sample_bounded (mldsa.c:559)
   ```
   (three `UninitCondition` reports). All these findings have the status `suppressed`, and the gate is PASS.
   The third group is the one where the values remain secret: the accepted half bytes become the coefficients of
   `s1` and `s2`. What is declassified is one bit per half byte, "this half byte is accepted", and nothing about the
   value of an accepted one, which is then mapped to `[-eta, eta]` without branch and without division
   (`mldsa_mod_5`).

2. No. The suffix says that the execution time of the function depends on its input; it is a leak when the input is
   secret. `mldsa_hint_pack_not_constant_time` is called on the hint of an accepted attempt, which is in the signature;
   `mldsa_sample_uniform_not_constant_time` is called on `rho`, which is in the public key. The name is there so that
   nobody calls them on a secret. It is nevertheless an exception to the convention written in the repository
   instructions ("Variable-time functions may only be called by other variable-time functions, tests and examples"),
   and each of the two calls is covered by a suppression with its reason: that is where the exception is reviewed.

3. A rejected attempt has values whose distribution depends on the key (`z`, `w - c s2`, the challenge, the hint):
   only the fact that it was rejected may leak. The sentence forbids, in particular:
   - leaving the attempt at the first condition which fails, since the time then tells *which* condition failed. In
     `mldsa_sign_mu_not_constant_time`: the loops `for (...; j < l && !rejected; ++j)` and
     `for (...; i < k && !rejected; ++i)` (report at line 1133), the `break` after each failed check, and the two
     `if (rejected) continue;` (the second one is the report at line 1164);
   - a norm check which stops at the first large coefficient or branches on a sign, since the time tells *where*:
     `mldsa_check_norm_not_constant_time`;
   - computing or encoding anything conditionally on what is already known of the attempt: the constant-time loop
     computes the hint "even if the attempt is already known to be rejected", and encodes the signature only after
     `rejected == 0`;
   - variable-time arithmetic and a variable-time sampler of the challenge on the values of the attempt
     (`mldsa_decompose_not_constant_time`, `mldsa_sample_in_ball_not_constant_time`).
   Recorded for `mldsa_sign_internal_not_constant_time`: Timecop insecure, "25 error(s)", with findings in
   `mldsa_decompose_not_constant_time` (lines 275, 277: variable-latency; 278, 280: control flow),
   `mldsa_check_norm_not_constant_time` (354), `mldsa_sample_in_ball_not_constant_time` (721: control flow; 723, 724:
   memory access), `mldsa_sign_mu_not_constant_time` (1133, 1164) and `mldsa_hint_pack_not_constant_time` (424).

4. The two leaks of the comment: the early exit ("the scan stops at the first coefficient which is too large") and the
   branch on the sign ("the absolute value is computed with a branch on the sign").
   ```
   valgrind (timecop): 1 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at mldsa_check_norm_not_constant_time (mldsa.c:354)
   [checkct:result] Instruction 0x7ffff7f99e84 has control flow leak (0.214s)
   [checkct:result] Program status is : insecure (58.267)
   [checkct:info] 257 visited paths covering 33 instructions
   [checkct:info] 772 / 773 control flow checks pass
   ```
   Line 354 is `if (absolute_value >= bound)`: the early exit. The branch on the sign (`if (absolute_value < 0)`, two
   lines above) is missing: in this build one conditional jump on the secret is left in the function (one failed
   control-flow check). Explanation: the compiler has computed the absolute value without a jump; as in A16, this is a
   property of the build. 257 = 256 + 1: the polynomial has `N = 256` coefficients, and a path is determined by the
   index of the first coefficient which is too large, or by the absence of one. In `mldsa_check_norm`:
   `sign = a->coefficients[i] >> 31u; absolute_value = (a->coefficients[i] ^ sign) - sign;` removes the branch on the
   sign, and `exceeds |= (uint32_t) (bound - 1 - absolute_value) >> 31u;`, with `return exceeds;` after the loop,
   removes the early exit. Recorded: secure for both tools ("1 visited path covering 45 instructions").

5. The suppression `mldsa-sign-internal-rejected` matches any Timecop report of the class control-flow whose function
   is `mldsa_sign_mu`, in the target `mldsa_sign_internal`. Example of a change which it would hide: after the first
   norm check, add

   ```c
   rejected |= mldsa_check_norm(&state.z[j], parameters->gamma1 - parameters->beta);
   if (rejected)       /* new: "no need to go on" */
       continue;
   ```

   in `mldsa_sign_mu`. The branch is on a tainted value, in the function named by the suppression, in the class named
   by the suppression: its report is `suppressed`, the gate passes, and the time of a rejected attempt now tells which
   condition failed. (The variable-time sibling is a different function, `mldsa_sign_mu_not_constant_time`, which is
   why its early exits are reported as `expected`.) Consequence: a suppression accepts a function, not a line. Any
   change in a function which has a suppression has to be reviewed by reading the code and by counting the reports
   (the capture gives "2 error(s)" today), because the gate will not object. A second line of defence here is Binsec on
   the building blocks, which have no suppression.


## A20 - A shift by a secret amount

Sources: `src/fndsa/fndsa_fpr.c`, `src/fndsa/fndsa_sign.c`, `book/pqc.tex` (`sec:fndsa`, `sec:fndsa_implementation`),
`ct_tests/entry_points/policy/fndsa.json`, `ct_tests/results/fndsa.json`.

1. From `sec:fndsa`: the time of a floating-point operation may depend on its operands (subnormal operands or results,
   divisions, square roots); some processors have no floating-point unit, and the operations are then a software
   library without any guarantee on the timing; and the results have to be reproducible bit for bit. The secret key and
   all the intermediate values of the signature are floating-point numbers. The shift amounts come from the exponents
   of the operands: aligning two mantissas before an addition and normalising a result shift by an amount which depends
   on the operands, hence on the secret.

2. Rule 3: "shifts and rotations by a variable amount" are in the list of the instructions whose time depends on the
   operands on some processors. Recorded, claim `no-leak-in-this-build`, reason "shift instruction with a secret
   amount: constant time on this processor, not on all of them": secure for both tools in both builds.
   ```
   -O2  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
        [checkct:result] Program status is : secure (0.219)
        [checkct:info] 1 visited path covering 23 instructions
   -O0  valgrind (timecop): 0 error(s) reported on secret (poisoned) data
        [checkct:result] Program status is : secure (0.191)
        [checkct:info] 1 visited path covering 42 instructions
   ```
   The tools check that no conditional jump and no address depends on the secret, and that no division has a secret
   operand. They do not check the time of the other instructions: a shift by a secret count is a single instruction of
   x86-64, without a jump, and it is accepted. The function leaks on a processor without a barrel shifter, which shifts
   one position at a time, and on small targets where the compiler replaces a 64-bit shift "by a loop or a call"
   (comment of the function).

3. In A11 the verdict depends on the compiler: the source asks for a division, and the compiler chose not to emit one;
   another compiler or option may. Here the compiler emits exactly what the source asks for, a shift instruction, in
   both builds, and the verdict depends on the processor, on which this instruction happens to be constant time. No
   option of the compiler changes it on x86-64, and no tool of the toolchain run on x86-64 can show the leak. Both are
   called `no-leak-in-this-build`; the second kind is the one for which a result obtained on one platform says nothing
   about another.

4. `for (k = 0; k < 6; ++k) x ^= (x ^ (x >> (1u << k))) & fndsa_fpr_mask(n >> k);`: the amount is decomposed in
   binary; the six shifts by 1, 2, 4, 8, 16 and 32 are always computed, and each is kept or discarded with a mask
   built from one bit of `n`. The amounts of the shifts are constants. `fndsa_fpr_mask` returns
   `0u - (uint64_t) utils_value_barrier_uint32_t((uint32_t) bit & 1u)`: without the barrier the compiler can see that
   the mask is all zeros or all ones and turn each masked selection into a branch on a bit of `n` (comment: "the value
   barrier prevents the compiler from turning a masked selection into a branch"). Recorded: secure for both tools
   ("1 visited path covering 61 instructions", "22 / 22 control flow checks pass").

5. Only `fndsa_sampler_z`. `fndsa_sampler_base` and `fndsa_sampler_bernoulli_exp` are secure for both tools.
   `fndsa_sampler_z` (claim ct; note "The branch on the accept bit of the rejection loop is the documented
   declassification (suppression)"): Timecop insecure, Binsec insecure, gate PASS for both, finding `suppressed`.
   ```
   valgrind (timecop): 1 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at fndsa_sampler_z (fndsa_sign.c:217)
   [checkct:result] Instruction 0x7ffff7f93c79 has control flow leak (0.783s)
   [checkct:result] Program status is : insecure (8.501)
   [checkct:info] 1342 / 1343 control flow checks pass
   ```
   Line 217 is `if (fndsa_sampler_bernoulli_exp(sampler, x, ccs))`: the branch is on the accept bit of an attempt.
   Suppression `fndsa-sampler-z-accept-bit` (it has no field `tool`, and both tools are accepted): "The loop of
   SamplerZ is a rejection loop: the single bit 'this attempt is accepted' is public. Each attempt uses fresh random
   bytes and the factor ccs makes the acceptance probability independent of the center, of the standard deviation and
   of the sample (Howe, Prest, Ricosset, Rossi, Isochronous Gaussian Sampling, 2020)." The property is the one which
   the paper calls *isochronous*: the number of iterations varies, and is independent of the secrets.
   What the specification does and the library does not: in the rejection step the specification compares the random
   bytes one at a time and stops at the first which decides; `fndsa_sampler_bernoulli_exp` always draws and compares 8
   bytes ("so that nothing at all depends on z"). The sibling which does it the natural way,
   `fndsa_sampler_bernoulli_exp_not_constant_time`, is a negative control reported by both tools.
   The same accept bit is reported, and suppressed, in `fndsa_sign` (with two more public bits, in
   `fndsa_sign_core` at lines 550 and 620, and the encoding of the signature in `fndsa_compress`).


## A21 - No counterpart, and five suppressions

Sources: `src/slhdsa/slhdsa.c`, `book/pqc.tex` (`sec:slhdsa`, `sec:slhdsa_implementation`),
`ct_tests/targets/slhdsa.py`, `ct_tests/entry_points/policy/slhdsa.json`, `ct_tests/results/slhdsa.json`.

1. The secret values (SK.seed, SK.prf and what is derived from them) are only ever inputs of the hash function, and
   SHAKE is XORs, ANDs, NOTs and rotations by fixed amounts (A13). The control flow, i.e. which leaves are opened and
   how long the chains are, depends on the digest of the message and on values which the verifier recomputes. There is
   no arithmetic, no sampling with a prescribed distribution, no rejection and no decoding: nothing whose natural
   implementation branches on, or indexes with, a secret.

2. The two reports (target `slhdsa_sign`; the same for `slhdsa_sign_internal`):
   ```
   valgrind (timecop): 6 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at slhdsa_root_from_authentication_path (slhdsa.c:342)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at slhdsa_chain (slhdsa.c:225)
   ```

   | function, line | value | why Timecop considers it secret | why it is public |
   |---|---|---|---|
   | `slhdsa_chain`, 225: `for (uint32_t j = start; j < start + steps; ++j) {` | `steps`, a base-16 digit of the message signed by this WOTS+ key | in the layers 1 to d-1 the message is the root of the XMSS tree of the layer below, "computed from SK.seed, hence poisoned"; in the layer 0 it is the FORS public key | "the verifier recomputes it from the signature (slhdsa_xmss_pk_from_sig ...), and the last one is PK.root"; the FORS public key is recomputed by `slhdsa_fors_pk_from_sig` |
   | `slhdsa_root_from_authentication_path`, 342: `if (((index >> j) & 0x1u) == 0)` | a bit of a FORS index or of the leaf index: left or right child | these are bits of the digest H_msg(R, PK.seed, PK.root, M), "poisoned because R = PRF_msg(SK.prf, opt_rand, M) and PK.root depend on the secret seeds" | "R is the first n bytes of the signature and PK.root is in the public key: the verifier computes the same digest" |

   In both cases the same value is computed by the verifier, from the signature, the message and the public key.
   The five suppressions: `slhdsa-ht-sign-chain-length`; `slhdsa-sign-internal-chain-length`,
   `slhdsa-sign-internal-path-side`; `slhdsa-sign-chain-length`, `slhdsa-sign-path-side` (all Timecop, control-flow).

3. Note of the target: "Public message and indices. Timecop reports the chain lengths of the layers 1 to 21, which are
   digits of the roots of the XMSS trees". In this target only SK.seed is secret; the message signed by the hypertree
   and the indices are public inputs. The indices drive the sides of the paths: not tainted, no report in
   `slhdsa_root_from_authentication_path`. The chain lengths of the layer 0 are digits of the public message: no
   report. The chain lengths of the layers above are digits of roots computed from SK.seed: reported. Capture:
   "valgrind (timecop): 4 error(s)", "at slhdsa_chain (slhdsa.c:225)".

4. `slhdsa_chain`: secret start value (`secret_in`), "public start position 0 and public number of steps 15";
   secure for both tools ("1 visited path covering 878 instructions"). `slhdsa_wots_sign`: secret seed, "Public message
   whose digits take all the values from 0 to 15: the chain lengths are public"; Timecop secure (Binsec unknown, not
   gating). They are the control experiment of the suppressions: when the number of steps is really public, nothing
   is reported, so "the secret value which is hashed along the chain never drives a branch" (text of the suppression).
   The reports on the signatures come from the taint of the *lengths* only, which is what the suppressions claim.

5. *unknown*: "1 paths have reached the maximal depth and have been cut (-sse-depth)"; for `slhdsa_sign`,
   ```
   [checkct:result] Program status is : unknown (3.904)
   [checkct:info] 62927 / 62927 control flow checks pass
   [checkct:info] 199054 / 199054 memory access checks pass
   ```
   A signature is a very large number of hashes, far more than the 1 000 000 instructions of a path. An unknown is not
   counted as secure. The claim on a complete signature therefore rests on Timecop, i.e. on one execution with the
   inputs of the harness, plus the review of five suppressions; the claim on `slhdsa_chain` (and on `slhdsa_prf`,
   `slhdsa_f`, `slhdsa_h`, `slhdsa_t`) is proved by Binsec for all the values of the secret input.

6. Fault attacks: "a single fault during this computation can lead to a signature which reveals enough to forge
   others". Timecop and Binsec analyse executions without faults, and what they compare is the control flow and the
   addresses; they say nothing about what a wrong intermediate value reveals. (The cleaning of the seed and of the
   intermediate values is also outside their reach.)

Remark. `sec:slhdsa` calls `slhdsa` "the only module of the library without a single variable-time counterpart";
the module `sha3` has none either (`ct_tests/results/sha3.json`: six targets, all claimed constant time).


## A22 - A logarithm which multiplies only when it has to

Sources: `src/sqisign/sqisign_fp.c`, `src/sqisign/sqisign_fp2.c`, `book/pqc.tex` (`sec:sqisign_implementation`,
paragraphs "Discrete logarithm with a regular structure" and "Verification of the claims"),
`ct_tests/targets/sqisign.py`, `ct_tests/results/sqisign.json`.

1. `sqisign_fp_add_not_constant_time`:
   `if (!sqisign_fp_words_are_less_than_not_constant_time(c, &sqisign_fp_modulus)) sqisign_fp_sub_words(c, c, &sqisign_fp_modulus);`
   Rule 1: the subtraction of `p` is executed only when the sum is not smaller than `p`. The attacker learns whether
   `a + b >= p`. Timecop reports the two branches of the comparison which is called:
   ```
   valgrind (timecop): 2 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at sqisign_fp_words_are_less_than_not_constant_time (sqisign_fp.c:332)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at sqisign_fp_words_are_less_than_not_constant_time (sqisign_fp.c:334)
   ```
   (`if (a->value[i] < b->value[i])` and `if (a->value[i] > b->value[i])`). This comparison "starts from the most
   significant word and stops at the first difference": it adds the index of the first word in which the sum and `p`
   differ. Binsec: insecure, "Instruction 0x7ffff7fa7b68 has control flow leak", "Instruction 0x7ffff7fa7b6c has
   control flow leak", "13 visited paths covering 91 instructions".
   `sqisign_fp_add` computes both `sum` and `sum - p` (`borrow = sqisign_fp_sub_words(&sum_minus_p, &sum, &modulus)`),
   and copies the second over the first with a mask when the subtraction did not borrow
   (`sqisign_fp_conditional_copy(&sum, &sum_minus_p, 0x1u ^ borrow)`): the comparison is the borrow, no branch.
   Recorded: secure for both tools ("1 visited path covering 136 instructions").

2. A leaf of the variable-time recursion (lines 316 and 317 of `sqisign_fp2.c`):
   `if (!sqisign_fp2_are_equal(&dlog->f[depth - 1], &one)) {` (is the bit 1?) and, inside,
   `if (!sqisign_fp2_are_equal(&dlog->f[depth - 1], &dlog->g[depth - 1])) return 0;` (is the value in the group?).
   When the bit is 1 the pending values are multiplied (`sqisign_fp2_mul(&dlog->f[k], &dlog->f[k], &dlog->g[k])`); when
   it is 0 they are not. The number of multiplications is the Hamming weight of the logarithm, counted with
   multiplicity (5, 48 and 80 multiplications for three logarithms of 32 bits in the example of the library): the total
   time reveals it. The sequence of the operations (multiplications or not, at each leaf) reveals the bits one by one,
   i.e. the logarithm, which is the secret. Constant-time leaf:
   `is_one = ...; is_generator = ...; dlog->is_valid &= is_one | is_generator; bit = 0x1u ^ is_one;`, then, for all the
   pending values, `sqisign_fp2_mul(&product, &dlog->f[k], &dlog->g[k]); sqisign_fp2_conditional_copy(&dlog->f[k], &product, bit);`:
   the product is always computed and copied with a mask. The early exit on an invalid value becomes the accumulated
   bit `is_valid`, returned at the end: "The sequence of operations depends on e only".

3. Secret: the scalar (`secret = ['sq_secret']`). The wrapper "computes f = g^a for the secret a (with masked copies),
   then the logarithm of f": the value `f` is therefore secret too, through `a`. Public and fixed: the root of unity
   `g`, the number of bits `e` (324, or 6 in the short targets), and the output buffer.

4. | target | claim | gating | Timecop | Binsec |
   |---|---|---|---|---|
   | `sqisign_fp2_dlog_2e` (324 bits) | ct | Timecop only | secure | unknown (not gating) |
   | `sqisign_fp2_dlog_2e_not_constant_time` | leak | Timecop only | insecure, 8 errors, lines 316 and 317 | unknown (not gating) |
   | `sqisign_fp2_dlog_2e_6_bits` | ct | both | secure | secure, "1 visited path covering 911 instructions" |
   | `sqisign_fp2_dlog_2e_6_bits_not_constant_time` | leak | both | insecure, 5 errors, lines 316 and 317 | insecure, "Instruction 0x7ffff7fa89c2 has control flow leak (1.927s)" |

   On the two targets of 324 bits Binsec gives the same capture:
   ```
   [checkct:result] Program status is : unknown (3.060)
   [checkct:info] 0 visited path covering 640 instructions
   [checkct:info] 86478 / 86478 control flow checks pass
   [checkct:warning] Exploration is incomplete:
                     - 1 paths have reached the maximal depth and have been cut (-sse-depth)
   ```
   The path is cut at 1 000 000 instructions before the end; for the variable-time function, even before the first
   secret-dependent branch (all the checks made so far pass), which is why it cannot be a negative control for Binsec.
   (For the last target the toolchain notes: "No 'Program status' line: BINSEC did not finish"; the leaking instruction
   is reported.) The substitute is acceptable because it is "the same function and the same wrapper ... with a scalar of
   6 bits instead of 324: the number of bits is a public parameter", and the body of the recursion does not depend on
   it. What it leaves unproved: the execution with `e = 324` itself (depth of the recursion, word index
   `offset / 32` beyond the first word, any behaviour which appears only for long inputs). For that execution the claim
   rests on Timecop, on one input.

5. Six variable-time targets are gated with Timecop only (all reported insecure by Timecop):

   | target | answer of Binsec recorded (not gating) |
   |---|---|
   | `sqisign_fp2_is_less_than_not_constant_time` | unknown |
   | `sqisign_fp2_dlog_2e_not_constant_time` | unknown (depth) |
   | `sqisign_ladder_not_constant_time` | insecure ("control flow leak (1.778s)", "128 paths have reached the maximal depth and have been cut") |
   | `sqisign_ladder3pt_not_constant_time` | insecure ("control flow leak (1.328s)", 128 paths cut) |
   | `sqisign_biscalar_mul_not_constant_time` | insecure ("5 leaking instruction(s) reported in total", 553 paths cut) |
   | `sqisign_isogeny_chain_not_constant_time` | unknown (depth) |

   The one which is not a matter of length is the comparison: its path is short ("covering 260 instructions",
   "559 / 560 control flow checks pass", status unknown after 13 s). Its note: "Binsec has to decide whether the first
   branch, a comparison of two values which come out of a Montgomery multiplication, depends on the secret: the query is
   not always solved within the timeout of the solver. In three complete runs it answered insecure (control-flow) twice
   and unknown once, on a loaded machine." The limit here is the solver, not the depth: the same analysis can give two
   answers on two runs, which is the reason why this target is not gated with Binsec.
   The module has, in addition, 18 constant-time targets gated with Timecop only, on which Binsec answers unknown
   (the exponentiation `a^((p-3)/4)` alone exceeds the depth).

Remark. The book says that Binsec "reports four of [the six counterparts] as leaking" and adds that one of the four
needs a query "which was not solved in one run out of three". In the run recorded in `ct_tests/results/sqisign.json`
the comparison is *unknown*, so the recorded count is three insecure and three unknown.


## A23 - Logarithm tables, and a rejection which comes back at each decapsulation

Sources: `src/hqc/hqc.c`, `book/pqc.tex` (`sec:hqc_implementation`), `book/chapters.tex`
(`sec:gen_vector_with_given_weight`), `book/verification.tex` (`sec:toolchain_results`),
`ct_tests/entry_points/policy/hqc.json`, `ct_tests/results/hqc.json`.

1. `if (a == 0 || b == 0) return 0;` (line 109): rule 1, a branch (two, with `||`) on the operands; the attacker
   learns whether one of the operands is zero. `return hqc_gf256_exp[hqc_gf256_log[a] + hqc_gf256_log[b]];`
   (line 111): rule 2, three lookups, at the addresses `a`, `b` and `log(a) + log(b)`; an attacker who shares the
   cache learns the line of each access, i.e. high bits of `a`, of `b` and of the sum of their logarithms.
   The branch is needed by the tables because zero has no logarithm: the formula `alpha^(log a + log b)` is wrong when
   an operand is zero. The constant-time version multiplies the polynomials (shift and add with masks, then a
   reduction by shifts), a computation which is correct for zero without a special case. In the decoder the operands are
   syndromes and values derived from the error, which is secret.

2. Timecop: insecure.
   ```
   valgrind (timecop): 4 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at hqc_gf256_multiply_not_constant_time (hqc.c:109)
     UninitValue: Use of uninitialised value of size 8
       at hqc_gf256_multiply_not_constant_time (hqc.c:111)
   ```
   Binsec: insecure, both classes.
   ```
   [checkct:result] Instruction 0x7ffff7f94ad7 has control flow leak (0.260s)
   [checkct:result] Instruction 0x7ffff7f94adc has control flow leak (0.262s)
   [checkct:result] Instruction 0x7ffff7f94aed has memory access leak (0.264s)
   [checkct:result] Instruction 0x7ffff7f94af1 has memory access leak (0.265s)
   ... 5 leaking instruction(s) reported in total
   [checkct:result] Program status is : insecure (0.272)
   [checkct:info] 3 visited paths covering 30 instructions
   [checkct:info] 7 / 9 control flow checks pass
   [checkct:info] 15 / 18 memory access checks pass
   ```
   Two control-flow leaks (the two halves of `||`) and three memory accesses (the three lookups); three paths
   (`a = 0`; `a != 0` and `b = 0`; neither). `hqc_gf256_multiply`: secure for both ("1 visited path covering 81
   instructions").

3. Line 421: `while (i < weight) {`.
   ```
   valgrind (timecop): 1 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at hqc_sample_fixed_weight_with_rejection (hqc.c:421)
   ```
   (finding `suppressed`, gate PASS; Binsec is not gating: no status within 300 s). In the body the candidate is always
   reduced (`hqc_reduce_modulo_n`), always compared with all the `weight` entries of the support
   (`found |= are_equal(support[j], candidate) & is_less_than(j, i)`), always written with a scan of the whole array
   (`support[j] = utils_select_uint32_t(candidate, support[j], are_equal(j, i))`), and the counter advances with
   `i += accept`. The number `i` of accepted positions is never a loop bound nor an index; the only place where it
   decides something is the condition of the `while`. An earlier version did otherwise: "The number of positions
   accepted so far was used as a loop bound and as an index", and the tools reported it (`sec:toolchain_results`).

4. Suppression `S-hqc-1`: tool `timecop`, target `hqc_*` (all the targets of the module), class `control-flow`,
   function `hqc_sample_fixed_weight_with_rejection`. Reason: "Rejection sampling of the secret vectors x and y, as
   specified by HQC: the condition of the loop is the accept bit of the current candidate. Each candidate is made of
   fresh output of SHAKE256, and a rejected candidate is discarded, so that the number of iterations is independent of
   the positions which are finally accepted. The candidate itself is reduced, compared and written without any branch
   or secret address." It is used by five constant-time targets: the sampler itself, `hqc_pke_keygen`,
   `hqc_kem_keygen`, `hqc_pke_decrypt` and `hqc_kem_decapsulate` (for the last one: "5 error(s)", all at `hqc.c:421`).
   Why the decapsulation samples with rejection: the decryption key is stored as a seed, and
   `hqc_expand_secret_key` recomputes `y` from it with `hqc_sample_with_rejection` at each decryption ("the secret
   vector y is the first vector sampled from the seed of the decryption key").

5. Argument. Literally, no: in the decapsulation the randomness is neither fresh nor used once. The candidates are the
   output of SHAKE256 on the seed of the key, the same at each decapsulation, so that the number of rejections is a
   fixed function of the key, which an attacker can measure as many times as they wish and average.
   What still holds is the second half of the argument of the suppression, which does not need freshness: a rejected
   candidate is discarded, and (modelling the output of SHAKE256 as random) the event "the candidate is rejected"
   depends only on the candidate itself and on the *number* of positions already accepted (probability of being above
   the threshold, plus `i/n` for a repetition), not on their values. The sequence of the accept bits is thus
   independent of the support which is finally kept: knowing it, or its length, gives no information on `y`. It does
   identify the key (it is a fingerprint of the seed), which is not a secret of the scheme.
   What differs from the attack of Guo et al.: there, the vectors `r1`, `r2`, `e` are derived from the message, and the
   decapsulation samples them again from the *decrypted* message `m'`, which depends on the ciphertext chosen by the
   attacker. The time is then a function of `m'`: an oracle on the result of the decryption, which the attacker
   queries with many chosen ciphertexts, and from which the key is recovered. In the case of `y`, the time of the sampler
   is the same for all the ciphertexts: it gives no oracle. The specification removed the rejection for the vectors
   derived from the message (`hqc_sample_fixed_weight`), and kept it for `x` and `y`.
   The pattern `hqc_*` of the suppression deserves the same remark as in A17 and A19: it would also accept this report
   if the sampler were one day called on a message-derived seed. The source keeps the two samplers apart
   (`hqc_sample_with_rejection` is called by `hqc_expand_secret_key` only), and that is what has to be reviewed.

Remark. The note recorded for the target `hqc_sample_fixed_weight_with_rejection_not_constant_time` is the one of
its constant-time sibling ("Timecop reports one branch, the condition of the rejection loop (suppression S-hqc-1)").
The capture of that target shows something else: three reports with the status `expected`, at `hqc.c:462`
(`if (candidate >= HQC_REJECTION_THRESHOLD)`), `hqc.c:467` (`if (support[j] == candidate) {`) and, in
`hqc_vector_from_support_not_constant_time`, `hqc.c:398` (memory access).


## A24 - A decoder which stops when it has finished

Sources: `src/bike/bike.c`, `book/pqc.tex` (`sec:bike_implementation`), `book/verification.tex` (`sec:timecop`),
`ct_tests/targets/bike.py`, `ct_tests/results/bike.json`.

1. Secret: the syndrome and its weight, the error `(e0, e1)` which is being recovered (the secret of the sender, from
   which the shared key is derived), and the positions of the nonzero coefficients of `h0` and `h1` (`h0_indices`,
   `h1_indices`: the secret key). Public: the numbers of the iteration and of the step, the sizes. In the target the
   secrets are the three seeds from which the wrapper generates the key pair and the ciphertext
   (`kseed`, `ksigma`, `kmsg`).

   | where | line | rule | what is learnt | reported by Timecop |
   |---|---|---|---|---|
   | `bike_polynomial_weight_not_constant_time` | 329: `while (x != 0) {` | 1 | the weight of each word of the syndrome | yes |
   | `bike_decode_not_constant_time` | `if (weight == 0) break;` | 1 | the number of iterations: how fast the error was found | **no** |
   | `bike_decoder_threshold_not_constant_time` | division by 10^7, `if (threshold < ...MINIMUM)` | 3, 1 | the weight of the syndrome | no (see question 5) |
   | `bike_decoder_counter_not_constant_time` | 724: `counter += (syndrome->words[position / 64u] >> (position % 64u)) & 0x1u;` | 2 (and a shift by a secret amount) | `j + index`: the secret indices, through the cache | yes (memory access) |
   | `bike_decode_not_constant_time` | 875: `if (counter >= threshold) {` | 1 | which positions are flipped: the error | yes |
   | `bike_decode_not_constant_time` | 878: `} else if (counter >= threshold - BIKE_DECODER_GRAY_GAP) {` | 1 | which positions are gray | yes |
   | `bike_decoder_flip_not_constant_time` | 836: `syndrome->words[position / 64u] ^= 1ull << (position % 64u);` | 2 | the indices again; and each flip costs an update, so the time counts the flips | yes (memory access) |
   | `bike_decode_not_constant_time` | 892: the test `bike_get_bit... && bike_decoder_counter... >= BIKE_DECODER_MASKED_THRESHOLD` | 1 | the black and gray positions whose counter is high | yes |
   | `bike_decode_not_constant_time` | final `if (bike_polynomial_weight_not_constant_time(&current_syndrome) != 0)` | 1 | whether the decoding failed | no |

2. Timecop: insecure.
   ```
   valgrind (timecop): 10 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at bike_polynomial_weight_not_constant_time (bike.c:329)
     UninitValue: Use of uninitialised value of size 8
       at bike_decoder_counter_not_constant_time (bike.c:724)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at bike_decode_not_constant_time (bike.c:875)
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at bike_decode_not_constant_time (bike.c:878)
     ... and 2 more distinct report(s)
   ```
   The six distinct findings of the file of results are the lines 329, 724, 875, 878, 836 (memory access, in
   `bike_decoder_flip_not_constant_time`) and 892, all `expected`. The early exit is not among them.
   Explanation: `weight` is computed by `bike_polynomial_weight_not_constant_time` as
   `while (x != 0) { x &= x - 1u; weight++; }`. The secret decides how many times the loop runs (this is the report at
   line 329), but the value of `weight` is obtained by adding the constant 1 to a counter: no secret value flows *as
   data* into it. Valgrind propagates the taint through data, not through the control flow: for it `weight` is defined,
   and so are the threshold computed from it and the test `weight == 0`. This is one more way in which "the taint can be
   lost" (`sec:timecop`), next to the table lookup of A17: the tool is not sound. Consequences: the most visible leak of
   the function, the number of iterations, is absent from the report; the gate is satisfied because a negative control
   only has to be found leaking once; and the list of the reports of Timecop must never be read as the list of the
   leaks. The same reasoning applies to the final test, which depends on a weight computed in the same way, and to the
   threshold, which is a function of `weight` (and which this build compiles without a jump and without a division
   anyway: question 5).

3. `BIKE_DECODER_ITERATIONS = 5` iterations for all the inputs, "with 7 computations of the counters and 7 of the
   syndrome, also when the syndrome is already zero" (section). It branches on the number of the iteration
   (`if (iteration == 0)`) and of the step (`(step == 0) ? black : gray`), which are public, and on loop counters.
   The threshold is `bike_decoder_threshold`, the counters are bit-sliced, the comparison with the secret threshold is a
   borrow chain, and the flips are XORs with masks. On a failure, "(e0, e1) = (0, 0)": the error is replaced by zero with
   a mask, and the decapsulation ends with the implicit rejection.

4. Timecop: secure ("0 error(s)"). Binsec, not gating: unknown.
   ```
   [checkct:result] Program status is : unknown (5.944)
   [checkct:info] 0 visited path covering 706 instructions
   [checkct:info] 149266 / 149266 control flow checks pass
   [checkct:info] 272073 / 272073 memory access checks pass
   [checkct:warning] Exploration is incomplete:
                     - 1 paths have reached the maximal depth and have been cut (-sse-depth)
   ```
   Note of the target: "the single path to explore is longer than the maximal depth set by the toolchain (-sse-depth
   1000000 instructions)". (For the variable-time decoder the note adds that the exploration was cut "before reaching
   the decoder (the wrapper first generates the key pair and the ciphertext)".) One execution of Timecop establishes that,
   for the inputs of the harness, no conditional jump and no address which was executed depended on a tainted value,
   with the two reservations of this chapter: it says nothing of the paths which were not taken (a decoding failure,
   for instance), and nothing where the taint was lost (question 2). It is not a proof for all the inputs; the building
   blocks which fit in the depth (`bike_decoder_threshold`, `bike_polynomial_weight`, `bike_word_multiply`, ...) have
   one, from Binsec.

5. Claim `no-leak-in-this-build`, reason "division by a constant and conditional for the maximum: the compiler emits a
   multiplication and a conditional move". `-O2`: secure for both ("1 visited path covering 28 instructions").
   `-O0`: insecure for both, on the branch only.
   ```
   valgrind (timecop): 1 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at bike_decoder_threshold_not_constant_time (bike.c:580)
   [checkct:result] Instruction 0x7ffff7f74c04 has control flow leak (0.174s)
   [checkct:result] Program status is : insecure (0.213)
   [checkct:info] 2 visited paths covering 43 instructions
   [checkct:info] 8 / 9 control flow checks pass
   [checkct:info] 0 / 0 division checks pass
   ```
   Line 580 is `if (threshold < BIKE_DECODER_THRESHOLD_MINIMUM)`. The line which settles it is "0 / 0 division checks
   pass": even without optimisation the division by the constant 10^7 is not a division instruction in this binary
   (as in A11); only the maximum has become a jump.


## A26 - A permutation which is never used as an index

Sources: `src/classic_mceliece/classic_mceliece.c`, `book/pqc.tex` (`sec:mceliece_implementation`),
`ct_tests/entry_points/policy/classic_mceliece.json`, `ct_tests/results/classic_mceliece.json`.

1. Rule 2: the secret value `pi[i]` is an address. The sequence of the addresses is the permutation, i.e. the order of
   the support of the Goppa code, which is the secret key: an attacker who shares the cache learns the line of each
   access, i.e. the high bits of each `pi[i]` (all but the five low bits for an array of 16-bit values and lines of 64
   bytes). In the library the line is in
   `classic_mceliece_compose_inverse`, taken when `ws->constant_time` is false:
   `buffer[pi[x]] = c[x];` (line 220), with the comment "NOT CONSTANT TIME: the secret value pi[x] is the address of a
   memory access". Recorded for `classic_mceliece_control_bits_not_constant_time`: Timecop insecure,
   ```
   valgrind (timecop): 9 error(s) reported on secret (poisoned) data
     UninitValue: Use of uninitialised value of size 8
       at classic_mceliece_compose_inverse (classic_mceliece.c:220)
   ```
   (Binsec, not gating: unknown, depth.) In the constant-time version "the pairs (pi[x], c[x]) are sorted by their first
   component with the sorting network": a permutation is inverted or composed by sorting, and the sequence of the
   comparisons of a sorting network does not depend on the data. To *apply* the permutation, the key stores it as
   control bits of a Benes network.

2. `CLASSIC_MCELIECE_BENES_LAYERS = 2m - 1 = 23` layers of 2048 conditional exchanges, between positions at distance
   2^0, 2^1, ..., 2^11, ..., 2^1, 2^0: 23 * 2048 = 47104 exchanges, one control bit each, i.e. 5888 bytes.
   The variable-time network breaks rule 1 at line 999:
   `if ((control_bits[index >> 3u] >> (index & 7u)) & 0x1u) {` (the exchange is done only if the bit is 1; "branch on
   a bit of the secret key"). The memory accesses are the same in both versions: `index` and `j` are counters.
   ```
   valgrind (timecop): 1 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at classic_mceliece_apply_control_bits_not_constant_time (classic_mceliece.c:999)
   ```

3. Constant-time network: Timecop secure; Binsec secure,
   ```
   [checkct:result] Program status is : secure (9.534)
   [checkct:info] 1 visited path covering 77 instructions
   [checkct:info] 55319 / 55319 control flow checks pass
   [checkct:info] 282643 / 282643 memory access checks pass
   ```
   Counterpart: Binsec insecure,
   ```
   [checkct:result] Instruction 0x7ffff7f0c2a3 has control flow leak (0.281s)
   [checkct:result] Program status is : insecure (300.249)
   [checkct:info] 0 visited path covering 66 instructions
   [checkct:info] 11125 / 11126 control flow checks pass
   [checkct:warning] Exploration is incomplete:
   ```
   with the note "timeout has left (at least) 7384 pending paths (-sse-timeout)". The function has one path for each
   value of the control bits: 2^47104. No path was even completed ("0 visited path"). The timeout does not weaken the
   verdict: *insecure* is established by one instruction for which two executions which differ only in the secret
   behave differently, found after 0.281 s. It would weaken a verdict *secure*, which needs all the paths; this is why
   an incomplete exploration without a leak is reported as *unknown*.

4. The line is
   `mask = (uint16_t) (0u - (uint16_t) ((control_bits[index >> 3u] >> (index & 7u)) & 0x1u));`.
   The compiler can see that `mask` is all zeros or all ones, and it is free to compile the two XORs which follow as a
   selection, with a jump if it considers it best (`sec:compiler`). The only guarantee is the verdict of the tools on
   the binary which was tested: GCC 13.3, `-g -O2`, x86-64 (Binsec: one path, all the control-flow checks pass). It
   says nothing for another compiler, version, option or target. The rest of the library writes

   ```c
   mask = (uint16_t) utils_mask_uint32_t((uint32_t) (control_bits[index >> 3u] >> (index & 7u)) & 0x1u);
   ```

   which goes through the value barrier; the repository instructions ask for it ("Build masks with
   `utils_mask_uint32_t` or an equivalent barrier, never with a bare `0 - bit`"), after a case in which another compiler
   turned the masked copy of `prime_field_p256_sub` into a branch. The experiment has no single expected result: what
   is asked is the observation. Compile the two forms with another compiler (for instance Clang at `-O2`, `-O3` and
   `-Os`, or GCC for another target), and look, in the body of the inner loop, for a conditional jump which depends on
   the byte loaded from `control_bits`. Expected content of the answer: the compiler and the options; for each form,
   whether the exchange is compiled with XOR/AND, with conditional moves, or with a jump; and the remark that the form
   with the barrier contains one load of the volatile variable per exchange. If no difference is observed, the
   conclusion is "no difference for these builds", not "the barrier is useless".

5. Line 803: `} while (success == FAILURE);`.
   ```
   valgrind (timecop): 1 error(s) reported on secret (poisoned) data
     UninitCondition: Conditional jump or move depends on uninitialised value(s)
       at classic_mceliece_keygen_internal (classic_mceliece.c:803)
   ```
   Finding `suppressed`, gate PASS (Binsec, not gating: unknown, depth). Suppression `classic-mceliece-keygen-retry`
   (Timecop, target `classic_mceliece_keygen`, function `classic_mceliece_keygen_internal`, control-flow): "Loop of
   SeededKeyGen required by the specification: one accept/retry bit per attempt. Irreducible, FieldOrdering and MatGen
   are computed completely and their three results are combined before this single test. A rejected attempt only used
   the parts s, a, beta of its own SHAKE256 output, which are thrown away; the next attempt depends only on delta', a
   disjoint part of that output. The bit says nothing about the key pair which is finally returned."
   So: the values on which a rejected attempt was computed are discarded and are (as outputs of SHAKE256 on disjoint
   parts) independent of the seed of the next attempt; what is visible is the number of rejected seeds ("about 2.4 on
   average" according to the comment; in 8 of the 10 known answer tests the first attempt is rejected), and it is
   required by the specification.
   The natural version evaluates
   `irreducible(...) == SUCCESS && field_ordering(...) == SUCCESS && matrix_generation(...) == SUCCESS`: the time of a
   rejected attempt tells which of the three parts failed, and, since the parts are themselves the variable-time ones,
   where inside it, "for instance, the row of the missing pivot" (comment). This is information on a rejected
   attempt, which is discarded; the library does not rely on an argument that it is harmless and reveals one bit per
   attempt, which is what the suppression has to justify. In the constant-time version `success` is the AND of the three
   results, each computed completely. (The sibling `classic_mceliece_keygen_not_constant_time` calls the same internal
   function with `constant_time = FALSE`; the suppression names the target `classic_mceliece_keygen` only.)
