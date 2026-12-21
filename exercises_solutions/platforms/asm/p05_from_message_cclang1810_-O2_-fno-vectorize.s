# exercises/platforms/p05_decode.c | x86-64 clang 18.1.0 | -O2 -fno-vectorize | ex_p05_from_message
ex_p05_from_message:
        add     rdi, 14
        xor     eax, eax
        jmp     .LBB0_1
.LBB0_17:
        mov     word ptr [rdi], cx
        inc     rax
        add     rdi, 16
        cmp     rax, 32
        je      .LBB0_18
.LBB0_1:
        test    byte ptr [rsi + rax], 1
        mov     ecx, 0
        je      .LBB0_3
        mov     ecx, 1665
.LBB0_3:
        mov     word ptr [rdi - 14], cx
        test    byte ptr [rsi + rax], 2
        mov     ecx, 0
        je      .LBB0_5
        mov     ecx, 1665
.LBB0_5:
        mov     word ptr [rdi - 12], cx
        test    byte ptr [rsi + rax], 4
        mov     ecx, 0
        je      .LBB0_7
        mov     ecx, 1665
.LBB0_7:
        mov     word ptr [rdi - 10], cx
        test    byte ptr [rsi + rax], 8
        mov     ecx, 0
        je      .LBB0_9
        mov     ecx, 1665
.LBB0_9:
        mov     word ptr [rdi - 8], cx
        test    byte ptr [rsi + rax], 16
        mov     ecx, 0
        je      .LBB0_11
        mov     ecx, 1665
.LBB0_11:
        mov     word ptr [rdi - 6], cx
        test    byte ptr [rsi + rax], 32
        mov     ecx, 0
        je      .LBB0_13
        mov     ecx, 1665
.LBB0_13:
        mov     word ptr [rdi - 4], cx
        test    byte ptr [rsi + rax], 64
        mov     ecx, 0
        je      .LBB0_15
        mov     ecx, 1665
.LBB0_15:
        mov     word ptr [rdi - 2], cx
        cmp     byte ptr [rsi + rax], 0
        mov     ecx, 0
        jns     .LBB0_17
        mov     ecx, 1665
        jmp     .LBB0_17
.LBB0_18:
        ret

