# exercises/compiler_explorer/g03_digits.c | x86-64 clang 18.1.0 | -Oz | ex_g03_mod
ex_g03_mod:
        mov     eax, edi
        xor     edx, edx
        div     esi
        mov     eax, edx
        ret

