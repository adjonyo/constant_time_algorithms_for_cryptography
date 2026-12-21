# exercises/platforms/p01_compress.c | x86-64 gcc 13.2 | -Os | ex_p01_compress_mul
ex_p01_compress_mul:
        movzx   eax, di
        sal     eax, 4
        add     eax, 1664
        imul    eax, eax, 80636
        shr     eax, 28
        ret
