
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b sha3_shake128
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/sha3_shake128/sha3_shake128.snapshot
kill
quit
