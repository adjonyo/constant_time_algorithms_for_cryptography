# exercises/platforms/p03_mul.c | MSP430 gcc 13.2.0 | -O2 | ex_p03_mul_wide
ex_p03_mul_wide:
        PUSHM.W #3, R10
        MOV.W   R12, R8
        MOV.W   R13, R9
        MOV.W   R14, R12
        MOV.W   R15, R13
        MOV.B   #0, R14
        MOV.B   #0, R15
        MOV.B   #0, R10
        MOV.B   #0, R11
        CALL    #__mspabi_mpyll
        POPM.W  #3, r10
        RET
