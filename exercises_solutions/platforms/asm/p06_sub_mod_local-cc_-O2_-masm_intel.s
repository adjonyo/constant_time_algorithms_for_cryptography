# exercises/platforms/p06_cond_copy.c | Apple clang 21 (local cc) | -O2 -masm=intel | ex_p06_sub_mod
_ex_p06_sub_mod:
        push rbp
        mov rbp, rsp
        push r15
        push r14
        push r13
        push r12
        push rbx
        mov qword ptr [rbp - 64], rdi
        mov edi, dword ptr [rsi]
        mov ecx, dword ptr [rsi + 4]
        mov eax, dword ptr [rdx]
        mov r8d, dword ptr [rdx + 4]
        sub rdi, rax
        mov rax, rdi
        mov r15, rdi
        mov qword ptr [rbp - 48], rdi
        sar rax, 63
        sub rcx, r8
        add rcx, rax
        mov rax, rcx
        mov qword ptr [rbp - 56], rcx
        sar rax, 63
        mov r8d, dword ptr [rsi + 8]
        mov r9d, dword ptr [rdx + 8]
        sub r8, r9
        add r8, rax
        mov rax, r8
        sar rax, 63
        mov r9d, dword ptr [rsi + 12]
        mov r10d, dword ptr [rdx + 12]
        sub r9, r10
        add r9, rax
        mov rax, r9
        sar rax, 63
        mov r10d, dword ptr [rsi + 16]
        mov r11d, dword ptr [rdx + 16]
        sub r10, r11
        add r10, rax
        mov rax, r10
        sar rax, 63
        mov r11d, dword ptr [rsi + 20]
        mov ebx, dword ptr [rdx + 20]
        sub r11, rbx
        add r11, rax
        mov rax, r11
        sar rax, 63
        mov ebx, dword ptr [rsi + 24]
        mov r14d, dword ptr [rdx + 24]
        sub rbx, r14
        add rbx, rax
        mov rax, rbx
        sar rax, 63
        mov edi, dword ptr [rsi + 28]
        mov edx, dword ptr [rdx + 28]
        sub rdi, rdx
        add rdi, rax
        mov eax, 4294967295
        lea rdx, [rax + 1]
        test r15d, r15d
        cmove rdx, rax
        mov r14d, ecx
        add rdx, r14
        mov r15, rdx
        shr r15, 32
        mov r14d, r8d
        add r14, r15
        add r14, rax
        mov rax, r14
        shr rax, 32
        mov r15d, r9d
        add r15, rax
        mov rax, r15
        shr rax, 32
        mov r12d, r10d
        add r12, rax
        mov rax, r12
        shr rax, 32
        mov r13d, r11d
        add r13, rax
        mov rax, r13
        shr rax, 32
        mov ecx, ebx
        lea rsi, [rcx + rax]
        inc rsi
        mov rcx, rdi
        sar rcx, 63
        add ecx, dword ptr [rbp - 48]
        mov rax, qword ptr [rbp - 64]
        mov dword ptr [rax], ecx
        mov rcx, rsi
        shr rcx, 32
        test rdi, rdi
        cmovns edx, dword ptr [rbp - 56]
        mov dword ptr [rax + 4], edx
        cmovns r14d, r8d
        mov dword ptr [rax + 8], r14d
        cmovns r15d, r9d
        cmovns r12d, r10d
        mov dword ptr [rax + 12], r15d
        mov dword ptr [rax + 16], r12d
        cmovns r13d, r11d
        mov dword ptr [rax + 20], r13d
        cmovns esi, ebx
        mov dword ptr [rax + 24], esi
        mov rdx, rax
        lea eax, [rcx + rdi - 1]
        cmovns eax, edi
        mov dword ptr [rdx + 28], eax
        pop rbx
        pop r12
        pop r13
        pop r14
        pop r15
        pop rbp
        ret
