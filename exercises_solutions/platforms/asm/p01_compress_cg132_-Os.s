# exercises/platforms/p01_compress.c | x86-64 gcc 13.2 | -Os | ex_p01_compress
ex_p01_compress:
        movzx   eax, di
        mov     ecx, 3329
        xor     edx, edx
        sal     eax, 4
        add     eax, 1664
        div     ecx
        and     eax, 15
        ret
