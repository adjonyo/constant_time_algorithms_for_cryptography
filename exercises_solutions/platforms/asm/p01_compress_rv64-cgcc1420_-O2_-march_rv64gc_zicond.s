# exercises/platforms/p01_compress.c | RISC-V (64-bits) gcc 14.2.0 | -O2 -march=rv64gc_zicond | ex_p01_compress
ex_p01_compress:
        slli    a0,a0,4
        li      a5,-1652703232
        addiw   a0,a0,1664
        addi    a5,a5,-1215
        mul     a5,a0,a5
        srli    a5,a5,32
        addw    a0,a0,a5
        srai    a0,a0,11
        andi    a0,a0,15
        ret
