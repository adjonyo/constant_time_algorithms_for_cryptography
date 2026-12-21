# exercises/platforms/p04_select.c | x86-64 gcc 13.2 | -O2 | ex_p04_reduce_once
ex_p04_reduce_once:
        mov     edx, edi
        mov     eax, edi
        sub     edx, esi
        cmp     edi, esi
        cmovnb  eax, edx
        ret
