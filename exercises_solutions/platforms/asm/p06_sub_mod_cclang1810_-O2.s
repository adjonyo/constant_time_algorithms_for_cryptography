# exercises/platforms/p06_cond_copy.c | x86-64 clang 18.1.0 | -O2 | ex_p06_sub_mod
ex_p06_sub_mod:
        push    rbp
        push    r15
        push    r14
        push    r13
        push    r12
        push    rbx
        mov     ecx, dword ptr [rsi]
        mov     eax, dword ptr [rsi + 4]
        mov     r8d, dword ptr [rdx]
        mov     r9d, dword ptr [rdx + 4]
        sub     rcx, r8
        mov     r8, rcx
        mov     qword ptr [rsp - 8], rcx
        sar     r8, 63
        add     rax, r8
        sub     rax, r9
        mov     r9, rax
        sar     r9, 63
        mov     r8d, dword ptr [rsi + 8]
        mov     r10d, dword ptr [rdx + 8]
        sub     r8, r10
        add     r8, r9
        mov     r10, r8
        sar     r10, 63
        mov     r9d, dword ptr [rsi + 12]
        mov     r11d, dword ptr [rdx + 12]
        sub     r9, r11
        add     r9, r10
        mov     r11, r9
        sar     r11, 63
        mov     r10d, dword ptr [rsi + 16]
        mov     ebx, dword ptr [rdx + 16]
        sub     r10, rbx
        add     r10, r11
        mov     rbx, r10
        sar     rbx, 63
        mov     r11d, dword ptr [rsi + 20]
        mov     r14d, dword ptr [rdx + 20]
        sub     r11, r14
        add     r11, rbx
        mov     r14, r11
        sar     r14, 63
        mov     ebx, dword ptr [rsi + 24]
        mov     r15d, dword ptr [rdx + 24]
        sub     rbx, r15
        add     rbx, r14
        mov     r14, rbx
        sar     r14, 63
        mov     esi, dword ptr [rsi + 28]
        mov     edx, dword ptr [rdx + 28]
        sub     rsi, rdx
        add     rsi, r14
        mov     r15d, 4294967295
        lea     rdx, [r15 + 1]
        test    ecx, ecx
        cmove   rdx, r15
        mov     r14d, eax
        add     rdx, r14
        mov     r12, rdx
        shr     r12, 32
        mov     r14d, r8d
        add     r14, r12
        add     r14, r15
        mov     r12, r14
        shr     r12, 32
        mov     r15d, r9d
        add     r15, r12
        mov     r13, r15
        shr     r13, 32
        mov     r12d, r10d
        add     r12, r13
        mov     rbp, r12
        shr     rbp, 32
        mov     r13d, r11d
        add     r13, rbp
        mov     rbp, r13
        shr     rbp, 32
        mov     ecx, ebx
        add     rbp, rcx
        inc     rbp
        mov     rcx, rsi
        sar     rcx, 63
        add     ecx, dword ptr [rsp - 8]
        mov     dword ptr [rdi], ecx
        mov     rcx, rbp
        shr     rcx, 32
        test    rsi, rsi
        cmovns  edx, eax
        mov     dword ptr [rdi + 4], edx
        cmovns  r14d, r8d
        mov     dword ptr [rdi + 8], r14d
        cmovns  r15d, r9d
        cmovns  r12d, r10d
        mov     dword ptr [rdi + 12], r15d
        mov     dword ptr [rdi + 16], r12d
        cmovns  r13d, r11d
        mov     dword ptr [rdi + 20], r13d
        cmovns  ebp, ebx
        mov     dword ptr [rdi + 24], ebp
        lea     eax, [rcx + rsi - 1]
        cmovns  eax, esi
        mov     dword ptr [rdi + 28], eax
        pop     rbx
        pop     r12
        pop     r13
        pop     r14
        pop     r15
        pop     rbp
        ret

