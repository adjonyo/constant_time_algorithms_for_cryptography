
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b mldsa_make_hint
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/mldsa_make_hint/mldsa_make_hint.snapshot
kill
quit
