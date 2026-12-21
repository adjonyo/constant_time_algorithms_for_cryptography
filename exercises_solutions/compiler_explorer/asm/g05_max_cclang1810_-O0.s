# exercises/compiler_explorer/g05_abs.c | x86-64 clang 18.1.0 | -O0 | ex_g05_max
ex_g05_max:
        push    rbp
        mov     rbp, rsp
        mov     dword ptr [rbp - 4], edi
        mov     dword ptr [rbp - 8], esi
        mov     eax, dword ptr [rbp - 4]
        cmp     eax, dword ptr [rbp - 8]
        jbe     .LBB1_2
        mov     eax, dword ptr [rbp - 4]
        mov     dword ptr [rbp - 12], eax
        jmp     .LBB1_3
.LBB1_2:
        mov     eax, dword ptr [rbp - 8]
        mov     dword ptr [rbp - 12], eax
.LBB1_3:
        mov     eax, dword ptr [rbp - 12]
        pop     rbp
        ret

