# exercises/platforms/p05_decode.c | x86-64 gcc 13.2 | -Os | ex_p05_from_message
ex_p05_from_message:
        xor     edx, edx
.L2:
        mov     r8, rdx
        xor     ecx, ecx
        sal     r8, 4
        add     r8, rdi
.L3:
        movzx   eax, BYTE PTR [rsi+rdx]
        sar     eax, cl
        and     eax, 1
        neg     eax
        and     ax, 1665
        mov     WORD PTR [r8+rcx*2], ax
        inc     rcx
        cmp     rcx, 8
        jne     .L3
        inc     rdx
        cmp     rdx, 32
        jne     .L2
        ret
