# exercises_solutions/platforms/p07_shift.c | x86-64 clang 18.1.0 | -O2 | ex_p07_shift_left_fixed
ex_p07_shift_left_fixed:
        mov     eax, esi
        and     eax, 1
        xor     eax, dword ptr [rip + ex_p07_blocker]
        neg     eax
        lea     ecx, [rdi + rdi]
        xor     ecx, edi
        and     ecx, eax
        xor     ecx, edi
        mov     eax, esi
        shr     eax
        and     eax, 1
        xor     eax, dword ptr [rip + ex_p07_blocker]
        neg     eax
        lea     edx, [4*rcx]
        xor     edx, ecx
        and     edx, eax
        xor     edx, ecx
        mov     eax, esi
        shr     eax, 2
        and     eax, 1
        xor     eax, dword ptr [rip + ex_p07_blocker]
        neg     eax
        mov     ecx, edx
        shl     ecx, 4
        xor     ecx, edx
        and     ecx, eax
        xor     ecx, edx
        mov     eax, esi
        shr     eax, 3
        and     eax, 1
        xor     eax, dword ptr [rip + ex_p07_blocker]
        neg     eax
        mov     edx, ecx
        shl     edx, 8
        xor     edx, ecx
        and     edx, eax
        shr     esi, 4
        and     esi, 1
        xor     esi, dword ptr [rip + ex_p07_blocker]
        xor     edx, ecx
        neg     esi
        mov     eax, edx
        shl     eax, 16
        xor     eax, edx
        and     eax, esi
        xor     eax, edx
        ret

