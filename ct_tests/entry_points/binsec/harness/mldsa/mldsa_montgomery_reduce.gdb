
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b mldsa_montgomery_reduce
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/mldsa_montgomery_reduce/mldsa_montgomery_reduce.snapshot
kill
quit
