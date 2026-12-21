# exercises/platforms/p02_div64.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m0 -mthumb | ex_p02_reduce
ex_p02_reduce:
        push    {r4, lr}
        movs    r3, #0
        ldr     r2, .L3
        bl      __aeabi_uldivmod
        movs    r0, r2
        pop     {r4, pc}
.L3:
        .word   8380417
