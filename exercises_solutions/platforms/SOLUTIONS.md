# Solutions of the series P: platforms and compilers

Every statement about what a compiler emits is backed by a file of `asm/` (one for each function, compiler and
set of options; its first line names them), listed with the patterns it must and must not contain in
`../asm_checks.json` and checked by `python3 ../tools/check_asm.py` (`--online` compiles again with Compiler
Explorer). The compilers are named as on Compiler Explorer. The checks marked *local cc* are compiled with the
local compiler and run only when it is Apple Clang 21.

Statements about the time which a processor takes are not measured here: they are quoted from the sources
which are cited, read in December 2026. The verdicts of Timecop and Binsec come from `toolchain_runs.json` and
`expected/`, and hold for the build which is named.

## P1 - One division, twenty builds

`ex_p01_compress`, sorted by what the build contains:

| Group | Builds |
|---|---|
| Division instruction | x86-64 gcc 13.2 `-Os` (`div`); x86-64 clang 18.1.0 `-O0` and `-Oz` (`div`); ARM64 GCC 13.2.0 `-Os` (`udiv`); Cortex-M4 `-Os` (`udiv`); RISC-V 32 bits `rv32im` (`divu`); RISC-V 64 bits gcc 13.2.0 `-O2` (`divuw`) |
| Call to a routine | Cortex-M0 (`bl __aeabi_uidiv`); RISC-V 32 bits `rv32i` (`call __udivsi3`); AVR (`rcall __udivmodsi4`); MSP430 (`CALL #__mspabi_divul`) |
| Multiplication by a constant | x86-64 gcc 13.2 `-O0` and `-O2` (`imul ..., 989558401`); x86 32 bits gcc 13.2 `-O2 -m32` (`mul`); x86-64 clang 18.1.0 `-O2` and `-Os` (`imul ..., 1290168`); ARM64 GCC 13.2.0 `-O2` (`umull`); Cortex-M3 and Cortex-M4 `-O2` (`umull`); RISC-V 64 bits clang 18.1.0 `-O2` (`mul`); RISC-V 64 bits gcc 14.2.0 `-O2 -march=rv64gc_zicond` (`mul`) |

2. Neither. `-O0` does not keep the division with gcc 13.2 on x86-64 (multiplication), and it does with
   clang 18.1.0. `-O2` does not remove it with gcc 13.2 for RISC-V (`divuw`), nor for the targets of the second
   group, which have nothing to multiply or divide with. The options which ask for small code (`-Os`, `-Oz`)
   bring the instruction back on x86-64, AArch64 and the Cortex-M4.
3. Yes for gcc 13.2.0: `divuw` with `-O2`, `-O3` and `-Os`, as the page says. With gcc 14.2.0 the function is a
   multiplication at `-O2` and still a division at `-Os`: the cost model of the compiler for this target changed
   between two versions. A statement about what a compiler does on a processor is true for one version and one
   set of options; it has to be checked again at each upgrade of the compiler.
4. In the runtime library of the compiler (libgcc for gcc), linked with the program: it is neither in the
   source of the library nor in the assembly of the function. `pornin2018constant` says that when a platform has
   no division opcode the division "may trigger the use of a compiler-provided subroutine" which may take a
   faster path for small operands, like the opcodes do. The page of KyberSlash reports that the routine called in
   its first demonstration (a 32-bit Arm build with `gcc -Os`) "uses branches depending on the inputs".
5. `ex_p01_compress_mul`: x86-64 gcc 13.2 `-Os` gives `imul eax, eax, 80636` / `shr eax, 28`; ARM64 GCC `-Os`
   has no `udiv`; RISC-V gcc 13.2.0 `-O2` has no division; `rv32i` and the Cortex-M0 have neither a call nor a
   division (the compiler builds the product from shifts and additions, the multiplier being a constant).
   The test tries all the 3329 values because the multiplication is exact only for some constants: with 80635,
   the floor of 2^28 / q, the result is wrong for exactly one coefficient (x = 3225), which no test vector of the
   scheme has any reason to contain. On a domain of 3329 values, an exhaustive test is the proof.

Tools (gcc 13.3 of the image): with `-g -O2` both functions are reported secure by Timecop and by Binsec; with
`-g -Os`, `ex_p01_compress` is reported by Timecop (variable-latency instruction) and by Binsec (dividend), and
`ex_p01_compress_mul` is reported secure by both. Same source, same compiler, two builds, two verdicts.

