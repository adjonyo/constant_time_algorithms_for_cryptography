# exercises/platforms/p07_shift.c | AVR gcc 13.2.0 | -O2 | ex_p07_shift_left
ex_p07_shift_left:
        push r12
        push r13
        push r14
        push r15
.L__stack_usage = 4
        mov r12,r18
        mov r13,r19
        mov r18,r12
        mov r19,r13
        andi r18,31
        clr r19
        rjmp 2f
        1:
        lsl r22
        rol r23
        rol r24
        rol r25
        2:
        dec r18
        brpl 1b
        pop r15
        pop r14
        pop r13
        pop r12
        ret
