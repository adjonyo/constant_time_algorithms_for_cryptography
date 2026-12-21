# exercises/platforms/p04_select.c | x86-64 gcc 13.2 | -O0 | ex_p04_reduce_once
ex_p04_reduce_once:
        push    rbp
        mov     rbp, rsp
        mov     DWORD PTR [rbp-4], edi
        mov     DWORD PTR [rbp-8], esi
        mov     eax, DWORD PTR [rbp-4]
        cmp     eax, DWORD PTR [rbp-8]
        jb      .L8
        mov     eax, DWORD PTR [rbp-8]
        sub     DWORD PTR [rbp-4], eax
.L8:
        mov     eax, DWORD PTR [rbp-4]
        pop     rbp
        ret
