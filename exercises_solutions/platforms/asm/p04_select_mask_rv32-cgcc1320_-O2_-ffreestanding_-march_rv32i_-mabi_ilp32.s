# exercises/platforms/p04_select.c | RISC-V (32-bits) gcc 13.2.0 | -O2 -ffreestanding -march=rv32i -mabi=ilp32 | ex_p04_select_mask
ex_p04_select_mask:
        xor     a1,a1,a2
        neg     a0,a0
        and     a0,a1,a0
        xor     a0,a0,a2
        ret
