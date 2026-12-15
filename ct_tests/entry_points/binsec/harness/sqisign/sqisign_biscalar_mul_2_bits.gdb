
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b sqisign_biscalar_mul_2_bits
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/sqisign_biscalar_mul_2_bits/sqisign_biscalar_mul_2_bits.snapshot
kill
quit
