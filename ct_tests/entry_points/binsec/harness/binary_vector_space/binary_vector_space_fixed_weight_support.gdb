
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b binary_vector_space_fixed_weight_support
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/binary_vector_space_fixed_weight_support/binary_vector_space_fixed_weight_support.snapshot
kill
quit
