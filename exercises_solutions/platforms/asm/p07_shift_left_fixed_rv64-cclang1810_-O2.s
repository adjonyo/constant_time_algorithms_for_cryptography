# exercises/platforms/p07_shift.c | RISC-V rv64gc clang 18.1.0 | -O2 | ex_p07_shift_left_fixed
ex_p07_shift_left_fixed:
        andi    a2, a1, 1
        sllw    a0, a0, a2
        andi    a2, a1, 2
        sllw    a0, a0, a2
        andi    a2, a1, 4
        sllw    a0, a0, a2
        andi    a2, a1, 8
        sllw    a0, a0, a2
        andi    a1, a1, 16
        sllw    a0, a0, a1
        ret

