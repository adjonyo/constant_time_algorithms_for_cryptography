# exercises/compiler_explorer/g04_select.c | x86-64 clang 18.1.0 | -O2 | ex_g04_select_mask
ex_g04_select_mask:
        mov     eax, esi
        neg     edi
        xor     eax, edx
        and     eax, edi
        xor     eax, edx
        ret

