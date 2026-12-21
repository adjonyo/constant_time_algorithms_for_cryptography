# exercises/platforms/p05_decode.c | x86-64 clang 20.1.0 | -Os | ex_p05_from_message
ex_p05_from_message:
        xor     eax, eax
.LBB0_1:
        xor     ecx, ecx
.LBB0_2:
        movzx   r8d, byte ptr [rsi + rax]
        xor     edx, edx
        bt      r8d, ecx
        jae     .LBB0_4
        mov     edx, 1665
.LBB0_4:
        mov     word ptr [rdi + 2*rcx], dx
        inc     rcx
        cmp     rcx, 8
        jne     .LBB0_2
        inc     rax
        add     rdi, 16
        cmp     rax, 32
        jne     .LBB0_1
        ret

