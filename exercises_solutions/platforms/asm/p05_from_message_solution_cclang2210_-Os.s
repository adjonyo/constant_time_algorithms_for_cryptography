# exercises_solutions/platforms/p05_decode.c | x86-64 clang 22.1.0 | -Os | ex_p05_from_message
ex_p05_from_message:
        xor     eax, eax
.LBB0_1:
        xor     ecx, ecx
.LBB0_2:
        movzx   edx, byte ptr [rsi + rax]
        xor     r8d, r8d
        bt      edx, ecx
        setb    r8b
        xor     r8d, dword ptr [rip + ex_p05_blocker]
        neg     r8d
        and     r8d, 1665
        mov     word ptr [rdi + 2*rcx], r8w
        inc     rcx
        cmp     rcx, 8
        jne     .LBB0_2
        inc     rax
        add     rdi, 16
        cmp     rax, 32
        jne     .LBB0_1
        ret

