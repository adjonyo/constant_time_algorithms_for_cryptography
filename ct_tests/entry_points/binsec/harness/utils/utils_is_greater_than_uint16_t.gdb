
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b utils_is_greater_than_uint16_t
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/utils_is_greater_than_uint16_t/utils_is_greater_than_uint16_t.snapshot
kill
quit
