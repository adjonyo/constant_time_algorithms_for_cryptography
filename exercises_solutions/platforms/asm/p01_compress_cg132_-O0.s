# exercises/platforms/p01_compress.c | x86-64 gcc 13.2 | -O0 | ex_p01_compress
ex_p01_compress:
        push    rbp
        mov     rbp, rsp
        mov     eax, edi
        mov     WORD PTR [rbp-20], ax
        movzx   eax, WORD PTR [rbp-20]
        sal     eax, 4
        add     eax, 1664
        mov     DWORD PTR [rbp-4], eax
        mov     edx, DWORD PTR [rbp-4]
        mov     eax, edx
        imul    rax, rax, 989558401
        shr     rax, 32
        sub     edx, eax
        shr     edx
        add     eax, edx
        shr     eax, 11
        and     eax, 15
        pop     rbp
        ret
