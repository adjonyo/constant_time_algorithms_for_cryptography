# exercises/platforms/p03_mul.c | RISC-V (32-bits) gcc 13.2.0 | -O2 -ffreestanding -march=rv32i -mabi=ilp32 | ex_p03_mul_low
ex_p03_mul_low:
        addi    sp,sp,-16
        sw      ra,12(sp)
        call    __mulsi3
        lw      ra,12(sp)
        addi    sp,sp,16
        jr      ra
