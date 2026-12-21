# exercises_solutions/platforms/p06_cond_copy.c | armv8-a clang 21.1.0 | -O3 | ex_p06_sub_mod
ex_p06_sub_mod:
        ldp     w8, w9, [x1]
        ldp     w10, w11, [x2]
        ldp     w12, w15, [x2, #8]
        ldp     w17, w18, [x2, #16]
        sub     x8, x8, x10
        sub     x9, x9, x11
        mov     w10, #-1
        add     x11, x9, x8, asr #63
        cmp     w8, #0
        sub     w5, w8, #1
        ldp     w9, w14, [x1, #8]
        cinc    x13, x10, ne
        add     x13, x13, w11, uxtw
        sub     x9, x9, x12
        sub     x14, x14, x15
        add     x12, x9, x11, asr #63
        lsr     x9, x13, #32
        ldp     w16, w15, [x1, #16]
        add     x14, x14, x12, asr #63
        add     x9, x9, w12, uxtw
        sub     x16, x16, x17
        add     x3, x9, x10
        sub     x9, x15, x18
        add     x16, x16, x14, asr #63
        lsr     x10, x3, #32
        ldp     w15, w18, [x1, #24]
        add     x1, x9, x16, asr #63
        ldp     w17, w9, [x2, #24]
        sub     x15, x15, x17
        add     x17, x10, w14, uxtw
        sub     x9, x18, x9
        add     x10, x15, x1, asr #63
        adrp    x18, ex_p06_blocker
        lsr     x15, x17, #32
        ldr     w18, [x18, :lo12:ex_p06_blocker]
        add     x9, x9, x10, asr #63
        add     x15, x15, w16, uxtw
        lsr     x2, x9, #63
        lsr     x4, x15, #32
        eor     w18, w18, w2
        add     x4, x4, w1, uxtw
        neg     w2, w18
        sub     w18, w18, #1
        and     w8, w8, w18
        and     w5, w5, w2
        and     w11, w11, w18
        lsr     x6, x4, #32
        and     w13, w13, w2
        orr     w8, w5, w8
        orr     w11, w13, w11
        and     w12, w12, w18
        and     w3, w3, w2
        add     x6, x6, w10, uxtw
        stp     w8, w11, [x0]
        and     w14, w14, w18
        and     w17, w17, w2
        orr     w12, w3, w12
        and     w10, w10, w18
        add     x8, x6, #1
        orr     w13, w17, w14
        and     w16, w16, w18
        lsr     x11, x8, #32
        and     w8, w8, w2
        and     w15, w15, w2
        and     w1, w1, w18
        stp     w12, w13, [x0, #8]
        and     w12, w4, w2
        add     w11, w11, w9
        orr     w8, w8, w10
        and     w9, w9, w18
        sub     w11, w11, #1
        orr     w14, w15, w16
        orr     w12, w12, w1
        and     w10, w11, w2
        stp     w14, w12, [x0, #16]
        orr     w9, w10, w9
        stp     w8, w9, [x0, #24]
        ret

