
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b fndsa_fpr_sqr
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/fndsa_fpr_sqr/fndsa_fpr_sqr.snapshot
kill
quit
