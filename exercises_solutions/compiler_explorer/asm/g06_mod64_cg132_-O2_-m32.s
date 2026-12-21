# exercises/compiler_explorer/g06_wipe.c | x86-64 gcc 13.2 | -O2 -m32 | ex_g06_mod64
ex_g06_mod64:
        sub     esp, 12
        push    DWORD PTR [esp+28]
        push    DWORD PTR [esp+28]
        push    DWORD PTR [esp+28]
        push    DWORD PTR [esp+28]
        call    __umoddi3
        add     esp, 28
        ret
