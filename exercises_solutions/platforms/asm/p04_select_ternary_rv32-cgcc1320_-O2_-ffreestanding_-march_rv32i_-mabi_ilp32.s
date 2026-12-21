# exercises/platforms/p04_select.c | RISC-V (32-bits) gcc 13.2.0 | -O2 -ffreestanding -march=rv32i -mabi=ilp32 | ex_p04_select_ternary
ex_p04_select_ternary:
        beq     a0,zero,.L2
        mv      a2,a1
.L2:
        mv      a0,a2
        ret
