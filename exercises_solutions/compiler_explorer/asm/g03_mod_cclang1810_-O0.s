# exercises/compiler_explorer/g03_digits.c | x86-64 clang 18.1.0 | -O0 | ex_g03_mod
ex_g03_mod:
        push    rbp
        mov     rbp, rsp
        mov     dword ptr [rbp - 4], edi
        mov     dword ptr [rbp - 8], esi
        mov     eax, dword ptr [rbp - 4]
        xor     edx, edx
        div     dword ptr [rbp - 8]
        mov     eax, edx
        pop     rbp
        ret

