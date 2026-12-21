# exercises/platforms/p01_compress.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m3 -mthumb | ex_p01_compress
ex_p01_compress:
        ldr     r2, .L3
        lsls    r3, r0, #4
        add     r3, r3, #1664
        umull   r2, r0, r2, r3
        subs    r3, r3, r0
        add     r0, r0, r3, lsr #1
        ubfx    r0, r0, #11, #4
        bx      lr
.L3:
        .word   989558401
