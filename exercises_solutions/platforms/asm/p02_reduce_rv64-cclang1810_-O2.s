# exercises/platforms/p02_div64.c | RISC-V rv64gc clang 18.1.0 | -O2 | ex_p02_reduce
ex_p02_reduce:
.Lpcrel_hi0:
        auipc   a1, %pcrel_hi(.LCPI0_0)
        ld      a1, %pcrel_lo(.Lpcrel_hi0)(a1)
        mulhu   a1, a0, a1
        srli    a1, a1, 20
        lui     a2, 2046
        addiw   a2, a2, 1
        mul     a1, a1, a2
        sub     a0, a0, a1
        ret

