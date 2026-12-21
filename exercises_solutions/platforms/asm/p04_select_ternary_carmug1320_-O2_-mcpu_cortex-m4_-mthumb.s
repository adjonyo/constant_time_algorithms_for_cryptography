# exercises/platforms/p04_select.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m4 -mthumb | ex_p04_select_ternary
ex_p04_select_ternary:
        cmp     r0, #0
        ite     eq
        moveq   r0, r2
        movne   r0, r1
        bx      lr
