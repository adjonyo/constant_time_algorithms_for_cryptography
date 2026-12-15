
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b mlkem_pke_decrypt
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/mlkem_pke_decrypt/mlkem_pke_decrypt.snapshot
kill
quit
