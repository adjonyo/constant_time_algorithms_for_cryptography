# exercises/platforms/p06_cond_copy.c | x86-64 clang 20.1.0 | -O3 | ex_p06_sub_mod
ex_p06_sub_mod:
        push    r15
        push    r14
        push    rbx
        mov     eax, dword ptr [rsi]
        mov     ebx, dword ptr [rsi + 4]
        mov     ecx, dword ptr [rdx]
        mov     r8d, dword ptr [rdx + 4]
        sub     rax, rcx
        mov     rcx, rax
        sar     rcx, 63
        sub     rbx, r8
        add     rbx, rcx
        mov     r8, rbx
        sar     r8, 63
        mov     ecx, dword ptr [rsi + 8]
        mov     r9d, dword ptr [rdx + 8]
        sub     rcx, r9
        add     rcx, r8
        mov     r9, rcx
        sar     r9, 63
        mov     r8d, dword ptr [rsi + 12]
        mov     r10d, dword ptr [rdx + 12]
        sub     r8, r10
        add     r8, r9
        mov     r10, r8
        sar     r10, 63
        mov     r9d, dword ptr [rsi + 16]
        mov     r11d, dword ptr [rdx + 16]
        sub     r9, r11
        add     r9, r10
        mov     r11, r9
        sar     r11, 63
        mov     r10d, dword ptr [rsi + 20]
        mov     r14d, dword ptr [rdx + 20]
        sub     r10, r14
        add     r10, r11
        mov     r14, r10
        sar     r14, 63
        mov     r11d, dword ptr [rsi + 24]
        mov     r15d, dword ptr [rdx + 24]
        sub     r11, r15
        add     r11, r14
        mov     r14, r11
        sar     r14, 63
        mov     esi, dword ptr [rsi + 28]
        mov     edx, dword ptr [rdx + 28]
        sub     rsi, rdx
        add     rsi, r14
        mov     dword ptr [rdi], eax
        mov     dword ptr [rdi + 4], ebx
        mov     dword ptr [rdi + 8], ecx
        mov     dword ptr [rdi + 12], r8d
        mov     dword ptr [rdi + 16], r9d
        mov     dword ptr [rdi + 20], r10d
        mov     dword ptr [rdi + 24], r11d
        mov     dword ptr [rdi + 28], esi
        js      .LBB3_1
        pop     rbx
        pop     r14
        pop     r15
        ret
.LBB3_1:
        mov     r14d, ebx
        mov     edx, 4294967295
        lea     rbx, [rdx + 1]
        sub     eax, 1
        cmovb   rbx, rdx
        add     rbx, r14
        mov     dword ptr [rdi], eax
        mov     dword ptr [rdi + 4], ebx
        shr     rbx, 32
        mov     eax, ecx
        add     rax, rbx
        add     rax, rdx
        mov     dword ptr [rdi + 8], eax
        shr     rax, 32
        mov     ecx, r8d
        add     rcx, rax
        mov     dword ptr [rdi + 12], ecx
        shr     rcx, 32
        mov     eax, r9d
        add     rax, rcx
        mov     dword ptr [rdi + 16], eax
        shr     rax, 32
        mov     ecx, r10d
        add     rcx, rax
        mov     dword ptr [rdi + 20], ecx
        shr     rcx, 32
        mov     eax, r11d
        add     rax, rcx
        inc     rax
        mov     dword ptr [rdi + 24], eax
        shr     rax, 32
        add     eax, esi
        dec     eax
        mov     dword ptr [rdi + 28], eax
        pop     rbx
        pop     r14
        pop     r15
        ret

