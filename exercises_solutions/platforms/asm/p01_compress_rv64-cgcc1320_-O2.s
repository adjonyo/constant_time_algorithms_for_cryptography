# exercises/platforms/p01_compress.c | RISC-V (64-bits) gcc 13.2.0 | -O2 | ex_p01_compress
ex_p01_compress:
        slliw   a0,a0,4
        li      a5,4096
        addiw   a5,a5,-767
        addiw   a0,a0,1664
        divuw   a0,a0,a5
        andi    a0,a0,15
        ret
