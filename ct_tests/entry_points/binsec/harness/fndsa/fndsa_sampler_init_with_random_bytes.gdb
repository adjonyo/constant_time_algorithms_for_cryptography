
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b fndsa_sampler_init_with_random_bytes
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/fndsa_sampler_init_with_random_bytes/fndsa_sampler_init_with_random_bytes.snapshot
kill
quit
