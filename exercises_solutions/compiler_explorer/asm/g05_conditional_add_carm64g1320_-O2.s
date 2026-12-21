# exercises/compiler_explorer/g05_abs.c | ARM64 GCC 13.2.0 | -O2 | ex_g05_conditional_add
ex_g05_conditional_add:
        cbz     w2, .L4
        ldr     w2, [x0]
        add     w1, w2, w1
        str     w1, [x0]
.L4:
        ret
