# exercises/compiler_explorer/g02_sbox.c | x86-64 gcc 13.3 | -O2 -fPIC | ex_g02_round
ex_g02_round:
        xor     esi, edi
        lea     rdx, ex_g02_sbox[rip]
        mov     eax, esi
        and     esi, 15
        shr     al, 4
        and     eax, 15
        movzx   eax, BYTE PTR [rdx+rax]
        sal     eax, 4
        or      al, BYTE PTR [rdx+rsi]
        ret
