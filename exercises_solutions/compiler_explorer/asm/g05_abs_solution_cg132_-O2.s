# exercises_solutions/compiler_explorer/g05_abs.c | x86-64 gcc 13.2 | -O2 | ex_g05_abs
ex_g05_abs:
        mov     edx, edi
        sar     edx, 31
        xor     edi, edx
        mov     eax, edi
        sub     eax, edx
        ret
