
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b slhdsa_xmss_sign
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/slhdsa_xmss_sign/slhdsa_xmss_sign.snapshot
kill
quit
