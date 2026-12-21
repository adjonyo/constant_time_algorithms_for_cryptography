# exercises/platforms/p02_div64.c | x86-64 gcc 13.2 | -O2 -m32 | ex_p02_quotient
ex_p02_quotient:
        sub     esp, 12
        push    DWORD PTR [esp+28]
        push    DWORD PTR [esp+28]
        push    DWORD PTR [esp+28]
        push    DWORD PTR [esp+28]
        call    __udivdi3
        add     esp, 28
        ret
