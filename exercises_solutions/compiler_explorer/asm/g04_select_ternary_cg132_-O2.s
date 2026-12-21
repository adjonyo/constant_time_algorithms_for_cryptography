# exercises/compiler_explorer/g04_select.c | x86-64 gcc 13.2 | -O2 | ex_g04_select_ternary
ex_g04_select_ternary:
        test    edi, edi
        mov     eax, esi
        cmove   eax, edx
        ret
