# exercises_solutions/compiler_explorer/g05_abs.c | x86-64 clang 18.1.0 | -O2 | ex_g05_max
ex_g05_max:
        xor     eax, eax
        cmp     esi, edi
        setb    al
        xor     eax, dword ptr [rip + ex_g05_blocker]
        neg     eax
        xor     edi, esi
        and     eax, edi
        xor     eax, esi
        ret

