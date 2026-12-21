# exercises/compiler_explorer/g06_wipe.c | x86-64 gcc 13.2 | -O2 | ex_g06_derive
ex_g06_derive:
        movdqu  xmm2, XMMWORD PTR [rsi]
        movdqu  xmm0, XMMWORD PTR [rdi]
        lea     rdx, [rsp-40]
        xor     eax, eax
        movdqu  xmm1, XMMWORD PTR [rsi+16]
        lea     rsi, [rsp-8]
        pxor    xmm0, xmm2
        movaps  XMMWORD PTR [rsp-40], xmm0
        movdqu  xmm0, XMMWORD PTR [rdi+16]
        pxor    xmm0, xmm1
        movaps  XMMWORD PTR [rsp-24], xmm0
.L2:
        movzx   ecx, BYTE PTR [rdx]
        rol     eax
        add     rdx, 1
        xor     eax, ecx
        cmp     rsi, rdx
        jne     .L2
        ret
