# exercises/platforms/p05_decode.c | x86-64 gcc 13.2 | -O2 | ex_p05_from_message
ex_p05_from_message:
        xor     edx, edx
.L2:
        xor     ecx, ecx
.L3:
        movzx   eax, BYTE PTR [rsi]
        sar     eax, cl
        and     eax, 1
        neg     eax
        and     ax, 1665
        mov     WORD PTR [rdi+rcx*2], ax
        add     rcx, 1
        cmp     rcx, 8
        jne     .L3
        add     edx, 8
        add     rsi, 1
        add     rdi, 16
        cmp     edx, 256
        jne     .L2
        ret
