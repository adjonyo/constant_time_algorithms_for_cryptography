# exercises/platforms/p04_select.c | RISC-V (64-bits) gcc 13.2.0 | -O2 | ex_p04_select_mask
ex_p04_select_mask:
        xor     a1,a1,a2
        negw    a0,a0
        and     a1,a1,a0
        xor     a2,a2,a1
        sext.w  a0,a2
        ret
