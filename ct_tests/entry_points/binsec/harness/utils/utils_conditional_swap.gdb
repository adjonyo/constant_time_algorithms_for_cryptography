
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b utils_conditional_swap
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/utils_conditional_swap/utils_conditional_swap.snapshot
kill
quit
