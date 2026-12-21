# exercises/platforms/p07_shift.c | x86-64 gcc 13.2 | -O2 | ex_p07_shift_left_fixed
ex_p07_shift_left_fixed:
        mov     eax, edi
        xor     r8d, r8d
        mov     edi, 1
.L5:
        mov     ecx, r8d
        mov     edx, edi
        mov     r9d, esi
        sal     edx, cl
        mov     ecx, edx
        mov     edx, eax
        sal     edx, cl
        mov     ecx, r8d
        add     r8d, 1
        shr     r9d, cl
        xor     edx, eax
        mov     ecx, r9d
        and     ecx, 1
        neg     ecx
        and     edx, ecx
        xor     eax, edx
        cmp     r8d, 5
        jne     .L5
        ret
