# exercises/compiler_explorer/g04_select.c | ARM64 GCC 13.2.0 | -O2 | ex_g04_select_branch
ex_g04_select_branch:
        cmp     w0, 0
        csel    w0, w1, w2, ne
        ret