## P2 - Sixty-four bits on a 32-bit processor

1. `ex_p02_reduce`: x86-64 gcc 13.2 `-O2`: `mul rdi`, a shift and `imul ..., 8380417` (no division).
   x86 `-O2 -m32`: `call __umoddi3`. Cortex-M0 and Cortex-M4: `bl __aeabi_uldivmod`. RISC-V `rv32im`:
   `call __umoddi3`. The division instructions of the Cortex-M4 and of RV32IM divide 32-bit values; a 64-bit
   division needs a routine. And the multiplication trick would need the upper half of a 64 by 64-bit product,
   which these processors do not have either: on a 32-bit target, gcc 13.2 calls the routine even for a constant
   divisor.
2. A division or remainder instruction: RISC-V 64 bits gcc 13.2.0 `-O2` (`remu`), ARM64 GCC 13.2.0 `-Os`
   (`udiv`, `msub`). None: RISC-V 64 bits clang 18.1.0 `-O2` (`mulhu`), ARM64 GCC 13.2.0 `-O2` (`umulh`).
   (x86-64 gcc 13.2 `-Os`: `div rcx`.)
3. x86-64 clang 18.1.0 `-O2` (`asm/p02_quotient_cclang1810_-O2.s`):

   ```
   ex_p02_quotient:
           mov     rax, rdi
           mov     rcx, rdi
           or      rcx, rsi        ; the two operands together
           shr     rcx, 32         ; their upper halves
           je      .LBB1_1         ; both below 2^32 ?
           xor     edx, edx
           div     rsi             ; no: 64-bit division
           ret
   .LBB1_1:
           xor     edx, edx
           div     esi             ; yes: 32-bit division, which is faster
           ret
   ```

   The compiler tests whether the secret and the divisor both fit in 32 bits, and chooses between two division
   instructions. The jump depends on the secret: first rule, broken by the compiler, in a function whose source
   has no branch; the two divisions break the third one. With `-Os`, and with gcc 13.2 at `-O2`, there is a
   single `div rsi` and no jump.
4. For instance: *no `/` and no `%` on a secret, whatever the type and whatever the divisor; on 32-bit targets,
   a 64-bit division or remainder is always a call to a routine of the runtime library, even by a constant, and
   a 64-bit multiplication may be one (P3): list the routines which the binary imports, and review each of
   them.* `nm -u` on the object file gives this list.

Tools (gcc 13.3): with `-g -O2`, `ex_p02_reduce` is reported secure and `ex_p02_quotient` is reported by Timecop
(variable-latency instruction) and by Binsec (dividend); with `-g -Os` both are reported by both tools.

## P3 - Is a multiplication constant time?

What ARM GCC 13.2.0 (unknown-eabi) emits, and what the table of `pornin2018ctmul` says (Y: constant time,
N: not constant time, S-: software implementation, probably not constant time, S+: software, probably
constant time):

| | Cortex-M0 | Cortex-M3 | Cortex-M4 |
|---|---|---|---|
| `ex_p03_mul_low` (32 x 32 -> 32) | `muls` : Y | `mul` : Y | `mul` : Y |
| `ex_p03_mul_wide` (32 x 32 -> 64) | `bl __aeabi_lmul` : S- | `umull` : N | `umull` : Y |
| `ex_p03_mul_64` (64 x 64 -> 64) | `bl __aeabi_lmul` : S- | `mul`, `umull`, `mla` : S- | `mul`, `mla`, `umull` : S+ |

2. According to this source, only on the Cortex-M4. On the Cortex-M3 the page says that "the `umull` opcode
   takes 3 to 5 cycles to complete", depending on the operands; on the Cortex-M0 there is no instruction with a
   64-bit result, gcc calls `__aeabi_lmul`, and the page says of this routine that it is not constant time. The
   32-bit product is constant time on the three of them.
3. `rv32i`: `call __mulsi3` for the 32-bit product, `call __muldi3` for the two others (the base instruction set
   has no multiplication; with the extension M, `mul` and `mulhu`). MSP430: `CALL #__mspabi_mpyl` and
   `#__mspabi_mpyll`. A software multiplication is a loop over the bits of an operand: whether it stops early,
   or skips the zero bits, has to be read in the routine of the runtime library which is linked, for that
   version of the compiler. Nothing in the source or in the assembly of the function tells.
