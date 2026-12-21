# Solutions of the series G: reading the assembly with Compiler Explorer

Every excerpt quoted here is saved in `asm/`, one file for each function, compiler and set of options. The first
line of a file gives the source, the compiler (the name used by Compiler Explorer), the options and the function.
`../asm_checks.json` lists, for each file, the patterns which the assembly must and must not contain, and
`python3 ../tools/check_asm.py` checks them (`--online` compiles the snippets again with Compiler Explorer).
The verdicts of Timecop and Binsec which are quoted come from `toolchain_runs.json` and `expected/`; they hold for
the build which is named (gcc 13.3 of the image of the toolchain, x86-64), and for no other one.

The results are those of the compilers which are named. Another version can give another output: when it does,
the method of the exercise still applies, and the answer has to be read again.

## G1 - A first conditional jump

`asm/g01_tags_equal_cg132_-O2.s`, x86-64 gcc 13.2, `-O2`:

```
ex_g01_tags_equal:
        test    edx, edx
        je      .L4                     ; len == 0                  public
        mov     edx, edx
        xor     eax, eax
        jmp     .L3
.L8:
        add     rax, 1
        cmp     rdx, rax
        je      .L4                     ; i == len                  public
.L3:
        movzx   ecx, BYTE PTR [rsi+rax]
        cmp     BYTE PTR [rdi+rax], cl  ; expected_tag[i] against received_tag[i]
        je      .L8                     ; equal: continue           SECRET
        xor     eax, eax
        ret
.L4:
        mov     eax, 1
        ret
```

1. Three conditional jumps (`jmp` is unconditional). The first two come from the condition of the `for`
   (line 6): they compare the counter with `len`. The third one comes from the `if` of line 7: the `cmp` before it
   reads one byte of each tag.
2. `len` and the counter are public. The third jump depends on `expected_tag[i]`, which is computed with the
   secret key: the function returns at the first byte which differs, so its duration gives the number of leading
   bytes of the received tag which are correct. An attacker who can submit tags finds the right tag byte by byte,
   in at most 256 trials for each byte instead of 2^128 for the tag (first rule: control flow).
3. `asm/g01_tags_equal_accumulate_cg132_-O2.s` has two conditional jumps: `je .L12` (is `len` zero?) and
   `jne .L11` (end of the loop, `cmp rcx, rdx`). Both compare the counter with the public length. The bytes of the
   tags only go through `xor` and `or`, and the result is computed with `lea`, `shr`, `and`.
   A jump which depends on public values only is not a violation.
4. Yes (`asm/g01_tags_equal_cg132_-O0.s`): the early exit is in the source, and no optimisation level removes it.

Tools (gcc 13.3 `-g -O2`): `ex_g01_tags_equal` is reported by Timecop (control flow, line 7) and by Binsec
(control flow, 17 paths: one for each position of the first difference, and one for equal tags);
`ex_g01_tags_equal_accumulate` is reported secure by both, Binsec exploring a single path.

## G2 - A load at a secret address

1. `asm/g02_round_cg132_-O2.s`:

   ```
           xor     esi, edi                        ; x = state ^ round_key
           mov     eax, esi
           and     esi, 15                         ; x & 0xF
           shr     al, 4
           and     eax, 15                         ; x >> 4
           movzx   eax, BYTE PTR ex_g02_sbox[rax]  ; load at the address sbox + (x >> 4)
           sal     eax, 4
           or      al, BYTE PTR ex_g02_sbox[rsi]   ; load at the address sbox + (x & 0xF)
   ```

   The index registers `rax` and `rsi` hold the two halves of `state ^ round_key`. The address of each load
   depends on the round key: second rule (memory access). The line of the cache which is touched depends on the
   index; with a table of 16 bytes which fits in one line the effect is small, with the 256 or 1024 entries of a
   real cipher it is the attack of `sec:lookuptable` of the book. The rule does not depend on the size.
2. `asm/g02_round_scan_cg132_-O1.s`: the two loads are `and dl, BYTE PTR ex_g02_sbox[rcx]`, and `rcx` is the
   loop counter, which goes from 0 to 15 (`cmp rcx, 16`) whatever the inputs. The 16 entries are read at each
   call, in the same order; the secret only enters the masks (`xor`, `sub`, `shr`, `and`).
3. `asm/g02_round_scan_cg132_-O2.s`: gcc 13.2 has unrolled and vectorised the loop. There is no conditional jump
   at all, and no access to `ex_g02_sbox`: the operands between square brackets are constants of the code
   (`XMMWORD PTR .LC0[rip]` ... `.LC5[rip]`, at fixed addresses; `.LC5` is a copy of the table). Nothing depends
   on the inputs.

