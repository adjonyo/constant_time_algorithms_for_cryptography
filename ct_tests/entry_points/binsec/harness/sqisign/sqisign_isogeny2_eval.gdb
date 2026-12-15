
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b sqisign_isogeny2_eval
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/sqisign_isogeny2_eval/sqisign_isogeny2_eval.snapshot
kill
quit
