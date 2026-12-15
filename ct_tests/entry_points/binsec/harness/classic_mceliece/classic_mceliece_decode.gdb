
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b classic_mceliece_decode
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/classic_mceliece_decode/classic_mceliece_decode.snapshot
kill
quit
