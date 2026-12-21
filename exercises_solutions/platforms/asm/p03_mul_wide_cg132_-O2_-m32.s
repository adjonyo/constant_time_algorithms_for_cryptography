# exercises/platforms/p03_mul.c | x86-64 gcc 13.2 | -O2 -m32 | ex_p03_mul_wide
ex_p03_mul_wide:
        mov     eax, DWORD PTR [esp+8]
        mul     DWORD PTR [esp+4]
        ret
