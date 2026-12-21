# exercises_solutions/platforms/p06_cond_copy.c | x86-64 clang 18.1.0 | -O2 | ex_p06_sub_mod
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
        mov     r14, r8
        sar     rax, 63
        add     rdi, rax
        sub     rdi, rcx
        mov     rax, rdi
        mov     r15, rdi
        mov     qword ptr [rsp - 16], rdi
        sar     rax, 63
        mov     r8d, dword ptr [rsi + 8]
        mov     ecx, dword ptr [rdx + 8]
        sub     r8, rcx
        add     r8, rax
        mov     rax, r8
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
        mov     edi, dword ptr [rsi + 28]
        mov     ecx, dword ptr [rdx + 28]
        sub     rdi, rcx
        add     rdi, rax
        mov     eax, 4294967295
        lea     r12, [rax + 1]
        mov     rsi, r14
        mov     ecx, esi
        sub     ecx, 1
        mov     edx, r15d
        cmovb   r12, rax
        add     r12, rdx
        mov     rdx, r12
        shr     rdx, 32
        mov     ebp, r8d
        add     rbp, rdx
        add     rbp, rax
        mov     rdx, rbp
        shr     rdx, 32
        mov     eax, r9d
        add     rax, rdx
        mov     rdx, rax
        shr     rdx, 32
        mov     r13d, r10d
        add     r13, rdx
        mov     rdx, r13
        shr     rdx, 32
        mov     r14d, r11d
        add     r14, rdx
        mov     rdx, r14
        shr     rdx, 32
        mov     r15d, ebx
        add     rdx, r15
        inc     rdx
        mov     r15, rdi
        shr     r15, 63
        xor     r15d, dword ptr [rip + ex_p06_blocker]
        neg     r15d
        xor     ecx, esi
        and     ecx, r15d
        xor     ecx, esi
        mov     rsi, qword ptr [rsp - 8]
        mov     dword ptr [rsi], ecx
        mov     rcx, qword ptr [rsp - 16]
        xor     r12d, ecx
        and     r12d, r15d
        xor     r12d, ecx
        mov     dword ptr [rsi + 4], r12d
        xor     ebp, r8d
        and     ebp, r15d
        xor     ebp, r8d
        mov     dword ptr [rsi + 8], ebp
        xor     eax, r9d
        and     eax, r15d
        xor     eax, r9d
        mov     dword ptr [rsi + 12], eax
        xor     r13d, r10d
        and     r13d, r15d
        xor     r13d, r10d
        mov     dword ptr [rsi + 16], r13d
        xor     r14d, r11d
        and     r14d, r15d
        xor     r14d, r11d
        mov     dword ptr [rsi + 20], r14d
        mov     rax, rdx
        xor     edx, ebx
        and     edx, r15d
        xor     edx, ebx
        mov     dword ptr [rsi + 24], edx
        shr     rax, 32
        add     eax, edi
        dec     eax
        xor     eax, edi
        and     eax, r15d
        xor     eax, edi
        mov     dword ptr [rsi + 28], eax
        pop     rbx
        pop     r12
        pop     r13
        pop     r14
        pop     r15
        pop     rbp
        ret

