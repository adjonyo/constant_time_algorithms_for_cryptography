# exercises/platforms/p05_decode.c | RISC-V rv64gc clang 18.1.0 | -Os | ex_p05_from_message
ex_p05_from_message:
        li      t0, 0
        li      a6, 32
        mv      a7, a0
.LBB0_1:
        li      a5, 0
        slli    a2, t0, 4
        add     a2, a2, a0
        addi    t1, a2, 16
        add     a2, a1, t0
        mv      a4, a7
.LBB0_2:
        lbu     a3, 0(a2)
        srlw    a3, a3, a5
        slli    a3, a3, 63
        srai    a3, a3, 63
        andi    a3, a3, 1665
        sh      a3, 0(a4)
        addi    a4, a4, 2
        addi    a5, a5, 1
        bne     a4, t1, .LBB0_2
        addi    t0, t0, 1
        addi    a7, a7, 16
        bne     t0, a6, .LBB0_1
        ret

