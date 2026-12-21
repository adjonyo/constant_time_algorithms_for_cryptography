# exercises/compiler_explorer/g05_abs.c | x86-64 clang 18.1.0 | -O0 | ex_g05_abs
ex_g05_abs:
        push    rbp
        mov     rbp, rsp
        mov     dword ptr [rbp - 4], edi
        cmp     dword ptr [rbp - 4], 0
        jge     .LBB0_2
        xor     eax, eax
        sub     eax, dword ptr [rbp - 4]
        mov     dword ptr [rbp - 8], eax
        jmp     .LBB0_3
.LBB0_2:
        mov     eax, dword ptr [rbp - 4]
        mov     dword ptr [rbp - 8], eax
.LBB0_3:
        mov     eax, dword ptr [rbp - 8]
        pop     rbp
        ret

