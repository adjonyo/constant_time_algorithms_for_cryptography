# exercises/compiler_explorer/g03_digits.c | x86-64 gcc 13.2 | -O2 | ex_g03_otp
ex_g03_otp:
        mov     eax, edi
        imul    rax, rax, 1125899907
        shr     rax, 50
        imul    edx, eax, 1000000
        mov     eax, edi
        sub     eax, edx
        ret
