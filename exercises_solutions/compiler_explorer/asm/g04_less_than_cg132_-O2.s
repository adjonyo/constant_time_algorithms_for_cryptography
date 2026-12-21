# exercises/compiler_explorer/g04_select.c | x86-64 gcc 13.2 | -O2 | ex_g04_less_than
ex_g04_less_than:
        xor     eax, eax
        cmp     edi, esi
        setb    al
        ret
