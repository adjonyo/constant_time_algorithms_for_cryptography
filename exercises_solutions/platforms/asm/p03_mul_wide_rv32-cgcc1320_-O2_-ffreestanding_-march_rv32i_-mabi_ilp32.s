# exercises/platforms/p03_mul.c | RISC-V (32-bits) gcc 13.2.0 | -O2 -ffreestanding -march=rv32i -mabi=ilp32 | ex_p03_mul_wide
ex_p03_mul_wide:
        addi    sp,sp,-16
        mv      a2,a1
        li      a3,0
        li      a1,0
        sw      ra,12(sp)
        call    __muldi3
        lw      ra,12(sp)
        addi    sp,sp,16
        jr      ra
