# exercises/platforms/p04_select.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m0 -mthumb | ex_p04_select_ternary
ex_p04_select_ternary:
        cmp     r0, #0
        beq     .L2
        movs    r2, r1
.L2:
        movs    r0, r2
        bx      lr
