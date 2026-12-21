# exercises/compiler_explorer/g07_decode.c | x86-64 clang 18.1.0 | -Os | ex_g07_decode_barrier
ex_g07_decode_barrier:
        xor     eax, eax
.LBB1_1:
        xor     ecx, ecx
.LBB1_2:
        movzx   edx, byte ptr [rsi + rax]
        xor     r8d, r8d
        bt      edx, ecx
        setb    r8b
        xor     r8d, dword ptr [rip + ex_g07_blocker]
        imul    edx, r8d, 134152192
        shr     edx, 16
        and     edx, 1665
        mov     word ptr [rdi + 2*rcx], dx
        inc     rcx
        cmp     rcx, 8
        jne     .LBB1_2
        inc     rax
        add     rdi, 16
        cmp     rax, 32
        jne     .LBB1_1
        ret

