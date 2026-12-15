
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b symmetric_poly1305
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/symmetric_poly1305/symmetric_poly1305.snapshot
kill
quit
