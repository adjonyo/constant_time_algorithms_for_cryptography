
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b symmetric_ctr_drbg
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/symmetric_ctr_drbg/symmetric_ctr_drbg.snapshot
kill
quit
