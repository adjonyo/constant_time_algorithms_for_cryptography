
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b slhdsa_base_2b
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/slhdsa_base_2b/slhdsa_base_2b.snapshot
kill
quit
