# exercises/platforms/p01_compress.c | x86-64 clang 18.1.0 | -O0 | ex_p01_compress
ex_p01_compress:
        push    rbp
        mov     rbp, rsp
        mov     ax, di
        mov     word ptr [rbp - 2], ax
        movzx   eax, word ptr [rbp - 2]
        shl     eax, 4
        add     eax, 1664
        mov     dword ptr [rbp - 8], eax
        mov     eax, dword ptr [rbp - 8]
        mov     ecx, 3329
        xor     edx, edx
        div     ecx
        and     eax, 15
        movzx   eax, al
        pop     rbp
        ret

