# exercises/compiler_explorer/g04_select.c | x86-64 clang 18.1.0 | -O2 | ex_g04_less_than_mask
ex_g04_less_than_mask:
        xor     eax, eax
        cmp     edi, esi
        sbb     eax, eax
        ret

