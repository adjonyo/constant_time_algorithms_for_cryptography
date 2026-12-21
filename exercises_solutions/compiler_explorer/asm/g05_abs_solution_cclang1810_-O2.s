# exercises_solutions/compiler_explorer/g05_abs.c | x86-64 clang 18.1.0 | -O2 | ex_g05_abs
ex_g05_abs:
        mov     eax, edi
        neg     eax
        cmovs   eax, edi
        ret

