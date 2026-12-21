# exercises/platforms/p04_select.c | RISC-V (64-bits) gcc 14.2.0 | -O2 -march=rv64gc_zicond | ex_p04_select_ternary
ex_p04_select_ternary:
        czero.nez       a2,a2,a0
        czero.eqz       a0,a1,a0
        add     a0,a0,a2
        ret
