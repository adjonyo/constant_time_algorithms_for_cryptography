# exercises/platforms/p06_cond_copy.c | x86-64 gcc 13.2 | -O2 | ex_p06_sub_mod
ex_p06_sub_mod:
        mov     r8, rdi
        xor     ecx, ecx
        xor     edi, edi
.L10:
        mov     eax, DWORD PTR [rsi+rcx]
        mov     r9d, DWORD PTR [rdx+rcx]
        sub     rax, r9
        sub     rax, rdi
        mov     DWORD PTR [rsp-72+rcx], eax
        shr     rax, 63
        add     rcx, 4
        mov     edi, eax
        cmp     rcx, 32
        jne     .L10
        xor     edx, edx
        xor     ecx, ecx
.L11:
        mov     esi, DWORD PTR [rsp-72+rdx]
        mov     edi, DWORD PTR ex_p06_modulus[rdx]
        add     rsi, rdi
        add     rcx, rsi
        mov     DWORD PTR [rsp-40+rdx], ecx
        add     rdx, 4
        shr     rcx, 32
        cmp     rdx, 32
        jne     .L11
        neg     eax
        movdqa  xmm1, XMMWORD PTR [rsp-72]
        pxor    xmm1, XMMWORD PTR [rsp-40]
        movd    xmm2, eax
        pshufd  xmm0, xmm2, 0
        pand    xmm1, xmm0
        pxor    xmm1, XMMWORD PTR [rsp-72]
        movups  XMMWORD PTR [r8], xmm1
        movdqa  xmm1, XMMWORD PTR [rsp-56]
        pxor    xmm1, XMMWORD PTR [rsp-24]
        pand    xmm0, xmm1
        pxor    xmm0, XMMWORD PTR [rsp-56]
        movups  XMMWORD PTR [r8+16], xmm0
        ret
