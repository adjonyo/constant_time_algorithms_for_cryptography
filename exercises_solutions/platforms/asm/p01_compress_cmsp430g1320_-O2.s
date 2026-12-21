# exercises/platforms/p01_compress.c | MSP430 gcc 13.2.0 | -O2 | ex_p01_compress
ex_p01_compress:
        PUSHM.W #1, R10
        MOV.W   R12,R10 { MOV.W       #0,R11
        RLA.W   R10 { RLC.W   R11
        RLA.W   R10 { RLC.W   R11
        RLA.W   R10 { RLC.W   R11
        RLA.W   R10 { RLC.W   R11
        MOV.W   #3329, R14
        MOV.B   #0, R15
        MOV.W   R10, R12
        ADD     #1664, R12 ; cy
        MOV.W   R11, R13
        ADDC    #0, R13
        CALL    #__mspabi_divul
        AND.B   #15, R12
        POPM.W  #1, r10
        RET
