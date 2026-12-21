# exercises/compiler_explorer/g07_decode.c | x86-64 clang 18.1.0 | -O2 -fno-vectorize | ex_g07_decode_barrier
ex_g07_decode_barrier:
        add     rdi, 14
        xor     eax, eax
.LBB1_1:
        movzx   ecx, byte ptr [rsi + rax]
        and     ecx, 1
        xor     ecx, dword ptr [rip + ex_g07_blocker]
        imul    ecx, ecx, 134152192
        shr     ecx, 16
        and     ecx, 1665
        mov     word ptr [rdi - 14], cx
        movzx   ecx, byte ptr [rsi + rax]
        shr     ecx
        and     ecx, 1
        xor     ecx, dword ptr [rip + ex_g07_blocker]
        imul    ecx, ecx, 134152192
        shr     ecx, 16
        and     ecx, 1665
        mov     word ptr [rdi - 12], cx
        movzx   ecx, byte ptr [rsi + rax]
        shr     ecx, 2
        and     ecx, 1
        xor     ecx, dword ptr [rip + ex_g07_blocker]
        imul    ecx, ecx, 134152192
        shr     ecx, 16
        and     ecx, 1665
        mov     word ptr [rdi - 10], cx
        movzx   ecx, byte ptr [rsi + rax]
        shr     ecx, 3
        and     ecx, 1
        xor     ecx, dword ptr [rip + ex_g07_blocker]
        imul    ecx, ecx, 134152192
        shr     ecx, 16
        and     ecx, 1665
        mov     word ptr [rdi - 8], cx
        movzx   ecx, byte ptr [rsi + rax]
        shr     ecx, 4
        and     ecx, 1
        xor     ecx, dword ptr [rip + ex_g07_blocker]
        imul    ecx, ecx, 134152192
        shr     ecx, 16
        and     ecx, 1665
        mov     word ptr [rdi - 6], cx
        movzx   ecx, byte ptr [rsi + rax]
        shr     ecx, 5
        and     ecx, 1
        xor     ecx, dword ptr [rip + ex_g07_blocker]
        imul    ecx, ecx, 134152192
        shr     ecx, 16
        and     ecx, 1665
        mov     word ptr [rdi - 4], cx
        movzx   ecx, byte ptr [rsi + rax]
        shr     ecx, 6
        and     ecx, 1
        xor     ecx, dword ptr [rip + ex_g07_blocker]
        imul    ecx, ecx, 134152192
        shr     ecx, 16
        and     ecx, 1665
        mov     word ptr [rdi - 2], cx
        movzx   ecx, byte ptr [rsi + rax]
        shr     ecx, 7
        xor     ecx, dword ptr [rip + ex_g07_blocker]
        imul    ecx, ecx, 134152192
        shr     ecx, 16
        and     ecx, 1665
        mov     word ptr [rdi], cx
        inc     rax
        add     rdi, 16
        cmp     rax, 32
        jne     .LBB1_1
        ret

