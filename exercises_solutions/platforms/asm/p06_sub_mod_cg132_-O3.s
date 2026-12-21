# exercises/platforms/p06_cond_copy.c | x86-64 gcc 13.2 | -O3 | ex_p06_sub_mod
ex_p06_sub_mod:
        push    r12
        mov     r11, rdx
        mov     rax, rsi
        mov     r8, rdi
        push    rbp
        push    rbx
        mov     r10d, DWORD PTR [rsi]
        mov     esi, DWORD PTR [r11]
        mov     r9d, DWORD PTR [rax+8]
        mov     rdx, r10
        mov     edi, DWORD PTR [rax+12]
        mov     ebx, DWORD PTR [r11+16]
        sub     edx, esi
        sub     r10, rsi
        mov     esi, DWORD PTR [r11+4]
        mov     ebp, DWORD PTR [r11+20]
        mov     DWORD PTR [rsp-64], edx
        mov     edx, DWORD PTR [rax+4]
        mov     rcx, r10
        mov     r10d, r10d
        shr     rcx, 63
        mov     r12d, DWORD PTR [r11+24]
        sub     rdx, rsi
        mov     esi, DWORD PTR [r11+8]
        sub     rdx, rcx
        mov     rcx, rdx
        sub     r9, rsi
        mov     esi, DWORD PTR [r11+12]
        mov     r11d, DWORD PTR [r11+28]
        shr     rcx, 63
        mov     DWORD PTR [rsp-60], edx
        mov     edx, edx
        sub     r9, rcx
        sub     rdi, rsi
        mov     esi, DWORD PTR [rax+16]
        mov     rcx, r9
        mov     DWORD PTR [rsp-56], r9d
        mov     r9d, r9d
        shr     rcx, 63
        sub     rsi, rbx
        sub     rdi, rcx
        mov     rcx, rdi
        mov     DWORD PTR [rsp-52], edi
        mov     edi, edi
        shr     rcx, 63
        sub     rsi, rcx
        mov     ecx, DWORD PTR [rax+20]
        mov     rbx, rsi
        mov     DWORD PTR [rsp-48], esi
        mov     esi, esi
        shr     rbx, 63
        sub     rcx, rbp
        sub     rcx, rbx
        mov     ebx, DWORD PTR [rax+24]
        mov     eax, DWORD PTR [rax+28]
        mov     rbp, rcx
        mov     DWORD PTR [rsp-44], ecx
        mov     ecx, ecx
        shr     rbp, 63
        sub     rbx, r12
        sub     rax, r11
        sub     rbx, rbp
        mov     rbp, rbx
        mov     DWORD PTR [rsp-40], ebx
        mov     ebx, ebx
        shr     rbp, 63
        sub     rax, rbp
        mov     ebp, 4294967295
        add     r10, rbp
        mov     r11, rax
        mov     DWORD PTR [rsp-36], eax
        mov     DWORD PTR [rsp-32], r10d
        shr     r10, 32
        shr     r11, 63
        add     r10, rbp
        add     rdx, r10
        mov     DWORD PTR [rsp-28], edx
        shr     rdx, 32
        add     rdx, rbp
        add     r9, rdx
        mov     DWORD PTR [rsp-24], r9d
        shr     r9, 32
        add     rdi, r9
        mov     DWORD PTR [rsp-20], edi
        shr     rdi, 32
        add     rsi, rdi
        mov     DWORD PTR [rsp-16], esi
        shr     rsi, 32
        add     rcx, rsi
        mov     DWORD PTR [rsp-12], ecx
        shr     rcx, 32
        movdqa  xmm1, XMMWORD PTR [rsp-64]
        lea     rdx, [rcx+1+rbx]
        mov     ecx, eax
        sar     rax, 63
        pxor    xmm1, XMMWORD PTR [rsp-32]
        or      eax, r11d
        mov     DWORD PTR [rsp-8], edx
        shr     rdx, 32
        sar     eax, 31
        add     rdx, rbp
        movd    xmm2, eax
        add     rdx, rcx
        pshufd  xmm0, xmm2, 0
        mov     DWORD PTR [rsp-4], edx
        pand    xmm1, xmm0
        pxor    xmm1, XMMWORD PTR [rsp-64]
        movups  XMMWORD PTR [r8], xmm1
        movdqa  xmm1, XMMWORD PTR [rsp-48]
        pxor    xmm1, XMMWORD PTR [rsp-16]
        pand    xmm0, xmm1
        pxor    xmm0, XMMWORD PTR [rsp-48]
        pop     rbx
        pop     rbp
        pop     r12
        movups  XMMWORD PTR [r8+16], xmm0
        ret
