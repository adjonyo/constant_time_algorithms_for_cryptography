# exercises/platforms/p03_mul.c | ARM64 GCC 13.2.0 | -O2 | ex_p03_mul_wide
ex_p03_mul_wide:
        umull   x0, w0, w1
        ret
