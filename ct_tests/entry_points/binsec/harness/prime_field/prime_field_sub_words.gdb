
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b prime_field_sub_words
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/prime_field_sub_words/prime_field_sub_words.snapshot
kill
quit
