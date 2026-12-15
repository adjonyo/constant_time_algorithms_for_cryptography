
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b sqisign_curve_is_valid
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/sqisign_curve_is_valid/sqisign_curve_is_valid.snapshot
kill
quit
