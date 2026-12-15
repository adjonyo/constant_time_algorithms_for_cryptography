
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b fndsa_mod_q_center
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/fndsa_mod_q_center/fndsa_mod_q_center.snapshot
kill
quit
