# exercises/platforms/p01_compress.c | AVR gcc 13.2.0 | -O2 | ex_p01_compress
ex_p01_compress:
.L__stack_usage = 0
        ldi r26,0
        ldi r27,0
        mov r22,r24
        mov r23,r25
        mov r24,r26
        mov r25,r27
        lsl r22
        rol r23
        rol r24
        rol r25
        lsl r22
        rol r23
        rol r24
        rol r25
        lsl r22
        rol r23
        rol r24
        rol r25
        lsl r22
        rol r23
        rol r24
        rol r25
        subi r22,-128
        sbci r23,-7
        sbci r24,-1
        sbci r25,-1
        ldi r18,lo8(1)
        ldi r19,lo8(13)
        ldi r20,0
        ldi r21,0
        rcall __udivmodsi4
        mov r24,r18
        andi r24,lo8(15)
ret
