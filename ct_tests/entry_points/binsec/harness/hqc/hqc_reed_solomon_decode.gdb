
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b hqc_reed_solomon_decode
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/hqc_reed_solomon_decode/hqc_reed_solomon_decode.snapshot
kill
quit
