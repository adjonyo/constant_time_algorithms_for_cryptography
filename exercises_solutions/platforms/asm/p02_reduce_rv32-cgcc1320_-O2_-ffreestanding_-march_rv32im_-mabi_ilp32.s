# exercises/platforms/p02_div64.c | RISC-V (32-bits) gcc 13.2.0 | -O2 -ffreestanding -march=rv32im -mabi=ilp32 | ex_p02_reduce
ex_p02_reduce:
        li      a2,8380416
        addi    sp,sp,-16
        addi    a2,a2,1
        li      a3,0
        sw      ra,12(sp)
        call    __umoddi3
        lw      ra,12(sp)
        addi    sp,sp,16
        jr      ra
