# exercises/platforms/p01_compress.c | x86-64 gcc 13.2 | -O2 -m32 | ex_p01_compress
ex_p01_compress:
        movzx   ecx, WORD PTR [esp+4]
        mov     eax, 989558401
        sal     ecx, 4
        add     ecx, 1664
        mul     ecx
        sub     ecx, edx
        shr     ecx
        lea     eax, [edx+ecx]
        shr     eax, 11
        and     eax, 15
        ret
