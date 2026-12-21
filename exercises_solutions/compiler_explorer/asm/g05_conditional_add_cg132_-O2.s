# exercises/compiler_explorer/g05_abs.c | x86-64 gcc 13.2 | -O2 | ex_g05_conditional_add
ex_g05_conditional_add:
        test    edx, edx
        je      .L4
        add     DWORD PTR [rdi], esi
.L4:
        ret
