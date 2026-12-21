# exercises/platforms/p04_select.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m4 -mthumb | ex_p04_select_mask
ex_p04_select_mask:
        eors    r1, r1, r2
        rsbs    r0, r0, #0
        ands    r0, r0, r1
        eors    r0, r0, r2
        bx      lr
