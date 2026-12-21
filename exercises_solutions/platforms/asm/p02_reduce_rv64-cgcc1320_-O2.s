# exercises/platforms/p02_div64.c | RISC-V (64-bits) gcc 13.2.0 | -O2 | ex_p02_reduce
ex_p02_reduce:
        li      a5,8380416
        addi    a5,a5,1
        remu    a0,a0,a5
        ret
