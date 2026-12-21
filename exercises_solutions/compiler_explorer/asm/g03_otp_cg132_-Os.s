# exercises/compiler_explorer/g03_digits.c | x86-64 gcc 13.2 | -Os | ex_g03_otp
ex_g03_otp:
        mov     eax, edi
        mov     ecx, 1000000
        xor     edx, edx
        div     ecx
        mov     eax, edx
        ret
