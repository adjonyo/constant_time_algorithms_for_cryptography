# exercises/platforms/p01_compress.c | ARM64 GCC 13.2.0 | -Os | ex_p01_compress
ex_p01_compress:
        ubfiz   w0, w0, 4, 16
        mov     w1, 3329
        add     w0, w0, 1664
        udiv    w0, w0, w1
        and     w0, w0, 15
        ret
