
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b bike_sample_indices
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/bike_sample_indices/bike_sample_indices.snapshot
kill
quit
