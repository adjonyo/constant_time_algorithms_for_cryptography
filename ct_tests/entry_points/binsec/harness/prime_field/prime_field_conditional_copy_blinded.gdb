
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b prime_field_conditional_copy_blinded
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/prime_field_conditional_copy_blinded/prime_field_conditional_copy_blinded.snapshot
kill
quit
