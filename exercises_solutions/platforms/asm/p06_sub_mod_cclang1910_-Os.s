# exercises/platforms/p06_cond_copy.c | x86-64 clang 19.1.0 | -Os | ex_p06_sub_mod
ex_p06_sub_mod:
        xor     ecx, ecx
        xor     r8d, r8d
.LBB3_1:
        mov     eax, dword ptr [rsi + 4*rcx]
        add     rax, r8
        mov     r8d, dword ptr [rdx + 4*rcx]
        sub     rax, r8
        mov     dword ptr [rsp + 4*rcx - 64], eax
        mov     r8, rax
        sar     r8, 63
        inc     rcx
        cmp     rcx, 8
        jne     .LBB3_1
        xor     ecx, ecx
        lea     rdx, [rip + ex_p06_modulus]
        xor     esi, esi
.LBB3_3:
        mov     r8d, dword ptr [rsp + rcx - 64]
        add     r8, rsi
        mov     esi, dword ptr [rcx + rdx]
        add     rsi, r8
        mov     dword ptr [rsp + rcx - 32], esi
        shr     rsi, 32
        add     rcx, 4
        cmp     rcx, 32
        jne     .LBB3_3
        movups  xmm0, xmmword ptr [rsp - 64]
        movups  xmm1, xmmword ptr [rsp - 48]
        movups  xmmword ptr [rdi + 16], xmm1
        movups  xmmword ptr [rdi], xmm0
        xor     ecx, ecx
.LBB3_5:
        test    rax, rax
        lea     rdx, [rsp + 4*rcx - 32]
        lea     rsi, [rdi + 4*rcx]
        cmovns  rdx, rsi
        movups  xmm0, xmmword ptr [rdx]
        movups  xmmword ptr [rsi], xmm0
        add     rcx, 4
        cmp     rcx, 8
        jne     .LBB3_5
        ret

