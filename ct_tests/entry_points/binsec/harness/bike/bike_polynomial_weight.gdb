
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b bike_polynomial_weight
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/bike_polynomial_weight/bike_polynomial_weight.snapshot
kill
quit
