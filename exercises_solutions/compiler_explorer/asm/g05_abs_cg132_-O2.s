# exercises/compiler_explorer/g05_abs.c | x86-64 gcc 13.2 | -O2 | ex_g05_abs
ex_g05_abs:
        mov     eax, edi
        neg     eax
        cmovs   eax, edi
        ret
