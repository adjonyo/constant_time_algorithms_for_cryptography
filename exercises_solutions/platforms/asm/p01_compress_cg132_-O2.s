# exercises/platforms/p01_compress.c | x86-64 gcc 13.2 | -O2 | ex_p01_compress
ex_p01_compress:
        movzx   edi, di
        sal     edi, 4
        lea     edx, [rdi+1664]
        mov     rdi, rdx
        imul    rdx, rdx, 989558401
        mov     eax, edi
        shr     rdx, 32
        sub     eax, edx
        shr     eax
        add     eax, edx
        shr     eax, 11
        and     eax, 15
        ret
