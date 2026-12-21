# exercises/compiler_explorer/g03_digits.c | x86-64 gcc 13.2 | -O0 | ex_g03_otp
ex_g03_otp:
        push    rbp
        mov     rbp, rsp
        mov     DWORD PTR [rbp-4], edi
        mov     ecx, DWORD PTR [rbp-4]
        mov     eax, ecx
        imul    rax, rax, 1125899907
        shr     rax, 32
        shr     eax, 18
        imul    edx, eax, 1000000
        mov     eax, ecx
        sub     eax, edx
        pop     rbp
        ret
