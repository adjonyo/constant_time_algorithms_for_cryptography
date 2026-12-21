# exercises/compiler_explorer/g02_sbox.c | x86-64 gcc 13.3 | -O2 | ex_g02_round
ex_g02_round:
        xor     esi, edi
        mov     eax, esi
        and     esi, 15
        shr     al, 4
        and     eax, 15
        movzx   eax, BYTE PTR ex_g02_sbox[rax]
        sal     eax, 4
        or      al, BYTE PTR ex_g02_sbox[rsi]
        ret
