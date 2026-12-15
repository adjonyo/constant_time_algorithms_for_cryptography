
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b prime_field_p256_montgomery_mul_not_constant_time
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/prime_field_p256_montgomery_mul_not_constant_time/prime_field_p256_montgomery_mul_not_constant_time.snapshot
kill
quit
