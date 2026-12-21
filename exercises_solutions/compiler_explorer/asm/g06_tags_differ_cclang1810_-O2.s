# exercises/compiler_explorer/g06_wipe.c | x86-64 clang 18.1.0 | -O2 | ex_g06_tags_differ
ex_g06_tags_differ:
        movzx   ecx, byte ptr [rdi]
        mov     eax, 1
        cmp     cl, byte ptr [rsi]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 1]
        cmp     cl, byte ptr [rsi + 1]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 2]
        cmp     cl, byte ptr [rsi + 2]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 3]
        cmp     cl, byte ptr [rsi + 3]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 4]
        cmp     cl, byte ptr [rsi + 4]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 5]
        cmp     cl, byte ptr [rsi + 5]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 6]
        cmp     cl, byte ptr [rsi + 6]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 7]
        cmp     cl, byte ptr [rsi + 7]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 8]
        cmp     cl, byte ptr [rsi + 8]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 9]
        cmp     cl, byte ptr [rsi + 9]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 10]
        cmp     cl, byte ptr [rsi + 10]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 11]
        cmp     cl, byte ptr [rsi + 11]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 12]
        cmp     cl, byte ptr [rsi + 12]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 13]
        cmp     cl, byte ptr [rsi + 13]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 14]
        cmp     cl, byte ptr [rsi + 14]
        jne     .LBB2_16
        movzx   ecx, byte ptr [rdi + 15]
        xor     eax, eax
        cmp     cl, byte ptr [rsi + 15]
        setne   al
.LBB2_16:
        ret