4. Three multiplication instructions (`imul`, `imul`, `mul`) and no call, with gcc 13.2. The cited case is the
   same C source on the same processor family, compiled by another compiler into a call to a routine whose time
   depends on the operands. "64-bit multiplications are constant time on x86" is therefore a statement about a
   compiler and its runtime library as much as about the processor: it has to be made for a build.
5. On the Cortex-M3 (the selection multiplies 32-bit words and needs the upper half), on the Cortex-M0, on the
   base RISC-V and on MSP430, and on the old or small processors marked N in the table (Intel 80386 and 80486,
   VIA Nano 2000, ARM7 and ARM9, PowerPC 603). This is the item "Check the multiplier" of the checklist of the
   book.

Tools: on x86-64 (gcc 13.3 `-g -O2`), `ex_p03_mul_wide` is reported secure by Timecop and by Binsec, which were
run with the leak classes of the book: multiplications are assumed to be constant time and are not checked.
The verdict says nothing about another processor.

## P4 - A selection on eight targets

| Build | `ex_p04_select_ternary` | `ex_p04_select_mask` | `ex_p04_reduce_once` |
|---|---|---|---|
| x86-64 gcc 13.2 `-O2` | `cmove` | `neg`, `and`, `xor` | `cmovnb` |
| x86-64 gcc 13.2 `-O0` | jump (`je`) | `neg`, `and`, `xor` | jump (`jb`) |
| ARM64 GCC 13.2.0 `-O2` | `csel` | `neg`, `and`, `eor` | `subs`, `csel` |
| Cortex-M0 | jump (`beq`) | `rsbs`, `ands`, `eors` | jump (`bcc`) |
| Cortex-M4 | `ite eq`, `moveq`, `movne` | `rsbs`, `ands`, `eors` | `it cs`, `subcs` |
| RISC-V 32 bits `rv32i` gcc 13.2.0 | jump (`beq`) | `neg`, `and`, `xor` | (not asked) |
| RISC-V 64 bits gcc 13.2.0 `-O2` | jump (`beq`) | `negw`, `and`, `xor` | jump (`bltu`) |
| RISC-V 64 bits clang 18.1.0 `-O2` | jump (`beqz`) | `negw`, `and`, `xor` | `sltu`, `addi`, `and`, `subw` |
| RISC-V 64 bits gcc 14.2.0, Zicond | `czero.nez`, `czero.eqz`, `add` | `negw`, `and`, `xor` | jump (`bltu`) |
| AVR gcc 13.2.0 | jump (`breq`) | `sub`/`sbc`, `and`, `eor` | (not asked) |
| MSP430 gcc 13.2.0 | jump (`JEQ`) | `SUB`/`SUBC`, `AND`, `XOR` | (not asked) |

2. The Cortex-M0 (its Thumb instruction set has neither a conditional move nor the `it` blocks of the
   Cortex-M3 and M4), the base RISC-V, AVR and MSP430: a selection written with `?:` or `if` can only be compiled
   into a jump there. Zicond adds two instructions, `czero.eqz` and `czero.nez`, which give their operand or zero
   according to a condition register; a selection is two of them and an addition.
3. No. The mask version is compiled into a negation and two or three bitwise operations on every target of the
   table, including the 8-bit and 16-bit ones, where each operation is done on several registers.
4. gcc 13.2.0 emits a jump (`bltu a0,a1`); clang 18.1.0 computes the condition with `sltu` and applies it as a
   mask. With Zicond, gcc 14.2.0 uses the new instructions for the ternary selection and still emits `bltu` for
   the conditional subtraction: the presence of an instruction does not mean that the compiler uses it.
5. Only for `ex_p04_select_mask`, and only as an observation: its assembly has no jump on any of the targets
   compiled here. The two others are reported secure on x86-64 because the compiler chose a conditional move
   there, and they are a jump on the secret on the Cortex-M0 and on RISC-V. A result of Timecop is a result
   about one binary; for the other targets the binary has to be read (this exercise), or the tool run on that
   target. Even for the mask, P5 and P6 show that "no jump in the source" is not a guarantee.

