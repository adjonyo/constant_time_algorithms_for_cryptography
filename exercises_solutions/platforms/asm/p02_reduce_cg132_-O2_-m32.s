# exercises/platforms/p02_div64.c | x86-64 gcc 13.2 | -O2 -m32 | ex_p02_reduce
ex_p02_reduce:
        sub     esp, 12
        push    0
        push    8380417
        push    DWORD PTR [esp+28]
        push    DWORD PTR [esp+28]
        call    __umoddi3
        add     esp, 28
        ret
