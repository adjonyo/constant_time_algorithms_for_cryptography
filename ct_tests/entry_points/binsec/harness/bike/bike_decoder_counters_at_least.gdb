
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b bike_decoder_counters_at_least
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/bike_decoder_counters_at_least/bike_decoder_counters_at_least.snapshot
kill
quit
