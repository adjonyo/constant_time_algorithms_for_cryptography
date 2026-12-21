# exercises_solutions/platforms/p07_shift.c | RISC-V rv64gc clang 18.1.0 | -O2 | ex_p07_shift_left_fixed
ex_p07_shift_left_fixed:
.Lpcrel_hi0:
        auipc   a2, %pcrel_hi(ex_p07_blocker)
        lw      a3, %pcrel_lo(.Lpcrel_hi0)(a2)
        andi    a4, a1, 1
        xor     a3, a3, a4
        negw    a3, a3
        slliw   a4, a0, 1
        xor     a4, a4, a0
        and     a3, a3, a4
        lw      a4, %pcrel_lo(.Lpcrel_hi0)(a2)
        xor     a0, a0, a3
        slli    a3, a1, 62
        srli    a3, a3, 63
        xor     a3, a3, a4
        negw    a3, a3
        slliw   a4, a0, 2
        xor     a4, a4, a0
        and     a3, a3, a4
        lw      a4, %pcrel_lo(.Lpcrel_hi0)(a2)
        xor     a0, a0, a3
        slli    a3, a1, 61
        srli    a3, a3, 63
        xor     a3, a3, a4
        negw    a3, a3
        slliw   a4, a0, 4
        xor     a4, a4, a0
        and     a3, a3, a4
        lw      a4, %pcrel_lo(.Lpcrel_hi0)(a2)
        xor     a0, a0, a3
        slli    a3, a1, 60
        srli    a3, a3, 63
        xor     a3, a3, a4
        negw    a3, a3
        slliw   a4, a0, 8
        xor     a4, a4, a0
        and     a3, a3, a4
        lw      a2, %pcrel_lo(.Lpcrel_hi0)(a2)
        xor     a0, a0, a3
        slli    a1, a1, 59
        srli    a1, a1, 63
        xor     a1, a1, a2
        negw    a1, a1
        slliw   a2, a0, 16
        xor     a2, a2, a0
        and     a1, a1, a2
        xor     a0, a0, a1
        ret

