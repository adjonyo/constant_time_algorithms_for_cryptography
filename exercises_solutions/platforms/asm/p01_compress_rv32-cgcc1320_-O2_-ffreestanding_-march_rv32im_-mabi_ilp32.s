# exercises/platforms/p01_compress.c | RISC-V (32-bits) gcc 13.2.0 | -O2 -ffreestanding -march=rv32im -mabi=ilp32 | ex_p01_compress
ex_p01_compress:
        slli    a0,a0,4
        li      a5,4096
        addi    a5,a5,-767
        addi    a0,a0,1664
        divu    a0,a0,a5
        andi    a0,a0,15
        ret
