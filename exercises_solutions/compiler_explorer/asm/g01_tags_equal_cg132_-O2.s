# exercises/compiler_explorer/g01_compare.c | x86-64 gcc 13.2 | -O2 | ex_g01_tags_equal
ex_g01_tags_equal:
        test    edx, edx
        je      .L4
        mov     edx, edx
        xor     eax, eax
        jmp     .L3
.L8:
        add     rax, 1
        cmp     rdx, rax
        je      .L4
.L3:
        movzx   ecx, BYTE PTR [rsi+rax]
        cmp     BYTE PTR [rdi+rax], cl
        je      .L8
        xor     eax, eax
        ret
.L4:
        mov     eax, 1
        ret
