# exercises/platforms/p01_compress.c | ARM GCC 13.2.0 (unknown-eabi) | -O2 -mcpu=cortex-m0 -mthumb | ex_p01_compress
ex_p01_compress:
        movs    r3, #208
        lsls    r3, r3, #3
        mov     ip, r3
        lsls    r0, r0, #4
        push    {r4, lr}
        ldr     r1, .L3
        add     r0, r0, ip
        bl      __aeabi_uidiv
        movs    r3, #15
        ands    r0, r3
        pop     {r4, pc}
.L3:
        .word   3329
