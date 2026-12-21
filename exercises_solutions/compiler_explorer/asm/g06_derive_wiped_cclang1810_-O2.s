# exercises/compiler_explorer/g06_wipe.c | x86-64 clang 18.1.0 | -O2 | ex_g06_derive_wiped
ex_g06_derive_wiped:
        movups  xmm0, xmmword ptr [rdi]
        movups  xmm1, xmmword ptr [rsi]
        xorps   xmm1, xmm0
        movaps  xmmword ptr [rsp - 24], xmm1
        movups  xmm0, xmmword ptr [rdi + 16]
        movups  xmm1, xmmword ptr [rsi + 16]
        xorps   xmm1, xmm0
        movaps  xmmword ptr [rsp - 40], xmm1
        movzx   eax, byte ptr [rsp - 24]
        movzx   ecx, byte ptr [rsp - 23]
        shl     eax, 2
        add     ecx, ecx
        xor     ecx, eax
        movzx   eax, byte ptr [rsp - 22]
        xor     eax, ecx
        movzx   ecx, byte ptr [rsp - 21]
        shl     eax, 2
        add     ecx, ecx
        movzx   edx, byte ptr [rsp - 20]
        xor     edx, ecx
        xor     edx, eax
        movzx   eax, byte ptr [rsp - 19]
        shl     edx, 2
        add     eax, eax
        movzx   ecx, byte ptr [rsp - 18]
        xor     ecx, eax
        xor     ecx, edx
        rol     ecx
        movzx   eax, byte ptr [rsp - 17]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 16]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 15]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 14]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 13]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 12]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 11]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 10]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 9]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 40]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 39]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 38]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 37]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 36]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 35]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 34]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 33]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 32]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 31]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 30]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 29]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 28]
        xor     ecx, eax
        rol     ecx
        movzx   edx, byte ptr [rsp - 27]
        xor     edx, ecx
        rol     edx
        movzx   eax, byte ptr [rsp - 26]
        xor     eax, edx
        movzx   ecx, byte ptr [rsp - 25]
        mov     byte ptr [rsp - 24], 0
        mov     byte ptr [rsp - 23], 0
        mov     byte ptr [rsp - 22], 0
        mov     byte ptr [rsp - 21], 0
        mov     byte ptr [rsp - 20], 0
        mov     byte ptr [rsp - 19], 0
        mov     byte ptr [rsp - 18], 0
        mov     byte ptr [rsp - 17], 0
        mov     byte ptr [rsp - 16], 0
        mov     byte ptr [rsp - 15], 0
        mov     byte ptr [rsp - 14], 0
        mov     byte ptr [rsp - 13], 0
        mov     byte ptr [rsp - 12], 0
        mov     byte ptr [rsp - 11], 0
        mov     byte ptr [rsp - 10], 0
        mov     byte ptr [rsp - 9], 0
        mov     byte ptr [rsp - 40], 0
        mov     byte ptr [rsp - 39], 0
        mov     byte ptr [rsp - 38], 0
        mov     byte ptr [rsp - 37], 0
        mov     byte ptr [rsp - 36], 0
        mov     byte ptr [rsp - 35], 0
        mov     byte ptr [rsp - 34], 0
        mov     byte ptr [rsp - 33], 0
        mov     byte ptr [rsp - 32], 0
        mov     byte ptr [rsp - 31], 0
        mov     byte ptr [rsp - 30], 0
        mov     byte ptr [rsp - 29], 0
        mov     byte ptr [rsp - 28], 0
        mov     byte ptr [rsp - 27], 0
        mov     byte ptr [rsp - 26], 0
        mov     byte ptr [rsp - 25], 0
        rol     eax
        xor     eax, ecx
        ret

