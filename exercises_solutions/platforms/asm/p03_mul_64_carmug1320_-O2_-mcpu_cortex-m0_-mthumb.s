# exercises/platforms/p03_mul.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m0 -mthumb | ex_p03_mul_64
ex_p03_mul_64:
        push    {r4, lr}
        bl      __aeabi_lmul
        pop     {r4, pc}
