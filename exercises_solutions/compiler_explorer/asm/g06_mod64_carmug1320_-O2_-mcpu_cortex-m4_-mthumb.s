# exercises/compiler_explorer/g06_wipe.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m4 -mthumb | ex_g06_mod64
ex_g06_mod64:
        push    {r3, lr}
        bl      __aeabi_uldivmod
        mov     r0, r2
        mov     r1, r3
        pop     {r3, pc}
