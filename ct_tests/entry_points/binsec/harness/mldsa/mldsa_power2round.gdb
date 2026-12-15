
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b mldsa_power2round
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/mldsa_power2round/mldsa_power2round.snapshot
kill
quit
