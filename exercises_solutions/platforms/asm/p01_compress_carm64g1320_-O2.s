# exercises/platforms/p01_compress.c | ARM64 GCC 13.2.0 | -O2 | ex_p01_compress
ex_p01_compress:
        ubfiz   w0, w0, 4, 16
        mov     w1, 30337
        add     w0, w0, 1664
        movk    w1, 0x3afb, lsl 16
        umull   x1, w0, w1
        lsr     x1, x1, 32
        sub     w0, w0, w1
        add     w0, w1, w0, lsr 1
        ubfx    x0, x0, 11, 4
        ret
