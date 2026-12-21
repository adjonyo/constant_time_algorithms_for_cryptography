# exercises/platforms/p02_div64.c | x86-64 clang 18.1.0 | -Os | ex_p02_quotient
ex_p02_quotient:
        mov     rax, rdi
        xor     edx, edx
        div     rsi
        ret

