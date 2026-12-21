# exercises/platforms/p01_compress.c | RISC-V (64-bits) gcc 13.2.0 | -O2 | ex_p01_compress_mul
ex_p01_compress_mul:
        slliw   a0,a0,4
        li      a5,81920
        addiw   a5,a5,-1284
        addiw   a0,a0,1664
        mulw    a0,a0,a5
        srliw   a0,a0,28
        ret
