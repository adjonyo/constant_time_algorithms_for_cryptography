# exercises/compiler_explorer/g04_select.c | x86-64 gcc 13.2 | -O0 | ex_g04_select_branch
ex_g04_select_branch:
        push    rbp
        mov     rbp, rsp
        mov     DWORD PTR [rbp-4], edi
        mov     DWORD PTR [rbp-8], esi
        mov     DWORD PTR [rbp-12], edx
        cmp     DWORD PTR [rbp-4], 0
        je      .L2
        mov     eax, DWORD PTR [rbp-8]
        jmp     .L3
.L2:
        mov     eax, DWORD PTR [rbp-12]
.L3:
        pop     rbp
        ret
