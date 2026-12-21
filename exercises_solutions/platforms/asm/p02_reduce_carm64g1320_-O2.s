# exercises/platforms/p02_div64.c | ARM64 GCC 13.2.0 | -O2 | ex_p02_reduce
ex_p02_reduce:
        mov     x1, 33889
        movk    x1, 0x6014, lsl 16
        movk    x1, 0x1c0, lsl 32
        movk    x1, 0x2008, lsl 48
        umulh   x1, x0, x1
        lsr     x1, x1, 20
        lsl     x2, x1, 10
        sub     x2, x2, x1
        add     x1, x1, x2, lsl 13
        sub     w0, w0, w1
        ret
