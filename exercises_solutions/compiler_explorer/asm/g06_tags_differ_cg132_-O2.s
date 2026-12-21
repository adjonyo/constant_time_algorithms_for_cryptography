# exercises/compiler_explorer/g06_wipe.c | x86-64 gcc 13.2 | -O2 | ex_g06_tags_differ
ex_g06_tags_differ:
        xor     eax, eax
.L19:
        movzx   edx, BYTE PTR [rsi+rax]
        cmp     BYTE PTR [rdi+rax], dl
        jne     .L20
        add     rax, 1
        cmp     rax, 16
        jne     .L19
        xor     eax, eax
        ret
.L20:
        mov     eax, 1
        ret
