# exercises/compiler_explorer/g06_wipe.c | x86-64 gcc 13.2 | -O0 | ex_g06_derive
ex_g06_derive:
        push    rbp
        mov     rbp, rsp
        sub     rsp, 64
        mov     QWORD PTR [rbp-56], rdi
        mov     QWORD PTR [rbp-64], rsi
        mov     DWORD PTR [rbp-4], 0
        mov     DWORD PTR [rbp-8], 0
        jmp     .L2
.L3:
        mov     edx, DWORD PTR [rbp-8]
        mov     rax, QWORD PTR [rbp-56]
        add     rax, rdx
        movzx   ecx, BYTE PTR [rax]
        mov     edx, DWORD PTR [rbp-8]
        mov     rax, QWORD PTR [rbp-64]
        add     rax, rdx
        movzx   eax, BYTE PTR [rax]
        xor     ecx, eax
        mov     edx, ecx
        mov     eax, DWORD PTR [rbp-8]
        mov     BYTE PTR [rbp-48+rax], dl
        add     DWORD PTR [rbp-8], 1
.L2:
        cmp     DWORD PTR [rbp-8], 31
        jbe     .L3
        mov     DWORD PTR [rbp-12], 0
        jmp     .L4
.L5:
        mov     eax, DWORD PTR [rbp-4]
        rol     eax
        mov     edx, eax
        mov     eax, DWORD PTR [rbp-12]
        movzx   eax, BYTE PTR [rbp-48+rax]
        movzx   eax, al
        xor     eax, edx
        mov     DWORD PTR [rbp-4], eax
        add     DWORD PTR [rbp-12], 1
.L4:
        cmp     DWORD PTR [rbp-12], 31
        jbe     .L5
        lea     rax, [rbp-48]
        mov     edx, 32
        mov     esi, 0
        mov     rdi, rax
        call    memset
        mov     eax, DWORD PTR [rbp-4]
        leave
        ret
