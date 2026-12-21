# exercises/platforms/p02_div64.c | x86-64 clang 18.1.0 | -O2 | ex_p02_quotient
ex_p02_quotient:
        mov     rax, rdi
        mov     rcx, rdi
        or      rcx, rsi
        shr     rcx, 32
        je      .LBB1_1
        xor     edx, edx
        div     rsi
        ret
.LBB1_1:
        xor     edx, edx
        div     esi
        ret

