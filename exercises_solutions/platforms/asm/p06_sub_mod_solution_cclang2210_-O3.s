# exercises_solutions/platforms/p06_cond_copy.c | x86-64 clang 22.1.0 | -O3 | ex_p06_sub_mod
ex_p06_sub_mod:
        push    rbp
        push    r15
        push    r14
        push    r13
        push    r12
        push    rbx
        mov     qword ptr [rsp - 8], rdi
        mov     r8d, dword ptr [rsi]
        mov     edi, dword ptr [rsi + 4]
        mov     eax, dword ptr [rdx]
        mov     ecx, dword ptr [rdx + 4]
        sub     r8, rax
        mov     rax, r8
        mov     qword ptr [rsp - 24], r8
        sar     rax, 63
        sub     rdi, rcx
        add     rdi, rax
        mov     rax, rdi
        mov     qword ptr [rsp - 16], rdi
        sar     rax, 63
        mov     ebp, dword ptr [rsi + 8]
        mov     ecx, dword ptr [rdx + 8]
        sub     rbp, rcx
        add     rbp, rax
        mov     rax, rbp
        sar     rax, 63
        mov     r9d, dword ptr [rsi + 12]
        mov     ecx, dword ptr [rdx + 12]
        sub     r9, rcx
        add     r9, rax
        mov     rax, r9
        sar     rax, 63
        mov     r10d, dword ptr [rsi + 16]
        mov     ecx, dword ptr [rdx + 16]
        sub     r10, rcx
        add     r10, rax
        mov     rax, r10
        sar     rax, 63
        mov     r11d, dword ptr [rsi + 20]
        mov     ecx, dword ptr [rdx + 20]
        sub     r11, rcx
        add     r11, rax
        mov     rax, r11
        sar     rax, 63
        mov     ebx, dword ptr [rsi + 24]
        mov     ecx, dword ptr [rdx + 24]
        sub     rbx, rcx
        add     rbx, rax
        mov     rax, rbx
        sar     rax, 63
        mov     esi, dword ptr [rsi + 28]
        mov     ecx, dword ptr [rdx + 28]
        sub     rsi, rcx
        add     rsi, rax
        mov     ecx, 4294967295
        lea     r12, [rcx + 1]
        mov     edx, r8d
        sub     edx, 1
        mov     eax, edi
        cmovb   r12, rcx
        add     r12, rax
        mov     rdi, r12
        shr     rdi, 32
        mov     eax, ebp
        add     rax, rdi
        add     rax, rcx
        mov     rdi, rax
        shr     rdi, 32
        mov     ecx, r9d
        add     rcx, rdi
        mov     rdi, rcx
        shr     rdi, 32
        mov     r13d, r10d
        add     r13, rdi
        mov     rdi, r13
        shr     rdi, 32
        mov     r14d, r11d
        add     r14, rdi
        mov     rdi, r14
        shr     rdi, 32
        mov     r15d, ebx
        add     r15, rdi
        inc     r15
        mov     rdi, r15
        shr     rdi, 32
        lea     r8d, [rdi + rsi]
        dec     r8d
        mov     dword ptr [rsp - 28], esi
        shr     rsi, 63
        xor     esi, dword ptr [rip + ex_p06_blocker]
        neg     esi
        mov     rdi, qword ptr [rsp - 24]
        xor     edx, edi
        and     edx, esi
        xor     edx, edi
        mov     rdi, qword ptr [rsp - 8]
        mov     dword ptr [rdi], edx
        mov     rdx, qword ptr [rsp - 16]
        xor     r12d, edx
        and     r12d, esi
        xor     r12d, edx
        mov     dword ptr [rdi + 4], r12d
        xor     eax, ebp
        and     eax, esi
        xor     eax, ebp
        mov     dword ptr [rdi + 8], eax
        xor     ecx, r9d
        and     ecx, esi
        xor     ecx, r9d
        mov     dword ptr [rdi + 12], ecx
        xor     r13d, r10d
        and     r13d, esi
        xor     r13d, r10d
        mov     dword ptr [rdi + 16], r13d
        xor     r14d, r11d
        and     r14d, esi
        xor     r14d, r11d
        mov     dword ptr [rdi + 20], r14d
        xor     r15d, ebx
        and     r15d, esi
        xor     r15d, ebx
        mov     dword ptr [rdi + 24], r15d
        mov     eax, dword ptr [rsp - 28]
        xor     r8d, eax
        and     r8d, esi
        xor     r8d, eax
        mov     dword ptr [rdi + 28], r8d
        pop     rbx
        pop     r12
        pop     r13
        pop     r14
        pop     r15
        pop     rbp
        ret

