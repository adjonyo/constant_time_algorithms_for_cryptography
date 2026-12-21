# exercises/platforms/p04_select.c | x86-64 gcc 13.2 | -O0 | ex_p04_select_ternary
ex_p04_select_ternary:
        push    rbp
        mov     rbp, rsp
        mov     DWORD PTR [rbp-4], edi
        mov     DWORD PTR [rbp-8], esi
        mov     DWORD PTR [rbp-12], edx
        cmp     DWORD PTR [rbp-4], 0
        je      .L2
        mov     eax, DWORD PTR [rbp-8]
        jmp     .L4
.L2:
        mov     eax, DWORD PTR [rbp-12]
.L4:
        pop     rbp
        ret
