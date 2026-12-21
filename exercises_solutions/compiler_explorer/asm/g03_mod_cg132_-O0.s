# exercises/compiler_explorer/g03_digits.c | x86-64 gcc 13.2 | -O0 | ex_g03_mod
ex_g03_mod:
        push    rbp
        mov     rbp, rsp
        mov     DWORD PTR [rbp-4], edi
        mov     DWORD PTR [rbp-8], esi
        mov     eax, DWORD PTR [rbp-4]
        mov     edx, 0
        div     DWORD PTR [rbp-8]
        mov     eax, edx
        pop     rbp
        ret
