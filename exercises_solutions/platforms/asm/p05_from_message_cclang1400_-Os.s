# exercises/platforms/p05_decode.c | x86-64 clang 14.0.0 | -Os | ex_p05_from_message
ex_p05_from_message:
        xor     eax, eax
.LBB0_1:
        xor     ecx, ecx
.LBB0_2:
        movzx   edx, byte ptr [rsi + rax]
        shr     edx, cl
        and     edx, 1
        neg     edx
        and     edx, 1665
        mov     word ptr [rdi + 2*rcx], dx
        inc     rcx
        cmp     rcx, 8
        jne     .LBB0_2
        inc     rax
        add     rdi, 16
        cmp     rax, 32
        jne     .LBB0_1
        ret

