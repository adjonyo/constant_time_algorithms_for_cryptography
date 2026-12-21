# exercises/compiler_explorer/g06_wipe.c | x86-64 clang 18.1.0 | -O2 | ex_g06_derive
ex_g06_derive:
        movups  xmm0, xmmword ptr [rdi]
        movups  xmm1, xmmword ptr [rdi + 16]
        movups  xmm2, xmmword ptr [rsi]
        xorps   xmm2, xmm0
        movups  xmm0, xmmword ptr [rsi + 16]
        xorps   xmm0, xmm1
        movaps  xmmword ptr [rsp - 40], xmm2
        movzx   eax, byte ptr [rsp - 40]
        movzx   ecx, byte ptr [rsp - 39]
        shl     eax, 2
        add     ecx, ecx
        xor     ecx, eax
        movzx   eax, byte ptr [rsp - 38]
        xor     eax, ecx
        movzx   ecx, byte ptr [rsp - 37]
        shl     eax, 2
        add     ecx, ecx
        movzx   edx, byte ptr [rsp - 36]
        xor     edx, ecx
        xor     edx, eax
        movzx   eax, byte ptr [rsp - 35]
        shl     edx, 2
        add     eax, eax
        movzx   ecx, byte ptr [rsp - 34]
        xor     ecx, eax
        xor     ecx, edx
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
        movzx   eax, byte ptr [rsp - 27]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 26]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 25]
        xor     eax, ecx
        rol     eax
        movaps  xmmword ptr [rsp - 24], xmm0
        movzx   ecx, byte ptr [rsp - 24]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 23]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 22]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 21]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 20]
        xor     ecx, eax
        rol     ecx
        movzx   eax, byte ptr [rsp - 19]
        xor     eax, ecx
        rol     eax
        movzx   ecx, byte ptr [rsp - 18]
        xor     ecx, eax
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
        ret

