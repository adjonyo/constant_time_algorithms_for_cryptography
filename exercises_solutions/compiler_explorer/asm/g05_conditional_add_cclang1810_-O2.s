# exercises/compiler_explorer/g05_abs.c | x86-64 clang 18.1.0 | -O2 | ex_g05_conditional_add
ex_g05_conditional_add:
        test    edx, edx
        je      .LBB2_2
        add     dword ptr [rdi], esi
.LBB2_2:
        ret

