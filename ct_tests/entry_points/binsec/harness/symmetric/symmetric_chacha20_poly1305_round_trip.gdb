
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b symmetric_chacha20_poly1305_round_trip
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/symmetric_chacha20_poly1305_round_trip/symmetric_chacha20_poly1305_round_trip.snapshot
kill
quit
