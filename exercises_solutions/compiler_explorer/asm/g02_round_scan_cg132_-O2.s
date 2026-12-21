# exercises/compiler_explorer/g02_sbox.c | x86-64 gcc 13.2 | -O2 | ex_g02_round_scan
ex_g02_round_scan:
        xor     esi, edi
        movdqa  xmm0, XMMWORD PTR .LC0[rip]
        pcmpeqd xmm5, xmm5
        movdqa  xmm8, XMMWORD PTR .LC1[rip]
        mov     eax, esi
        and     esi, 15
        shr     al, 4
        movzx   eax, al
        movd    xmm7, eax
        pshufd  xmm6, xmm7, 0
        movd    xmm7, esi
        movdqa  xmm1, xmm6
        movdqa  xmm3, xmm6
        pshufd  xmm2, xmm7, 0
        movdqa  xmm7, XMMWORD PTR .LC3[rip]
        pxor    xmm1, xmm0
        pxor    xmm3, xmm8
        pxor    xmm0, xmm2
        paddd   xmm1, xmm5
        paddd   xmm3, xmm5
        pxor    xmm8, xmm2
        psrld   xmm3, 24
        psrld   xmm1, 24
        paddd   xmm0, xmm5
        movdqa  xmm4, xmm1
        punpcklwd       xmm1, xmm3
        paddd   xmm8, xmm5
        psrld   xmm8, 24
        psrld   xmm0, 24
        punpckhwd       xmm4, xmm3
        movdqa  xmm3, xmm1
        punpcklwd       xmm1, xmm4
        punpckhwd       xmm3, xmm4
        movdqa  xmm4, xmm6
        pxor    xmm6, xmm7
        punpcklwd       xmm1, xmm3
        movdqa  xmm3, XMMWORD PTR .LC2[rip]
        paddd   xmm6, xmm5
        psrld   xmm6, 24
        pxor    xmm4, xmm3
        pxor    xmm3, xmm2
        pxor    xmm2, xmm7
        paddd   xmm4, xmm5
        paddd   xmm3, xmm5
        psrld   xmm4, 24
        psrld   xmm3, 24
        paddd   xmm2, xmm5
        movdqa  xmm9, xmm4
        punpcklwd       xmm4, xmm6
        movdqa  xmm5, xmm3
        punpckhwd       xmm9, xmm6
        psrld   xmm2, 24
        movdqa  xmm6, xmm4
        punpckhwd       xmm6, xmm9
        punpcklwd       xmm4, xmm9
        punpcklwd       xmm3, xmm2
        movdqa  xmm9, xmm0
        punpcklwd       xmm0, xmm8
        punpckhwd       xmm5, xmm2
        punpckhwd       xmm9, xmm8
        punpcklwd       xmm4, xmm6
        movdqa  xmm8, xmm0
        movdqa  xmm6, XMMWORD PTR .LC4[rip]
        movdqa  xmm2, xmm3
        punpckhwd       xmm8, xmm9
        punpcklwd       xmm0, xmm9
        punpckhwd       xmm2, xmm5
        punpcklwd       xmm3, xmm5
        pand    xmm4, xmm6
        punpcklwd       xmm3, xmm2
        pand    xmm1, xmm6
        punpcklwd       xmm0, xmm8
        packuswb        xmm1, xmm4
        pand    xmm0, xmm6
        movdqa  xmm4, XMMWORD PTR .LC5[rip]
        pand    xmm6, xmm3
        packuswb        xmm0, xmm6
        pand    xmm0, xmm4
        pand    xmm1, xmm4
        movdqa  xmm2, xmm0
        psrldq  xmm2, 8
        por     xmm0, xmm2
        movdqa  xmm2, xmm0
        psrldq  xmm2, 4
        por     xmm0, xmm2
        movdqa  xmm2, xmm0
        psrldq  xmm2, 2
        por     xmm0, xmm2
        movdqa  xmm2, xmm1
        psrldq  xmm2, 8
        por     xmm1, xmm2
        movdqa  xmm2, xmm1
        psrldq  xmm2, 4
        por     xmm1, xmm2
        movdqa  xmm2, xmm1
        psrldq  xmm2, 2
        por     xmm1, xmm2
        movdqa  xmm2, xmm1
        psrldq  xmm2, 1
        por     xmm1, xmm2
        movd    eax, xmm1
        movdqa  xmm1, xmm0
        psrldq  xmm1, 1
        sal     eax, 4
        por     xmm0, xmm1
        movd    edx, xmm0
        or      eax, edx
        ret
