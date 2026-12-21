# exercises_solutions/platforms/p07_shift.c | MSP430 gcc 13.2.0 | -O2 | ex_p07_shift_left_fixed
ex_p07_shift_left_fixed:
        PUSHM.W #2, R10
        PUSHM.W #4, R7
        MOV.W   R12, R10
        MOV.W   R13, R7
        MOV.W   &ex_p07_blocker, R12
        MOV.W   &ex_p07_blocker+2, R13
        MOV.W   R14, R9
        AND.B   #1, R9
        MOV.W   R9, R4
        XOR.W   R12, R4
        MOV.W   R13, R5
        MOV.B   #0, R12
        MOV.B   #0, R13
        SUB     R4, R12 { SUBC    R5, R13
        MOV.W   R10, R6
        ADD     R10, R6 ; cy
        MOV.W   R7, R9
        ADDC    R7, R9
        XOR.W   R10, R6
        XOR.W   R7, R9
        AND.W   R12, R6
        AND.W   R13, R9
        MOV.W   R6, R12
        XOR.W   R10, R12
        MOV.W   R9, R13
        XOR.W   R7, R13
        MOV.W   &ex_p07_blocker, R10
        MOV.W   &ex_p07_blocker+2, R11
        MOV.W   R14, R6
        MOV.W   R15, R7
        CLRC { RRC.W    R7 { RRC.W      R6
        MOV.W   R6, R9
        AND.B   #1, R9
        MOV.W   R9, R6
        XOR.W   R10, R6
        MOV.W   R11, R7
        MOV.B   #0, R10
        MOV.B   #0, R11
        SUB     R6, R10 { SUBC    R7, R11
        MOV.W   R12, R4
        MOV.W   R13, R5
        RLA.W   R4 { RLC.W    R5
        RLA.W   R4 { RLC.W    R5
        MOV.W   R4, R7
        XOR.W   R12, R7
        MOV.W   R5, R9
        XOR.W   R13, R9
        AND.W   R10, R7
        AND.W   R11, R9
        MOV.W   R7, R10
        XOR.W   R12, R10
        MOV.W   R9, R11
        XOR.W   R13, R11
        MOV.W   &ex_p07_blocker, R12
        MOV.W   &ex_p07_blocker+2, R13
        MOV.W   R14, R6
        MOV.W   R15, R7
        CLRC { RRC.W    R7 { RRC.W      R6
        CLRC { RRC.W    R7 { RRC.W      R6
        MOV.W   R6, R9
        AND.B   #1, R9
        MOV.W   R9, R6
        XOR.W   R12, R6
        MOV.W   R13, R7
        MOV.B   #0, R12
        MOV.B   #0, R13
        SUB     R6, R12 { SUBC    R7, R13
        MOV.W   R10, R4
        MOV.W   R11, R5
        RLA.W   R4 { RLC.W    R5
        RLA.W   R4 { RLC.W    R5
        RLA.W   R4 { RLC.W    R5
        RLA.W   R4 { RLC.W    R5
        MOV.W   R4, R7
        XOR.W   R10, R7
        MOV.W   R5, R9
        XOR.W   R11, R9
        AND.W   R12, R7
        AND.W   R13, R9
        MOV.W   R7, R12
        XOR.W   R10, R12
        MOV.W   R9, R13
        XOR.W   R11, R13
        MOV.W   &ex_p07_blocker, R6
        MOV.W   &ex_p07_blocker+2, R7
        MOV.W   R14, R10
        MOV.W   R15, R11
        CLRC { RRC.W    R11 { RRC.W     R10
        CLRC { RRC.W    R11 { RRC.W     R10
        CLRC { RRC.W    R11 { RRC.W     R10
        MOV.W   R10, R9
        AND.B   #1, R9
        MOV.W   R9, R10
        XOR.W   R6, R10
        MOV.W   R7, R11
        MOV.B   #0, R6
        MOV.B   #0, R7
        SUB     R10, R6 { SUBC    R11, R7
        MOV.W   R12, R10
        MOV.W   R13, R11
        RLA.W   R10 { RLC.W   R11
        RLA.W   R10 { RLC.W   R11
        RLA.W   R10 { RLC.W   R11
        RLA.W   R10 { RLC.W   R11
        RLA.W   R10 { RLC.W   R11
        RLA.W   R10 { RLC.W   R11
        RLA.W   R10 { RLC.W   R11
        RLA.W   R10 { RLC.W   R11
        MOV.W   R10, R9
        XOR.W   R12, R9
        MOV.W   R11, R10
        XOR.W   R13, R10
        AND.W   R6, R9
        AND.W   R7, R10
        XOR.W   R12, R9
        XOR.W   R13, R10
        MOV.W   &ex_p07_blocker, R12
        MOV.W   &ex_p07_blocker+2, R13
        CLRC { RRC.W    R15 { RRC.W     R14
        CLRC { RRC.W    R15 { RRC.W     R14
        CLRC { RRC.W    R15 { RRC.W     R14
        CLRC { RRC.W    R15 { RRC.W     R14
        AND.B   #1, R14
        MOV.W   R14, R4
        XOR.W   R12, R4
        MOV.W   R13, R5
        MOV.B   #0, R6
        MOV.B   #0, R7
        SUB     R4, R6 { SUBC     R5, R7
        MOV.W   R9, R12
        MOV.W   R10, R13
        MOV.B   #16, R14
        CALL    #__mspabi_slll
        XOR.W   R9, R12
        XOR.W   R10, R13
        AND.W   R6, R12
        AND.W   R7, R13
        XOR.W   R9, R12
        XOR.W   R10, R13
        POPM.W  #4, r7
        POPM.W  #2, r10
        RET
