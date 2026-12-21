# exercises_solutions/compiler_explorer/g05_abs.c | x86-64 gcc 13.2 | -O2 | ex_g05_conditional_add
ex_g05_conditional_add:
        mov     eax, edx
        mov     ecx, DWORD PTR ex_g05_blocker[rip]
        neg     eax
        or      eax, edx
        shr     eax, 31
        xor     eax, ecx
        neg     eax
        and     eax, esi
        add     DWORD PTR [rdi], eax
        ret
