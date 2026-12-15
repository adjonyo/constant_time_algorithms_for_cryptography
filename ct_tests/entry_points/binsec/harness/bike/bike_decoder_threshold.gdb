
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b bike_decoder_threshold
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/bike_decoder_threshold/bike_decoder_threshold.snapshot
kill
quit
