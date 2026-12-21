# exercises/compiler_explorer/g05_abs.c | ARM64 GCC 13.2.0 | -O2 | ex_g05_abs
ex_g05_abs:
        cmp     w0, 0
        csneg   w0, w0, w0, ge
        ret
