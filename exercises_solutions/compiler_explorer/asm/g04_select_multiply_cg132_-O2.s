# exercises/compiler_explorer/g04_select.c | x86-64 gcc 13.2 | -O2 | ex_g04_select_multiply
ex_g04_select_multiply:
        mov     eax, 1
        sub     eax, edi
        imul    edi, esi
        imul    eax, edx
        add     eax, edi
        ret
