# exercises/platforms/p03_mul.c | x86-64 gcc 13.2 | -O2 -m32 | ex_p03_mul_64
ex_p03_mul_64:
        push    ebx
        mov     eax, DWORD PTR [esp+8]
        mov     edx, DWORD PTR [esp+16]
        mov     ecx, DWORD PTR [esp+12]
        mov     ebx, DWORD PTR [esp+20]
        imul    ecx, edx
        imul    ebx, eax
        mul     edx
        add     ecx, ebx
        pop     ebx
        add     edx, ecx
        ret
