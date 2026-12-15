
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b classic_mceliece_extension_multiply
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/classic_mceliece_extension_multiply/classic_mceliece_extension_multiply.snapshot
kill
quit
