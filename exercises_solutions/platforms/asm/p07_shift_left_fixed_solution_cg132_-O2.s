# exercises_solutions/platforms/p07_shift.c | x86-64 gcc 13.2 | -O2 | ex_p07_shift_left_fixed
ex_p07_shift_left_fixed:
        mov     ecx, DWORD PTR ex_p07_blocker[rip]
        mov     eax, edi
        mov     edi, esi
        mov     edx, esi
        and     edi, 1
        xor     edi, ecx
        lea     ecx, [rax+rax]
        xor     ecx, eax
        neg     edi
        and     edi, ecx
        mov     ecx, DWORD PTR ex_p07_blocker[rip]
        xor     edi, eax
        mov     eax, esi
        shr     eax
        and     eax, 1
        xor     eax, ecx
        lea     ecx, [0+rdi*4]
        xor     ecx, edi
        neg     eax
        and     eax, ecx
        mov     ecx, DWORD PTR ex_p07_blocker[rip]
        xor     eax, edi
        mov     edi, esi
        shr     edi, 2
        and     edi, 1
        xor     edi, ecx
        mov     ecx, eax
        sal     ecx, 4
        neg     edi
        xor     ecx, eax
        and     edi, ecx
        mov     ecx, esi
        xor     edi, eax
        shr     ecx, 3
        mov     eax, DWORD PTR ex_p07_blocker[rip]
        mov     esi, DWORD PTR ex_p07_blocker[rip]
        and     ecx, 1
        xor     ecx, eax
        mov     eax, edi
        sal     eax, 8
        neg     ecx
        xor     eax, edi
        and     ecx, eax
        mov     eax, edx
        shr     eax, 4
        xor     ecx, edi
        and     eax, 1
        mov     edx, ecx
        xor     eax, esi
        neg     eax
        sal     edx, 16
        xor     edx, ecx
        and     eax, edx
        xor     eax, ecx
        ret
