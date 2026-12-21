# exercises/platforms/p05_decode.c | x86-64 clang 18.1.0 | -O2 | ex_p05_from_message
ex_p05_from_message:
        lea     rax, [rsi + 32]
        cmp     rax, rdi
        jbe     .LBB0_20
        lea     rax, [rdi + 512]
        cmp     rax, rsi
        jbe     .LBB0_20
        add     rdi, 14
        xor     eax, eax
        jmp     .LBB0_3
.LBB0_19:
        mov     word ptr [rdi], cx
        inc     rax
        add     rdi, 16
        cmp     rax, 32
        je      .LBB0_22
.LBB0_3:
        test    byte ptr [rsi + rax], 1
        mov     ecx, 0
        je      .LBB0_5
        mov     ecx, 1665
.LBB0_5:
        mov     word ptr [rdi - 14], cx
        test    byte ptr [rsi + rax], 2
        mov     ecx, 0
        je      .LBB0_7
        mov     ecx, 1665
.LBB0_7:
        mov     word ptr [rdi - 12], cx
        test    byte ptr [rsi + rax], 4
        mov     ecx, 0
        je      .LBB0_9
        mov     ecx, 1665
.LBB0_9:
        mov     word ptr [rdi - 10], cx
        test    byte ptr [rsi + rax], 8
        mov     ecx, 0
        je      .LBB0_11
        mov     ecx, 1665
.LBB0_11:
        mov     word ptr [rdi - 8], cx
        test    byte ptr [rsi + rax], 16
        mov     ecx, 0
        je      .LBB0_13
        mov     ecx, 1665
.LBB0_13:
        mov     word ptr [rdi - 6], cx
        test    byte ptr [rsi + rax], 32
        mov     ecx, 0
        je      .LBB0_15
        mov     ecx, 1665
.LBB0_15:
        mov     word ptr [rdi - 4], cx
        test    byte ptr [rsi + rax], 64
        mov     ecx, 0
        je      .LBB0_17
        mov     ecx, 1665
.LBB0_17:
        mov     word ptr [rdi - 2], cx
        cmp     byte ptr [rsi + rax], 0
        mov     ecx, 0
        jns     .LBB0_19
        mov     ecx, 1665
        jmp     .LBB0_19
.LBB0_20:
        xor     eax, eax
.LBB0_21:
        movq    xmm13, qword ptr [rsi + rax]
        punpcklbw       xmm13, xmm13
        movdqa  xmm9, xmm13
        pand    xmm9, xmmword ptr [rip + .LCPI0_0]
        pxor    xmm0, xmm0
        pcmpeqb xmm9, xmm0
        movdqa  xmm4, xmmword ptr [rip + .LCPI0_1]
        pandn   xmm9, xmm4
        movdqa  xmm15, xmm13
        pand    xmm15, xmmword ptr [rip + .LCPI0_2]
        pcmpeqb xmm15, xmm0
        pandn   xmm15, xmm4
        movdqa  xmm8, xmm13
        pand    xmm8, xmmword ptr [rip + .LCPI0_3]
        pcmpeqb xmm8, xmm0
        pandn   xmm8, xmm4
        movdqa  xmm3, xmm13
        pand    xmm3, xmmword ptr [rip + .LCPI0_4]
        pcmpeqb xmm3, xmm0
        pandn   xmm3, xmm4
        movdqa  xmm2, xmm13
        pand    xmm2, xmmword ptr [rip + .LCPI0_5]
        pcmpeqb xmm2, xmm0
        pandn   xmm2, xmm4
        movdqa  xmm5, xmm13
        pand    xmm5, xmmword ptr [rip + .LCPI0_6]
        pcmpeqb xmm5, xmm0
        pandn   xmm5, xmm4
        movdqa  xmm1, xmm13
        pand    xmm1, xmmword ptr [rip + .LCPI0_7]
        pcmpeqb xmm1, xmm0
        pandn   xmm1, xmm4
        pcmpgtb xmm13, xmmword ptr [rip + .LCPI0_8]
        pandn   xmm13, xmm4
        movdqa  xmm11, xmm8
        punpcklwd       xmm11, xmm3
        movdqa  xmm10, xmm9
        punpcklwd       xmm10, xmm15
        movdqa  xmm4, xmm10
        punpckldq       xmm4, xmm11
        movdqa  xmm14, xmm1
        punpcklwd       xmm14, xmm13
        pshufd  xmm6, xmm14, 0
        movdqa  xmm12, xmm2
        punpcklwd       xmm12, xmm5
        pshufd  xmm0, xmm12, 0
        punpckhdq       xmm0, xmm6
        movsd   xmm0, xmm4
        movdqa  xmm6, xmm12
        punpckldq       xmm6, xmm14
        pshufd  xmm7, xmm11, 85
        pshufd  xmm4, xmm10, 85
        punpckldq       xmm4, xmm7
        shufps  xmm4, xmm6, 228
        pshufd  xmm7, xmm14, 170
        pshufd  xmm6, xmm12, 170
        punpckhdq       xmm6, xmm7
        pshufd  xmm7, xmm10, 255
        punpckhdq       xmm10, xmm11
        movsd   xmm6, xmm10
        punpckhdq       xmm12, xmm14
        pshufd  xmm10, xmm11, 255
        punpckldq       xmm7, xmm10
        shufps  xmm7, xmm12, 228
        punpckhwd       xmm8, xmm3
        punpckhwd       xmm9, xmm15
        movdqa  xmm10, xmm9
        punpckldq       xmm10, xmm8
        punpckhwd       xmm1, xmm13
        pshufd  xmm11, xmm1, 0
        punpckhwd       xmm2, xmm5
        pshufd  xmm3, xmm2, 0
        punpckhdq       xmm3, xmm11
        movsd   xmm3, xmm10
        movdqa  xmm5, xmm2
        punpckldq       xmm5, xmm1
        pshufd  xmm10, xmm8, 85
        pshufd  xmm11, xmm9, 85
        punpckldq       xmm11, xmm10
        shufps  xmm11, xmm5, 228
        pshufd  xmm5, xmm1, 170
        pshufd  xmm10, xmm2, 170
        punpckhdq       xmm10, xmm5
        pshufd  xmm5, xmm9, 255
        punpckhdq       xmm9, xmm8
        movsd   xmm10, xmm9
        punpckhdq       xmm2, xmm1
        pshufd  xmm1, xmm8, 255
        punpckldq       xmm5, xmm1
        shufps  xmm5, xmm2, 228
        movups  xmmword ptr [rdi + 112], xmm5
        movupd  xmmword ptr [rdi + 96], xmm10
        movups  xmmword ptr [rdi + 80], xmm11
        movupd  xmmword ptr [rdi + 64], xmm3
        movups  xmmword ptr [rdi + 48], xmm7
        movupd  xmmword ptr [rdi + 32], xmm6
        movups  xmmword ptr [rdi + 16], xmm4
        movupd  xmmword ptr [rdi], xmm0
        add     rax, 8
        sub     rdi, -128
        cmp     rax, 32
        jne     .LBB0_21
.LBB0_22:
        ret

