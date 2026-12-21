# exercises/compiler_explorer/g05_abs.c | x86-64 clang 18.1.0 | -O2 | ex_g05_max
ex_g05_max:
        mov     eax, esi
        cmp     edi, esi
        cmova   eax, edi
        ret

