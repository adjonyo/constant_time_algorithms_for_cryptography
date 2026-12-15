
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b symmetric_chacha20
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/symmetric_chacha20/symmetric_chacha20.snapshot
kill
quit
