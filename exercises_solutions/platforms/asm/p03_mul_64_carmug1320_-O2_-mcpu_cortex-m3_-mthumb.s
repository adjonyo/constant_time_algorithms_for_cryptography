# exercises/platforms/p03_mul.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m3 -mthumb | ex_p03_mul_64
ex_p03_mul_64:
        mul     r3, r0, r3
        umull   r0, ip, r0, r2
        mla     r1, r2, r1, r3
        add     r1, r1, ip
        bx      lr
