# exercises/platforms/p01_compress.c | RISC-V (32-bits) gcc 13.2.0 | -O2 -ffreestanding -march=rv32i -mabi=ilp32 | ex_p01_compress
ex_p01_compress:
        slli    a0,a0,4
        li      a1,4096
        addi    sp,sp,-16
        addi    a1,a1,-767
        addi    a0,a0,1664
        sw      ra,12(sp)
        call    __udivsi3
        lw      ra,12(sp)
        andi    a0,a0,15
        addi    sp,sp,16
        jr      ra
