# exercises/compiler_explorer/g05_abs.c | x86-64 gcc 13.2 | -O0 | ex_g05_abs
ex_g05_abs:
        push    rbp
        mov     rbp, rsp
        mov     DWORD PTR [rbp-4], edi
        mov     eax, DWORD PTR [rbp-4]
        mov     edx, eax
        neg     edx
        cmovns  eax, edx
        pop     rbp
        ret
