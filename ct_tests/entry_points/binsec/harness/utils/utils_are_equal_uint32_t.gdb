
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b utils_are_equal_uint32_t
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/utils_are_equal_uint32_t/utils_are_equal_uint32_t.snapshot
kill
quit
