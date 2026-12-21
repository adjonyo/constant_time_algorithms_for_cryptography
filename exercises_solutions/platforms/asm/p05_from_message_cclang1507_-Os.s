# exercises/platforms/p05_decode.c | x86-64 clang 15.0.7 | -Os | ex_p05_from_message
ex_p05_from_message:
        xor     r8d, r8d
.LBB0_1:
        xor     ecx, ecx
.LBB0_2:
        movzx   eax, byte ptr [rsi + r8]
        xor     edx, edx
        bt      eax, ecx
        jae     .LBB0_4
        mov     edx, 1665
.LBB0_4:
        mov     word ptr [rdi + 2*rcx], dx
        inc     rcx
        cmp     rcx, 8
        jne     .LBB0_2
        inc     r8
        add     rdi, 16
        cmp     r8, 32
        jne     .LBB0_1
        ret

