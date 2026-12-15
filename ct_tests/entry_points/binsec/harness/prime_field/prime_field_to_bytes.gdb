
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b prime_field_to_bytes
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/prime_field_to_bytes/prime_field_to_bytes.snapshot
kill
quit
