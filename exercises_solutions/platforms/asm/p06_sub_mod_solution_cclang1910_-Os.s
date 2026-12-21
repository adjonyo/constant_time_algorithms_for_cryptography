# exercises_solutions/platforms/p06_cond_copy.c | x86-64 clang 19.1.0 | -Os | ex_p06_sub_mod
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
        movdqu  xmm1, xmmword ptr [rsp - 48]
        movdqu  xmmword ptr [rdi + 16], xmm1
        movups  xmmword ptr [rdi], xmm0
        shr     rax, 63
        xor     eax, dword ptr [rip + ex_p06_blocker]
        neg     eax
        movd    xmm0, eax
        pshufd  xmm0, xmm0, 0
        xor     eax, eax
.LBB3_5:
        movdqu  xmm1, xmmword ptr [rsp + 4*rax - 32]
        movdqu  xmm2, xmmword ptr [rdi + 4*rax]
        movdqa  xmm3, xmm0
        pandn   xmm3, xmm2
        pand    xmm1, xmm0
        por     xmm1, xmm3
        movdqu  xmmword ptr [rdi + 4*rax], xmm1
        add     rax, 4
        cmp     rax, 8
        jne     .LBB3_5
        ret

