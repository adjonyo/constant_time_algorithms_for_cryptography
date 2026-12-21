# exercises/platforms/p02_div64.c | x86-64 gcc 13.2 | -O2 | ex_p02_reduce
ex_p02_reduce:
        movabs  rax, 2308096734784685153
        mul     rdi
        mov     eax, edi
        shr     rdx, 20
        imul    rdx, rdx, 8380417
        sub     eax, edx
        ret
