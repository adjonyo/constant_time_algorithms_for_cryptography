
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b slhdsa_base_2b_reference
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/slhdsa_base_2b_reference/slhdsa_base_2b_reference.snapshot
kill
quit
