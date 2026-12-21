# exercises/platforms/p01_compress.c | ARM64 GCC 13.2.0 | -Os | ex_p01_compress_mul
ex_p01_compress_mul:
        ubfiz   w0, w0, 4, 16
        mov     w1, 15100
        add     w0, w0, 1664
        movk    w1, 0x1, lsl 16
        mul     w0, w0, w1
        lsr     w0, w0, 28
        ret
