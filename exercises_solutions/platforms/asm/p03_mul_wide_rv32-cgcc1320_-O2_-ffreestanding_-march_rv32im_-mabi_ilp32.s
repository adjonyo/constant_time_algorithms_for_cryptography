# exercises/platforms/p03_mul.c | RISC-V (32-bits) gcc 13.2.0 | -O2 -ffreestanding -march=rv32im -mabi=ilp32 | ex_p03_mul_wide
ex_p03_mul_wide:
        mv      a5,a1
        mulhu   a1,a0,a1
        mul     a0,a0,a5
        ret
