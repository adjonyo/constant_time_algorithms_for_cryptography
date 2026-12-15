
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b lattice_message_to_polynomial
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/lattice_message_to_polynomial/lattice_message_to_polynomial.snapshot
kill
quit
