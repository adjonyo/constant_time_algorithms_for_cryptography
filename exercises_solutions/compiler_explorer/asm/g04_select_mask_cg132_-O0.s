# exercises/compiler_explorer/g04_select.c | x86-64 gcc 13.2 | -O0 | ex_g04_select_mask
ex_g04_select_mask:
        push    rbp
        mov     rbp, rsp
        mov     DWORD PTR [rbp-20], edi
        mov     DWORD PTR [rbp-24], esi
        mov     DWORD PTR [rbp-28], edx
        mov     eax, DWORD PTR [rbp-20]
        neg     eax
        mov     DWORD PTR [rbp-4], eax
        mov     eax, DWORD PTR [rbp-24]
        xor     eax, DWORD PTR [rbp-28]
        and     eax, DWORD PTR [rbp-4]
        xor     eax, DWORD PTR [rbp-28]
        pop     rbp
        ret
