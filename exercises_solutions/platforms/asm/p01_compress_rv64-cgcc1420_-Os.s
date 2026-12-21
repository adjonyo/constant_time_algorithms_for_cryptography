# exercises/platforms/p01_compress.c | RISC-V (64-bits) gcc 14.2.0 | -Os | ex_p01_compress
ex_p01_compress:
        slli    a0,a0,4
        li      a5,4096
        addiw   a5,a5,-767
        addiw   a0,a0,1664
        divuw   a0,a0,a5
        andi    a0,a0,15
        ret
