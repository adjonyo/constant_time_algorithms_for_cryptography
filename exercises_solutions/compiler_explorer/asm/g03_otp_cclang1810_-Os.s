# exercises/compiler_explorer/g03_digits.c | x86-64 clang 18.1.0 | -Os | ex_g03_otp
ex_g03_otp:
        mov     eax, edi
        mov     ecx, edi
        imul    rcx, rcx, 1125899907
        shr     rcx, 50
        imul    ecx, ecx, 1000000
        sub     eax, ecx
        ret

