# exercises/platforms/p04_select.c | x86-64 gcc 13.2 | -O2 | ex_p04_select_mask
ex_p04_select_mask:
        xor     esi, edx
        neg     edi
        and     esi, edi
        mov     eax, esi
        xor     eax, edx
        ret
