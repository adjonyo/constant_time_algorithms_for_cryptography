# exercises/platforms/p04_select.c | ARM64 GCC 13.2.0 | -O2 | ex_p04_select_mask
ex_p04_select_mask:
        eor     w1, w1, w2
        neg     w0, w0
        and     w0, w1, w0
        eor     w0, w0, w2
        ret
