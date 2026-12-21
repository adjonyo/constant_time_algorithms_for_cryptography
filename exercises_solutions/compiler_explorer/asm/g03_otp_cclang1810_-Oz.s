# exercises/compiler_explorer/g03_digits.c | x86-64 clang 18.1.0 | -Oz | ex_g03_otp
ex_g03_otp:
        mov     eax, edi
        mov     ecx, 1000000
        xor     edx, edx
        div     ecx
        mov     eax, edx
        ret

