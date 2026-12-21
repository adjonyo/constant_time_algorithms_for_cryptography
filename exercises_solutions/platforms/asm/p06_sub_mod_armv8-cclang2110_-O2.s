# exercises/platforms/p06_cond_copy.c | armv8-a clang 21.1.0 | -O2 | ex_p06_sub_mod
ex_p06_sub_mod:
        ldp     w8, w9, [x1]
        ldp     w10, w11, [x2]
        ldp     w12, w15, [x2, #8]
        ldp     w16, w18, [x2, #16]
        sub     x8, x8, x10
        sub     x9, x9, x11
        mov     w10, #-1
        add     x9, x9, x8, asr #63
        cmp     w8, #0
        ldp     w11, w14, [x1, #8]
        cinc    x13, x10, ne
        add     x13, x13, w9, uxtw
        sub     x11, x11, x12
        sub     x14, x14, x15
        add     x11, x11, x9, asr #63
        lsr     x12, x13, #32
        ldp     w15, w17, [x1, #16]
        add     x12, x12, w11, uxtw
        ldp     w3, w2, [x2, #24]
        add     x10, x12, x10
        add     x12, x14, x11, asr #63
        sub     x15, x15, x16
        lsr     x14, x10, #32
        sub     x17, x17, x18
        add     x15, x15, x12, asr #63
        add     x14, x14, w12, uxtw
        ldp     w18, w1, [x1, #24]
        lsr     x16, x14, #32
        add     x17, x17, x15, asr #63
        add     x16, x16, w15, uxtw
        sub     x18, x18, x3
        sub     x1, x1, x2
        add     x18, x18, x17, asr #63
        lsr     x3, x16, #32
        add     x1, x1, x18, asr #63
        add     x2, x3, w17, uxtw
        asr     x4, x1, #63
        cmp     x1, #0
        lsr     x3, x2, #32
        csel    x9, x13, x9, lt
        add     w8, w4, w8
        add     x3, x3, w18, uxtw
        stp     w8, w9, [x0]
        csel    x9, x10, x11, lt
        csel    x10, x14, x12, lt
        add     x8, x3, #1
        stp     w9, w10, [x0, #8]
        csel    x9, x16, x15, lt
        lsr     x8, x8, #32
        csel    x10, x2, x17, lt
        stp     w9, w10, [x0, #16]
        csinc   x9, x18, x3, ge
        add     w8, w8, w1
        sub     w8, w8, #1
        csel    w8, w8, w1, lt
        stp     w9, w8, [x0, #24]
        ret

