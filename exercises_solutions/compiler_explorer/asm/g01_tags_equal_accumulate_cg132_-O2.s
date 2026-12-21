# exercises/compiler_explorer/g01_compare.c | x86-64 gcc 13.2 | -O2 | ex_g01_tags_equal_accumulate
ex_g01_tags_equal_accumulate:
        test    edx, edx
        je      .L12
        mov     edx, edx
        xor     ecx, ecx
        xor     r8d, r8d
.L11:
        movzx   eax, BYTE PTR [rdi+rcx]
        xor     al, BYTE PTR [rsi+rcx]
        add     rcx, 1
        movzx   eax, al
        or      r8d, eax
        cmp     rcx, rdx
        jne     .L11
        lea     eax, [r8-1]
        shr     eax, 8
        and     eax, 1
        ret
.L12:
        mov     eax, 1
        ret
