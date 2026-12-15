
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b sha3_keccak_f1600
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/sha3_keccak_f1600/sha3_keccak_f1600.snapshot
kill
quit
