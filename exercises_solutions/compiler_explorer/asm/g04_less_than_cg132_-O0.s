# exercises/compiler_explorer/g04_select.c | x86-64 gcc 13.2 | -O0 | ex_g04_less_than
ex_g04_less_than:
        push    rbp
        mov     rbp, rsp
        mov     DWORD PTR [rbp-4], edi
        mov     DWORD PTR [rbp-8], esi
        mov     eax, DWORD PTR [rbp-4]
        cmp     eax, DWORD PTR [rbp-8]
        setb    al
        movzx   eax, al
        pop     rbp
        ret