Tools (gcc 13.3 `-g -O2`): `ex_g02_round` is reported by Timecop (memory access, line 11) and by Binsec (two
instructions with a memory access leak); `ex_g02_round_scan` is reported secure by both.

## G3 - The division which comes and goes

| function | compiler | `-O0` | `-O2` | `-Os` | `-Oz` |
|---|---|---|---|---|---|
| `ex_g03_otp` | x86-64 gcc 13.2 | `imul` | `imul` | `div` | |
| `ex_g03_mod` | x86-64 gcc 13.2 | `div` | `div` | `div` | |
| `ex_g03_otp` | x86-64 clang 18.1.0 | `div` | `imul` | `imul` | `div` |
| `ex_g03_mod` | x86-64 clang 18.1.0 | `div` | `div` | `div` | `div` |

(`asm/g03_*`.) The multiplication is by 1125899907, which is the ceiling of 2^50 / 10^6: the quotient is the
product shifted right by 50 positions, and the remainder is obtained with a second multiplication and a
subtraction.

3. Both halves are wrong. *The compiler removes the division*: gcc 13.2 keeps it with `-Os`, clang 18.1.0 with
   `-Oz` and with `-O0`; an option which asks for small code prefers the 2-byte `div` to the longer
   multiplication. *The debug build is the safe one to test*: with gcc 13.2 the unoptimised build has no division
   (gcc replaces a division by a constant even at `-O0`), so a test of that build says nothing about the `-Os`
   build which may be the one released. What is tested must be what is shipped, and the source must not contain
   `/` or `%` on a secret (item 12 of the checklist of the book).
4. The divisor is not known when the function is compiled: no multiplication by a precomputed constant can
   replace the division. The programmer has to compute the reciprocal himself, once, from the public modulus
   (Barrett reduction, `sec:barrett_reduction` of the book), or to restrict the function to the moduli of the
   scheme.

Tools (gcc 13.3 of the image): with `-g -O2` and with `-g -O0`, `ex_g03_otp` is reported secure and `ex_g03_mod`
is reported by Timecop (variable-latency instruction, the patched Valgrind of the toolchain) and by Binsec
(dividend leak); with `-g -Os` both functions are reported by both tools.

## G4 - The vocabulary of a selection

| function | x86-64 gcc 13.2 `-O2` | ARM64 GCC 13.2.0 `-O2` | x86-64 gcc 13.2 `-O0` |
|---|---|---|---|
| `ex_g04_select_branch` | `test`, `cmovne` | `cmp`, `csel` | jump (`je`) |
| `ex_g04_select_ternary` | `test`, `cmove` | `cmp`, `csel` | jump (`je`) |
| `ex_g04_select_mask` | `neg`, `and`, `xor` | `neg`, `and`, `eor` | no jump (`neg`, `and`, `xor`) |
| `ex_g04_select_multiply` | two `imul`, `add` | `mul`, `madd` | no jump (two `imul`) |
| `ex_g04_less_than` | `cmp`, `setb` | `cmp`, `cset` | no jump (`cmp`, `setb`) |
| `ex_g04_less_than_mask` | `cmp`, `sbb` | `cmp`, `csetm` | no jump (`cmp`, `setb`, `neg`) |

2. `cmp edi, esi` computes `a - b` and sets the carry flag when the subtraction borrows, that is when `a < b`
   (unsigned). `sbb eax, eax` computes `eax - eax - carry`: 0 when the carry is clear, -1 (`0xFFFFFFFF`) when it
   is set. The flag has been spread over the 32 bits without a jump.
3. `cmov` becomes `csel` (conditional select), `setb` becomes `cset` (1 if the condition holds), `sbb eax, eax`
   becomes `csetm` (all ones if the condition holds), `imul` becomes `mul` and `madd` (multiply and add).
4. At `-O0` the two functions written with `if` and with `?:` contain a jump on `bit`; the four others have the
   same structure as at `-O2`. The first two are constant time at `-O2` because the compiler chose a conditional
   move, and for no other reason: this is the category *no leak in this build* of the book
   (`sec:toolchain_results`). The functions written with arithmetic do not depend on this choice, although a
   compiler may still recognise the selection in them (G7, P6).

With x86-64 clang 18.1.0 at `-O2` the instructions are the same (`cmove` for the first two, `neg`/`xor`/`and`
for the mask, `sbb` for the last).

Tools (gcc 13.3): with `-g -O2` the six functions are reported secure by Timecop and by Binsec. With `-g -O0`,
`ex_g04_select_branch` and `ex_g04_select_ternary` are reported by both (control flow), the four others are
reported secure by both.

## G5 - Two compilers side by side

