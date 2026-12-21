# exercises/platforms/p02_div64.c | x86-64 gcc 13.2 | -Os | ex_p02_reduce
ex_p02_reduce:
        mov     rax, rdi
        mov     ecx, 8380417
        xor     edx, edx
        div     rcx
        mov     eax, edx
        ret
