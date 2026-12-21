# exercises/platforms/p01_compress.c | x86-64 clang 18.1.0 | -Oz | ex_p01_compress
ex_p01_compress:
        shl     edi, 4
        lea     eax, [rdi + 1664]
        mov     ecx, 3329
        xor     edx, edx
        div     ecx
        and     al, 15
        ret

