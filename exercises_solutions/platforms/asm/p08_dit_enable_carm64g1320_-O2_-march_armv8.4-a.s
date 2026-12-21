# exercises/platforms/p08_dit.c | ARM64 GCC 13.2.0 | -O2 -march=armv8.4-a | ex_p08_dit_enable
ex_p08_dit_enable:
        mrs x0, dit
        msr dit, #1
        ubfx    w0, w0, 24, 1
        ret
