# exercises/compiler_explorer/g06_wipe.c | x86-64 gcc 13.2 | -O2 | ex_g06_mod64
ex_g06_mod64:
        mov     rax, rdi
        xor     edx, edx
        div     rsi
        mov     rax, rdx
        ret
