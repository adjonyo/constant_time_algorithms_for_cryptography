# exercises/compiler_explorer/g06_wipe.c | x86-64 gcc 13.2 | -O2 | ex_g06_derive_wiped
ex_g06_derive_wiped:
        movdqu  xmm0, XMMWORD PTR [rdi]
        movdqu  xmm2, XMMWORD PTR [rsi]
        lea     rcx, [rsp-40]
        xor     eax, eax
        movdqu  xmm1, XMMWORD PTR [rsi+16]
        mov     rdx, rcx
        pxor    xmm0, xmm2
        movaps  XMMWORD PTR [rsp-40], xmm0
        movdqu  xmm0, XMMWORD PTR [rdi+16]
        lea     rdi, [rsp-8]
        pxor    xmm0, xmm1
        movaps  XMMWORD PTR [rsp-24], xmm0
.L6:
        movzx   esi, BYTE PTR [rdx]
        rol     eax
        add     rdx, 1
        xor     eax, esi
        cmp     rdi, rdx
        jne     .L6
        test    cl, 1
        je      .L7
        mov     BYTE PTR [rcx], 0
        add     rcx, 1
        cmp     rdi, rcx
        je      .L16
.L7:
        mov     BYTE PTR [rcx], 0
        add     rcx, 2
        mov     BYTE PTR [rcx-1], 0
        cmp     rdi, rcx
        jne     .L7
        ret
.L16:
        ret
