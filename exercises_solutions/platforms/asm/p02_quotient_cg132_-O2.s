# exercises/platforms/p02_div64.c | x86-64 gcc 13.2 | -O2 | ex_p02_quotient
ex_p02_quotient:
        mov     rax, rdi
        xor     edx, edx
        div     rsi
        ret
