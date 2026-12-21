# exercises_solutions/compiler_explorer/g05_abs.c | ARM64 GCC 13.2.0 | -O2 | ex_g05_conditional_add
ex_g05_conditional_add:
        adrp    x4, .LANCHOR0
        neg     w3, w2
        orr     w3, w3, w2
        ldr     w2, [x0]
        ldr     w4, [x4, #:lo12:.LANCHOR0]
        eor     w3, w4, w3, lsr 31
        neg     w3, w3
        and     w3, w3, w1
        add     w2, w2, w3
        str     w2, [x0]
        ret
        .set    .LANCHOR0,. + 0
