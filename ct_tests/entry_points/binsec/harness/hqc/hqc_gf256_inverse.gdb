
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b hqc_gf256_inverse
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/hqc_gf256_inverse/hqc_gf256_inverse.snapshot
kill
quit
