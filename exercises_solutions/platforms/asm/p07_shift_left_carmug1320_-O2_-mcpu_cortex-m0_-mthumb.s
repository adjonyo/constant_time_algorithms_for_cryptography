# exercises/platforms/p07_shift.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m0 -mthumb | ex_p07_shift_left
ex_p07_shift_left:
        movs    r3, #31
        ands    r3, r1
        lsls    r0, r0, r3
        bx      lr
