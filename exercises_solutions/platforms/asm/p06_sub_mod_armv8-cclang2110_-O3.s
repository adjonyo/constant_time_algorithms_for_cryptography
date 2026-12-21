# exercises/platforms/p06_cond_copy.c | armv8-a clang 21.1.0 | -O3 | ex_p06_sub_mod
ex_p06_sub_mod:
        ldp     w8, w9, [x1]
        ldp     w10, w11, [x2]
        ldp     w13, w14, [x2, #8]
        ldp     w17, w18, [x2, #24]
        sub     x9, x9, x11
        sub     x8, x8, x10
        ldp     w12, w11, [x1, #8]
        add     x9, x9, x8, asr #63
        sub     x10, x12, x13
        sub     x11, x11, x14
        add     x10, x10, x9, asr #63
        ldp     w13, w15, [x2, #16]
        ldp     w12, w14, [x1, #16]
        add     x11, x11, x10, asr #63
        sub     x12, x12, x13
        sub     x13, x14, x15
        add     x12, x12, x11, asr #63
        ldp     w14, w16, [x1, #24]
        add     x15, x13, x12, asr #63
        stp     w8, w9, [x0]
        stp     w10, w11, [x0, #8]
        sub     x13, x14, x17
        stp     w12, w15, [x0, #16]
        add     x14, x13, x15, asr #63
        sub     x13, x16, x18
        adds    x13, x13, x14, asr #63
        stp     w14, w13, [x0, #24]
        b.mi    .LBB3_2
        ret
.LBB3_2:
        cmp     w8, #0
        mov     w16, #-1
        sub     w8, w8, #1
        cinc    x17, x16, ne
        add     x9, x17, w9, uxtw
        lsr     x17, x9, #32
        stp     w8, w9, [x0]
        add     x10, x17, w10, uxtw
        add     x10, x10, x16
        lsr     x16, x10, #32
        add     x11, x16, w11, uxtw
        lsr     x16, x11, #32
        stp     w10, w11, [x0, #8]
        add     x12, x16, w12, uxtw
        lsr     x16, x12, #32
        add     x15, x16, w15, uxtw
        lsr     x16, x15, #32
        stp     w12, w15, [x0, #16]
        add     x14, x16, w14, uxtw
        add     x8, x14, #1
        lsr     x9, x8, #32
        add     w9, w9, w13
        sub     w9, w9, #1
        stp     w8, w9, [x0, #24]
        ret

