# exercises_solutions/platforms/p06_cond_copy.c | Apple clang 21 (local cc) | -O3 -masm=intel | ex_p06_sub_mod
_ex_p06_sub_mod:
        push rbp
        mov rbp, rsp
        push r15
        push r14
        push r13
        push r12
        push rbx
        mov qword ptr [rbp - 64], rdi
        mov r8d, dword ptr [rsi]
        mov edi, dword ptr [rsi + 4]
        mov eax, dword ptr [rdx]
        mov ecx, dword ptr [rdx + 4]
        sub r8, rax
        mov rax, r8
        mov r14, r8
        sar rax, 63
        sub rdi, rcx
        add rdi, rax
        mov rax, rdi
        mov r15, rdi
        mov qword ptr [rbp - 56], rdi
        sar rax, 63
        mov edi, dword ptr [rsi + 8]
        mov ecx, dword ptr [rdx + 8]
        sub rdi, rcx
        add rdi, rax
        mov rax, rdi
        mov r13, rdi
        mov qword ptr [rbp - 48], rdi
        sar rax, 63
        mov r9d, dword ptr [rsi + 12]
        mov ecx, dword ptr [rdx + 12]
        sub r9, rcx
        add r9, rax
        mov rax, r9
        sar rax, 63
        mov r10d, dword ptr [rsi + 16]
        mov ecx, dword ptr [rdx + 16]
        sub r10, rcx
        add r10, rax
        mov rax, r10
        sar rax, 63
        mov r11d, dword ptr [rsi + 20]
        mov ecx, dword ptr [rdx + 20]
        sub r11, rcx
        add r11, rax
        mov rax, r11
        sar rax, 63
        mov ebx, dword ptr [rsi + 24]
        mov ecx, dword ptr [rdx + 24]
        sub rbx, rcx
        add rbx, rax
        mov rax, rbx
        sar rax, 63
        mov r8d, dword ptr [rsi + 28]
        mov ecx, dword ptr [rdx + 28]
        sub r8, rcx
        add r8, rax
        mov ecx, 4294967295
        lea r12, [rcx + 1]
        mov rdi, r14
        mov edx, edi
        sub edx, 1
        mov eax, r15d
        cmovb r12, rcx
        add r12, rax
        mov rsi, r12
        shr rsi, 32
        mov eax, r13d
        add rax, rsi
        add rax, rcx
        mov rsi, rax
        shr rsi, 32
        mov ecx, r9d
        add rcx, rsi
        mov rsi, rcx
        shr rsi, 32
        mov r13d, r10d
        add r13, rsi
        mov rsi, r13
        shr rsi, 32
        mov r15d, r11d
        add r15, rsi
        mov rsi, r15
        shr rsi, 32
        mov r14d, ebx
        add rsi, r14
        inc rsi
        mov r14, r8
        shr r14, 63
        xor r14d, dword ptr [rip + _ex_p06_blocker]
        neg r14d
        xor edx, edi
        and edx, r14d
        xor edx, edi
        mov rdi, qword ptr [rbp - 64]
        mov dword ptr [rdi], edx
        mov rdx, qword ptr [rbp - 56]
        xor r12d, edx
        and r12d, r14d
        xor r12d, edx
        mov rdx, rdi
        mov dword ptr [rdi + 4], r12d
        mov rdi, qword ptr [rbp - 48]
        xor eax, edi
        and eax, r14d
        xor eax, edi
        mov dword ptr [rdx + 8], eax
        xor ecx, r9d
        and ecx, r14d
        xor ecx, r9d
        mov dword ptr [rdx + 12], ecx
        xor r13d, r10d
        and r13d, r14d
        xor r13d, r10d
        mov dword ptr [rdx + 16], r13d
        xor r15d, r11d
        and r15d, r14d
        xor r15d, r11d
        mov dword ptr [rdx + 20], r15d
        mov rax, rsi
        xor esi, ebx
        and esi, r14d
        xor esi, ebx
        mov dword ptr [rdx + 24], esi
        shr rax, 32
        add eax, r8d
        dec eax
        xor eax, r8d
        and eax, r14d
        xor eax, r8d
        mov dword ptr [rdx + 28], eax
        pop rbx
        pop r12
        pop r13
        pop r14
        pop r15
        pop rbp
        ret
