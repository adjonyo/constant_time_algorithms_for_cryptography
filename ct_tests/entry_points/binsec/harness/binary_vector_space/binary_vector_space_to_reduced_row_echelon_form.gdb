
set pagination off
set env LD_BIND_NOW=1
set env GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2_Usable
b binary_vector_space_to_reduced_row_echelon_form
start
call (void*)malloc(1)
call (void*)calloc(1, 1)
generate-core-file binsec/binary_vector_space_to_reduced_row_echelon_form/binary_vector_space_to_reduced_row_echelon_form.snapshot
kill
quit
