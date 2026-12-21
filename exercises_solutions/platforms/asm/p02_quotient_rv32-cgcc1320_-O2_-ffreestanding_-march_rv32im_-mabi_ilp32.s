# exercises/platforms/p02_div64.c | RISC-V (32-bits) gcc 13.2.0 | -O2 -ffreestanding -march=rv32im -mabi=ilp32 | ex_p02_quotient
ex_p02_quotient:
        addi    sp,sp,-16
        sw      ra,12(sp)
        call    __udivdi3
        lw      ra,12(sp)
        addi    sp,sp,16
        jr      ra
