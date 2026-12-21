# exercises/platforms/p04_select.c | RISC-V (64-bits) gcc 13.2.0 | -O2 | ex_p04_reduce_once
ex_p04_reduce_once:
        bltu    a0,a1,.L9
        subw    a0,a0,a1
.L9:
        ret
