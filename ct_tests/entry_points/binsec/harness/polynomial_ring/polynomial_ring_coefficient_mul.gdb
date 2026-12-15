
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b polynomial_ring_coefficient_mul
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/polynomial_ring_coefficient_mul/polynomial_ring_coefficient_mul.snapshot
kill
quit
