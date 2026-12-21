# exercises/platforms/p04_select.c | MSP430 gcc 13.2.0 | -O2 | ex_p04_select_ternary
ex_p04_select_ternary:
        PUSHM.W #1, R10
        MOV.W   4(R1), R10
        MOV.W   6(R1), R11
        BIS.W   R12, R13
        CMP.W   #0, R13 { JEQ .L2
        MOV.W   R14, R10
        MOV.W   R15, R11
.L2:
        MOV.W   R10, R12
        MOV.W   R11, R13
        POPM.W  #1, r10
        RET
