# exercises/platforms/p05_decode.c | armv8-a clang 18.1.0 | -Os | ex_p05_from_message
ex_p05_from_message:
        mov     x8, xzr
        mov     w9, #1665
.LBB0_1:
        mov     x10, xzr
.LBB0_2:
        ldrb    w11, [x1, x8]
        lsr     w11, w11, w10
        sbfx    w11, w11, #0, #1
        and     w11, w11, w9
        strh    w11, [x0, x10, lsl #1]
        add     x10, x10, #1
        cmp     x10, #8
        b.ne    .LBB0_2
        add     x8, x8, #1
        add     x0, x0, #16
        cmp     x8, #32
        b.ne    .LBB0_1
        ret

