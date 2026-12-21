# exercises/compiler_explorer/g04_select.c | ARM64 GCC 13.2.0 | -O2 | ex_g04_select_multiply
ex_g04_select_multiply:
        mov     w3, 1
        sub     w3, w3, w0
        mul     w0, w0, w1
        madd    w0, w3, w2, w0
        ret
