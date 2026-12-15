
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b hqc_pke_encrypt
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/hqc_pke_encrypt/hqc_pke_encrypt.snapshot
kill
quit
