# exercises/platforms/p04_select.c | MSP430 gcc 13.2.0 | -O2 | ex_p04_select_mask
ex_p04_select_mask:
        PUSHM.W #3, R10
        MOV.W   R12, R10
        MOV.W   R13, R11
        MOV.W   8(R1), R12
        MOV.W   10(R1), R13
        XOR.W   R12, R14
        XOR.W   R13, R15
        MOV.B   #0, R8
        MOV.B   #0, R9
        SUB     R10, R8 { SUBC    R11, R9
        AND.W   R8, R14
        AND.W   R9, R15
        XOR.W   R14, R12
        XOR.W   R15, R13
        POPM.W  #3, r10
        RET
