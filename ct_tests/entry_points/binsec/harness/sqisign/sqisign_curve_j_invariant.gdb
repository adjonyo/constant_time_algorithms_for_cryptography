
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b sqisign_curve_j_invariant
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/sqisign_curve_j_invariant/sqisign_curve_j_invariant.snapshot
kill
quit
