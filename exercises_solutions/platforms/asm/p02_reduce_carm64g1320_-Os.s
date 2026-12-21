# exercises/platforms/p02_div64.c | ARM64 GCC 13.2.0 | -Os | ex_p02_reduce
ex_p02_reduce:
        mov     x1, 57345
        movk    x1, 0x7f, lsl 16
        udiv    x2, x0, x1
        msub    w0, w2, w1, w0
        ret
