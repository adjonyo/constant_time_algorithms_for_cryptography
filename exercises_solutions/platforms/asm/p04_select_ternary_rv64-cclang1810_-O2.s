# exercises/platforms/p04_select.c | RISC-V rv64gc clang 18.1.0 | -O2 | ex_p04_select_ternary
ex_p04_select_ternary:
        beqz    a0, .LBB0_2
        mv      a2, a1
.LBB0_2:
        mv      a0, a2
        ret

