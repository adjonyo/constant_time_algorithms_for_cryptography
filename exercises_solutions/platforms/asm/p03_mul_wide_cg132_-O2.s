# exercises/platforms/p03_mul.c | x86-64 gcc 13.2 | -O2 | ex_p03_mul_wide
ex_p03_mul_wide:
        mov     eax, edi
        mov     esi, esi
        imul    rax, rsi
        ret
