# exercises/compiler_explorer/g02_sbox.c | x86-64 gcc 13.2 | -O0 | ex_g02_round
ex_g02_round:
        push    rbp
        mov     rbp, rsp
        mov     edx, edi
        mov     eax, esi
        mov     BYTE PTR [rbp-20], dl
        mov     BYTE PTR [rbp-24], al
        movzx   eax, BYTE PTR [rbp-20]
        xor     al, BYTE PTR [rbp-24]
        mov     BYTE PTR [rbp-1], al
        movzx   eax, BYTE PTR [rbp-1]
        shr     al, 4
        movzx   eax, al
        cdqe
        movzx   eax, BYTE PTR ex_g02_sbox[rax]
        sal     eax, 4
        mov     edx, eax
        movzx   eax, BYTE PTR [rbp-1]
        and     eax, 15
        cdqe
        movzx   eax, BYTE PTR ex_g02_sbox[rax]
        or      eax, edx
        pop     rbp
        ret
