# exercises/platforms/p07_shift.c | x86-64 gcc 13.2 | -O2 | ex_p07_shift_left
ex_p07_shift_left:
        mov     eax, edi
        mov     ecx, esi
        sal     eax, cl
        ret
