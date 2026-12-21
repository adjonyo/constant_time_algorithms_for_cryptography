# exercises/platforms/p01_compress.c | RISC-V rv64gc clang 18.1.0 | -O2 | ex_p01_compress
ex_p01_compress:
        slli    a0, a0, 4
        addi    a0, a0, 1664
        lui     a1, 315
        addiw   a1, a1, -72
        mul     a0, a0, a1
        slli    a0, a0, 28
        srli    a0, a0, 60
        ret

