
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b slhdsa_wots_message_to_digits
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/slhdsa_wots_message_to_digits/slhdsa_wots_message_to_digits.snapshot
kill
quit
