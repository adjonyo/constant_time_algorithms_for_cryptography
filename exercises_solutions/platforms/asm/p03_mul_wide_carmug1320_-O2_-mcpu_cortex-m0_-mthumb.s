# exercises/platforms/p03_mul.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m0 -mthumb | ex_p03_mul_wide
ex_p03_mul_wide:
        push    {r4, lr}
        movs    r2, r1
        movs    r3, #0
        movs    r1, #0
        bl      __aeabi_lmul
        pop     {r4, pc}
