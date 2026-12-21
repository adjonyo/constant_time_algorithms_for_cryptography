# exercises_solutions/compiler_explorer/g05_abs.c | x86-64 gcc 13.2 | -O2 | ex_g05_max
ex_g05_max:
        mov     ecx, edi
        mov     edx, esi
        mov     eax, DWORD PTR ex_g05_blocker[rip]
        xor     edi, esi
        sub     rdx, rcx
        shr     rdx, 63
        xor     eax, edx
        neg     eax
        and     eax, edi
        xor     eax, esi
        ret
