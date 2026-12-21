# exercises/platforms/p01_compress.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m0 -mthumb | ex_p01_compress_mul
ex_p01_compress_mul:
        movs    r2, #208
        lsls    r2, r2, #3
        mov     ip, r2
        lsls    r3, r0, #4
        add     r3, r3, ip
        lsls    r2, r3, #2
        adds    r2, r2, r3
        lsls    r0, r2, #6
        subs    r0, r0, r2
        lsls    r0, r0, #6
        subs    r0, r0, r3
        lsls    r0, r0, #2
        lsrs    r0, r0, #28
        bx      lr