Tools (gcc 13.3, x86-64): with `-g -O2` the three functions are reported secure by Timecop and by Binsec; with
`-g -O0`, `ex_p04_select_ternary` and `ex_p04_reduce_once` are reported by both (control flow) and
`ex_p04_select_mask` is reported secure by both.

## P5 - Clangover

1. A jump on a bit of the message (`bt` then `jae`, as in G7) with x86-64 clang 15.0.7, 18.1.0, 19.1.0, 20.1.0
   and 22.1.0 at `-Os`, and with clang 18.1.0 at `-O1`. With clang 18.1.0 at `-O2 -fno-vectorize`, and at `-O2`,
   the form is `test byte ptr [rsi + rax], 1` / `je`, repeated for the eight bits. At `-O2` this code is one of
   two versions of the loop: the function first tests whether `r` and `msg` overlap, runs the vector version
   (without a jump on the message) when they do not, and the version with the jumps otherwise.
   No jump on the message: clang 14.0.0 `-Os` and gcc 13.2 `-Os` and `-O2` (`neg`, `and`).
2. No: armv8-a clang 18.1.0 `-Os` uses `sbfx` and `and`, RISC-V rv64gc clang 18.1.0 `-Os` uses shifts and `andi`.
   The same compiler, the same version and the same option give a jump on x86-64 and none on two other targets.
   A test on one platform says nothing about the others, in either direction.
3. The bit which is tested is a bit of the message obtained by decrypting the ciphertext with the secret key
   (`sec:fo_transform` of the book: everything computed between the decryption and the comparison is secret).
   The attacker chooses the ciphertext, so each observation of a bit of the decrypted message is a linear
   condition, with noise, on the coefficients of the secret key; enough of them give the key.
4. `p05_decode.c` in this folder: a value barrier. The bit is XORed with a volatile variable which is always
   zero before it is negated into a mask. Checked with x86-64 clang 18.1.0 at `-Os`, `-O1`, `-O2`,
   `-O2 -fno-vectorize` and `-O3`, and with clang 22.1.0 at `-Os`: the pattern `bt`/`jae` and the pattern
   "jump, then `mov ..., 1665`" are absent, and the read of `ex_p05_blocker` is present.
   The other two countermeasures of the book would be assembly, and a selection primitive of the compiler.
5. Timecop, in the image of the toolchain (`expected/`):

   | library built with | exercise | solution |
   |---|---|---|
   | clang 19.1.1 `-g -Os` | leak: control flow at `p05_decode.c:12` | secure |
   | clang 19.1.1 `-g -O3` | secure | secure |
   | gcc 13.3 `-g -O2` | secure | secure |

   One source, three builds, and one of them leaks. At `-O3` the path with the jumps exists in the binary (see
   the first question) and is not executed by the harness, whose two arrays do not overlap: Timecop checks the
   path which is executed. Binsec gives the same three verdicts on the exercise.

## P6 - The masked copy of this library

1. x86-64 clang 18.1.0 `-O3` (`asm/p06_sub_mod_cclang1810_-O3.s`). After the eight subtractions, the function
   stores the eight words of the difference into `c`, then:

   ```
           mov     dword ptr [rdi + 28], esi
           js      .LBB3_1          ; the last difference is negative: go and add p
           pop     rbx
           ...
           ret                      ; otherwise return at once
   .LBB3_1:
           ...                      ; c = c + p, 8 words, then return
   ```

   `js` tests the sign flag, set by the last operation of the chain of subtractions. The sign of that 64-bit value is
   `accumulator >> 63` of the last iteration of `ex_p06_sub_words`, that is the variable `borrow` of
   `ex_p06_sub_mod`. When the jump is not taken the addition of p is skipped altogether: the compiler has
   understood that the mask is all zeros or all ones, that the masked copy keeps either `difference` or
   `difference_plus_p`, and that in the first case `difference_plus_p` is not needed.
2. Whether a < b, at each subtraction: one bit of information on two secret field elements, and a difference of
   some tens of instructions. A scalar multiplication performs thousands of subtractions on values which depend
   on the bits of the scalar; the benchmarks of the library saw the two inputs of this function differ by 30 %
   (`sec:toolchain_results` of the book), which is how the problem was found.
