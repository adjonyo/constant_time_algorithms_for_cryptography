# exercises/platforms/p04_select.c | AVR gcc 13.2.0 | -O2 | ex_p04_select_ternary
ex_p04_select_ternary:
        push r14
        push r15
        push r16
        push r17
.L__stack_usage = 4
        mov r27,r14
        mov r26,r15
        mov r31,r16
        mov r30,r17
        or r22,r23
        or r22,r24
        or r22,r25
        breq .L2
        mov r27,r18
        mov r26,r19
        mov r31,r20
        mov r30,r21
.L2:
        mov r22,r27
        mov r23,r26
        mov r24,r31
        mov r25,r30
pop r17
        pop r16
        pop r15
        pop r14
        ret