1. No jump with either compiler. `ex_g05_abs`: `neg eax` then `cmovs eax, edi` (keep `x` if `-x` is negative).
   `ex_g05_max`: `cmp` then `cmovnb` (gcc 13.2) or `cmova` (clang 18.1.0).
2. Both keep `test edx, edx` / `je` / `add DWORD PTR [rdi], esi`. When `bit` is 0 the source does not write to
   `*counter`. A compiler may replace a branch by a selection between two values which it has computed, but it may
   not add a store which the program does not perform: another thread could be reading or writing the same
   location, or the location could be read-only. A conditional store therefore stays a branch (on AArch64 too:
   `cbz w2`). The remedy is in the source: always read and always write.
3. gcc 13.2 (`cmovns` in `ex_g05_abs`, `cmovnb` in `ex_g05_max`, even at `-O0`). clang 18.1.0 emits jumps in
   both at `-O0`. The conditional add has a jump with both.
4. `g05_abs.c` in this folder. The conditional add becomes `*counter += delta & mask`, the mask being built from
   the bit behind a value barrier. Checked: no jump and no conditional move in `ex_g05_max` and
   `ex_g05_conditional_add` with both compilers at `-O2`, and none in `ex_g05_conditional_add` on AArch64
   (`asm/g05_*_solution_*`). For `ex_g05_abs`, gcc 13.2 emits `sar edx, 31`, `xor`, `sub`; clang 18.1.0
   recognises an absolute value in the sign mask and emits `neg`, `cmovs` again
   (`asm/g05_abs_solution_cclang1810_-O2.s`): the compiler has undone the rewriting. Here the result is a
   conditional move, which is harmless; P6 and G7 are the cases where it is a jump. The value barrier of the two
   other functions is what prevents it.

Tools (gcc 13.3 `-g -O2`): `ex_g05_abs` and `ex_g05_max` are reported secure by both tools, and
`ex_g05_conditional_add` is reported by both (control flow, line 15; Binsec explores two paths). With the file of
this folder the three functions are reported secure by both tools, at `-g -O2` and at `-g -O0`.

## G6 - A cleaning which disappears, a call which appears

1. At `-O0`, gcc 13.2 emits `call memset` (`asm/g06_derive_cg132_-O0.s`). At `-O2`
   (`asm/g06_derive_cg132_-O2.s`) there is no call and no instruction which writes a zero: the session key is
   written to the stack (`movaps XMMWORD PTR [rsp-40], xmm0`, `[rsp-24]`), read by the loop, and left there when
   the function returns. The buffer is never read after the `memset`, so the stores are *dead*, and the standard
   only requires a compiler to preserve the observable behaviour of the program: what remains in the memory after
   the lifetime of a variable is not part of it. clang 18.1.0 removes it as well. See `sec:secure_zero` of the book.
2. gcc 13.2: a loop of `mov BYTE PTR [rcx], 0`. clang 18.1.0: 32 instructions `mov byte ptr [rsp - ...], 0`, one
   for each byte. The pointer is `volatile`: each write is an observable event which the compiler has to keep.
3. clang 18.1.0 has unrolled the loop into 16 comparisons `cmp cl, byte ptr [rsi + k]`, each followed by
   `jne`, except the last one, whose result is returned with `setne`: 15 conditional jumps, in the order of the
   bytes. The early exit remains: the function still returns at the first difference. (gcc 13.2 keeps the loop.)
   Unrolling changes the shape of the code, not what it leaks.
4. With `-m32`: `call __umoddi3`, with both compilers. For the Cortex-M4: `bl __aeabi_uldivmod`, although this
   processor has a division instruction (it divides 32-bit values only). The code which is executed is in the
   runtime library of the compiler (libgcc, or compiler-rt for clang), which is linked with the program: it is
   not on the page, and it is not in the sources of the library under review either. It has to be read in the
   binary, or tested there (the tools of the book follow the calls). The page of KyberSlash reports that the
   32-bit division routine used in one of its demonstrations branches on its inputs.

Tools (gcc 13.3 `-g -O2`): `ex_g06_tags_differ` is reported by Timecop and by Binsec (control flow, 17 paths);
`ex_g06_derive_wiped` is reported secure by both. Neither tool says anything about the missing cleaning of
`ex_g06_derive`: it is not a timing leak, and it is only visible in the assembly.

## G7 - A branch which is not in the source

1. x86-64 gcc 13.2 `-Os` (`asm/g07_decode_cg132_-Os.s`): the two jumps are `jne .L3` after `cmp rcx, 8` and
   `jne .L2` after `cmp rdx, 32`, the two loop counters. The mask is `sar eax, cl`, `and eax, 1`, `neg eax`,
   and it is applied by `and ax, 1665`.
