# exercises/platforms/p01_compress.c | RISC-V (32-bits) gcc 13.2.0 | -O2 -ffreestanding -march=rv32i -mabi=ilp32 | ex_p01_compress_mul
ex_p01_compress_mul:
        slli    a5,a0,4
        addi    a5,a5,1664
        slli    a4,a5,2
        add     a4,a4,a5
        slli    a0,a4,6
        sub     a0,a0,a4
        slli    a0,a0,6
        sub     a0,a0,a5
        slli    a0,a0,2
        srli    a0,a0,28
        ret
