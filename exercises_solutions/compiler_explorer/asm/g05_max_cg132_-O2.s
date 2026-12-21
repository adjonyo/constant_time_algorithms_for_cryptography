# exercises/compiler_explorer/g05_abs.c | x86-64 gcc 13.2 | -O2 | ex_g05_max
ex_g05_max:
        cmp     esi, edi
        mov     eax, edi
        cmovnb  eax, esi
        ret
