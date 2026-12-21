# exercises/compiler_explorer/g04_select.c | ARM64 GCC 13.2.0 | -O2 | ex_g04_less_than
ex_g04_less_than:
        cmp     w0, w1
        cset    w0, cc
        ret