3. Conditional moves: `cmovns` on each word. No jump; a conditional move between two registers obeys the three
   rules, and is on the list of the data-independent instructions of Intel (P8).
4. x86-64 clang 19.1.0 `-Os` (`asm/p06_sub_mod_cclang1910_-Os.s`):

   ```
   .LBB3_5:
           test    rax, rax
           lea     rdx, [rsp + 4*rcx - 32]      ; address of difference_plus_p[i]
           lea     rsi, [rdi + 4*rcx]           ; address of c[i]
           cmovns  rdx, rsi                     ; select one of the two ADDRESSES with the borrow
           movups  xmm0, xmmword ptr [rdx]      ; load from the selected address
           movups  xmmword ptr [rsi], xmm0
   ```

   The conditional move does not select a value but a pointer, and the next instruction reads the memory at
   this pointer: the address of a load depends on the borrow. This is the second rule (memory access), without
   any jump, and with an instruction, `cmov`, which is usually taken as the sign that all is well.
5. The jump is there with x86-64 clang 18.1.0, 19.1.0, 20.1.0 and 22.1.0 at `-O3` (`js`), with armv8-a clang
   21.1.0 at `-O3` (`b.mi`), and with Apple Clang 21 at `-O3` on x86-64 (`jns`; local check). It is absent with
   gcc 13.2 at `-O2` and `-O3` (no jump on the borrow and no conditional move), and with the clang versions
   at `-O2` (conditional moves; `csel` on AArch64).
6. `p06_cond_copy.c` in this folder: the bit is XORed with a volatile variable, always zero, before it is
   negated, exactly as `prime_field_mask` does in the library. Checked: with the correction, x86-64 clang 18.1.0
   (`-O2`, `-O3`), 19.1.0 (`-Os`), 22.1.0 (`-O3`), armv8-a clang 21.1.0 (`-O3`) and Apple Clang 21 (`-O3`) emit
   neither a jump on the sign nor a conditional move on it, and read `ex_p06_blocker`.
7. Timecop, in the image of the toolchain (`expected/`):

   | library built with | exercise | solution |
   |---|---|---|
   | clang 19.1.1 `-g -O3` | leak: control flow, `ex_p06_sub_mod` (`p06_cond_copy.c:57`) | secure |
   | clang 19.1.1 `-g -Os` | leak: memory access, `ex_p06_conditional_copy` (`p06_cond_copy.c:45`) | secure |
   | gcc 13.3 `-g -O2` | secure | secure |

   The same source gives a control-flow leak, a memory-access leak or no leak according to the compiler and to
   one option. Binsec gives the same verdicts and classes. The tests of the library are run on the gcc build:
   this leak was outside what they could see, and was found by a benchmark on another compiler.

## P7 - A shift by a secret amount

1. x86-64 gcc 13.2: `sal eax, cl`. ARM64 GCC 13.2.0: `lsl w0, w0, w1`. Cortex-M0: `lsls r0, r0, r3`.
   `rv32i`: `sll a0,a0,a1`.
2. AVR gcc 13.2.0 (`asm/p07_shift_left_cavrg1320_-O2.s`):

   ```
           andi r18,31
           rjmp 2f
   1:      lsl r22          ; shift the four bytes by one position
           rol r23
           rol r24
           rol r25
   2:      dec r18
           brpl 1b          ; as many times as the amount
   ```

   The loop is executed once for each position: the execution time is proportional to the secret amount, and
   the jump which closes the loop depends on it (first rule, here created by the absence of an instruction).
   MSP430 gcc 13.2.0: `CALL #__mspabi_slll`, a routine of the runtime library which receives the amount in a
   register; its time has to be read in that library.
3. x86-64 gcc 13.2 `-O2` keeps a loop of five steps with `neg ecx` / `and edx, ecx`. x86-64 clang 18.1.0 `-O2`
   (`asm/p07_shift_left_fixed_cclang1810_-O2.s`) emits

   ```
           mov     ecx, esi
           and     cl, 1
           shl     eax, cl       ; shift by 0 or 1
           mov     ecx, esi
           and     cl, 2
           shl     eax, cl       ; shift by 0 or 2
           ...                   ; and by 0 or 4, 0 or 8, 0 or 16
   ```

   The compiler recognised that each masked step is "shift by 2^k if the bit k of the amount is set", and
   wrote it as a shift by `amount & 2^k`: five shifts by an amount taken from the secret. The countermeasure has
   been removed. The same happens for RISC-V with clang 18.1.0 (`andi a2, a1, 1` / `sllw a0, a0, a2`, ...).
   On x86-64 and on this RISC-V target the instruction has a barrel shifter behind it and nothing is lost; the
   same transformation on a target without one would bring the leak back, and nothing in the source shows it.
