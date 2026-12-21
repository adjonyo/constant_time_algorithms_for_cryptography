# exercises/platforms/p07_shift.c | x86-64 gcc 13.2 | -O2 | ex_p07_rotate_left
ex_p07_rotate_left:
        mov     eax, edi
        mov     ecx, esi
        rol     eax, cl
        ret