2. x86-64 clang 18.1.0 `-Os` (`asm/g07_decode_cclang1810_-Os.s`):

   ```
           movzx   r8d, byte ptr [rsi + rax]   ; msg[i]
           xor     edx, edx                    ; coefficient = 0
           bt      r8d, ecx                    ; carry flag = bit j of msg[i]
           jae     .LBB0_4                     ; bit is 0: keep 0
           mov     edx, 1665                   ; bit is 1: coefficient = 1665
   .LBB0_4:
           mov     word ptr [rdi + 2*rcx], dx
   ```

   The compiler has understood that `mask & 1665` is 0 or 1665 according to one bit, and has chosen a jump to
   select between the two. The value which is tested is a bit of the message, which is secret: a control-flow
   leak which is not in the source.
3. Jump on the message: clang 15.0.7 `-Os`, clang 18.1.0 `-Os`, clang 22.1.0 `-Os`, clang 18.1.0 `-O1`,
   clang 18.1.0 `-O2 -fno-vectorize` (there the inner loop is unrolled: `test byte ptr [rsi + rax], 1` / `je`,
   then 2, 4, ...). No jump: clang 14.0.0 `-Os` (`shr`, `and`, `neg`, `and`), gcc 13.2 `-Os`.
4. No jump on the message (`asm/g07_decode_barrier_cclang1810_-Os.s`): the bit is produced by `bt` / `setb r8b`,
   then `xor r8d, dword ptr [rip + ex_g07_blocker]` reads the volatile variable, and the mask is applied with
   `and`. The compiler must read the variable each time and cannot assume its value: after the XOR the value may
   be anything, so the mask is no longer known to be 0 or -1, and `mask & 1665` cannot be replaced by a choice
   between two constants. The source has to keep the arithmetic it was written with.

Tools: the build of the toolchain uses gcc 13.3 `-g -O2`, where both functions are reported secure by Timecop
and by Binsec. This is the limit stated in the book: the result belongs to the build. P5 runs Timecop on a
library compiled with clang, where the leak is reported.

## G8 - What was read is not what is shipped

Output of the command (gcc 13.3.0 of the image, GNU objdump 2.42), in `expected/g08_objdump.txt`:

```
0000000000001190 <ex_g02_round>:
    1190:	endbr64
    1194:	xor    esi,edi
    1196:	lea    rdx,[rip+0xe63]        # 2000 <ex_g02_sbox>
    119d:	mov    eax,esi
    119f:	and    esi,0xf
    11a2:	shr    al,0x4
    11a5:	and    eax,0xf
    11a8:	movzx  eax,BYTE PTR [rdx+rax*1]
    11ac:	shl    eax,0x4
    11af:	or     al,BYTE PTR [rdx+rsi*1]
    11b2:	ret
```

2. Compared with x86-64 gcc 13.3 `-O2` on Compiler Explorer (`asm/g08_round_cg133_-O2.s`):
   - printing only: addresses in front of each instruction; numbers in hexadecimal (`0xf` for `15`);
     `shl` for `sal` (two names of one instruction); `[rdx+rax*1]` for `[rdx+rax]`; no label names inside the
     function, jump targets printed as addresses (`je 1148 <ex_g01_tags_equal+0x28>`);
   - different instructions: `endbr64` at the entry (a landing pad for indirect branches, which the gcc of
     Ubuntu adds by default); and the table is no longer addressed by its name:
     `lea rdx, [rip+0xe63]` computes its address relatively to the instruction pointer, and the loads are
     `[rdx+rax*1]`. This is position-independent code. With `-fPIC` Compiler Explorer shows the same
     `lea rdx, ex_g02_sbox[rip]` and `[rdx+rax]` (`asm/g08_round_cg133_-O2_-fPIC.s`); `endbr64` is still absent
     there, because that compiler is not configured as the one of the distribution.
3. Yes. The two loads are `movzx eax, BYTE PTR [rdx+rax*1]` and `or al, BYTE PTR [rdx+rsi*1]`: `rdx` is the
   address of the table (objdump prints the symbol in the comment of the `lea`), and `rax`, `rsi` are still the
   two halves of `state ^ round_key`. One recognises a secret-indexed load by following the registers, not by
   the name of the table.
4. Any three of: inlining into the callers and link-time optimisation (the function may not exist any more as
   such, or be specialised for constant arguments); the options of the build system (`-O3`, `-Os`, `-march`,
   hardening options, a different default of the distribution); another version of the compiler; the code of
   the runtime library and of the C library which is linked (G6); hand-written assembly selected at run time
   according to the processor; another target altogether.
5. Timecop (or Binsec): both work on the compiled library, here `libexercises.so` built from the same files,
   and both report the two loads of `ex_g02_round` (see G2). They are run on the binary which the build system
   produces, with its options, which is exactly what the reading on a web site cannot do.
