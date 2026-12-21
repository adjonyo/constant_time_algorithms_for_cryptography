# exercises/compiler_explorer/g04_select.c | x86-64 clang 18.1.0 | -O2 | ex_g04_select_branch
ex_g04_select_branch:
        mov     eax, esi
        test    edi, edi
        cmove   eax, edx
        ret

