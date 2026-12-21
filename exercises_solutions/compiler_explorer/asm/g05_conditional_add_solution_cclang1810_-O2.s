# exercises_solutions/compiler_explorer/g05_abs.c | x86-64 clang 18.1.0 | -O2 | ex_g05_conditional_add
ex_g05_conditional_add:
        xor     eax, eax
        test    edx, edx
        setne   al
        xor     eax, dword ptr [rip + ex_g05_blocker]
        neg     eax
        and     eax, esi
        add     dword ptr [rdi], eax
        ret

