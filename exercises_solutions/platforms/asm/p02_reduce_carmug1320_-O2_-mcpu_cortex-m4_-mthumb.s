# exercises/platforms/p02_div64.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m4 -mthumb | ex_p02_reduce
ex_p02_reduce:
        push    {r3, lr}
        adr     r3, .L4
        ldrd    r2, [r3]
        bl      __aeabi_uldivmod
        mov     r0, r2
        pop     {r3, pc}
.L4:
        .word   8380417
        .word   0
