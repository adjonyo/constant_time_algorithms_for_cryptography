# exercises/compiler_explorer/g04_select.c | x86-64 gcc 13.2 | -O2 | ex_g04_less_than_mask
ex_g04_less_than_mask:
        cmp     edi, esi
        sbb     eax, eax
        ret
