# exercises/platforms/p04_select.c | x86-64 gcc 13.2 | -O2 | ex_p04_select_ternary
ex_p04_select_ternary:
        test    edi, edi
        mov     eax, esi
        cmove   eax, edx
        ret
