
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b binary_field_carryless_multiplication_schoolbook
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/binary_field_carryless_multiplication_schoolbook/binary_field_carryless_multiplication_schoolbook.snapshot
kill
quit
