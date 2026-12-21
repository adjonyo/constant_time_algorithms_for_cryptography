# exercises/platforms/p04_select.c | ARM64 GCC 13.2.0 | -O2 | ex_p04_reduce_once
ex_p04_reduce_once:
        subs    w1, w0, w1
        csel    w0, w1, w0, cs
        ret
