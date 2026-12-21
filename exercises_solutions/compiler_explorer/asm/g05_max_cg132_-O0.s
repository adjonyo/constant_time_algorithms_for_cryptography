# exercises/compiler_explorer/g05_abs.c | x86-64 gcc 13.2 | -O0 | ex_g05_max
ex_g05_max:
        push    rbp
        mov     rbp, rsp
        mov     DWORD PTR [rbp-4], edi
        mov     DWORD PTR [rbp-8], esi
        mov     edx, DWORD PTR [rbp-8]
        mov     eax, DWORD PTR [rbp-4]
        cmp     edx, eax
        cmovnb  eax, edx
        pop     rbp
        ret
