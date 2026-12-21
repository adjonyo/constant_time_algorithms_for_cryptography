# exercises/compiler_explorer/g06_wipe.c | x86-64 clang 18.1.0 | -O2 -m32 | ex_g06_mod64
ex_g06_mod64:
        push    ebx
        sub     esp, 24
        call    .L3$pb
.L3$pb:
        pop     ebx
.Ltmp198:
        add     ebx, offset _GLOBAL_OFFSET_TABLE_+(.Ltmp198-.L3$pb)
        movaps  xmm0, xmmword ptr [esp + 32]
        movups  xmmword ptr [esp], xmm0
        call    __umoddi3@PLT
        add     esp, 24
        pop     ebx
        ret

