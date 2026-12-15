
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b lattice_sample_centered_binomial_eta3_not_constant_time
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/lattice_sample_centered_binomial_eta3_not_constant_time/lattice_sample_centered_binomial_eta3_not_constant_time.snapshot
kill
quit
