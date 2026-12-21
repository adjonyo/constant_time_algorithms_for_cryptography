# exercises/platforms/p03_mul.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m4 -mthumb | ex_p03_mul_wide
ex_p03_mul_wide:
        umull   r0, r1, r0, r1
        bx      lr
