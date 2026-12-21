# exercises/platforms/p04_select.c | RISC-V rv64gc clang 18.1.0 | -O2 | ex_p04_reduce_once
ex_p04_reduce_once:
        sltu    a2, a0, a1
        addi    a2, a2, -1
        and     a1, a1, a2
        subw    a0, a0, a1
        ret