4. `p07_shift.c` in this folder: the five steps are written out, each with a shift by a constant, and each bit
   of the amount goes through a value barrier before it becomes a mask. Checked: x86-64 clang 18.1.0 `-O2` has
   no shift by `cl` (the shifts are `lea ecx, [rdi + rdi]`, `lea edx, [4*rcx]`, `shl ecx, 4`, `shl edx, 8`,
   `shl eax, 16`); RISC-V clang 18.1.0 has no shift by a register; gcc 13.2 has no shift by `cl`; AVR has no
   loop on the amount. On MSP430 `__mspabi_slll` is still called, with the constant amounts (`MOV.B #16, R14`
   before the last call): the time of the routine then depends on public values only.
5. No: on x86-64 a shift by `cl` is an ordinary instruction for both tools (`ex_p07_shift_left` is reported
   secure by Timecop and by Binsec in the gcc 13.3 `-g -O2` build), and it is on the list of the
   data-independent instructions of Intel (P8). A library which targets a processor without a barrel shifter
   has to forbid the shifts by a secret amount in its source, and to check the assembly for that target: the
   tools which run on x86-64 do not test this rule.

## P8 - What the processor promises

The answers are quoted from the pages as they were read in December 2026.

1. `inteldoit`: "IA32_ARCH_CAPABILITIES[12] enumerates support for the IA32_UARCH_MISC_CTL MSR (addr 0x1B01) and
   bit 0 of that MSR (DOITM)". The mode is enabled by setting this bit 0. A model-specific register is written
   with a privileged instruction, so an application cannot set it: the page describes what the operating system
   may do, and asks the applications to request the mode from it. For the processors which do not enumerate the
   register (Intel Core before Ice Lake, Intel Atom before Gracemont), "developers may assume that the
   instructions listed here operate as if DOITM is enabled".
2. In `inteldoitlist`: `ADD`, `XOR`, `IMUL` (and `MUL`), `SHL` (with `SHR`, `SAR`, `ROL`, `ROR`), `CMOVcc` and
   `SETcc` are listed. `DIV` and `IDIV` are not. This matches the list of the book: bitwise operations,
   additions and subtractions, shifts, multiplications; no division.
3. From `inteldoit`, any two of: the latency of an instruction "may be affected by which memory address is
   used", whatever the mode; the immediate values of the instructions may be inferred from timing (no secret in
   the bytes of the code); power, temperature and frequency channels are not covered; speculative execution may
   need other mitigations. The first two rules, control flow and memory access, are untouched by the mode: it
   concerns the third rule only, and only the instructions of the list.
4. `asm/p08_dit_enable_carm64g1320_-O2_-march_armv8.4-a.s`: `mrs x0, dit` reads the register and
   `msr dit, #1` sets the bit (bit 24 of the value read). On Linux the kernel reports the feature in the
   auxiliary vector: `HWCAP_DIT` is set when `ID_AA64PFR0_EL1.DIT == 0b0001` (`linuxarm64hwcaps`). The Go
   standard library has `crypto/subtle.WithDataIndependentTiming` (`godit`), which enables `PSTATE.DIT` on Arm64
   processors with `FEAT_DIT` around a function; its documentation says that it "should only be used when f is
   written to make use of constant-time operations" and that it "does not make variable-time code
   constant-time".
   The register page of Arm (`armdit`) could not be fetched when these solutions were written (the documentation
   site refused automated requests): the exact list of the instructions which the bit covers has to be read
   there, and is not reproduced here.
5. "Not controlled: the data-independent timing mode of the processor (this processor generation predates the
   `DOITM` control)". The processor is an Intel Core of the Comet Lake generation, earlier than Ice Lake: by the
   answer to the first question it does not enumerate the register, and the listed instructions may be assumed
   to behave as if the mode were enabled.
