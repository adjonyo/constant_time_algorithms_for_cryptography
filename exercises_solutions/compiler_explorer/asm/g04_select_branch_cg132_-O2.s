# exercises/compiler_explorer/g04_select.c | x86-64 gcc 13.2 | -O2 | ex_g04_select_branch
ex_g04_select_branch:
        test    edi, edi
        mov     eax, edx
        cmovne  eax, esi
        ret
