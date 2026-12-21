# exercises/compiler_explorer/g05_abs.c | x86-64 gcc 13.2 | -O0 | ex_g05_conditional_add
ex_g05_conditional_add:
        push    rbp
        mov     rbp, rsp
        mov     QWORD PTR [rbp-8], rdi
        mov     DWORD PTR [rbp-12], esi
        mov     DWORD PTR [rbp-16], edx
        cmp     DWORD PTR [rbp-16], 0
        je      .L7
        mov     rax, QWORD PTR [rbp-8]
        mov     edx, DWORD PTR [rax]
        mov     eax, DWORD PTR [rbp-12]
        add     edx, eax
        mov     rax, QWORD PTR [rbp-8]
        mov     DWORD PTR [rax], edx
.L7:
        nop
        pop     rbp
        ret
