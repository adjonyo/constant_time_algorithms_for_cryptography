# exercises/platforms/p02_div64.c | MSP430 gcc 13.2.0 | -O2 | ex_p02_reduce
ex_p02_reduce:
        PUSHM.W #3, R10
        MOV.W   R12, R8
        MOV.W   R13, R9
        MOV.W   R14, R10
        MOV.W   R15, R11
        MOV.W   #-8191, R12
        MOV.B   #127, R13
        MOV.B   #0, R14
        MOV.B   #0, R15
        CALL    #__mspabi_remull
        POPM.W  #3, r10
        RET
