
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b utils_zero_not_secure
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/utils_zero_not_secure/utils_zero_not_secure.snapshot
kill
quit
