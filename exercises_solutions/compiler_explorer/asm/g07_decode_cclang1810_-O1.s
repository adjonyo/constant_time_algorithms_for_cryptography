# exercises/compiler_explorer/g07_decode.c | x86-64 clang 18.1.0 | -O1 | ex_g07_decode
ex_g07_decode:
        xor     eax, eax
        jmp     .LBB0_1
.LBB0_5:
        inc     rax
        add     rdi, 16
        cmp     rax, 32
        je      .LBB0_6
.LBB0_1:
        xor     ecx, ecx
        jmp     .LBB0_2
.LBB0_4:
        mov     word ptr [rdi + 2*rcx], dx
        inc     rcx
        cmp     rcx, 8
        je      .LBB0_5
.LBB0_2:
        movzx   r8d, byte ptr [rsi + rax]
        xor     edx, edx
        bt      r8d, ecx
        jae     .LBB0_4
        mov     edx, 1665
        jmp     .LBB0_4
.LBB0_6:
        ret

