# exercises/platforms/p01_compress.c | x86-64 clang 18.1.0 | -Os | ex_p01_compress
ex_p01_compress:
        shl     edi, 4
        add     edi, 1664
        imul    rax, rdi, 1290168
        shr     rax, 32
        and     al, 15
        ret

