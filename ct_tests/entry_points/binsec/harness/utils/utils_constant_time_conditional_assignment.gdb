
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b utils_constant_time_conditional_assignment
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/utils_constant_time_conditional_assignment/utils_constant_time_conditional_assignment.snapshot
kill
quit
