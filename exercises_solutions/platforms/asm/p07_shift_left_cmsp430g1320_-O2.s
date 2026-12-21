# exercises/platforms/p07_shift.c | MSP430 gcc 13.2.0 | -O2 | ex_p07_shift_left
ex_p07_shift_left:
        AND.B   #31, R14
        MOV.W   #0,R15
        CALL    #__mspabi_slll
        RET
