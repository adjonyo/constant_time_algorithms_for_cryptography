# exercises/platforms/p04_select.c | RISC-V rv64gc clang 18.1.0 | -O2 | ex_p04_select_mask
ex_p04_select_mask:
        negw    a0, a0
        xor     a1, a1, a2
        and     a0, a0, a1
        xor     a0, a0, a2
        ret

