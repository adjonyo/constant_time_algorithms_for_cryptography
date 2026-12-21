# exercises/compiler_explorer/g02_sbox.c | x86-64 gcc 13.2 | -O1 | ex_g02_round_scan
ex_g02_round_scan:
        xor     esi, edi
        mov     r8d, esi
        shr     r8b, 4
        movzx   r8d, r8b
        mov     ecx, 0
        mov     edi, 0
        mov     eax, 0
        and     esi, 15
.L3:
        mov     edx, r8d
        xor     edx, ecx
        sub     edx, 1
        shr     edx, 24
        and     dl, BYTE PTR ex_g02_sbox[rcx]
        or      eax, edx
        mov     edx, esi
        xor     edx, ecx
        sub     edx, 1
        shr     edx, 24
        and     dl, BYTE PTR ex_g02_sbox[rcx]
        or      edi, edx
        add     rcx, 1
        cmp     rcx, 16
        jne     .L3
        sal     eax, 4
        or      eax, edi
        ret
