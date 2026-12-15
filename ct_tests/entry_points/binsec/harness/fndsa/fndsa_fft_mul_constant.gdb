
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b fndsa_fft_mul_constant
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/fndsa_fft_mul_constant/fndsa_fft_mul_constant.snapshot
kill
quit
