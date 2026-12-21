# exercises/platforms/p04_select.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m0 -mthumb | ex_p04_reduce_once
ex_p04_reduce_once:
        cmp     r0, r1
        bcc     .L9
        subs    r0, r0, r1
.L9:
        bx      lr
