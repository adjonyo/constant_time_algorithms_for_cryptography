# exercises/platforms/p04_select.c | RISC-V (64-bits) gcc 14.2.0 | -O2 -march=rv64gc_zicond | ex_p04_reduce_once
ex_p04_reduce_once:
        bltu    a0,a1,.L8
        subw    a0,a0,a1
.L8:
        ret
