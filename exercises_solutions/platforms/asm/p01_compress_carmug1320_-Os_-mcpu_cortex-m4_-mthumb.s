# exercises/platforms/p01_compress.c | ARM GCC 13.2.0 (unknown-eabi) | -Os -mcpu=cortex-m4 -mthumb | ex_p01_compress
ex_p01_compress:
        lsls    r0, r0, #4
        movw    r3, #3329
        add     r0, r0, #1664
        udiv    r0, r0, r3
        and     r0, r0, #15
        bx      lr
