
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b polynomial_ring_mul_ntt_domain
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/polynomial_ring_mul_ntt_domain/polynomial_ring_mul_ntt_domain.snapshot
kill
quit
