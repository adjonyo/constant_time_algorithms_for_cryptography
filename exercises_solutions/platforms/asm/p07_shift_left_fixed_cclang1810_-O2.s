# exercises/platforms/p07_shift.c | x86-64 clang 18.1.0 | -O2 | ex_p07_shift_left_fixed
ex_p07_shift_left_fixed:
        mov     eax, edi
        mov     ecx, esi
        and     cl, 1
        shl     eax, cl
        mov     ecx, esi
        and     cl, 2
        shl     eax, cl
        mov     ecx, esi
        and     cl, 4
        shl     eax, cl
        mov     ecx, esi
        and     cl, 8
        shl     eax, cl
        and     sil, 16
        mov     ecx, esi
        shl     eax, cl
        ret

