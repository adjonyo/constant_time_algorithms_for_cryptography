# exercises/compiler_explorer/g03_digits.c | x86-64 clang 18.1.0 | -O0 | ex_g03_otp
ex_g03_otp:
        push    rbp
        mov     rbp, rsp
        mov     dword ptr [rbp - 4], edi
        mov     eax, dword ptr [rbp - 4]
        mov     ecx, 1000000
        xor     edx, edx
        div     ecx
        mov     eax, edx
        pop     rbp
        ret

